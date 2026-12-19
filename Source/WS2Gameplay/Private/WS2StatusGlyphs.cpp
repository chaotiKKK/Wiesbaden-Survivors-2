#include "WS2StatusGlyphs.h"

namespace
{
	const TCHAR* const StatusGlyphLabels[WS2StatusGlyphs::StatusCount] = {
		TEXT("Gift"), TEXT("Brand"), TEXT("Verlangsamt"), TEXT("Markiert"), TEXT("Betäubt"), TEXT("Brüchig")};
	const TCHAR* const Signatures[WS2StatusGlyphs::StatusCount] = {
		TEXT("pips:3"), TEXT("triangle:3"), TEXT("square:4"), TEXT("cross:2"), TEXT("equals:2"), TEXT("shard:3")};

	void AddBar(TArray<WS2StatusGlyphs::FBar>& Bars, double AX, double AY, double BX, double BY)
	{
		Bars.Add({ FVector2D(AX, AY), FVector2D(BX, BY) });
	}

	void AddPip(TArray<WS2StatusGlyphs::FBar>& Bars, double X, double Y)
	{
		// Pips use a short segment; the renderer draws short segments as squares.
		AddBar(Bars, X - 0.10, Y, X + 0.10, Y);
	}
}

TArray<WS2StatusGlyphs::FBar> WS2StatusGlyphs::Build(EStatus Status)
{
	TArray<FBar> Bars;
	switch (Status)
	{
	case EStatus::Poison:
		// Three dots in a triangular cluster.
		AddPip(Bars, -0.28, -0.44);
		AddPip(Bars, -0.28, 0.44);
		AddPip(Bars, 0.40, 0.0);
		break;
	case EStatus::Burn:
	{
		// Triangle outline.
		const double TopX = 0.72, TopY = 0.0;
		const double LeftX = -0.56, LeftY = -0.68;
		const double RightX = -0.56, RightY = 0.68;
		AddBar(Bars, TopX, TopY, RightX, RightY);
		AddBar(Bars, RightX, RightY, LeftX, LeftY);
		AddBar(Bars, LeftX, LeftY, TopX, TopY);
		break;
	}
	case EStatus::Slow:
		// Square outline.
		AddBar(Bars, 0.64, 0.64, -0.64, 0.64);
		AddBar(Bars, -0.64, 0.64, -0.64, -0.64);
		AddBar(Bars, -0.64, -0.64, 0.64, -0.64);
		AddBar(Bars, 0.64, -0.64, 0.64, 0.64);
		break;
	case EStatus::Mark:
		// Cross (X).
		AddBar(Bars, -0.68, -0.68, 0.68, 0.68);
		AddBar(Bars, -0.68, 0.68, 0.68, -0.68);
		break;
	case EStatus::Stun:
		// Two parallel bars (=).
		AddBar(Bars, 0.34, -0.72, 0.34, 0.72);
		AddBar(Bars, -0.34, -0.72, -0.34, 0.72);
		break;
	case EStatus::Brittle:
		// Open wedge with a diagonal crack through the middle: a broken shard.
		AddBar(Bars, 0.70, 0.0, -0.58, -0.66);
		AddBar(Bars, 0.70, 0.0, -0.58, 0.66);
		AddBar(Bars, 0.22, -0.06, -0.52, 0.28);
		break;
	default:
		break;
	}
	return Bars;
}

const TCHAR* WS2StatusGlyphs::Label(EStatus Status)
{
	const int32 Index = static_cast<int32>(Status);
	return StatusGlyphLabels[Index >= 0 && Index < StatusCount ? Index : 0];
}

const TCHAR* WS2StatusGlyphs::ShapeSignature(EStatus Status)
{
	const int32 Index = static_cast<int32>(Status);
	return Signatures[Index >= 0 && Index < StatusCount ? Index : 0];
}

float WS2StatusGlyphs::PressureSegmentCoverage(float Fraction, int32 Segment)
{
	if (Segment < 0 || Segment >= PressureRingSegments)
	{
		return 0.f;
	}
	const float Scaled = FMath::Clamp(Fraction, 0.f, 1.f) * PressureRingSegments;
	return FMath::Clamp(Scaled - Segment, 0.f, 1.f);
}

WS2StatusGlyphs::FPressureRingLayout WS2StatusGlyphs::PressureRingLayout(float Radius)
{
	const float SafeRadius = FMath::Max(0.f, Radius);
	FPressureRingLayout Layout;
	Layout.StatusRadius = FMath::Max(24.f, SafeRadius * 1.9f + 4.f);
	Layout.StatusThickness = FMath::Clamp(SafeRadius * 0.20f, 3.4f, 6.5f);
	Layout.PressureThickness = FMath::Clamp(SafeRadius * 0.14f, 2.4f, 4.2f);
	Layout.Gap = 1.6f;
	Layout.PressureRadius = Layout.StatusRadius - Layout.StatusThickness * 0.5f
		- Layout.Gap - Layout.PressureThickness * 0.5f;
	return Layout;
}

uint8 WS2StatusGlyphs::EncodePressurePct(float Fraction)
{
	const float Clamped = FMath::Clamp(Fraction, 0.f, 1.f);
	if (Clamped <= 1.e-5f)
	{
		return 0;
	}
	return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Clamped * 255.f), 1, 255));
}

float WS2StatusGlyphs::DecodePressurePct(uint8 Pct)
{
	return static_cast<float>(Pct) / 255.f;
}

float WS2StatusGlyphs::PressurePulseEnvelope(float RemainingSeconds)
{
	return FMath::Clamp(RemainingSeconds / PressurePulseSeconds, 0.f, 1.f);
}

void WS2StatusGlyphs::TickPressurePulse(float& RemainingSeconds, float DeltaSeconds)
{
	RemainingSeconds = FMath::Max(0.f, RemainingSeconds - FMath::Max(0.f, DeltaSeconds));
}
