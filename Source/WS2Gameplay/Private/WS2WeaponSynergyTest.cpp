#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

#include "Engine/World.h"
#include "WS2Arena.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"
#include "WS2SaveGame.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WeaponSynergyTest, "WS2.Gameplay.Merchant.HeroLoadoutSynergy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WeaponSynergyTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	for (const WS2::FHeroDef& Hero : Db.Heroes)
	{
		TestTrue(FString::Printf(TEXT("%s has a configured class bonus"), *Hero.Id), Hero.Synergy.IsConfigured());
		int32 Sources = 0;
		for (const WS2::FWeaponDef& Weapon : Db.Weapons)
		{
			if (Weapon.Classes.Contains(Hero.Synergy.WeaponClass)) ++Sources;
		}
		TestTrue(FString::Printf(TEXT("%s can find enough different matching weapons"), *Hero.Id),
			Sources >= Hero.Synergy.RequiredCount);
	}

	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("world"), World)) return false;
	AWS2PlayerPawn* Leonidas = World->SpawnActor<AWS2PlayerPawn>();
	AWS2PlayerPawn* Sylvia = World->SpawnActor<AWS2PlayerPawn>();
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	if (!Leonidas || !Sylvia || !Arena)
	{
		AddError(TEXT("Could not spawn the synergy test world"));
		World->DestroyWorld(false);
		return false;
	}

	Leonidas->ApplyHeroStats(TEXT("leonidas"));
	Sylvia->ApplyHeroStats(TEXT("sylvia"));
	const float InitialSpeed = Leonidas->GetStatValue(TEXT("atkSpd"));
	const float InitialRanged = Leonidas->GetStatValue(TEXT("ranged"));
	const float InitialHealing = Sylvia->GetStatValue(TEXT("hpRegen"));
	const float InitialLifesteal = Sylvia->GetStatValue(TEXT("lifesteal"));
	TestEqual(TEXT("water starter belongs to a different weapon class"), Leonidas->GetWeaponSynergyCount(), 0);
	TestEqual(TEXT("Sylvia's starting darts count toward medicine"), Sylvia->GetWeaponSynergyCount(), 1);
	TestNotNull(TEXT("first matching weapon equips"), Leonidas->AddOrUpgradeWeapon(TEXT("pistol"), 0));
	TestNotNull(TEXT("same gun can upgrade"), Leonidas->AddOrUpgradeWeapon(TEXT("pistol"), 1));
	TestEqual(TEXT("upgrades never add a second matching slot"), Leonidas->GetWeaponSynergyCount(), 1);
	TestNotNull(TEXT("second matching weapon equips"), Leonidas->AddOrUpgradeWeapon(TEXT("smg"), 0));
	TestEqual(TEXT("threshold must be met before the bonus applies"),
		Leonidas->GetStatValue(TEXT("atkSpd")), InitialSpeed);
	TestNotNull(TEXT("third matching weapon equips"), Leonidas->AddOrUpgradeWeapon(TEXT("shotgun"), 0));
	TestEqual(TEXT("the class bonus increases actual attack speed"), Leonidas->GetAttackSpeedPct(), InitialSpeed + 12.f);
	TestEqual(TEXT("the class bonus increases actual ranged damage"), Leonidas->GetRangedPct(), InitialRanged + 8.f);
	TestEqual(TEXT("one player's set has no effect on the other's healing"),
		Sylvia->GetStatValue(TEXT("hpRegen")), InitialHealing);
	TestNotNull(TEXT("Sylvia can complete a different set"), Sylvia->AddOrUpgradeWeapon(TEXT("medgun"), 0));
	TestEqual(TEXT("her medical set increases actual regeneration"),
		Sylvia->GetStatValue(TEXT("hpRegen")), InitialHealing + 3.f);
	TestEqual(TEXT("her medical set increases actual lifesteal"), Sylvia->GetLifestealPct(), InitialLifesteal + 10.f);

	TestTrue(TEXT("permanent stat increase still applies while the set is equipped"),
		Leonidas->ApplyStat(TEXT("atkSpd"), 4.f));
	FWS2SoloPawnCheckpoint Save;
	Leonidas->CaptureSoloCheckpoint(Save);
	TestEqual(TEXT("save contains the permanent stat and derives the temporary set again"),
		Save.Stats.FindRef(TEXT("atkSpd")), InitialSpeed + 4.f);
	Leonidas->ApplyHeroStats(TEXT("leonidas"));
	Leonidas->RestoreSoloCheckpoint(Save, *Arena);
	TestEqual(TEXT("restoring equipment applies its bonus exactly once"),
		Leonidas->GetAttackSpeedPct(), InitialSpeed + 16.f);
	TestTrue(TEXT("recycle removes a matching slot"), Leonidas->RecycleSecondaryWeapon(1));
	TestEqual(TEXT("recycling removes only the class bonus"),
		Leonidas->GetAttackSpeedPct(), InitialSpeed + 4.f);
	TestEqual(TEXT("ranged bonus is reversible"), Leonidas->GetRangedPct(), InitialRanged);
	TestEqual(TEXT("the peer's complete set still works"), Sylvia->GetLifestealPct(), InitialLifesteal + 10.f);
	World->DestroyWorld(false);
	return true;
}
#endif
