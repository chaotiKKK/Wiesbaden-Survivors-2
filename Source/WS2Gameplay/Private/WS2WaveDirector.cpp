#include "WS2WaveDirector.h"
#include "WS2ProofCompat.h"

#include "Engine/World.h"
#include "Misc/Crc.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2SaveGame.h"
#include "WS2WaveCadence.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Wave, Log, All);

namespace
{
	// Floor of the alive cap. A wave whose plan is larger gets a larger cap, see
	// UWS2WaveDirector::WaveAliveCap.
	constexpr int32 DefaultAliveCap = 224;
	// The plan may just fit the cap; the headroom absorbs summoner adds.
	constexpr int32 AliveCapHeadroom = 20;
	// 2026-12-16: deckt auch die Boss-off-Welle 20 nach dem Horden-Pass
	// (Queue 992 + 20 Headroom).
	constexpr int32 MaxAliveCap = 1024;

	// -ws2wavecap=N and -ws2wavequeue=N exist only to measure variants on one
	// binary. 0 means "derive the cap from the wave plan".
	int32 RequestedAliveCap()
	{
		static const int32 Requested = []()
		{
			int32 Value = 0;
			FParse::Value(FCommandLine::Get(), TEXT("ws2wavecap="), Value);
			return FMath::Max(0, Value);
		}();
		return Requested;
	}

	// 0 keeps the authored roster. A positive value bounds the queue to what the
	// alive cap can ever show, so no wave ends with entries it could not spawn.
	int32 QueueCap()
	{
		static const int32 Requested = []()
		{
			int32 Value = 0;
			FParse::Value(FCommandLine::Get(), TEXT("ws2wavequeue="), Value);
			return FMath::Max(0, Value);
		}();
		return Requested;
	}

	// Opening waves 2-3 announce only Heavy/Ranged as soon as one type of the
	// class is unlocked; wave 4 stays mixed. From wave 7 every class needs at
	// least PatternMinAvailableTypes unlocked types. shardling never enters the
	// normal pool.
	uint32 PatternAvailabilityMaskForWave(int32 InWave)
	{
		const WS2::FDatabase& Db = WS2::FDatabase::Get();
		const bool bOpening = WS2ArenaEvents::IsOpeningPatternWave(InWave);
		uint32 Mask = 0;
		const WS2ArenaEvents::EWavePattern Patterns[] = {
			WS2ArenaEvents::EWavePattern::Swarm, WS2ArenaEvents::EWavePattern::Ranged,
			WS2ArenaEvents::EWavePattern::Heavy, WS2ArenaEvents::EWavePattern::Elite
		};
		for (const WS2ArenaEvents::EWavePattern Pattern : Patterns)
		{
			if (bOpening && Pattern != WS2ArenaEvents::EWavePattern::Heavy
				&& Pattern != WS2ArenaEvents::EWavePattern::Ranged)
			{
				continue;
			}
			int32 Types = 0;
			for (const WS2::FEnemyDef& Enemy : Db.Enemies)
			{
				if (Enemy.MinWave > InWave || Enemy.Id.Contains(TEXT("shardling")))
				{
					continue;
				}
				if (WS2ArenaEvents::IsPatternClassEnemy(Pattern, Enemy.Id))
				{
					++Types;
				}
			}
			const int32 Required = bOpening
				? WS2ArenaEvents::PatternOpeningMinAvailableTypes
				: WS2ArenaEvents::PatternMinAvailableTypes;
			if (Types >= Required)
			{
				Mask |= WS2ArenaEvents::PatternClassBit(Pattern);
			}
		}
		return Mask;
	}
	constexpr uint64 RosterSeed = 1984ull;
	constexpr uint64 PlacementSeed = 0xBAE5461ull;
	constexpr float FirstArrival = 0.35f;
	// The only gate between two beats. At 80 ms it still feeds an 8-pick/s
	// co-op wave, so the longer clock's added arrivals actually reach the arena.
	constexpr float MinArrivalSeparation = 0.08f;
	constexpr float UnsafePlacementRetry = 0.18f;
	// One source with the floor renderer and the HUD countdown.
	constexpr float SpawnWarningLead = WS2SpawnTelegraphVisual::WaveBeatLeadSeconds;
	constexpr float CatchUpWarningLead = WS2SpawnTelegraphVisual::CatchUpLeadSeconds;

}

// The cap must cover the wave plan, otherwise the wave ends with entries it
// could never spawn. Measured W20: 444 planned, 125 left and 22 s of stall at
// cap 320; at cap 464 the same wave spawned 429 and kept its rhythm.
int32 UWS2WaveDirector::WaveAliveCap() const
{
	if (const int32 Override = RequestedAliveCap(); Override > 0)
	{
		return FMath::Clamp(Override, 64, 1024);
	}
	return FMath::Clamp(FMath::Max(DefaultAliveCap, WaveQueueSize + AliveCapHeadroom),
		DefaultAliveCap, MaxAliveCap);
}

UWS2WaveDirector::UWS2WaveDirector()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UWS2WaveDirector::StopRun(bool bCompleted)
{
	ClearSpawnBeat(TEXT("run_stop"));
	CatchUpPulseIndex = INDEX_NONE;
	if (!Queue.IsEmpty())
	{
		TraceWaveLeftovers(TEXT("run_stop"));
	}
	bActive = false;
	bSliceComplete = bCompleted;
	WaveTimer = 0.f;
	Queue.Reset();
}

void UWS2WaveDirector::ResetWaveCounters()
{
	WaveReleased = 0;
	WaveDroppedUnsafe = 0;
	WaveDroppedCapacity = 0;
	WaveDroppedFailed = 0;
	WaveDroppedPending = 0;
	NextStallTraceAt = 0.0;
}

void UWS2WaveDirector::StartSlice(bool bInAllTypes, float InBossHpScale, float InProofBossHp, bool bInShortRun,
	bool bInSpawnBoss, const UWS2SoloCheckpoint* Resume, bool bInEndless)
{
	GameMode = Cast<AWS2GameMode>(GetOwner());
	bAllTypes = bInAllTypes;
	bShortRun = bInShortRun;
	bSpawnBoss = bInSpawnBoss;
	bEndless = bInEndless;
	BossHpScale = FMath::Clamp(InBossHpScale, 0.0005f, 1.f);
	ProofBossHp = FMath::Max(0.f, InProofBossHp);
	// A fixed run seed (Daily, or Endless with an explicit seed) changes both
	// streams deterministically; Standard keeps the legacy constants unchanged.
	const uint64 SeedSalt = GameMode ? static_cast<uint64>(static_cast<uint32>(GameMode->GetRunSeed())) : 0ull;
	Rng = FWS2Rng(RosterSeed ^ SeedSalt);
	PlacementRng = FWS2Rng(PlacementSeed ^ (SeedSalt * 0x9E3779B97F4A7C15ull));
	int32 TraceRequest = 0;
	bTraceCadence = FParse::Value(FCommandLine::Get(), TEXT("ws2wavecadencetrace="), TraceRequest) && TraceRequest > 0;
	// -ws2waveapproachtrace uses the single local player's authoritative position.
	bTraceWaveApproach = GameMode && GameMode->GetNetMode() == NM_Standalone &&
		FParse::Param(FCommandLine::Get(), TEXT("ws2waveapproachtrace"));
	bCadenceFixtureStarted = false;

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const FString ArenaId = GameMode && GameMode->GetArena() ? GameMode->GetArena()->GetDef().Id : FString(TEXT("kurpark"));
	BossDefIndices.Reset();
	// Arena-own bosses first, then the global three-phase roster in database
	// order. A full run schedules exactly four slots (5/10/15/20). Kurpark has
	// no own boss, so the fallback rotation supplies all four. Interior arenas
	// with two own bosses repeat their own pair twice; one-own-boss arenas
	// rotate own, own, next-global, strongest-global.
	{
		TArray<int32> Own;
		for (int32 Index = 0; Index < Db.Bosses.Num(); ++Index)
			if (Db.Bosses[Index].Arena == ArenaId) Own.Add(Index);
		const int32 SlotCount = bShortRun ? 1 : 4;
		// Slot strength order, not database order: weakest own boss first,
		// strongest own boss in the finale. Normalization bounds the rest.
		Own.Sort([&Db](int32 A, int32 B) { return Db.Bosses[A].Hp < Db.Bosses[B].Hp; });
		TArray<int32> GlobalByHp;
		for (int32 Index = 0; Index < Db.Bosses.Num(); ++Index) GlobalByHp.Add(Index);
		GlobalByHp.Sort([&Db](int32 A, int32 B) { return Db.Bosses[A].Hp < Db.Bosses[B].Hp; });
		for (int32 Slot = 0; Slot < SlotCount; ++Slot)
		{
			int32 Pick = INDEX_NONE;
			if (Own.Num() >= 2)
			{
				// Weak own, strong own, weak own, strong own -- finale strongest.
				Pick = (Slot == 1 || Slot == 3) ? Own.Last() : Own[0];
			}
			else if (Own.Num() == 1)
			{
				if (Slot == 0) Pick = Own[0];
				else if (Slot == 1)
				{
					for (int32 I : GlobalByHp) if (I != Own[0]) { Pick = I; break; }
				}
				else if (Slot == 2)
				{
					for (int32 I = GlobalByHp.Num() - 1; I >= 0; --I) if (GlobalByHp[I] != Own[0]) { Pick = GlobalByHp[I]; break; }
				}
				else Pick = Own[0];
			}
			else
			{
				// Kurpark fallback: weakest, mid, strong, strongest.
				const int32 N = GlobalByHp.Num();
				if (N > 0) Pick = GlobalByHp[FMath::Clamp(Slot == 0 ? 0 : (Slot == 1 ? N / 3 : (Slot == 2 ? (2 * N) / 3 : N - 1)), 0, N - 1)];
			}
			if (Pick != INDEX_NONE) BossDefIndices.Add(Pick);
		}
		if (BossDefIndices.IsEmpty() && Db.Bosses.Num() > 0) BossDefIndices.Add(0);
	}
	MaxWaves = bEndless ? EndlessWaves : (bShortRun ? SliceWaves : FullWaves);
	bSliceComplete = false;
	bBossWave = false;
	bBossSpawned = false;

	UE_LOG(LogWS2Wave, Display, TEXT("Arena %s: %d boss(es), %d waves%s%s%s"),
		*ArenaId, BossDefIndices.Num(), MaxWaves,
		bShortRun ? WS2_PROOF_TEXT(TEXT(", short proof"), TEXT("")) : TEXT(", full run"),
		bAllTypes ? WS2_PROOF_TEXT(TEXT(", roster proof"), TEXT("")) : TEXT(""),
		bSpawnBoss ? TEXT("") : TEXT(", bosses off"));

	if (Resume)
	{
		Rng.State = Resume->RosterRng;
		PlacementRng.State = Resume->PlacementRng;
		Wave = Resume->NextWave - 1;
		StopRun(false);
		return;
	}
	StartWave(1);

	if (bAllTypes && GameMode)
	{
		SpawnRoster();
	}
}

void UWS2WaveDirector::SpawnRoster()
{
	AWS2Crowd* Crowd = GameMode ? GameMode->GetCrowd() : nullptr;
	AWS2Arena* Arena = GameMode ? GameMode->GetArena() : nullptr;
	if (!Crowd || !Arena)
	{
		return;
	}
	// A ring slightly inside weapon range: every one of the 28 types actually
	// enters the fight instead of idling at the far wall during a short proof run.
	if (GameMode) GameMode->SetFrameTag(TEXT("roster"));
	const FVector2D PlayerPos = GameMode->GetPlayerPawn() ? GameMode->GetPlayerPawn()->GetArenaPos() : Arena->GetCenter();
	const int32 Spawned = Crowd->SpawnRoster(PlayerPos, 360.f);
	UE_LOG(LogWS2Wave, Display, WS2_PROOF_TEXT(TEXT("ROSTER proof spawned %d enemy types (arena=%s)"), TEXT("%d%s")),
		Spawned, *Arena->GetDef().Id);
}

void UWS2WaveDirector::PreviewWave(int32 InWave, WS2ArenaEvents::EWaveEvent& OutEvent, WS2ArenaEvents::EWavePattern& OutPattern, bool& bOutBossWave) const
{
	OutEvent = WS2ArenaEvents::EWaveEvent::None;
	OutPattern = WS2ArenaEvents::EWavePattern::Mixed;
	bOutBossWave = false;
	if (InWave < 1 || InWave > MaxWaves)
	{
		return;
	}
	const int32 BossOrdinal = bEndless
		? (BossDefIndices.IsEmpty() || InWave % 5 != 0 ? INDEX_NONE : ((InWave / 5 - 1) % BossDefIndices.Num()))
		: WS2::WaveCadence::BossWaveOrdinal(InWave, MaxWaves, BossDefIndices.Num());
	bOutBossWave = bSpawnBoss && BossOrdinal != INDEX_NONE;
	static const int32 ArenaEventsOverride = []()
	{
		int32 Value = -1;
		if (FParse::Param(FCommandLine::Get(), TEXT("ws2noevents"))) return 0;
		FParse::Value(FCommandLine::Get(), TEXT("ws2arenaevents="), Value);
		return Value;
	}();
	static const bool bStageOneProof = []()
	{
		FString ProofMode;
		return WS2_PROOF_VALUE("ws2proof=", ProofMode)
			&& ProofMode.Equals(TEXT("stageone"), ESearchCase::IgnoreCase);
	}();
	const bool bEventsAllowed = !bAllTypes && !bOutBossWave && ArenaEventsOverride != 0
		&& ((!bShortRun || bEndless) || ArenaEventsOverride == 1 || bStageOneProof);
	if (!bEventsAllowed)
	{
		return;
	}
	const int32 EventSeed = GameMode ? GameMode->GetRunSeed() : 0;
	const FString PreviewArenaId = GameMode && GameMode->GetArena() ? GameMode->GetArena()->GetDef().Id : FString(TEXT("kurpark"));
	OutEvent = WS2ArenaEvents::EventForWave(InWave, EventSeed, PreviewArenaId);
	if (WS2ArenaEvents::IsPatternWave(InWave))
	{
		OutPattern = WS2ArenaEvents::PatternForWave(InWave, EventSeed, PreviewArenaId,
			PatternAvailabilityMaskForWave(InWave));
	}
}

void UWS2WaveDirector::StartWave(int32 InWave)
{
	GameMode = Cast<AWS2GameMode>(GetOwner());
	ClearSpawnBeat(TEXT("wave_restart"));
	CatchUpPulseIndex = INDEX_NONE;
	SpawnBeatIndex = 0;
	SpawnBeatAttempt = 0;
	Wave = FMath::Max(1, InWave);
	WaveSpawnedCount = 0;
	WaveSpawnBands[0] = WaveSpawnBands[1] = WaveSpawnBands[2] = 0;
	WaveSpawnSides[0] = WaveSpawnSides[1] = WaveSpawnSides[2] = WaveSpawnSides[3] = 0;
	WaveSpawnOtherSide = 0;
	WaveSpawnCameraOff = 0;
	WaveSpawnCameraOnScreen = 0;
	WaveSpawnCameraBehind = 0;
	WaveSpawnCameraUnavailable = 0;
	WaveCameraBlockedSides[0] = WaveCameraBlockedSides[1] = WaveCameraBlockedSides[2] = WaveCameraBlockedSides[3] = 0;
	WaveCameraDeferred = 0;
	WaveUnsafeDrops = 0;
	KillsAtWaveStart = GameMode ? GameMode->GetState().Kills : 0;
	if (Wave > MaxWaves)
	{
		bActive = false;
		bSliceComplete = true;
		Queue.Reset();
		bBossWave = false;
		UE_LOG(LogWS2Wave, Display, TEXT("Slice complete: no wave beyond %d"), MaxWaves);
		return;
	}
	if (bEndless && GameMode && Wave == 1)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("RUN MODE endless seed=%d ceiling=%d"),
			GameMode->GetRunSeed(), MaxWaves));
	}

	const int32 BossOrdinal = bEndless
		? (BossDefIndices.IsEmpty() || Wave % 5 != 0 ? INDEX_NONE : ((Wave / 5 - 1) % BossDefIndices.Num()))
		: WS2::WaveCadence::BossWaveOrdinal(Wave, MaxWaves, BossDefIndices.Num());
	bBossWave = bSpawnBoss && BossOrdinal != INDEX_NONE;
	bBossSpawned = false;
	bBossAlive = false;

	// Debug pacing: -ws2fast=N shortens every wave by a factor of N so a full
	// arena proof fits into one short session.  Boss waves ignore the clock and
	// end when the boss dies.
	static float PaceScale = -1.f;
	if (PaceScale < 0.f)
	{
		PaceScale = 1.f;
		float FastValue = 0.f;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2fast="), FastValue) && FastValue > 0.f)
		{
			PaceScale = FMath::Clamp(1.f / FastValue, 0.1f, 1.f);
		}
	}
	// Nominal Brotato clock for this wave (see WaveDurationSeconds, scaled by
	// -ws2fast); IsTimedWave() owns whether the clock below closes the wave. The
	// replicated clock folds that answer with a living boss into
	// FWS2WaveClock::bTimedWave for the HUD. Proof slices keep their shorter
	// windows.
	WaveDuration = WS2::WaveCadence::WaveDurationSeconds(Wave, MaxWaves) * PaceScale;
	WaveTimer = WaveDuration;
	SpawnTimer = FirstArrival;
	static const FString CadenceRequest = []
	{
		FString Requested;
		FParse::Value(FCommandLine::Get(), TEXT("ws2wavecadence="), Requested);
		return Requested;
	}();
	const bool bForceStandard = CadenceRequest.Equals(TEXT("standard"), ESearchCase::IgnoreCase);
	bUseCadence = GameMode && (bForceStandard || !GameMode->UsesAutomatedPacing()) &&
		!CadenceRequest.Equals(TEXT("legacy"), ESearchCase::IgnoreCase) && PaceScale >= 1.f;
	if (bUseCadence)
	{
		SpawnTimer = 0.f;
	}
	bActive = true;
	// Encounter variety: deterministic arena events and wave patterns. Proof
	// slices keep the legacy roster unless -ws2arenaevents=1 forces them.
	static const int32 ArenaEventsOverride = []()
	{
		int32 Value = -1;
		if (FParse::Param(FCommandLine::Get(), TEXT("ws2noevents"))) return 0;
		FParse::Value(FCommandLine::Get(), TEXT("ws2arenaevents="), Value);
		return Value;
	}();
	static const bool bStageOneProof = []()
	{
		FString ProofMode;
		return WS2_PROOF_VALUE("ws2proof=", ProofMode)
			&& ProofMode.Equals(TEXT("stageone"), ESearchCase::IgnoreCase);
	}();
	const bool bEventsAllowed = !bAllTypes && !bBossWave && ArenaEventsOverride != 0
		&& ((!bShortRun || bEndless) || ArenaEventsOverride == 1 || bStageOneProof);
	const int32 EventSeed = GameMode ? GameMode->GetRunSeed() : 0;
	const FString StartWaveArenaId = GameMode && GameMode->GetArena() ? GameMode->GetArena()->GetDef().Id : FString(TEXT("kurpark"));
	ActiveWaveEvent = bEventsAllowed
		? WS2ArenaEvents::EventForWave(Wave, EventSeed, StartWaveArenaId) : WS2ArenaEvents::EWaveEvent::None;
	const bool bPatternsAllowed = bEventsAllowed && WS2ArenaEvents::IsPatternWave(Wave);
	ActivePatternMask = bPatternsAllowed ? PatternAvailabilityMaskForWave(Wave) : 0u;
	ActiveWavePattern = bPatternsAllowed
		? WS2ArenaEvents::PatternForWave(Wave, EventSeed, StartWaveArenaId, ActivePatternMask)
		: WS2ArenaEvents::EWavePattern::Mixed;
	// Tactical wave roles run from wave 4 on every real wave, including boss
	// waves. Proof slices keep the legacy roster unless -ws2arenaevents=1 or
	// the stage-one feel proof forces encounter variety.
	const bool bRolesAllowed = !bAllTypes && ArenaEventsOverride != 0
		&& ((!bShortRun || bEndless) || ArenaEventsOverride == 1 || bStageOneProof);
	ActiveWaveRole = bRolesAllowed ? WS2WaveRoles::RoleForWave(Wave) : WS2WaveRoles::ERole::None;
	ActiveRoleBudget = {};
	Queue.Reset();
	ResetWaveCounters();
	BuildSpawnQueue();
	if (bEventsAllowed)
	{
		const FString EventMarker = FString::Printf(TEXT("ARENA EVENT wave=%d event=%s pattern=%s elitePack=%d"),
			Wave, WS2ArenaEvents::EventKey(ActiveWaveEvent), WS2ArenaEvents::PatternName(ActiveWavePattern),
			WS2ArenaEvents::EventModifiers(ActiveWaveEvent).bElitePack ? 1 : 0);
		WS2PackageTrace::Write(EventMarker);
	}
	if (ActiveWaveRole != WS2WaveRoles::ERole::None)
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("ROLE wave=%d role=%s budget=%d base=%d spent=%d rest=%d entries=%d roleEntries=%d roleThreat=%d roleSharePermille=%d"),
			Wave, WS2WaveRoles::RoleKey(ActiveWaveRole), ActiveRoleBudget.Budget,
			ActiveRoleBudget.Budget, ActiveRoleBudget.Spent, ActiveRoleBudget.Rest,
			Queue.Num(), ActiveRoleBudget.RoleEntries, ActiveRoleBudget.RoleThreat,
			ActiveRoleBudget.RoleSharePermille));
	}
	if (bPatternsAllowed)
	{
		// Additive evidence for the real queue: how many arrivals belong to the
		// announced pattern class (0 for Mixed) and which classes were available.
		const WS2::FDatabase& PatternDb = WS2::FDatabase::Get();
		int32 PatternClassEntries = 0;
		for (const int32 DefIndex : Queue)
		{
			if (PatternDb.Enemies.IsValidIndex(DefIndex)
				&& WS2ArenaEvents::IsPatternClassEnemy(ActiveWavePattern, PatternDb.EnemyByIndex(DefIndex).Id))
			{
				++PatternClassEntries;
			}
		}
		WS2PackageTrace::Write(FString::Printf(
			TEXT("ARENA PATTERN wave=%d pattern=%s sharePermille=%d classEntries=%d total=%d mask=%u"),
			Wave, WS2ArenaEvents::PatternName(ActiveWavePattern),
			WS2ArenaEvents::PatternSharePermilleForWave(ActiveWavePattern, Wave),
			PatternClassEntries, Queue.Num(), ActivePatternMask));
	}
	WaveQueueSize = Queue.Num();

	if (bTraceCadence)
	{
		FString OrderedRoster;
		for (const int32 Index : Queue)
		{
			OrderedRoster += WS2::FDatabase::Get().EnemyByIndex(Index).Id + TEXT("|");
		}
		WS2PackageTrace::Write(FString::Printf(
			TEXT("WAVE CADENCE START mode=%s wave=%d duration=%.3f queued=%d rosterHash=%08x cap=%d queuecap=%d"),
			bUseCadence ? TEXT("standard") : TEXT("legacy"), Wave, WaveDuration, WaveQueueSize, FCrc::StrCrc32(*OrderedRoster),
			WaveAliveCap(), QueueCap()));
	}

	if (FParse::Param(FCommandLine::Get(), TEXT("ws2combattrace")))
	{
		const WS2::FDatabase& Db = WS2::FDatabase::Get();
		const int32 TraceParty = GameMode ? FMath::Clamp(GameMode->GetPlayerPawns().Num(), 1, 4) : 1;
		const float TraceHpScale = WS2::WaveCadence::EnemyHealthScale(Wave, TraceParty);
		TMap<int32, int32> TypeCounts;
		int32 Ranged = 0;
		int32 Support = 0;
		int32 Melee = 0;
		float MinHp = TNumericLimits<float>::Max();
		float MaxHp = 0.f;
		for (const int32 DefIndex : Queue)
		{
			if (!Db.Enemies.IsValidIndex(DefIndex))
			{
				continue;
			}
			TypeCounts.FindOrAdd(DefIndex)++;
			const WS2::FEnemyDef& Def = Db.EnemyByIndex(DefIndex);
			const float EffectiveHp = Def.Hp * WS2::WaveCadence::EnemyHealthScaleFor(Def.Hp, Wave, TraceParty);
			MinHp = FMath::Min(MinHp, EffectiveHp);
			MaxHp = FMath::Max(MaxHp, EffectiveHp);
			const bool bRanged = WS2ArenaEvents::IsRangedEnemy(Def.Id);
			const bool bSupport = WS2ArenaEvents::IsSupportEnemy(Def.Id);
			if (bRanged) ++Ranged; else if (bSupport) ++Support; else ++Melee;
		}
		TArray<FString> TypeTexts;
		for (const TPair<int32, int32>& Pair : TypeCounts)
		{
			const WS2::FEnemyDef& Def = Db.EnemyByIndex(Pair.Key);
			TypeTexts.Add(FString::Printf(TEXT("%s:%d@%.1f"), *Def.Id, Pair.Value,
				Def.Hp * WS2::WaveCadence::EnemyHealthScaleFor(Def.Hp, Wave, TraceParty)));
		}
		TypeTexts.Sort();
		WS2PackageTrace::Write(FString::Printf(
			TEXT("COMBAT ROSTER wave=%d total=%d melee=%d ranged=%d support=%d hpScale=%.3f hpMin=%.1f hpMax=%.1f types=%s"),
			Wave, Queue.Num(), Melee, Ranged, Support, TraceHpScale,
			Queue.IsEmpty() ? 0.f : MinHp, MaxHp, *FString::Join(TypeTexts, TEXT(","))));
	}

	if (GameMode)
	{
		GameMode->OnWaveStarted(Wave, WaveDuration);
	}

	UE_LOG(LogWS2Wave, Display, TEXT("Wave %d start: %.1fs, %d enemies queued, bossWave=%d"),
		Wave, WaveDuration, Queue.Num(), bBossWave ? 1 : 0);

	if (GameMode)
	{
		GameMode->SetFrameTag(FString::Printf(TEXT("wave-%d"), Wave));
	}

	if (bBossWave)
	{
		SpawnArenaBoss(BossOrdinal);
	}
}

void UWS2WaveDirector::SpawnArenaBoss(int32 BossOrdinal)
{
	AWS2Crowd* Crowd = GameMode ? GameMode->GetCrowd() : nullptr;
	AWS2Arena* Arena = GameMode ? GameMode->GetArena() : nullptr;
	AWS2PlayerPawn* Player = GameMode ? GameMode->GetPlayerPawn() : nullptr;
	if (!Crowd || !Arena || !BossDefIndices.IsValidIndex(BossOrdinal))
	{
		return;
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FBossDef& Boss = Db.Bosses[BossDefIndices[BossOrdinal]];

	const FVector2D Center = Arena->GetCenter();
	const FVector2D PlayerPos = Player ? Player->GetArenaPos() : Center;
	FBossEntry Entry;
	const bool bOpenEntry = Arena->GetDef().Id == TEXT("innenstadt") && Boss.Id == TEXT("kurhaus")
		&& TryChooseInnenstadtBossEntry(*Arena, *Crowd, Boss.Radius, Entry);
	FVector2D Pos = bOpenEntry ? Entry.Position : Center;
	if (!bOpenEntry)
	{
		if (FVector2D::Distance(Center, PlayerPos) < 420.f)
		{
			Pos = Center + FVector2D(0.f, -420.f);
		}
		Arena->ResolveCircle(Pos, Boss.Radius);
	}
	if (GameMode) GameMode->SetFrameTag(TEXT("boss-spawn"));
	if (GameMode && !GameMode->HasAuthority()) { bBossSpawned = false; return; }
	const int32 PartySize = GameMode ? FMath::Clamp(GameMode->GetPlayerPawns().Num(), 1, 4) : 1;
	const bool bCampaignSlot = bEndless || (WS2::WaveCadence::IsBossWaveNumber(Wave) && MaxWaves >= 20);
	const int32 ExtraWaves = bEndless ? FMath::Max(0, Wave - 20) : 0;
	const float EndlessHpMul = 1.f + 0.07f * ExtraWaves;
	const float EndlessDmgMul = 1.f + 0.025f * ExtraWaves;
	const float EndlessArmorAdd = FMath::Min(12.f, 0.25f * ExtraWaves);
	const float NormHp = WS2::WaveCadence::BossNormalizedHpScale(Wave, Boss.Hp);
	const float WaveHp = (bCampaignSlot ? NormHp : WS2::WaveCadence::BossWaveHealthScale(Wave)) * EndlessHpMul * ThreatHealthMul;
	const float BossDamageScaleWithParty = (bCampaignSlot
		? WS2::WaveCadence::BossNormalizedDamageScale(Wave, Boss.Dmg, PartySize)
		: WS2::WaveCadence::BossDamageScale(PartySize) * WS2::WaveCadence::BossWaveDamageScale(Wave)) * EndlessDmgMul * ThreatDamageMul;
	const float EffectiveArmor = (bCampaignSlot
		? WS2::WaveCadence::BossEffectiveArmor(Wave, Boss.Armor)
		: Boss.Armor + WS2::WaveCadence::BossWaveArmorBonus(Wave)) + EndlessArmorAdd;
	const float BossHpScaleWithParty = WS2::WaveCadence::BossHealthScale(BossHpScale * WaveHp, PartySize);
	const float UseScale = ProofBossHp > 0.f ? ProofBossHp / FMath::Max(1.f, Boss.Hp) : BossHpScaleWithParty;
	bBossSpawned = Crowd->SpawnBoss(Boss, Pos, UseScale, bOpenEntry, BossDamageScaleWithParty, EffectiveArmor) != INDEX_NONE;
	bBossAlive = bBossSpawned;
	if (bOpenEntry && bBossSpawned)
	{
		const FVector2D Origin = Arena->ArenaToWorld(Pos);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("BOSS ENTRY arena=%s boss=%s wave=%d origin=(%.2f,%.2f) radius=%.1f alley=%.1f clearance=24 distance=%.1f visible=%d farthest=%.1f standing=%d grid=%d"),
			*Arena->GetDef().Id, *Boss.Id, Wave, Origin.X, Origin.Y, Boss.Radius, Entry.Approach, Entry.Distance,
			Entry.bVisible, Entry.FarthestDistance, Entry.StandingPlayers, Entry.GridStep));
	}
	UE_LOG(LogWS2Wave, Display, TEXT("BOSS WAVE %d: %s enters at (%.0f,%.0f) hpScale=%.3f players=%d damageScale=%.3f effArmor=%.1f effHp=%.0f slotTarget=%.0f"),
		Wave, *Boss.Name, Pos.X, Pos.Y, UseScale, PartySize, BossDamageScaleWithParty, EffectiveArmor, Boss.Hp * UseScale, WS2::WaveCadence::BossSlotHealthTarget(Wave));
}

int32 UWS2WaveDirector::PickEnemyDefIndex(bool bClassPick)
{
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const bool bFilterClass = bClassPick && ActiveWavePattern != WS2ArenaEvents::EWavePattern::Mixed;
	float TotalWeight = 0.f;
	for (const WS2::FEnemyDef& Enemy : Db.Enemies)
	{
		if ((!bAllTypes && Enemy.MinWave > Wave) || Enemy.Id.Contains(TEXT("shardling")))
		{
			continue;
		}
		if (bFilterClass && !WS2ArenaEvents::IsPatternClassEnemy(ActiveWavePattern, Enemy.Id))
		{
			continue;
		}
		TotalWeight += FMath::Max(0.1f, Enemy.Weight);
	}
	if (TotalWeight <= 0.f && bFilterClass)
	{
		// Defensive fallback: the availability mask only enables a pattern when
		// the required number of types of its class is unlocked.
		return PickEnemyDefIndex(false);
	}
	if (TotalWeight <= 0.f)
	{
		return Db.Enemies.Num() > 0 ? 0 : INDEX_NONE;
	}

	float Roll = Rng.Range(0.f, TotalWeight);
	for (int32 Index = 0; Index < Db.Enemies.Num(); ++Index)
	{
		const WS2::FEnemyDef& Enemy = Db.Enemies[Index];
		if ((!bAllTypes && Enemy.MinWave > Wave) || Enemy.Id.Contains(TEXT("shardling")))
		{
			continue;
		}
		if (bFilterClass && !WS2ArenaEvents::IsPatternClassEnemy(ActiveWavePattern, Enemy.Id))
		{
			continue;
		}
		Roll -= FMath::Max(0.1f, Enemy.Weight);
		if (Roll <= 0.f)
		{
			return Index;
		}
	}
	return 0;
}

void UWS2WaveDirector::BuildSpawnQueue()
{
	// The whole pick decision lives in the cadence, so standard, accelerated and
	// boss waves are one testable function. Boss waves queue nothing: they ignore
	// the clock and end when the boss dies.
	const int32 PlayerCount = GameMode ? FMath::Clamp(GameMode->GetPlayerPawns().Num(), 1, 4) : 1;
	const int32 Count = WS2::WaveCadence::QueuePicks(Wave, WaveDuration,
		PlayerCount, bUseCadence, bBossWave);
	if (Count <= 0)
	{
		Queue.Reset();
		return;
	}
	Queue.Reserve(Count);
	const int32 PatternShare = WS2ArenaEvents::PatternSharePermilleForWave(ActiveWavePattern, Wave);
	const bool bPatternClass = PatternShare > 0
		&& WS2ArenaEvents::IsPatternAvailable(ActiveWavePattern, ActivePatternMask);
	int32 PatternClassEntries = 0;
	int32 PatternEntries = 0;
	TArray<WS2WaveRoles::FGroup> PickGroups;
	PickGroups.Reserve(Count);
	for (int32 i = 0; i < Count; ++i)
	{
		// Class-share quota on queued arrivals (pack aware, counted on the real
		// queue). Below the target the next pick comes from the pattern class;
		// otherwise the full pool is used so the rest of the roster stays in
		// the wave. Mixed keeps the untouched base weight pick.
		const bool bClassPick = bPatternClass && PatternClassEntries * 1000 < PatternShare * PatternEntries;
		const int32 DefIndex = PickEnemyDefIndex(bClassPick);
		if (DefIndex != INDEX_NONE)
		{
			const WS2::FEnemyDef& Def = WS2::FDatabase::Get().EnemyByIndex(DefIndex);
			// Pack size is authored in enemies.json (FEnemyDef::Pack); no enemy id
			// is special-cased here, so every data value is the one that spawns.
			const int32 PackSize = FMath::Max(1, Def.Pack);
			if (bPatternClass && WS2ArenaEvents::IsPatternClassEnemy(ActiveWavePattern, Def.Id))
			{
				PatternClassEntries += PackSize;
			}
			PatternEntries += PackSize;
			PickGroups.Add({DefIndex, PackSize});
		}
	}
	if (ActiveWaveRole != WS2WaveRoles::ERole::None)
	{
		ActiveRoleBudget = WS2WaveRoles::ApplyRoleBudget(PickGroups, Wave, WS2::FDatabase::Get(),
			ActiveWavePattern, bPatternClass);
	}
	for (const WS2WaveRoles::FGroup& Group : PickGroups)
	{
		for (int32 p = 0; p < FMath::Max(1, Group.Pack); ++p)
		{
			Queue.Add(Group.DefIndex);
		}
	}
	if (WS2ArenaEvents::EventModifiers(ActiveWaveEvent).bElitePack)
	{
		const WS2::FDatabase& EventDb = WS2::FDatabase::Get();
		TArray<FString> PackIds;
		WS2ArenaEvents::ElitePackIds(PackIds);
		for (const FString& PackId : PackIds)
		{
			for (int32 Index = 0; Index < EventDb.Enemies.Num(); ++Index)
			{
				if (EventDb.Enemies[Index].Id == PackId) { Queue.Add(Index); break; }
			}
		}
	}
	if (const int32 Bound = QueueCap(); Bound > 0 && Queue.Num() > Bound)
	{
		// Measurement variant: the wave may offer no more arrivals than the arena
		// can ever hold. The cut keeps the head of the seeded roster.
		Queue.SetNum(Bound, EAllowShrinking::No);
	}
	if (bUseCadence && !bBossWave && !Queue.IsEmpty())
	{
		WS2::WaveCadence::OrderQueueForPulses(Queue, Wave, WaveDuration, WS2::FDatabase::Get());
	}
}

void UWS2WaveDirector::SpawnPerfHorde(int32 Count)
{
	GameMode = Cast<AWS2GameMode>(GetOwner());
	if (!GameMode)
	{
		return;
	}

	AWS2Crowd* Crowd = GameMode->GetCrowd();
	AWS2Arena* Arena = GameMode->GetArena();
	if (!Crowd || !Arena)
	{
		return;
	}

	const TCHAR* Ids[] = { TEXT("runner"), TEXT("swarm"), TEXT("walker"), TEXT("tank") };
	FString PerfArchetype;
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FEnemyDef* SelectedDef = nullptr;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2perfarchetype="), PerfArchetype))
	{
		SelectedDef = Db.FindEnemy(PerfArchetype);
		if (!SelectedDef)
		{
			UE_LOG(LogWS2Wave, Warning, TEXT("Unknown performance horde archetype: %s"), *PerfArchetype);
		}
	}
	const float Ring = FMath::Min(Arena->GetExtent().X, Arena->GetExtent().Y) * 0.42f;
	const float GoldenAngle = PI * (3.f - FMath::Sqrt(5.f));
	const FVector2D Center = Arena->GetCenter();
	for (int32 i = 0; i < Count; ++i)
	{
		const WS2::FEnemyDef* Def = SelectedDef ? SelectedDef : Db.FindEnemy(Ids[i % UE_ARRAY_COUNT(Ids)]);
		if (!Def)
		{
			continue;
		}
		const float Angle = i * GoldenAngle + Rng.Range(0.f, 0.35f);
		const float Radius = Ring * FMath::Sqrt((static_cast<float>(i) + 0.5f) / FMath::Max(1, Count));
		const FVector2D Pos = Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
		// Tag the benchmark horde as Schwarm so the cheap ground types exercise
		// the same boid steering as wave 4+ and the Android run measures its cost.
		Crowd->SpawnEnemy(*Def, Pos, false, false, 1.f, 1.f, 1.f, false,
			static_cast<uint8>(WS2WaveRoles::ERole::Schwarm));
	}

	UE_LOG(LogWS2Wave, Display, TEXT("Perf horde spawned: %d enemies alive, %d swarm agents"),
		Crowd->GetAliveCount(), Crowd->GetSwarmAgentCount());
	if (SelectedDef)
	{
		UE_LOG(LogWS2Wave, Display, TEXT("Perf horde archetype: %s"), *PerfArchetype);
	}
}

bool UWS2WaveDirector::IsTimedWave() const
{
	return WS2::WaveCadence::IsTimedWave(bBossWave, bBossSpawned);
}

void UWS2WaveDirector::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bActive || !GameMode)
	{
		return;
	}

	AWS2Crowd* Crowd = GameMode->GetCrowd();
	AWS2Arena* Arena = GameMode->GetArena();
	AWS2PlayerPawn* Player = GameMode->GetPlayerPawn();
	if (!Crowd || !Arena || !Player)
	{
		return;
	}

	// On a boss wave this only keeps the timed fallback alive; once the boss
	// spawns IsTimedWave() turns false, and the replicated bTimedWave keeps
	// these seconds off the HUD.
	WaveTimer -= DeltaTime;
	SpawnTimer -= DeltaTime;
	if (StartCadenceFixture(*Arena, *Crowd))
	{
		return;
	}

	if (!IsTimedWave())
	{
		const bool bAlive = Crowd->HasBossAlive();
		bBossAlive = bAlive;
		if (!bAlive)
		{
			bActive = false;
			ClearSpawnBeat(TEXT("wave_end"));
			TraceWaveLeftovers(TEXT("wave_end"));
			TraceCadenceEnd(Crowd->GetAliveCount(), TEXT("boss"));
			Crowd->ClearCompletedWave(/*bKeepBossDefeat=*/true);
			Queue.Reset();
			bBossWave = false;
			GameMode->OnWaveCleared(true);
			UE_LOG(LogWS2Wave, Display, TEXT("Boss wave %d cleared: boss down"), Wave);
			return;
		}
		// The active boss encounter runs until the boss dies; if no boss appeared,
		// IsTimedWave() keeps the clock below in charge.
	}
	else if (WaveTimer <= 0.f)
	{
		// Timed waves close at the horn and remove remaining enemies.
		bActive = false;
		ClearSpawnBeat(TEXT("wave_end"));
#if !UE_BUILD_SHIPPING
		if (bTraceWaveApproach && bUseCadence)
		{
			Crowd->FinishWaveApproachAtHorn(Wave);
		}
#endif
		TraceWaveLeftovers(TEXT("wave_end"));
		TraceCadenceEnd(Crowd->GetAliveCount(), TEXT("timer"));
		Crowd->ClearCompletedWave();
		Queue.Reset();
		if (GameMode)
		{
			GameMode->OnWaveCleared();
		}
		UE_LOG(LogWS2Wave, Display, TEXT("Wave %d cleared by timer"), Wave);
		return;
	}

	if (bUseCadence)
	{
		TickSpawnBeat(*Arena, *Crowd, WaveDuration - GetWaveTimeLeft());
	}
	else
	{
		SpawnWhenReady(*Arena, *Crowd, *Player);
	}
}

bool UWS2WaveDirector::StartCadenceFixture(AWS2Arena& Arena, AWS2Crowd& Crowd)
{
	static const int32 TargetWave = []
	{
		int32 RequestedWave = 0;
		WS2_PROOF_VALUE("ws2wavecadenceproof=", RequestedWave);
		return RequestedWave;
	}();
	static const int32 CoopProofPlayers = []
	{
		int32 Requested = 0;
		if (WS2_PROOF_VALUE("ws2wavecadencecoopproof=", Requested) && Requested > 0)
		{
			return Requested > 1 ? Requested : 2;
		}
		return 0;
	}();
	// Automated proof clients can join after wave 1; jump from any earlier
	// wave once the expected party has arrived. Product waves never use this
	// fixture, and a normal game still starts at wave 1.
	if (bCadenceFixtureStarted || TargetWave <= 1 || Wave > TargetWave ||
		(Wave == 1 && WaveDuration - GetWaveTimeLeft() < 1.2f))
	{
		return false;
	}
	if (TargetWave > MaxWaves)
	{
		// A proof slice can name its own length (for example nine waves);
		// product runs never reach this fixture and keep MaxWaves as authored.
		MaxWaves = TargetWave;
	}
	if (CoopProofPlayers > 0)
	{
		const TArray<AWS2PlayerPawn*>& Players = GameMode->GetPlayerPawns();
		if (Players.Num() != CoopProofPlayers)
		{
			return false;
		}
		const bool bDefeatPair = FParse::Param(FCommandLine::Get(), TEXT("ws2bossdefeatpair"));
		const FVector2D Offsets[] = {
			bDefeatPair ? FVector2D(-170.f, -245.f) : FVector2D(-530.f, -285.f),
			bDefeatPair ? FVector2D(160.f, 240.f) : FVector2D(575.f, 310.f),
			FVector2D(-530.f, 310.f),
			FVector2D(575.f, -285.f)
		};
		for (int32 Index = 0; Index < Players.Num(); ++Index)
		{
			AWS2PlayerPawn* Pawn = Players[Index];
			if (!IsValid(Pawn))
			{
				return false;
			}
			FVector2D Position = Arena.GetCenter() + Offsets[Index];
			Arena.ResolveCircle(Position, Pawn->GetRadius());
			const FVector2D WorldPosition = Arena.ArenaToWorld(Position);
			Pawn->SetActorLocation(FVector(WorldPosition.X, WorldPosition.Y, 42.f), false, nullptr, ETeleportType::TeleportPhysics);
			Pawn->bInvulnerable = true;
		}
		if (bTraceCadence)
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("WAVE CADENCE COOP wave=%d players=%d separation=%.3f"),
				TargetWave, Players.Num(), FVector2D::Distance(Players[0]->GetArenaPos(), Players[1]->GetArenaPos())));
		}
	}
	bCadenceFixtureStarted = true;
	Crowd.ClearAll();
	// Both A/B variants start these isolated waves with the same seeded roster.
	Rng = FWS2Rng(RosterSeed);
	PlacementRng = FWS2Rng(PlacementSeed);
	StartWave(TargetWave);
	return true;
}

void UWS2WaveDirector::TraceDroppedSpawn(const FSpawnEntry& Entry, const TCHAR* Reason)
{
	const FString ReasonText(Reason ? Reason : TEXT("unknown"));
	if (ReasonText == TEXT("unsafe"))
	{
		++WaveDroppedUnsafe;
	}
	else if (ReasonText == TEXT("capacity"))
	{
		++WaveDroppedCapacity;
	}
	else if (ReasonText == TEXT("spawn_failed"))
	{
		++WaveDroppedFailed;
	}
	else
	{
		++WaveDroppedPending;
	}
	if (bTraceCadence || (bTraceWaveApproach && Entry.ApproachLimit > 0.0))
	{
		const WS2::FDatabase& Db = WS2::FDatabase::Get();
		const TCHAR* Id = Db.Enemies.IsValidIndex(Entry.DefIndex) ? *Db.EnemyByIndex(Entry.DefIndex).Id : TEXT("unknown");
		WS2PackageTrace::Write(FString::Printf(
			TEXT("WAVE SPAWN DROP wave=%d beat=%d serial=%u side=%d id=%s reason=%s"),
			Wave, SpawnBeatIndex, Entry.Serial, Entry.Side, Id, *ReasonText));
	}
}

void UWS2WaveDirector::TraceWaveLeftovers(const TCHAR* Reason)
{
	if (!bTraceCadence)
	{
		return;
	}
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	int32 Index = 0;
	for (const int32 DefIndex : Queue)
	{
		const TCHAR* Id = Db.Enemies.IsValidIndex(DefIndex) ? *Db.EnemyByIndex(DefIndex).Id : TEXT("unknown");
		WS2PackageTrace::Write(FString::Printf(
			TEXT("WAVE SPAWN LEFT wave=%d reason=%s index=%d id=%s queued=%d"),
			Wave, Reason ? Reason : TEXT("unknown"), Index++, Id, Queue.Num()));
	}
}

void UWS2WaveDirector::ClearSpawnBeat(const TCHAR* DropReason)
{
	if (DropReason && (bTraceCadence || bTraceWaveApproach))
	{
		for (const FSpawnEntry& Entry : PendingSpawns)
		{
			TraceDroppedSpawn(Entry, DropReason);
		}
	}
	PendingSpawns.Reset();
	PendingSpawnAt = 0.0;
	PendingSpawnStartedAt = 0.0;
	if (UWorld* World = GetWorld())
	{
		if (AWS2GameState* NetState = World->GetGameState<AWS2GameState>(); NetState && !NetState->SpawnTelegraphs.IsEmpty())
		{
			NetState->SpawnTelegraphs.Reset();
			NetState->ForceNetUpdate();
		}
	}
}

void UWS2WaveDirector::TickSpawnBeat(AWS2Arena& Arena, AWS2Crowd& Crowd, float Elapsed)
{
	AWS2GameState* NetState = GetWorld()->GetGameState<AWS2GameState>();
	if (!NetState || Queue.IsEmpty())
	{
		return;
	}
	const double Now = NetState->GetServerWorldTimeSeconds();
	// Keep the replicated rows dirty until the beat releases so a lost packet
	// or a late LAN client still receives the same start and impact times as
	// the host. The floor hatch and the HUD countdown read these rows.
	if (!PendingSpawns.IsEmpty())
	{
		NetState->ForceNetUpdate();
	}
	const int32 RemainingCapacity = WaveAliveCap() - Crowd.GetAliveCount();
	const int32 AlreadySpawned = WaveQueueSize - Queue.Num();
	const float Due = WS2::WaveCadence::ScheduledSpawnTime(AlreadySpawned, WaveQueueSize, WaveDuration, Wave, bBossWave);
			// A pulse must be able to finish inside its own window. The regular beat
		// clock alone caps out near 8 arrivals/s; the closing melee pulse of waves
		// 9-19 needs about 16/s. The pulse is classified once from its own window:
		// if regular beats (BeatSize, full warning lead plus the beat gap) cannot
		// finish it before the window closes, the whole pulse uses catch-up beats
		// with a larger group and a shorter warning lead. Pulses that fit stay on
		// the regular rhythm; the planning frame alone is not a late arrival.
	if (bTraceCadence && RemainingCapacity <= 0 && Now >= NextStallTraceAt)
	{
		// The queue waits for kills; make that wait visible instead of silent.
		WS2PackageTrace::Write(FString::Printf(
			TEXT("WAVE SPAWN STALL wave=%d t=%.3f alive=%d queued=%d cap=%d"),
			Wave, Elapsed, Crowd.GetAliveCount(), Queue.Num(), WaveAliveCap()));
		NextStallTraceAt = Now + 1.0;
	}
	const int32 PartySize = GameMode->GetPlayerPawns().Num();
	if (PendingSpawns.IsEmpty())
	{
		WS2::WaveCadence::FPulseWindow Pulses[3];
		const int32 PulseCount = WS2::WaveCadence::BuildPulseWindows(WaveQueueSize, WaveDuration, Wave, Pulses, bBossWave);
		int32 PulseRemaining = Queue.Num();
		int32 CurrentPulse = 0;
		if (PulseCount > 0)
		{
			CurrentPulse = PulseCount - 1;
			for (int32 PulseIndex = 0; PulseIndex < PulseCount; ++PulseIndex)
			{
				if (AlreadySpawned < Pulses[PulseIndex].FirstOrdinal + Pulses[PulseIndex].Count)
				{
					CurrentPulse = PulseIndex;
					break;
				}
			}
			const int32 PulseEnd = Pulses[CurrentPulse].FirstOrdinal + Pulses[CurrentPulse].Count;
			PulseRemaining = FMath::Clamp(PulseEnd - AlreadySpawned, 0, Queue.Num());
		}
		if (CatchUpPulseIndex != INDEX_NONE && CatchUpPulseIndex != CurrentPulse)
		{
			CatchUpPulseIndex = INDEX_NONE;
		}
		if (CatchUpPulseIndex == INDEX_NONE && PulseCount > 0 && PulseRemaining > 0
			&& WS2::WaveCadence::PulseNeedsCatchUp(Wave, SpawnBeatIndex, PulseRemaining, Pulses[CurrentPulse].Start,
				Pulses[CurrentPulse].End, SpawnWarningLead, MinArrivalSeparation))
		{
			CatchUpPulseIndex = CurrentPulse;
		}
		const bool bCatchUp = CatchUpPulseIndex == CurrentPulse;
		const int32 BeatSize = bCatchUp
			? WS2::WaveCadence::CatchUpBeatSize(Wave, SpawnBeatIndex)
			: WS2::WaveCadence::BeatSize(Wave, SpawnBeatIndex);
		const int32 Wanted = FMath::Min3(BeatSize, PulseRemaining, RemainingCapacity);
		const float Lead = bCatchUp ? CatchUpWarningLead : SpawnWarningLead;
		if (SpawnTimer > 0.f || Wanted <= 0 || Elapsed + Lead < Due || Elapsed + Lead >= WaveDuration)
		{
			return;
		}
		if (!TryPlanSpawnBeat(Arena, Crowd, Wanted, GetWaveTimeLeft() - Lead))
		{
			++SpawnBeatAttempt;
			SpawnTimer = UnsafePlacementRetry;
			if (bTraceCadence)
			{
				WS2PackageTrace::Write(FString::Printf(TEXT("WAVE SPAWN DEFER wave=%d beat=%d t=%.3f reason=placement"),
					Wave, SpawnBeatIndex, Elapsed));
			}
			return;
		}

		PendingSpawnStartedAt = Now;
		PendingSpawnAt = Now + Lead;
		NetState->SpawnTelegraphs.Reset();
		for (FSpawnEntry& Entry : PendingSpawns)
		{
			Entry.Serial = ++NextSpawnWarningSerial;
			const FVector2D WorldPos = Arena.ArenaToWorld(Entry.Position);
			{
				const WS2::FEnemyDef& TelegraphDef = WS2::FDatabase::Get().EnemyByIndex(Entry.DefIndex);
				FWS2SpawnTelegraph& Telegraph = NetState->SpawnTelegraphs.AddDefaulted_GetRef();
				Telegraph.Serial = static_cast<int32>(Entry.Serial);
				Telegraph.WorldPos = WorldPos;
				Telegraph.Radius = FMath::Clamp(TelegraphDef.Radius * 2.0f, 48.f, 86.f);
				Telegraph.StartTime = static_cast<float>(PendingSpawnStartedAt);
				Telegraph.ImpactTime = static_cast<float>(PendingSpawnAt);
				Telegraph.EnemyId = FName(*TelegraphDef.Id);
				Telegraph.Source = bCatchUp
					? EWS2SpawnTelegraphSource::WaveBeatCatchUp : EWS2SpawnTelegraphSource::WaveBeat;
			}
			// Regular arrivals get the same Brotato-style floor hatch as
			// summoner and boss adds: the patch fills during the warning lead
			// and the enemy appears exactly at ImpactTime.
			if (Entry.ApproachLimit > 0.0)
			{
				const WS2::FEnemyDef& Def = WS2::FDatabase::Get().EnemyByIndex(Entry.DefIndex);
				WS2PackageTrace::Write(FString::Printf(
					TEXT("WAVE APPROACH PLAN wave=%d beat=%d serial=%u id=%s distance=%.3f limit=%.3f open=%d shortfall=%.3f remaining=%.3f"),
					Wave, SpawnBeatIndex, Entry.Serial, *Def.Id, Entry.PlannedDistance, Entry.ApproachLimit,
					Entry.bPlannedOpen ? 1 : 0, Entry.PlannedShortfall, Entry.PlannedRemaining));
			}
			if (bTraceCadence)
			{
				WS2PackageTrace::Write(FString::Printf(
					TEXT("WAVE SPAWN PLAN wave=%d beat=%d serial=%u side=%d starts=%.3f arrival=%.3f x=%.1f y=%.1f source=%s"),
					Wave, SpawnBeatIndex, Entry.Serial, Entry.Side, PendingSpawnStartedAt, PendingSpawnAt,
					WorldPos.X, WorldPos.Y, bCatchUp ? TEXT("wavecatchup") : TEXT("wave")));
			}
		}
		NetState->ForceNetUpdate();
		return;
	}

	if (Now < PendingSpawnAt)
	{
		return;
	}
	if (RemainingCapacity <= 0)
	{
		ClearSpawnBeat(TEXT("capacity"));
		SpawnTimer = UnsafePlacementRetry;
		return;
	}

	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	TArray<int32, TInlineAllocator<5>> Released;
	for (int32 Index = 0; Index < PendingSpawns.Num(); ++Index)
	{
		const FSpawnEntry& Entry = PendingSpawns[Index];
		if (Released.Num() >= RemainingCapacity)
		{
			TraceDroppedSpawn(Entry, TEXT("capacity"));
			continue;
		}
		bool bCameraBehind = false;
		bool bCameraOnScreen = false;
		FVector2D CameraScreen;
		// The floor hatch already promised this spot. Do not drop or move the
		// arrival because the camera or a player moved during the warning: the
		// enemy appears at the announced impact time on the marked patch.
		const bool bCamera = MeasureSpawnCamera(Entry.Position, bCameraBehind, bCameraOnScreen, CameraScreen);
		float Nearest = TNumericLimits<float>::Max();
		int32 Standing = 0;
		for (const AWS2PlayerPawn* Pawn : GameMode->GetPlayerPawns())
		{
			if (IsValid(Pawn))
			{
				++Standing;
				Nearest = FMath::Min(Nearest, static_cast<float>(FVector2D::Distance(Entry.Position, Pawn->GetArenaPos())));
			}
		}
		if (Nearest == TNumericLimits<float>::Max())
		{
			Nearest = 0.f;
		}
		const WS2::FEnemyDef& Def = Db.EnemyByIndex(Entry.DefIndex);
		const int32 ExtraWaves = bEndless ? FMath::Max(0, Wave - 20) : 0;
		const WS2ArenaEvents::FEventModifiers EventMods = WS2ArenaEvents::EventModifiers(ActiveWaveEvent);
		float HealthScale = WS2::WaveCadence::EnemyHealthScaleFor(Def.Hp, Wave, PartySize)
			* (1.f + 0.06f * ExtraWaves) * ThreatHealthMul;
		float DamageScale = WS2::WaveCadence::EnemyDamageScale(Wave, PartySize)
			* (1.f + 0.025f * ExtraWaves) * ThreatDamageMul * EventMods.EnemyDamageMul;
		float SpeedScale = WS2::WaveCadence::EnemySpeedScale(Wave)
			* (1.f + FMath::Min(0.25f, 0.005f * ExtraWaves)) * ThreatSpeedMul * EventMods.EnemySpeedMul;
		if (WS2ArenaEvents::IsEliteClass(Def.Id))
		{
			WS2ArenaEvents::ApplyEliteAffix(WS2ArenaEvents::EliteAffixFor(Wave, Entry.DefIndex), HealthScale, DamageScale, SpeedScale);
		}
		const int32 EnemySlot = Crowd.SpawnEnemy(Def, Entry.Position, false, true, HealthScale, DamageScale, SpeedScale,
			false, static_cast<uint8>(ActiveWaveRole));
		if (EnemySlot == INDEX_NONE)
		{
			TraceDroppedSpawn(Entry, TEXT("spawn_failed"));
			continue;
		}
		Released.Add(Index);
		++WaveReleased;
		const int32 CameraState = !bCamera ? 0 : (bCameraBehind ? 3 : (bCameraOnScreen ? 2 : 1));
		RecordSpawnedEnemy(Entry.Side, Nearest, CameraState);
		if (bTraceCadence)
		{
			// Log the actual spawn, not the plan: a failed placement is retried
			// from the queue and must not inflate the distribution.
			const TCHAR* Band = Nearest < 500.f ? TEXT("near") : (Nearest <= 800.f ? TEXT("mid") : TEXT("far"));
			const TCHAR* CameraText = !bCamera ? TEXT("unavailable") : (bCameraBehind ? TEXT("behind") : (bCameraOnScreen ? TEXT("onscreen") : TEXT("off")));
			const FVector2D WorldPos = Arena.ArenaToWorld(Entry.Position);
			const FString Approach = FString::Printf(
				TEXT("WAVE SPAWN APPROACH mode=cadence wave=%d beat=%d serial=%u id=%s side=%d slot=%d distance=%.1f band=%s x=%.1f y=%.1f camera=%s screen=(%.0f,%.0f) window=release"),
				Wave, SpawnBeatIndex, Entry.Serial, *Def.Id, Entry.Side, EnemySlot, Nearest, Band, WorldPos.X, WorldPos.Y,
				CameraText, CameraScreen.X, CameraScreen.Y);
			WS2PackageTrace::Write(Approach);
			UE_LOG(LogWS2Wave, Display, TEXT("%s"), *Approach);
		}
#if !UE_BUILD_SHIPPING
		if (Entry.ApproachLimit > 0.0)
		{
			Crowd.TrackWaveApproachRelease(Wave, SpawnBeatIndex, Entry.Serial, EnemySlot, Def.Id);
		}
#endif
		if (bTraceCadence)
		{
			const FVector2D WorldPos = Arena.ArenaToWorld(Entry.Position);
			WS2PackageTrace::Write(FString::Printf(
				TEXT("WAVE SPAWN RELEASE wave=%d beat=%d serial=%u side=%d time=%.3f x=%.1f y=%.1f nearest=%.3f standing=%d"),
				Wave, SpawnBeatIndex, Entry.Serial, Entry.Side, Now, WorldPos.X, WorldPos.Y,
				Nearest, Standing));
			WS2PackageTrace::Write(FString::Printf(
				TEXT("WAVE CADENCE SPAWN mode=standard wave=%d t=%.3f index=%d id=%s alive=%d nearest=%.3f standing=%d"),
				Wave, Elapsed, AlreadySpawned + Released.Num(), *Def.Id, Crowd.GetAliveCount(), Nearest, Standing));
		}
	}
	const bool bComplete = Released.Num() == PendingSpawns.Num();
	const bool bCatchUpRelease = CatchUpPulseIndex != INDEX_NONE;
	WS2::WaveCadence::RemoveReleasedFromQueue(Queue, Released);
	ClearSpawnBeat();
	if (!Released.IsEmpty())
	{
		++SpawnBeatIndex;
		SpawnBeatAttempt = 0;
	}
	else
	{
		++SpawnBeatAttempt;
	}
	if (bComplete || bCatchUpRelease)
	{
		// Keep a late pulse moving after unsafe drops; dropped entries stay at
		// the head of the queue and are retried in the next beat.
		SpawnTimer = MinArrivalSeparation;
	}
	else
	{
		SpawnTimer = UnsafePlacementRetry;
	}
}

void UWS2WaveDirector::SpawnWhenReady(AWS2Arena& Arena, AWS2Crowd& Crowd, AWS2PlayerPawn& PrimaryPlayer)
{
	const float Elapsed = WaveDuration - GetWaveTimeLeft();
	if (Queue.IsEmpty() || SpawnTimer > 0.f || Crowd.GetAliveCount() >= WaveAliveCap())
	{
		return;
	}

	const WS2::FEnemyDef& Def = WS2::FDatabase::Get().EnemyByIndex(Queue[0]);
	const FVector2D PlayerPos = PrimaryPlayer.GetArenaPos();
	FSpawnEntry Entry;
	Entry.DefIndex = Queue[0];
	Entry.Radius = Def.Radius;
	FVector2D SpawnPos = Arena.GetCenter();
	float Nearest = 0.f;
	int32 Standing = 0;
	int32 SpawnSide = INDEX_NONE;
	bool bPlaced = false;
	int32 Tries[4] = { 0, 0, 0, 0 };
	// Balanced ring: always try the lane with the fewest actual releases. The
	// old random open point was dominated by lane 3 (12 of 21 in the proof).
	for (int32 Attempt = 0; Attempt < 24 && !bPlaced; ++Attempt)
	{
		int32 Side = 0;
		int32 BestCount = TNumericLimits<int32>::Max();
		for (int32 S = 0; S < 4; ++S)
		{
			const int32 Effective = WaveSpawnSides[S] + Tries[S];
			if (Effective < BestCount)
			{
				BestCount = Effective;
				Side = S;
			}
		}
		++Tries[Side];
		const double Angle = (Side * 90.0 + PlacementRng.Range(-35.f, 35.f)) * UE_PI / 180.0;
		const double Distance = PlacementRng.Range(620.f, 920.f);
		Entry.Position = PlayerPos + FVector2D(FMath::Sin(Angle), -FMath::Cos(Angle)) * Distance;
		bool bBehind = false;
		bool bOnScreen = false;
		FVector2D Screen;
		const bool bCamera = MeasureSpawnCamera(Entry.Position, bBehind, bOnScreen, Screen);
		if (bCamera && (bBehind || bOnScreen))
		{
			++WaveCameraBlockedSides[Side];
			continue;
		}
		float CandidateNearest = 0.f;
		int32 CandidateStanding = 0;
		if (!CanPlaceSpawn(Arena, Crowd, Entry, 352.f, CandidateNearest, CandidateStanding))
		{
			continue;
		}
		SpawnPos = Entry.Position;
		Nearest = CandidateNearest;
		Standing = CandidateStanding;
		SpawnSide = Side;
		bPlaced = true;
	}
	if (!bPlaced)
	{
		for (int32 Attempt = 0; Attempt < 16; ++Attempt)
		{
			Entry.Position = Arena.GetRandomOpenPoint(PlacementRng, Def.Radius);
			bool bBehind = false;
			bool bOnScreen = false;
			FVector2D Screen;
			if (MeasureSpawnCamera(Entry.Position, bBehind, bOnScreen, Screen) && (bBehind || bOnScreen))
			{
				continue;
			}
			float CandidateNearest = 0.f;
			int32 CandidateStanding = 0;
			if (CanPlaceSpawn(Arena, Crowd, Entry, 352.f, CandidateNearest, CandidateStanding))
			{
				SpawnPos = Entry.Position;
				Nearest = CandidateNearest;
				Standing = CandidateStanding;
				bPlaced = true;
				break;
			}
		}
	}
	if (!bPlaced)
	{
		SpawnTimer = UnsafePlacementRetry;
		return;
	}
	// The camera can move during the warning; the release itself must be off-screen.
	bool bReleaseBehind = false;
	bool bReleaseOnScreen = false;
	FVector2D ReleaseScreen;
	const bool bReleaseCamera = MeasureSpawnCamera(SpawnPos, bReleaseBehind, bReleaseOnScreen, ReleaseScreen);
	if (bReleaseCamera && (bReleaseBehind || bReleaseOnScreen))
	{
		++WaveCameraDeferred;
		SpawnTimer = UnsafePlacementRetry;
		return;
	}
	const int32 SpawnIndex = Crowd.SpawnEnemy(Def, SpawnPos);
	if (SpawnIndex == INDEX_NONE)
	{
		SpawnTimer = UnsafePlacementRetry;
		return;
	}
	Queue.RemoveAt(0, 1, EAllowShrinking::No);
	const FVector2D Delta = SpawnPos - PlayerPos;
	const double SpawnDistance = FVector2D::Distance(SpawnPos, PlayerPos);
	const int32 DerivedSide = ((FMath::RoundToInt(FMath::Atan2(Delta.X, -Delta.Y) / (UE_PI / 2.0)) % 4) + 4) % 4;
	const int32 CameraState = !bReleaseCamera ? 0 : (bReleaseBehind ? 3 : (bReleaseOnScreen ? 2 : 1));
	RecordSpawnedEnemy(SpawnSide >= 0 ? SpawnSide : DerivedSide, static_cast<float>(SpawnDistance), CameraState);
	const int32 Spawned = WaveQueueSize - Queue.Num();
	SpawnTimer = FMath::Max(MinArrivalSeparation, 0.5f - Wave * 0.03f);
	if (bTraceCadence)
	{
		const TCHAR* Band = SpawnDistance < 500.0 ? TEXT("near") : (SpawnDistance <= 800.0 ? TEXT("mid") : TEXT("far"));
		const TCHAR* CameraText = !bReleaseCamera ? TEXT("unavailable") : (bReleaseBehind ? TEXT("behind") : (bReleaseOnScreen ? TEXT("onscreen") : TEXT("off")));
		const FVector2D WorldPos = Arena.ArenaToWorld(SpawnPos);
		const FString Approach = FString::Printf(
			TEXT("WAVE SPAWN APPROACH mode=legacy wave=%d id=%s side=%d slot=%d distance=%.1f band=%s x=%.1f y=%.1f camera=%s screen=(%.0f,%.0f) window=release"),
			Wave, *Def.Id, SpawnSide, SpawnIndex, SpawnDistance, Band, WorldPos.X, WorldPos.Y,
			CameraText, ReleaseScreen.X, ReleaseScreen.Y);
		WS2PackageTrace::Write(Approach);
		UE_LOG(LogWS2Wave, Display, TEXT("%s"), *Approach);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("WAVE CADENCE SPAWN mode=legacy wave=%d t=%.3f index=%d id=%s alive=%d nearest=%.3f standing=%d"),
			Wave, Elapsed, Spawned, *Def.Id, Crowd.GetAliveCount(), Nearest, Standing));
	}
}

void UWS2WaveDirector::RecordSpawnedEnemy(int32 Side, float NearestDistance, int32 CameraState)
{
	++WaveSpawnedCount;
	const int32 Band = NearestDistance < 500.f ? 0 : (NearestDistance <= 800.f ? 1 : 2);
	++WaveSpawnBands[Band];
	if (Side >= 0 && Side < 4)
	{
		++WaveSpawnSides[Side];
	}
	else
	{
		++WaveSpawnOtherSide;
	}
	switch (CameraState)
	{
	case 1: ++WaveSpawnCameraOff; break;
	case 2: ++WaveSpawnCameraOnScreen; break;
	case 3: ++WaveSpawnCameraBehind; break;
	default: ++WaveSpawnCameraUnavailable; break;
	}
}

void UWS2WaveDirector::TraceCadenceEnd(int32 Alive, const TCHAR* Reason)
{
	if (bTraceCadence)
	{
		const int32 Dropped = WaveDroppedUnsafe + WaveDroppedCapacity + WaveDroppedFailed + WaveDroppedPending;
		const int32 Remaining = Queue.Num();
		// Failed entries remain queued, so the ledger counts released plus remaining.
		const int32 Accounted = WaveReleased + Remaining;
		const int32 KillsTotal = GameMode ? GameMode->GetState().Kills : 0;
		const int32 KillsThisWave = FMath::Max(0, KillsTotal - KillsAtWaveStart);
		const FString Distribution = FString::Printf(
			TEXT("WAVE SPAWN DISTRIBUTION wave=%d queue_spawned=%d near=%d mid=%d far=%d sides=%d/%d/%d/%d other=%d camera_off=%d camera_onscreen=%d camera_behind=%d camera_unavailable=%d camera_candidates=%d/%d/%d/%d camera_deferred=%d unsafe_drops=%d queued=%d alive=%d kills_total=%d kills_wave=%d reason=%s"),
			Wave, WaveSpawnedCount, WaveSpawnBands[0], WaveSpawnBands[1], WaveSpawnBands[2],
			WaveSpawnSides[0], WaveSpawnSides[1], WaveSpawnSides[2], WaveSpawnSides[3], WaveSpawnOtherSide,
			WaveSpawnCameraOff, WaveSpawnCameraOnScreen, WaveSpawnCameraBehind, WaveSpawnCameraUnavailable,
			WaveCameraBlockedSides[0], WaveCameraBlockedSides[1], WaveCameraBlockedSides[2], WaveCameraBlockedSides[3],
			WaveCameraDeferred, WaveUnsafeDrops,
			Queue.Num(), Alive, KillsTotal, KillsThisWave, Reason);
		WS2PackageTrace::Write(Distribution);
		UE_LOG(LogWS2Wave, Display, TEXT("%s"), *Distribution);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("WAVE CADENCE END mode=%s wave=%d elapsed=%.3f started=%d spawned=%d remaining=%d ")
			TEXT("retries=%d unsafe=%d capacity=%d pending=%d failed=%d queued=%d alive=%d cap=%d ok=%d reason=%s"),
			bUseCadence ? TEXT("standard") : TEXT("legacy"), Wave, WaveDuration - GetWaveTimeLeft(),
			WaveQueueSize, WaveReleased, Remaining,
			Dropped, WaveDroppedUnsafe, WaveDroppedCapacity, WaveDroppedPending, WaveDroppedFailed,
			Remaining, Alive, WaveAliveCap(), Accounted == WaveQueueSize ? 1 : 0, Reason));
	}
}
