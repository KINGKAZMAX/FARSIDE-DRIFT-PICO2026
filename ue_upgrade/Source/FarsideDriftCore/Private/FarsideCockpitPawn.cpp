// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#include "FarsideCockpitPawn.h"
#include "FarsideDriftGameInstance.h"
#include "FarsideDriftGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MotionControllerComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	void ApplyTintToStaticMesh(UStaticMeshComponent* MeshComp, const FLinearColor& TintColor)
	{
		if (!MeshComp)
		{
			return;
		}
		if (UMaterialInterface* BaseMat = MeshComp->GetMaterial(0))
		{
			if (UMaterialInstanceDynamic* MID = MeshComp->CreateAndSetMaterialInstanceDynamicFromMaterial(0, BaseMat))
			{
				MID->SetVectorParameterValue(FName(TEXT("Color")), TintColor);
			}
		}
	}
}

AFarsideCockpitPawn::AFarsideCockpitPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessPlayer = EAutoReceiveInput::Disabled;

	// Collision hull root
	HullCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("HullCollision"));
	HullCollision->SetBoxExtent(FVector(170.0f, 145.0f, 115.0f));
	HullCollision->SetCollisionProfileName(TEXT("Pawn"));
	HullCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	HullCollision->SetCollisionResponseToAllChannels(ECR_Block);
	RootComponent = HullCollision;

	// VR Origin & Camera
	VROrigin = CreateDefaultSubobject<USceneComponent>(TEXT("VROrigin"));
	VROrigin->SetupAttachment(HullCollision);
	VROrigin->SetRelativeLocation(FVector(15.0f, 0.0f, 15.0f));

	CockpitCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("CockpitCamera"));
	CockpitCamera->SetupAttachment(VROrigin);
	CockpitCamera->bLockToHmd = true;
	CockpitCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 22.0f));
	CockpitCamera->PostProcessSettings.bOverride_VignetteIntensity = true;
	CockpitCamera->PostProcessSettings.VignetteIntensity = 0.0f;

	// OpenXR Motion Controllers
	LeftController = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("LeftController"));
	LeftController->SetupAttachment(VROrigin);
	LeftController->SetTrackingMotionSource(FName(TEXT("Left")));

	RightController = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightController"));
	RightController->SetupAttachment(VROrigin);
	RightController->SetTrackingMotionSource(FName(TEXT("Right")));

	LeftControllerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftControllerMesh"));
	LeftControllerMesh->SetupAttachment(LeftController);
	LeftControllerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LeftControllerMesh->SetRelativeScale3D(FVector(0.08f, 0.04f, 0.04f));

	RightControllerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightControllerMesh"));
	RightControllerMesh->SetupAttachment(RightController);
	RightControllerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RightControllerMesh->SetRelativeScale3D(FVector(0.08f, 0.04f, 0.04f));

	// Procedural cockpit canopy frame (First Man tactile aluminum/matte frame aesthetic)
	CanopyDashboard = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CanopyDashboard"));
	CanopyDashboard->SetupAttachment(HullCollision);
	CanopyDashboard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CanopyDashboard->SetRelativeLocation(FVector(105.0f, 0.0f, -40.0f));
	CanopyDashboard->SetRelativeScale3D(FVector(0.45f, 1.85f, 0.35f));

	CanopyLeftStrut = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CanopyLeftStrut"));
	CanopyLeftStrut->SetupAttachment(HullCollision);
	CanopyLeftStrut->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CanopyLeftStrut->SetRelativeLocation(FVector(115.0f, -92.0f, 38.0f));
	CanopyLeftStrut->SetRelativeRotation(FRotator(24.0f, 0.0f, 8.0f));
	CanopyLeftStrut->SetRelativeScale3D(FVector(0.06f, 0.06f, 1.35f));

	CanopyRightStrut = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CanopyRightStrut"));
	CanopyRightStrut->SetupAttachment(HullCollision);
	CanopyRightStrut->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CanopyRightStrut->SetRelativeLocation(FVector(115.0f, 92.0f, 38.0f));
	CanopyRightStrut->SetRelativeRotation(FRotator(24.0f, 0.0f, -8.0f));
	CanopyRightStrut->SetRelativeScale3D(FVector(0.06f, 0.06f, 1.35f));

	CanopyTopArch = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CanopyTopArch"));
	CanopyTopArch->SetupAttachment(HullCollision);
	CanopyTopArch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CanopyTopArch->SetRelativeLocation(FVector(88.0f, 0.0f, 98.0f));
	CanopyTopArch->SetRelativeScale3D(FVector(0.10f, 1.85f, 0.07f));

	CockpitAmbientLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CockpitAmbientLight"));
	CockpitAmbientLight->SetupAttachment(HullCollision);
	CockpitAmbientLight->SetRelativeLocation(FVector(65.0f, 0.0f, 65.0f));
	CockpitAmbientLight->SetIntensity(1200.0f);
	CockpitAmbientLight->SetAttenuationRadius(350.0f);
	CockpitAmbientLight->SetLightColor(FLinearColor(0.32f, 0.65f, 0.95f));

	// 3 Diegetic Multi-Window Spatial Telemetry Panels (concave pilot-facing arc: Left / Center / Right)
	// Note: UTextRenderComponent children are rotated +180 deg yaw (facing panel local -X),
	// so negative pitch tilts -X upward toward pilot eye height and -/+28 yaw wraps panels inward.
	LeftPanelBacking = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftPanelBacking"));
	LeftPanelBacking->SetupAttachment(HullCollision);
	LeftPanelBacking->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LeftPanelBacking->SetRelativeLocation(FVector(102.0f, -64.0f, 4.0f));
	LeftPanelBacking->SetRelativeRotation(FRotator(-12.0f, -28.0f, 0.0f));
	LeftPanelBacking->SetRelativeScale3D(FVector(0.02f, 0.60f, 0.40f));

	CenterPanelBacking = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CenterPanelBacking"));
	CenterPanelBacking->SetupAttachment(HullCollision);
	CenterPanelBacking->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CenterPanelBacking->SetRelativeLocation(FVector(116.0f, 0.0f, -2.0f));
	CenterPanelBacking->SetRelativeRotation(FRotator(-16.0f, 0.0f, 0.0f));
	CenterPanelBacking->SetRelativeScale3D(FVector(0.02f, 0.66f, 0.42f));

	RightPanelBacking = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightPanelBacking"));
	RightPanelBacking->SetupAttachment(HullCollision);
	RightPanelBacking->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RightPanelBacking->SetRelativeLocation(FVector(102.0f, 64.0f, 4.0f));
	RightPanelBacking->SetRelativeRotation(FRotator(-12.0f, 28.0f, 0.0f));
	RightPanelBacking->SetRelativeScale3D(FVector(0.02f, 0.60f, 0.40f));

	// Diegetic Text Renders facing pilot (-X direction, rotated 180 yaw relative to panel)
	LeftTelemetryText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LeftTelemetryText"));
	LeftTelemetryText->SetupAttachment(LeftPanelBacking);
	LeftTelemetryText->SetRelativeLocation(FVector(-62.0f, 0.0f, 0.0f));
	LeftTelemetryText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	LeftTelemetryText->SetRelativeScale3D(FVector(50.0f, 1.66f, 2.5f));
	LeftTelemetryText->SetHorizontalAlignment(EHTA_Center);
	LeftTelemetryText->SetVerticalAlignment(EVRTA_TextCenter);
	LeftTelemetryText->SetWorldSize(3.2f);
	LeftTelemetryText->SetTextRenderColor(FColor(95, 225, 255, 255));

	CenterAttitudeText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CenterAttitudeText"));
	CenterAttitudeText->SetupAttachment(CenterPanelBacking);
	CenterAttitudeText->SetRelativeLocation(FVector(-62.0f, 0.0f, 0.0f));
	CenterAttitudeText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	CenterAttitudeText->SetRelativeScale3D(FVector(50.0f, 1.51f, 2.38f));
	CenterAttitudeText->SetHorizontalAlignment(EHTA_Center);
	CenterAttitudeText->SetVerticalAlignment(EVRTA_TextCenter);
	CenterAttitudeText->SetWorldSize(3.1f);
	CenterAttitudeText->SetTextRenderColor(FColor(255, 215, 110, 255));

	RightCommsText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RightCommsText"));
	RightCommsText->SetupAttachment(RightPanelBacking);
	RightCommsText->SetRelativeLocation(FVector(-62.0f, 0.0f, 0.0f));
	RightCommsText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	RightCommsText->SetRelativeScale3D(FVector(50.0f, 1.66f, 2.5f));
	RightCommsText->SetHorizontalAlignment(EHTA_Center);
	RightCommsText->SetVerticalAlignment(EVRTA_TextCenter);
	RightCommsText->SetWorldSize(3.0f);
	RightCommsText->SetTextRenderColor(FColor(140, 255, 185, 255));

	// Optional UMG World-Space widget anchors (front +X faces pilot eye-line in concave arc)
	LeftSpatialWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("LeftSpatialWidget"));
	LeftSpatialWidget->SetupAttachment(HullCollision);
	LeftSpatialWidget->SetWidgetSpace(EWidgetSpace::World);
	LeftSpatialWidget->SetDrawSize(FVector2D(640.0f, 420.0f));
	LeftSpatialWidget->SetRelativeLocation(FVector(100.0f, -64.0f, 4.0f));
	LeftSpatialWidget->SetRelativeRotation(FRotator(12.0f, 152.0f, 0.0f));
	LeftSpatialWidget->SetRelativeScale3D(FVector(0.08f));
	LeftSpatialWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	CenterSpatialWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("CenterSpatialWidget"));
	CenterSpatialWidget->SetupAttachment(HullCollision);
	CenterSpatialWidget->SetWidgetSpace(EWidgetSpace::World);
	CenterSpatialWidget->SetDrawSize(FVector2D(720.0f, 440.0f));
	CenterSpatialWidget->SetRelativeLocation(FVector(114.0f, 0.0f, -2.0f));
	CenterSpatialWidget->SetRelativeRotation(FRotator(16.0f, 180.0f, 0.0f));
	CenterSpatialWidget->SetRelativeScale3D(FVector(0.08f));
	CenterSpatialWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	RightSpatialWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("RightSpatialWidget"));
	RightSpatialWidget->SetupAttachment(HullCollision);
	RightSpatialWidget->SetWidgetSpace(EWidgetSpace::World);
	RightSpatialWidget->SetDrawSize(FVector2D(640.0f, 420.0f));
	RightSpatialWidget->SetRelativeLocation(FVector(100.0f, 64.0f, 4.0f));
	RightSpatialWidget->SetRelativeRotation(FRotator(12.0f, -152.0f, 0.0f));
	RightSpatialWidget->SetRelativeScale3D(FVector(0.08f));
	RightSpatialWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Spatialized RCS thruster audio
	ThrusterAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("ThrusterAudioComponent"));
	ThrusterAudioComponent->SetupAttachment(HullCollision);
	ThrusterAudioComponent->SetRelativeLocation(FVector(-90.0f, 0.0f, -25.0f));
	ThrusterAudioComponent->bAutoActivate = false;

	// Assign standard engine BasicShape cube mesh so cockpit is immediately visible with zero custom assets
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		UStaticMesh* CubeMesh = CubeMeshFinder.Object;
		CanopyDashboard->SetStaticMesh(CubeMesh);
		CanopyLeftStrut->SetStaticMesh(CubeMesh);
		CanopyRightStrut->SetStaticMesh(CubeMesh);
		CanopyTopArch->SetStaticMesh(CubeMesh);
		LeftPanelBacking->SetStaticMesh(CubeMesh);
		CenterPanelBacking->SetStaticMesh(CubeMesh);
		RightPanelBacking->SetStaticMesh(CubeMesh);
		LeftControllerMesh->SetStaticMesh(CubeMesh);
		RightControllerMesh->SetStaticMesh(CubeMesh);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMatFinder.Succeeded())
	{
		UMaterialInterface* BaseMat = BaseMatFinder.Object;
		CanopyDashboard->SetMaterial(0, BaseMat);
		CanopyLeftStrut->SetMaterial(0, BaseMat);
		CanopyRightStrut->SetMaterial(0, BaseMat);
		CanopyTopArch->SetMaterial(0, BaseMat);
		LeftPanelBacking->SetMaterial(0, BaseMat);
		CenterPanelBacking->SetMaterial(0, BaseMat);
		RightPanelBacking->SetMaterial(0, BaseMat);
		LeftControllerMesh->SetMaterial(0, BaseMat);
		RightControllerMesh->SetMaterial(0, BaseMat);
	}
}

void AFarsideCockpitPawn::BeginPlay()
{
	Super::BeginPlay();

	SetupProceduralCanopyVisuals();
	SetupProceduralThrusterAudio();
	SyncTrackingOriginForCockpit();

	// Give subtle orbital drift velocity on entry for Gravity-style orbital inertia tension
	LinearVelocityCMPS = FVector(120.0f, -45.0f, -140.0f);
	AngularVelocityDegPS = FVector(1.5f, 0.0f, -2.5f);

	RefreshDiegeticSpatialPanels();
}

void AFarsideCockpitPawn::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ThrusterAudioComponent)
	{
		ThrusterAudioComponent->Stop();
	}
	Super::EndPlay(EndPlayReason);
}

void AFarsideCockpitPawn::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	ClearHeldInputStates();
	SyncTrackingOriginForCockpit();

	if (APlayerController* PC = Cast<APlayerController>(NewController))
	{
		PC->bShowMouseCursor = false;
	}
	RefreshDiegeticSpatialPanels();
}

void AFarsideCockpitPawn::UnPossessed()
{
	ClearHeldInputStates();
	Super::UnPossessed();
}

void AFarsideCockpitPawn::ClearHeldInputStates()
{
	bKeyForward = false;
	bKeyBackward = false;
	bKeyLeft = false;
	bKeyRight = false;
	bKeyUp = false;
	bKeyDown = false;
	bKeyRetroBrake = false;
	bKeyDampener = false;
	bRightMouseLook = false;
	GamepadMoveInput = FVector2D::ZeroVector;
	GamepadLookInput = FVector2D::ZeroVector;
	GamepadLeftTrigger = 0.0f;
	GamepadRightTrigger = 0.0f;
}

void AFarsideCockpitPawn::SetupProceduralCanopyVisuals()
{
	ApplyTintToStaticMesh(CanopyDashboard, FLinearColor(0.06f, 0.07f, 0.09f));
	ApplyTintToStaticMesh(CanopyLeftStrut, FLinearColor(0.11f, 0.12f, 0.14f));
	ApplyTintToStaticMesh(CanopyRightStrut, FLinearColor(0.11f, 0.12f, 0.14f));
	ApplyTintToStaticMesh(CanopyTopArch, FLinearColor(0.09f, 0.10f, 0.12f));
	ApplyTintToStaticMesh(LeftPanelBacking, FLinearColor(0.02f, 0.05f, 0.09f));
	ApplyTintToStaticMesh(CenterPanelBacking, FLinearColor(0.03f, 0.04f, 0.07f));
	ApplyTintToStaticMesh(RightPanelBacking, FLinearColor(0.02f, 0.07f, 0.06f));
	ApplyTintToStaticMesh(LeftControllerMesh, FLinearColor(0.15f, 0.65f, 0.95f));
	ApplyTintToStaticMesh(RightControllerMesh, FLinearColor(0.95f, 0.60f, 0.15f));
}

void AFarsideCockpitPawn::SetupProceduralThrusterAudio()
{
	if (!ThrusterAudioComponent)
	{
		return;
	}

	ProceduralThrusterWave = NewObject<USoundWaveProcedural>(this);
	if (!ProceduralThrusterWave)
	{
		return;
	}

	ProceduralThrusterWave->SetSampleRate(22050);
	ProceduralThrusterWave->NumChannels = 1;
	ProceduralThrusterWave->Duration = INDEFINITELY_LOOPING_DURATION;
	ProceduralThrusterWave->bLooping = false;
	ProceduralThrusterWave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;

	FSoundAttenuationSettings Attenuation;
	Attenuation.bSpatialize = true;
	Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	Attenuation.AttenuationShapeExtents = FVector(120.0f);
	Attenuation.FalloffDistance = 1800.0f;

	// Pre-queue one quiet PCM frame before Play() to prevent initial buffer underrun in AudioMixer
	TArray<int16> WarmupPcm;
	WarmupPcm.Init(0, 22050 / 10);
	ProceduralThrusterWave->QueueAudio(reinterpret_cast<const uint8*>(WarmupPcm.GetData()), WarmupPcm.Num() * static_cast<int32>(sizeof(int16)));

	ThrusterAudioComponent->bOverrideAttenuation = true;
	ThrusterAudioComponent->AttenuationOverrides = Attenuation;
	ThrusterAudioComponent->SetSound(ProceduralThrusterWave);
	ThrusterAudioComponent->SetVolumeMultiplier(0.05f);
	ThrusterAudioComponent->Play();
}

void AFarsideCockpitPawn::FeedProceduralThrusterAudio(float ThrustNormalized)
{
	if (!ProceduralThrusterWave || !ThrusterAudioComponent || !ThrusterAudioComponent->IsPlaying())
	{
		return;
	}

	const int32 SampleRate = 22050;
	const int32 LowWaterBytes = (SampleRate / 5) * static_cast<int32>(sizeof(int16));
	if (ProceduralThrusterWave->GetAvailableAudioByteCount() >= LowWaterBytes)
	{
		return;
	}

	const int32 NumSamples = SampleRate / 10;
	TArray<int16> PcmBuffer;
	PcmBuffer.SetNumUninitialized(NumSamples);

	const float ClampedThrust = FMath::Clamp(ThrustNormalized, 0.0f, 1.0f);
	const double BaseFreq = 58.0 + 42.0 * static_cast<double>(ClampedThrust);
	const double PhaseStep = (2.0 * PI * BaseFreq) / static_cast<double>(SampleRate);
	const float Amplitude = 1200.0f + 7800.0f * ClampedThrust;

	for (int32 Index = 0; Index < NumSamples; ++Index)
	{
		// Deterministic xorshift noise mixed with deep hull harmonic rumble
		AudioNoiseState ^= AudioNoiseState << 13;
		AudioNoiseState ^= AudioNoiseState >> 17;
		AudioNoiseState ^= AudioNoiseState << 5;
		const float WhiteNoise = (static_cast<float>(AudioNoiseState & 0xFFFFu) / 32768.0f) - 1.0f;
		const float SineTone = FMath::Sin(static_cast<float>(AudioWavePhase));
		const float Sample = (SineTone * 0.65f + WhiteNoise * (0.12f + 0.35f * ClampedThrust)) * Amplitude;

		PcmBuffer[Index] = static_cast<int16>(FMath::Clamp(Sample, -28000.0f, 28000.0f));
		AudioWavePhase += PhaseStep;
		if (AudioWavePhase >= 2.0 * PI)
		{
			AudioWavePhase -= 2.0 * PI;
		}
	}

	ProceduralThrusterWave->QueueAudio(reinterpret_cast<const uint8*>(PcmBuffer.GetData()), NumSamples * static_cast<int32>(sizeof(int16)));
	ThrusterAudioComponent->SetVolumeMultiplier(0.06f + 0.42f * ClampedThrust);
}

void AFarsideCockpitPawn::SyncTrackingOriginForCockpit()
{
	if (UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())
	{
		UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::Local);
		CockpitCamera->bLockToHmd = true;
		if (LeftControllerMesh)  { LeftControllerMesh->SetVisibility(true); }
		if (RightControllerMesh) { RightControllerMesh->SetVisibility(true); }
	}
	else
	{
		CockpitCamera->bLockToHmd = false;
		if (LeftControllerMesh)  { LeftControllerMesh->SetVisibility(false); }
		if (RightControllerMesh) { RightControllerMesh->SetVisibility(false); }
	}
}

void AFarsideCockpitPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (!PlayerInputComponent)
	{
		return;
	}

	// Desktop KB/M flight & mission bindings (works immediately in -nohmd mode with zero InputAction .uassets)
	PlayerInputComponent->BindKey(EKeys::W, IE_Pressed,  this, &AFarsideCockpitPawn::HandleForwardPressed);
	PlayerInputComponent->BindKey(EKeys::W, IE_Released, this, &AFarsideCockpitPawn::HandleForwardReleased);
	PlayerInputComponent->BindKey(EKeys::S, IE_Pressed,  this, &AFarsideCockpitPawn::HandleBackwardPressed);
	PlayerInputComponent->BindKey(EKeys::S, IE_Released, this, &AFarsideCockpitPawn::HandleBackwardReleased);
	PlayerInputComponent->BindKey(EKeys::A, IE_Pressed,  this, &AFarsideCockpitPawn::HandleLeftPressed);
	PlayerInputComponent->BindKey(EKeys::A, IE_Released, this, &AFarsideCockpitPawn::HandleLeftReleased);
	PlayerInputComponent->BindKey(EKeys::D, IE_Pressed,  this, &AFarsideCockpitPawn::HandleRightPressed);
	PlayerInputComponent->BindKey(EKeys::D, IE_Released, this, &AFarsideCockpitPawn::HandleRightReleased);
	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed,  this, &AFarsideCockpitPawn::HandleUpPressed);
	PlayerInputComponent->BindKey(EKeys::E, IE_Released, this, &AFarsideCockpitPawn::HandleUpReleased);
	PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed,  this, &AFarsideCockpitPawn::HandleDownPressed);
	PlayerInputComponent->BindKey(EKeys::Q, IE_Released, this, &AFarsideCockpitPawn::HandleDownReleased);

	PlayerInputComponent->BindKey(EKeys::SpaceBar,  IE_Pressed,  this, &AFarsideCockpitPawn::HandleRetroBrakePressed);
	PlayerInputComponent->BindKey(EKeys::SpaceBar,  IE_Released, this, &AFarsideCockpitPawn::HandleRetroBrakeReleased);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed,  this, &AFarsideCockpitPawn::HandleDampenerPressed);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &AFarsideCockpitPawn::HandleDampenerReleased);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed,  this, &AFarsideCockpitPawn::HandleRMBPressed);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &AFarsideCockpitPawn::HandleRMBReleased);

	PlayerInputComponent->BindKey(EKeys::F,     IE_Pressed, this, &AFarsideCockpitPawn::HandleInteractPressed);
	PlayerInputComponent->BindKey(EKeys::R,     IE_Pressed, this, &AFarsideCockpitPawn::HandleRetryPressed);
	PlayerInputComponent->BindKey(EKeys::One,   IE_Pressed, this, &AFarsideCockpitPawn::HandleChoice1Pressed);
	PlayerInputComponent->BindKey(EKeys::Two,   IE_Pressed, this, &AFarsideCockpitPawn::HandleChoice2Pressed);
	PlayerInputComponent->BindKey(EKeys::Three, IE_Pressed, this, &AFarsideCockpitPawn::HandleChoice3Pressed);
	PlayerInputComponent->BindKey(EKeys::F5,    IE_Pressed, this, &AFarsideCockpitPawn::HandleQuickSavePressed);
	PlayerInputComponent->BindKey(EKeys::F9,    IE_Pressed, this, &AFarsideCockpitPawn::HandleQuickLoadPressed);
	PlayerInputComponent->BindKey(EKeys::V,     IE_Pressed, this, &AFarsideCockpitPawn::HandleToggleVignettePressed);
	PlayerInputComponent->BindKey(EKeys::T,     IE_Pressed, this, &AFarsideCockpitPawn::HandleToggleTurnModePressed);

	PlayerInputComponent->BindAxisKey(EKeys::MouseX, this, &AFarsideCockpitPawn::HandleMouseX);
	PlayerInputComponent->BindAxisKey(EKeys::MouseY, this, &AFarsideCockpitPawn::HandleMouseY);

	// Standard Gamepad / XR-mapped buttons (always valid in InputCoreTypes.h)
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Bottom, IE_Pressed,  this, &AFarsideCockpitPawn::HandleInteractPressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Right,  IE_Pressed,  this, &AFarsideCockpitPawn::HandleRetryPressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_LeftShoulder,      IE_Pressed,  this, &AFarsideCockpitPawn::HandleDampenerPressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_LeftShoulder,      IE_Released, this, &AFarsideCockpitPawn::HandleDampenerReleased);
	PlayerInputComponent->BindKey(EKeys::Gamepad_RightShoulder,     IE_Pressed,  this, &AFarsideCockpitPawn::HandleRetroBrakePressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_RightShoulder,     IE_Released, this, &AFarsideCockpitPawn::HandleRetroBrakeReleased);

	// Register multi-profile axes via 1-arg BindAxisKey and poll strongest magnitude in Tick()
	// so idle controller aliases (e.g. OculusTouch vs Gamepad vs PICO) NEVER overwrite active thumbstick input with 0.
	LeftXAxisKeys.Reset();
	LeftYAxisKeys.Reset();
	RightXAxisKeys.Reset();
	RightYAxisKeys.Reset();
	LeftTriggerAxisKeys.Reset();
	RightTriggerAxisKeys.Reset();

	auto RegisterAxisKey = [PlayerInputComponent](const FKey& Key, TArray<FKey>& Bucket)
	{
		if (Key.IsValid() && EKeys::GetKeyDetails(Key).IsValid())
		{
			PlayerInputComponent->BindAxisKey(Key);
			Bucket.AddUnique(Key);
		}
	};
	auto RegisterOptionalAxisName = [&RegisterAxisKey](const TCHAR* AxisName, TArray<FKey>& Bucket)
	{
		RegisterAxisKey(FKey(FName(AxisName)), Bucket);
	};

	RegisterAxisKey(EKeys::Gamepad_LeftX,            LeftXAxisKeys);
	RegisterAxisKey(EKeys::Gamepad_LeftY,            LeftYAxisKeys);
	RegisterAxisKey(EKeys::Gamepad_RightX,           RightXAxisKeys);
	RegisterAxisKey(EKeys::Gamepad_RightY,           RightYAxisKeys);
	RegisterAxisKey(EKeys::Gamepad_LeftTriggerAxis,  LeftTriggerAxisKeys);
	RegisterAxisKey(EKeys::Gamepad_RightTriggerAxis, RightTriggerAxisKeys);

	// Runtime-safe OpenXR / PICO / OculusTouch / Generic MotionController bindings
	auto BindOptionalKey = [PlayerInputComponent, this](const TCHAR* KeyName, EInputEvent Event, void (AFarsideCockpitPawn::*Method)())
	{
		const FKey Key{FName(KeyName)};
		if (EKeys::GetKeyDetails(Key).IsValid())
		{
			PlayerInputComponent->BindKey(Key, Event, this, Method);
		}
	};

	BindOptionalKey(TEXT("MotionController_Right_Trigger"),     IE_Pressed,  &AFarsideCockpitPawn::HandleInteractPressed);
	BindOptionalKey(TEXT("OculusTouch_Right_Trigger_Click"),    IE_Pressed,  &AFarsideCockpitPawn::HandleInteractPressed);
	BindOptionalKey(TEXT("PICO_Right_Trigger_Click"),           IE_Pressed,  &AFarsideCockpitPawn::HandleInteractPressed);
	BindOptionalKey(TEXT("MotionController_Left_Trigger"),      IE_Pressed,  &AFarsideCockpitPawn::HandleRetroBrakePressed);
	BindOptionalKey(TEXT("MotionController_Left_Trigger"),      IE_Released, &AFarsideCockpitPawn::HandleRetroBrakeReleased);
	BindOptionalKey(TEXT("OculusTouch_Left_Trigger_Click"),     IE_Pressed,  &AFarsideCockpitPawn::HandleRetroBrakePressed);
	BindOptionalKey(TEXT("OculusTouch_Left_Trigger_Click"),     IE_Released, &AFarsideCockpitPawn::HandleRetroBrakeReleased);
	BindOptionalKey(TEXT("PICO_Left_Trigger_Click"),            IE_Pressed,  &AFarsideCockpitPawn::HandleRetroBrakePressed);
	BindOptionalKey(TEXT("PICO_Left_Trigger_Click"),            IE_Released, &AFarsideCockpitPawn::HandleRetroBrakeReleased);
	BindOptionalKey(TEXT("MotionController_Left_Grip1"),        IE_Pressed,  &AFarsideCockpitPawn::HandleDampenerPressed);
	BindOptionalKey(TEXT("MotionController_Left_Grip1"),        IE_Released, &AFarsideCockpitPawn::HandleDampenerReleased);
	BindOptionalKey(TEXT("OculusTouch_Left_Grip_Click"),        IE_Pressed,  &AFarsideCockpitPawn::HandleDampenerPressed);
	BindOptionalKey(TEXT("OculusTouch_Left_Grip_Click"),        IE_Released, &AFarsideCockpitPawn::HandleDampenerReleased);
	BindOptionalKey(TEXT("PICO_Left_Grip_Click"),               IE_Pressed,  &AFarsideCockpitPawn::HandleDampenerPressed);
	BindOptionalKey(TEXT("PICO_Left_Grip_Click"),               IE_Released, &AFarsideCockpitPawn::HandleDampenerReleased);
	BindOptionalKey(TEXT("MotionController_Right_Grip1"),       IE_Pressed,  &AFarsideCockpitPawn::HandleRetryPressed);
	BindOptionalKey(TEXT("OculusTouch_Right_B_Click"),          IE_Pressed,  &AFarsideCockpitPawn::HandleRetryPressed);
	BindOptionalKey(TEXT("PICO_Right_B_Click"),                 IE_Pressed,  &AFarsideCockpitPawn::HandleRetryPressed);
	BindOptionalKey(TEXT("OculusTouch_Right_A_Click"),          IE_Pressed,  &AFarsideCockpitPawn::HandleInteractPressed);
	BindOptionalKey(TEXT("PICO_Right_A_Click"),                 IE_Pressed,  &AFarsideCockpitPawn::HandleInteractPressed);
	BindOptionalKey(TEXT("OculusTouch_Left_X_Click"),           IE_Pressed,  &AFarsideCockpitPawn::HandleQuickSavePressed);
	BindOptionalKey(TEXT("PICO_Left_X_Click"),                  IE_Pressed,  &AFarsideCockpitPawn::HandleQuickSavePressed);
	BindOptionalKey(TEXT("OculusTouch_Left_Y_Click"),           IE_Pressed,  &AFarsideCockpitPawn::HandleToggleVignettePressed);
	BindOptionalKey(TEXT("PICO_Left_Y_Click"),                  IE_Pressed,  &AFarsideCockpitPawn::HandleToggleVignettePressed);

	RegisterOptionalAxisName(TEXT("MotionController_Left_Thumbstick_X"),  LeftXAxisKeys);
	RegisterOptionalAxisName(TEXT("MotionController_Left_Thumbstick_Y"),  LeftYAxisKeys);
	RegisterOptionalAxisName(TEXT("MotionController_Right_Thumbstick_X"), RightXAxisKeys);
	RegisterOptionalAxisName(TEXT("MotionController_Right_Thumbstick_Y"), RightYAxisKeys);
	RegisterOptionalAxisName(TEXT("OculusTouch_Left_Thumbstick_X"),       LeftXAxisKeys);
	RegisterOptionalAxisName(TEXT("OculusTouch_Left_Thumbstick_Y"),       LeftYAxisKeys);
	RegisterOptionalAxisName(TEXT("OculusTouch_Right_Thumbstick_X"),      RightXAxisKeys);
	RegisterOptionalAxisName(TEXT("OculusTouch_Right_Thumbstick_Y"),      RightYAxisKeys);
	RegisterOptionalAxisName(TEXT("PICO_Left_Thumbstick_X"),              LeftXAxisKeys);
	RegisterOptionalAxisName(TEXT("PICO_Left_Thumbstick_Y"),              LeftYAxisKeys);
	RegisterOptionalAxisName(TEXT("PICO_Right_Thumbstick_X"),             RightXAxisKeys);
	RegisterOptionalAxisName(TEXT("PICO_Right_Thumbstick_Y"),             RightYAxisKeys);
	RegisterOptionalAxisName(TEXT("MotionController_Left_TriggerAxis"),   LeftTriggerAxisKeys);
	RegisterOptionalAxisName(TEXT("MotionController_Right_TriggerAxis"),  RightTriggerAxisKeys);
	RegisterOptionalAxisName(TEXT("OculusTouch_Left_Trigger_Axis"),       LeftTriggerAxisKeys);
	RegisterOptionalAxisName(TEXT("OculusTouch_Right_Trigger_Axis"),      RightTriggerAxisKeys);
	RegisterOptionalAxisName(TEXT("PICO_Left_Trigger_Axis"),              LeftTriggerAxisKeys);
	RegisterOptionalAxisName(TEXT("PICO_Right_Trigger_Axis"),             RightTriggerAxisKeys);
}

float AFarsideCockpitPawn::SampleStrongestAxis(const TArray<FKey>& Keys) const
{
	if (!InputComponent)
	{
		return 0.0f;
	}
	float BestValue = 0.0f;
	for (const FKey& Key : Keys)
	{
		const float Val = InputComponent->GetAxisKeyValue(Key);
		if (FMath::Abs(Val) > FMath::Abs(BestValue))
		{
			BestValue = Val;
		}
	}
	return BestValue;
}

void AFarsideCockpitPawn::PollBoundInputAxes()
{
	GamepadMoveInput.Y = SampleStrongestAxis(LeftXAxisKeys);
	GamepadMoveInput.X = SampleStrongestAxis(LeftYAxisKeys);
	GamepadLookInput.Y = SampleStrongestAxis(RightXAxisKeys);
	GamepadLookInput.X = SampleStrongestAxis(RightYAxisKeys);
	GamepadLeftTrigger = SampleStrongestAxis(LeftTriggerAxisKeys);
	GamepadRightTrigger = SampleStrongestAxis(RightTriggerAxisKeys);
}

void AFarsideCockpitPawn::HandleMouseX(float Value)
{
	if (FMath::IsNearlyZero(Value) || UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())
	{
		return;
	}
	if (bRightMouseLook)
	{
		DesktopLookYawDeg = FMath::Clamp(DesktopLookYawDeg + Value * 1.8f, -65.0f, 65.0f);
	}
	else if (!bIsLanded)
	{
		AngularVelocityDegPS.Z = FMath::Clamp(AngularVelocityDegPS.Z + Value * 14.0f, -MaxAngularSpeedDegPS, MaxAngularSpeedDegPS);
	}
}

void AFarsideCockpitPawn::HandleMouseY(float Value)
{
	if (FMath::IsNearlyZero(Value) || UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())
	{
		return;
	}
	if (bRightMouseLook)
	{
		DesktopLookPitchDeg = FMath::Clamp(DesktopLookPitchDeg + Value * 1.6f, -45.0f, 45.0f);
	}
	else if (!bIsLanded)
	{
		AngularVelocityDegPS.Y = FMath::Clamp(AngularVelocityDegPS.Y + Value * 11.0f, -MaxAngularSpeedDegPS, MaxAngularSpeedDegPS);
	}
}

void AFarsideCockpitPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float ClampedDelta = FMath::Clamp(DeltaTime, 0.0001f, 0.1f);
	MissionPhaseTimer += ClampedDelta;
	if (TransientBannerTimer > 0.0f)
	{
		TransientBannerTimer = FMath::Max(0.0f, TransientBannerTimer - ClampedDelta);
	}

	PollBoundInputAxes();
	ApplyDesktopCameraOrientation(ClampedDelta);
	StepFlightPhysics(ClampedDelta);
	UpdateComfortVignette(ClampedDelta, CurrentThrustImpulse);
	FeedProceduralThrusterAudio(CurrentThrustImpulse);

	HudRefreshAccumulator += ClampedDelta;
	if (HudRefreshAccumulator >= 0.08f)
	{
		HudRefreshAccumulator = 0.0f;
		RefreshDiegeticSpatialPanels();
	}

	// Clear single-frame autopilot override after consuming it
	bHasAutopilotOverride = false;
}

void AFarsideCockpitPawn::ApplyDesktopCameraOrientation(float DeltaTime)
{
	if (!CockpitCamera || UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())
	{
		return;
	}

	if (!bRightMouseLook)
	{
		DesktopLookYawDeg = FMath::FInterpTo(DesktopLookYawDeg, 0.0f, DeltaTime, 3.0f);
		DesktopLookPitchDeg = FMath::FInterpTo(DesktopLookPitchDeg, -6.0f, DeltaTime, 3.0f);
	}
	CockpitCamera->SetRelativeRotation(FRotator(DesktopLookPitchDeg, DesktopLookYawDeg, 0.0f));
}

void AFarsideCockpitPawn::StepFlightPhysics(float DeltaTime)
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	const EFarsideMissionPhase Phase = GI ? GI->GetMissionPhase() : EFarsideMissionPhase::ManualLanding;

	// Handle Return Burn ascent sequence (Ending A)
	if (bInReturnBurnAscent)
	{
		CurrentThrustImpulse = 1.0f;
		LinearVelocityCMPS.Z = FMath::Min(LinearVelocityCMPS.Z + 620.0f * DeltaTime, 2200.0f);
		AddActorWorldOffset(LinearVelocityCMPS * DeltaTime, false);
		Telemetry.AltitudeMeters += (LinearVelocityCMPS.Z * DeltaTime) * 0.01f;
		Telemetry.VerticalSpeedMPS = LinearVelocityCMPS.Z * 0.01f;
		return;
	}

	// Automatic orbital blackout transition during early orbital entry
	if (GI && !bIsLanded)
	{
		if (Phase == EFarsideMissionPhase::OrbitalWake && MissionPhaseTimer >= OrbitalDriftDurationSeconds * 0.45f)
		{
			GI->SetMissionPhase(EFarsideMissionPhase::DriftBlackout, TEXT("Entered lunar farside radio shadow"));
		}
		else if (Phase == EFarsideMissionPhase::DriftBlackout && MissionPhaseTimer >= OrbitalDriftDurationSeconds)
		{
			GI->SetMissionPhase(EFarsideMissionPhase::ManualLanding, TEXT("Landing radar acquired lunar horizon"));
		}
	}

	if (bIsLanded || Phase == EFarsideMissionPhase::CrashRetry)
	{
		CurrentThrustImpulse = 0.0f;
		LinearVelocityCMPS = FVector::ZeroVector;
		AngularVelocityDegPS = FVector::ZeroVector;
		FHitResult EmptyHit;
		EvaluateLandingRadarAndTouchdown(DeltaTime, false, EmptyHit);
		return;
	}

	// Gather local thrust & attitude inputs (player or soak autopilot)
	FVector LocalThrust = FVector::ZeroVector;
	FVector LocalTorque = FVector::ZeroVector;
	bool bRetroBrake = bKeyRetroBrake || (GamepadLeftTrigger > 0.35f);
	bool bPrecisionDampener = bKeyDampener || (GamepadRightTrigger > 0.35f);

	if (bHasAutopilotOverride)
	{
		LocalThrust = AutopilotThrust;
		LocalTorque = AutopilotTorque;
		bRetroBrake = bAutopilotRetroBrake;
		bPrecisionDampener = bAutopilotDampener;
	}
	else
	{
		LocalThrust.X = (bKeyForward ? 1.0f : 0.0f) - (bKeyBackward ? 1.0f : 0.0f) + GamepadMoveInput.X;
		LocalThrust.Y = (bKeyRight ? 1.0f : 0.0f) - (bKeyLeft ? 1.0f : 0.0f) + GamepadMoveInput.Y;
		LocalThrust.Z = (bKeyUp ? 1.0f : 0.0f) - (bKeyDown ? 1.0f : 0.0f);

		LocalTorque.Z = GamepadLookInput.Y; // Yaw
		LocalTorque.Y = GamepadLookInput.X; // Pitch
	}

	LocalThrust = LocalThrust.GetClampedToMaxSize(1.0f);
	LocalTorque = LocalTorque.GetClampedToMaxSize(1.0f);

	float ActiveThrustMag = 0.0f;
	const bool bHasFuel = FuelRemainingPct > 0.01f;

	if (bHasFuel)
	{
		// Apply manual 6-DOF RCS translation in ship local space
		if (!LocalThrust.IsNearlyZero())
		{
			const FVector WorldThrustDir = GetActorTransform().TransformVectorNoScale(LocalThrust);
			LinearVelocityCMPS += WorldThrustDir * LinearThrustAccelCMPS2 * DeltaTime;
			ActiveThrustMag = FMath::Max(ActiveThrustMag, LocalThrust.Size());
		}

		// Apply retro-brake directly opposing velocity vector (authentic manual lunar braking)
		if (bRetroBrake && LinearVelocityCMPS.SizeSquared() > 16.0f)
		{
			const FVector BrakeDir = -LinearVelocityCMPS.GetSafeNormal();
			const float BrakeDelta = RetroBrakeAccelCMPS2 * DeltaTime;
			if (LinearVelocityCMPS.Size() <= BrakeDelta)
			{
				LinearVelocityCMPS = FVector::ZeroVector;
			}
			else
			{
				LinearVelocityCMPS += BrakeDir * BrakeDelta;
			}
			ActiveThrustMag = FMath::Max(ActiveThrustMag, 0.95f);
		}

		// Apply precision SAS angular & linear stabilizer
		if (bPrecisionDampener)
		{
			LinearVelocityCMPS = FMath::VInterpTo(LinearVelocityCMPS, FVector::ZeroVector, DeltaTime, 2.2f);
			AngularVelocityDegPS = FMath::VInterpTo(AngularVelocityDegPS, FVector::ZeroVector, DeltaTime, 4.5f);
			ActiveThrustMag = FMath::Max(ActiveThrustMag, 0.45f);
		}

		// Angular RCS torque
		if (!LocalTorque.IsNearlyZero())
		{
			AngularVelocityDegPS += LocalTorque * AngularThrustDegPS2 * DeltaTime;
			AngularVelocityDegPS.X = FMath::Clamp(AngularVelocityDegPS.X, -MaxAngularSpeedDegPS, MaxAngularSpeedDegPS);
			AngularVelocityDegPS.Y = FMath::Clamp(AngularVelocityDegPS.Y, -MaxAngularSpeedDegPS, MaxAngularSpeedDegPS);
			AngularVelocityDegPS.Z = FMath::Clamp(AngularVelocityDegPS.Z, -MaxAngularSpeedDegPS, MaxAngularSpeedDegPS);
			ActiveThrustMag = FMath::Max(ActiveThrustMag, LocalTorque.Size() * 0.5f);
		}

		if (ActiveThrustMag > 0.05f)
		{
			FuelRemainingPct = FMath::Max(0.0f, FuelRemainingPct - FuelBurnRatePctPerSec * ActiveThrustMag * DeltaTime);
		}
	}

	// Natural subtle angular damping (prevents VR motion sickness from uncontrolled tumbling)
	AngularVelocityDegPS = FMath::VInterpTo(AngularVelocityDegPS, FVector::ZeroVector, DeltaTime, 1.35f);

	// Apply lunar gravity (1/6G = 162 cm/s^2) during descent phase
	if (Phase == EFarsideMissionPhase::ManualLanding || Phase == EFarsideMissionPhase::DriftBlackout)
	{
		const float GravityFactor = (Phase == EFarsideMissionPhase::ManualLanding) ? 1.0f : 0.35f;
		LinearVelocityCMPS.Z -= FarsideConstants::LunarGravityCMPS2 * GravityFactor * DeltaTime;
	}

	LinearVelocityCMPS = LinearVelocityCMPS.GetClampedToMaxSize(MaxLinearSpeedCMPS);
	CurrentThrustImpulse = ActiveThrustMag;

	// Integrate rotation (keep roll tightly bounded for VR comfort)
	FRotator NewRot = GetActorRotation();
	NewRot.Pitch = FMath::Clamp(NewRot.Pitch + AngularVelocityDegPS.Y * DeltaTime, -42.0f, 42.0f);
	NewRot.Yaw += AngularVelocityDegPS.Z * DeltaTime;
	NewRot.Roll = FMath::FInterpTo(NewRot.Roll, 0.0f, DeltaTime, 2.5f);
	SetActorRotation(NewRot);

	// Swept translation to detect lunar terrain / landing pad contact
	FHitResult MoveHit;
	const FVector DeltaMove = LinearVelocityCMPS * DeltaTime;
	AddActorWorldOffset(DeltaMove, true, &MoveHit);

	EvaluateLandingRadarAndTouchdown(DeltaTime, MoveHit.bBlockingHit, MoveHit);

	if (GI)
	{
		GI->SetFuelRemainingPct(FuelRemainingPct);
		GI->UpdateSavedShipTransform(GetActorLocation(), GetActorRotation());
	}
}

void AFarsideCockpitPawn::EvaluateLandingRadarAndTouchdown(float DeltaTime, bool bHadCollisionHit, const FHitResult& Hit)
{
	UWorld* World = GetWorld();
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());

	const FVector ShipLoc = GetActorLocation();
	float AltitudeCm = FMath::Max(0.0f, ShipLoc.Z - (LandingZoneCenter.Z + 115.0f));

	if (World)
	{
		FHitResult RadarHit;
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(FarsideLandingRadar), false, this);
		const FVector TraceStart = ShipLoc;
		const FVector TraceEnd = ShipLoc - FVector(0.0f, 0.0f, 60000.0f);
		if (World->LineTraceSingleByChannel(RadarHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
		{
			AltitudeCm = FMath::Max(0.0f, (ShipLoc.Z - 115.0f) - RadarHit.ImpactPoint.Z);
		}
	}

	const float VerticalMPS = LinearVelocityCMPS.Z * 0.01f;
	const float HorizontalMPS = FVector(LinearVelocityCMPS.X, LinearVelocityCMPS.Y, 0.0f).Size() * 0.01f;
	const float TotalSpeedMPS = LinearVelocityCMPS.Size() * 0.01f;
	const float Dist2DToLZ = FVector::Dist2D(ShipLoc, LandingZoneCenter);

	Telemetry.AltitudeMeters = AltitudeCm * 0.01f;
	Telemetry.VerticalSpeedMPS = VerticalMPS;
	Telemetry.HorizontalSpeedMPS = HorizontalMPS;
	Telemetry.FuelRemainingPct = FuelRemainingPct;
	Telemetry.DeltaVMPS = FuelRemainingPct * 4.2f;
	Telemetry.AngularSpeedDegPerSec = AngularVelocityDegPS.Size();
	Telemetry.bWithinLandingZone = (Dist2DToLZ <= LandingZoneRadiusCm);
	Telemetry.bSafeTouchdownVelocity = (TotalSpeedMPS <= FarsideConstants::SafeTouchdownMaxSpeedMPS);

	if (GI)
	{
		const int32 OnlineRelays = GI->GetOnlineRelayCount();
		Telemetry.CommsSignalStrength = static_cast<float>(OnlineRelays) / static_cast<float>(FarsideConstants::RequiredRelayCount);
		Telemetry.bInFarsideBlackout = !GI->AreAllRelaysOnline();
	}

	// Touchdown / impact evaluation when active flight touches lunar surface or reaches radar floor
	if (!bIsLanded && GI && GI->GetMissionPhase() != EFarsideMissionPhase::CrashRetry)
	{
		const bool bGroundCollision = bHadCollisionHit && (Hit.ImpactNormal.Z >= 0.45f);
		if (bHadCollisionHit && !bGroundCollision)
		{
			// Grazing a vertical wall or outcrop: damp & deflect instead of locking landing gear in mid-air
			if (TotalSpeedMPS > FarsideConstants::CrashThresholdSpeedMPS)
			{
				LinearVelocityCMPS = FVector::ZeroVector;
				AngularVelocityDegPS = FVector::ZeroVector;
				TransientStatusBanner = FString::Printf(TEXT("HULL BREACH! IMPACT %.1f m/s > %.1f m/s LIMIT"),
					TotalSpeedMPS, FarsideConstants::CrashThresholdSpeedMPS);
				TransientBannerTimer = 10.0f;
				GI->TriggerCrashAndPrepareRetry(TotalSpeedMPS);
				return;
			}
			LinearVelocityCMPS = FMath::GetReflectionVector(LinearVelocityCMPS, Hit.ImpactNormal) * 0.25f;
		}

		const bool bReachedSurface = bGroundCollision || (AltitudeCm <= 35.0f && LinearVelocityCMPS.Z <= 15.0f);
		if (bReachedSurface)
		{
			if (TotalSpeedMPS > FarsideConstants::CrashThresholdSpeedMPS)
			{
				LinearVelocityCMPS = FVector::ZeroVector;
				AngularVelocityDegPS = FVector::ZeroVector;
				TransientStatusBanner = FString::Printf(TEXT("HULL BREACH! IMPACT %.1f m/s > %.1f m/s LIMIT"),
					TotalSpeedMPS, FarsideConstants::CrashThresholdSpeedMPS);
				TransientBannerTimer = 10.0f;
				GI->TriggerCrashAndPrepareRetry(TotalSpeedMPS);
			}
			else
			{
				const FVector LandedPos = bGroundCollision
					? FVector(ShipLoc.X, ShipLoc.Y, Hit.Location.Z)
					: FVector(ShipLoc.X, ShipLoc.Y, ShipLoc.Z - AltitudeCm);
				CompleteSafeTouchdown(LandedPos, false);
			}
		}
	}
}

void AFarsideCockpitPawn::CompleteSafeTouchdown(const FVector& TouchdownLocation, bool bSilentSyncFromSave)
{
	SetActorLocation(TouchdownLocation);
	FRotator LevelRot = GetActorRotation();
	LevelRot.Pitch = 0.0f;
	LevelRot.Roll = 0.0f;
	SetActorRotation(LevelRot);

	LinearVelocityCMPS = FVector::ZeroVector;
	AngularVelocityDegPS = FVector::ZeroVector;
	bIsLanded = true;
	Telemetry.AltitudeMeters = 0.0f;
	Telemetry.VerticalSpeedMPS = 0.0f;
	Telemetry.HorizontalSpeedMPS = 0.0f;
	Telemetry.bSafeTouchdownVelocity = true;

	if (!bSilentSyncFromSave)
	{
		TransientStatusBanner = TEXT("TOUCHDOWN CONFIRMED! PRESS [F / TRIGGER] FOR 1/6G EVA");
		TransientBannerTimer = 12.0f;

		if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
		{
			GI->UpdateSavedShipTransform(GetActorLocation(), GetActorRotation());
			GI->AppendMissionLog(TEXT("FLIGHT"), TEXT("Manual lunar touchdown succeeded within safe structural limits."));
			if (GI->GetMissionPhase() == EFarsideMissionPhase::OrbitalWake ||
				GI->GetMissionPhase() == EFarsideMissionPhase::DriftBlackout)
			{
				GI->SetMissionPhase(EFarsideMissionPhase::ManualLanding, TEXT("Touchdown achieved"));
			}
			GI->SaveMissionAtomic();
		}
	}

	RefreshDiegeticSpatialPanels();
}

void AFarsideCockpitPawn::UpdateComfortVignette(float DeltaTime, float ActiveThrustScalar)
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	const bool bEnabled = GI ? GI->IsComfortVignetteEnabled() : true;

	float TargetVignette = 0.0f;
	if (bEnabled && !bIsLanded)
	{
		const float AngularFactor = FMath::Clamp(AngularVelocityDegPS.Size() / 40.0f, 0.0f, 1.0f);
		const float ThrustFactor = FMath::Clamp(ActiveThrustScalar * 0.55f, 0.0f, 0.55f);
		TargetVignette = FMath::Clamp(FMath::Max(AngularFactor * 0.85f, ThrustFactor), 0.0f, MaxComfortVignetteIntensity);
	}

	Telemetry.ComfortVignetteIntensity = FMath::FInterpTo(Telemetry.ComfortVignetteIntensity, TargetVignette, DeltaTime, 6.0f);

	if (CockpitCamera)
	{
		CockpitCamera->PostProcessSettings.bOverride_VignetteIntensity = true;
		CockpitCamera->PostProcessSettings.VignetteIntensity = Telemetry.ComfortVignetteIntensity;
	}
}

void AFarsideCockpitPawn::RefreshDiegeticSpatialPanels()
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	const EFarsideMissionPhase Phase = GI ? GI->GetMissionPhase() : EFarsideMissionPhase::OrbitalWake;
	const int32 OnlineRelays = GI ? GI->GetOnlineRelayCount() : 0;
	const int32 EvidenceCount = GI ? GI->GetCollectedEvidenceCount() : 0;
	const bool bVignetteOn = GI ? GI->IsComfortVignetteEnabled() : true;

	if (LeftTelemetryText)
	{
		const FString LeftStr = FString::Printf(
			TEXT("ORBITAL DRIFT & RCS\n")
			TEXT("--------------------\n")
			TEXT("V-VERT : %+6.2f m/s\n")
			TEXT("V-HORIZ: %6.2f m/s\n")
			TEXT("DELTA-V: %5.1f m/s\n")
			TEXT("FUEL   : %5.1f %%\n")
			TEXT("ANG VEL: %4.1f deg/s\n")
			TEXT("VIGNETTE: %s (%.2f)"),
			Telemetry.VerticalSpeedMPS,
			Telemetry.HorizontalSpeedMPS,
			Telemetry.DeltaVMPS,
			Telemetry.FuelRemainingPct,
			Telemetry.AngularSpeedDegPerSec,
			bVignetteOn ? TEXT("ON") : TEXT("OFF"),
			Telemetry.ComfortVignetteIntensity);
		LeftTelemetryText->SetText(FText::FromString(LeftStr));
	}

	if (CenterAttitudeText)
	{
		const FString TouchdownStatus = bIsLanded
			? TEXT("GEAR LOCKED - READY FOR EVA [F]")
			: (Telemetry.bSafeTouchdownVelocity ? TEXT("VELOCITY: SAFE (<4.5 m/s)") : TEXT("WARN: HIGH SINK - RETRO [SPACE]"));

		const FString BannerLine = (TransientBannerTimer > 0.0f && !TransientStatusBanner.IsEmpty())
			? TransientStatusBanner
			: FarsideDriftHelpers::PhaseToDisplayLabel(Phase);

		const FString CenterStr = FString::Printf(
			TEXT("ATTITUDE & LANDING RADAR\n")
			TEXT("-------------------------\n")
			TEXT("ALTITUDE : %6.1f m\n")
			TEXT("LZ LOCK  : %s\n")
			TEXT("%s\n")
			TEXT("-------------------------\n")
			TEXT("%s"),
			Telemetry.AltitudeMeters,
			Telemetry.bWithinLandingZone ? TEXT("IN CONE") : TEXT("REALIGN"),
			*TouchdownStatus,
			*BannerLine);
		CenterAttitudeText->SetText(FText::FromString(CenterStr));

		const FColor StatusColor = (Phase == EFarsideMissionPhase::CrashRetry)
			? FColor(255, 75, 75, 255)
			: (bIsLanded ? FColor(90, 255, 165, 255) : FColor(255, 215, 110, 255));
		CenterAttitudeText->SetTextRenderColor(StatusColor);
	}

	if (RightCommsText)
	{
		const FString BlackoutStr = Telemetry.bInFarsideBlackout
			? TEXT("FARSIDE BLACKOUT (0% EARTH)")
			: TEXT("L2 HALO LINK LOCKED (100%)");

		const FString MailboxLine = (GI && GI->IsEarthReplyReceived())
			? GI->GetLatestEarthReply().SubjectLine
			: TEXT("MAILBOX: RESTORE 3 RELAYS");

		const FString RightStr = FString::Printf(
			TEXT("COMMS & SPACE MAILBOX\n")
			TEXT("----------------------\n")
			TEXT("%s\n")
			TEXT("RELAYS  : %d / 3 ONLINE\n")
			TEXT("EVIDENCE: %d ARCHIVED\n")
			TEXT("%s\n")
			TEXT("WASD/QE Thrust | SPACE Brake\n")
			TEXT("F EVA/Act | R Retry | F5/F9 Save"),
			*BlackoutStr,
			OnlineRelays,
			EvidenceCount,
			*MailboxLine);
		RightCommsText->SetText(FText::FromString(RightStr));
	}
}

void AFarsideCockpitPawn::SwitchToEVA()
{
	if (!bIsLanded)
	{
		TransientStatusBanner = TEXT("CANNOT DISEMBARK IN FLIGHT - LAND SAFELY FIRST");
		TransientBannerTimer = 3.5f;
		RefreshDiegeticSpatialPanels();
		return;
	}

	if (AFarsideDriftGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AFarsideDriftGameMode>() : nullptr)
	{
		GM->TransitionCockpitToEVA(this);
	}
}

void AFarsideCockpitPawn::ResetToOrbitalApproach(const FVector& OrbitalLocation, const FRotator& OrbitalRotation)
{
	bIsLanded = false;
	bInReturnBurnAscent = false;
	FuelRemainingPct = 100.0f;
	MissionPhaseTimer = 0.0f;
	LinearVelocityCMPS = FVector(110.0f, -35.0f, -135.0f);
	AngularVelocityDegPS = FVector(0.0f, 0.0f, -2.0f);
	TransientStatusBanner = TEXT("ORBITAL APPROACH RESET - STABILIZE & LAND");
	TransientBannerTimer = 5.0f;

	SetActorLocationAndRotation(OrbitalLocation, OrbitalRotation, false, nullptr, ETeleportType::TeleportPhysics);
	RefreshDiegeticSpatialPanels();
}

void AFarsideCockpitPawn::SetLandingZone(const FVector& InCenter, float InRadiusCm)
{
	LandingZoneCenter = InCenter;
	LandingZoneRadiusCm = FMath::Max(400.0f, InRadiusCm);
}

void AFarsideCockpitPawn::InjectAutopilotControl(const FVector& LocalThrustInput, const FVector& LocalTorqueInput, bool bRetroBrake, bool bPrecisionDampener)
{
	bHasAutopilotOverride = true;
	AutopilotThrust = LocalThrustInput;
	AutopilotTorque = LocalTorqueInput;
	bAutopilotRetroBrake = bRetroBrake;
	bAutopilotDampener = bPrecisionDampener;
}

void AFarsideCockpitPawn::InitiateReturnBurnLaunch()
{
	bIsLanded = false;
	bInReturnBurnAscent = true;
	LinearVelocityCMPS = FVector(0.0f, 0.0f, 180.0f);
	TransientStatusBanner = TEXT("MAIN ENGINE IGNITION - TRANS-EARTH INJECTION!");
	TransientBannerTimer = 15.0f;
	RefreshDiegeticSpatialPanels();
}

FVector AFarsideCockpitPawn::GetAirlockExitWorldLocation() const
{
	return GetActorLocation() + GetActorRightVector() * 340.0f + FVector(0.0f, 0.0f, 20.0f);
}

void AFarsideCockpitPawn::HandleInteractPressed()
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	if (GI)
	{
		const EFarsideMissionPhase Phase = GI->GetMissionPhase();
		if (Phase == EFarsideMissionPhase::EarthReplyReceived)
		{
			const EFarsideEndingType ChosenEnding = FarsideDriftHelpers::PacketToEnding(GI->GetSelectedEvidencePacket());
			GI->CommitEndingChoice(ChosenEnding);
			if (ChosenEnding == EFarsideEndingType::ReturnBurn)
			{
				InitiateReturnBurnLaunch();
			}
			else
			{
				TransientStatusBanner = FarsideDriftHelpers::EndingToString(ChosenEnding);
				TransientBannerTimer = 15.0f;
			}
			RefreshDiegeticSpatialPanels();
			return;
		}
		if (Phase == EFarsideMissionPhase::EndingReturn ||
			Phase == EFarsideMissionPhase::EndingWatch ||
			Phase == EFarsideMissionPhase::EndingDrift)
		{
			HandleRetryPressed();
			return;
		}
	}

	SwitchToEVA();
}

void AFarsideCockpitPawn::HandleRetryPressed()
{
	if (AFarsideDriftGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AFarsideDriftGameMode>() : nullptr)
	{
		UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
		const bool bWasCrash = (GI && GI->GetMissionPhase() == EFarsideMissionPhase::CrashRetry);
		GM->RestartMissionFromOrbit(bWasCrash);
	}
}

void AFarsideCockpitPawn::HandleChoice1Pressed()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		GI->SelectEvidencePacket(EFarsideEvidencePacket::SeismicCoreLog);
		TransientStatusBanner = TEXT("PACKET 1 SELECTED: SEISMIC CORE -> RETURN BURN");
		TransientBannerTimer = 4.0f;
		RefreshDiegeticSpatialPanels();
	}
}

void AFarsideCockpitPawn::HandleChoice2Pressed()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		GI->SelectEvidencePacket(EFarsideEvidencePacket::OutpostTelemetryLog);
		TransientStatusBanner = TEXT("PACKET 2 SELECTED: OUTPOST ARCHIVE -> FARSIDE WATCH");
		TransientBannerTimer = 4.0f;
		RefreshDiegeticSpatialPanels();
	}
}

void AFarsideCockpitPawn::HandleChoice3Pressed()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		GI->SelectEvidencePacket(EFarsideEvidencePacket::BlackBoxDistress);
		TransientStatusBanner = TEXT("PACKET 3 SELECTED: BLACK-BOX -> EMERGENCY DRIFT");
		TransientBannerTimer = 4.0f;
		RefreshDiegeticSpatialPanels();
	}
}

void AFarsideCockpitPawn::HandleQuickSavePressed()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		const bool bSaved = GI->SaveMissionAtomic();
		TransientStatusBanner = bSaved ? TEXT("ATOMIC SAVE VERIFIED [Slot0]") : TEXT("SAVE FAILED - CHECK LOG");
		TransientBannerTimer = 4.0f;
		RefreshDiegeticSpatialPanels();
	}
}

void AFarsideCockpitPawn::HandleQuickLoadPressed()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		const bool bLoaded = GI->LoadMissionAtomic();
		if (bLoaded)
		{
			if (AFarsideDriftGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AFarsideDriftGameMode>() : nullptr)
			{
				GM->SyncWorldFromLoadedSave();
			}
			TransientStatusBanner = TEXT("ATOMIC LOAD VERIFIED [Slot0]");
		}
		else
		{
			TransientStatusBanner = TEXT("NO VALID SAVE SLOT FOUND");
		}
		TransientBannerTimer = 4.0f;
		RefreshDiegeticSpatialPanels();
	}
}

void AFarsideCockpitPawn::HandleToggleVignettePressed()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		GI->SetComfortVignetteEnabled(!GI->IsComfortVignetteEnabled());
		TransientStatusBanner = GI->IsComfortVignetteEnabled()
			? TEXT("COMFORT VIGNETTE: ENABLED")
			: TEXT("COMFORT VIGNETTE: DISABLED");
		TransientBannerTimer = 3.0f;
		RefreshDiegeticSpatialPanels();
	}
}

void AFarsideCockpitPawn::HandleToggleTurnModePressed()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		const EFarsideTurnMode NextMode = (GI->GetTurnMode() == EFarsideTurnMode::SnapTurn)
			? EFarsideTurnMode::SmoothTurn
			: EFarsideTurnMode::SnapTurn;
		GI->SetTurnMode(NextMode);
		TransientStatusBanner = (NextMode == EFarsideTurnMode::SnapTurn)
			? TEXT("EVA TURN MODE: SNAP TURN (30 DEG)")
			: TEXT("EVA TURN MODE: SMOOTH TURN");
		TransientBannerTimer = 3.0f;
		RefreshDiegeticSpatialPanels();
	}
}
