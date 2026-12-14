#pragma once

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
}
