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
		float DesignWidth = 0.f;
		float ScaledWidth = 0.f;
		float AvailableWidth = 0.f;
		float ScaledHeight = 0.f;
		float AvailableHeight = 0.f;
		bool bFits = false;
	};

	WS2UI_API const TArray<FViewportSpec>& StandardViewports();
	/** Logical shop width for this viewport; mobile fills the screen instead of shrinking into a narrow box. */
	WS2UI_API float ShopWidthForViewport(int32 Width, int32 Height, bool bMobile);
	/** Scale the shop panel into the viewport the same way the Slate ScaleBox does. */
	WS2UI_API FShopFit FitShop(int32 Width, int32 Height, bool bMobile);
	/** Returns true when every layout constraint of this viewport holds. */
	WS2UI_API bool CheckViewport(int32 Width, int32 Height, bool bMobile, const FString& Label, TArray<FString>& OutIssues);

	/** One measured rectangle from a rendered mobile shop state proof. */
	struct FSnapshotRect
	{
		FString Name;
		float X = 0.f;
		float Y = 0.f;
		float W = 0.f;
		float H = 0.f;
	};

	/** One visible button including its label bounds and state. */
	struct FSnapshotButton
	{
		FString Group;
		FString Text;
		FString Accessible;
		float X = 0.f;
		float Y = 0.f;
		float W = 0.f;
		float H = 0.f;
		bool bEnabled = true;
		bool bTextInside = true;
		bool bTextFits = true;
	};

	/** One visible text block (card effects, section labels, markers). */
	struct FSnapshotText
	{
		FString Role;
		FString Text;
		float X = 0.f;
		float Y = 0.f;
		float W = 0.f;
		float H = 0.f;
		float DesiredW = 0.f;
		float DesiredH = 0.f;
		bool bFits = true;
	};

	/** Everything the rendered mobile state proof measures on one frame. */
	struct FMobileStateSnapshot
	{
		FString State;
		float ViewportW = 0.f;
		float ViewportH = 0.f;
		/** Text preference active during the proof (90..135). */
		int32 TextPercent = 100;
		bool bShopVisible = false;
		FSnapshotRect Shop;
		/** Viewport-level LAN chat button that sits above the shop footer. */
		bool bLanChatCornerVisible = false;
		FSnapshotRect LanChatCorner;
		TArray<FSnapshotButton> Buttons;
		TArray<FSnapshotText> Effects;
		TArray<FSnapshotRect> Cards;
		TArray<FSnapshotText> Titles;
		TArray<FSnapshotText> Prices;
		TArray<FSnapshotRect> TopCards;
		int32 TopCardsCandidates = 0;
		bool bTopCardsHiddenByDesign = false;
		FString TopCardsReason;
		TArray<FSnapshotRect> Sections;
		TArray<FSnapshotText> Texts;
		TArray<FSnapshotText> Recipes;
		int32 RecipePage = 0;
		int32 RecipeCount = 0;
		bool bOnboardingVisible = false;
		bool bWaiting = false;
		bool bLevelUp = false;
		bool bSlapVisible = false;
		bool bSlapEnabled = false;
		int32 OfferCount = 0;
	};

	struct FSnapshotCheckResult
	{
		bool bPass = false;
		int32 Fails = 0;
		TArray<FString> Issues;
		TArray<FString> Lines;
	};

	/** Active touch profile geometry, passed from the controller to clear HUD cards from touch controls. */
	struct FMobileTouchHudParams
	{
		bool bActive = false;
		bool bLeftHanded = false;
		bool bOneHand = false;
		float Cell = 0.f;
		float Face = 0.f;
		float Margin = 0.f;
		float DPadOffsetX = 0.f;
		float DPadOffsetY = 0.f;
		float FaceOffsetX = 0.f;
		float FaceOffsetY = 0.f;
		float MenuBottom = 0.f;
		float MenuHeight = 0.f;
		/** Right inset reserved for the large waiting Y (shop slaps) on the top card stack. */
		float ShopSlapReserve = 0.f;
		bool operator==(const FMobileTouchHudParams& Other) const
		{
			return bActive == Other.bActive && bLeftHanded == Other.bLeftHanded && bOneHand == Other.bOneHand
				&& Cell == Other.Cell && Face == Other.Face && Margin == Other.Margin
				&& DPadOffsetX == Other.DPadOffsetX && DPadOffsetY == Other.DPadOffsetY
				&& FaceOffsetX == Other.FaceOffsetX && FaceOffsetY == Other.FaceOffsetY
				&& MenuBottom == Other.MenuBottom && MenuHeight == Other.MenuHeight
				&& ShopSlapReserve == Other.ShopSlapReserve;
		}
		bool operator!=(const FMobileTouchHudParams& Other) const { return !(*this == Other); }
	};

	/** Validates a rendered mobile shop/HUD state snapshot and builds the proof log lines. */
	WS2UI_API void CheckMobileStateSnapshot(const FMobileStateSnapshot& Snapshot, FSnapshotCheckResult& Out);

	namespace Constants
	{
		constexpr float ShopDesktopWidth = 1180.f;
		constexpr float ShopMobileMinWidth = 1240.f;
		constexpr float ShopMobileMaxWidth = 1640.f;
		/** Design height of the compact mobile shop in logical pixels. */
		constexpr float ShopMobileHeight = 700.f;
		constexpr float ShopDesktopPadding = 24.f;
		constexpr float ShopMobilePadding = 14.f;
		constexpr float ShopMobileHeightFraction = 0.96f;
		constexpr float TopCardDesktopWidth = 460.f;
		constexpr float TopCardMobileMaxWidth = 500.f;
		constexpr float TopCardMobileWidthFraction = 0.29f;
		constexpr float PreviewCardDesktopWidth = 600.f;
		constexpr float PreviewCardMobileMaxWidth = 540.f;
		constexpr float PreviewCardMobileWidthFraction = 0.35f;
		constexpr float WaveCardMobileWidth = 330.f;
		constexpr float StatCardMobileWidth = 350.f;
		constexpr float TopStackGap = 10.f;
		/** Space kept clear above the bottom-right touch buttons and the Menue button.
		 *  The extra 20 units keep the wave card clear of the Menue button at 135 % text. */
		constexpr float MobileTopStackBottomReserve = 450.f;
		constexpr float MobileTopStackBottomReserveLowVision = 560.f;
		constexpr float MinTopCardGap = 8.f;
		constexpr float ResultPanelWidth = 760.f;
		constexpr float MinReadableShopScale = 0.70f;
		constexpr float MinTouchClusterGap = 24.f;
		/** Logical shop width kept clear at the right footer end while the touch chat button is shown. */
		constexpr float LanChatShopReserve = 180.f;
	}
}
