#include "WS2ProjectileCover.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ProjectileCoverTest, "WS2.Combat.ProjectileCover.SweptContact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ProjectileCoverTest::RunTest(const FString& Parameters)
{
	using namespace WS2ProjectileCover;
	AWS2Arena::FBlock Thin;
	Thin.Min = FVector2D(40.0, -8.0);
	Thin.Max = FVector2D(40.5, 8.0);
	AWS2Arena::FBlock Far = Thin;
	Far.Min.X += 30.0;
	Far.Max.X += 30.0;
	const AWS2Arena::FBlock Blocks[] = {Far, Thin, Thin};
	FHit Hit;

	TestTrue(TEXT("A fast shot crosses the entire thin wall during one step"),
		FirstContact(FVector2D::ZeroVector, FVector2D(100.0, 0.0), 2.0, Blocks, Hit));
	TestEqual(TEXT("Nearest block wins and insertion order breaks ties"), Hit.BlockIndex, 1);
	TestTrue(TEXT("Time is measured at the radius-expanded face"), FMath::IsNearlyEqual(Hit.Time, 0.38, 1e-10));
	TestTrue(TEXT("Face normal points against the incoming shot"), Hit.Normal.Equals(FVector2D(-1.0, 0.0)));
	TestTrue(TEXT("Visible impact lies on solid cover"), Hit.Point.Equals(FVector2D(40.0, 0.0)));

	const TConstArrayView<AWS2Arena::FBlock> OneBlock(Blocks + 1, 1);
	TestTrue(TEXT("An inward sweep reaching the first face exactly at its endpoint contacts the wall"),
		FirstContact(FVector2D::ZeroVector, FVector2D(38.0, 0.0), 2.0, OneBlock, Hit));
	TestEqual(TEXT("Endpoint contact has normalized time one"), Hit.Time, 1.0);
	TestFalse(TEXT("Parallel travel along a padded face can graze past it"),
		FirstContact(FVector2D(0.0, 10.0), FVector2D(100.0, 10.0), 2.0, OneBlock, Hit));
	TestFalse(TEXT("A path touching only one corner can pass"),
		FirstContact(FVector2D(28.0, 0.0), FVector2D(48.0, 20.0), 2.0, OneBlock, Hit));
	TestFalse(TEXT("A miss clears previous contact output"), Hit.BlockIndex != INDEX_NONE);

	TestFalse(TEXT("A shot starting in radius padding can leave the wall"),
		FirstContact(FVector2D(39.0, 0.0), FVector2D(0.0, 0.0), 2.0, OneBlock, Hit));
	TestFalse(TEXT("Tangential travel in radius padding can leave the wall at its corner"),
		FirstContact(FVector2D(39.0, 0.0), FVector2D(39.0, 30.0), 2.0, OneBlock, Hit));
	TestTrue(TEXT("A muzzle pointing farther into its starting wall contacts immediately"),
		FirstContact(FVector2D(39.0, 0.0), FVector2D(80.0, 0.0), 2.0, OneBlock, Hit));
	TestEqual(TEXT("An inward starting overlap contacts at time zero"), Hit.Time, 0.0);
	TestTrue(TEXT("The starting overlap still has an impact on the solid face"), Hit.Point.Equals(FVector2D(40.0, 0.0)));
	TestFalse(TEXT("A shot that starts right on a face and moves out can leave"),
		FirstContact(FVector2D(38.0, 0.0), FVector2D(0.0, 0.0), 2.0, OneBlock, Hit));

	AWS2Arena::FBlock Moving = Thin;
	Moving.MovingWall = 0;
	Moving.Min.X += 15.0;
	Moving.Max.X += 15.0;
	const TConstArrayView<AWS2Arena::FBlock> CurrentWall(&Moving, 1);
	TestTrue(TEXT("A sweep in the opposite direction contacts a moved wall"),
		FirstContact(FVector2D(100.0, 0.0), FVector2D::ZeroVector, 2.0, CurrentWall, Hit));
	TestTrue(TEXT("Contact reflects live moving-wall bounds and the far face"),
		FMath::IsNearlyEqual(Hit.Time, 0.425, 1e-10) &&
		Hit.Normal.Equals(FVector2D(1.0, 0.0)) && Hit.Point.Equals(FVector2D(55.5, 0.0)));
	return true;
}

#endif
