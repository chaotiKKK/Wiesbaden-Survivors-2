#pragma once

#include "CoreMinimal.h"
#include "WS2Data.h"
#include "WS2RunState.h"
#include "WS2WeaponFusionTypes.h"

/**
 * Fusion rules shared by gameplay and HUD: the shop previews gains with the
 * same merge, recipe match and tier build the real fusion applies.
 */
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
	WS2CORE_API const TArray<FRecipe>& Recipes();

	/** Find one recipe by id; null if unknown. */
	WS2CORE_API const FRecipe* FindRecipe(const FString& RecipeId);

	/** Most specific named recipe whose required donors are present. */
	WS2CORE_API const FRecipe* MatchRecipe(const FString& Base, TConstArrayView<FWS2FusionIngredient> Donors);

	/** Recipe list with inventory progress for the shop panel. */
	WS2CORE_API TArray<FWS2FusionRecipeView> DescribeRecipes(TConstArrayView<FSlot> Slots);

	enum class EResult : uint8
	{
		Success, Disabled, InvalidSlots, EmptySlot, InvalidIngredient, DuplicateIngredient, LimitExceeded
	};

	using FValidateIngredient = TFunctionRef<bool(const FWS2FusionIngredient&)>;

	/** Validates the whole inventory before committing a single copy-on-success
	 * transaction. The target's base stays primary and the source is consumed;
	 * previously fused ingredients keep their order and original tiers. */
	WS2CORE_API EResult TryFuse(TArray<FSlot>& Slots, int32 Target, int32 Source, bool bEnabled,
		FValidateIngredient IsAllowed);

	/** Validate persisted donor metadata, including cross-slot uniqueness. */
	WS2CORE_API EResult ValidateInventory(const TArray<FSlot>& Slots, FValidateIngredient IsAllowed);

	/** Build a bounded effect profile without mutating shipping weapon rows.
	 * The primary weapon retains its own attack type and timing. */
	WS2CORE_API WS2::FWeaponTier BuildTier(const WS2::FWeaponTier& Base, TConstArrayView<WS2::FWeaponTier> Donors,
		const FRecipe* Recipe = nullptr);

	/** Short German list of what the fused profile gains over the unfused base row.
	 * Empty when the fusion adds nothing measurable. */
	WS2CORE_API FString DescribeGains(const WS2::FWeaponTier& Base, const WS2::FWeaponTier& Fused);

	/** Gains the merge of Target + Source would add, computed on a copy through
	 * TryFuse, MatchRecipe, BuildTier and DescribeGains - the same data the real
	 * fusion applies. Empty when the two slots cannot be fused. */
	WS2CORE_API FString PreviewFusionGains(TConstArrayView<FSlot> Slots, int32 Target, int32 Source,
		bool bEnabled, FValidateIngredient IsAllowed);

	/** Gains of one named recipe built from owned ingredient tiers when present
	 * (catalog tier 0 otherwise). Used by the recipe list before the fusion. */
	WS2CORE_API FString PreviewRecipeGains(const FRecipe& Recipe, TConstArrayView<FSlot> Slots);

	/** True when RecipeId names an existing recipe and the profile has built it. */
	WS2CORE_API bool IsRecipeDiscovered(const FString& RecipeId, TConstArrayView<FString> DiscoveredIds);

	/** Distinct discovered ids that match an existing recipe; never counts unknown ids. */
	WS2CORE_API int32 CountDiscoveredRecipes(TConstArrayView<FString> DiscoveredIds);

	/** Records a real recipe id once; returns true when the list changed. */
	WS2CORE_API bool RecordDiscoveredRecipe(TArray<FString>& DiscoveredIds, const FString& RecipeId);

	/** Keeps only ids of existing recipes, unique and in recipe order. */
	WS2CORE_API void NormalizeDiscoveredRecipes(TArray<FString>& DiscoveredIds);
}
