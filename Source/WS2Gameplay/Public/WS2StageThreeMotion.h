#pragma once

#include "CoreMinimal.h"
#include "Math/UnrealMathUtility.h"

/**
 * Pure presentation math for the third polish pass: smooth pose transitions,
 * a short hit-reaction impulse and the weapon raise after a swap. None of
 * these values touch gameplay state; they only shape how the hero and the
 * carried weapons are rendered.
 */
namespace WS2StageThree
{
	inline constexpr float HitReactDuration = 0.24f;
	inline constexpr float HitReactPitchDegrees = 9.f;
	inline constexpr float HitReactRollDegrees = 5.f;
	inline constexpr float HitReactBackCm = 2.2f;
	inline constexpr float HitReactDipCm = 1.0f;
	inline constexpr float WeaponSwapDuration = 0.20f;
	inline constexpr float WeaponSwapLiftCm = 5.5f;
	inline constexpr float WeaponHitPitchDegrees = 7.f;
	inline constexpr float WeaponHitRollDegrees = 4.f;
	inline constexpr float WeaponHitDipCm = 2.2f;

	/** 0..1 impulse with a fast attack and a soft return to rest. */
	inline float HitReactPulse(float Age, float Duration = HitReactDuration)
	{
		if (!FMath::IsFinite(Age) || !FMath::IsFinite(Duration) || Duration <= 0.f || Age < 0.f || Age >= Duration)
		{
			return 0.f;
		}
		const float Normalised = FMath::Clamp(Age / Duration, 0.f, 1.f);
		return FMath::Clamp(FMath::Sin(PI * FMath::Pow(Normalised, 0.55f)), 0.f, 1.f);
	}

	/** Weapon lift after a swap: rises quickly, then settles back to zero. */
	inline float WeaponSwapLift(float Age, float Duration = WeaponSwapDuration)
	{
		if (!FMath::IsFinite(Age) || !FMath::IsFinite(Duration) || Duration <= 0.f || Age < 0.f || Age >= Duration)
		{
			return 0.f;
		}
		const float Normalised = FMath::Clamp(Age / Duration, 0.f, 1.f);
		const float Envelope = FMath::Sin(PI * FMath::Pow(Normalised, 0.5f));
		return FMath::Clamp(Envelope, 0.f, 1.f) * WeaponSwapLiftCm;
	}

	/** Smooth, monotonic approach of a blend weight with no overshoot. */
	inline float BlendWeight(float Current, float Target, float Rate, float DeltaSeconds)
	{
		if (!FMath::IsFinite(Current) || !FMath::IsFinite(Target) || !FMath::IsFinite(Rate)
			|| !FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.f || Rate <= 0.f)
		{
			return FMath::Clamp(FMath::IsFinite(Current) ? Current : Target, 0.f, 1.f);
		}
		const float Alpha = 1.f - FMath::Exp(-Rate * DeltaSeconds);
		return FMath::Clamp(Current + (Target - Current) * Alpha, 0.f, 1.f);
	}

	/** Ordered barycentric weights for the three separate humanoid takes. */
	struct FLocomotionBlend
	{
		float Idle = 1.f;
		float Walk = 0.f;
		float Run = 0.f;

		float Sum() const { return Idle + Walk + Run; }
	};

	inline float Smooth01(float Value)
	{
		const float T = FMath::Clamp(Value, 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	/**
	 * Standing blends from the idle take; low speed fades into walk and the
	 * walk take crossfades into run before full sprint. Evade uses the run
	 * take so the humanoid rig never snaps to a frozen pose.
	 */
	inline FLocomotionBlend LocomotionBlend(bool bMoving, bool bEvading, float Speed)
	{
		if (bEvading)
		{
			return { 0.f, 0.f, 1.f };
		}
		if (!bMoving)
		{
			return { 1.f, 0.f, 0.f };
		}
		const float Planar = FMath::Max(0.f, FMath::IsFinite(Speed) ? Speed : 0.f);
		if (Planar <= 150.f)
		{
			const float Walk = Smooth01(Planar / 150.f);
			return { 1.f - Walk, Walk, 0.f };
		}
		if (Planar < 280.f)
		{
			const float Run = Smooth01((Planar - 150.f) / 130.f);
			return { 0.f, 1.f - Run, Run };
		}
		return { 0.f, 0.f, 1.f };
	}

	/** True when a normalised cycle crossed Mark in the forward direction. */
	inline bool PhaseCrossed(float Previous, float Next, float Mark)
	{
		if (!FMath::IsFinite(Previous) || !FMath::IsFinite(Next) || !FMath::IsFinite(Mark))
		{
			return false;
		}
		const float A = Previous - FMath::FloorToFloat(Previous);
		const float B = Next - FMath::FloorToFloat(Next);
		const float M = Mark - FMath::FloorToFloat(Mark);
		if (A == B)
		{
			return false;
		}
		if (B > A)
		{
			return M > A && M <= B ? true : (M == 0.f ? false : (A < M && B >= M));
		}
		// The cycle wrapped: every mark above the old phase or up to the new
		// phase was passed, including contact at zero.
		return M > A || M <= B;
	}

	/** Footfall contact happens twice per stride cycle (phase 0 and 0.5). */
	inline bool FootfallContactCrossed(float Previous, float Next)
	{
		return PhaseCrossed(Previous, Next, 0.f) || PhaseCrossed(Previous, Next, 0.5f);
	}

	/** Passing poses sit between the contacts; gear and cloth read there. */
	inline bool StridePassingCrossed(float Previous, float Next)
	{
		return PhaseCrossed(Previous, Next, 0.25f) || PhaseCrossed(Previous, Next, 0.75f);
	}
}
