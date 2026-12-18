// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#include "FarsideRelayBeacon.h"
#include "FarsideDriftGameInstance.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/ConstructorHelpers.h"

AFarsideRelayBeacon::AFarsideRelayBeacon()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootScene;

	InteractCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractCollision"));
	InteractCollision->SetupAttachment(RootScene);
	InteractCollision->SetBoxExtent(FVector(95.0f, 95.0f, 165.0f));
	InteractCollision->SetRelativeLocation(FVector(0.0f, 0.0f, 165.0f));
	InteractCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	PedestalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PedestalMesh"));
	PedestalMesh->SetupAttachment(RootScene);
	PedestalMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 35.0f));
	PedestalMesh->SetRelativeScale3D(FVector(1.3f, 1.3f, 0.7f));

	MastMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MastMesh"));
	MastMesh->SetupAttachment(RootScene);
	MastMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 175.0f));
	MastMesh->SetRelativeScale3D(FVector(0.24f, 0.24f, 2.3f));

	DishMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DishMesh"));
	DishMesh->SetupAttachment(RootScene);
	DishMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 290.0f));
	DishMesh->SetRelativeRotation(FRotator(38.0f, 0.0f, 0.0f));
	DishMesh->SetRelativeScale3D(FVector(1.25f, 1.25f, 0.45f));

	BeaconCoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconCoreMesh"));
	BeaconCoreMesh->SetupAttachment(RootScene);
	BeaconCoreMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 335.0f));
	BeaconCoreMesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 0.45f));

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(RootScene);
	StatusLight->SetRelativeLocation(FVector(0.0f, 0.0f, 355.0f));
	StatusLight->SetIntensity(4500.0f);
	StatusLight->SetAttenuationRadius(1200.0f);
	StatusLight->SetLightColor(FLinearColor(1.0f, 0.12f, 0.08f));

	StatusPanelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusPanelText"));
	StatusPanelText->SetupAttachment(RootScene);
	StatusPanelText->SetRelativeLocation(FVector(0.0f, -85.0f, 150.0f));
	StatusPanelText->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	StatusPanelText->SetHorizontalAlignment(EHTA_Center);
	StatusPanelText->SetVerticalAlignment(EVRTA_TextCenter);
	StatusPanelText->SetWorldSize(14.0f);
	StatusPanelText->SetTextRenderColor(FColor(255, 90, 80, 255));

	BeaconAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("BeaconAudioComponent"));
	BeaconAudioComponent->SetupAttachment(RootScene);
	BeaconAudioComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 310.0f));
	BeaconAudioComponent->bAutoActivate = false;

	// Standard UE BasicShapes for guaranteed runtime visual legibility
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	if (CubeFinder.Succeeded())     { PedestalMesh->SetStaticMesh(CubeFinder.Object); }
	if (CylinderFinder.Succeeded()) { MastMesh->SetStaticMesh(CylinderFinder.Object); }
	if (ConeFinder.Succeeded())     { DishMesh->SetStaticMesh(ConeFinder.Object); }
	if (SphereFinder.Succeeded())   { BeaconCoreMesh->SetStaticMesh(SphereFinder.Object); }

	if (MatFinder.Succeeded())
	{
		PedestalMesh->SetMaterial(0, MatFinder.Object);
		MastMesh->SetMaterial(0, MatFinder.Object);
		DishMesh->SetMaterial(0, MatFinder.Object);
		BeaconCoreMesh->SetMaterial(0, MatFinder.Object);
	}
}

void AFarsideRelayBeacon::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInterface* BaseMat = BeaconCoreMesh->GetMaterial(0))
	{
		BeaconCoreMID = BeaconCoreMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, BaseMat);
	}
	if (UMaterialInterface* PedMat = PedestalMesh->GetMaterial(0))
	{
		if (UMaterialInstanceDynamic* MID = PedestalMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, PedMat))
		{
			MID->SetVectorParameterValue(FName(TEXT("Color")), FLinearColor(0.14f, 0.15f, 0.17f));
		}
	}
	if (UMaterialInterface* DishMat = DishMesh->GetMaterial(0))
	{
		if (UMaterialInstanceDynamic* MID = DishMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, DishMat))
		{
			MID->SetVectorParameterValue(FName(TEXT("Color")), FLinearColor(0.75f, 0.78f, 0.82f));
		}
	}

	SetupProceduralAudio();
	RefreshVisualState();
}

void AFarsideRelayBeacon::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (BeaconAudioComponent)
	{
		BeaconAudioComponent->Stop();
	}
	Super::EndPlay(EndPlayReason);
}

void AFarsideRelayBeacon::SetupProceduralAudio()
{
	if (!BeaconAudioComponent)
	{
		return;
	}

	ProceduralBeaconWave = NewObject<USoundWaveProcedural>(this);
	if (!ProceduralBeaconWave)
	{
		return;
	}

	ProceduralBeaconWave->SetSampleRate(22050);
	ProceduralBeaconWave->NumChannels = 1;
	ProceduralBeaconWave->Duration = INDEFINITELY_LOOPING_DURATION;
	ProceduralBeaconWave->bLooping = false;
	ProceduralBeaconWave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;

	FSoundAttenuationSettings Attenuation;
	Attenuation.bSpatialize = true;
	Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	Attenuation.AttenuationShapeExtents = FVector(300.0f);
	Attenuation.FalloffDistance = 4200.0f;

	// Pre-queue one silent frame before Play() to prevent initial AudioMixer underflow
	TArray<int16> WarmupPcm;
	WarmupPcm.Init(0, 22050 / 10);
	ProceduralBeaconWave->QueueAudio(reinterpret_cast<const uint8*>(WarmupPcm.GetData()), WarmupPcm.Num() * static_cast<int32>(sizeof(int16)));

	BeaconAudioComponent->bOverrideAttenuation = true;
	BeaconAudioComponent->AttenuationOverrides = Attenuation;
	BeaconAudioComponent->SetSound(ProceduralBeaconWave);
	BeaconAudioComponent->SetVolumeMultiplier(0.28f);
	BeaconAudioComponent->Play();
}

void AFarsideRelayBeacon::FeedProceduralBeaconAudio()
{
	if (!ProceduralBeaconWave || !BeaconAudioComponent || !BeaconAudioComponent->IsPlaying())
	{
		return;
	}

	const int32 SampleRate = 22050;
	const int32 LowWaterBytes = (SampleRate / 5) * static_cast<int32>(sizeof(int16));
	if (ProceduralBeaconWave->GetAvailableAudioByteCount() >= LowWaterBytes)
	{
		return;
	}

	const int32 NumSamples = SampleRate / 10;
	TArray<int16> PcmBuffer;
	PcmBuffer.SetNumUninitialized(NumSamples);

	double FreqA = static_cast<double>(BaseHarmonicFrequencyHz);
	double FreqB = FreqA * 1.5;
	double PulsePeriod = 2.0;
	double PulseDuty = 0.20;

	if (RelayState == EFarsideRelayState::Aligning)
	{
		FreqA = 360.0 + 180.0 * static_cast<double>(RepairProgress);
		FreqB = FreqA * 1.25;
		PulsePeriod = 0.65;
		PulseDuty = 0.45;
	}
	else if (RelayState == EFarsideRelayState::Online)
	{
		FreqA = 528.0;
		FreqB = 792.0; // Pure fifth lock harmony
		PulsePeriod = 2.8;
		PulseDuty = 0.35;
	}

	const double StepA = (2.0 * PI * FreqA) / static_cast<double>(SampleRate);
	const double StepB = (2.0 * PI * FreqB) / static_cast<double>(SampleRate);
	const double Dt = 1.0 / static_cast<double>(SampleRate);

	for (int32 Index = 0; Index < NumSamples; ++Index)
	{
		const double CyclePos = FMath::Fmod(AudioEnvelopeTime, PulsePeriod) / PulsePeriod;
		double Envelope = 0.0;
		if (CyclePos < PulseDuty)
		{
			Envelope = FMath::Sin(static_cast<float>((CyclePos / PulseDuty) * PI));
		}

		const float Wave = (RelayState == EFarsideRelayState::Online)
			? (0.6f * FMath::Sin(static_cast<float>(AudioPhaseA)) + 0.4f * FMath::Sin(static_cast<float>(AudioPhaseB)))
			: FMath::Sin(static_cast<float>(AudioPhaseA));

		const float Sample = Wave * static_cast<float>(Envelope) * 9500.0f;
		PcmBuffer[Index] = static_cast<int16>(FMath::Clamp(Sample, -26000.0f, 26000.0f));

		AudioPhaseA += StepA;
		AudioPhaseB += StepB;
		AudioEnvelopeTime += Dt;
		if (AudioPhaseA >= 2.0 * PI) { AudioPhaseA -= 2.0 * PI; }
		if (AudioPhaseB >= 2.0 * PI) { AudioPhaseB -= 2.0 * PI; }
	}

	ProceduralBeaconWave->QueueAudio(reinterpret_cast<const uint8*>(PcmBuffer.GetData()), NumSamples * static_cast<int32>(sizeof(int16)));
}

void AFarsideRelayBeacon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	PulseTime += DeltaTime;
	FeedProceduralBeaconAudio();

	// Dish azimuth rotation feedback & light pulse
	if (DishMesh)
	{
		if (RelayState == EFarsideRelayState::Aligning)
		{
			DishMesh->AddLocalRotation(FRotator(0.0f, 45.0f * DeltaTime, 0.0f));
		}
		else if (RelayState == EFarsideRelayState::Online)
		{
			const FRotator TargetRot(22.0f, 0.0f, 0.0f);
			DishMesh->SetRelativeRotation(FMath::RInterpTo(DishMesh->GetRelativeRotation(), TargetRot, DeltaTime, 2.0f));
		}
	}

	if (StatusLight)
	{
		float PulseIntensity = 4200.0f;
		if (RelayState == EFarsideRelayState::Offline)
		{
			PulseIntensity = 1800.0f + 2600.0f * (0.5f + 0.5f * FMath::Sin(PulseTime * 2.5f));
		}
		else if (RelayState == EFarsideRelayState::Aligning)
		{
			PulseIntensity = 3000.0f + 3500.0f * (0.5f + 0.5f * FMath::Sin(PulseTime * 8.0f));
		}
		else
		{
			PulseIntensity = 5400.0f + 600.0f * FMath::Sin(PulseTime * 1.5f);
		}
		StatusLight->SetIntensity(PulseIntensity);
	}
}

void AFarsideRelayBeacon::ConfigureRelay(FName InRelayId, const FString& InDisplayName, FName InEvidenceId, const FString& InEvidenceDesc)
{
	RelayId = InRelayId;
	RelayDisplayName = InDisplayName;
	AssociatedEvidenceId = InEvidenceId;
	AssociatedEvidenceDescription = InEvidenceDesc;
	RefreshVisualState();
}

bool AFarsideRelayBeacon::ApplyRepairImpulse(float DeltaProgress)
{
	if (RelayState == EFarsideRelayState::Online)
	{
		return true;
	}

	RepairProgress = FMath::Clamp(RepairProgress + FMath::Max(0.0f, DeltaProgress), 0.0f, 1.0f);
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());

	if (RepairProgress >= 1.0f)
	{
		RelayState = EFarsideRelayState::Online;
		if (GI)
		{
			if (!AssociatedEvidenceId.IsNone())
			{
				GI->CollectEvidence(AssociatedEvidenceId, AssociatedEvidenceDescription);
			}
			GI->UpdateRelayState(RelayId, EFarsideRelayState::Online);
		}
	}
	else if (RelayState == EFarsideRelayState::Offline && RepairProgress > 0.0f)
	{
		RelayState = EFarsideRelayState::Aligning;
		if (GI)
		{
			GI->UpdateRelayState(RelayId, EFarsideRelayState::Aligning);
		}
	}

	RefreshVisualState();
	return RelayState == EFarsideRelayState::Online;
}

void AFarsideRelayBeacon::ForceCompleteRepair()
{
	ApplyRepairImpulse(1.0f);
}

void AFarsideRelayBeacon::SyncStateFromSave(EFarsideRelayState SavedState)
{
	RelayState = SavedState;
	RepairProgress = (SavedState == EFarsideRelayState::Online) ? 1.0f : (SavedState == EFarsideRelayState::Aligning ? 0.5f : 0.0f);
	RefreshVisualState();
}

void AFarsideRelayBeacon::ResetBeacon()
{
	RelayState = EFarsideRelayState::Offline;
	RepairProgress = 0.0f;
	RefreshVisualState();
}

void AFarsideRelayBeacon::RefreshVisualState()
{
	FLinearColor LightColor(1.0f, 0.12f, 0.08f);
	FColor TextColor(255, 90, 80, 255);

	if (RelayState == EFarsideRelayState::Aligning)
	{
		LightColor = FLinearColor(1.0f, 0.68f, 0.05f);
		TextColor = FColor(255, 200, 70, 255);
	}
	else if (RelayState == EFarsideRelayState::Online)
	{
		LightColor = FLinearColor(0.08f, 0.92f, 1.0f);
		TextColor = FColor(90, 245, 255, 255);
	}

	if (BeaconCoreMID)
	{
		BeaconCoreMID->SetVectorParameterValue(FName(TEXT("Color")), LightColor);
	}
	if (StatusLight)
	{
		StatusLight->SetLightColor(LightColor);
	}
	if (StatusPanelText)
	{
		const FString PanelText = FString::Printf(
			TEXT("%s\n[%s]\nALIGN: %3.0f%%"),
			*RelayDisplayName,
			*FarsideDriftHelpers::RelayStateToString(RelayState),
			RepairProgress * 100.0f);
		StatusPanelText->SetText(FText::FromString(PanelText));
		StatusPanelText->SetTextRenderColor(TextColor);
	}
}
