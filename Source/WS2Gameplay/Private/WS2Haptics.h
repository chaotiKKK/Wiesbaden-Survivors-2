#pragma once

#include "CoreMinimal.h"

/**
 * Short Android feedback pulses for gameplay events. The switch lives in
 * GameUserSettings.ini; on Windows and other desktops every call is a no-op.
 * Every pulse is queued to a Java worker thread so the vibrator IPC never
 * blocks the game or render thread.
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
		Touch,
		Count
	};

	constexpr double MinIntervalSeconds = 0.12;
	/** Bresche breaks arrive in bursts; keep their pulse cadence calm. */
	constexpr double BrescheMinIntervalSeconds = 0.30;
	/** Touch overlay taps have their own switch and a shorter gap. */
	constexpr double TouchMinIntervalSeconds = 0.08;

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
	/** Gate for the touch overlay pulse, driven by the layout's Vibration switch. */
	bool ShouldFireTouch(bool bEnabled, bool bPaused, double NowSeconds, double LastFireAt);
	int32 DurationMs(EEvent Event);
	const TCHAR* EventName(EEvent Event);

	/** Fires one short pulse when enabled, not paused and outside its event gap. */
	void Trigger(EEvent Event);

	/** Fires one short tap pulse for the touch overlay through the same worker. */
	void TriggerTouch(bool bEnabledByLayout);

#if WITH_DEV_AUTOMATION_TESTS
	void ReloadForTest();
	void ResetRuntimeForTest();
#endif
}
