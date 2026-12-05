#pragma once

#include "Math/UnrealMathUtility.h"

namespace WS2AbilityTuning
{
	// Each 12 points subtracts 12 percent of the remaining cooldown.
	inline float CooldownFactor(float Points)
	{
		return FMath::Pow(0.88f, FMath::Max(0.f, Points) / 12.f);
	}
}
