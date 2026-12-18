// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#include "FarsideDriftSaveGame.h"
#include "Misc/Crc.h"

UFarsideDriftSaveGame::UFarsideDriftSaveGame()
{
	SaveSlotName = FarsideConstants::DefaultSaveSlot;
	SavedAtUtc = FDateTime::UtcNow();

	RelayStates.Add(FName(FarsideConstants::RelayIdAlpha), EFarsideRelayState::Offline);
	RelayStates.Add(FName(FarsideConstants::RelayIdBeta), EFarsideRelayState::Offline);
	RelayStates.Add(FName(FarsideConstants::RelayIdGamma), EFarsideRelayState::Offline);
}

uint32 UFarsideDriftSaveGame::ComputeIntegrityChecksum() const
{
	TArray<FName> SortedRelayKeys;
	RelayStates.GetKeys(SortedRelayKeys);
	SortedRelayKeys.Sort(FNameLexicalLess());

	FString RelaySignature;
	for (const FName& Key : SortedRelayKeys)
	{
		const EFarsideRelayState* StatePtr = RelayStates.Find(Key);
		const int32 StateVal = StatePtr ? static_cast<int32>(*StatePtr) : -1;
		RelaySignature += FString::Printf(TEXT("%s=%d;"), *Key.ToString(), StateVal);
	}

	TArray<FName> SortedEvidence = CollectedEvidenceIds;
	SortedEvidence.Sort(FNameLexicalLess());
	FString EvidenceSignature;
	for (const FName& EvidenceId : SortedEvidence)
	{
		EvidenceSignature += EvidenceId.ToString() + TEXT(",");
	}

	const int32 QuantizedFuel = FMath::RoundToInt(FuelRemainingPct * 100.0f);
	const int32 QuantizedSnap = FMath::RoundToInt(SnapTurnDegrees * 10.0f);

	const FString CanonicalPayload = FString::Printf(
		TEXT("v=%d|slot=%s|phase=%d|relays=%s|ev=%s|pkt=%d|tx=%d|rx=%d|end=%d|nend=%d|cyc=%d|cr=%d|fuel=%d|eva=%d|tm=%d|snap=%d|vig=%d"),
		SaveSchemaVersion,
		*SaveSlotName,
		static_cast<int32>(CurrentPhase),
		*RelaySignature,
		*EvidenceSignature,
		static_cast<int32>(SelectedEvidencePacket),
		bTransmissionSent ? 1 : 0,
		bEarthReplyReceived ? 1 : 0,
		static_cast<int32>(UnlockedEnding),
		AllDiscoveredEndings.Num(),
		CompletedCycles,
		CrashCount,
		QuantizedFuel,
		bPlayerInEVA ? 1 : 0,
		static_cast<int32>(TurnMode),
		QuantizedSnap,
		bComfortVignetteEnabled ? 1 : 0);

	return FCrc::StrCrc32(*CanonicalPayload);
}

void UFarsideDriftSaveGame::RefreshIntegrityChecksum()
{
	SavedAtUtc = FDateTime::UtcNow();
	IntegrityChecksum = ComputeIntegrityChecksum();
}

bool UFarsideDriftSaveGame::ValidateIntegrity() const
{
	if (SaveSchemaVersion <= 0 || SaveSlotName.IsEmpty())
	{
		return false;
	}
	return IntegrityChecksum != 0 && IntegrityChecksum == ComputeIntegrityChecksum();
}
