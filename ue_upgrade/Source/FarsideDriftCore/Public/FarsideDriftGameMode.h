// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FarsideDriftTypes.h"
#include "FarsideDriftGameMode.generated.h"

class AFarsideCockpitPawn;
class AFarsideEVACharacter;
class AFarsideRelayBeacon;
class AFarsideSpaceMailbox;
class AStaticMeshActor;

UCLASS(Blueprintable)
class FARSIDEDRIFTCORE_API AFarsideDriftGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFarsideDriftGameMode();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|GameMode")
	bool TransitionCockpitToEVA(AFarsideCockpitPawn* CockpitPawn);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|GameMode")
	bool TransitionEVAToCockpit(AFarsideEVACharacter* EVACharacter);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|GameMode")
	void RestartMissionFromOrbit(bool bFromCrashRetry = false);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|GameMode")
	void SyncWorldFromLoadedSave();

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|GameMode")
	AFarsideCockpitPawn* GetActiveCockpitPawn() const { return ActiveCockpitPawn.Get(); }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|GameMode")
	AFarsideEVACharacter* GetActiveEVACharacter() const { return ActiveEVACharacter.Get(); }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|GameMode")
	AFarsideSpaceMailbox* GetSpaceMailbox() const { return SpaceMailboxActor.Get(); }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|GameMode")
	TArray<AFarsideRelayBeacon*> GetRelayBeacons() const;

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|GameMode")
	FVector GetLandingZoneCenter() const { return LandingZoneCenter; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|GameMode")
	float GetLandingZoneRadiusCm() const { return LandingZoneRadiusCm; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|GameMode")
	FVector GetOrbitalSpawnLocation() const { return OrbitalSpawnLocation; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Classes")
	TSubclassOf<AFarsideEVACharacter> EVACharacterClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Classes")
	TSubclassOf<AFarsideRelayBeacon> RelayBeaconClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Classes")
	TSubclassOf<AFarsideSpaceMailbox> SpaceMailboxClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Layout")
	float LandingZoneRadiusCm = 2600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FarsideDrift|Layout")
	float OrbitalApproachAltitudeCm = 2200.0f;

protected:
	void ResolveLandingZoneAnchor();
	void EnsureMissionActorsInWorld();
	void ConfigureActiveCockpitForOrbit();
	FVector ProjectToLunarSurface(const FVector& TargetXY, float FallbackZ) const;

	UPROPERTY(Transient)
	TObjectPtr<AFarsideCockpitPawn> ActiveCockpitPawn;

	UPROPERTY(Transient)
	TObjectPtr<AFarsideEVACharacter> ActiveEVACharacter;

	UPROPERTY(Transient)
	TObjectPtr<AFarsideSpaceMailbox> SpaceMailboxActor;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AFarsideRelayBeacon>> RelayBeacons;

	UPROPERTY(Transient)
	TObjectPtr<AStaticMeshActor> FallbackLunarGroundActor;

	FVector LandingZoneCenter = FVector::ZeroVector;
	FVector OrbitalSpawnLocation = FVector(-1400.0f, 350.0f, 2200.0f);
	FRotator OrbitalSpawnRotation = FRotator(-14.0f, -12.0f, 0.0f);
};
