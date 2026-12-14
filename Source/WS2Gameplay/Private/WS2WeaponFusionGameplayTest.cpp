#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"
#include "WS2WeaponVisualProfile.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2FusionGameplayTest,
	"WS2.Mutator.WeaponFusion.GameplayPath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2FusionGameplayTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
	World->SetGameInstance(GameInstance);
	World->GetWorldSettings()->DefaultGameMode = AWS2GameMode::StaticClass();
	World->SetGameMode(FURL());
	AWS2GameMode* Mode = World->GetAuthGameMode<AWS2GameMode>();
	AWS2GameState* Net = World->SpawnActor<AWS2GameState>();
	AWS2PlayerController* PC = World->SpawnActor<AWS2PlayerController>();
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("game mode"), Mode) || !TestNotNull(TEXT("game state"), Net)
		|| !TestNotNull(TEXT("controller"), PC) || !TestNotNull(TEXT("pawn"), Pawn)
		|| !TestTrue(TEXT("game data loads"), WS2::FDatabase::Get().EnsureLoaded()))
	{
		World->DestroyWorld(false);
		return false;
	}
	PC->Possess(Pawn);
	Pawn->HeroId = TEXT("sylvia");
	Pawn->ApplyHeroStats(TEXT("sylvia"));
	Pawn->BuildVisual();

	Mode->NetState = Net;
	Mode->PlayerPawn = Pawn;
	Mode->PlayerPawns = {Pawn};
	Mode->ControllerPawns.Add(PC, Pawn);
	Mode->bWorldReady = true;
	Mode->Director = NewObject<UWS2WaveDirector>(Mode);
	Mode->AddInstanceComponent(Mode->Director);
	Mode->State.Materials = Mode->StartingMaterials;
	Mode->bWeaponFusionEnabled = true;
	Mode->StartRun();
	Mode->OpenShop(false);
	if (!TestTrue(TEXT("real shop is open"), Mode->IsShopOpen()))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Real inventory path: the starter dart is already in slot 0; buy the flamer
	// through the same call the shop uses. Find both slots by id.
	UWS2WeaponComponent* Dart = nullptr;
	for (UWS2WeaponComponent* Slot : Pawn->Weapons)
	{
		if (Slot && Slot->GetWeaponId() == TEXT("dart")) { Dart = Slot; break; }
	}
	if (!Dart) Dart = Pawn->AddOrUpgradeWeapon(TEXT("dart"), 0);
	UWS2WeaponComponent* Flamer = Pawn->AddOrUpgradeWeapon(TEXT("flamer"), 0);
	if (!TestNotNull(TEXT("dart equipped"), Dart) || !TestNotNull(TEXT("flamer equipped"), Flamer))
	{
		World->DestroyWorld(false);
		return false;
	}
	int32 DartSlot = INDEX_NONE;
	int32 FlamerSlot = INDEX_NONE;
	for (int32 Slot = 0; Slot < Pawn->Weapons.Num(); ++Slot)
	{
		if (Pawn->Weapons[Slot] == Dart) DartSlot = Slot;
		if (Pawn->Weapons[Slot] == Flamer) FlamerSlot = Slot;
	}
	if (!TestTrue(TEXT("both ingredients have slots"), DartSlot != INDEX_NONE && FlamerSlot != INDEX_NONE))
	{
		World->DestroyWorld(false);
		return false;
	}
	Pawn->WeaponFireView.WeaponId = FName(TEXT("dart"));
	Pawn->WeaponFireView.WeaponSlot = DartSlot;

	// Real shop fusion path, not a direct donor write.
	const int32 Revision = Mode->PersonalShops.FindChecked(Pawn).Revision;
	if (!TestTrue(TEXT("shop fusion succeeds"), Mode->FuseShopWeapons(DartSlot, FlamerSlot, Pawn, Revision)))
	{
		World->DestroyWorld(false);
		return false;
	}
	const FName Recipe = Pawn->CarriedFusionRecipeIds.IsValidIndex(DartSlot)
		? Pawn->CarriedFusionRecipeIds[DartSlot] : NAME_None;
	TestTrue(TEXT("fusion produced the dart_glut recipe"), Recipe == FName(TEXT("dart_glut")));

	// The weapon exists and is usable before the recipe arrives.
	Pawn->CarriedFusionRecipeIds[DartSlot] = NAME_None;
	Pawn->UpdateWeaponPresentation();
	const UStaticMesh* StarterMesh = Pawn->HeldWeapon->GetStaticMesh();
	TestNotNull(TEXT("weapon model exists before the recipe arrives"), StarterMesh);
	TestTrue(TEXT("slot cache has no recipe yet"), Pawn->LoadedCarriedFusionRecipeIds[DartSlot].IsNone());
	const TOptional<FVector> EarlyMuzzle = Pawn->GetRenderedWeaponEmitter(TEXT("dart"), EWS2WeaponStyle::Brass);
	TestTrue(TEXT("weapon is usable before the recipe arrives"), EarlyMuzzle.IsSet());

	// Late recipe delivery: only the recipe changes, the weapon id stays.
	Pawn->CarriedFusionRecipeIds[DartSlot] = Recipe;
	Pawn->UpdateWeaponPresentation();
	UStaticMesh* FusedMesh = LoadObject<UStaticMesh>(nullptr, *WS2WeaponVisual::FusedMeshPath(Recipe.ToString()));
	TestNotNull(TEXT("fused mesh asset exists"), FusedMesh);
	TestTrue(TEXT("held slot model is the fused mesh"), Pawn->HeldWeapon->GetStaticMesh() == FusedMesh);
	TestTrue(TEXT("slot cache stores the late recipe"), Pawn->LoadedCarriedFusionRecipeIds[DartSlot] == Recipe);
	TestTrue(TEXT("held cache key is id|recipe"), Pawn->LoadedWeaponLook == FName(TEXT("dart|dart_glut")));

	const TOptional<FVector> LateMuzzle = Pawn->GetRenderedWeaponEmitter(TEXT("dart"), EWS2WeaponStyle::Brass);
	TestTrue(TEXT("muzzle exists after the late recipe"), LateMuzzle.IsSet());
	if (LateMuzzle.IsSet() && FusedMesh)
	{
		const FBox Box = FusedMesh->GetBoundingBox();
		const FVector ExpectedLocal(Box.Max.X, 0.0, 0.0);
		const FVector ExpectedWorld = Pawn->HeldWeapon->GetComponentTransform().TransformPosition(ExpectedLocal);
		TestTrue(TEXT("muzzle sits at the fused mesh tip"),
			FVector::Dist(LateMuzzle.GetValue(), ExpectedWorld) < 0.1);
		TestTrue(TEXT("muzzle moved away from the starter origin"),
			EarlyMuzzle.IsSet() && FVector::Dist(LateMuzzle.GetValue(), EarlyMuzzle.GetValue()) > 10.0);
	}

	const FVector WorldMuzzle = Pawn->GetWeaponEmitterWorld(TEXT("dart"), FVector2D(1.0, 0.0),
		EWS2WeaponStyle::Brass, DartSlot);
	TestTrue(TEXT("authoritative muzzle uses the fused tip"),
		FVector::Dist2D(WorldMuzzle, Pawn->GetActorLocation()) > 10.0);

	// Duplicate ids must not appear; the purchase path reuses the existing slot.
	const auto DartCount = [Pawn]()
	{
		return Pawn->CarriedWeaponIds.FilterByPredicate(
			[](const FName& Id) { return Id == FName(TEXT("dart")); }).Num();
	};
	TestEqual(TEXT("one dart slot after fusion"), DartCount(), 1);
	TestNull(TEXT("duplicate purchase is blocked"),
		Pawn->AddOrUpgradeWeapon(TEXT("dart"), 0));
	TestEqual(TEXT("still one dart slot after duplicate purchase"), DartCount(), 1);
	TestTrue(TEXT("duplicate purchase is reported as already equipped"),
		Pawn->GetWeaponPurchaseBlock(TEXT("dart"), 0) == EWS2WeaponPurchaseBlock::AlreadyEquipped);

	World->DestroyWorld(false);
	return true;
}
#endif
