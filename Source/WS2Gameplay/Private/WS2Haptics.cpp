#include "WS2Haptics.h"

#include "HAL/PlatformTime.h"
#include "Misc/ConfigCacheIni.h"
#include "WS2PackageTrace.h"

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

	void StoreEnabled(bool bEnabled)
	{
		if (GConfig)
		{
			GConfig->SetBool(SettingsSection, SettingsKey, bEnabled, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}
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
	// share one gap so a burst cannot turn into a steady buzz. The two rare
	// flow milestones stay audible even when a Bresche pulse just fired.
	const bool bPriority = Event == EEvent::FlowReady || Event == EEvent::ZugabeSpent || Event == EEvent::Fusion;
	if (!bPriority && LastFireAt >= 0.0 && NowSeconds - LastFireAt + 1e-6 < MinIntervalSeconds)
	{
		return false;
	}
	return true;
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
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		const jmethodID Vibrate = FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID,
			"AndroidThunkJava_WS2Vibrate", "(I)V", false);
		if (Vibrate)
		{
			FJavaWrapper::CallVoidMethod(Env, FJavaWrapper::GameActivityThis, Vibrate,
				static_cast<jint>(DurationMs(Event)));
			WS2PackageTrace::Write(FString::Printf(TEXT("HAPTIC event=%s duration=%d usage=game"),
				EventName(Event), DurationMs(Event)));
		}
	}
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
}
#endif
