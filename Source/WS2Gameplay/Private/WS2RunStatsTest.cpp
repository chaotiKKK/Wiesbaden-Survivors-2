#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/ArrangedChildren.h"
#include "Layout/Geometry.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2Hud.h"
#include "WS2InterfaceStyle.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2RunDamage.h"
#include "WS2RunState.h"
#include "WS2WaveDirector.h"
#include "Widgets/SWidget.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

struct FWS2RunStatsTestAccess
{
	static void PrepareMode(AWS2GameMode& Mode, AWS2GameState* Net, AWS2Crowd* Crowd, AWS2Arena* Arena,
		AWS2PlayerPawn* A, AWS2PlayerPawn* B, AWS2PlayerController* Host, AWS2PlayerController* Guest)
	{
		Mode.NetState = Net;
		Mode.PlayerPawn = A;
		Mode.PlayerPawns = { A, B };
		Mode.ControllerPawns.Add(Host, A);
		Mode.ControllerPawns.Add(Guest, B);
		Mode.Crowd = Crowd;
		Mode.Arena = Arena;
		Mode.Director = NewObject<UWS2WaveDirector>(&Mode);
		Mode.AddInstanceComponent(Mode.Director);
		Mode.bWorldReady = true;
		Mode.State.Wave = 1;
		Mode.State.Materials = Mode.StartingMaterials;
	}
	static void UpdateNetState(AWS2GameMode& Mode) { Mode.UpdateNetState(); }
	static void SetOutcome(AWS2GameMode& Mode, EWS2RunOutcome Outcome) { Mode.State.Outcome = Outcome; }
	static void ResetRunState(AWS2GameMode& Mode)
	{
		Mode.State = FWS2RunState();
		Mode.State.Wave = 1;
		Mode.State.Materials = Mode.StartingMaterials;
	}
};

namespace
{
	/** Real Slate arrange pass: stores the geometry Slate computes for every visible widget. */
	void ArrangeRunHudTree(const TSharedRef<SWidget>& Widget, const FGeometry& Geometry,
		TMap<const SWidget*, FGeometry>& Out)
	{
		Out.Add(&Widget.Get(), Geometry);
		FArrangedChildren Arranged(EVisibility::Visible);
		Widget->ArrangeChildren(Geometry, Arranged, true);
		for (int32 Index = 0; Index < Arranged.Num(); ++Index)
		{
			ArrangeRunHudTree(Arranged[Index].Widget, Arranged[Index].Geometry, Out);
		}
	}

	void LayoutRunHud(const TSharedRef<SWS2Hud>& Hud, const FVector2D& Viewport,
		TMap<const SWidget*, FGeometry>& Out)
	{
		Out.Reset();
		Hud->SlatePrepass(1.f);
		ArrangeRunHudTree(Hud, FGeometry::MakeRoot(Viewport, FSlateLayoutTransform(1.f)), Out);
	}

	FSlateRect RunHudRect(const FGeometry& Geometry)
	{
		const FVector2D Position = Geometry.LocalToAbsolute(FVector2D::ZeroVector);
		const FVector2D Size = Geometry.GetAbsoluteSize();
		return FSlateRect(Position.X, Position.Y, Position.X + Size.X, Position.Y + Size.Y);
	}

	bool RunHudRectInside(const FSlateRect& Inner, const FSlateRect& Outer, float Tolerance = 1.f)
	{
		return Inner.Left >= Outer.Left - Tolerance && Inner.Right <= Outer.Right + Tolerance
			&& Inner.Top >= Outer.Top - Tolerance && Inner.Bottom <= Outer.Bottom + Tolerance;
	}

	bool FindRunHudGeometry(const TMap<const SWidget*, FGeometry>& Map, const TSharedPtr<SWidget>& Widget,
		FGeometry& Out)
	{
		if (const FGeometry* Found = Widget.IsValid() ? Map.Find(Widget.Get()) : nullptr)
		{
			Out = *Found;
			return true;
		}
		return false;
	}

	/** Every arranged STextBlock with text: used to prove result lines never overlap. */
	void CollectArrangedRunText(const TSharedRef<SWidget>& Widget, const TMap<const SWidget*, FGeometry>& Arranged,
		TArray<TPair<FSlateRect, FString>>& Out)
	{
		if (!Arranged.Contains(&Widget.Get()))
		{
			return;
		}
		if (Widget->GetType() == FName(TEXT("STextBlock")))
		{
			const FString Text = static_cast<const STextBlock*>(&Widget.Get())->GetText().ToString().TrimStartAndEnd();
			if (!Text.IsEmpty())
			{
				Out.Emplace(RunHudRect(*Arranged.Find(&Widget.Get())), Text);
			}
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				CollectArrangedRunText(Children->GetChildAt(Index), Arranged, Out);
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2RunDamageBreakdownTest, "WS2.UI.Result.DamageBreakdown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2RunDamageBreakdownTest::RunTest(const FString& Parameters)
{
	// Pure overview builder: sorted rows, German labels, shares of the full total.
	TArray<FWS2WaveWeaponReport> Weapons;
	{
		FWS2WaveWeaponReport Shotgun;
		Shotgun.WeaponId = TEXT("shotgun");
		Shotgun.WeaponName = TEXT("Schrotflinte");
		Shotgun.DamageDealt = 250.0;
		Weapons.Add(Shotgun);
		FWS2WaveWeaponReport Pistol;
		Pistol.WeaponId = TEXT("pistol");
		Pistol.WeaponName = TEXT("Dienstpistole");
		Pistol.DamageDealt = 600.0;
		Weapons.Add(Pistol);
	}
	const WS2RunDamage::FSummary Summary = WS2RunDamage::Build(Weapons, 100.0, 50.0);
	TestEqual(TEXT("total adds weapons, ability and unattributed"), Summary.Total, 1000.0);
	TestEqual(TEXT("all four sources counted"), Summary.SourceCount, 4);
	TestEqual(TEXT("no hidden source"), Summary.HiddenCount, 0);
	TestEqual(TEXT("all four rows visible"), Summary.Lines.Num(), 4);
	if (Summary.Lines.Num() == 4)
	{
		TestEqual(TEXT("highest damage first"), Summary.Lines[0].Label, FString(TEXT("Dienstpistole")));
		TestTrue(TEXT("weapon share in percent"), FMath::IsNearlyEqual(Summary.Lines[0].Share, 60.0, 1e-6));
		TestEqual(TEXT("second row"), Summary.Lines[1].Label, FString(TEXT("Schrotflinte")));
		TestTrue(TEXT("second share"), FMath::IsNearlyEqual(Summary.Lines[1].Share, 25.0, 1e-6));
		TestEqual(TEXT("ability row named in German"), Summary.Lines[2].Label, FString(TEXT("Heldenfähigkeit")));
		TestTrue(TEXT("ability share"), FMath::IsNearlyEqual(Summary.Lines[2].Share, 10.0, 1e-6));
		TestEqual(TEXT("unattributed row named in German"), Summary.Lines[3].Label, FString(TEXT("Ohne Zuordnung")));
		TestTrue(TEXT("unattributed share"), FMath::IsNearlyEqual(Summary.Lines[3].Share, 5.0, 1e-6));
		TestFalse(TEXT("no aggregate row with few sources"), Summary.Lines[3].bAggregate);
		TestEqual(TEXT("line formatting"), WS2RunDamage::FormatLine(Summary.Lines[0]),
			FString(TEXT("Dienstpistole · 600 Schaden · 60 %")));
		TestEqual(TEXT("ability line formatting"), WS2RunDamage::FormatLine(Summary.Lines[2]),
			FString(TEXT("Heldenfähigkeit · 100 Schaden · 10 %")));
	}
	TestEqual(TEXT("panel heading"), WS2RunDamage::PanelHeading(), FString(TEXT("SCHADEN JE QUELLE")));

	// Zero, negative, non-finite and unlabelled rows never count.
	{
		TArray<FWS2WaveWeaponReport> Bad;
		FWS2WaveWeaponReport Zero;
		Zero.WeaponId = TEXT("zero");
		Zero.WeaponName = TEXT("Null");
		Bad.Add(Zero);
		FWS2WaveWeaponReport Neg;
		Neg.WeaponId = TEXT("neg");
		Neg.WeaponName = TEXT("Negativ");
		Neg.DamageDealt = -50.0;
		Bad.Add(Neg);
		FWS2WaveWeaponReport Nan;
		Nan.WeaponId = TEXT("nan");
		Nan.WeaponName = TEXT("Nan");
		Nan.DamageDealt = NAN;
		Bad.Add(Nan);
		FWS2WaveWeaponReport Unlabelled;
		Unlabelled.DamageDealt = 30.0;
		Bad.Add(Unlabelled);
		const WS2RunDamage::FSummary None = WS2RunDamage::Build(Bad, -1.0, 0.0);
		TestTrue(TEXT("no positive labelled source means empty overview"), None.IsEmpty());
		TestEqual(TEXT("empty overview has no rows"), None.Lines.Num(), 0);
		TestEqual(TEXT("empty overview total is zero"), None.Total, 0.0);
	}

	// Duplicate labels merge; weapon id is the fallback label; ties sort by name.
	{
		TArray<FWS2WaveWeaponReport> Rows;
		FWS2WaveWeaponReport A;
		A.WeaponId = TEXT("pistol");
		A.WeaponName = TEXT("Dienstpistole");
		A.DamageDealt = 10.0;
		Rows.Add(A);
		FWS2WaveWeaponReport B;
		B.WeaponId = TEXT("pistol_fused");
		B.WeaponName = TEXT("Dienstpistole");
		B.DamageDealt = 30.0;
		Rows.Add(B);
		FWS2WaveWeaponReport C;
		C.WeaponId = TEXT("idonly");
		C.DamageDealt = 40.0;
		Rows.Add(C);
		FWS2WaveWeaponReport D;
		D.WeaponId = TEXT("b");
		D.WeaponName = TEXT("Beta");
		D.DamageDealt = 40.0;
		Rows.Add(D);
		const WS2RunDamage::FSummary Merged = WS2RunDamage::Build(Rows, 0.0, 0.0);
		TestEqual(TEXT("merged total"), Merged.Total, 120.0);
		TestEqual(TEXT("three rows after merging the repeated label"), Merged.SourceCount, 3);
		if (TestEqual(TEXT("three visible rows"), Merged.Lines.Num(), 3))
		{
			TestEqual(TEXT("tie sorts by label: Beta first"), Merged.Lines[0].Label, FString(TEXT("Beta")));
			TestEqual(TEXT("merged duplicate label row in tie order"), Merged.Lines[1].Label, FString(TEXT("Dienstpistole")));
			TestEqual(TEXT("duplicate damages are added"), Merged.Lines[1].Damage, 40.0);
			TestEqual(TEXT("id fallback label used without name"), Merged.Lines[2].Label, FString(TEXT("idonly")));
		}
	}

	// Limit: top five sources stay individual, the rest becomes one aggregate row.
	{
		TArray<FWS2WaveWeaponReport> Many;
		for (int32 Index = 0; Index < 8; ++Index)
		{
			FWS2WaveWeaponReport Row;
			Row.WeaponId = FString::Printf(TEXT("w%d"), Index);
			Row.WeaponName = FString::Printf(TEXT("Waffe %d"), Index);
			Row.DamageDealt = static_cast<double>(100 - Index * 10);
			Many.Add(Row);
		}
		// Weapons: 100, 90, 80, 70, 60, 50, 40, 30 = 520; ability 20; unattributed 10; total 550.
		const WS2RunDamage::FSummary Limited = WS2RunDamage::Build(Many, 20.0, 10.0);
		TestEqual(TEXT("ten sources counted"), Limited.SourceCount, 10);
		TestEqual(TEXT("five sources plus one aggregate row"), Limited.Lines.Num(), 6);
		TestEqual(TEXT("total over all sources"), Limited.Total, 550.0);
		if (Limited.Lines.Num() == 6)
		{
			TestEqual(TEXT("first source"), Limited.Lines[0].Label, FString(TEXT("Waffe 0")));
			TestTrue(TEXT("visible share refers to the full total"),
				FMath::IsNearlyEqual(Limited.Lines[0].Share, 100.0 / 550.0 * 100.0, 1e-6));
			TestTrue(TEXT("aggregate row is marked"), Limited.Lines[5].bAggregate);
			TestEqual(TEXT("aggregate row names the hidden count"), Limited.Lines[5].Label, FString(TEXT("Weitere Quellen (5)")));
			TestEqual(TEXT("aggregate damage sums the hidden sources"), Limited.Lines[5].Damage, 150.0);
			TestTrue(TEXT("aggregate share refers to the full total"),
				FMath::IsNearlyEqual(Limited.Lines[5].Share, 150.0 / 550.0 * 100.0, 1e-6));
			TestTrue(TEXT("aggregate line formatted in German"),
				WS2RunDamage::FormatLine(Limited.Lines[5]).StartsWith(TEXT("Weitere Quellen (5) · 150 Schaden · 27 %")));
			double SumShare = 0.0;
			for (const WS2RunDamage::FLine& Line : Limited.Lines)
			{
				SumShare += Line.Share;
			}
			TestTrue(TEXT("visible and aggregate shares add up to 100 percent"), FMath::IsNearlyEqual(SumShare, 100.0, 1e-6));
		}
		TestEqual(TEXT("hidden count"), Limited.HiddenCount, 5);
		TestEqual(TEXT("hidden damage"), Limited.HiddenDamage, 150.0);
		TestTrue(TEXT("hidden share"), FMath::IsNearlyEqual(Limited.HiddenShare, 150.0 / 550.0 * 100.0, 1e-6));
	}

	// A tiny non-zero share prints as "<1 %" instead of 0 %.
	{
		TArray<FWS2WaveWeaponReport> Rows;
		FWS2WaveWeaponReport Big;
		Big.WeaponId = TEXT("big");
		Big.WeaponName = TEXT("Große Waffe");
		Big.DamageDealt = 999.0;
		Rows.Add(Big);
		const WS2RunDamage::FSummary Tiny = WS2RunDamage::Build(Rows, 1.0, 0.0);
		if (TestEqual(TEXT("two rows for the tiny share"), Tiny.Lines.Num(), 2))
		{
			TestEqual(TEXT("tiny share is not shown as zero"), WS2RunDamage::FormatLine(Tiny.Lines[1]),
				FString(TEXT("Heldenfähigkeit · 1 Schaden · <1 %")));
		}
	}

	// Result panel reads the state data: visible on victory and defeat, hidden otherwise.
	FWS2RunState State;
	State.Outcome = EWS2RunOutcome::Defeat;
	State.Wave = 7;
	State.Level = 5;
	State.WaveTarget = 20;
	State.bCanRestartRun = true;
	State.WeaponName = TEXT("Dienstpistole");
	State.RunBestWeaponName = TEXT("Dienstpistole");
	State.RunBestWeaponDamage = 600.0;
	State.RunDamageByWeapon = Weapons;
	State.RunAbilityDamage = 100.0;
	State.RunUnattributedDamage = 50.0;
	TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>(State);
	TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(Model).MobileLayout(false);
	const FString Expected = TEXT("Dienstpistole · 600 Schaden · 60 %\nSchrotflinte · 250 Schaden · 25 %\n")
		TEXT("Heldenfähigkeit · 100 Schaden · 10 %\nOhne Zuordnung · 50 Schaden · 5 %");
	TestEqual(TEXT("defeat panel lists every source sorted with share"), Hud->GetResultDamageBreakdownTextForTest(), Expected);
	Model->Outcome = EWS2RunOutcome::Victory;
	TestEqual(TEXT("victory panel shows the same overview"), Hud->GetResultDamageBreakdownTextForTest(), Expected);
	TSharedRef<SWS2Hud> MobileHud = SNew(SWS2Hud).State(Model).MobileLayout(true);
	TestEqual(TEXT("mobile panel uses the same overview"), MobileHud->GetResultDamageBreakdownTextForTest(), Expected);
	Model->RunDamageByWeapon.Reset();
	Model->RunAbilityDamage = 0.0;
	Model->RunUnattributedDamage = 0.0;
	TestTrue(TEXT("overview is empty without damage data"), Hud->GetResultDamageBreakdownTextForTest().IsEmpty());
	Model->RunDamageByWeapon = Weapons;
	Model->Outcome = EWS2RunOutcome::InProgress;
	TestTrue(TEXT("overview only appears on the result screen"), Hud->GetResultDamageBreakdownTextForTest().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2RunDamageLayoutTest, "WS2.UI.Result.DamageBreakdownLayout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2RunDamageLayoutTest::RunTest(const FString& Parameters)
{
	if (!FSlateApplication::IsInitialized())
	{
		AddError(TEXT("Slate application is required for the result layout test"));
		return false;
	}
	// Ten sources: eight weapons plus ability and unattributed damage. The top
	// five stay individual, the other five are bundled into one aggregate row.
	TArray<FWS2WaveWeaponReport> Weapons;
	const auto AddWeapon = [&Weapons](const TCHAR* Id, const TCHAR* Name, double Damage)
	{
		FWS2WaveWeaponReport Row;
		Row.WeaponId = Id;
		Row.WeaponName = Name;
		Row.DamageDealt = Damage;
		Weapons.Add(Row);
	};
	AddWeapon(TEXT("pistol"), TEXT("Dienstpistole"), 12500.0);
	AddWeapon(TEXT("shotgun"), TEXT("Schrotflinte"), 9800.0);
	AddWeapon(TEXT("smg"), TEXT("MP Rheingau"), 7600.0);
	AddWeapon(TEXT("chaingun"), TEXT("Kettenkanone"), 6100.0);
	AddWeapon(TEXT("sniper"), TEXT("Scharfschützengewehr"), 4900.0);
	AddWeapon(TEXT("flamer"), TEXT("Feuerwehrflammer"), 3700.0);
	AddWeapon(TEXT("medgun"), TEXT("Medi-Strahler"), 2600.0);
	AddWeapon(TEXT("shredder"), TEXT("Schredder"), 1800.0);

	FWS2RunState State;
	State.Outcome = EWS2RunOutcome::Defeat;
	State.RunSerial = 1;
	State.Wave = 20;
	State.WavesCleared = 20;
	State.Level = 12;
	State.WaveTarget = 20;
	State.bCanRestartRun = true;
	State.HeroName = TEXT("Leonidas");
	State.ArenaName = TEXT("KURPARK");
	State.WeaponName = TEXT("Dienstpistole");
	State.RunBestWeaponName = TEXT("Dienstpistole");
	State.RunBestWeaponDamage = 12500.0;
	State.ProfileLevelBefore = 1;
	State.ProfileLevel = 11;
	State.RunSummaryXpGain = 154;
	State.bRunSummaryNewBest = true;
	State.bRunSummaryProfileApplied = true;
	State.RunSummaryMedal = 2;
	State.RunUnlockedArenas = TEXT("INNENSTADT, SCHLACHTHOF, FORSCHUNGSLABOR, RHEINUFER, WARMER DAMM, NEROBERG-ARENA");
	State.BestWave = 20;
	State.NextArenaName = FString();
	State.NextArenaLevel = 0;
	State.bRunReportAvailable = true;
	State.RunReportSummary = TEXT("Bericht · Sieg · Standard · KURPARK · Leonidas · Welle 20/20 · 00:15 · 4 Kills · Tod: — · Schaden: Dienstpistole 12500, Schrotflinte 9800, MP Rheingau 7600, Kettenkanone 6100, Scharfschützengewehr 4900, Feuerwehrflammer 3700, Medi-Strahler 2600, Schredder 1800, Löschwasserstrahl 91 · Käufe: 0 · Fusionen: 0 · Material: 46 +45 +0 = 99 · Profil: 1 auf 11 · +154 XP · Bestwelle 20 · Medaille 2");
	State.DeathCauseText = TEXT("Brut · Kontakt · 110 Schaden");
	State.DeathTipText = TEXT("Bleib in Bewegung und lass Gegner nicht an dich heran; Ausweichen verschafft kurz Schutz.");
	State.RunDamageByWeapon = Weapons;
	State.RunAbilityDamage = 4200.0;
	State.RunUnattributedDamage = 900.0;

	const WS2RunDamage::FSummary Summary = WS2RunDamage::Build(State.RunDamageByWeapon,
		State.RunAbilityDamage, State.RunUnattributedDamage);
	if (!TestEqual(TEXT("ten sources produce five rows plus the aggregate row"), Summary.Lines.Num(), 6))
	{
		return false;
	}
	FString ExpectedText;
	for (const WS2RunDamage::FLine& Line : Summary.Lines)
	{
		if (!ExpectedText.IsEmpty())
		{
			ExpectedText += TEXT("\n");
		}
		ExpectedText += WS2RunDamage::FormatLine(Line);
	}
	TestTrue(TEXT("aggregate row names the five hidden sources"),
		ExpectedText.Contains(TEXT("Weitere Quellen (5) · 13200 Schaden · ")));

	TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>(State);
	const int32 PreviousPercent = WS2InterfaceStyle::TextPercent();
	const auto CheckLayout = [&](const TCHAR* Label, bool bMobile, int32 TextPercent, const FVector2D& Viewport,
		bool bExpectVisible)
	{
		WS2InterfaceStyle::SetTextPercent(TextPercent);
		// Bind restart like the controller does, so the real restart button renders.
		const FSimpleDelegate RestartBound = FSimpleDelegate::CreateLambda([]() {});
		TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(Model).MobileLayout(bMobile).OnRestartRun(RestartBound);
		TMap<const SWidget*, FGeometry> Arranged;
		LayoutRunHud(Hud, Viewport, Arranged);
		// Second pass like the game loop: the scale box settles on the second frame.
		LayoutRunHud(Hud, Viewport, Arranged);
		const TSharedPtr<STextBlock> Heading = Hud->GetResultDamageBreakdownHeadingWidgetForTest();
		const TSharedPtr<STextBlock> Text = Hud->GetResultDamageBreakdownTextWidgetForTest();
		if (!TestTrue(*FString::Printf(TEXT("%s: breakdown widgets were created"), Label),
			Heading.IsValid() && Text.IsValid()))
		{
			WS2InterfaceStyle::SetTextPercent(PreviousPercent);
			return;
		}
		FGeometry HeadingGeo;
		FGeometry TextGeo;
		const bool bHeadingArranged = FindRunHudGeometry(Arranged, Heading, HeadingGeo);
		const bool bTextArranged = FindRunHudGeometry(Arranged, Text, TextGeo);
		if (!bExpectVisible)
		{
			TestFalse(*FString::Printf(TEXT("%s: heading is collapsed without damage data"), Label), bHeadingArranged);
			TestFalse(*FString::Printf(TEXT("%s: breakdown text is collapsed without damage data"), Label), bTextArranged);
			WS2InterfaceStyle::SetTextPercent(PreviousPercent);
			return;
		}
		const TSharedPtr<SWidget> ResultPanel = Hud->GetResultPanelWidgetForTest();
		const TSharedPtr<SScrollBox> ResultScroll = Hud->GetResultScrollWidgetForTest();
		FGeometry PanelGeo;
		if (!TestTrue(*FString::Printf(TEXT("%s: result panel widget exists and is arranged"), Label),
			ResultPanel.IsValid() && FindRunHudGeometry(Arranged, ResultPanel, PanelGeo)))
		{
			WS2InterfaceStyle::SetTextPercent(PreviousPercent);
			return;
		}
		if (bMobile)
		{
			TestTrue(*FString::Printf(TEXT("%s: touch result panel scrolls instead of shrinking"), Label),
				ResultScroll.IsValid() && Arranged.Contains(ResultScroll.Get()));
		}
		else
		{
			TestFalse(*FString::Printf(TEXT("%s: desktop result panel keeps the fitted layout without scroll box"), Label),
				ResultScroll.IsValid());
		}
		if (!TestTrue(*FString::Printf(TEXT("%s: heading and breakdown text are arranged on the visible result panel"), Label),
			bHeadingArranged && bTextArranged))
		{
			WS2InterfaceStyle::SetTextPercent(PreviousPercent);
			return;
		}
		TestEqual(*FString::Printf(TEXT("%s: arranged heading reads SCHADEN JE QUELLE"), Label),
			Heading->GetText().ToString(), WS2RunDamage::PanelHeading());
		const FString ArrangedText = Text->GetText().ToString();
		const auto CollapseSpaces = [](const FString& Value)
		{
			FString Out;
			for (const TCHAR Ch : Value)
			{
				if (Ch == TEXT('\n') || Ch == TEXT('\r') || Ch == TEXT('\t'))
				{
					Out += TEXT(' ');
				}
				else if (Ch != TEXT(' ') || !Out.EndsWith(TEXT(" ")))
				{
					Out += Ch;
				}
			}
			return Out.TrimStartAndEnd();
		};
		if (TextPercent <= 100)
		{
			TestEqual(*FString::Printf(TEXT("%s: arranged block shows every row and the aggregate row"), Label),
				ArrangedText, ExpectedText);
		}
		else
		{
			// Above 100 % long rows wrap onto continuation lines; every word and
			// row must still be present in the same order.
			TestEqual(*FString::Printf(TEXT("%s: wrapped block keeps every row and the aggregate row"), Label),
				CollapseSpaces(ArrangedText), CollapseSpaces(ExpectedText));
		}
		const FSlateRect HeadingRect = RunHudRect(HeadingGeo);
		const FSlateRect TextRect = RunHudRect(TextGeo);
		const FSlateRect ViewRect(0.f, 0.f, static_cast<float>(Viewport.X), static_cast<float>(Viewport.Y));
		TestTrue(*FString::Printf(TEXT("%s: heading has a visible size"), Label),
			HeadingRect.Right - HeadingRect.Left > 1.f && HeadingRect.Bottom - HeadingRect.Top > 1.f);
		TestTrue(*FString::Printf(TEXT("%s: breakdown text has a visible size"), Label),
			TextRect.Right - TextRect.Left > 1.f && TextRect.Bottom - TextRect.Top > 1.f);
		const FSlateRect PanelRect = RunHudRect(PanelGeo);
		TestTrue(*FString::Printf(TEXT("%s: heading and breakdown stay inside the panel horizontally"), Label),
			HeadingRect.Left >= PanelRect.Left - 1.f && HeadingRect.Right <= PanelRect.Right + 1.f
			&& TextRect.Left >= PanelRect.Left - 1.f && TextRect.Right <= PanelRect.Right + 1.f);
		TestTrue(*FString::Printf(TEXT("%s: heading and breakdown text do not overlap"), Label),
			HeadingRect.Bottom <= TextRect.Top + 1.f);
		FGeometry CoachGeo;
		if (TestTrue(*FString::Printf(TEXT("%s: death coach is arranged below the breakdown"), Label),
			FindRunHudGeometry(Arranged, Hud->GetDeathCoachWidgetForTest(), CoachGeo)))
		{
			const FSlateRect CoachRect = RunHudRect(CoachGeo);
			TestTrue(*FString::Printf(TEXT("%s: breakdown text does not overlap the death coach"), Label),
				TextRect.Bottom <= CoachRect.Top + 1.f);
		}
		if (bMobile)
		{
			// Touch keeps the full design size: the panel is taller than the
			// 720 px viewport and scrolls. Both the breakdown block and the death
			// coach must be reachable inside the viewport by scrolling to them.
			TestTrue(*FString::Printf(TEXT("%s: panel covers the viewport height"), Label),
				PanelRect.Bottom - PanelRect.Top >= ViewRect.Bottom - 17.f);
			TestTrue(*FString::Printf(TEXT("%s: touch panel content is taller than the view and scrolls"), Label),
				TextRect.Bottom > ViewRect.Bottom || RunHudRect(CoachGeo).Bottom > ViewRect.Bottom);
			const auto ScrollToWidget = [&](const TSharedPtr<SWidget>& Target)
			{
				if (!ResultScroll.IsValid() || !Target.IsValid()) return;
				FGeometry ScrollGeo;
				if (FindRunHudGeometry(Arranged, ResultScroll, ScrollGeo))
				{
					ResultScroll->Tick(ScrollGeo, 0.0, 0.016f);
				}
				ResultScroll->ScrollDescendantIntoView(Target, false, EDescendantScrollDestination::TopOrLeft, 12.f);
				if (FindRunHudGeometry(Arranged, ResultScroll, ScrollGeo))
				{
					ResultScroll->Tick(ScrollGeo, 0.0, 0.016f);
				}
				LayoutRunHud(Hud, Viewport, Arranged);
				LayoutRunHud(Hud, Viewport, Arranged);
			};
			ScrollToWidget(Heading);
			FGeometry ScrolledHeadingGeo;
			FGeometry ScrolledTextGeo;
			if (TestTrue(*FString::Printf(TEXT("%s: heading and breakdown are arranged after scrolling to the block"), Label),
				FindRunHudGeometry(Arranged, Heading, ScrolledHeadingGeo) && FindRunHudGeometry(Arranged, Text, ScrolledTextGeo)))
			{
				const FSlateRect ScrolledHeadingRect = RunHudRect(ScrolledHeadingGeo);
				const FSlateRect ScrolledTextRect = RunHudRect(ScrolledTextGeo);
				TestTrue(*FString::Printf(TEXT("%s: heading is visible inside the viewport after scrolling to the block"), Label),
					RunHudRectInside(ScrolledHeadingRect, ViewRect));
				// At 100 % the whole block fits below the heading; at 135 % the wrapped
				// block is taller than the view and scrolls line by line, so its top
				// must be visible right below the heading and the rest is reachable.
				TestTrue(*FString::Printf(TEXT("%s: breakdown block starts inside the viewport below the heading after scrolling to it"), Label),
					ScrolledTextRect.Left >= ViewRect.Left - 1.f && ScrolledTextRect.Right <= ViewRect.Right + 1.f
					&& ScrolledTextRect.Top >= ViewRect.Top - 1.f && ScrolledTextRect.Top >= ScrolledHeadingRect.Bottom - 1.f
					&& ScrolledTextRect.Top < ViewRect.Bottom - 60.f);
				if (ScrolledTextRect.Bottom - ScrolledTextRect.Top <= ViewRect.Bottom - ScrolledTextRect.Top - 2.f)
				{
					TestTrue(*FString::Printf(TEXT("%s: a breakdown block that fits into the view is fully visible after scrolling to it"), Label),
						RunHudRectInside(ScrolledTextRect, ViewRect));
				}
			}
			ScrollToWidget(Hud->GetDeathCoachWidgetForTest());
			FGeometry ScrolledCoachGeo;
			if (TestTrue(*FString::Printf(TEXT("%s: death coach is arranged after scrolling to it"), Label),
				FindRunHudGeometry(Arranged, Hud->GetDeathCoachWidgetForTest(), ScrolledCoachGeo)))
			{
				TestTrue(*FString::Printf(TEXT("%s: death coach is visible inside the viewport after scrolling to it"), Label),
					RunHudRectInside(RunHudRect(ScrolledCoachGeo), ViewRect));
			}
		}
		else
		{
			TestTrue(*FString::Printf(TEXT("%s: heading stays inside the viewport"), Label), RunHudRectInside(HeadingRect, ViewRect));
			TestTrue(*FString::Printf(TEXT("%s: breakdown text stays inside the viewport"), Label), RunHudRectInside(TextRect, ViewRect));
		}
		// No two arranged text blocks of the result panel may overlap: catches
		// under-measured wrapped lines on the scaled or scrolled result panel.
		TArray<TPair<FSlateRect, FString>> Texts;
		CollectArrangedRunText(ResultPanel.ToSharedRef(), Arranged, Texts);
		Texts.Sort([](const TPair<FSlateRect, FString>& A, const TPair<FSlateRect, FString>& B)
		{
			return A.Key.Top < B.Key.Top;
		});
		for (int32 Index = 0; Index < Texts.Num(); ++Index)
		{
			UE_LOG(LogTemp, Display, TEXT("WS2HUDTEXT %s #%d top=%.1f bottom=%.1f left=%.1f right=%.1f text=%s"),
				Label, Index, Texts[Index].Key.Top, Texts[Index].Key.Bottom, Texts[Index].Key.Left, Texts[Index].Key.Right,
				*Texts[Index].Value.Left(48));
		}
		const auto HasResultText = [&Texts](const TCHAR* Needle)
		{
			for (const TPair<FSlateRect, FString>& Item : Texts)
			{
				if (Item.Value.Contains(Needle))
				{
					return true;
				}
			}
			return false;
		};
		// Removing any visible part of the result panel (heading, report, coach,
		// action buttons) must fail this layout test.
		TestTrue(*FString::Printf(TEXT("%s: heading SCHADEN JE QUELLE is rendered in the result panel"), Label),
			HasResultText(TEXT("SCHADEN JE QUELLE")));
		TestTrue(*FString::Printf(TEXT("%s: death coach title is rendered in the result panel"), Label),
			HasResultText(TEXT("TODES-COACH")));
		TestTrue(*FString::Printf(TEXT("%s: run report is rendered in the result panel"), Label),
			HasResultText(TEXT("Bericht ·")));
		TestTrue(*FString::Printf(TEXT("%s: restart button is rendered in the result panel"), Label),
			HasResultText(TEXT("Erneut spielen")));
		TestTrue(*FString::Printf(TEXT("%s: leave button is rendered in the result panel"), Label),
			HasResultText(TEXT("Zum Hauptmenü")));
		for (int32 A = 0; A < Texts.Num(); ++A)
		{
			for (int32 B = A + 1; B < Texts.Num(); ++B)
			{
				const FSlateRect& RA = Texts[A].Key;
				const FSlateRect& RB = Texts[B].Key;
				const float OverlapX = FMath::Min(RA.Right, RB.Right) - FMath::Max(RA.Left, RB.Left);
				const float OverlapY = FMath::Min(RA.Bottom, RB.Bottom) - FMath::Max(RA.Top, RB.Top);
				if (OverlapX > 2.f && OverlapY > 2.f)
				{
					AddError(*FString::Printf(TEXT("%s: result text overlaps: '%s' and '%s' (overlap %.1f x %.1f, y %.1f..%.1f vs %.1f..%.1f)"),
						Label, *Texts[A].Value.Left(40), *Texts[B].Value.Left(40), OverlapX, OverlapY,
						RA.Top, RA.Bottom, RB.Top, RB.Bottom));
				}
			}
		}
		WS2InterfaceStyle::SetTextPercent(PreviousPercent);
	};

	CheckLayout(TEXT("desktop 1920x1080 @100%"), false, 100, FVector2D(1920.f, 1080.f), true);
	CheckLayout(TEXT("desktop 1920x1080 @135%"), false, 135, FVector2D(1920.f, 1080.f), true);
	CheckLayout(TEXT("touch 1600x720 @100%"), true, 100, FVector2D(1600.f, 720.f), true);
	CheckLayout(TEXT("touch 1600x720 @135%"), true, 135, FVector2D(1600.f, 720.f), true);

	// Without any damage the block is collapsed and takes no layout space.
	Model->Outcome = EWS2RunOutcome::Victory;
	Model->RunDamageByWeapon.Reset();
	Model->RunAbilityDamage = 0.0;
	Model->RunUnattributedDamage = 0.0;
	CheckLayout(TEXT("desktop without damage"), false, 100, FVector2D(1920.f, 1080.f), false);
	Model->RunDamageByWeapon = Weapons;
	Model->RunAbilityDamage = 4200.0;
	Model->RunUnattributedDamage = 900.0;
	Model->Outcome = EWS2RunOutcome::InProgress;
	CheckLayout(TEXT("desktop while run is running"), false, 100, FVector2D(1920.f, 1080.f), false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2RunStatsFlowTest, "WS2.RunStats.ResultBreakdown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2RunStatsFlowTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2GameMode* Mode = World->SpawnActor<AWS2GameMode>();
	AWS2GameState* Net = World->SpawnActor<AWS2GameState>();
	AWS2PlayerPawn* A = World->SpawnActor<AWS2PlayerPawn>(FVector(0, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerPawn* B = World->SpawnActor<AWS2PlayerPawn>(FVector(500, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerController* Host = World->SpawnActor<AWS2PlayerController>();
	AWS2PlayerController* Guest = World->SpawnActor<AWS2PlayerController>();
	const bool bLoaded = WS2::FDatabase::Get().EnsureLoaded();
	const WS2::FArenaDef* ArenaDef = bLoaded ? WS2::FDatabase::Get().FindArena(TEXT("innenstadt")) : nullptr;
	const WS2::FEnemyDef* MinionDef = bLoaded ? WS2::FDatabase::Get().FindEnemy(TEXT("runner")) : nullptr;
	if (!Arena || !Crowd || !Mode || !Net || !A || !B || !Host || !Guest || !ArenaDef || !MinionDef)
	{
		AddError(TEXT("Could not set up run-stats test world"));
		World->DestroyWorld(false);
		return false;
	}
	Arena->Configure(*ArenaDef);
	Host->Possess(A);
	Guest->Possess(B);
	FWS2RunStatsTestAccess::PrepareMode(*Mode, Net, Crowd, Arena, A, B, Host, Guest);
	Crowd->Init(Arena, A, Mode);
	Crowd->AddPlayer(B);
	Crowd->BeginWaveReportStats();

	// Resolved, isolated runner next to the shooter; returns false when the hit misses.
	const auto HitFixture = [&](AWS2PlayerPawn* ShooterPawn, const FVector2D& Offset, float Damage,
		const FString& Origin, EWS2WeaponStyle Style) -> bool
	{
		const FVector2D Pos = ShooterPawn->GetArenaPos() + Offset;
		const int32 Slot = Crowd->SpawnEnemy(*MinionDef, Pos, false, true);
		if (!Crowd->GetEnemies().IsValidIndex(Slot) || !Crowd->GetEnemies()[Slot].bAlive)
		{
			return false;
		}
		return Crowd->DamageArea(Pos, 60.f, Damage, false, FString(), 0.f, 0.f, 0.f, 0.f,
			nullptr, Style, false, 0.f, ShooterPawn, 0, Origin) > 0;
	};

	// Pistol kill for player A: full confirmed kill HP as pistol damage.
	const FVector2D KillPos = A->GetArenaPos() + FVector2D(220.f, 0.f);
	const int32 KillSlot = Crowd->SpawnEnemy(*MinionDef, KillPos, false, true);
	if (!TestTrue(TEXT("spawn pistol fixture"),
		Crowd->GetEnemies().IsValidIndex(KillSlot) && Crowd->GetEnemies()[KillSlot].bAlive))
	{
		World->DestroyWorld(false);
		return false;
	}
	const float KillHp = Crowd->GetEnemies()[KillSlot].Hp;
	Crowd->DamageArea(KillPos, 60.f, KillHp + 100.f, false, FString(), 0.f, 0.f, 0.f, 0.f,
		nullptr, EWS2WeaponStyle::Count, false, 0.f, A, 0, TEXT("pistol"));
	// Second weapon, hero ability and a player-attributed hit without weapon origin (Henry style).
	TestTrue(TEXT("shotgun hit lands"), HitFixture(A, FVector2D(0.f, 220.f), 10.f, TEXT("shotgun"), EWS2WeaponStyle::Count));
	TestTrue(TEXT("ability hit lands"), HitFixture(A, FVector2D(-220.f, 0.f), 10.f, TEXT("ability"), EWS2WeaponStyle::Count));
	TestTrue(TEXT("henry-style hit lands"), HitFixture(A, FVector2D(0.f, -220.f), 4.f, FString(), EWS2WeaponStyle::Steel));
	// Damage without any shooter stays global and never lands in a player's overview.
	{
		const FVector2D FreePos = B->GetArenaPos() + FVector2D(0.f, 220.f);
		const int32 FreeSlot = Crowd->SpawnEnemy(*MinionDef, FreePos, false, true);
		if (TestTrue(TEXT("spawn free fixture"),
			Crowd->GetEnemies().IsValidIndex(FreeSlot) && Crowd->GetEnemies()[FreeSlot].bAlive))
		{
			Crowd->DamageArea(FreePos, 60.f, 2.f, false, FString(), 0.f, 0.f, 0.f, 0.f);
		}
	}

	TArray<FWS2WaveWeaponReport> RunRows;
	Crowd->GetRunWeaponDamageByWeapon(A, RunRows);
	TestEqual(TEXT("run rows keep both used weapons"), RunRows.Num(), 2);
	double PistolDamage = 0.0;
	double ShotgunDamage = 0.0;
	for (const FWS2WaveWeaponReport& Row : RunRows)
	{
		if (Row.WeaponId == TEXT("pistol"))
		{
			PistolDamage = Row.DamageDealt;
		}
		else if (Row.WeaponId == TEXT("shotgun"))
		{
			ShotgunDamage = Row.DamageDealt;
		}
	}
	TestTrue(TEXT("pistol credited the kill HP and carries its display name"),
		PistolDamage >= KillHp - 0.5 && !RunRows[0].WeaponName.IsEmpty());
	TestTrue(TEXT("shotgun credited its own partial damage"), ShotgunDamage > 0.0 && ShotgunDamage < 50.0);
	TestTrue(TEXT("pistol row is sorted first"), RunRows[0].WeaponId == TEXT("pistol") && PistolDamage >= ShotgunDamage);
	const double AbilityBefore = Crowd->GetRunAbilityDamage(A);
	const double UnattributedBefore = Crowd->GetRunUnattributedDamageForPlayer(A);
	TestTrue(TEXT("ability damage is tracked per run"), AbilityBefore > 0.0);
	TestTrue(TEXT("player-attributed non-weapon damage is tracked per run"), UnattributedBefore > 0.0);
	TestTrue(TEXT("ability and unattributed damage never enter the weapon rows"),
		PistolDamage + ShotgunDamage >= KillHp - 0.5 && PistolDamage + ShotgunDamage <= KillHp + 11.0);
	{
		TArray<FWS2WaveWeaponReport> RowsB;
		Crowd->GetRunWeaponDamageByWeapon(B, RowsB);
		TestTrue(TEXT("other player has no run weapon rows yet"), RowsB.IsEmpty());
	}
	TestEqual(TEXT("unknown pawn has no ability damage"), Crowd->GetRunAbilityDamage(nullptr), 0.0);
	TestEqual(TEXT("unknown pawn has no unattributed damage"), Crowd->GetRunUnattributedDamageForPlayer(nullptr), 0.0);

	// The result overview built from the live run data: four sources, sorted, shares of 100 %.
	const WS2RunDamage::FSummary RunSummary = WS2RunDamage::Build(RunRows, AbilityBefore, UnattributedBefore);
	TestEqual(TEXT("summary counts both weapons, ability and unattributed"), RunSummary.SourceCount, 4);
	if (TestEqual(TEXT("summary shows four lines"), RunSummary.Lines.Num(), 4))
	{
		TestEqual(TEXT("runtime summary is sorted by damage"), RunSummary.Lines[0].Label, RunRows[0].WeaponName);
		double SumShare = 0.0;
		bool bHasAbility = false;
		bool bHasUnattributed = false;
		for (const WS2RunDamage::FLine& Line : RunSummary.Lines)
		{
			SumShare += Line.Share;
			bHasAbility |= Line.Label == TEXT("Heldenfähigkeit");
			bHasUnattributed |= Line.Label == TEXT("Ohne Zuordnung");
		}
		TestTrue(TEXT("runtime shares add up to 100 percent"), FMath::IsNearlyEqual(SumShare, 100.0, 1e-6));
		TestTrue(TEXT("runtime summary names the ability row"), bHasAbility);
		TestTrue(TEXT("runtime summary names the unattributed row"), bHasUnattributed);
	}

	// A new wave resets wave counters only; run data survives.
	Mode->OnWaveStarted(2, 20.f);
	{
		TArray<FWS2WaveWeaponReport> RowsAfterWave;
		Crowd->GetRunWeaponDamageByWeapon(A, RowsAfterWave);
		TestEqual(TEXT("wave start keeps both run weapon rows"), RowsAfterWave.Num(), 2);
		TestTrue(TEXT("wave start keeps pistol damage"),
			PistolDamage >= KillHp - 0.5 && RowsAfterWave.Num() == 2 && RowsAfterWave[0].DamageDealt >= KillHp - 0.5);
	}
	TestEqual(TEXT("wave start keeps the ability run total"), Crowd->GetRunAbilityDamage(A), AbilityBefore);
	TestEqual(TEXT("wave start keeps the unattributed run total"), Crowd->GetRunUnattributedDamageForPlayer(A), UnattributedBefore);

	// End of run: the replicated row and the HUD state carry the full breakdown.
	FWS2RunStatsTestAccess::SetOutcome(*Mode, EWS2RunOutcome::Defeat);
	FWS2RunStatsTestAccess::UpdateNetState(*Mode);
	const FWS2CoopPlayer* RowA = nullptr;
	const FWS2CoopPlayer* RowB = nullptr;
	for (const FWS2CoopPlayer& Row : Net->Players)
	{
		if (Row.Slot == 0) RowA = &Row;
		if (Row.Slot == 1) RowB = &Row;
	}
	if (TestNotNull(TEXT("coop row for player A"), RowA) && TestNotNull(TEXT("coop row for player B"), RowB))
	{
		TestEqual(TEXT("coop row replicates both weapon rows after the outcome"), RowA->RunWeaponDamageByWeapon.Num(), 2);
		TestEqual(TEXT("coop row replicates the ability total"), RowA->RunAbilityDamage, AbilityBefore);
		TestEqual(TEXT("coop row replicates the unattributed total"), RowA->RunUnattributedDamage, UnattributedBefore);
		TestTrue(TEXT("idle player row stays empty"),
			RowB->RunWeaponDamageByWeapon.IsEmpty() && RowB->RunAbilityDamage == 0.0 && RowB->RunUnattributedDamage == 0.0);
	}
	FWS2RunState HudState;
	Net->BuildHudState(0, HudState);
	TestEqual(TEXT("HUD state carries both weapon rows"), HudState.RunDamageByWeapon.Num(), 2);
	TestEqual(TEXT("HUD state carries the ability total"), HudState.RunAbilityDamage, AbilityBefore);
	TestEqual(TEXT("HUD state carries the unattributed total"), HudState.RunUnattributedDamage, UnattributedBefore);
	{
		TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(MakeShared<FWS2RunState>(HudState)).MobileLayout(false);
		const FString HudText = Hud->GetResultDamageBreakdownTextForTest();
		TestTrue(TEXT("result panel lists the best weapon first with damage and share"),
			HudText.StartsWith(RunRows[0].WeaponName + TEXT(" · ")));
		TestTrue(TEXT("result panel lists the ability row"), HudText.Contains(TEXT("Heldenfähigkeit · ")));
		TestTrue(TEXT("result panel lists the unattributed row"), HudText.Contains(TEXT("Ohne Zuordnung · ")));
	}

	// New run: all run damage starts at zero, first-run values never carry over.
	Crowd->ResetForRun();
	FWS2RunStatsTestAccess::ResetRunState(*Mode);
	Crowd->BeginWaveReportStats();
	{
		TArray<FWS2WaveWeaponReport> RowsA;
		Crowd->GetRunWeaponDamageByWeapon(A, RowsA);
		TestTrue(TEXT("new run clears the weapon rows"), RowsA.IsEmpty());
	}
	TestEqual(TEXT("new run clears the ability total"), Crowd->GetRunAbilityDamage(A), 0.0);
	TestEqual(TEXT("new run clears the unattributed total"), Crowd->GetRunUnattributedDamageForPlayer(A), 0.0);
	float FreshHp = 0.f;
	{
		const FVector2D FreshPos = B->GetArenaPos() + FVector2D(220.f, 0.f);
		const int32 FreshSlot = Crowd->SpawnEnemy(*MinionDef, FreshPos, false, true);
		if (TestTrue(TEXT("spawn second-run fixture"),
			Crowd->GetEnemies().IsValidIndex(FreshSlot) && Crowd->GetEnemies()[FreshSlot].bAlive))
		{
			FreshHp = Crowd->GetEnemies()[FreshSlot].Hp;
			Crowd->DamageArea(FreshPos, 60.f, FreshHp + 50.f, false, FString(), 0.f, 0.f, 0.f, 0.f,
				nullptr, EWS2WeaponStyle::Count, false, 0.f, B, 0, TEXT("pistol"));
		}
	}
	{
		TArray<FWS2WaveWeaponReport> SecondRunB;
		Crowd->GetRunWeaponDamageByWeapon(B, SecondRunB);
		TArray<FWS2WaveWeaponReport> SecondRunA;
		Crowd->GetRunWeaponDamageByWeapon(A, SecondRunA);
		if (TestEqual(TEXT("second run has exactly the one new weapon row"), SecondRunB.Num(), 1))
		{
			TestEqual(TEXT("second run row is the pistol"), SecondRunB[0].WeaponId, FString(TEXT("pistol")));
			TestTrue(TEXT("second run credit starts fresh with the new kill HP"), FreshHp > 0.f
				&& SecondRunB[0].DamageDealt >= FreshHp - 0.5 && SecondRunB[0].DamageDealt <= FreshHp + 1.0);
		}
		TestTrue(TEXT("first player stays empty in the second run"), SecondRunA.IsEmpty());
	}
	FWS2RunStatsTestAccess::SetOutcome(*Mode, EWS2RunOutcome::Victory);
	FWS2RunStatsTestAccess::UpdateNetState(*Mode);
	FWS2RunState HudStateAfterRestart;
	Net->BuildHudState(0, HudStateAfterRestart);
	TestTrue(TEXT("HUD state after the restart has no weapon rows"), HudStateAfterRestart.RunDamageByWeapon.IsEmpty());
	TestEqual(TEXT("HUD state after the restart has no ability total"), HudStateAfterRestart.RunAbilityDamage, 0.0);
	TestEqual(TEXT("HUD state after the restart has no unattributed total"), HudStateAfterRestart.RunUnattributedDamage, 0.0);
	{
		TSharedRef<SWS2Hud> RestartHud = SNew(SWS2Hud).State(MakeShared<FWS2RunState>(HudStateAfterRestart)).MobileLayout(false);
		TestTrue(TEXT("result panel hides the overview when the new run has no damage"),
			RestartHud->GetResultDamageBreakdownTextForTest().IsEmpty());
	}
	FWS2RunState HudStateB;
	Net->BuildHudState(1, HudStateB);
	TestEqual(TEXT("other player's HUD state carries only the second-run row"), HudStateB.RunDamageByWeapon.Num(), 1);

	World->DestroyWorld(false);
	return true;
}

#endif
