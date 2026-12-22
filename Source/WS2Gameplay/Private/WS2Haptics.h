#pragma once

#include "CoreMinimal.h"

/**
 * Short Android feedback pulses for gameplay events. The switch lives in
 * GameUserSettings.ini; on Windows and other desktops every call is a no-op.
 */
namespace WS2Haptics
{
	enum class EEvent : uint8
	{
		Damage,
		PerfectEvade,
		Ability,
		LevelUp,
		FlowReady,
		ZugabeSpent,
		BrescheBreak,
		WeaponUpgrade,
		Fusion,
		Count
	};

	constexpr double MinIntervalSeconds = 0.12;

	/** True only in an Android build. */
	bool IsAvailable();

	/** Default on; persisted in [WS2.Presentation] Haptics. */
	bool IsEnabled();
	void SetEnabled(bool bEnabled);
	bool Toggle();
	/** Back to on; persisted. */
	void Reset();

	/** Suppresses pulses while a pause or menu is open. */
	void SetPaused(bool bPaused);
	bool IsPaused();

	/** Shared event gate for the platform backend and the tests. */
	bool ShouldFire(EEvent Event, bool bEnabled, bool bPaused, double NowSeconds, double LastFireAt);
	int32 DurationMs(EEvent Event);
	const TCHAR* EventName(EEvent Event);

	/** Fires one short pulse when enabled, not paused and at least 120 ms apart. */
	void Trigger(EEvent Event);

#if WITH_DEV_AUTOMATION_TESTS
	void ReloadForTest();
	void ResetRuntimeForTest();
#endif
}
