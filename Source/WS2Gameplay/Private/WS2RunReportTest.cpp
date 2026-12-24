#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WS2RunReport.h"

namespace
{
	FWS2RunReportData MakeReportFixture(EWS2RunMode Mode, EWS2RunOutcome Outcome)
	{
		FWS2RunReportData Report;
		Report.RunMode = Mode;
		Report.Outcome = Outcome;
		Report.ArenaId = TEXT("warmerdamm");
		Report.ArenaName = TEXT("Warmer Damm");
		Report.HeroName = TEXT("Leonidas");
		Report.Wave = 20;
		Report.WaveTarget = 20;
		Report.WavesCleared = 20;
		Report.DurationSeconds = 192.2;
		Report.Kills = 145;
		Report.Level = 7;
		Report.Weapons.Add({ TEXT("pistol"), TEXT("Dienstpistole"), 1234.4 });
		Report.Weapons.Add({ TEXT("giftblick"), TEXT("Giftblick"), 800.0 });
		Report.Purchases.Add({ TEXT("Dienstpistole"), TEXT("weapon"), 2, 45, 2 });
		Report.Purchases.Add({ TEXT("Giftflasche"), TEXT("item"), 0, 30, 4 });
		Report.Fusions.Add({ TEXT("Giftblick"), TEXT("Dienstpistole + Giftflasche") });
		Report.Rerolls = 1;
		Report.MaterialsStart = 46;
		Report.MaterialsEarned = 120;
		Report.MaterialsSpent = 75;
		Report.MaterialsRefunded = 10;
		Report.MaterialsEnd = 101;
		Report.ProfileLevelBefore = 1;
		Report.ProfileLevelAfter = 2;
		Report.BestWaveBefore = 4;
		Report.BestWaveAfter = 20;
		Report.MasteryXpGain = 150;
		Report.bNewBest = true;
		Report.Medal = 1;
		Report.bProfileApplied = true;
		Report.UnlockedArenas = TEXT("Warmer Damm");
		return Report;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2RunReportFormattingTest, "WS2.RunReport.Formatting",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2RunReportFormattingTest::RunTest(const FString&)
{
	// Standard victory: all values, both weapons and the full profile delta.
	{
		const FWS2RunReportData Report = MakeReportFixture(EWS2RunMode::Standard, EWS2RunOutcome::Victory);
		const FString Text = WS2RunReport::FormatText(Report);
		TestTrue(TEXT("victory report names the mode"), Text.Contains(TEXT("Modus: Standard")));
		TestTrue(TEXT("victory report names the arena"), Text.Contains(TEXT("Arena: Warmer Damm")));
		TestTrue(TEXT("victory report names the hero"), Text.Contains(TEXT("Held: Leonidas")));
		TestTrue(TEXT("victory report names the outcome"), Text.Contains(TEXT("Ergebnis: Sieg")));
		TestTrue(TEXT("victory report shows wave and goal"), Text.Contains(TEXT("Welle: 20/20 (20 geschafft)")));
		TestTrue(TEXT("victory report formats duration"), Text.Contains(TEXT("Dauer: 03:12")));
		TestTrue(TEXT("victory report shows kills"), Text.Contains(TEXT("Kills: 145")));
		TestTrue(TEXT("victory report has no death cause"), Text.Contains(TEXT("Todesursache: —")));
		TestTrue(TEXT("victory report lists the first weapon"), Text.Contains(TEXT("  Dienstpistole: 1234")));
		TestTrue(TEXT("victory report lists all weapons, not only the best"), Text.Contains(TEXT("  Giftblick: 800")));
		TestTrue(TEXT("victory report lists purchases"), Text.Contains(TEXT("Käufe (2):"))
			&& Text.Contains(TEXT("1. Dienstpistole T2 · 45 Material · Welle 2"))
			&& Text.Contains(TEXT("2. Giftflasche · 30 Material · Welle 4")));
		TestTrue(TEXT("victory report lists fusion details"), Text.Contains(TEXT("- Giftblick (Dienstpistole + Giftflasche)")));
		TestTrue(TEXT("victory report shows the material balance"),
			Text.Contains(TEXT("Start: 46")) && Text.Contains(TEXT("Verdient: +120"))
			&& Text.Contains(TEXT("Ausgegeben: -75")) && Text.Contains(TEXT("Erstattet: +10"))
			&& Text.Contains(TEXT("Übrig: 101")));
		TestTrue(TEXT("victory report shows profile growth"),
			Text.Contains(TEXT("Profil-Level: 1 -> 2")) && Text.Contains(TEXT("Bestwelle: 4 -> 20"))
			&& Text.Contains(TEXT("Meisterschaft: +150 XP")) && Text.Contains(TEXT("Neue Bestwelle: ja"))
			&& Text.Contains(TEXT("Medaille: 1")) && Text.Contains(TEXT("Neu freigeschaltet: Warmer Damm")));

		const FString Summary = WS2RunReport::BuildSummary(Report);
		TestTrue(TEXT("summary is compact"), Summary.Contains(TEXT("Bericht · Sieg · Standard · Warmer Damm · Leonidas"))
			&& Summary.Contains(TEXT("Welle 20/20")) && Summary.Contains(TEXT("03:12"))
			&& Summary.Contains(TEXT("145 Kills")) && Summary.Contains(TEXT("Tod: —")));
		TestTrue(TEXT("summary lists all weapon damage"),
			Summary.Contains(TEXT("Schaden: Dienstpistole 1234, Giftblick 800")));
		TestTrue(TEXT("summary counts purchases and fusions"), Summary.Contains(TEXT("Käufe: 2 · Fusionen: 1")));
		TestTrue(TEXT("summary shows the material balance"),
			Summary.Contains(TEXT("Material: 46 +120 -75 +10 = 101")));
		TestTrue(TEXT("summary shows profile growth"),
			Summary.Contains(TEXT("Profil: 1→2 · +150 XP · Bestwelle 4→20 · Medaille 1")));
		TestFalse(TEXT("summary stays one paragraph"), Summary.Contains(TEXT("\n")));
	}

	// Defeat with special characters and newlines, plus empty lists.
	{
		FWS2RunReportData Report;
		Report.RunMode = EWS2RunMode::Standard;
		Report.Outcome = EWS2RunOutcome::Defeat;
		Report.ArenaName = TEXT("Kurpark <Süd>\nHalle");
		Report.HeroName = TEXT("Leonidas & \"Co\"\tTest");
		Report.Wave = 8;
		Report.WaveTarget = 20;
		Report.WavesCleared = 5;
		Report.DurationSeconds = 65.0;
		Report.Kills = 37;
		Report.Level = 3;
		Report.DeathCause = TEXT("Brut <Kontakt>\nSchaden & \"Test\"");
		Report.DeathTip = TEXT("Weg\tbleiben");
		const FString Text = WS2RunReport::FormatText(Report);
		TestTrue(TEXT("defeat names the outcome"), Text.Contains(TEXT("Ergebnis: Niederlage")));
		TestTrue(TEXT("special characters are preserved"), Text.Contains(TEXT("Kurpark <Süd> Halle"))
			&& Text.Contains(TEXT("Leonidas & \"Co\" Test"))
			&& Text.Contains(TEXT("Brut <Kontakt> Schaden & \"Test\"")));
		TestTrue(TEXT("line breaks and tabs are cleaned from one-line fields"),
			Text.Contains(TEXT("Arena: Kurpark <Süd> Halle\n")) && Text.Contains(TEXT("Held: Leonidas & \"Co\" Test\n"))
			&& Text.Contains(TEXT("Todesursache: Brut <Kontakt> Schaden & \"Test\"\n"))
			&& Text.Contains(TEXT("Todeshinweis: Weg bleiben\n")));
		TestTrue(TEXT("empty weapons get a clean fallback"), Text.Contains(TEXT("(keine Waffenschäden erfasst)")));
		TestTrue(TEXT("empty purchases get a clean fallback"), Text.Contains(TEXT("(keine Käufe)")));
		TestTrue(TEXT("empty fusions get a clean fallback"), Text.Contains(TEXT("(keine Fusionen)")));
		TestTrue(TEXT("uncommitted profile has a clean fallback"), Text.Contains(TEXT("nicht aktualisiert")));
		const FString Summary = WS2RunReport::BuildSummary(Report);
		TestTrue(TEXT("defeat summary preserves special characters and empty fallbacks"),
			Summary.Contains(TEXT("Bericht · Niederlage · Standard"))
			&& Summary.Contains(TEXT("Tod: Brut <Kontakt> Schaden & \"Test\""))
			&& Summary.Contains(TEXT("Schaden: —"))
			&& Summary.Contains(TEXT("Käufe: 0 · Fusionen: 0")));
	}

	// Empty values fall back without leaving gaps.
	{
		FWS2RunReportData Report;
		Report.Outcome = EWS2RunOutcome::Defeat;
		const FString Text = WS2RunReport::FormatText(Report);
		TestTrue(TEXT("empty arena falls back"), Text.Contains(TEXT("Arena: —")));
		TestTrue(TEXT("empty hero falls back"), Text.Contains(TEXT("Held: —")));
		TestTrue(TEXT("empty death cause falls back"), Text.Contains(TEXT("Todesursache: —")));
		TestTrue(TEXT("empty death tip falls back"), Text.Contains(TEXT("Todeshinweis: —")));
		TestTrue(TEXT("zero duration formats as 00:00"), Text.Contains(TEXT("Dauer: 00:00")));
		const FString Summary = WS2RunReport::BuildSummary(Report);
		TestTrue(TEXT("empty summary still has a complete compact line"),
			Summary.StartsWith(TEXT("Bericht · Niederlage · Standard · — · —"))
			&& Summary.Contains(TEXT("Tod: —")) && Summary.Contains(TEXT("Schaden: —")));
	}

	// Endless run: mode, ceiling target and summary.
	{
		FWS2RunReportData Report = MakeReportFixture(EWS2RunMode::Endless, EWS2RunOutcome::Defeat);
		Report.Wave = 12;
		Report.WaveTarget = 999;
		Report.WavesCleared = 11;
		Report.DeathCause = TEXT("Gift");
		const FString Text = WS2RunReport::FormatText(Report);
		TestTrue(TEXT("endless report names the mode"), Text.Contains(TEXT("Modus: Endlos")));
		TestTrue(TEXT("endless report shows the 999 ceiling"), Text.Contains(TEXT("Welle: 12/999 (11 geschafft)")));
		const FString Summary = WS2RunReport::BuildSummary(Report);
		TestTrue(TEXT("endless summary carries mode, wave goal and outcome"),
			Summary.Contains(TEXT("Niederlage · Endlos")) && Summary.Contains(TEXT("Welle 12/999"))
			&& Summary.Contains(TEXT("Tod: Gift")));
	}

	// Daily run: mode, date and summary.
	{
		FWS2RunReportData Report = MakeReportFixture(EWS2RunMode::Daily, EWS2RunOutcome::Victory);
		Report.DailyDateKey = TEXT("2026-12-24");
		Report.ArenaName = TEXT("Kurpark");
		const FString Text = WS2RunReport::FormatText(Report);
		TestTrue(TEXT("daily report names the mode"), Text.Contains(TEXT("Modus: Tageslauf")));
		TestTrue(TEXT("daily report carries the date"), Text.Contains(TEXT("Tagesdatum: 2026-12-24")));
		TestTrue(TEXT("daily report names victory"), Text.Contains(TEXT("Ergebnis: Sieg")));
		const FString Summary = WS2RunReport::BuildSummary(Report);
		TestTrue(TEXT("daily summary carries mode and date key is separate"),
			Summary.Contains(TEXT("Sieg · Tageslauf")) && Summary.Contains(TEXT("Welle 20/20")));
	}

	// File names are safe and deterministic.
	{
		FWS2RunReportData Report = MakeReportFixture(EWS2RunMode::Standard, EWS2RunOutcome::Victory);
		Report.ArenaId = TEXT("Kurpark / Süd?");
		const FString Name = WS2RunReport::BuildFileName(Report, FDateTime(2026, 12, 24, 15, 30, 12), 7);
		TestTrue(TEXT("file name has mode, arena token, timestamp and run serial"),
			Name.StartsWith(TEXT("RunReport_standard_kurpark_s_d_")) && Name.EndsWith(TEXT("_20261224-153012_r7.txt")));
		TestFalse(TEXT("file name has no spaces or path separators"),
			Name.Contains(TEXT(" ")) || Name.Contains(TEXT("/")) || Name.Contains(TEXT("?")));
		Report.RunMode = EWS2RunMode::Endless;
		const FString EndlessName = WS2RunReport::BuildFileName(Report, FDateTime(2026, 12, 24, 15, 30, 12), 2);
		TestTrue(TEXT("endless file name uses the endless token"), EndlessName.StartsWith(TEXT("RunReport_endless_")));
		Report.RunMode = EWS2RunMode::Daily;
		const FString DailyName = WS2RunReport::BuildFileName(Report, FDateTime(2026, 12, 24, 15, 30, 12), 3);
		TestTrue(TEXT("daily file name uses the daily token"), DailyName.StartsWith(TEXT("RunReport_daily_")));
	}
	return true;
}

#endif
