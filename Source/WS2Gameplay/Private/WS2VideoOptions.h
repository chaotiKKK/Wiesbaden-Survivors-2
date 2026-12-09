#pragma once

#include "CoreMinimal.h"

/**
 * The option buttons behind V-Sync, the frame-rate cycle and "reset all".
 *
 * The Slate handlers and the automation tests call these functions, so a test
 * proves the same code path a click runs.
 */
namespace WS2VideoOptions
{
	/** Flip V-Sync, apply it to the engine and save it. Returns the new state. */
	bool ToggleVSync();

	/** 60 -> 120 -> 144 -> unlimited -> 60, applied and saved. Returns the new limit. */
	float CycleFrameLimit();

	/** Volumes, colour vision, text size, camera motion, keys, music, V-Sync and frame rate. */
	void ResetAll();
}
