#include "WS2WaveCadence.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Data.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WaveEntryTest, "WS2.Combat.WaveEntry.RimBeats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WaveEntryTest::RunTest(const FString& Parameters)
{
	using namespace WS2::WaveCadence;
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FEnemyDef* SwarmDef = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("swarm")) : nullptr;
	const WS2::FEnemyDef* FlyerDef = Db.FindEnemy(TEXT("flyer"));
	const WS2::FEnemyDef* RunnerDef = Db.FindEnemy(TEXT("runner"));
	const WS2::FEnemyDef* WalkerDef = Db.FindEnemy(TEXT("walker"));
	TestTrue(TEXT("Enemy pack sizes are authored in data, not ignored by the director"),
		SwarmDef && SwarmDef->Pack == 3 && FlyerDef && FlyerDef->Pack == 1
		&& RunnerDef && RunnerDef->Pack == 2 && WalkerDef && WalkerDef->Pack == 2);
	// The pre-change wave 9 reference: 106 picks over the old 40 s cap.
	constexpr int32 ReferencePicks = 106;
	constexpr float ReferenceSeconds = 40.f;

	// The clock closes every wave except a boss wave whose boss was spawned.
	TestTrue(TEXT("A regular wave is closed by its clock"), IsTimedWave(false, false));
	TestTrue(TEXT("A boss wave without its boss is closed by its clock"), IsTimedWave(true, false));
	TestTrue(TEXT("A non-boss wave ignores the boss flag"), IsTimedWave(false, true));
	TestFalse(TEXT("A boss wave with its boss ends on the boss"), IsTimedWave(true, true));

	TestEqual(TEXT("The director queues the standard picks through the cadence"),
		QueuePicks(9, 60.f, 1, true, false), 159);
	TestEqual(TEXT("Accelerated runs keep the legacy roster"), QueuePicks(9, 60.f, 1, false, false), 73);
	TestEqual(TEXT("Boss waves queue bounded accompaniment"), QueuePicks(9, 60.f, 1, true, true), 36);

	TestTrue(TEXT("Wave 1 is the gentler introduction"),
		EnemyDamageScale(1, 1) < EnemyDamageScale(2, 1) * 0.75f);
	TestTrue(TEXT("Wave 2 already carries the full campaign pressure"),
		EnemyDamageScale(2, 1) > EnemyDamageScale(1, 1) * 1.3f);
	TestEqual(TEXT("The opening roster stays at fifty on the short clock"), StandardRosterPicks(1, 20.f, 1), 50);
	TestTrue(TEXT("Two players face more arrivals before packs"), StandardRosterPicks(1, 20.f, 2) >= 70);
	TestEqual(TEXT("Two players attract eighty opening picks"), StandardRosterPicks(1, 20.f, 2), 80);
	TestEqual(TEXT("The additional co-op opening pressure fades by wave five"), StandardRosterPicks(5, 40.f, 2), 112);
	TestEqual(TEXT("Out-of-range inputs clamp to the full four-player final wave"),
		StandardRosterPicks(99, 999.f, 9), 955);
	TestEqual(TEXT("Proof slices keep their roster because their clock did not grow"),
		StandardRosterPicks(5, 40.f, 1), 78);

	// The roster follows the wave clock: the old formula was tuned against 40 s,
	// so a 60 s wave has to feed 1.5x the arrivals instead of stretching the
	// same crowd over the longer window.
	TestEqual(TEXT("The 60 s regular cap keeps the old per-second density"), StandardRosterPicks(9, 60.f, 1), 159);
	TestEqual(TEXT("The final queue feeds the old pick count over its full length"), StandardRosterPicks(20, 90.f, 1), 412);
	// Queue picks, not spawned enemies: the 320-alive cap and the warning lead
	// throttle real arrivals (the observed W20 run spawned 315, not 412).
	TestTrue(TEXT("The final queue keeps the old picks-per-second density"),
		StandardRosterPicks(20, 90.f, 1) / 90.f >= 183.f / 40.f - 0.01f);

	// No ramp wave may be emptier per second than the one before it, for any
	// player count and without a cap that would thin the four-player final wave
	// out. Waves 1-5 keep their authored opening dip (2,5 -> 1,95 enemies/s),
	// which predates the clock change and is what onboarding is tuned on.
	for (int32 Players = 1; Players <= 4; ++Players)
	{
		float PreviousDensity = 0.f;
		for (int32 LateWave = 5; LateWave <= 20; ++LateWave)
		{
			const float Duration = WaveDurationSeconds(LateWave, 20);
			const float Density = static_cast<float>(StandardRosterPicks(LateWave, Duration, Players)) / Duration;
			if (Density < PreviousDensity - 0.01f)
			{
				AddError(FString::Printf(TEXT("%d players, wave %d thins out: %.3f enemies/s after %.3f"),
					Players, LateWave, Density, PreviousDensity));
				return false;
			}
			PreviousDensity = Density;
		}
	}

	// And the beat tempo stays put: the extra arrivals are fed at the same
	// average spacing as the old 40 s wave instead of condensing into fewer beats.
	const auto MeanArrivalGap = [](int32 Count, float Duration, int32 Wave)
	{
		const float First = ScheduledSpawnTime(0, Count, Duration, Wave);
		const float Last = ScheduledSpawnTime(Count - 1, Count, Duration, Wave);
		return (Last - First) / FMath::Max(1, Count - 1);
	};
	TestTrue(TEXT("The longer clock keeps the old arrival tempo"),
		FMath::IsNearlyEqual(MeanArrivalGap(StandardRosterPicks(9, 60.f, 1), 60.f, 9),
			MeanArrivalGap(ReferencePicks, ReferenceSeconds, 9), 0.02f));

	// Spacing per enemy is not the whole story: a doubled beat size would keep it
	// and still halve the beats, so the beat tempo itself has to hold. The picks
	// are fed in groups of four or five, exactly as the director does.
	const auto BeatsIn = [](int32 Count)
	{
		int32 Beats = 0;
		while (Count > 0)
		{
			Count -= FMath::Min(BeatSize(0, Beats), Count);
			++Beats;
		}
		return Beats;
	};
	const float OldBeatTempo = ReferenceSeconds / BeatsIn(ReferencePicks);
	const float NewBeatTempo = 60.f / BeatsIn(StandardRosterPicks(9, 60.f, 1));
	TestTrue(TEXT("The longer clock keeps the beat tempo, not only the per-enemy spacing"),
		FMath::IsNearlyEqual(NewBeatTempo, OldBeatTempo, 0.1f));
	TestTrue(TEXT("Co-op and advancing waves both raise combat endurance"),
		EnemyHealthScale(5, 2) > EnemyHealthScale(5, 1) && EnemyHealthScale(5, 1) > EnemyHealthScale(1, 1));
	TestTrue(TEXT("The first-wave introduction uses the 0.6 playtest factor"),
		FMath::IsNearlyEqual(EnemyDamageScale(1, 1), 0.708f, 0.001f));
	TestTrue(TEXT("Wave 2 raises pressure using the 0.85 playtest factor"),
		FMath::IsNearlyEqual(EnemyDamageScale(2, 1), 1.0285f, 0.001f));
	TestTrue(TEXT("Wave 2 stays far above the opening introduction"),
		EnemyDamageScale(2, 1) > 1.25f * EnemyDamageScale(1, 1));
	TestTrue(TEXT("Wave 3 keeps more pressure than wave 2"),
		EnemyDamageScale(3, 1) > EnemyDamageScale(2, 1));
	TestTrue(TEXT("Wave 3 uses the late-third playtest factor"),
		FMath::IsNearlyEqual(EnemyDamageScale(3, 1), 1.24f * 0.835f, 0.001f));
	TestTrue(TEXT("Wave 4 uses the fourth-wave playtest factor"),
		FMath::IsNearlyEqual(EnemyDamageScale(4, 1), 1.27f * 0.82f, 0.001f));
	TestTrue(TEXT("Waves below one use the opening damage"),
		FMath::IsNearlyEqual(EnemyDamageScale(0, 1), EnemyDamageScale(1, 1), 0.001f));
	for (int32 Players = 1; Players <= 4; ++Players)
	{
		const float PartyScale = 1.f + 0.06f * (Players - 1);
		TestTrue(TEXT("Opening damage scales with party size"),
			FMath::IsNearlyEqual(EnemyDamageScale(1, Players), 0.708f * PartyScale, 0.001f));
		TestTrue(TEXT("Second wave scales with party size"),
			FMath::IsNearlyEqual(EnemyDamageScale(2, Players), 1.0285f * PartyScale, 0.001f));
		for (int32 Wave = 3; Wave <= 20; ++Wave)
		{
			const float EarlyFactor = Wave == 3 ? 0.835f : (Wave == 4 ? 0.82f : 1.f);
			const float Expected = (1.18f + 0.03f * (Wave - 1)
				+ 0.025f * FMath::Max(0, Wave - 5)) * EarlyFactor * PartyScale;
			TestTrue(TEXT("Later waves retain the campaign curve"),
				FMath::IsNearlyEqual(EnemyDamageScale(Wave, Players), Expected, 0.001f));
		}
	}
	TestEqual(TEXT("The opening wave runs twenty seconds"), WaveDurationSeconds(1, 20), 20.f);
	TestEqual(TEXT("Wave eight runs fifty-five seconds"), WaveDurationSeconds(8, 20), 55.f);
	TestEqual(TEXT("The regular clock caps at sixty seconds"), WaveDurationSeconds(9, 20), 60.f);
	TestEqual(TEXT("Late regular waves keep the sixty-second cap"), WaveDurationSeconds(19, 20), 60.f);
	TestEqual(TEXT("The final window of a full campaign is ninety seconds"), WaveDurationSeconds(20, 20), 90.f);
	TestEqual(TEXT("A short proof slice keeps a shorter clock"), WaveDurationSeconds(5, 5), 40.f);
	TestEqual(TEXT("A nine-wave proof slice stays under the regular cap"), WaveDurationSeconds(9, 9), 60.f);
	// 2026-12-15 balance pass: wave 20 health scale is 6.24; pin the curve
	// so future weapon or spawn changes cannot silently drift from it.
	TestTrue(TEXT("Late arrivals survive much longer than the opening"), EnemyHealthScale(20, 1) >= 6.2f);
	TestTrue(TEXT("The measured pass caps the final health scale"), EnemyHealthScale(20, 1) <= 6.3f);
	TestTrue(TEXT("Late hits hurt more than opening hits"), EnemyDamageScale(20, 1) >= 2.10f);
	TestTrue(TEXT("Late hits stay under the single-burst guard"), EnemyDamageScale(20, 1) <= 2.133f);
	TestTrue(TEXT("Enemy speed is unchanged through wave 5"), FMath::IsNearlyEqual(EnemySpeedScale(5), 1.f, 0.001f));
	TestTrue(TEXT("Late arrivals close the gap to a kiting player"),
		FMath::IsNearlyEqual(EnemySpeedScale(20), 1.30f, 0.001f));
	TestTrue(TEXT("Co-op and advancing waves both raise incoming damage"),
		EnemyDamageScale(5, 2) > EnemyDamageScale(5, 1) && EnemyDamageScale(5, 1) > EnemyDamageScale(1, 1));
	TestTrue(TEXT("Party health rises for co-op"), PartyHealthScale(4) > PartyHealthScale(1));
	TestTrue(TEXT("Four-player party health uses the 1.27 ramp"),
		FMath::IsNearlyEqual(PartyHealthScale(4), 1.27f, 0.001f));
	TestTrue(TEXT("Bosses use the same co-op ramp"),
		FMath::IsNearlyEqual(BossHealthScale(1.f, 4), 1.27f, 0.001f));
	TestTrue(TEXT("An explicit boss scale still stacks with the party ramp"),
		FMath::IsNearlyEqual(BossHealthScale(0.5f, 4), 0.635f, 0.001f));
	TestTrue(TEXT("Boss damage uses the boss-health party ramp for one, two and four players"),
		FMath::IsNearlyEqual(BossDamageScale(1), 1.f, 0.001f) &&
		FMath::IsNearlyEqual(BossDamageScale(2), 1.09f, 0.001f) &&
		FMath::IsNearlyEqual(BossDamageScale(4), 1.27f, 0.001f));
	TestTrue(TEXT("Boss damage and boss HP share exactly one co-op ramp"),
		FMath::IsNearlyEqual(BossDamageScale(4), BossHealthScale(1.f, 4), 0.001f));

	// Shared slots 5/10/15/20 for campaign runs; other proof slices keep last-wave.
	TestEqual(TEXT("Slot 0 on wave 5"), BossWaveOrdinal(5, 20, 4), 0);
	TestEqual(TEXT("Slot 1 on wave 10"), BossWaveOrdinal(10, 20, 4), 1);
	TestEqual(TEXT("Slot 2 on wave 15"), BossWaveOrdinal(15, 20, 4), 2);
	TestEqual(TEXT("Slot 3 finale on wave 20"), BossWaveOrdinal(20, 20, 4), 3);
	TestTrue(TEXT("Wave 4 is regular"), BossWaveOrdinal(4, 20, 4) == INDEX_NONE);
	TestTrue(TEXT("Wave 6 is regular"), BossWaveOrdinal(6, 20, 4) == INDEX_NONE);
	TestTrue(TEXT("Wave 19 is regular"), BossWaveOrdinal(19, 20, 4) == INDEX_NONE);
	TestEqual(TEXT("One boss only takes wave 5 in campaign"), BossWaveOrdinal(5, 20, 1), 0);
	TestTrue(TEXT("One boss leaves waves 10/15/20 regular"), BossWaveOrdinal(10,20,1)==INDEX_NONE && BossWaveOrdinal(20,20,1)==INDEX_NONE);
	TestEqual(TEXT("Five-wave slice ends on slot 0"), BossWaveOrdinal(5, 5, 1), 0);
	TestEqual(TEXT("Nine-wave proof slice ends on its boss"), BossWaveOrdinal(9, 9, 1), 0);
	TestTrue(TEXT("No bosses means no boss wave"), BossWaveOrdinal(20,20,0)==INDEX_NONE);
	TestTrue(TEXT("Boss slots are exactly 5/10/15/20"), IsBossWaveNumber(5)&&IsBossWaveNumber(10)&&IsBossWaveNumber(15)&&IsBossWaveNumber(20)&&!IsBossWaveNumber(4)&&!IsBossWaveNumber(19));
	TestTrue(TEXT("Final boss wave is wave 20"), IsFinalBossWave(20,20)&&!IsFinalBossWave(15,20));
	TestTrue(TEXT("Accompaniment is bounded and grows"), BossAccompanimentPicks(5,1)==24 && BossAccompanimentPicks(20,1)==64 && BossAccompanimentPicks(20,4)==94 && BossAccompanimentPicks(5,1) < StandardRosterPicks(5,40.f,1));
	TestEqual(TEXT("Boss wave queue uses accompaniment"), QueuePicks(5,40.f,1,true,true), 24);
	TestTrue(TEXT("Boss scaling rises to finale"), BossWaveHealthScale(5)<BossWaveHealthScale(10) && BossWaveHealthScale(10)<BossWaveHealthScale(15) && BossWaveHealthScale(15)<BossWaveHealthScale(20));
	TestTrue(TEXT("Boss wave scales are anchored"), FMath::IsNearlyEqual(BossWaveHealthScale(5),0.62f,0.001f) && FMath::IsNearlyEqual(BossWaveHealthScale(20),2.25f,0.001f) && FMath::IsNearlyEqual(BossWaveDamageScale(20),1.55f,0.001f));
	TestTrue(TEXT("Boss armor rises to finale"), BossWaveArmorBonus(5)<0.f && BossWaveArmorBonus(20)>BossWaveArmorBonus(15));
	TestTrue(TEXT("Slot count for full run is 4"), BossSlotCount(20,true)==4 && BossSlotWave(3)==20);
	// Normalized slots: every boss in a slot lands near the slot target, and
	// consecutive slots rise even with the strongest character factor gap.
	{
		const float Bases[] = {2600.f, 3400.f, 5400.f, 5700.f, 9500.f, 11000.f, 22000.f, 27000.f};
		const int32 Slots[] = {5, 10, 15, 20};
		float PrevMin = 0.f;
		for (int32 S = 0; S < 4; ++S)
		{
			float SlotMin = 1e9f, SlotMax = 0.f;
			for (float Base : Bases)
			{
				const float Eff = Base * BossNormalizedHpScale(Slots[S], Base);
				SlotMin = FMath::Min(SlotMin, Eff); SlotMax = FMath::Max(SlotMax, Eff);
				TestTrue(TEXT("Normalized HP stays inside slot band"), Eff >= BossSlotHealthTarget(Slots[S]) * 0.84f && Eff <= BossSlotHealthTarget(Slots[S]) * 1.31f);
			}
			TestTrue(TEXT("Slot band cannot invert the next slot"), SlotMax < PrevMin * 10.f || S == 0);
			if (S > 0) TestTrue(TEXT("Slot minimum rises to the finale"), SlotMin > PrevMin);
			PrevMin = SlotMin;
		}
		TestTrue(TEXT("Slot targets rise"), BossSlotHealthTarget(5) < BossSlotHealthTarget(10) && BossSlotHealthTarget(10) < BossSlotHealthTarget(15) && BossSlotHealthTarget(15) < BossSlotHealthTarget(20));
		TestTrue(TEXT("Damage targets rise"), BossSlotDamageTarget(5) < BossSlotDamageTarget(10) && BossSlotDamageTarget(20) > BossSlotDamageTarget(15));
		TestTrue(TEXT("Armor targets rise"), BossSlotArmorTarget(5) < BossSlotArmorTarget(20));
		TestTrue(TEXT("Effective armor blends slot and base"), BossEffectiveArmor(20, 22.f) > BossEffectiveArmor(5, 10.f));
		TestTrue(TEXT("Normalized damage includes party ramp"), FMath::IsNearlyEqual(BossNormalizedDamageScale(20, 34.f, 4), (38.f / 34.f) * 1.27f, 0.001f));
		TestTrue(TEXT("Strong boss is damped in early slot"), 27000.f * BossNormalizedHpScale(5, 27000.f) < 4000.f);
		TestTrue(TEXT("Weak boss is lifted in finale"), 2600.f * BossNormalizedHpScale(20, 2600.f) > 20000.f);
	}
	const FVector2D Extent(1900.0, 1500.0);
	const double Depth = 100.0;
	const double Lateral = 60.0;
	TestTrue(TEXT("North gate uses the near Y rim and its X offset"),
		EntrancePoint(Extent, 0, Depth, Lateral).Equals(FVector2D(1010.0, 100.0)));
	TestTrue(TEXT("East gate uses the far X rim and its Y offset"),
		EntrancePoint(Extent, 1, Depth, Lateral).Equals(FVector2D(1800.0, 810.0)));
	TestTrue(TEXT("South gate uses the far Y rim and its X offset"),
		EntrancePoint(Extent, 2, Depth, Lateral).Equals(FVector2D(1010.0, 1400.0)));
	TestTrue(TEXT("West gate uses the near X rim and its Y offset"),
		EntrancePoint(Extent, 3, Depth, Lateral).Equals(FVector2D(100.0, 810.0)));
	TestEqual(TEXT("Opening wave starts with a group of four"), BeatSize(1, 0), 4);
	TestEqual(TEXT("Alternate beats on the opening wave use five"), BeatSize(1, 1), 5);
	TestEqual(TEXT("Final timed waves open with four"), BeatSize(19, 0), 4);
	TestEqual(TEXT("Final timed waves support up to five at an entry"), BeatSize(19, 1), 5);
	TestEqual(TEXT("Empty queues have no scheduled time"), ScheduledSpawnTime(0, 0, 20.f, 1), 0.f);
	TestEqual(TEXT("Zero-length waves have no scheduled time"), ScheduledSpawnTime(0, 26, 0.f, 1), 0.f);
	TestTrue(TEXT("Opening arrival happens about one second in"),
		FMath::IsNearlyEqual(ScheduledSpawnTime(0, 26, 20.f, 1), 1.f));
	const float Final = ScheduledSpawnTime(25, 26, 20.f, 1);
	TestTrue(TEXT("Final arrival sustains pressure but leaves time for its warning"), Final >= 18.f && Final <= 19.36f);
	TArray<int32> Queue = {12, 14, 14, 20, 33, 40};
	const TArray<int32> Released = {0, 3};
	RemoveReleasedFromQueue(Queue, Released);
	TestTrue(TEXT("release leaves blocked entries and later entries in order, even with repeated enemy types"),
		Queue == TArray<int32>{14, 14, 33, 40});
	for (const float Duration : {1.f, 20.f, 45.f})
	{
		for (const int32 Wave : {1, 8, 19})
		{
			for (const int32 Count : {1, 2, 26, 120})
			{
				float Previous = 0.f;
				for (int32 Ordinal = 0; Ordinal < Count; ++Ordinal)
				{
					const float Time = ScheduledSpawnTime(Ordinal, Count, Duration, Wave);
					if (Time < Previous || Time < 0.f || Time > Duration)
					{
						AddError(FString::Printf(TEXT("Unordered or out-of-bounds spawn: wave=%d count=%d ordinal=%d"), Wave, Count, Ordinal));
						return false;
					}
					Previous = Time;
				}
			}
		}
	}
	return true;
}
#endif
