#include "WS2HudLayout.h"

const TArray<WS2HudLayout::FViewportSpec>& WS2HudLayout::StandardViewports()
{
	static const TArray<FViewportSpec> Viewports = {
		{ TEXT("1280x720 Desktop"), 1280, 720, false },
		{ TEXT("1920x1080 Desktop (16:9)"), 1920, 1080, false },
		{ TEXT("2560x1080 Desktop (21:9)"), 2560, 1080, false },
		{ TEXT("1280x720 Touch"), 1280, 720, true },
		{ TEXT("1920x1080 Touch (16:9)"), 1920, 1080, true },
		{ TEXT("2560x1600 Touch (16:10)"), 2560, 1600, true },
	};
	return Viewports;
}

WS2HudLayout::FShopFit WS2HudLayout::FitShop(int32 Width, int32 Height, bool bMobile)
{
	FShopFit Fit;
	const float ShopWidth = bMobile ? Constants::ShopMobileWidth : Constants::ShopDesktopWidth;
	const float Padding = bMobile ? Constants::ShopMobilePadding : Constants::ShopDesktopPadding;
	Fit.AvailableWidth = FMath::Max(0.f, static_cast<float>(Width) - 2.f * Padding);
	Fit.Scale = FMath::Min(1.f, Fit.AvailableWidth / ShopWidth);
	Fit.ScaledWidth = ShopWidth * Fit.Scale;
	Fit.bFits = Width > 0 && Height > 0 && Fit.Scale >= Constants::MinReadableShopScale
		&& Fit.ScaledWidth <= Fit.AvailableWidth + 0.5f;
	return Fit;
}

bool WS2HudLayout::CheckViewport(int32 Width, int32 Height, bool bMobile, const FString& Label, TArray<FString>& OutIssues)
{
	const int32 StartCount = OutIssues.Num();
	const float Margin = bMobile ? Constants::ShopMobilePadding : Constants::ShopDesktopPadding;
	const float TopCardWidth = bMobile ? Constants::TopCardMobileWidth : Constants::TopCardDesktopWidth;
	if (Width < 1024 || Height < 600)
	{
		OutIssues.Add(FString::Printf(TEXT("%s: viewport %dx%d is below 1024x600"), *Label, Width, Height));
	}
	const FShopFit Shop = FitShop(Width, Height, bMobile);
	if (!Shop.bFits)
	{
		OutIssues.Add(FString::Printf(TEXT("%s: shop scale %.2f (%.0f px) does not fit %.0f px"),
			*Label, Shop.Scale, Shop.ScaledWidth, Shop.AvailableWidth));
	}
	if (TopCardWidth + 2.f * Margin > static_cast<float>(Width))
	{
		OutIssues.Add(FString::Printf(TEXT("%s: top card %.0f px overlaps the screen edge (%d px)"), *Label, TopCardWidth, Width));
	}
	if (Constants::ResultPanelWidth + 2.f * Margin > static_cast<float>(Width))
	{
		OutIssues.Add(FString::Printf(TEXT("%s: result panel %.0f px is wider than the screen (%d px)"), *Label, Constants::ResultPanelWidth, Width));
	}
	if (Height < 600)
	{
		OutIssues.Add(FString::Printf(TEXT("%s: height %d leaves no room for HUD and result panel"), *Label, Height));
	}
	return OutIssues.Num() == StartCount;
}
