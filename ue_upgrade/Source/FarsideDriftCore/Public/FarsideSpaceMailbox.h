// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FarsideDriftTypes.h"
#include "FarsideSpaceMailbox.generated.h"

class UAudioComponent;
class UBoxComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneComponent;
class USoundWaveProcedural;
class UStaticMeshComponent;
class UTextRenderComponent;
class UWidgetComponent;

UCLASS(Blueprintable)
class FARSIDEDRIFTCORE_API AFarsideSpaceMailbox : public AActor
{
	GENERATED_BODY()

public:
	AFarsideSpaceMailbox();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Mailbox")
	void SelectPacket(EFarsideEvidencePacket Packet);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Mailbox")
	void CycleSelectedPacket();

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Mailbox")
	bool BeginTransmission();

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Mailbox")
	bool CommitSelectedEnding();

	/** Context-sensitive primary interact: transmits when relays online, commits ending after Earth reply arrives. */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Mailbox")
	void InteractPrimary();

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Mailbox")
	void ResetMailbox();

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Mailbox")
	void SyncFromGameInstance();

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Mailbox")
	bool IsTransmitting() const { return bIsTransmitting; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Mailbox")
	float GetTransmissionProgress() const;

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Mailbox")
	EFarsideEvidencePacket GetSelectedPacket() const { return SelectedPacket; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mailbox")
	FName MailboxId = FName(TEXT("SPACE_MAILBOX_OUTPOST_01"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mailbox")
	float LightDelayDurationSeconds = FarsideConstants::MailboxLightDelaySeconds;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UBoxComponent> InteractCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> PostBaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> MailboxBodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> SignalAntennaMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> StatusLampMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UPointLightComponent> TerminalGlowLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UTextRenderComponent> MainTerminalText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UTextRenderComponent> ReplyLetterText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UWidgetComponent> MailboxWidgetComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Audio")
	TObjectPtr<UAudioComponent> TerminalAudioComponent;

	UPROPERTY(Transient)
	TObjectPtr<USoundWaveProcedural> ProceduralChimeWave;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> StatusLampMID;

private:
	void SetupProceduralAudio();
	void FeedProceduralAudio();
	void RefreshDisplayPanels();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Mailbox", meta = (AllowPrivateAccess = "true"))
	EFarsideEvidencePacket SelectedPacket = EFarsideEvidencePacket::SeismicCoreLog;

	bool bIsTransmitting = false;
	float TransmissionElapsed = 0.0f;
	float DisplayRefreshAccumulator = 0.0f;
	float StatusNoticeTimer = 0.0f;
	FString StatusNotice;

	double AudioPhase = 0.0;
	double AudioTime = 0.0;
};
