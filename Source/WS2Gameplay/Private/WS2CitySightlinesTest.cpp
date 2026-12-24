#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2CitySightlinesMath.h"
#include "WS2CombatCameraFraming.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CitySightlinesTest, "WS2.Arena.Sightlines.OccluderLowering",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CitySightlinesTest::RunTest(const FString& Parameters)
{
	using namespace WS2::CombatFraming;
	const FRotator ViewRotation = GameplayViewRotation();
	const FVector Camera = CameraWorldLocation(Height(FVector2D(ReferenceArenaWidth, ReferenceArenaHeight), 0, 0.0),
		ReferenceFocusZ, ViewRotation);
	const FBox Subject(FVector(-44.0, -44.0, 0.0), FVector(44.0, 44.0, 100.0));
	// A tall occluder between the isometric camera and the hero must be lowered.
	const FBox BlockingRoof(FVector(-100.0, -100.0, 120.0), FVector(100.0, 100.0, 480.0));
	TestTrue(TEXT("roof between camera and hero is detected as occluder"),
		WS2Sightlines::ObscuresSubject(BlockingRoof, Camera, Subject));
	const FBox SideRoof(FVector(360.0, 300.0, 120.0), FVector(520.0, 460.0, 480.0));
	TestFalse(TEXT("roof beside the sightline does not lower"),
		WS2Sightlines::ObscuresSubject(SideRoof, Camera, Subject));
	const FBox LowSubject(FVector(-44.0, -44.0, 700.0), FVector(44.0, 44.0, 800.0));
	TestFalse(TEXT("subject above the roof does not lower it"),
		WS2Sightlines::ObscuresSubject(BlockingRoof, Camera, LowSubject));
	const FVector LowView(0.0, 0.0, 100.0);
	TestFalse(TEXT("view below the roof does not lower it"),
		WS2Sightlines::ObscuresSubject(BlockingRoof, LowView, Subject));

	// The shared cutaway smoothly lowers the full mesh height to the cutaway
	// height, and the runtime fades in and out with the same step function.
	const double FullHeight = BlockingRoof.GetSize().Z;
	TestTrue(TEXT("closed occluder keeps its full height"),
		FMath::IsNearlyEqual(WS2Sightlines::LoweredHeight(FullHeight, 0.0, 20.0), FullHeight, 0.001));
	TestTrue(TEXT("fully open occluder lowers to the cutaway height"),
		FMath::IsNearlyEqual(WS2Sightlines::LoweredHeight(FullHeight, 1.0, 20.0), 20.0, 0.001));
	const double HalfHeight = WS2Sightlines::LoweredHeight(FullHeight, 0.5, 20.0);
	TestTrue(TEXT("half open occluder is smoothly halfway lowered"),
		HalfHeight < FullHeight && HalfHeight > 20.0 && FMath::IsNearlyEqual(HalfHeight, (FullHeight + 20.0) * 0.5, 0.001));
	const float OpenStep = WS2Sightlines::AdvanceOpen(0.f, true, 0.08f, 0.08f, 0.22f);
	TestTrue(TEXT("obscured occluder opens in 80 ms"), FMath::IsNearlyEqual(OpenStep, 1.f, 1e-5f));
	const float RestoreStep = WS2Sightlines::AdvanceOpen(OpenStep, false, 0.11f, 0.08f, 0.22f);
	TestTrue(TEXT("clear occluder restores smoothly over time"),
		RestoreStep > 0.f && RestoreStep < 1.f && FMath::IsNearlyEqual(RestoreStep, 0.5f, 1e-5f));
	TestTrue(TEXT("restored occluder reaches full height again after 220 ms"),
		FMath::IsNearlyZero(WS2Sightlines::AdvanceOpen(RestoreStep, false, 0.11f, 0.08f, 0.22f)));
	const double HalfScaleZ = HalfHeight / FullHeight;
	const double FullScaleZ = FullHeight / FullHeight;
	const double OpenScaleZ = 20.0 / FullHeight;
	TestTrue(TEXT("mesh Z scale shrinks proportionally when lowered"),
		FullScaleZ > HalfScaleZ && HalfScaleZ > OpenScaleZ && OpenScaleZ < 0.1);
	return true;
}
#endif
