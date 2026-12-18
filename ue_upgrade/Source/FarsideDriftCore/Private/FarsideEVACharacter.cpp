// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#include "FarsideEVACharacter.h"
#include "FarsideCockpitPawn.h"
#include "FarsideDriftGameInstance.h"
#include "FarsideDriftGameMode.h"
#include "FarsideRelayBeacon.h"
#include "FarsideSpaceMailbox.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MotionControllerComponent.h"
#include "UObject/ConstructorHelpers.h"

AFarsideEVACharacter::AFarsideEVACharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	// Authentic 1/6G lunar gravity tuning
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->GravityScale = FarsideConstants::LunarGravityScale;
		MoveComp->JumpZVelocity = 340.0f;
		MoveComp->AirControl = 0.45f;
		MoveComp->MaxWalkSpeed = 320.0f;
		MoveComp->BrakingDecelerationWalking = 240.0f;
		MoveComp->BrakingDecelerationFalling = 45.0f;
		MoveComp->bOrientRotationToMovement = false;
	}

	// VR Origin at capsule floor level for LocalFloor standing EVA
	VROrigin = CreateDefaultSubobject<USceneComponent>(TEXT("VROrigin"));
	VROrigin->SetupAttachment(GetCapsuleComponent());
	VROrigin->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));

	EVACamera = CreateDefaultSubobject<UCameraComponent>(TEXT("EVACamera"));
	EVACamera->SetupAttachment(VROrigin);
	EVACamera->bLockToHmd = true;
	EVACamera->SetRelativeLocation(FVector(0.0f, 0.0f, 162.0f));
	EVACamera->PostProcessSettings.bOverride_VignetteIntensity = true;
	EVACamera->PostProcessSettings.VignetteIntensity = 0.0f;

	LeftController = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("LeftController"));
	LeftController->SetupAttachment(VROrigin);
	LeftController->SetTrackingMotionSource(FName(TEXT("Left")));

	RightController = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightController"));
	RightController->SetupAttachment(VROrigin);
	RightController->SetTrackingMotionSource(FName(TEXT("Right")));

	// Diegetic Wrist Telemetry Panel (attached to LeftController in VR, anchored cleanly to camera in desktop -nohmd)
	WristPanelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WristPanelMesh"));
	WristPanelMesh->SetupAttachment(LeftController);
	WristPanelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WristPanelMesh->SetRelativeLocation(FVector(4.0f, 0.0f, 5.0f));
	WristPanelMesh->SetRelativeRotation(FRotator(-35.0f, 0.0f, 0.0f));
	WristPanelMesh->SetRelativeScale3D(FVector(0.01f, 0.20f, 0.14f));

	WristTelemetryText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("WristTelemetryText"));
	WristTelemetryText->SetupAttachment(WristPanelMesh);
	WristTelemetryText->SetRelativeLocation(FVector(-60.0f, 0.0f, 0.0f));
	WristTelemetryText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	WristTelemetryText->SetRelativeScale3D(FVector(100.0f, 5.0f, 7.14f));
	WristTelemetryText->SetHorizontalAlignment(EHTA_Center);
	WristTelemetryText->SetVerticalAlignment(EVRTA_TextCenter);
	WristTelemetryText->SetWorldSize(1.25f);
	WristTelemetryText->SetTextRenderColor(FColor(115, 240, 255, 255));

	RightAimPointerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightAimPointerMesh"));
	RightAimPointerMesh->SetupAttachment(RightController);
	RightAimPointerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RightAimPointerMesh->SetRelativeLocation(FVector(35.0f, 0.0f, 0.0f));
	RightAimPointerMesh->SetRelativeScale3D(FVector(0.70f, 0.008f, 0.008f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		WristPanelMesh->SetStaticMesh(CubeMeshFinder.Object);
		RightAimPointerMesh->SetStaticMesh(CubeMeshFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMatFinder.Succeeded())
	{
		WristPanelMesh->SetMaterial(0, BaseMatFinder.Object);
		RightAimPointerMesh->SetMaterial(0, BaseMatFinder.Object);
	}
}

void AFarsideEVACharacter::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInterface* BaseMat = WristPanelMesh->GetMaterial(0))
	{
		if (UMaterialInstanceDynamic* MID = WristPanelMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, BaseMat))
		{
			MID->SetVectorParameterValue(FName(TEXT("Color")), FLinearColor(0.02f, 0.05f, 0.08f));
		}
	}
	if (UMaterialInterface* AimMat = RightAimPointerMesh->GetMaterial(0))
	{
		if (UMaterialInstanceDynamic* MID = RightAimPointerMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, AimMat))
		{
			MID->SetVectorParameterValue(FName(TEXT("Color")), FLinearColor(0.15f, 0.90f, 1.0f));
		}
	}

	CalibrateLunarGravityScale();
	SyncTrackingOriginAndWristLayout();
	RefreshWristHUD();
}

void AFarsideEVACharacter::CalibrateLunarGravityScale()
{
	// Always achieve true 1/6G lunar gravity (-162 cm/s^2) regardless of whether WorldSettings
	// uses default Earth gravity (-980) or already overrides GlobalGravityZ to lunar (-162).
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		const UWorld* World = GetWorld();
		const float WorldGravityAbs = World ? FMath::Abs(World->GetGravityZ()) : 980.0f;
		if (WorldGravityAbs > 10.0f)
		{
			MoveComp->GravityScale = FMath::Clamp(FarsideConstants::LunarGravityCMPS2 / WorldGravityAbs, 0.10f, 2.0f);
		}
		else
		{
			MoveComp->GravityScale = FarsideConstants::LunarGravityScale;
		}
	}
}

void AFarsideEVACharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	ClearHeldInputStates();
	CalibrateLunarGravityScale();
	SyncTrackingOriginAndWristLayout();
	RefreshWristHUD();
}

void AFarsideEVACharacter::UnPossessed()
{
	ClearHeldInputStates();
	Super::UnPossessed();
}

void AFarsideEVACharacter::ClearHeldInputStates()
{
	bMoveForward = false;
	bMoveBack = false;
	bMoveLeft = false;
	bMoveRight = false;
	bJetpackHeld = false;
	bInteractHeld = false;
	bSnapTurnStickArmed = true;
	GamepadMove = FVector2D::ZeroVector;
	GamepadTurnX = 0.0f;
}

void AFarsideEVACharacter::SyncTrackingOriginAndWristLayout()
{
	const bool bHmdActive = UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
	if (bHmdActive)
	{
		UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::LocalFloor);
		EVACamera->bLockToHmd = true;
		EVACamera->SetRelativeLocation(FVector::ZeroVector);

		WristPanelMesh->AttachToComponent(LeftController, FAttachmentTransformRules::KeepRelativeTransform);
		WristPanelMesh->SetRelativeLocation(FVector(6.0f, 0.0f, 6.0f));
		WristPanelMesh->SetRelativeRotation(FRotator(-35.0f, 0.0f, 0.0f));
		WristPanelMesh->SetRelativeScale3D(FVector(0.01f, 0.22f, 0.14f));
		RightAimPointerMesh->SetVisibility(true);
	}
	else
	{
		// Desktop -nohmd mode: mount diegetic wrist readout cleanly in lower-left FOV angled toward camera
		EVACamera->bLockToHmd = false;
		EVACamera->SetRelativeLocation(FVector(0.0f, 0.0f, 162.0f));

		WristPanelMesh->AttachToComponent(EVACamera, FAttachmentTransformRules::KeepRelativeTransform);
		WristPanelMesh->SetRelativeLocation(FVector(58.0f, -24.0f, -15.0f));
		WristPanelMesh->SetRelativeRotation(FRotator(-12.0f, -22.0f, 0.0f));
		WristPanelMesh->SetRelativeScale3D(FVector(0.01f, 0.26f, 0.16f));
		RightAimPointerMesh->SetVisibility(false);
	}
}

void AFarsideEVACharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (!PlayerInputComponent)
	{
		return;
	}

	// Desktop KB/M bindings
	PlayerInputComponent->BindKey(EKeys::W, IE_Pressed,  this, &AFarsideEVACharacter::HandleMoveForwardPressed);
	PlayerInputComponent->BindKey(EKeys::W, IE_Released, this, &AFarsideEVACharacter::HandleMoveForwardReleased);
	PlayerInputComponent->BindKey(EKeys::S, IE_Pressed,  this, &AFarsideEVACharacter::HandleMoveBackPressed);
	PlayerInputComponent->BindKey(EKeys::S, IE_Released, this, &AFarsideEVACharacter::HandleMoveBackReleased);
	PlayerInputComponent->BindKey(EKeys::A, IE_Pressed,  this, &AFarsideEVACharacter::HandleMoveLeftPressed);
	PlayerInputComponent->BindKey(EKeys::A, IE_Released, this, &AFarsideEVACharacter::HandleMoveLeftReleased);
	PlayerInputComponent->BindKey(EKeys::D, IE_Pressed,  this, &AFarsideEVACharacter::HandleMoveRightPressed);
	PlayerInputComponent->BindKey(EKeys::D, IE_Released, this, &AFarsideEVACharacter::HandleMoveRightReleased);

	PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed,  this, &AFarsideEVACharacter::HandleSnapLeftPressed);
	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed,  this, &AFarsideEVACharacter::HandleEvidenceScanPressed);

	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Pressed,  this, &AFarsideEVACharacter::HandleJumpJetpackPressed);
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Released, this, &AFarsideEVACharacter::HandleJumpJetpackReleased);

	PlayerInputComponent->BindKey(EKeys::F, IE_Pressed,  this, &AFarsideEVACharacter::HandleInteractPressed);
	PlayerInputComponent->BindKey(EKeys::F, IE_Released, this, &AFarsideEVACharacter::HandleInteractReleased);
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed,  this, &AFarsideEVACharacter::HandleInteractPressed);
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Released, this, &AFarsideEVACharacter::HandleInteractReleased);

	PlayerInputComponent->BindKey(EKeys::R,     IE_Pressed, this, &AFarsideEVACharacter::HandleRetryPressed);
	PlayerInputComponent->BindKey(EKeys::One,   IE_Pressed, this, &AFarsideEVACharacter::HandleChoice1Pressed);
	PlayerInputComponent->BindKey(EKeys::Two,   IE_Pressed, this, &AFarsideEVACharacter::HandleChoice2Pressed);
	PlayerInputComponent->BindKey(EKeys::Three, IE_Pressed, this, &AFarsideEVACharacter::HandleChoice3Pressed);
	PlayerInputComponent->BindKey(EKeys::F5,    IE_Pressed, this, &AFarsideEVACharacter::HandleQuickSavePressed);
	PlayerInputComponent->BindKey(EKeys::F9,    IE_Pressed, this, &AFarsideEVACharacter::HandleQuickLoadPressed);
	PlayerInputComponent->BindKey(EKeys::V,     IE_Pressed, this, &AFarsideEVACharacter::HandleToggleVignettePressed);
	PlayerInputComponent->BindKey(EKeys::T,     IE_Pressed, this, &AFarsideEVACharacter::HandleToggleTurnModePressed);

	PlayerInputComponent->BindAxisKey(EKeys::MouseX, this, &AFarsideEVACharacter::HandleMouseX);
	PlayerInputComponent->BindAxisKey(EKeys::MouseY, this, &AFarsideEVACharacter::HandleMouseY);

	// Standard Gamepad / XR-mapped buttons
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Bottom, IE_Pressed,  this, &AFarsideEVACharacter::HandleJumpJetpackPressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Bottom, IE_Released, this, &AFarsideEVACharacter::HandleJumpJetpackReleased);
	PlayerInputComponent->BindKey(EKeys::Gamepad_RightTrigger,      IE_Pressed,  this, &AFarsideEVACharacter::HandleInteractPressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_RightTrigger,      IE_Released, this, &AFarsideEVACharacter::HandleInteractReleased);
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Left,   IE_Pressed,  this, &AFarsideEVACharacter::HandleChoice1Pressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Top,    IE_Pressed,  this, &AFarsideEVACharacter::HandleChoice2Pressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Right,  IE_Pressed,  this, &AFarsideEVACharacter::HandleChoice3Pressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_LeftShoulder,      IE_Pressed,  this, &AFarsideEVACharacter::HandleEvidenceScanPressed);

	// Register multi-profile axes via 1-arg BindAxisKey and poll strongest magnitude in Tick()
	// so idle controller aliases NEVER zero out active PICO / OculusTouch / Gamepad thumbsticks.
	LeftXAxisKeys.Reset();
	LeftYAxisKeys.Reset();
	RightXAxisKeys.Reset();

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

	RegisterAxisKey(EKeys::Gamepad_LeftX,  LeftXAxisKeys);
	RegisterAxisKey(EKeys::Gamepad_LeftY,  LeftYAxisKeys);
	RegisterAxisKey(EKeys::Gamepad_RightX, RightXAxisKeys);

	// Runtime-safe OpenXR / PICO / OculusTouch / Generic MotionController bindings
	auto BindOptionalKey = [PlayerInputComponent, this](const TCHAR* KeyName, EInputEvent Event, void (AFarsideEVACharacter::*Method)())
	{
		const FKey Key{FName(KeyName)};
		if (EKeys::GetKeyDetails(Key).IsValid())
		{
			PlayerInputComponent->BindKey(Key, Event, this, Method);
		}
	};

	BindOptionalKey(TEXT("MotionController_Right_Trigger"),  IE_Pressed,  &AFarsideEVACharacter::HandleInteractPressed);
	BindOptionalKey(TEXT("MotionController_Right_Trigger"),  IE_Released, &AFarsideEVACharacter::HandleInteractReleased);
	BindOptionalKey(TEXT("OculusTouch_Right_Trigger_Click"), IE_Pressed,  &AFarsideEVACharacter::HandleInteractPressed);
	BindOptionalKey(TEXT("OculusTouch_Right_Trigger_Click"), IE_Released, &AFarsideEVACharacter::HandleInteractReleased);
	BindOptionalKey(TEXT("PICO_Right_Trigger_Click"),        IE_Pressed,  &AFarsideEVACharacter::HandleInteractPressed);
	BindOptionalKey(TEXT("PICO_Right_Trigger_Click"),        IE_Released, &AFarsideEVACharacter::HandleInteractReleased);
	BindOptionalKey(TEXT("MotionController_Left_Trigger"),   IE_Pressed,  &AFarsideEVACharacter::HandleJumpJetpackPressed);
	BindOptionalKey(TEXT("MotionController_Left_Trigger"),   IE_Released, &AFarsideEVACharacter::HandleJumpJetpackReleased);
	BindOptionalKey(TEXT("OculusTouch_Left_Trigger_Click"),  IE_Pressed,  &AFarsideEVACharacter::HandleJumpJetpackPressed);
	BindOptionalKey(TEXT("OculusTouch_Left_Trigger_Click"),  IE_Released, &AFarsideEVACharacter::HandleJumpJetpackReleased);
	BindOptionalKey(TEXT("PICO_Left_Trigger_Click"),         IE_Pressed,  &AFarsideEVACharacter::HandleJumpJetpackPressed);
	BindOptionalKey(TEXT("PICO_Left_Trigger_Click"),         IE_Released, &AFarsideEVACharacter::HandleJumpJetpackReleased);
	BindOptionalKey(TEXT("MotionController_Left_Grip1"),     IE_Pressed,  &AFarsideEVACharacter::HandleEvidenceScanPressed);
	BindOptionalKey(TEXT("OculusTouch_Left_Grip_Click"),     IE_Pressed,  &AFarsideEVACharacter::HandleEvidenceScanPressed);
	BindOptionalKey(TEXT("PICO_Left_Grip_Click"),            IE_Pressed,  &AFarsideEVACharacter::HandleEvidenceScanPressed);
	BindOptionalKey(TEXT("OculusTouch_Right_A_Click"),       IE_Pressed,  &AFarsideEVACharacter::HandleJumpJetpackPressed);
	BindOptionalKey(TEXT("OculusTouch_Right_A_Click"),       IE_Released, &AFarsideEVACharacter::HandleJumpJetpackReleased);
	BindOptionalKey(TEXT("PICO_Right_A_Click"),              IE_Pressed,  &AFarsideEVACharacter::HandleJumpJetpackPressed);
	BindOptionalKey(TEXT("PICO_Right_A_Click"),              IE_Released, &AFarsideEVACharacter::HandleJumpJetpackReleased);
	BindOptionalKey(TEXT("OculusTouch_Right_B_Click"),       IE_Pressed,  &AFarsideEVACharacter::HandleChoice2Pressed);
	BindOptionalKey(TEXT("PICO_Right_B_Click"),              IE_Pressed,  &AFarsideEVACharacter::HandleChoice2Pressed);
	BindOptionalKey(TEXT("OculusTouch_Left_X_Click"),        IE_Pressed,  &AFarsideEVACharacter::HandleChoice1Pressed);
	BindOptionalKey(TEXT("PICO_Left_X_Click"),               IE_Pressed,  &AFarsideEVACharacter::HandleChoice1Pressed);
	BindOptionalKey(TEXT("OculusTouch_Left_Y_Click"),        IE_Pressed,  &AFarsideEVACharacter::HandleChoice3Pressed);
	BindOptionalKey(TEXT("PICO_Left_Y_Click"),               IE_Pressed,  &AFarsideEVACharacter::HandleChoice3Pressed);

	RegisterOptionalAxisName(TEXT("MotionController_Left_Thumbstick_X"),  LeftXAxisKeys);
	RegisterOptionalAxisName(TEXT("MotionController_Left_Thumbstick_Y"),  LeftYAxisKeys);
	RegisterOptionalAxisName(TEXT("MotionController_Right_Thumbstick_X"), RightXAxisKeys);
	RegisterOptionalAxisName(TEXT("OculusTouch_Left_Thumbstick_X"),       LeftXAxisKeys);
	RegisterOptionalAxisName(TEXT("OculusTouch_Left_Thumbstick_Y"),       LeftYAxisKeys);
	RegisterOptionalAxisName(TEXT("OculusTouch_Right_Thumbstick_X"),      RightXAxisKeys);
	RegisterOptionalAxisName(TEXT("PICO_Left_Thumbstick_X"),              LeftXAxisKeys);
	RegisterOptionalAxisName(TEXT("PICO_Left_Thumbstick_Y"),              LeftYAxisKeys);
	RegisterOptionalAxisName(TEXT("PICO_Right_Thumbstick_X"),             RightXAxisKeys);
}

float AFarsideEVACharacter::SampleStrongestAxis(const TArray<FKey>& Keys) const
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

void AFarsideEVACharacter::PollBoundInputAxes()
{
	GamepadMove.Y = SampleStrongestAxis(LeftXAxisKeys);
	GamepadMove.X = SampleStrongestAxis(LeftYAxisKeys);
	GamepadTurnX = SampleStrongestAxis(RightXAxisKeys);
}

void AFarsideEVACharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float ClampedDelta = FMath::Clamp(DeltaTime, 0.0001f, 0.1f);
	if (TransientNoticeTimer > 0.0f)
	{
		TransientNoticeTimer = FMath::Max(0.0f, TransientNoticeTimer - ClampedDelta);
	}

	PollBoundInputAxes();
	UpdateMovementAndJetpack(ClampedDelta);
	UpdateInteractionFocus(ClampedDelta);

	// Decay comfort vignette pulse
	ComfortVignettePulse = FMath::FInterpTo(ComfortVignettePulse, 0.0f, ClampedDelta, 7.0f);
	if (EVACamera)
	{
		UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
		const bool bVigOn = GI ? GI->IsComfortVignetteEnabled() : true;
		EVACamera->PostProcessSettings.bOverride_VignetteIntensity = true;
		EVACamera->PostProcessSettings.VignetteIntensity = bVigOn ? ComfortVignettePulse : 0.0f;
	}

	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		GI->UpdateSavedEVATransform(GetActorLocation(), true);
	}

	HudRefreshAccumulator += ClampedDelta;
	if (HudRefreshAccumulator >= 0.1f)
	{
		HudRefreshAccumulator = 0.0f;
		RefreshWristHUD();
	}
}

void AFarsideEVACharacter::UpdateMovementAndJetpack(float DeltaTime)
{
	// Forward/Right vectors driven by HMD / Camera yaw so VR locomotion matches gaze direction
	const FRotator FacingYaw(0.0f, EVACamera ? EVACamera->GetComponentRotation().Yaw : GetActorRotation().Yaw, 0.0f);
	const FVector ForwardDir = FRotationMatrix(FacingYaw).GetUnitAxis(EAxis::X);
	const FVector RightDir = FRotationMatrix(FacingYaw).GetUnitAxis(EAxis::Y);

	const float ForwardAxis = ((bMoveForward ? 1.0f : 0.0f) - (bMoveBack ? 1.0f : 0.0f)) + GamepadMove.X;
	const float RightAxis = ((bMoveRight ? 1.0f : 0.0f) - (bMoveLeft ? 1.0f : 0.0f)) + GamepadMove.Y;

	if (!FMath::IsNearlyZero(ForwardAxis))
	{
		AddMovementInput(ForwardDir, FMath::Clamp(ForwardAxis, -1.0f, 1.0f));
	}
	if (!FMath::IsNearlyZero(RightAxis))
	{
		AddMovementInput(RightDir, FMath::Clamp(RightAxis, -1.0f, 1.0f));
	}

	// Thumbstick snap-turn vs smooth-turn comfort option
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	const EFarsideTurnMode TurnMode = GI ? GI->GetTurnMode() : EFarsideTurnMode::SnapTurn;

	if (TurnMode == EFarsideTurnMode::SnapTurn)
	{
		if (FMath::Abs(GamepadTurnX) >= 0.65f && bSnapTurnStickArmed)
		{
			PerformSnapTurn(FMath::Sign(GamepadTurnX));
			bSnapTurnStickArmed = false;
		}
		else if (FMath::Abs(GamepadTurnX) < 0.25f)
		{
			bSnapTurnStickArmed = true;
		}
	}
	else if (FMath::Abs(GamepadTurnX) > 0.15f)
	{
		AddActorWorldRotation(FRotator(0.0f, GamepadTurnX * SmoothTurnSpeedDegPS * DeltaTime, 0.0f));
		ComfortVignettePulse = FMath::Max(ComfortVignettePulse, 0.38f);
	}

	// 1/6G Jetpack micro-stabilizer while airborne
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		if (MoveComp->IsFalling() && bJetpackHeld && SuitPropellantPct > 1.0f)
		{
			FVector Vel = MoveComp->Velocity;
			Vel.Z = FMath::Min(Vel.Z + JetpackStabilizeAccelCMPS2 * DeltaTime, 180.0f);
			MoveComp->Velocity = Vel;
			SuitPropellantPct = FMath::Max(0.0f, SuitPropellantPct - 24.0f * DeltaTime);
		}
		else if (!MoveComp->IsFalling())
		{
			SuitPropellantPct = FMath::Min(100.0f, SuitPropellantPct + 18.0f * DeltaTime);
		}
	}
}

void AFarsideEVACharacter::UpdateInteractionFocus(float DeltaTime)
{
	FocusedInteractActor = FindBestInteractTarget(CurrentInteractionPrompt);

	// Support hold-to-repair on Relay Beacons for tactile EVA repair feel
	if (bInteractHeld)
	{
		if (AFarsideRelayBeacon* Beacon = Cast<AFarsideRelayBeacon>(FocusedInteractActor))
		{
			if (Beacon->GetRelayState() != EFarsideRelayState::Online)
			{
				const float Rate = Beacon->RepairDurationSeconds > 0.1f ? (DeltaTime / Beacon->RepairDurationSeconds) : DeltaTime;
				if (Beacon->ApplyRepairImpulse(Rate))
				{
					TransientWristNotice = FString::Printf(TEXT("%s LOCKED ONLINE!"), *Beacon->GetRelayId().ToString());
					TransientNoticeTimer = 4.0f;
				}
			}
		}
	}
}

AActor* AFarsideEVACharacter::FindBestInteractTarget(FString& OutPrompt) const
{
	OutPrompt = TEXT("Explore 1/6G lunar ridge | Align 3 Relays");
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const bool bHmdActive = UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
	const FVector TraceStart = (bHmdActive && RightController)
		? RightController->GetComponentLocation()
		: (EVACamera ? EVACamera->GetComponentLocation() : GetActorLocation());
	const FVector TraceDir = (bHmdActive && RightController)
		? RightController->GetForwardVector()
		: (EVACamera ? EVACamera->GetForwardVector() : GetActorForwardVector());

	// First try direct aim line trace
	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(FarsideEVAInteract), false, this);
	if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceStart + TraceDir * InteractRangeCm, ECC_Visibility, QueryParams))
	{
		AActor* HitActor = Hit.GetActor();
		if (AFarsideRelayBeacon* Beacon = Cast<AFarsideRelayBeacon>(HitActor))
		{
			OutPrompt = (Beacon->GetRelayState() == EFarsideRelayState::Online)
				? FString::Printf(TEXT("%s [ONLINE]"), *Beacon->RelayDisplayName)
				: FString::Printf(TEXT("[F/TRIG] ALIGN %s (%.0f%%)"), *Beacon->RelayDisplayName, Beacon->GetRepairProgress() * 100.0f);
			return Beacon;
		}
		if (AFarsideSpaceMailbox* Mailbox = Cast<AFarsideSpaceMailbox>(HitActor))
		{
			OutPrompt = TEXT("[F/TRIG] SPACE MAILBOX | [1/2/3] PACKET");
			return Mailbox;
		}
		if (AFarsideCockpitPawn* Cockpit = Cast<AFarsideCockpitPawn>(HitActor))
		{
			OutPrompt = TEXT("[F/TRIG] BOARD LANDER COCKPIT");
			return Cockpit;
		}
	}

	// Proximity fallback so VR & desktop testers can seamlessly interact within arm's reach
	const FVector MyLoc = GetActorLocation();
	AActor* BestActor = nullptr;
	float BestDistSq = FMath::Square(InteractRangeCm);

	for (TActorIterator<AFarsideRelayBeacon> It(World); It; ++It)
	{
		const float DistSq = FVector::DistSquared(MyLoc, It->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestActor = *It;
			OutPrompt = (It->GetRelayState() == EFarsideRelayState::Online)
				? FString::Printf(TEXT("%s [ONLINE]"), *It->RelayDisplayName)
				: FString::Printf(TEXT("[F/TRIG] ALIGN %s (%.0f%%)"), *It->RelayDisplayName, It->GetRepairProgress() * 100.0f);
		}
	}

	for (TActorIterator<AFarsideSpaceMailbox> It(World); It; ++It)
	{
		const float DistSq = FVector::DistSquared(MyLoc, It->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestActor = *It;
			OutPrompt = TEXT("[F/TRIG] SPACE MAILBOX | [1/2/3] PACKET");
		}
	}

	if (SourceCockpit && FVector::DistSquared(MyLoc, SourceCockpit->GetActorLocation()) < BestDistSq)
	{
		BestActor = SourceCockpit.Get();
		OutPrompt = TEXT("[F/TRIG] BOARD LANDER COCKPIT");
	}

	return BestActor;
}

void AFarsideEVACharacter::RefreshWristHUD()
{
	if (!WristTelemetryText)
	{
		return;
	}

	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	const int32 OnlineRelays = GI ? GI->GetOnlineRelayCount() : 0;
	const int32 EvidenceCount = GI ? GI->GetCollectedEvidenceCount() : 0;
	const EFarsideMissionPhase Phase = GI ? GI->GetMissionPhase() : EFarsideMissionPhase::LunarEVA;

	const FString BottomLine = (TransientNoticeTimer > 0.0f && !TransientWristNotice.IsEmpty())
		? TransientWristNotice
		: CurrentInteractionPrompt;

	const FString HudStr = FString::Printf(
		TEXT("EVA SUIT // 1/6G\n")
		TEXT("RELAYS: %d/3 | EVD: %d\n")
		TEXT("JETPACK: %3.0f%% | %s\n")
		TEXT("%s"),
		OnlineRelays,
		EvidenceCount,
		SuitPropellantPct,
		*FarsideDriftHelpers::PhaseToString(Phase),
		*BottomLine);

	WristTelemetryText->SetText(FText::FromString(HudStr));
}

void AFarsideEVACharacter::HandleMouseX(float Value)
{
	if (!FMath::IsNearlyZero(Value) && !UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())
	{
		AddActorWorldRotation(FRotator(0.0f, Value * 2.1f, 0.0f));
	}
}

void AFarsideEVACharacter::HandleMouseY(float Value)
{
	if (!FMath::IsNearlyZero(Value) && !UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled() && EVACamera)
	{
		DesktopCameraPitchDeg = FMath::Clamp(DesktopCameraPitchDeg + Value * 1.8f, -75.0f, 75.0f);
		EVACamera->SetRelativeRotation(FRotator(DesktopCameraPitchDeg, 0.0f, 0.0f));
	}
}

void AFarsideEVACharacter::HandleJumpJetpackPressed()
{
	bJetpackHeld = true;
	Jump();
}

void AFarsideEVACharacter::HandleInteractPressed()
{
	bInteractHeld = true;
	TriggerPrimaryInteract();
}

void AFarsideEVACharacter::TriggerPrimaryInteract()
{
	FocusedInteractActor = FindBestInteractTarget(CurrentInteractionPrompt);

	if (AFarsideRelayBeacon* Beacon = Cast<AFarsideRelayBeacon>(FocusedInteractActor))
	{
		if (Beacon->GetRelayState() != EFarsideRelayState::Online)
		{
			if (Beacon->ApplyRepairImpulse(0.36f))
			{
				TransientWristNotice = FString::Printf(TEXT("%s LOCKED ONLINE!"), *Beacon->GetRelayId().ToString());
			}
			else
			{
				TransientWristNotice = FString::Printf(TEXT("ALIGNING %s: %.0f%%"),
					*Beacon->GetRelayId().ToString(), Beacon->GetRepairProgress() * 100.0f);
			}
			TransientNoticeTimer = 3.5f;
		}
		else
		{
			TransientWristNotice = TEXT("RELAY ALREADY LOCKED ONLINE");
			TransientNoticeTimer = 2.5f;
		}
		RefreshWristHUD();
		return;
	}

	if (AFarsideSpaceMailbox* Mailbox = Cast<AFarsideSpaceMailbox>(FocusedInteractActor))
	{
		Mailbox->InteractPrimary();
		TransientWristNotice = TEXT("SPACE MAILBOX INTERACTION TRIGGERED");
		TransientNoticeTimer = 3.5f;
		RefreshWristHUD();
		return;
	}

	if (Cast<AFarsideCockpitPawn>(FocusedInteractActor))
	{
		ReturnToCockpit();
		return;
	}
}

void AFarsideEVACharacter::HandleEvidenceScanPressed()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		if (GI->CollectEvidence(FName(TEXT("LUNAR_CORE_SAMPLE")), TEXT("Farside Anorthosite Regolith Core Scan")))
		{
			TransientWristNotice = TEXT("EVIDENCE ARCHIVED: LUNAR CORE SAMPLE");
		}
		else
		{
			TransientWristNotice = FString::Printf(TEXT("SUIT ARCHIVE: %d EVIDENCE PACKETS"), GI->GetCollectedEvidenceCount());
		}
		TransientNoticeTimer = 3.5f;
		RefreshWristHUD();
	}
}

void AFarsideEVACharacter::SelectMailboxPacketChoice(EFarsideEvidencePacket Packet)
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		GI->SelectEvidencePacket(Packet);
	}
	if (AFarsideDriftGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AFarsideDriftGameMode>() : nullptr)
	{
		if (AFarsideSpaceMailbox* Mailbox = GM->GetSpaceMailbox())
		{
			Mailbox->SelectPacket(Packet);
		}
	}
	TransientWristNotice = FString::Printf(TEXT("MAILBOX: %s"), *FarsideDriftHelpers::EvidencePacketToString(Packet));
	TransientNoticeTimer = 4.0f;
	RefreshWristHUD();
}

void AFarsideEVACharacter::ReturnToCockpit()
{
	if (AFarsideDriftGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AFarsideDriftGameMode>() : nullptr)
	{
		GM->TransitionEVAToCockpit(this);
	}
}

void AFarsideEVACharacter::PerformSnapTurn(float DirectionSign)
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	const float Degrees = GI ? GI->GetSnapTurnDegrees() : FarsideConstants::DefaultSnapTurnDegrees;
	AddActorWorldRotation(FRotator(0.0f, FMath::Sign(DirectionSign) * Degrees, 0.0f));
	ComfortVignettePulse = 0.55f;
}

void AFarsideEVACharacter::InjectAutomatedMove(const FVector& WorldDirection, float Scale)
{
	if (!WorldDirection.IsNearlyZero())
	{
		const FVector FlatDir = FVector(WorldDirection.X, WorldDirection.Y, 0.0f).GetSafeNormal();
		AddMovementInput(FlatDir, FMath::Clamp(Scale, 0.0f, 1.0f));
		SetActorRotation(FlatDir.Rotation());
	}
}

void AFarsideEVACharacter::HandleRetryPressed()
{
	if (AFarsideDriftGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AFarsideDriftGameMode>() : nullptr)
	{
		GM->RestartMissionFromOrbit(false);
	}
}

void AFarsideEVACharacter::HandleQuickSavePressed()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		const bool bSaved = GI->SaveMissionAtomic();
		TransientWristNotice = bSaved ? TEXT("ATOMIC SAVE OK [Slot0]") : TEXT("ATOMIC SAVE FAILED");
		TransientNoticeTimer = 3.5f;
		RefreshWristHUD();
	}
}

void AFarsideEVACharacter::HandleQuickLoadPressed()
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
			TransientWristNotice = TEXT("ATOMIC LOAD OK [Slot0]");
		}
		else
		{
			TransientWristNotice = TEXT("NO VALID SAVE SLOT");
		}
		TransientNoticeTimer = 3.5f;
		RefreshWristHUD();
	}
}

void AFarsideEVACharacter::HandleToggleVignettePressed()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		GI->SetComfortVignetteEnabled(!GI->IsComfortVignetteEnabled());
		TransientWristNotice = GI->IsComfortVignetteEnabled() ? TEXT("VIGNETTE: ON") : TEXT("VIGNETTE: OFF");
		TransientNoticeTimer = 3.0f;
		RefreshWristHUD();
	}
}

void AFarsideEVACharacter::HandleToggleTurnModePressed()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		const EFarsideTurnMode NextMode = (GI->GetTurnMode() == EFarsideTurnMode::SnapTurn)
			? EFarsideTurnMode::SmoothTurn
			: EFarsideTurnMode::SnapTurn;
		GI->SetTurnMode(NextMode);
		TransientWristNotice = (NextMode == EFarsideTurnMode::SnapTurn) ? TEXT("TURN: SNAP 30 DEG") : TEXT("TURN: SMOOTH");
		TransientNoticeTimer = 3.0f;
		RefreshWristHUD();
	}
}
