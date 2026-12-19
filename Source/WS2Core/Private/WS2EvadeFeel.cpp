#include "WS2EvadeFeel.h"

namespace
{
	// The dash lasts 0.18 s. Its first 0.14 s cover the contact frames a player
	// reads as the dodge; the last 40 ms settle the body without a second
	// invulnerability state. A perfect dodge spends that same window, so the
	// reward is tied to the defensive timing rather than to a second timer.
	constexpr float EvadeInvulnerabilitySeconds = 0.14f;
	constexpr float AdrenalineDurationSeconds = 2.5f;
	constexpr float AdrenalineAttackSpeed = 25.f;
	constexpr float PerfectSlowMoSeconds = 0.30f;
	constexpr float PerfectSlowMoScale = 0.45f;
	constexpr float PerfectCooldownRefundPct = 20.f;
	constexpr float PerfectRingRadius = 86.f;
	constexpr float PerfectRingSeconds = 0.35f;
}

float WS2EvadeFeel::InvulnerabilitySeconds()
{
	return EvadeInvulnerabilitySeconds;
}

float WS2EvadeFeel::AdrenalineSeconds()
{
	return AdrenalineDurationSeconds;
}

float WS2EvadeFeel::AdrenalineAttackSpeedPct()
{
	return AdrenalineAttackSpeed;
}

bool WS2EvadeFeel::IsInvulnerable(double StartedAt, double Now)
{
	if (StartedAt < 0.0 || Now < StartedAt)
	{
		return false;
	}
	return Now < StartedAt + EvadeInvulnerabilitySeconds;
}

bool WS2EvadeFeel::HasAdrenaline(double Until, double Now)
{
	return Until > 0.0 && Now < Until;
}

float WS2EvadeFeel::RemainingSeconds(double Until, double Now)
{
	return static_cast<float>(FMath::Max(0.0, Until - Now));
}

float WS2EvadeFeel::SlowMoSeconds()
{
	return PerfectSlowMoSeconds;
}

float WS2EvadeFeel::SlowMoScale()
{
	return PerfectSlowMoScale;
}

float WS2EvadeFeel::CooldownRefundPct()
{
	return PerfectCooldownRefundPct;
}

float WS2EvadeFeel::RefundedCooldownSeconds(float CooldownLength)
{
	return FMath::Max(0.f, CooldownLength) * PerfectCooldownRefundPct * 0.01f;
}

double WS2EvadeFeel::ReadyAtAfterPerfectEvade(double ReadyAt, double Now, float CooldownLength)
{
	return FMath::Max(Now, ReadyAt - static_cast<double>(RefundedCooldownSeconds(CooldownLength)));
}

float WS2EvadeFeel::RingRadius()
{
	return PerfectRingRadius;
}

float WS2EvadeFeel::RingCueSeconds()
{
	return PerfectRingSeconds;
}
