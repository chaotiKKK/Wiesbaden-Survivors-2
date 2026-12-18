#pragma once

#include "CoreMinimal.h"
#include "WS2RunState.h"

/**
 * Shared rules for the two extra run modes. The daily challenge derives its
 * seed from the UTC calendar date, so every player gets the same run on the
 * same day without a server. Endless uses a ceiling that still fits the HUD
 * and the replicated wave fields.
 */
namespace WS2RunModes
{
	inline constexpr int32 EndlessMaxWaves = 999;

	inline const TCHAR* DailyHeroId() { return TEXT("leonidas"); }
	inline const TCHAR* DailyArenaId() { return TEXT("kurpark"); }

	inline FString DailyDateKey(const FDateTime& UtcNow)
	{
		return UtcNow.ToFormattedString(TEXT("%Y-%m-%d"));
	}

	inline int32 DailySeedForDate(const FDateTime& UtcNow)
	{
		// FNV-1a over year/month/day, masked to a positive 31-bit seed.
		uint32 Hash = 2166136261u;
		const int32 Parts[] = { UtcNow.GetYear(), UtcNow.GetMonth(), UtcNow.GetDay() };
		for (const int32 Part : Parts)
		{
			Hash ^= static_cast<uint32>(Part & 0xffff);
			Hash *= 16777619u;
			Hash ^= Hash >> 15;
			Hash *= 2246822519u;
			Hash ^= Hash >> 13;
		}
		Hash &= 0x7fffffffu;
		return static_cast<int32>(Hash == 0 ? 1u : Hash);
	}

	inline int32 DailySeedForUtcNow()
	{
		return DailySeedForDate(FDateTime::UtcNow());
	}

	/** Endless gets a fresh seed unless a proof pins one with ws2runseed. */
	inline int32 FreshEndlessSeed()
	{
		const uint64 Cycles = FPlatformTime::Cycles64();
		uint32 Mixed = static_cast<uint32>(Cycles ^ (Cycles >> 32)) ^ static_cast<uint32>(FPlatformTime::Seconds() * 1000.0);
		Mixed ^= Mixed >> 16;
		Mixed *= 0x7feb352du;
		Mixed ^= Mixed >> 15;
		Mixed &= 0x7fffffffu;
		return static_cast<int32>(Mixed == 0 ? 1u : Mixed);
	}

	inline int32 SeedSalt(int32 Seed)
	{
		return Seed == 0 ? 0 : static_cast<int32>(static_cast<uint32>(Seed) & 0x7fffffffu);
	}

	/**
	 * Daily challenge score. Every wave is worth 1,000,000 points and each
	 * defeated enemy up to 99,999 adds 10 points, so a higher wave always wins
	 * and more kills break ties. It depends only on wave and kills, which keeps
	 * old daily best values migratable without missing data.
	 */
	inline int32 DailyScore(int32 Wave, int32 Kills)
	{
		const int32 SafeWave = FMath::Clamp(Wave, 0, 999);
		const int32 SafeKills = FMath::Clamp(Kills, 0, 99999);
		return SafeWave * 1000000 + SafeKills * 10;
	}

	/** Local best value for a run mode: a higher wave wins, then more kills. */
	struct FBestResultUpdate
	{
		bool bImproved = false;
		bool bNewDay = false;
	};

	inline FBestResultUpdate UpdateBestResult(int32 Wave, int32 Kills, int32& OutBestWave, int32& OutBestKills)
	{
		FBestResultUpdate Result;
		if (Wave > OutBestWave || (Wave == OutBestWave && Kills > OutBestKills))
		{
			OutBestWave = Wave;
			OutBestKills = Kills;
			Result.bImproved = true;
		}
		return Result;
	}

	/** The daily best only counts for its UTC date and resets on a new day. */
	inline FBestResultUpdate UpdateDailyBestResult(const FString& RunDateKey, int32 Wave, int32 Kills,
		FString& OutDailyDateKey, int32& OutBestWave, int32& OutBestKills)
	{
		FBestResultUpdate Result;
		if (OutDailyDateKey != RunDateKey)
		{
			OutDailyDateKey = RunDateKey;
			OutBestWave = 0;
			OutBestKills = 0;
			Result.bNewDay = true;
		}
		const FBestResultUpdate WaveResult = UpdateBestResult(Wave, Kills, OutBestWave, OutBestKills);
		Result.bImproved = WaveResult.bImproved;
		return Result;
	}

	/** Same daily best update as above, also keeping the stored point best in sync. */
	inline FBestResultUpdate UpdateDailyBestResult(const FString& RunDateKey, int32 Wave, int32 Kills,
		FString& OutDailyDateKey, int32& OutBestWave, int32& OutBestKills, int32& OutBestScore)
	{
		FBestResultUpdate Result;
		if (OutDailyDateKey != RunDateKey)
		{
			OutDailyDateKey = RunDateKey;
			OutBestWave = 0;
			OutBestKills = 0;
			OutBestScore = 0;
			Result.bNewDay = true;
		}
		else if (OutBestScore <= 0 && OutBestWave > 0)
		{
			// Profiles from before daily scores existed only stored wave and kills.
			OutBestScore = DailyScore(OutBestWave, OutBestKills);
		}
		const FBestResultUpdate WaveResult = UpdateBestResult(Wave, Kills, OutBestWave, OutBestKills);
		if (WaveResult.bImproved)
		{
			OutBestScore = DailyScore(OutBestWave, OutBestKills);
			Result.bImproved = true;
		}
		return Result;
	}

	inline const TCHAR* ModeOption(EWS2RunMode Mode)
	{
		switch (Mode)
		{
		case EWS2RunMode::Endless: return TEXT("endless");
		case EWS2RunMode::Daily: return TEXT("daily");
		default: return TEXT("standard");
		}
	}

	inline EWS2RunMode ParseModeOption(const FString& Value)
	{
		if (Value.Equals(TEXT("endless"), ESearchCase::IgnoreCase))
		{
			return EWS2RunMode::Endless;
		}
		if (Value.Equals(TEXT("daily"), ESearchCase::IgnoreCase))
		{
			return EWS2RunMode::Daily;
		}
		return EWS2RunMode::Standard;
	}

	inline FString ModeLabel(EWS2RunMode Mode)
	{
		switch (Mode)
		{
		case EWS2RunMode::Endless: return TEXT("ENDLOSMODUS");
		case EWS2RunMode::Daily: return TEXT("TÄGLICHE HERAUSFORDERUNG");
		default: return TEXT("STANDARD");
		}
	}

	inline FString BossWarningLabel(const FName& Pattern, EWS2BossWarningStyle Style)
	{
		const FString P = Pattern.ToString();
		if (P.Contains(TEXT("charge"))) return TEXT("VORSTOSS");
		if (P.Contains(TEXT("stoneRain"))) return TEXT("STEINREGEN");
		if (P.Contains(TEXT("geysers"))) return TEXT("GEYSIRE");
		if (P.Contains(TEXT("boilRain"))) return TEXT("SIEDEREIN");
		if (P.Contains(TEXT("bellwave"))) return TEXT("GLOCKENWELLE");
		if (P.Contains(TEXT("cablewhip"))) return TEXT("KABELPEITSCHE");
		if (P.Contains(TEXT("crossbeams"))) return TEXT("KREUZSTRAHLEN");
		if (P.Contains(TEXT("lasergrid"))) return TEXT("LASERRASTER");
		if (P.Contains(TEXT("orbitMines"))) return TEXT("ORBITMINEN");
		if (P.Contains(TEXT("radial"))) return TEXT("RING");
		if (P.Contains(TEXT("shockwave"))) return TEXT("SCHOCKWELLE");
		if (P.Contains(TEXT("shotgunBurst"))) return TEXT("SCHROTSALVE");
		if (P.Contains(TEXT("spiral"))) return TEXT("SPIRALE");
		if (P.Contains(TEXT("spireLasers"))) return TEXT("TURMLASER");
		if (P.Contains(TEXT("steamCone"))) return TEXT("DAMPFKEGEL");
		if (P.Contains(TEXT("wailRings"))) return TEXT("SCHALLRINGE");
		if (P.Contains(TEXT("fan"))) return TEXT("FÄCHER");
		if (P.Contains(TEXT("cross"))) return TEXT("KREUZ");
		if (P.Contains(TEXT("ring"))) return TEXT("RING");
		switch (Style)
		{
		case EWS2BossWarningStyle::Charge: return TEXT("VORSTOSS");
		case EWS2BossWarningStyle::Fan: return TEXT("FÄCHER");
		case EWS2BossWarningStyle::Cross: return TEXT("KREUZ");
		case EWS2BossWarningStyle::Scatter: return TEXT("STEINREGEN");
		default: return TEXT("ANGRIFF");
		}
	}
}
