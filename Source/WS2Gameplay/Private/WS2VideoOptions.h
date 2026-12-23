#pragma once

#include "CoreMinimal.h"

class UGameUserSettings;

/**
 * The option buttons behind V-Sync, the frame-rate cycle, quality, render
 * scale, the pixel filter and "reset all".
 *
 * The Slate handlers and the automation tests call these functions, so a test
 * proves the same code path a click runs. Every change is applied immediately
 * and saved to the game user settings, so the next start reads it back.
 */
namespace WS2VideoOptions
{
	/** Flip V-Sync, apply it to the engine and save it. Returns the new state. */
	bool ToggleVSync();

	/** 60 -> 120 -> 144 -> unlimited -> 60, applied and saved. Returns the new limit. */
	float CycleFrameLimit();

	/** 0 low .. 3 epic, applied and saved. Returns the new level. */
	int32 CycleQuality();

	/** Uniform quality groups, independent of resolution; -1 means custom. */
	int32 QualityLevel();
	int32 QualityLevel(const UGameUserSettings* User);

	/** 100 -> 85 -> 70 -> 55 -> 100 percent render scale. */
	int32 CycleResolutionScale();

	/** Lowest quality level name; also used by the options button. */
	const TCHAR* QualityLabel(int32 Level);

	/** Applies one automatic quality tier (0..3) with its effect density and saves it. */
	void ApplyAutoQualityTier(int32 Tier);

	/** Render scale for an automatic tier: 0=55 %, 1=70 %, 2=85 %, 3=100 %. */
	int32 AutoQualityResolutionPercent(int32 Tier);
	/** Android runtime render scale for a tier; never raises a smaller user scale. */
	void ApplyAutoQualityResolution(int32 Tier);
	/** Restores the saved resolution scale after automatic quality is switched off. */
	void RestoreUserResolutionScale();

	/** Optional point-sampled look. Persisted and applied to the live engine. */
	bool TogglePixelFilter();
	bool IsPixelFilterEnabled();
	/** Re-applies the saved filter once at start; safe when nothing was saved. */
	void ApplySavedPixelFilter();

	/** Volumes, colour vision, text size, camera motion, keys, music, video and graphics. */
	void ResetAll();

	int32 ResolutionScalePercent();
}
