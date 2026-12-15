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
	/** Unique weapon color from weapons.json, with the style tint as fallback. */
	FLinearColor WeaponColor(const FString& Id, EWS2WeaponStyle Style);
	/** Saturated, brightness-clamped variant of WeaponColor for unlit projectiles and FX. */
	FLinearColor WeaponFxColor(const FString& Id, EWS2WeaponStyle Style);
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
	float Lifetime(EWS2WeaponFxKind Kind);
	float Lifetime(const FWS2WeaponFx& Effect);
	double WaterJetFront(const FWS2WeaponFx& Effect, float Age);
	FVector2D WaterHoseCenter(const FWS2WeaponFx& Effect, const FVector2D& Nozzle, const FVector2D& End, double Now, double Along);
}
