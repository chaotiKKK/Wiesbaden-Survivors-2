#include "WS2EnemyMelee.h"

#include "WS2Arena.h"

namespace
{
	bool ClipOpenAxis(double Origin, double Delta, double Min, double Max, double& Enter, double& Leave)
	{
		if (Delta == 0.0)
		{
			return Origin > Min && Origin < Max;
		}

		const double First = (Min - Origin) / Delta;
		const double Second = (Max - Origin) / Delta;
		Enter = FMath::Max(Enter, FMath::Min(First, Second));
		Leave = FMath::Min(Leave, FMath::Max(First, Second));
		return Enter < Leave;
	}
}

namespace WS2EnemyMelee
{
	const FProfile& Profile(EWS2MeleeKind Kind)
	{
		static constexpr FProfile Runner{0.29f, 0.78f, 55.f, 12.f, 24.f};
		static constexpr FProfile Walker{0.52f, 1.05f, 24.f, 23.f, 24.f};
		static constexpr FProfile None{};
		switch (Kind)
		{
		case EWS2MeleeKind::Runner:
			return Runner;
		case EWS2MeleeKind::Walker:
			return Walker;
		default:
			return None;
		}
	}

	bool Contains(const FVector2D& Start, const FVector2D& End, double HalfWidth,
		const FVector2D& Target, double TargetRadius)
	{
		const FVector2D Segment = End - Start;
		const double LengthSquared = Segment.SizeSquared();
		const double Along = LengthSquared > 0.0
			? FMath::Clamp(FVector2D::DotProduct(Target - Start, Segment) / LengthSquared, 0.0, 1.0)
			: 0.0;
		const FVector2D Closest = Start + Segment * Along;
		return FVector2D::DistSquared(Target, Closest) <= FMath::Square(HalfWidth + TargetRadius);
	}

	bool IsClear(const AWS2Arena& Arena, const FVector2D& Start, const FVector2D& End)
	{
		const FVector2D Delta = End - Start;
		const FVector2D SegmentMin(FMath::Min(Start.X, End.X), FMath::Min(Start.Y, End.Y));
		const FVector2D SegmentMax(FMath::Max(Start.X, End.X), FMath::Max(Start.Y, End.Y));
		for (const AWS2Arena::FBlock& Block : Arena.Blocks)
		{
			if (SegmentMax.X <= Block.Min.X || SegmentMin.X >= Block.Max.X ||
				SegmentMax.Y <= Block.Min.Y || SegmentMin.Y >= Block.Max.Y)
			{
				continue;
			}

			double Enter = 0.0;
			double Leave = 1.0;
			if (ClipOpenAxis(Start.X, Delta.X, Block.Min.X, Block.Max.X, Enter, Leave) &&
				ClipOpenAxis(Start.Y, Delta.Y, Block.Min.Y, Block.Max.Y, Enter, Leave))
			{
				return false;
			}
		}
		return true;
	}
}
