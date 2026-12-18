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

	inline EWavePattern PatternForWave(int32 Wave, int32 Seed, const FString& ArenaId, EWaveEvent Event)
	{
		if (Event == EWaveEvent::EliteAlarm)
		{
			return EWavePattern::Elite;
		}
		const uint32 Pick = MixHash(ArenaId, Seed, Wave, 0x85EBCA6Bu) % 4u;
		return static_cast<EWavePattern>(1 + Pick);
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
		return Id == TEXT("shooter") || Id == TEXT("spitter") || Id == TEXT("mortar") || Id == TEXT("sentinel")
			|| Id == TEXT("siren") || Id == TEXT("bomber") || Id == TEXT("spinner") || Id == TEXT("weaver");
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

	/** Weight multiplier for the wave pattern; keeps every enemy available. */
	inline float PatternWeightMultiplier(EWavePattern Pattern, const FString& Id)
	{
		switch (Pattern)
		{
		case EWavePattern::Swarm:
			return IsSwarmEnemy(Id) ? 2.6f : (IsRangedEnemy(Id) ? 0.7f : 1.f);
		case EWavePattern::Ranged:
			return IsRangedEnemy(Id) ? 3.0f : (IsHeavyEnemy(Id) ? 0.7f : 1.f);
		case EWavePattern::Heavy:
			return IsHeavyEnemy(Id) ? 2.8f : (IsSwarmEnemy(Id) ? 0.7f : 1.f);
		case EWavePattern::Elite:
			return IsEliteEnemy(Id) ? 3.2f : 1.f;
		default:
			return 1.f;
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
