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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CombatCameraPlayerCenteredCloserTest, "WS2.Combat.Camera.PlayerCenteredCloser",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CombatCameraPlayerCenteredCloserTest::RunTest(const FString& Parameters)
{
	using namespace WS2::CombatFraming;
	TestTrue(TEXT("previous framing scale matches 1.1.43"),
		FMath::IsNearlyEqual(PreviousCameraDistanceScale, 0.90, 1e-12));
	TestTrue(TEXT("camera is 20 percent closer than the previous framing"),
		FMath::IsNearlyEqual(CameraCloserScale, 0.80, 1e-12));
	TestTrue(TEXT("new distance scale is 0.72"),
		FMath::IsNearlyEqual(CameraDistanceScale, 0.72, 1e-12));

	const FVector2D WarmDamm(1950.0, 1450.0);
	struct FHeightCase { int32 Alive; double BossBlend; bool bLegacy; };
	const FHeightCase Cases[] = {
		{0, 0.0, false}, {0, 1.0, false}, {80, 0.0, false}, {300, 0.0, false}, {0, 0.0, true}
	};
	for (const FHeightCase& Case : Cases)
	{
		const double Previous = HeightForScale(WarmDamm, Case.Alive, Case.BossBlend, Case.bLegacy, PreviousCameraDistanceScale);
		const double Current = Height(WarmDamm, Case.Alive, Case.BossBlend, Case.bLegacy);
		TestTrue(TEXT("every camera height is exactly 20 percent closer than before"),
			FMath::IsNearlyEqual(Current, Previous * 0.80, 1e-6));
	}

	TestTrue(TEXT("closer calm top-down camera stays above the top-down proof threshold"),
		Height(WarmDamm, 0, 0.0, false) > TopDownMinHeight);

	TestTrue(TEXT("third person distance is 20 percent closer"),
		FMath::IsNearlyEqual(ThirdPersonDistance, 430.0 * 0.80, 1e-9));
	TestTrue(TEXT("third person height is 20 percent closer"),
		FMath::IsNearlyEqual(ThirdPersonHeight, 235.0 * 0.80, 1e-9));
	TestTrue(TEXT("third person aim height is 20 percent closer"),
		FMath::IsNearlyEqual(ThirdPersonAimHeight, 70.0 * 0.80, 1e-9));

	// Close bosses at 180/260/280 units ahead of the centered player must fit
	// inside the frame below the top HUD stack (including the boss warning card)
	// while the player stays centered. The anchor keeps a margin below the top
	// HUD fallback band; the camera proof checks the real mesh silhouette top.
	const FVector BossForward = FRotator(-81.0, 0.0, 0.0).Vector();
	const double BossHalfTan = VerticalHalfTangent();
	const FFrameReach BossUnitReach = GroundReach(FVector2D(BossHalfTan, BossHalfTan * ReferenceAspect), 1.0, 0.0, BossForward);
	const double BossSeparation = 320.0;
	const double BossBaseHeight = Height(WarmDamm, 0, 1.0);
	const double CloseDistances[] = { 180.0, 260.0, BossFramingCloseRange };
	for (const double CloseDistance : CloseDistances)
	{
		const double Extra = BossDollyExtra(true, CloseDistance);
		const double FrameHeight = BossDollyFrameHeight(BossBaseHeight, FVector2D(CloseDistance, 0.0),
			BossUnitReach, BossFramingSafeX, BossFramingSafeY, Extra);
		const double ScreenFraction = CloseDistance / FMath::Max(0.01, BossUnitReach.X.Positive * FrameHeight);
		const double TopFraction = 0.5 - ScreenFraction * 0.5;
		TestTrue(TEXT("close boss stays inside the frame with the boss dolly"), FrameHeight > BossBaseHeight);
		TestTrue(TEXT("close boss anchor keeps a margin below the top HUD band"),
			TopFraction >= BossHudTopSafeFraction + 0.03);
	}
	TestTrue(TEXT("boss framing dolly is separate from spawn forecasting"),
		BossDollyExtra(true, 180.0) > BossExtraHeight && BossFramingSafeX > 0.0 && BossFramingSafeX < 1.0);
	TestTrue(TEXT("far named bosses at 420 and 900 fall back to the modest pull-back"),
		FMath::IsNearlyEqual(BossDollyExtra(true, 420.0), BossExtraHeight, 1e-9)
		&& FMath::IsNearlyEqual(BossDollyExtra(true, 900.0), BossExtraHeight, 1e-9)
		&& BossDollyExtra(true, 900.0) < BossDollyExtra(true, 180.0));
	const double FarDistances[] = { 420.0, 900.0 };
	for (const double FarDistance : FarDistances)
	{
		const double Extra = BossDollyExtra(true, FarDistance);
		const double FrameHeight = BossDollyFrameHeight(BossBaseHeight, FVector2D(FarDistance, 0.0),
			BossUnitReach, BossFramingSafeX, BossFramingSafeY, Extra);
		TestTrue(TEXT("far boss leaves the frame so the HUD arrow leads the player"),
			FarDistance > BossUnitReach.X.Positive * FrameHeight);
	}
	// The fade must stay continuous so the dolly never jumps between close and far.
	double PreviousExtra = BossDollyExtra(true, 0.0);
	double PreviousHeight = BossDollyFrameHeight(BossBaseHeight, FVector2D(0.0, 0.0), BossUnitReach,
		BossFramingSafeX, BossFramingSafeY, PreviousExtra);
	for (double Distance = 2.0; Distance <= 1000.0; Distance += 2.0)
	{
		const double Extra = BossDollyExtra(true, Distance);
		const double FrameHeight = BossDollyFrameHeight(BossBaseHeight, FVector2D(Distance, 0.0), BossUnitReach,
			BossFramingSafeX, BossFramingSafeY, Extra);
		TestTrue(TEXT("boss dolly extra changes without steps"), FMath::Abs(Extra - PreviousExtra) <= 0.20);
		TestTrue(TEXT("boss dolly height changes without jumps"), FMath::Abs(FrameHeight - PreviousHeight) <= 300.0);
		PreviousExtra = Extra;
		PreviousHeight = FrameHeight;
	}
	TestTrue(TEXT("boss framing fade starts at the close range"),
		BossDollyExtra(true, BossFramingCloseRange) >= BossDollyExtra(true, BossFramingCloseRange + 1.0) &&
		BossFramingFadeRange <= 420.0);
	TestTrue(TEXT("bounty elites keep the modest pull-back"),
		FMath::IsNearlyEqual(BossDollyExtra(false, BossSeparation), EliteFramingExtraHeight, 1e-9)
		&& EliteFramingSafeX > BossFramingSafeX);
	TestTrue(TEXT("third-person wall fallback lifts above the normal third-person height"),
		ThirdPersonBlockedHeight > ThirdPersonHeight * 2.0);
	return true;
}
#endif
