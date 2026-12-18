// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#include "FarsideSpaceMailbox.h"
#include "FarsideCockpitPawn.h"
#include "FarsideDriftGameInstance.h"
#include "FarsideDriftGameMode.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/ConstructorHelpers.h"

AFarsideSpaceMailbox::AFarsideSpaceMailbox()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootScene;

	InteractCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractCollision"));
	InteractCollision->SetupAttachment(RootScene);
	InteractCollision->SetBoxExtent(FVector(120.0f, 120.0f, 150.0f));
	InteractCollision->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
	InteractCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	// Iconic lunar outpost Space Mailbox silhouette
	PostBaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PostBaseMesh"));
	PostBaseMesh->SetupAttachment(RootScene);
	PostBaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 55.0f));
	PostBaseMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, 1.1f));

	MailboxBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MailboxBodyMesh"));
	MailboxBodyMesh->SetupAttachment(RootScene);
	MailboxBodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 145.0f));
	MailboxBodyMesh->SetRelativeScale3D(FVector(0.85f, 1.15f, 0.72f));

	SignalAntennaMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignalAntennaMesh"));
	SignalAntennaMesh->SetupAttachment(RootScene);
	SignalAntennaMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 235.0f));
	SignalAntennaMesh->SetRelativeScale3D(FVector(0.10f, 0.10f, 1.15f));

	StatusLampMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StatusLampMesh"));
	StatusLampMesh->SetupAttachment(RootScene);
	StatusLampMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 295.0f));
	StatusLampMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.32f));

	TerminalGlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TerminalGlowLight"));
	TerminalGlowLight->SetupAttachment(RootScene);
	TerminalGlowLight->SetRelativeLocation(FVector(0.0f, -95.0f, 220.0f));
	TerminalGlowLight->SetIntensity(5200.0f);
	TerminalGlowLight->SetAttenuationRadius(1500.0f);
	TerminalGlowLight->SetLightColor(FLinearColor(1.0f, 0.65f, 0.18f));

	// Dual diegetic spatial panels: Left/Upper terminal status, Right/Lower Earth Reply letter
	MainTerminalText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("MainTerminalText"));
	MainTerminalText->SetupAttachment(RootScene);
	MainTerminalText->SetRelativeLocation(FVector(-95.0f, -72.0f, 205.0f));
	MainTerminalText->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	MainTerminalText->SetHorizontalAlignment(EHTA_Center);
	MainTerminalText->SetVerticalAlignment(EVRTA_TextCenter);
	MainTerminalText->SetWorldSize(11.0f);
	MainTerminalText->SetTextRenderColor(FColor(255, 225, 130, 255));

	ReplyLetterText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ReplyLetterText"));
	ReplyLetterText->SetupAttachment(RootScene);
	ReplyLetterText->SetRelativeLocation(FVector(95.0f, -72.0f, 205.0f));
	ReplyLetterText->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	ReplyLetterText->SetHorizontalAlignment(EHTA_Center);
	ReplyLetterText->SetVerticalAlignment(EVRTA_TextCenter);
	ReplyLetterText->SetWorldSize(9.5f);
	ReplyLetterText->SetTextRenderColor(FColor(125, 255, 190, 255));

	MailboxWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("MailboxWidgetComponent"));
	MailboxWidgetComponent->SetupAttachment(RootScene);
	MailboxWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	MailboxWidgetComponent->SetDrawSize(FVector2D(820.0f, 520.0f));
	MailboxWidgetComponent->SetRelativeLocation(FVector(0.0f, -70.0f, 205.0f));
	MailboxWidgetComponent->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	MailboxWidgetComponent->SetRelativeScale3D(FVector(0.22f));
	MailboxWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	TerminalAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("TerminalAudioComponent"));
	TerminalAudioComponent->SetupAttachment(RootScene);
	TerminalAudioComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 180.0f));
	TerminalAudioComponent->bAutoActivate = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	if (CylinderFinder.Succeeded())
	{
		PostBaseMesh->SetStaticMesh(CylinderFinder.Object);
		SignalAntennaMesh->SetStaticMesh(CylinderFinder.Object);
	}
	if (CubeFinder.Succeeded())   { MailboxBodyMesh->SetStaticMesh(CubeFinder.Object); }
	if (SphereFinder.Succeeded()) { StatusLampMesh->SetStaticMesh(SphereFinder.Object); }

	if (MatFinder.Succeeded())
	{
		PostBaseMesh->SetMaterial(0, MatFinder.Object);
		MailboxBodyMesh->SetMaterial(0, MatFinder.Object);
		SignalAntennaMesh->SetMaterial(0, MatFinder.Object);
		StatusLampMesh->SetMaterial(0, MatFinder.Object);
	}
}

void AFarsideSpaceMailbox::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInterface* BodyMat = MailboxBodyMesh->GetMaterial(0))
	{
		if (UMaterialInstanceDynamic* MID = MailboxBodyMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, BodyMat))
		{
			// Iconic warm postal-amber/cobalt lunar terminal housing
			MID->SetVectorParameterValue(FName(TEXT("Color")), FLinearColor(0.08f, 0.24f, 0.48f));
		}
	}
	if (UMaterialInterface* LampMat = StatusLampMesh->GetMaterial(0))
	{
		StatusLampMID = StatusLampMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, LampMat);
	}

	SetupProceduralAudio();
	SyncFromGameInstance();
}

void AFarsideSpaceMailbox::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (TerminalAudioComponent)
	{
		TerminalAudioComponent->Stop();
	}
	Super::EndPlay(EndPlayReason);
}

void AFarsideSpaceMailbox::SetupProceduralAudio()
{
	if (!TerminalAudioComponent)
	{
		return;
	}

	ProceduralChimeWave = NewObject<USoundWaveProcedural>(this);
	if (!ProceduralChimeWave)
	{
		return;
	}

	ProceduralChimeWave->SetSampleRate(22050);
	ProceduralChimeWave->NumChannels = 1;
	ProceduralChimeWave->Duration = INDEFINITELY_LOOPING_DURATION;
	ProceduralChimeWave->bLooping = false;
	ProceduralChimeWave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;

	FSoundAttenuationSettings Attenuation;
	Attenuation.bSpatialize = true;
	Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	Attenuation.AttenuationShapeExtents = FVector(280.0f);
	Attenuation.FalloffDistance = 3800.0f;

	// Pre-queue one silent frame before Play() to prevent initial AudioMixer underflow
	TArray<int16> WarmupPcm;
	WarmupPcm.Init(0, 22050 / 10);
	ProceduralChimeWave->QueueAudio(reinterpret_cast<const uint8*>(WarmupPcm.GetData()), WarmupPcm.Num() * static_cast<int32>(sizeof(int16)));

	TerminalAudioComponent->bOverrideAttenuation = true;
	TerminalAudioComponent->AttenuationOverrides = Attenuation;
	TerminalAudioComponent->SetSound(ProceduralChimeWave);
	TerminalAudioComponent->SetVolumeMultiplier(0.24f);
	TerminalAudioComponent->Play();
}

void AFarsideSpaceMailbox::FeedProceduralAudio()
{
	if (!ProceduralChimeWave || !TerminalAudioComponent || !TerminalAudioComponent->IsPlaying())
	{
		return;
	}

	const int32 SampleRate = 22050;
	const int32 LowWaterBytes = (SampleRate / 5) * static_cast<int32>(sizeof(int16));
	if (ProceduralChimeWave->GetAvailableAudioByteCount() >= LowWaterBytes)
	{
		return;
	}

	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	const bool bReplyReady = GI && GI->IsEarthReplyReceived();

	const int32 NumSamples = SampleRate / 10;
	TArray<int16> PcmBuffer;
	PcmBuffer.SetNumUninitialized(NumSamples);

	double Freq = 196.0;
	double Period = 2.6;
	double Duty = 0.16;
	if (bIsTransmitting)
	{
		Freq = 660.0 + 220.0 * static_cast<double>(GetTransmissionProgress());
		Period = 0.32;
		Duty = 0.50;
	}
	else if (bReplyReady)
	{
		Freq = 587.33; // Warm D5 Earth-link chime
		Period = 1.8;
		Duty = 0.42;
	}

	const double Step = (2.0 * PI * Freq) / static_cast<double>(SampleRate);
	const double Dt = 1.0 / static_cast<double>(SampleRate);

	for (int32 Index = 0; Index < NumSamples; ++Index)
	{
		const double Pos = FMath::Fmod(AudioTime, Period) / Period;
		const float Env = (Pos < Duty) ? FMath::Sin(static_cast<float>((Pos / Duty) * PI)) : 0.0f;
		const float Sample = FMath::Sin(static_cast<float>(AudioPhase)) * Env * 8200.0f;
		PcmBuffer[Index] = static_cast<int16>(FMath::Clamp(Sample, -26000.0f, 26000.0f));

		AudioPhase += Step;
		AudioTime += Dt;
		if (AudioPhase >= 2.0 * PI) { AudioPhase -= 2.0 * PI; }
	}

	ProceduralChimeWave->QueueAudio(reinterpret_cast<const uint8*>(PcmBuffer.GetData()), NumSamples * static_cast<int32>(sizeof(int16)));
}

void AFarsideSpaceMailbox::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (StatusNoticeTimer > 0.0f)
	{
		StatusNoticeTimer = FMath::Max(0.0f, StatusNoticeTimer - DeltaTime);
	}

	if (bIsTransmitting)
	{
		TransmissionElapsed += DeltaTime;
		if (TransmissionElapsed >= LightDelayDurationSeconds)
		{
			bIsTransmitting = false;
			TransmissionElapsed = LightDelayDurationSeconds;
			if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
			{
				GI->CompleteEarthReplyDelivery();
			}
			StatusNotice = TEXT("EARTH REPLY ARRIVED! PRESS [F] TO COMMIT ENDING");
			StatusNoticeTimer = 12.0f;
			RefreshDisplayPanels();
		}
	}

	FeedProceduralAudio();

	DisplayRefreshAccumulator += DeltaTime;
	if (DisplayRefreshAccumulator >= 0.2f)
	{
		DisplayRefreshAccumulator = 0.0f;
		RefreshDisplayPanels();
	}
}

void AFarsideSpaceMailbox::SelectPacket(EFarsideEvidencePacket Packet)
{
	if (Packet == EFarsideEvidencePacket::None)
	{
		return;
	}
	SelectedPacket = Packet;
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		GI->SelectEvidencePacket(Packet);
	}
	StatusNotice = FString::Printf(TEXT("SELECTED: %s"), *FarsideDriftHelpers::EvidencePacketToString(Packet));
	StatusNoticeTimer = 4.0f;
	RefreshDisplayPanels();
}

void AFarsideSpaceMailbox::CycleSelectedPacket()
{
	switch (SelectedPacket)
	{
	case EFarsideEvidencePacket::SeismicCoreLog:
		SelectPacket(EFarsideEvidencePacket::OutpostTelemetryLog);
		break;
	case EFarsideEvidencePacket::OutpostTelemetryLog:
		SelectPacket(EFarsideEvidencePacket::BlackBoxDistress);
		break;
	default:
		SelectPacket(EFarsideEvidencePacket::SeismicCoreLog);
		break;
	}
}

bool AFarsideSpaceMailbox::BeginTransmission()
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	if (!GI)
	{
		return false;
	}

	if (!GI->AreAllRelaysOnline())
	{
		StatusNotice = FString::Printf(TEXT("FARSIDE BLACKOUT! ALIGN ALL 3 RELAYS (%d/3)"), GI->GetOnlineRelayCount());
		StatusNoticeTimer = 5.0f;
		RefreshDisplayPanels();
		return false;
	}

	if (bIsTransmitting)
	{
		return true;
	}

	if (!GI->SubmitMailboxTransmission(SelectedPacket))
	{
		return false;
	}

	bIsTransmitting = true;
	TransmissionElapsed = 0.0f;
	StatusNotice = TEXT("TRANSMITTING -> L2 HALO RELAY -> EARTH DSN...");
	StatusNoticeTimer = LightDelayDurationSeconds + 1.0f;
	RefreshDisplayPanels();
	return true;
}

bool AFarsideSpaceMailbox::CommitSelectedEnding()
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	if (!GI || !GI->IsEarthReplyReceived())
	{
		return false;
	}

	const EFarsideEndingType TargetEnding = FarsideDriftHelpers::PacketToEnding(SelectedPacket);
	GI->CommitEndingChoice(TargetEnding);

	if (TargetEnding == EFarsideEndingType::ReturnBurn)
	{
		if (AFarsideDriftGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AFarsideDriftGameMode>() : nullptr)
		{
			if (GI->IsPlayerInEVA() && GM->GetActiveEVACharacter())
			{
				GM->TransitionEVAToCockpit(GM->GetActiveEVACharacter());
			}
			if (AFarsideCockpitPawn* Cockpit = GM->GetActiveCockpitPawn())
			{
				Cockpit->InitiateReturnBurnLaunch();
			}
		}
	}

	StatusNotice = FString::Printf(TEXT("ENDING CONFIRMED: %s"), *FarsideDriftHelpers::EndingToString(TargetEnding));
	StatusNoticeTimer = 15.0f;
	RefreshDisplayPanels();
	return true;
}

void AFarsideSpaceMailbox::InteractPrimary()
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	if (!GI)
	{
		return;
	}

	if (GI->IsEarthReplyReceived())
	{
		CommitSelectedEnding();
	}
	else if (!bIsTransmitting)
	{
		BeginTransmission();
	}
}

void AFarsideSpaceMailbox::ResetMailbox()
{
	bIsTransmitting = false;
	TransmissionElapsed = 0.0f;
	SelectedPacket = EFarsideEvidencePacket::SeismicCoreLog;
	StatusNotice.Reset();
	StatusNoticeTimer = 0.0f;
	RefreshDisplayPanels();
}

void AFarsideSpaceMailbox::SyncFromGameInstance()
{
	if (UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance()))
	{
		if (GI->GetSelectedEvidencePacket() != EFarsideEvidencePacket::None)
		{
			SelectedPacket = GI->GetSelectedEvidencePacket();
		}
	}
	RefreshDisplayPanels();
}

float AFarsideSpaceMailbox::GetTransmissionProgress() const
{
	if (LightDelayDurationSeconds <= 0.01f)
	{
		return 1.0f;
	}
	return FMath::Clamp(TransmissionElapsed / LightDelayDurationSeconds, 0.0f, 1.0f);
}

void AFarsideSpaceMailbox::RefreshDisplayPanels()
{
	UFarsideDriftGameInstance* GI = Cast<UFarsideDriftGameInstance>(GetGameInstance());
	const int32 OnlineRelays = GI ? GI->GetOnlineRelayCount() : 0;
	const int32 EvidenceCount = GI ? GI->GetCollectedEvidenceCount() : 0;
	const bool bAllOnline = GI && GI->AreAllRelaysOnline();
	const bool bReplyReceived = GI && GI->IsEarthReplyReceived();

	FLinearColor LampColor(1.0f, 0.55f, 0.12f);
	if (bReplyReceived)
	{
		LampColor = FLinearColor(0.15f, 1.0f, 0.55f);
	}
	else if (bIsTransmitting)
	{
		LampColor = FLinearColor(0.10f, 0.88f, 1.0f);
	}
	else if (bAllOnline)
	{
		LampColor = FLinearColor(0.35f, 0.95f, 1.0f);
	}

	if (StatusLampMID)
	{
		StatusLampMID->SetVectorParameterValue(FName(TEXT("Color")), LampColor);
	}
	if (TerminalGlowLight)
	{
		TerminalGlowLight->SetLightColor(LampColor);
	}

	if (MainTerminalText)
	{
		FString LinkStatus = TEXT("LINK: BLACKOUT");
		if (bReplyReceived)
		{
			LinkStatus = TEXT("LINK: EARTH REPLY RECEIVED");
		}
		else if (bIsTransmitting)
		{
			LinkStatus = FString::Printf(TEXT("BOUNCING L2: %3.0f%%"), GetTransmissionProgress() * 100.0f);
		}
		else if (bAllOnline)
		{
			LinkStatus = TEXT("LINK: READY [F TO SEND]");
		}

		const FString Footer = (StatusNoticeTimer > 0.0f && !StatusNotice.IsEmpty())
			? StatusNotice
			: TEXT("[1] Return Burn | [2] Outpost | [3] Rescue");

		const FString MainStr = FString::Printf(
			TEXT("SPACE MAILBOX // FARSIDE OUTPOST\n")
			TEXT("--------------------------------\n")
			TEXT("RELAYS: %d / 3 | EVIDENCE: %d\n")
			TEXT("%s\n")
			TEXT("PACKET: %s\n")
			TEXT("%s"),
			OnlineRelays,
			EvidenceCount,
			*LinkStatus,
			*FarsideDriftHelpers::EvidencePacketToString(SelectedPacket),
			*Footer);
		MainTerminalText->SetText(FText::FromString(MainStr));
	}

	if (ReplyLetterText)
	{
		if (bReplyReceived && GI)
		{
			const FFarsideMailboxLetter& Letter = GI->GetLatestEarthReply();
			const FString LetterStr = FString::Printf(
				TEXT("INCOMING EARTH TRANSMISSION\n")
				TEXT("FROM: %s\n")
				TEXT("SUBJ: %s\n")
				TEXT("---------------------------\n")
				TEXT("%s"),
				*Letter.SenderTitle,
				*Letter.SubjectLine,
				*Letter.BodyText);
			ReplyLetterText->SetText(FText::FromString(LetterStr));
		}
		else if (bIsTransmitting)
		{
			const FString BounceStr = FString::Printf(
				TEXT("L2 HALO RELAY BOUNCE\n")
				TEXT("--------------------\n")
				TEXT("FARSIDE -> L2 -> EARTH DSN\n")
				TEXT("LIGHT DELAY: %.1f / %.1f s\n")
				TEXT("HOLD CHANNEL OPEN..."),
				TransmissionElapsed,
				LightDelayDurationSeconds);
			ReplyLetterText->SetText(FText::FromString(BounceStr));
		}
		else
		{
			ReplyLetterText->SetText(FText::FromString(
				TEXT("EARTH MAILBOX INBOX\n")
				TEXT("-------------------\n")
				TEXT("AWAITING FARSIDE UPLINK\n")
				TEXT("Restore 3 Relays & Transmit\n")
				TEXT("to receive Earth's reply.")));
		}
	}
}
