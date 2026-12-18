#include "WS2FocusPause.h"
#include "Misc/App.h"
#if PLATFORM_ANDROID && USE_ANDROID_EVENTS
#include "Android/AndroidEventManager.h"
#endif

namespace
{
	int32 GForegroundOverrideForProof = -1;
}

void WS2FocusPause::SetForegroundOverrideForProof(int32 Value)
{
	GForegroundOverrideForProof = FMath::Clamp(Value, -1, 1);
}

bool WS2FocusPause::IsApplicationForeground()
{
	if (GForegroundOverrideForProof >= 0)
	{
		return GForegroundOverrideForProof == 1;
	}
#if PLATFORM_ANDROID && USE_ANDROID_EVENTS
	// FApp::HasFocus() stays true on Android and FPlatformApplicationMisc::
	// IsThisApplicationForeground() is not implemented (fatal error). The app
	// event manager tracks window focus and whether the app was suspended.
	FAppEventManager* Events = FAppEventManager::GetInstance();
	const bool bInFocus = Events && Events->IsGameInFocus();
	const bool bRunning = !Events || !Events->IsGamePaused();
	return IsForeground(true, bInFocus, bRunning);
#else
	return IsForeground(FApp::HasFocus(), true, true);
#endif
}
