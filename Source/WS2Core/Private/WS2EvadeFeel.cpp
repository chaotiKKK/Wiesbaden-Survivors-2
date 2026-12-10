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
