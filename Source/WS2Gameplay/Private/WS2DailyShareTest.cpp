#if WITH_DEV_AUTOMATION_TESTS
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "WS2DailyShare.h"
#include "WS2RunModes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2DailyShareTest, "WS2.Gameplay.RunModes.DailyShare",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2DailyShareTest::RunTest(const FString& Parameters)
{
	using namespace WS2DailyShare;
	using namespace WS2RunModes;

	const FDateTime Day(2026, 12, 18, 12, 0, 0);
	const FString DateKey = DailyDateKey(Day);
	const int32 Seed = DailySeedForDate(Day);
	TestEqual(TEXT("Daily score keeps a higher wave ahead of many kills"),
		DailyScore(4, 0) > DailyScore(3, 99999), true);
	TestEqual(TEXT("More kills improve the score within a wave"),
		DailyScore(4, 20) > DailyScore(4, 19), true);
	TestEqual(TEXT("Daily score is deterministic"), DailyScore(20, 512), 20 * 1000000 + 512 * 10);

	const FCard Own = MakeCard(DateKey, Seed, 20, 512, 8, 143);
	TestEqual(TEXT("Card score matches the run score"), Own.Score, DailyScore(20, 512));
	const FString Code = Format(Own);
	TestTrue(TEXT("Share code carries the format tag"), Code.StartsWith(TEXT("WS2-DAILY-1|")));
	TestTrue(TEXT("Share code contains date"), Code.Contains(TEXT("date=2026-12-18")));
	TestTrue(TEXT("Share code contains seed"), Code.Contains(FString::Printf(TEXT("seed=%d"), Seed)));
	TestTrue(TEXT("Share code contains score"), Code.Contains(TEXT("score=20005120")));
	TestTrue(TEXT("Share code contains wave"), Code.Contains(TEXT("wave=20")));
	TestTrue(TEXT("Share code contains kills"), Code.Contains(TEXT("kills=512")));
	TestTrue(TEXT("Share code contains level"), Code.Contains(TEXT("level=8")));
	TestTrue(TEXT("Share code contains materials"), Code.Contains(TEXT("materials=143")));

	const FParseResult Roundtrip = Parse(Code);
	TestTrue(TEXT("Generated code parses"), Roundtrip.bOk);
	TestEqual(TEXT("Parsed date matches"), Roundtrip.Card.DateKey, Own.DateKey);
	TestEqual(TEXT("Parsed seed matches"), Roundtrip.Card.Seed, Own.Seed);
	TestEqual(TEXT("Parsed score matches"), Roundtrip.Card.Score, Own.Score);
	TestEqual(TEXT("Parsed wave matches"), Roundtrip.Card.Wave, Own.Wave);
	TestEqual(TEXT("Parsed kills match"), Roundtrip.Card.Kills, Own.Kills);
	TestEqual(TEXT("Parsed level matches"), Roundtrip.Card.Level, Own.Level);
	TestEqual(TEXT("Parsed materials match"), Roundtrip.Card.Materials, Own.Materials);

	// Robust paste handling: surrounding chat text, spaces, reordered keys and case.
	const FString Noisy = FString::Printf(
		TEXT("  Meine Tageskarte: ws2-daily-1 | Punkte=%d | MATERIAL=%d | Welle=%d | datum=%s | Kills=%d | seed=%d | Level=%d  \r\nViel Glück!"),
		Own.Score, Own.Materials, Own.Wave, *DateKey, Own.Kills, Seed, Own.Level);
	const FParseResult NoisyParsed = Parse(Noisy);
	TestTrue(TEXT("Noisy pasted code parses"), NoisyParsed.bOk);
	if (NoisyParsed.bOk)
	{
		TestEqual(TEXT("Noisy parse keeps score"), NoisyParsed.Card.Score, Own.Score);
		TestEqual(TEXT("Noisy parse keeps wave"), NoisyParsed.Card.Wave, Own.Wave);
		TestEqual(TEXT("Noisy parse keeps kills"), NoisyParsed.Card.Kills, Own.Kills);
		TestEqual(TEXT("Noisy parse keeps materials"), NoisyParsed.Card.Materials, Own.Materials);
	}
	const FParseResult MissingMaterials = Parse(FString::Printf(
		TEXT("WS2-DAILY-1|date=%s|seed=%d|score=%d|wave=%d|kills=%d|level=%d"),
		*DateKey, Seed, Own.Score, Own.Wave, Own.Kills, Own.Level));
	TestTrue(TEXT("Optional materials default to zero"), MissingMaterials.bOk && MissingMaterials.Card.Materials == 0);

	const auto ExpectInvalid = [this](const TCHAR* Label, const FString& BadCode, const TCHAR* ExpectedErrorPart)
	{
		const FParseResult Result = Parse(BadCode);
		TestFalse(Label, Result.bOk);
		TestTrue(FString::Printf(TEXT("%s gives a readable reason"), Label),
			!Result.Error.IsEmpty() && Result.Error.Contains(ExpectedErrorPart));
	};
	ExpectInvalid(TEXT("Empty input"), TEXT("   "), TEXT("Format nicht erkannt"));
	ExpectInvalid(TEXT("Wrong prefix"), FString::Printf(TEXT("WS2-DAILY-2|date=%s|seed=%d|score=%d|wave=%d|kills=%d|level=1"), *DateKey, Seed, Own.Score, Own.Wave, Own.Kills), TEXT("Format nicht erkannt"));
	ExpectInvalid(TEXT("Missing field"), FString::Printf(TEXT("WS2-DAILY-1|date=%s|seed=%d|score=%d|wave=%d|kills=%d"), *DateKey, Seed, Own.Score, Own.Wave, Own.Kills), TEXT("fehlt"));
	ExpectInvalid(TEXT("Impossible date"), TEXT("WS2-DAILY-1|date=2026-02-30|seed=1|score=1000000|wave=1|kills=0|level=1"), TEXT("Datum"));
	ExpectInvalid(TEXT("Seed does not match date"), FString::Printf(TEXT("WS2-DAILY-1|date=%s|seed=%d|score=%d|wave=%d|kills=%d|level=1"), *DateKey, Seed + 1, Own.Score, Own.Wave, Own.Kills), TEXT("Seed"));
	ExpectInvalid(TEXT("Score does not match stats"), FString::Printf(TEXT("WS2-DAILY-1|date=%s|seed=%d|score=%d|wave=%d|kills=%d|level=1"), *DateKey, Seed, Own.Score + 1, Own.Wave, Own.Kills), TEXT("Punktzahl"));
	ExpectInvalid(TEXT("Non-numeric kills"), FString::Printf(TEXT("WS2-DAILY-1|date=%s|seed=%d|score=%d|wave=%d|kills=viele|level=1"), *DateKey, Seed, Own.Score, Own.Wave), TEXT("Kills"));
	ExpectInvalid(TEXT("Negative wave"), FString::Printf(TEXT("WS2-DAILY-1|date=%s|seed=%d|score=0|wave=-1|kills=0|level=1"), *DateKey, Seed), TEXT("Welle"));
	ExpectInvalid(TEXT("Garbage suffix"), FString::Printf(TEXT("WS2-DAILY-1|date=%s|seed=%d|score=%d|wave=%d|kills=%d|level=1|kaputt"), *DateKey, Seed, Own.Score, Own.Wave, Own.Kills), TEXT("Abschnitt"));

	FCard Friend = MakeCard(DateKey, Seed, 19, 400, 7, 90);
	TestTrue(TEXT("Own lead comparison"), CompareText(Friend, Own).Contains(TEXT("Du führst")));
	Friend = MakeCard(DateKey, Seed, 21, 700, 9, 200);
	const FString FriendLeads = CompareText(Friend, Own);
	TestTrue(TEXT("Friend lead comparison"), FriendLeads.Contains(TEXT("Freund führt")));
	TestTrue(TEXT("Comparison includes both formatted scores"),
		FriendLeads.Contains(FormatNumber(Own.Score)) && FriendLeads.Contains(FormatNumber(Friend.Score)));
	const FString Tie = CompareText(Own, Own);
	TestTrue(TEXT("Equal scores show a tie"), Tie.Contains(TEXT("Gleichstand")));
	const FString OtherDay = CompareText(MakeCard(TEXT("2026-12-17"), Seed, 5, 50, 3, 10), Own);
	TestTrue(TEXT("Different day refuses the comparison"), OtherDay.Contains(TEXT("Vergleich nicht möglich")));
	TestEqual(TEXT("German number grouping"), FormatNumber(20005120), FString(TEXT("20.005.120")));
	TestEqual(TEXT("Today/best line wording"), TodayBestLine(Own.Score, Own.Score + 1000), FString(TEXT("Heute: 20.005.120 / Bestwert: 20.006.120")));

	// Local daily best includes the score and resets on a new UTC day.
	FString BestDate = TEXT("2026-12-17");
	int32 BestWave = 12;
	int32 BestKills = 200;
	int32 BestScore = DailyScore(BestWave, BestKills);
	const FBestResultUpdate NewDayResult = UpdateDailyBestResult(DateKey, 1, 15, BestDate, BestWave, BestKills, BestScore);
	TestTrue(TEXT("New day resets best score and sets the new run"), NewDayResult.bNewDay && NewDayResult.bImproved);
	TestEqual(TEXT("New day date"), BestDate, DateKey);
	TestEqual(TEXT("New day wave"), BestWave, 1);
	TestEqual(TEXT("New day kills"), BestKills, 15);
	TestEqual(TEXT("New day score"), BestScore, DailyScore(1, 15));
	const FBestResultUpdate SameWaveMoreKills = UpdateDailyBestResult(DateKey, 1, 30, BestDate, BestWave, BestKills, BestScore);
	TestTrue(TEXT("Same wave with more kills improves"), SameWaveMoreKills.bImproved);
	TestEqual(TEXT("Score follows the improved best"), BestScore, DailyScore(1, 30));
	const FBestResultUpdate Worse = UpdateDailyBestResult(DateKey, 1, 20, BestDate, BestWave, BestKills, BestScore);
	TestFalse(TEXT("Worse run does not improve"), Worse.bImproved);
	TestEqual(TEXT("Worse run keeps the best score"), BestScore, DailyScore(1, 30));
	// Old profile migration: stored wave/kills, score still zero.
	FString LegacyKey = DateKey;
	int32 LegacyWave = 7;
	int32 LegacyKills = 120;
	int32 LegacyScore = 0;
	const FBestResultUpdate LegacyWorse = UpdateDailyBestResult(DateKey, 2, 10, LegacyKey, LegacyWave, LegacyKills, LegacyScore);
	TestFalse(TEXT("Legacy profile keeps its best wave"), LegacyWorse.bImproved);
	TestEqual(TEXT("Legacy best score is derived from stored wave/kills"), LegacyScore, DailyScore(7, 120));
	return true;
}
#endif
