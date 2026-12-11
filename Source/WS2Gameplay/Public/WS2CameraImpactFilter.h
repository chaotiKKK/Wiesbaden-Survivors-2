#pragma once

#include "CoreMinimal.h"

namespace WS2CameraImpact
{
	inline bool ShouldApply(int32 ShooterPlayerId, int32 LocalPlayerId)
	{
		return ShooterPlayerId == -1 || ShooterPlayerId == LocalPlayerId;
	}
}
