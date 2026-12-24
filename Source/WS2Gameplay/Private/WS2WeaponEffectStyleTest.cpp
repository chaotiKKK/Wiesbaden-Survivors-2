#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Data.h"
#include "WS2WeaponFusion.h"
#include "WS2WeaponVisualProfile.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WeaponEffectStyleTest, "WS2.Weapons.Effects.StyleSeparation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WeaponEffectStyleTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase::Get().EnsureLoaded();
	struct FWeaponStyleCase { const TCHAR* WeaponId; EWS2WeaponStyle Style; };
	const FWeaponStyleCase Cases[] = {
		{ TEXT("flamer"), EWS2WeaponStyle::Ember },
		{ TEXT("frost"), EWS2WeaponStyle::Frost },
		{ TEXT("blitzableiter"), EWS2WeaponStyle::Storm },
		{ TEXT("loeschwasser"), EWS2WeaponStyle::Water },
		{ TEXT("plasma"), EWS2WeaponStyle::Plasma },
		{ TEXT("railgun"), EWS2WeaponStyle::Rail },
		{ TEXT("giftblick"), EWS2WeaponStyle::Toxin },
	};
	TSet<FString> Families;
	for (const FWeaponStyleCase& Case : Cases)
	{
		const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(Case.WeaponId);
		if (!TestNotNull(*FString::Printf(TEXT("%s weapon exists"), Case.WeaponId), Def))
		{
			continue;
		}
		const EWS2WeaponStyle Resolved = WS2WeaponVisual::StyleFor(Def->Id, Def->Kind, Def->GetTier(0).Element);
		TestEqual(*FString::Printf(TEXT("%s resolves the %s effect style"), Case.WeaponId,
			WS2WeaponVisual::Profile(Case.Style).Family), static_cast<int32>(Resolved), static_cast<int32>(Case.Style));
		Families.Add(WS2WeaponVisual::Profile(Case.Style).Family);
	}
	TestEqual(TEXT("fire, frost, storm, water, plasma, rail and toxin use seven distinct style families"),
		Families.Num(), 7);
	for (int32 A = 0; A < UE_ARRAY_COUNT(Cases); ++A)
	{
		for (int32 B = A + 1; B < UE_ARRAY_COUNT(Cases); ++B)
		{
			// Style palette tints must differ; individual weapons may share an
			// authored weapon colour (e.g. frost and water are both cyan), so the
			// rendered effect shape comes from the distinct style family.
			const FLinearColor& CA = WS2WeaponVisual::Profile(Cases[A].Style).Tint;
			const FLinearColor& CB = WS2WeaponVisual::Profile(Cases[B].Style).Tint;
			const float Distance = FMath::Sqrt(FMath::Square(CA.R - CB.R) + FMath::Square(CA.G - CB.G)
				+ FMath::Square(CA.B - CB.B));
			TestTrue(*FString::Printf(TEXT("effect style tints %s and %s are visibly distinct"),
				WS2WeaponVisual::Profile(Cases[A].Style).Family, WS2WeaponVisual::Profile(Cases[B].Style).Family),
				Distance > 0.15f);
		}
	}

	// All fusion recipes contribute their own style, tint and element accent.
	const TArray<WS2WeaponFusion::FRecipe>& Recipes = WS2WeaponFusion::Recipes();
	TestEqual(TEXT("five fusion recipes define the fusion effects"), Recipes.Num(), 5);
	for (int32 A = 0; A < Recipes.Num(); ++A)
	{
		const WS2WeaponFusion::FRecipe& Recipe = Recipes[A];
		const EWS2WeaponStyle Style = WS2WeaponVisual::FusionStyleFor(Recipe.Id, EWS2WeaponStyle::Brass);
		EWS2WeaponStyle ParsedStyle = EWS2WeaponStyle::Brass;
		TestTrue(*FString::Printf(TEXT("%s fusion style comes from recipe data"), *Recipe.Id),
			WS2WeaponVisual::TryWeaponStyleFromName(Recipe.Style, ParsedStyle) && Style == ParsedStyle);
		const FLinearColor FusionColor = WS2WeaponVisual::FusionTint(Recipe.Id, Style);
		for (int32 B = A + 1; B < Recipes.Num(); ++B)
		{
			const FLinearColor Other = WS2WeaponVisual::FusionTint(Recipes[B].Id, Style);
			const float Distance = FMath::Sqrt(FMath::Square(FusionColor.R - Other.R)
				+ FMath::Square(FusionColor.G - Other.G) + FMath::Square(FusionColor.B - Other.B));
			TestTrue(*FString::Printf(TEXT("fusion tints %s and %s are distinguishable"), *Recipe.Id, *Recipes[B].Id),
				Distance > 0.25f);
		}
		// The electric jet layer must use the recipe tint, not an old fixed blue.
		const bool bElectric = Recipe.Style == TEXT("storm");
		if (bElectric)
		{
			const FLinearColor Layer = WS2WeaponVisual::EffectLayerTint(Style, true, false, false, FusionColor);
			TestTrue(*FString::Printf(TEXT("%s electric layer keeps its recipe tint"), *Recipe.Id),
				Layer.Equals(FusionColor, 0.001f));
			TestTrue(TEXT("storm layer tint is teal, not the old pale blue"),
				FusionColor.G > 0.8f && FusionColor.B > 0.7f && FusionColor.R < 0.4f);
			TestTrue(TEXT("storm layer without FX colour falls back to the style tint"),
				WS2WeaponVisual::EffectLayerTint(Style, true, false, false, FLinearColor::White)
					.Equals(WS2WeaponVisual::Profile(Style).Tint, 0.001f));
		}
		if (Recipe.Element.Contains(TEXT("ice")) || Recipe.Element.Contains(TEXT("fire")))
		{
			TestTrue(*FString::Printf(TEXT("%s exposes its elemental accent to FX code"), *Recipe.Id),
				(Recipe.Element.Contains(TEXT("ice")) && WS2WeaponVisual::FusionElementContains(Recipe.Id, TEXT("ice")))
				|| (Recipe.Element.Contains(TEXT("fire")) && WS2WeaponVisual::FusionElementContains(Recipe.Id, TEXT("fire"))));
		}
	}
	return true;
}
#endif
