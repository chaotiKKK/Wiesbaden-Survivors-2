#pragma once

#include "CoreMinimal.h"

class ACameraActor;
class AWS2GameMode;

/**
 * Runtime proof for weapon muzzles, water streams and the weapon ring. Started
 * with -ws2muzzleproof=1 in a standalone session, also in the packaged Windows
 * build. It equips real weapons on the local pawn, fires them through the
 * normal weapon component, logs world positions (mesh front end, emitter, flash
 * and stream start) and captures screenshots.
 */
struct FWS2WeaponMuzzleProof
{
	bool bRequested = false;
	bool bFinished = false;
	int32 Stage = 0;
	float WaitUntil = -1.f;
	float StartedReal = 0.f;
	float FireGameTime = 0.f;
	float FireReal = 0.f;
	FVector FireEmitter = FVector::ZeroVector;
	TOptional<FVector> FireRendered;
	TOptional<FVector> FireTip;
	bool bFiredThisWeapon = false;
	bool bFusedHeldShot = false;
	int32 WeaponCursor = -1;
	int32 ChainCursor = -1;
	int32 FusedCursor = -1;
	int32 LiveSamples = 0;
	int32 LiveMaxStreams = 0;
	float LiveStartedAt = -1.f;
	float LiveNextSampleAt = -1.f;
	float LiveMaxStartDelta = 0.f;
	float LiveMaxTipDelta = 0.f;
	bool bLiveSlotSwitched = false;
	int32 ShotsRequested = 0;
	int32 ShotsVerified = 0;
	float ShotDeadline = -1.f;
	FString OutDir;
	FString ShotDir;
	FString LogFile;
	FString PendingShot;
	FString PendingShotName;
	bool bPcTickPaused = false;
	bool bPcTickWasEnabled = true;
	TWeakObjectPtr<ACameraActor> CloseUp;
	TArray<FString> LogLines;

	bool IsRequested() const { return bRequested; }

	void Tick(AWS2GameMode& GameMode, float RealTime);

private:
	void LogLine(const FString& Line);
	bool ShotSettled(float RealTime, float TimeoutSeconds);
	void RequestShot(const FString& Name);
	void SyncCloseUp(AWS2GameMode& GameMode, const FVector& Focus, const FVector& Offset);
	void RestoreView(AWS2GameMode& GameMode);
	bool AdvanceWeapon(AWS2GameMode& GameMode);
	void LogRing(AWS2GameMode& GameMode, const TCHAR* Tag);
	void LogStreams(AWS2GameMode& GameMode, const TCHAR* Tag);
	void CaptureWeapon(AWS2GameMode& GameMode);
	void LogChain(AWS2GameMode& GameMode, const TCHAR* Id);
	void LogFused(AWS2GameMode& GameMode, const TCHAR* RecipeId, const TCHAR* BaseId);
	void LogAbility(AWS2GameMode& GameMode);
	void SampleLive(AWS2GameMode& GameMode, float RealTime, const TCHAR* Tag);
};
