#pragma once

#include "CoreMinimal.h"
#include "WS2Data.h"
#include "WS2RunState.h"
#include "WS2WeaponFusionTypes.h"

namespace WS2WeaponFusion
{
	// This hard bound covers both first-generation and already-fused weapons.
	constexpr int32 MaxIngredients = 4;

	struct FSlot
	{
		FWS2FusionIngredient Base;
		TArray<FWS2FusionIngredient> Donors;
	};

	struct FRecipe
	{
		FString Id;
		FString Name;
		FString Base;
		TArray<FString> Requires;
		FString Description;
		FString Element;
		FString Style;
		// Presentation data lives with the recipe so visuals have one source.
		FLinearColor Tint = FLinearColor::Transparent;
		FString Look;
		FString MeshPath;
		float Burn = 0.f;
		float SlowTime = 0.f;
		float Slow = 0.f;
		float Stun = 0.f;
	};

	/** All valid recipes in file order (single data source for gameplay and visuals). */
	const TArray<FRecipe>& Recipes();

	/** Find one recipe by id; null if unknown. */
	const FRecipe* FindRecipe(const FString& RecipeId);

	/** Most specific named recipe whose required donors are present. */
	const FRecipe* MatchRecipe(const FString& Base, TConstArrayView<FWS2FusionIngredient> Donors);

	/** Recipe list with inventory progress for the shop panel. */
	TArray<FWS2FusionRecipeView> DescribeRecipes(TConstArrayView<FSlot> Slots);

	enum class EResult : uint8
	{
		Success, Disabled, InvalidSlots, EmptySlot, InvalidIngredient, DuplicateIngredient, LimitExceeded
	};

	using FValidateIngredient = TFunctionRef<bool(const FWS2FusionIngredient&)>;

	/** Validates the whole inventory before committing a single copy-on-success
	 * transaction. The target's base stays primary and the source is consumed;
	 * previously fused ingredients keep their order and original tiers. */
	EResult TryFuse(TArray<FSlot>& Slots, int32 Target, int32 Source, bool bEnabled,
		FValidateIngredient IsAllowed);

	/** Validate persisted donor metadata, including cross-slot uniqueness. */
	EResult ValidateInventory(const TArray<FSlot>& Slots, FValidateIngredient IsAllowed);

	/** Build a bounded effect profile without mutating shipping weapon rows.
	 * The primary weapon retains its own attack type and timing. */
	WS2::FWeaponTier BuildTier(const WS2::FWeaponTier& Base, TConstArrayView<WS2::FWeaponTier> Donors,
		const FRecipe* Recipe = nullptr);

	/** Short German list of what the fused profile gains over the unfused base row.
	 * Empty when the fusion adds nothing measurable. */
	FString DescribeGains(const WS2::FWeaponTier& Base, const WS2::FWeaponTier& Fused);
}
