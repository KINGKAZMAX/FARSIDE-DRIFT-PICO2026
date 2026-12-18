// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#include "FarsideDriftGameMode.h"
#include "FarsideCockpitPawn.h"
#include "FarsideDriftGameInstance.h"
#include "FarsideEVACharacter.h"
#include "FarsideRelayBeacon.h"
#include "FarsideSpaceMailbox.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

AFarsideDriftGameMode::AFarsideDriftGameMode()
{
	DefaultPawnClass = AFarsideCockpitPawn::StaticClass();
	EVACharacterClass = AFarsideEVACharacter::StaticClass();
	RelayBeaconClass = AFarsideRelayBeacon::StaticClass();
	SpaceMailboxClass = AFarsideSpaceMailbox::StaticClass();
}

void AFarsideDriftGameMode::BeginPlay()
{
	Super::BeginPlay();

	ResolveLandingZoneAnchor();
	EnsureMissionActorsInWorld();
	ConfigureActiveCockpitForOrbit();

	UE_LOG(LogFarsideDrift, Log, TEXT("AFarsideDriftGameMode ready. LZ=(%.1f, %.1f, %.1f), Relays=%d, Mailbox=%s"),
		LandingZoneCenter.X, LandingZoneCenter.Y, LandingZoneCenter.Z,
		RelayBeacons.Num(),
		SpaceMailboxActor ? TEXT("Valid") : TEXT("Missing"));
}

void AFarsideDriftGameMode::ResolveLandingZoneAnchor()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FVector AnchorXY = FVector::ZeroVector;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		AnchorXY = It->GetActorLocation();
		break;
	}

	// Probe lunar terrain below anchor so SpaceVR.umap / Moon.umap surface height is automatically honored.
	// Ignore all Pawns / Mission actors so an auto-spawned CockpitPawn at PlayerStart is NEVER hit by the ground probe.
	FHitResult SurfaceHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(FarsideResolveLZ), false);
	for (TActorIterator<APawn> It(World); It; ++It) { Params.AddIgnoredActor(*It); }
	for (TActorIterator<AFarsideRelayBeacon> It(World); It; ++It) { Params.AddIgnoredActor(*It); }
	for (TActorIterator<AFarsideSpaceMailbox> It(World); It; ++It) { Params.AddIgnoredActor(*It); }

	const FVector TraceStart(AnchorXY.X, AnchorXY.Y, AnchorXY.Z + 5000.0f);
	const FVector TraceEnd(AnchorXY.X, AnchorXY.Y, AnchorXY.Z - 20000.0f);
	const FCollisionObjectQueryParams StaticObjParams(ECC_WorldStatic);

	if (World->LineTraceSingleByObjectType(SurfaceHit, TraceStart, TraceEnd, StaticObjParams, Params) ||
		World->LineTraceSingleByChannel(SurfaceHit, TraceStart, TraceEnd, ECC_Visibility, Params))
	{
		LandingZoneCenter = SurfaceHit.ImpactPoint;
	}
	else
	{
		// Empty map fallback: create a dark lunar regolith landing surface so flight & 1/6G EVA are 100% playable anywhere.
		LandingZoneCenter = FVector(AnchorXY.X, AnchorXY.Y, 0.0f);

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		FallbackLunarGroundActor = World->SpawnActor<AStaticMeshActor>(
			AStaticMeshActor::StaticClass(),
			FVector(LandingZoneCenter.X, LandingZoneCenter.Y, LandingZoneCenter.Z - 50.0f),
			FRotator::ZeroRotator,
			SpawnParams);

		if (FallbackLunarGroundActor && FallbackLunarGroundActor->GetStaticMeshComponent())
		{
			FallbackLunarGroundActor->SetMobility(EComponentMobility::Movable);
			if (UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
			{
				FallbackLunarGroundActor->GetStaticMeshComponent()->SetStaticMesh(CubeMesh);
				FallbackLunarGroundActor->SetActorScale3D(FVector(240.0f, 240.0f, 1.0f));
			}
			if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
			{
				if (UMaterialInstanceDynamic* MID = FallbackLunarGroundActor->GetStaticMeshComponent()->CreateAndSetMaterialInstanceDynamicFromMaterial(0, BaseMat))
				{
					MID->SetVectorParameterValue(FName(TEXT("Color")), FLinearColor(0.12f, 0.12f, 0.13f));
				}
			}
			FallbackLunarGroundActor->SetMobility(EComponentMobility::Static);
		}
	}

	OrbitalSpawnLocation = LandingZoneCenter + FVector(-1400.0f, 350.0f, OrbitalApproachAltitudeCm);
	const FVector AimVec = (LandingZoneCenter - OrbitalSpawnLocation).GetSafeNormal();
	OrbitalSpawnRotation = AimVec.Rotation();
	OrbitalSpawnRotation.Pitch = FMath::Clamp(OrbitalSpawnRotation.Pitch, -24.0f, -6.0f);
	OrbitalSpawnRotation.Roll = 0.0f;
}

FVector AFarsideDriftGameMode::ProjectToLunarSurface(const FVector& TargetXY, float FallbackZ) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return FVector(TargetXY.X, TargetXY.Y, FallbackZ);
	}

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(FarsideSurfaceProject), false);
	for (TActorIterator<APawn> It(World); It; ++It) { Params.AddIgnoredActor(*It); }
	for (TActorIterator<AFarsideRelayBeacon> It(World); It; ++It) { Params.AddIgnoredActor(*It); }
	for (TActorIterator<AFarsideSpaceMailbox> It(World); It; ++It) { Params.AddIgnoredActor(*It); }

	const FVector Start(TargetXY.X, TargetXY.Y, FallbackZ + 4000.0f);
	const FVector End(TargetXY.X, TargetXY.Y, FallbackZ - 8000.0f);
	const FCollisionObjectQueryParams StaticObjParams(ECC_WorldStatic);

	if (World->LineTraceSingleByObjectType(Hit, Start, End, StaticObjParams, Params) ||
		World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return Hit.ImpactPoint;
	}
	return FVector(TargetXY.X, TargetXY.Y, FallbackZ);
}

void AFarsideDriftGameMode::EnsureMissionActorsInWorld()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Collect any designer-placed Relay Beacons first
	RelayBeacons.Reset();
	for (TActorIterator<AFarsideRelayBeacon> It(World); It; ++It)
	{
		RelayBeacons.Add(*It);
	}

	struct FRelayBlueprintSpec
	{
		const TCHAR* Id;
		const TCHAR* DisplayName;
		const TCHAR* EvidenceId;
		const TCHAR* EvidenceDesc;
		FVector Offset;
		float BaseFreqHz;
	};

	const FRelayBlueprintSpec Specs[3] =
	{
		{
			FarsideConstants::RelayIdAlpha,
			TEXT("ALPHA RIDGE RELAY"),
			TEXT("EVIDENCE_SEISMIC_ALPHA"),
			TEXT("Deep farside seismic telemetry indicating stable ascent pad"),
			FVector(950.0f, -720.0f, 0.0f),
			220.0f
		},
		{
			FarsideConstants::RelayIdBeta,
			TEXT("SHACKLETON CRATER RELAY"),
			TEXT("EVIDENCE_OUTPOST_BETA"),
			TEXT("Lunar outpost oxygen scrubber & quiet-zone radio log"),
			FVector(1420.0f, 640.0f, 0.0f),
			262.0f
		},
		{
			FarsideConstants::RelayIdGamma,
			TEXT("FARSIDE DISH GAMMA"),
			TEXT("EVIDENCE_BLACKBOX_GAMMA"),
			TEXT("Orbital transfer black-box anomaly & distress vector"),
			FVector(-520.0f, 960.0f, 0.0f),
			311.0f
		}
	};

	TSubclassOf<AFarsideRelayBeacon> BeaconClassToSpawn = RelayBeaconClass
		? RelayBeaconClass
		: TSubclassOf<AFarsideRelayBeacon>(AFarsideRelayBeacon::StaticClass());

	for (const FRelayBlueprintSpec& Spec : Specs)
	{
		bool bAlreadyPresent = false;
		for (AFarsideRelayBeacon* Existing : RelayBeacons)
		{
			if (Existing && Existing->GetRelayId() == FName(Spec.Id))
			{
				bAlreadyPresent = true;
				break;
			}
		}

		if (!bAlreadyPresent)
		{
			const FVector SpawnLoc = ProjectToLunarSurface(LandingZoneCenter + Spec.Offset, LandingZoneCenter.Z);
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

			if (AFarsideRelayBeacon* NewBeacon = World->SpawnActor<AFarsideRelayBeacon>(BeaconClassToSpawn, SpawnLoc, FRotator::ZeroRotator, SpawnParams))
			{
				NewBeacon->BaseHarmonicFrequencyHz = Spec.BaseFreqHz;
				NewBeacon->ConfigureRelay(FName(Spec.Id), Spec.DisplayName, FName(Spec.EvidenceId), Spec.EvidenceDesc);
				RelayBeacons.Add(NewBeacon);
			}
		}
	}

	// Discover or spawn the iconic Space Mailbox terminal
	SpaceMailboxActor = nullptr;
	for (TActorIterator<AFarsideSpaceMailbox> It(World); It; ++It)
	{
		SpaceMailboxActor = *It;
		break;
	}

	if (!SpaceMailboxActor)
	{
		TSubclassOf<AFarsideSpaceMailbox> MailboxClassToSpawn = SpaceMailboxClass
			? SpaceMailboxClass
			: TSubclassOf<AFarsideSpaceMailbox>(AFarsideSpaceMailbox::StaticClass());

		const FVector MailboxLoc = ProjectToLunarSurface(LandingZoneCenter + FVector(560.0f, -120.0f, 0.0f), LandingZoneCenter.Z);
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		SpaceMailboxActor = World->SpawnActor<AFarsideSpaceMailbox>(MailboxClassToSpawn, MailboxLoc, FRotator::ZeroRotator, SpawnParams);
	}
}

void AFarsideDriftGameMode::ConfigureActiveCockpitForOrbit()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	APawn* LegacyPawn = nullptr;
	if (PC)
	{
		ActiveCockpitPawn = Cast<AFarsideCockpitPawn>(PC->GetPawn());
		if (!ActiveCockpitPawn && PC->GetPawn())
		{
			LegacyPawn = PC->GetPawn();
		}
	}

	if (!ActiveCockpitPawn)
	{
		for (TActorIterator<AFarsideCockpitPawn> It(World); It; ++It)
		{
			ActiveCockpitPawn = *It;
			break;
		}
	}

	if (!ActiveCockpitPawn)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		UClass* CockpitClass = (DefaultPawnClass && DefaultPawnClass->IsChildOf(AFarsideCockpitPawn::StaticClass()))
			? DefaultPawnClass.Get()
			: AFarsideCockpitPawn::StaticClass();
		ActiveCockpitPawn = World->SpawnActor<AFarsideCockpitPawn>(
			CockpitClass,
			OrbitalSpawnLocation,
			OrbitalSpawnRotation,
			SpawnParams);
	}

	if (ActiveCockpitPawn)
	{
		ActiveCockpitPawn->SetLandingZone(LandingZoneCenter, LandingZoneRadiusCm);
		ActiveCockpitPawn->ResetToOrbitalApproach(OrbitalSpawnLocation, OrbitalSpawnRotation);

		if (PC && PC->GetPawn() != ActiveCockpitPawn)
		{
			PC->Possess(ActiveCockpitPawn);
		}
		if (LegacyPawn && LegacyPawn != ActiveCockpitPawn && LegacyPawn != ActiveEVACharacter)
		{
			LegacyPawn->SetActorHiddenInGame(true);
			LegacyPawn->SetActorEnableCollision(false);
			LegacyPawn->SetActorTickEnabled(false);
		}
	}
}

bool AFarsideDriftGameMode::TransitionCockpitToEVA(AFarsideCockpitPawn* CockpitPawn)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	if (CockpitPawn)
	{
		ActiveCockpitPawn = CockpitPawn;
	}
	if (!ActiveCockpitPawn)
	{
		return false;
	}

	APlayerController* PC = Cast<APlayerController>(ActiveCockpitPawn->GetController());
	if (!PC)
	{
		PC = UGameplayStatics::GetPlayerController(World, 0);
	}
	if (!PC)
	{
		return false;
	}

	const FVector RawExit = ActiveCockpitPawn->GetAirlockExitWorldLocation();
	const FVector SurfaceExit = ProjectToLunarSurface(RawExit, LandingZoneCenter.Z) + FVector(0.0f, 0.0f, 96.0f);

	if (!ActiveEVACharacter)
	{
		TSubclassOf<AFarsideEVACharacter> ClassToSpawn = EVACharacterClass
			? EVACharacterClass
			: TSubclassOf<AFarsideEVACharacter>(AFarsideEVACharacter::StaticClass());

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		ActiveEVACharacter = World->SpawnActor<AFarsideEVACharacter>(ClassToSpawn, SurfaceExit, ActiveCockpitPawn->GetActorRotation(), SpawnParams);
	}
	else
	{
		ActiveEVACharacter->SetActorHiddenInGame(false);
		ActiveEVACharacter->SetActorEnableCollision(true);
		ActiveEVACharacter->SetActorLocationAndRotation(SurfaceExit, ActiveCockpitPawn->GetActorRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	}

	if (!ActiveEVACharacter)
	{
		return false;
	}

	ActiveEVACharacter->SetSourceCockpit(ActiveCockpitPawn);
	PC->Possess(ActiveEVACharacter);

	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		GI->UpdateSavedEVATransform(SurfaceExit, true);
		const EFarsideMissionPhase Current = GI->GetMissionPhase();
		if (Current == EFarsideMissionPhase::OrbitalWake ||
			Current == EFarsideMissionPhase::DriftBlackout ||
			Current == EFarsideMissionPhase::ManualLanding)
		{
			GI->SetMissionPhase(EFarsideMissionPhase::LunarEVA, TEXT("Disembarked spacecraft onto 1/6G lunar surface"));
		}
	}

	return true;
}

bool AFarsideDriftGameMode::TransitionEVAToCockpit(AFarsideEVACharacter* EVACharacter)
{
	UWorld* World = GetWorld();
	if (!World || !ActiveCockpitPawn)
	{
		return false;
	}

	if (EVACharacter)
	{
		ActiveEVACharacter = EVACharacter;
	}

	APlayerController* PC = ActiveEVACharacter
		? Cast<APlayerController>(ActiveEVACharacter->GetController())
		: UGameplayStatics::GetPlayerController(World, 0);
	if (!PC)
	{
		return false;
	}

	PC->Possess(ActiveCockpitPawn);

	if (ActiveEVACharacter)
	{
		ActiveEVACharacter->SetActorHiddenInGame(true);
		ActiveEVACharacter->SetActorEnableCollision(false);
	}

	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		GI->UpdateSavedEVATransform(ActiveCockpitPawn->GetAirlockExitWorldLocation(), false);
		GI->AppendMissionLog(TEXT("EVA"), TEXT("Re-boarded spacecraft cockpit."));
	}

	return true;
}

void AFarsideDriftGameMode::RestartMissionFromOrbit(bool bFromCrashRetry)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		GI->ResetForNewMission(true);
		if (bFromCrashRetry)
		{
			GI->AppendMissionLog(TEXT("RETRY"), TEXT("Recovered from hull breach; re-entering lunar farside approach."));
		}
	}

	for (AFarsideRelayBeacon* Beacon : RelayBeacons)
	{
		if (Beacon)
		{
			Beacon->ResetBeacon();
		}
	}

	if (SpaceMailboxActor)
	{
		SpaceMailboxActor->ResetMailbox();
	}

	if (ActiveEVACharacter)
	{
		ActiveEVACharacter->SetActorHiddenInGame(true);
		ActiveEVACharacter->SetActorEnableCollision(false);
	}

	if (ActiveCockpitPawn)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
		{
			if (PC->GetPawn() != ActiveCockpitPawn)
			{
				PC->Possess(ActiveCockpitPawn);
			}
		}
		ActiveCockpitPawn->SetLandingZone(LandingZoneCenter, LandingZoneRadiusCm);
		ActiveCockpitPawn->ResetToOrbitalApproach(OrbitalSpawnLocation, OrbitalSpawnRotation);
	}
}

void AFarsideDriftGameMode::SyncWorldFromLoadedSave()
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	if (!GI)
	{
		return;
	}

	for (AFarsideRelayBeacon* Beacon : RelayBeacons)
	{
		if (Beacon)
		{
			Beacon->SyncStateFromSave(GI->GetRelayState(Beacon->GetRelayId()));
		}
	}

	if (SpaceMailboxActor)
	{
		SpaceMailboxActor->SyncFromGameInstance();
	}

	if (ActiveCockpitPawn && !GI->GetSavedShipLocation().IsNearlyZero())
	{
		const EFarsideMissionPhase Phase = GI->GetMissionPhase();
		const bool bShouldBeLanded = (Phase == EFarsideMissionPhase::LunarEVA ||
			Phase == EFarsideMissionPhase::RelayRepair ||
			Phase == EFarsideMissionPhase::SpaceMailboxDispatch ||
			Phase == EFarsideMissionPhase::EarthReplyReceived ||
			Phase == EFarsideMissionPhase::EndingWatch ||
			Phase == EFarsideMissionPhase::EndingDrift);

		if (bShouldBeLanded)
		{
			ActiveCockpitPawn->CompleteSafeTouchdown(GI->GetSavedShipLocation(), true);
		}
		else
		{
			ActiveCockpitPawn->SetActorLocationAndRotation(
				GI->GetSavedShipLocation(),
				GI->GetSavedShipRotation(),
				false,
				nullptr,
				ETeleportType::TeleportPhysics);
		}
	}

	if (GI->IsPlayerInEVA() && ActiveCockpitPawn)
	{
		TransitionCockpitToEVA(ActiveCockpitPawn);
		if (ActiveEVACharacter && !GI->GetSavedEVALocation().IsNearlyZero())
		{
			ActiveEVACharacter->SetActorLocation(GI->GetSavedEVALocation(), false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
	else if (!GI->IsPlayerInEVA() && ActiveEVACharacter)
	{
		TransitionEVAToCockpit(ActiveEVACharacter);
	}
}

TArray<AFarsideRelayBeacon*> AFarsideDriftGameMode::GetRelayBeacons() const
{
	TArray<AFarsideRelayBeacon*> Result;
	Result.Reserve(RelayBeacons.Num());
	for (const TObjectPtr<AFarsideRelayBeacon>& Beacon : RelayBeacons)
	{
		if (Beacon)
		{
			Result.Add(Beacon.Get());
		}
	}
	return Result;
}
