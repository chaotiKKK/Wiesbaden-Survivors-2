#pragma once

#include "WS2Data.h"
#include "WS2RunState.h"

namespace WS2MerchantDraw
{
	// Draws are independent of session revisions and other players' rerolls.
	TArray<FWS2ShopOffer> Draw(const WS2::FDatabase& Db, const FGuid& RunId, int32 Wave, int32 PlayerSlot,
		int32 Reroll, const WS2::FWeaponDef* Starter, TFunctionRef<bool(const WS2::FWeaponDef&, int32)> CanBuy,
		TFunctionRef<int32(const WS2::FWeaponDef&)> GetOwnedTier);
}
