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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WaveLateContactTest, "WS2.Combat.Spawn.LateContactApproach",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WaveLateContactTest::RunTest(const FString& Parameters)
{
	using WS2::SpawnPlacement::LateContactWindow;
	const auto Walker = LateContactWindow(true, 3, 92.0, 14.0, 2.481);
	TestTrue(TEXT("Tail walker gets time to approach and a chance to fight"), Walker.IsActive()
		&& FMath::IsNearlyEqual(Walker.DistanceLimit, 415.452, 0.001));
	TestTrue(TEXT("A safe short approach is reachable"), Walker.Shortfall(390.0, true) == 0.0);
	TestTrue(TEXT("The previously observed far walker has a shortfall"), Walker.Shortfall(615.649, true) > 200.0);
	TestTrue(TEXT("A blocked route is penalized even when its straight-line distance fits"),
		Walker.Shortfall(390.0, false) > Walker.Shortfall(390.0, true));

	const auto TooLate = LateContactWindow(true, 4, 58.0, 23.0, 1.0);
	TestTrue(TEXT("An impossible budget retains a near sampling band above the safe floor"),
		FMath::IsNearlyEqual(TooLate.NearSampleLimit(368.0, 640.0), 372.0, 0.001));
	TestTrue(TEXT("The slow budget adjusts only the last two groups"), !LateContactWindow(true, 11, 92.0, 14.0, 2.481).IsActive());
	TestTrue(TEXT("Fast or ranged threats use the ordinary placement"), !LateContactWindow(true, 4, 148.0, 11.0, 2.481).IsActive()
		&& !LateContactWindow(false, 4, 92.0, 14.0, 2.481).IsActive());
	return true;
}
#endif
