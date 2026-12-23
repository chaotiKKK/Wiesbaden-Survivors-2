#include "WS2VideoOptions.h"

#include "WS2AutoQuality.h"
#include "WS2EffectDensitySettings.h"
#include "WS2Haptics.h"
#include "WS2ImpactMotionSettings.h"
#include "WS2InterfaceStyle.h"
#include "WS2MusicSubsystem.h"
#include "WS2Settings.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
	UGameUserSettings* Settings()
	{
		return GEngine ? GEngine->GetGameUserSettings() : nullptr;
	}

	const TCHAR* GraphicsSection = TEXT("WS2.Graphics");
	const TCHAR* PixelFilterKey = TEXT("PixelFilter");

	// Off restores the project defaults: r.Upscale.Quality 3 and TAA (2)
	// (FXAA (1) on Android, where TAA costs too much fill rate).
	constexpr int32 DefaultUpscaleQuality = 3;
#if PLATFORM_ANDROID
	constexpr int32 DefaultAntiAliasing = 1;
#else
	constexpr int32 DefaultAntiAliasing = 2;
#endif

	const int32 ResolutionSteps[] = { 100, 85, 70, 55 };

	void SetCVar(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			// Player-selectable overrides must outrank the project/device defaults,
			// while still allowing an explicit developer console override.
			Variable->Set(Value, ECVF_SetByGameOverride);
		}
	}

	void ApplyPixelFilterCVars(bool bEnabled)
	{
		// A point-sampled upscale at a reduced render scale gives the crisp
		// pixel look; the shader cost stays the same or drops.
		SetCVar(TEXT("r.Upscale.Quality"), bEnabled ? 0 : DefaultUpscaleQuality);
		SetCVar(TEXT("r.AntiAliasingMethod"), bEnabled ? 0 : DefaultAntiAliasing);
	}
}

int32 WS2VideoOptions::ResolutionScalePercent()
{
	UGameUserSettings* User = Settings();
	if (!User)
	{
		return 100;
	}
	float Normalized = 0.f;
	float Value = 0.f;
	float MinValue = 0.f;
	float MaxValue = 0.f;
	User->GetResolutionScaleInformationEx(Normalized, Value, MinValue, MaxValue);
	// UE 5.9 stores ResolutionQuality 0 on a fresh profile. That means the
	// project default (r.ScreenPercentage.Default, 100 % here), not 0 %.
	return Value > 0.f ? FMath::RoundToInt(Value) : 100;
}

const TCHAR* WS2VideoOptions::QualityLabel(int32 Level)
{
	static const TCHAR* Labels[] = { TEXT("NIEDRIG"), TEXT("MITTEL"), TEXT("HOCH"), TEXT("EPISCH") };
	if (Level < 0)
	{
		return TEXT("INDIVIDUELL");
	}
	return Labels[FMath::Clamp(Level, 0, 3)];
}

int32 WS2VideoOptions::QualityLevel(const UGameUserSettings* User)
{
	if (!User)
	{
		return -1;
	}
	// UE's overall preset also compares ResolutionQuality; the game exposes
	// that independently, so compare every other scalability group instead.
	const int32 Levels[] = {
		User->GetViewDistanceQuality(), User->GetAntiAliasingQuality(),
		User->GetShadowQuality(), User->GetGlobalIlluminationQuality(),
		User->GetReflectionQuality(), User->GetPostProcessingQuality(),
		User->GetTextureQuality(), User->GetVisualEffectQuality(),
		User->GetFoliageQuality(), User->GetShadingQuality(), User->GetLandscapeQuality()
	};
	for (int32 Level : Levels)
	{
		if (Level != Levels[0])
		{
			return -1;
		}
	}
	return Levels[0];
}

int32 WS2VideoOptions::QualityLevel()
{
	const UGameUserSettings* User = Settings();
	return User ? QualityLevel(User) : 2;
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

int32 WS2VideoOptions::CycleQuality()
{
	UGameUserSettings* User = Settings();
	if (!User)
	{
		return 0;
	}
	const int32 Current = QualityLevel(User);
	const int32 Next = Current < 0 ? 0 : (Current + 1) % 4;
	const float Resolution = User->GetResolutionScaleNormalized();
	User->SetOverallScalabilityLevel(Next);
	User->SetResolutionScaleNormalized(Resolution);
	User->ApplySettings(false);
	User->SaveSettings();
	return Next;
}

int32 WS2VideoOptions::AutoQualityResolutionPercent(int32 Tier)
{
	static const int32 Steps[] = { 55, 70, 85, 100 };
	return Steps[FMath::Clamp(Tier, WS2AutoQuality::MinTier, WS2AutoQuality::MaxTier)];
}

void WS2VideoOptions::ApplyAutoQualityResolution(int32 Tier)
{
#if PLATFORM_ANDROID
	// Auto quality lowers the 3D render scale on phones (1440p panels stay at
	// 100 % otherwise). The saved user scale is the ceiling, so a player who
	// chose 70 % manually never gets raised to 85 %.
	const int32 UserPercent = FMath::Clamp(ResolutionScalePercent(), 1, 100);
	const int32 Percent = FMath::Min(UserPercent, AutoQualityResolutionPercent(Tier));
	SetCVar(TEXT("r.ScreenPercentage"), Percent);
#else
	(void)Tier;
#endif
}

void WS2VideoOptions::RestoreUserResolutionScale()
{
#if PLATFORM_ANDROID
	SetCVar(TEXT("r.ScreenPercentage"), FMath::Clamp(ResolutionScalePercent(), 1, 100));
#endif
}

void WS2VideoOptions::ApplyAutoQualityTier(int32 Tier)
{
	const int32 Clamped = FMath::Clamp(Tier, WS2AutoQuality::MinTier, WS2AutoQuality::MaxTier);
	const WS2EffectDensity::ELevel Density = Clamped <= 0 ? WS2EffectDensity::ELevel::Minimal
		: Clamped == 1 ? WS2EffectDensity::ELevel::Reduced : WS2EffectDensity::ELevel::Full;
	WS2EffectDensity::SetLevel(Density);
	if (UGameUserSettings* User = Settings())
	{
		const float Resolution = User->GetResolutionScaleNormalized();
		User->SetOverallScalabilityLevel(WS2AutoQuality::QualityLevelForTier(Clamped));
		User->SetResolutionScaleNormalized(Resolution);
		User->ApplySettings(false);
		User->SaveSettings();
	}
	ApplyAutoQualityResolution(Clamped);
}

int32 WS2VideoOptions::CycleResolutionScale()
{
	UGameUserSettings* User = Settings();
	if (!User)
	{
		return 100;
	}
	const int32 Current = ResolutionScalePercent();
	const int32 StepCount = static_cast<int32>(UE_ARRAY_COUNT(ResolutionSteps));
	int32 Index = 0;
	int32 BestDistance = MAX_int32;
	for (int32 Step = 0; Step < StepCount; ++Step)
	{
		const int32 Distance = FMath::Abs(ResolutionSteps[Step] - Current);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Index = Step;
		}
	}
	const int32 Next = ResolutionSteps[(Index + 1) % StepCount];
	User->SetResolutionScaleNormalized(Next / 100.f);
	User->ApplySettings(false);
	User->SaveSettings();
	return Next;
}

bool WS2VideoOptions::IsPixelFilterEnabled()
{
	bool bEnabled = false;
	return GConfig ? GConfig->GetBool(GraphicsSection, PixelFilterKey, bEnabled, GGameUserSettingsIni) && bEnabled : false;
}

bool WS2VideoOptions::TogglePixelFilter()
{
	const bool bEnabled = !IsPixelFilterEnabled();
	if (GConfig)
	{
		GConfig->SetBool(GraphicsSection, PixelFilterKey, bEnabled, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	ApplyPixelFilterCVars(bEnabled);
	return bEnabled;
}

void WS2VideoOptions::ApplySavedPixelFilter()
{
	ApplyPixelFilterCVars(IsPixelFilterEnabled());
}

void WS2VideoOptions::ResetAll()
{
	WS2Settings::ResetAll();
	WS2InterfaceStyle::ResetPreferences();
	WS2ImpactMotion::Reset();
	WS2AutoQuality::Reset();
	WS2EffectDensity::Reset();
	WS2Haptics::Reset();
	UWS2MusicSubsystem::SetMusicEnabled(true);
	if (GConfig)
	{
		GConfig->SetBool(GraphicsSection, PixelFilterKey, false, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	ApplyPixelFilterCVars(false);
	if (UGameUserSettings* User = Settings())
	{
		User->SetVSyncEnabled(true);
		User->SetFrameRateLimit(0.f);
		User->SetOverallScalabilityLevel(2);
		// Overall scalability also changes resolution quality. Apply the user's
		// explicit 100% reset afterwards, or High leaves it at the preset value.
		User->SetResolutionScaleNormalized(1.f);
		RestoreUserResolutionScale();
		// The window mode is part of "alle Einstellungen"; without this a
		// windowed player would stay windowed after the reset.
		User->SetFullscreenMode(UGameUserSettings::GetDefaultWindowMode());
		User->ApplySettings(false);
		User->SaveSettings();
	}
}
