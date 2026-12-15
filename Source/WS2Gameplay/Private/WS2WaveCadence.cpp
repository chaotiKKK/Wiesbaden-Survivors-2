#include "WS2WaveCadence.h"

namespace WS2::WaveCadence
{
	namespace
	{
		struct FCadenceAnchor
		{
			float TimeFraction;
			float EarlyReleasedFraction;
			float LateReleasedFraction;
		};

		// Cumulative queue share at each fraction of the spawn window. The gentle
		// stretches leave room to move and collect before the next group arrives.
		constexpr FCadenceAnchor Anchors[] = {
			{0.16f, 0.19f, 0.16f},
			{0.32f, 0.34f, 0.31f},
			{0.42f, 0.38f, 0.35f},
			{0.60f, 0.60f, 0.57f},
			{0.68f, 0.64f, 0.62f},
			{0.87f, 0.81f, 0.80f},
			{1.00f, 1.00f, 1.00f}
		};

		// Brotato-class pacing: every factor below is linear in the wave index,
		// wave 1 is the base value and nothing compounds. The wave clock and the
		// two endurance ramps are tuned here together.
		constexpr float OpeningWaveSeconds = 20.f;
		constexpr float WaveGrowthSeconds = 5.f;
		constexpr float RegularCapSeconds = 60.f;
		constexpr int32 CampaignWaves = 20;
		constexpr float FinalWaveSeconds = 90.f;
		constexpr float HealthBase = 1.30f;
		// 2026-12-15: raise regular-enemy health alongside the weapon damage cut
		// so late arrivals need about twice as long to kill without touching boss HP.
		constexpr float HealthPerWave = 0.26f;
		constexpr float DamageBase = 1.18f;
		constexpr float DamagePerWave = 0.03f;
		// 2026-12-15 strategy pass: waves 1-5 keep the onboarding ramp; late
		// arrivals hit harder and close the gap to a kiting player from wave 6.
		constexpr float LateDamagePerWave = 0.025f;
		constexpr float EnemySpeedPerWave = 0.02f;
		constexpr float OpeningDamageFactor = 0.60f;
		// Waves 2-4 stay an onboarding ramp for fragile backline builds; from
		// wave 5 the full damage curve applies again.
		constexpr float SecondWaveDamageFactor = 0.85f;
		constexpr float ThirdWaveDamageFactor = 0.835f;
		constexpr float FourthWaveDamageFactor = 0.82f;
		constexpr float PartyHealthStep = 0.09f;
		constexpr float PartyDamageStep = 0.06f;
		constexpr int32 BossWaves[] = {5, 10, 15, 20};
		// The roster formula was tuned against a 40 s wave. The Brotato clock
		// stretches late waves to 60 and 90 s; feeding the old count into the
		// longer window would thin the fight out, so the roster grows with it.
		// The cap this formula shipped with before the clock grew; the reported
		// 183-over-60-vs-40 case pins it, the repo has no older baseline.
		constexpr float RosterReferenceSeconds = 40.f;
		// The opening waves keep their authored pacing: 2,5 enemies/s easing to
		// 1,95/s by wave 5, which is the onboarding dip Brotato uses too. It
		// predates the clock change; only the ramp after wave 5 must not thin out.
	}

	float WaveDurationSeconds(int32 Wave, int32 MaxWave)
	{
		const int32 Last = FMath::Max(1, MaxWave);
		const int32 Index = FMath::Clamp(Wave, 1, Last);
		// The final wave of the 20-wave campaign holds the longest fight,
		// like Brotato's wave 20. A shorter proof slice always keeps the
		// regular cap so its observation window still fits.
		if (Last >= CampaignWaves && Index == Last)
		{
			return FinalWaveSeconds;
		}
		return FMath::Min(OpeningWaveSeconds + WaveGrowthSeconds * (Index - 1), RegularCapSeconds);
	}

	float ScheduledSpawnTime(int32 Ordinal, int32 Count, float Duration, int32 Wave)
	{
		if (Count <= 0 || Duration <= 0.f)
		{
			return 0.f;
		}

		// Give the opening telegraph enough time to read before the first group.
		const float First = FMath::Min(Duration, 1.f);
		if (Ordinal <= 0 || Count == 1)
		{
			return First;
		}

		// Keep the end of the wave active while still giving new arrivals time
		// to enter combat before the timed cleanup removes remaining enemies.
		const float TravelTime = FMath::Clamp(Duration * 0.10f, 2.f, 3.8f);
		const float Last = FMath::Max(First, Duration - TravelTime);
		if (Ordinal >= Count - 1)
		{
			return Last;
		}

		const float CampaignProgress = FMath::Clamp((static_cast<float>(Wave) - 1.f) / 19.f, 0.f, 1.f);
		const float DesiredShare = static_cast<float>(Ordinal) / (Count - 1);
		float PreviousTime = 0.f;
		float PreviousShare = 0.f;
		for (const FCadenceAnchor& Anchor : Anchors)
		{
			const float OfferedShare = FMath::Lerp(Anchor.EarlyReleasedFraction, Anchor.LateReleasedFraction, CampaignProgress);
			if (DesiredShare <= OfferedShare)
			{
				const float InSegment = (DesiredShare - PreviousShare) / (OfferedShare - PreviousShare);
				const float Time = FMath::Lerp(PreviousTime, Anchor.TimeFraction, InSegment);
				return FMath::Lerp(First, Last, Time);
			}
			PreviousTime = Anchor.TimeFraction;
			PreviousShare = OfferedShare;
		}
		return Last;
	}

	int32 StandardRosterPicks(int32 Wave, float DurationSeconds, int32 PlayerCount)
	{
		// Picks, not enemies: the director's pack rule turns a swarm or runner
		// pick into one or two arrivals, so the queue can be a little longer.
		const int32 WaveIndex = FMath::Clamp(Wave, 1, CampaignWaves);
		const int32 SoloCount = 43 + WaveIndex * 7;
		// Extra players gain a second starter weapon immediately. Feed the first
		// four waves more arrivals per teammate, then rejoin the regular ramp.
		const float OpeningPressure = 0.16f * FMath::Max(0, 5 - WaveIndex) / 4.f;
		const float PartyPressure = 1.f + (0.44f + OpeningPressure) * (FMath::Clamp(PlayerCount, 1, 4) - 1);
		// Short waves keep the roster they were tuned with; anything longer than
		// the reference window gets the count the old density needs. The duration
		// is clamped to the final wave, so the formula is bounded by itself and
		// needs no cap that could thin a late co-op wave out.
		const float ClockPressure = FMath::Max(1.f, FMath::Clamp(DurationSeconds, 0.f, FinalWaveSeconds) /
			RosterReferenceSeconds);
		return FMath::Max(1, FMath::RoundToInt(SoloCount * PartyPressure * ClockPressure));
	}

	float PartyHealthScale(int32 PlayerCount)
	{
		// One owner for the co-op health step: regular enemies and bosses use
		// the same party ramp, so a four-player finale is not easier than the
		// trash around it. Boss damage uses the same ramp through
		// BossDamageScale. ProofBossHp only substitutes boss HP; it does not
		// alter the damage ramp chosen by the boss spawn party.
		return 1.f + PartyHealthStep * (FMath::Clamp(PlayerCount, 1, 4) - 1);
	}

	float EnemyHealthScale(int32 Wave, int32 PlayerCount)
	{
		// Brotato-class endurance: health is linear in the wave (wave 1 is the
		// base), so a late arrival survives long enough to be fought instead of
		// popping the moment it enters the arena.
		const float CampaignPressure = HealthBase + HealthPerWave * (FMath::Clamp(Wave, 1, 20) - 1);
		return CampaignPressure * PartyHealthScale(PlayerCount);
	}

	float EnemyDamageScale(int32 Wave, int32 PlayerCount)
	{
		const int32 W = FMath::Clamp(Wave, 1, 20);
		const float CampaignPressure = DamageBase + DamagePerWave * (W - 1)
			+ LateDamagePerWave * FMath::Max(0, W - 5);
		// Give players one wave to learn the controls, then quickly raise pressure.
		// These values are playtest starting points, not device-playtest results.
		const float OpeningScale = Wave <= 1 ? OpeningDamageFactor
			: (Wave == 2 ? SecondWaveDamageFactor
				: (Wave == 3 ? ThirdWaveDamageFactor : (Wave == 4 ? FourthWaveDamageFactor : 1.f)));
		return CampaignPressure * (1.f + PartyDamageStep * (FMath::Clamp(PlayerCount, 1, 4) - 1)) * OpeningScale;
	}

	float EnemySpeedScale(int32 Wave)
	{
		// Regular enemies stay faster in the late game so hordes can catch a
		// kiting player; waves 1-5 keep their authored speeds.
		const int32 W = FMath::Clamp(Wave, 1, 20);
		return 1.f + EnemySpeedPerWave * static_cast<float>(FMath::Max(0, W - 5));
	}

	float VolleyDamage(float FlatDamage, float DamageScale)
	{
		// Shape, not balance: the flat base stays authored per enemy type, the
		// scale is the wave/party ramp that contact hits already use. Negative
		// or missing input must never heal the player.
		return FMath::Max(0.f, FlatDamage) * FMath::Max(0.f, DamageScale);
	}

	float BossHealthScale(float BaseScale, int32 PlayerCount)
	{
		// Bosses get the same party ramp as regular enemies; an explicit
		// -ws2bosshpscale still sets their base scale.
		return BaseScale * PartyHealthScale(PlayerCount);
	}

	float BossDamageScale(int32 PlayerCount)
	{
		// Boss damage follows boss HP exactly, not the slower regular-enemy
		// damage step: a four-player boss hits as hard as its larger health bar
		// demands. Boss phases and boss summons read this same owner.
		return PartyHealthScale(PlayerCount);
	}

	bool IsTimedWave(bool bBossWave, bool bBossSpawned)
	{
		return !(bBossWave && bBossSpawned);
	}

	int32 QueuePicks(int32 Wave, float DurationSeconds, int32 PlayerCount, bool bCadence, bool bBossWave)
	{
		if (bBossWave)
		{
			return BossAccompanimentPicks(Wave, PlayerCount);
		}
		return bCadence ? StandardRosterPicks(Wave, DurationSeconds, PlayerCount) : 10 + Wave * 7;
	}

	int32 BossWaveOrdinal(int32 Wave, int32 MaxWave, int32 BossCount)
	{
		// Shared campaign slots 5/10/15/20. Other proof slices keep last waves.
		const int32 Last = FMath::Max(1, MaxWave);
		const int32 Count = FMath::Clamp(BossCount, 0, Last);
		const int32 Index = FMath::Clamp(Wave, 1, Last);
		const bool bCampaign = Last == 20 || Last == 15 || Last == 10 || Last == 5;
		if (bCampaign)
		{
			for (int32 Slot = 0; Slot < UE_ARRAY_COUNT(BossWaves); ++Slot)
			{
				if (Index == BossWaves[Slot] && Slot < Count) return Slot;
			}
			return INDEX_NONE;
		}
		const int32 First = Last - Count + 1;
		return (Count > 0 && Index >= First) ? Index - First : INDEX_NONE;
	}

	bool IsBossWaveNumber(int32 Wave)
	{
		for (const int32 BossWave : BossWaves) if (Wave == BossWave) return true;
		return false;
	}

	int32 BossSlotCount(int32 MaxWave, bool bCampaignSlots)
	{
		if (!bCampaignSlots) return FMath::Max(1, MaxWave);
		int32 Count = 0;
		for (const int32 BossWave : BossWaves) if (BossWave <= MaxWave) ++Count;
		return FMath::Max(1, Count);
	}

	int32 BossSlotWave(int32 Slot)
	{
		return BossWaves[FMath::Clamp(Slot, 0, UE_ARRAY_COUNT(BossWaves) - 1)];
	}

	int32 BossAccompanimentPicks(int32 Wave, int32 PlayerCount)
	{
		const int32 W = FMath::Clamp(Wave, 1, 20);
		const int32 Base = W <= 5 ? 24 : (W <= 10 ? 36 : (W <= 15 ? 48 : 64));
		return Base + (FMath::Clamp(PlayerCount, 1, 4) - 1) * 10;
	}

	float BossWaveHealthScale(int32 Wave)
	{
		const int32 W = FMath::Clamp(Wave, 5, 20);
		if (W <= 10) return FMath::Lerp(0.62f, 1.0f, (W - 5) / 5.f);
		if (W <= 15) return FMath::Lerp(1.0f, 1.55f, (W - 10) / 5.f);
		return FMath::Lerp(1.55f, 2.25f, (W - 15) / 5.f);
	}

	float BossWaveDamageScale(int32 Wave)
	{
		const int32 W = FMath::Clamp(Wave, 5, 20);
		if (W <= 10) return FMath::Lerp(0.70f, 1.0f, (W - 5) / 5.f);
		if (W <= 15) return FMath::Lerp(1.0f, 1.25f, (W - 10) / 5.f);
		return FMath::Lerp(1.25f, 1.55f, (W - 15) / 5.f);
	}

	float BossWaveArmorBonus(int32 Wave)
	{
		const int32 W = FMath::Clamp(Wave, 5, 20);
		if (W <= 10) return FMath::Lerp(-3.f, 0.f, (W - 5) / 5.f);
		if (W <= 15) return FMath::Lerp(0.f, 4.f, (W - 10) / 5.f);
		return FMath::Lerp(4.f, 8.f, (W - 15) / 5.f);
	}

	float BossSlotHealthTarget(int32 Wave)
	{
		const int32 W = FMath::Clamp(Wave, 5, 20);
		if (W <= 10) return FMath::Lerp(3000.f, 6500.f, (W - 5) / 5.f);
		if (W <= 15) return FMath::Lerp(6500.f, 13000.f, (W - 10) / 5.f);
		return FMath::Lerp(13000.f, 24000.f, (W - 15) / 5.f);
	}

	float BossSlotDamageTarget(int32 Wave)
	{
		const int32 W = FMath::Clamp(Wave, 5, 20);
		if (W <= 10) return FMath::Lerp(20.f, 26.f, (W - 5) / 5.f);
		if (W <= 15) return FMath::Lerp(26.f, 32.f, (W - 10) / 5.f);
		return FMath::Lerp(32.f, 38.f, (W - 15) / 5.f);
	}

	float BossSlotArmorTarget(int32 Wave)
	{
		const int32 W = FMath::Clamp(Wave, 5, 20);
		if (W <= 10) return FMath::Lerp(8.f, 12.f, (W - 5) / 5.f);
		if (W <= 15) return FMath::Lerp(12.f, 16.f, (W - 10) / 5.f);
		return FMath::Lerp(16.f, 20.f, (W - 15) / 5.f);
	}

	float BossCharacterFactor(float BaseHp)
	{
		// Small identity factor only: sqrt around the 8000 HP reference,
		// clamped so character can never invert the slot order (max ratio
		// between bosses in one slot stays below 1.55, slot gap is >1.8).
		return FMath::Clamp(FMath::Sqrt(FMath::Max(1.f, BaseHp) / 8000.f), 0.85f, 1.30f);
	}

	float BossNormalizedHpScale(int32 Wave, float BaseHp)
	{
		return (BossSlotHealthTarget(Wave) * BossCharacterFactor(BaseHp)) / FMath::Max(1.f, BaseHp);
	}

	float BossNormalizedDamageScale(int32 Wave, float BaseDmg, int32 PlayerCount)
	{
		const float WaveScale = BossSlotDamageTarget(Wave) / FMath::Max(1.f, BaseDmg);
		return WaveScale * BossDamageScale(PlayerCount);
	}

	float BossEffectiveArmor(int32 Wave, float BaseArmor)
	{
		// Blend: half slot target, half character base. Keeps tanky bosses
		// tankier but the slot still dominates the order.
		return FMath::Max(0.f, 0.5f * BossSlotArmorTarget(Wave) + 0.5f * BaseArmor);
	}

	bool IsFinalBossWave(int32 Wave, int32 MaxWave)
	{
		return Wave >= FMath::Max(1, MaxWave) && IsBossWaveNumber(Wave);
	}

	int32 BeatSize(int32 /*Wave*/, int32 BeatIndex)
	{
		// Cap individual bursts at five to keep placement, warning replication,
		// and rendering bounded on Android even in the final waves.
		return 4 + (BeatIndex % 3 == 1 ? 1 : 0);
	}

	void RemoveReleasedFromQueue(TArray<int32>& Queue, TConstArrayView<int32> ReleasedIndices)
	{
		for (int32 Index = ReleasedIndices.Num() - 1; Index >= 0; --Index)
		{
			Queue.RemoveAt(ReleasedIndices[Index], 1, EAllowShrinking::No);
		}
	}

	FVector2D EntrancePoint(const FVector2D& Extent, int32 Side, double Depth, double Lateral)
	{
		switch (Side)
		{
		case 0: return FVector2D(Extent.X * 0.5 + Lateral, Depth);
		case 1: return FVector2D(Extent.X - Depth, Extent.Y * 0.5 + Lateral);
		case 2: return FVector2D(Extent.X * 0.5 + Lateral, Extent.Y - Depth);
		default: return FVector2D(Depth, Extent.Y * 0.5 + Lateral);
		}
	}
}
