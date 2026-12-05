#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/World.h"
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

#endif
