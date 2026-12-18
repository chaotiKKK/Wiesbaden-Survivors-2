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
#include "WS2AudioMix.h"
#include "WS2AudioPalette.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2Hud.h"
#include "WS2MerchantDraw.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2RunState.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"
#include "WS2WeaponVisualProfile.h"

/**
 * Three hero-bound secondaries for the standard roster: Leonidas slows a group
 * with a cone, David pierces armor with a heavy shot, Petra breaks armor in
 * melee. Each owns five tiers, its own synthetic cue, an existing starter mesh
 * and fallback HUD icon; purchase, upgrade, HUD and the real fire path are
 * checked for its hero, while other heroes stay blocked.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2HeroWeaponsTest, "WS2.Gameplay.HeroWeapons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2HeroWeaponsTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	const FLinearColor White(1.f, 1.f, 1.f, 1.f);
	using EStyle = EWS2WeaponStyle;
	using ECue = WS2Audio::ESfx;

	struct FCase
	{
		const TCHAR* HeroId;
		const TCHAR* StartWeapon;
		const TCHAR* WeaponId;
		const TCHAR* Name;
		const TCHAR* OtherWeaponId;
		const TCHAR* FallbackIcon;
		const TCHAR* ModelId;
		EStyle Style;
		ECue Cue;
		const TCHAR* Kind;
		bool bMelee;
		bool bCone;
		bool bWarmTint;
	};
	const FCase Cases[] = {
		{ TEXT("leonidas"), TEXT("loeschwasser"), TEXT("leonidas_schaumfaecher"), TEXT("Schaumfächer"),
			TEXT("david_goliathschleuder"), TEXT("loeschwasser"), TEXT("loeschwasser"), EStyle::Water,
			ECue::WeaponLeonidasSchaumfaecher, TEXT("cone"), false, true, false },
		{ TEXT("david"), TEXT("pistol"), TEXT("david_goliathschleuder"), TEXT("Goliathschleuder"),
			TEXT("leonidas_schaumfaecher"), TEXT("sniper"), TEXT("sniper"), EStyle::Slug,
			ECue::WeaponDavidGoliathschleuder, TEXT("projectile"), false, false, false },
		{ TEXT("petra"), TEXT("hammer"), TEXT("petra_ruestungsbrecher"), TEXT("Rüstungsbrecher"),
			TEXT("leonidas_schaumfaecher"), TEXT("hammer"), TEXT("hammer"), EStyle::Steel,
			ECue::WeaponPetraRuestungsbrecher, TEXT("melee"), true, false, true },
	};

	TArray<int16> FirstClips[UE_ARRAY_COUNT(Cases)];
	FLinearColor Tints[UE_ARRAY_COUNT(Cases)];
	for (int32 CaseIndex = 0; CaseIndex < UE_ARRAY_COUNT(Cases); ++CaseIndex)
	{
		const FCase& Case = Cases[CaseIndex];
		const WS2::FWeaponDef* Def = Db.FindWeapon(Case.WeaponId);
		if (!TestNotNull(*FString::Printf(TEXT("weapon '%s' exists"), Case.WeaponId), Def)) return false;
		TestEqual(TEXT("weapon belongs to its standard hero"), Def->RequiredHero, FString(Case.HeroId));
		TestTrue(TEXT("weapon is available from the start"), Def->bUnlockDefault);
		TestTrue(TEXT("weapon carries its catalog color"), !Def->Color.IsEmpty());
		TestEqual(TEXT("weapon has its authored kind"), Def->Kind, FString(Case.Kind));
		TestEqual(TEXT("weapon has five tiers"), Def->Tiers.Num(), 5);
		if (Case.bMelee)
		{
			TestTrue(TEXT("melee hero weapon has bounded reach"), Def->MeleeRange >= 140.f && Def->MeleeRange <= 160.f);
		}
		for (int32 TierIndex = 0; TierIndex < Def->Tiers.Num(); ++TierIndex)
		{
			const WS2::FWeaponTier& Tier = Def->Tiers[TierIndex];
			TestEqual(TEXT("tier index follows the row"), Tier.Tier, TierIndex);
			TestTrue(TEXT("damage and cooldown are positive"), Tier.Damage > 0.f && Tier.Cooldown > 0.f);
			TestTrue(TEXT("price is positive"), Tier.Price > 0);
			if (Case.bCone)
			{
				TestTrue(TEXT("cone stays open across tiers"), Tier.ConeRadians > 0.f);
				TestTrue(TEXT("cone keeps its slow"), Tier.Slow > 0.f && Tier.SlowTime > 0.f);
				TestTrue(TEXT("cone keeps its knockback"), Tier.Knockback > 0.f);
			}
			if (Case.Kind == FString(TEXT("projectile")))
			{
				TestTrue(TEXT("heavy shot keeps its pierce"), Tier.Pierce >= 3.f);
				TestTrue(TEXT("heavy shot keeps its armor pierce"), Tier.ArmorPierce >= 0.3f);
				TestTrue(TEXT("heavy shot keeps stun and knockback"), Tier.Stun > 0.f && Tier.Knockback > 0.f);
			}
			if (Case.bMelee)
			{
				TestTrue(TEXT("armor breaker keeps a broad arc"), Tier.Arc > 80.f);
				TestTrue(TEXT("armor breaker keeps armor pierce"), Tier.ArmorPierce >= 0.35f);
				TestTrue(TEXT("armor breaker keeps stun and knockback"), Tier.Stun >= 0.5f && Tier.Knockback >= 180.f);
			}
			if (TierIndex > 0)
			{
				const WS2::FWeaponTier& Prev = Def->Tiers[TierIndex - 1];
				TestTrue(TEXT("damage grows across tiers"), Tier.Damage > Prev.Damage);
				TestTrue(TEXT("catalog price grows across tiers"), Tier.Price > Prev.Price);
				if (Case.bCone)
				{
					TestTrue(TEXT("cone slows and knocks harder without shrinking"),
						Tier.ConeRadians >= Prev.ConeRadians && Tier.Slow >= Prev.Slow && Tier.Knockback >= Prev.Knockback);
				}
				if (Case.Kind == FString(TEXT("projectile")))
				{
					TestTrue(TEXT("heavy shot pierce and armor pierce grow"),
						Tier.Pierce >= Prev.Pierce && Tier.ArmorPierce >= Prev.ArmorPierce);
				}
				if (Case.bMelee)
				{
					TestTrue(TEXT("armor breaker arc and pierce grow"),
						Tier.Arc >= Prev.Arc && Tier.ArmorPierce >= Prev.ArmorPierce);
				}
			}
		}

		TestEqual(TEXT("hero weapon uses its dedicated style"),
			WS2WeaponVisual::StyleFor(Case.WeaponId, Def->Kind, FString()), Case.Style);
		TestEqual(TEXT("hero weapon reuses its starter mesh"),
			WS2WeaponVisual::ModelId(Case.WeaponId, Case.Style), FString(Case.ModelId));
		TestNotNull(TEXT("starter mesh asset loads"),
			LoadObject<UStaticMesh>(nullptr, *WS2WeaponVisual::StarterMeshPath(Case.ModelId)));

		TestTrue(TEXT("weapon resolves its own sound cue"),
			WS2WeaponVisual::SoundFor(Case.WeaponId, Case.Style) == Case.Cue);
		TestTrue(TEXT("weapon cue differs from the style placeholder"),
			Case.Cue != WS2WeaponVisual::Profile(Case.Style).Cue);
		TestTrue(TEXT("weapon cue is routed as a weapon shot"), WS2Audio::Detail::IsWeaponCue(Case.Cue));
		for (int32 Variation = 0; Variation < WS2Audio::Palette::VariationCount; ++Variation)
		{
			TArray<int16> Clip;
			WS2Audio::Palette::Generate(Case.Cue, Variation, Clip);
			TestTrue(TEXT("synthetic weapon clip is not empty"), Clip.Num() > 0);
			TestTrue(TEXT("synthetic weapon clip stays short"),
				static_cast<float>(Clip.Num()) / WS2Audio::Palette::SampleRate <= 0.6f);
			if (Variation == 0)
			{
				FirstClips[CaseIndex] = Clip;
			}
			else
			{
				TestTrue(TEXT("synthetic weapon variations differ"), !(FirstClips[CaseIndex] == Clip));
			}
		}

		TestEqual(TEXT("HUD uses the existing fallback icon"),
			WS2HudStyle::WeaponFallbackIconId(Case.WeaponId), FString(Case.FallbackIcon));
		TestTrue(TEXT("normal weapons still need no fallback icon"),
			WS2HudStyle::WeaponFallbackIconId(TEXT("pistol")).IsEmpty());
		Tints[CaseIndex] = WS2HudStyle::WeaponFallbackIconTint(Case.WeaponId);
		TestFalse(TEXT("fallback icon is tinted"), Tints[CaseIndex].Equals(White, 0.001f));
		TestTrue(TEXT("fallback tint carries the catalog hue"),
			Case.bWarmTint ? Tints[CaseIndex].R > Tints[CaseIndex].B : Tints[CaseIndex].B > Tints[CaseIndex].R);
		const FString IconPath = FString::Printf(TEXT("/Game/Art/Weapons/Starter/T_WS2Starter_%s.T_WS2Starter_%s"),
			Case.FallbackIcon, Case.FallbackIcon);
		TestNotNull(TEXT("fallback icon texture loads"), LoadObject<UTexture2D>(nullptr, *IconPath));

		const FString OfferLabel = WS2HudStyle::WeaponOfferKind(*Def, 0, INDEX_NONE, false);
		TestEqual(TEXT("shop labels an unowned hero weapon as secondary weapon"), OfferLabel,
			FString(TEXT("ZWEITWAFFE · STUFE 1")));
		const FString OfferEffect = WS2HudStyle::WeaponOfferEffect(*Def, 0, INDEX_NONE);
		TestTrue(TEXT("shop effect line names damage, cadence and effect"),
			OfferEffect.Contains(TEXT("Zweitwaffe: Schaden")) && OfferEffect.Contains(TEXT("Wirkung:")));
		if (Case.bCone)
		{
			TestTrue(TEXT("cone shop effect names slow and knockback"),
				OfferEffect.Contains(TEXT("Wirkung: Kegel")) && OfferEffect.Contains(TEXT("Verlangsamt"))
				&& OfferEffect.Contains(TEXT("Rückstoß")));
		}
		else if (Case.bMelee)
		{
			TestTrue(TEXT("melee shop effect names stun, knockback and armor pierce"),
				OfferEffect.Contains(TEXT("Wirkung: Nahkampf")) && OfferEffect.Contains(TEXT("Rüstungsdurchdringung"))
				&& OfferEffect.Contains(TEXT("Betäubt")) && OfferEffect.Contains(TEXT("Rückstoß")));
		}
		else
		{
			TestTrue(TEXT("heavy shot shop effect names pierce, armor pierce, stun and knockback"),
				OfferEffect.Contains(TEXT("Wirkung: Geschoss")) && OfferEffect.Contains(TEXT("Durchschlag"))
				&& OfferEffect.Contains(TEXT("Rüstungsdurchdringung")) && OfferEffect.Contains(TEXT("Betäubt"))
				&& OfferEffect.Contains(TEXT("Rückstoß")));
		}

		struct FHeroWeaponWorld
		{
			UWorld* World = nullptr;
			AWS2GameMode* Mode = nullptr;
			AWS2GameState* Net = nullptr;
			AWS2PlayerController* PC = nullptr;
			AWS2PlayerPawn* Pawn = nullptr;
			AWS2Arena* Arena = nullptr;
			AWS2Crowd* Crowd = nullptr;

			~FHeroWeaponWorld()
			{
				if (World)
				{
					World->DestroyWorld(false);
				}
			}
		};

		FHeroWeaponWorld Env;
		Env.World = UWorld::CreateWorld(EWorldType::Game, false);
		if (!TestNotNull(TEXT("HeroWeapons test world"), Env.World)) return false;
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
		const WS2::FArenaDef* ArenaDef = Db.FindArena(TEXT("kurpark"));
		if (!TestTrue(TEXT("HeroWeapons world components exist"),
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

		// Hero gating: another hero's secondary stays invisible and unbuyable.
		TestFalse(TEXT("the other hero's weapon is blocked"), Env.Pawn->CanBuyWeapon(Case.OtherWeaponId, 0));
		TestEqual(TEXT("the wrong hero sees an invalid offer"),
			Env.Pawn->GetWeaponPurchaseBlock(Case.OtherWeaponId, 0), EWS2WeaponPurchaseBlock::InvalidOffer);
		TestEqual(TEXT("the normal start weapon stays in slot zero"),
			Env.Pawn->GetWeapon()->GetWeaponId(), FString(Case.StartWeapon));
		TestTrue(TEXT("the hero's own secondary is purchasable"), Env.Pawn->CanBuyWeapon(Case.WeaponId, 0));
		UWS2WeaponComponent* Bought = Env.Pawn->AddOrUpgradeWeapon(Case.WeaponId, 0);
		if (!TestNotNull(TEXT("first purchase fills the secondary slot"), Bought)) return false;
		TestEqual(TEXT("purchase equips the requested weapon"), Bought->GetWeaponId(), FString(Case.WeaponId));
		TestEqual(TEXT("first purchase lands on tier one"), Bought->GetTier(), 0);
		FWS2SecondaryWeaponHud Hud = Env.Pawn->GetSecondaryWeaponHud();
		TestEqual(TEXT("HUD reports the secondary id"), Hud.Id, FName(Case.WeaponId));
		TestEqual(TEXT("HUD reports the secondary name"), Hud.Name, FString(Case.Name));
		TestEqual(TEXT("HUD reports tier one"), Hud.Tier, 0);
		TestTrue(TEXT("new secondary starts ready"), Hud.bReady);
		TestTrue(TEXT("HUD cooldown bar uses the attack interval"),
			FMath::IsNearlyEqual(Hud.CooldownLength, Bought->GetAttackInterval(), 0.001f));
		const FWS2ShopWeaponSlot Slot = Env.Pawn->DescribeShopWeaponSlot(1);
		TestEqual(TEXT("shop slot shows the new secondary name"), Slot.Label, FString(Case.Name));
		TestEqual(TEXT("shop slot carries the secondary id"), Slot.WeaponId, FString(Case.WeaponId));
		for (int32 Tier = 1; Tier <= 4; ++Tier)
		{
			TestTrue(*FString::Printf(TEXT("tier %d upgrade is purchasable"), Tier + 1),
				Env.Pawn->CanBuyWeapon(Case.WeaponId, Tier));
			UWS2WeaponComponent* Upgraded = Env.Pawn->AddOrUpgradeWeapon(Case.WeaponId, Tier);
			if (!TestNotNull(*FString::Printf(TEXT("tier %d upgrade returns the slot"), Tier + 1), Upgraded)) return false;
			TestEqual(TEXT("upgrade lands on the requested tier"), Upgraded->GetTier(), Tier);
			TestEqual(TEXT("upgrade keeps the same slot"), Upgraded, Bought);
			Hud = Env.Pawn->GetSecondaryWeaponHud();
			TestEqual(TEXT("HUD follows the tier upgrade"), Hud.Tier, Tier);
			TestEqual(TEXT("shop slot shows the new tier"), Env.Pawn->DescribeShopWeaponSlot(1).Tier, Tier);
			TestEqual(TEXT("shop slot keeps the secondary name"), Env.Pawn->DescribeShopWeaponSlot(1).Label, FString(Case.Name));
		}
		TestFalse(TEXT("tier five cannot be bought twice"), Env.Pawn->CanBuyWeapon(Case.WeaponId, 4));
		TestEqual(TEXT("owned tier five reports already equipped"),
			Env.Pawn->GetWeaponPurchaseBlock(Case.WeaponId, 4), EWS2WeaponPurchaseBlock::AlreadyEquipped);

		// Merchant: the hero-bound secondary is in the hero's opening shop, but
		// never in another hero's draw.
		WS2MerchantDraw::FOfferBias Bias;
		Bias.HeroId = Case.HeroId;
		const auto CanBuyAny = [](const WS2::FWeaponDef&, int32) { return true; };
		const auto OwnedNone = [](const WS2::FWeaponDef&) { return INDEX_NONE; };
		const TArray<FWS2ShopOffer> Opening = WS2MerchantDraw::Draw(Db, FGuid(3, 5, 7, 11), 1, 0, 0,
			nullptr, CanBuyAny, OwnedNone, Bias);
		const FWS2ShopOffer* Offer = Opening.FindByPredicate([&Case](const FWS2ShopOffer& Card)
		{
			return Card.Id == Case.WeaponId;
		});
		if (TestNotNull(TEXT("hero's opening shop offers its secondary"), Offer))
		{
			TestEqual(TEXT("opening secondary offer is tier one"), Offer->Tier, 0);
			TestEqual(TEXT("opening secondary offer keeps its label"), Offer->Label, FString(Case.Name));
			TestEqual(TEXT("opening secondary offer follows the merchant formula"), Offer->Cost,
				WS2MerchantDraw::WeaponShopPrice(Def->Tiers[0].Price, 0, 1));
		}
		Bias.HeroId = TEXT("sylvia");
		const TArray<FWS2ShopOffer> Foreign = WS2MerchantDraw::Draw(Db, FGuid(3, 5, 7, 11), 1, 0, 0,
			nullptr, CanBuyAny, OwnedNone, Bias);
		TestFalse(TEXT("another hero never draws this secondary"),
			Foreign.ContainsByPredicate([&Case](const FWS2ShopOffer& Card) { return Card.Id == Case.WeaponId; }));

		// Real fire path at tier five.
		const WS2::FEnemyDef* Tank = Db.FindEnemy(TEXT("tank"));
		if (!TestNotNull(TEXT("test target definition"), Tank)) return false;
		const FVector2D TargetPos = Env.Pawn->GetArenaPos()
			+ FVector2D(Case.bMelee ? 80.f : Case.bCone ? 100.f : 220.f, 0.f);
		const int32 EnemySlot = Env.Crowd->SpawnEnemy(*Tank, TargetPos, false, true);
		if (!TestTrue(TEXT("test target spawned"), Env.Crowd->GetEnemies().IsValidIndex(EnemySlot))) return false;
		const float HpBefore = Env.Crowd->GetEnemies()[EnemySlot].Hp;
		const FVector2D PosBefore = Env.Crowd->GetEnemies()[EnemySlot].Pos;
		UWS2WeaponComponent* Active = Env.Pawn->Weapons.IsValidIndex(1) ? Env.Pawn->Weapons[1] : nullptr;
		if (!TestNotNull(TEXT("secondary slot component"), Active)) return false;
		TestTrue(TEXT("tier five fires through the real weapon path"), Active->FireProofOnce());
		const FString Behavior = Active->GetLastBehavior();
		if (Case.bMelee)
		{
			TestTrue(*FString::Printf(TEXT("melee swing reports arc and hit (%s)"), *Behavior),
				Behavior.Contains(TEXT("melee arc=")) && Behavior.Contains(TEXT("hits=1")));
			if (Env.Crowd->GetEnemies().IsValidIndex(EnemySlot))
			{
				const AWS2Crowd::FEnemy& Hit = Env.Crowd->GetEnemies()[EnemySlot];
				TestTrue(TEXT("armor breaker removes target HP"), Hit.Hp < HpBefore);
				TestTrue(TEXT("armor breaker applies stun"), Hit.ShockTime > 0.7f);
				TestTrue(TEXT("armor breaker applies knockback along the swing"), Hit.Pos.X > PosBefore.X + 1.f);
			}
		}
		else
		{
			if (Case.bCone)
			{
				TestTrue(*FString::Printf(TEXT("foam fan reports the cone (%s)"), *Behavior),
					Behavior.Contains(TEXT("cone")) && Behavior.Contains(TEXT("spawned=3")));
			}
			else
			{
				TestTrue(*FString::Printf(TEXT("heavy shot spawns one projectile (%s)"), *Behavior),
					Behavior.Contains(TEXT("projectile")) && Behavior.Contains(TEXT("spawned=1")));
			}
			TestTrue(TEXT("hero projectile exists after firing"), Env.Crowd->GetProjectileCount() > 0);
			for (int32 Step = 0; Step < 120 && Env.Crowd->GetProjectileCount() > 0; ++Step)
			{
				Env.Crowd->UpdateProjectiles(0.05f);
			}
			if (TestTrue(TEXT("target slot survives the hit"), Env.Crowd->GetEnemies().IsValidIndex(EnemySlot)))
			{
				const AWS2Crowd::FEnemy& Hit = Env.Crowd->GetEnemies()[EnemySlot];
				TestTrue(TEXT("hero projectile removes target HP"), Hit.Hp < HpBefore);
				if (Case.bCone)
				{
					TestTrue(TEXT("foam fan slows the target"), Hit.SlowTime > 0.f);
				}
				else
				{
					TestTrue(TEXT("heavy shot stuns the target"), Hit.ShockTime > 0.1f);
				}
			}
		}
	}

	for (int32 A = 0; A < UE_ARRAY_COUNT(Cases); ++A)
	{
		for (int32 B = A + 1; B < UE_ARRAY_COUNT(Cases); ++B)
		{
			TestTrue(TEXT("the three hero weapon cues are distinct"), !(FirstClips[A] == FirstClips[B]));
			TestFalse(TEXT("the three fallback tints are distinct"), Tints[A].Equals(Tints[B], 0.01f));
		}
	}
	return true;
}
#endif
