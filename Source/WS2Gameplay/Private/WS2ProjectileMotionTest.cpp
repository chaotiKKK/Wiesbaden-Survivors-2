#include "WS2SnapshotMotion.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ProjectileMotionTest, "WS2.Combat.ProjectileMotion.Interpolation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ProjectileMotionTest::RunTest(const FString& Parameters)
{
	using namespace WS2SnapshotMotion;
	const FPose From{FVector(10.0, -20.0, 40.0), 350.0};
	const FPose To{FVector(40.0, 10.0, 28.0), 10.0};

	const FPose Halfway = Interpolate(From, To, 0.5);
	TestTrue(TEXT("All three visual axes move between samples"),
		Halfway.Position.Equals(FVector(25.0, -5.0, 34.0)));
	TestTrue(TEXT("The angle takes the short route across zero"),
		FMath::IsNearlyZero(FMath::UnwindDegrees(Halfway.Heading)));
	TestTrue(TEXT("The first pose preserves the previously drawn point"),
		Interpolate(From, To, 0.0).Position.Equals(From.Position));
	TestTrue(TEXT("The last pose holds the authoritative position"),
		Interpolate(From, To, 1.0).Position.Equals(To.Position));
	TestTrue(TEXT("A stalled connection settles instead of extrapolating"),
		FMath::IsNearlyEqual(Progress(0.9, BlendDuration(2.0, 3.0)), 1.0));
	TestTrue(TEXT("A delayed snapshot still blends over at most 50 milliseconds"),
		FMath::IsNearlyEqual(BlendDuration(2.0, 3.0), 0.05));
	TestTrue(TEXT("A shorter confirmed server step uses its actual duration"),
		FMath::IsNearlyEqual(BlendDuration(2.0, 2.03), 0.03));
	TestTrue(TEXT("A duplicate or initial snapshot is shown immediately"),
		FMath::IsNearlyEqual(Progress(0.0, BlendDuration(2.0, 2.0)), 1.0)
		&& FMath::IsNearlyEqual(Progress(0.0, BlendDuration(0.0, 2.0)), 1.0));
	return true;
}

#endif
