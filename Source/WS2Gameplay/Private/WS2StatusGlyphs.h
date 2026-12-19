#pragma once

#include "CoreMinimal.h"

/**
 * Fixed monochrome status symbols on the enemy ground ring.
 *
 * The shapes deliberately differ by silhouette, not only by colour, so poison,
 * burn, slow, mark, stun and brittle stay distinguishable with colour vision
 * deficiency and on small screens. Geometry is normalised to [-1, 1] in the ground ring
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
		Brittle,
		Count
	};

	constexpr int32 StatusCount = static_cast<int32>(EStatus::Count);

	/** Segments of the non-status pressure ring that fills around the ground ring. */
	constexpr int32 PressureRingSegments = 12;
	/** Short visual pressure-gain pulse; presentation only, never gameplay state. */
	constexpr float PressurePulseSeconds = 0.22f;

	/** Shared ground-ring geometry: pressure sits in an inner lane, clear of the status ring. */
	struct FPressureRingLayout
	{
		float StatusRadius = 24.f;
		float StatusThickness = 3.4f;
		float PressureRadius = 19.5f;
		float PressureThickness = 2.4f;
		float Gap = 1.6f;
	};

	/** One glyph bar from A to B in normalised ring-plane coordinates. */
	struct FBar
	{
		FVector2D A = FVector2D::ZeroVector;
		FVector2D B = FVector2D::ZeroVector;
	};

	TArray<FBar> Build(EStatus Status);
	const TCHAR* Label(EStatus Status);
	const TCHAR* ShapeSignature(EStatus Status);
	/** Filled part (0..1) of one pressure-ring segment for a total fill fraction. */
	float PressureSegmentCoverage(float Fraction, int32 Segment);
	/** Derives both ring lanes from the body radius so the bands never overlap. */
	FPressureRingLayout PressureRingLayout(float Radius);
	/** Network/display encoding: 0 = empty or brittle, 1..255 = 0.4 %..100 % of the threshold. */
uint8 EncodePressurePct(float Fraction);
	float DecodePressurePct(uint8 Pct);
	/** 1 at gain, falling linearly to 0 after PressurePulseSeconds. */
	float PressurePulseEnvelope(float RemainingSeconds);
	/** Advances the remaining pulse time; no return value, read PressurePulseEnvelope when drawing. */
	void TickPressurePulse(float& RemainingSeconds, float DeltaSeconds);
}
