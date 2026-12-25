#pragma once

#include "CoreMinimal.h"
#include "WS2Data.h"
#include "WS2RunState.h"

class AWS2PlayerPawn;

/**
 * One owner of the run's upgrade/shop curve.
 *
 * The measured failure mode (D:/WS2-Freebuff-Codex/PLAYTEST-WINDOWS-20261210.md,
 * Gruppe C): 68 free level-up cards plus 1 % damage per level stacked without any
 * ceiling, and the three cards came from three consecutive catalog entries. A
 * player who bought the same +10 % damage / +10 % attack speed / +10 % speed
 * cards could push every multiplier into the hundreds of percent by wave 8, so a
 * standing player cleared the arena without moving.
 *
 * This header defines the earned curve:
 *  * a repeated pick of the same stat loses value (RepeatDecay, floor share),
 *  * every percentage/count stat has a hard ceiling; gains above it are dropped,
 *  * a level-up board offers one card per group (offense / defense-mobility /
 *    utility) instead of a rotating window of neighbouring catalog rows,
 *  * catalog gear gets dearer with the wave so late material still buys something.
 *
 * Pure functions only: no world, no engine state. Tools/check_progression.py
 * reads the same constants and simulates early/mid/late scenarios.
 */
namespace WS2::Progression
{
	/** Levels 1-4 use a short early ramp (20/30/40/50 XP) so the leaner opening
	 *  waves still yield two free cards in wave 1; from level 5 the original
	 *  longer curve applies. */
	inline constexpr int32 XpBase = 55;
	inline constexpr int32 XpPerLevel = 25;
	inline constexpr int32 NextLevelXp(int32 Level)
	{
		const int32 L = FMath::Max(0, Level);
		return L <= 4 ? 10 + L * 10 : XpBase + L * XpPerLevel;
	}

	/** The n-th pick of one stat gives Decay^(n-1) of its catalog amount. */
	inline constexpr float RepeatDecay = 0.72f;

	/** No repeat ever drops below this share of the catalog amount. */
	inline constexpr float RepeatFloorShare = 0.30f;

	/** Item price grows by this share per wave after wave 1 (130 -> 278 by wave 20). */
	inline constexpr float ItemPriceGrowthPerWave = 0.06f;

	/** Ceilings for stats that add a percentage or a count to a base value. */
	inline constexpr float SpeedCapPct = 30.f;
	inline constexpr float AttackSpeedCapPct = 100.f;
	inline constexpr float DamageCapPct = 150.f;
	inline constexpr float RangedCapPct = 100.f;
	inline constexpr float MeleeCapPct = 100.f;
	inline constexpr float ElementCapPct = 120.f;
	inline constexpr float CritCapPoints = 60.f;
	inline constexpr float CritDamageCapPct = 200.f;
	inline constexpr float RangeCapPct = 50.f;
	inline constexpr float ArmorCapPoints = 15.f;
	inline constexpr float DodgeCapPoints = 60.f;
	inline constexpr float LifestealCapPct = 40.f;
	inline constexpr float KnockbackCapPct = 100.f;
	inline constexpr float RegenCapPerSecond = 12.f;
	inline constexpr float ExplosionSizeCapPct = 100.f;
	inline constexpr float PierceCapPoints = 4.f;
	inline constexpr float BounceCapPoints = 2.f;
	inline constexpr float EngineeringCapPoints = 60.f;
	inline constexpr float LuckCapPoints = 150.f;
	inline constexpr float HarvestCapPoints = 40.f;
	inline constexpr float XpGainCapPct = 50.f;
	inline constexpr float AbilityRankCapPoints = 5.f;
	inline constexpr float AbilityCooldownCapPct = 40.f;

	/** Ceiling of one stat; 0 means "no ceiling" (maxHp). */
	float StatCap(const FString& StatId);

	/** Catalog amount after the given count of earlier picks of the same stat. */
	float PickAmount(float BaseAmount, int32 PriorPicks);

	/** The part of a positive gain that still fits under the ceiling. */
	float ClampGain(const FString& StatId, float Current, float Gain);

	/** Catalog gear price for a wave; the shop shows this number. */
	int32 ItemPriceAtWave(int32 CatalogPrice, int32 Wave);

	/** One card per group so a board cannot be three copies of the same build step. */
	enum class EGroup : uint8
	{
		Offense,
		Defense,
		Utility,
		Count
	};

	EGroup GroupOf(const FString& StatId);

	/** German number text for a card ("7,2" / "10"). */
	FString FormatAmount(float Amount);

	/**
	 * Three free level-up cards: one per group, unique, deterministic per
	 * (wave, seed), never a stat already at its ceiling. Fills from the remaining
	 * pool when a group is exhausted.
	 */
	TArray<FWS2ShopOffer> LevelOffers(const WS2::FDatabase& Db, int32 Wave, int32 Seed,
		TFunctionRef<int32(const FString&)> PriorPicks, TFunctionRef<float(const FString&)> CurrentValue);

	/**
	 * Fills Offer.Compare with "aktuell → nach dem Kauf" rows for the buyer.
	 * Uses the same ClampGain ceiling ApplyStat applies; negative item values stay
	 * decreases and gains cut to zero by a ceiling are marked unchanged.
	 */
	void FillOfferCompare(const WS2::FDatabase& Db, AWS2PlayerPawn& Buyer, FWS2ShopOffer& Offer);
}
