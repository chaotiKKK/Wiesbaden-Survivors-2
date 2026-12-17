#pragma once

#include "CoreMinimal.h"

namespace WS2::CombatFraming
{
	inline constexpr double ReferenceAspect = 16.0 / 9.0;
	inline constexpr double ReferenceFov = 35.0;
	inline constexpr double GameplayPitch = 78.0;
	inline constexpr double LegacyPitch = 89.5;
	inline constexpr double SpawnEstimateAspect = 2.45;
	inline constexpr double BossExtraHeight = 0.12;
	// Combat readability: pull the top-down framing 10 percent closer than the
	// original arena fit, so bodies, effects and telegraphs read larger.
	inline constexpr double CameraDistanceScale = 0.90;

	struct FAxisReach
	{
		double Negative;
		double Positive;
		double EdgeNegative;
		double EdgePositive;
	};

	struct FFrameReach
	{
		FAxisReach X;
		FAxisReach Y;
	};

	inline double VerticalHalfTangent()
	{
		static const double Tangent = FMath::Tan(FMath::DegreesToRadians(ReferenceFov * 0.5)) / ReferenceAspect;
		return Tangent;
	}

	inline double Height(const FVector2D& Extent, int32 Alive, double BossBlend, bool bLegacy = false)
	{
		const double PanoramaWidth = FMath::Max(Extent.Y, Extent.X / ReferenceAspect);
		const double TacticalDensity = FMath::Clamp((Alive - 60.0) / 240.0, 0.0, 1.0);
		// Keep the normal combat view closer for longer: characters fill more of
		// small screens, while exceptionally dense waves and boss framing can
		// still pull back to retain the space needed to react.
		const double NearView = bLegacy ? 0.0 : (1.0 - BossBlend) * (1.0 - FMath::SmoothStep(18.0, 200.0, static_cast<double>(Alive)));
		const double ArenaShare = 0.53 * (1.0 + TacticalDensity * 0.14) - 0.15 * NearView;
		return PanoramaWidth * ArenaShare / (VerticalHalfTangent() * ReferenceAspect) * CameraDistanceScale;
	}

	inline FFrameReach GroundReach(const FVector2D& HalfTangent, double CameraHeight, double PlaneZ, const FVector& Forward)
	{
		const double DistanceAbovePlane = FMath::Max(1.0, CameraHeight - PlaneZ);
		if (Forward.X <= 0.01)
		{
			const FVector2D HalfVisible = HalfTangent * DistanceAbovePlane;
			return {{ HalfVisible.X, HalfVisible.X, HalfVisible.X, HalfVisible.X },
				{ HalfVisible.Y, HalfVisible.Y, HalfVisible.Y, HalfVisible.Y }};
		}

		// Intersect the top and bottom rays with a horizontal plane. The center ray
		// hits the chosen ground point even when the camera is angled.
		const double Down = -Forward.Z;
		const double Across = Forward.X;
		const double NearDepth = DistanceAbovePlane / (Down + HalfTangent.X * Across);
		const double FarDepth = DistanceAbovePlane / (Down - HalfTangent.X * Across);
		const double GroundOffset = CameraHeight * Across / Down;
		const double NearReach = GroundOffset - NearDepth * (Across - HalfTangent.X * Down);
		const double FarReach = FarDepth * (Across + HalfTangent.X * Down) - GroundOffset;
		const double NarrowSide = NearDepth * HalfTangent.Y;
		const double WideSide = FarDepth * HalfTangent.Y;
		return {{ NearReach, FarReach, NearReach, FarReach }, { NarrowSide, NarrowSide, WideSide, WideSide }};
	}

	inline FVector2D EstimatedHalfView(const FVector2D& Extent, int32 ForecastAlive, bool bBoss)
	{
		static const FVector Forward = FRotator(-GameplayPitch, 0.0, 0.0).Vector();
		const double HalfTan = VerticalHalfTangent();
		const double FramedHeight = Height(Extent, ForecastAlive, bBoss ? 1.0 : 0.0) * (bBoss ? 1.0 + BossExtraHeight : 1.0);
		const FFrameReach Reach = GroundReach(FVector2D(HalfTan, HalfTan * SpawnEstimateAspect), FramedHeight, 0.0, Forward);
		return FVector2D(FMath::Max(Reach.X.EdgeNegative, Reach.X.EdgePositive), Reach.Y.EdgePositive);
	}
}
