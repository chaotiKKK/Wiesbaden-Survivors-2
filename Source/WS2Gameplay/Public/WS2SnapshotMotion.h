#pragma once

#include "Math/UnrealMathUtility.h"
#include "Math/Vector.h"

namespace WS2SnapshotMotion
{
	inline constexpr double SnapshotInterval = 0.05;

	struct FPose
	{
		FVector Position = FVector::ZeroVector;
		double Heading = 0.0;
		double Pitch = 0.0;
	};

	inline double BlendDuration(double PreviousSampleAt, double SampleAt, double PreviousArrivalAt, double ArrivalAt)
	{
		if (PreviousSampleAt <= 0.0 || SampleAt <= PreviousSampleAt)
		{
			return 0.0;
		}
		const double ArrivalInterval = PreviousArrivalAt > 0.0 ? ArrivalAt - PreviousArrivalAt : 0.0;
		// One 60 Hz render frame of headroom keeps ordinary arrival jitter from visibly stopping a pose.
		constexpr double ArrivalHeadroom = 1.0 / 60.0;
		const double UpdateInterval = FMath::Max3(SnapshotInterval, SampleAt - PreviousSampleAt, ArrivalInterval);
		return FMath::Min(UpdateInterval + ArrivalHeadroom, 0.10);
	}

	inline double Progress(double Age, double Duration)
	{
		return Duration > 0.0 ? FMath::Clamp(Age / Duration, 0.0, 1.0) : 1.0;
	}

	inline FPose Interpolate(const FPose& From, const FPose& To, double Alpha)
	{
		return {FMath::Lerp(From.Position, To.Position, Alpha),
			FMath::UnwindDegrees(From.Heading + FMath::FindDeltaAngleDegrees(From.Heading, To.Heading) * Alpha),
			FMath::Lerp(From.Pitch, To.Pitch, Alpha)};
	}

	inline FPose EnemyBlendOrigin(const FPose& Target, const FPose* Displayed)
	{
		constexpr double MaxContinuousStep = 96.0;
		return Displayed && FVector::DistSquared(Displayed->Position, Target.Position) <= FMath::Square(MaxContinuousStep)
			? *Displayed : Target;
	}

	inline FVector PawnBlendOrigin(const FVector& Target, const FVector& Displayed)
	{
		constexpr double SnapDistance = 110.0;
		return FVector::DistSquared(Displayed, Target) <= FMath::Square(SnapDistance) ? Displayed : Target;
	}
}
