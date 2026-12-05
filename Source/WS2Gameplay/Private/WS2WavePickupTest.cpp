#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "UObject/UObjectGlobals.h"
#include "WS2Crowd.h"
#include "WS2GameMode.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WavePickupTest, "WS2.Combat.WavePickup.Completion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WavePickupTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2GameMode* GameMode = World->SpawnActor<AWS2GameMode>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* First = World->SpawnActor<AWS2PlayerPawn>(FVector(0, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerPawn* Second = World->SpawnActor<AWS2PlayerPawn>(FVector(1000, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerController* FirstController = World->SpawnActor<AWS2PlayerController>();
	AWS2PlayerController* SecondController = World->SpawnActor<AWS2PlayerController>();
	if (!GameMode || !Crowd || !First || !Second || !FirstController || !SecondController)
	{
		AddError(TEXT("Could not spawn wave pickup test actors"));
		World->DestroyWorld(false);
		return false;
	}
	FirstController->Possess(First);
	SecondController->Possess(Second);
	TestTrue(TEXT("first pawn is possessed"), First->GetController() == FirstController);
	TestTrue(TEXT("second pawn is possessed"), Second->GetController() == SecondController);
	Crowd->Init(nullptr, First, GameMode);
	Crowd->AddPlayer(Second);
	const int32 InitialMaterials = GameMode->GetState().Materials;
	GameMode->AddKill(1);
	const int32 XpAfterKill = GameMode->GetState().Xp;
	const int32 KillsAfterKill = GameMode->GetState().Kills;

	// Timer and boss completions share the same payout path. Each pickup is
	// attributed to its nearest player, but paid into the shared material bank.
	for (int32 BossWave = 0; BossWave < 2; ++BossWave)
	{
		Crowd->SpawnPickupAt(FVector2D(10, 0), 3);
		Crowd->SpawnPickupAt(FVector2D(990, 0), 7);
		Crowd->ClearCompletedWave(BossWave != 0);
		TestEqual(TEXT("outstanding pickups paid once"), GameMode->GetState().Materials, InitialMaterials + 10 * (BossWave + 1));
		TestEqual(TEXT("first player's pickup credit"), FirstController->RecordMaterialPickup(0), 3 * (BossWave + 1));
		TestEqual(TEXT("second player's pickup credit"), SecondController->RecordMaterialPickup(0), 7 * (BossWave + 1));
		TestEqual(TEXT("wave cleanup leaves no pickups"), Crowd->GetPickupCount(), 0);
		Crowd->ClearCompletedWave(BossWave != 0);
		TestEqual(TEXT("repeated cleanup does not pay twice"), GameMode->GetState().Materials, InitialMaterials + 10 * (BossWave + 1));
		TestEqual(TEXT("completion does not award XP twice"), GameMode->GetState().Xp, XpAfterKill);
		TestEqual(TEXT("completion does not add another kill"), GameMode->GetState().Kills, KillsAfterKill);
	}

	First->bDown = true;
	Crowd->SpawnPickupAt(FVector2D(10, 0), 2);
	Crowd->ClearCompletedWave();
	TestEqual(TEXT("standing player receives credit over a closer downed player"), SecondController->RecordMaterialPickup(0), 16);
	Crowd->RemovePlayer(First);
	Crowd->RemovePlayer(Second);
	Crowd->SpawnPickupAt(FVector2D(10, 0), 4);
	Crowd->ClearCompletedWave();
	TestEqual(TEXT("shared bank is paid when no pawn is available"), GameMode->GetState().Materials, InitialMaterials + 26);

	// A reset or lost run must not receive the successful-wave payout.
	Crowd->SpawnPickupAt(FVector2D(10, 0), 5);
	Crowd->ClearAll();
	TestEqual(TEXT("ordinary reset does not pay"), GameMode->GetState().Materials, InitialMaterials + 26);
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ExpiredWavePickupTest, "WS2.Combat.WavePickup.Expiry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ExpiredWavePickupTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2GameMode* GameMode = World->SpawnActor<AWS2GameMode>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* First = World->SpawnActor<AWS2PlayerPawn>(FVector(0, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerPawn* Second = World->SpawnActor<AWS2PlayerPawn>(FVector(1000, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerController* FirstController = World->SpawnActor<AWS2PlayerController>();
	AWS2PlayerController* SecondController = World->SpawnActor<AWS2PlayerController>();
	if (!GameMode || !Crowd || !First || !Second || !FirstController || !SecondController)
	{
		AddError(TEXT("Could not spawn pickup expiry test actors"));
		World->DestroyWorld(false);
		return false;
	}
	FirstController->Possess(First);
	SecondController->Possess(Second);
	Crowd->Init(nullptr, First, GameMode);
	Crowd->AddPlayer(Second);
	GameMode->AddKill(1);
	const int32 Xp = GameMode->GetState().Xp;
	const int32 Kills = GameMode->GetState().Kills;

	// Drive the real pickup update at the same maximum timestep as Crowd::Tick.
	const auto Expire = [Crowd]()
	{
		for (int32 Tick = 0; Tick < 450; ++Tick)
		{
			Crowd->UpdatePickups(0.05f);
		}
	};
	for (int32 BossWave = 0; BossWave < 2; ++BossWave)
	{
		const int32 Before = GameMode->GetState().Materials;
		const int32 FirstBefore = FirstController->RecordMaterialPickup(0);
		const int32 SecondBefore = SecondController->RecordMaterialPickup(0);
		// Both are outside the 280-unit magnet radius, one near each player.
		Crowd->SpawnPickupAt(FVector2D(300, 0), 3);
		Crowd->SpawnPickupAt(FVector2D(700, 0), 7);
		Expire();
		TestEqual(TEXT("expired drops no longer occupy the floor"), Crowd->GetPickupCount(), 0);
		TestEqual(TEXT("expiry alone does not award materials"), GameMode->GetState().Materials, Before);
		Crowd->ClearCompletedWave(BossWave != 0);
		TestEqual(TEXT("normal and boss completion pay expired drops"), GameMode->GetState().Materials, Before + 10);
		TestEqual(TEXT("first nearby player receives pickup credit"), FirstController->RecordMaterialPickup(0), FirstBefore + 3);
		TestEqual(TEXT("second nearby player receives pickup credit"), SecondController->RecordMaterialPickup(0), SecondBefore + 7);
		Crowd->ClearCompletedWave(BossWave != 0);
		TestEqual(TEXT("repeated completion cannot pay twice"), GameMode->GetState().Materials, Before + 10);
		TestEqual(TEXT("expiry gives no additional XP"), GameMode->GetState().Xp, Xp);
		TestEqual(TEXT("expiry gives no additional kills"), GameMode->GetState().Kills, Kills);
	}

	const int32 BeforeImmediate = GameMode->GetState().Materials;
	Crowd->SpawnPickupAt(FVector2D(300, 0), 4);
	for (int32 Tick = 0; Tick < 420; ++Tick)
	{
		Crowd->UpdatePickups(0.05f);
	}
	TestEqual(TEXT("drop remains available shortly before expiry"), Crowd->GetPickupCount(), 1);
	First->SetActorLocation(FVector(300, 0, 0));
	Crowd->UpdatePickups(0.05f);
	First->SetActorLocation(FVector(0, 0, 0));
	TestEqual(TEXT("late normal contact still pays immediately"), GameMode->GetState().Materials, BeforeImmediate + 4);
	Crowd->ClearCompletedWave();
	TestEqual(TEXT("contact pickup is not paid twice"), GameMode->GetState().Materials, BeforeImmediate + 4);

	const int32 BeforeDeparture = GameMode->GetState().Materials;
	const int32 FirstBeforeDeparture = FirstController->RecordMaterialPickup(0);
	Crowd->SpawnPickupAt(FVector2D(700, 0), 9);
	Expire();
	Crowd->RemovePlayer(Second);
	Second->Destroy();
	Crowd->ClearCompletedWave();
	TestEqual(TEXT("departed player's pending materials remain shared"), GameMode->GetState().Materials, BeforeDeparture + 9);
	TestEqual(TEXT("departure does not attribute another player's drops to the survivor"), FirstController->RecordMaterialPickup(0), FirstBeforeDeparture);

	Crowd->RemovePlayer(First);
	const int32 BeforeNoPlayer = GameMode->GetState().Materials;
	Crowd->SpawnPickupAt(FVector2D(300, 0), 5);
	Expire();
	// Tick normally pauses when the roster is empty; this exercises the update
	// helper directly to cover the no-valid-owner branch without claiming that
	// a paused, playerless world advances pickup time.
	TestEqual(TEXT("pickup update removes an expired drop without an owner"), Crowd->GetPickupCount(), 0);
	Crowd->ClearCompletedWave();
	TestEqual(TEXT("unattended drops still credit the shared bank"), GameMode->GetState().Materials, BeforeNoPlayer + 5);

	// Repeated joins and leaves must not leave one retained entry per player.
	const int32 BeforeChurn = GameMode->GetState().Materials;
	for (int32 Index = 0; Index < 8; ++Index)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AWS2PlayerPawn* Temporary = World->SpawnActor<AWS2PlayerPawn>(
			FVector(0, 0, 0), FRotator::ZeroRotator, Params);
		if (!TestNotNull(TEXT("temporary joining pawn"), Temporary))
		{
			World->DestroyWorld(false);
			return false;
		}
		Crowd->AddPlayer(Temporary);
		Crowd->SpawnPickupAt(FVector2D(300, 0), 1);
		Expire();
		TestEqual(TEXT("one active pawn has one aggregate"), Crowd->ExpiredPickupCredits.Num(), 1);
		Crowd->RemovePlayer(Temporary);
		Temporary->Destroy();
		TestEqual(TEXT("departed pawn leaves no retained entry"), Crowd->ExpiredPickupCredits.Num(), 0);
	}
	Crowd->ClearCompletedWave();
	TestEqual(TEXT("materials survive repeated player turnover"), GameMode->GetState().Materials, BeforeChurn + 8);

	FActorSpawnParameters InvalidOwnerParams;
	InvalidOwnerParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWS2PlayerPawn* InvalidOwner = World->SpawnActor<AWS2PlayerPawn>(
		FVector(0, 0, 0), FRotator::ZeroRotator, InvalidOwnerParams);
	if (!TestNotNull(TEXT("pawn destroyed without roster removal"), InvalidOwner))
	{
		World->DestroyWorld(false);
		return false;
	}
	Crowd->AddPlayer(InvalidOwner);
	Crowd->SpawnPickupAt(FVector2D(300, 0), 11);
	Expire();
	const int32 BeforeInvalidOwner = GameMode->GetState().Materials;
	InvalidOwner->Destroy();
	Crowd->ClearCompletedWave();
	TestEqual(TEXT("destroyed owner's materials remain shared"), GameMode->GetState().Materials, BeforeInvalidOwner + 11);
	Crowd->PrunePlayers();

	Crowd->AddPlayer(First);
	const int32 BeforeMany = GameMode->GetState().Materials;
	for (int32 Index = 0; Index < 256; ++Index)
	{
		Crowd->SpawnPickupAt(FVector2D(300, 0), 1);
	}
	Expire();
	TestEqual(TEXT("many expired drops use one player aggregate"), Crowd->ExpiredPickupCredits.Num(), 1);
	Crowd->ClearCompletedWave();
	TestEqual(TEXT("many expired drops are paid once"), GameMode->GetState().Materials, BeforeMany + 256);

	const int32 BeforeReset = GameMode->GetState().Materials;
	Crowd->SpawnPickupAt(FVector2D(300, 0), 6);
	Expire();
	Crowd->ClearAll();
	Crowd->ClearCompletedWave();
	TestEqual(TEXT("reset discards expired wave materials"), GameMode->GetState().Materials, BeforeReset);

	// A finished run must never obtain a successful-wave reward.
	Crowd->SpawnPickupAt(FVector2D(300, 0), 8);
	Expire();
	const_cast<FWS2RunState&>(GameMode->GetState()).Outcome = EWS2RunOutcome::Defeat;
	Crowd->ClearCompletedWave();
	TestEqual(TEXT("defeat does not pay expired materials"), GameMode->GetState().Materials, BeforeReset);
	const_cast<FWS2RunState&>(GameMode->GetState()).Outcome = EWS2RunOutcome::InProgress;

	// A large outstanding sum cannot wrap the existing int32 shared bank.
	GameMode->AddMaterials(MAX_int32 - 2 - GameMode->GetState().Materials);
	FirstController->RecordMaterialPickup(MAX_int32 - 1 - FirstController->RecordMaterialPickup(0));
	Crowd->SpawnPickupAt(FVector2D(300, 0), MAX_int32);
	Crowd->SpawnPickupAt(FVector2D(300, 0), MAX_int32);
	Expire();
	Crowd->SpawnPickupAt(FVector2D(300, 0), MAX_int32);
	Crowd->ClearCompletedWave();
	TestEqual(TEXT("large payout saturates instead of overflowing"), GameMode->GetState().Materials, MAX_int32);
	TestEqual(TEXT("player receipt saturates instead of overflowing"), FirstController->RecordMaterialPickup(0), MAX_int32);
	Crowd->SpawnPickupAt(FVector2D(10, 0), 12);
	Crowd->UpdatePickups(0.05f);
	TestEqual(TEXT("contact pickup cannot overflow a full shared bank"), GameMode->GetState().Materials, MAX_int32);
	TestEqual(TEXT("contact pickup cannot overflow a full player receipt"), FirstController->RecordMaterialPickup(0), MAX_int32);
	TestEqual(TEXT("no XP from large payout"), GameMode->GetState().Xp, Xp);

	Crowd->SpawnPickupAt(FVector2D(300, 0), 1);
	Expire();
	const TWeakObjectPtr<AWS2GameMode> FreedGameMode(GameMode);
	const TWeakObjectPtr<AWS2Crowd> SurvivingCrowd(Crowd);
	if (!TestTrue(TEXT("game mode destruction was accepted"), GameMode->Destroy()))
	{
		World->DestroyWorld(false);
		return false;
	}
	GameMode = nullptr;
	CollectGarbage(RF_NoFlags, true);
	TestNull(TEXT("destroyed game mode has actually been reclaimed"), FreedGameMode.GetEvenIfUnreachable());
	Crowd = SurvivingCrowd.Get();
	if (!TestNotNull(TEXT("crowd survives GC in rooted test world"), Crowd))
	{
		World->DestroyWorld(false);
		return false;
	}
	Crowd->ClearCompletedWave(); // A pending reward must not dereference a freed game mode.
	World->DestroyWorld(false);
	return true;
}

#endif
