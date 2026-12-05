#pragma once

#include "CoreMinimal.h"

namespace WS2HitMarkerPlacement
{
	struct FNormalMarker
	{
		FVector2D Tip;
		FVector2D Left;
		FVector2D Right;
	};

	// Zero is reserved for damage without an incoming direction.
	uint8 EncodeHeading(const FVector2D& Incoming);
	FNormalMarker NormalMarker(uint8 Heading, double Size, float Strength);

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
