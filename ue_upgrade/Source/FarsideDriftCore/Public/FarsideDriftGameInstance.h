// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "FarsideDriftTypes.h"
#include "FarsideDriftGameInstance.generated.h"

class UFarsideDriftSaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFarsidePhaseChangedSignature, EFarsideMissionPhase, NewPhase, EFarsideMissionPhase, PreviousPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FFarsideRelayUpdatedSignature, FName, RelayId, EFarsideRelayState, NewState, int32, OnlineCount, int32, TotalCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFarsideEvidenceCollectedSignature, FName, EvidenceId, int32, TotalCollected);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FFarsideMailboxReplySignature, const FFarsideMailboxLetter&, ReplyLetter);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFarsideSaveLoadCompletedSignature, bool, bWasSave, bool, bSucceeded);

UCLASS(BlueprintType)
class FARSIDEDRIFTCORE_API UFarsideDriftGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	// ---- Mission State Machine ----

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|State")
	EFarsideMissionPhase GetMissionPhase() const { return CurrentPhase; }

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|State")
	void SetMissionPhase(EFarsideMissionPhase NewPhase, const FString& Reason = TEXT(""));

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|State")
	void UpdateRelayState(FName RelayId, EFarsideRelayState NewState);

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|State")
	EFarsideRelayState GetRelayState(FName RelayId) const;

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|State")
	int32 GetOnlineRelayCount() const;

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|State")
	bool AreAllRelaysOnline() const;

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|State")
	bool CollectEvidence(FName EvidenceId, const FString& Description);

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|State")
	int32 GetCollectedEvidenceCount() const { return CollectedEvidenceIds.Num(); }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|State")
	bool HasEvidence(FName EvidenceId) const { return CollectedEvidenceIds.Contains(EvidenceId); }

	// ---- Space Mailbox & Endings ----

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Mailbox")
	void SelectEvidencePacket(EFarsideEvidencePacket Packet);

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Mailbox")
	EFarsideEvidencePacket GetSelectedEvidencePacket() const { return SelectedEvidencePacket; }

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Mailbox")
	bool SubmitMailboxTransmission(EFarsideEvidencePacket Packet);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Mailbox")
	FFarsideMailboxLetter CompleteEarthReplyDelivery();

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Mailbox")
	bool IsTransmissionSent() const { return bTransmissionSent; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Mailbox")
	bool IsEarthReplyReceived() const { return bEarthReplyReceived; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Mailbox")
	const FFarsideMailboxLetter& GetLatestEarthReply() const { return LatestEarthReply; }

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Endings")
	void CommitEndingChoice(EFarsideEndingType Ending);

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Endings")
	EFarsideEndingType GetUnlockedEnding() const { return UnlockedEnding; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Endings")
	const TArray<EFarsideEndingType>& GetAllDiscoveredEndings() const { return AllDiscoveredEndings; }

	// ---- Crash Retry & Clean Replay ----

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|State")
	void TriggerCrashAndPrepareRetry(float ImpactSpeedMPS);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|State")
	void ResetForNewMission(bool bPreserveDiscoveredEndings = true);

	// ---- Atomic Save / Load ----

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Save")
	bool SaveMissionAtomic();

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Save")
	bool LoadMissionAtomic();

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Save")
	bool HasValidSaveSlot() const;

	// ---- Telemetry, Transform & Comfort Preferences ----

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Telemetry")
	void SetFuelRemainingPct(float NewFuelPct) { FuelRemainingPct = FMath::Clamp(NewFuelPct, 0.0f, 100.0f); }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Telemetry")
	float GetFuelRemainingPct() const { return FuelRemainingPct; }

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Telemetry")
	void UpdateSavedShipTransform(const FVector& Location, const FRotator& Rotation);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Telemetry")
	void UpdateSavedEVATransform(const FVector& Location, bool bInEVA);

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Telemetry")
	FVector GetSavedShipLocation() const { return SavedShipLocation; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Telemetry")
	FRotator GetSavedShipRotation() const { return SavedShipRotation; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Telemetry")
	FVector GetSavedEVALocation() const { return SavedEVALocation; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Telemetry")
	bool IsPlayerInEVA() const { return bPlayerInEVA; }

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Comfort")
	void SetTurnMode(EFarsideTurnMode NewTurnMode);

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Comfort")
	EFarsideTurnMode GetTurnMode() const { return TurnMode; }

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Comfort")
	void SetSnapTurnDegrees(float NewDegrees);

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Comfort")
	float GetSnapTurnDegrees() const { return SnapTurnDegrees; }

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Comfort")
	void SetComfortVignetteEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Comfort")
	bool IsComfortVignetteEnabled() const { return bComfortVignetteEnabled; }

	// ---- Mission Logs & Counters ----

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Log")
	void AppendMissionLog(const FString& Category, const FString& Message);

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Log")
	const TArray<FFarsideMissionLogEntry>& GetMissionLog() const { return MissionLog; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Stats")
	int32 GetPhaseTransitionCount() const { return PhaseTransitionCount; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Stats")
	int32 GetSaveLoadPassCount() const { return SaveLoadPassCount; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Stats")
	int32 GetCompletedCycles() const { return CompletedCycles; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Stats")
	int32 GetCrashCount() const { return CrashCount; }

	// ---- Delegates ----

	UPROPERTY(BlueprintAssignable, Category = "FarsideDrift|Events")
	FFarsidePhaseChangedSignature OnMissionPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "FarsideDrift|Events")
	FFarsideRelayUpdatedSignature OnRelayStateUpdated;

	UPROPERTY(BlueprintAssignable, Category = "FarsideDrift|Events")
	FFarsideEvidenceCollectedSignature OnEvidenceCollected;

	UPROPERTY(BlueprintAssignable, Category = "FarsideDrift|Events")
	FFarsideMailboxReplySignature OnMailboxReplyReceived;

	UPROPERTY(BlueprintAssignable, Category = "FarsideDrift|Events")
	FFarsideSaveLoadCompletedSignature OnSaveLoadCompleted;

private:
	void InitializeDefaultRelays();
	bool TryLoadValidatedSlot(const FString& SlotName, UFarsideDriftSaveGame*& OutSaveGame) const;
	void ApplySaveObject(const UFarsideDriftSaveGame* SaveObj);

	UPROPERTY()
	EFarsideMissionPhase CurrentPhase = EFarsideMissionPhase::OrbitalWake;

	UPROPERTY()
	TMap<FName, EFarsideRelayState> RelayStates;

	UPROPERTY()
	TArray<FName> CollectedEvidenceIds;

	UPROPERTY()
	EFarsideEvidencePacket SelectedEvidencePacket = EFarsideEvidencePacket::SeismicCoreLog;

	UPROPERTY()
	bool bTransmissionSent = false;

	UPROPERTY()
	bool bEarthReplyReceived = false;

	UPROPERTY()
	FFarsideMailboxLetter LatestEarthReply;

	UPROPERTY()
	EFarsideEndingType UnlockedEnding = EFarsideEndingType::None;

	UPROPERTY()
	TArray<EFarsideEndingType> AllDiscoveredEndings;

	UPROPERTY()
	int32 CompletedCycles = 0;

	UPROPERTY()
	int32 CrashCount = 0;

	UPROPERTY()
	int32 PhaseTransitionCount = 0;

	UPROPERTY()
	int32 SaveLoadPassCount = 0;

	UPROPERTY()
	float FuelRemainingPct = 100.0f;

	UPROPERTY()
	FVector SavedShipLocation = FVector::ZeroVector;

	UPROPERTY()
	FRotator SavedShipRotation = FRotator::ZeroRotator;

	UPROPERTY()
	FVector SavedEVALocation = FVector::ZeroVector;

	UPROPERTY()
	bool bPlayerInEVA = false;

	UPROPERTY()
	EFarsideTurnMode TurnMode = EFarsideTurnMode::SnapTurn;

	UPROPERTY()
	float SnapTurnDegrees = FarsideConstants::DefaultSnapTurnDegrees;

	UPROPERTY()
	bool bComfortVignetteEnabled = true;

	UPROPERTY()
	TArray<FFarsideMissionLogEntry> MissionLog;

	double SessionStartPlatformSeconds = 0.0;
};
