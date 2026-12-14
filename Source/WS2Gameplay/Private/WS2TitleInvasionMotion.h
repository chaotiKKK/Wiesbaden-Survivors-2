#pragma once

#include "CoreMinimal.h"

// Analytic title motion and artwork-space projection. The title image is a
// 1536x864 3D-rendered Wiesbaden panorama; projecting anchors through the same cover-fit used
// by SWS2TitleBackdrop keeps the 3D saucers and their shots on the painted
// skyline on wide, standard and mobile viewports.
namespace WS2TitleInvasionMotion
{
	constexpr double LoopSeconds = 24.0;
	constexpr int32 ShipCount = 3;
	constexpr int32 BeamCount = 1;
	constexpr int32 CloudCount = 5;
	constexpr int32 SparkCount = 8;
	constexpr int32 WindSparkCount = 12;
	inline const FVector2D ArtworkSize(1536.0, 864.0);
	constexpr double StageOrthoWidth = 1000.0;

	inline double Angle(double Seconds) { return (2.0 * PI / LoopSeconds) * Seconds; }

	// Positions match the three ship silhouettes in the generated draft before
	// the ships were removed from the final plate for true 3D movement.
	inline FVector2D ShipCenterUV(int32 Index)
	{
		switch (Index)
		{
		case 0: return FVector2D(.510, .165); // lowered into the sky; fully framed above the Marktkirche
		case 1: return FVector2D(.273, .220); // distant craft over the river-left skyline
		default: return FVector2D(.835, .274); // distant craft above the Kurhaus
		}
	}

	inline double ShipDiameterPixels(int32 Index)
	{
		switch (Index)
		{
		case 0: return 414.0;
		case 1: return 112.0;
		default: return 112.0;
		}
	}

	inline FVector2D BeamOriginUV(int32 Index)
	{
		static const FVector2D Points[ShipCount] = {
			FVector2D(.512, .168), FVector2D(.273, .220), FVector2D(.835, .274)};
		return Points[FMath::Clamp(Index, 0, ShipCount - 1)];
	}

	inline FVector2D BeamTargetUV(int32 Index)
	{
		static const FVector2D Points[ShipCount] = {
			FVector2D(.570, .417), FVector2D(.273, .220), FVector2D(.835, .274)};
		return Points[FMath::Clamp(Index, 0, ShipCount - 1)];
	}

	inline FVector2D ArtworkUVToScreenUV(const FVector2D& UV, const FVector2D& ViewSize)
	{
		if (ViewSize.X <= 1.0 || ViewSize.Y <= 1.0) { return UV; }
		const double Scale = FMath::Max(ViewSize.X / ArtworkSize.X, ViewSize.Y / ArtworkSize.Y);
		const FVector2D Cover = ArtworkSize * Scale;
		const FVector2D Origin = (ViewSize - Cover) * FVector2D(.5, .30);
		return (Origin + Cover * UV) / ViewSize;
	}

	inline double ArtworkCoverScale(const FVector2D& ViewSize)
	{
		return ViewSize.X > 1.0 && ViewSize.Y > 1.0
			? FMath::Max(ViewSize.X / ArtworkSize.X, ViewSize.Y / ArtworkSize.Y) : 1.0;
	}

	inline FVector ArtworkUVToStage(const FVector2D& UV, const FVector2D& ViewSize,
		double OrthoWidth = StageOrthoWidth)
	{
		const FVector2D ScreenUV = ArtworkUVToScreenUV(UV, ViewSize);
		const double WorldHeight = ViewSize.X > 1.0 ? OrthoWidth * ViewSize.Y / ViewSize.X : OrthoWidth * .5625;
		return FVector(0.0, (ScreenUV.X - .5) * OrthoWidth, (.5 - ScreenUV.Y) * WorldHeight);
	}

	inline double ShipDiameter(int32 Index) { return Index == 0 ? 78.0 : 54.0; }
	inline FVector ShipPosition(double Seconds, int32 Index)
	{
		const double A = Angle(Seconds) + Index * 1.4;
		return FVector(0.0, 1.35 * FMath::Sin(A), 1.75 * FMath::Sin(A * 2.0 + Index));
	}
	inline FRotator ShipRotation(double Seconds, int32 Index)
	{
		const double A = Angle(Seconds) + Index * 1.4;
		return FRotator(2.0 * FMath::Sin(A), 180.0 + Index * 40.0 + 1.2 * FMath::Sin(A),
			1.5 * FMath::Cos(A));
	}
	inline FVector CloudPosition(double Seconds, int32 Index)
	{
		const double A = Angle(Seconds) * (Index + 1) + Index * 2.0;
		return FVector(30.0 + Index * 65.0, 130.0 * FMath::Sin(A), 90.0 + Index * 24.0);
	}
	inline double BeamStrength(double Seconds, int32 Index)
	{
		const double Phase = FMath::Fmod(FMath::Max(0.0, Seconds) + Index * 5.3, 8.0);
		if (Phase < .5) { return .10; } // faintly follows the illustrated beam path
		if (Phase < .8) { return FMath::Lerp(.10, 1.0, (Phase - .5) / .3); }
		if (Phase < 2.1) { return 1.0; }
		if (Phase < 2.5) { return 1.0 - (Phase - 2.1) / .4; }
		return .10;
	}

	inline FVector LaserOrigin(double Seconds, int32 Index)
	{
		const FVector Center = ShipPosition(Seconds, Index);
		const FRotator Rotation = ShipRotation(Seconds, Index);
		const double Diameter = ShipDiameter(Index);
		return Center + Rotation.RotateVector(FVector(-.27 * Diameter, -.11 * Diameter, .12 * Diameter));
	}
	inline FVector BeamTarget(double Seconds, int32 Index)
	{
		const FVector Center = ShipPosition(Seconds, Index);
		return FVector(Center.X + 30.0, Center.Y * .35, -36.0);
	}
	struct FBeamFrame
	{
		FVector Origin = FVector::ZeroVector;
		FVector Target = FVector::ZeroVector;
		FQuat Orientation = FQuat::Identity;
		float Length = 0.f;
	};
	inline FBeamFrame BeamFrame(double Seconds, int32 Index)
	{
		FBeamFrame Frame;
		Frame.Origin = LaserOrigin(Seconds, Index);
		Frame.Target = BeamTarget(Seconds, Index);
		const FVector Direction = Frame.Target - Frame.Origin;
		Frame.Length = FMath::Max(1.f, static_cast<float>(Direction.Size()));
		Frame.Orientation = FQuat::FindBetweenVectors(FVector::UpVector, Direction / Frame.Length);
		return Frame;
	}
	inline FTransform Spark(double Seconds, int32 Index)
	{
		const double Phase = FMath::Fmod(FMath::Max(0.0, Seconds), 12.0) / 2.8;
		const double Age = FMath::Min(Phase, 1.0);
		const double A = Index * 2.399963;
		const double Radius = 14.0 + Age * (65.0 + (Index % 4) * 8.0);
		const FVector Position(70.0 - 120.0 * Age, -105.0 + FMath::Cos(A) * Radius,
			100.0 + FMath::Sin(A) * Radius - 15.0 * Age * Age);
		const double Envelope = Phase < 1.0 ? FMath::Square(FMath::Sin(PI * Age)) : 0.0;
		return FTransform(FRotator::ZeroRotator, Position, FVector(.016 * Envelope));
	}
	inline FTransform WindSpark(double Seconds, int32 Index)
	{
		const double A = Angle(Seconds) * (Index % 3 + 1) + Index * 1.1;
		return FTransform(FRotator::ZeroRotator,
			FVector(90.0 * FMath::Cos(A + Index), 90.0 * FMath::Sin(A), 20.0 + (Index % 5) * 22.0), FVector(.028));
	}
	inline bool ShouldCaptureNow(bool bFrozen, bool& bFrozenCaptured, double CurrentTime,
		double& NextCaptureTime, double Interval)
	{
		if (bFrozen)
		{
			if (bFrozenCaptured) { return false; }
			bFrozenCaptured = true;
			NextCaptureTime = CurrentTime + Interval;
			return true;
		}
		bFrozenCaptured = false;
		if (CurrentTime < NextCaptureTime) { return false; }
		NextCaptureTime = CurrentTime + Interval;
		return true;
	}
}
