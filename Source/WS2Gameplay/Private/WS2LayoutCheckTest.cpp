#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "WS2Hud.h"
#include "WS2HudLayout.h"
#include "WS2RunReport.h"
#include "WS2TouchControls.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LayoutCheckTest, "WS2.UI.Layout.Viewports",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LayoutCheckTest::RunTest(const FString& Parameters)
{
	using namespace WS2HudLayout;
	const TArray<FViewportSpec>& Viewports = StandardViewports();
	TestTrue(TEXT("Layout checks cover desktop and touch viewports"), Viewports.Num() >= 6);
	for (const FViewportSpec& Spec : Viewports)
	{
		TArray<FString> Issues;
		const bool bOk = CheckViewport(Spec.Width, Spec.Height, Spec.bMobile, Spec.Name, Issues);
		TestTrue(*FString::Printf(TEXT("%s passes all layout checks (%s)"), Spec.Name, *FString::Join(Issues, TEXT("; "))), bOk);
		const FShopFit Shop = FitShop(Spec.Width, Spec.Height, Spec.bMobile);
		TestTrue(*FString::Printf(TEXT("%s shop scales inside the viewport"), Spec.Name), Shop.bFits && Shop.ScaledWidth <= Spec.Width);
		if (Spec.bMobile)
		{
			// A phone shop must fill the usable width, not sit as a small box in the middle.
			TestTrue(*FString::Printf(TEXT("%s mobile shop fills the width (%.0f of %.0f px, scale %.2f)"),
				Spec.Name, Shop.ScaledWidth, Shop.AvailableWidth, Shop.Scale),
				Shop.ScaledWidth >= Shop.AvailableWidth - 1.f);
			TestTrue(*FString::Printf(TEXT("%s mobile shop height fits (%.0f of %.0f px)"),
				Spec.Name, Shop.ScaledHeight, Shop.AvailableHeight),
				Shop.ScaledHeight <= Shop.AvailableHeight + 0.5f);
			WS2Touch::FLayout Touch = WS2Touch::Defaults();
			Touch.SizePercent = 130;
			Touch.MarginPercent = 6;
			const WS2Touch::FOverlayMetrics Normal = WS2Touch::MeasureOverlay(Touch, false, WS2Touch::EffectiveSizePercent(Touch.SizePercent, false));
			TestTrue(*FString::Printf(TEXT("%s touch clusters keep a gap at normal size (%.0f px)"), Spec.Name, Normal.GapAtWidth(static_cast<float>(Spec.Width))),
				Normal.GapAtWidth(static_cast<float>(Spec.Width)) >= Constants::MinTouchClusterGap);
			const WS2Touch::FOverlayMetrics LowVision = WS2Touch::MeasureOverlay(Touch, true, WS2Touch::EffectiveSizePercent(Touch.SizePercent, true));
			TestTrue(*FString::Printf(TEXT("%s touch clusters keep a gap in low-vision max size (%.0f px)"), Spec.Name, LowVision.GapAtWidth(static_cast<float>(Spec.Width))),
				LowVision.GapAtWidth(static_cast<float>(Spec.Width)) >= Constants::MinTouchClusterGap);
		}
		else
		{
			// Desktop does not show the touch overlay, but the same size limits guard the layout math.
			WS2Touch::FLayout Touch = WS2Touch::Defaults();
			const WS2Touch::FOverlayMetrics Metrics = WS2Touch::MeasureOverlay(Touch, false, WS2Touch::EffectiveSizePercent(Touch.SizePercent, false));
			TestTrue(*FString::Printf(TEXT("%s touch metrics stay inside the width"), Spec.Name),
				Metrics.ContentWidth() <= static_cast<float>(Spec.Width));
		}
	}

	// Phone shop text must grow clearly on large physical phone panels.
	const FShopFit Poco = FitShop(3200, 1440, true);
	TestTrue(TEXT("3200x1440 shop scales text to at least 1.7x"), Poco.Scale >= 1.7f);
	TestTrue(TEXT("3200x1440 shop uses at least 90 % of the panel width"), Poco.ScaledWidth >= 0.90f * 3200.f);
	const float PhoneWidth = ShopWidthForViewport(1600, 720, true);
	TestTrue(TEXT("1600x720 shop keeps a readable logical width"), PhoneWidth >= Constants::ShopMobileMinWidth && PhoneWidth <= Constants::ShopMobileMaxWidth);

	// Negative controls: the checks must reject a viewport and layout that really overlap.
	TArray<FString> SmallIssues;
	TestFalse(TEXT("800x450 viewport is rejected"), CheckViewport(800, 450, true, TEXT("800x450"), SmallIssues));
	TestTrue(TEXT("Rejected viewport reports concrete issues"), SmallIssues.Num() >= 2);
	TArray<FString> GoodIssues;
	TestTrue(TEXT("1280x720 desktop passes without issues"), CheckViewport(1280, 720, false, TEXT("1280x720"), GoodIssues));
	TestEqual(TEXT("Passing viewport leaves the issue list empty"), GoodIssues.Num(), 0);
	WS2Touch::FLayout TooLarge = WS2Touch::Defaults();
	TooLarge.SizePercent = 130;
	TooLarge.MarginPercent = 6;
	const WS2Touch::FOverlayMetrics Metrics = WS2Touch::MeasureOverlay(TooLarge, true, 130);
	TestTrue(TEXT("800 px touch width is detected as overlapping"), Metrics.GapAtWidth(800.f) < Constants::MinTouchClusterGap);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ResultReportLayoutTest, "WS2.UI.Layout.ResultReport",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ResultReportLayoutTest::RunTest(const FString& Parameters)
{
	using namespace WS2HudLayout;
	FWS2RunReportData Report;
	Report.RunMode = EWS2RunMode::Standard;
	Report.Outcome = EWS2RunOutcome::Victory;
	Report.ArenaName = TEXT("Warmer Damm");
	Report.HeroName = TEXT("Leonidas");
	Report.Wave = 20;
	Report.WaveTarget = 20;
	Report.WavesCleared = 20;
	Report.DurationSeconds = 192.0;
	Report.Kills = 145;
	Report.Weapons.Add({ TEXT("pistol"), TEXT("Dienstpistole"), 1234.0 });
	Report.Weapons.Add({ TEXT("giftblick"), TEXT("Giftblick"), 800.0 });
	Report.Purchases.Add({ TEXT("Dienstpistole"), TEXT("weapon"), 2, 45, 2 });
	Report.Fusions.Add({ TEXT("Giftblick"), TEXT("Dienstpistole + Giftflasche") });
	Report.MaterialsStart = 46;
	Report.MaterialsEarned = 120;
	Report.MaterialsSpent = 45;
	Report.MaterialsEnd = 121;
	Report.ProfileLevelBefore = 1;
	Report.ProfileLevelAfter = 2;
	Report.BestWaveBefore = 4;
	Report.BestWaveAfter = 20;
	Report.MasteryXpGain = 150;
	Report.bNewBest = true;
	Report.Medal = 1;
	Report.bProfileApplied = true;
	Report.UnlockedArenas = TEXT("Warmer Damm");

	TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>();
	Model->Outcome = EWS2RunOutcome::Victory;
	Model->RunMode = EWS2RunMode::Standard;
	Model->Wave = 20;
	Model->WaveTarget = 20;
	Model->WavesCleared = 20;
	Model->RunReportSummary = WS2RunReport::BuildSummary(Report);
	Model->bRunReportAvailable = true;
	Model->bCanRestartRun = true;

	for (const bool bMobile : { false, true })
	{
		TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(Model).MobileLayout(bMobile);
		const FString Display = Hud->GetResultReportSummaryDisplayTextForTest();
		TestTrue(*FString::Printf(TEXT("report summary is rendered (%s)"), bMobile ? TEXT("mobile") : TEXT("desktop")),
			!Display.IsEmpty() && Hud->GetResultReportSummaryTextForTest() == Model->RunReportSummary);
		const float Height = Hud->GetResultReportSummaryDisplayHeightForTest();
		TestTrue(*FString::Printf(TEXT("report summary wraps to multiple lines and keeps a bounded height (%s: %.1f)"),
			bMobile ? TEXT("mobile") : TEXT("desktop"), Height), Display.Contains(TEXT("\n")) && Height > 0.f && Height < 360.f);
		TestEqual(TEXT("report action is fully labelled"), Hud->GetResultReportActionLabelForTest(),
			FString(TEXT("Bericht speichern/kopieren")));
	}

	for (const FViewportSpec& Spec : StandardViewports())
	{
		TArray<FString> Issues;
		const bool bOk = CheckViewport(Spec.Width, Spec.Height, Spec.bMobile, Spec.Name, Issues);
		TestTrue(*FString::Printf(TEXT("%s still fits the result panel with the report block (%s)"),
			Spec.Name, *FString::Join(Issues, TEXT("; "))), bOk);
		TestTrue(TEXT("result panel covers the report summary width plus margins"),
			Constants::ResultPanelWidth >= 760.f && Spec.Width >= static_cast<int32>(Constants::ResultPanelWidth + 2.f * (Spec.bMobile ? Constants::ShopMobilePadding : Constants::ShopDesktopPadding)));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MobileStateLayoutTest, "WS2.UI.Layout.MobileStates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MobileStateLayoutTest::RunTest(const FString& Parameters)
{
	using namespace WS2HudLayout;
	const auto Rect = [](const TCHAR* Name, float X, float Y, float W, float H)
	{
		FSnapshotRect R; R.Name = Name; R.X = X; R.Y = Y; R.W = W; R.H = H; return R;
	};
	const auto Button = [](const TCHAR* Group, const TCHAR* Text, float X, float Y, float W, float H)
	{
		FSnapshotButton B; B.Group = Group; B.Text = Text; B.Accessible = Text;
		B.X = X; B.Y = Y; B.W = W; B.H = H; return B;
	};
	const auto Text = [](const TCHAR* Role, const TCHAR* Value, float X, float Y, float W, float H)
	{
		FSnapshotText T; T.Role = Role; T.Text = Value; T.X = X; T.Y = Y; T.W = W; T.H = H;
		T.DesiredW = W; T.DesiredH = H; T.bFits = true; return T;
	};

	// Positive: co-op wait screen (compact panel, touch slap button, no cards).
	FMobileStateSnapshot Waiting;
	Waiting.State = TEXT("waiting");
	Waiting.ViewportW = 1600.f; Waiting.ViewportH = 720.f;
	Waiting.bShopVisible = true; Waiting.Shop = Rect(TEXT("shop"), 9.3f, 485.7f, 1581.4f, 227.6f);
	Waiting.OfferCount = 4; Waiting.bWaiting = true;
	Waiting.bSlapVisible = true; Waiting.bSlapEnabled = true;
	Waiting.Buttons.Add(Button(TEXT("hud"), TEXT("OHNE TREFFER"), 34.f, 590.f, 762.f, 68.f));
	Waiting.Buttons.Add(Button(TEXT("touch"), TEXT("Y | Schelle"), 1468.f, 60.f, 117.f, 117.f));
	Waiting.Texts.Add(Text(TEXT("hud"), TEXT("Warten auf Mitspieler …"), 25.f, 486.f, 500.f, 40.f));
	Waiting.Texts.Add(Text(TEXT("hud"), TEXT("… Schelle …"), 25.f, 680.f, 800.f, 30.f));
	Waiting.TopCards.Add(Rect(TEXT("left"), 9.3f, 8.f, 333.f, 204.9f));
	Waiting.TopCards.Add(Rect(TEXT("wave"), 690.1f, 8.f, 219.8f, 104.f));
	Waiting.TopCardsCandidates = 4; Waiting.TopCardsReason = TEXT("waiting_on_peers");
	FSnapshotCheckResult Result;
	CheckMobileStateSnapshot(Waiting, Result);
	TestTrue(*FString::Printf(TEXT("waiting snapshot passes (%s)"), *FString::Join(Result.Issues, TEXT("; "))), Result.bPass);

	// Positive: merchant with sold and reserved card.
	FMobileStateSnapshot Sold;
	Sold.State = TEXT("reserved_sold");
	Sold.ViewportW = 1600.f; Sold.ViewportH = 720.f;
	Sold.bShopVisible = true; Sold.Shop = Rect(TEXT("shop"), 9.4f, 22.1f, 1581.2f, 691.2f);
	Sold.OfferCount = 4;
	Sold.TopCardsCandidates = 4; Sold.bTopCardsHiddenByDesign = true; Sold.TopCardsReason = TEXT("shop_open");
	Sold.Buttons.Add(Button(TEXT("hud"), TEXT("Vormerkung lösen"), 25.f, 501.f, 378.f, 35.f));
	Sold.Buttons.Add(Button(TEXT("hud"), TEXT("Fertig"), 1451.f, 656.f, 123.f, 52.f));
	Sold.Texts.Add(Text(TEXT("hud"), TEXT("Vormerkung lösen"), 60.f, 510.f, 200.f, 24.f));
	Sold.Texts.Add(Text(TEXT("hud"), TEXT("Nicht verfügbar"), 430.f, 520.f, 200.f, 24.f));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Sold.Cards.Add(Rect(TEXT("card"), 25.f + Index * 390.f, 287.f, 378.f, 248.f));
		Sold.Titles.Add(Text(TEXT("title"), TEXT("Angebotstitel ohne Kürzung"), 37.f + Index * 390.f, 298.f, 354.f, 28.f));
		Sold.Effects.Add(Text(TEXT("effect"), TEXT("Vollständiger Effekttext ohne Kürzung"), 37.f + Index * 390.f, 363.f, 354.f, 80.f));
		Sold.Prices.Add(Text(TEXT("price"), TEXT("14 Material"), 37.f + Index * 390.f, 465.f, 354.f, 28.f));
	}
	CheckMobileStateSnapshot(Sold, Result);
	TestTrue(*FString::Printf(TEXT("reserved_sold snapshot passes (%s)"), *FString::Join(Result.Issues, TEXT("; "))), Result.bPass);

	// Positive: level-up reward shop shows three free cards.
	FMobileStateSnapshot LevelUp;
	LevelUp.State = TEXT("levelup");
	LevelUp.ViewportW = 1600.f; LevelUp.ViewportH = 720.f;
	LevelUp.bShopVisible = true; LevelUp.Shop = Rect(TEXT("shop"), 9.3f, 327.9f, 1581.4f, 385.5f);
	LevelUp.OfferCount = 3; LevelUp.bLevelUp = true;
	LevelUp.TopCardsCandidates = 4; LevelUp.bTopCardsHiddenByDesign = true; LevelUp.TopCardsReason = TEXT("shop_open");
	LevelUp.Buttons.Add(Button(TEXT("hud"), TEXT(""), 25.f, 511.7f, 506.7f, 188.8f));
	LevelUp.Texts.Add(Text(TEXT("hud"), TEXT("Stufenaufstieg · Übersicht"), 25.f, 332.8f, 500.f, 40.f));
	for (int32 Index = 0; Index < 3; ++Index)
	{
		LevelUp.Cards.Add(Rect(TEXT("card"), 25.f + Index * 518.f, 511.7f, 506.7f, 188.8f));
		LevelUp.Titles.Add(Text(TEXT("title"), TEXT("Stufenangebot"), 37.f + Index * 518.f, 518.f, 483.f, 28.f));
		LevelUp.Texts.Add(Text(TEXT("hud"), TEXT("BRINGT VIEL · SCHADEN"), 37.f + Index * 518.f, 548.f, 483.f, 24.f));
		LevelUp.Effects.Add(Text(TEXT("effect"), TEXT("+1 Stufe für die Heldenfähigkeit"), 37.f + Index * 518.f, 586.6f, 483.f, 27.f));
		LevelUp.Prices.Add(Text(TEXT("price"), TEXT("Kostenlos"), 37.f + Index * 518.f, 670.f, 483.f, 26.f));
	}
	CheckMobileStateSnapshot(LevelUp, Result);
	TestTrue(*FString::Printf(TEXT("levelup snapshot passes (%s)"), *FString::Join(Result.Issues, TEXT("; "))), Result.bPass);

	// Positive: fusion page 2 after real tap on the recipe goal, one complete recipe row.
	FMobileStateSnapshot Fusion;
	Fusion.State = TEXT("fusion");
	Fusion.ViewportW = 1600.f; Fusion.ViewportH = 720.f;
	Fusion.bShopVisible = true; Fusion.Shop = Rect(TEXT("shop"), 9.4f, 22.1f, 1581.2f, 691.2f);
	Fusion.OfferCount = 4; Fusion.TopCardsCandidates = 4; Fusion.bTopCardsHiddenByDesign = true; Fusion.TopCardsReason = TEXT("shop_open");
	Fusion.RecipePage = 2; Fusion.RecipeCount = 5;
	Fusion.Sections.Add(Rect(TEXT("recipes"), 43.2f, 531.8f, 1513.7f, 46.7f));
	Fusion.Buttons.Add(Button(TEXT("hud"), TEXT("Fusion bestätigen"), 1177.f, 656.f, 271.f, 52.f));
	Fusion.Buttons.Add(Button(TEXT("hud"), TEXT("ZIEL LÖSEN"), 1437.f, 535.f, 121.f, 29.f));
	Fusion.Buttons.Add(Button(TEXT("hud"), TEXT("Löschwasserstrahl · Stufe 1 | Basis gewählt"), 29.f, 570.f, 255.f, 70.f));
	Fusion.Buttons.Add(Button(TEXT("hud"), TEXT("Teslaspule · Stufe 1 | Zutat gewählt"), 286.f, 570.f, 255.f, 70.f));
	Fusion.Texts.Add(Text(TEXT("hud"), TEXT("Wird: Gewitterstrahl · Löschwasser trifft mit einem kurzen elektrischen Impuls."), 50.f, 497.f, 900.f, 31.f));
	Fusion.Texts.Add(Text(TEXT("hud"), TEXT("REZEPT · Thermoschock-Darts · SAMMELN 0/2 · Fehlt: Feuerwehrflammer, Frostkanone"), 115.f, 536.f, 900.f, 24.f));
	Fusion.Texts.Add(Text(TEXT("hud"), TEXT("Dartpfeile entzünden und verlangsamen Gegner."), 1030.f, 536.f, 400.f, 24.f));
	Fusion.Recipes.Add(Text(TEXT("recipe_formula"), TEXT("REZEPT · Thermoschock-Darts · SAMMELN 0/2 · Fehlt: Feuerwehrflammer, Frostkanone"), 115.f, 536.f, 900.f, 24.f));
	Fusion.Recipes.Add(Text(TEXT("recipe_description"), TEXT("Dartpfeile entzünden und verlangsamen Gegner."), 1030.f, 536.f, 400.f, 24.f));
	Fusion.Recipes.Add(Text(TEXT("recipe_page"), TEXT("2/5"), 65.f, 538.f, 25.f, 20.f));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const float CardX = 28.1f + Index * 388.9f;
		Fusion.Cards.Add(Rect(TEXT("card"), CardX, 245.f, 377.f, 246.f));
		Fusion.Titles.Add(Text(TEXT("title"), TEXT("Angebotstitel"), CardX + 12.f, 255.f, 350.f, 28.f));
		Fusion.Effects.Add(Text(TEXT("effect"), TEXT("Vollständiger Effekttext ohne Kürzung"), CardX + 12.f, 330.f, 350.f, 80.f));
		Fusion.Prices.Add(Text(TEXT("price"), TEXT("14 Material"), CardX + 12.f, 448.f, 350.f, 28.f));
	}
	CheckMobileStateSnapshot(Fusion, Result);
	TestTrue(*FString::Printf(TEXT("fusion snapshot passes (%s)"), *FString::Join(Result.Issues, TEXT("; "))), Result.bPass);

	const auto ExpectIssue = [this](const FMobileStateSnapshot& Snapshot, const TCHAR* Needle, const TCHAR* Label)
	{
		FSnapshotCheckResult Bad;
		CheckMobileStateSnapshot(Snapshot, Bad);
		TestFalse(*FString::Printf(TEXT("%s is rejected"), Label), Bad.bPass);
		TestTrue(*FString::Printf(TEXT("%s reports %s (got %s)"), Label, Needle, *FString::Join(Bad.Issues, TEXT("; "))),
			Bad.Issues.ContainsByPredicate([Needle](const FString& Issue) { return Issue.Contains(Needle); }));
	};
	FMobileStateSnapshot Bad = Sold;
	Bad.Shop.H = 400.f; ExpectIssue(Bad, TEXT("shop_shrunk"), TEXT("shrunk shop"));
	Bad = Sold; Bad.Shop.H = 715.f; ExpectIssue(Bad, TEXT("shop_overflow"), TEXT("overflowing shop"));
	Bad = Sold; Bad.Effects[0].Text = TEXT("Abgeschnittener Effekt …"); ExpectIssue(Bad, TEXT("effect_text_incomplete"), TEXT("truncated effect"));
	Bad = Sold; Bad.Cards[0].X = 1500.f; ExpectIssue(Bad, TEXT("card_outside_shop"), TEXT("card outside shop"));
	Bad = Sold; Bad.bOnboardingVisible = true; ExpectIssue(Bad, TEXT("onboarding_hint_visible"), TEXT("onboarding hint"));
	Bad = Waiting; Bad.bSlapEnabled = false; ExpectIssue(Bad, TEXT("slap_button_missing_or_disabled"), TEXT("disabled slap button"));
	Bad = Sold; Bad.Buttons[0].X = 1500.f; Bad.Buttons[0].W = 300.f; ExpectIssue(Bad, TEXT("button_outside_viewport"), TEXT("button outside viewport"));
	Bad = Sold;
	Bad.TopCards.Add(Rect(TEXT("left"), 10.f, 8.f, 300.f, 100.f));
	Bad.TopCards.Add(Rect(TEXT("wave"), 250.f, 8.f, 300.f, 100.f));
	ExpectIssue(Bad, TEXT("top_cards_overlap"), TEXT("overlapping top cards"));
	Bad = Sold; Bad.Shop.H = 704.f; ExpectIssue(Bad, TEXT("shop_overflow"), TEXT("tight height band rejects 97.8 % shop"));
	Bad = Waiting; Bad.TopCards.Reset(); ExpectIssue(Bad, TEXT("top_cards_not_checked"), TEXT("waiting without top cards"));
	Bad = Sold; Bad.bTopCardsHiddenByDesign = false; ExpectIssue(Bad, TEXT("top_cards_hidden_unmarked"), TEXT("hidden top cards unmarked"));
	Bad = Sold; Bad.TopCardsCandidates = 0; ExpectIssue(Bad, TEXT("top_cards_policy_unmeasured"), TEXT("hidden top cards without policy measurement"));
	Bad = Fusion; Bad.TopCards.Add(Rect(TEXT("left"), 10.f, 8.f, 300.f, 100.f)); ExpectIssue(Bad, TEXT("top_cards_hidden_but_visible"), TEXT("hidden-marked top card still visible"));
	Bad = Fusion; Bad.Sections.Reset(); ExpectIssue(Bad, TEXT("recipe_panel_missing"), TEXT("missing recipe panel section"));
	Bad = Fusion; Bad.Recipes[0].bFits = false; ExpectIssue(Bad, TEXT("recipe_text_clipped"), TEXT("clipped recipe formula"));
	Bad = Fusion; Bad.Recipes[0].Text = TEXT("REZEPT · Thermoschock-Darts …"); ExpectIssue(Bad, TEXT("recipe_text_incomplete"), TEXT("truncated recipe text"));
	Bad = Fusion; Bad.Titles[0].bFits = false; ExpectIssue(Bad, TEXT("title_text_clipped"), TEXT("clipped card title"));
	Bad = Fusion; Bad.Prices[0].DesiredW = Bad.Prices[0].W + 12.f; ExpectIssue(Bad, TEXT("price_text_clipped"), TEXT("clipped price"));
	Bad = Fusion; Bad.Texts[0].bFits = false; ExpectIssue(Bad, TEXT("hud_text_clipped"), TEXT("clipped hud text"));

	// 135 % recipe row: formula and effect wrap onto two lines. The old
	// single-line row clipped the effect right before the arrow and is rejected.
	FMobileStateSnapshot Fusion135 = Fusion;
	Fusion135.TextPercent = 135;
	Fusion135.RecipePage = 1;
	Fusion135.Sections[0] = Rect(TEXT("recipes"), 43.2f, 518.f, 1513.7f, 84.f);
	Fusion135.Texts[1] = Text(TEXT("hud"), TEXT("REZEPT · Thermoschock-Darts · SAMMELN 0/2 · Fehlt: Feuerwehrflammer, Frostkanone"), 115.f, 526.f, 1080.f, 26.f);
	Fusion135.Texts[2] = Text(TEXT("hud"), TEXT("Dartpfeile entzünden und verlangsamen Gegner."), 150.f, 558.f, 760.f, 24.f);
	Fusion135.Recipes[0] = Text(TEXT("recipe_formula"), TEXT("REZEPT · Thermoschock-Darts · SAMMELN 0/2 · Fehlt: Feuerwehrflammer, Frostkanone"), 115.f, 526.f, 1080.f, 26.f);
	Fusion135.Recipes[1] = Text(TEXT("recipe_description"), TEXT("Dartpfeile entzünden und verlangsamen Gegner."), 150.f, 558.f, 760.f, 24.f);
	Fusion135.Recipes[2] = Text(TEXT("recipe_page"), TEXT("1/5"), 65.f, 532.f, 25.f, 22.f);
	Fusion135.Buttons.Add(Button(TEXT("hud"), TEXT("Nächstes Rezept"), 1420.f, 532.f, 40.f, 29.f));
	CheckMobileStateSnapshot(Fusion135, Result);
	TestTrue(*FString::Printf(TEXT("135%% fusion page 1 passes (%s)"), *FString::Join(Result.Issues, TEXT("; "))), Result.bPass);
	Bad = Fusion135; Bad.Recipes[0].DesiredW = Bad.Recipes[0].W + 90.f; Bad.Recipes[0].bFits = false;
	ExpectIssue(Bad, TEXT("recipe_text_clipped"), TEXT("recipe page 1 formula clipped at 135 percent"));
	Bad = Fusion135; Bad.Recipes[1].DesiredW = Bad.Recipes[1].W + 55.f; Bad.Recipes[1].bFits = false;
	ExpectIssue(Bad, TEXT("recipe_text_clipped"), TEXT("recipe page 1 effect clipped at 135 percent"));

	// Co-op shop with the floating Chat button: the reserved footer end keeps
	// "Fertig" clear. The old geometry (Fertig ending under the button) fails.
	FMobileStateSnapshot CoopShop = Fusion135;
	CoopShop.Buttons.Add(Button(TEXT("hud"), TEXT("Fertig"), 1230.f, 656.f, 123.f, 52.f));
	CoopShop.bLanChatCornerVisible = true;
	CoopShop.LanChatCorner = Rect(TEXT("chat"), 1460.f, 636.f, 122.f, 66.f);
	CheckMobileStateSnapshot(CoopShop, Result);
	TestTrue(*FString::Printf(TEXT("co-op shop keeps Fertig clear of Chat (%s)"), *FString::Join(Result.Issues, TEXT("; "))), Result.bPass);
	Bad = CoopShop; Bad.Buttons.Add(Button(TEXT("hud"), TEXT("Fertig"), 1451.f, 656.f, 123.f, 52.f));
	ExpectIssue(Bad, TEXT("shop_button_overlapped_by_chat"), TEXT("old shop footer covered by Chat button"));
	Bad = CoopShop; Bad.LanChatCorner.X = 1590.f;
	ExpectIssue(Bad, TEXT("chat_corner_outside_viewport"), TEXT("Chat button outside viewport"));

	// Rendered proof from the 1600x720 mobile state run (WARP).
	const FString ProofLogPath = FPaths::ProjectDir() / TEXT("Docs/evidence/android-mobile-states-20261220/ui_state_proof.log");
	FString Log;
	TestTrue(TEXT("rendered mobile state proof log exists"), FFileHelper::LoadFileToString(Log, *ProofLogPath));
	TestTrue(TEXT("rendered proof ends with overall PASS"), Log.Contains(TEXT("MOBILE UI STATE PROOF DONE result=PASS fails=0 states=5")));
	TestFalse(TEXT("rendered proof has no issues"), Log.Contains(TEXT("kind=issue")));
	const TCHAR* States[] = { TEXT("waiting"), TEXT("reserved_sold"), TEXT("fusion"), TEXT("contract"), TEXT("levelup") };
	for (const TCHAR* State : States)
	{
		TestTrue(*FString::Printf(TEXT("render %s PASS at 1600x720"), State),
			Log.Contains(FString::Printf(TEXT("MOBILE UI STATE PROOF state=%s result=PASS fails=0 viewport=1600x720"), State)));
		TestTrue(*FString::Printf(TEXT("render %s has section geometry"), State),
			Log.Contains(FString::Printf(TEXT("MOBILE UI STATE PROOF sections state=%s "), State)));
	}
	TestTrue(TEXT("waiting proof keeps slap enabled and onboarding off"),
		Log.Contains(TEXT("state=waiting result=PASS")) && Log.Contains(TEXT("slapVisible=1 slapEnabled=1")));
	TestTrue(TEXT("fusion proof shows selected base/ingredient and confirm button"),
		Log.Contains(TEXT("text=\"Löschwasserstrahl · Stufe 1 | Basis gewählt\""))
		&& Log.Contains(TEXT("text=\"Teslaspule · Stufe 1 | Zutat gewählt\"")) && Log.Contains(TEXT("text=\"Fusion bestätigen\"")));
	TestTrue(TEXT("reserved proof shows solve button"), Log.Contains(TEXT("text=\"Vormerkung lösen\"")));
	TArray<FString> LogLines;
	Log.ParseIntoArrayLines(LogLines, false);
	TestTrue(TEXT("waiting proof measures top HUD cards without overlap"),
		Log.Contains(TEXT("MOBILE UI STATE PROOF top state=waiting candidates=4 visible=2 hiddenByDesign=0 reason=waiting_on_peers left=")));
	for (const TCHAR* State : { TEXT("reserved_sold"), TEXT("fusion"), TEXT("contract"), TEXT("levelup") })
	{
		TestTrue(*FString::Printf(TEXT("%s proof marks top cards hidden by design"), State),
			Log.Contains(FString::Printf(TEXT("MOBILE UI STATE PROOF top state=%s candidates=4 visible=0 hiddenByDesign=1 reason=shop_open"), State)));
	}
	TestTrue(TEXT("waiting proof checks no card texts on compact panel"), Log.Contains(TEXT("cardTexts state=waiting titles=0 titlesReadable=0 prices=0 pricesReadable=0")));
	for (const TCHAR* State : { TEXT("reserved_sold"), TEXT("fusion"), TEXT("contract") })
	{
		TestTrue(*FString::Printf(TEXT("%s proof card titles and prices readable"), State),
			Log.Contains(FString::Printf(TEXT("cardTexts state=%s titles=4 titlesReadable=4 prices=4 pricesReadable=4"), State)));
	}
	TestTrue(TEXT("levelup proof card titles and prices readable"), Log.Contains(TEXT("cardTexts state=levelup titles=3 titlesReadable=3 prices=3 pricesReadable=3")));
	int32 HudTextLines = 0;
	for (const FString& Line : LogLines)
	{
		if (!Line.Contains(TEXT("MOBILE UI STATE PROOF hudTexts state="))) continue;
		++HudTextLines;
		TestTrue(*FString::Printf(TEXT("hud texts unclipped (%s)"), *Line.Left(70)), Line.Contains(TEXT("clipped=0")) && !Line.Contains(TEXT("total=0 ")));
	}
	TestEqual(TEXT("hud text summary logged for all states"), HudTextLines, 5);
	int32 RecipePagesFound = 0;
	for (const FString& Line : LogLines)
	{
		if (!Line.Contains(TEXT("MOBILE UI STATE PROOF recipe_page state=fusion page="))) continue;
		++RecipePagesFound;
		TestTrue(*FString::Printf(TEXT("recipe page complete (%s)"), *Line.Mid(38, 28)),
			Line.Contains(TEXT("formulaFits=1 formulaInside=1 descriptionFits=1 descriptionInside=1 clipped=0")));
		TestFalse(*FString::Printf(TEXT("recipe page has no ellipsis (%s)"), *Line.Mid(38, 28)), Line.Contains(TEXT("…")) || Line.Contains(TEXT("...")));
	}
	TestEqual(TEXT("all five fusion recipe pages are measured"), RecipePagesFound, 5);
	TestTrue(TEXT("fusion proof enters through the real fuse button"), Log.Contains(TEXT("name=fusion_enter clicked=1 label_before=\"Waffen fusionieren\"")));
	TestTrue(TEXT("fusion proof selects the second recipe by swipe"), Log.Contains(TEXT("name=fusion_recipe_swipe side=left handled=1 inside=1")) && Log.Contains(TEXT("page_after=2")));
	TestTrue(TEXT("fusion proof taps the second recipe goal"), Log.Contains(TEXT("name=fusion_recipe_goal page=2 recipe=\"Thermoschock-Darts\" clicked=1 label_before=\"ZIEL\" label_after=\"ZIEL LÖSEN\"")));
	TestTrue(TEXT("fusion proof pages to the last recipe and back"), Log.Contains(TEXT("page_after=5")) && Log.Contains(TEXT("name=fusion_recipe_prev clicked=1 label_before=\"‹\" page_after=2")));
	TestTrue(TEXT("fusion recipe formula readable"), Log.Contains(TEXT("role=recipe_formula text=\"REZEPT · Thermoschock-Darts · SAMMELN 0/2 · Dartpfeile + Feuerwehrflammer + Frostkanone\" fits=1 inside=1")));
	TestTrue(TEXT("fusion recipe description readable"), Log.Contains(TEXT("role=recipe_description text=\"Dartpfeile entzünden und verlangsamen Gegner.\" fits=1 inside=1")));
	TestTrue(TEXT("fusion page counter readable"), Log.Contains(TEXT("role=recipe_page text=\"2/5\" fits=1 inside=1")));

	// 135 % text on the compact phone interface scale (phone settings: text 135 %, HUD 80 %).
	// Page 1 of the fusion recipes previously clipped the effect right before the arrow.
	const FString Proof135Path = FPaths::ProjectDir() / TEXT("Docs/evidence/android-mobile-states-20261221-135/ui_state_proof.log");
	FString Log135;
	TestTrue(TEXT("135 percent rendered mobile state proof log exists"), FFileHelper::LoadFileToString(Log135, *Proof135Path));
	TestTrue(TEXT("135 percent proof ran with text 135 and interface scale 80"),
		Log135.Contains(TEXT("MOBILE UI STATE PROOF config textPercent=135 interfaceScalePercent=80")));
	TestTrue(TEXT("135 percent proof ends with overall PASS"),
		Log135.Contains(TEXT("MOBILE UI STATE PROOF DONE result=PASS fails=0 states=5")));
	TestFalse(TEXT("135 percent proof has no issues"), Log135.Contains(TEXT("kind=issue")));
	const TCHAR* States135[] = { TEXT("waiting"), TEXT("reserved_sold"), TEXT("fusion"), TEXT("contract"), TEXT("levelup") };
	for (const TCHAR* State : States135)
	{
		TestTrue(*FString::Printf(TEXT("135 percent %s PASS at 1600x720"), State),
			Log135.Contains(FString::Printf(TEXT("MOBILE UI STATE PROOF state=%s result=PASS fails=0 viewport=1600x720"), State)));
	}
	int32 RecipePages135 = 0;
	TArray<FString> Log135Lines;
	Log135.ParseIntoArrayLines(Log135Lines);
	for (const FString& Line : Log135Lines)
	{
		if (!Line.Contains(TEXT("MOBILE UI STATE PROOF recipe_page state=fusion page="))) continue;
		++RecipePages135;
		TestTrue(*FString::Printf(TEXT("135 percent recipe page complete (%s)"), *Line.Mid(38, 28)),
			Line.Contains(TEXT("formulaFits=1 formulaInside=1 descriptionFits=1 descriptionInside=1 clipped=0")));
	}
	TestEqual(TEXT("135 percent proof measures all five fusion recipe pages"), RecipePages135, 5);
	TestTrue(TEXT("135 percent recipe page 2 Thermoschock-Darts is complete"),
		Log135.Contains(TEXT("recipe_page state=fusion page=2/5 name=\"Thermoschock-Darts\""))
		&& Log135.Contains(TEXT("description=\"Dartpfeile entzünden und verlangsamen Gegner.\" formulaFits=1 formulaInside=1 descriptionFits=1 descriptionInside=1 clipped=0")));
	// Live 135 % run with the real floating Slate Chat button visible in the
	// shop footer states. The proof measures the actual Chat button geometry
	// and fails if the footer reserve is removed (Fertig slides under Chat).
	const FString ProofChatPath = FPaths::ProjectDir() / TEXT("Docs/evidence/android-mobile-states-20261221-chat/ui_state_proof.log");
	FString LogChat;
	TestTrue(TEXT("live chat proof log exists"), FFileHelper::LoadFileToString(LogChat, *ProofChatPath));
	TestTrue(TEXT("live chat proof ran with text 135 and interface scale 80"),
		LogChat.Contains(TEXT("MOBILE UI STATE PROOF config textPercent=135 interfaceScalePercent=80")));
	TestTrue(TEXT("live chat proof ends with overall PASS"),
		LogChat.Contains(TEXT("MOBILE UI STATE PROOF DONE result=PASS fails=0 states=5")));
	TestFalse(TEXT("live chat proof has no issues"), LogChat.Contains(TEXT("kind=issue")));
	TestFalse(TEXT("live chat proof reports no overlapped shop button"),
		LogChat.Contains(TEXT("shop_button_overlapped_by_chat")));
	const TCHAR* ChatStates[] = { TEXT("reserved_sold"), TEXT("fusion"), TEXT("contract"), TEXT("levelup") };
	for (const TCHAR* ChatState : ChatStates)
	{
		TestTrue(*FString::Printf(TEXT("live chat visible in %s"), ChatState),
			LogChat.Contains(FString::Printf(TEXT("MOBILE UI STATE PROOF chat state=%s visible=1 rect=1495.7,662.0,92.3,46.0"), ChatState)));
		TestTrue(*FString::Printf(TEXT("live chat state %s PASS at 1600x720"), ChatState),
			LogChat.Contains(FString::Printf(TEXT("MOBILE UI STATE PROOF state=%s result=PASS fails=0 viewport=1600x720"), ChatState)));
	}
	TestTrue(TEXT("live chat reserved_sold measures Fertig left of Chat"),
		LogChat.Contains(TEXT("button state=reserved_sold group=hud text=\"Fertig\" rect=1256.7,656.8,128.6,49.7 enabled=1 textInside=1 textFits=1")));
	TestTrue(TEXT("live chat fusion measures Fertig left of Chat"),
		LogChat.Contains(TEXT("button state=fusion group=hud text=\"Fertig\" rect=1242.0,658.3,124.2,48.5 enabled=1 textInside=1 textFits=1")));
	TestTrue(TEXT("live chat contract measures Fertig left of Chat"),
		LogChat.Contains(TEXT("button state=contract group=hud text=\"Fertig\" rect=1267.6,656.5,129.4,49.9 enabled=1 textInside=1 textFits=1")));
	TestTrue(TEXT("live chat levelup measures cards left of Chat"),
		LogChat.Contains(TEXT("button state=levelup group=hud text=\"\" rect=943.7,539.6,447.5,160.9 enabled=1 textInside=0 textFits=0")));
	TestTrue(TEXT("live chat levelup keeps third effect readable"),
		LogChat.Contains(TEXT("effect state=levelup index=2 text=\"−12 % Abklingzeit der Heldenfähigkeit\" rect=955.6,620.6,423.8,30.0 desired=389.0,30.0 fits=1")));

	// Live wave-1 run with bounty panel and elite bar on screen: measured Slate
	// rectangles show the panels separated (bounty bottom 245.63, elite top 252.28).
	const FString BountyLayoutPath = FPaths::ProjectDir() / TEXT("Docs/evidence/android-bounty-proof-20261221/hud_layout.txt");
	FString BountyLayout;
	TestTrue(TEXT("live bounty HUD layout trace exists"), FFileHelper::LoadFileToString(BountyLayout, *BountyLayoutPath));
	TestTrue(TEXT("live bounty run measured bounty and elite panels separated"),
		BountyLayout.Contains(TEXT("bounty=672.13,122.31,255.74,123.32 boss=672.13,252.28,255.74,48.")));
	return true;
}
#endif
