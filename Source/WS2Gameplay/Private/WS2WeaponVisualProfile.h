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

	struct FWaterJetSpan
	{
		double Tail;
		double Front;
	};

	const FStyle& Profile(EWS2WeaponStyle Style);
	EWS2WeaponStyle StyleFor(const FString& Id, const FString& Kind, const FString& Element);
	FString ModelId(const FString& Id, EWS2WeaponStyle Style);
	FString StarterMeshPath(const FString& ModelId);
	FVector EmitterLocal(const FString& Id, EWS2WeaponStyle Style);
	float AttackDuration(const FString& Id, EWS2WeaponStyle Style, bool bSwing);
	FAttackPose AttackPose(const FString& Id, EWS2WeaponStyle Style, bool bSwing, float Age);
	FVector2D RecoveryFacing(const FString& Id, const FVector2D& FiredDirection, const FVector2D& AimDirection, float Phase,
		TOptional<double>& UnwrappedTurn);
	WS2Audio::ESfx SoundFor(const FString& Id, EWS2WeaponStyle Style);
	float Lifetime(EWS2WeaponFxKind Kind);
	float Lifetime(const FWS2WeaponFx& Effect);
	float WaterJetTravelTime(double Distance, float ProjectileSpeed);
	FWaterJetSpan WaterJetSpan(const FWS2WeaponFx& Effect, float Age);
}
