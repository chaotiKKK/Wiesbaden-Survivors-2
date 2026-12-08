#pragma once

#include "CoreMinimal.h"

/**
 * Presentation curves shared by the HUD and the arena camera. The functions are
 * pure math on purpose: they hold the feel of a hit in one place, so the screen
 * flash, the low-health heartbeat and the camera kick stay one gesture instead
 * of three unrelated effects, and they can be tuned and verified without a
 * running world.
 */
namespace WS2CombatFeel
{
	/** Why the clock stops; heavier classes also cut lighter stops short. */
	enum class EHitWeight : uint8
	{
		Critical,
		Kill,
		EliteKill,
		BossKill
	};

	struct WS2CORE_API FHurtView
	{
		/** Screen wash in the damage colour, 0..0.34. */
		float TintAlpha = 0.f;
		/** Low-health heartbeat, 0..1. */
		float Pulse = 0.f;
	};

	/**
	 * Hit-stop length per event class. Ordinary hits return zero so a dense wave
	 * keeps a steady frame instead of stuttering on every contact; kills, crits,
	 * elites and the boss carry the weight instead.
	 */
	WS2CORE_API float HitStopSeconds(EHitWeight Weight);

	/**
	 * One stop at a time. A dense wave can kill on every frame, and stacking
	 * those requests would leave the world at 15 % speed for the rest of the
	 * run, so a new stop only starts after the previous one ended and after its
	 * own cooldown. A clearly heavier stop may cut a running lighter one short,
	 * but equal stops wait: otherwise a crit would swallow the kill that follows.
	 */
	WS2CORE_API bool AcceptHitStop(double Now, double ActiveUntil, double ActiveStopSeconds,
		double NextAllowedAt, float Seconds);

	/** Cooldown that follows a stop, so heavy events cannot chain into a freeze. */
	WS2CORE_API double HitStopCooldownSeconds(float Seconds);

	/** How long one hurt flash lasts; the HUD paints for this window. */
	WS2CORE_API float HurtFlashSeconds();

	/** Health fraction below which the heartbeat frame starts. */
	WS2CORE_API float LowHealthFraction();

	/** Camera kick for one hit; zero outside its decay window. */
	WS2CORE_API float HurtShakeStrength(float Severity, double AgeSeconds);

	/** Decaying hurt view for one damage cue plus the current health state. */
	WS2CORE_API FHurtView HurtFeedback(float Severity, double AgeSeconds, float HpFraction, double NowSeconds);
}
