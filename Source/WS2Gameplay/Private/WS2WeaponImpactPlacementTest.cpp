#include "WS2WeaponImpactPlacement.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WS2HitMarkerPlacement.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2NormalHitGlyphTest, "WS2.Combat.ImpactSprite.DirectionalNormalMarker",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2NormalHitGlyphTest::RunTest(const FString& Parameters)
{
	using namespace WS2HitMarkerPlacement;
	const uint8 Right = EncodeHeading(FVector2D(1.0, 0.0));
	const uint8 Left = EncodeHeading(FVector2D(-1.0, 0.0));
	TestTrue(TEXT("East and west survive quantization with a distinct directionless code"),
		Right != 0 && Left != 0 && Right != Left && EncodeHeading(FVector2D::ZeroVector) == 0);

	const FNormalMarker RightHit = NormalMarker(Right, 20.0, 1.f);
	const FNormalMarker LeftHit = NormalMarker(Left, 20.0, 1.f);
	TestTrue(TEXT("A rightward strike has a forward tip and two trailing, separated arms"),
		RightHit.Tip.X > 5.0 && RightHit.Left.X < -5.0 && RightHit.Right.X < -5.0
		&& RightHit.Left.Y * RightHit.Right.Y < 0.0);
	TestTrue(TEXT("Reversing the strike mirrors the cue around its contact anchor"),
		LeftHit.Tip.Equals(-RightHit.Tip, 0.25)
		&& LeftHit.Left.Equals(-RightHit.Left, 0.25)
		&& LeftHit.Right.Equals(-RightHit.Right, 0.25));
	const FNormalMarker Settled = NormalMarker(Right, 20.0, 0.1f);
	TestTrue(TEXT("The impact opens before it settles while retaining a readable tail"),
		FVector2D::Distance(RightHit.Left, RightHit.Right) > FVector2D::Distance(Settled.Left, Settled.Right)
		&& FVector2D::Distance(Settled.Left, Settled.Right) >= 10.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ProjectileImpactContactTest, "WS2.Combat.ImpactSprite.ProjectileContact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ProjectileImpactContactTest::RunTest(const FString& Parameters)
{
	using namespace WS2WeaponImpactPlacement;
	const FVector2D Center(100.0, 60.0);
	const FVector2D Flight(1.0, 0.0);
	const FContact Glance = ProjectileContact(Center, 20.0, Center + FVector2D(-15.0, 20.0), Flight);
	TestTrue(TEXT("A glancing strike marks the entered side of the enemy collider"),
		Glance.Point.Equals(Center + FVector2D(-12.0, 16.0), 0.001));
	TestTrue(TEXT("A glancing block ricochets off the surface normal"),
		Glance.Ricochet.Equals(FVector2D(0.28, 0.96), 0.001));
	const FContact Direct = ProjectileContact(Center, 20.0, Center + FVector2D(-25.0, 0.0), Flight);
	TestTrue(TEXT("A square block returns to the shooter"), Direct.Ricochet.Equals(-Flight));
	const FContact Overlap = ProjectileContact(Center, 20.0, Center + FVector2D(10.0, 0.0), Flight);
	TestTrue(TEXT("A projectile starting on the far side still draws an entering face"),
		Overlap.Point.Equals(Center - FVector2D(20.0, 0.0)) && Overlap.Ricochet.Equals(-Flight));
	return true;
}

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
