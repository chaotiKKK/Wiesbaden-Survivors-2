#pragma once

#include "CoreMinimal.h"

/**
 * Timing for the evade's defensive window and the perfect-dodge reward.
 * The values live in one place so the pawn, the HUD and the native test
 * describe the same mechanic.
 */
namespace WS2EvadeFeel
{
	/** How long the dash ignores avoidable damage, counted from its start. */
	WS2CORE_API float InvulnerabilitySeconds();

	/** How long a perfect dodge keeps the fire-rate surge. */
	WS2CORE_API float AdrenalineSeconds();

	/** Added attack speed while the surge is active. */
	WS2CORE_API float AdrenalineAttackSpeedPct();

	/** True only inside the invulnerability window of an evade that started at StartedAt. */
	WS2CORE_API bool IsInvulnerable(double StartedAt, double Now);

	/** True while the surge end time is still ahead. */
	WS2CORE_API bool HasAdrenaline(double Until, double Now);

	/** Whole and fractional seconds left on the surge, never negative. */
	WS2CORE_API float RemainingSeconds(double Until, double Now);

	/** Short time warp on a perfect dodge: the world slows down briefly. */
	WS2CORE_API float SlowMoSeconds();
	WS2CORE_API float SlowMoScale();
	/** Share of the evade cooldown refunded on a perfect dodge, in percent. */
	WS2CORE_API float CooldownRefundPct();
	WS2CORE_API float RefundedCooldownSeconds(float CooldownLength);
	/** Evade ready time after the perfect-dodge refund, never earlier than Now. */
	WS2CORE_API double ReadyAtAfterPerfectEvade(double ReadyAt, double Now, float CooldownLength);
	/** Gold ring cue drawn around the dodging pawn. */
	WS2CORE_API float RingRadius();
	WS2CORE_API float RingCueSeconds();
}
