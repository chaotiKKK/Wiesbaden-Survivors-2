#pragma once

#include "CoreMinimal.h"

class UWorld;

/** Locally mixed procedural SFX. */
namespace WS2Audio
{
	enum class ESfx : uint8
	{
		Shot = 0,
		Hit = 1,
		Kill = 2,
		Pickup = 3,
		LevelUp = 4,
		Wave = 5,
		Boss = 6,
		Down = 7,
		Shop = 8,
		Win = 9,
		Ability = 10,
		AbilityImpact = 11,
		BossWarning = 12,
		Defeat = 13,
		Revive = 14,
		HitBlocked = 15,
		HitCritical = 16,
		WeaponPistol,
		WeaponSmg,
		WeaponShotgun,
		WeaponChaingun,
		WeaponSniper,
		WeaponRail,
		WeaponWater,
		WeaponNunchaku,
		WeaponTesla,
		WeaponNotes,
		WeaponWrench,
		WeaponSonic,
		WeaponDirective,
		WeaponHammer,
		BossDownStone,
		BossDownMetal,
		CoverRicochet,
		CoverSplash,
		WeaponDart,
		HitHeavy,
		HitMelee,
		HitElectric,
		CrateBreak,
		WeaponKnife,
		WeaponChainsaw,
		PerfectEvade,
		WeaponCrate,
		WeaponMedgun,
		WeaponShredder,
		WeaponSpear,
		WeaponChopper,
		WeaponFlamer,
		WeaponPlasma,
		WeaponNagler,
		WeaponSchrottkanone,
		WeaponBierwerfer,
		WeaponMagnetmine,
		WeaponTaubenschwarm,
		WeaponLaserzirkel,
		WeaponBlitzableiter,
		WeaponGravgun,
		WeaponFrost,
		WeaponSpore,
		WeaponPhoton,
		WeaponArc,
		WeaponNeedle,
		WeaponVortex,
		WeaponStarfall,
		WeaponLegRheingold,
		WeaponLegNeroberg,
		WeaponLegThermal,
		WeaponGiftblick,
		WeaponBrandmauerSchildstoss,
		WeaponBrandmauerOrdnungsgewehr,
		WeaponLeonidasSchaumfaecher,
		WeaponDavidGoliathschleuder,
		WeaponPetraRuestungsbrecher,
		SecondaryReady,
		FlowStageUp,
		ZugabeReady,
		ZugabeSpent,
		ContractChosen,
		ContractFulfilled,
		ContractFailed,
		BountySpawn,
		BountyKill,
		BountyMiss,
		ArenaKill,
		BrescheBreak,
		BrescheShatter
	};

	constexpr bool IsBossDefeatCue(ESfx Sfx)
	{
		return Sfx == ESfx::BossDownStone || Sfx == ESfx::BossDownMetal;
	}

	constexpr bool IsCoverImpactCue(ESfx Sfx)
	{
		return Sfx == ESfx::CoverRicochet || Sfx == ESfx::CoverSplash;
	}

	/**
	 * Picks the single extra kill highlight cue. ESfx::Kill means "no extra cue";
	 * the regular Kill cue still plays from the crowd.
	 */
	constexpr ESfx KillHighlightCue(bool bContractFulfilled, bool bBountyKilled, bool bArenaKill, bool bBountyFailed)
	{
		return bContractFulfilled ? ESfx::ContractFulfilled
			: (bBountyKilled ? ESfx::BountyKill
			: (bArenaKill ? ESfx::ArenaKill
			: (bBountyFailed ? ESfx::BountyMiss : ESfx::Kill)));
	}

	/** Edge detector for the HUD secondary-weapon ready cue. */
	struct FSecondaryReadyCueTracker
	{
		/** True only when an equipped secondary changes from cooling to ready. */
		WS2GAMEPLAY_API bool Update(bool bEquipped, bool bReady);
		void Reset();

	private:
		bool bWasEquipped = false;
		bool bWasReady = false;
	};

	/** Plays locally; dedicated servers stay silent. Repeated events are throttled. */
	WS2GAMEPLAY_API void Play(UWorld* World, ESfx Sfx, const FVector& Location = FVector::ZeroVector, float Volume = 1.f, const AActor* Source = nullptr);
	void PrimeCue(UWorld* World, ESfx Sfx);
	void Reset(UWorld* World);
}
