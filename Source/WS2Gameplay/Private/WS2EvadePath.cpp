#include "WS2EvadePath.h"

#include "WS2Arena.h"

namespace
{
	double LimitToBounds(double Origin, double Direction, double Minimum, double Maximum, double Distance)
	{
		if (Direction > 0.0)
		{
			return FMath::Min(Distance, (Maximum - Origin) / Direction);
		}
		if (Direction < 0.0)
		{
			return FMath::Min(Distance, (Minimum - Origin) / Direction);
		}
		return Distance;
	}

	// Match ResolveCircle's strict overlap. Travelling along a face or brushing a
	// corner is legal, while a ray starting inside enters at distance zero.
	bool ClipEvadeOpenAxis(double Origin, double Direction, double Minimum, double Maximum, double& Entry, double& Exit)
	{
		if (Direction == 0.0)
		{
			return Minimum < Origin && Origin < Maximum;
		}
		const double First = (Minimum - Origin) / Direction;
		const double Second = (Maximum - Origin) / Direction;
		Entry = FMath::Max(Entry, FMath::Min(First, Second));
		Exit = FMath::Min(Exit, FMath::Max(First, Second));
		return Entry < Exit;
	}
}

double WS2EvadePath::ClearDistance(const AWS2Arena& Arena, const FVector2D& Start, const FVector2D& Direction,
	double Distance, double Radius)
{
	const FVector2D Extent = Arena.GetExtent();
	if (!FMath::IsFinite(Start.X) || !FMath::IsFinite(Start.Y) ||
		!FMath::IsFinite(Direction.X) || !FMath::IsFinite(Direction.Y) ||
		!FMath::IsFinite(Distance) || Distance <= 0.0 ||
		!FMath::IsFinite(Radius) || Radius < 0.0 || Radius > FMath::Min(Extent.X, Extent.Y) * 0.5)
	{
		return 0.0;
	}

	const FVector2D Heading = Direction.GetSafeNormal();
	if (Heading.IsNearlyZero())
	{
		return 0.0;
	}

	const float CollisionRadius = static_cast<float>(Radius);
	const FVector2D Minimum = Arena.ClampToBounds(FVector2D::ZeroVector, CollisionRadius);
	const FVector2D Maximum = Arena.ClampToBounds(Extent, CollisionRadius);
	if (Start.X < Minimum.X || Start.X > Maximum.X || Start.Y < Minimum.Y || Start.Y > Maximum.Y)
	{
		return 0.0;
	}

	double Clear = LimitToBounds(Start.X, Heading.X, Minimum.X, Maximum.X, Distance);
	Clear = LimitToBounds(Start.Y, Heading.Y, Minimum.Y, Maximum.Y, Clear);
	for (const AWS2Arena::FBlock& Block : Arena.Blocks)
	{
		double Entry = 0.0;
		double Exit = Clear;
		if (ClipEvadeOpenAxis(Start.X, Heading.X, Block.Min.X - CollisionRadius, Block.Max.X + CollisionRadius, Entry, Exit) &&
			ClipEvadeOpenAxis(Start.Y, Heading.Y, Block.Min.Y - CollisionRadius, Block.Max.Y + CollisionRadius, Entry, Exit))
		{
			Clear = Entry;
		}
	}

	// Leave a tiny margin after clipping so reconstructing the endpoint from the
	// distance cannot round it into a blocker or past the arena boundary.
	constexpr double ContactInset = 0.000001;
	return Clear < Distance ? FMath::Max(0.0, Clear - ContactInset) : Distance;
}
