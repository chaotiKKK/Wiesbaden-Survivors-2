#pragma once

#include "CoreMinimal.h"
#include "Math/RotationMatrix.h"

namespace WS2::CombatFraming
{
	inline constexpr double ReferenceAspect = 16.0 / 9.0;
	inline constexpr double ReferenceFov = 35.0;
	// One fixed, slightly tilted isometric 2.5D gameplay view for every mode.
	// The old 3rd-person close-up mode is gone; yaw turns the arena diagonally
	// on screen while pitch keeps the top-down readability of the HUD markers.
	inline constexpr double GameplayPitch = 55.0;
	inline constexpr double GameplayYaw = 30.0;
	inline constexpr double LegacyPitch = 89.5;
	inline constexpr double PreviousGameplayPitch = 78.0;
	inline constexpr double SpawnEstimateAspect = 2.45;
	inline constexpr double BossExtraHeight = 0.12;
	// Camera-only boss framing constants are kept for the legacy proof tools.
	// The shipped camera no longer zooms with alive counts, bosses or elites:
	// like Brotato it keeps one fixed distance and only pans with the player.
	inline constexpr double BossFramingExtraHeight = 3.2;
	inline constexpr double BossFramingSafeX = 0.17;
	inline constexpr double BossFramingSafeY = 0.82;
	inline constexpr double BossFramingCloseRange = 280.0;
	inline constexpr double BossFramingFadeRange = 390.0;
	inline constexpr double BossHudTopSafeFraction = 0.32;
	inline constexpr double BossHudStackMarginFraction = 0.01;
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
	// Fixed framing share of the reference panorama. The tilt compensation below
	// keeps the ray distance to the player equal to the calibrated 0.72 close
	// view, so characters and attack tells stay readable after tilting the view.
	// The reference dims match Content/Data/arenas.json (Kurpark 1900x1500).
	inline constexpr double ReferenceArenaWidth = 1900.0;
	inline constexpr double ReferenceArenaHeight = 1500.0;
	inline constexpr double ReferenceFocusZ = 42.0;
	inline constexpr double FixedArenaShare = 0.40;
	// User-selected zoom (CameraToggle binding / persisted option): the Brotato
	// style distance is the default; "wide" is a tactical pull-back only.
	inline constexpr double WideZoomScale = 1.18;
	// Edge clamp: the follow focus stops so the view never shows more than this
	// share of the visible ground span beyond any arena border. The hero stays
	// inside the footprint and never slides off screen.
	inline constexpr double ArenaOverhangFraction = 0.15;
	// Compatibility alias for older proof calculations.
	inline constexpr double ArenaEdgeClampFraction = ArenaOverhangFraction;
	// Compatibility constants still referenced by older proof captures. They no
	// longer describe a third-person camera mode.
	inline constexpr double ThirdPersonDistance = 430.0 * CameraCloserScale;
	inline constexpr double ThirdPersonHeight = 235.0 * CameraCloserScale;
	inline constexpr double ThirdPersonAimHeight = 70.0 * CameraCloserScale;
	inline constexpr double TopDownMinHeight = 1000.0;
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

	struct FFootprint2D
	{
		FVector2D MinOffset = FVector2D::ZeroVector;
		FVector2D MaxOffset = FVector2D::ZeroVector;
	};

	/** Sinus compensation that keeps the player distance when tilting from 78 to 55 degrees. */
	inline double TiltDistanceCompensation()
	{
		static const double Value = FMath::Sin(FMath::DegreesToRadians(GameplayPitch))
			/ FMath::Sin(FMath::DegreesToRadians(PreviousGameplayPitch));
		return Value;
	}

	/** Fixed gameplay rotation (no roll, no look-at wobble, no third-person aiming tilt). */
	inline FRotator GameplayViewRotation()
	{
		return FRotator(-GameplayPitch, GameplayYaw, 0.0);
	}

	inline FVector GameplayViewForward()
	{
		static const FVector Forward = FRotator(-GameplayPitch, GameplayYaw, 0.0).Vector();
		return Forward;
	}

	/** World direction that moves a figure straight up on screen. */
	inline FVector2D ScreenUpAxis()
	{
		const double Radians = FMath::DegreesToRadians(GameplayYaw);
		return FVector2D(FMath::Cos(Radians), FMath::Sin(Radians));
	}

	/** World direction that moves a figure straight right on screen. */
	inline FVector2D ScreenRightAxis()
	{
		const FVector2D Up = ScreenUpAxis();
		return FVector2D(-Up.Y, Up.X);
	}

	/** Close-boss dolly helper, kept for the legacy camera proof calculations. */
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

	/**
	 * Fixed camera world height. The arena extent is accepted for source
	 * compatibility but intentionally ignored: every arena and every mode uses
	 * the same reference framing (Brotato-style fixed distance and FOV).
	 */
	inline double HeightForScale(const FVector2D& Extent, int32 Alive, double BossBlend, bool bLegacy, double DistanceScale)
	{
		(void)Extent;
		(void)Alive;
		(void)BossBlend;
		const double PanoramaWidth = FMath::Max(ReferenceArenaHeight, ReferenceArenaWidth / ReferenceAspect);
		const double ArenaShare = bLegacy ? 0.53 : FixedArenaShare;
		const double ReferenceHeight = PanoramaWidth * ArenaShare
			/ (VerticalHalfTangent() * ReferenceAspect) * DistanceScale;
		return ReferenceHeight * TiltDistanceCompensation();
	}

	inline double Height(const FVector2D& Extent, int32 Alive, double BossBlend, bool bLegacy = false)
	{
		return HeightForScale(Extent, Alive, BossBlend, bLegacy, CameraDistanceScale);
	}

	/** Smoothly blended user zoom: 0 = fixed Brotato distance, 1 = wider tactical pull-back. */
	inline double HeightForZoom(const FVector2D& Extent, double ZoomBlend01, bool bLegacy = false)
	{
		const double Zoom = FMath::Clamp(ZoomBlend01, 0.0, 1.0);
		return Height(Extent, 0, 0.0, bLegacy) * (1.0 + (WideZoomScale - 1.0) * Zoom);
	}

	/**
	 * Camera world position relative to a focus point at world XY (0, 0) and
	 * height FocusZ. The camera sits at world height CameraHeight and looks
	 * exactly at that focus point.
	 */
	inline FVector CameraWorldLocation(double CameraHeight, double FocusZ, const FRotator& ViewRotation)
	{
		const FVector Forward = ViewRotation.Vector();
		const double Depth = (CameraHeight - FocusZ) / FMath::Max(0.01, -Forward.Z);
		return FVector(-Forward.X * Depth, -Forward.Y * Depth, CameraHeight);
	}

	/** Straight-line distance from the camera to the focused player point. */
	inline double FocusRayDistance(double CameraHeight, double FocusZ, const FRotator& ViewRotation)
	{
		return FVector::Dist(CameraWorldLocation(CameraHeight, FocusZ, ViewRotation), FVector(0.0, 0.0, FocusZ));
	}

	inline FFrameReach GroundReach(const FVector2D& HalfTangent, double CameraHeight, double PlaneZ, const FVector& Forward)
	{
		const double DistanceAbovePlane = FMath::Max(1.0, CameraHeight - PlaneZ);
		const double Across = FMath::Sqrt(Forward.X * Forward.X + Forward.Y * Forward.Y);
		if (Across <= 0.01)
		{
			const FVector2D HalfVisible = HalfTangent * DistanceAbovePlane;
			return {{ HalfVisible.X, HalfVisible.X, HalfVisible.X, HalfVisible.X },
				{ HalfVisible.Y, HalfVisible.Y, HalfVisible.Y, HalfVisible.Y }};
		}

		// Intersect the top and bottom rays with a horizontal plane. The center ray
		// hits the chosen ground point even when the camera is angled.
		const double Down = -Forward.Z;
		const double NearDepth = DistanceAbovePlane / (Down + HalfTangent.X * Across);
		const double FarDepth = DistanceAbovePlane / (Down - HalfTangent.X * Across);
		const double GroundOffset = CameraHeight * Across / Down;
		const double NearReach = GroundOffset - NearDepth * (Across - HalfTangent.X * Down);
		const double FarReach = FarDepth * (Across + HalfTangent.X * Down) - GroundOffset;
		const double NarrowSide = NearDepth * HalfTangent.Y;
		const double WideSide = FarDepth * HalfTangent.Y;
		return {{ NearReach, FarReach, NearReach, FarReach }, { NarrowSide, NarrowSide, WideSide, WideSide }};
	}

	/**
	 * Axis-aligned world footprint (relative to the focus point on the ground
	 * plane) of the four screen corners at a fixed height and rotation.
	 * FocusZ (default 42 cm, the hero root height) shifts the camera's ground
	 * offset; the floor drop uses the camera's world height above Z=0.
	 * Used for edge clamping and hit-shake safety.
	 */
	inline FFootprint2D GroundFootprintOffset(double CameraHeight, double FocusZ, double ViewAspect, const FRotator& ViewRotation)
	{
		const FVector Forward = ViewRotation.Vector();
		const FRotationMatrix Basis(ViewRotation);
		const FVector Right = Basis.GetUnitAxis(EAxis::Y);
		const FVector Up = Basis.GetUnitAxis(EAxis::Z);
		const double TanV = VerticalHalfTangent();
		const double TanH = TanV * ViewAspect;
		const double Depth = (CameraHeight - FocusZ) / FMath::Max(0.01, -Forward.Z);
		const FVector2D CameraGroundOffset(-Forward.X * Depth, -Forward.Y * Depth);

		FFootprint2D Result;
		bool bFirst = true;
		for (int32 X = -1; X <= 1; X += 2)
		{
			for (int32 Y = -1; Y <= 1; Y += 2)
			{
				const FVector Ray = (Forward + Right * (X * TanH) + Up * (Y * TanV)).GetSafeNormal();
				const double HitZ = FMath::Max(0.01, -Ray.Z);
				// The camera sits at world height CameraHeight; FocusZ only shifts
				// the camera's ground offset above, not the ray drop to the floor.
				const double Distance = CameraHeight / HitZ;
				const FVector2D Offset = CameraGroundOffset + FVector2D(Ray.X, Ray.Y) * Distance;
				if (bFirst)
				{
					Result.MinOffset = Offset;
					Result.MaxOffset = Offset;
					bFirst = false;
				}
				else
				{
					Result.MinOffset = FVector2D(
						FMath::Min(Result.MinOffset.X, Offset.X),
						FMath::Min(Result.MinOffset.Y, Offset.Y));
					Result.MaxOffset = FVector2D(
						FMath::Max(Result.MaxOffset.X, Offset.X),
						FMath::Max(Result.MaxOffset.Y, Offset.Y));
				}
			}
		}
		return Result;
	}

	/**
	 * Brotato-style edge clamp: in the open arena the follow focus stays exactly
	 * on the player. Near the border the camera stops panning so that the view
	 * shows at most ArenaOverhangFraction of its visible ground span beyond any
	 * arena edge, while the player always remains inside the footprint. If the
	 * view is wider than the arena on an axis, the arena is centered on it.
	 */
	inline FVector2D ClampFocusToArena(const FVector2D& Desired, const FVector2D& Extent, const FFootprint2D& Footprint)
	{
		const auto ClampAxis = [](double DesiredValue, double ExtentValue, double MinOffset, double MaxOffset)
		{
			const double Span = MaxOffset - MinOffset;
			if (Span <= 0.0)
			{
				return FMath::Clamp(DesiredValue, -ExtentValue * 0.5, ExtentValue * 0.5);
			}
			if (Span >= ExtentValue)
			{
				return -(MinOffset + MaxOffset) * 0.5;
			}
			const double Overhang = Span * ArenaOverhangFraction;
			// Keep both view edges within [arena border - overhang]. Because
			// Span < Extent and overhang >= 0, Upper is always >= Lower here.
			const double Lower = -ExtentValue * 0.5 - Overhang - MinOffset;
			const double Upper = ExtentValue * 0.5 + Overhang - MaxOffset;
			return FMath::Clamp(DesiredValue, Lower, Upper);
		};
		return FVector2D(
			ClampAxis(Desired.X, Extent.X, Footprint.MinOffset.X, Footprint.MaxOffset.X),
			ClampAxis(Desired.Y, Extent.Y, Footprint.MinOffset.Y, Footprint.MaxOffset.Y));
	}

	inline FVector2D EstimatedHalfView(const FVector2D& Extent, int32 ForecastAlive, bool bBoss)
	{
		(void)ForecastAlive;
		const double FramedHeight = Height(Extent, 0, 0.0, false) * (bBoss ? 1.0 + BossExtraHeight : 1.0);
		const FFootprint2D Footprint = GroundFootprintOffset(FramedHeight, ReferenceFocusZ, SpawnEstimateAspect, GameplayViewRotation());
		return FVector2D(
			FMath::Max(FMath::Abs(Footprint.MinOffset.X), FMath::Abs(Footprint.MaxOffset.X)),
			FMath::Max(FMath::Abs(Footprint.MinOffset.Y), FMath::Abs(Footprint.MaxOffset.Y)));
	}
}
