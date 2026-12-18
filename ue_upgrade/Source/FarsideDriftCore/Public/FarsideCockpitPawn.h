// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "FarsideDriftTypes.h"
#include "FarsideCockpitPawn.generated.h"

class UAudioComponent;
class UBoxComponent;
class UCameraComponent;
class UMaterialInstanceDynamic;
class UMotionControllerComponent;
class UPointLightComponent;
class USceneComponent;
class USoundWaveProcedural;
class UStaticMeshComponent;
class UTextRenderComponent;
class UWidgetComponent;

UCLASS(Blueprintable)
class FARSIDEDRIFTCORE_API AFarsideCockpitPawn : public APawn
{
	GENERATED_BODY()

public:
	AFarsideCockpitPawn();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

	// ---- Public Mission & Transition API ----

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Cockpit")
	void SwitchToEVA();

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Cockpit")
	void ResetToOrbitalApproach(const FVector& OrbitalLocation, const FRotator& OrbitalRotation);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Cockpit")
	void SetLandingZone(const FVector& InCenter, float InRadiusCm);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Cockpit")
	void InjectAutopilotControl(const FVector& LocalThrustInput, const FVector& LocalTorqueInput, bool bRetroBrake, bool bPrecisionDampener);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Cockpit")
	void CompleteSafeTouchdown(const FVector& TouchdownLocation, bool bSilentSyncFromSave = false);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|Cockpit")
	void InitiateReturnBurnLaunch();

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Cockpit")
	const FFarsideTelemetrySnapshot& GetTelemetrySnapshot() const { return Telemetry; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Cockpit")
	bool IsLanded() const { return bIsLanded; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Cockpit")
	bool IsInEndingAscent() const { return bInReturnBurnAscent; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Cockpit")
	float GetComfortVignetteIntensity() const { return Telemetry.ComfortVignetteIntensity; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|Cockpit")
	FVector GetAirlockExitWorldLocation() const;

	// ---- Tunable Flight Parameters ----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Flight")
	float LinearThrustAccelCMPS2 = 520.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Flight")
	float RetroBrakeAccelCMPS2 = 760.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Flight")
	float AngularThrustDegPS2 = 75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Flight")
	float MaxLinearSpeedCMPS = 2400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Flight")
	float MaxAngularSpeedDegPS = 65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Flight")
	float FuelBurnRatePctPerSec = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Flight")
	float OrbitalDriftDurationSeconds = 5.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Comfort")
	float MaxComfortVignetteIntensity = 0.85f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ---- Components ----

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UBoxComponent> HullCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<USceneComponent> VROrigin;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UCameraComponent> CockpitCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UMotionControllerComponent> LeftController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UMotionControllerComponent> RightController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> LeftControllerMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Components")
	TObjectPtr<UStaticMeshComponent> RightControllerMesh;

	// Procedural cockpit canopy & console
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Canopy")
	TObjectPtr<UStaticMeshComponent> CanopyDashboard;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Canopy")
	TObjectPtr<UStaticMeshComponent> CanopyLeftStrut;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Canopy")
	TObjectPtr<UStaticMeshComponent> CanopyRightStrut;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Canopy")
	TObjectPtr<UStaticMeshComponent> CanopyTopArch;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Canopy")
	TObjectPtr<UPointLightComponent> CockpitAmbientLight;

	// 3 Diegetic Multi-Window Spatial Telemetry Panels
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UStaticMeshComponent> LeftPanelBacking;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UStaticMeshComponent> CenterPanelBacking;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UStaticMeshComponent> RightPanelBacking;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UTextRenderComponent> LeftTelemetryText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UTextRenderComponent> CenterAttitudeText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UTextRenderComponent> RightCommsText;

	// Optional UMG World-Space panel mounts for Blueprint enhancement
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UWidgetComponent> LeftSpatialWidget;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UWidgetComponent> CenterSpatialWidget;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|SpatialHUD")
	TObjectPtr<UWidgetComponent> RightSpatialWidget;

	// Spatialized RCS thruster audio
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|Audio")
	TObjectPtr<UAudioComponent> ThrusterAudioComponent;

	UPROPERTY(Transient)
	TObjectPtr<USoundWaveProcedural> ProceduralThrusterWave;

private:
	// Input handlers (Dual Desktop KB/M + VR OpenXR/Gamepad)
	void HandleForwardPressed()   { bKeyForward = true; }
	void HandleForwardReleased()  { bKeyForward = false; }
	void HandleBackwardPressed()  { bKeyBackward = true; }
	void HandleBackwardReleased() { bKeyBackward = false; }
	void HandleLeftPressed()      { bKeyLeft = true; }
	void HandleLeftReleased()     { bKeyLeft = false; }
	void HandleRightPressed()     { bKeyRight = true; }
	void HandleRightReleased()    { bKeyRight = false; }
	void HandleUpPressed()        { bKeyUp = true; }
	void HandleUpReleased()       { bKeyUp = false; }
	void HandleDownPressed()      { bKeyDown = true; }
	void HandleDownReleased()     { bKeyDown = false; }
	void HandleRetroBrakePressed()   { bKeyRetroBrake = true; }
	void HandleRetroBrakeReleased()  { bKeyRetroBrake = false; }
	void HandleDampenerPressed()     { bKeyDampener = true; }
	void HandleDampenerReleased()    { bKeyDampener = false; }
	void HandleRMBPressed()          { bRightMouseLook = true; }
	void HandleRMBReleased()         { bRightMouseLook = false; }

	void HandleMouseX(float Value);
	void HandleMouseY(float Value);
	void PollBoundInputAxes();
	float SampleStrongestAxis(const TArray<FKey>& Keys) const;
	void ClearHeldInputStates();

	void HandleInteractPressed();
	void HandleRetryPressed();
	void HandleChoice1Pressed();
	void HandleChoice2Pressed();
	void HandleChoice3Pressed();
	void HandleQuickSavePressed();
	void HandleQuickLoadPressed();
	void HandleToggleVignettePressed();
	void HandleToggleTurnModePressed();

	// Core simulation steps
	void SetupProceduralCanopyVisuals();
	void SetupProceduralThrusterAudio();
	void FeedProceduralThrusterAudio(float ThrustNormalized);
	void StepFlightPhysics(float DeltaTime);
	void EvaluateLandingRadarAndTouchdown(float DeltaTime, bool bHadCollisionHit, const FHitResult& Hit);
	void UpdateComfortVignette(float DeltaTime, float ActiveThrustScalar);
	void RefreshDiegeticSpatialPanels();
	void ApplyDesktopCameraOrientation(float DeltaTime);
	void SyncTrackingOriginForCockpit();

	FVector LinearVelocityCMPS = FVector::ZeroVector;
	FVector AngularVelocityDegPS = FVector::ZeroVector; // X=Roll, Y=Pitch, Z=Yaw
	FFarsideTelemetrySnapshot Telemetry;

	FVector LandingZoneCenter = FVector::ZeroVector;
	float LandingZoneRadiusCm = 2500.0f;

	float FuelRemainingPct = 100.0f;
	float MissionPhaseTimer = 0.0f;
	float HudRefreshAccumulator = 0.0f;
	float DesktopLookPitchDeg = -6.0f;
	float DesktopLookYawDeg = 0.0f;
	float CurrentThrustImpulse = 0.0f;
	double AudioWavePhase = 0.0;
	uint32 AudioNoiseState = 0x51A7F319u;

	bool bIsLanded = false;
	bool bInReturnBurnAscent = false;
	bool bHasAutopilotOverride = false;
	FVector AutopilotThrust = FVector::ZeroVector;
	FVector AutopilotTorque = FVector::ZeroVector;
	bool bAutopilotRetroBrake = false;
	bool bAutopilotDampener = false;

	// Input states
	bool bKeyForward = false;
	bool bKeyBackward = false;
	bool bKeyLeft = false;
	bool bKeyRight = false;
	bool bKeyUp = false;
	bool bKeyDown = false;
	bool bKeyRetroBrake = false;
	bool bKeyDampener = false;
	bool bRightMouseLook = false;

	FVector2D GamepadMoveInput = FVector2D::ZeroVector;
	FVector2D GamepadLookInput = FVector2D::ZeroVector;
	float GamepadLeftTrigger = 0.0f;
	float GamepadRightTrigger = 0.0f;

	// Registered multi-profile axis keys (polled per frame to prevent idle aliases zeroing active XR/Gamepad sticks)
	TArray<FKey> LeftXAxisKeys;
	TArray<FKey> LeftYAxisKeys;
	TArray<FKey> RightXAxisKeys;
	TArray<FKey> RightYAxisKeys;
	TArray<FKey> LeftTriggerAxisKeys;
	TArray<FKey> RightTriggerAxisKeys;

	FString TransientStatusBanner;
	float TransientBannerTimer = 0.0f;
};
