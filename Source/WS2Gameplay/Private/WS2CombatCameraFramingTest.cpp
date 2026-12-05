#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2CombatCameraFraming.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CombatCameraFramingTest, "WS2.Combat.Camera.ThreatFraming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CombatCameraFramingTest::RunTest(const FString& Parameters)
{
	using namespace WS2::CombatFraming;
	const FVector2D WarmDamm(1950.0, 1450.0);
	const double Wide = Height(WarmDamm, 0, 0.0, true);
	const double Close = Height(WarmDamm, 0, 0.0);
	const double Pressure = Height(WarmDamm, 70, 0.0);
	TestTrue(TEXT("early framing enlarges the hero by at least 20 percent"), Wide / Close >= 1.2);
	TestTrue(TEXT("growing waves widen the view smoothly within the original dense framing"),
		Close < Pressure && Pressure < Height(WarmDamm, 150, 0.0));
	TestEqual(TEXT("dense waves retain the full tactical view"), Height(WarmDamm, 300, 0.0), Height(WarmDamm, 300, 0.0, true));
	TestEqual(TEXT("boss framing retains the old base even in a quiet arena"), Height(WarmDamm, 0, 1.0), Wide);

	const FVector Forward = FRotator(-GameplayPitch, 0.0, 0.0).Vector();
	const double HalfTan = VerticalHalfTangent();
	const FFrameReach Desktop = GroundReach(FVector2D(HalfTan, HalfTan * ReferenceAspect), Close, 0.0, Forward);
	const FFrameReach Ultrawide = GroundReach(FVector2D(HalfTan, HalfTan * SpawnEstimateAspect), Close, 0.0, Forward);
	TestTrue(TEXT("camera tilt projects a longer far side and a positive near side"), Desktop.X.Positive > Desktop.X.Negative && Desktop.X.Negative > 0.0);
	TestEqual(TEXT("ultrawide preserves vertical scale"), Ultrawide.X.Positive, Desktop.X.Positive);
	TestTrue(TEXT("ultrawide extends both lateral limits"), Ultrawide.Y.EdgePositive > Desktop.Y.EdgePositive);
	const FVector2D Forecast = EstimatedHalfView(WarmDamm, 25, false);
	TestTrue(TEXT("spawn visibility covers the far upper corner on a wide viewport"),
		Forecast.X >= Ultrawide.X.Positive && Forecast.Y >= Ultrawide.Y.EdgePositive);
	TestTrue(TEXT("maximum combat framing never shrinks the spawn estimate"),
		EstimatedHalfView(WarmDamm, 300, false).SizeSquared() > Forecast.SizeSquared());
	return true;
}
#endif
