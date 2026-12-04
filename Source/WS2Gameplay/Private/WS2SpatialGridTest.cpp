#include "WS2Math.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SpatialGridTest, "WS2.Combat.SpatialGrid.OrderAndReset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SpatialGridTest::RunTest(const FString& Parameters)
{
	FWS2SpatialGrid Grid;
	Grid.Insert(7, FVector2D(1.0, 1.0));
	Grid.Insert(80, FVector2D(-1.0, 1.0));
	Grid.Insert(60, FVector2D(-1.0, -1.0));
	for (int32 Index = 10; Index < 21; ++Index)
	{
		Grid.Insert(Index, FVector2D(1.0, 1.0));
	}

	TArray<int32> Candidates;
	const TArray<int32> Expected = { 60, 80, 7, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20 };
	Grid.Query(FVector2D::ZeroVector, 2.f, Candidates);
	TestTrue(TEXT("Queries keep coordinate order and insertion order through dense cells"), Candidates == Expected);

	Grid.Reset();
	Grid.Query(FVector2D::ZeroVector, 2.f, Candidates);
	TestTrue(TEXT("A reset removes the old occupants and clears a reused result"), Candidates.IsEmpty());

	Grid.Insert(42, FVector2D(-1.0, -1.0));
	Grid.Query(FVector2D::ZeroVector, 2.f, Candidates);
	TestTrue(TEXT("A recycled cell contains only its new occupant"), Candidates.Num() == 1 && Candidates[0] == 42);
	return true;
}

#endif
