#pragma once

#include "CoreMinimal.h"

/**
 * Shared auto-aim rules for weapon fire and body facing.
 *
 * Target value = distance to the target minus priority bonuses. A higher
 * priority is therefore preferred while it is closer in value; a distant boss
 * never pulls the aim away from an immediate threat.
 *
 * - Boss: 120 px value bonus
 * - Elite: 80 px value bonus
 * - Enemy below 25 % HP: 40 px value bonus (stacks with elite/boss)
 * - Current target: 60 px value bonus
 * - ExtraBonus: caller bonus (for example pierce follow-through)
 *
 * Switching rules:
 * - A new target must be at least 15 % lower in value than the current one.
 * - At least 0.15 s must have passed since the last switch.
 * - An invalid current target (dead, out of range, no line of sight) is
 *   replaced immediately.
 * - While LockedUntil is active (one salvo, including dart windup), the current
 *   target is kept; no other target is picked during the lock.
 */
struct FWS2AutoAimCandidate
{
	int32 Index = INDEX_NONE;
	uint64 Life = 0;
	float Distance = 0.f;
	float Hp = 0.f;
	float MaxHp = 0.f;
	float ExtraBonus = 0.f;
	bool bElite = false;
	bool bBoss = false;
};

struct FWS2AutoAimState
{
	int32 TargetIndex = INDEX_NONE;
	uint64 TargetLife = 0;
	double LastSwitchAt = -1000.0;
	double LockedUntil = -1.0;

	bool HasTarget() const { return TargetIndex != INDEX_NONE; }

	void Reset()
	{
		TargetIndex = INDEX_NONE;
		TargetLife = 0;
		LastSwitchAt = -1000.0;
		LockedUntil = -1.0;
	}

	/** Keeps the selected target for one salvo (shots or dart windup). */
	void LockForSalvo(double Now, double Seconds)
	{
		LockedUntil = FMath::Max(LockedUntil, Now + FMath::Max(0.0, Seconds));
	}
};

struct FWS2AutoAimSelection
{
	/** Index into the candidate array, or INDEX_NONE. */
	int32 CandidateIndex = INDEX_NONE;
	bool bSwitched = false;
};

namespace WS2AutoAim
{
	static constexpr float BossPriorityPx = 120.f;
	static constexpr float ElitePriorityPx = 80.f;
	static constexpr float LowHpPriorityPx = 40.f;
	static constexpr float CurrentTargetBonusPx = 60.f;
	static constexpr float LowHpFraction = 0.25f;
	static constexpr float Hysteresis = 0.15f;
	static constexpr double MinSwitchInterval = 0.15;
	static constexpr float PierceFollowThroughPx = 35.f;
	static constexpr double SalvoLockSeconds = 0.20;

	inline float PriorityBonus(const FWS2AutoAimCandidate& Candidate)
	{
		float Bonus = 0.f;
		if (Candidate.bBoss) Bonus += BossPriorityPx;
		if (Candidate.bElite) Bonus += ElitePriorityPx;
		if (Candidate.MaxHp > 0.f && Candidate.Hp > 0.f && Candidate.Hp < Candidate.MaxHp * LowHpFraction)
		{
			Bonus += LowHpPriorityPx;
		}
		return Bonus + FMath::Max(0.f, Candidate.ExtraBonus);
	}

	inline float Score(const FWS2AutoAimCandidate& Candidate, bool bCurrent = false)
	{
		const float Bonus = PriorityBonus(Candidate) + (bCurrent ? CurrentTargetBonusPx : 0.f);
		return FMath::Max(0.f, Candidate.Distance - Bonus);
	}

	inline int32 FindCandidate(const TArray<FWS2AutoAimCandidate>& Candidates, int32 Index, uint64 Life)
	{
		if (Index == INDEX_NONE) return INDEX_NONE;
		for (int32 CandidateIndex = 0; CandidateIndex < Candidates.Num(); ++CandidateIndex)
		{
			const FWS2AutoAimCandidate& Candidate = Candidates[CandidateIndex];
			if (Candidate.Index == Index && Candidate.Life == Life) return CandidateIndex;
		}
		return INDEX_NONE;
	}

	inline FWS2AutoAimSelection Select(const TArray<FWS2AutoAimCandidate>& Candidates,
		FWS2AutoAimState& State, double Now)
	{
		constexpr float TieEpsilon = 0.001f;
		int32 BestCandidate = INDEX_NONE;
		float BestScore = TNumericLimits<float>::Max();
		for (int32 CandidateIndex = 0; CandidateIndex < Candidates.Num(); ++CandidateIndex)
		{
			const float Value = Score(Candidates[CandidateIndex], false);
			if (Value < BestScore - TieEpsilon)
			{
				BestScore = Value;
				BestCandidate = CandidateIndex;
			}
		}

		const bool bLocked = Now < State.LockedUntil - 1e-6;
		const int32 CurrentCandidate = FindCandidate(Candidates, State.TargetIndex, State.TargetLife);
		if (CurrentCandidate == INDEX_NONE)
		{
			State.TargetIndex = INDEX_NONE;
			State.TargetLife = 0;
			if (bLocked || BestCandidate == INDEX_NONE)
			{
				return {};
			}
			const FWS2AutoAimCandidate& Chosen = Candidates[BestCandidate];
			State.TargetIndex = Chosen.Index;
			State.TargetLife = Chosen.Life;
			State.LastSwitchAt = Now;
			return { BestCandidate, true };
		}

		if (bLocked)
		{
			return { CurrentCandidate, false };
		}

		const FWS2AutoAimCandidate& Current = Candidates[CurrentCandidate];
		const float CurrentScore = Score(Current, true);
		int32 BestChallenger = INDEX_NONE;
		float BestChallengerScore = TNumericLimits<float>::Max();
		for (int32 CandidateIndex = 0; CandidateIndex < Candidates.Num(); ++CandidateIndex)
		{
			if (CandidateIndex == CurrentCandidate) continue;
			const float Value = Score(Candidates[CandidateIndex], false);
			if (Value < BestChallengerScore - TieEpsilon)
			{
				BestChallengerScore = Value;
				BestChallenger = CandidateIndex;
			}
		}
		const bool bElapsed = Now - State.LastSwitchAt >= MinSwitchInterval - 1e-6;
		const bool bClearlyBetter = BestChallenger != INDEX_NONE
			&& BestChallengerScore <= CurrentScore * (1.f - Hysteresis) + TieEpsilon;
		if (bElapsed && bClearlyBetter)
		{
			const FWS2AutoAimCandidate& Chosen = Candidates[BestChallenger];
			State.TargetIndex = Chosen.Index;
			State.TargetLife = Chosen.Life;
			State.LastSwitchAt = Now;
			return { BestChallenger, true };
		}
		return { CurrentCandidate, false };
	}
}
