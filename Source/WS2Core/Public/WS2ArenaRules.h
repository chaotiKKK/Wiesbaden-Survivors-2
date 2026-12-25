#pragma once

#include "CoreMinimal.h"

struct FWS2RunState;

/**
 * One small special rule per arena. The table is keyed by the arena ids in
 * arenas.json; WS2.Arena.Rules.Catalog asserts that every arena has exactly
 * one rule and that all numbers stay inside the small-rule band.
 */
namespace WS2ArenaRules
{
	struct FRule
	{
		const TCHAR* ArenaId = TEXT("");
		const TCHAR* Name = TEXT("");
		const TCHAR* Desc = TEXT("");
		int32 StartMaterials = 0;
		int32 FreeRerolls = 0;
		float EnemyHpMul = 1.f;
		float EnemySpeedMul = 1.f;
	};

	inline constexpr int32 RuleCount = 8;

	WS2CORE_API bool Validate(FString* OutError = nullptr);
	WS2CORE_API const FRule* Find(const FString& ArenaId);
	WS2CORE_API const FRule& FindOrNone(const FString& ArenaId);
	WS2CORE_API FString BuildRuleLine(const FRule& Rule);
	WS2CORE_API FString BuildRuleLine(const FString& ArenaId);
	/** Two-line card text for the HUD: rule header on line 1, effect on line 2. */
	WS2CORE_API FString BuildRuleCardText(const FString& RuleLine);
	WS2CORE_API FString BuildLobbyRuleLine(const TArray<FString>& ArenaIds, int32 ArenaIndex);
	/** Starting material balance for one arena: base balance plus the rule bonus. */
	WS2CORE_API int32 StartMaterialsFor(const FString& ArenaId, int32 BaseMaterials);
	/**
	 * The single place that applies an arena rule to a run state. Writes the
	 * rule line and, when requested, the start materials and free rerolls.
	 * StartRun, SpawnWorld and RestartFinishedRun all use this helper.
	 */
	WS2CORE_API const FRule& ApplyToRunState(FWS2RunState& State, const FString& ArenaId, int32 BaseMaterials,
		bool bSetMaterials, bool bSetFreeRerolls);
}
