#pragma once

#include "WS2Audio.h"
#include "WS2WeaponVisualTypes.h"

namespace WS2WeaponVisual
{
	inline constexpr double ProjectileFlightHeight = 42.0;
	inline constexpr float DartWindupSeconds = 0.065f;

	struct FStyle
	{
		const TCHAR* Family;
		const TCHAR* FallbackModel;
		FLinearColor Tint;
		FVector2D BodySize;
		float TailLength;
		WS2Audio::ESfx Cue;
	};

	struct FAttackPose
	{
		float Back = 0.f;
		float Side = 0.f;
		float Lift = 0.f;
		float Pitch = 0.f;
		float Yaw = 0.f;
		float Roll = 0.f;
		float BodyPitch = 0.f;
		float BodyRoll = 0.f;
	};

	inline FRotator HeldRotation(double AimYaw, const FAttackPose& Pose)
	{
		return FRotator(Pose.Pitch, AimYaw + Pose.Yaw, Pose.Roll);
	}

	const FStyle& Profile(EWS2WeaponStyle Style);
	EWS2WeaponStyle StyleFor(const FString& Id, const FString& Kind, const FString& Element);
	/** Recipe style shared by held weapon, projectiles and effects; read from fusion_recipes.json. */
	EWS2WeaponStyle FusionStyleFor(const FString& RecipeId, EWS2WeaponStyle Fallback);
	/** Recipe tint for a fused weapon; read from fusion_recipes.json. */
	FLinearColor FusionTint(const FString& RecipeId, EWS2WeaponStyle FallbackStyle);
	/** Base tint for one rendered effect layer; a supplied fusion/FX colour wins over the style default. */
	FLinearColor EffectLayerTint(EWS2WeaponStyle Style, bool bElectricJet, bool bWaterJet, bool bSprite, const FLinearColor& WeaponTint);
	/** Optional projectile look name from fusion_recipes.json ("ember_dart", "frost_pellet", ...). */
	FString FusionLook(const FString& RecipeId);
	/** True when the recipe element contains the token, e.g. "ice" for fire_ice. */
	bool FusionElementContains(const FString& RecipeId, const TCHAR* ElementToken);
	/** Maps a style family name from fusion_recipes.json to its 15-style enum value. */
	bool TryWeaponStyleFromName(const FString& StyleName, EWS2WeaponStyle& OutStyle);
	/** Unique weapon color from weapons.json, with the style tint as fallback. */
	FLinearColor WeaponColor(const FString& Id, EWS2WeaponStyle Style);
	/** Saturated, brightness-clamped variant of WeaponColor for unlit projectiles and FX. */
	FLinearColor WeaponFxColor(const FString& Id, EWS2WeaponStyle Style);
	/** High-contrast style tint for normal hit markers: saturated, bright, never white. */
	FLinearColor HitFeedbackColor(EWS2WeaponStyle Style, int32 PaletteKey = 0);
	/** Stable 1-based per-weapon palette key for visual effect layers; 0 for style default. */
	int32 PaletteIndex(const FString& Id);
	FString ModelId(const FString& Id, EWS2WeaponStyle Style);
	FString StarterMeshPath(const FString& ModelId);
	/** Mesh path for a fused weapon built from the given recipe id; empty if unknown. */
	FString FusedMeshPath(const FString& RecipeId);
	/** Local muzzle offset at the far tip of the loaded fused mesh; zero if unknown. */
	FVector FusedEmitterLocal(const FString& RecipeId);
	FVector EmitterLocal(const FString& Id, EWS2WeaponStyle Style);
	// Emitter kept inside the drawn hull, so a jet never starts in front of the
	// barrel the player sees.
	FVector MuzzleLocal(const FString& Id, EWS2WeaponStyle Style);
	float AttackDuration(const FString& Id, EWS2WeaponStyle Style, bool bSwing);
	FAttackPose AttackPose(const FString& Id, EWS2WeaponStyle Style, bool bSwing, float Age);
	/** Rotation-only magazine reload; progress 0..1 and rest at both ends. */
	FAttackPose ReloadPose(const FString& Id, float Progress);
	WS2Audio::ESfx SoundFor(const FString& Id, EWS2WeaponStyle Style);
	/** LaserOrbit: the single source for the visible arc heads and the angular
	 *  span each arc cuts. Visual rendering and server damage both read these
	 *  values so the drawn arcs and the damaged area cannot drift apart. */
	inline constexpr double LaserOrbitHeadDegreesPerSecond = 480.0;
	inline constexpr double LaserOrbitArcSpanDegrees = 43.0;
	inline constexpr int32 LaserOrbitArcCount = 2;

	/** Phase of a head at a server-time value; the two heads stay 180 apart. */
	inline double LaserOrbitHeadAngle(double NowSeconds, int32 Arm)
	{
		const double Base = FMath::Fmod(NowSeconds * LaserOrbitHeadDegreesPerSecond, 360.0);
		return Base + Arm * 180.0;
	}

	/** True when the centre-to-point bearing is inside either arm at PhaseSeconds. */
	inline bool IsOnLaserOrbitArmBearing(double BearingDegrees, double PointRadius, double Distance, double PhaseSeconds)
	{
		const double AngularTolerance = PointRadius > 0.0 && Distance > UE_SMALL_NUMBER
			? FMath::RadiansToDegrees(FMath::Asin(FMath::Min(1.0, PointRadius / Distance)))
			: 0.0;
		for (int32 Arm = 0; Arm < LaserOrbitArcCount; ++Arm)
		{
			const double Head = LaserOrbitHeadAngle(PhaseSeconds, Arm);
			double Offset = FMath::Fmod(BearingDegrees - Head, 360.0);
			if (Offset > 180.0) Offset -= 360.0;
			if (Offset < -180.0) Offset += 360.0;
			if (Offset >= -LaserOrbitArcSpanDegrees - AngularTolerance && Offset <= AngularTolerance)
			{
				return true;
			}
		}
		return false;
	}

	/** True when the point lies on either visible arc at the given time: inside
	 *  the arc radius band and within the arc span on either side of a head,
	 *  including the body radius tolerance. */
	inline bool IsOnLaserOrbitArc(const FVector2D& Center, const FVector2D& Point, double Radius,
		double PointRadius, double NowSeconds)
	{
		const FVector2D Delta = Point - Center;
		const double Distance = Delta.Size();
		if (!FMath::IsFinite(Distance) || Distance > Radius + PointRadius || Distance < Radius - PointRadius)
		{
			return false;
		}
		const double Phi = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
		return IsOnLaserOrbitArmBearing(Phi, PointRadius, Distance, NowSeconds);
	}

	/** Fraction of [StartSeconds, EndSeconds] during which a stationary point at
	 *  BearingDegrees is on either arc, with body tolerance exactly as the
	 *  instant test. Closed form, bounded per elapsed turn, result in [0,1]. */
	inline double LaserOrbitSweepFraction(double BearingDegrees, double PointRadius, double Distance,
		double StartSeconds, double EndSeconds)
	{
		if (!(EndSeconds > StartSeconds))
		{
			return IsOnLaserOrbitArmBearing(BearingDegrees, PointRadius, Distance, EndSeconds) ? 1.0 : 0.0;
		}
		const double Tolerance = PointRadius > 0.0 && Distance > UE_SMALL_NUMBER
			? FMath::RadiansToDegrees(FMath::Asin(FMath::Min(1.0, PointRadius / Distance)))
			: 0.0;
		const double Covered = LaserOrbitArcSpanDegrees + 2.0 * Tolerance;
		if (Covered >= 180.0)
		{
			return 1.0;
		}
		const double IntervalStart = BearingDegrees - Tolerance;
		const double HeadStart = FMath::Fmod(StartSeconds * LaserOrbitHeadDegreesPerSecond, 360.0);
		const double Travel = LaserOrbitHeadDegreesPerSecond * (EndSeconds - StartSeconds);
		const double HeadEnd = HeadStart + Travel;
		double OnDegrees = 0.0;
		const int32 FirstTurn = FMath::FloorToInt((HeadStart - (IntervalStart + Covered + 180.0)) / 360.0) - 1;
		const int32 LastTurn = FMath::FloorToInt((HeadEnd - IntervalStart) / 360.0) + 1;
		for (int32 Turn = FirstTurn; Turn <= LastTurn; ++Turn)
		{
			for (int32 Arm = 0; Arm < LaserOrbitArcCount; ++Arm)
			{
				const double SegStart = IntervalStart + Arm * 180.0 + Turn * 360.0;
				OnDegrees += FMath::Max(0.0, FMath::Min(SegStart + Covered, HeadEnd) - FMath::Max(SegStart, HeadStart));
			}
		}
		return FMath::Clamp(OnDegrees / Travel, 0.0, 1.0);
	}

	/** Sweep twin of IsOnLaserOrbitArc: fraction of [StartSeconds, EndSeconds]
	 *  the stationary point spends on an arc (bearing from its end-of-window
	 *  position). Outside the radius band the fraction is zero. */
	inline double LaserOrbitArcSweepFraction(const FVector2D& Center, const FVector2D& Point, double Radius,
		double PointRadius, double StartSeconds, double EndSeconds)
	{
		const FVector2D Delta = Point - Center;
		const double Distance = Delta.Size();
		if (!FMath::IsFinite(Distance) || Distance > Radius + PointRadius || Distance < Radius - PointRadius)
		{
			return 0.0;
		}
		const double Phi = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
		return LaserOrbitSweepFraction(Phi, PointRadius, Distance, StartSeconds, EndSeconds);
	}
	float Lifetime(EWS2WeaponFxKind Kind);
	float Lifetime(const FWS2WeaponFx& Effect);
	double WaterJetFront(const FWS2WeaponFx& Effect, float Age);
	FVector2D WaterHoseCenter(const FWS2WeaponFx& Effect, const FVector2D& Nozzle, const FVector2D& End, double Now, double Along);
}
