#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2AudioPalette.h"
#include "WS2BrandmauerFactions.h"
#include "WS2BrandmauerScreen.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2Hud.h"
#include "WS2MerchantDraw.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"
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

namespace
{
	struct FBrandmauerTestWorld
	{
		UWorld* World = nullptr;
		AWS2GameMode* Mode = nullptr;
		AWS2GameState* Net = nullptr;
		AWS2PlayerController* PC = nullptr;
		AWS2PlayerPawn* Pawn = nullptr;
		AWS2Arena* Arena = nullptr;
		AWS2Crowd* Crowd = nullptr;

		~FBrandmauerTestWorld()
		{
			if (World)
			{
				World->DestroyWorld(false);
			}
		}
	};

}

/**
 * Point 9: the two Brandmauer start weapons carry five tiers, their own audio
 * cues, existing mesh/icon fallbacks with the catalog color, hero-bound shop
 * progression through T4 and real melee/projectile effects.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BrandmauerWeaponsTest, "WS2.Brandmauer.Weapons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BrandmauerWeaponsTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	const FLinearColor White(1.f, 1.f, 1.f, 1.f);

	struct FCase
	{
		const TCHAR* HeroId;
		const TCHAR* WeaponId;
		const TCHAR* OtherWeaponId;
		const TCHAR* FallbackIcon;
		bool bMelee;
	};
	const FCase Cases[] = {
		{ TEXT("brandmauer_afd"), TEXT("brandmauer_schildstoss"), TEXT("brandmauer_ordnungsgewehr"), TEXT("wrench"), true },
		{ TEXT("brandmauer_cdu"), TEXT("brandmauer_ordnungsgewehr"), TEXT("brandmauer_schildstoss"), TEXT("sniper"), false }
	};

	TArray<int16> Clips[2];
	for (int32 CaseIndex = 0; CaseIndex < UE_ARRAY_COUNT(Cases); ++CaseIndex)
	{
		const FCase& Case = Cases[CaseIndex];
		const WS2::FWeaponDef* Def = Db.FindWeapon(Case.WeaponId);
		if (!TestNotNull(*FString::Printf(TEXT("weapon '%s' exists"), Case.WeaponId), Def)) return false;
		TestEqual(TEXT("weapon belongs to its mod hero"), Def->RequiredHero, FString(Case.HeroId));
		TestTrue(TEXT("weapon is available from the start"), Def->bUnlockDefault);
		TestTrue(TEXT("weapon carries its catalog color"), !Def->Color.IsEmpty());
		TestEqual(TEXT("weapon has five tiers"), Def->Tiers.Num(), 5);
		for (int32 TierIndex = 0; TierIndex < Def->Tiers.Num(); ++TierIndex)
		{
			const WS2::FWeaponTier& Tier = Def->Tiers[TierIndex];
			TestEqual(TEXT("tier index follows the row"), Tier.Tier, TierIndex);
			TestTrue(TEXT("damage and cooldown are positive"), Tier.Damage > 0.f && Tier.Cooldown > 0.f);
			TestTrue(TEXT("price is positive"), Tier.Price > 0);
			if (TierIndex > 0)
			{
				const WS2::FWeaponTier& Prev = Def->Tiers[TierIndex - 1];
				TestTrue(TEXT("damage grows across tiers"), Tier.Damage > Prev.Damage);
				TestTrue(TEXT("catalog price grows across tiers"), Tier.Price > Prev.Price);
			}
		}
		if (Case.bMelee)
		{
			TestTrue(TEXT("Schildstoss keeps its arc"), Def->Tiers[0].Arc > 80.f && Def->Tiers[4].Arc > Def->Tiers[0].Arc);
			TestTrue(TEXT("Schildstoss keeps its stun"), Def->Tiers[0].Stun >= 0.5f && Def->Tiers[4].Stun >= 0.8f);
			TestTrue(TEXT("Schildstoss keeps its knockback"), Def->Tiers[0].Knockback >= 240.f && Def->Tiers[4].Knockback >= 370.f);
		}
		else
		{
			TestTrue(TEXT("Ordnungsgewehr keeps its pierce"), Def->Tiers[0].Pierce >= 2.f && Def->Tiers[4].Pierce >= 5.f);
			TestTrue(TEXT("Ordnungsgewehr reaches its speed"), Def->Tiers[4].Speed >= 900.f);
		}

		const EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(Case.WeaponId, Def->Kind, FString());
		const WS2Audio::ESfx ExpectedCue = Case.bMelee ? WS2Audio::ESfx::WeaponBrandmauerSchildstoss
			: WS2Audio::ESfx::WeaponBrandmauerOrdnungsgewehr;
		TestTrue(TEXT("weapon resolves its own sound cue"), WS2WeaponVisual::SoundFor(Case.WeaponId, Style) == ExpectedCue);
		TestTrue(TEXT("weapon cue differs from the style placeholder"), ExpectedCue != WS2WeaponVisual::Profile(Style).Cue);
		for (int32 Variation = 0; Variation < WS2Audio::Palette::VariationCount; ++Variation)
		{
			WS2Audio::Palette::Generate(ExpectedCue, Variation, Clips[CaseIndex]);
			TestTrue(TEXT("synthetic weapon clip is not empty"), Clips[CaseIndex].Num() > 0);
			TestTrue(TEXT("synthetic weapon clip stays short"),
				static_cast<float>(Clips[CaseIndex].Num()) / WS2Audio::Palette::SampleRate <= 0.6f);
			if (Variation > 0)
			{
				TArray<int16> First;
				WS2Audio::Palette::Generate(ExpectedCue, 0, First);
				TestTrue(TEXT("synthetic weapon variations differ"), !(First == Clips[CaseIndex]));
			}
		}

		const FString Model = WS2WeaponVisual::ModelId(Case.WeaponId, Style);
		TestEqual(TEXT("weapon mesh uses its own model or starter fallback"), Model,
			Case.bMelee ? FString(TEXT("wrench")) : FString(Case.WeaponId));
		TestNotNull(TEXT("weapon mesh asset loads"),
			LoadObject<UStaticMesh>(nullptr, *WS2WeaponVisual::StarterMeshPath(Model)));

		TestEqual(TEXT("HUD uses the existing fallback icon"),
			WS2HudStyle::WeaponFallbackIconId(Case.WeaponId), FString(Case.FallbackIcon));
		TestTrue(TEXT("normal weapons need no fallback icon"), WS2HudStyle::WeaponFallbackIconId(TEXT("pistol")).IsEmpty());
		const FLinearColor Tint = WS2HudStyle::WeaponFallbackIconTint(Case.WeaponId);
		TestFalse(TEXT("fallback icon is tinted"), Tint.Equals(White, 0.001f));
		TestTrue(TEXT("fallback tint carries the catalog hue"),
			Case.bMelee ? Tint.B > Tint.R : Tint.R > Tint.B);
		const FString IconPath = FString::Printf(TEXT("/Game/Art/Weapons/Starter/T_WS2Starter_%s.T_WS2Starter_%s"),
			Case.FallbackIcon, Case.FallbackIcon);
		TestNotNull(TEXT("fallback icon texture loads"), LoadObject<UTexture2D>(nullptr, *IconPath));
	}
	if (Clips[0].Num() > 0 && Clips[1].Num() > 0)
	{
		TestTrue(TEXT("the two Brandmauer weapon cues are distinct"), !(Clips[0] == Clips[1]));
	}
	const FLinearColor SchildTint = WS2HudStyle::WeaponFallbackIconTint(TEXT("brandmauer_schildstoss"));
	const FLinearColor GewehrTint = WS2HudStyle::WeaponFallbackIconTint(TEXT("brandmauer_ordnungsgewehr"));
	TestFalse(TEXT("the two fallback icons differ in tint"), SchildTint.Equals(GewehrTint, 0.01f));
	TestTrue(TEXT("a normal weapon keeps a white tint"),
		WS2HudStyle::WeaponFallbackIconTint(TEXT("pistol")).Equals(White, 0.001f));

	for (const FCase& Case : Cases)
	{
		FBrandmauerTestWorld Env;
		Env.World = UWorld::CreateWorld(EWorldType::Game, false);
		if (!TestNotNull(TEXT("Brandmauer test world"), Env.World)) return false;
		UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
		Env.World->SetGameInstance(GameInstance);
		Env.World->GetWorldSettings()->DefaultGameMode = AWS2GameMode::StaticClass();
		Env.World->SetGameMode(FURL());
		Env.Mode = Env.World->GetAuthGameMode<AWS2GameMode>();
		Env.Net = Env.World->SpawnActor<AWS2GameState>();
		Env.PC = Env.World->SpawnActor<AWS2PlayerController>();
		Env.Pawn = Env.World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator);
		Env.Arena = Env.World->SpawnActor<AWS2Arena>();
		Env.Crowd = Env.World->SpawnActor<AWS2Crowd>();
		const WS2::FArenaDef* ArenaDef = Db.FindArena(TEXT("innenstadt"));
		if (!TestTrue(TEXT("Brandmauer world components exist"),
			Env.Mode && Env.Net && Env.PC && Env.Pawn && Env.Arena && Env.Crowd && ArenaDef))
		{
			return false;
		}
		Env.Arena->Configure(*ArenaDef);
		Env.Crowd->Init(Env.Arena, Env.Pawn, Env.Mode);
		for (UWS2WeaponComponent* Slot : Env.Pawn->Weapons)
		{
			if (Slot)
			{
				Slot->OwnerPawn = Env.Pawn;
				Slot->GameMode = Env.Mode;
				Slot->SetAutoFireEnabled(false);
			}
		}
		Env.PC->Possess(Env.Pawn);
		Env.Pawn->HeroId = Case.HeroId;
		Env.Pawn->ApplyHeroStats(Case.HeroId);
		Env.Mode->NetState = Env.Net;
		Env.Mode->Crowd = Env.Crowd;
		Env.Mode->Arena = Env.Arena;
		Env.Mode->PlayerPawn = Env.Pawn;
		Env.Mode->PlayerPawns = { Env.Pawn };
		Env.Mode->ControllerPawns.Add(Env.PC, Env.Pawn);
		Env.Mode->bWorldReady = true;
		Env.Mode->State.Wave = 1;
		Env.Mode->Director = NewObject<UWS2WaveDirector>(Env.Mode);
		Env.Mode->AddInstanceComponent(Env.Mode->Director);

		// Hero gating, then the real five-tier upgrade path on the pawn.
		TestFalse(TEXT("the other mod hero's weapon is blocked"), Env.Pawn->CanBuyWeapon(Case.OtherWeaponId, 0));
		TestEqual(TEXT("the wrong hero sees an invalid offer"),
			Env.Pawn->GetWeaponPurchaseBlock(Case.OtherWeaponId, 0), EWS2WeaponPurchaseBlock::InvalidOffer);
		TestEqual(TEXT("the start weapon fills slot zero"), Env.Pawn->GetWeapon()->GetWeaponId(), FString(Case.WeaponId));
		for (int32 Tier = 1; Tier <= 4; ++Tier)
		{
			TestTrue(*FString::Printf(TEXT("tier %d upgrade is purchasable"), Tier + 1),
				Env.Pawn->CanBuyWeapon(Case.WeaponId, Tier));
			UWS2WeaponComponent* Upgraded = Env.Pawn->AddOrUpgradeWeapon(Case.WeaponId, Tier);
			if (!TestNotNull(*FString::Printf(TEXT("tier %d upgrade returns the slot"), Tier + 1), Upgraded)) return false;
			TestEqual(TEXT("upgrade lands on the requested tier"), Upgraded->GetTier(), Tier);
			const FWS2ShopWeaponSlot Described = Env.Pawn->DescribeShopWeaponSlot(0);
			TestEqual(TEXT("shop slot keeps the weapon name"), Described.Label, FString(Case.WeaponId) == TEXT("brandmauer_schildstoss")
				? FString(TEXT("Schildstoß")) : FString(TEXT("Ordnungsgewehr")));
			TestEqual(TEXT("shop slot shows the new tier"), Described.Tier, Tier);
			TestEqual(TEXT("shop slot carries the weapon id"), Described.WeaponId, FString(Case.WeaponId));
		}
		TestFalse(TEXT("tier five cannot be bought twice"), Env.Pawn->CanBuyWeapon(Case.WeaponId, 4));
		TestEqual(TEXT("owned tier five reports already equipped"),
			Env.Pawn->GetWeaponPurchaseBlock(Case.WeaponId, 4), EWS2WeaponPurchaseBlock::AlreadyEquipped);

		WS2MerchantDraw::FOfferBias Bias;
		Bias.HeroId = Case.HeroId;
		const WS2::FWeaponDef* Def = Db.FindWeapon(Case.WeaponId);
		if (!TestNotNull(TEXT("merchant weapon exists"), Def)) return false;
		const auto CanBuyTierFive = [&Case](const WS2::FWeaponDef& Weapon, int32 Tier)
		{
			return Weapon.Id == Case.WeaponId && Tier == 4;
		};
		const auto OwnedTierFour = [&Case](const WS2::FWeaponDef& Weapon)
		{
			return Weapon.Id == Case.WeaponId ? 3 : INDEX_NONE;
		};
		const TArray<FWS2ShopOffer> WaveFifteen = WS2MerchantDraw::Draw(Db, FGuid(7, 11, 13, 17), 15, 0, 0,
			Def, CanBuyTierFive, OwnedTierFour, Bias);
		TestFalse(TEXT("tier five is never offered before wave sixteen"),
			WaveFifteen.ContainsByPredicate([&Case](const FWS2ShopOffer& Offer)
			{
				return Offer.Id == Case.WeaponId && Offer.Tier == 4;
			}));
		const TArray<FWS2ShopOffer> WaveSixteen = WS2MerchantDraw::Draw(Db, FGuid(7, 11, 13, 17), 16, 0, 0,
			Def, CanBuyTierFive, OwnedTierFour, Bias);
		if (TestTrue(TEXT("wave sixteen board is populated"), !WaveSixteen.IsEmpty()))
		{
			const FWS2ShopOffer& Milestone = WaveSixteen[0];
			TestEqual(TEXT("wave sixteen milestone offers the mod weapon"), Milestone.Kind, FString(TEXT("weapon")));
			TestEqual(TEXT("wave sixteen milestone upgrades the mod weapon"), Milestone.Id, FString(Case.WeaponId));
			TestEqual(TEXT("wave sixteen milestone opens tier five"), Milestone.Tier, 4);
			TestEqual(TEXT("milestone compares against tier four"), Milestone.CurrentWeaponTier, 3);
			TestEqual(TEXT("tier five price follows the merchant formula"), Milestone.Cost,
				WS2MerchantDraw::WeaponShopPrice(Def->Tiers[4].Price, 4, 16));
		}

		// Real fire path: T4 melee applies arc/stun/knockback, T4 rifle fires a
		// projectile that damages a target after the normal projectile update.
		const WS2::FEnemyDef* Tank = Db.FindEnemy(TEXT("tank"));
		if (!TestNotNull(TEXT("test target definition"), Tank)) return false;
		const FVector2D TargetPos = Env.Pawn->GetArenaPos() + FVector2D(Case.bMelee ? 80.f : 220.f, 0.f);
		const int32 EnemySlot = Env.Crowd->SpawnEnemy(*Tank, TargetPos, false, true);
		if (!TestTrue(TEXT("test target spawned"), Env.Crowd->GetEnemies().IsValidIndex(EnemySlot))) return false;
		const float HpBefore = Env.Crowd->GetEnemies()[EnemySlot].Hp;
		const FVector2D PosBefore = Env.Crowd->GetEnemies()[EnemySlot].Pos;
		UWS2WeaponComponent* Weapon = Env.Pawn->GetWeapon();
		if (!TestNotNull(TEXT("pawn weapon component"), Weapon)) return false;
		TestTrue(TEXT("tier five fires through the real weapon path"), Weapon->FireProofOnce());
		const FString Behavior = Weapon->GetLastBehavior();
		if (Case.bMelee)
		{
			TestTrue(*FString::Printf(TEXT("melee swing reports arc and hit (%s)"), *Behavior),
				Behavior.Contains(TEXT("melee arc=")) && Behavior.Contains(TEXT("hits=1")));
			if (Env.Crowd->GetEnemies().IsValidIndex(EnemySlot))
			{
				const AWS2Crowd::FEnemy& Hit = Env.Crowd->GetEnemies()[EnemySlot];
				TestTrue(TEXT("melee hit removes target HP"), Hit.Hp < HpBefore);
				TestTrue(TEXT("melee hit applies stun"), Hit.ShockTime > 0.7f);
				TestTrue(TEXT("melee hit applies knockback along the swing"), Hit.Pos.X > PosBefore.X + 1.f);
			}
		}
		else
		{
			TestTrue(*FString::Printf(TEXT("rifle shot spawns a projectile (%s)"), *Behavior),
				Behavior.Contains(TEXT("projectile")) && Behavior.Contains(TEXT("spawned=1")));
			TestTrue(TEXT("rifle projectile exists after firing"), Env.Crowd->GetProjectileCount() > 0);
			for (int32 Step = 0; Step < 80 && Env.Crowd->GetProjectileCount() > 0; ++Step)
			{
				Env.Crowd->UpdateProjectiles(0.05f);
			}
			if (TestTrue(TEXT("target slot survives the hit"), Env.Crowd->GetEnemies().IsValidIndex(EnemySlot)))
			{
				TestTrue(TEXT("rifle projectile damages the target"),
					Env.Crowd->GetEnemies()[EnemySlot].Hp < HpBefore);
			}
		}
	}
	return true;
}

/**
 * Point 9: replicated slot ids/caches and late fusion recipes on the local
 * presentation path used by LAN clients. A Brandmauer hero can hold a mod
 * weapon next to fused general weapons; neither slot cache may lose its
 * model or recipe when the replicated arrays arrive separately.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BrandmauerClientPresentationTest, "WS2.Brandmauer.ClientPresentation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BrandmauerClientPresentationTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World)) return false;
	struct FCleanup
	{
		UWorld* World = nullptr;
		~FCleanup() { if (World) World->DestroyWorld(false); }
	} Cleanup{ World };
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("hero pawn"), Pawn)) return false;

	const FString SchildId(TEXT("brandmauer_schildstoss"));
	const FString GewehrId(TEXT("brandmauer_ordnungsgewehr"));
	for (TArray<FName>* Array : { &Pawn->CarriedWeaponIds, &Pawn->CarriedFusionRecipeIds,
		&Pawn->LoadedCarriedWeaponIds, &Pawn->LoadedCarriedFusionRecipeIds })
	{
		Array->SetNum(6);
		for (FName& Entry : *Array) Entry = NAME_None;
	}
	Pawn->CarriedWeaponIds[0] = FName(*SchildId);
	Pawn->CarriedWeaponIds[1] = FName(*GewehrId);
	Pawn->CarriedWeaponIds[2] = FName(TEXT("dart"));
	Pawn->UpdateCarriedWeaponPresentation(0);
	TestEqual(TEXT("client slot cache stores the Schildstoss"), Pawn->LoadedCarriedWeaponIds[0], FName(*SchildId));
	TestEqual(TEXT("client slot cache stores the Ordnungsgewehr"), Pawn->LoadedCarriedWeaponIds[1], FName(*GewehrId));
	TestTrue(TEXT("mod weapons carry no fusion recipe"),
		Pawn->LoadedCarriedFusionRecipeIds[0].IsNone() && Pawn->LoadedCarriedFusionRecipeIds[1].IsNone());
	const UStaticMesh* SchildMesh = Pawn->CarriedWeapons[0]->GetStaticMesh();
	const UStaticMesh* GewehrMesh = Pawn->CarriedWeapons[1]->GetStaticMesh();
	if (TestNotNull(TEXT("Schildstoss slot mesh loads"), SchildMesh))
	{
		TestEqual(TEXT("Schildstoss slot uses the wrench fallback mesh"), SchildMesh->GetName(), FString(TEXT("SM_WS2Starter_wrench")));
	}
	if (TestNotNull(TEXT("Ordnungsgewehr slot mesh loads"), GewehrMesh))
	{
		TestEqual(TEXT("Ordnungsgewehr slot uses its own mesh"), GewehrMesh->GetName(),
			FString(TEXT("SM_WS2Starter_brandmauer_ordnungsgewehr")));
	}

	// Held/presented path, including the rendered muzzle at the rifle tip.
	Pawn->PresentWeaponId(GewehrId, 1);
	Pawn->UpdateWeaponPresentation();
	TestEqual(TEXT("held cache stores the rifle id"), Pawn->LoadedWeaponLook, FName(*GewehrId));
	UStaticMesh* HeldRifle = Pawn->HeldWeapon->GetStaticMesh();
	if (TestNotNull(TEXT("held rifle mesh"), HeldRifle))
	{
		TestEqual(TEXT("held rifle uses the imported mesh"), HeldRifle->GetName(),
			FString(TEXT("SM_WS2Starter_brandmauer_ordnungsgewehr")));
	}
	TestTrue(TEXT("rendered rifle component is the held weapon"),
		Pawn->GetRenderedWeaponComponent(GewehrId, 1) == Pawn->HeldWeapon);
	const EWS2WeaponStyle RifleStyle = WS2WeaponVisual::StyleFor(GewehrId, Db.FindWeapon(GewehrId)->Kind, FString());
	const TOptional<FVector> RifleEmitter = Pawn->GetRenderedWeaponEmitter(GewehrId, RifleStyle);
	if (TestTrue(TEXT("rendered rifle emitter exists"), RifleEmitter.IsSet()))
	{
		const FVector Expected = Pawn->HeldWeapon->GetComponentTransform().TransformPosition(
			WS2WeaponVisual::MuzzleLocal(GewehrId, RifleStyle));
		TestTrue(TEXT("rendered rifle emitter sits at the mesh muzzle"), FVector::Dist(RifleEmitter.GetValue(), Expected) < 0.1);
	}
	Pawn->PresentWeaponId(SchildId, 0);
	Pawn->UpdateWeaponPresentation();
	TestEqual(TEXT("held cache stores the Schildstoss id"), Pawn->LoadedWeaponLook, FName(*SchildId));
	UStaticMesh* HeldSchild = Pawn->HeldWeapon->GetStaticMesh();
	if (TestNotNull(TEXT("held Schildstoss mesh"), HeldSchild))
	{
		TestEqual(TEXT("held Schildstoss uses the wrench mesh"), HeldSchild->GetName(),
			FString(TEXT("SM_WS2Starter_wrench")));
	}

	// Late fusion recipe replication on a general slot keeps mod slots intact.
	const UStaticMesh* DartBefore = Pawn->CarriedWeapons[2]->GetStaticMesh();
	if (TestNotNull(TEXT("general dart slot loads"), DartBefore))
	{
		Pawn->CarriedFusionRecipeIds[2] = FName(TEXT("dart_glut"));
		Pawn->UpdateCarriedWeaponPresentation(0);
		TestEqual(TEXT("late recipe is stored in the slot cache"),
			Pawn->LoadedCarriedFusionRecipeIds[2], FName(TEXT("dart_glut")));
		const UStaticMesh* DartAfter = Pawn->CarriedWeapons[2]->GetStaticMesh();
		if (TestNotNull(TEXT("fused dart slot mesh loads"), DartAfter))
		{
			TestTrue(TEXT("fusion recipe changes the slot model"), DartAfter != DartBefore);
		}
	}
	TestEqual(TEXT("Schildstoss slot cache survives the recipe update"), Pawn->LoadedCarriedWeaponIds[0], FName(*SchildId));
	TestEqual(TEXT("Ordnungsgewehr slot cache survives the recipe update"), Pawn->LoadedCarriedWeaponIds[1], FName(*GewehrId));
	TestTrue(TEXT("mod slots keep an empty recipe cache"),
		Pawn->LoadedCarriedFusionRecipeIds[0].IsNone() && Pawn->LoadedCarriedFusionRecipeIds[1].IsNone());
	TestTrue(TEXT("mod weapon ids resolve to their replicated slots"),
		Pawn->ResolveWeaponSlot(SchildId, 0) == 0 && Pawn->ResolveWeaponSlot(GewehrId, 1) == 1);
	return true;
}

#endif
