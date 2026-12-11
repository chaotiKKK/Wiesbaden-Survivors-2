#include "WS2CameraImpactFilter.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CameraImpactFilterTest, "WS2.Combat.CameraImpact.LocalHitFilter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CameraImpactFilterTest::RunTest(const FString& Parameters)
{
	using namespace WS2CameraImpact;
	// Shared impacts (no shooter) shake every client.
	TestTrue(TEXT("shared impact applies to client 1"), ShouldApply(-1, 1));
	TestTrue(TEXT("shared impact applies to client 2"), ShouldApply(-1, 2));
	// Targeted impact shakes only the shooter.
	TestTrue(TEXT("targeted impact applies to the shooter"), ShouldApply(7, 7));
	TestFalse(TEXT("targeted impact skips a different client"), ShouldApply(7, 9));
	TestFalse(TEXT("targeted impact skips an unknown client"), ShouldApply(7, -1));
	return true;
}

#endif
