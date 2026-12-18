// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.
// Original foundation derived with full disclosure from 《望宇逐月 Cosmic Embodiment》 (SpaceVR_ShouBing, 2025).

#include "FarsideVisualFXComponent.h"
#include "FarsideDriftGameInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "CoreGlobals.h"
#include "Engine/BlendableInterface.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	FORCEINLINE float ClampSafeDeltaTime(float RawDeltaTime)
	{
		return FMath::Clamp(RawDeltaTime, 0.0f, 0.1f);
	}
}

UFarsideVisualFXComponent::UFarsideVisualFXComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UFarsideVisualFXComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentState.CurrentHudTintColor = OfflineAmberColor;
	CurrentState.VignetteInnerRadius = VignetteMaxInnerRadius;
	CurrentState.VignetteOuterRadius = VignetteMaxInnerRadius + VignetteFeatherWidth;

	if (bAutoDiscoverOwnerCamera && !TargetCamera.IsValid())
	{
		if (AActor* OwnerActor = GetOwner())
		{
			if (UCameraComponent* FoundCamera = OwnerActor->FindComponentByClass<UCameraComponent>())
			{
				BindTargetCamera(FoundCamera);
			}
		}
	}

	if (OptionalComfortVignetteMaterial != nullptr && ComfortVignetteMID == nullptr)
	{
		BindComfortVignetteMaterial(OptionalComfortVignetteMaterial.Get(), nullptr, 0, true);
	}
	else if (OptionalComfortVignetteMaterial == nullptr && !bLoggedMissingVignetteFallback)
	{
		bLoggedMissingVignetteFallback = true;
		UE_LOG(LogFarsideDrift, Log,
			TEXT("FarsideVisualFXComponent [%s]: OptionalComfortVignetteMaterial not assigned; using camera PostProcessSettings.VignetteIntensity fallback."),
			*GetNameSafe(GetOwner()));
	}

	if (bAutoBindGameInstanceEvents)
	{
		SubscribeToGameInstance();
	}

	PushVignetteOutputs();
	PushHologramOutputs();
}

void UFarsideVisualFXComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnsubscribeFromGameInstance();
	if (bDriveCameraPostProcessVignette && TargetCamera.IsValid())
	{
		TargetCamera->PostProcessSettings.VignetteIntensity = 0.0f;
	}
	UnregisterAllBoundMaterials();
	TargetCamera.Reset();
	Super::EndPlay(EndPlayReason);
}

void UFarsideVisualFXComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float ClampedDelta = ClampSafeDeltaTime(DeltaTime);
	if (ClampedDelta <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	// If no explicit per-frame UpdateComfortVignette call arrived this frame, gracefully decay
	// any transient snap-turn pulse AND release residual vignette intensity back to 0.0f so
	// comfort tunneling never freezes on screen when idle.
	if (GFrameCounter != LastVignetteUpdateFrame &&
		(TransientSnapTurnPulse > KINDA_SMALL_NUMBER || CurrentState.ComfortVignetteIntensity > KINDA_SMALL_NUMBER))
	{
		const bool bEnabled = BoundGameInstance.IsValid() ? BoundGameInstance->IsComfortVignetteEnabled() : true;
		UpdateComfortVignette(ClampedDelta, 0.0f, 0.0f, bEnabled);
	}

	if (bAutoDriveHologramInTick && GFrameCounter != LastHologramUpdateFrame)
	{
		UpdateHologramParameters(ClampedDelta);
	}
}

float UFarsideVisualFXComponent::UpdateComfortVignette(
	float DeltaTime,
	float AngularSpeedDegPerSec,
	float ThrustImpulseNormalized,
	bool bComfortVignetteEnabled)
{
	const float ClampedDelta = ClampSafeDeltaTime(DeltaTime);
	LastVignetteUpdateFrame = GFrameCounter;

	// Decay transient snap-turn pulse smoothly
	if (TransientSnapTurnPulse > 0.0f)
	{
		TransientSnapTurnPulse = FMath::Max(0.0f, TransientSnapTurnPulse - (ClampedDelta * SnapTurnPulseDecayRate));
	}

	const float PresetScale = GetVignettePresetScale();
	float TargetVignette = 0.0f;

	if (bComfortVignetteEnabled && PresetScale > KINDA_SMALL_NUMBER)
	{
		const float SafeRefAngular = FMath::Max(ReferenceAngularSpeedDegPS, 1.0f);
		const float AngularFactor = FMath::Clamp(FMath::Abs(AngularSpeedDegPerSec) / SafeRefAngular, 0.0f, 1.0f) * AngularVignetteWeight;
		const float ThrustFactor = FMath::Clamp(ThrustImpulseNormalized, 0.0f, 1.0f) * ThrustVignetteWeight;
		const float RawCombined = FMath::Max3(AngularFactor, ThrustFactor, TransientSnapTurnPulse);
		TargetVignette = FMath::Clamp(RawCombined * PresetScale, 0.0f, MaxVignetteIntensity);
	}

	// Asymmetric VR comfort smoothing: fast onset (~120 ms), gentle recovery (~260 ms)
	const float InterpSpeed = (TargetVignette >= CurrentState.ComfortVignetteIntensity)
		? VignetteAttackInterpSpeed
		: VignetteReleaseInterpSpeed;

	if (ClampedDelta > KINDA_SMALL_NUMBER)
	{
		CurrentState.ComfortVignetteIntensity = FMath::FInterpTo(
			CurrentState.ComfortVignetteIntensity,
			TargetVignette,
			ClampedDelta,
			InterpSpeed);
	}

	// Snap sub-epsilon residue to exact 0.0 so clear central FOV has zero ghost attenuation at rest
	if (TargetVignette <= KINDA_SMALL_NUMBER && CurrentState.ComfortVignetteIntensity < 0.001f)
	{
		CurrentState.ComfortVignetteIntensity = 0.0f;
	}

	const float NormalizedTunnel = (MaxVignetteIntensity > KINDA_SMALL_NUMBER)
		? FMath::Clamp(CurrentState.ComfortVignetteIntensity / MaxVignetteIntensity, 0.0f, 1.0f)
		: 0.0f;

	CurrentState.VignetteInnerRadius = FMath::Lerp(VignetteMaxInnerRadius, VignetteMinInnerRadius, NormalizedTunnel);
	CurrentState.VignetteOuterRadius = CurrentState.VignetteInnerRadius + FMath::Max(VignetteFeatherWidth, 0.05f);

	PushVignetteOutputs();
	return CurrentState.ComfortVignetteIntensity;
}

void UFarsideVisualFXComponent::InjectSnapTurnVignettePulse(float PulseStrength)
{
	const float ClampedPulse = FMath::Clamp(PulseStrength, 0.0f, 1.0f);
	TransientSnapTurnPulse = FMath::Max(TransientSnapTurnPulse, ClampedPulse);
}

void UFarsideVisualFXComponent::SetVignettePreset(EFarsideVignettePreset NewPreset)
{
	VignettePreset = NewPreset;
}

void UFarsideVisualFXComponent::UpdateHologramParameters(float DeltaTime)
{
	const float ClampedDelta = ClampSafeDeltaTime(DeltaTime);
	LastHologramUpdateFrame = GFrameCounter;
	EffectElapsedSeconds += static_cast<double>(ClampedDelta);

	// 1. Smooth signal health [0..1] and relay lock progress [0..1]
	if (ClampedDelta > KINDA_SMALL_NUMBER)
	{
		CurrentState.SignalHealth = FMath::FInterpTo(CurrentState.SignalHealth, TargetSignalHealth, ClampedDelta, SignalInterpSpeed);
		CurrentState.RelayLockAlpha = FMath::FInterpTo(CurrentState.RelayLockAlpha, TargetRelayLockAlpha, ClampedDelta, RelayLockInterpSpeed);
		CurrentState.AlertIntensity = FMath::FInterpTo(CurrentState.AlertIntensity, TargetAlertIntensity, ClampedDelta, AlertInterpSpeed);
	}

	CurrentState.SignalHealth = FMath::Clamp(CurrentState.SignalHealth, 0.0f, 1.0f);
	CurrentState.RelayLockAlpha = FMath::Clamp(CurrentState.RelayLockAlpha, 0.0f, 1.0f);
	CurrentState.AlertIntensity = FMath::Clamp(CurrentState.AlertIntensity, 0.0f, 1.0f);

	// 2. Compute farside blackout static pulse (baseline inverse-signal + rhythmic interference burst)
	const float SignalDegradation = 1.0f - CurrentState.SignalHealth;
	const float BaseStatic = FMath::Lerp(BlackoutStaticFloor, BlackoutStaticCeiling, SignalDegradation);

	float BlackoutBurst = 0.0f;
	if (CurrentState.bInFarsideBlackout || SignalDegradation > 0.35f)
	{
		// Deterministic dual-harmonic carrier interference wave (zero RNG allocations, wrap-safe phase)
		const float WrappedPhaseA = static_cast<float>(FMath::Fmod(EffectElapsedSeconds * 2.15, 2.0 * PI));
		const float WrappedPhaseB = static_cast<float>(FMath::Fmod(EffectElapsedSeconds * 6.73, 2.0 * PI));
		const float Wave = 0.5f + 0.5f * FMath::Sin(WrappedPhaseA) * FMath::Cos(WrappedPhaseB);
		const float BlackoutWeight = CurrentState.bInFarsideBlackout ? 1.0f : FMath::Clamp((SignalDegradation - 0.35f) / 0.65f, 0.0f, 1.0f);
		BlackoutBurst = Wave * 0.24f * BlackoutWeight;
	}
	CurrentState.BlackoutStatic = FMath::Clamp(BaseStatic + BlackoutBurst, 0.0f, 1.0f);

	// 3. Advance T+1.28 s Earth-Moon optical transmit carrier pulse
	if (CurrentState.bTransmitPulseActive)
	{
		TransmitPulseElapsed += ClampedDelta;
		const float SafeDuration = FMath::Max(TransmitPulseDuration, 0.1f);
		const float NormPhase = TransmitPulseElapsed / SafeDuration;

		if (NormPhase >= 1.0f)
		{
			CurrentState.bTransmitPulseActive = false;
			CurrentState.TransmitWavePhase = 0.0f;
			CurrentState.TransmitPulse = 0.0f;
			TransmitPulseElapsed = 0.0f;
		}
		else
		{
			CurrentState.TransmitWavePhase = NormPhase;
			// Crisp rising optical lock edge (0..12% of 1.28 s) followed by smooth carrier ring-down
			const float RiseEnvelope = FMath::Clamp(NormPhase / 0.12f, 0.0f, 1.0f);
			const float DecayEnvelope = FMath::Pow(1.0f - NormPhase, 1.65f);
			const float HarmonicRipple = 0.85f + 0.15f * FMath::Sin(NormPhase * 6.0f * PI);
			CurrentState.TransmitPulse = FMath::Clamp(RiseEnvelope * DecayEnvelope * HarmonicRipple, 0.0f, 1.0f);
		}
	}
	else
	{
		CurrentState.TransmitPulse = 0.0f;
		CurrentState.TransmitWavePhase = 0.0f;
	}

	// 4. Amber-to-Cyan relay lock tint shift (+ optional Hull Breach / Critical Alert blend)
	FLinearColor BaseHudColor = FLinearColor::LerpUsingHSV(OfflineAmberColor, OnlineCyanColor, CurrentState.RelayLockAlpha);
	if (CurrentState.AlertIntensity > KINDA_SMALL_NUMBER)
	{
		const float AlertBlink = 0.65f + 0.35f * FMath::Sin(static_cast<float>(FMath::Fmod(EffectElapsedSeconds * 9.5, 2.0 * PI)));
		const float AlertBlend = FMath::Clamp(CurrentState.AlertIntensity * AlertBlink, 0.0f, 0.92f);
		BaseHudColor = FMath::Lerp(BaseHudColor, AlertRedColor, AlertBlend);
	}
	CurrentState.CurrentHudTintColor = BaseHudColor;

	PushHologramOutputs();
}

void UFarsideVisualFXComponent::ApplyTelemetrySnapshot(
	const FFarsideTelemetrySnapshot& Telemetry,
	EFarsideMissionPhase MissionPhase,
	int32 OnlineRelayCount,
	float DeltaTime,
	float ExplicitThrustImpulse)
{
	const bool bComfortEnabled = BoundGameInstance.IsValid() ? BoundGameInstance->IsComfortVignetteEnabled() : true;

	// Use explicit thrust impulse if provided, otherwise infer safely from vertical speed envelope
	const float ThrustImpulse = (ExplicitThrustImpulse >= 0.0f)
		? FMath::Clamp(ExplicitThrustImpulse, 0.0f, 1.0f)
		: FMath::Clamp(FMath::Abs(Telemetry.VerticalSpeedMPS) / 14.0f, 0.0f, 1.0f);

	UpdateComfortVignette(DeltaTime, Telemetry.AngularSpeedDegPerSec, ThrustImpulse, bComfortEnabled);

	// Apply mission phase visual baseline first, then refine with live telemetry & relay lock counts
	SetMissionPhaseVisuals(MissionPhase);

	const float RelayRatio = static_cast<float>(FMath::Clamp(OnlineRelayCount, 0, FarsideConstants::RequiredRelayCount))
		/ static_cast<float>(FMath::Max(FarsideConstants::RequiredRelayCount, 1));
	SetRelayLockProgress(RelayRatio);

	if (MissionPhase != EFarsideMissionPhase::CrashRetry)
	{
		SetFarsideBlackout(Telemetry.bInFarsideBlackout);
		SetSignalHealthTarget(Telemetry.CommsSignalStrength);
	}

	const bool bLowFuelAlert = (Telemetry.FuelRemainingPct < 15.0f) && (MissionPhase == EFarsideMissionPhase::ManualLanding);
	const bool bUnsafeDescentAlert = (!Telemetry.bSafeTouchdownVelocity) && (MissionPhase == EFarsideMissionPhase::ManualLanding) && (Telemetry.AltitudeMeters < 45.0f);
	if (MissionPhase == EFarsideMissionPhase::CrashRetry)
	{
		SetAlertIntensityTarget(1.0f);
	}
	else if (bLowFuelAlert || bUnsafeDescentAlert)
	{
		SetAlertIntensityTarget(0.65f);
	}
	else
	{
		SetAlertIntensityTarget(0.0f);
	}

	UpdateHologramParameters(DeltaTime);
}

void UFarsideVisualFXComponent::SetSignalHealthTarget(float InSignalHealth)
{
	TargetSignalHealth = FMath::Clamp(InSignalHealth, 0.0f, 1.0f);
}

void UFarsideVisualFXComponent::SetFarsideBlackout(bool bInBlackout)
{
	CurrentState.bInFarsideBlackout = bInBlackout;
}

void UFarsideVisualFXComponent::SetRelayLockProgress(float InRelayLockAlpha)
{
	TargetRelayLockAlpha = FMath::Clamp(InRelayLockAlpha, 0.0f, 1.0f);
}

void UFarsideVisualFXComponent::SetRelayStateVisual(EFarsideRelayState RelayState, int32 OnlineRelayCount, int32 TotalRelayCount)
{
	const int32 SafeTotal = FMath::Max(TotalRelayCount, 1);
	const float Fraction = FMath::Clamp(static_cast<float>(OnlineRelayCount) / static_cast<float>(SafeTotal), 0.0f, 1.0f);

	switch (RelayState)
	{
	case EFarsideRelayState::Online:
		TargetRelayLockAlpha = FMath::Max(Fraction, 1.0f / static_cast<float>(SafeTotal));
		TargetSignalHealth = FMath::Max(TargetSignalHealth, Fraction);
		CurrentState.bInFarsideBlackout = (OnlineRelayCount < SafeTotal);
		TriggerTransmitPulse(DefaultTransmitPulseDurationSeconds);
		break;

	case EFarsideRelayState::Aligning:
		TargetRelayLockAlpha = FMath::Clamp(Fraction + 0.15f, 0.0f, 0.90f);
		TargetSignalHealth = FMath::Clamp(Fraction + 0.10f, 0.15f, 0.90f);
		break;

	case EFarsideRelayState::Offline:
	default:
		TargetRelayLockAlpha = Fraction;
		TargetSignalHealth = Fraction;
		CurrentState.bInFarsideBlackout = (OnlineRelayCount <= 0);
		break;
	}
}

void UFarsideVisualFXComponent::SetMissionPhaseVisuals(EFarsideMissionPhase MissionPhase)
{
	switch (MissionPhase)
	{
	case EFarsideMissionPhase::OrbitalWake:
		CurrentState.bInFarsideBlackout = false;
		TargetSignalHealth = FMath::Max(TargetSignalHealth, 0.45f);
		TargetAlertIntensity = 0.0f;
		break;

	case EFarsideMissionPhase::DriftBlackout:
		CurrentState.bInFarsideBlackout = true;
		TargetSignalHealth = 0.05f;
		TargetRelayLockAlpha = 0.0f;
		TargetAlertIntensity = 0.25f;
		break;

	case EFarsideMissionPhase::ManualLanding:
		CurrentState.bInFarsideBlackout = true;
		TargetSignalHealth = FMath::Min(TargetSignalHealth, 0.20f);
		break;

	case EFarsideMissionPhase::LunarEVA:
	case EFarsideMissionPhase::RelayRepair:
		TargetAlertIntensity = 0.0f;
		break;

	case EFarsideMissionPhase::SpaceMailboxDispatch:
		CurrentState.bInFarsideBlackout = false;
		TargetSignalHealth = 1.0f;
		TargetRelayLockAlpha = 1.0f;
		TargetAlertIntensity = 0.0f;
		break;

	case EFarsideMissionPhase::EarthReplyReceived:
	case EFarsideMissionPhase::EndingReturn:
	case EFarsideMissionPhase::EndingWatch:
	case EFarsideMissionPhase::EndingDrift:
		CurrentState.bInFarsideBlackout = false;
		TargetSignalHealth = 1.0f;
		TargetRelayLockAlpha = 1.0f;
		TargetAlertIntensity = 0.0f;
		break;

	case EFarsideMissionPhase::CrashRetry:
		CurrentState.bInFarsideBlackout = true;
		TargetSignalHealth = 0.0f;
		TargetAlertIntensity = 1.0f;
		break;

	default:
		break;
	}
}

void UFarsideVisualFXComponent::TriggerTransmitPulse(float DurationSeconds)
{
	TransmitPulseDuration = FMath::Max(DurationSeconds, 0.1f);
	TransmitPulseElapsed = 0.0f;
	CurrentState.bTransmitPulseActive = true;
	CurrentState.TransmitWavePhase = 0.0f;
	CurrentState.TransmitPulse = 1.0f;
}

void UFarsideVisualFXComponent::SetAlertIntensityTarget(float InAlertIntensity)
{
	TargetAlertIntensity = FMath::Clamp(InAlertIntensity, 0.0f, 1.0f);
}

void UFarsideVisualFXComponent::BindTargetCamera(UCameraComponent* InCamera)
{
	if (TargetCamera.Get() == InCamera)
	{
		return;
	}

	DetachVignettePostProcessBlendable();
	TargetCamera = InCamera;

	if (bAllowCameraPostProcessBlendable && TargetCamera.IsValid() && IsValid(ComfortVignetteMID.Get()))
	{
		const UMaterial* BaseMaterial = ComfortVignetteMID->GetMaterial();
		if (BaseMaterial != nullptr && BaseMaterial->MaterialDomain == MD_PostProcess)
		{
			TargetCamera->AddOrUpdateBlendable(ComfortVignetteMID.Get(), 1.0f);
			bVignetteAttachedToPostProcess = true;
		}
	}

	PushVignetteOutputs();
}

UMaterialInstanceDynamic* UFarsideVisualFXComponent::BindHologramPrimitive(
	UPrimitiveComponent* PrimitiveComp,
	int32 MaterialIndex,
	UMaterialInterface* OptionalOverrideMaterial)
{
	if (PrimitiveComp == nullptr)
	{
		UE_LOG(LogFarsideDrift, Warning,
			TEXT("FarsideVisualFXComponent::BindHologramPrimitive skipped: PrimitiveComp is null (Owner=%s)."),
			*GetNameSafe(GetOwner()));
		return nullptr;
	}

	if (MaterialIndex < 0)
	{
		UE_LOG(LogFarsideDrift, Warning,
			TEXT("FarsideVisualFXComponent::BindHologramPrimitive skipped: Invalid MaterialIndex %d on %s."),
			MaterialIndex,
			*GetNameSafe(PrimitiveComp));
		return nullptr;
	}

	const int32 NumMaterials = PrimitiveComp->GetNumMaterials();
	if (NumMaterials > 0 && MaterialIndex >= NumMaterials)
	{
		UE_LOG(LogFarsideDrift, Warning,
			TEXT("FarsideVisualFXComponent::BindHologramPrimitive skipped: MaterialIndex %d >= NumMaterials %d on %s."),
			MaterialIndex,
			NumMaterials,
			*GetNameSafe(PrimitiveComp));
		return nullptr;
	}

	UMaterialInterface* SourceMaterial = OptionalOverrideMaterial;
	if (SourceMaterial == nullptr)
	{
		SourceMaterial = OptionalHologramBaseMaterial.Get();
	}
	if (SourceMaterial == nullptr)
	{
		SourceMaterial = PrimitiveComp->GetMaterial(MaterialIndex);
	}

	if (SourceMaterial == nullptr)
	{
		UE_LOG(LogFarsideDrift, Log,
			TEXT("FarsideVisualFXComponent::BindHologramPrimitive graceful fallback: no material assigned on %s[%d]."),
			*GetNameSafe(PrimitiveComp),
			MaterialIndex);
		return nullptr;
	}

	// Reuse existing MID unless an explicit hologram override/base material supersedes it
	const bool bHasExplicitSource = (OptionalOverrideMaterial != nullptr) || (OptionalHologramBaseMaterial != nullptr);
	UMaterialInstanceDynamic* DynamicMID = Cast<UMaterialInstanceDynamic>(PrimitiveComp->GetMaterial(MaterialIndex));
	if (DynamicMID == nullptr || (bHasExplicitSource && DynamicMID != SourceMaterial && DynamicMID->Parent != SourceMaterial))
	{
		DynamicMID = PrimitiveComp->CreateAndSetMaterialInstanceDynamicFromMaterial(MaterialIndex, SourceMaterial);
	}

	if (DynamicMID == nullptr)
	{
		UE_LOG(LogFarsideDrift, Warning,
			TEXT("FarsideVisualFXComponent::BindHologramPrimitive: failed to create MID on %s[%d]."),
			*GetNameSafe(PrimitiveComp),
			MaterialIndex);
		return nullptr;
	}

	BindHologramMaterialInstance(DynamicMID);
	return DynamicMID;
}

bool UFarsideVisualFXComponent::BindHologramMaterialInstance(UMaterialInstanceDynamic* ExistingMID)
{
	if (ExistingMID == nullptr)
	{
		return false;
	}

	HologramMIDs.AddUnique(ExistingMID);
	PushHologramOutputs();
	return true;
}

UMaterialInstanceDynamic* UFarsideVisualFXComponent::BindComfortVignetteMaterial(
	UMaterialInterface* VignetteBaseMaterial,
	UPrimitiveComponent* OptionalVisorMesh,
	int32 MaterialIndex,
	bool bAttachAsCameraPostProcessBlendable)
{
	DetachVignettePostProcessBlendable();
	ComfortVignetteMID = nullptr;
	BoundVisorPrimitive.Reset();
	bAllowCameraPostProcessBlendable = bAttachAsCameraPostProcessBlendable;

	if (VignetteBaseMaterial == nullptr)
	{
		if (!bLoggedMissingVignetteFallback)
		{
			bLoggedMissingVignetteFallback = true;
			UE_LOG(LogFarsideDrift, Log,
				TEXT("FarsideVisualFXComponent::BindComfortVignetteMaterial graceful fallback: null material; relying on camera PostProcessSettings.VignetteIntensity."));
		}
		PushVignetteOutputs();
		return nullptr;
	}

	const UMaterial* BaseMaterial = VignetteBaseMaterial->GetMaterial();
	const bool bIsPostProcessDomain = (BaseMaterial != nullptr && BaseMaterial->MaterialDomain == MD_PostProcess);

	if (OptionalVisorMesh != nullptr && !bIsPostProcessDomain)
	{
		const int32 NumVisorMaterials = OptionalVisorMesh->GetNumMaterials();
		const bool bValidVisorSlot = (MaterialIndex >= 0) && (NumVisorMaterials == 0 || MaterialIndex < NumVisorMaterials);
		if (bValidVisorSlot)
		{
			ComfortVignetteMID = OptionalVisorMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(MaterialIndex, VignetteBaseMaterial);
			BoundVisorPrimitive = OptionalVisorMesh;
		}
		else
		{
			UE_LOG(LogFarsideDrift, Warning,
				TEXT("FarsideVisualFXComponent::BindComfortVignetteMaterial skipped visor slot %d (NumMaterials=%d) on %s; falling back to standalone MID."),
				MaterialIndex,
				NumVisorMaterials,
				*GetNameSafe(OptionalVisorMesh));
			ComfortVignetteMID = UMaterialInstanceDynamic::Create(VignetteBaseMaterial, this);
		}
	}
	else
	{
		ComfortVignetteMID = UMaterialInstanceDynamic::Create(VignetteBaseMaterial, this);
	}

	if (ComfortVignetteMID == nullptr)
	{
		UE_LOG(LogFarsideDrift, Warning,
			TEXT("FarsideVisualFXComponent::BindComfortVignetteMaterial: failed to instantiate MID from %s."),
			*GetNameSafe(VignetteBaseMaterial));
		return nullptr;
	}

	if (bAttachAsCameraPostProcessBlendable)
	{
		if (bIsPostProcessDomain && TargetCamera.IsValid())
		{
			TargetCamera->AddOrUpdateBlendable(ComfortVignetteMID.Get(), 1.0f);
			bVignetteAttachedToPostProcess = true;
		}
		else if (!bIsPostProcessDomain && OptionalVisorMesh == nullptr)
		{
			UE_LOG(LogFarsideDrift, Log,
				TEXT("FarsideVisualFXComponent: Vignette material %s is non-PostProcess (ideal for PICO r.MobileHDR=False stereo visor quad). Provide OptionalVisorMesh to render it, or keep camera fallback."),
				*GetNameSafe(VignetteBaseMaterial));
		}
	}

	PushVignetteOutputs();
	return ComfortVignetteMID.Get();
}

void UFarsideVisualFXComponent::UnregisterAllBoundMaterials()
{
	DetachVignettePostProcessBlendable();
	HologramMIDs.Reset();
	ComfortVignetteMID = nullptr;
	BoundVisorPrimitive.Reset();
}

bool UFarsideVisualFXComponent::HasBoundHologramMaterials() const
{
	for (const TObjectPtr<UMaterialInstanceDynamic>& MID : HologramMIDs)
	{
		if (IsValid(MID.Get()))
		{
			return true;
		}
	}
	return false;
}

void UFarsideVisualFXComponent::HandleMissionPhaseChanged(EFarsideMissionPhase NewPhase, EFarsideMissionPhase PreviousPhase)
{
	SetMissionPhaseVisuals(NewPhase);
	if (NewPhase == EFarsideMissionPhase::SpaceMailboxDispatch || NewPhase == EFarsideMissionPhase::EarthReplyReceived)
	{
		TriggerTransmitPulse(DefaultTransmitPulseDurationSeconds);
	}
}

void UFarsideVisualFXComponent::HandleRelayStateUpdated(FName RelayId, EFarsideRelayState NewState, int32 OnlineCount, int32 TotalCount)
{
	SetRelayStateVisual(NewState, OnlineCount, TotalCount);
}

void UFarsideVisualFXComponent::HandleMailboxReplyReceived(const FFarsideMailboxLetter& ReplyLetter)
{
	CurrentState.bInFarsideBlackout = false;
	TargetSignalHealth = 1.0f;
	TargetRelayLockAlpha = 1.0f;
	TriggerTransmitPulse(DefaultTransmitPulseDurationSeconds);
}

void UFarsideVisualFXComponent::SubscribeToGameInstance()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(World->GetGameInstance());
	if (GI == nullptr)
	{
		return;
	}

	UnsubscribeFromGameInstance();
	BoundGameInstance = GI;

	GI->OnMissionPhaseChanged.AddDynamic(this, &UFarsideVisualFXComponent::HandleMissionPhaseChanged);
	GI->OnRelayStateUpdated.AddDynamic(this, &UFarsideVisualFXComponent::HandleRelayStateUpdated);
	GI->OnMailboxReplyReceived.AddDynamic(this, &UFarsideVisualFXComponent::HandleMailboxReplyReceived);

	// Sync initial visual state immediately from current mission & relay progress
	const int32 OnlineRelays = GI->GetOnlineRelayCount();
	const float RelayFraction = static_cast<float>(OnlineRelays) / static_cast<float>(FMath::Max(FarsideConstants::RequiredRelayCount, 1));
	TargetRelayLockAlpha = FMath::Clamp(RelayFraction, 0.0f, 1.0f);
	CurrentState.RelayLockAlpha = TargetRelayLockAlpha;
	TargetSignalHealth = FMath::Clamp(RelayFraction, 0.0f, 1.0f);
	CurrentState.SignalHealth = TargetSignalHealth;
	SetMissionPhaseVisuals(GI->GetMissionPhase());
}

void UFarsideVisualFXComponent::UnsubscribeFromGameInstance()
{
	if (UFarsideDriftGameInstance* GI = BoundGameInstance.Get())
	{
		GI->OnMissionPhaseChanged.RemoveDynamic(this, &UFarsideVisualFXComponent::HandleMissionPhaseChanged);
		GI->OnRelayStateUpdated.RemoveDynamic(this, &UFarsideVisualFXComponent::HandleRelayStateUpdated);
		GI->OnMailboxReplyReceived.RemoveDynamic(this, &UFarsideVisualFXComponent::HandleMailboxReplyReceived);
	}
	BoundGameInstance.Reset();
}

void UFarsideVisualFXComponent::PushVignetteOutputs()
{
	const bool bCustomVignetteActive = IsValid(ComfortVignetteMID.Get()) &&
		(bVignetteAttachedToPostProcess || BoundVisorPrimitive.IsValid());

	if (bDriveCameraPostProcessVignette && TargetCamera.IsValid())
	{
		TargetCamera->PostProcessSettings.bOverride_VignetteIntensity = true;
		// Suppress built-in camera vignette when custom shader/visor vignette is active to prevent double darkening.
		TargetCamera->PostProcessSettings.VignetteIntensity = bCustomVignetteActive
			? 0.0f
			: CurrentState.ComfortVignetteIntensity;
	}

	if (IsValid(ComfortVignetteMID.Get()))
	{
		static const FName ParamIntensity(FarsideVisualFXParams::VignetteIntensity);
		static const FName ParamInnerRadius(FarsideVisualFXParams::VignetteInnerRadius);
		static const FName ParamOuterRadius(FarsideVisualFXParams::VignetteOuterRadius);
		static const FName ParamAspectRatio(FarsideVisualFXParams::VignetteAspectRatio);
		static const FName ParamColor(FarsideVisualFXParams::VignetteColor);

		ComfortVignetteMID->SetScalarParameterValue(ParamIntensity, CurrentState.ComfortVignetteIntensity);
		ComfortVignetteMID->SetScalarParameterValue(ParamInnerRadius, CurrentState.VignetteInnerRadius);
		ComfortVignetteMID->SetScalarParameterValue(ParamOuterRadius, CurrentState.VignetteOuterRadius);
		ComfortVignetteMID->SetScalarParameterValue(ParamAspectRatio, VignetteAspectRatio);
		ComfortVignetteMID->SetVectorParameterValue(ParamColor, VignetteTintColor);
	}
}

void UFarsideVisualFXComponent::PushHologramOutputs()
{
	if (HologramMIDs.IsEmpty())
	{
		return;
	}

	static const FName ParamSignalHealth(FarsideVisualFXParams::SignalHealth);
	static const FName ParamBlackoutStatic(FarsideVisualFXParams::BlackoutStatic);
	static const FName ParamRelayLockAlpha(FarsideVisualFXParams::RelayLockAlpha);
	static const FName ParamTransmitPulse(FarsideVisualFXParams::TransmitPulse);
	static const FName ParamTransmitWavePhase(FarsideVisualFXParams::TransmitWavePhase);
	static const FName ParamAlertIntensity(FarsideVisualFXParams::AlertIntensity);
	static const FName ParamScanlineDensity(FarsideVisualFXParams::ScanlineDensity);
	static const FName ParamChromaticEdge(FarsideVisualFXParams::ChromaticEdgeStrength);
	static const FName ParamHudTintColor(FarsideVisualFXParams::HudTintColor);
	static const FName ParamFallbackColor(FarsideVisualFXParams::FallbackColor);

	for (int32 Index = HologramMIDs.Num() - 1; Index >= 0; --Index)
	{
		UMaterialInstanceDynamic* MID = HologramMIDs[Index].Get();
		if (!IsValid(MID))
		{
			HologramMIDs.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			continue;
		}

		MID->SetScalarParameterValue(ParamSignalHealth, CurrentState.SignalHealth);
		MID->SetScalarParameterValue(ParamBlackoutStatic, CurrentState.BlackoutStatic);
		MID->SetScalarParameterValue(ParamRelayLockAlpha, CurrentState.RelayLockAlpha);
		MID->SetScalarParameterValue(ParamTransmitPulse, CurrentState.TransmitPulse);
		MID->SetScalarParameterValue(ParamTransmitWavePhase, CurrentState.TransmitWavePhase);
		MID->SetScalarParameterValue(ParamAlertIntensity, CurrentState.AlertIntensity);
		MID->SetScalarParameterValue(ParamScanlineDensity, ScanlineDensity);
		MID->SetScalarParameterValue(ParamChromaticEdge, ChromaticEdgeStrength);
		MID->SetVectorParameterValue(ParamHudTintColor, CurrentState.CurrentHudTintColor);

		if (bWriteFallbackColorParameter)
		{
			// Scaled gently so BasicShapeMaterial backing panels stay deep-space dark with readable status tint
			const float FallbackGain = 0.08f + 0.14f * CurrentState.TransmitPulse;
			MID->SetVectorParameterValue(ParamFallbackColor, CurrentState.CurrentHudTintColor * FallbackGain);
		}
	}
}

void UFarsideVisualFXComponent::DetachVignettePostProcessBlendable()
{
	if (bVignetteAttachedToPostProcess && TargetCamera.IsValid() && IsValid(ComfortVignetteMID.Get()))
	{
		TargetCamera->RemoveBlendable(ComfortVignetteMID.Get());
	}
	bVignetteAttachedToPostProcess = false;
}

float UFarsideVisualFXComponent::GetVignettePresetScale() const
{
	switch (VignettePreset)
	{
	case EFarsideVignettePreset::Off:      return 0.0f;
	case EFarsideVignettePreset::Subtle:   return 0.55f;
	case EFarsideVignettePreset::Strong:   return 1.35f;
	case EFarsideVignettePreset::Balanced:
	default:                               return 1.0f;
	}
}
