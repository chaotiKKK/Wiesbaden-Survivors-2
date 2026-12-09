#include "WS2VideoOptions.h"

#include "WS2ImpactMotionSettings.h"
#include "WS2InterfaceStyle.h"
#include "WS2MusicSubsystem.h"
#include "WS2Settings.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"

namespace
{
	UGameUserSettings* Settings()
	{
		return GEngine ? GEngine->GetGameUserSettings() : nullptr;
	}
}

bool WS2VideoOptions::ToggleVSync()
{
	UGameUserSettings* User = Settings();
	if (!User)
	{
		return false;
	}
	User->SetVSyncEnabled(!User->IsVSyncEnabled());
	User->ApplySettings(false);
	User->SaveSettings();
	return User->IsVSyncEnabled();
}

float WS2VideoOptions::CycleFrameLimit()
{
	UGameUserSettings* User = Settings();
	if (!User)
	{
		return 0.f;
	}
	const float Current = User->GetFrameRateLimit();
	const float Next = Current <= 0.f ? 60.f : Current < 90.f ? 120.f : Current < 130.f ? 144.f : 0.f;
	User->SetFrameRateLimit(Next);
	User->ApplySettings(false);
	User->SaveSettings();
	return User->GetFrameRateLimit();
}

void WS2VideoOptions::ResetAll()
{
	WS2Settings::ResetAll();
	WS2InterfaceStyle::SetTextPercent(100);
	WS2ImpactMotion::Reset();
	UWS2MusicSubsystem::SetMusicEnabled(true);
	if (UGameUserSettings* User = Settings())
	{
		User->SetVSyncEnabled(true);
		User->SetFrameRateLimit(0.f);
		// The window mode is part of "alle Einstellungen"; without this a
		// windowed player would stay windowed after the reset.
		User->SetFullscreenMode(UGameUserSettings::GetDefaultWindowMode());
		User->ApplySettings(false);
		User->SaveSettings();
	}
}
