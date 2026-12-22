#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Hud.h"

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
	TArray<FWS2FusionRecipeView> NearlyRecipes = { Nearly };
	TArray<FWS2ShopWeaponSlot> NearSlots;
	FWS2ShopWeaponSlot NearSlot;
	NearSlot.WeaponId = TEXT("loeschwasser");
	NearSlots.Add(NearSlot);
	const FString NearlyOverview = FusionOverview(NearlyRecipes, true);
	TestTrue(TEXT("Fusion overview counts the nearly ready state"),
		NearlyOverview.Contains(TEXT("1 gleich so weit")) && NearlyOverview.Contains(TEXT("0 angefangen")));
	TestEqual(TEXT("Nearly ready base is tagged as one step away"),
		FusionOfferHint(TEXT("loeschwasser"), NearlyRecipes, NearSlots, true),
		FString(TEXT("FUSION GLEICH SO WEIT · Dampfstoss")));
	TestEqual(TEXT("Missing partner is tagged as one step away"),
		FusionOfferHint(TEXT("giftblick"), NearlyRecipes, NearSlots, true),
		FString(TEXT("FUSION GLEICH SO WEIT · Dampfstoss")));
	TestEqual(TEXT("Unrelated offer stays untagged while nearly ready"),
		FusionOfferHint(TEXT("schrotflinte"), NearlyRecipes, NearSlots, true), FString());

	TArray<FWS2ShopWeaponSlot> Slots;
	FWS2ShopWeaponSlot Base;
	Base.WeaponId = TEXT("giftblick");
	Base.Tier = 0;
	Slots.Add(Base);
	FWS2ShopWeaponSlot Second;
	Second.WeaponId = TEXT("loeschwasser");
	Second.Tier = 0;
	Slots.Add(Second);

	TestEqual(TEXT("Owned base marks the ingredient as fusion material"),
		FusionOfferHint(TEXT("giftblick"), Recipes, Slots, true), FString(TEXT("FUSION-ZUTAT · Dampfstoss")));
	TestEqual(TEXT("Owned ingredient marks the base as fusion base"),
		FusionOfferHint(TEXT("loeschwasser"), Recipes, Slots, true), FString(TEXT("FUSION-BASIS · Dampfstoss")));
	TestEqual(TEXT("Ready recipe wins over the plain base hint"),
		FusionOfferHint(TEXT("flamme"), Recipes, Slots, true), FString(TEXT("FUSION-BEREIT · Sonnenfeuer")));
	TestEqual(TEXT("Ready recipe base is marked as ready too"),
		FusionOfferHint(TEXT("sonnenstrahl"), Recipes, Slots, true), FString(TEXT("FUSION-BEREIT · Sonnenfeuer")));
	TestEqual(TEXT("Unrelated offer gets no fusion tag"),
		FusionOfferHint(TEXT("schrotflinte"), Recipes, Slots, true), FString());
	TestEqual(TEXT("Hint is empty when fusion is disabled"),
		FusionOfferHint(TEXT("flamme"), Recipes, Slots, false), FString());
	TestEqual(TEXT("Recipe base without owned ingredient still shows the fusion path"),
		FusionOfferHint(TEXT("frost"), Recipes, Slots, true), FString(TEXT("FUSIONS-BASIS · Frostkette")));
	TestTrue(TEXT("Build help explains fusion bases and order"),
		ShopBuildHelp(true).Contains(TEXT("Basis + Zutaten")) && ShopBuildHelp(true).Contains(TEXT("Reihenfolge")));
	TestTrue(TEXT("Build help without fusion explains tiers and secondary weapons"),
		ShopBuildHelp(false).Contains(TEXT("Zweitwaffe")));
	return true;
}
#endif
