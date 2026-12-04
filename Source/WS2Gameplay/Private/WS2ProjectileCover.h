#pragma once

#include "Containers/ArrayView.h"
#include "WS2Arena.h"

namespace WS2ProjectileCover
{
	struct FHit
	{
		// Normalized time of the projectile center's contact with radius-expanded cover.
		double Time = 1.0;
		FVector2D Normal = FVector2D::ZeroVector;
		// Point on the unpadded block face for impact presentation.
		FVector2D Point = FVector2D::ZeroVector;
		int32 BlockIndex = INDEX_NONE;
	};

	constexpr float FriendlyRadius(float BlastRadius) { return BlastRadius > 0.f ? 11.f : 9.f; }

	/** Sweeps arena-local coordinates against the supplied current block bounds. */
	bool FirstContact(const FVector2D& From, const FVector2D& To, double Radius,
		TConstArrayView<AWS2Arena::FBlock> Blocks, FHit& OutHit);
}
