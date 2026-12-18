// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "FarsideDriftTypes.h"
#include "FarsideDriftSaveGame.generated.h"

UCLASS(BlueprintType)
class FARSIDEDRIFTCORE_API UFarsideDriftSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UFarsideDriftSaveGame();

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Save")
	int32 SaveSchemaVersion = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Save")
	FString SaveSlotName;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Save")
	FDateTime SavedAtUtc;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mission")
	EFarsideMissionPhase CurrentPhase = EFarsideMissionPhase::OrbitalWake;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mission")
	TMap<FName, EFarsideRelayState> RelayStates;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mission")
	TArray<FName> CollectedEvidenceIds;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mailbox")
	EFarsideEvidencePacket SelectedEvidencePacket = EFarsideEvidencePacket::SeismicCoreLog;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mailbox")
	bool bTransmissionSent = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mailbox")
	bool bEarthReplyReceived = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Endings")
	EFarsideEndingType UnlockedEnding = EFarsideEndingType::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Endings")
	TArray<EFarsideEndingType> AllDiscoveredEndings;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Stats")
	int32 CompletedCycles = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Stats")
	int32 CrashCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Ship")
	float FuelRemainingPct = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Ship")
	FVector SavedShipLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Ship")
	FRotator SavedShipRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|EVA")
	FVector SavedEVALocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|EVA")
	bool bPlayerInEVA = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Comfort")
	EFarsideTurnMode TurnMode = EFarsideTurnMode::SnapTurn;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Comfort")
	float SnapTurnDegrees = FarsideConstants::DefaultSnapTurnDegrees;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Comfort")
	bool bComfortVignetteEnabled = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Log")
	TArray<FFarsideMissionLogEntry> MissionLog;

	/** Deterministic CRC32 checksum verified during atomic load/fallback. */
	UPROPERTY()
	uint32 IntegrityChecksum = 0;

	uint32 ComputeIntegrityChecksum() const;

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Save")
	void RefreshIntegrityChecksum();

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Save")
	bool ValidateIntegrity() const;
};
