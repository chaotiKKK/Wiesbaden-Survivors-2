#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "WS2Audio.h"
#include "WS2BrandmauerFactions.h"
#include "WS2BrandmauerScreen.h"
#include "WS2Data.h"
#include "WS2WeaponVisualProfile.h"

/**
 * Contract for the fictional mod: two stable, mod-exclusive hero ids with
 * distinct weapons, and a complete party-faction table for every enemy.
 * Roster filtering lives in the player controller; this test protects the
 * data that both the roster and the run read.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BrandmauerModTest, "WS2.Brandmauer.Mod.Contract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BrandmauerModTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("fiction marker"), FString(WS2Brandmauer::FictionLabel()), FString(TEXT("FIKTIVES SZENARIO")));

	const FString Explainer(WS2Brandmauer::CivicExplainer());
	TestTrue(TEXT("explainer names the Landtag"), Explainer.Contains(TEXT("Landtag")));
	TestTrue(TEXT("explainer names the vote"), Explainer.Contains(TEXT("Abgeordnete")));
	TestTrue(TEXT("explainer names the head of government"), Explainer.Contains(TEXT("Regierungschef")));
	TestTrue(TEXT("explainer marks the fiction"), Explainer.Contains(TEXT("fiktiv")));
	TestTrue(TEXT("explainer protects bystanders"), Explainer.Contains(TEXT("keine Ziele")));

	TestEqual(TEXT("modded arena exists in the shipping data"), WS2Brandmauer::ModArenaId(), FString(TEXT("innenstadt")));

	// --- two stable, exclusive hero ids -----------------------------------
	TestEqual(TEXT("the mod exposes exactly two figures"), WS2Brandmauer::ModHeroCount(), 2);
	TestEqual(TEXT("the default figure is the defender"), FString(WS2Brandmauer::DefaultModHeroId()),
		FString(TEXT("brandmauer_afd")));
	TestTrue(TEXT("the selected hero is always a mod hero"), WS2Brandmauer::IsModHero(WS2Brandmauer::ModHeroId()));
	TestTrue(TEXT("both hero ids differ"), FString(WS2Brandmauer::ModHeroIdAt(0)) != FString(WS2Brandmauer::ModHeroIdAt(1)));
	TestFalse(TEXT("a shipping hero is not a mod hero"), WS2Brandmauer::IsModHero(TEXT("leonidas")));

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	TestTrue(TEXT("hero data loads"), Db.EnsureLoaded());
	const WS2::FHeroDef* Shipping = Db.FindHero(TEXT("leonidas"));
	TestTrue(TEXT("leonidas still exists for old saves"), Shipping != nullptr);
	TestTrue(TEXT("a shipping hero carries no mod marker"), Shipping && Shipping->Mod.IsEmpty());

	for (int32 Index = 0; Index < WS2Brandmauer::ModHeroCount(); ++Index)
	{
		const FString HeroId(WS2Brandmauer::ModHeroIdAt(Index));
		const WS2::FHeroDef* Hero = Db.FindHero(HeroId);
		TestTrue(*FString::Printf(TEXT("mod hero '%s' exists"), *HeroId), Hero != nullptr);
		if (!Hero)
		{
			continue;
		}
		TestEqual(*FString::Printf(TEXT("'%s' belongs to the mod"), *HeroId), Hero->Mod, FString(TEXT("brandmauer")));
		TestTrue(*FString::Printf(TEXT("'%s' has a rig alias"), *HeroId), !Hero->Rig.IsEmpty());
		TestTrue(*FString::Printf(TEXT("'%s' has a start weapon"), *HeroId), !Hero->StartWeapon.IsEmpty());
		TestTrue(*FString::Printf(TEXT("'%s' has an implemented ability"), *HeroId),
			!Hero->Ability.Id.IsEmpty() && Hero->Ability.Cooldown > 0.f);
		const WS2::FWeaponDef* Weapon = Db.FindWeapon(Hero->StartWeapon);
		TestTrue(*FString::Printf(TEXT("'%s' start weapon exists"), *HeroId), Weapon != nullptr);
		if (Weapon)
		{
			TestEqual(*FString::Printf(TEXT("'%s' weapon is hero-bound"), *HeroId), Weapon->RequiredHero, HeroId);
			TestTrue(*FString::Printf(TEXT("'%s' weapon has five tiers"), *HeroId), Weapon->Tiers.Num() == 5);
		}
	}
	// The CDU start weapon owns an imported rifle mesh, its own style and
	// sound cue; it must not fall back to the pistol placeholder.
	const FString GewehrId(TEXT("brandmauer_ordnungsgewehr"));
	const WS2::FWeaponDef* Gewehr = Db.FindWeapon(GewehrId);
	if (TestNotNull(TEXT("Ordnungsgewehr weapon definition"), Gewehr))
	{
		const EWS2WeaponStyle GewehrStyle = WS2WeaponVisual::StyleFor(Gewehr->Id, Gewehr->Kind, FString());
		TestTrue(TEXT("Ordnungsgewehr uses the rifle style"), GewehrStyle == EWS2WeaponStyle::Slug);
		TestEqual(TEXT("Ordnungsgewehr resolves to its own model"),
			WS2WeaponVisual::ModelId(GewehrId, GewehrStyle), GewehrId);
		TestTrue(TEXT("Ordnungsgewehr keeps its own sound cue from the starter table"),
			WS2WeaponVisual::SoundFor(GewehrId, GewehrStyle) == WS2Audio::ESfx::WeaponBrandmauerOrdnungsgewehr
			&& WS2WeaponVisual::SoundFor(GewehrId, GewehrStyle) != WS2WeaponVisual::Profile(GewehrStyle).Cue);
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *WS2WeaponVisual::StarterMeshPath(GewehrId)))
		{
			const FBox Box = Mesh->GetBoundingBox();
			const FVector Size = Box.GetSize();
			TestTrue(TEXT("Ordnungsgewehr mesh is larger along its forward axis"),
				Box.IsValid && Size.X > Size.Y && Size.X > Size.Z);
			const FVector Muzzle = WS2WeaponVisual::MuzzleLocal(GewehrId, GewehrStyle);
			TestTrue(TEXT("Ordnungsgewehr muzzle sits on the front mesh tip"),
				FMath::IsNearlyEqual(Muzzle.X, Box.Max.X, 0.01)
				&& Muzzle.Y >= Box.Min.Y && Muzzle.Y <= Box.Max.Y
				&& Muzzle.Z >= Box.Min.Z && Muzzle.Z <= Box.Max.Z);
		}
		else
		{
			AddError(TEXT("Ordnungsgewehr mesh asset is missing"));
		}
	}
	TestTrue(TEXT("the two start weapons differ"),
		FString(WS2Brandmauer::ModHeroIdAt(0)) != FString(WS2Brandmauer::ModHeroIdAt(1))
		&& Db.FindHero(WS2Brandmauer::ModHeroIdAt(0)) && Db.FindHero(WS2Brandmauer::ModHeroIdAt(1))
		&& Db.FindHero(WS2Brandmauer::ModHeroIdAt(0))->StartWeapon != Db.FindHero(WS2Brandmauer::ModHeroIdAt(1))->StartWeapon);

	// --- party factions: two heroes, four enemies, complete mapping --------
	TArray<FString> Errors;
	const bool bFactionsValid = WS2BrandmauerFactions::Validate(Errors);
	for (const FString& Error : Errors)
	{
		AddError(FString::Printf(TEXT("faction data: %s"), *Error));
	}
	TestTrue(TEXT("faction table is complete"), bFactionsValid);
	TestEqual(TEXT("six party entries"), WS2BrandmauerFactions::All().Num(), 6);
	TestTrue(TEXT("AfD-Defender maps to the AfD entry"),
		WS2BrandmauerFactions::ForHero(TEXT("brandmauer_afd")) != nullptr);
	TestTrue(TEXT("CDU-Überläufer maps to the CDU entry"),
		WS2BrandmauerFactions::ForHero(TEXT("brandmauer_cdu")) != nullptr);
	for (const FString& FactionId : WS2BrandmauerFactions::EnemyFactionIds())
	{
		const WS2BrandmauerFactions::FDef* Faction = WS2BrandmauerFactions::Find(FactionId);
		TestTrue(*FString::Printf(TEXT("enemy faction '%s' exists"), *FactionId), Faction != nullptr);
		if (Faction)
		{
			TestTrue(*FString::Printf(TEXT("'%s' has a logo"), *FactionId), !Faction->Logo.IsEmpty());
			TestTrue(*FString::Printf(TEXT("'%s' has enemies"), *FactionId), Faction->Enemies.Num() > 0);
		}
	}
	TestEqual(TEXT("wave one is SPD"), FString(WS2BrandmauerFactions::DominantFactionForWave(1)), FString(TEXT("spd")));
	TestEqual(TEXT("wave five wraps back to SPD"), FString(WS2BrandmauerFactions::DominantFactionForWave(5)), FString(TEXT("spd")));

	TestEqual(TEXT("first ballot misses the threshold by one"), WS2Brandmauer::FirstBallotVotes,
		WS2Brandmauer::MajorityVotes - 1);
	TestEqual(TEXT("second ballot reaches the majority"), WS2Brandmauer::SecondBallotVotes,
		WS2Brandmauer::MajorityVotes + 2);
	TestEqual(TEXT("no chapter in the waiting lobby"), FString(WS2Brandmauer::ChapterForWave(0)), FString());
	TestEqual(TEXT("first wave opens the first chapter"), FString(WS2Brandmauer::ChapterForWave(1)),
		FString(TEXT("01  AUSZÄHLUNG")));
	TestEqual(TEXT("second wave opens the breach"), FString(WS2Brandmauer::ChapterForWave(2)),
		FString(TEXT("02  LICHTBRUCH")));
	TestEqual(TEXT("the rest of the run is the fictional aftermath"), FString(WS2Brandmauer::ChapterForWave(12)),
		FString(TEXT("03  NACHSPIEL")));

	// --- every enemy resolves to a faction, so every body can carry a mark --
	for (const WS2::FEnemyDef& Enemy : Db.Enemies)
	{
		TestTrue(*FString::Printf(TEXT("enemy '%s' has a party"), *Enemy.Id),
			WS2BrandmauerFactions::ForEnemy(Enemy.Id) != nullptr);
	}
	return true;
}

/**
 * The server-side figure gate. The menu, the command line, the solo checkpoint
 * and a LAN join each name a figure; WS2::HeroMode is the one rule that decides
 * whether the running mode may hand it out. A wrong answer here lets a themed
 * host spawn a shipping figure, which is the defect this test protects.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BrandmauerHeroGateTest, "WS2.Brandmauer.HeroGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BrandmauerHeroGateTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	TestTrue(TEXT("hero data loads"), Db.EnsureLoaded());

	const FString Afd(TEXT("brandmauer_afd"));
	const FString Cdu(TEXT("brandmauer_cdu"));
	const FString Shipping(TEXT("leonidas"));

	// --- the rule itself ---------------------------------------------------
	TestTrue(TEXT("shipping figure is allowed in the normal mode"), WS2::HeroMode::Allows(Db, Shipping, false));
	TestFalse(TEXT("shipping figure is rejected in the themed mode"), WS2::HeroMode::Allows(Db, Shipping, true));
	TestTrue(TEXT("mod figure is allowed in the themed mode"), WS2::HeroMode::Allows(Db, Afd, true));
	TestFalse(TEXT("mod figure is rejected in the normal mode"), WS2::HeroMode::Allows(Db, Afd, false));
	TestTrue(TEXT("second mod figure is allowed in the themed mode"), WS2::HeroMode::Allows(Db, Cdu, true));
	TestFalse(TEXT("an unknown id is rejected in both modes"),
		WS2::HeroMode::Allows(Db, TEXT("does_not_exist"), false)
		|| WS2::HeroMode::Allows(Db, TEXT("does_not_exist"), true));
	TestEqual(TEXT("the themed mode owns exactly two figures"), WS2::HeroMode::CountAllowed(Db, true), 2);
	TestEqual(TEXT("the normal mode keeps the shipping roster"),
		WS2::HeroMode::CountAllowed(Db, false), Db.Heroes.Num() - 2);

	// --- an allowed figure is kept ---------------------------------------
	TestEqual(TEXT("an allowed mod request is kept"), WS2::HeroMode::Resolve(Db, Afd, true, 0), Afd);
	TestEqual(TEXT("an allowed shipping request is kept"), WS2::HeroMode::Resolve(Db, Shipping, false, 3), Shipping);

	// --- a wrong-mode figure is replaced from the mode's own roster -------
	const FString FromShipping = WS2::HeroMode::Resolve(Db, Shipping, true, 0);
	TestTrue(*FString::Printf(TEXT("a shipping request becomes a mod figure (%s)"), *FromShipping),
		WS2Brandmauer::IsModHero(FromShipping));
	TestTrue(TEXT("the replacement exists in the data"), Db.FindHero(FromShipping) != nullptr);
	TestFalse(TEXT("the replacement is not the rejected id"), FromShipping == Shipping);

	const FString FromMod = WS2::HeroMode::Resolve(Db, Cdu, false, 1);
	const WS2::FHeroDef* FromModHero = Db.FindHero(FromMod);
	TestTrue(*FString::Printf(TEXT("a mod request becomes a shipping figure (%s)"), *FromMod),
		FromModHero != nullptr && FromModHero->Mod.IsEmpty());
	TestFalse(TEXT("the shipping replacement is not a mod figure"), FromMod == Cdu);

	// --- deterministic per slot, so host and guest agree -------------------
	TestEqual(TEXT("the slot rotation ignores a rejected id"),
		WS2::HeroMode::Resolve(Db, FString(), true, 1), WS2::HeroMode::Resolve(Db, TEXT("unknown"), true, 1));
	TestEqual(TEXT("the themed roster wraps after two figures"),
		WS2::HeroMode::Resolve(Db, FString(), true, 0), WS2::HeroMode::Resolve(Db, FString(), true, 2));
	TestFalse(TEXT("two themed slots receive different figures"),
		WS2::HeroMode::Resolve(Db, FString(), true, 0) == WS2::HeroMode::Resolve(Db, FString(), true, 1));

	// --- save and LAN compatibility ---------------------------------------
	for (const WS2::FHeroDef& Hero : Db.Heroes)
	{
		const bool bNormal = WS2::HeroMode::Allows(Db, Hero.Id, false);
		const bool bThemed = WS2::HeroMode::Allows(Db, Hero.Id, true);
		TestTrue(*FString::Printf(TEXT("'%s' belongs to exactly one roster"), *Hero.Id), bNormal != bThemed);
	}
	TestEqual(TEXT("a stored shipping id still resolves"), WS2::HeroMode::Resolve(Db, Shipping, false, 0), Shipping);
	TestEqual(TEXT("a stored mod id still resolves"), WS2::HeroMode::Resolve(Db, Afd, true, 0), Afd);

	// --- the field logo behind every enemy faction -----------------------
	for (const FString& FactionId : WS2BrandmauerFactions::EnemyFactionIds())
	{
		const WS2BrandmauerFactions::FDef* Faction = WS2BrandmauerFactions::Find(FactionId);
		TestTrue(*FString::Printf(TEXT("faction '%s' exists"), *FactionId), Faction != nullptr);
		if (!Faction)
		{
			continue;
		}
		TestFalse(*FString::Printf(TEXT("'%s' has a plate colour"), *FactionId), Faction->Plate.IsEmpty());
		UTexture2D* Logo = LoadObject<UTexture2D>(nullptr,
			*FString::Printf(TEXT("/Game/Art/Brandmauer/Logos/T_%s.T_%s"), *Faction->Logo, *Faction->Logo));
		TestTrue(*FString::Printf(TEXT("the field logo of '%s' loads"), *FactionId), Logo != nullptr);
		if (Logo)
		{
#if WITH_EDITORONLY_DATA
			// HasAlphaChannel() describes the GPU format, which is not built under
			// NullRHI. Inspect the imported source pixels instead; cooked GPU alpha
			// still needs a rendering check on each target platform.
			TArray64<uint8> Pixels;
			const bool bHasBgraSource = Logo->Source.IsValid() && Logo->Source.GetFormat() == TSF_BGRA8;
			const bool bRead = bHasBgraSource && Logo->Source.GetMipData(Pixels, 0);
			const int64 ExpectedBytes = static_cast<int64>(Logo->Source.GetSizeX()) * Logo->Source.GetSizeY() * 4;
			bool bTransparent = false;
			bool bVisible = false;
			if (bRead && Pixels.Num() == ExpectedBytes)
			{
				for (int64 Index = 3; Index < Pixels.Num(); Index += 4)
				{
					bTransparent |= Pixels[Index] < 255;
					bVisible |= Pixels[Index] > 0;
				}
			}
			TestTrue(*FString::Printf(TEXT("the imported field logo of '%s' has visible and transparent pixels"), *FactionId),
				bRead && Pixels.Num() == ExpectedBytes && bTransparent && bVisible);
#endif
		}
	}
	return true;
}

#endif
