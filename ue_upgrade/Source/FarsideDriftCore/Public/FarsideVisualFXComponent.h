// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.
// Original foundation derived with full disclosure from 《望宇逐月 Cosmic Embodiment》 (SpaceVR_ShouBing, 2025).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FarsideDriftTypes.h"
#include "FarsideVisualFXComponent.generated.h"

class UCameraComponent;
class UFarsideDriftGameInstance;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPrimitiveComponent;

/**
 * Shared scalar/vector material parameter names bound between UFarsideVisualFXComponent
 * and the mobile-Vulkan shaders (FarsideHologramHUD.usf & FarsideComfortVignette.usf).
 * Stored as TCHAR literals (never static-init FNames) for safe cross-platform module loading.
 */
namespace FarsideVisualFXParams
{
	// Holographic HUD material parameters
	inline constexpr const TCHAR* SignalHealth          = TEXT("SignalHealth");
	inline constexpr const TCHAR* BlackoutStatic        = TEXT("BlackoutStatic");
	inline constexpr const TCHAR* RelayLockAlpha        = TEXT("RelayLockAlpha");
	inline constexpr const TCHAR* TransmitPulse         = TEXT("TransmitPulse");
	inline constexpr const TCHAR* TransmitWavePhase     = TEXT("TransmitWavePhase");
	inline constexpr const TCHAR* AlertIntensity        = TEXT("AlertIntensity");
	inline constexpr const TCHAR* ScanlineDensity       = TEXT("ScanlineDensity");
	inline constexpr const TCHAR* ChromaticEdgeStrength = TEXT("ChromaticEdgeStrength");
	inline constexpr const TCHAR* HudTintColor          = TEXT("HudTintColor");
	inline constexpr const TCHAR* FallbackColor         = TEXT("Color");

	// VR Comfort Vignette material parameters
	inline constexpr const TCHAR* VignetteIntensity     = TEXT("VignetteIntensity");
	inline constexpr const TCHAR* VignetteInnerRadius   = TEXT("VignetteInnerRadius");
	inline constexpr const TCHAR* VignetteOuterRadius   = TEXT("VignetteOuterRadius");
	inline constexpr const TCHAR* VignetteAspectRatio   = TEXT("VignetteAspectRatio");
	inline constexpr const TCHAR* VignetteColor         = TEXT("VignetteColor");

	// Earth-Moon one-way light-travel duration (384,400 km / c ~= 1.282 s)
	inline constexpr float OneWayLightDelaySeconds      = 1.28f;
}

UENUM(BlueprintType)
enum class EFarsideVignettePreset : uint8
{
	Off      UMETA(DisplayName = "Off (0%)"),
	Subtle   UMETA(DisplayName = "Subtle (55%)"),
	Balanced UMETA(DisplayName = "Balanced (100% Comfort Default)"),
	Strong   UMETA(DisplayName = "Strong (135% Max Protection)")
};

USTRUCT(BlueprintType)
struct FARSIDEDRIFTCORE_API FFarsideVisualFXState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	float ComfortVignetteIntensity = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	float VignetteInnerRadius = 0.78f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	float VignetteOuterRadius = 1.02f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	float SignalHealth = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	float BlackoutStatic = 0.75f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	float RelayLockAlpha = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	float TransmitPulse = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	float TransmitWavePhase = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	float AlertIntensity = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	FLinearColor CurrentHudTintColor = FLinearColor(1.0f, 0.44f, 0.06f, 1.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	bool bInFarsideBlackout = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FarsideDrift|VisualFX")
	bool bTransmitPulseActive = false;
};

/**
 * UFarsideVisualFXComponent
 *
 * Cross-platform (Win64 DX12/OpenXR + Android ARM64 Vulkan/PICO 4 Ultra) visual feedback
 * controller for FARSIDE DRIFT.
 *
 * Responsibilities:
 *  1. Dynamic VR Comfort Vignette smoothed asymmetrically (~120 ms attack / ~260 ms release)
 *     from angular velocity, RCS/jetpack thrust impulse, and EVA snap-turn pulses.
 *     Drives both UCameraComponent::PostProcessSettings.VignetteIntensity and an optional
 *     custom vignette MID (supporting both PostProcess blendables on Win64/HDR and a
 *     head-locked translucent stereo visor quad on PICO 4 Ultra r.MobileHDR=False).
 *  2. Cockpit & EVA Holographic HUD material parameter interpolation: signal health [0..1],
 *     farside blackout static pulse, archival Amber-to-Cyan relay lock shift, and the
 *     T+1.28 s Earth-Moon optical transmit carrier pulse.
 *  3. Null-safe runtime UMaterialInstanceDynamic creation & GC-tracked binding with graceful
 *     fallback whenever optional material assets have not been assigned in Editor yet.
 */
UCLASS(ClassGroup = (FarsideDrift), Blueprintable, BlueprintType, meta = (BlueprintSpawnableComponent))
class FARSIDEDRIFTCORE_API UFarsideVisualFXComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFarsideVisualFXComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ---- Comfort Vignette API ----

	/**
	 * Smoothly updates VR comfort vignette intensity from angular velocity and thrust impulse.
	 * Safe to call every frame even if no camera or vignette material is bound yet.
	 * Returns the smoothed comfort vignette scalar [0..MaxVignetteIntensity].
	 */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Comfort")
	float UpdateComfortVignette(float DeltaTime, float AngularSpeedDegPerSec, float ThrustImpulseNormalized, bool bComfortVignetteEnabled = true);

	/** Injects a transient comfort vignette pulse (e.g., during 30-degree EVA snap turns). */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Comfort")
	void InjectSnapTurnVignettePulse(float PulseStrength = 0.55f);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Comfort")
	void SetVignettePreset(EFarsideVignettePreset NewPreset);

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|VisualFX|Comfort")
	EFarsideVignettePreset GetVignettePreset() const { return VignettePreset; }

	// ---- Holographic HUD API ----

	/**
	 * Advances all holographic HUD interpolations (signal health, farside blackout static pulse,
	 * Amber-to-Cyan relay lock color shift, T+1.28 s transmit pulse) and pushes values to bound MIDs.
	 */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Hologram")
	void UpdateHologramParameters(float DeltaTime);

	/**
	 * Convenience one-call update for AFarsideCockpitPawn / AFarsideEVACharacter / Blueprints:
	 * drives both UpdateComfortVignette and holographic HUD states from a telemetry snapshot.
	 * Pass ExplicitThrustImpulse >= 0 to use exact thruster impulse; pass < 0 to infer from speed.
	 */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX")
	void ApplyTelemetrySnapshot(
		const FFarsideTelemetrySnapshot& Telemetry,
		EFarsideMissionPhase MissionPhase,
		int32 OnlineRelayCount,
		float DeltaTime,
		float ExplicitThrustImpulse = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Hologram")
	void SetSignalHealthTarget(float InSignalHealth);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Hologram")
	void SetFarsideBlackout(bool bInBlackout);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Hologram")
	void SetRelayLockProgress(float InRelayLockAlpha);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Hologram")
	void SetRelayStateVisual(EFarsideRelayState RelayState, int32 OnlineRelayCount = 0, int32 TotalRelayCount = 3);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Hologram")
	void SetMissionPhaseVisuals(EFarsideMissionPhase MissionPhase);

	/** Triggers the T+1.28 s Earth-Moon one-way optical carrier transmit wave across bound HUD MIDs. */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Hologram")
	void TriggerTransmitPulse(float DurationSeconds = 1.28f);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Hologram")
	void SetAlertIntensityTarget(float InAlertIntensity);

	// ---- Safe Runtime Camera & MID Binding API ----

	/** Binds (or clears if nullptr) the camera driven by comfort vignette updates. */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Binding")
	void BindTargetCamera(UCameraComponent* InCamera);

	/**
	 * Safely creates and binds a GC-tracked UMaterialInstanceDynamic on PrimitiveComp[MaterialIndex].
	 * Falls back gracefully (returns nullptr with diagnostic log, zero crash) when the primitive,
	 * slot index, or source material is missing.
	 */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Binding")
	UMaterialInstanceDynamic* BindHologramPrimitive(UPrimitiveComponent* PrimitiveComp, int32 MaterialIndex = 0, UMaterialInterface* OptionalOverrideMaterial = nullptr);

	/** Registers an already-created UMaterialInstanceDynamic for holographic HUD parameter pushes. */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Binding")
	bool BindHologramMaterialInstance(UMaterialInstanceDynamic* ExistingMID);

	/**
	 * Safely creates and binds the optional VR Comfort Vignette material.
	 * - If VignetteBaseMaterial is nullptr, gracefully falls back to UCameraComponent::PostProcessSettings.VignetteIntensity.
	 * - Automatically checks MaterialDomain: MD_PostProcess attaches via Camera blendables (Win64 / MobileHDR=True);
	 *   non-PostProcess surface/translucent materials apply to OptionalVisorMesh (PICO 4 Ultra r.MobileHDR=False).
	 */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Binding")
	UMaterialInstanceDynamic* BindComfortVignetteMaterial(
		UMaterialInterface* VignetteBaseMaterial,
		UPrimitiveComponent* OptionalVisorMesh = nullptr,
		int32 MaterialIndex = 0,
		bool bAttachAsCameraPostProcessBlendable = true);

	/** Detaches any camera post-process blendable and clears all bound MID references cleanly. */
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|VisualFX|Binding")
	void UnregisterAllBoundMaterials();

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|VisualFX|Binding")
	bool HasBoundHologramMaterials() const;

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|VisualFX|Binding")
	bool HasBoundVignetteMaterial() const { return ComfortVignetteMID != nullptr; }

	// ---- State Inspection ----

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|VisualFX")
	const FFarsideVisualFXState& GetVisualFXState() const { return CurrentState; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|VisualFX|Comfort")
	float GetSmoothedVignetteIntensity() const { return CurrentState.ComfortVignetteIntensity; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|VisualFX|Hologram")
	float GetSmoothedSignalHealth() const { return CurrentState.SignalHealth; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|VisualFX|Hologram")
	float GetTransmitPulseIntensity() const { return CurrentState.TransmitPulse; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|VisualFX|Hologram")
	FLinearColor GetCurrentHudTintColor() const { return CurrentState.CurrentHudTintColor; }

	// ---- Optional Asset References (Safe When Unassigned / nullptr) ----

	/** Optional base material using MF_FarsideHologramHUD / FarsideHologramHUD.usf. Safe to leave unassigned. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Assets")
	TObjectPtr<UMaterialInterface> OptionalHologramBaseMaterial;

	/** Optional comfort vignette base material (PostProcess or Translucent stereo visor quad). Safe to leave unassigned. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Assets")
	TObjectPtr<UMaterialInterface> OptionalComfortVignetteMaterial;

	// ---- Integration & Fallback Toggles ----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Integration")
	bool bAutoDiscoverOwnerCamera = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Integration")
	bool bAutoBindGameInstanceEvents = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Integration")
	bool bAutoDriveHologramInTick = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Integration")
	bool bDriveCameraPostProcessVignette = true;

	/** Also writes the generic "Color" vector parameter so UE BasicShapeMaterial responds cleanly when custom HUD shaders are absent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Integration")
	bool bWriteFallbackColorParameter = true;

	// ---- VR Comfort Vignette Tuning ----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort")
	EFarsideVignettePreset VignettePreset = EFarsideVignettePreset::Balanced;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort", meta = (ClampMin = "1.0"))
	float ReferenceAngularSpeedDegPS = 65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort", meta = (ClampMin = "0.0", ClampMax = "1.5"))
	float AngularVignetteWeight = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort", meta = (ClampMin = "0.0", ClampMax = "1.5"))
	float ThrustVignetteWeight = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MaxVignetteIntensity = 0.85f;

	/** Fast onset (~120 ms) when angular speed or thrust spikes to prevent motion sickness. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort", meta = (ClampMin = "0.5"))
	float VignetteAttackInterpSpeed = 8.33f;

	/** Gentle recovery (~260 ms) when motion settles to avoid harsh optical popping. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort", meta = (ClampMin = "0.5"))
	float VignetteReleaseInterpSpeed = 3.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort", meta = (ClampMin = "0.5"))
	float SnapTurnPulseDecayRate = 4.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort", meta = (ClampMin = "0.20", ClampMax = "0.85"))
	float VignetteMinInnerRadius = 0.34f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort", meta = (ClampMin = "0.35", ClampMax = "0.95"))
	float VignetteMaxInnerRadius = 0.78f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort", meta = (ClampMin = "0.05", ClampMax = "0.50"))
	float VignetteFeatherWidth = 0.24f;

	/** 1.0 for square 2160x2160 per-eye PICO 4 Ultra VR; ~1.778 for 16:9 desktop -nohmd preview. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort", meta = (ClampMin = "0.5", ClampMax = "3.0"))
	float VignetteAspectRatio = 1.0f;

	/** Deep space charcoal-navy (#0B1118 linear approx) to avoid harsh pure-black OLED/LCD crush. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Comfort")
	FLinearColor VignetteTintColor = FLinearColor(0.008f, 0.012f, 0.020f, 1.0f);

	// ---- Holographic HUD Tuning ----

	/** Archival Apollo/ISS Amber when relays are offline or aligning (linear RGB). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Hologram")
	FLinearColor OfflineAmberColor = FLinearColor(1.0f, 0.44f, 0.06f, 1.0f);

	/** L2 Halo relay-locked Lunar Telemetry Cyan (linear RGB). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Hologram")
	FLinearColor OnlineCyanColor = FLinearColor(0.06f, 0.80f, 1.0f, 1.0f);

	/** Hull breach / crash retry / critical low-fuel alert red (linear RGB). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Hologram")
	FLinearColor AlertRedColor = FLinearColor(1.0f, 0.045f, 0.03f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Hologram", meta = (ClampMin = "0.5"))
	float SignalInterpSpeed = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Hologram", meta = (ClampMin = "0.5"))
	float RelayLockInterpSpeed = 2.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Hologram", meta = (ClampMin = "0.5"))
	float AlertInterpSpeed = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Hologram", meta = (ClampMin = "0.1"))
	float DefaultTransmitPulseDurationSeconds = FarsideVisualFXParams::OneWayLightDelaySeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Hologram", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BlackoutStaticFloor = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Hologram", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BlackoutStaticCeiling = 0.88f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Hologram", meta = (ClampMin = "32.0", ClampMax = "512.0"))
	float ScanlineDensity = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|VisualFX|Hologram", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ChromaticEdgeStrength = 0.35f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleMissionPhaseChanged(EFarsideMissionPhase NewPhase, EFarsideMissionPhase PreviousPhase);

	UFUNCTION()
	void HandleRelayStateUpdated(FName RelayId, EFarsideRelayState NewState, int32 OnlineCount, int32 TotalCount);

	UFUNCTION()
	void HandleMailboxReplyReceived(const FFarsideMailboxLetter& ReplyLetter);

	void SubscribeToGameInstance();
	void UnsubscribeFromGameInstance();
	void PushVignetteOutputs();
	void PushHologramOutputs();
	void DetachVignettePostProcessBlendable();
	float GetVignettePresetScale() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> HologramMIDs;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ComfortVignetteMID;

	TWeakObjectPtr<UCameraComponent> TargetCamera;
	TWeakObjectPtr<UPrimitiveComponent> BoundVisorPrimitive;
	TWeakObjectPtr<UFarsideDriftGameInstance> BoundGameInstance;

	FFarsideVisualFXState CurrentState;

	float TargetSignalHealth = 0.0f;
	float TargetRelayLockAlpha = 0.0f;
	float TargetAlertIntensity = 0.0f;
	float TransientSnapTurnPulse = 0.0f;

	float TransmitPulseElapsed = 0.0f;
	float TransmitPulseDuration = FarsideVisualFXParams::OneWayLightDelaySeconds;
	double EffectElapsedSeconds = 0.0;

	uint64 LastVignetteUpdateFrame = TNumericLimits<uint64>::Max();
	uint64 LastHologramUpdateFrame = TNumericLimits<uint64>::Max();

	bool bVignetteAttachedToPostProcess = false;
	bool bAllowCameraPostProcessBlendable = true;
	bool bLoggedMissingVignetteFallback = false;
};
