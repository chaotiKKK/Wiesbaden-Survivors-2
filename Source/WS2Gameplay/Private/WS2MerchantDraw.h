#pragma once

#include "WS2Data.h"
#include "WS2RunState.h"

namespace WS2MerchantDraw
{
	struct FOfferBias
	{
		FString SynergyClass;
		float Luck = 0.f;
		int32 MaterialBudget = MAX_int32;
		FString HeroId;
	};

	/** Merchant price for one weapon tier at a given wave. */
	WS2GAMEPLAY_API int32 WeaponShopPrice(int32 CatalogPrice, int32 Tier, int32 Wave);
	/** Material returned when a secondary weapon is recycled; tier 4 is 22. */
	WS2GAMEPLAY_API int32 SecondaryWeaponRefund(int32 Tier);

	// Draws are independent of session revisions and other players' rerolls.
	TArray<FWS2ShopOffer> Draw(const WS2::FDatabase& Db, const FGuid& RunId, int32 Wave, int32 PlayerSlot,
		int32 Reroll, const WS2::FWeaponDef* Starter, TFunctionRef<bool(const WS2::FWeaponDef&, int32)> CanBuy,
		TFunctionRef<int32(const WS2::FWeaponDef&)> GetOwnedTier, const FOfferBias& Bias = {});
}
