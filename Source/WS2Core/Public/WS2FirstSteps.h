#pragma once

#include "CoreMinimal.h"

/**
 * Guided first minutes for a fresh profile: a short fixed order of steps, each
 * confirmed by the real game action, shown as one sentence with visible
 * progress. Profiles that finished, skipped or predate the feature never see
 * it again.
 */
namespace WS2FirstSteps
{
	enum class EStep : uint8
	{
		Move = 0,
		Collect = 1,
		Shop = 2,
		Fuse = 3,
		Count = 4
	};

	inline constexpr int32 StepCount = 4;
	/** Minimal horizontal travel in the arena that confirms the movement step. */
	inline constexpr float MoveDistanceThreshold = 150.f;

	WS2CORE_API int32 StepBit(EStep Step);
	WS2CORE_API int32 Complete(int32 Mask, EStep Step);
	WS2CORE_API bool IsCompleted(int32 Mask, EStep Step);
	WS2CORE_API int32 CompletedCount(int32 Mask);
	WS2CORE_API bool IsAllCompleted(int32 Mask);
	/** Current open step in order; Count when every step is done. */
	WS2CORE_API EStep CurrentStep(int32 Mask);
	/** Completes Step only when it is the current step; otherwise Mask stays unchanged. */
	WS2CORE_API int32 Advance(int32 Mask, EStep Step);

	/**
	 * Migration for profiles stored before the feature existed: an old profile
	 * with a finished or started run counts as experienced and never sees it.
	 */
	WS2CORE_API void NormalizeLegacy(int32& InOutVersion, int32 Runs, int32 BestWave, bool& bInOutDone);

	/** A fresh profile runs the flow; finished, skipped or legacy profiles never do. */
	WS2CORE_API bool IsEligible(int32 Mask, bool bDone, int32 Runs, int32 BestWave, int32 Version);

	WS2CORE_API const TCHAR* StepKey(EStep Step);
	/** "ERSTE SCHRITTE · 1/4" with the current step from the completed mask. */
	WS2CORE_API FString BuildHeader(int32 Mask);
	/** One short sentence for a step, desktop uses the real movement keys. */
	WS2CORE_API FString BuildStepText(EStep Step, bool bMobile, const FString& MovementShortcut);
	/** Compact shop strip: header and sentence in one line. */
	WS2CORE_API FString BuildShopStepText(int32 Mask, bool bMobile, const FString& MovementShortcut);
	/** 0..1 completed fraction for the progress bar. */
	WS2CORE_API float Progress(int32 Mask);

	inline const TCHAR* SkipLabel()
	{
		return TEXT("Überspringen");
	}
}
