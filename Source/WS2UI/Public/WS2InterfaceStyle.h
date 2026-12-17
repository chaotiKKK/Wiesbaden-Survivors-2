#pragma once

#include "Fonts/SlateFontInfo.h"
#include "Math/Color.h"

struct FButtonStyle;
struct FSlateBrush;

namespace WS2InterfaceStyle
{
	inline const FLinearColor Accent(0.45f, 0.95f, 1.00f);
	inline const FLinearColor Ink(0.004f, 0.012f, 0.026f);
	inline const FLinearColor Text(0.97f, 1.00f, 1.00f);
	inline const FLinearColor Muted(0.69f, 0.85f, 0.93f);
	inline const FLinearColor Adrenaline(1.f, 0.82f, 0.38f);

	/** White fill for HUD progress bars so each declared fill color stays visible. */
	WS2UI_API const FSlateBrush* ProgressFill();
	/** Shared neon frame used by every menu, lobby, options page, shop and result panel. */
	WS2UI_API const FSlateBrush* Panel();
	/** Compact rounded dark card with cyan edge for dense HUD widgets. */
	WS2UI_API const FSlateBrush* Card();
	WS2UI_API const FButtonStyle& Button(bool bPrimary = false);
	WS2UI_API FSlateFontInfo Font(float Points, bool bBold = true, bool bOutline = true);
	/** Bold face (Atkinson Hyperlegible Bold) for title headings and button captions. */
	WS2UI_API FSlateFontInfo DisplayFont(float Points, bool bOutline = true);
	/** The stored personal choice, before any low-vision override. */
	WS2UI_API int32 PreferredTextPercent();
	WS2UI_API int32 TextPercent();
	WS2UI_API void SetTextPercent(int32 Percent);
	WS2UI_API bool LowVisionEnabled();
	WS2UI_API void SetLowVisionEnabled(bool bEnabled);
}
