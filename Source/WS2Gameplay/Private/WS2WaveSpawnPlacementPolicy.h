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

	inline constexpr double LateContactActionTime = 0.40;

	inline double LateContactReach(double EnemyRadius)
	{
		return 210.0 + EnemyRadius;
	}

	struct FLateContactWindow
	{
		double DistanceLimit = 0.0;

		bool IsActive() const { return DistanceLimit > 0.0; }

		double NearSampleLimit(double SafeMinimum, double StandardLimit) const
		{
			return IsActive() ? std::clamp(DistanceLimit, SafeMinimum + 4.0, StandardLimit) : StandardLimit;
		}

		double Shortfall(double Distance, bool bClearApproach) const
		{
			return IsActive() ? std::max(0.0, Distance - DistanceLimit) + (bClearApproach ? 0.0 : 120.0) : 0.0;
		}
	};

	inline FLateContactWindow LateContactWindow(bool bGroundContact, int32 QueuedEnemies,
		double Speed, double Radius, double SecondsAfterWarning)
	{
		// At most two full 4–5 enemy beats. Faster or ranged threats use the usual geometry.
		if (!bGroundContact || QueuedEnemies > 10 || Speed > 110.0)
		{
			return {};
		}
		return {LateContactReach(Radius) + std::max(0.0, SecondsAfterWarning - LateContactActionTime) * Speed};
	}
}
