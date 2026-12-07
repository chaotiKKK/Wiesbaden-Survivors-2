#include "WS2WeaponImpactPlacement.h"

WS2WeaponImpactPlacement::FContact WS2WeaponImpactPlacement::ProjectileContact(const FVector2D& EnemyCenter,
	double EnemyRadius, const FVector2D& ProjectileCenter, const FVector2D& Incoming)
{
	const FVector2D Flight = Incoming.GetSafeNormal();
	FVector2D Normal = (ProjectileCenter - EnemyCenter).GetSafeNormal();
	if (Normal.IsNearlyZero() || FVector2D::DotProduct(Flight, Normal) > UE_DOUBLE_KINDA_SMALL_NUMBER)
	{
		// Initial overlap can leave the projectile center on the far side.
		Normal = -Flight;
	}
	const FVector2D Ricochet = Flight - Normal * (2.0 * FVector2D::DotProduct(Flight, Normal));
	return {EnemyCenter + Normal * EnemyRadius, Ricochet};
}

bool WS2WeaponImpactPlacement::Intersects(const FBox2D& Footprint, TConstArrayView<FBox2D> Protected)
{
	for (const FBox2D& Rect : Protected)
	{
		if (Footprint.Intersect(Rect))
		{
			return true;
		}
	}
	return false;
}

bool WS2WeaponImpactPlacement::KeepsVisibleArea(const FBox2D& Before, const FBox2D& After, const FBox2D& Viewport)
{
	if (Viewport.IsInside(Before))
	{
		return Viewport.IsInside(After);
	}
	const auto VisibleFraction = [&](const FBox2D& Rect)
	{
		const double Width = FMath::Max(0.0, FMath::Min(Rect.Max.X, Viewport.Max.X) - FMath::Max(Rect.Min.X, Viewport.Min.X));
		const double Height = FMath::Max(0.0, FMath::Min(Rect.Max.Y, Viewport.Max.Y) - FMath::Max(Rect.Min.Y, Viewport.Min.Y));
		return (Width * Height) / FMath::Max(Rect.GetArea(), UE_DOUBLE_SMALL_NUMBER);
	};
	return VisibleFraction(After) >= VisibleFraction(Before);
}

TOptional<FVector2D> WS2WeaponImpactPlacement::FindOffset(const FBox2D& Footprint, const FBox2D& Viewport,
	TConstArrayView<FBox2D> Protected, const FVector2D& Preferred, double PixelScale,
	TFunctionRef<bool(const FVector2D&)> ConfirmProjection)
{
	if (!Intersects(Footprint, Protected))
	{
		return FVector2D::ZeroVector;
	}
	const FVector2D Forward = Preferred.IsNearlyZero() ? FVector2D(1.0, 0.0) : Preferred.GetSafeNormal();
	const double Angles[] = {0.0, -30.0, 30.0, -60.0, 60.0, -90.0, 90.0, -135.0, 135.0, 180.0};
	for (double Distance = 3.0; Distance <= 24.0; Distance += 3.0)
	{
		for (const double Angle : Angles)
		{
			const FVector2D Offset = Forward.GetRotated(Angle) * (Distance * PixelScale);
			const FBox2D Candidate(Footprint.Min + Offset, Footprint.Max + Offset);
			if (Viewport.IsInside(Candidate.GetCenter()) && KeepsVisibleArea(Footprint, Candidate, Viewport)
				&& !Intersects(Candidate, Protected)
				&& ConfirmProjection(Offset))
			{
				return Offset;
			}
		}
	}
	return {};
}
