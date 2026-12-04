#pragma once

#include "CoreMinimal.h"

namespace WS2HitMarkerPlacement
{
	struct FBarPlacement
	{
		FVector Center;
		double Scale;
	};

	/** Moves a bar's top face along its view ray and returns the cube center and planar scale.
	 *  A zero camera requests orthographic placement. A non-finite reference returns zero scale.
	 */
	FBarPlacement Place(const FVector& Reference, const FVector& Camera, double TopZ, double Depth);
}
