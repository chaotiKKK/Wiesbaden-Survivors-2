#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2WeaponFusion.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WeaponFusionTest, "WS2.Mutator.WeaponFusion.Contract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WeaponFusionTest::RunTest(const FString&)
{
	using namespace WS2WeaponFusion;
	const auto Valid = [](const FWS2FusionIngredient& Item)
	{
		return !Item.Id.IsEmpty() && Item.Tier >= 0 && Item.Tier <= 3;
	};
	const auto MakeSlot = [](const TCHAR* Id, int32 Tier)
	{
		FSlot Slot;
		Slot.Base.Id = Id;
		Slot.Base.Tier = Tier;
		return Slot;
	};
	TArray<FSlot> Slots{MakeSlot(TEXT("dart"), 2), MakeSlot(TEXT("water"), 1),
		MakeSlot(TEXT("saw"), 3), MakeSlot(TEXT("laser"), 0), MakeSlot(TEXT("pistol"), 0)};
	TestTrue(TEXT("disabled mutator cannot fuse"), TryFuse(Slots, 0, 1, false, Valid) == EResult::Disabled);
	TestTrue(TEXT("disabled does not consume any slot"), Slots[0].Donors.IsEmpty() && Slots[1].Base.Id == TEXT("water"));
	TestTrue(TEXT("same slot rejected"), TryFuse(Slots, 0, 0, true, Valid) == EResult::InvalidSlots);
	TestTrue(TEXT("invalid slot rejected"), TryFuse(Slots, -1, 1, true, Valid) == EResult::InvalidSlots);
	TestTrue(TEXT("first pair fuses"), TryFuse(Slots, 0, 1, true, Valid) == EResult::Success);
	TestTrue(TEXT("base and source tier retained"), Slots[0].Base.Id == TEXT("dart") && Slots[0].Base.Tier == 2
		&& Slots[0].Donors.Num() == 1 && Slots[0].Donors[0].Id == TEXT("water") && Slots[0].Donors[0].Tier == 1);
	TestTrue(TEXT("source consumed exactly once"), Slots[1].Base.Id.IsEmpty() && Slots[1].Donors.IsEmpty());
	TestTrue(TEXT("replayed request cannot duplicate"), TryFuse(Slots, 0, 1, true, Valid) == EResult::EmptySlot);
	TestTrue(TEXT("second pair fuses"), TryFuse(Slots, 2, 3, true, Valid) == EResult::Success);
	TestTrue(TEXT("already fused pairs fuse"), TryFuse(Slots, 0, 2, true, Valid) == EResult::Success);
	TestTrue(TEXT("four original weapons and tiers retained"), Slots[0].Donors.Num() == 3
		&& Slots[0].Donors[1].Id == TEXT("saw") && Slots[0].Donors[1].Tier == 3
		&& Slots[0].Donors[2].Id == TEXT("laser") && Slots[0].Donors[2].Tier == 0);
	TestTrue(TEXT("consumed fusion source empty"), Slots[2].Base.Id.IsEmpty() && Slots[2].Donors.IsEmpty());
	TestTrue(TEXT("limit rejects fifth ingredient"), TryFuse(Slots, 0, 4, true, Valid) == EResult::LimitExceeded);
	TestTrue(TEXT("limit failure preserves both"), Slots[0].Donors.Num() == 3 && Slots[4].Base.Id == TEXT("pistol"));
	Slots[1] = MakeSlot(TEXT("water"), 1);
	TestTrue(TEXT("duplicate across fusion and inventory rejected"), ValidateInventory(Slots, Valid) == EResult::DuplicateIngredient);
	TestTrue(TEXT("duplicate failure changes nothing"), TryFuse(Slots, 0, 4, true, Valid) == EResult::DuplicateIngredient
		&& Slots[4].Base.Id == TEXT("pistol"));
	Slots[1] = FSlot{};
	Slots[4].Base.Tier = 9;
	TestTrue(TEXT("invalid ingredient rejected"), TryFuse(Slots, 0, 4, true, Valid) == EResult::InvalidIngredient);
	TestTrue(TEXT("invalid input leaves source intact"), Slots[4].Base.Id == TEXT("pistol") && Slots[4].Base.Tier == 9);

	WS2::FWeaponTier Base;
	Base.Damage = 100.f;
	Base.Cooldown = .5f;
	Base.Pellets = 2;
	WS2::FWeaponTier Donor;
	Donor.Element = TEXT("fire");
	Donor.Burn = 100.f;
	Donor.Stun = 10.f;
	TArray<WS2::FWeaponTier> Ingredients{Donor, Donor, Donor, Donor};
	const WS2::FWeaponTier Result = BuildTier(Base, Ingredients);
	TestTrue(TEXT("donor count and damage are bounded"), FMath::IsNearlyEqual(Result.Damage, 130.f));
	TestTrue(TEXT("source element is exposed"), Result.Element == TEXT("fire"));
	TestTrue(TEXT("burn and stun are bounded"), FMath::IsNearlyEqual(Result.Burn, 4.f) && FMath::IsNearlyEqual(Result.Stun, .2f));
	TestTrue(TEXT("cadence and pellet count remain unchanged"), Result.Cooldown == Base.Cooldown && Result.Pellets == Base.Pellets);
	const WS2::FWeaponTier Baseline = BuildTier(Base, {});
	TestTrue(TEXT("no donors preserves base values"), Baseline.Damage == Base.Damage && Baseline.Element == Base.Element
		&& Baseline.Cooldown == Base.Cooldown && Baseline.Pellets == Base.Pellets);
	WS2::FWeaponTier Shock;
	Shock.Element = TEXT("shock");
	TArray<WS2::FWeaponTier> ShockDonors{Shock};
	TestTrue(TEXT("inherited shock has a bounded explicit duration"), FMath::IsNearlyEqual(BuildTier(Base, ShockDonors).Stun, .2f));

	if (!TestTrue(TEXT("game weapon data is available"), WS2::FDatabase::Get().EnsureLoaded())) return false;
	TArray<FWS2FusionIngredient> RecipeParts;
	FWS2FusionIngredient& Flame = RecipeParts.AddDefaulted_GetRef();
	Flame.Id = TEXT("flamer");
	const FRecipe* Glow = MatchRecipe(TEXT("dart"), RecipeParts);
	TestTrue(TEXT("dart and flamer have a named fire recipe"), Glow && Glow->Id == TEXT("dart_glut")
		&& Glow->Element == TEXT("fire") && Glow->Burn > 0.f && Glow->Style == TEXT("ember"));
	FWS2FusionIngredient& Ice = RecipeParts.AddDefaulted_GetRef();
	Ice.Id = TEXT("frost");
	const FRecipe* Combined = MatchRecipe(TEXT("dart"), RecipeParts);
	TestTrue(TEXT("an existing fusion can gain the specific second-stage recipe"), Combined
		&& Combined->Id == TEXT("dart_thermoschock") && Combined->Burn > 0.f && Combined->SlowTime > 0.f);
	const WS2::FWeaponTier Special = BuildTier(Base, Ingredients, Combined);
	TestTrue(TEXT("second-stage recipe applies both bounded effects"), Special.Element == TEXT("fire_ice")
		&& Special.Burn >= 2.f && Special.SlowTime >= .9f && Special.Cooldown == Base.Cooldown);
	TestNull(TEXT("unknown recipes are visibly treated as experiments"), MatchRecipe(TEXT("pistol"), RecipeParts));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WeaponFusionPreviewTest, "WS2.Mutator.WeaponFusion.PreviewMatchesFusion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WeaponFusionPreviewTest::RunTest(const FString&)
{
	using namespace WS2WeaponFusion;
	if (!TestTrue(TEXT("game data loads"), WS2::FDatabase::Get().EnsureLoaded())) return false;
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const auto Allowed = [&Db](const FWS2FusionIngredient& Ingredient)
	{
		const WS2::FWeaponDef* Def = Db.FindWeapon(Ingredient.Id);
		return Def && Def->Tiers.IsValidIndex(Ingredient.Tier) && Def->RequiredHero.IsEmpty();
	};
	const auto Slot = [](const TCHAR* Id, int32 Tier)
	{
		FSlot S;
		S.Base.Id = Id;
		S.Base.Tier = Tier;
		return S;
	};

	// Real recipe: dart + flamer -> Glutpfeile. The preview uses the same merge and tier build.
	const TArray<FSlot> Slots = { Slot(TEXT("dart"), 0), Slot(TEXT("flamer"), 0), Slot(TEXT("tesla"), 1), FSlot{} };
	const FString Preview = PreviewFusionGains(Slots, 0, 1, true, Allowed);
	TestTrue(TEXT("recipe preview names damage and fire gain"),
		Preview.Contains(TEXT("+10 % Schaden")) && Preview.Contains(TEXT("+Feuer-Effekt")));
	TArray<FSlot> Applied = Slots;
	if (TestTrue(TEXT("real merge succeeds"), TryFuse(Applied, 0, 1, true, Allowed) == EResult::Success))
	{
		const WS2::FWeaponDef* BaseDef = Db.FindWeapon(Applied[0].Base.Id);
		TArray<WS2::FWeaponTier> DonorTiers;
		for (const FWS2FusionIngredient& Donor : Applied[0].Donors)
		{
			if (const WS2::FWeaponDef* Def = Db.FindWeapon(Donor.Id)) DonorTiers.Add(Def->GetTier(Donor.Tier));
		}
		const FRecipe* Recipe = MatchRecipe(Applied[0].Base.Id, Applied[0].Donors);
		const WS2::FWeaponTier BaseTier = BaseDef ? BaseDef->GetTier(Applied[0].Base.Tier) : WS2::FWeaponTier();
		const FString Actual = DescribeGains(BaseTier, BuildTier(BaseTier, DonorTiers, Recipe));
		TestEqual(TEXT("preview equals the gain string the real fusion applies"), Preview, Actual);
	}

	// Experiment without a named recipe still previews the exact additive gain.
	const TArray<FSlot> Experiment = { Slot(TEXT("dart"), 0), Slot(TEXT("tesla"), 2), FSlot{} };
	const FString ExperimentPreview = PreviewFusionGains(Experiment, 0, 1, true, Allowed);
	TestTrue(TEXT("experiment preview lists the donor gain"),
		ExperimentPreview.Contains(TEXT("+10 % Schaden")) && ExperimentPreview.Contains(TEXT("Schock")));
	TestTrue(TEXT("disabled preview is empty"), PreviewFusionGains(Experiment, 0, 1, false, Allowed).IsEmpty());
	TestTrue(TEXT("same slot preview is empty"), PreviewFusionGains(Experiment, 0, 0, true, Allowed).IsEmpty());
	TArray<FSlot> Full = { Slot(TEXT("dart"), 0), Slot(TEXT("flamer"), 0), Slot(TEXT("frost"), 0), Slot(TEXT("tesla"), 0), Slot(TEXT("pistol"), 0) };
	TArray<FSlot> FullCopy = Full;
	TryFuse(FullCopy, 0, 1, true, Allowed);
	TryFuse(FullCopy, 0, 2, true, Allowed);
	TryFuse(FullCopy, 0, 3, true, Allowed);
	TestTrue(TEXT("limit preview is empty when the merge would exceed four ingredients"),
		PreviewFusionGains(FullCopy, 0, 4, true, Allowed).IsEmpty());
	TestTrue(TEXT("preview never mutates the inventory"), FullCopy[0].Donors.Num() == 3 && FullCopy[4].Base.Id == TEXT("pistol"));

	// Recipe list carries gains for every real recipe before any fusion.
	const TArray<FWS2FusionRecipeView> Views = DescribeRecipes(Slots);
	TestEqual(TEXT("recipe list covers every real recipe"), Views.Num(), Recipes().Num());
	for (const FWS2FusionRecipeView& View : Views)
	{
		TestFalse(*FString::Printf(TEXT("%s recipe previews its gains"), *View.Id), View.PreviewGains.IsEmpty());
	}

	// Collection helpers: only real recipes count, once each.
	TArray<FString> Discovered;
	TestTrue(TEXT("first discovery changes the list"), RecordDiscoveredRecipe(Discovered, TEXT("dart_glut")));
	TestFalse(TEXT("second discovery is ignored"), RecordDiscoveredRecipe(Discovered, TEXT("dart_glut")));
	TestFalse(TEXT("unknown recipe ids are not stored"), RecordDiscoveredRecipe(Discovered, TEXT("kein_rezept")));
	Discovered.Add(TEXT("dart_glut"));
	Discovered.Add(TEXT("unbekannt"));
	TestEqual(TEXT("count ignores duplicates and unknown ids"), CountDiscoveredRecipes(Discovered), 1);
	Discovered.Add(TEXT("wasser_tesla"));
	TestEqual(TEXT("two distinct recipes count twice"), CountDiscoveredRecipes(Discovered), 2);
	TestTrue(TEXT("discovery check matches real ids only"), IsRecipeDiscovered(TEXT("dart_glut"), Discovered)
		&& !IsRecipeDiscovered(TEXT("dart_frost"), Discovered) && !IsRecipeDiscovered(TEXT("unbekannt"), Discovered));
	NormalizeDiscoveredRecipes(Discovered);
	TestTrue(TEXT("normalized collection is unique and real"), Discovered.Num() == 2
		&& Discovered.Contains(TEXT("dart_glut")) && Discovered.Contains(TEXT("wasser_tesla")));
	return true;
}
#endif
