#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2GameState.h"
#include "WS2PlayerPawn.h"
#include "WS2RunState.h"
#include "WS2WeaponComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SecondaryWeaponHudTest, "WS2.Gameplay.SecondaryWeapon.HudState",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SecondaryWeaponHudTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("secondary HUD test world"), World))
	{
		return false;
	}
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	if (!TestNotNull(TEXT("secondary HUD pawn"), Pawn))
	{
		World->DestroyWorld(false);
		return false;
	}
	Pawn->ApplyHeroStats(TEXT("sylvia"));
	TestEqual(TEXT("no secondary slot before purchase"), Pawn->GetSecondaryWeaponHud().Tier, INDEX_NONE);
	UWS2WeaponComponent* Giftblick = Pawn->AddOrUpgradeWeapon(TEXT("giftblick"), 0);
	if (!TestNotNull(TEXT("Sylvia can add Giftblick as a secondary"), Giftblick))
	{
		World->DestroyWorld(false);
		return false;
	}
	FWS2SecondaryWeaponHud Hud = Pawn->GetSecondaryWeaponHud();
	TestEqual(TEXT("secondary HUD reports the equipped weapon"), Hud.Id, FName(TEXT("giftblick")));
	TestEqual(TEXT("secondary HUD reports the weapon name"), Hud.Name, FString(TEXT("Giftblick")));
	TestEqual(TEXT("secondary HUD reports the owned tier"), Hud.Tier, 0);
	TestTrue(TEXT("secondary HUD starts ready"), Hud.bReady);
	TestTrue(TEXT("secondary HUD uses the weapon attack interval as bar length"),
		FMath::IsNearlyEqual(Hud.CooldownLength, Giftblick->GetAttackInterval(), 0.001f));

	Giftblick->RestoreCheckpointTiming(1.5f, 0);
	Hud = Pawn->GetSecondaryWeaponHud();
	TestFalse(TEXT("secondary HUD is not ready while the cooldown runs"), Hud.bReady);
	TestTrue(TEXT("secondary HUD reports the remaining cooldown"),
		FMath::IsNearlyEqual(Hud.CooldownLeft, 1.5f, 0.001f));
	Giftblick->RestoreCheckpointTiming(0.f, 0);
	Hud = Pawn->GetSecondaryWeaponHud();
	TestTrue(TEXT("secondary HUD returns to ready at zero cooldown"), Hud.bReady);
	TestTrue(TEXT("secondary HUD zero cooldown stays zero"), FMath::IsNearlyEqual(Hud.CooldownLeft, 0.f, 0.001f));
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SecondaryWeaponHudSnapshotTest, "WS2.Gameplay.SecondaryWeapon.HudSnapshot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SecondaryWeaponHudSnapshotTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("secondary HUD snapshot world"), World))
	{
		return false;
	}
	AWS2GameState* GameState = World->SpawnActor<AWS2GameState>();
	if (!TestNotNull(TEXT("secondary HUD snapshot game state"), GameState))
	{
		World->DestroyWorld(false);
		return false;
	}
	FWS2CoopPlayer Row;
	Row.Slot = 3;
	Row.HeroName = TEXT("Sylvia");
	Row.WeaponName = TEXT("Darts + Giftblick");
	Row.SecondaryWeaponName = TEXT("Giftblick");
	Row.SecondaryWeaponId = FName(TEXT("giftblick"));
	Row.SecondaryWeaponTier = 1;
	Row.SecondaryCooldownLeft = 1.2f;
	Row.SecondaryCooldownLength = 3.f;
	Row.bSecondaryWeaponReady = false;
	GameState->Players = { Row };
	FWS2RunState Hud;
	GameState->BuildHudState(3, Hud);
	TestEqual(TEXT("HUD snapshot copies the secondary name"), Hud.SecondaryWeaponName, FString(TEXT("Giftblick")));
	TestEqual(TEXT("HUD snapshot copies the secondary id"), Hud.SecondaryWeaponId, FName(TEXT("giftblick")));
	TestEqual(TEXT("HUD snapshot copies the secondary tier"), Hud.SecondaryWeaponTier, 1);
	TestTrue(TEXT("HUD snapshot copies the remaining cooldown"), FMath::IsNearlyEqual(Hud.SecondaryCooldownLeft, 1.2f, 0.001f));
	TestTrue(TEXT("HUD snapshot copies the cooldown length"), FMath::IsNearlyEqual(Hud.SecondaryCooldownLength, 3.f, 0.001f));
	TestFalse(TEXT("HUD snapshot keeps the cooling state"), Hud.bSecondaryWeaponReady);
	World->DestroyWorld(false);
	return true;
}
#endif
