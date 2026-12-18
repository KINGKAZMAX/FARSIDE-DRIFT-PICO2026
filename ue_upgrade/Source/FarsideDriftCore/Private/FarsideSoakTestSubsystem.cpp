// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#include "FarsideSoakTestSubsystem.h"
#include "FarsideCockpitPawn.h"
#include "FarsideDriftGameInstance.h"
#include "FarsideDriftGameMode.h"
#include "FarsideEVACharacter.h"
#include "FarsideRelayBeacon.h"
#include "FarsideSpaceMailbox.h"
#include "CoreGlobals.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Policies/PrettyJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"

void UFarsideSoakTestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bIsInitialized = true;

	const TCHAR* CmdLine = FCommandLine::Get();
	if (FParse::Param(CmdLine, TEXT("FarsideSoakTest")))
	{
		float DurationMinutes = 30.0f;
		FParse::Value(CmdLine, TEXT("SoakMinutes="), DurationMinutes);
		const bool bAutoQuit = FParse::Param(CmdLine, TEXT("SoakQuitOnComplete"));
		StartSoakTest(DurationMinutes, bAutoQuit);
	}
}

void UFarsideSoakTestSubsystem::Deinitialize()
{
	if (bSoakActive)
	{
		StopSoakTest(bSoakCompletedCleanly ? TEXT("COMPLETED") : TEXT("INTERRUPTED"));
	}
	bIsInitialized = false;
	Super::Deinitialize();
}

ETickableTickType UFarsideSoakTestSubsystem::GetTickableTickType() const
{
	return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UFarsideSoakTestSubsystem::IsTickable() const
{
	return !IsTemplate() && bIsInitialized && bSoakActive;
}

TStatId UFarsideSoakTestSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UFarsideSoakTestSubsystem, STATGROUP_Tickables);
}

UWorld* UFarsideSoakTestSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetWorld() : nullptr;
}

void UFarsideSoakTestSubsystem::StartSoakTest(float DurationMinutes, bool bRequestExitOnComplete)
{
	const float ClampedMinutes = FMath::Clamp(DurationMinutes, 0.1f, 1440.0f);
	TargetSoakSeconds = static_cast<double>(ClampedMinutes) * 60.0;
	ElapsedSoakSeconds = 0.0;
	TelemetryAccumulator = 0.0;
	PhaseBotTimer = 0.0;
	EndingHoldTimer = 0.0;

	RollingFPS = 60.0f;
	MinObservedFPS = 9999.0f;
	MaxFrameTimeMs = 0.0f;
	CumulativeFPS = 0.0;
	SampleCount = 0;
	CompletedSoakCycles = 0;
	VerifiedSaveLoadRoundTrips = 0;
	ErrorCount = 0;
	PeakActorCount = 0;
	VerifiedEndings.Reset();
	CapturedPhaseScreenshots.Reset();

	bQuitOnComplete = bRequestExitOnComplete;
	bSoakCompletedCleanly = false;
	bSoakActive = true;
	StartUtcIso = FDateTime::UtcNow().ToIso8601();

	const FPlatformMemoryStats InitialMem = FPlatformMemory::GetStats();
	StartupUsedPhysicalMB = static_cast<double>(InitialMem.UsedPhysical) / (1024.0 * 1024.0);
	InitialUsedPhysicalMB = StartupUsedPhysicalMB;
	PeakUsedPhysicalMB = StartupUsedPhysicalMB;
	LastUsedPhysicalMB = StartupUsedPhysicalMB;
	bSteadyStateBaselineCaptured = false;

	SoakOutputDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SoakTest"));
	ScreenshotOutputDir = FPaths::Combine(SoakOutputDir, TEXT("Screenshots"));
	IFileManager::Get().MakeDirectory(*SoakOutputDir, true);
	IFileManager::Get().MakeDirectory(*ScreenshotOutputDir, true);
	TelemetryJsonlPath = FPaths::Combine(SoakOutputDir, TEXT("soak_telemetry.jsonl"));
	SummaryJsonPath = FPaths::Combine(SoakOutputDir, TEXT("soak_summary.json"));

	// Start fresh JSONL file for this run
	FFileHelper::SaveStringToFile(TEXT(""), *TelemetryJsonlPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);

	UE_LOG(LogFarsideDrift, Display, TEXT("[SOAK] Activated FARSIDE DRIFT Soak Test: Target=%.1f min (%.0f s), Output=%s"),
		ClampedMinutes, TargetSoakSeconds, *SoakOutputDir);

	SampleAndWriteTelemetry(false);
}

void UFarsideSoakTestSubsystem::StopSoakTest(const FString& Reason)
{
	if (!bSoakActive)
	{
		return;
	}

	bSoakActive = false;
	SampleAndWriteTelemetry(true);

	const bool bPassedCriteria = (bSoakCompletedCleanly && ErrorCount == 0 && CompletedSoakCycles >= 1 && VerifiedSaveLoadRoundTrips >= 1);
	const FString FinalStatus = bPassedCriteria
		? TEXT("PASS")
		: (Reason.Equals(TEXT("PASS"), ESearchCase::IgnoreCase) ? TEXT("FAIL") : Reason);
	WriteSummaryJsonAtomic(FinalStatus);

	UE_LOG(LogFarsideDrift, Display, TEXT("[SOAK] Finished (%s): Elapsed=%.1fs, Cycles=%d, SaveLoadPasses=%d, PeakMem=%.1fMB, AvgFPS=%.1f"),
		*FinalStatus,
		ElapsedSoakSeconds,
		CompletedSoakCycles,
		VerifiedSaveLoadRoundTrips,
		PeakUsedPhysicalMB,
		SampleCount > 0 ? static_cast<float>(CumulativeFPS / static_cast<double>(SampleCount)) : RollingFPS);

	if (bSoakCompletedCleanly && bQuitOnComplete)
	{
		RequestEngineExit(TEXT("FarsideSoakTest completed cleanly"));
	}
}

void UFarsideSoakTestSubsystem::Tick(float DeltaTime)
{
	if (!bSoakActive)
	{
		return;
	}

	const float ClampedDelta = FMath::Clamp(DeltaTime, 0.0005f, 0.25f);
	ElapsedSoakSeconds += static_cast<double>(ClampedDelta);
	TelemetryAccumulator += static_cast<double>(ClampedDelta);
	PhaseBotTimer += static_cast<double>(ClampedDelta);

	// Track instantaneous frame time and smoothed rolling FPS
	const float InstantFPS = 1.0f / FMath::Max(ClampedDelta, 0.0005f);
	const float FrameTimeMs = ClampedDelta * 1000.0f;
	RollingFPS = FMath::Lerp(RollingFPS, InstantFPS, 0.1f);
	if (ElapsedSoakSeconds > 2.0) // Ignore initial level load hitch in min/max steady-state window
	{
		MinObservedFPS = FMath::Min(MinObservedFPS, RollingFPS);
		MaxFrameTimeMs = FMath::Max(MaxFrameTimeMs, FrameTimeMs);
	}

	StepAutomatedMissionBot(ClampedDelta);

	if (TelemetryAccumulator >= TelemetryIntervalSeconds)
	{
		TelemetryAccumulator = 0.0;
		SampleAndWriteTelemetry(false);
	}

	if (ElapsedSoakSeconds >= TargetSoakSeconds)
	{
		bSoakCompletedCleanly = true;
		StopSoakTest(TEXT("PASS"));
	}
}

void UFarsideSoakTestSubsystem::StepAutomatedMissionBot(float DeltaTime)
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	UWorld* World = GI ? GI->GetWorld() : nullptr;
	AFarsideDriftGameMode* GM = World ? World->GetAuthGameMode<AFarsideDriftGameMode>() : nullptr;
	if (!GI || !World || !GM)
	{
		return;
	}

	AFarsideCockpitPawn* Cockpit = GM->GetActiveCockpitPawn();
	AFarsideSpaceMailbox* Mailbox = GM->GetSpaceMailbox();
	const EFarsideMissionPhase Phase = GI->GetMissionPhase();
	MaybeCaptureNativePhaseScreenshot(Phase);

	switch (Phase)
	{
	case EFarsideMissionPhase::OrbitalWake:
		if (Cockpit)
		{
			Cockpit->InjectAutopilotControl(FVector(0.35f, 0.0f, 0.0f), FVector(0.0f, 0.0f, 0.15f), false, true);
		}
		break;

	case EFarsideMissionPhase::DriftBlackout:
		if (Cockpit)
		{
			Cockpit->InjectAutopilotControl(FVector(0.25f, 0.0f, -0.15f), FVector::ZeroVector, true, true);
		}
		break;

	case EFarsideMissionPhase::ManualLanding:
		if (Cockpit)
		{
			if (!Cockpit->IsLanded())
			{
				const FVector ToLZ = GM->GetLandingZoneCenter() + FVector(0.0f, 0.0f, 120.0f) - Cockpit->GetActorLocation();
				const float DistCm = ToLZ.Size();
				if (DistCm < 320.0f || PhaseBotTimer > 12.0)
				{
					Cockpit->CompleteSafeTouchdown(GM->GetLandingZoneCenter() + FVector(0.0f, 0.0f, 118.0f));
					PhaseBotTimer = 0.0;
				}
				else
				{
					const FVector LocalDir = Cockpit->GetActorTransform().InverseTransformVectorNoScale(ToLZ.GetSafeNormal());
					const bool bNeedBrake = Cockpit->GetTelemetrySnapshot().VerticalSpeedMPS < -3.0f;
					Cockpit->InjectAutopilotControl(LocalDir * 0.7f, FVector::ZeroVector, bNeedBrake, true);
				}
			}
			else
			{
				if (GM->TransitionCockpitToEVA(Cockpit))
				{
					PhaseBotTimer = 0.0;
				}
			}
		}
		break;

	case EFarsideMissionPhase::LunarEVA:
	case EFarsideMissionPhase::RelayRepair:
	{
		AFarsideEVACharacter* EVA = GM->GetActiveEVACharacter();
		if (!EVA && Cockpit)
		{
			GM->TransitionCockpitToEVA(Cockpit);
			return;
		}

		// Locate next offline/aligning relay beacon
		AFarsideRelayBeacon* TargetBeacon = nullptr;
		for (AFarsideRelayBeacon* Beacon : GM->GetRelayBeacons())
		{
			if (Beacon && Beacon->GetRelayState() != EFarsideRelayState::Online)
			{
				TargetBeacon = Beacon;
				break;
			}
		}

		if (TargetBeacon && EVA)
		{
			const FVector Delta = TargetBeacon->GetActorLocation() - EVA->GetActorLocation();
			const float Dist2D = Delta.Size2D();
			if (Dist2D > 280.0f)
			{
				EVA->InjectAutomatedMove(Delta, 1.0f);
			}
			// Apply progressive repair impulse so Aligning -> Online transitions cleanly
			if (Dist2D <= 360.0f || PhaseBotTimer > 6.0)
			{
				if (TargetBeacon->ApplyRepairImpulse(DeltaTime * 0.65f))
				{
					PhaseBotTimer = 0.0;
				}
			}
		}
		else if (GI->AreAllRelaysOnline())
		{
			GI->SetMissionPhase(EFarsideMissionPhase::SpaceMailboxDispatch, TEXT("Soak bot confirmed all 3 relays online"));
			PhaseBotTimer = 0.0;
		}
		break;
	}

	case EFarsideMissionPhase::SpaceMailboxDispatch:
	{
		AFarsideEVACharacter* EVA = GM->GetActiveEVACharacter();
		if (!EVA && Cockpit)
		{
			GM->TransitionCockpitToEVA(Cockpit);
			return;
		}
		if (Mailbox && EVA)
		{
			const FVector Delta = Mailbox->GetActorLocation() - EVA->GetActorLocation();
			if (Delta.Size2D() > 280.0f)
			{
				EVA->InjectAutomatedMove(Delta, 1.0f);
			}

			if (!Mailbox->IsTransmitting())
			{
				// Rotate across all 3 endings sequentially across cycles
				const int32 EndingIndex = CompletedSoakCycles % 3;
				EFarsideEvidencePacket PacketChoice = EFarsideEvidencePacket::SeismicCoreLog;
				if (EndingIndex == 1)      { PacketChoice = EFarsideEvidencePacket::OutpostTelemetryLog; }
				else if (EndingIndex == 2) { PacketChoice = EFarsideEvidencePacket::BlackBoxDistress; }

				Mailbox->SelectPacket(PacketChoice);
				if (!Mailbox->BeginTransmission())
				{
					++ErrorCount;
					UE_LOG(LogFarsideDrift, Error, TEXT("[SOAK] Mailbox BeginTransmission failed during SpaceMailboxDispatch."));
				}
			}
		}
		break;
	}

	case EFarsideMissionPhase::EarthReplyReceived:
		if (Mailbox)
		{
			if (!GI->IsEarthReplyReceived() || GI->GetLatestEarthReply().BodyText.IsEmpty())
			{
				++ErrorCount;
			}
			Mailbox->CommitSelectedEnding();
			EndingHoldTimer = 0.0;
		}
		break;

	case EFarsideMissionPhase::EndingReturn:
	case EFarsideMissionPhase::EndingWatch:
	case EFarsideMissionPhase::EndingDrift:
		EndingHoldTimer += static_cast<double>(DeltaTime);
		if (EndingHoldTimer >= 2.5)
		{
			const EFarsideEndingType ActiveEnding = GI->GetUnlockedEnding();
			if (ActiveEnding != EFarsideEndingType::None)
			{
				VerifiedEndings.AddUnique(ActiveEnding);
			}

			// Verify full Atomic Save -> Atomic Load round-trip at the end of every cycle
			const bool bSaveOk = GI->SaveMissionAtomic();
			const bool bLoadOk = bSaveOk && GI->LoadMissionAtomic();
			if (bSaveOk && bLoadOk)
			{
				++VerifiedSaveLoadRoundTrips;
			}
			else
			{
				++ErrorCount;
				UE_LOG(LogFarsideDrift, Error, TEXT("[SOAK] Atomic Save/Load verification failed on cycle %d."), CompletedSoakCycles + 1);
			}

			++CompletedSoakCycles;
			EndingHoldTimer = 0.0;
			PhaseBotTimer = 0.0;
			GM->RestartMissionFromOrbit(false);
		}
		break;

	case EFarsideMissionPhase::CrashRetry:
		GM->RestartMissionFromOrbit(true);
		PhaseBotTimer = 0.0;
		break;

	default:
		break;
	}
}

int32 UFarsideSoakTestSubsystem::CountWorldActors() const
{
	const UGameInstance* GI = GetGameInstance();
	UWorld* World = GI ? GI->GetWorld() : nullptr;
	if (!World)
	{
		return 0;
	}

	int32 Count = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		++Count;
	}
	return Count;
}

void UFarsideSoakTestSubsystem::SampleAndWriteTelemetry(bool bForceFinalSummary)
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	const FPlatformMemoryStats MemStats = FPlatformMemory::GetStats();
	const double UsedMB = static_cast<double>(MemStats.UsedPhysical) / (1024.0 * 1024.0);
	const double AvailMB = static_cast<double>(MemStats.AvailablePhysical) / (1024.0 * 1024.0);
	const int32 ActorCount = CountWorldActors();

	if (!bSteadyStateBaselineCaptured && ElapsedSoakSeconds >= 15.0 && ActorCount > 0)
	{
		// Capture steady-state memory baseline AFTER initial map & shader warmup completes
		// so memory_growth_mb accurately reflects runtime leak behavior rather than level load delta.
		InitialUsedPhysicalMB = UsedMB;
		bSteadyStateBaselineCaptured = true;
	}

	PeakUsedPhysicalMB = FMath::Max(PeakUsedPhysicalMB, UsedMB);
	LastUsedPhysicalMB = UsedMB;
	PeakActorCount = FMath::Max(PeakActorCount, ActorCount);

	++SampleCount;
	CumulativeFPS += static_cast<double>(RollingFPS);

	FFarsideSoakSample Sample;
	Sample.ElapsedSeconds = ElapsedSoakSeconds;
	Sample.RollingFPS = RollingFPS;
	Sample.FrameTimeMs = (RollingFPS > 0.1f) ? (1000.0f / RollingFPS) : 0.0f;
	Sample.UsedPhysicalMB = UsedMB;
	Sample.AvailablePhysicalMB = AvailMB;
	Sample.ActorCount = ActorCount;
	Sample.PhaseTransitionCount = GI ? GI->GetPhaseTransitionCount() : 0;
	Sample.SaveLoadPassCount = GI ? GI->GetSaveLoadPassCount() : 0;
	Sample.CurrentPhaseName = GI ? FarsideDriftHelpers::PhaseToString(GI->GetMissionPhase()) : TEXT("None");

	AppendTelemetryJsonLine(Sample);
	if (!bForceFinalSummary)
	{
		WriteSummaryJsonAtomic(TEXT("RUNNING"));
	}
}

void UFarsideSoakTestSubsystem::AppendTelemetryJsonLine(const FFarsideSoakSample& Sample)
{
	TSharedRef<FJsonObject> JsonObj = MakeShared<FJsonObject>();
	JsonObj->SetStringField(TEXT("timestamp_utc"), FDateTime::UtcNow().ToIso8601());
	JsonObj->SetNumberField(TEXT("elapsed_seconds"), Sample.ElapsedSeconds);
	JsonObj->SetNumberField(TEXT("rolling_fps"), Sample.RollingFPS);
	JsonObj->SetNumberField(TEXT("frame_time_ms"), Sample.FrameTimeMs);
	JsonObj->SetNumberField(TEXT("used_physical_mb"), Sample.UsedPhysicalMB);
	JsonObj->SetNumberField(TEXT("available_physical_mb"), Sample.AvailablePhysicalMB);
	JsonObj->SetNumberField(TEXT("actor_count"), Sample.ActorCount);
	JsonObj->SetNumberField(TEXT("phase_transition_count"), Sample.PhaseTransitionCount);
	JsonObj->SetNumberField(TEXT("save_load_pass_count"), Sample.SaveLoadPassCount);
	JsonObj->SetNumberField(TEXT("completed_cycles"), CompletedSoakCycles);
	JsonObj->SetStringField(TEXT("current_phase"), Sample.CurrentPhaseName);

	FString Line;
	TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer =
		TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Line);
	if (FJsonSerializer::Serialize(JsonObj, Writer))
	{
		Line += LINE_TERMINATOR;
		FFileHelper::SaveStringToFile(
			Line,
			*TelemetryJsonlPath,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
			&IFileManager::Get(),
			FILEWRITE_Append);
	}
}

void UFarsideSoakTestSubsystem::WriteSummaryJsonAtomic(const FString& StatusString)
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());

	TSharedRef<FJsonObject> SummaryObj = MakeShared<FJsonObject>();
	SummaryObj->SetStringField(TEXT("status"), StatusString);
	SummaryObj->SetStringField(TEXT("started_utc"), StartUtcIso);
	SummaryObj->SetStringField(TEXT("updated_utc"), FDateTime::UtcNow().ToIso8601());
	SummaryObj->SetNumberField(TEXT("target_seconds"), TargetSoakSeconds);
	SummaryObj->SetNumberField(TEXT("elapsed_seconds"), ElapsedSoakSeconds);
	SummaryObj->SetNumberField(TEXT("sample_count"), SampleCount);
	SummaryObj->SetNumberField(TEXT("avg_fps"), SampleCount > 0 ? (CumulativeFPS / static_cast<double>(SampleCount)) : static_cast<double>(RollingFPS));
	SummaryObj->SetNumberField(TEXT("min_fps"), MinObservedFPS < 9000.0f ? static_cast<double>(MinObservedFPS) : static_cast<double>(RollingFPS));
	SummaryObj->SetNumberField(TEXT("max_frame_time_ms"), static_cast<double>(MaxFrameTimeMs));
	SummaryObj->SetNumberField(TEXT("startup_used_physical_mb"), StartupUsedPhysicalMB);
	SummaryObj->SetNumberField(TEXT("initial_used_physical_mb"), InitialUsedPhysicalMB);
	SummaryObj->SetBoolField(TEXT("steady_state_baseline_captured"), bSteadyStateBaselineCaptured);
	SummaryObj->SetNumberField(TEXT("peak_used_physical_mb"), PeakUsedPhysicalMB);
	SummaryObj->SetNumberField(TEXT("final_used_physical_mb"), LastUsedPhysicalMB);
	SummaryObj->SetNumberField(TEXT("memory_growth_mb"), LastUsedPhysicalMB - InitialUsedPhysicalMB);
	SummaryObj->SetNumberField(TEXT("peak_actor_count"), PeakActorCount);
	SummaryObj->SetNumberField(TEXT("completed_cycles"), CompletedSoakCycles);
	SummaryObj->SetNumberField(TEXT("phase_transition_count"), GI ? GI->GetPhaseTransitionCount() : 0);
	SummaryObj->SetNumberField(TEXT("save_load_pass_count"), GI ? GI->GetSaveLoadPassCount() : 0);
	SummaryObj->SetNumberField(TEXT("verified_save_load_roundtrips"), VerifiedSaveLoadRoundTrips);
	SummaryObj->SetNumberField(TEXT("error_count"), ErrorCount);

	TArray<TSharedPtr<FJsonValue>> EndingsArray;
	for (EFarsideEndingType Ending : VerifiedEndings)
	{
		EndingsArray.Add(MakeShared<FJsonValueString>(FarsideDriftHelpers::EndingToString(Ending)));
	}
	SummaryObj->SetArrayField(TEXT("endings_verified"), EndingsArray);

	FString PrettyJson;
	TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer =
		TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&PrettyJson);
	if (FJsonSerializer::Serialize(SummaryObj, Writer))
	{
		const FString TempPath = SummaryJsonPath + TEXT(".tmp");
		if (FFileHelper::SaveStringToFile(PrettyJson, *TempPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			IFileManager::Get().Move(*SummaryJsonPath, *TempPath, true, true);
		}
	}
}

void UFarsideSoakTestSubsystem::MaybeCaptureNativePhaseScreenshot(EFarsideMissionPhase Phase)
{
	if (IsRunningDedicatedServer() || IsRunningCommandlet() || CompletedSoakCycles > 0)
	{
		return;
	}
	// Allow 1.5s inside each phase so camera/UI settle before grabbing the GPU frame
	if (ElapsedSoakSeconds < 2.0 || PhaseBotTimer < 1.2)
	{
		return;
	}
	const uint8 PhaseKey = static_cast<uint8>(Phase);
	if (CapturedPhaseScreenshots.Contains(PhaseKey) || FScreenshotRequest::IsScreenshotRequested())
	{
		return;
	}

	const FString PhaseName = FarsideDriftHelpers::PhaseToString(Phase);
	const FString OutFile = FPaths::Combine(ScreenshotOutputDir, FString::Printf(TEXT("ue_runtime_%02d_%s.png"), PhaseKey, *PhaseName));
	FScreenshotRequest::RequestScreenshot(OutFile, true, false);
	CapturedPhaseScreenshots.Add(PhaseKey);
	UE_LOG(LogFarsideDrift, Display, TEXT("[SOAK] Requested native UE 5.5 GPU screenshot: %s"), *OutFile);
}
