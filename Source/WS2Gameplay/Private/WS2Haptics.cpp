#include "WS2Haptics.h"

#include "HAL/PlatformTime.h"
#include "Misc/ConfigCacheIni.h"
#include "WS2PackageTrace.h"
#include "WS2PerfRecorder.h"

#if PLATFORM_ANDROID
#include "Android/AndroidApplication.h"
#include "Android/AndroidJNI.h"
#endif

namespace
{
	constexpr TCHAR SettingsSection[] = TEXT("WS2.Presentation");
	constexpr TCHAR SettingsKey[] = TEXT("Haptics");

	bool LoadEnabled()
	{
		bool bStored = false;
		if (GConfig && GConfig->GetBool(SettingsSection, SettingsKey, bStored, GGameUserSettingsIni))
		{
			return bStored;
		}
		return true;
	}

	bool& EnabledStorage()
	{
		static bool bEnabled = LoadEnabled();
		return bEnabled;
	}

	bool& PausedStorage()
	{
		static bool bPaused = false;
		return bPaused;
	}

	double& LastFireStorage()
	{
		static double LastFireAt = -1000.0;
		return LastFireAt;
	}

	double& LastTouchFireStorage()
	{
		static double LastTouchFireAt = -1000.0;
		return LastTouchFireAt;
	}

	void StoreEnabled(bool bEnabled)
	{
		if (GConfig)
		{
			GConfig->SetBool(SettingsSection, SettingsKey, bEnabled, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}

#if PLATFORM_ANDROID
	void SendToAndroidWorker(int32 DurationMs, const TCHAR* Name, const TCHAR* Usage, double TriggerSeconds)
	{
		JNIEnv* Env = FAndroidApplication::GetJavaEnv();
		if (!Env)
		{
			return;
		}
		// GameActivity keeps its class for the process lifetime, so the method
		// lookup only has to succeed once. The Java side only queues the pulse
		// on its own worker thread; this call must stay a cheap hand-off.
		static jmethodID Vibrate = FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID,
			"AndroidThunkJava_WS2Vibrate", "(I)V", false);
		if (!Vibrate)
		{
			return;
		}
		// Formatting a trace line and taking extra clock samples only while a
		// trace or the acceptance recorder is active keeps the normal pulse path
		// free of string work.
		const bool bTrace = WS2PackageTrace::IsEnabled();
		const bool bRecord = WS2PerfRecorder::IsEnabled();
		double Start = 0.0;
		if (bTrace || bRecord)
		{
			Start = FPlatformTime::Seconds();
		}
		FJavaWrapper::CallVoidMethod(Env, FJavaWrapper::GameActivityThis, Vibrate,
			static_cast<jint>(DurationMs));
		if (bTrace || bRecord)
		{
			const double CallUs = (FPlatformTime::Seconds() - Start) * 1e6;
			if (bTrace)
			{
				WS2PackageTrace::Write(FString::Printf(TEXT("HAPTIC event=%s duration=%d usage=%s callUs=%.0f"),
					Name, DurationMs, Usage, CallUs));
			}
			if (bRecord)
			{
				WS2PerfRecorder::RecordHaptic(TriggerSeconds, Name, DurationMs, Usage, CallUs);
			}
		}
	}
#endif
}

bool WS2Haptics::IsAvailable()
{
#if PLATFORM_ANDROID
	return true;
#else
	return false;
#endif
}

bool WS2Haptics::IsEnabled()
{
	return EnabledStorage();
}

void WS2Haptics::SetEnabled(bool bEnabled)
{
	EnabledStorage() = bEnabled;
	StoreEnabled(bEnabled);
}

bool WS2Haptics::Toggle()
{
	const bool bNext = !EnabledStorage();
	SetEnabled(bNext);
	return bNext;
}

void WS2Haptics::Reset()
{
	SetEnabled(true);
}

void WS2Haptics::SetPaused(bool bPaused)
{
	PausedStorage() = bPaused;
}

bool WS2Haptics::IsPaused()
{
	return PausedStorage();
}

bool WS2Haptics::ShouldFire(EEvent Event, bool bEnabled, bool bPaused, double NowSeconds, double LastFireAt)
{
	if (static_cast<uint8>(Event) >= static_cast<uint8>(EEvent::Count) || !bEnabled || bPaused)
	{
		return false;
	}
	if (!FMath::IsFinite(NowSeconds) || !FMath::IsFinite(LastFireAt))
	{
		return false;
	}
	// A fresh process (or a test reset) starts far in the past. Regular events
	// share one gap so a burst cannot turn into a steady buzz. Bresche breaks
	// are the most frequent pulse and wait a little longer. The two rare flow
	// milestones stay audible even when a Bresche pulse just fired.
	const bool bPriority = Event == EEvent::FlowReady || Event == EEvent::ZugabeSpent || Event == EEvent::Fusion;
	const double Gap = Event == EEvent::BrescheBreak ? BrescheMinIntervalSeconds : MinIntervalSeconds;
	if (!bPriority && LastFireAt >= 0.0 && NowSeconds - LastFireAt + 1e-6 < Gap)
	{
		return false;
	}
	return true;
}

bool WS2Haptics::ShouldFireTouch(bool bEnabled, bool bPaused, double NowSeconds, double LastFireAt)
{
	if (!bEnabled || bPaused)
	{
		return false;
	}
	if (!FMath::IsFinite(NowSeconds) || !FMath::IsFinite(LastFireAt))
	{
		return false;
	}
	return LastFireAt < 0.0 || NowSeconds - LastFireAt + 1e-6 >= TouchMinIntervalSeconds;
}

int32 WS2Haptics::DurationMs(EEvent Event)
{
	switch (Event)
	{
	case EEvent::Damage: return 35;
	case EEvent::PerfectEvade: return 55;
	case EEvent::Ability: return 45;
	case EEvent::LevelUp: return 65;
	case EEvent::FlowReady: return 60;
	case EEvent::ZugabeSpent: return 50;
	case EEvent::BrescheBreak: return 45;
	case EEvent::WeaponUpgrade: return 45;
	case EEvent::Fusion: return 70;
	case EEvent::Touch: return 12;
	default: return 35;
	}
}

const TCHAR* WS2Haptics::EventName(EEvent Event)
{
	switch (Event)
	{
	case EEvent::Damage: return TEXT("damage");
	case EEvent::PerfectEvade: return TEXT("perfect_evade");
	case EEvent::Ability: return TEXT("ability");
	case EEvent::LevelUp: return TEXT("level_up");
	case EEvent::FlowReady: return TEXT("flow_ready");
	case EEvent::ZugabeSpent: return TEXT("zugabe_spent");
	case EEvent::BrescheBreak: return TEXT("bresche_break");
	case EEvent::WeaponUpgrade: return TEXT("weapon_upgrade");
	case EEvent::Fusion: return TEXT("fusion");
	case EEvent::Touch: return TEXT("touch");
	default: return TEXT("unknown");
	}
}

void WS2Haptics::Trigger(EEvent Event)
{
	if (!IsAvailable())
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	if (!ShouldFire(Event, IsEnabled(), IsPaused(), Now, LastFireStorage()))
	{
		return;
	}
	LastFireStorage() = Now;
#if PLATFORM_ANDROID
	SendToAndroidWorker(DurationMs(Event), EventName(Event), TEXT("game"), Now);
#endif
}

void WS2Haptics::TriggerTouch(bool bEnabledByLayout)
{
	if (!IsAvailable())
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	if (!ShouldFireTouch(bEnabledByLayout, IsPaused(), Now, LastTouchFireStorage()))
	{
		return;
	}
	LastTouchFireStorage() = Now;
#if PLATFORM_ANDROID
	SendToAndroidWorker(DurationMs(EEvent::Touch), EventName(EEvent::Touch), TEXT("touch"), Now);
#endif
}

#if WITH_DEV_AUTOMATION_TESTS
void WS2Haptics::ReloadForTest()
{
	EnabledStorage() = LoadEnabled();
}

void WS2Haptics::ResetRuntimeForTest()
{
	PausedStorage() = false;
	LastFireStorage() = -1000.0;
	LastTouchFireStorage() = -1000.0;
}
#endif
