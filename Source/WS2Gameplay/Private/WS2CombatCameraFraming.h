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
	// Camera-only boss framing: pull back far enough that the tall close boss
	// mesh stays below the full top HUD stack (wave card, boss ability panel and
	// boss warning card) while the player stays centered. The boss mesh rises
	// well above its ground anchor, so the anchor sits near 0.17 of the half
	// frame; the rendered mesh silhouette (rotation, bob, wind-up) still clears
	// the measured HUD band by a margin in every tested aspect ratio.
	// At 180-280 units this turns the view into a boss overview on purpose.
	// Beyond BossFramingCloseRange the pull-back fades out and is gone by
	// BossFramingFadeRange, so a distant boss leaves the frame and the HUD arrow
	// leads the player again. Spawn forecasting keeps using BossExtraHeight, so
	// gameplay stays unchanged.
	inline constexpr double BossFramingExtraHeight = 3.2;
	inline constexpr double BossFramingSafeX = 0.17;
	inline constexpr double BossFramingSafeY = 0.82;
	inline constexpr double BossFramingCloseRange = 280.0;
	inline constexpr double BossFramingFadeRange = 390.0;
	// Fallback band below the full top HUD stack (wave card, boss ability panel
	// and boss warning card), used only until the HUD has rendered its real
	// stack geometry. In normal play the live HUD measurement wins, so the band
	// follows interface scale, text wrapping and aspect ratio in every format.
	inline constexpr double BossHudTopSafeFraction = 0.32;
	// Extra clearance between the measured HUD stack bottom and the guide band.
	inline constexpr double BossHudStackMarginFraction = 0.01;
	// Bounty elites keep the modest centered-era pull-back.
	inline constexpr double EliteFramingExtraHeight = BossExtraHeight;
	inline constexpr double EliteFramingSafeX = 1.0;
	inline constexpr double EliteFramingSafeY = 1.33;
	inline double BossDollyExtra(bool bNamedBoss, double SeparationDistance)
	{
		if (!bNamedBoss)
		{
			return EliteFramingExtraHeight;
		}
		const double Close = 1.0 - FMath::SmoothStep(BossFramingCloseRange, BossFramingFadeRange, SeparationDistance);
		return FMath::Lerp(EliteFramingExtraHeight, BossFramingExtraHeight, Close);
	}
	inline double BossDollySafeX(bool bNamedBoss)
	{
		return bNamedBoss ? BossFramingSafeX : EliteFramingSafeX;
	}
	inline double BossDollySafeY(bool bNamedBoss)
	{
		return bNamedBoss ? BossFramingSafeY : EliteFramingSafeY;
	}
	// Version 1.1.43 used 0.90 (10 percent closer than the original fit).
	// The follow view is now another 20 percent closer (0.90 * 0.80 = 0.72).
	inline constexpr double PreviousCameraDistanceScale = 0.90;
	inline constexpr double CameraCloserScale = 0.80;
	inline constexpr double CameraDistanceScale = PreviousCameraDistanceScale * CameraCloserScale;
	// Third person follows the same 20 percent closer rule (430/235/70 cm).
	inline constexpr double ThirdPersonDistance = 430.0 * CameraCloserScale;
	inline constexpr double ThirdPersonHeight = 235.0 * CameraCloserScale;
	inline constexpr double ThirdPersonAimHeight = 70.0 * CameraCloserScale;
	// Top-down framing stays well above this height; third person sits near 190 cm.
	inline constexpr double TopDownMinHeight = 1000.0;
	// Wall/house fallback: when the lens is squeezed close to the player, the
	// camera rises smoothly to this overhead offset so the hero stays readable.
	inline constexpr double ThirdPersonBlockedHeight = 820.0;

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

	/** Close-boss dolly: base height plus the pull-back needed to keep the pair inside the frame. */
	inline double BossDollyFrameHeight(double BaseHeight, const FVector2D& Separation, const FFrameReach& UnitReach,
		double SafeX, double SafeY, double DollyExtra)
	{
		const double VerticalReach = Separation.X >= 0.0 ? UnitReach.X.Positive : UnitReach.X.Negative;
		const double SideReach = Separation.Y >= 0.0 ? UnitReach.Y.Positive : UnitReach.Y.Negative;
		const double PairHeight = FMath::Max(
			FMath::Abs(Separation.X) / FMath::Max(0.01, VerticalReach * SafeX),
			FMath::Abs(Separation.Y) / FMath::Max(0.01, SideReach * SafeY));
		const double Dolly = FMath::Clamp(PairHeight - BaseHeight, 0.0, BaseHeight * DollyExtra);
		return BaseHeight + Dolly;
	}

	inline double VerticalHalfTangent()
	{
		static const double Tangent = FMath::Tan(FMath::DegreesToRadians(ReferenceFov * 0.5)) / ReferenceAspect;
		return Tangent;
	}

	inline double HeightForScale(const FVector2D& Extent, int32 Alive, double BossBlend, bool bLegacy, double DistanceScale)
	{
		const double PanoramaWidth = FMath::Max(Extent.Y, Extent.X / ReferenceAspect);
		const double TacticalDensity = FMath::Clamp((Alive - 60.0) / 240.0, 0.0, 1.0);
		// Keep the normal combat view closer for longer: characters fill more of
		// small screens, while exceptionally dense waves and boss framing can
		// still pull back to retain the space needed to react.
		const double NearView = bLegacy ? 0.0 : (1.0 - BossBlend) * (1.0 - FMath::SmoothStep(18.0, 200.0, static_cast<double>(Alive)));
		const double ArenaShare = 0.53 * (1.0 + TacticalDensity * 0.14) - 0.15 * NearView;
		return PanoramaWidth * ArenaShare / (VerticalHalfTangent() * ReferenceAspect) * DistanceScale;
	}

	inline double Height(const FVector2D& Extent, int32 Alive, double BossBlend, bool bLegacy = false)
	{
		return HeightForScale(Extent, Alive, BossBlend, bLegacy, CameraDistanceScale);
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
