#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "WS2WeaponFusionTypes.h"
#include "WS2SaveGame.generated.h"

/** Persistent local profile: records survive restarts and are shown in the HUD/lobby. */
UCLASS()
class WS2GAMEPLAY_API UWS2SaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 BestWave = 0;

	UPROPERTY()
	int32 BestKills = 0;

	UPROPERTY()
	int32 Runs = 0;

	UPROPERTY()
	int32 TotalKills = 0;

	UPROPERTY()
	FString BestArena;

	UPROPERTY()
	bool bArenaCleared = false;

	/** Best wave in Endless mode; does not advance the story campaign. */
	UPROPERTY()
	int32 BestEndlessWave = 0;

	UPROPERTY()
	int32 BestEndlessKills = 0;

	/** UTC date key (YYYY-MM-DD) and best wave for the daily challenge. */
	UPROPERTY()
	FString DailyDateKey;

	UPROPERTY()
	int32 DailyBestWave = 0;

	UPROPERTY()
	int32 DailyBestKills = 0;

	/** Point best of the daily challenge; older saves start at 0 and are derived from wave/kills. */
	UPROPERTY()
	int32 DailyBestScore = 0;

	/** Hero mastery XP by hero name; levels and titles are derived. */
	UPROPERTY()
	TMap<FString, int32> HeroMasteryXp;

	/** Best medal (1 bronze, 2 silver, 3 gold) per cleared arena. */
	UPROPERTY()
	TMap<FString, int32> ArenaMedals;

	/** Last threat tier picked in the options; unlocks come from arena medals. */
	UPROPERTY()
	int32 SelectedThreatTier = 0;

	/** Guided first minutes: completed step mask, finished/skipped flag and data version. */
	UPROPERTY()
	int32 FirstStepsMask = 0;

	UPROPERTY()
	bool bFirstStepsDone = false;

	UPROPERTY()
	int32 FirstStepsVersion = 0;

	/** Recipe ids of fusions this profile has built; older saves start empty. */
	UPROPERTY()
	TArray<FString> DiscoveredFusions;
};

USTRUCT()
struct FWS2SoloWeaponCheckpoint
{
	GENERATED_BODY()

	UPROPERTY()
	FString Id;
	UPROPERTY()
	int32 Tier = 0;
	UPROPERTY()
	float Cooldown = 0.f;
	UPROPERTY()
	uint64 Rng = 0;
	UPROPERTY()
	int32 DartRoundsRemaining = INDEX_NONE;
	/** Empty for pre-mutator checkpoints. */
	UPROPERTY()
	TArray<FWS2FusionIngredient> FusionDonors;
};

USTRUCT()
struct FWS2SoloPawnCheckpoint
{
	GENERATED_BODY()

	UPROPERTY()
	float Hp = 0.f;
	UPROPERTY()
	FVector2D ArenaPosition = FVector2D::ZeroVector;
	UPROPERTY()
	FVector2D AimDirection = FVector2D(1.0, 0.0);
	UPROPERTY()
	TMap<FString, float> Stats;
	/** Level-up cards already taken per stat; legacy checkpoints leave this empty. */
	UPROPERTY()
	TMap<FString, int32> StatPickCounts;
	UPROPERTY()
	TArray<FWS2SoloWeaponCheckpoint> Weapons;
	UPROPERTY()
	float AbilityCooldownLeft = 0.f;
	UPROPERTY()
	float AbilityCooldownLength = 0.f;
	UPROPERTY()
	int32 AbilityLastEmergencyWave = INDEX_NONE;
	UPROPERTY()
	float EvadeCooldownLeft = 0.f;
	// Legacy checkpoints predate Sylvia's Dart starter and keep the default false.
	UPROPERTY()
	bool bHasDartStarterRules = false;
};

/** Local Solo state after a completed wave and its shop decision. */
UCLASS()
class WS2GAMEPLAY_API UWS2SoloCheckpoint : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 2;
	/** Hard cap for the reliable LAN continuation snapshot; raise only with the worst-case test.
	 *  With all 24 stats, 6 fused weapons (24 ingredients) and ShopPicks at
	 *  MaxShopPicksChars, the tagged snapshot stays below this cap. */
	static constexpr int32 MaxLanContinuationBytes = 16384;
	/** Validation cap for the ShopPicks progress log. */
	static constexpr int32 MaxShopPicksChars = 8192;
	bool IsValidForCurrentData() const;
	TArray<uint8> SerializeLanContinuation() const;
	static UWS2SoloCheckpoint* ReadLanContinuation(const TArray<uint8>& Bytes);

	UPROPERTY()
	int32 Version = 0;
	UPROPERTY()
	int64 Generation = 0;

	UPROPERTY()
	bool bLanContinuation = false;
	UPROPERTY()
	bool bBrandmauer = false;
	UPROPERTY()
	bool bWeaponFusionEnabled = false;
	UPROPERTY()
	FGuid RunId;
	UPROPERTY()
	FString ArenaId;
	UPROPERTY()
	FString HeroId;
	UPROPERTY()
	int32 NextWave = 0;
	UPROPERTY()
	int32 Materials = 0;
	UPROPERTY()
	int32 Kills = 0;
	UPROPERTY()
	int32 Level = 0;
	UPROPERTY()
	int32 Xp = 0;
	UPROPERTY()
	int32 XpNext = 0;
	UPROPERTY()
	int32 Rerolls = 0;
	/** Team-wide free shop rerolls earned by bounties and contracts. */
	UPROPERTY()
	int32 FreeRerolls = 0;
	UPROPERTY()
	int32 ShopRevision = 0;
	UPROPERTY()
	int32 ItemsApplied = 0;
	UPROPERTY()
	int32 LevelUpShops = 0;
	UPROPERTY()
	int32 PeakEnemies = 0;
	UPROPERTY()
	FString ShopPicks;
	UPROPERTY()
	uint64 RosterRng = 0;
	UPROPERTY()
	uint64 PlacementRng = 0;
	UPROPERTY()
	FWS2SoloPawnCheckpoint Pawn;
};
