#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2TitleAlpha.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2TitleAlphaTest, "WS2.Title.AlphaFeather",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2TitleAlphaTest::RunTest(const FString&)
{
	// Border is fully transparent, interior fully opaque, ramp is monotonic.
	TestTrue(TEXT("origin corner transparent"), WS2TitleAlpha::FeatherOpacity(0.0, 0.0) == 0.0f);
	TestTrue(TEXT("left edge transparent"), WS2TitleAlpha::FeatherOpacity(0.0, 0.5) == 0.0f);
	TestTrue(TEXT("right edge transparent"), WS2TitleAlpha::FeatherOpacity(1.0, 0.5) == 0.0f);
	TestTrue(TEXT("top edge transparent"), WS2TitleAlpha::FeatherOpacity(0.5, 0.0) == 0.0f);
	TestTrue(TEXT("bottom edge transparent"), WS2TitleAlpha::FeatherOpacity(0.5, 1.0) == 0.0f);
	TestTrue(TEXT("centre opaque"), WS2TitleAlpha::FeatherOpacity(0.5, 0.5) == 1.0f);
	TestTrue(TEXT("beyond feather opaque"), WS2TitleAlpha::FeatherOpacity(0.10, 0.5) == 1.0f);
	TestTrue(TEXT("half feather half opacity"), WS2TitleAlpha::FeatherOpacity(WS2TitleAlpha::Feather * 0.5, 0.5) == 0.5f);
	float Previous = -1.f;
	for (int32 Step = 0; Step <= 9; ++Step)
	{
		const float Value = WS2TitleAlpha::FeatherOpacity(Step * 0.005, 0.5);
		TestTrue(TEXT("feather ramp monotonic"), Value >= Previous);
		Previous = Value;
	}
	// Genuinely transparent pixels stay transparent everywhere, including the
	// centre - this is what removes the rectangle. Opaque pixels stay opaque
	// in the interior and fade out at the border.
	TestTrue(TEXT("transparent stays transparent in centre"), WS2TitleAlpha::FeatheredAlpha(0.0f, 0.5, 0.5) == 0.0f);
	TestTrue(TEXT("transparent stays transparent"), WS2TitleAlpha::FeatheredAlpha(0.0f, 0.5, 0.5) == 0.0f);
	TestTrue(TEXT("opaque at border fades to transparent"), WS2TitleAlpha::FeatheredAlpha(0.9f, 0.0, 0.0) == 0.0f);
	TestTrue(TEXT("opaque in centre stays opaque"), WS2TitleAlpha::FeatheredAlpha(0.9f, 0.5, 0.5) == 0.9f);
	TestTrue(TEXT("half feather halves opaque pixel"), FMath::IsNearlyEqual(WS2TitleAlpha::FeatheredAlpha(0.8f, WS2TitleAlpha::Feather * 0.5, 0.5), 0.4f));
	return true;
}
#endif
