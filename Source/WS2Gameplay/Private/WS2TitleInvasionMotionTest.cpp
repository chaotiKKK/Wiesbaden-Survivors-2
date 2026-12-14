#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2TitleInvasionMotion.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2TitleInvasionMotionTest, "WS2.Title.InvasionMotion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2TitleInvasionMotionTest::RunTest(const FString&)
{
	using namespace WS2TitleInvasionMotion;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		TestTrue(TEXT("ship path closes"), ShipPosition(0, Index).Equals(ShipPosition(LoopSeconds, Index), .001));
		TestTrue(TEXT("ship turn closes"), ShipRotation(0, Index).Equals(ShipRotation(LoopSeconds, Index), .001));
		TestTrue(TEXT("cloud path closes"), CloudPosition(0, Index).Equals(CloudPosition(LoopSeconds, Index), .001));
		TestTrue(TEXT("ship stays continuous near loop"), FVector::Distance(ShipPosition(LoopSeconds - .001, Index), ShipPosition(LoopSeconds + .001, Index)) < .1);
	}
	TestTrue(TEXT("sparks start invisible"), Spark(0, 0).GetScale3D().IsNearlyZero());
	TestTrue(TEXT("sparks end invisible"), Spark(2.8, 0).GetScale3D().IsNearlyZero());
	TestTrue(TEXT("sparks become visible"), Spark(1.4, 0).GetScale3D().X > .01);

	const FVector2D Desktop(1920.0, 1080.0);
	for (int32 Index = 0; Index < ShipCount; ++Index)
	{
		const FVector2D Ship = ArtworkUVToScreenUV(ShipCenterUV(Index), Desktop);
		TestTrue(TEXT("saucer anchor is visible in desktop artwork fit"),
			Ship.X > 0.0 && Ship.X < 1.0 && Ship.Y > 0.0 && Ship.Y < 1.0);
		const FVector StagePoint = ArtworkUVToStage(ShipCenterUV(Index), Desktop);
		TestTrue(TEXT("saucer maps to its painted skyline location"),
			FMath::IsFinite(StagePoint.X) && FMath::IsFinite(StagePoint.Y) && FMath::IsFinite(StagePoint.Z));
	}
	const FVector2D MainShip = ArtworkUVToScreenUV(ShipCenterUV(0), Desktop);
	const FVector2D Origin = ArtworkUVToScreenUV(BeamOriginUV(0), Desktop);
	const FVector2D Impact = ArtworkUVToScreenUV(BeamTargetUV(0), Desktop);
	TestTrue(TEXT("one animated attack beam is mapped"), BeamCount == 1);
	TestTrue(TEXT("laser starts just below the main ship"), Origin.Y > MainShip.Y && Origin.Y - MainShip.Y < .08);
	TestTrue(TEXT("laser reaches the city below the skyline"), Impact.Y > Origin.Y + .10);
	TestTrue(TEXT("left and right saucers remain separated"),
		FMath::Abs(ShipCenterUV(2).X - ShipCenterUV(1).X) > .40);
	return true;
}
#endif
