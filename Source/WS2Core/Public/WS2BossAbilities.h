#pragma once

#include "CoreMinimal.h"

/**
 * Data-driven boss phase abilities. Every phase in bosses.json names one of
 * these mechanics via "ability"; tuning lives here so runtime and automation
 * tests share one source of truth.
 */
namespace WS2BossAbilities
{
	enum class EAbility : uint8
	{
		None,
		Bulwark,
		Mend,
		Blink,
		Rally,
		Count
	};

	inline EAbility Parse(const FString& Raw)
	{
		const FString Key = Raw.TrimStartAndEnd().ToLower();
		if (Key == TEXT("bulwark") || Key == TEXT("schildwall") || Key == TEXT("shieldwall"))
		{
			return EAbility::Bulwark;
		}
		if (Key == TEXT("mend") || Key == TEXT("regeneration") || Key == TEXT("regen"))
		{
			return EAbility::Mend;
		}
		if (Key == TEXT("blink") || Key == TEXT("phasensprung"))
		{
			return EAbility::Blink;
		}
		if (Key == TEXT("rally") || Key == TEXT("schlachtruf"))
		{
			return EAbility::Rally;
		}
		return EAbility::None;
	}

	inline const TCHAR* Key(EAbility Ability)
	{
		switch (Ability)
		{
		case EAbility::Bulwark: return TEXT("bulwark");
		case EAbility::Mend: return TEXT("mend");
		case EAbility::Blink: return TEXT("blink");
		case EAbility::Rally: return TEXT("rally");
		default: return TEXT("none");
		}
	}

	inline const TCHAR* DisplayName(EAbility Ability)
	{
		switch (Ability)
		{
		case EAbility::Bulwark: return TEXT("SCHILDWALL");
		case EAbility::Mend: return TEXT("REGENERATION");
		case EAbility::Blink: return TEXT("PHASENSPRUNG");
		case EAbility::Rally: return TEXT("SCHLACHTRUF");
		default: return TEXT("KEINE");
		}
	}

	inline bool IsSupported(EAbility Ability)
	{
		return Ability == EAbility::Bulwark || Ability == EAbility::Mend
			|| Ability == EAbility::Blink || Ability == EAbility::Rally;
	}

	/** One-line player-facing effect shown in the boss HUD and in cast toasts. */
	inline const TCHAR* EffectText(EAbility Ability)
	{
		switch (Ability)
		{
		case EAbility::Bulwark: return TEXT("Schild absorbiert · Puls +6 %");
		case EAbility::Mend: return TEXT("Heilt Boss und Gegner im Umkreis");
		case EAbility::Blink: return TEXT("Springt auf die Spielerflanke · Angriff verzögert");
		case EAbility::Rally: return TEXT("Beschleunigt Gegner in der Nähe");
		default: return TEXT("");
		}
	}

	/** HUD/toast line with ability name and effect; bPhaseStart marks the phase introduction. */
	inline FString ToastText(EAbility Ability, bool bPhaseStart)
	{
		if (!IsSupported(Ability))
		{
			return FString();
		}
		return bPhaseStart
			? FString::Printf(TEXT("NEUE PHASE · %s — %s"), DisplayName(Ability), EffectText(Ability))
			: FString::Printf(TEXT("%s — %s"), DisplayName(Ability), EffectText(Ability));
	}

	inline FString ShieldHudText(float Fraction)
	{
		if (Fraction <= 0.f)
		{
			return FString();
		}
		return FString::Printf(TEXT("SCHILD %d %%"), FMath::Clamp(FMath::RoundToInt(Fraction * 100.f), 1, 100));
	}

	inline float Cooldown(EAbility Ability, int32 PhaseIndex)
	{
		const float Scale = 1.f - 0.07f * FMath::Clamp(PhaseIndex, 0, 2);
		float Base = 0.f;
		switch (Ability)
		{
		case EAbility::Bulwark: Base = 8.0f; break;
		case EAbility::Mend: Base = 9.0f; break;
		case EAbility::Blink: Base = 6.0f; break;
		case EAbility::Rally: Base = 10.0f; break;
		default: return 0.f;
		}
		return FMath::Max(4.f, Base * Scale);
	}

	inline float InitialDelay(EAbility Ability, int32 PhaseIndex)
	{
		const float Scale = 1.f - 0.07f * FMath::Clamp(PhaseIndex, 0, 2);
		float Base = 0.f;
		switch (Ability)
		{
		case EAbility::Bulwark: Base = 5.0f; break;
		case EAbility::Mend: Base = 5.6f; break;
		case EAbility::Blink: Base = 4.0f; break;
		case EAbility::Rally: Base = 5.8f; break;
		default: return 0.f;
		}
		return FMath::Max(2.5f, Base * Scale);
	}

	inline float BulwarkFraction(int32 PhaseIndex)
	{
		return 0.16f + 0.02f * FMath::Clamp(PhaseIndex, 0, 2);
	}

	inline float BulwarkMaxFraction(int32 PhaseIndex)
	{
		return 0.28f + 0.04f * FMath::Clamp(PhaseIndex, 0, 2);
	}

	inline constexpr float BulwarkPulseFraction = 0.06f;

	inline float MendFraction(int32 PhaseIndex)
	{
		return 0.018f + 0.004f * FMath::Clamp(PhaseIndex, 0, 2);
	}

	inline float MendAmount(float MaxHp, int32 PhaseIndex)
	{
		return FMath::Clamp(MaxHp * MendFraction(PhaseIndex), 16.f, 160.f);
	}

	inline constexpr float MendRadius = 340.f;

	inline float BlinkDistance(int32 PhaseIndex)
	{
		return 280.f + 30.f * FMath::Clamp(PhaseIndex, 0, 2);
	}

	/**
	 * Blink landing candidates. The first two try the flank on either side of the
	 * boss-to-player line; the rest rotate toward the arena interior so a player
	 * in a corner still gets a full-distance jump instead of a clamped landing
	 * on top of them.
	 */
	inline constexpr int32 BlinkCandidateCount = 12;

	/** Candidate order: flanks first, then rotate inward; 180 and 0 are side-independent. */
	inline constexpr float BlinkCandidateTable[BlinkCandidateCount] = {
		90.f, -90.f, 120.f, -120.f, 60.f, -60.f,
		180.f, 150.f, -150.f, 30.f, -30.f, 0.f
	};

	inline float BlinkCandidateDegrees(int32 Side, int32 CandidateIndex)
	{
		if (CandidateIndex < 0 || CandidateIndex >= BlinkCandidateCount)
		{
			return 0.f;
		}
		const float Angle = BlinkCandidateTable[CandidateIndex];
		return (Angle == 180.f || Angle == 0.f) ? Angle : Angle * (Side >= 0 ? 1.f : -1.f);
	}

	/** Landing point at Distance from the player, rotated from the boss-to-player line. */
	inline FVector2D BlinkTarget(const FVector2D& PlayerPos, const FVector2D& FromPos, float Distance,
		int32 Side, int32 CandidateIndex)
	{
		const FVector2D ToPlayer = PlayerPos - FromPos;
		const FVector2D Dir = ToPlayer.IsNearlyZero() ? FVector2D(0.f, 1.f) : ToPlayer.GetSafeNormal();
		return PlayerPos + Dir.GetRotated(BlinkCandidateDegrees(Side, CandidateIndex)) * Distance;
	}

	/** A landing is safe only when arena clamping left most of the phase distance intact. */
	inline float BlinkMinLandingDistance(float Distance)
	{
		return FMath::Max(120.f, Distance * 0.75f);
	}

	inline bool IsSafeBlinkLanding(const FVector2D& Landing, const FVector2D& PlayerPos, float Distance)
	{
		return FVector2D::Distance(Landing, PlayerPos) >= BlinkMinLandingDistance(Distance);
	}

	inline constexpr float BlinkFireDelay = 0.55f;
	inline constexpr float BlinkRetryDelay = 1.5f;

	/** Boss volley projectiles can hit one player only once inside this window. */
	inline constexpr float BossVolleyHitGuard = 0.22f;

	inline constexpr float RallyRadius = 580.f;

	inline float RallyDuration(int32 PhaseIndex)
	{
		return 3.5f + 0.5f * FMath::Clamp(PhaseIndex, 0, 2);
	}

	inline float RallyHasteMultiplier(int32 PhaseIndex)
	{
		return 1.22f + 0.04f * FMath::Clamp(PhaseIndex, 0, 2);
	}
}
