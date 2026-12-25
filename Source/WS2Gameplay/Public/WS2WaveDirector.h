#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WS2Data.h"
#include "WS2ArenaEvents.h"
#include "WS2Math.h"
#include "WS2WaveRoles.h"
#include "WS2WaveDirector.generated.h"

class AWS2GameMode;
class AWS2Arena;
class AWS2Crowd;
class AWS2PlayerPawn;
class UWS2SoloCheckpoint;

/**
 * Wave pacing: 20 s opening, +5 s per wave, 60 s cap, and a 90 s final wave
 * only in the full 20-wave campaign; weighted enemy mix gated by minW, rising
 * spawn rate.  Each arena ends on its own boss wave(s); arenas with two
 * assigned bosses get one extra wave so both three-phase tables are played.
 * An arena without an assigned boss falls back to the first database boss as
 * its closing boss; bosses use the same party health ramp as regular enemies.
 */
UCLASS(ClassGroup = (WS2), meta = (BlueprintSpawnableComponent))
class WS2GAMEPLAY_API UWS2WaveDirector : public UActorComponent
{
	GENERATED_BODY()

public:
	UWS2WaveDirector();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void StartSlice(bool bInAllTypes = false, float InBossHpScale = 1.f, float InProofBossHp = 0.f,
		bool bInShortRun = true, bool bInSpawnBoss = true, const UWS2SoloCheckpoint* Resume = nullptr,
		bool bInEndless = false);
	uint64 GetRosterRandomState() const { return Rng.State; }
	uint64 GetPlacementRandomState() const { return PlacementRng.State; }
	void StartWave(int32 InWave);
	/** Fills event, pattern and boss flag for InWave without starting it. */
	void PreviewWave(int32 InWave, WS2ArenaEvents::EWaveEvent& OutEvent, WS2ArenaEvents::EWavePattern& OutPattern, bool& bOutBossWave) const;
	void StopRun(bool bCompleted);
	/** Higher threat tiers scale enemy health, damage and speed. */
	void SetThreatModifiers(float InHealthMul, float InDamageMul, float InSpeedMul)
	{
		ThreatHealthMul = FMath::Max(0.1f, InHealthMul);
		ThreatDamageMul = FMath::Max(0.1f, InDamageMul);
		ThreatSpeedMul = FMath::Max(0.1f, InSpeedMul);
	}
	float GetThreatHealthMul() const { return ThreatHealthMul; }
	float GetThreatDamageMul() const { return ThreatDamageMul; }
	float GetThreatSpeedMul() const { return ThreatSpeedMul; }
	void SpawnPerfHorde(int32 Count);

	static constexpr int32 SliceWaves = 5;
	static constexpr int32 FullWaves = 20;
	/** Endless runs keep going until defeat; the ceiling only bounds HUD/ints. */
	static constexpr int32 EndlessWaves = 999;

	int32 GetWave() const { return Wave; }
	WS2ArenaEvents::EWaveEvent GetActiveWaveEvent() const { return ActiveWaveEvent; }
	WS2ArenaEvents::EWavePattern GetActiveWavePattern() const { return ActiveWavePattern; }
	WS2WaveRoles::ERole GetActiveWaveRole() const { return ActiveWaveRole; }
	int32 GetMaxWave() const { return MaxWaves; }
	bool IsSliceComplete() const { return bSliceComplete; }
	float GetWaveTimeLeft() const { return FMath::Max(0.f, WaveTimer); }
	float GetWaveDuration() const { return WaveDuration; }
	bool IsWaveActive() const { return bActive; }
	bool IsCatchUpPulseActive() const { return CatchUpPulseIndex != INDEX_NONE; }
	bool IsBossWave() const { return bBossWave; }
	int32 GetQueuedCount() const { return Queue.Num(); }
	int32 GetArenaBossCount() const { return BossDefIndices.Num(); }

	/**
	 * True while the wave clock closes this wave; false once a boss wave's
	 * boss has spawned. The replicated clock folds this answer together with
	 * a living boss into FWS2WaveClock::bTimedWave, so the HUD can never
	 * invent a countdown.
	 */
	bool IsTimedWave() const;

private:
	struct FBossEntry
	{
		FVector2D Position = FVector2D::ZeroVector;
		double Distance = 0.0;
		double Approach = 0.0;
		double FarthestDistance = 0.0;
		int32 StandingPlayers = 0;
		int32 GridStep = 0;
		bool bVisible = false;
	};

	struct FSpawnEntry
	{
		FVector2D Position = FVector2D::ZeroVector;
		int32 DefIndex = INDEX_NONE;
		int32 Side = INDEX_NONE;
		uint32 Serial = 0;
		float Radius = 0.f;
		double ApproachLimit = 0.0;
		double PlannedDistance = 0.0;
		double PlannedShortfall = 0.0;
		double PlannedRemaining = 0.0;
		bool bPlannedOpen = false;
	};

	/** Alive cap for the current wave: the plan plus headroom, at least 320. */
	int32 WaveAliveCap() const;
	void BuildSpawnQueue();
	int32 PickEnemyDefIndex(bool bClassPick);
	void SpawnRoster();
	void SpawnArenaBoss(int32 BossOrdinal);
	bool TryChooseInnenstadtBossEntry(const AWS2Arena& Arena, const AWS2Crowd& Crowd, float Radius,
		FBossEntry& OutEntry) const;
	bool CanPlaceSpawn(const AWS2Arena& Arena, const AWS2Crowd& Crowd, const FSpawnEntry& Entry,
		float ExtraClearance, float& OutNearest, int32& OutStanding) const;
	/**
	 * Real local-camera measurement for one arena position. Returns false when
	 * no local camera exists (dedicated server, LAN client without a view).
	 * ProjectWorldLocationToScreen uses the actual view, not the framing estimate.
	 */
	bool MeasureSpawnCamera(const FVector2D& ArenaPosition, bool& bOutBehind,
		bool& bOutOnScreen, FVector2D& OutScreen, double MarginPixels = 0.0) const;
	bool TryPlanSpawnBeat(AWS2Arena& Arena, const AWS2Crowd& Crowd, int32 Count, float SecondsAfterWarning);
	void TickSpawnBeat(AWS2Arena& Arena, AWS2Crowd& Crowd, float Elapsed);
	void TraceDroppedSpawn(const FSpawnEntry& Entry, const TCHAR* Reason);
	void RecordSpawnedEnemy(int32 Side, float NearestDistance, int32 CameraState);
	void ClearSpawnBeat(const TCHAR* DropReason = nullptr);
	bool StartCadenceFixture(AWS2Arena& Arena, AWS2Crowd& Crowd);
	void TraceCadenceEnd(int32 Alive, const TCHAR* Reason);
	/** One line per queue entry that never spawned, so a leftover is traceable. */
	void TraceWaveLeftovers(const TCHAR* Reason);
	void ResetWaveCounters();
	void SpawnWhenReady(AWS2Arena& Arena, AWS2Crowd& Crowd, AWS2PlayerPawn& PrimaryPlayer);

	AWS2GameMode* GameMode = nullptr;
	FWS2Rng Rng;
	FWS2Rng PlacementRng;

	int32 Wave = 1;
	int32 MaxWaves = SliceWaves;
	float WaveTimer = 0.f;
	float WaveDuration = 20.f;
	float SpawnTimer = 0.f;
	double PendingSpawnAt = 0.0;
	double PendingSpawnStartedAt = 0.0;
	uint32 NextSpawnWarningSerial = 0;
	int32 SpawnBeatIndex = 0;
	int32 SpawnBeatAttempt = 0;
	// Index of the pulse that switched to catch-up beats; stays set until the
	// next pulse starts so the closing block keeps its faster beat.
	int32 CatchUpPulseIndex = INDEX_NONE;
	int32 WaveQueueSize = 0;
	// Measured per wave: the ledger must add up to WaveQueueSize, so a leftover
	// can never hide inside a "spawned" number again.
	int32 WaveReleased = 0;
	int32 WaveDroppedUnsafe = 0;
	int32 WaveDroppedCapacity = 0;
	int32 WaveDroppedFailed = 0;
	int32 WaveDroppedPending = 0;
	double NextStallTraceAt = 0.0;
	// Actual released spawns of the current wave, counted for the per-wave
	// distribution line: near/mid/far by nearest standing player and side 0-3.
	int32 WaveSpawnedCount = 0;
	int32 WaveSpawnBands[3] = { 0, 0, 0 };
	int32 WaveSpawnSides[4] = { 0, 0, 0, 0 };
	int32 WaveSpawnOtherSide = 0;
	int32 WaveSpawnCameraOff = 0;
	int32 WaveSpawnCameraOnScreen = 0;
	int32 WaveSpawnCameraBehind = 0;
	int32 WaveSpawnCameraUnavailable = 0;
	int32 WaveCameraBlockedSides[4] = { 0, 0, 0, 0 };
	int32 WaveCameraDeferred = 0;
	int32 WaveUnsafeDrops = 0;
	int32 KillsAtWaveStart = 0;
	bool bUseCadence = false;
	bool bTraceCadence = false;
	bool bTraceWaveApproach = false;
	bool bCadenceFixtureStarted = false;
	bool bActive = false;
	bool bSliceComplete = false;
	bool bBossWave = false;
	bool bBossSpawned = false;
	bool bBossAlive = false;
	bool bAllTypes = false;
	bool bShortRun = true;
	bool bEndless = false;
	/** -ws2noboss=1 keeps the arena wave clock but leaves the bosses out. */
	bool bSpawnBoss = true;
	float BossHpScale = 1.f;
	float ProofBossHp = 0.f;
	float ThreatHealthMul = 1.f;
	float ThreatDamageMul = 1.f;
	float ThreatSpeedMul = 1.f;
	WS2ArenaEvents::EWaveEvent ActiveWaveEvent = WS2ArenaEvents::EWaveEvent::None;
	WS2ArenaEvents::EWavePattern ActiveWavePattern = WS2ArenaEvents::EWavePattern::Mixed;
	WS2WaveRoles::ERole ActiveWaveRole = WS2WaveRoles::ERole::None;
	WS2WaveRoles::FBudgetResult ActiveRoleBudget;
	uint32 ActivePatternMask = 0;
	TArray<int32> BossDefIndices;
	TArray<int32> Queue;
	TArray<FSpawnEntry, TInlineAllocator<5>> PendingSpawns;
};
