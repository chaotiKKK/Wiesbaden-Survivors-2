#pragma once

#include "CoreMinimal.h"

/**
 * "Bresche" combat depth: sustained direct fire builds pressure on an enemy's
 * guard. When the pressure reaches the target's threshold the guard breaks:
 * the target turns BRÜCHIG for a short window, takes bonus damage and (if it
 * is not a boss) is briefly stunned. Killing a brittle enemy shatters it into
 * nearby guards, feeding their pressure. Pure rules, no engine state.
 */
namespace WS2CombatDepth
{
	constexpr float BrittleWindowSeconds = 4.0f;
	constexpr float BrittleDamageMultiplier = 1.30f;
	constexpr float BreakStunSeconds = 0.35f;
	constexpr float ShatterStunSeconds = 0.15f;
	constexpr float PressureDecayDelaySeconds = 2.5f;
	constexpr float PressureDecayFractionPerSecond = 0.5f;
	constexpr float RebreakLockoutSeconds = 2.0f;
	constexpr float CritPressureMultiplier = 1.20f;
	constexpr float ShatterRadius = 170.f;
	constexpr float ShatterPressureShare = 0.35f;
	// Balance 19.12.2026: the old floor of 14 put the swarm threshold at 78 % of
	// its 18 HP, so its guard broke only on the third 30 % hit (10 % HP left) or
	// on the lethal hit. A floor of 6 keeps every weak enemy (swarm 18, runner 24,
	// flyer 28, exploder 35 HP) on the same 32 % curve; a typical two 30 % hits
	// break the guard with 40 % HP left and a real brittle window.
	constexpr float BrescheBaseFraction = 0.32f;
	constexpr float BrescheMinThreshold = 6.f;
	constexpr float BrescheMaxBaseThreshold = 240.f;

	/** Pressure needed to break a guard. Elites and bosses need more (range 6..528). */
	inline float BrescheThreshold(float MaxHp, bool bElite, bool bBoss)
	{
		const float Base = FMath::Clamp(FMath::Max(0.f, MaxHp) * BrescheBaseFraction,
			BrescheMinThreshold, BrescheMaxBaseThreshold);
		return bBoss ? Base * 2.2f : (bElite ? Base * 1.55f : Base);
	}

	/** Pressure a single direct hit adds. Critical hits add a little more. */
	inline float PressureForHit(float AppliedDamage, bool bCrit)
	{
		return FMath::Max(0.f, AppliedDamage) * (bCrit ? CritPressureMultiplier : 1.f);
	}

	inline float DamageMultiplierFor(bool bBrittle)
	{
		return bBrittle ? BrittleDamageMultiplier : 1.f;
	}

	struct FBrescheState
	{
		float Threshold = 0.f;
		float Pressure = 0.f;
		float BrittleTime = 0.f;
		float SinceHit = 1000.f;
		float Lockout = 0.f;

		bool IsBrittle() const { return BrittleTime > 0.f; }
	};

	inline void InitBresche(FBrescheState& State, float Threshold)
	{
		State = FBrescheState();
		State.Threshold = FMath::Max(0.f, Threshold);
		State.SinceHit = 1000.f;
	}

	/** Visible pressure fill (0..1); zero while brittle so the ring hands over to the brittle status. */
	inline float PressureFraction(const FBrescheState& State)
	{
		if (State.Threshold <= 0.f || State.BrittleTime > 0.f)
		{
			return 0.f;
		}
		return FMath::Clamp(State.Pressure / State.Threshold, 0.f, 1.f);
	}

	/**
	 * Advances timers. Returns true on the tick where a brittle window ends.
	 * A finished window clears pressure and arms the rebreak lockout.
	 */
	inline bool TickBresche(FBrescheState& State, float DeltaSeconds)
	{
		const float Dt = FMath::Max(0.f, DeltaSeconds);
		if (State.Threshold <= 0.f)
		{
			return false;
		}
		if (State.BrittleTime > 0.f)
		{
			State.BrittleTime = FMath::Max(0.f, State.BrittleTime - Dt);
			if (State.BrittleTime <= 0.f)
			{
				State.Pressure = 0.f;
				State.SinceHit = 1000.f;
				State.Lockout = RebreakLockoutSeconds;
				return true;
			}
			return false;
		}
		if (State.Lockout > 0.f)
		{
			State.Lockout = FMath::Max(0.f, State.Lockout - Dt);
		}
		State.SinceHit += Dt;
		if (State.SinceHit > PressureDecayDelaySeconds && State.Pressure > 0.f)
		{
			State.Pressure = FMath::Max(0.f, State.Pressure - State.Threshold * PressureDecayFractionPerSecond * Dt);
		}
		return false;
	}

	/**
	 * Registers one direct hit. Returns true when the pressure reaches the
	 * threshold and the target turns BRÜCHIG. Hits during a brittle window or
	 * the rebreak lockout do not build pressure.
	 */
	inline bool AddPressure(FBrescheState& State, float AppliedDamage, bool bCrit)
	{
		if (State.Threshold <= 0.f || State.BrittleTime > 0.f || State.Lockout > 0.f || AppliedDamage <= 0.f)
		{
			return false;
		}
		State.Pressure += PressureForHit(AppliedDamage, bCrit);
		State.SinceHit = 0.f;
		if (State.Pressure + 1.e-4f < State.Threshold)
		{
			return false;
		}
		State.Pressure = 0.f;
		State.BrittleTime = BrittleWindowSeconds;
		State.SinceHit = 1000.f;
		return true;
	}

	/**
	 * Shatter splash of a brittle kill: nearby guards take a share of their
	 * threshold as pressure. Returns true if a neighbour breaks immediately.
	 */
	inline bool AddShatterPressure(FBrescheState& State, float Share = ShatterPressureShare)
	{
		if (State.Threshold <= 0.f || State.BrittleTime > 0.f || State.Lockout > 0.f)
		{
			return false;
		}
		State.Pressure = FMath::Min(State.Threshold, State.Pressure + State.Threshold * FMath::Clamp(Share, 0.f, 1.f));
		State.SinceHit = 0.f;
		if (State.Pressure + 1.e-4f < State.Threshold)
		{
			return false;
		}
		State.Pressure = 0.f;
		State.BrittleTime = BrittleWindowSeconds;
		State.SinceHit = 1000.f;
		return true;
	}
}
