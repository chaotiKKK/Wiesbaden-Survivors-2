#pragma once

#include "CoreMinimal.h"

/**
 * Player-selectable effect density. It only lowers visual work in the weapon
 * renderer; damage, hit checks, projectile logic and the two hose streams keep
 * their full behaviour.
 */
namespace WS2EffectDensity
{
	enum class ELevel : uint8
	{
		Full,
		Reduced,
		Minimal,
		Count
	};

	ELevel Current();
	const TCHAR* Label(ELevel Level);
	const TCHAR* Label();
	const TCHAR* ConfigValue(ELevel Level);

	/** Full -> Reduced -> Minimal -> Full, applied and saved. */
	void Cycle();

	/** Sets a level directly, applied and saved; ignored while a command line override is active. */
	void SetLevel(ELevel Level);

	/** Back to full; saved and ignored while a command line override is active. */
	void Reset();
	bool IsOverridden();

	/** Render helpers. Full returns the shipped values unchanged. */
	int32 AccentBudget(ELevel Level);
	int32 FanCount(int32 FullCount, ELevel Level);
	bool AllowsSecondaryEffects(ELevel Level);
	bool AllowsAccent(ELevel Level);

#if WITH_DEV_AUTOMATION_TESTS
	void ReloadForTest();
#endif
}
