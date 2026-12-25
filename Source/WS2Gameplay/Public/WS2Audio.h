#pragma once

#include "CoreMinimal.h"
#include "WS2DangerLanguage.h"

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
		BrescheShatter,
		HitSlug,
		HitWater,
		HitSonic,
		HitNotes,
		HitDirective,
		HitRail,
		HitPlasma,
		HitEmber,
		HitFrost,
		HitToxin,
		HitGravity,
		HitWeaponPistol,
		HitWeaponSmg,
		HitWeaponShotgun,
		HitWeaponChaingun,
		HitWeaponSniper,
		HitWeaponMedgun,
		HitWeaponShredder,
		HitWeaponKnife,
		HitWeaponSpear,
		HitWeaponHammer,
		HitWeaponWrench,
		HitWeaponChopper,
		HitWeaponNunchaku,
		HitWeaponFlamer,
		HitWeaponRailgun,
		HitWeaponPlasma,
		HitWeaponSonic,
		HitWeaponLoeschwasser,
		HitWeaponMusiknoten,
		HitWeaponNagler,
		HitWeaponSchrottkanone,
		HitWeaponBierwerfer,
		HitWeaponMagnetmine,
		HitWeaponTaubenschwarm,
		HitWeaponKettensaege,
		HitWeaponLaserzirkel,
		HitWeaponBlitzableiter,
		HitWeaponRatschlaege,
		HitWeaponGravgun,
		HitWeaponTesla,
		HitWeaponFrost,
		HitWeaponSpore,
		HitWeaponPhoton,
		HitWeaponArc,
		HitWeaponNeedle,
		HitWeaponVortex,
		HitWeaponStarfall,
		HitWeaponLegRheingold,
		HitWeaponLegNeroberg,
		HitWeaponLegThermal,
		HitWeaponDart,
		HitWeaponGetraenkekisten,
		HitWeaponGiftblick,
		HitWeaponBrandmauerSchildstoss,
		HitWeaponBrandmauerOrdnungsgewehr,
		HitWeaponLeonidasSchaumfaecher,
		HitWeaponDavidGoliathschleuder,
		HitWeaponPetraRuestungsbrecher,
		DangerMeleeRunner,
		DangerMeleeWalker,
		DangerRangedBolt,
		DangerRangedSpitter,
		DangerRangedBurst,
		DangerMortar,
		DangerExploder,
		DangerBossRing,
		DangerBossFan,
		DangerBossCross,
		DangerBossScatter,
		DangerBossCharge,
		DangerBossBulwark,
		DangerBossMend,
		DangerBossBlink,
		DangerBossRally,
		BossSigKurhaus,
		BossSigNerobahn,
		BossSigKochbrunnen,
		BossSigRogueki,
		BossSigBergbahn,
		BossSigSirenkollektiv,
		BossSigThermalquelle,
		BossSigMarktturm,
		WeaponTierUp,
		FusionComplete,
		CoopSignalDown,
		CoopSignalRevive,
		CoopSignalReady,
		CoopSignalSlap,
		CoopSignalAbility,
		CoopSignalZugabeReady,
		CoopSignalZugabe,
		CoopSignalEvade,
		ArenaMoodKurpark,
		ArenaMoodInnenstadt,
		ArenaMoodSchlachthof,
		ArenaMoodLabor,
		ArenaMoodRheinufer,
		ArenaMoodWarmerdamm,
		ArenaMoodNeroberg
	};

	constexpr bool IsBossDefeatCue(ESfx Sfx)
	{
		return Sfx == ESfx::BossDownStone || Sfx == ESfx::BossDownMetal;
	}

	constexpr bool IsCoverImpactCue(ESfx Sfx)
	{
		return Sfx == ESfx::CoverRicochet || Sfx == ESfx::CoverSplash;
	}

	constexpr bool IsDangerCue(ESfx Sfx)
	{
		return Sfx >= ESfx::DangerMeleeRunner && Sfx <= ESfx::DangerBossRally;
	}

	constexpr bool IsEnemyDangerCue(ESfx Sfx)
	{
		return Sfx >= ESfx::DangerMeleeRunner && Sfx <= ESfx::DangerExploder;
	}

	constexpr bool IsBossDangerCue(ESfx Sfx)
	{
		return Sfx >= ESfx::DangerBossRing && Sfx <= ESfx::DangerBossRally;
	}

	/** Crowd multicast playback gain; enemy danger cues get louder with the option on. */
	constexpr float CrowdSfxVolume(ESfx Sfx, bool bEnemyDangerMarkers)
	{
		return bEnemyDangerMarkers && IsEnemyDangerCue(Sfx) ? 0.62f : 0.42f;
	}

	/** One run-start ambience cue per arena, in WS2ArenaAtmosphere table order. */
	constexpr bool IsArenaMoodCue(ESfx Sfx)
	{
		return Sfx >= ESfx::ArenaMoodKurpark && Sfx <= ESfx::ArenaMoodNeroberg;
	}

	inline ESfx ArenaMoodCue(int32 MoodSlot)
	{
		const int32 Offset = FMath::Clamp(MoodSlot, 0,
			static_cast<int32>(ESfx::ArenaMoodNeroberg) - static_cast<int32>(ESfx::ArenaMoodKurpark));
		return static_cast<ESfx>(static_cast<int32>(ESfx::ArenaMoodKurpark) + Offset);
	}

	/** One arrival/phase cue per boss signature, in WS2BossSignatures table order. */
	constexpr bool IsBossSignatureCue(ESfx Sfx)
	{
		return Sfx >= ESfx::BossSigKurhaus && Sfx <= ESfx::BossSigMarktturm;
	}

	constexpr bool IsUpgradeCue(ESfx Sfx)
	{
		return Sfx == ESfx::WeaponTierUp || Sfx == ESfx::FusionComplete;
	}

	constexpr bool IsCoopSignalCue(ESfx Sfx)
	{
		return Sfx >= ESfx::CoopSignalDown && Sfx <= ESfx::CoopSignalEvade;
	}

	/** One local co-op cue per WS2CoopSignals kind (CueSlot order). */
	inline ESfx CoopSignalCue(int32 CueSlot)
	{
		const int32 Offset = FMath::Clamp(CueSlot, 0,
			static_cast<int32>(ESfx::CoopSignalEvade) - static_cast<int32>(ESfx::CoopSignalDown));
		return static_cast<ESfx>(static_cast<int32>(ESfx::CoopSignalDown) + Offset);
	}

	inline ESfx BossSignatureCue(int32 CueSlot)
	{
		const int32 Offset = FMath::Clamp(CueSlot, 0, static_cast<int32>(ESfx::BossSigMarktturm) - static_cast<int32>(ESfx::BossSigKurhaus));
		return static_cast<ESfx>(static_cast<int32>(ESfx::BossSigKurhaus) + Offset);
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

	/** Own sound cue per danger kind; the palette and mixer share this mapping. */
	inline ESfx DangerCue(WS2Danger::EKind Kind)
	{
		switch (Kind)
		{
		case WS2Danger::EKind::MeleeRunner: return ESfx::DangerMeleeRunner;
		case WS2Danger::EKind::MeleeWalker: return ESfx::DangerMeleeWalker;
		case WS2Danger::EKind::RangedBolt: return ESfx::DangerRangedBolt;
		case WS2Danger::EKind::RangedSpitter: return ESfx::DangerRangedSpitter;
		case WS2Danger::EKind::RangedBurst: return ESfx::DangerRangedBurst;
		case WS2Danger::EKind::Mortar: return ESfx::DangerMortar;
		case WS2Danger::EKind::Exploder: return ESfx::DangerExploder;
		case WS2Danger::EKind::BossRing: return ESfx::DangerBossRing;
		case WS2Danger::EKind::BossFan: return ESfx::DangerBossFan;
		case WS2Danger::EKind::BossCross: return ESfx::DangerBossCross;
		case WS2Danger::EKind::BossScatter: return ESfx::DangerBossScatter;
		case WS2Danger::EKind::BossCharge: return ESfx::DangerBossCharge;
		case WS2Danger::EKind::BossBulwark: return ESfx::DangerBossBulwark;
		case WS2Danger::EKind::BossMend: return ESfx::DangerBossMend;
		case WS2Danger::EKind::BossBlink: return ESfx::DangerBossBlink;
		case WS2Danger::EKind::BossRally: return ESfx::DangerBossRally;
		default: return ESfx::DangerMeleeRunner;
		}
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
