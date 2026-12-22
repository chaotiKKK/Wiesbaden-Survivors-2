#include "WS2CombatFeel.h"

namespace
{
	// One tuning block for the whole hurt gesture. A hit arrives instantly, fades
	// inside half a second and never outlives the camera kick that sells it.
	constexpr float HurtDecaySeconds = 0.42f;
	constexpr float MaxTintAlpha = 0.34f;
	constexpr float PulseStartFraction = 0.32f;
	constexpr float CriticalFraction = 0.12f;
	constexpr float PulseHz = 1.18f;
	constexpr float ShakeDecaySeconds = 0.34f;
	constexpr float CriticalPulseScale = 1.f;
	constexpr float WarningPulseScale = 0.62f;
	constexpr double MinimumHitStopCooldown = 0.16;
	constexpr double HitStopCooldownPadding = 0.08;
}

float WS2CombatFeel::HitStopSeconds(EHitWeight Weight)
{
	switch (Weight)
	{
	case EHitWeight::BossKill:
		return 0.22f;
	case EHitWeight::EliteKill:
		return 0.12f;
	case EHitWeight::Kill:
		return 0.045f;
	case EHitWeight::Critical:
		return 0.035f;
	default:
		return 0.f;
	}
}

bool WS2CombatFeel::AcceptHitStop(double Now, double ActiveUntil, double ActiveStopSeconds,
	double NextAllowedAt, float Seconds)
{
	if (Seconds <= 0.f)
	{
		return false;
	}
	// A clearly heavier hit may cut a running lighter stop short, even inside the
	// cooldown the lighter stop armed; equal stops wait their turn.
	const bool bHeavier = Now < ActiveUntil && Seconds > ActiveStopSeconds + 0.001f;
	if (bHeavier)
	{
		return true;
	}
	return Now >= ActiveUntil && Now >= NextAllowedAt;
}

double WS2CombatFeel::HitStopCooldownSeconds(float Seconds)
{
	return FMath::Max(MinimumHitStopCooldown, static_cast<double>(Seconds) + HitStopCooldownPadding);
}

float WS2CombatFeel::HurtFlashSeconds()
{
	return HurtDecaySeconds;
}

float WS2CombatFeel::LowHealthFraction()
{
	return PulseStartFraction;
}

float WS2CombatFeel::HurtShakeStrength(float Severity, double AgeSeconds)
{
	if (AgeSeconds < 0.0 || AgeSeconds >= ShakeDecaySeconds)
	{
		return 0.f;
	}
	return FMath::Clamp(Severity, 0.f, 1.f) *
		FMath::Square(1.f - static_cast<float>(AgeSeconds / ShakeDecaySeconds));
}

WS2CombatFeel::FHurtView WS2CombatFeel::HurtFeedback(float Severity, double AgeSeconds, float HpFraction,
	double NowSeconds)
{
	FHurtView View;
	const float Clamped = FMath::Clamp(Severity, 0.f, 1.f);
	if (AgeSeconds >= 0.0 && AgeSeconds < HurtDecaySeconds)
	{
		const float Age = static_cast<float>(AgeSeconds);
		const float Falloff = FMath::Square(1.f - Age / HurtDecaySeconds);
		View.TintAlpha = MaxTintAlpha * Clamped * Falloff;
	}

	// Below a third of the health the border breathes with the heartbeat; the
	// last tenth beats at full strength so the danger reads without a number.
	const float Health = FMath::Clamp(HpFraction, 0.f, 1.f);
	if (Health > 0.f && Health < PulseStartFraction)
	{
		const float Pressure = (PulseStartFraction - Health) / PulseStartFraction;
		const float Beat = 0.5f + 0.5f * FMath::Sin(static_cast<float>(NowSeconds) * UE_TWO_PI * PulseHz);
		const float Scale = Health < CriticalFraction ? CriticalPulseScale : WarningPulseScale;
		View.Pulse = FMath::Clamp(Pressure * Scale * (0.55f + 0.45f * Beat), 0.f, 1.f);
	}
	return View;
}

WS2CombatFeel::FDefeatFlashBudget WS2CombatFeel::DefeatFlashBudget(bool bReduceFlash, bool bElite)
{
	FDefeatFlashBudget Budget;
	Budget.MaxPlumes = bElite ? 4 : 3;
	Budget.MaxPopSparks = bElite ? 10 : 8;
	if (bReduceFlash)
	{
		Budget.BurstAlphaScale = 0.20f;
		Budget.SplashAlphaScale = 0.55f;
		Budget.DustAlphaScale = 0.40f;
		Budget.MaxPlumes = bElite ? 2 : 1;
		Budget.MaxPopSparks = bElite ? 3 : 2;
		Budget.MaxTrailSparks = 1;
	}
	return Budget;
}

namespace
{
	using WS2CombatReadability::EContour;
	using WS2CombatReadability::EMarker;
	using WS2CombatReadability::EMotion;
	using WS2CombatReadability::FCombatMarkerStyle;

	// Keep this table in enum order. Marker colours avoid amber (stun, Bresche,
	// old attack warnings), green/blue hazard fields, red enemy shots and the
	// dark floor; each marker owns a different motion and contour rule.
	const FCombatMarkerStyle MarkerStyles[] = {
		// EliteAura: violet, rotating double outline with pulsing nodes.
		{ FLinearColor(0.68f, 0.24f, 1.00f), FLinearColor(0.88f, 0.62f, 1.00f),
		  FLinearColor(0.045f, 0.012f, 0.075f), EMotion::RotatePulse, EContour::DoubleOutlineNodes, 0.60f },
		// EnemyAttack: bright lime, sweeping progress fill inside a wide dark outline.
		{ FLinearColor(0.62f, 1.00f, 0.18f), FLinearColor(0.88f, 1.00f, 0.52f),
		  FLinearColor(0.035f, 0.050f, 0.010f), EMotion::SweepProgress, EContour::WideDarkOutline, 0.60f },
		// BossAttack: magenta, dashed pulse with a dark dashed outline.
		{ FLinearColor(1.00f, 0.12f, 0.76f), FLinearColor(1.00f, 0.55f, 0.92f),
		  FLinearColor(0.055f, 0.010f, 0.040f), EMotion::DashedPulse, EContour::DashedDarkOutline, 0.60f },
		// Reference palette used by the readability tests.
		{ FLinearColor(0.07f, 0.075f, 0.085f), FLinearColor::White, FLinearColor::Black, EMotion::Static, EContour::Flat, 1.f },
		{ FLinearColor(0.33f, 0.40f, 0.10f), FLinearColor::White, FLinearColor::Black, EMotion::Static, EContour::Flat, 1.f },
		{ FLinearColor(0.13f, 0.34f, 0.43f), FLinearColor::White, FLinearColor::Black, EMotion::Static, EContour::Flat, 1.f },
		{ FLinearColor(1.00f, 0.28f, 0.33f), FLinearColor::White, FLinearColor::Black, EMotion::Static, EContour::Flat, 1.f },
		{ FLinearColor(0.30f, 0.88f, 1.00f), FLinearColor::White, FLinearColor::Black, EMotion::Static, EContour::Flat, 1.f },
		{ FLinearColor(1.00f, 0.74f, 0.06f), FLinearColor::White, FLinearColor::Black, EMotion::Static, EContour::Flat, 1.f },
		{ FLinearColor(1.00f, 0.70f, 0.22f), FLinearColor::White, FLinearColor::Black, EMotion::Static, EContour::Flat, 1.f },
	};
	static_assert(UE_ARRAY_COUNT(MarkerStyles) == static_cast<int32>(EMarker::Count), "MarkerStyles must match EMarker");
}

const WS2CombatReadability::FCombatMarkerStyle& WS2CombatReadability::MarkerStyle(EMarker Marker)
{
	const int32 Index = FMath::Clamp(static_cast<int32>(Marker), 0, static_cast<int32>(EMarker::Count) - 1);
	return MarkerStyles[Index];
}

float WS2CombatReadability::IntensityScale(EMarker Marker, bool bReduceFlash)
{
	return bReduceFlash ? FMath::Clamp(MarkerStyle(Marker).ReduceFlashScale, 0.25f, 1.f) : 1.f;
}
