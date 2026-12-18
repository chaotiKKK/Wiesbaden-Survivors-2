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
