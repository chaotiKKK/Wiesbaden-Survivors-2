#pragma once

#include "CoreMinimal.h"

/**
 * Shared presentation table for weapon tier upgrades and fusion results.
 * It changes feedback only: damage, cooldowns, costs and recipe data stay in
 * Content/Data/weapons.json and Content/Data/fusion_recipes.json.
 */
namespace WS2UpgradeFeel
{
	enum class EEmblem : uint8
	{
		TierDiamond,
		Flame,
		Frost,
		Thermo,
		Storm,
		Splinter,
		GenericFusion,
		Count
	};

	struct FTierStyle
	{
		int32 Pips = 1;
		FLinearColor Accent = FLinearColor::White;
		float PulseScale = 1.f;
		float Duration = 1.2f;
	};

	struct FFusionStyle
	{
		const TCHAR* Id = TEXT("");
		const TCHAR* Name = TEXT("");
		EEmblem Emblem = EEmblem::GenericFusion;
		FLinearColor Accent = FLinearColor::White;
		float PulseScale = 1.f;
		float Duration = 1.55f;
	};

	inline constexpr int32 TierCount = 5;
	inline constexpr int32 FusionCount = 5;
	inline constexpr float ReduceFlashPulseScale = 0.35f;
	inline constexpr uint8 NoFusionIndex = 255;

	WS2CORE_API bool Validate(FString* OutError = nullptr);
	WS2CORE_API const FTierStyle& TierStyle(int32 TierIndex);
	WS2CORE_API const FFusionStyle& FusionAt(int32 FusionIndex);
	WS2CORE_API const FFusionStyle& FallbackFusion();
	WS2CORE_API const FFusionStyle* FindFusion(const FString& RecipeId);
	WS2CORE_API int32 FindFusionIndex(const FString& RecipeId);
	WS2CORE_API FLinearColor AccentForEvent(bool bFusion, int32 TierIndex, const FString& RecipeId);
	WS2CORE_API float DurationForEvent(bool bFusion, int32 TierIndex, const FString& RecipeId);
	/** 1 without ReduceFlash, reduced (but never zero) with ReduceFlash. */
	WS2CORE_API float PulseAmplitude(bool bReduceFlash);
	WS2CORE_API float PulseEnvelope(float AgeSeconds, float DurationSeconds, bool bReduceFlash);
	WS2CORE_API float BannerOpacity(float TimeLeft, float DurationSeconds, bool bReduceFlash);
	WS2CORE_API int32 ClampTier(int32 TierIndex);
	WS2CORE_API FString TierLabel(int32 TierIndex);
	WS2CORE_API FString TierTransition(int32 OldTierIndex, int32 NewTierIndex);
	WS2CORE_API FString BuildTierHeadline(const FString& WeaponName, int32 OldTierIndex, int32 NewTierIndex);
	WS2CORE_API FString BuildFusionHeadline(const FString& RecipeId, const FString& RecipeName);
	WS2CORE_API FString BuildFusionSubline(const FString& WeaponName, int32 TierIndex);
	WS2CORE_API FString BuildWeaponBadge(int32 TierIndex, const FString& RecipeName);
	WS2CORE_API FString BuildFusionToast(const FString& RecipeName, const FString& WeaponName);
	WS2CORE_API FString PipMarks(int32 Pips);
}
