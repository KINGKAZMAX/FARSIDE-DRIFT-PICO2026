// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#pragma once

#include "CoreMinimal.h"
#include "FarsideDriftTypes.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogFarsideDrift, Log, All);

UENUM(BlueprintType)
enum class EFarsideMissionPhase : uint8
{
	OrbitalWake          UMETA(DisplayName = "Orbital Wake"),
	DriftBlackout        UMETA(DisplayName = "Drift Blackout"),
	ManualLanding        UMETA(DisplayName = "Manual Landing"),
	LunarEVA             UMETA(DisplayName = "Lunar EVA"),
	RelayRepair          UMETA(DisplayName = "Relay Repair"),
	SpaceMailboxDispatch UMETA(DisplayName = "Space Mailbox Dispatch"),
	EarthReplyReceived   UMETA(DisplayName = "Earth Reply Received"),
	EndingReturn         UMETA(DisplayName = "Ending A: Return Burn"),
	EndingWatch          UMETA(DisplayName = "Ending B: Stay at Outpost"),
	EndingDrift          UMETA(DisplayName = "Ending C: Emergency Drift Rescue"),
	CrashRetry           UMETA(DisplayName = "Crash Retry")
};

UENUM(BlueprintType)
enum class EFarsideRelayState : uint8
{
	Offline  UMETA(DisplayName = "Offline"),
	Aligning UMETA(DisplayName = "Aligning"),
	Online   UMETA(DisplayName = "Online")
};

UENUM(BlueprintType)
enum class EFarsideEvidencePacket : uint8
{
	None                UMETA(DisplayName = "None"),
	SeismicCoreLog      UMETA(DisplayName = "1: Seismic Core & Telemetry (Return Burn)"),
	OutpostTelemetryLog UMETA(DisplayName = "2: Outpost Beacon Archive (Stay at Outpost)"),
	BlackBoxDistress    UMETA(DisplayName = "3: Orbital Black-Box Distress (Emergency Drift Rescue)")
};

UENUM(BlueprintType)
enum class EFarsideEndingType : uint8
{
	None                 UMETA(DisplayName = "None"),
	ReturnBurn           UMETA(DisplayName = "Ending A: Return Burn"),
	StayAtOutpost        UMETA(DisplayName = "Ending B: Stay at Outpost"),
	EmergencyDriftRescue UMETA(DisplayName = "Ending C: Emergency Drift Rescue")
};

UENUM(BlueprintType)
enum class EFarsideTurnMode : uint8
{
	SnapTurn   UMETA(DisplayName = "Snap Turn (Comfort Default)"),
	SmoothTurn UMETA(DisplayName = "Smooth Turn")
};

USTRUCT(BlueprintType)
struct FARSIDEDRIFTCORE_API FFarsideMissionLogEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Log")
	double TimestampSeconds = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Log")
	EFarsideMissionPhase Phase = EFarsideMissionPhase::OrbitalWake;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Log")
	FString Category;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Log")
	FString Message;
};

USTRUCT(BlueprintType)
struct FARSIDEDRIFTCORE_API FFarsideTelemetrySnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Telemetry")
	float AltitudeMeters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Telemetry")
	float VerticalSpeedMPS = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Telemetry")
	float HorizontalSpeedMPS = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Telemetry")
	float FuelRemainingPct = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Telemetry")
	float DeltaVMPS = 420.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Telemetry")
	float AngularSpeedDegPerSec = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Telemetry")
	float ComfortVignetteIntensity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Telemetry")
	float CommsSignalStrength = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Telemetry")
	bool bInFarsideBlackout = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Telemetry")
	bool bWithinLandingZone = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Telemetry")
	bool bSafeTouchdownVelocity = true;
};

USTRUCT(BlueprintType)
struct FARSIDEDRIFTCORE_API FFarsideMailboxLetter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mailbox")
	EFarsideEvidencePacket PacketType = EFarsideEvidencePacket::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mailbox")
	FString SenderTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mailbox")
	FString SubjectLine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mailbox")
	FString BodyText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mailbox")
	float LightDelaySeconds = 4.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Mailbox")
	EFarsideEndingType ResultingEnding = EFarsideEndingType::None;
};

USTRUCT(BlueprintType)
struct FARSIDEDRIFTCORE_API FFarsideSoakSample
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Soak")
	double ElapsedSeconds = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Soak")
	float RollingFPS = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Soak")
	float FrameTimeMs = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Soak")
	double UsedPhysicalMB = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Soak")
	double AvailablePhysicalMB = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Soak")
	int32 ActorCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Soak")
	int32 PhaseTransitionCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Soak")
	int32 SaveLoadPassCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Soak")
	FString CurrentPhaseName;
};

namespace FarsideConstants
{
	inline const TCHAR* DefaultSaveSlot = TEXT("FarsideDrift_Slot0");
	inline const TCHAR* BackupSaveSlot  = TEXT("FarsideDrift_Slot0_Backup");
	inline const TCHAR* TempSaveSlot    = TEXT("FarsideDrift_Slot0_Temp");
	inline constexpr int32 DefaultUserIndex = 0;

	inline constexpr int32 RequiredRelayCount = 3;
	inline constexpr int32 MaxMissionLogEntries = 256;

	inline constexpr float SafeTouchdownMaxSpeedMPS = 4.5f;
	inline constexpr float CrashThresholdSpeedMPS = 8.5f;
	inline constexpr float LunarGravityScale = 0.165f;
	inline constexpr float LunarGravityCMPS2 = 162.0f;
	inline constexpr float DefaultSnapTurnDegrees = 30.0f;
	inline constexpr float MailboxLightDelaySeconds = 4.2f;

	inline const TCHAR* RelayIdAlpha = TEXT("RELAY_ALPHA");
	inline const TCHAR* RelayIdBeta  = TEXT("RELAY_BETA");
	inline const TCHAR* RelayIdGamma = TEXT("RELAY_GAMMA");
}

namespace FarsideDriftHelpers
{
	inline FString PhaseToString(EFarsideMissionPhase Phase)
	{
		switch (Phase)
		{
		case EFarsideMissionPhase::OrbitalWake:          return TEXT("OrbitalWake");
		case EFarsideMissionPhase::DriftBlackout:        return TEXT("DriftBlackout");
		case EFarsideMissionPhase::ManualLanding:        return TEXT("ManualLanding");
		case EFarsideMissionPhase::LunarEVA:             return TEXT("LunarEVA");
		case EFarsideMissionPhase::RelayRepair:          return TEXT("RelayRepair");
		case EFarsideMissionPhase::SpaceMailboxDispatch: return TEXT("SpaceMailboxDispatch");
		case EFarsideMissionPhase::EarthReplyReceived:   return TEXT("EarthReplyReceived");
		case EFarsideMissionPhase::EndingReturn:         return TEXT("EndingReturn");
		case EFarsideMissionPhase::EndingWatch:          return TEXT("EndingWatch");
		case EFarsideMissionPhase::EndingDrift:          return TEXT("EndingDrift");
		case EFarsideMissionPhase::CrashRetry:           return TEXT("CrashRetry");
		default:                                         return TEXT("Unknown");
		}
	}

	inline FString PhaseToDisplayLabel(EFarsideMissionPhase Phase)
	{
		switch (Phase)
		{
		case EFarsideMissionPhase::OrbitalWake:          return TEXT("PHASE 1: ORBITAL WAKE - STABILIZE RCS");
		case EFarsideMissionPhase::DriftBlackout:        return TEXT("PHASE 2: FARSIDE BLACKOUT - RETRO BRAKE");
		case EFarsideMissionPhase::ManualLanding:        return TEXT("PHASE 3: MANUAL LUNAR DESCENT (<4.5 m/s)");
		case EFarsideMissionPhase::LunarEVA:             return TEXT("PHASE 4: 1/6G LUNAR EVA - LOCATE RELAYS");
		case EFarsideMissionPhase::RelayRepair:          return TEXT("PHASE 5: ALIGN 3 ORBITAL RELAY BEACONS");
		case EFarsideMissionPhase::SpaceMailboxDispatch: return TEXT("PHASE 6: SPACE MAILBOX - TRANSMIT TO EARTH");
		case EFarsideMissionPhase::EarthReplyReceived:   return TEXT("PHASE 7: EARTH REPLY RECEIVED - CHOOSE FATE");
		case EFarsideMissionPhase::EndingReturn:         return TEXT("ENDING A: RETURN BURN - TRANS-EARTH INJECTION");
		case EFarsideMissionPhase::EndingWatch:          return TEXT("ENDING B: FARSIDE WATCH - OUTPOST KEEPER");
		case EFarsideMissionPhase::EndingDrift:          return TEXT("ENDING C: EMERGENCY DRIFT RESCUE WINDOW");
		case EFarsideMissionPhase::CrashRetry:           return TEXT("HULL BREACH - PRESS [R] TO RETRY DESCENT");
		default:                                         return TEXT("STANDBY");
		}
	}

	inline FString RelayStateToString(EFarsideRelayState State)
	{
		switch (State)
		{
		case EFarsideRelayState::Offline:  return TEXT("OFFLINE");
		case EFarsideRelayState::Aligning: return TEXT("ALIGNING");
		case EFarsideRelayState::Online:   return TEXT("ONLINE");
		default:                           return TEXT("UNKNOWN");
		}
	}

	inline FString EvidencePacketToString(EFarsideEvidencePacket Packet)
	{
		switch (Packet)
		{
		case EFarsideEvidencePacket::SeismicCoreLog:      return TEXT("[1] SEISMIC CORE & FUEL TELEMETRY");
		case EFarsideEvidencePacket::OutpostTelemetryLog: return TEXT("[2] OUTPOST ARCHIVE & SENSOR LOGS");
		case EFarsideEvidencePacket::BlackBoxDistress:    return TEXT("[3] ORBITAL BLACK-BOX DISTRESS");
		default:                                          return TEXT("NONE SELECTED");
		}
	}

	inline FString EndingToString(EFarsideEndingType Ending)
	{
		switch (Ending)
		{
		case EFarsideEndingType::ReturnBurn:           return TEXT("Ending A: Return Burn");
		case EFarsideEndingType::StayAtOutpost:        return TEXT("Ending B: Stay at Outpost");
		case EFarsideEndingType::EmergencyDriftRescue: return TEXT("Ending C: Emergency Drift Rescue");
		default:                                       return TEXT("None");
		}
	}

	inline EFarsideEndingType PacketToEnding(EFarsideEvidencePacket Packet)
	{
		switch (Packet)
		{
		case EFarsideEvidencePacket::SeismicCoreLog:      return EFarsideEndingType::ReturnBurn;
		case EFarsideEvidencePacket::OutpostTelemetryLog: return EFarsideEndingType::StayAtOutpost;
		case EFarsideEvidencePacket::BlackBoxDistress:    return EFarsideEndingType::EmergencyDriftRescue;
		default:                                          return EFarsideEndingType::None;
		}
	}

	inline EFarsideMissionPhase EndingToPhase(EFarsideEndingType Ending)
	{
		switch (Ending)
		{
		case EFarsideEndingType::ReturnBurn:           return EFarsideMissionPhase::EndingReturn;
		case EFarsideEndingType::StayAtOutpost:        return EFarsideMissionPhase::EndingWatch;
		case EFarsideEndingType::EmergencyDriftRescue: return EFarsideMissionPhase::EndingDrift;
		default:                                       return EFarsideMissionPhase::EarthReplyReceived;
		}
	}

	inline FFarsideMailboxLetter BuildEarthReplyLetter(EFarsideEvidencePacket Packet)
	{
		FFarsideMailboxLetter Letter;
		Letter.PacketType = Packet;
		Letter.LightDelaySeconds = FarsideConstants::MailboxLightDelaySeconds;
		Letter.ResultingEnding = PacketToEnding(Packet);

		switch (Packet)
		{
		case EFarsideEvidencePacket::SeismicCoreLog:
			Letter.SenderTitle = TEXT("DEEP SPACE NETWORK // FLIGHT DYNAMICS DESK");
			Letter.SubjectLine = TEXT("TEI BURN SOLUTION CONFIRMED - BRING HER HOME");
			Letter.BodyText = TEXT("Farside Relay lock verified through L2 Halo.\n")
			                  TEXT("Your seismic core readings clear the ascent vector.\n")
			                  TEXT("Burn solution uploaded to cockpit guidance.\n")
			                  TEXT("Board lander or confirm [F] to ignite Return Burn.");
			break;

		case EFarsideEvidencePacket::OutpostTelemetryLog:
			Letter.SenderTitle = TEXT("LUNAR FARSIDE SCIENCE CONSORTIUM // EARTH");
			Letter.SubjectLine = TEXT("DEEP-SKY ARRAY SAVED - OUTPOST WATCH AUTHORIZED");
			Letter.BodyText = TEXT("Your outpost logs prove the farside quiet zone is intact.\n")
			                  TEXT("Resupply tanker launches in 19 sols; oxygen scrubber cleared.\n")
			                  TEXT("If you hold the station, humanity keeps its ears on the void.\n")
			                  TEXT("Confirm [F] to claim the Farside Watch.");
			break;

		case EFarsideEvidencePacket::BlackBoxDistress:
		default:
			Letter.SenderTitle = TEXT("CISLUNAR SAR COMMAND // EMERGENCY CHANNEL");
			Letter.SubjectLine = TEXT("DISTRESS VECTOR LOCKED - DRIFT INTERCEPT PLOTTED");
			Letter.BodyText = TEXT("Black-box burst punched through the farside horizon.\n")
			                  TEXT("Orbital tug is burning hard on an eccentric rescue intercept.\n")
			                  TEXT("Hold suit reserves and launch beacon flare on cue.\n")
			                  TEXT("Confirm [F] to initiate Emergency Drift Rescue.");
			break;
		}

		return Letter;
	}
}
