#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2HudLayout.h"
#include "WS2TouchControls.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LayoutCheckTest, "WS2.UI.Layout.Viewports",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LayoutCheckTest::RunTest(const FString& Parameters)
{
	using namespace WS2HudLayout;
	const TArray<FViewportSpec>& Viewports = StandardViewports();
	TestTrue(TEXT("Layout checks cover desktop and touch viewports"), Viewports.Num() >= 6);
	for (const FViewportSpec& Spec : Viewports)
	{
		TArray<FString> Issues;
		const bool bOk = CheckViewport(Spec.Width, Spec.Height, Spec.bMobile, Spec.Name, Issues);
		TestTrue(*FString::Printf(TEXT("%s passes all layout checks (%s)"), Spec.Name, *FString::Join(Issues, TEXT("; "))), bOk);
		const FShopFit Shop = FitShop(Spec.Width, Spec.Height, Spec.bMobile);
		TestTrue(*FString::Printf(TEXT("%s shop scales inside the viewport"), Spec.Name), Shop.bFits && Shop.ScaledWidth <= Spec.Width);
		if (Spec.bMobile)
		{
			WS2Touch::FLayout Touch = WS2Touch::Defaults();
			Touch.SizePercent = 130;
			Touch.MarginPercent = 6;
			const WS2Touch::FOverlayMetrics Normal = WS2Touch::MeasureOverlay(Touch, false, WS2Touch::EffectiveSizePercent(Touch.SizePercent, false));
			TestTrue(*FString::Printf(TEXT("%s touch clusters keep a gap at normal size (%.0f px)"), Spec.Name, Normal.GapAtWidth(static_cast<float>(Spec.Width))),
				Normal.GapAtWidth(static_cast<float>(Spec.Width)) >= Constants::MinTouchClusterGap);
			const WS2Touch::FOverlayMetrics LowVision = WS2Touch::MeasureOverlay(Touch, true, WS2Touch::EffectiveSizePercent(Touch.SizePercent, true));
			TestTrue(*FString::Printf(TEXT("%s touch clusters keep a gap in low-vision max size (%.0f px)"), Spec.Name, LowVision.GapAtWidth(static_cast<float>(Spec.Width))),
				LowVision.GapAtWidth(static_cast<float>(Spec.Width)) >= Constants::MinTouchClusterGap);
		}
		else
		{
			// Desktop does not show the touch overlay, but the same size limits guard the layout math.
			WS2Touch::FLayout Touch = WS2Touch::Defaults();
			const WS2Touch::FOverlayMetrics Metrics = WS2Touch::MeasureOverlay(Touch, false, WS2Touch::EffectiveSizePercent(Touch.SizePercent, false));
			TestTrue(*FString::Printf(TEXT("%s touch metrics stay inside the width"), Spec.Name),
				Metrics.ContentWidth() <= static_cast<float>(Spec.Width));
		}
	}

	// Negative controls: the checks must reject a viewport and layout that really overlap.
	TArray<FString> SmallIssues;
	TestFalse(TEXT("800x450 viewport is rejected"), CheckViewport(800, 450, true, TEXT("800x450"), SmallIssues));
	TestTrue(TEXT("Rejected viewport reports concrete issues"), SmallIssues.Num() >= 2);
	TArray<FString> GoodIssues;
	TestTrue(TEXT("1280x720 desktop passes without issues"), CheckViewport(1280, 720, false, TEXT("1280x720"), GoodIssues));
	TestEqual(TEXT("Passing viewport leaves the issue list empty"), GoodIssues.Num(), 0);
	WS2Touch::FLayout TooLarge = WS2Touch::Defaults();
	TooLarge.SizePercent = 130;
	TooLarge.MarginPercent = 6;
	const WS2Touch::FOverlayMetrics Metrics = WS2Touch::MeasureOverlay(TooLarge, true, 130);
	TestTrue(TEXT("800 px touch width is detected as overlapping"), Metrics.GapAtWidth(800.f) < Constants::MinTouchClusterGap);
	return true;
}
#endif
