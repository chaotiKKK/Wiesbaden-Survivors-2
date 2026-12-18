#pragma once

#include "CoreMinimal.h"

/**
 * Fixed monochrome status symbols on the enemy ground ring.
 *
 * The shapes deliberately differ by silhouette, not only by colour, so poison,
 * burn, slow, mark and stun stay distinguishable with colour vision deficiency
 * and on small screens. Geometry is normalised to [-1, 1] in the ground ring
 * plane: X points to screen-up, Y to screen-right. Nothing here depends on time.
 */
namespace WS2StatusGlyphs
{
	enum class EStatus : uint8
	{
		Poison = 0,
		Burn,
		Slow,
		Mark,
		Stun,
		Count
	};

	constexpr int32 StatusCount = static_cast<int32>(EStatus::Count);

	/** One glyph bar from A to B in normalised ring-plane coordinates. */
	struct FBar
	{
		FVector2D A = FVector2D::ZeroVector;
		FVector2D B = FVector2D::ZeroVector;
	};

	TArray<FBar> Build(EStatus Status);
	const TCHAR* Label(EStatus Status);
	const TCHAR* ShapeSignature(EStatus Status);
}
