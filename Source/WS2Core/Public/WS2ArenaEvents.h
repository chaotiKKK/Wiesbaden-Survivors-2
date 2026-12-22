#pragma once

#include "CoreMinimal.h"

/**
 * Encounter variety without new assets: deterministic arena events, wave
 * composition patterns and elite affixes on top of the existing enemy roster.
 * Pure functions so gameplay, HUD text and automation tests share one source.
 */
namespace WS2ArenaEvents
{
	enum class EWaveEvent : uint8
	{
		None = 0,
		EliteAlarm = 1,
		Goldrausch = 2,
		Sturm = 3,
		Blutmond = 4
	};

	enum class EWavePattern : uint8
	{
		Mixed = 0,
		Swarm = 1,
		Ranged = 2,
		Heavy = 3,
		Elite = 4
	};

	struct FEventModifiers
	{
		float EnemySpeedMul = 1.f;
		float EnemyDamageMul = 1.f;
		float XpMul = 1.f;
		float MaterialMul = 1.f;
		bool bElitePack = false;
	};

	inline uint32 MixHash(const FString& ArenaId, int32 Seed, int32 Wave, uint32 Salt)
	{
		return FCrc::StrCrc32(*ArenaId) ^ (static_cast<uint32>(Seed) * 2654435761u)
			^ (static_cast<uint32>(FMath::Max(0, Wave)) * 40503u) ^ Salt;
	}

	/** Arena events run on even waves (never on the odd boss slots). */
	inline EWaveEvent EventForWave(int32 Wave, int32 Seed, const FString& ArenaId)
	{
		if (Wave < 2 || (Wave % 2) != 0)
		{
			return EWaveEvent::None;
		}
		const uint32 Pick = MixHash(ArenaId, Seed, Wave, 0x9E3779B9u) % 4u;
		return static_cast<EWaveEvent>(1 + Pick);
	}

	inline const TCHAR* EventKey(EWaveEvent Event)
	{
		switch (Event)
		{
		case EWaveEvent::EliteAlarm: return TEXT("elitealarm");
		case EWaveEvent::Goldrausch: return TEXT("goldrausch");
		case EWaveEvent::Sturm: return TEXT("sturm");
		case EWaveEvent::Blutmond: return TEXT("blutmond");
		default: return TEXT("none");
		}
	}

	inline const TCHAR* EventName(EWaveEvent Event)
	{
		switch (Event)
		{
		case EWaveEvent::EliteAlarm: return TEXT("ELITEALARM");
		case EWaveEvent::Goldrausch: return TEXT("GOLDRAUSCH");
		case EWaveEvent::Sturm: return TEXT("STURM");
		case EWaveEvent::Blutmond: return TEXT("BLUTMOND");
		default: return TEXT("");
		}
	}

	inline FString EventSummary(EWaveEvent Event)
	{
		switch (Event)
		{
		case EWaveEvent::EliteAlarm: return TEXT("ELITEALARM: Elite-Wache und Schildträger verstärken die Welle.");
		case EWaveEvent::Goldrausch: return TEXT("GOLDRAUSCH: Doppelte Materialien in dieser Welle.");
		case EWaveEvent::Sturm: return TEXT("STURM: Gegner sind 15% schneller.");
		case EWaveEvent::Blutmond: return TEXT("BLUTMOND: Gegner +20% Schaden, aber +20% XP.");
		default: return FString();
		}
	}

	inline FEventModifiers EventModifiers(EWaveEvent Event)
	{
		FEventModifiers Mods;
		switch (Event)
		{
		case EWaveEvent::EliteAlarm:
			Mods.bElitePack = true;
			Mods.XpMul = 1.1f;
			break;
		case EWaveEvent::Goldrausch:
			Mods.MaterialMul = 2.f;
			break;
		case EWaveEvent::Sturm:
			Mods.EnemySpeedMul = 1.15f;
			break;
		case EWaveEvent::Blutmond:
			Mods.EnemyDamageMul = 1.2f;
			Mods.XpMul = 1.2f;
			break;
		default:
			break;
		}
		return Mods;
	}

	inline constexpr uint32 PatternClassMaskAll = 0xFu;
	// Opening pattern waves 2-3 announce only Heavy/Ranged as soon as one
	// type of the class is unlocked; wave 4 stays mixed. From wave 7 on all
	// classes are available on odd waves when at least PatternMinAvailableTypes
	// enemies of the class are unlocked.
	inline constexpr int32 PatternMinAvailableTypes = 2;
	inline constexpr int32 PatternFirstWave = 2;
	inline constexpr int32 PatternOpeningLastWave = 3;
	inline constexpr int32 PatternRegularFirstWave = 7;
	inline constexpr int32 PatternOpeningMinAvailableTypes = 1;
	// Target share of queued arrivals per pattern, in per mille. Mixed (0) keeps
	// the untouched base roster.
	inline constexpr int32 PatternSharePermilleSwarm = 840;
	inline constexpr int32 PatternSharePermilleRanged = 520;
	inline constexpr int32 PatternSharePermilleHeavy = 400;
	inline constexpr int32 PatternSharePermilleElite = 200;
	// Opening W2 Heavy and opening W3 Ranged are calibrated slightly away from
	// the regular targets so the opening rosters stay playable across all
	// arenas and threat tiers. W3 Ranged 500 fixes the nightmare probe but
	// misses the master probe in wave 3; 518 keeps both probes at wave 5.
	inline constexpr int32 PatternSharePermilleHeavyOpening = 410;
	inline constexpr int32 PatternSharePermilleRangedOpening = 518;

	inline uint32 PatternClassBit(EWavePattern Pattern)
	{
		switch (Pattern)
		{
		case EWavePattern::Swarm: return 1u << 0;
		case EWavePattern::Ranged: return 1u << 1;
		case EWavePattern::Heavy: return 1u << 2;
		case EWavePattern::Elite: return 1u << 3;
		default: return 0u;
		}
	}

	inline bool IsPatternAvailable(EWavePattern Pattern, uint32 AvailableMask)
	{
		const uint32 Bit = PatternClassBit(Pattern);
		return Bit != 0u && (AvailableMask & Bit) != 0u;
	}

	/** True on the opening pattern waves 2-3. */
	inline bool IsOpeningPatternWave(int32 Wave)
	{
		return Wave >= PatternFirstWave && Wave <= PatternOpeningLastWave;
	}

	/** True on the opening waves 2-3 and on odd waves from wave 7 on. */
	inline bool IsPatternWave(int32 Wave)
	{
		return IsOpeningPatternWave(Wave)
			|| (Wave >= PatternRegularFirstWave && (Wave % 2) == 1);
	}

	/**
	 * Picks the announced pattern deterministically. Only a class that is
	 * available in the wave can be announced; otherwise the wave falls back to
	 * Mixed (the untouched roster).
	 */
	inline EWavePattern PatternForWave(int32 Wave, int32 Seed, const FString& ArenaId,
		uint32 AvailableMask = PatternClassMaskAll)
	{
		const uint32 Pick = MixHash(ArenaId, Seed, Wave, 0x85EBCA6Bu) % 4u;
		const EWavePattern Wanted = static_cast<EWavePattern>(1 + Pick);
		return IsPatternAvailable(Wanted, AvailableMask) ? Wanted : EWavePattern::Mixed;
	}

	inline const TCHAR* PatternName(EWavePattern Pattern)
	{
		switch (Pattern)
		{
		case EWavePattern::Swarm: return TEXT("SCHWARM");
		case EWavePattern::Ranged: return TEXT("FERNKAMPF");
		case EWavePattern::Heavy: return TEXT("PANZER");
		case EWavePattern::Elite: return TEXT("ELITE");
		default: return TEXT("GEMISCHT");
		}
	}

	inline bool IsSwarmEnemy(const FString& Id)
	{
		return Id == TEXT("runner") || Id == TEXT("swarm") || Id == TEXT("shardling") || Id == TEXT("leech")
			|| Id == TEXT("blinker") || Id == TEXT("flyer") || Id == TEXT("spliter");
	}

	inline bool IsRangedEnemy(const FString& Id)
	{
		// Weaver is a support spawner (COMBAT ROSTER counts it as support), not a
		// direct ranged attacker, so it must not dominate the ranged pattern class.
		return Id == TEXT("shooter") || Id == TEXT("spitter") || Id == TEXT("mortar") || Id == TEXT("sentinel")
			|| Id == TEXT("siren") || Id == TEXT("bomber") || Id == TEXT("spinner");
	}

	inline bool IsSupportEnemy(const FString& Id)
	{
		// Support spawners/buffers; COMBAT ROSTER reports them separately from
		// ranged attackers and melee enemies.
		return Id == TEXT("healer") || Id == TEXT("shielder") || Id == TEXT("summoner") || Id == TEXT("weaver");
	}

	inline bool IsHeavyEnemy(const FString& Id)
	{
		return Id == TEXT("tank") || Id == TEXT("juggernaut") || Id == TEXT("shielder") || Id == TEXT("shielded")
			|| Id == TEXT("charger") || Id == TEXT("walker") || Id == TEXT("elite") || Id == TEXT("mirror");
	}

	inline bool IsEliteEnemy(const FString& Id)
	{
		return Id == TEXT("elite") || Id == TEXT("juggernaut") || Id == TEXT("healer") || Id == TEXT("shielder")
			|| Id == TEXT("mirror") || Id == TEXT("vampire") || Id == TEXT("summoner") || Id == TEXT("siren");
	}

	/** Class membership of a wave pattern; Mixed has no pattern class. */
	inline bool IsPatternClassEnemy(EWavePattern Pattern, const FString& Id)
	{
		switch (Pattern)
		{
		case EWavePattern::Swarm: return IsSwarmEnemy(Id);
		case EWavePattern::Ranged: return IsRangedEnemy(Id);
		case EWavePattern::Heavy: return IsHeavyEnemy(Id);
		case EWavePattern::Elite: return IsEliteEnemy(Id);
		default: return false;
		}
	}

	inline int32 PatternClassSharePermille(EWavePattern Pattern)
	{
		switch (Pattern)
		{
		case EWavePattern::Swarm: return PatternSharePermilleSwarm;
		case EWavePattern::Ranged: return PatternSharePermilleRanged;
		case EWavePattern::Heavy: return PatternSharePermilleHeavy;
		case EWavePattern::Elite: return PatternSharePermilleElite;
		default: return 0;
		}
	}

	/** Effective per-mille target for this wave (opening shares are calibrated). */
	inline int32 PatternSharePermilleForWave(EWavePattern Pattern, int32 Wave)
	{
		if (IsOpeningPatternWave(Wave))
		{
			if (Pattern == EWavePattern::Heavy)
			{
				return PatternSharePermilleHeavyOpening;
			}
			if (Pattern == EWavePattern::Ranged)
			{
				return PatternSharePermilleRangedOpening;
			}
		}
		return PatternClassSharePermille(Pattern);
	}

	/** HUD detail line for a wave without an arena event. */
	inline FString PatternSummary(EWavePattern Pattern)
	{
		switch (Pattern)
		{
		case EWavePattern::Swarm: return TEXT("SCHWARM: Viele schnelle, leichte Gegner in dichten Gruppen.");
		case EWavePattern::Ranged: return TEXT("FERNKAMPF: Fernkämpfer dominieren, weicht ihren Salven aus.");
		case EWavePattern::Heavy: return TEXT("PANZER: Schwere und gepanzerte Gegner dominieren die Welle.");
		case EWavePattern::Elite: return TEXT("ELITE: Elite- und Spezialgegner dominieren die Welle.");
		default: return TEXT("Gemischte Welle ohne Sondereffekt.");
		}
	}

	/** Elite-class enemies carry one affix per spawn to vary fights. */
	inline bool IsEliteClass(const FString& Id)
	{
		return Id == TEXT("elite") || Id == TEXT("juggernaut") || Id == TEXT("mirror") || Id == TEXT("vampire");
	}

	inline int32 EliteAffixFor(int32 Wave, int32 Index)
	{
		return (FMath::Max(1, Wave) * 7 + FMath::Max(0, Index) * 13) % 3;
	}

	inline const TCHAR* EliteAffixName(int32 Affix)
	{
		switch (((Affix % 3) + 3) % 3)
		{
		case 0: return TEXT("ROBUST");
		case 1: return TEXT("FLINK");
		default: return TEXT("BRUTAL");
		}
	}

	inline void ApplyEliteAffix(int32 Affix, float& InOutHp, float& InOutDamage, float& InOutSpeed)
	{
		switch (((Affix % 3) + 3) % 3)
		{
		case 0: InOutHp *= 1.45f; break;
		case 1: InOutSpeed *= 1.25f; InOutDamage *= 1.10f; break;
		default: InOutDamage *= 1.35f; break;
		}
	}

	/** Extra enemy ids added to an EliteAlarm wave. */
	inline void ElitePackIds(TArray<FString>& OutIds)
	{
		OutIds = { TEXT("elite"), TEXT("shielded"), TEXT("shielded") };
	}
}
