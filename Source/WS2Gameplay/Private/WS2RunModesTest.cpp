#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "WS2Crowd.h"
#include "WS2RunModes.h"
#include "WS2RunState.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2RunModesDailySeedTest, "WS2.Gameplay.RunModes.DailySeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2RunModesDailySeedTest::RunTest(const FString& Parameters)
{
	using namespace WS2RunModes;
	const FDateTime DayOne(2026, 12, 18, 12, 0, 0);
	const FDateTime SameDayLater(2026, 12, 18, 23, 59, 59);
	const FDateTime NextDay(2026, 12, 19, 0, 0, 0);
	const int32 FirstSeed = DailySeedForDate(DayOne);
	TestEqual(TEXT("Daily date key is the UTC calendar date"), DailyDateKey(DayOne), FString(TEXT("2026-12-18")));
	TestEqual(TEXT("Same UTC date gives the same seed"), DailySeedForDate(SameDayLater), FirstSeed);
	TestTrue(TEXT("Next day gives a different seed"), DailySeedForDate(NextDay) != FirstSeed);
	TestTrue(TEXT("Daily seed is positive"), FirstSeed > 0);
	TestTrue(TEXT("Daily seed fits the replicated 31-bit field"), FirstSeed <= 0x7fffffff);
	TestEqual(TEXT("Endless ceiling is 999 waves"), EndlessMaxWaves, static_cast<int32>(999));
	TestTrue(TEXT("Mode option parses endless"), ParseModeOption(TEXT("Endless")) == EWS2RunMode::Endless);
	TestTrue(TEXT("Mode option parses daily"), ParseModeOption(TEXT("daily")) == EWS2RunMode::Daily);
	TestTrue(TEXT("Unknown mode option stays standard"), ParseModeOption(TEXT("other")) == EWS2RunMode::Standard);
	TestEqual(TEXT("Endless label is readable"), ModeLabel(EWS2RunMode::Endless), FString(TEXT("ENDLOSMODUS")));
	TestEqual(TEXT("Charge warning label is readable"), BossWarningLabel(FName(TEXT("chargeSide")), EWS2BossWarningStyle::Charge),
		FString(TEXT("VORSTOSS")));
	TestEqual(TEXT("Stone rain label is readable"), BossWarningLabel(FName(TEXT("stoneRain")), EWS2BossWarningStyle::Scatter),
		FString(TEXT("STEINREGEN")));
	TestEqual(TEXT("Geyser label is readable"), BossWarningLabel(FName(TEXT("geysers")), EWS2BossWarningStyle::Ring),
		FString(TEXT("GEYSIRE")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2RunModesLocalBestTest, "WS2.Gameplay.RunModes.LocalBest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2RunModesLocalBestTest::RunTest(const FString& Parameters)
{
	using namespace WS2RunModes;
	int32 BestWave = 3;
	int32 BestKills = 50;
	TestFalse(TEXT("Lower wave keeps the stored best"), UpdateBestResult(2, 999, BestWave, BestKills).bImproved);
	TestEqual(TEXT("Lower wave leaves best wave unchanged"), BestWave, static_cast<int32>(3));
	TestEqual(TEXT("Lower wave leaves best kills unchanged"), BestKills, static_cast<int32>(50));
	TestFalse(TEXT("Equal wave with fewer kills keeps the best"), UpdateBestResult(3, 49, BestWave, BestKills).bImproved);
	TestTrue(TEXT("Equal wave with more kills improves the best"), UpdateBestResult(3, 70, BestWave, BestKills).bImproved);
	TestEqual(TEXT("Equal wave keeps the wave"), BestWave, static_cast<int32>(3));
	TestEqual(TEXT("Equal wave stores the higher kill count"), BestKills, static_cast<int32>(70));
	TestTrue(TEXT("Higher wave improves even with fewer kills"), UpdateBestResult(5, 10, BestWave, BestKills).bImproved);
	TestEqual(TEXT("Higher wave replaces the best wave"), BestWave, static_cast<int32>(5));
	TestEqual(TEXT("Higher wave stores its kill count"), BestKills, static_cast<int32>(10));

	FString DailyDateKey = TEXT("2026-12-17");
	int32 DailyBestWave = 12;
	int32 DailyBestKills = 200;
	const FBestResultUpdate NewDay = UpdateDailyBestResult(TEXT("2026-12-18"), 1, 15, DailyDateKey, DailyBestWave, DailyBestKills);
	TestTrue(TEXT("A new UTC day resets the daily best"), NewDay.bNewDay && NewDay.bImproved);
	TestEqual(TEXT("Daily date key follows the new day"), DailyDateKey, FString(TEXT("2026-12-18")));
	TestEqual(TEXT("Daily best wave restarts on a new day"), DailyBestWave, static_cast<int32>(1));
	TestEqual(TEXT("Daily best kills restart on a new day"), DailyBestKills, static_cast<int32>(15));
	const FBestResultUpdate SameDay = UpdateDailyBestResult(TEXT("2026-12-18"), 4, 30, DailyDateKey, DailyBestWave, DailyBestKills);
	TestTrue(TEXT("Same day keeps improving the daily best"), SameDay.bImproved && !SameDay.bNewDay);
	TestEqual(TEXT("Same day updates the daily best wave"), DailyBestWave, static_cast<int32>(4));
	const FBestResultUpdate WorseSameDay = UpdateDailyBestResult(TEXT("2026-12-18"), 2, 90, DailyDateKey, DailyBestWave, DailyBestKills);
	TestFalse(TEXT("Same day with lower wave keeps the daily best"), WorseSameDay.bImproved || WorseSameDay.bNewDay);
	TestEqual(TEXT("Daily best wave stays at the higher result"), DailyBestWave, static_cast<int32>(4));
	TestEqual(TEXT("Daily best kills stay with the best wave"), DailyBestKills, static_cast<int32>(30));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2DamageNumberBundleTest, "WS2.Combat.DamageNumbers.Bundle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2DamageNumberBundleTest::RunTest(const FString& Parameters)
{
	AWS2Crowd::FDamageNumber Existing;
	Existing.WorldLocation = FVector(100.0, 100.0, 0.0);
	Existing.Amount = 12.f;
	Existing.StartedAt = 10.0;
	Existing.bCrit = false;
	Existing.Hits = 1;
	TestTrue(TEXT("Nearby hit inside the merge window bundles"),
		AWS2Crowd::ShouldMergeDamageNumber(Existing, FVector(140.0, 100.0, 0.0), false, 10.2));
	TestFalse(TEXT("A crit never merges into a normal number"),
		AWS2Crowd::ShouldMergeDamageNumber(Existing, FVector(110.0, 100.0, 0.0), true, 10.05));
	TestFalse(TEXT("A far hit starts a separate number"),
		AWS2Crowd::ShouldMergeDamageNumber(Existing, FVector(300.0, 100.0, 0.0), false, 10.05));
	TestFalse(TEXT("A stale number is not reopened"),
		AWS2Crowd::ShouldMergeDamageNumber(Existing, FVector(110.0, 100.0, 0.0), false, 10.5));
	TestFalse(TEXT("A timestamp before the number start never merges"),
		AWS2Crowd::ShouldMergeDamageNumber(Existing, FVector(110.0, 100.0, 0.0), false, 9.9));
	return true;
}

#endif
