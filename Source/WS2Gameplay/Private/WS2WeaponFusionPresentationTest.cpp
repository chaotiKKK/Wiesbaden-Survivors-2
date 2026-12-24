#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponFusion.h"
#include "WS2WeaponVisualProfile.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2FusionPresentationTest,
	"WS2.Mutator.WeaponFusion.PresentationCache",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2FusionPresentationTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
	if (!TestNotNull(TEXT("hero pawn"), Pawn))
	{
		World->DestroyWorld(false);
		return false;
	}
	WS2::FDatabase::Get().EnsureLoaded();

	// 1) A fused cache key (id|recipe) must keep a rendered muzzle point.
	UStaticMesh* Starter = LoadObject<UStaticMesh>(nullptr,
		*WS2WeaponVisual::StarterMeshPath(WS2WeaponVisual::ModelId(TEXT("dart"), EWS2WeaponStyle::Brass)));
	if (!TestNotNull(TEXT("starter dart mesh"), Starter))
	{
		World->DestroyWorld(false);
		return false;
	}
	Pawn->HeldWeapon->SetStaticMesh(Starter);
	Pawn->HeldWeapon->SetHiddenInGame(false);
	Pawn->HeldWeapon->SetVisibility(true, true);
	Pawn->HeldWeapon->SetRelativeLocation(FVector::ZeroVector);
	Pawn->LoadedWeaponLook = FName(TEXT("dart|dart_glut"));
	const TOptional<FVector> FusedMuzzle = Pawn->GetRenderedWeaponEmitter(TEXT("dart"), EWS2WeaponStyle::Brass);
	TestTrue(TEXT("fused id|recipe keeps a rendered muzzle point"), FusedMuzzle.IsSet());
	if (FusedMuzzle.IsSet())
	{
		Pawn->HeldWeapon->SetRelativeLocation(FVector(0.0, 0.0, 10.0));
		const TOptional<FVector> MovedMuzzle = Pawn->GetRenderedWeaponEmitter(TEXT("dart"), EWS2WeaponStyle::Brass);
		TestTrue(TEXT("muzzle follows the updated held transform"),
			MovedMuzzle.IsSet() && FVector::Dist(MovedMuzzle.GetValue(), FusedMuzzle.GetValue()) > 1.0);
	}

	// 2) Same weapon id, new recipe (late replication): the slot mesh reloads.
	Pawn->CarriedWeaponIds.SetNum(6);
	Pawn->CarriedFusionRecipeIds.SetNum(6);
	Pawn->LoadedCarriedWeaponIds.SetNum(6);
	Pawn->LoadedCarriedFusionRecipeIds.SetNum(6);
	for (int32 Slot = 0; Slot < 6; ++Slot)
	{
		Pawn->CarriedWeaponIds[Slot] = NAME_None;
		Pawn->CarriedFusionRecipeIds[Slot] = NAME_None;
		Pawn->LoadedCarriedWeaponIds[Slot] = NAME_None;
		Pawn->LoadedCarriedFusionRecipeIds[Slot] = NAME_None;
	}
	Pawn->CarriedWeaponIds[1] = FName(TEXT("dart"));
	Pawn->UpdateCarriedWeaponPresentation(0);
	const UStaticMesh* StarterSlot = Pawn->CarriedWeapons[1]->GetStaticMesh();
	TestNotNull(TEXT("unfused slot model is loaded"), StarterSlot);

	Pawn->CarriedFusionRecipeIds[1] = FName(TEXT("dart_glut"));
	Pawn->UpdateCarriedWeaponPresentation(0);
	TestTrue(TEXT("late recipe is stored in the slot cache"),
		Pawn->LoadedCarriedFusionRecipeIds[1] == FName(TEXT("dart_glut")));
	const UStaticMesh* FusedSlot = Pawn->CarriedWeapons[1]->GetStaticMesh();
	TestNotNull(TEXT("fused slot model is loaded"), FusedSlot);
	TestTrue(TEXT("slot model changed when only the recipe changed"), FusedSlot != StarterSlot);

	// 3) Duplicate ids resolve through the preferred replicated slot.
	Pawn->CarriedWeaponIds[0] = FName(TEXT("dart"));
	Pawn->CarriedWeaponIds[1] = FName(TEXT("dart"));
	TestEqual(TEXT("preferred slot wins for duplicate ids"), Pawn->ResolveWeaponSlot(TEXT("dart"), 1), 1);
	TestEqual(TEXT("unpreferred duplicate falls back to the first match"), Pawn->ResolveWeaponSlot(TEXT("dart"), 5), 0);

	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2FusionVisualProfileTest,
	"WS2.Mutator.WeaponFusion.VisualProfile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2FusionVisualProfileTest::RunTest(const FString&)
{
	// Held model, attack pose, projectiles and effects resolve style, tint, mesh
	// and projectile look from fusion_recipes.json. No recipe-id table lives in
	// the presentation/renderer code.
	WS2::FDatabase::Get().EnsureLoaded();
	const TArray<WS2WeaponFusion::FRecipe>& Recipes = WS2WeaponFusion::Recipes();
	TestTrue(TEXT("all five shipped fusion recipes load from data"), Recipes.Num() >= 5);
	for (const WS2WeaponFusion::FRecipe& Recipe : Recipes)
	{
		const FString Label = Recipe.Id;
		EWS2WeaponStyle ParsedStyle = EWS2WeaponStyle::Brass;
		TestTrue(*FString::Printf(TEXT("%s style string maps to one of 15 weapon styles"), *Label),
			WS2WeaponVisual::TryWeaponStyleFromName(Recipe.Style, ParsedStyle));
		TestTrue(*FString::Printf(TEXT("%s resolves its style from recipe data"), *Label),
			WS2WeaponVisual::FusionStyleFor(Recipe.Id, EWS2WeaponStyle::Brass) == ParsedStyle);
		TestTrue(*FString::Printf(TEXT("%s recipe tint is parsed and resolvable"), *Label),
			Recipe.Tint.A > 0.99f && Recipe.Tint.GetMax() - Recipe.Tint.GetMin() > 0.2f);
		TestTrue(*FString::Printf(TEXT("%s visual tint equals the recipe data"), *Label),
			WS2WeaponVisual::FusionTint(Recipe.Id, ParsedStyle).Equals(Recipe.Tint, 0.0001f));
		TestTrue(*FString::Printf(TEXT("%s fused mesh path comes from recipe data"), *Label),
			!Recipe.MeshPath.IsEmpty() && WS2WeaponVisual::FusedMeshPath(Recipe.Id) == Recipe.MeshPath);
		TestTrue(*FString::Printf(TEXT("%s projectile look comes from recipe data"), *Label),
			WS2WeaponVisual::FusionLook(Recipe.Id) == Recipe.Look);
		TArray<FString> Elements;
		Recipe.Element.ParseIntoArray(Elements, TEXT("_"), true);
		for (const FString& Element : Elements)
		{
			TestTrue(*FString::Printf(TEXT("%s element %s is queryable by effects"), *Label, *Element),
				WS2WeaponVisual::FusionElementContains(Recipe.Id, *Element));
		}
	}
	for (int32 A = 0; A < Recipes.Num(); ++A)
	{
		for (int32 B = A + 1; B < Recipes.Num(); ++B)
		{
			const FLinearColor& CA = Recipes[A].Tint;
			const FLinearColor& CB = Recipes[B].Tint;
			const float Distance = FMath::Sqrt(FMath::Square(CA.R - CB.R) + FMath::Square(CA.G - CB.G)
				+ FMath::Square(CA.B - CB.B));
			TestTrue(*FString::Printf(TEXT("recipe tints %s and %s are clearly distinct"), *Recipes[A].Id, *Recipes[B].Id),
				Distance > 0.25f);
		}
	}
	TestTrue(TEXT("all 15 weapon styles have a unique family and round-trip through the style-name mapping"),
		static_cast<int32>(EWS2WeaponStyle::Count) == 15);
	TSet<FString> Families;
	for (int32 Index = 0; Index < static_cast<int32>(EWS2WeaponStyle::Count); ++Index)
	{
		const EWS2WeaponStyle Style = static_cast<EWS2WeaponStyle>(Index);
		const WS2WeaponVisual::FStyle& StyleProfile = WS2WeaponVisual::Profile(Style);
		Families.Add(StyleProfile.Family);
		EWS2WeaponStyle Parsed = EWS2WeaponStyle::Brass;
		TestTrue(*FString::Printf(TEXT("style %s parses back to itself"), StyleProfile.Family),
			WS2WeaponVisual::TryWeaponStyleFromName(StyleProfile.Family, Parsed) && Parsed == Style);
	}
	TestEqual(TEXT("15 distinct style family names cover every weapon style"), Families.Num(), 15);
	TestTrue(TEXT("plain weapon keeps its base tint"),
		WS2WeaponVisual::FusionTint(TEXT("unknown_recipe"), EWS2WeaponStyle::Water)
			.Equals(WS2WeaponVisual::Profile(EWS2WeaponStyle::Water).Tint, 0.001f));
	TestTrue(TEXT("unknown recipe keeps the fallback style"),
		WS2WeaponVisual::FusionStyleFor(TEXT("unknown_recipe"), EWS2WeaponStyle::Slug) == EWS2WeaponStyle::Slug);
	return true;
}
#endif
