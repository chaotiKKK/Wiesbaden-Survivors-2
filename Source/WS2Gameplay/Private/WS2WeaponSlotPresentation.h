#pragma once

#include "WS2WeaponVisualTypes.h"

namespace WS2WeaponSlotPresentation
{
	// Used only for presentation. Actual targeting and emitter geometry are
	// computed independently by the weapon/gameplay path.
	inline FVector2D Facing(const TArray<FWS2WeaponSlotFacing>& Slots, int32 Slot,
		FName WeaponId, const FVector2D& Fallback)
	{
		if (Slots.IsValidIndex(Slot) && !WeaponId.IsNone() && Slots[Slot].WeaponId == WeaponId
			&& !Slots[Slot].Direction.IsNearlyZero())
		{
			return Slots[Slot].Direction.GetSafeNormal();
		}
		return Fallback.GetSafeNormal();
	}
}
