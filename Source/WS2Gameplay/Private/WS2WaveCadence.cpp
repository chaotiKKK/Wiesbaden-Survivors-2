#include "WS2WaveCadence.h"



namespace WS2::WaveCadence

{

	namespace

	{

		// Every normal wave arrives in two or three pulses. The last pulse is
		// the largest and densest one and carries the melee block.
		constexpr float PulseShare2First = 0.38f;
		constexpr float PulseShare3First = 0.25f;
		constexpr float PulseShare3Second = 0.30f;
		// Final non-boss wave only: a slightly flatter closing block keeps the
		// field readable while the last pulse stays the largest and densest.
		constexpr float FinalPulseShare3First = 0.30f;
		constexpr float FinalPulseShare3Second = 0.32f;
		constexpr float PulsePauseMin = 1.25f;
		constexpr float PulsePauseMax = 3.5f;
		constexpr float PulsePauseDurationShare = 0.05f;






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

		// 2026-12-16 late-horde pass: light and mid enemies (base HP <= 100)

		// gain extra health from wave 13 on, where tier-3 weapons unlock. Heavy

		// single targets (tank, elite, juggernaut) keep the base curve so the

		// 30 s / 40 s pistol TTK guards stay intact.

		constexpr float HordeHealthBaseHpCap = 100.f;

		constexpr float HordeLateHealthStartWave = 12.f;

		constexpr float HordeLateHealthPerWave = 0.05f;

		// 2026-12-16 late surge: from wave 16 on, light and mid hordes gain

		// another +2.44 % HP per wave (wave 20: +12.2 %). Waves 1-15, heavy

		// single targets and the base curve stay unchanged, so early proofs and

		// the 30 s / 40 s pistol TTK guards keep their 1.1.32 values.

		constexpr float HordeLateSurgeStartWave = 15.f;

		constexpr float HordeLateSurgePerWave = 0.0244f;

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



	int32 PulseCountForWave(int32 Wave)
	{
		return Wave <= 2 ? 2 : 3;
	}

	int32 BuildPulseWindows(int32 Count, float DurationSeconds, int32 Wave, FPulseWindow Out[3], bool bBossWave)
	{
		if (Count <= 0 || !Out)
		{
			return 0;
		}
		const int32 PulseCount = FMath::Clamp(PulseCountForWave(Wave), 1, Count);
		int32 Boundary[4] = {0, Count, Count, Count};
		if (PulseCount == 2)
		{
			Boundary[1] = FMath::Clamp(FMath::RoundToInt(Count * PulseShare2First), 1, Count - 1);
		}
		else if (PulseCount == 3)
		{
			const bool bFinalNonBoss = Wave == CampaignWaves && !bBossWave;
			const float FirstShare = bFinalNonBoss ? FinalPulseShare3First : PulseShare3First;
			const float SecondShare = bFinalNonBoss ? FinalPulseShare3Second : PulseShare3Second;
			Boundary[1] = FMath::Clamp(FMath::RoundToInt(Count * FirstShare), 1, Count - 2);
			Boundary[2] = FMath::Clamp(FMath::RoundToInt(Count * (FirstShare + SecondShare)),
				Boundary[1] + 1, Count - 1);
		}
		const float First = FMath::Min(FMath::Max(DurationSeconds, 0.f), 1.f);
		const float TravelTime = FMath::Clamp(DurationSeconds * 0.10f, 2.f, 3.8f);
		const float Last = FMath::Max(First, DurationSeconds - TravelTime);
		const float Span = FMath::Max(0.f, Last - First);
		const float WantedPause = FMath::Clamp(DurationSeconds * PulsePauseDurationShare,
			PulsePauseMin, PulsePauseMax);
		const float Pause = PulseCount > 1 ? FMath::Min(WantedPause, Span / (PulseCount * 2.f)) : 0.f;
		const float Active = PulseCount > 0
			? FMath::Max(0.f, Span - Pause * (PulseCount - 1)) / PulseCount
			: 0.f;
		for (int32 PulseIndex = 0; PulseIndex < PulseCount; ++PulseIndex)
		{
			const float Start = First + PulseIndex * (Active + Pause);
			const float End = PulseIndex == PulseCount - 1 ? Last : Start + Active;
			Out[PulseIndex] = FPulseWindow{Boundary[PulseIndex],
				Boundary[PulseIndex + 1] - Boundary[PulseIndex], Start, End};
		}
		return PulseCount;
	}

	float ScheduledSpawnTime(int32 Ordinal, int32 Count, float Duration, int32 Wave, bool bBossWave)
	{
		if (Count <= 0 || Duration <= 0.f)
		{
			return 0.f;
		}
		const float First = FMath::Min(Duration, 1.f);
		if (Ordinal <= 0 || Count == 1)
		{
			return First;
		}
		FPulseWindow Windows[3];
		const int32 PulseCount = BuildPulseWindows(Count, Duration, Wave, Windows, bBossWave);
		const int32 Index = FMath::Clamp(Ordinal, 0, Count - 1);
		for (int32 PulseIndex = 0; PulseIndex < PulseCount; ++PulseIndex)
		{
			const FPulseWindow& Window = Windows[PulseIndex];
			if (Index < Window.FirstOrdinal + Window.Count)
			{
				const int32 LocalIndex = Index - Window.FirstOrdinal;
				const float Local = Window.Count > 1
					? static_cast<float>(LocalIndex) / static_cast<float>(Window.Count - 1)
					: 0.f;
				return FMath::Clamp(FMath::Lerp(Window.Start, Window.End, Local), 0.f, Duration);
			}
		}
		return Windows[PulseCount - 1].End;
	}

	bool IsMeleeBlockEnemy(const WS2::FEnemyDef& Def)
	{
		if (Def.bFly)
		{
			return false;
		}
		return Def.AI == TEXT("chase") || Def.AI == TEXT("exploder") || Def.AI == TEXT("charger") ||
			Def.AI == TEXT("leech") || Def.AI == TEXT("juggernaut") || Def.AI == TEXT("shielded");
	}

	void OrderQueueForPulses(TArray<int32>& Queue, int32 Wave, float DurationSeconds, const WS2::FDatabase& Db)
	{
		FPulseWindow Windows[3];
		const int32 PulseCount = BuildPulseWindows(Queue.Num(), DurationSeconds, Wave, Windows);
		if (PulseCount < 2)
		{
			return;
		}
		const FPulseWindow& Last = Windows[PulseCount - 1];
		if (Last.Count <= 0 || Last.FirstOrdinal <= 0)
		{
			return;
		}
		TArray<int32> Melee;
		TArray<int32> Other;
		Melee.Reserve(Queue.Num());
		Other.Reserve(Queue.Num());
		for (const int32 DefIndex : Queue)
		{
			if (Db.Enemies.IsValidIndex(DefIndex) && IsMeleeBlockEnemy(Db.EnemyByIndex(DefIndex)))
			{
				Melee.Add(DefIndex);
			}
			else
			{
				Other.Add(DefIndex);
			}
		}
		const int32 MeleeLast = FMath::Min(Melee.Num(), Last.Count);
		const int32 OtherLast = FMath::Min(Other.Num(), Last.Count - MeleeLast);
		const int32 EarlyMelee = Melee.Num() - MeleeLast;
		const int32 EarlyOther = Other.Num() - OtherLast;
		if (MeleeLast + OtherLast != Last.Count || EarlyMelee + EarlyOther != Last.FirstOrdinal)
		{
			return;
		}
		TArray<int32> Reordered;
		Reordered.Reserve(Queue.Num());
		int32 MeleeIndex = 0;
		int32 OtherIndex = 0;
		const int64 EarlyCount = Last.FirstOrdinal > 0 ? static_cast<int64>(Last.FirstOrdinal) : 1;
		for (int32 Slot = 0; Slot < Last.FirstOrdinal; ++Slot)
		{
			const bool bHaveMelee = MeleeIndex < EarlyMelee;
			const bool bHaveOther = OtherIndex < EarlyOther;
			const bool bTakeOther = bHaveOther && (!bHaveMelee ||
				static_cast<int64>(OtherIndex + 1) * EarlyCount <= static_cast<int64>(Slot + 1) * EarlyOther);
			if (bTakeOther)
			{
				Reordered.Add(Other[OtherIndex++]);
			}
			else if (bHaveMelee)
			{
				Reordered.Add(Melee[MeleeIndex++]);
			}
			else
			{
				return;
			}
		}
		for (int32 Index = 0; Index < MeleeLast; ++Index)
		{
			Reordered.Add(Melee[EarlyMelee + Index]);
		}
		for (int32 Index = 0; Index < OtherLast; ++Index)
		{
			Reordered.Add(Other[EarlyOther + Index]);
		}
		if (Reordered.Num() == Queue.Num())
		{
			Queue = MoveTemp(Reordered);
		}
	}

	int32 StandardRosterPicks(int32 Wave, float DurationSeconds, int32 PlayerCount)

	{

		// Picks, not enemies: the director's pack rule turns a horde pick into

		// a multi-arrival group. 2026-12-16 playtest: the opening waves doubled

		// the spawn count and killed every real run before wave 3. 2026-12-18

		// feedback: waves 1-4 still felt too dense and too few enemies died, so

		// the opening base drops from 16 to 8 picks (W1 16, W2 24, W3 32,

		// W4 40) while wave 5 and later keep the full horde ramp and the

		// weapons stay untouched. Packs still make these runs denser than the

		// old legacy queues.

		const int32 WaveIndex = FMath::Clamp(Wave, 1, CampaignWaves);

		const int32 SoloCount = (WaveIndex <= 4 ? 8 : 32) + WaveIndex * 8;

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



	float EnemyHealthScaleFor(float BaseHp, int32 Wave, int32 PlayerCount)

	{

		const float Scale = EnemyHealthScale(Wave, PlayerCount);

		if (BaseHp > HordeHealthBaseHpCap)

		{

			return Scale;

		}

		const float ClampedWave = static_cast<float>(FMath::Clamp(Wave, 1, 20));

		const float Late = 1.f + HordeLateHealthPerWave * FMath::Max(0.f, ClampedWave - HordeLateHealthStartWave);

		const float LateSurge = 1.f + HordeLateSurgePerWave * FMath::Max(0.f, ClampedWave - HordeLateSurgeStartWave);

		return Scale * Late * LateSurge;

	}



	bool IsLateHordeWave(int32 Wave)

	{

		return static_cast<float>(FMath::Clamp(Wave, 1, 20)) > HordeLateHealthStartWave;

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

		// 2026-12-16 horde pass: denser accompaniment (+17 %), same party step.

		const int32 Base = W <= 5 ? 28 : (W <= 10 ? 42 : (W <= 15 ? 56 : 75));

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



	int32 CatchUpBeatSize(int32 Wave, int32 BeatIndex)

	{

		// Behind-schedule pulses need about twice the regular beat throughput.

		// With the longer 0.42 s visibility lead the closing wave 16-19 pulse

		// needs groups up to ten to still finish before the horn; ten stays a

		// bounded group for placement, warnings and rendering.

		return FMath::Min(10, BeatSize(Wave, BeatIndex) + 6);

	}



	int32 RegularBeatsNeeded(int32 Wave, int32 FirstBeatIndex, int32 Count)

	{

		int32 Beats = 0;

		int32 Left = FMath::Max(0, Count);

		while (Left > 0 && Beats < 1024)

		{

			Left -= BeatSize(Wave, FirstBeatIndex + Beats);

			++Beats;

		}

		return Beats;

	}



	bool PulseNeedsCatchUp(int32 Wave, int32 FirstBeatIndex, int32 PulseRemaining, float PulseStart, float PulseEnd,

		float RegularLead, float MinSeparation)

	{

		if (PulseRemaining <= 0)

		{

			return false;

		}

		const int32 Beats = RegularBeatsNeeded(Wave, FirstBeatIndex, PulseRemaining);

		const float BeatGap = RegularLead + MinSeparation;

		const float LastRegularArrival = PulseStart + FMath::Max(0, Beats - 1) * BeatGap;

		return LastRegularArrival > PulseEnd + 0.001f;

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
