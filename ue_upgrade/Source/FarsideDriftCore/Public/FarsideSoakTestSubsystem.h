// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "FarsideDriftTypes.h"
#include "FarsideSoakTestSubsystem.generated.h"

UCLASS(BlueprintType)
class FARSIDEDRIFTCORE_API UFarsideSoakTestSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	// USubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// FTickableGameObject interface
	virtual void Tick(float DeltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }
	virtual TStatId GetStatId() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;

	// Control API
	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|SoakTest")
	void StartSoakTest(float DurationMinutes = 30.0f, bool bRequestExitOnComplete = false);

	UFUNCTION(BlueprintCallable, Category = "FarsideDrift|SoakTest")
	void StopSoakTest(const FString& Reason = TEXT("ManualStop"));

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|SoakTest")
	bool IsSoakTestActive() const { return bSoakActive; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|SoakTest")
	double GetElapsedSeconds() const { return ElapsedSoakSeconds; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|SoakTest")
	double GetTargetSeconds() const { return TargetSoakSeconds; }

	UFUNCTION(BlueprintPure, Category = "FarsideDrift|SoakTest")
	int32 GetCompletedSoakCycles() const { return CompletedSoakCycles; }

private:
	void StepAutomatedMissionBot(float DeltaTime);
	void MaybeCaptureNativePhaseScreenshot(EFarsideMissionPhase Phase);
	void SampleAndWriteTelemetry(bool bForceFinalSummary);
	void AppendTelemetryJsonLine(const FFarsideSoakSample& Sample);
	void WriteSummaryJsonAtomic(const FString& StatusString);
	int32 CountWorldActors() const;

	bool bIsInitialized = false;
	bool bSoakActive = false;
	bool bQuitOnComplete = false;
	bool bSoakCompletedCleanly = false;

	double TargetSoakSeconds = 1800.0; // Default 30 minutes
	double ElapsedSoakSeconds = 0.0;
	double TelemetryIntervalSeconds = 10.0;
	double TelemetryAccumulator = 0.0;
	double PhaseBotTimer = 0.0;
	double EndingHoldTimer = 0.0;

	// Rolling performance & memory telemetry
	float RollingFPS = 60.0f;
	float MinObservedFPS = 9999.0f;
	float MaxFrameTimeMs = 0.0f;
	double CumulativeFPS = 0.0;
	int32 SampleCount = 0;
	int32 CompletedSoakCycles = 0;
	int32 VerifiedSaveLoadRoundTrips = 0;
	int32 ErrorCount = 0;

	double StartupUsedPhysicalMB = 0.0;
	double InitialUsedPhysicalMB = 0.0;
	double PeakUsedPhysicalMB = 0.0;
	double LastUsedPhysicalMB = 0.0;
	bool bSteadyStateBaselineCaptured = false;
	int32 PeakActorCount = 0;

	TArray<EFarsideEndingType> VerifiedEndings;
	TSet<uint8> CapturedPhaseScreenshots;
	FString SoakOutputDir;
	FString ScreenshotOutputDir;
	FString TelemetryJsonlPath;
	FString SummaryJsonPath;
	FString StartUtcIso;
};
