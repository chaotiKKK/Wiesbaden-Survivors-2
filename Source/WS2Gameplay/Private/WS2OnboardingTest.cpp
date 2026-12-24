#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Hud.h"
#include "WS2ArenaProgression.h"
#include "WS2InterfaceStyle.h"
#include "WS2RunReport.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2OnboardingHintsTest, "WS2.UI.Onboarding.Hints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2OnboardingHintsTest::RunTest(const FString& Parameters)
{
	using namespace WS2HudStyle;
	const FString Desktop = OnboardingHint(false, TEXT("WASD / Pfeiltasten"), FString());
	TestTrue(TEXT("desktop hint has a title"), Desktop.Contains(TEXT("ERSTE SCHRITTE")));
	TestTrue(TEXT("desktop hint explains movement"), Desktop.Contains(TEXT("BEWEGUNG · WASD / Pfeiltasten")));
	TestTrue(TEXT("desktop hint explains the shop"), Desktop.Contains(TEXT("LADEN ·")) && Desktop.Contains(TEXT("Händler")));
	TestTrue(TEXT("desktop hint explains the safe zone"), Desktop.Contains(TEXT("SCHUTZBEREICH ·")) && Desktop.Contains(TEXT("sicher")));
	TestTrue(TEXT("desktop hint explains the secondary weapon"), Desktop.Contains(TEXT("ZWEITWAFFE ·")) && Desktop.Contains(TEXT("Laden")));

	const FString Mobile = OnboardingHint(true, TEXT("Stick / Steuerkreuz"), FString());
	TestTrue(TEXT("mobile hint uses the touch shortcut"), Mobile.Contains(TEXT("BEWEGUNG · Stick / Steuerkreuz")));
	TestFalse(TEXT("mobile hint never names WASD"), Mobile.Contains(TEXT("WASD")));
	const FString Owned = OnboardingHint(false, TEXT("WASD"), TEXT("Giftblick"));
	TestTrue(TEXT("owned secondary weapon is shown as active"), Owned.Contains(TEXT("ZWEITWAFFE · aktiv: Giftblick")));
	const FString FirstShop = FirstShopHint();
	TestTrue(TEXT("first shop hint names the secondary weapon"),
		FirstShop.Contains(TEXT("ERSTER LADEN")) && FirstShop.Contains(TEXT("Zweitwaffe")) && FirstShop.Contains(TEXT("Fertig")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2OnboardingAutoDismissTest, "WS2.UI.Onboarding.AutoDismiss",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2OnboardingAutoDismissTest::RunTest(const FString& Parameters)
{
	using E = WS2InterfaceStyle::EWS2HudProfile;
	const E OriginalProfile = WS2InterfaceStyle::HudProfile();
	const bool bOriginalOnboardingHidden = WS2InterfaceStyle::OnboardingHidden();
	struct FGuard
	{
		E Profile;
		bool bOnboardingHidden;
		~FGuard()
		{
			WS2InterfaceStyle::SetHudProfile(Profile);
			WS2InterfaceStyle::SetOnboardingHidden(bOnboardingHidden);
		}
	} Guard{OriginalProfile, bOriginalOnboardingHidden};
	WS2InterfaceStyle::SetHudProfile(E::Full);
	WS2InterfaceStyle::SetOnboardingHidden(false);

	TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>();
	Model->Wave = 1;
	Model->bWaveActive = true;
	Model->bWavePreviewValid = false;
	TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(Model).MobileLayout(false);

	TestTrue(TEXT("full profile opens the onboarding card"), Hud->IsOnboardingCardVisibleForTest());
	TestFalse(TEXT("recall button stays hidden while the card is open"), Hud->IsOnboardingRecallVisibleForTest());
	Model->bWaveActive = false;
	Hud->AdvanceOnboardingForTest(30.f);
	TestTrue(TEXT("the card does not count down outside active play"), Hud->IsOnboardingCardVisibleForTest());
	Model->bWaveActive = true;
	Hud->AdvanceOnboardingForTest(WS2HudStyle::OnboardingAutoHideSeconds - 0.5f);
	TestTrue(TEXT("the card stays readable until the deadline"), Hud->IsOnboardingCardVisibleForTest());
	Hud->AdvanceOnboardingForTest(1.f);
	TestFalse(TEXT("the card folds away after the active-play deadline"), Hud->IsOnboardingCardVisibleForTest());
	TestTrue(TEXT("the profile still allows the tip"), Hud->IsOnboardingHintVisible());
	TestTrue(TEXT("the left card offers to show the tip again"), Hud->IsOnboardingRecallVisibleForTest());

	Hud->ReopenOnboardingHint();
	TestTrue(TEXT("the recalled card is visible again"), Hud->IsOnboardingCardVisibleForTest());
	TestFalse(TEXT("the recall button hides while the card is open"), Hud->IsOnboardingRecallVisibleForTest());
	Hud->AdvanceOnboardingForTest(60.f);
	TestTrue(TEXT("an explicitly recalled card stays open until hidden"), Hud->IsOnboardingCardVisibleForTest());

	WS2InterfaceStyle::SetHudProfile(E::Compact);
	TestFalse(TEXT("compact shows neither card nor recall button"),
		Hud->IsOnboardingCardVisibleForTest() || Hud->IsOnboardingRecallVisibleForTest());
	WS2InterfaceStyle::SetHudProfile(E::Minimal);
	TestFalse(TEXT("minimal shows neither card nor recall button"),
		Hud->IsOnboardingCardVisibleForTest() || Hud->IsOnboardingRecallVisibleForTest());
	WS2InterfaceStyle::SetHudProfile(E::Full);
	WS2InterfaceStyle::SetOnboardingHidden(true);
	TestFalse(TEXT("the saved hide option suppresses card and recall button"),
		Hud->IsOnboardingCardVisibleForTest() || Hud->IsOnboardingRecallVisibleForTest());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ArenaSelectionTest, "WS2.UI.Lobby.ArenaSelection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ArenaSelectionTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loads"), Db.EnsureLoaded())) { return false; }
	TArray<const WS2::FArenaDef*> Early;
	WS2ArenaProgression::CollectUnlockedArenas(Db, 0, Early);
	TestTrue(TEXT("fresh profile unlocks at least one arena"), Early.Num() >= 1);
	for (const WS2::FArenaDef* Arena : Early)
	{
		TestTrue(TEXT("unlocked arena respects the level"), Arena && WS2ArenaProgression::RequiredLevel(*Arena) <= 1);
	}
	TArray<const WS2::FArenaDef*> All;
	WS2ArenaProgression::CollectUnlockedArenas(Db, 20, All);
	TestEqual(TEXT("best wave 20 unlocks every arena"), All.Num(), Db.Arenas.Num());
	const WS2::FArenaDef* Selected = WS2ArenaProgression::SelectArena(Db, 20);
	TestTrue(TEXT("recommended arena is unlocked"), Selected && All.Contains(Selected));
	TestEqual(TEXT("arena cycle advances"), WS2ArenaProgression::NextArenaIndex(0, 3), 1);
	TestEqual(TEXT("arena cycle wraps"), WS2ArenaProgression::NextArenaIndex(2, 3), 0);
	TestEqual(TEXT("single arena stays selected"), WS2ArenaProgression::NextArenaIndex(0, 1), 0);
	TestEqual(TEXT("empty arena list stays zero"), WS2ArenaProgression::NextArenaIndex(0, 0), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ResultSummaryTest, "WS2.UI.Result.Summary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ResultSummaryTest::RunTest(const FString& Parameters)
{
	using namespace WS2HudStyle;
	const FString Goal = DefeatGoalSummary(1, 1, TEXT("WARMER DAMM"), 2, false);
	TestTrue(TEXT("defeat goal names the next arena and required level"),
		Goal.Contains(TEXT("Nächste Arena: WARMER DAMM ab Level 2")));
	TestTrue(TEXT("defeat goal shows profile progress"), Goal.Contains(TEXT("Profil-Level 1")) && Goal.Contains(TEXT("Bestwelle 1")));
	const FString All = DefeatGoalSummary(5, 20, FString(), 0, false);
	TestTrue(TEXT("all arenas unlocked is stated"), All.Contains(TEXT("Alle Arenen freigeschaltet")));
	const FString Mod = DefeatGoalSummary(1, 1, FString(), 0, true);
	TestTrue(TEXT("brandmauer result names the mode"), Mod.Contains(TEXT("Brandmauer-Arena")));

	const FString Best = BestWeaponSummary(TEXT("Giftblick"), 1234.4, TEXT("Dienstpistole"));
	TestTrue(TEXT("best weapon includes name and damage"), Best.Contains(TEXT("Giftblick")) && Best.Contains(TEXT("1234 Schaden")));
	const FString None = BestWeaponSummary(FString(), 0.0, TEXT("Dienstpistole"));
	TestTrue(TEXT("no damage names the current weapon"), None.Contains(TEXT("noch kein Schaden erfasst")) && None.Contains(TEXT("Dienstpistole")));
	const FString Unknown = BestWeaponSummary(FString(), 0.0, FString());
	TestTrue(TEXT("empty current weapon falls back to dash"), Unknown.Contains(TEXT("(-)")));

	FWS2RunReportData Report;
	Report.RunMode = EWS2RunMode::Daily;
	Report.Outcome = EWS2RunOutcome::Victory;
	Report.ArenaName = TEXT("Kurpark");
	Report.HeroName = TEXT("Leonidas");
	Report.Wave = 20;
	Report.WaveTarget = 20;
	Report.WavesCleared = 20;
	Report.DurationSeconds = 125.0;
	Report.Kills = 99;
	Report.DeathCause = TEXT("");
	Report.Weapons.Add({ TEXT("pistol"), TEXT("Dienstpistole"), 500.0 });
	Report.MaterialsStart = 46;
	Report.MaterialsEnd = 61;
	Report.ProfileLevelBefore = 1;
	Report.ProfileLevelAfter = 2;
	Report.BestWaveBefore = 4;
	Report.BestWaveAfter = 20;
	Report.MasteryXpGain = 120;
	Report.bNewBest = true;
	Report.bProfileApplied = true;
	const FString ReportSummary = WS2RunReport::BuildSummary(Report);
	TestTrue(TEXT("result report summary names outcome, mode, wave and duration"),
		ReportSummary.Contains(TEXT("Bericht · Sieg · Tageslauf · Kurpark · Leonidas"))
		&& ReportSummary.Contains(TEXT("Welle 20/20")) && ReportSummary.Contains(TEXT("02:05")));
	TestTrue(TEXT("result report summary handles empty death cause and lists damage"),
		ReportSummary.Contains(TEXT("Tod: —")) && ReportSummary.Contains(TEXT("Schaden: Dienstpistole 500")));
	TestTrue(TEXT("result report summary shows material and profile growth"),
		ReportSummary.Contains(TEXT("Material: 46 +0 -0 +0 = 61")) && ReportSummary.Contains(TEXT("Profil: 1→2 · +120 XP · Bestwelle 4→20")));

	FWS2RunReportData Special;
	Special.Outcome = EWS2RunOutcome::Defeat;
	Special.ArenaName = TEXT("Süd & <Test>\nHalle");
	Special.HeroName = TEXT("\"Held\"");
	Special.DeathCause = TEXT("Brut & <Kontakt>\tSchaden");
	const FString SpecialText = WS2RunReport::FormatText(Special);
	TestTrue(TEXT("result report keeps special characters on one clean line"),
		SpecialText.Contains(TEXT("Arena: Süd & <Test> Halle"))
		&& SpecialText.Contains(TEXT("Held: \"Held\""))
		&& SpecialText.Contains(TEXT("Todesursache: Brut & <Kontakt> Schaden")));
	return true;
}
#endif
