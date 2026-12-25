#pragma once

#include "CoreMinimal.h"

/**
 * Per-arena atmosphere identity. One table drives the HUD wave-card label,
 * the run-start card, the ambient haze and the arena intro sound.
 */
namespace WS2ArenaAtmosphere
{
	inline constexpr int32 MoodCount = 8;
	inline constexpr float ReduceFlashIntroAlpha = 0.90f;

	struct FMood
	{
		const TCHAR* ArenaId = TEXT("");
		const TCHAR* Label = TEXT("");
		const TCHAR* Tagline = TEXT("");
		const TCHAR* CueName = TEXT("");
		int32 Slot = 0;
		FLinearColor Accent = FLinearColor::White;
		FLinearColor HazeColor = FLinearColor::White;
		FLinearColor ShadowColor = FLinearColor::Black;
		float HazeDensity = 0.5f;
		float IntroDuration = 4.6f;
		/** False for the plain arena: it has no intro sound cue of its own. */
		bool bCue = true;
	};

	WS2CORE_API bool Validate(FString* OutError = nullptr);
	WS2CORE_API const FMood* Find(const FString& ArenaId);
	WS2CORE_API const FMood& FindOrFallback(const FString& ArenaId);
	WS2CORE_API int32 IndexFor(const FString& ArenaId);
	WS2CORE_API bool HasCue(int32 Slot);
	WS2CORE_API FString BuildMoodLine(const FMood& Mood);
	WS2CORE_API FString BuildMoodLine(const FString& ArenaId);
	WS2CORE_API FString BuildIntroTitle(const FString& ArenaName, const FString& MoodLabel);
	WS2CORE_API FString BuildIntroTitle(const FString& ArenaName, const FMood& Mood);
	WS2CORE_API FString BuildLobbyMoodLine(const TArray<FString>& ArenaIds, int32 ArenaIndex);
	/** 0 before/after the card, 1 in the hold window, capped for reduced flash. */
	WS2CORE_API float IntroOpacity(float TimeLeft, float Duration, bool bReduceFlash);
}
