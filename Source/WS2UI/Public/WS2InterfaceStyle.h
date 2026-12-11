#pragma once

#include "Fonts/SlateFontInfo.h"
#include "Math/Color.h"

struct FButtonStyle;
struct FSlateBrush;

namespace WS2InterfaceStyle
{
	inline const FLinearColor Accent(0.35f, 0.87f, 0.95f);
	inline const FLinearColor Ink(0.008f, 0.024f, 0.049f);
	inline const FLinearColor Text(0.89f, 0.96f, 0.98f);
	inline const FLinearColor Muted(0.51f, 0.70f, 0.80f);
	inline const FLinearColor Adrenaline(1.f, 0.78f, 0.35f);

	/** White fill for HUD progress bars so each declared fill color stays visible. */
	WS2UI_API const FSlateBrush* ProgressFill();
	WS2UI_API const FButtonStyle& Button(bool bPrimary = false);
	WS2UI_API FSlateFontInfo Font(float Points, bool bBold = true, bool bOutline = true);
	/** The stored personal choice, before any low-vision override. */
	WS2UI_API int32 PreferredTextPercent();
	WS2UI_API int32 TextPercent();
	WS2UI_API void SetTextPercent(int32 Percent);
	WS2UI_API bool LowVisionEnabled();
	WS2UI_API void SetLowVisionEnabled(bool bEnabled);
}
