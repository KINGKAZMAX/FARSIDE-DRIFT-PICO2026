// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FarsideDriftTypes.h"
#include "FarsideRelayBeacon.generated.h"

class UAudioComponent;
class UBoxComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneComponent;
class USoundWaveProcedural;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS(Blueprintable)
class FARSIDEDRIFTCORE_API AFarsideRelayBeacon : public AActor
{
	GENERATED_BODY()

public:
	AFarsideRelayBeacon();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Relay")
	void ConfigureRelay(FName InRelayId, const FString& InDisplayName, FName InEvidenceId, const FString& InEvidenceDesc);

	/** Advances repair progress [0..1]. Returns true once the relay locks Online. */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Relay")
	bool ApplyRepairImpulse(float DeltaProgress);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Relay")
	void ForceCompleteRepair();

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Relay")
	void SyncStateFromSave(EFarsideRelayState SavedState);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Relay")
	void ResetBeacon();

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Relay")
	EFarsideRelayState GetRelayState() const { return RelayState; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Relay")
	float GetRepairProgress() const { return RepairProgress; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Relay")
	FName GetRelayId() const { return RelayId; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Relay")
	FName RelayId = FName(FarsideConstants::RelayIdAlpha);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Relay")
	FString RelayDisplayName = TEXT("ALPHA RIDGE RELAY");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Relay")
	FName AssociatedEvidenceId = FName(TEXT("EVIDENCE_SEISMIC_ALPHA"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Relay")
	FString AssociatedEvidenceDescription = TEXT("Farside mantle tremor recording from Alpha Ridge");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Relay")
	float RepairDurationSeconds = 2.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Audio")
	float BaseHarmonicFrequencyHz = 240.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UBoxComponent> InteractCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> PedestalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> MastMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> DishMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> BeaconCoreMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UPointLightComponent> StatusLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UTextRenderComponent> StatusPanelText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Audio")
	TObjectPtr<UAudioComponent> BeaconAudioComponent;

	UPROPERTY(Transient)
	TObjectPtr<USoundWaveProcedural> ProceduralBeaconWave;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BeaconCoreMID;

private:
	void SetupProceduralAudio();
	void FeedProceduralBeaconAudio();
	void RefreshVisualState();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Relay", meta = (AllowPrivateAccess = "true"))
	EFarsideRelayState RelayState = EFarsideRelayState::Offline;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Relay", meta = (AllowPrivateAccess = "true"))
	float RepairProgress = 0.0f;

	float PulseTime = 0.0f;
	double AudioPhaseA = 0.0;
	double AudioPhaseB = 0.0;
	double AudioEnvelopeTime = 0.0;
};
