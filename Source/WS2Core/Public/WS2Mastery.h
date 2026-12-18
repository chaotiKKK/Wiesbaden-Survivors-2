#pragma once

#include "CoreMinimal.h"

/**
 * Long-term goals: hero mastery levels, arena medals per clear and optional
 * higher threat tiers. Pure formulas shared by gameplay, UI and tests.
 */
namespace WS2Mastery
{
	inline constexpr int32 MaxThreatTier = 3;
	inline constexpr int32 XpPerLevel = 500;
	inline constexpr int32 MaxMasteryLevel = 20;

	struct FThreatModifiers
	{
		float EnemyHp = 1.f;
		float EnemyDamage = 1.f;
		float EnemySpeed = 1.f;
		float XpBonus = 0.f;
		int32 MaterialBonusPercent = 0;
	};

	inline FThreatModifiers ThreatModifiers(int32 Tier)
	{
		switch (FMath::Clamp(Tier, 0, MaxThreatTier))
		{
		case 1: return { 1.35f, 1.20f, 1.05f, 0.10f, 15 };
		case 2: return { 1.75f, 1.45f, 1.10f, 0.20f, 30 };
		case 3: return { 2.25f, 1.75f, 1.15f, 0.35f, 50 };
		default: return {};
		}
	}

	inline const TCHAR* ThreatName(int32 Tier)
	{
		switch (FMath::Clamp(Tier, 0, MaxThreatTier))
		{
		case 1: return TEXT("SCHWER");
		case 2: return TEXT("ALBTRAUM");
		case 3: return TEXT("MEISTER");
		default: return TEXT("NORMAL");
		}
	}

	inline const TCHAR* ThreatOption(int32 Tier)
	{
		switch (FMath::Clamp(Tier, 0, MaxThreatTier))
		{
		case 1: return TEXT("hard");
		case 2: return TEXT("nightmare");
		case 3: return TEXT("master");
		default: return TEXT("normal");
		}
	}

	inline int32 ParseThreatOption(const FString& Value)
	{
		const FString Trimmed = Value.TrimStartAndEnd();
		if (Trimmed.IsNumeric())
		{
			return FMath::Clamp(FCString::Atoi(*Trimmed), 0, MaxThreatTier);
		}
		if (Trimmed.Equals(TEXT("hard"), ESearchCase::IgnoreCase) || Trimmed.Equals(TEXT("schwer"), ESearchCase::IgnoreCase)) return 1;
		if (Trimmed.Equals(TEXT("nightmare"), ESearchCase::IgnoreCase) || Trimmed.Equals(TEXT("albtraum"), ESearchCase::IgnoreCase)) return 2;
		if (Trimmed.Equals(TEXT("master"), ESearchCase::IgnoreCase) || Trimmed.Equals(TEXT("meister"), ESearchCase::IgnoreCase)) return 3;
		return 0;
	}

	inline int32 MasteryLevelForXp(int32 Xp)
	{
		return FMath::Clamp(1 + FMath::Max(0, Xp) / XpPerLevel, 1, MaxMasteryLevel);
	}

	inline int32 MasteryXpIntoLevel(int32 Xp)
	{
		return FMath::Max(0, Xp) % XpPerLevel;
	}

	inline const TCHAR* MasteryTitle(int32 Level)
	{
		if (Level >= 18) return TEXT("Legende");
		if (Level >= 12) return TEXT("Meister");
		if (Level >= 6) return TEXT("Veteran");
		if (Level >= 3) return TEXT("Kämpfer");
		return TEXT("Neuling");
	}

	inline int32 MedalForClear(int32 ThreatTier)
	{
		return FMath::Clamp(1 + FMath::Clamp(ThreatTier, 0, MaxThreatTier), 1, 3);
	}

	inline const TCHAR* MedalName(int32 Medal)
	{
		switch (FMath::Clamp(Medal, 0, 3))
		{
		case 3: return TEXT("Gold");
		case 2: return TEXT("Silber");
		case 1: return TEXT("Bronze");
		default: return TEXT("keine");
		}
	}

	inline int32 TotalMedals(const TMap<FString, int32>& Medals)
	{
		int32 Total = 0;
		for (const TPair<FString, int32>& Entry : Medals)
		{
			Total += FMath::Clamp(Entry.Value, 0, 3);
		}
		return Total;
	}

	/** Higher threat tiers unlock with collected arena medals. */
	inline int32 UnlockedThreatTier(int32 MedalCount)
	{
		if (MedalCount >= 5) return 3;
		if (MedalCount >= 3) return 2;
		if (MedalCount >= 1) return 1;
		return 0;
	}

	inline int32 XpGainForRun(int32 Kills, bool bVictory, int32 ThreatTier)
	{
		const int32 VictoryBonus = bVictory ? 100 + 50 * FMath::Clamp(ThreatTier, 0, MaxThreatTier) : 0;
		return FMath::Max(0, Kills) + VictoryBonus;
	}

	inline FString FormatHeroMastery(const FString& HeroName, int32 Xp)
	{
		const int32 Level = MasteryLevelForXp(Xp);
		return FString::Printf(TEXT("%s · Meisterschaft %d (%s) · %d/%d XP"),
			HeroName.IsEmpty() ? TEXT("-") : *HeroName, Level, MasteryTitle(Level),
			MasteryXpIntoLevel(Xp), XpPerLevel);
	}

	inline FString FormatArenaMedal(const FString& ArenaName, int32 Medal)
	{
		return FString::Printf(TEXT("%s: %s"), ArenaName.IsEmpty() ? TEXT("-") : *ArenaName, MedalName(Medal));
	}
}
