#pragma once

#include "CoreMinimal.h"

/**
 * Decides whether a lost window focus pauses the local run.
 *
 * Only a solo run pauses: in LAN the host keeps the authoritative world
 * running, so a background client must not freeze its own game.
 */
namespace WS2FocusPause
{
	/** A running solo session in the background pauses itself once. */
	inline bool ShouldPause(bool bForeground, bool bStandalone, bool bRunActive,
		bool bPauseOpen, bool bMenuOpen)
	{
		return !bForeground && bStandalone && bRunActive && !bPauseOpen && !bMenuOpen;
	}

	/** Only the pause that the focus loss opened is lifted again. */
	inline bool ShouldResume(bool bForeground, bool bPausedForFocusLoss)
	{
		return bForeground && bPausedForFocusLoss;
	}

	/**
	 * Combines the platform indicators into one foreground answer.
	 * Desktop passes its window focus; Android passes window focus and the
	 * app event manager's running state, because a suspended app gets no ticks.
	 */
	inline bool IsForeground(bool bDesktopFocus, bool bAndroidInFocus, bool bAndroidRunning)
	{
		return bDesktopFocus && bAndroidInFocus && bAndroidRunning;
	}

	/** True while the app is in the foreground on the current platform. */
	bool IsApplicationForeground();

	/**
	 * Proof hook: -1 uses the platform query, 0 forces background, 1 forces
	 * foreground. Used by -ws2focuspauseproof because an offscreen window has
	 * no reliable focus.
	 */
	void SetForegroundOverrideForProof(int32 Value);
}
