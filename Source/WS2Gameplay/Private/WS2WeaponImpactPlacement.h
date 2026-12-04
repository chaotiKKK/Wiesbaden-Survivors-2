#pragma once

#include "CoreMinimal.h"

namespace WS2WeaponImpactPlacement
{
	bool Intersects(const FBox2D& Footprint, TConstArrayView<FBox2D> Protected);
	bool KeepsVisibleArea(const FBox2D& Before, const FBox2D& After, const FBox2D& Viewport);
	TOptional<FVector2D> FindOffset(const FBox2D& Footprint, const FBox2D& Viewport,
		TConstArrayView<FBox2D> Protected, const FVector2D& Preferred, double PixelScale,
		TFunctionRef<bool(const FVector2D&)> ConfirmProjection);
}
