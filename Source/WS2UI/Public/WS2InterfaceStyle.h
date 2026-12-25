#pragma once

#include "Fonts/SlateFontInfo.h"
#include "Math/Color.h"

struct FButtonStyle;
struct FSlateBrush;

namespace WS2InterfaceStyle
{
	/** Saved HUD profile: Full shows every hint, Compact hides tips/FPS/wave preview during a wave, Minimal hides the build bar too. */
	enum class EWS2HudProfile : uint8
	{
		Full = 0,
		Compact = 1,
		Minimal = 2
	};
	WS2UI_API EWS2HudProfile HudProfile();
	WS2UI_API void SetHudProfile(EWS2HudProfile Profile);
	WS2UI_API EWS2HudProfile CycleHudProfile();
	WS2UI_API const TCHAR* HudProfileLabel();
	WS2UI_API bool HudProfileShowsFpsLine();
	WS2UI_API bool HudProfileShowsTips();
	WS2UI_API bool HudProfileShowsBuildBar();
	WS2UI_API bool HudProfileShowsWavePreviewDuringWave();
	/** Restrained warm brass accent for headings, focus and highlights. */
	inline const FLinearColor Accent(0.93f, 0.80f, 0.56f);
	inline const FLinearColor Ink(0.012f, 0.018f, 0.028f);
	inline const FLinearColor Text(0.96f, 0.95f, 0.91f);
	inline const FLinearColor Muted(0.67f, 0.74f, 0.81f);
	inline const FLinearColor Adrenaline(0.96f, 0.80f, 0.46f);

	/** White fill for HUD progress bars so each declared fill color stays visible. */
	WS2UI_API const FSlateBrush* ProgressFill();
	/** Shared textured slate frame used by every menu, lobby, options page, shop and result panel. */
	WS2UI_API const FSlateBrush* Panel();
	/** Compact textured dark card with a muted edge for dense HUD widgets. */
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
	/** Independent high-contrast switch; Low Vision also enables it automatically. */
	WS2UI_API bool HighContrastEnabled();
	WS2UI_API void SetHighContrastEnabled(bool bEnabled);
	WS2UI_API bool HighContrastActive();
	/** Restores all readability and interface preferences to their defaults. */
	WS2UI_API void ResetPreferences();
	/** Accessibility option "Weniger Blitzen": dims full-screen hurt and shop-slap flashes. */
	WS2UI_API bool ReduceFlashEnabled();
	WS2UI_API void SetReduceFlashEnabled(bool bEnabled);
	/** Option "Angriffswarnung für normale Gegner": shows ground markers and louder warning cues for non-boss attacks. Off by default. */
	WS2UI_API bool EnemyDangerMarkersEnabled();
	WS2UI_API void SetEnemyDangerMarkersEnabled(bool bEnabled);
	/** Option "Bildschirm-Erschütterung aus": suppresses every camera impact (shake and punch) from weapons, hits and boss actions. Off by default. */
	WS2UI_API bool ScreenShakeOffEnabled();
	WS2UI_API void SetScreenShakeOffEnabled(bool bEnabled);
	/** Whole-HUD scale in percent (80-140); text sizes are scaled separately. */
	WS2UI_API int32 InterfaceScalePercent();
	WS2UI_API void SetInterfaceScalePercent(int32 Percent);
	WS2UI_API float InterfaceScale();
	/** HUD text: base font plus text size plus the whole-HUD scale. */
	WS2UI_API FSlateFontInfo HudFont(float Points, bool bBold = true, bool bOutline = true);
	/** Scales a fixed HUD dimension (card width, portrait, spacing). */
	WS2UI_API float HudMetric(float Value);
	/** First-run tips can be closed in the HUD and re-enabled in the options. */
	WS2UI_API bool OnboardingHidden();
	WS2UI_API void SetOnboardingHidden(bool bHidden);
	/** 1.0 normally, 0.2 with reduced flashing. */
	WS2UI_API float FlashScale();
	/** Scales a full-screen flash alpha by FlashScale(). */
	WS2UI_API float FlashAlpha(float BaseAlpha);
}
