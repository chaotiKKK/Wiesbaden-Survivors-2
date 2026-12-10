#pragma once

#include "CoreMinimal.h"
#include "Math/UnrealMathUtility.h"

/**
 * Pure motion math shared by the player pawn, the crowd renderer and the
 * native tests. Nothing here changes collision, speed or damage: the values
 * only drive how a character is presented.
 *
 * The hero run atlas is authored at 24 fps with a 23-frame cycle. The footstep
 * cadence uses a 140 cm stride, so the base play rate is chosen to keep the
 * rendered stride and the audible step at the same distance:
 *   430 cm/s * (1 / (2 * 140 cm)) = 1.536 cycles/s
 *   1.536 cycles/s * (23 / 24 s) = 1.472 play rate
 */
namespace WS2CharacterMotion
{
	inline constexpr float BaseMoveSpeed = 430.f;
	inline constexpr float StepDistance = 140.f;
	inline constexpr float RunCycleSeconds = 23.f / 24.f;
	inline constexpr float BaseRunPlayRate = 1.47f;
	inline constexpr float BaseIdlePlayRate = 0.72f;

	/** Speed scale bounds keep a slowed or hasted hero readable. */
	inline constexpr float MinRunPlayRate = 0.55f;
	inline constexpr float MaxRunPlayRate = 1.65f;

	/** Atlas play-rate multiplier for a planar speed in cm/s. */
	inline float RunPlayRate(float PlanarSpeed)
	{
		return BaseRunPlayRate * FMath::Clamp(PlanarSpeed / BaseMoveSpeed, MinRunPlayRate, MaxRunPlayRate);
	}

	/** Idle breathing stays on its own slow rate; moving follows the ground speed. */
	inline float GaitPlayRate(bool bMoving, float PlanarSpeed)
	{
		return bMoving ? RunPlayRate(FMath::Max(PlanarSpeed, BaseMoveSpeed * 0.6f)) : BaseIdlePlayRate;
	}

	/** Advances a normalised cycle and wraps it into [0, 1). */
	inline float AdvancePhase(float Phase, float PlayRate, float DeltaSeconds)
	{
		if (!FMath::IsFinite(Phase) || !FMath::IsFinite(PlayRate) || DeltaSeconds <= 0.f)
		{
			return FMath::IsFinite(Phase) ? Phase : 0.f;
		}
		const float Next = Phase + DeltaSeconds * PlayRate / RunCycleSeconds;
		return Next - FMath::FloorToFloat(Next);
	}

	/** Two footfalls per cycle: zero at contact, one at the passing pose. */
	inline float FootfallLift(float Phase)
	{
		return 0.5f - 0.5f * FMath::Cos(Phase * 4.f * PI);
	}

	/** One lateral sway per cycle, in [-1, 1]. */
	inline float BodySway(float Phase)
	{
		return FMath::Sin(Phase * 2.f * PI);
	}

	/** Banks into a turn without changing the facing itself. */
	inline float TurnRoll(float TurnRateDegrees)
	{
		return FMath::Clamp(TurnRateDegrees * 0.035f, -6.f, 6.f);
	}

	/** Leans forward on acceleration and settles back when the speed drops. */
	inline float AccelerationPitch(float AccelCmPerSec2)
	{
		return FMath::Clamp(-AccelCmPerSec2 * 0.003f, -4.f, 4.f);
	}

	/** A short dip after stopping, zero at both ends of the window. */
	inline float StopDip(float Age, float Duration = 0.24f)
	{
		if (Age < 0.f || Duration <= 0.f || Age >= Duration)
		{
			return 0.f;
		}
		return FMath::Sin(PI * Age / Duration);
	}

	/** Fast blend into the dash, slower release so the recovery reads. */
	inline float EvadeBlend(float Current, bool bActive, float InRate, float OutRate, float DeltaSeconds)
	{
		const float Target = bActive ? 1.f : 0.f;
		const float Rate = bActive ? InRate : OutRate;
		return Target + (Current - Target) * FMath::Exp(-Rate * FMath::Max(0.f, DeltaSeconds));
	}

	/** Leans the dash along the dodge heading; a backward dodge leans back. */
	inline float EvadeLeanPitch(float Weight, float ForwardDot)
	{
		return FMath::Clamp(-12.f * Weight * ForwardDot, -12.f, 12.f);
	}

	inline float EvadeLeanRoll(float Weight, float RightDot)
	{
		return FMath::Clamp(7.f * Weight * RightDot, -7.f, 7.f);
	}

	/** Slow idle weight shift, de-synchronised per pawn by PhaseOffset. */
	inline float IdleSway(float Time, float PhaseOffset)
	{
		return FMath::Sin((Time * 0.22f + PhaseOffset) * 2.f * PI);
	}

	/** Enemy VAT gait is slower than the hero's but still speed-reactive. */
	inline float EnemyGaitPlayRate(float Speed)
	{
		return FMath::Clamp(1.1f + Speed * 0.006f, 1.1f, 2.1f);
	}

	inline float EnemySpeedScale(float Speed)
	{
		return FMath::Clamp(Speed / 160.f, 0.f, 1.f);
	}

	inline float EnemyBob(float Phase, float SpeedScale)
	{
		return FMath::Sin(Phase * 4.f * PI) * 2.4f * FMath::Clamp(SpeedScale, 0.f, 1.f);
	}

	inline float EnemyRoll(float Phase, float SpeedScale)
	{
		return FMath::Sin(Phase * 2.f * PI) * 1.8f * FMath::Clamp(SpeedScale, 0.f, 1.f);
	}

	inline float EnemyLeanPitch(float SpeedScale)
	{
		return -5.f * FMath::Clamp(SpeedScale, 0.f, 1.f);
	}

	/** A new life rises into the arena instead of popping in at full height. */
	inline float SpawnEase(float Age, float Duration = 0.25f)
	{
		if (Duration <= 0.f)
		{
			return 1.f;
		}
		const float T = FMath::Clamp(Age / Duration, 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}
}
