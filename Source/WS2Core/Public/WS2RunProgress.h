#pragma once

#include "CoreMinimal.h"
#include "WS2RunState.h"

/**
 * Shared run progress and completion model. One source for the wave track in
 * the HUD wave card, the result panel and the profile delta of a finished run.
 */
namespace WS2RunProgress
{
	inline constexpr int32 BossEveryNWaves = 5;
	inline constexpr int32 DefaultFullWaves = 20;
	inline constexpr int32 DefaultEndlessWaves = 999;

	/** Wave goal used when the director has not reported its own target yet. */
	WS2CORE_API int32 DefaultWaveTarget(EWS2RunMode RunMode);

	/** Next boss milestone after WavesCleared; 0 when the goal is complete. */
	WS2CORE_API int32 NextBossWave(int32 WavesCleared, int32 WaveTarget, EWS2RunMode RunMode);

	/** 0..1 fill of the run progress bar; Victory always fills the bar, Endless rises monotonically. */
	WS2CORE_API float ProgressFraction(int32 WavesCleared, int32 WaveTarget, EWS2RunMode RunMode, EWS2RunOutcome Outcome);

	/** One line for the wave card and result panel: cleared waves and next boss. */
	WS2CORE_API FString BuildTrackLine(int32 WavesCleared, int32 WaveTarget, EWS2RunMode RunMode,
		EWS2RunOutcome Outcome, bool bCompact = false);

	struct FCompletionInput
	{
		EWS2RunMode RunMode = EWS2RunMode::Standard;
		int32 WavesCleared = 0;
		int32 WaveTarget = 0;
		int32 ProfileLevelBefore = 1;
		int32 ProfileLevelAfter = 1;
		int32 MasteryXpGain = 0;
		bool bNewBest = false;
		bool bProfileApplied = false;
		bool bBrandmauer = false;
		FString UnlockedArenas;
		int32 Medal = 0;
	};

	/** Result line that connects the wave track with the profile progress. */
	WS2CORE_API FString BuildCompletionLine(const FCompletionInput& Input);
}
