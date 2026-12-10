#pragma once

#include "CoreMinimal.h"

class AWS2GameMode;
class UWS2WeaponComponent;

/**
 * All fire-rate proof state and constants live here. WS2FireRateProof.cpp is
 * the only owner of the run: it drives the target, measures the cadence, and
 * writes the result. AWS2GameMode holds one instance and ticks it.
 */
struct FWS2WeaponRateProof
{
	static constexpr int32 TargetShots = 40;
	static constexpr float Tolerance = 0.02f;
	static constexpr float StartDelaySeconds = 8.f;
	static constexpr float WaveMarginSeconds = 10.f;
	static constexpr float ScreenshotWaitSeconds = 5.f;
	static constexpr float TimeoutSeconds = 150.f;
	static constexpr float PeakBloomDegrees = 2.f;
	static constexpr float RecoveryToleranceDegrees = 0.5f;
	static constexpr float RecoveryBloomDegrees = 0.3f;
	static constexpr float RecoveryMinSeconds = 0.3f;

	bool bRequested = false;
	bool bStarted = false;
	bool bFinished = false;
	float StartedReal = 0.f;
	float Interval = 0.f;
	float GameStep = 0.f;
	float RawSeconds = 0.f;
	float SteadySeconds = 0.f;
	int32 SteadyCount = 0;
	int32 TargetSlot = INDEX_NONE;
	float LastAt = -1.f;
	float BaseSpread = 0.f;
	float PeakSpread = 0.f;
	float RecoverySpread = 0.f;
	float RecoveryBloom = 0.f;
	float RecoverySeconds = 0.f;
	bool bScreenshotsDone = false;
	bool bRecoveryRecorded = false;
	double FirstShotReal = -1.0;
	double LastShotReal = -1.0;
	int32 FirstShotFrame = 0;
	int32 LastShotFrame = 0;
	int32 Frames = 0;
	int32 Shots = 0;
	uint64 LastShotSerial = 0;
	FString ShotStem;
	TArray<FString> Images;

	bool IsMeasuring() const { return bStarted && !bFinished; }

	void Tick(AWS2GameMode& GameMode, float RealTime);
	void Finish(AWS2GameMode& GameMode, float RealTime, UWS2WeaponComponent* Weapon);
};
