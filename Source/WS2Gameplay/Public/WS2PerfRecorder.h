#pragma once

#include "CoreMinimal.h"

/**
 * Opt-in frame and haptic recorder for the Android device acceptance run.
 * It is compiled into Shipping builds so the final release APK can be
 * measured directly, but it stays off unless GameUserSettings.ini contains
 * [WS2.Performance] FrameTrace=True (or a Development build passes
 * -ws2perftrace). Output: Saved/WS2/perf_frames.csv and perf_haptics.csv.
 */
namespace WS2PerfRecorder
{
	bool IsEnabled();

	void RecordFrame(double EndTimeSeconds, double FrameMs, int32 Wave, int32 AliveEnemies,
		bool bShopOpen, bool bLevelUp, bool bRunStarted, bool bFinished);
	void RecordHaptic(double TimeSeconds, const TCHAR* EventName, int32 DurationMs, const TCHAR* Usage, double CallUs);

	/** Queues the pending lines for a background append. */
	void Flush();
	/** Writes the pending lines synchronously; used when a run ends. */
	void FlushBlocking();
}
