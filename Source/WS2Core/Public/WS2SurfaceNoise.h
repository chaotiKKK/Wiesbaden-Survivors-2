#pragma once

#include "CoreMinimal.h"

/**
 * Deterministic procedural value noise for the arena floor wash.
 * Pure math (no RNG state) so automation tests and both render paths agree.
 */
namespace WS2SurfaceNoise
{
	/** Smooth value noise in [0, 1] on the integer lattice. */
	WS2CORE_API float Value(float X, float Y);
	/** Two octaves of Value, still in [0, 1]. */
	WS2CORE_API float Fbm(float X, float Y);
	/**
	 * Multiplier in [0.80, 1.00] for the floor wash alpha. The wash keeps its
	 * radial centre-to-rim gradient; the noise only breaks the flat fill into
	 * soft organic blotches.
	 */
	WS2CORE_API float WashAlphaScale(float U, float V);
	/** Small RGB offset in [-1, 1] applied to the wash tint. */
	WS2CORE_API float WashTintShift(float U, float V);
}
