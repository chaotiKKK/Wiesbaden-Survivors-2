#pragma once

#include "CoreMinimal.h"
#include "WS2EnemyMeleeTypes.h"

class AWS2Arena;

namespace WS2EnemyMelee
{
	struct FProfile
	{
		float Windup = 0.f;
		float Recovery = 0.f;
		float Reach = 0.f;
		float HalfWidth = 0.f;

		// Add the intended player's body radius when deciding to start a warning.
		float StartRange = 0.f;
	};

	const FProfile& Profile(EWS2MeleeKind Kind);

	// The radii are non-negative. Exact tangency between the capsule and body counts as a hit.
	bool Contains(const FVector2D& Start, const FVector2D& End, double HalfWidth,
		const FVector2D& Target, double TargetRadius);

	// Test the current arena rectangles. Touching an obstacle's boundary is allowed.
	bool IsClear(const AWS2Arena& Arena, const FVector2D& Start, const FVector2D& End);
}
