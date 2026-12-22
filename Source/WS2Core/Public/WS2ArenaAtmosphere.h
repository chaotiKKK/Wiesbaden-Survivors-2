#pragma once

#include "CoreMinimal.h"

/**
 * Per-arena atmosphere identity. One table drives the HUD wave-card label,
 * the run-start card, the ambient world motes and the arena intro sound.
 */
namespace WS2ArenaAtmosphere
{
	enum class EMotif : uint8
	{
		Pollen = 0,
		WindowGlow,
		SteamEmbers,
		LabSparks,
		RiverMist,
		EveningGold,
		SummitPetals,
		Count
	};

	inline constexpr int32 MoodCount = 7;
	inline constexpr float ReduceFlashIntroAlpha = 0.90f;

	struct FMood
	{
		const TCHAR* ArenaId = TEXT("");
		const TCHAR* Label = TEXT("");
		const TCHAR* Tagline = TEXT("");
		const TCHAR* CueName = TEXT("");
		EMotif Motif = EMotif::Pollen;
		int32 Slot = 0;
		FLinearColor Accent = FLinearColor::White;
		FLinearColor MotifColor = FLinearColor::White;
		FLinearColor HazeColor = FLinearColor::White;
		FLinearColor ShadowColor = FLinearColor::Black;
		float HazeDensity = 0.5f;
		int32 MoteCount = 32;
		float MoteSize = 0.14f;
		float DriftReach = 90.f;
		float BaseHeight = 46.f;
		float HeightSpread = 34.f;
		float IntroDuration = 4.6f;
	};

	WS2CORE_API bool Validate(FString* OutError = nullptr);
	WS2CORE_API const FMood* Find(const FString& ArenaId);
	WS2CORE_API const FMood& FindOrFallback(const FString& ArenaId);
	WS2CORE_API int32 IndexFor(const FString& ArenaId);
	WS2CORE_API const TCHAR* MotifKey(EMotif Motif);
	WS2CORE_API FString BuildMoodLine(const FMood& Mood);
	WS2CORE_API FString BuildMoodLine(const FString& ArenaId);
	WS2CORE_API FString BuildIntroTitle(const FString& ArenaName, const FString& MoodLabel);
	WS2CORE_API FString BuildIntroTitle(const FString& ArenaName, const FMood& Mood);
	WS2CORE_API FString BuildLobbyMoodLine(const TArray<FString>& ArenaIds, int32 ArenaIndex);
	/** 0 before/after the card, 1 in the hold window, capped for reduced flash. */
	WS2CORE_API float IntroOpacity(float TimeLeft, float Duration, bool bReduceFlash);
}
