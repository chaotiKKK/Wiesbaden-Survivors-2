#include "WS2SnapshotMotion.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ProjectileMotionTest, "WS2.Combat.ProjectileMotion.Interpolation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ProjectileMotionTest::RunTest(const FString& Parameters)
{
	using namespace WS2SnapshotMotion;
	const FPose From{FVector(10.0, -20.0, 40.0), 350.0, 21.0};
	const FPose To{FVector(40.0, 10.0, 28.0), 10.0, -13.0};

	const FPose Halfway = Interpolate(From, To, 0.5);
	TestTrue(TEXT("All three visual axes move between samples"),
		Halfway.Position.Equals(FVector(25.0, -5.0, 34.0)));
	TestTrue(TEXT("The angle takes the short route across zero"),
		FMath::IsNearlyZero(FMath::UnwindDegrees(Halfway.Heading)));
	TestTrue(TEXT("Ballistic pitch blends from ascent to descent"), FMath::IsNearlyEqual(Halfway.Pitch, 4.0));
	TestTrue(TEXT("A settled sample keeps its pitch with no movement delta"),
		FMath::IsNearlyEqual(Interpolate(To, To, 1.0).Pitch, -13.0));
	TestTrue(TEXT("The first pose preserves the previously drawn point"),
		Interpolate(From, To, 0.0).Position.Equals(From.Position));
	TestTrue(TEXT("The last pose holds the authoritative position"),
		Interpolate(From, To, 1.0).Position.Equals(To.Position));
	TestTrue(TEXT("A stalled connection settles instead of extrapolating"),
		FMath::IsNearlyEqual(Progress(0.9, BlendDuration(2.0, 3.0, 5.0, 6.0)), 1.0));
	TestTrue(TEXT("A delayed projectile snapshot settles within 100 milliseconds"),
		FMath::IsNearlyEqual(BlendDuration(2.0, 3.0, 5.0, 6.0), 0.10));
	const double WlanDuration = BlendDuration(2.0, 2.065, 5.0, 5.07);
	const FPose WlanPose = Interpolate(From, To, Progress(0.064, WlanDuration));
	TestTrue(TEXT("A projectile still moves in height and pitch between ordinary WLAN updates"),
		WlanPose.Position.Z > To.Position.Z && WlanPose.Pitch > To.Pitch);
	TestTrue(TEXT("A duplicate or initial snapshot is shown immediately"),
		FMath::IsNearlyEqual(Progress(0.0, BlendDuration(2.0, 2.0, 5.0, 5.06)), 1.0)
		&& FMath::IsNearlyEqual(Progress(0.0, BlendDuration(0.0, 2.0, 0.0, 5.06)), 1.0));
	return true;
}

#endif
