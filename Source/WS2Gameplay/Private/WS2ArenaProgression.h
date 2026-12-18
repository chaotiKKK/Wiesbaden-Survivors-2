#pragma once

#include "CoreMinimal.h"
#include "WS2Data.h"

namespace WS2ArenaProgression
{
	inline int32 ProfileLevel(int32 BestWave)
	{
		return 1 + FMath::Max(0, BestWave) / 2;
	}

	inline int32 RequiredLevel(const WS2::FArenaDef& Arena)
	{
		return FMath::Max(1, Arena.UnlockLevel);
	}

	inline const WS2::FArenaDef* SelectArena(const WS2::FDatabase& Db, int32 BestWave)
	{
		const int32 Level = ProfileLevel(BestWave);
		const WS2::FArenaDef* Best = nullptr;
		int32 BestLevel = 0;
		for (const WS2::FArenaDef& Arena : Db.Arenas)
		{
			const int32 Required = RequiredLevel(Arena);
			if (Required <= Level && (!Best || Required >= BestLevel))
			{
				Best = &Arena;
				BestLevel = Required;
			}
		}
		return Best;
	}

	inline void CollectUnlockedArenas(const WS2::FDatabase& Db, int32 BestWave, TArray<const WS2::FArenaDef*>& Out)
	{
		Out.Reset();
		const int32 Level = ProfileLevel(BestWave);
		for (const WS2::FArenaDef& Arena : Db.Arenas)
		{
			if (RequiredLevel(Arena) <= Level)
			{
				Out.Add(&Arena);
			}
		}
		if (Out.Num() == 0)
		{
			if (const WS2::FArenaDef* Fallback = SelectArena(Db, BestWave))
			{
				Out.Add(Fallback);
			}
			else if (Db.Arenas.Num() > 0)
			{
				Out.Add(&Db.Arenas[0]);
			}
		}
	}

	inline int32 NextArenaIndex(int32 Current, int32 Count)
	{
		if (Count <= 1)
		{
			return FMath::Max(0, Current);
		}
		return (FMath::Max(0, Current) + 1) % Count;
	}

	inline const WS2::FArenaDef* NextArena(const WS2::FDatabase& Db, int32 BestWave)
	{
		const int32 Level = ProfileLevel(BestWave);
		const WS2::FArenaDef* Next = nullptr;
		int32 NextLevel = MAX_int32;
		for (const WS2::FArenaDef& Arena : Db.Arenas)
		{
			const int32 Required = RequiredLevel(Arena);
			if (Required > Level && Required < NextLevel)
			{
				Next = &Arena;
				NextLevel = Required;
			}
		}
		return Next;
	}

	inline FString ArenaSummary(const WS2::FDatabase& Db, int32 BestWave, const FString& ArenaId, const FString& ArenaName, bool bBrandmauer)
	{
		const int32 Level = ProfileLevel(BestWave);
		const int32 Required = bBrandmauer ? 1 : RequiredLevel(*SelectArena(Db, BestWave));
		if (bBrandmauer)
		{
			return FString::Printf(TEXT("Brandmauer-Arena · fest mit dem Einsatz verbunden"));
		}
		if (const WS2::FArenaDef* Next = NextArena(Db, BestWave))
		{
			return FString::Printf(TEXT("Profil-Level %d · Bestwelle %d · Nächste Arena: %s ab Level %d"),
				Level, BestWave, *Next->Name, WS2ArenaProgression::RequiredLevel(*Next));
		}
		return FString::Printf(TEXT("Profil-Level %d · Bestwelle %d · Alle Arenen freigeschaltet"), Level, BestWave);
	}
}
