#pragma once

#include "CoreMinimal.h"

/**
 * Pure layout checks for the HUD and shop so resolution/aspect regressions are
 * caught by automation without a rendered screenshot.
 */
namespace WS2HudLayout
{
	struct FViewportSpec
	{
		const TCHAR* Name;
		int32 Width;
		int32 Height;
		bool bMobile;
	};

	struct FShopFit
	{
		float Scale = 1.f;
		float ScaledWidth = 0.f;
		float AvailableWidth = 0.f;
		bool bFits = false;
	};

	WS2UI_API const TArray<FViewportSpec>& StandardViewports();
	/** Scale a fixed shop panel into the viewport the same way the Slate ScaleBox does. */
	WS2UI_API FShopFit FitShop(int32 Width, int32 Height, bool bMobile);
	/** Returns true when every layout constraint of this viewport holds. */
	WS2UI_API bool CheckViewport(int32 Width, int32 Height, bool bMobile, const FString& Label, TArray<FString>& OutIssues);

	namespace Constants
	{
		constexpr float ShopDesktopWidth = 1180.f;
		constexpr float ShopMobileWidth = 1400.f;
		constexpr float ShopDesktopPadding = 24.f;
		constexpr float ShopMobilePadding = 14.f;
		constexpr float TopCardDesktopWidth = 460.f;
		constexpr float TopCardMobileWidth = 480.f;
		constexpr float ResultPanelWidth = 760.f;
		constexpr float MinReadableShopScale = 0.70f;
		constexpr float MinTouchClusterGap = 24.f;
	}
}
