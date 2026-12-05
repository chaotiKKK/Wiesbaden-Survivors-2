#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2WaveSpawnPlacementPolicy.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WaveSpawnPlacementTest, "WS2.Combat.Spawn.EstimatedView",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WaveSpawnPlacementTest::RunTest(const FString& Parameters)
{
	using WS2::SpawnPlacement::OutsideEstimatedView;
	const FVector2D View(450.0, 900.0);
	const FVector2D First(0.0, 0.0);
	const FVector2D Second(700.0, 0.0);
	TestFalse(TEXT("inside frame is not outside"), OutsideEstimatedView(FVector2D(0.0, 0.0), First, View, 40.0));
	TestFalse(TEXT("edge margin protects a visible large enemy"), OutsideEstimatedView(FVector2D(470.0, 0.0), First, View, 40.0));
	TestTrue(TEXT("past vertical edge is outside"), OutsideEstimatedView(FVector2D(500.0, 0.0), First, View, 40.0));
	TestTrue(TEXT("past horizontal edge is outside"), OutsideEstimatedView(FVector2D(0.0, 950.0), First, View, 40.0));
	const FVector2D Between(500.0, 0.0);
	TestTrue(TEXT("between players is outside first view"), OutsideEstimatedView(Between, First, View, 40.0));
	TestFalse(TEXT("between players remains inside second view"), OutsideEstimatedView(Between, Second, View, 40.0));
	TestTrue(TEXT("all-offscreen candidate wins over closer visible candidate"),
		WS2::SpawnPlacement::VisibilityPenalty(0) + 600.0 < WS2::SpawnPlacement::VisibilityPenalty(1));
	TestTrue(TEXT("visible fallbacks still receive finite scores"),
		WS2::SpawnPlacement::VisibilityPenalty(2) < TNumericLimits<double>::Max());
	return true;
}
#endif
