#include "WS2ProjectileCover.h"

namespace
{
	bool InsideOpenBox(const FVector2D& Point, const FVector2D& Min, const FVector2D& Max)
	{
		return Point.X > Min.X && Point.X < Max.X && Point.Y > Min.Y && Point.Y < Max.Y;
	}

	bool ClipOpenAxis(double Origin, double Delta, double Min, double Max, const FVector2D& Axis,
		double& Entry, double& Exit, FVector2D& Normal)
	{
		// Keep the same strict overlap as ResolveCircle and the enemy line-of-sight queries.
		if (Delta == 0.0)
		{
			return Origin > Min && Origin < Max;
		}

		const double EnterAxis = ((Delta > 0.0 ? Min : Max) - Origin) / Delta;
		const double ExitAxis = ((Delta > 0.0 ? Max : Min) - Origin) / Delta;
		if (EnterAxis > Entry)
		{
			Entry = EnterAxis;
			Normal = Delta > 0.0 ? -Axis : Axis;
		}
		Exit = FMath::Min(Exit, ExitAxis);
		return Entry < Exit;
	}

	bool ContactsStartingBlock(const FVector2D& Start, const FVector2D& Delta, const FVector2D& Min,
		const FVector2D& Max, const AWS2Arena::FBlock& Block, FVector2D& Normal)
	{
		const double Depths[] = {Start.X - Min.X, Max.X - Start.X, Start.Y - Min.Y, Max.Y - Start.Y};
		const FVector2D Normals[] = {FVector2D(-1.0, 0.0), FVector2D(1.0, 0.0),
			FVector2D(0.0, -1.0), FVector2D(0.0, 1.0)};
		int32 Closest = 0;
		for (int32 Face = 1; Face < UE_ARRAY_COUNT(Depths); ++Face)
		{
			if (Depths[Face] < Depths[Closest])
			{
				Closest = Face;
			}
		}

		// A muzzle in radius padding may continue past a face. An inward shot still
		// contacts at once, and a center inside solid cover must move toward an exit.
		const bool bInSolid = InsideOpenBox(Start, Block.Min, Block.Max);
		for (int32 Face = 0; Face < UE_ARRAY_COUNT(Normals); ++Face)
		{
			if (Depths[Face] == Depths[Closest])
			{
				const double OutwardTravel = FVector2D::DotProduct(Delta, Normals[Face]);
				if (OutwardTravel > 0.0 || (!bInSolid && OutwardTravel == 0.0))
				{
					return false;
				}
			}
		}

		Normal = Normals[Closest];
		return true;
	}

	FVector2D PointOnFace(const FVector2D& Center, const FVector2D& Normal, const AWS2Arena::FBlock& Block)
	{
		if (Normal.X != 0.0)
		{
			return FVector2D(Normal.X < 0.0 ? Block.Min.X : Block.Max.X,
				FMath::Clamp(Center.Y, Block.Min.Y, Block.Max.Y));
		}
		return FVector2D(FMath::Clamp(Center.X, Block.Min.X, Block.Max.X),
			Normal.Y < 0.0 ? Block.Min.Y : Block.Max.Y);
	}
}

bool WS2ProjectileCover::FirstContact(const FVector2D& From, const FVector2D& To, double Radius,
	TConstArrayView<AWS2Arena::FBlock> Blocks, FHit& OutHit)
{
	OutHit = {};
	const FVector2D Delta = To - From;
	if (From.ContainsNaN() || To.ContainsNaN() || Delta.ContainsNaN() || Delta == FVector2D::ZeroVector ||
		!FMath::IsFinite(Radius) || Radius < 0.0)
	{
		return false;
	}

	const FVector2D SegmentMin(FMath::Min(From.X, To.X), FMath::Min(From.Y, To.Y));
	const FVector2D SegmentMax(FMath::Max(From.X, To.X), FMath::Max(From.Y, To.Y));
	const FVector2D Padding(Radius, Radius);
	for (int32 Index = 0; Index < Blocks.Num(); ++Index)
	{
		const AWS2Arena::FBlock& Block = Blocks[Index];
		const FVector2D Min = Block.Min - Padding;
		const FVector2D Max = Block.Max + Padding;
		if (Min.X >= Max.X || Min.Y >= Max.Y || SegmentMax.X < Min.X || SegmentMin.X > Max.X ||
			SegmentMax.Y < Min.Y || SegmentMin.Y > Max.Y)
		{
			continue;
		}

		double Entry = 0.0;
		FVector2D Normal = FVector2D::ZeroVector;
		if (InsideOpenBox(From, Min, Max))
		{
			if (!ContactsStartingBlock(From, Delta, Min, Max, Block, Normal))
			{
				continue;
			}
		}
		else
		{
			// Leave the interval unbounded during clipping so an inward hit at t=1 is
			// distinguishable from a segment that only brushes a face or corner.
			Entry = -TNumericLimits<double>::Max();
			double Exit = TNumericLimits<double>::Max();
			if (!ClipOpenAxis(From.X, Delta.X, Min.X, Max.X, FVector2D(1.0, 0.0), Entry, Exit, Normal) ||
				!ClipOpenAxis(From.Y, Delta.Y, Min.Y, Max.Y, FVector2D(0.0, 1.0), Entry, Exit, Normal) ||
				Entry < 0.0 || Entry > 1.0)
			{
				continue;
			}
		}

		if (OutHit.BlockIndex == INDEX_NONE || Entry < OutHit.Time)
		{
			OutHit.Time = Entry;
			OutHit.Normal = Normal;
			OutHit.Point = PointOnFace(From + Delta * Entry, Normal, Block);
			OutHit.BlockIndex = Index;
			if (Entry == 0.0)
			{
				break;
			}
		}
	}

	return OutHit.BlockIndex != INDEX_NONE;
}
