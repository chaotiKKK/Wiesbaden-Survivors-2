#pragma once

#include "CoreMinimal.h"

class AWS2Arena;

namespace WS2EvadePath
{
	/** Returns the safe travel distance in centimetres along Direction, in arena coordinates. */
	double ClearDistance(const AWS2Arena& Arena, const FVector2D& Start, const FVector2D& Direction,
		double Distance, double Radius);
}
