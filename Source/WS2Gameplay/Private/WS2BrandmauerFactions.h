#pragma once

#include "CoreMinimal.h"

/**
 * Party assignment for the optional Brandmauer mode.
 *
 * The data lives in Content/Data/brandmauer_factions.json. Only the two hero
 * factions and the four enemy factions are read; every enemy id maps to exactly
 * one faction. The fallback table below is identical to the shipped file and is
 * used only when the file is missing (for example an uncooked automation run).
 */
namespace WS2BrandmauerFactions
{
	struct FDef
	{
		FString Id;
		FString Name;
		FString Role;   // "hero" or "enemy"
		FString Color;  // readable UI value
		FString Tint;   // brighter value for the arena body colour
		FString Plate;  // plate behind the field logo, chosen per mark for contrast
		FString Logo;   // texture name below /Game/Art/Brandmauer/Logos/T_<Logo>
		TArray<FString> Enemies;
	};

	/** Six entries, fixed order: afd, cdu, spd, gruene, linke, bsw. */
	const TArray<FDef>& All();

	const FDef* Find(const FString& Id);
	const FDef* ForEnemy(const FString& EnemyId);
	const FDef* ForHero(const FString& HeroId);

	/** Linear colour parsed like AWS2Crowd's CrowdHex (sRGB bytes / 255). */
	FLinearColor ColorOf(const FString& Id, const FLinearColor& Fallback);
	/** Brighter party colour used for the enemy body material. */
	FLinearColor EnemyTint(const FString& EnemyId);

	/**
	 * Colour of the plate under the field logo. Dark marks (CDU, SPD) need a
	 * light plate, the white BSW mark needs a dark one, so the value is stored
	 * per party instead of being derived from the tint.
	 */
	FLinearColor PlateOf(const FString& Id);

	/** Four enemy factions in wave order: spd, gruene, linke, bsw. */
	const TArray<FString>& EnemyFactionIds();
	/** Deterministic wave-to-faction mapping; wave <= 0 returns the first entry. */
	const TCHAR* DominantFactionForWave(int32 Wave);

	/** True when every enemy faction has a logo and every enemy id is covered once. */
	bool Validate(TArray<FString>& OutErrors);
}
