#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MovementStepTest, "WS2.Movement.HitchSafety",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MovementStepTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World)) { return false; }
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	if (!TestNotNull(TEXT("pawn"), Pawn) || !TestNotNull(TEXT("arena"), Arena))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Eight 50 ms frames are the reference for the same time in one long frame.
	const FVector2D Start = Pawn->GetPos2D();
	const FVector2D Forward(0.0, 1.0);
	for (int32 Index = 0; Index < 8; ++Index)
	{
		Pawn->ApplyMovementStep(0.05f, Forward);
	}
	const double SmoothDistance = (Pawn->GetPos2D() - Start).Size();

	Pawn->SetActorLocation(FVector(Start.X, Start.Y, 42.f));
	Pawn->ApplyMovementStep(0.4f, Forward);
	const double HitchDistance = (Pawn->GetPos2D() - Start).Size();

	TestTrue(TEXT("one 400 ms hitch covers the same ground as eight 50 ms frames"),
		FMath::Abs(HitchDistance - SmoothDistance) <= 1.0);
	TestTrue(TEXT("the hitch still moves the player"), HitchDistance > 100.0);

	// The same hitch at the wall must stay inside the arena.
	const float RightEdge = static_cast<float>(Arena->GetExtent().X * 0.5 - 70.0 - Pawn->GetRadius());
	Pawn->SetActorLocation(FVector(RightEdge, 0.0, 42.0));
	Pawn->ApplyMovementStep(0.4f, FVector2D(1.0, 0.0));
	const double Limit = Arena->GetExtent().X * 0.5 - Pawn->GetRadius() + 1.0;
	TestTrue(TEXT("a long frame cannot tunnel through the wall"), FMath::Abs(Pawn->GetPos2D().X) <= Limit);

	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2PlayerEnemyBlockTest, "WS2.Movement.EnemyBlock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2PlayerEnemyBlockTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World)) { return false; }
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	WS2::FDatabase& Database = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Walker = Database.EnsureLoaded() ? Database.FindEnemy(TEXT("walker")) : nullptr;
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd) ||
		!TestNotNull(TEXT("pawn"), Pawn) || !TestNotNull(TEXT("walker"), Walker))
	{
		World->DestroyWorld(false);
		return false;
	}

	Crowd->Init(Arena, Pawn, nullptr);
	const FVector2D StartWorld = Pawn->GetPos2D();
	const FVector2D StartArena = Arena->WorldToArena(StartWorld);
	const FVector2D EnemyArena = StartArena + FVector2D(200.0, 0.0);
	const int32 Slot = Crowd->SpawnEnemy(*Walker, EnemyArena, false, true);
	if (!TestTrue(TEXT("enemy spawned"), Crowd->GetEnemies().IsValidIndex(Slot)))
	{
		World->DestroyWorld(false);
		return false;
	}
	const FVector2D EnemyBefore = Crowd->GetEnemies()[Slot].Pos;
	const FVector2D TowardEnemy = (Arena->ArenaToWorld(EnemyArena) - StartWorld).GetSafeNormal();
	for (int32 Step = 0; Step < 20; ++Step)
	{
		Pawn->ApplyMovementStep(0.05f, TowardEnemy);
	}
	const FVector2D PlayerArena = Arena->WorldToArena(Pawn->GetPos2D());
	const float Contact = Walker->Radius + Pawn->GetRadius();
	TestTrue(TEXT("the player stops at the enemy instead of walking through"),
		FVector2D::Distance(PlayerArena, EnemyBefore) >= Contact - 0.5f);
	TestTrue(TEXT("the player still moves up to the enemy"),
		FVector2D::Distance(StartArena, PlayerArena) > 100.f);
	TestTrue(TEXT("walking into an enemy does not move the enemy"),
		FVector2D::Distance(Crowd->GetEnemies()[Slot].Pos, EnemyBefore) <= 0.01f);

	Pawn->SetActorLocation(FVector(StartWorld.X, StartWorld.Y, 42.f));
	const FVector2D Side = FVector2D(-TowardEnemy.Y, TowardEnemy.X);
	const FVector2D Diagonal = (TowardEnemy + Side * 0.6f).GetSafeNormal();
	for (int32 Step = 0; Step < 20; ++Step)
	{
		Pawn->ApplyMovementStep(0.05f, Diagonal);
	}
	const FVector2D SlideArena = Arena->WorldToArena(Pawn->GetPos2D());
	TestTrue(TEXT("the player slides around an enemy"),
		FVector2D::DotProduct(SlideArena - StartArena, Side) > 20.f);
	TestTrue(TEXT("sliding around an enemy does not move the enemy"),
		FVector2D::Distance(Crowd->GetEnemies()[Slot].Pos, EnemyBefore) <= 0.01f);

	// Regression: the live crowd update must not line up or shove stationary
	// enemies around the player. Before this fix the Kessel lanes moved even
	// speed-zero bodies left and right of the player every frame.
	Pawn->SetActorLocation(FVector(StartWorld.X, StartWorld.Y, 42.f));
	TArray<int32> RingSlots;
	RingSlots.Add(Slot);
	const float RingAngles[] = { 60.f, 120.f, 180.f, 240.f, 300.f };
	for (const float AngleDegrees : RingAngles)
	{
		const float Angle = FMath::DegreesToRadians(AngleDegrees);
		const FVector2D RingPos = StartArena + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * 200.f;
		const int32 RingSlot = Crowd->SpawnEnemy(*Walker, RingPos, false, true);
		if (TestTrue(TEXT("ring enemy spawned"), Crowd->GetEnemies().IsValidIndex(RingSlot)))
		{
			RingSlots.Add(RingSlot);
		}
	}
	TArray<FVector2D> BeforePositions;
	for (const int32 RingSlot : RingSlots)
	{
		Crowd->Enemies[RingSlot].Speed = 0.f;
		BeforePositions.Add(Crowd->Enemies[RingSlot].Pos);
	}
	for (int32 Step = 0; Step < 20; ++Step)
	{
		Pawn->ApplyMovementStep(0.05f, TowardEnemy);
		Crowd->Tick(0.05f);
	}
	float MaxEnemyMove = 0.f;
	float MaxSideMove = 0.f;
	for (int32 Index = 0; Index < RingSlots.Num(); ++Index)
	{
		const FVector2D Delta = Crowd->Enemies[RingSlots[Index]].Pos - BeforePositions[Index];
		MaxEnemyMove = FMath::Max(MaxEnemyMove, static_cast<float>(Delta.Size()));
		MaxSideMove = FMath::Max(MaxSideMove, FMath::Abs(Delta.Y));
	}
	TestTrue(TEXT("the live crowd update does not move or line up stationary enemies"), MaxEnemyMove <= 0.01f);
	TestTrue(TEXT("no enemy slips sideways left or right of the player"), MaxSideMove <= 0.01f);
	const FVector2D BlockedPlayerArena = Arena->WorldToArena(Pawn->GetPos2D());
	TestTrue(TEXT("the player still stops at the enemy contact"),
		FVector2D::Distance(BlockedPlayerArena, BeforePositions[0]) >= Contact - 0.5f);

	World->DestroyWorld(false);
	return true;
}
#endif
