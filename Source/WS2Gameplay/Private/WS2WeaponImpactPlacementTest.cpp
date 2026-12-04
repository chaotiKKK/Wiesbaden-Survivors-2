#include "WS2WeaponImpactPlacement.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WeaponImpactPlacementTest, "WS2.Combat.ImpactSprite.Clearance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WeaponImpactPlacementTest::RunTest(const FString& Parameters)
{
	using namespace WS2WeaponImpactPlacement;
	const FBox2D View(FVector2D(0.0, 0.0), FVector2D(1280.0, 720.0));
	const FBox2D Marker(FVector2D(638.0, 350.0), FVector2D(648.0, 370.0));
	const FBox2D Clear(FVector2D(620.0, 340.0), FVector2D(630.0, 360.0));
	const FVector2D Forward(1.0, 0.0);
	const auto Accept = [](const FVector2D&) { return true; };

	const auto Unobstructed = FindOffset(Clear, View, MakeArrayView(&Marker, 1), Forward, 1.0, Accept);
	TestTrue(TEXT("No visual change at an unoccupied impact"), Unobstructed.IsSet() && Unobstructed.GetValue().IsZero());
	const auto Moved = FindOffset(Marker, View, MakeArrayView(&Marker, 1), Forward, 1.0, Accept);
	TestTrue(TEXT("An overlapping splash clears the marker within 24 pixels in its travel direction"),
		Moved.IsSet() && Moved.GetValue().X > 10.0 && Moved.GetValue().Size() <= 24.0
		&& !Intersects(FBox2D(Marker.Min + Moved.GetValue(), Marker.Max + Moved.GetValue()), MakeArrayView(&Marker, 1)));

	const auto Corrected = FindOffset(Marker, View, MakeArrayView(&Marker, 1), Forward, 1.0,
		[](const FVector2D& Offset) { return Offset.X < 0.0; });
	TestTrue(TEXT("A failed corrected projection tries the next position"),
		Corrected.IsSet() && Corrected.GetValue().X < 0.0);
	TestFalse(TEXT("The search yields to the compact fallback when all positions are occupied"),
		FindOffset(Marker, View, MakeArrayView(&View, 1), Forward, 1.0, Accept).IsSet());
	const FBox2D NearEdge(FVector2D(1250.0, 340.0), FVector2D(1270.0, 360.0));
	const FBox2D Cropped(FVector2D(1268.0, 340.0), FVector2D(1288.0, 360.0));
	TestFalse(TEXT("Moving a fully visible sprite cannot clip it"), KeepsVisibleArea(NearEdge, Cropped, View));
	TestTrue(TEXT("A sprite already at the edge can move into view"), KeepsVisibleArea(Cropped, NearEdge, View));
	return true;
}

#endif
