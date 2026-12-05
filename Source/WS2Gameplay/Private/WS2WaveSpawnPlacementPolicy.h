#pragma once

#include "CoreMinimal.h"
#include <algorithm>
#include <cmath>

namespace WS2::SpawnPlacement
{
	// This is an estimate, not the actual client camera frustum.
	inline bool OutsideEstimatedView(const FVector2D& Position, const FVector2D& Player,
		const FVector2D& HalfView, double Margin)
	{
		const double SafeMargin = std::max(0.0, Margin);
		return std::abs(Position.X - Player.X) > HalfView.X + SafeMargin
			|| std::abs(Position.Y - Player.Y) > HalfView.Y + SafeMargin;
	}

	// This ranks candidates and deliberately never rejects one: fallback safety
	// still belongs to the existing arena and player-distance checks.
	inline double VisibilityPenalty(int32 EstimatedViews)
	{
		return std::max(0, EstimatedViews) * 2000.0;
	}
}
