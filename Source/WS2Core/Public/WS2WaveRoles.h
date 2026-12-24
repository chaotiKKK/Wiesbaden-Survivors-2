#pragma once

#include "CoreMinimal.h"
#include "WS2ArenaEvents.h"
#include "WS2Data.h"

/**
 * Tactical wave director on top of the existing class patterns and events.
 * From wave 4 every wave gets a fixed role (Schwarm, Kessel, Belagerung).
 * The role may trade enemy types inside the same authored pack size and the
 * same class pattern while keeping the total threat budget, entry count and
 * at least one group of every base type. Pure and deterministic so the wave
 * director, automation tests and the Python balance mirror share the rules.
 */
namespace WS2WaveRoles
{
	enum class ERole : uint8
	{
		Schwarm = 0,
		Kessel = 1,
		Belagerung = 2,
		None = 3
	};

	/** First wave with a tactical role; waves 1-3 keep the untouched opening roster. */
	inline constexpr int32 RoleFirstWave = 4;
	/** Spend may differ from the base plan budget by at most +-5 % (per mille). */
	inline constexpr int32 ThreatBudgetBandPermille = 50;
	/** Target share of the wave budget for the role's own enemies, per mille. */
	inline constexpr int32 SchwarmThreatSharePermille = 600;
	inline constexpr int32 KesselThreatSharePermille = 500;
	inline constexpr int32 BelagerungThreatSharePermille = 450;
	/** Caps for ranged role additions as a share of entries, per mille. */
	inline constexpr int32 SchwarmRangedCapPermille = 0;
	inline constexpr int32 KesselRangedCapPermille = 60;
	inline constexpr int32 BelagerungRangedCapPermille = 50;

	/** Authored pick group: one queue pick turned into Pack arrivals. */
	struct FGroup
	{
		int32 DefIndex = INDEX_NONE;
		int32 Pack = 1;
	};

	struct FBudgetResult
	{
		int32 Budget = 0;
		int32 Spent = 0;
		int32 Rest = 0;
		int32 RoleEntries = 0;
		int32 RoleThreat = 0;
		int32 RoleSharePermille = 0;
	};

	/** Fixed cycle from wave 4: Schwarm, Kessel, Belagerung. */
	WS2CORE_API ERole RoleForWave(int32 Wave);
	/** Lowercase trace key: schwarm, kessel, belagerung, none. */
	WS2CORE_API const TCHAR* RoleKey(ERole Role);
	/** Uppercase display name: SCHWARM, KESSEL, BELAGERUNG. */
	WS2CORE_API const TCHAR* RoleName(ERole Role);
	/** Short German HUD/trace summary for the role. */
	WS2CORE_API FString RoleSummary(ERole Role);

	WS2CORE_API bool IsSchwarmType(const FString& Id);
	WS2CORE_API bool IsHeavyType(const FString& Id);
	WS2CORE_API bool IsShooterType(const FString& Id);
	WS2CORE_API bool IsKesselType(const FString& Id);
	WS2CORE_API bool IsBelagerungType(const FString& Id);
	WS2CORE_API bool IsRoleType(ERole Role, const FString& Id);
	WS2CORE_API bool IsCoreHordeType(const FString& Id);
	/** Cheap ground swarm members that receive the simple boid steering. */
	WS2CORE_API bool IsSwarmAgentType(const FString& Id, bool bFly);

	WS2CORE_API int32 RoleThreatSharePermille(ERole Role);
	WS2CORE_API int32 RoleRangedCapPermille(ERole Role);
	/** max(1, floor(0.5*Hp + 2*Dmg + 3*Armor + 0.5)); the Python mirror uses the same floor. */
	WS2CORE_API int32 ThreatOf(const WS2::FEnemyDef& Def);

	/**
	 * Applies the role budget in place. When bPatternActive is true, both the
	 * original and the replacement type must have the same pattern-class
	 * membership, so the announced class share never changes.
	 */
	WS2CORE_API FBudgetResult ApplyRoleBudget(TArray<FGroup>& Groups, int32 Wave, const WS2::FDatabase& Db,
		WS2ArenaEvents::EWavePattern Pattern, bool bPatternActive);

	/** Neighbor snapshot for the cap-8 boid force. */
	struct FSwarmNeighbor
	{
		FVector2D Pos = FVector2D::ZeroVector;
		FVector2D Dir = FVector2D::ZeroVector;
		float Radius = 0.f;
	};

	/**
	 * Simple boid offset added to the chase direction:
	 * separation (weight 1.0), cohesion to group mean (0.15), alignment to mean
	 * neighbour direction (0.2). At most the first 8 neighbours are used.
	 * Returns a zero vector for fewer than two valid neighbours, so isolated
	 * agents keep their exact chase path.
	 */
	WS2CORE_API FVector2D ComputeSwarmOffset(const FVector2D& Pos, const TArray<FSwarmNeighbor>& Neighbors);
}
