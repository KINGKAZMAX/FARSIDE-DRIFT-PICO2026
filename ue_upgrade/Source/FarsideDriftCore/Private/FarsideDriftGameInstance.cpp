// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#include "FarsideDriftGameInstance.h"
#include "FarsideDriftSaveGame.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"

void UFarsideDriftGameInstance::Init()
{
	Super::Init();

	SessionStartPlatformSeconds = FPlatformTime::Seconds();
	InitializeDefaultRelays();

	AppendMissionLog(TEXT("SYSTEM"), TEXT("FARSIDE DRIFT GameInstance initialized."));
	UE_LOG(LogFarsideDrift, Log, TEXT("UFarsideDriftGameInstance::Init complete. Initial phase: %s"),
		*FarsideDriftHelpers::PhaseToString(CurrentPhase));
}

void UFarsideDriftGameInstance::Shutdown()
{
	UE_LOG(LogFarsideDrift, Log, TEXT("UFarsideDriftGameInstance::Shutdown (Cycles=%d, Transitions=%d, SaveLoadPasses=%d)."),
		CompletedCycles, PhaseTransitionCount, SaveLoadPassCount);
	Super::Shutdown();
}

void UFarsideDriftGameInstance::InitializeDefaultRelays()
{
	RelayStates.Reset();
	RelayStates.Add(FName(FarsideConstants::RelayIdAlpha), EFarsideRelayState::Offline);
	RelayStates.Add(FName(FarsideConstants::RelayIdBeta), EFarsideRelayState::Offline);
	RelayStates.Add(FName(FarsideConstants::RelayIdGamma), EFarsideRelayState::Offline);
}

void UFarsideDriftGameInstance::SetMissionPhase(EFarsideMissionPhase NewPhase, const FString& Reason)
{
	if (NewPhase == CurrentPhase)
	{
		return;
	}

	const EFarsideMissionPhase PreviousPhase = CurrentPhase;
	CurrentPhase = NewPhase;
	++PhaseTransitionCount;

	const FString LogMsg = Reason.IsEmpty()
		? FString::Printf(TEXT("Phase %s -> %s"),
			*FarsideDriftHelpers::PhaseToString(PreviousPhase),
			*FarsideDriftHelpers::PhaseToString(NewPhase))
		: FString::Printf(TEXT("Phase %s -> %s (%s)"),
			*FarsideDriftHelpers::PhaseToString(PreviousPhase),
			*FarsideDriftHelpers::PhaseToString(NewPhase),
			*Reason);

	AppendMissionLog(TEXT("PHASE"), LogMsg);
	UE_LOG(LogFarsideDrift, Log, TEXT("[Mission] %s"), *LogMsg);

	OnMissionPhaseChanged.Broadcast(NewPhase, PreviousPhase);
}

void UFarsideDriftGameInstance::UpdateRelayState(FName RelayId, EFarsideRelayState NewState)
{
	if (RelayId.IsNone())
	{
		return;
	}

	EFarsideRelayState& StoredState = RelayStates.FindOrAdd(RelayId);
	if (StoredState == NewState)
	{
		return;
	}

	StoredState = NewState;
	const int32 OnlineCount = GetOnlineRelayCount();
	const int32 TotalCount = FMath::Max(RelayStates.Num(), FarsideConstants::RequiredRelayCount);

	AppendMissionLog(TEXT("RELAY"), FString::Printf(TEXT("%s -> %s (%d/%d online)"),
		*RelayId.ToString(),
		*FarsideDriftHelpers::RelayStateToString(NewState),
		OnlineCount,
		TotalCount));

	OnRelayStateUpdated.Broadcast(RelayId, NewState, OnlineCount, TotalCount);

	// Automatically drive phase progression as relays are worked on and brought online.
	if (NewState == EFarsideRelayState::Aligning && CurrentPhase == EFarsideMissionPhase::LunarEVA)
	{
		SetMissionPhase(EFarsideMissionPhase::RelayRepair, TEXT("First farside relay alignment started"));
	}
	else if (NewState == EFarsideRelayState::Online)
	{
		if (AreAllRelaysOnline() &&
			(CurrentPhase == EFarsideMissionPhase::LunarEVA || CurrentPhase == EFarsideMissionPhase::RelayRepair))
		{
			SetMissionPhase(EFarsideMissionPhase::SpaceMailboxDispatch, TEXT("All 3 farside relay beacons locked onto L2 halo"));
		}
		else if (CurrentPhase == EFarsideMissionPhase::LunarEVA)
		{
			SetMissionPhase(EFarsideMissionPhase::RelayRepair, TEXT("Relay beacon brought online"));
		}
	}
}

EFarsideRelayState UFarsideDriftGameInstance::GetRelayState(FName RelayId) const
{
	if (const EFarsideRelayState* Found = RelayStates.Find(RelayId))
	{
		return *Found;
	}
	return EFarsideRelayState::Offline;
}

int32 UFarsideDriftGameInstance::GetOnlineRelayCount() const
{
	int32 Count = 0;
	for (const TPair<FName, EFarsideRelayState>& Pair : RelayStates)
	{
		if (Pair.Value == EFarsideRelayState::Online)
		{
			++Count;
		}
	}
	return Count;
}

bool UFarsideDriftGameInstance::AreAllRelaysOnline() const
{
	return GetOnlineRelayCount() >= FarsideConstants::RequiredRelayCount;
}

bool UFarsideDriftGameInstance::CollectEvidence(FName EvidenceId, const FString& Description)
{
	if (EvidenceId.IsNone() || CollectedEvidenceIds.Contains(EvidenceId))
	{
		return false;
	}

	CollectedEvidenceIds.Add(EvidenceId);
	AppendMissionLog(TEXT("EVIDENCE"), FString::Printf(TEXT("Archived %s: %s (%d collected)"),
		*EvidenceId.ToString(), *Description, CollectedEvidenceIds.Num()));

	OnEvidenceCollected.Broadcast(EvidenceId, CollectedEvidenceIds.Num());
	return true;
}

void UFarsideDriftGameInstance::SelectEvidencePacket(EFarsideEvidencePacket Packet)
{
	if (Packet == EFarsideEvidencePacket::None)
	{
		return;
	}

	SelectedEvidencePacket = Packet;
	AppendMissionLog(TEXT("MAILBOX"), FString::Printf(TEXT("Selected transmission packet: %s"),
		*FarsideDriftHelpers::EvidencePacketToString(Packet)));
}

bool UFarsideDriftGameInstance::SubmitMailboxTransmission(EFarsideEvidencePacket Packet)
{
	if (!AreAllRelaysOnline())
	{
		AppendMissionLog(TEXT("MAILBOX"), TEXT("Transmission blocked: Farside blackout active until all 3 relays are online."));
		return false;
	}

	if (Packet != EFarsideEvidencePacket::None)
	{
		SelectedEvidencePacket = Packet;
	}
	else if (SelectedEvidencePacket == EFarsideEvidencePacket::None)
	{
		SelectedEvidencePacket = EFarsideEvidencePacket::SeismicCoreLog;
	}

	bTransmissionSent = true;
	bEarthReplyReceived = false;

	if (CurrentPhase != EFarsideMissionPhase::SpaceMailboxDispatch)
	{
		SetMissionPhase(EFarsideMissionPhase::SpaceMailboxDispatch, TEXT("Space Mailbox uplink initiated"));
	}

	AppendMissionLog(TEXT("MAILBOX"), FString::Printf(TEXT("Dispatched %s via L2 Halo Relay (%.1fs light-delay bounce)."),
		*FarsideDriftHelpers::EvidencePacketToString(SelectedEvidencePacket),
		FarsideConstants::MailboxLightDelaySeconds));

	return true;
}

FFarsideMailboxLetter UFarsideDriftGameInstance::CompleteEarthReplyDelivery()
{
	if (SelectedEvidencePacket == EFarsideEvidencePacket::None)
	{
		SelectedEvidencePacket = EFarsideEvidencePacket::SeismicCoreLog;
	}

	LatestEarthReply = FarsideDriftHelpers::BuildEarthReplyLetter(SelectedEvidencePacket);
	bTransmissionSent = true;
	bEarthReplyReceived = true;

	SetMissionPhase(EFarsideMissionPhase::EarthReplyReceived, LatestEarthReply.SubjectLine);
	AppendMissionLog(TEXT("EARTH"), FString::Printf(TEXT("Reply from %s: %s"),
		*LatestEarthReply.SenderTitle, *LatestEarthReply.SubjectLine));

	OnMailboxReplyReceived.Broadcast(LatestEarthReply);
	return LatestEarthReply;
}

void UFarsideDriftGameInstance::CommitEndingChoice(EFarsideEndingType Ending)
{
	if (Ending == EFarsideEndingType::None)
	{
		Ending = FarsideDriftHelpers::PacketToEnding(SelectedEvidencePacket);
		if (Ending == EFarsideEndingType::None)
		{
			Ending = EFarsideEndingType::ReturnBurn;
		}
	}

	UnlockedEnding = Ending;
	AllDiscoveredEndings.AddUnique(Ending);
	++CompletedCycles;

	SetMissionPhase(FarsideDriftHelpers::EndingToPhase(Ending), FarsideDriftHelpers::EndingToString(Ending));
	SaveMissionAtomic();
}

void UFarsideDriftGameInstance::TriggerCrashAndPrepareRetry(float ImpactSpeedMPS)
{
	++CrashCount;
	SetMissionPhase(EFarsideMissionPhase::CrashRetry,
		FString::Printf(TEXT("Hard lunar impact at %.2f m/s (safe limit %.1f m/s)"),
			ImpactSpeedMPS, FarsideConstants::SafeTouchdownMaxSpeedMPS));
}

void UFarsideDriftGameInstance::ResetForNewMission(bool bPreserveDiscoveredEndings)
{
	if (!bPreserveDiscoveredEndings)
	{
		AllDiscoveredEndings.Reset();
		CompletedCycles = 0;
		CrashCount = 0;
	}

	InitializeDefaultRelays();
	CollectedEvidenceIds.Reset();
	SelectedEvidencePacket = EFarsideEvidencePacket::SeismicCoreLog;
	bTransmissionSent = false;
	bEarthReplyReceived = false;
	LatestEarthReply = FFarsideMailboxLetter();
	UnlockedEnding = EFarsideEndingType::None;
	FuelRemainingPct = 100.0f;
	bPlayerInEVA = false;

	SetMissionPhase(EFarsideMissionPhase::OrbitalWake, TEXT("Mission reset for orbital approach"));
}

bool UFarsideDriftGameInstance::SaveMissionAtomic()
{
	UFarsideDriftSaveGame* SaveObj = Cast<UFarsideDriftSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UFarsideDriftSaveGame::StaticClass()));
	if (!SaveObj)
	{
		UE_LOG(LogFarsideDrift, Error, TEXT("SaveMissionAtomic failed: Could not create UFarsideDriftSaveGame."));
		OnSaveLoadCompleted.Broadcast(true, false);
		return false;
	}

	SaveObj->SaveSlotName = FarsideConstants::DefaultSaveSlot;
	SaveObj->CurrentPhase = CurrentPhase;
	SaveObj->RelayStates = RelayStates;
	SaveObj->CollectedEvidenceIds = CollectedEvidenceIds;
	SaveObj->SelectedEvidencePacket = SelectedEvidencePacket;
	SaveObj->bTransmissionSent = bTransmissionSent;
	SaveObj->bEarthReplyReceived = bEarthReplyReceived;
	SaveObj->UnlockedEnding = UnlockedEnding;
	SaveObj->AllDiscoveredEndings = AllDiscoveredEndings;
	SaveObj->CompletedCycles = CompletedCycles;
	SaveObj->CrashCount = CrashCount;
	SaveObj->FuelRemainingPct = FuelRemainingPct;
	SaveObj->SavedShipLocation = SavedShipLocation;
	SaveObj->SavedShipRotation = SavedShipRotation;
	SaveObj->SavedEVALocation = SavedEVALocation;
	SaveObj->bPlayerInEVA = bPlayerInEVA;
	SaveObj->TurnMode = TurnMode;
	SaveObj->SnapTurnDegrees = SnapTurnDegrees;
	SaveObj->bComfortVignetteEnabled = bComfortVignetteEnabled;
	SaveObj->MissionLog = MissionLog;
	SaveObj->RefreshIntegrityChecksum();

	TArray<uint8> SerializedBytes;
	if (!UGameplayStatics::SaveGameToMemory(SaveObj, SerializedBytes) || SerializedBytes.Num() == 0)
	{
		UE_LOG(LogFarsideDrift, Error, TEXT("SaveMissionAtomic failed: SaveGameToMemory produced empty buffer."));
		OnSaveLoadCompleted.Broadcast(true, false);
		return false;
	}

	// Step 1: Write staging temp slot and verify integrity readback before touching primary slot.
	if (!UGameplayStatics::SaveDataToSlot(SerializedBytes, FarsideConstants::TempSaveSlot, FarsideConstants::DefaultUserIndex))
	{
		UE_LOG(LogFarsideDrift, Error, TEXT("SaveMissionAtomic failed: Could not write temp staging slot."));
		OnSaveLoadCompleted.Broadcast(true, false);
		return false;
	}

	UFarsideDriftSaveGame* VerifiedTemp = nullptr;
	if (!TryLoadValidatedSlot(FarsideConstants::TempSaveSlot, VerifiedTemp))
	{
		UE_LOG(LogFarsideDrift, Error, TEXT("SaveMissionAtomic failed: Temp staging readback failed checksum verification."));
		UGameplayStatics::DeleteGameInSlot(FarsideConstants::TempSaveSlot, FarsideConstants::DefaultUserIndex);
		OnSaveLoadCompleted.Broadcast(true, false);
		return false;
	}

	// Step 2: Preserve last known good primary into backup slot if present.
	TArray<uint8> ExistingPrimaryBytes;
	if (UGameplayStatics::DoesSaveGameExist(FarsideConstants::DefaultSaveSlot, FarsideConstants::DefaultUserIndex) &&
		UGameplayStatics::LoadDataFromSlot(ExistingPrimaryBytes, FarsideConstants::DefaultSaveSlot, FarsideConstants::DefaultUserIndex) &&
		ExistingPrimaryBytes.Num() > 0)
	{
		UGameplayStatics::SaveDataToSlot(ExistingPrimaryBytes, FarsideConstants::BackupSaveSlot, FarsideConstants::DefaultUserIndex);
	}

	// Step 3: Commit verified bytes to primary slot and verify commit.
	const bool bCommittedPrimary = UGameplayStatics::SaveDataToSlot(
		SerializedBytes, FarsideConstants::DefaultSaveSlot, FarsideConstants::DefaultUserIndex);

	UFarsideDriftSaveGame* VerifiedPrimary = nullptr;
	const bool bVerifiedPrimary = bCommittedPrimary && TryLoadValidatedSlot(FarsideConstants::DefaultSaveSlot, VerifiedPrimary);

	if (bVerifiedPrimary)
	{
		// Mirror verified latest snapshot into backup slot as well.
		UGameplayStatics::SaveDataToSlot(SerializedBytes, FarsideConstants::BackupSaveSlot, FarsideConstants::DefaultUserIndex);
		++SaveLoadPassCount;
		AppendMissionLog(TEXT("SAVE"), FString::Printf(TEXT("Atomic save verified [%s] (%d bytes, CRC32=%u)."),
			FarsideConstants::DefaultSaveSlot, SerializedBytes.Num(), SaveObj->IntegrityChecksum));
	}
	else
	{
		UE_LOG(LogFarsideDrift, Error, TEXT("SaveMissionAtomic failed primary verification; backup slot preserved."));
	}

	// Step 4: Clean up temp staging slot.
	UGameplayStatics::DeleteGameInSlot(FarsideConstants::TempSaveSlot, FarsideConstants::DefaultUserIndex);

	OnSaveLoadCompleted.Broadcast(true, bVerifiedPrimary);
	return bVerifiedPrimary;
}

bool UFarsideDriftGameInstance::LoadMissionAtomic()
{
	UFarsideDriftSaveGame* LoadedObj = nullptr;
	bool bUsedBackup = false;

	if (!TryLoadValidatedSlot(FarsideConstants::DefaultSaveSlot, LoadedObj))
	{
		UE_LOG(LogFarsideDrift, Warning, TEXT("Primary save slot invalid or missing; attempting backup recovery."));
		if (!TryLoadValidatedSlot(FarsideConstants::BackupSaveSlot, LoadedObj))
		{
			UE_LOG(LogFarsideDrift, Warning, TEXT("No valid save slot found in primary or backup."));
			OnSaveLoadCompleted.Broadcast(false, false);
			return false;
		}
		bUsedBackup = true;
	}

	const EFarsideMissionPhase PreviousPhase = CurrentPhase;
	ApplySaveObject(LoadedObj);
	++SaveLoadPassCount;

	AppendMissionLog(TEXT("LOAD"), FString::Printf(TEXT("Atomic load verified from %s (Phase=%s, Relays=%d/3, CRC32=%u)."),
		bUsedBackup ? FarsideConstants::BackupSaveSlot : FarsideConstants::DefaultSaveSlot,
		*FarsideDriftHelpers::PhaseToString(CurrentPhase),
		GetOnlineRelayCount(),
		LoadedObj->IntegrityChecksum));

	if (CurrentPhase != PreviousPhase)
	{
		OnMissionPhaseChanged.Broadcast(CurrentPhase, PreviousPhase);
	}

	OnSaveLoadCompleted.Broadcast(false, true);
	return true;
}

bool UFarsideDriftGameInstance::HasValidSaveSlot() const
{
	UFarsideDriftSaveGame* Dummy = nullptr;
	return TryLoadValidatedSlot(FarsideConstants::DefaultSaveSlot, Dummy)
		|| TryLoadValidatedSlot(FarsideConstants::BackupSaveSlot, Dummy);
}

bool UFarsideDriftGameInstance::TryLoadValidatedSlot(const FString& SlotName, UFarsideDriftSaveGame*& OutSaveGame) const
{
	OutSaveGame = nullptr;
	if (!UGameplayStatics::DoesSaveGameExist(SlotName, FarsideConstants::DefaultUserIndex))
	{
		return false;
	}

	TArray<uint8> LoadedBytes;
	if (!UGameplayStatics::LoadDataFromSlot(LoadedBytes, SlotName, FarsideConstants::DefaultUserIndex) || LoadedBytes.Num() == 0)
	{
		return false;
	}

	UFarsideDriftSaveGame* Candidate = Cast<UFarsideDriftSaveGame>(UGameplayStatics::LoadGameFromMemory(LoadedBytes));
	if (!Candidate || !Candidate->ValidateIntegrity())
	{
		return false;
	}

	OutSaveGame = Candidate;
	return true;
}

void UFarsideDriftGameInstance::ApplySaveObject(const UFarsideDriftSaveGame* SaveObj)
{
	if (!SaveObj)
	{
		return;
	}

	CurrentPhase = SaveObj->CurrentPhase;
	RelayStates = SaveObj->RelayStates;
	if (RelayStates.Num() == 0)
	{
		InitializeDefaultRelays();
	}

	CollectedEvidenceIds = SaveObj->CollectedEvidenceIds;
	SelectedEvidencePacket = SaveObj->SelectedEvidencePacket;
	bTransmissionSent = SaveObj->bTransmissionSent;
	bEarthReplyReceived = SaveObj->bEarthReplyReceived;
	LatestEarthReply = bEarthReplyReceived
		? FarsideDriftHelpers::BuildEarthReplyLetter(SelectedEvidencePacket)
		: FFarsideMailboxLetter();

	UnlockedEnding = SaveObj->UnlockedEnding;
	AllDiscoveredEndings = SaveObj->AllDiscoveredEndings;
	CompletedCycles = SaveObj->CompletedCycles;
	CrashCount = SaveObj->CrashCount;
	FuelRemainingPct = SaveObj->FuelRemainingPct;
	SavedShipLocation = SaveObj->SavedShipLocation;
	SavedShipRotation = SaveObj->SavedShipRotation;
	SavedEVALocation = SaveObj->SavedEVALocation;
	bPlayerInEVA = SaveObj->bPlayerInEVA;
	TurnMode = SaveObj->TurnMode;
	SnapTurnDegrees = SaveObj->SnapTurnDegrees;
	bComfortVignetteEnabled = SaveObj->bComfortVignetteEnabled;
	MissionLog = SaveObj->MissionLog;
}

void UFarsideDriftGameInstance::UpdateSavedShipTransform(const FVector& Location, const FRotator& Rotation)
{
	SavedShipLocation = Location;
	SavedShipRotation = Rotation;
}

void UFarsideDriftGameInstance::UpdateSavedEVATransform(const FVector& Location, bool bInEVA)
{
	SavedEVALocation = Location;
	bPlayerInEVA = bInEVA;
}

void UFarsideDriftGameInstance::SetTurnMode(EFarsideTurnMode NewTurnMode)
{
	TurnMode = NewTurnMode;
	AppendMissionLog(TEXT("COMFORT"), NewTurnMode == EFarsideTurnMode::SnapTurn
		? TEXT("Turn mode set to Snap Turn.")
		: TEXT("Turn mode set to Smooth Turn."));
}

void UFarsideDriftGameInstance::SetSnapTurnDegrees(float NewDegrees)
{
	SnapTurnDegrees = FMath::Clamp(NewDegrees, 15.0f, 60.0f);
}

void UFarsideDriftGameInstance::SetComfortVignetteEnabled(bool bEnabled)
{
	bComfortVignetteEnabled = bEnabled;
	AppendMissionLog(TEXT("COMFORT"), bEnabled ? TEXT("Comfort Vignette ENABLED.") : TEXT("Comfort Vignette DISABLED."));
}

void UFarsideDriftGameInstance::AppendMissionLog(const FString& Category, const FString& Message)
{
	FFarsideMissionLogEntry Entry;
	Entry.TimestampSeconds = FMath::Max(0.0, FPlatformTime::Seconds() - SessionStartPlatformSeconds);
	Entry.Phase = CurrentPhase;
	Entry.Category = Category;
	Entry.Message = Message;

	MissionLog.Add(Entry);
	if (MissionLog.Num() > FarsideConstants::MaxMissionLogEntries)
	{
		const int32 Excess = MissionLog.Num() - FarsideConstants::MaxMissionLogEntries;
		MissionLog.RemoveAt(0, Excess, EAllowShrinking::No);
	}
}
