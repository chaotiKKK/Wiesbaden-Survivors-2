#pragma once

#include "CoreMinimal.h"

/**
 * Pure presentation state for the bulwark shield wall. The renderer and the
 * automation test share this state machine so the shield ring, pulse and break
 * end cue always agree with the authoritative shield values.
 */
namespace WS2BossShieldVisual
{
	constexpr float PulseDuration = 0.65f;
	constexpr float BreakDuration = 0.75f;
	constexpr int32 RingSegments = 16;

	struct FState
	{
		bool bInitialized = false;
		float LastPct = 0.f;
		uint16 LastPulseSerial = 0;
		uint16 LastBreakSerial = 0;
		double PulseStartedAt = -1000.0;
		double BreakStartedAt = -1000.0;
	};

	struct FFrame
	{
		bool bActive = false;
		float Pct = 0.f;
		/** 1 at the pulse start, 0 after PulseDuration. */
		float Pulse = 0.f;
		/** 1 at the break start, 0 after BreakDuration. */
		float Break = 0.f;
		float PulseAge = 0.f;
		float BreakAge = 0.f;
		bool bPulseEdge = false;
		bool bBreakEdge = false;
	};

	inline FFrame Advance(FState& State, float ShieldPct, uint16 PulseSerial, uint16 BreakSerial, double Now)
	{
		const float Pct = FMath::Clamp(ShieldPct, 0.f, 1.f);
		FFrame Frame;
		bool bPulseEdge = false;
		bool bBreakEdge = false;
		if (!State.bInitialized)
		{
			State.bInitialized = true;
			State.LastPct = Pct;
			State.LastPulseSerial = PulseSerial;
			State.LastBreakSerial = BreakSerial;
			if (Pct > 0.f)
			{
				State.PulseStartedAt = Now;
				bPulseEdge = true;
			}
		}
		else
		{
			if (PulseSerial != State.LastPulseSerial)
			{
				State.LastPulseSerial = PulseSerial;
				State.PulseStartedAt = Now;
				bPulseEdge = true;
			}
			else if (Pct > State.LastPct + 0.002f)
			{
				State.PulseStartedAt = Now;
				bPulseEdge = true;
			}
			if (BreakSerial != State.LastBreakSerial)
			{
				State.LastBreakSerial = BreakSerial;
				State.BreakStartedAt = Now;
				bBreakEdge = true;
			}
			else if (State.LastPct > 0.f && Pct <= 0.f)
			{
				State.BreakStartedAt = Now;
				bBreakEdge = true;
			}
			State.LastPct = Pct;
		}
		const double PulseAge = Now - State.PulseStartedAt;
		const double BreakAge = Now - State.BreakStartedAt;
		Frame.bActive = Pct > 0.f;
		Frame.Pct = Pct;
		Frame.PulseAge = static_cast<float>(FMath::Max(0.0, PulseAge));
		Frame.BreakAge = static_cast<float>(FMath::Max(0.0, BreakAge));
		Frame.Pulse = PulseAge >= 0.0 && PulseAge < PulseDuration
			? static_cast<float>(1.0 - PulseAge / PulseDuration) : 0.f;
		Frame.Break = BreakAge >= 0.0 && BreakAge < BreakDuration
			? static_cast<float>(1.0 - BreakAge / BreakDuration) : 0.f;
		Frame.bPulseEdge = bPulseEdge;
		Frame.bBreakEdge = bBreakEdge;
		return Frame;
	}

	inline int32 FilledSegments(float Pct)
	{
		return FMath::Clamp(FMath::CeilToInt(FMath::Clamp(Pct, 0.f, 1.f) * RingSegments), 0, RingSegments);
	}
}
