#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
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
#endif
