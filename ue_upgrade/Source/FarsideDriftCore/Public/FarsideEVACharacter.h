// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputCoreTypes.h"
#include "FarsideDriftTypes.h"
#include "FarsideEVACharacter.generated.h"

class AFarsideCockpitPawn;
class AFarsideRelayBeacon;
class AFarsideSpaceMailbox;
class UCameraComponent;
class UMotionControllerComponent;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS(Blueprintable)
class FARSIDEDRIFTCORE_API AFarsideEVACharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AFarsideEVACharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|EVA")
	void ReturnToCockpit();

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|EVA")
	void TriggerPrimaryInteract();

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|EVA")
	void SelectMailboxPacketChoice(EFarsideEvidencePacket Packet);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|EVA")
	void SetSourceCockpit(AFarsideCockpitPawn* InCockpit) { SourceCockpit = InCockpit; }

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|EVA")
	void PerformSnapTurn(float DirectionSign);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|EVA")
	void InjectAutomatedMove(const FVector& WorldDirection, float Scale = 1.0f);

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|EVA")
	float GetSuitPropellantPct() const { return SuitPropellantPct; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|EVA")
	FString GetCurrentInteractionPrompt() const { return CurrentInteractionPrompt; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|EVA")
	float InteractRangeCm = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|EVA")
	float SmoothTurnSpeedDegPS = 70.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|EVA")
	float JetpackStabilizeAccelCMPS2 = 240.0f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<USceneComponent> VROrigin;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UCameraComponent> EVACamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UMotionControllerComponent> LeftController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UMotionControllerComponent> RightController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> WristPanelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UTextRenderComponent> WristTelemetryText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> RightAimPointerMesh;

private:
	// Input handlers
	void HandleMoveForwardPressed()  { bMoveForward = true; }
	void HandleMoveForwardReleased() { bMoveForward = false; }
	void HandleMoveBackPressed()     { bMoveBack = true; }
	void HandleMoveBackReleased()    { bMoveBack = false; }
	void HandleMoveLeftPressed()     { bMoveLeft = true; }
	void HandleMoveLeftReleased()    { bMoveLeft = false; }
	void HandleMoveRightPressed()    { bMoveRight = true; }
	void HandleMoveRightReleased()   { bMoveRight = false; }
	void HandleJumpJetpackPressed();
	void HandleJumpJetpackReleased() { bJetpackHeld = false; }
	void HandleInteractPressed();
	void HandleInteractReleased()    { bInteractHeld = false; }
	void HandleEvidenceScanPressed();
	void HandleRetryPressed();
	void HandleChoice1Pressed() { SelectMailboxPacketChoice(EFarsideEvidencePacket::SeismicCoreLog); }
	void HandleChoice2Pressed() { SelectMailboxPacketChoice(EFarsideEvidencePacket::OutpostTelemetryLog); }
	void HandleChoice3Pressed() { SelectMailboxPacketChoice(EFarsideEvidencePacket::BlackBoxDistress); }
	void HandleQuickSavePressed();
	void HandleQuickLoadPressed();
	void HandleToggleVignettePressed();
	void HandleToggleTurnModePressed();
	void HandleSnapLeftPressed()  { PerformSnapTurn(-1.0f); }
	void HandleSnapRightPressed() { PerformSnapTurn(1.0f); }

	void HandleMouseX(float Value);
	void HandleMouseY(float Value);
	void PollBoundInputAxes();
	float SampleStrongestAxis(const TArray<FKey>& Keys) const;
	void ClearHeldInputStates();
	void CalibrateLunarGravityScale();

	void SyncTrackingOriginAndWristLayout();
	void UpdateMovementAndJetpack(float DeltaTime);
	void UpdateInteractionFocus(float DeltaTime);
	void RefreshWristHUD();
	AActor* FindBestInteractTarget(FString& OutPrompt) const;

	UPROPERTY(Transient)
	TObjectPtr<AFarsideCockpitPawn> SourceCockpit;

	UPROPERTY(Transient)
	TObjectPtr<AActor> FocusedInteractActor;

	FString CurrentInteractionPrompt;
	FString TransientWristNotice;
	float TransientNoticeTimer = 0.0f;

	float SuitPropellantPct = 100.0f;
	float ComfortVignettePulse = 0.0f;
	float HudRefreshAccumulator = 0.0f;
	float DesktopCameraPitchDeg = 0.0f;

	bool bMoveForward = false;
	bool bMoveBack = false;
	bool bMoveLeft = false;
	bool bMoveRight = false;
	bool bJetpackHeld = false;
	bool bInteractHeld = false;
	bool bSnapTurnStickArmed = true;

	FVector2D GamepadMove = FVector2D::ZeroVector;
	float GamepadTurnX = 0.0f;

	// Registered multi-profile axis keys (polled per frame to prevent idle aliases clobbering active XR/Gamepad sticks)
	TArray<FKey> LeftXAxisKeys;
	TArray<FKey> LeftYAxisKeys;
	TArray<FKey> RightXAxisKeys;
};
