#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Engine/World.h"
#include "WS2Data.h"
#include "WS2Hud.h"
#include "WS2InterfaceStyle.h"
#include "WS2HudLayout.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Layout/ArrangedChildren.h"
#include "Layout/Geometry.h"
#include "Widgets/SWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SScrollBox.h"
#include "WS2PlayerPawn.h"
#include "WS2Progression.h"
#include "WS2WeaponFusion.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ShopGuideTest, "WS2.UI.Shop.BuildGuide",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ShopGuideTest::RunTest(const FString& Parameters)
{
	using namespace WS2HudStyle;
	const FString FullBuild = BuildSummary(TEXT("Dienstpistole"), 1, TEXT("Giftblick"), TEXT("Giftglut"), 2);
	TestTrue(TEXT("Build summary names the primary weapon and tier"), FullBuild.Contains(TEXT("DEIN BUILD · Dienstpistole · Stufe 2")));
	TestTrue(TEXT("Build summary names the secondary weapon"), FullBuild.Contains(TEXT("Zweitwaffe: Giftblick")));
	TestTrue(TEXT("Build summary names the fusion goal"), FullBuild.Contains(TEXT("Fusion: Giftglut")));
	TestTrue(TEXT("Build summary counts built-in donors"), FullBuild.Contains(TEXT("2 Zutaten eingebaut")));
	const FString EmptyBuild = BuildSummary(TEXT(""), 0, TEXT(""), TEXT(""), 0);
	TestTrue(TEXT("Empty build falls back to readable placeholders"),
		EmptyBuild.Contains(TEXT("Zweitwaffe: keine")) && EmptyBuild.Contains(TEXT("Fusion: frei kombinierbar")));
	TestFalse(TEXT("Empty build does not mention donors"), EmptyBuild.Contains(TEXT("Zutaten eingebaut")));

	FWS2FusionRecipeView Ready;
	Ready.Id = TEXT("sonnenfeuer");
	Ready.Name = TEXT("Sonnenfeuer");
	Ready.BaseId = TEXT("sonnenstrahl");
	Ready.Requires = { TEXT("flamme") };
	Ready.bReady = true;
	Ready.Progress = 2;
	Ready.Total = 2;
	FWS2FusionRecipeView Started;
	Started.Id = TEXT("dampfstoss");
	Started.Name = TEXT("Dampfstoss");
	Started.BaseId = TEXT("loeschwasser");
	Started.Requires = { TEXT("giftblick") };
	Started.Progress = 1;
	Started.Total = 2;
	FWS2FusionRecipeView Open;
	Open.Id = TEXT("frostkette");
	Open.Name = TEXT("Frostkette");
	Open.BaseId = TEXT("frost");
	Open.Requires = { TEXT("kette") };
	Open.Progress = 0;
	Open.Total = 2;
	TArray<FWS2FusionRecipeView> Recipes = { Ready, Started, Open };

	const FString Overview = FusionOverview(Recipes, true);
	TestTrue(TEXT("Fusion overview counts ready recipes"), Overview.Contains(TEXT("1 bereit")));
	TestTrue(TEXT("Fusion overview counts started recipes"), Overview.Contains(TEXT("1 angefangen")));
	TestTrue(TEXT("Fusion overview counts open recipes"), Overview.Contains(TEXT("1 offen")));
	TestTrue(TEXT("Fusion overview is empty when fusion is off"), FusionOverview(Recipes, false).IsEmpty());

	FWS2FusionRecipeView Nearly;
	Nearly.Id = TEXT("dampfstoss");
	Nearly.Name = TEXT("Dampfstoss");
	Nearly.BaseId = TEXT("loeschwasser");
	Nearly.Requires = { TEXT("giftblick") };
	Nearly.Progress = 1;
	Nearly.Total = 2;
	Nearly.bHasBase = true;
	Nearly.bNearlyReady = true;
	Nearly.Status = TEXT("GLEICH SO WEIT");
	Nearly.Missing = TEXT("Giftblick");
	const FString NearlyOverview = FusionOverview({ Nearly }, true);
	TestTrue(TEXT("Fusion overview counts the nearly ready state"),
		NearlyOverview.Contains(TEXT("1 gleich so weit")) && NearlyOverview.Contains(TEXT("0 angefangen")));

	// Real recipes: every fuse tag, preview and missing partner is derived from
	// fusion_recipes.json and the shared fusion rules (no fixture recipes).
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	TestTrue(TEXT("game data loads"), Db.EnsureLoaded());
	const auto NameOf = [&Db](const TCHAR* Id)
	{
		const WS2::FWeaponDef* Def = Db.FindWeapon(Id);
		return Def ? Def->Name : FString(Id);
	};
	const auto MakeSlot = [](const TCHAR* Id, int32 Tier)
	{
		FWS2ShopWeaponSlot Slot;
		Slot.WeaponId = Id;
		Slot.Tier = Tier;
		return Slot;
	};
	const TArray<FWS2ShopWeaponSlot> EmptySlots;
	const FWS2OfferFusionInfo Disabled = DescribeOfferFusion(TEXT("flamer"), 0, { MakeSlot(TEXT("dart"), 0) }, false);
	TestTrue(TEXT("fusion info is empty when fusion is disabled"),
		!Disabled.bMatched && Disabled.Tag.IsEmpty() && Disabled.Preview.IsEmpty() && Disabled.Missing.IsEmpty());

	const TArray<FWS2ShopWeaponSlot> DartOwned = { MakeSlot(TEXT("dart"), 0) };
	const FWS2OfferFusionInfo FlamerForDart = DescribeOfferFusion(TEXT("flamer"), 0, DartOwned, true);
	WS2WeaponFusion::FSlot DartSlot;
	DartSlot.Base.Id = TEXT("dart");
	DartSlot.Base.Tier = 0;
	WS2WeaponFusion::FSlot FlamerSlot;
	FlamerSlot.Base.Id = TEXT("flamer");
	FlamerSlot.Base.Tier = 0;
	const TArray<WS2WeaponFusion::FSlot> AfterBuy = { DartSlot, FlamerSlot };
	const TArray<FWS2FusionRecipeView> RealViews = WS2WeaponFusion::DescribeRecipes(AfterBuy);
	const FWS2FusionRecipeView* Glut = RealViews.FindByPredicate(
		[](const FWS2FusionRecipeView& View) { return View.Id == TEXT("dart_glut"); });
	TestTrue(TEXT("ingredient for the held weapon marks the fusion with the held weapon"),
		FlamerForDart.bMatched && FlamerForDart.bReady && FlamerForDart.bWithOwnedWeapon
		&& FlamerForDart.RecipeId == TEXT("dart_glut") && Glut
		&& FlamerForDart.Tag == TEXT("FUSION MIT DEINER WAFFE"));
	TestTrue(TEXT("fusion preview names the resulting fusion and its gains before buying"),
		FlamerForDart.Preview.StartsWith(FString::Printf(TEXT("Wird %s · Danach: "), *Glut->Name)));
	TestTrue(TEXT("ready fusion has no missing partner line"), FlamerForDart.Missing.IsEmpty());
	const FString ExpectedGains = WS2WeaponFusion::PreviewRecipeGains(*WS2WeaponFusion::FindRecipe(TEXT("dart_glut")), AfterBuy);
	TestEqual(TEXT("preview uses the same rule as the real fusion"),
		FlamerForDart.Preview, FString::Printf(TEXT("Wird %s · Danach: %s"), *Glut->Name, *ExpectedGains));

	const FWS2OfferFusionInfo DartWithoutPartners = DescribeOfferFusion(TEXT("dart"), 0, EmptySlots, true);
	TestTrue(TEXT("base without partners shows the base path and the missing ingredient"),
		DartWithoutPartners.bMatched && !DartWithoutPartners.bWithOwnedWeapon && !DartWithoutPartners.bReady
		&& DartWithoutPartners.Tag == TEXT("FUSIONSBASIS")
		&& DartWithoutPartners.Missing == FString::Printf(TEXT("Fehlt nur noch: %s"), *NameOf(TEXT("flamer")))
		&& DartWithoutPartners.Preview.StartsWith(TEXT("Wird ")) && DartWithoutPartners.Preview.Contains(TEXT(" · Danach: ")));

	const TArray<FWS2ShopWeaponSlot> FrostOwned = { MakeSlot(TEXT("frost"), 0) };
	const FWS2OfferFusionInfo DartForFrost = DescribeOfferFusion(TEXT("dart"), 0, FrostOwned, true);
	TestTrue(TEXT("base offer fuses with a held partner weapon"),
		DartForFrost.bMatched && DartForFrost.bReady && DartForFrost.bWithOwnedWeapon
		&& DartForFrost.RecipeId == TEXT("dart_frost")
		&& DartForFrost.Tag == TEXT("FUSION MIT DEINER WAFFE")
		&& DartForFrost.Preview.StartsWith(FString::Printf(TEXT("Wird %s · Danach: "),
			*WS2WeaponFusion::FindRecipe(TEXT("dart_frost"))->Name))
		&& DartForFrost.Missing.IsEmpty());

	const FWS2OfferFusionInfo Unrelated = DescribeOfferFusion(TEXT("tesla"), 0, DartOwned, true);
	TestTrue(TEXT("offer that cannot fuse with the held weapon stays untagged"),
		!Unrelated.bMatched && Unrelated.Tag.IsEmpty());

	const TArray<FWS2ShopWeaponSlot> DartFrostOwned = { MakeSlot(TEXT("dart"), 0), MakeSlot(TEXT("frost"), 0) };
	const FWS2OfferFusionInfo FlamerWithTwoPartners = DescribeOfferFusion(TEXT("flamer"), 0, DartFrostOwned, true);
	TestTrue(TEXT("the more specific recipe wins when two fusions become ready"),
		FlamerWithTwoPartners.RecipeId == TEXT("dart_thermoschock") && FlamerWithTwoPartners.bReady);
	const FWS2OfferFusionInfo GoalFlamer = DescribeOfferFusion(TEXT("flamer"), 0, DartFrostOwned, true, TEXT("dart_glut"));
	TestTrue(TEXT("the pinned fusion goal takes priority on the card"),
		GoalFlamer.bMatchesGoal && GoalFlamer.RecipeId == TEXT("dart_glut")
		&& GoalFlamer.Tag == TEXT("FUSION MIT DEINER WAFFE") && GoalFlamer.Preview.Contains(TEXT("Glutpfeile")));

	// Every recipe in the data file is addressed by its own base and ingredients.
	for (const WS2WeaponFusion::FRecipe& Recipe : WS2WeaponFusion::Recipes())
	{
		TArray<WS2WeaponFusion::FSlot> RecipeSlots;
		WS2WeaponFusion::FSlot RawBase;
		RawBase.Base.Id = Recipe.Base;
		RawBase.Base.Tier = 0;
		RecipeSlots.Add(RawBase);
		for (const FString& Required : Recipe.Requires)
		{
			WS2WeaponFusion::FSlot RawPart;
			RawPart.Base.Id = Required;
			RawPart.Base.Tier = 0;
			RecipeSlots.Add(RawPart);
		}
		for (const FString& Offered : Recipe.Requires)
		{
			TArray<FWS2ShopWeaponSlot> WithOfferOnly;
			WithOfferOnly.Add(MakeSlot(*Recipe.Base, 0));
			for (const FString& Other : Recipe.Requires)
			{
				if (Other != Offered) WithOfferOnly.Add(MakeSlot(*Other, 0));
			}
			const FWS2OfferFusionInfo Info = DescribeOfferFusion(Offered, 0, WithOfferOnly, true);
			TestTrue(*FString::Printf(TEXT("%s: partner %s is ready with the held base"), *Recipe.Id, *Offered),
				Info.bMatched && Info.bReady && Info.bWithOwnedWeapon && Info.Missing.IsEmpty()
				&& Info.RecipeId == Recipe.Id);
			TestEqual(*FString::Printf(TEXT("%s: preview names the fusion and equals the real recipe gains"), *Recipe.Id),
				Info.Preview, FString::Printf(TEXT("Wird %s · Danach: %s"), *Recipe.Name,
					*WS2WeaponFusion::PreviewRecipeGains(Recipe, RecipeSlots)));
		}
		const FWS2OfferFusionInfo BaseInfo = DescribeOfferFusion(Recipe.Base, 0, EmptySlots, true, Recipe.Id);
		TestTrue(*FString::Printf(TEXT("%s: base offer is derived from the recipe data"), *Recipe.Id),
			BaseInfo.bMatched && BaseInfo.bMatchesGoal && BaseInfo.RecipeId == Recipe.Id
			&& BaseInfo.Tag == TEXT("FUSIONSBASIS") && BaseInfo.Preview.StartsWith(FString::Printf(TEXT("Wird %s"), *Recipe.Name))
			&& BaseInfo.Preview.Contains(TEXT(" · Danach: ")));
	}
	TestTrue(TEXT("Build help explains fusion bases and order"),
		ShopBuildHelp(true).Contains(TEXT("Basis + Zutaten")) && ShopBuildHelp(true).Contains(TEXT("Reihenfolge"))
		&& ShopBuildHelp(true).Contains(TEXT("FUSION MIT DEINER WAFFE")));
	TestTrue(TEXT("Build help without fusion explains tiers and secondary weapons"),
		ShopBuildHelp(false).Contains(TEXT("Zweitwaffe")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ShopOfferCompareTest, "WS2.UI.Shop.OfferCompare",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ShopOfferCompareTest::RunTest(const FString& Parameters)
{
	if (!TestTrue(TEXT("game data loads"), WS2::FDatabase::Get().EnsureLoaded())) return false;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World)) return false;
	struct FCompareWorldCleanup
	{
		UWorld* World = nullptr;
		~FCompareWorldCleanup() { if (World) World->DestroyWorld(false); }
	} Cleanup{ World };
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("buyer pawn exists"), Pawn)) return false;
	const WS2::FDatabase& Db = WS2::FDatabase::Get();

	// 1. Positive stat card compares the current value and the real post-purchase value.
	FWS2ShopOffer StatOffer;
	StatOffer.Kind = TEXT("stat");
	StatOffer.Id = TEXT("dmgP");
	StatOffer.Label = TEXT("Schaden");
	StatOffer.Amount = 10.f;
	const float DamageBefore = Pawn->GetStatValue(TEXT("dmgP"));
	WS2::Progression::FillOfferCompare(Db, *Pawn, StatOffer);
	if (TestEqual(TEXT("stat offer has one compare row"), StatOffer.Compare.Num(), 1))
	{
		const FWS2OfferCompareRow& Row = StatOffer.Compare[0];
		TestEqual(TEXT("stat row names the stat"), Row.Label, FString(TEXT("Schaden")));
		TestEqual(TEXT("stat row unit"), Row.Unit, FString(TEXT("%")));
		TestTrue(TEXT("stat row starts at the current value"), FMath::IsNearlyEqual(Row.Before, DamageBefore));
		TestTrue(TEXT("stat row ends at the real post-purchase value"), FMath::IsNearlyEqual(Row.After, DamageBefore + 10.f));
		TestFalse(TEXT("stat gain is not unchanged"), Row.bUnchanged);
		TestEqual(TEXT("stat gain reads as improvement"), WS2HudStyle::OfferCompareKind(Row), 1);
		TestTrue(TEXT("stat line shows current, after and delta"),
			WS2HudStyle::FormatOfferCompareLine(Row).Contains(TEXT("Schaden: 0 % → 10 % (+10 %)")));
		TestTrue(TEXT("stat purchase matches ApplyStat"), Pawn->ApplyStat(TEXT("dmgP"), 10.f)
			&& FMath::IsNearlyEqual(Pawn->GetStatValue(TEXT("dmgP")), Row.After));
	}

	// 2. Item with negative stats: every stat appears, decreases included.
	TestTrue(TEXT("speed starts inside its ceiling"), Pawn->ApplyStat(TEXT("speed"), 20.f));
	FWS2ShopOffer CurseOffer;
	CurseOffer.Kind = TEXT("item");
	CurseOffer.Id = TEXT("c_eisen"); // armor +12, maxHp +40, speed -25, atkSpd -12
	CurseOffer.Label = TEXT("Fluch des Eisens");
	WS2::Progression::FillOfferCompare(Db, *Pawn, CurseOffer);
	TestEqual(TEXT("four-stat item shows every stat"), CurseOffer.Compare.Num(), 4);
	const FWS2OfferCompareRow* SpeedRow = CurseOffer.Compare.FindByPredicate(
		[](const FWS2OfferCompareRow& R) { return R.Label == TEXT("Tempo"); });
	if (TestNotNull(TEXT("curse shows its speed decrease"), SpeedRow))
	{
		TestTrue(TEXT("speed row compares 20 % with -5 %"), FMath::IsNearlyEqual(SpeedRow->Before, 20.f) && FMath::IsNearlyEqual(SpeedRow->After, -5.f));
		TestFalse(TEXT("speed decrease is not unchanged"), SpeedRow->bUnchanged);
		TestEqual(TEXT("speed decrease is a drawback"), WS2HudStyle::OfferCompareKind(*SpeedRow), 2);
		TestEqual(TEXT("speed decrease line names the drop"), WS2HudStyle::FormatOfferCompareLine(*SpeedRow),
			FString(TEXT("Tempo: 20 % → -5 % (−25 %)")));
	}

	// 3. Stat already at its ceiling: gain cut to zero reads "unverändert".
	TestTrue(TEXT("speed reaches its ceiling"), Pawn->ApplyStat(TEXT("speed"), 100.f));
	TestTrue(TEXT("speed sits at 30 %"), FMath::IsNearlyEqual(Pawn->GetStatValue(TEXT("speed")), 30.f));
	FWS2ShopOffer SpeedOffer;
	SpeedOffer.Kind = TEXT("stat");
	SpeedOffer.Id = TEXT("speed");
	SpeedOffer.Label = TEXT("Tempo");
	SpeedOffer.Amount = 8.f;
	WS2::Progression::FillOfferCompare(Db, *Pawn, SpeedOffer);
	if (TestEqual(TEXT("capped offer has one row"), SpeedOffer.Compare.Num(), 1))
	{
		const FWS2OfferCompareRow& Row = SpeedOffer.Compare[0];
		TestTrue(TEXT("capped row stays at the ceiling"), Row.bUnchanged && FMath::IsNearlyEqual(Row.Before, 30.f) && FMath::IsNearlyEqual(Row.After, 30.f));
		TestEqual(TEXT("capped row reads unchanged"), WS2HudStyle::OfferCompareKind(Row), 3);
		TestEqual(TEXT("unchanged line says so"), WS2HudStyle::FormatOfferCompareLine(Row),
			FString(TEXT("Tempo: 30 % → 30 % (unverändert)")));
	}

	// 4. Weapons: new weapon without before value, upgrade with cadence improvement.
	const WS2::FWeaponDef* Dart = Db.FindWeapon(TEXT("dart"));
	if (TestNotNull(TEXT("dart data exists"), Dart) && TestTrue(TEXT("dart has two tiers"), Dart->Tiers.Num() >= 2))
	{
		FWS2ShopOffer NewWeapon;
		NewWeapon.Kind = TEXT("weapon");
		NewWeapon.Id = TEXT("dart");
		NewWeapon.Label = Dart->Name;
		NewWeapon.Tier = 0;
		NewWeapon.CurrentWeaponTier = INDEX_NONE;
		WS2::Progression::FillOfferCompare(Db, *Pawn, NewWeapon);
		if (TestEqual(TEXT("weapon compare has damage, cadence and dps rows"), NewWeapon.Compare.Num(), 3))
		{
			const FWS2OfferCompareRow& DamageRow = NewWeapon.Compare[0];
			TestTrue(TEXT("new weapon damage has no before value"), !DamageRow.bHasBefore && !DamageRow.bUnchanged);
			TestTrue(TEXT("new weapon line shows a dash before the value"), WS2HudStyle::FormatOfferCompareLine(DamageRow).Contains(TEXT("– → ")));
			TestEqual(TEXT("new weapon row stays neutral"), WS2HudStyle::OfferCompareKind(DamageRow), 0);
		}
		FWS2ShopOffer Upgrade;
		Upgrade.Kind = TEXT("weapon");
		Upgrade.Id = TEXT("dart");
		Upgrade.Tier = 1;
		Upgrade.CurrentWeaponTier = 0;
		WS2::Progression::FillOfferCompare(Db, *Pawn, Upgrade);
		if (TestEqual(TEXT("weapon upgrade keeps three rows"), Upgrade.Compare.Num(), 3))
		{
			TestTrue(TEXT("weapon damage increases"), Upgrade.Compare[0].After > Upgrade.Compare[0].Before && !Upgrade.Compare[0].bUnchanged);
			const FWS2OfferCompareRow& Cadence = Upgrade.Compare[1];
			TestTrue(TEXT("cadence row knows lower is better"), Cadence.bLowerIsBetter);
			if (Cadence.After < Cadence.Before - KINDA_SMALL_NUMBER)
			{
				TestEqual(TEXT("shorter cadence is an improvement, not a drawback"), WS2HudStyle::OfferCompareKind(Cadence), 1);
			}
			const FString CadenceLine = WS2HudStyle::FormatOfferCompareLine(Cadence);
			TestTrue(TEXT("cadence line shows both values and seconds"), CadenceLine.Contains(TEXT("Takt:")) && CadenceLine.Contains(TEXT(" s")));
		}
	}

	// 5. Shop cards show the comparison rows on the HUD.
	FWS2RunState Model;
	Model.bShopOpen = true;
	Model.Materials = 999;
	Model.ShopOffers.Add(CurseOffer);
	Model.ShopOffers.Add(StatOffer);
	TSharedPtr<FWS2RunState> HudModel = MakeShared<FWS2RunState>(Model);
	TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(HudModel).MobileLayout(false);
	TestEqual(TEXT("HUD card lists every item compare row"), Hud->GetShopCompareRowCountForTest(0), 4);
	TestTrue(TEXT("HUD card line carries HUD formatting"), Hud->GetShopCompareLineForTest(0, 0).Contains(TEXT("→")));
	TestEqual(TEXT("HUD card shows unchanged values too"), Hud->GetShopCompareLineForTest(1, 0),
		FString(TEXT("Schaden: 0 % → 10 % (+10 %)")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossPhaseMarksTest, "WS2.UI.Boss.PhaseMarks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossPhaseMarksTest::RunTest(const FString& Parameters)
{
	if (!TestTrue(TEXT("game data loads"), WS2::FDatabase::Get().EnsureLoaded())) return false;
	const TArray<float> Thresholds = { 1.f, 0.65f, 0.3f };
	TestEqual(TEXT("phase 1 has two switches ahead"), WS2HudStyle::BossPhaseMarksForThresholds(Thresholds, 1).Num(), 2);
	TestEqual(TEXT("phase 2 has one switch ahead"), WS2HudStyle::BossPhaseMarksForThresholds(Thresholds, 2).Num(), 1);
	TestTrue(TEXT("phase 3 has no switch ahead"), WS2HudStyle::BossPhaseMarksForThresholds(Thresholds, 3).IsEmpty());
	TestEqual(TEXT("caption names the next switch"), WS2HudStyle::BossPhaseCaptionForThresholds(Thresholds, 1),
		FString(TEXT("NÄCHSTER PHASENWECHSEL · PHASE 2 BEI 65 %")));
	TestEqual(TEXT("caption advances with the phase"), WS2HudStyle::BossPhaseCaptionForThresholds(Thresholds, 2),
		FString(TEXT("NÄCHSTER PHASENWECHSEL · PHASE 3 BEI 30 %")));
	TestEqual(TEXT("last phase caption says so"), WS2HudStyle::BossPhaseCaptionForThresholds(Thresholds, 3),
		FString(TEXT("LETZTE PHASE")));
	TestTrue(TEXT("single-phase bosses show no marks or caption"),
		WS2HudStyle::BossPhaseMarksForThresholds({ 1.f }, 1).IsEmpty() && WS2HudStyle::BossPhaseCaptionForThresholds({ 1.f }, 1).IsEmpty());

	FWS2RunState Model;
	Model.bBossAlive = true;
	Model.BossName = TEXT("KURHAUS-KOLOSS");
	Model.BossPhase = 1;
	Model.BossHpPct = 0.9f;
	TSharedPtr<FWS2RunState> HudModel = MakeShared<FWS2RunState>(Model);
	TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(HudModel).MobileLayout(false);
	TestEqual(TEXT("HUD marks both coming switches"), Hud->GetBossPhaseMarksForTest().Num(), 2);
	TestTrue(TEXT("HUD caption names 65 % before the switch"), Hud->GetBossPhaseMarkTextForTest().Contains(TEXT("65 %")));
	HudModel->BossPhase = 2;
	TestEqual(TEXT("reached phase removes its mark"), Hud->GetBossPhaseMarksForTest().Num(), 1);
	TestTrue(TEXT("HUD caption advances to 30 %"), Hud->GetBossPhaseMarkTextForTest().Contains(TEXT("30 %")));
	HudModel->BossPhase = 3;
	TestTrue(TEXT("all marks vanish in the last phase"), Hud->GetBossPhaseMarksForTest().IsEmpty());
	TestEqual(TEXT("last phase caption stays readable"), Hud->GetBossPhaseMarkTextForTest(), FString(TEXT("LETZTE PHASE")));
	HudModel->BossName = TEXT("NEROBERG-WURM");
	HudModel->BossPhase = 1;
	TestEqual(TEXT("new boss shows its own two switches"), Hud->GetBossPhaseMarksForTest().Num(), 2);
	TestTrue(TEXT("new boss caption uses its own threshold"), Hud->GetBossPhaseMarkTextForTest().Contains(TEXT("60 %")));
	HudModel->bBossAlive = false;
	HudModel->BossName.Reset();
	TestTrue(TEXT("no boss leaves no marks"), Hud->GetBossPhaseMarksForTest().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ShopFusionPreviewAndCollectionTest, "WS2.UI.Shop.FusionPreviewAndCollection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ShopFusionPreviewAndCollectionTest::RunTest(const FString& Parameters)
{
	using namespace WS2WeaponFusion;
	if (!TestTrue(TEXT("game data loads"), WS2::FDatabase::Get().EnsureLoaded())) return false;
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	WS2WeaponFusion::FSlot DartSlot;
	DartSlot.Base.Id = TEXT("dart");
	DartSlot.Base.Tier = 0;
	WS2WeaponFusion::FSlot FlamerSlot;
	FlamerSlot.Base.Id = TEXT("flamer");
	FlamerSlot.Base.Tier = 0;
	const TArray<WS2WeaponFusion::FSlot> Slots = { DartSlot, FlamerSlot };
	const TArray<FWS2FusionRecipeView> Views = DescribeRecipes(Slots);
	const auto SlotView = [&Db](const TCHAR* Id, int32 Tier)
	{
		FWS2ShopWeaponSlot View;
		View.WeaponId = Id;
		View.Tier = Tier;
		View.Label = Db.FindWeapon(Id) ? Db.FindWeapon(Id)->Name : FString(Id);
		View.FusionIngredientCount = 1;
		return View;
	};
	FWS2RunState Model;
	Model.bShopOpen = true;
	Model.bWeaponFusionEnabled = true;
	Model.ShopRevision = 7;
	Model.Materials = 100;
	Model.ShopWeaponSlots.Add(SlotView(TEXT("dart"), 0));
	Model.ShopWeaponSlots.Add(SlotView(TEXT("flamer"), 0));
	for (int32 Index = 2; Index < FWS2ShopWeaponSlot::Count; ++Index)
	{
		Model.ShopWeaponSlots.Add(FWS2ShopWeaponSlot());
	}
	Model.FusionRecipes = Views;
	Model.DiscoveredFusions = { TEXT("dart_glut"), TEXT("alter_unbekannter_id") };
	TSharedPtr<FWS2RunState> HudModel = MakeShared<FWS2RunState>(Model);
	TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(HudModel).MobileLayout(false);

	Hud->SetPendingFusionForTest(0, 1);
	const FString Preview = Hud->GetFusionPreviewTextForTest();
	TestTrue(TEXT("pending fusion preview names the recipe"), Preview.Contains(TEXT("Wird: Glutpfeile")));
	TestTrue(TEXT("pending fusion preview states what it brings"), Preview.Contains(TEXT("Danach:")) && Preview.Contains(TEXT("+10 % Schaden")));
	TArray<WS2::FWeaponTier> DonorTiers = { Db.FindWeapon(TEXT("flamer"))->GetTier(0) };
	FWS2FusionIngredient FlamerPart;
	FlamerPart.Id = TEXT("flamer");
	TArray<FWS2FusionIngredient> Parts = { FlamerPart };
	const FString Expected = DescribeGains(Db.FindWeapon(TEXT("dart"))->GetTier(0),
		BuildTier(Db.FindWeapon(TEXT("dart"))->GetTier(0), DonorTiers, MatchRecipe(TEXT("dart"), Parts)));
	TestTrue(TEXT("HUD preview equals the game's fusion gain string"), !Expected.IsEmpty() && Preview.Contains(Expected));

	Hud->SetPendingFusionForTest(1, 0);
	const FString Experiment = Hud->GetFusionPreviewTextForTest();
	TestTrue(TEXT("experiment preview still lists the concrete gain"),
		Experiment.Contains(TEXT("Wird: Experiment")) && Experiment.Contains(TEXT("Danach:")) && Experiment.Contains(TEXT("+10 % Schaden")));

	bool bAllPreviewed = true;
	for (const FWS2FusionRecipeView& View : Views) bAllPreviewed &= !View.PreviewGains.IsEmpty();
	TestTrue(TEXT("every recipe shows its gains before fusing"), bAllPreviewed);
	TestEqual(TEXT("collection total matches the real recipe count"), Views.Num(), Recipes().Num());
	TestEqual(TEXT("collection header counts only real recipes"), Hud->GetFusionCollectionSummaryForTest(),
		FString::Printf(TEXT("SAMMLUNG · 1 von %d entdeckt"), Recipes().Num()));
	const FWS2FusionRecipeView* GlutView = Views.FindByPredicate([](const FWS2FusionRecipeView& View) { return View.Id == TEXT("dart_glut"); });
	const FWS2FusionRecipeView* FrostView = Views.FindByPredicate([](const FWS2FusionRecipeView& View) { return View.Id == TEXT("dart_frost"); });
	TestTrue(TEXT("discovered recipe is marked"), GlutView && FrostView
		&& WS2HudStyle::IsFusionRecipeDiscovered(*GlutView, Model.DiscoveredFusions)
		&& !WS2HudStyle::IsFusionRecipeDiscovered(*FrostView, Model.DiscoveredFusions));
	TestFalse(TEXT("unknown stored id is not counted"), IsRecipeDiscovered(TEXT("alter_unbekannter_id"), Model.DiscoveredFusions));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ShopFusionOfferCardsTest, "WS2.UI.Shop.FusionOfferCards",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ShopFusionOfferCardsTest::RunTest(const FString& Parameters)
{
	if (!TestTrue(TEXT("game data loads"), WS2::FDatabase::Get().EnsureLoaded())) return false;
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const auto NameOf = [&Db](const TCHAR* Id)
	{
		const WS2::FWeaponDef* Def = Db.FindWeapon(Id);
		return Def ? Def->Name : FString(Id);
	};
	const auto MakeWeaponOffer = [&NameOf](const TCHAR* Id, int32 Index)
	{
		FWS2ShopOffer Offer;
		Offer.Kind = TEXT("weapon");
		Offer.Id = Id;
		Offer.Label = NameOf(Id);
		Offer.Tier = 0;
		Offer.Cost = 10;
		Offer.bAvailable = true;
		Offer.Revision = Index;
		return Offer;
	};
	FWS2RunState Model;
	Model.bShopOpen = true;
	Model.bCanSkipShop = true;
	Model.bWeaponFusionEnabled = true;
	Model.ShopRevision = 9;
	Model.Materials = 100;
	Model.ShopOffers.Add(MakeWeaponOffer(TEXT("flamer"), 0));
	Model.ShopOffers.Add(MakeWeaponOffer(TEXT("frost"), 1));
	Model.ShopOffers.Add(MakeWeaponOffer(TEXT("dart"), 2));
	FWS2ShopOffer Plain;
	Plain.Kind = TEXT("stat");
	Plain.Id = TEXT("dmgP");
	Plain.Label = TEXT("Schaden");
	Plain.Amount = 10.f;
	Plain.Cost = 5;
	Plain.bAvailable = true;
	Model.ShopOffers.Add(Plain);
	FWS2ShopWeaponSlot Dart;
	Dart.WeaponId = TEXT("dart");
	Dart.Tier = 0;
	Dart.Label = NameOf(TEXT("dart"));
	Dart.FusionIngredientCount = 1;
	for (int32 Slot = 0; Slot < FWS2ShopWeaponSlot::Count; ++Slot)
	{
		Model.ShopWeaponSlots.Add(Slot == 0 ? Dart : FWS2ShopWeaponSlot());
	}
	TArray<WS2WeaponFusion::FSlot> RawSlots;
	WS2WeaponFusion::FSlot RawDart;
	RawDart.Base.Id = TEXT("dart");
	RawDart.Base.Tier = 0;
	RawSlots.Add(RawDart);
	for (int32 Slot = 1; Slot < FWS2ShopWeaponSlot::Count; ++Slot) RawSlots.Add(WS2WeaponFusion::FSlot());
	Model.FusionRecipes = WS2WeaponFusion::DescribeRecipes(RawSlots);
	TSharedPtr<FWS2RunState> HudModel = MakeShared<FWS2RunState>(Model);
	const FString GlutName = WS2WeaponFusion::FindRecipe(TEXT("dart_glut"))->Name;
	const FString FrostName = WS2WeaponFusion::FindRecipe(TEXT("dart_frost"))->Name;

	for (int32 Mobile = 0; Mobile < 2; ++Mobile)
	{
		TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(HudModel).MobileLayout(Mobile == 1);
		const FString Prefix = Mobile ? TEXT("Mobil: ") : TEXT("Desktop: ");
		TestEqual(*(Prefix + TEXT("flamer is marked as fusing with the held dart")),
			Hud->GetShopFusionTagForTest(0), FString(TEXT("FUSION MIT DEINER WAFFE")));
		TestTrue(*(Prefix + TEXT("flamer preview names the fusion and the gain")),
			Hud->GetShopFusionPreviewForTest(0).StartsWith(FString::Printf(TEXT("Wird %s · Danach: "), *GlutName))
			&& Hud->GetShopFusionPreviewForTest(0).Len() > 10);
		TestTrue(*(Prefix + TEXT("ready flamer card has no missing line")), Hud->GetShopFusionMissingForTest(0).IsEmpty());
		TestEqual(*(Prefix + TEXT("frost is marked as fusing with the held dart")),
			Hud->GetShopFusionTagForTest(1), FString(TEXT("FUSION MIT DEINER WAFFE")));
		TestTrue(*(Prefix + TEXT("frost preview names the fusion with the held dart")),
			Hud->GetShopFusionPreviewForTest(1).StartsWith(FString::Printf(TEXT("Wird %s · Danach: "), *FrostName)));
		TestEqual(*(Prefix + TEXT("dart upgrade is marked as fusing with the held weapon")),
			Hud->GetShopFusionTagForTest(2), FString(TEXT("FUSION MIT DEINER WAFFE")));
		TestEqual(*(Prefix + TEXT("dart upgrade shows the missing ingredient")),
			Hud->GetShopFusionMissingForTest(2), FString::Printf(TEXT("Fehlt nur noch: %s"), *NameOf(TEXT("flamer"))));
		TestTrue(*(Prefix + TEXT("dart upgrade keeps its preview")),
			Hud->GetShopFusionPreviewForTest(2).StartsWith(FString::Printf(TEXT("Wird %s · Danach: "), *GlutName)));
		TestTrue(*(Prefix + TEXT("stat card stays untagged")),
			Hud->GetShopFusionTagForTest(3).IsEmpty() && Hud->GetShopFusionPreviewForTest(3).IsEmpty() && Hud->GetShopFusionMissingForTest(3).IsEmpty());
		const FString Spoken = Hud->GetShopCardAccessibleTextForTest(0);
		TestTrue(*(Prefix + TEXT("screenreader reads the fusion tag and preview")),
			Spoken.Contains(Hud->GetShopFusionTagForTest(0)) && Spoken.Contains(Hud->GetShopFusionPreviewForTest(0)));
		TestTrue(*(Prefix + TEXT("screenreader reads the missing partner")),
			Hud->GetShopCardAccessibleTextForTest(2).Contains(Hud->GetShopFusionMissingForTest(2)));
	}
	HudModel->bWeaponFusionEnabled = false;
	TSharedRef<SWS2Hud> OffHud = SNew(SWS2Hud).State(HudModel).MobileLayout(false);
	TestTrue(TEXT("fusion disabled leaves the cards untagged"),
		OffHud->GetShopFusionTagForTest(0).IsEmpty() && OffHud->GetShopFusionPreviewForTest(0).IsEmpty()
		&& OffHud->GetShopFusionMissingForTest(0).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ShopDynamicCompareAndMobileWrapTest, "WS2.UI.Shop.DynamicCompareRowsAndMobileWrap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ShopDynamicCompareAndMobileWrapTest::RunTest(const FString& Parameters)
{
	using namespace WS2WeaponFusion;
	if (!TestTrue(TEXT("game data loads"), WS2::FDatabase::Get().EnsureLoaded())) return false;

	// A buyable item whose purchase changes seven values (more than the old four-row cap).
	const TCHAR* Labels[] = { TEXT("Schaden"), TEXT("Tempo"), TEXT("Rüstung"), TEXT("Max. Leben"), TEXT("Krit"), TEXT("Takt"), TEXT("Reichweite") };
	const TCHAR* Units[] = { TEXT("%"), TEXT("%"), TEXT(""), TEXT(""), TEXT("%"), TEXT("s"), TEXT("%") };
	const float Before[] = { 0.f, 20.f, 10.f, 100.f, 5.f, 0.8f, 10.f };
	const float After[] = { 15.f, 12.f, 16.f, 140.f, 12.f, 0.6f, 25.f };
	FWS2ShopOffer MultiItem;
	MultiItem.Kind = TEXT("item");
	MultiItem.Id = TEXT("c_test_viele");
	MultiItem.Label = TEXT("Sieben-Werte-Stein");
	MultiItem.Cost = 10;
	MultiItem.bAvailable = true;
	for (int32 Index = 0; Index < 7; ++Index)
	{
		FWS2OfferCompareRow& Row = MultiItem.Compare.AddDefaulted_GetRef();
		Row.Label = Labels[Index];
		Row.Unit = Units[Index];
		Row.Before = Before[Index];
		Row.After = After[Index];
		Row.bHasBefore = true;
		Row.bUnchanged = false;
		Row.bLowerIsBetter = Index == 5;
	}
	FWS2ShopOffer SmallOffer;
	SmallOffer.Kind = TEXT("stat");
	SmallOffer.Id = TEXT("dmgP");
	SmallOffer.Label = TEXT("Schaden");
	SmallOffer.Amount = 10.f;
	SmallOffer.Cost = 5;
	SmallOffer.bAvailable = true;
	{
		FWS2OfferCompareRow& Row = SmallOffer.Compare.AddDefaulted_GetRef();
		Row.Label = TEXT("Schaden");
		Row.Unit = TEXT("%");
		Row.Before = 0.f;
		Row.After = 10.f;
	}

	FWS2RunState Model;
	Model.bShopOpen = true;
	Model.Materials = 999;
	Model.ShopRevision = 4;
	Model.ShopOffers.Add(MultiItem);
	Model.ShopOffers.Add(SmallOffer);
	TSharedPtr<FWS2RunState> DesktopModel = MakeShared<FWS2RunState>(Model);
	TSharedPtr<FWS2RunState> MobileModel = MakeShared<FWS2RunState>(Model);
	TSharedRef<SWS2Hud> DesktopHud = SNew(SWS2Hud).State(DesktopModel).MobileLayout(false);
	TSharedRef<SWS2Hud> MobileHud = SNew(SWS2Hud).State(MobileModel).MobileLayout(true);

	// Desktop and mobile cards render every row; the widget rebuilds when the card grows.
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		SWS2Hud* Hud = Pass == 0 ? &DesktopHud.Get() : &MobileHud.Get();
		const FString Prefix = Pass == 0 ? FString(TEXT("Desktop: ")) : FString(TEXT("Mobil: "));
		TestEqual(*(Prefix + TEXT("card lists all seven compare rows")), Hud->GetShopCompareRowCountForTest(0), 7);
		for (int32 Row = 0; Row < 7; ++Row)
		{
			const FString Expected = WS2HudStyle::FormatOfferCompareLine(MultiItem.Compare[Row]);
			TestEqual(*(Prefix + FString::Printf(TEXT("row %d rendered in full"), Row)), Hud->GetShopCompareLineForTest(0, Row), Expected);
		}
		TestTrue(*(Prefix + TEXT("last row carries its unit and gain")), Hud->GetShopCompareLineForTest(0, 6).Contains(TEXT("Reichweite: 10 % → 25 % (+15 %)")));
		TestTrue(*(Prefix + TEXT("cadence drop reads as improvement")), Hud->GetShopCompareLineForTest(0, 5).Contains(TEXT("Takt: 0,8 s → 0,6 s (−0,2 s)")));
		const FString Screenreader = Hud->GetShopCardAccessibleTextForTest(0);
		bool bAllSpoken = true;
		for (int32 Row = 0; Row < 7; ++Row) bAllSpoken &= Screenreader.Contains(WS2HudStyle::FormatOfferCompareLine(MultiItem.Compare[Row]));
		TestTrue(*(Prefix + TEXT("screenreader text contains all seven rows")), bAllSpoken);
	}
	TestEqual(TEXT("small card keeps its single row"), DesktopHud->GetShopCompareRowCountForTest(1), 1);
	TestEqual(TEXT("small card line stays complete"), DesktopHud->GetShopCompareLineForTest(1, 0), FString(TEXT("Schaden: 0 % → 10 % (+10 %)")));

	// Growing the offer grows the real widget: no fixed row cap remains.
	FWS2OfferCompareRow& Extra = MultiItem.Compare.AddDefaulted_GetRef();
	Extra.Label = TEXT("Glück");
	Extra.Unit = TEXT("%");
	Extra.Before = 1.f;
	Extra.After = 3.f;
	DesktopModel->ShopOffers[0] = MultiItem;
	MobileModel->ShopOffers[0] = MultiItem;
	TestEqual(TEXT("desktop widget grows to eight rows from data"), DesktopHud->GetShopCompareRowCountForTest(0), 8);
	TestTrue(TEXT("desktop eighth row is rendered"), DesktopHud->GetShopCompareLineForTest(0, 7).Contains(TEXT("Glück: 1 % → 3 % (+2 %)")));
	TestEqual(TEXT("mobile widget grows to eight rows from data"), MobileHud->GetShopCompareRowCountForTest(0), 8);
	TestTrue(TEXT("mobile eighth row is rendered"), MobileHud->GetShopCompareLineForTest(0, 7).Contains(TEXT("Glück: 1 % → 3 % (+2 %)")));
	TestTrue(TEXT("screenreader text grows with the card"), DesktopHud->GetShopCardAccessibleTextForTest(0).Contains(TEXT("Glück: 1 % → 3 % (+2 %)")));

	// Mobile recipe row: "Danach:" is its own wrapping block instead of a clipped inline token.
	FSlot Dart;
	Dart.Base.Id = TEXT("dart");
	Dart.Base.Tier = 0;
	FSlot Flamer;
	Flamer.Base.Id = TEXT("flamer");
	Flamer.Base.Tier = 0;
	const TArray<FSlot> Slots = { Dart, Flamer, FSlot{}, FSlot{}, FSlot{}, FSlot{} };
	const TArray<FWS2FusionRecipeView> Views = DescribeRecipes(Slots);
	FWS2RunState MobileShop;
	MobileShop.bShopOpen = true;
	MobileShop.bWeaponFusionEnabled = true;
	MobileShop.ShopRevision = 2;
	MobileShop.Materials = 100;
	MobileShop.FusionRecipes = Views;
	TSharedPtr<FWS2RunState> MobileRecipeModel = MakeShared<FWS2RunState>(MobileShop);
	TSharedRef<SWS2Hud> MobileRecipeHud = SNew(SWS2Hud).State(MobileRecipeModel).MobileLayout(true);
	const FString GainsText = MobileRecipeHud->GetMobileRecipeGainsTextForTest();
	TestTrue(TEXT("mobile recipe preview shows the Danach block"),
		GainsText.StartsWith(TEXT("Danach: ")) && GainsText.Len() > FString(TEXT("Danach: ")).Len() + 2);
	TestTrue(TEXT("mobile Danach block has wrapping enabled for narrow widths"), MobileRecipeHud->MobileRecipeGainsWrapEnabledForTest());
	TestTrue(TEXT("mobile Danach wrap width stays inside the narrow phone panel"),
		WS2HudStyle::MobileRecipeGainsWrapWidth(1240.f) < 1240.f - 80.f
		&& WS2HudStyle::MobileRecipeGainsWrapWidth(300.f) > 0.f);
	return true;
}

namespace
{
	/** Real Slate arrange pass: stores the geometry Slate computes for every visible widget. */
	void ArrangeWidgetTree(const TSharedRef<SWidget>& Widget, const FGeometry& Geometry,
		TMap<const SWidget*, FGeometry>& Out)
	{
		Out.Add(&Widget.Get(), Geometry);
		FArrangedChildren Arranged(EVisibility::Visible);
		Widget->ArrangeChildren(Geometry, Arranged, true);
		for (int32 Index = 0; Index < Arranged.Num(); ++Index)
		{
			ArrangeWidgetTree(Arranged[Index].Widget, Arranged[Index].Geometry, Out);
		}
	}

	void LayoutHud(const TSharedRef<SWS2Hud>& Hud, const FVector2D& Viewport,
		TMap<const SWidget*, FGeometry>& Out)
	{
		Out.Reset();
		Hud->SlatePrepass(1.f);
		ArrangeWidgetTree(Hud, FGeometry::MakeRoot(Viewport, FSlateLayoutTransform(1.f)), Out);
	}

	FSlateRect AbsoluteRect(const FGeometry& Geometry)
	{
		const FVector2D Position = Geometry.LocalToAbsolute(FVector2D::ZeroVector);
		const FVector2D Size = Geometry.GetAbsoluteSize();
		return FSlateRect(Position.X, Position.Y, Position.X + Size.X, Position.Y + Size.Y);
	}

	bool RectInside(const FSlateRect& Inner, const FSlateRect& Outer, float Tolerance = 1.f)
	{
		return Inner.Left >= Outer.Left - Tolerance && Inner.Right <= Outer.Right + Tolerance
			&& Inner.Top >= Outer.Top - Tolerance && Inner.Bottom <= Outer.Bottom + Tolerance;
	}

	bool FindWidgetGeometry(const TMap<const SWidget*, FGeometry>& Map, const TSharedPtr<SWidget>& Widget, FGeometry& Out)
	{
		if (const FGeometry* Found = Widget.IsValid() ? Map.Find(Widget.Get()) : nullptr)
		{
			Out = *Found;
			return true;
		}
		return false;
	}

	FWS2ShopOffer MakeCompareOffer(int32 RowCount)
	{
		const TCHAR* Labels[] = { TEXT("Schaden"), TEXT("Tempo"), TEXT("Rüstung"), TEXT("Max. Leben"),
			TEXT("Krit"), TEXT("Takt"), TEXT("Reichweite"), TEXT("Glück") };
		const TCHAR* Units[] = { TEXT("%"), TEXT("%"), TEXT(""), TEXT(""), TEXT("%"), TEXT("s"), TEXT("%"), TEXT("%") };
		const float Before[] = { 0.f, 20.f, 10.f, 100.f, 5.f, 0.8f, 10.f, 1.f };
		const float After[] = { 15.f, 12.f, 16.f, 140.f, 12.f, 0.6f, 25.f, 3.f };
		FWS2ShopOffer Offer;
		Offer.Kind = TEXT("item");
		Offer.Id = RowCount > 4 ? TEXT("c_layout_viele") : TEXT("c_layout_normal");
		Offer.Label = RowCount > 4 ? TEXT("Acht-Werte-Stein") : TEXT("Vier-Werte-Stein");
		Offer.Cost = 10;
		Offer.bAvailable = true;
		for (int32 Index = 0; Index < RowCount; ++Index)
		{
			FWS2OfferCompareRow& Row = Offer.Compare.AddDefaulted_GetRef();
			Row.Label = Labels[Index];
			Row.Unit = Units[Index];
			Row.Before = Before[Index];
			Row.After = After[Index];
			Row.bHasBefore = true;
			Row.bUnchanged = false;
			Row.bLowerIsBetter = Index == 5;
		}
		return Offer;
	}

	TSharedPtr<FWS2RunState> MakeFusionShopModel()
	{
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		Db.EnsureLoaded();
		const auto NameOf = [&Db](const TCHAR* Id)
		{
			const WS2::FWeaponDef* Def = Db.FindWeapon(Id);
			return Def ? Def->Name : FString(Id);
		};
		TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>();
		Model->bShopOpen = true;
		Model->bCanSkipShop = true;
		Model->bWeaponFusionEnabled = true;
		Model->Materials = 999;
		Model->ShopRevision = 6;
		for (int32 Slot = 0; Slot < FWS2ShopWeaponSlot::Count; ++Slot)
		{
			FWS2ShopWeaponSlot Weapon;
			if (Slot == 0) { Weapon.Label = NameOf(TEXT("dart")); Weapon.Tier = 0; Weapon.Refund = 10; Weapon.WeaponId = TEXT("dart"); Weapon.FusionIngredientCount = 1; }
			else if (Slot == 1) { Weapon.Label = NameOf(TEXT("frost")); Weapon.Tier = 0; Weapon.Refund = 10; Weapon.WeaponId = TEXT("frost"); Weapon.FusionIngredientCount = 1; }
			Model->ShopWeaponSlots.Add(Weapon);
		}
		const TCHAR* OfferIds[] = { TEXT("flamer"), TEXT("loeschwasser"), TEXT("dart"), TEXT("tesla") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(OfferIds); ++Index)
		{
			FWS2ShopOffer Offer;
			Offer.Kind = TEXT("weapon");
			Offer.Id = OfferIds[Index];
			Offer.Label = NameOf(OfferIds[Index]);
			Offer.Tier = 0;
			Offer.Cost = 10;
			Offer.bAvailable = true;
			Offer.Revision = Index;
			Model->ShopOffers.Add(Offer);
		}
		TArray<WS2WeaponFusion::FSlot> RawSlots;
		WS2WeaponFusion::FSlot RawDart;
		RawDart.Base.Id = TEXT("dart");
		RawDart.Base.Tier = 0;
		RawSlots.Add(RawDart);
		WS2WeaponFusion::FSlot RawFrost;
		RawFrost.Base.Id = TEXT("frost");
		RawFrost.Base.Tier = 0;
		RawSlots.Add(RawFrost);
		for (int32 Slot = 2; Slot < FWS2ShopWeaponSlot::Count; ++Slot) RawSlots.Add(WS2WeaponFusion::FSlot());
		Model->FusionRecipes = WS2WeaponFusion::DescribeRecipes(RawSlots);
		return Model;
	}

	TSharedPtr<FWS2RunState> MakeCardShopModel(int32 RowCount)
	{
		TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>();
		Model->bShopOpen = true;
		Model->bCanSkipShop = true;
		Model->Materials = 999;
		Model->ShopRevision = 4;
		for (int32 Slot = 0; Slot < FWS2ShopWeaponSlot::Count; ++Slot)
		{
			FWS2ShopWeaponSlot Weapon;
			if (Slot == 0) { Weapon.Label = TEXT("Wurfpistole"); Weapon.Tier = 0; Weapon.Refund = 10; Weapon.WeaponId = TEXT("dart"); }
			else if (Slot == 1) { Weapon.Label = TEXT("Flammenwerfer"); Weapon.Tier = 0; Weapon.Refund = 10; Weapon.WeaponId = TEXT("flamer"); }
			Model->ShopWeaponSlots.Add(Weapon);
		}
		Model->ShopOffers.Add(MakeCompareOffer(RowCount));
		for (int32 Index = 1; Index < 4; ++Index)
		{
			FWS2ShopOffer Simple = MakeCompareOffer(1);
			Simple.Id = FString::Printf(TEXT("c_layout_%d"), Index);
			Simple.Label = TEXT("Schaden");
			Model->ShopOffers.Add(Simple);
		}
		return Model;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ShopLayoutGeometryTest, "WS2.UI.Shop.LayoutGeometry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ShopLayoutGeometryTest::RunTest(const FString& Parameters)
{
	using namespace WS2WeaponFusion;
	if (!TestTrue(TEXT("game data loads"), WS2::FDatabase::Get().EnsureLoaded())) return false;

	// Real Slate layout of the whole HUD (desktop and mobile) with normal and tall cards.
	struct FMode { const TCHAR* Name; FVector2D Viewport; bool bMobile; };
	const FMode Modes[] = {
		{ TEXT("Desktop"), FVector2D(1280.0, 720.0), false },
		{ TEXT("Mobil"), FVector2D(1600.0, 720.0), true },
		{ TEXT("Mobil schmal"), FVector2D(1024.0, 720.0), true },
	};
	for (const FMode& Mode : Modes)
	{
		SWS2Hud::SetLogicalViewportForTest(Mode.Viewport);
		const auto Measure = [&Mode](int32 RowCount, TMap<const SWidget*, FGeometry>& Map) -> TSharedRef<SWS2Hud>
		{
			TSharedPtr<FWS2RunState> Model = MakeCardShopModel(RowCount);
			TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(Model).MobileLayout(Mode.bMobile);
			// A few real layout frames: card widgets settle their desired sizes,
			// then the cards scroll limit clamps tall cards to the four-row height.
			LayoutHud(Hud, Mode.Viewport, Map);
			for (int32 Pass = 0; Pass < 3; ++Pass)
			{
				Hud->UpdateShopCardsScrollLimitForTest();
				LayoutHud(Hud, Mode.Viewport, Map);
			}
			return Hud;
		};
		TMap<const SWidget*, FGeometry> NormalMap;
		TMap<const SWidget*, FGeometry> TallMap;
		TSharedRef<SWS2Hud> NormalHud = Measure(4, NormalMap);
		TSharedRef<SWS2Hud> TallHud = Measure(8, TallMap);

		const FString Prefix(Mode.Name);
		FGeometry NormalPanel, TallPanel, NormalRegion, TallRegion, NormalRow, TallRow, NormalCard, TallCard;
		TestTrue(*(Prefix + TEXT(": normal shop panel is laid out")), FindWidgetGeometry(NormalMap, NormalHud->GetShopPanelWidgetForTest(), NormalPanel));
		TestTrue(*(Prefix + TEXT(": tall shop panel is laid out")), FindWidgetGeometry(TallMap, TallHud->GetShopPanelWidgetForTest(), TallPanel));
		TestTrue(*(Prefix + TEXT(": normal cards region is laid out")), FindWidgetGeometry(NormalMap, NormalHud->GetShopCardsRegionWidgetForTest(), NormalRegion));
		TestTrue(*(Prefix + TEXT(": tall cards region is laid out")), FindWidgetGeometry(TallMap, TallHud->GetShopCardsRegionWidgetForTest(), TallRegion));
		TestTrue(*(Prefix + TEXT(": normal cards row is laid out")), FindWidgetGeometry(NormalMap, NormalHud->GetShopCardsRowWidgetForTest(), NormalRow));
		TestTrue(*(Prefix + TEXT(": tall cards row is laid out")), FindWidgetGeometry(TallMap, TallHud->GetShopCardsRowWidgetForTest(), TallRow));
		TestTrue(*(Prefix + TEXT(": normal card is laid out")), FindWidgetGeometry(NormalMap, NormalHud->GetShopCardWidgetForTest(0), NormalCard));
		TestTrue(*(Prefix + TEXT(": tall card is laid out")), FindWidgetGeometry(TallMap, TallHud->GetShopCardWidgetForTest(0), TallCard));

		const float NormalScale = NormalPanel.GetAccumulatedLayoutTransform().GetScale();
		const float TallScale = TallPanel.GetAccumulatedLayoutTransform().GetScale();
		AddInfo(FString::Printf(TEXT("LAYOUT %s normal scale=%.3f panel=%.0fx%.0f region=%.0fx%.0f row=%.0fx%.0f card=%.0fx%.0f ; tall scale=%.3f panel=%.0fx%.0f region=%.0fx%.0f row=%.0fx%.0f card=%.0fx%.0f max=%.0f"),
			Mode.Name, NormalScale, NormalPanel.GetLocalSize().X, NormalPanel.GetLocalSize().Y,
			NormalRegion.GetLocalSize().X, NormalRegion.GetLocalSize().Y, NormalRow.GetLocalSize().X, NormalRow.GetLocalSize().Y,
			NormalCard.GetLocalSize().X, NormalCard.GetLocalSize().Y,
			TallScale, TallPanel.GetLocalSize().X, TallPanel.GetLocalSize().Y,
			TallRegion.GetLocalSize().X, TallRegion.GetLocalSize().Y, TallRow.GetLocalSize().X, TallRow.GetLocalSize().Y,
			TallCard.GetLocalSize().X, TallCard.GetLocalSize().Y, TallHud->GetShopCardsHeightLimitForTest()));

		// A normal card with up to four values does not need the scroll cap.
		TestTrue(*(Prefix + TEXT(": normal cards region equals its content height (no cap)")),
			NormalHud->GetShopCardsHeightLimitForTest() <= 0.f
			&& FMath::Abs(NormalRegion.GetLocalSize().Y - NormalRow.GetLocalSize().Y) <= 1.5f);
		TestTrue(*(Prefix + TEXT(": normal shop keeps its readable scale")),
			NormalScale >= WS2HudLayout::Constants::MinReadableShopScale);
		// Eight rows must not shrink the whole shop below the normal readable scale.
		TestTrue(*(Prefix + TEXT(": tall shop panel stays at readable scale")),
			TallScale >= WS2HudLayout::Constants::MinReadableShopScale);
		TestTrue(*(Prefix + TEXT(": tall shop does not scale down versus a normal card")),
			TallScale >= NormalScale - 0.02f);
		TestTrue(*(Prefix + TEXT(": tall cards region is capped and scrolls its content")),
			TallRow.GetLocalSize().Y > TallRegion.GetLocalSize().Y + 2.f);
		TestTrue(*(Prefix + TEXT(": tall cards region respects the readable maximum height")),
			TallHud->GetShopCardsHeightLimitForTest() > 1.f
			&& TallRegion.GetLocalSize().Y <= TallHud->GetShopCardsHeightLimitForTest() + 1.5f);
		const FSlateRect TallCardRect = AbsoluteRect(TallCard);
		const FSlateRect TallRowRect = AbsoluteRect(TallRow);
		TestTrue(*(Prefix + TEXT(": tall card sits inside the cards row")), RectInside(TallCardRect, TallRowRect));
		TestEqual(*(Prefix + TEXT(": tall card exposes all eight compare rows")), TallHud->GetShopCompareRowCountForTest(0), 8);
		bool bRowsPresent = true;
		bool bRowsInside = true;
		bool bRowsReadable = true;
		float LastBottom = -1.f;
		for (int32 Row = 0; Row < 8; ++Row)
		{
			TSharedPtr<STextBlock> RowWidget = TallHud->GetShopCompareRowWidgetForTest(0, Row);
			FGeometry RowGeo;
			if (!RowWidget.IsValid() || !FindWidgetGeometry(TallMap, RowWidget, RowGeo))
			{
				bRowsPresent = false;
				continue;
			}
			const FSlateRect Rect = AbsoluteRect(RowGeo);
			bRowsInside &= RectInside(Rect, TallCardRect) && Rect.GetSize().Y > 1.f && Rect.Top >= LastBottom - 0.5f;
			LastBottom = Rect.Bottom;
			const FSlateFontInfo Font = RowWidget->GetFont();
			const float EffectiveFont = Font.Size * TallScale;
			bRowsReadable &= Font.Size >= (Mode.bMobile ? 15.5f : 11.5f) && EffectiveFont >= 11.f
				&& Rect.GetSize().Y >= EffectiveFont * 0.8f;
			AddInfo(FString::Printf(TEXT("LAYOUT %s row %d text=%s rect=%.1f,%.1f %.1fx%.1f font=%.1f effective=%.1f"),
				Mode.Name, Row, *RowWidget->GetText().ToString(), Rect.Left, Rect.Top, Rect.GetSize().X, Rect.GetSize().Y,
				Font.Size, EffectiveFont));
		}
		TestTrue(*(Prefix + TEXT(": all eight row widgets are in the real widget tree")), bRowsPresent);
		TestTrue(*(Prefix + TEXT(": all eight row geometries lie inside the card")), bRowsInside);
		TestTrue(*(Prefix + TEXT(": all eight rows stay readable (font and line height)")), bRowsReadable);

		// Scrolling is real: moving the scroll box to its end brings the eighth row into the viewport.
		TSharedPtr<SScrollBox> TallScroll = TallHud->GetShopCardsRegionWidgetForTest();
		if (TallScroll.IsValid() && bRowsPresent)
		{
			const float MaxOffset = FMath::Max(0.f, TallRow.GetLocalSize().Y - TallRegion.GetLocalSize().Y);
			FGeometry Row7Before;
			FindWidgetGeometry(TallMap, TallHud->GetShopCompareRowWidgetForTest(0, 7), Row7Before);
			const FSlateRect BeforeRect = AbsoluteRect(Row7Before);
			TallScroll->SetScrollOffset(MaxOffset);
			TallScroll->Tick(TallRegion, 0.0, 0.016f);
			LayoutHud(TallHud, Mode.Viewport, TallMap);
			FGeometry Row7After, RegionAfter;
			const bool bRow7After = FindWidgetGeometry(TallMap, TallHud->GetShopCompareRowWidgetForTest(0, 7), Row7After);
			const bool bRegionAfter = FindWidgetGeometry(TallMap, TallHud->GetShopCardsRegionWidgetForTest(), RegionAfter);
			const FSlateRect AfterRect = bRow7After ? AbsoluteRect(Row7After) : FSlateRect();
			AddInfo(FString::Printf(TEXT("LAYOUT %s scroll offset=%.1f max=%.1f row7Top %.1f -> %.1f"),
				Mode.Name, TallScroll->GetScrollOffset(), MaxOffset, BeforeRect.Top, AfterRect.Top));
			TestTrue(*(Prefix + TEXT(": scrolling moves the eighth row up")),
				bRow7After && bRegionAfter && AfterRect.Top < BeforeRect.Top - 2.f);
			TestTrue(*(Prefix + TEXT(": eighth row is fully inside the viewport at scroll end")),
				bRow7After && bRegionAfter && RectInside(AfterRect, AbsoluteRect(RegionAfter)));
		}

		// Normal card keeps all its rows inside the card as well.
		FSlateRect NormalCardRect = AbsoluteRect(NormalCard);
		bool bNormalInside = NormalHud->GetShopCompareRowCountForTest(0) == 4;
		for (int32 Row = 0; Row < 4; ++Row)
		{
			FGeometry RowGeo;
			TSharedPtr<STextBlock> RowWidget = NormalHud->GetShopCompareRowWidgetForTest(0, Row);
			bNormalInside &= RowWidget.IsValid() && FindWidgetGeometry(NormalMap, RowWidget, RowGeo)
				&& RectInside(AbsoluteRect(RowGeo), NormalCardRect);
		}
		TestTrue(*(Prefix + TEXT(": normal card keeps all four rows inside the card")), bNormalInside);
	}

	// Fusion tags, preview and missing partner on real card widgets: desktop,
	// mobile and narrow mobile at 100 % and 135 % text.
	struct FScopedTextPercent
	{
		FString OriginalIni = GGameUserSettingsIni;
		int32 OriginalText = WS2InterfaceStyle::PreferredTextPercent();
		FString TempIni;
		explicit FScopedTextPercent(int32 Percent)
		{
			if (GConfig)
			{
				TempIni = FConfigCacheIni::NormalizeConfigIniPath(FPaths::CreateTempFilename(
					*FPaths::ProjectSavedDir(), TEXT("WS2ShopLayout-"), TEXT(".ini")));
				GConfig->Add(TempIni, FConfigFile());
				GGameUserSettingsIni = TempIni;
			}
			WS2InterfaceStyle::SetTextPercent(Percent);
		}
		~FScopedTextPercent()
		{
			WS2InterfaceStyle::SetTextPercent(OriginalText);
			GGameUserSettingsIni = OriginalIni;
			if (!TempIni.IsEmpty())
			{
				GConfig->UnloadFile(TempIni);
				IFileManager::Get().Delete(*TempIni, false, true);
			}
		}
	};
	for (const int32 TextPercent : { 100, 135 })
	{
		FScopedTextPercent TextGuard(TextPercent);
		for (const FMode& Mode : Modes)
		{
			SWS2Hud::SetLogicalViewportForTest(Mode.Viewport);
			TSharedPtr<FWS2RunState> FusionModel = MakeFusionShopModel();
			TSharedRef<SWS2Hud> FusionHud = SNew(SWS2Hud).State(FusionModel).MobileLayout(Mode.bMobile);
			TMap<const SWidget*, FGeometry> FusionMap;
			LayoutHud(FusionHud, Mode.Viewport, FusionMap);
			for (int32 Pass = 0; Pass < 3; ++Pass)
			{
				FusionHud->UpdateShopCardsScrollLimitForTest();
				LayoutHud(FusionHud, Mode.Viewport, FusionMap);
			}
			const FString Prefix = FString::Printf(TEXT("Fusion %s %d%%"), Mode.Name, TextPercent);
			FGeometry FusionPanel;
			const bool bPanel = FindWidgetGeometry(FusionMap, FusionHud->GetShopPanelWidgetForTest(), FusionPanel);
			TestTrue(*(Prefix + TEXT(": shop panel is laid out")), bPanel);
			AddInfo(FString::Printf(TEXT("LAYOUT %s panel local=%.1fx%.1f scale=%.3f"), *Prefix,
				FusionPanel.GetLocalSize().X, FusionPanel.GetLocalSize().Y,
				FusionPanel.GetAccumulatedLayoutTransform().GetScale()));
			const FSlateRect PanelRect = bPanel ? AbsoluteRect(FusionPanel) : FSlateRect();
			TestTrue(*(Prefix + TEXT(": shop panel fits inside the viewport")),
				bPanel && RectInside(PanelRect, FSlateRect(0.f, 0.f, Mode.Viewport.X, Mode.Viewport.Y)));
			if (TextPercent <= 105)
			{
				// Desktop opens the fusion view without the recipe list, so the
				// fusion cards keep the readable shop scale. The 135 % layout is
				// covered by the HUD-80 % and HUD-100 % proof matrix and the fit checks below.
				TestTrue(*(Prefix + TEXT(": shop keeps its readable scale")),
					bPanel && FusionPanel.GetAccumulatedLayoutTransform().GetScale()
						>= WS2HudLayout::Constants::MinReadableShopScale);
			}
			bool bAnyFusionTag = false;
			for (int32 Index = 0; Index < 4; ++Index)
			{
				FGeometry CardGeo;
				const bool bCard = FindWidgetGeometry(FusionMap, FusionHud->GetShopCardWidgetForTest(Index), CardGeo);
				TestTrue(*(Prefix + FString::Printf(TEXT(": card %d is laid out"), Index)), bCard);
				if (bCard)
				{
					AddInfo(FString::Printf(TEXT("LAYOUT %s card %d local=%.1fx%.1f screen=%.1fx%.1f"), *Prefix, Index,
						CardGeo.GetLocalSize().X, CardGeo.GetLocalSize().Y,
						CardGeo.GetLocalSize().X * CardGeo.GetAccumulatedLayoutTransform().GetScale(),
						CardGeo.GetLocalSize().Y * CardGeo.GetAccumulatedLayoutTransform().GetScale()));
				}
				const FSlateRect CardRect = bCard ? AbsoluteRect(CardGeo) : FSlateRect();
				if (bCard && bPanel)
				{
					TestTrue(*(Prefix + FString::Printf(TEXT(": card %d stays inside the shop panel"), Index)), RectInside(CardRect, PanelRect));
				}
				const FString Lines[3] = {
					FusionHud->GetShopFusionTagForTest(Index), FusionHud->GetShopFusionPreviewForTest(Index),
					FusionHud->GetShopFusionMissingForTest(Index) };
				const TSharedPtr<STextBlock> Widgets[3] = {
					FusionHud->GetShopFusionTagWidgetForTest(Index), FusionHud->GetShopFusionPreviewWidgetForTest(Index),
					FusionHud->GetShopFusionMissingWidgetForTest(Index) };
				float LastBottom = -1.f;
				bool bPrevVisible = false;
				for (int32 Line = 0; Line < 3; ++Line)
				{
					if (Lines[Line].IsEmpty()) continue;
					if (Line == 0) bAnyFusionTag = true;
					FGeometry LineGeo;
					const bool bFound = Widgets[Line].IsValid() && FindWidgetGeometry(FusionMap, Widgets[Line], LineGeo);
					TestTrue(*(Prefix + FString::Printf(TEXT(": card %d line %d is laid out"), Index, Line)), bFound);
					if (!bFound || !bCard) continue;
					const FSlateRect LineRect = AbsoluteRect(LineGeo);
					TestTrue(*(Prefix + FString::Printf(TEXT(": card %d line %d stays inside its card"), Index, Line)), RectInside(LineRect, CardRect));
					TestTrue(*(Prefix + FString::Printf(TEXT(": card %d line %d is visible"), Index, Line)),
						LineRect.GetSize().X > 1.f && LineRect.GetSize().Y > 1.f);
					const FVector2D Desired = Widgets[Line]->GetDesiredSize() * LineGeo.GetAccumulatedLayoutTransform().GetScale();
					TestTrue(*(Prefix + FString::Printf(TEXT(": card %d line %d is not clipped"), Index, Line)),
						Desired.X <= LineRect.GetSize().X + 1.5f && Desired.Y <= LineRect.GetSize().Y + 1.5f);
					if (bPrevVisible)
					{
						TestTrue(*(Prefix + FString::Printf(TEXT(": card %d line %d does not overlap the line above"), Index, Line)),
							LineRect.Top >= LastBottom - 0.5f);
					}
					LastBottom = LineRect.Bottom;
					bPrevVisible = true;
					AddInfo(FString::Printf(TEXT("LAYOUT %s card %d line %d text=%.48s rect=%.1f,%.1f %.1fx%.1f local=%.1fx%.1f desired=%.1fx%.1f font=%.1f scale=%.3f"),
						*Prefix, Index, Line, *Lines[Line], LineRect.Left, LineRect.Top, LineRect.GetSize().X, LineRect.GetSize().Y,
						LineGeo.GetLocalSize().X, LineGeo.GetLocalSize().Y, Desired.X, Desired.Y,
						Widgets[Line]->GetFont().Size, LineGeo.GetAccumulatedLayoutTransform().GetScale()));
				}
			}
			TestTrue(*(Prefix + TEXT(": fusion lines are shown on the cards")), bAnyFusionTag);
		}
	}
	SWS2Hud::SetLogicalViewportForTest(FVector2D::ZeroVector);

	// An already open shop grows from four to eight compare rows: the cap engages without reflowing the scale.
	{
		const FVector2D GrowViewport(1280.0, 720.0);
		SWS2Hud::SetLogicalViewportForTest(GrowViewport);
		TSharedPtr<FWS2RunState> GrowModel = MakeCardShopModel(4);
		TSharedRef<SWS2Hud> GrowHud = SNew(SWS2Hud).State(GrowModel).MobileLayout(false);
		TMap<const SWidget*, FGeometry> GrowMap;
		LayoutHud(GrowHud, GrowViewport, GrowMap);
		for (int32 Pass = 0; Pass < 3; ++Pass)
		{
			GrowHud->UpdateShopCardsScrollLimitForTest();
			LayoutHud(GrowHud, GrowViewport, GrowMap);
		}
		FGeometry GrowPanelBefore;
		TestTrue(TEXT("growth: four-row shop panel is laid out"),
			FindWidgetGeometry(GrowMap, GrowHud->GetShopPanelWidgetForTest(), GrowPanelBefore));
		const float GrowScaleBefore = GrowPanelBefore.GetAccumulatedLayoutTransform().GetScale();
		GrowModel->ShopOffers[0] = MakeCompareOffer(8);
		TestEqual(TEXT("growth: existing card syncs to eight rows"), GrowHud->GetShopCompareRowCountForTest(0), 8);
		for (int32 Pass = 0; Pass < 3; ++Pass)
		{
			GrowHud->UpdateShopCardsScrollLimitForTest();
			LayoutHud(GrowHud, GrowViewport, GrowMap);
		}
		FGeometry GrowPanel, GrowRegion, GrowRow, GrowCard, GrowRow7;
		TestTrue(TEXT("growth: panel is laid out"), FindWidgetGeometry(GrowMap, GrowHud->GetShopPanelWidgetForTest(), GrowPanel));
		TestTrue(TEXT("growth: cards region is laid out"), FindWidgetGeometry(GrowMap, GrowHud->GetShopCardsRegionWidgetForTest(), GrowRegion));
		TestTrue(TEXT("growth: cards row is laid out"), FindWidgetGeometry(GrowMap, GrowHud->GetShopCardsRowWidgetForTest(), GrowRow));
		TestTrue(TEXT("growth: card is laid out"), FindWidgetGeometry(GrowMap, GrowHud->GetShopCardWidgetForTest(0), GrowCard));
		TestTrue(TEXT("growth: eighth row widget is in the tree"), FindWidgetGeometry(GrowMap, GrowHud->GetShopCompareRowWidgetForTest(0, 7), GrowRow7));
		TestTrue(TEXT("growth: region caps the taller content"), GrowRow.GetLocalSize().Y > GrowRegion.GetLocalSize().Y + 2.f);
		TestTrue(TEXT("growth: eight-row content exceeds the four-row cap"), GrowHud->GetShopCardsHeightLimitForTest() > 1.f);
		TestTrue(TEXT("growth: panel keeps its readable scale after row growth"),
			GrowPanel.GetAccumulatedLayoutTransform().GetScale() >= GrowScaleBefore - 0.02f);
		TestTrue(TEXT("growth: eighth row stays inside the card"), RectInside(AbsoluteRect(GrowRow7), AbsoluteRect(GrowCard)));
	}

	// Narrow mobile layout: the real "Danach:" block must wrap and grow in height.
	SWS2Hud::SetLogicalViewportForTest(FVector2D(1024.0, 720.0));
	const FString ShortGains = TEXT("Schaden +10 %");
	const FString LongGains = TEXT("Schaden +18 % · Tempo +12 % · Rüstung +10 · Max. Leben +40 · Krit +7 % · ")
		TEXT("Brand 2,0/s · Reichweite +15 % · Takt −0,2 s · Schaden +18 % · Tempo +12 % · ")
		TEXT("Rüstung +10 · Max. Leben +40 · Krit +7 % · Brand 2,0/s · Reichweite +15 % · Takt −0,2 s · ")
		TEXT("Schaden +18 % · Tempo +12 % · Rüstung +10 · Max. Leben +40");
	const auto MakeRecipeHud = [&LongGains, &ShortGains](const FString& Gains, bool bLong) -> TSharedRef<SWS2Hud>
	{
		FSlot Dart;
		Dart.Base.Id = TEXT("dart");
		Dart.Base.Tier = 0;
		FSlot Flamer;
		Flamer.Base.Id = TEXT("flamer");
		Flamer.Base.Tier = 0;
		const TArray<FSlot> Slots = { Dart, Flamer, FSlot{}, FSlot{}, FSlot{}, FSlot{} };
		TArray<FWS2FusionRecipeView> Views = DescribeRecipes(Slots);
		for (FWS2FusionRecipeView& View : Views)
		{
			View.PreviewGains = bLong ? LongGains : ShortGains;
		}
		TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>();
		Model->bShopOpen = true;
		Model->bWeaponFusionEnabled = true;
		Model->bCanSkipShop = true;
		Model->ShopRevision = 2;
		Model->Materials = 100;
		Model->FusionRecipes = Views;
		Model->ShopOffers.Add(MakeCompareOffer(1));
		for (int32 Slot = 0; Slot < FWS2ShopWeaponSlot::Count; ++Slot)
		{
			FWS2ShopWeaponSlot Weapon;
			if (Slot == 0) { Weapon.Label = TEXT("Wurfpistole"); Weapon.Tier = 0; Weapon.Refund = 10; Weapon.WeaponId = TEXT("dart"); }
			else if (Slot == 1) { Weapon.Label = TEXT("Flammenwerfer"); Weapon.Tier = 0; Weapon.Refund = 10; Weapon.WeaponId = TEXT("flamer"); }
			Model->ShopWeaponSlots.Add(Weapon);
		}
		TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(Model).MobileLayout(true);
		Hud->SetPendingFusionForTest(0, 1);
		return Hud;
	};
	TSharedRef<SWS2Hud> ShortHud = MakeRecipeHud(ShortGains, false);
	TSharedRef<SWS2Hud> LongHud = MakeRecipeHud(LongGains, true);
	TMap<const SWidget*, FGeometry> ShortMap;
	TMap<const SWidget*, FGeometry> LongMap;
	const FVector2D NarrowViewport(1024.0, 720.0);
	LayoutHud(ShortHud, NarrowViewport, ShortMap);
	LayoutHud(LongHud, NarrowViewport, LongMap);
	FGeometry ShortGainsGeo, LongGainsGeo, ShortPanelGeo, LongPanelGeo;
	const bool bShortGainsFound = FindWidgetGeometry(ShortMap, ShortHud->GetMobileRecipeGainsWidgetForTest(), ShortGainsGeo);
	const bool bLongGainsFound = FindWidgetGeometry(LongMap, LongHud->GetMobileRecipeGainsWidgetForTest(), LongGainsGeo);
	const bool bShortPanelFound = FindWidgetGeometry(ShortMap, ShortHud->GetMobileRecipePanelWidgetForTest(), ShortPanelGeo);
	const bool bLongPanelFound = FindWidgetGeometry(LongMap, LongHud->GetMobileRecipePanelWidgetForTest(), LongPanelGeo);
	TestTrue(TEXT("narrow mobile: one-line Danach widget is laid out"), bShortGainsFound && bShortPanelFound);
	TestTrue(TEXT("narrow mobile: long Danach widget is laid out"), bLongGainsFound && bLongPanelFound);
	if (bShortGainsFound && bLongGainsFound && bShortPanelFound && bLongPanelFound)
	{
		const float ShortHeight = ShortGainsGeo.GetLocalSize().Y;
		const float LongHeight = LongGainsGeo.GetLocalSize().Y;
		const float ShortWidth = ShortGainsGeo.GetLocalSize().X;
		const float LongWidth = LongGainsGeo.GetLocalSize().X;
		const float WrapWidth = WS2HudStyle::MobileRecipeGainsWrapWidth(1240.f);
		const FSlateFontInfo GainsFont = LongHud->GetMobileRecipeGainsWidgetForTest().IsValid()
			? StaticCastSharedPtr<STextBlock>(LongHud->GetMobileRecipeGainsWidgetForTest())->GetFont() : FSlateFontInfo();
		const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		const float ShortSingleLine = static_cast<float>(FontMeasure->Measure(FText::FromString(TEXT("Danach: ") + ShortGains), GainsFont).X);
		const float LongSingleLine = static_cast<float>(FontMeasure->Measure(FText::FromString(TEXT("Danach: ") + LongGains), GainsFont).X);
		AddInfo(FString::Printf(TEXT("LAYOUT Mobil schmal short=%.1fx%.1f long=%.1fx%.1f wrap=%.1f measuredShort=%.1f measuredLong=%.1f panel=%.1fx%.1f / %.1fx%.1f textLen=%d"),
			ShortWidth, ShortHeight, LongWidth, LongHeight, WrapWidth, ShortSingleLine, LongSingleLine,
			ShortPanelGeo.GetLocalSize().X, ShortPanelGeo.GetLocalSize().Y,
			LongPanelGeo.GetLocalSize().X, LongPanelGeo.GetLocalSize().Y, LongGains.Len()));
		TestTrue(TEXT("narrow mobile: short Danach text fits one line and is laid out"), ShortSingleLine <= WrapWidth && ShortHeight > 2.f);
		TestTrue(TEXT("narrow mobile: long Danach text is wider than the wrap width"), LongSingleLine > WrapWidth);
		TestTrue(TEXT("narrow mobile: long Danach text is multiple lines taller than one line"),
			LongHeight >= ShortHeight * 1.8f && LongHeight > ShortHeight + 6.f);
		TestTrue(TEXT("narrow mobile: Danach widget keeps the recipe row width"),
			LongWidth > 0.f && LongWidth <= LongPanelGeo.GetLocalSize().X + 1.f);
		TestTrue(TEXT("narrow mobile: Danach widget stays inside its recipe panel"),
			RectInside(AbsoluteRect(LongGainsGeo), AbsoluteRect(LongPanelGeo)));
		TestTrue(TEXT("narrow mobile: long Danach text fits the panel without clipping"),
			LongGainsGeo.GetLocalSize().Y <= LongPanelGeo.GetLocalSize().Y);
	}
	SWS2Hud::SetLogicalViewportForTest(FVector2D::ZeroVector);
	return true;
}
#endif
