#include "WS2StatusGlyphs.h"

namespace
{
	const TCHAR* const StatusGlyphLabels[WS2StatusGlyphs::StatusCount] = {
		TEXT("Gift"), TEXT("Brand"), TEXT("Verlangsamt"), TEXT("Markiert"), TEXT("Betäubt")};
	const TCHAR* const Signatures[WS2StatusGlyphs::StatusCount] = {
		TEXT("pips:3"), TEXT("triangle:3"), TEXT("square:4"), TEXT("cross:2"), TEXT("equals:2")};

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
