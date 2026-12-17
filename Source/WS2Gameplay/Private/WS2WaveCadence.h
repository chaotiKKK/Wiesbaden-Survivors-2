#pragma once

#include "CoreMinimal.h"
#include "WS2Data.h"

namespace WS2::WaveCadence
{
	/** Returns the wave-relative release time for the zero-based index in the authored queue. */
	float ScheduledSpawnTime(int32 Ordinal, int32 Count, float Duration, int32 Wave, bool bBossWave = false);

	struct FPulseWindow
	{
		int32 FirstOrdinal = 0;
		int32 Count = 0;
		float Start = 0.f;
		float End = 0.f;
	};

	/** Number of arrival pulses in a normal wave: 2 in waves 1-2, 3 from wave 3. */
	int32 PulseCountForWave(int32 Wave);

	/** Splits the queue into 2 or 3 pulse windows with short pauses. Returns the number written. */
	int32 BuildPulseWindows(int32 Count, float DurationSeconds, int32 Wave, FPulseWindow Out[3], bool bBossWave = false);

	/** True for ground melee enemies that form the closing block of a pulse wave. */
	bool IsMeleeBlockEnemy(const WS2::FEnemyDef& Def);

	/** Keeps the authored roster but moves melee enemies into the densest last pulse. */
	void OrderQueueForPulses(TArray<int32>& Queue, int32 Wave, float DurationSeconds, const WS2::FDatabase& Db);

	/**
	 * Brotato-class wave clock: 20 s, +5 s per wave, 60 s cap; only the full
	 * 20-wave campaign gets the 90 s final wave. The final window is nominal:
	 * a boss final wave ignores it, shows the boss clock instead and ends on the
	 * boss's death, and the timed path closes it at that length only when no boss
	 * appears or in the bossless run-outcome proof, which uses it as a real
	 * timed window. A shorter proof slice always keeps the regular cap.
	 */
	float WaveDurationSeconds(int32 Wave, int32 MaxWave);

	/** One owner of the co-op health ramp for regular enemies and bosses. */
	float PartyHealthScale(int32 PlayerCount);

	/**
	 * How many picks a wave feeds; the director's pack rule turns a swarm or
	 * runner pick into one or two arrivals. The count follows the wave clock:
	 * the formula was tuned against a 40 s wave, so a longer wave gets
	 * proportionally more picks and keeps its enemies-per-second pressure
	 * instead of stretching the same crowd thinner. Bounded by the 90 s final
	 * wave and four players. These are queue picks, not spawned enemies: the
	 * 320-alive cap and the warning lead still throttle arrivals.
	 */
	int32 StandardRosterPicks(int32 Wave, float DurationSeconds, int32 PlayerCount);

	/**
	 * Boss slot for a wave. Full or boss-enabled short runs use the shared
	 * campaign slots 5/10/15/20 (slots 0/1/2/3). Bosses-disabled proof slices
	 * keep the old last-wave pattern so short fixtures still end on a boss.
	 * Returns INDEX_NONE outside boss slots.
	 */
	int32 BossWaveOrdinal(int32 Wave, int32 MaxWave, int32 BossCount);
	bool IsBossWaveNumber(int32 Wave);
	int32 BossSlotCount(int32 MaxWave, bool bCampaignSlots);
	int32 BossSlotWave(int32 Slot);
	int32 BossAccompanimentPicks(int32 Wave, int32 PlayerCount);
	float BossWaveHealthScale(int32 Wave);
	float BossWaveDamageScale(int32 Wave);
	float BossWaveArmorBonus(int32 Wave);
	/** Normalized boss values per campaign slot (5/10/15/20).
	 *  Health target is shared by all bosses in a slot so a rotation cannot
	 *  invert difficulty; ArmorTarget/DamageTarget likewise. BossFactor
	 *  (0.85..1.30 from base HP vs the 8000 reference) keeps character without
	 *  breaking the slot order. Party ramp is applied by the caller. */
	float BossSlotHealthTarget(int32 Wave);
	float BossSlotDamageTarget(int32 Wave);
	float BossSlotArmorTarget(int32 Wave);
	float BossCharacterFactor(float BaseHp);
	float BossNormalizedHpScale(int32 Wave, float BaseHp);
	float BossNormalizedDamageScale(int32 Wave, float BaseDmg, int32 PlayerCount);
	float BossEffectiveArmor(int32 Wave, float BaseArmor);
	bool IsFinalBossWave(int32 Wave, int32 MaxWave);

	/** Boss HP scale on top of the same party ramp as regular enemies. */
	float BossHealthScale(float BaseScale, int32 PlayerCount);

	/** Boss damage uses the same party ramp as boss HP, including phases and summons. */
	float BossDamageScale(int32 PlayerCount);

	/**
	 * Whether the wave clock really closes this wave: a boss wave whose boss was
	 * spawned ends on its boss instead. The one owner of the condition, so the
	 * director and its test agree.
	 */
	bool IsTimedWave(bool bBossWave, bool bBossSpawned);

	/**
	 * What the director queues for a wave: a bounded accompaniment on boss
	 * waves (they end only when the boss dies), the standard picks on the
	 * Brotato clock, the legacy count on accelerated or proof runs. One
	 * decision, so all three paths are tested.
	 */
	int32 QueuePicks(int32 Wave, float DurationSeconds, int32 PlayerCount, bool bCadence, bool bBossWave);
	float EnemyHealthScale(int32 Wave, int32 PlayerCount);
	/** Regular health scale plus the late-horde bonus from wave 13 and the late surge from wave 16 for enemies with base HP <= 100. */
	float EnemyHealthScaleFor(float BaseHp, int32 Wave, int32 PlayerCount);
	/** True from wave 13 on, where the late-horde health bonus starts. */
	bool IsLateHordeWave(int32 Wave);
	float EnemyDamageScale(int32 Wave, int32 PlayerCount);
	float EnemySpeedScale(int32 Wave);

	/**
	 * One owner for every enemy hit that ships as a flat number: bolt, ranged
	 * shot, siren/sentinel/spiral burst. Contact and melee already carry the
	 * wave scale through Enemy.Damage; these volleys used to stay constant from
	 * wave 3 to wave 20, which made late ranged pressure flat (measured
	 * 2026-12-06 in Docs/Playtest-Wellen-1-20.md).
	 */
	float VolleyDamage(float FlatDamage, float DamageScale);
	int32 BeatSize(int32 Wave, int32 BeatIndex);
	/** Larger group for a late beat so a dense pulse can catch up to its window. */
	int32 CatchUpBeatSize(int32 Wave, int32 BeatIndex);
	/** Regular beats (BeatSize) needed to drain Count entries from FirstBeatIndex on. */
	int32 RegularBeatsNeeded(int32 Wave, int32 FirstBeatIndex, int32 Count);
	/**
	 * True when regular beats cannot finish the remaining pulse inside its own
	 * window: BeatSize arrivals per beat, RegularLead before each arrival plus
	 * MinSeparation between two beats.
	 */
	bool PulseNeedsCatchUp(int32 Wave, int32 FirstBeatIndex, int32 PulseRemaining, float PulseStart, float PulseEnd,
		float RegularLead, float MinSeparation);
	/** Remove the successfully released queue positions, listed in ascending order. */
	void RemoveReleasedFromQueue(TArray<int32>& Queue, TConstArrayView<int32> ReleasedIndices);
	/** Gates run north, east, south, west in arena-local coordinates. */
	FVector2D EntrancePoint(const FVector2D& Extent, int32 Side, double Depth, double Lateral);
}
