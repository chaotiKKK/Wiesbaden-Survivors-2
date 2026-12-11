#include "Misc/AutomationTest.h"

#include "WS2ImpactMotionSettings.h"
#include "WS2InterfaceStyle.h"
#include "WS2MusicSubsystem.h"
#include "WS2Settings.h"
#include "WS2VideoOptions.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UGameUserSettings* UserSettings()
	{
		return GEngine ? GEngine->GetGameUserSettings() : nullptr;
	}

	/** Read the saved values the way a fresh start does, without touching the live one. */
	UGameUserSettings* ReloadFromDisk()
	{
		GConfig->Flush(false, GGameUserSettingsIni);
		UGameUserSettings* Fresh = NewObject<UGameUserSettings>(GetTransientPackage());
		Fresh->LoadSettings(false);
		return Fresh;
	}

	int32 Rounded(float Value)
	{
		return FMath::RoundToInt(Value);
	}

	// Restore both the value and the priority: using SetByConsole for cleanup
	// alone would prevent later user settings and scalability changes from working.
	struct FCVarSnapshot
	{
		const TCHAR* Name = nullptr;
		int32 Value = 0;
		uint32 SetBy = 0;
		bool bFound = false;

		void Capture(const TCHAR* InName)
		{
			Name = InName;
			if (const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
			{
				Value = Variable->GetInt();
				SetBy = static_cast<uint32>(Variable->GetFlags()) & static_cast<uint32>(ECVF_SetByMask);
				bFound = true;
			}
		}

		void Restore() const
		{
			if (bFound)
			{
				if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
				{
					// Remove the test's override from CVar history rather than
					// introducing a persistent SetByConsole history entry.
					if (SetBy != static_cast<uint32>(ECVF_SetByGameOverride))
					{
						Variable->Unset(ECVF_SetByGameOverride);
					}
					Variable->ClearFlags(ECVF_SetByMask);
					Variable->Set(Value, static_cast<EConsoleVariableFlags>(SetBy));
				}
			}
		}
	};

	struct FOriginalOptions
	{
		float Master = 1.f;
		float Music = 1.f;
		float Effects = 1.f;
		EColorVisionDeficiency Vision = EColorVisionDeficiency::NormalVision;
		int32 TextPercent = 100;
		bool bLowVision = false;
		FKey Keys[static_cast<int32>(WS2Settings::EBinding::Count)];
		bool bMusic = true;
		bool bVSync = true;
		float FrameLimit = 0.f;
		EWindowMode::Type WindowMode = EWindowMode::WindowedFullscreen;
		int32 QualityGroups[11] = { 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2 };
		int32 RenderScale = 100;
		bool bPixelFilter = false;
		FCVarSnapshot Upscale;
		FCVarSnapshot AntiAliasing;
		FString MotionLabel;

		void Capture()
		{
			Master = WS2Settings::Level(WS2Settings::EVolume::Master);
			Music = WS2Settings::Level(WS2Settings::EVolume::Music);
			Effects = WS2Settings::Level(WS2Settings::EVolume::Effects);
			Vision = WS2Settings::ColorVision();
			TextPercent = WS2InterfaceStyle::PreferredTextPercent();
			bLowVision = WS2InterfaceStyle::LowVisionEnabled();
			for (int32 Index = 0; Index < static_cast<int32>(WS2Settings::EBinding::Count); ++Index)
			{
				Keys[Index] = WS2Settings::Key(static_cast<WS2Settings::EBinding>(Index));
			}
			bMusic = UWS2MusicSubsystem::IsMusicEnabled();
			bPixelFilter = WS2VideoOptions::IsPixelFilterEnabled();
			Upscale.Capture(TEXT("r.Upscale.Quality"));
			AntiAliasing.Capture(TEXT("r.AntiAliasingMethod"));
			MotionLabel = WS2ImpactMotion::Label();
			if (const UGameUserSettings* User = UserSettings())
			{
				bVSync = User->IsVSyncEnabled();
				FrameLimit = User->GetFrameRateLimit();
				WindowMode = User->GetFullscreenMode();
				QualityGroups[0] = User->GetViewDistanceQuality();
				QualityGroups[1] = User->GetAntiAliasingQuality();
				QualityGroups[2] = User->GetShadowQuality();
				QualityGroups[3] = User->GetGlobalIlluminationQuality();
				QualityGroups[4] = User->GetReflectionQuality();
				QualityGroups[5] = User->GetPostProcessingQuality();
				QualityGroups[6] = User->GetTextureQuality();
				QualityGroups[7] = User->GetVisualEffectQuality();
				QualityGroups[8] = User->GetFoliageQuality();
				QualityGroups[9] = User->GetShadingQuality();
				QualityGroups[10] = User->GetLandscapeQuality();
				RenderScale = FMath::RoundToInt(User->GetResolutionScaleNormalized() * 100.f);
			}
		}

		void Restore() const
		{
			WS2Settings::SetLevel(WS2Settings::EVolume::Master, Master);
			WS2Settings::SetLevel(WS2Settings::EVolume::Music, Music);
			WS2Settings::SetLevel(WS2Settings::EVolume::Effects, Effects);
			WS2Settings::SetColorVision(Vision);
			WS2InterfaceStyle::SetTextPercent(TextPercent);
			WS2InterfaceStyle::SetLowVisionEnabled(bLowVision);
			for (int32 Index = 0; Index < static_cast<int32>(WS2Settings::EBinding::Count); ++Index)
			{
				WS2Settings::SetKey(static_cast<WS2Settings::EBinding>(Index), Keys[Index]);
			}
			UWS2MusicSubsystem::SetMusicEnabled(bMusic);
			for (int32 Try = 0; Try < 3 && MotionLabel != WS2ImpactMotion::Label(); ++Try)
			{
				WS2ImpactMotion::Cycle();
			}
			if (UGameUserSettings* User = UserSettings())
			{
				User->SetVSyncEnabled(bVSync);
				User->SetFrameRateLimit(FrameLimit);
				User->SetFullscreenMode(WindowMode);
				User->SetViewDistanceQuality(QualityGroups[0]);
				User->SetAntiAliasingQuality(QualityGroups[1]);
				User->SetShadowQuality(QualityGroups[2]);
				User->SetGlobalIlluminationQuality(QualityGroups[3]);
				User->SetReflectionQuality(QualityGroups[4]);
				User->SetPostProcessingQuality(QualityGroups[5]);
				User->SetTextureQuality(QualityGroups[6]);
				User->SetVisualEffectQuality(QualityGroups[7]);
				User->SetFoliageQuality(QualityGroups[8]);
				User->SetShadingQuality(QualityGroups[9]);
				User->SetLandscapeQuality(QualityGroups[10]);
				User->SetResolutionScaleNormalized(RenderScale / 100.f);
				User->ApplySettings(false);
				User->SaveSettings();
			}
			if (WS2VideoOptions::IsPixelFilterEnabled() != bPixelFilter)
			{
				WS2VideoOptions::TogglePixelFilter();
			}
			Upscale.Restore();
			AntiAliasing.Restore();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2OptionsVSyncTest, "WS2.Options.VSyncToggle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2OptionsVSyncTest::RunTest(const FString& Parameters)
{
	FOriginalOptions Original;
	Original.Capture();

	UGameUserSettings* User = UserSettings();
	TestNotNull(TEXT("game user settings"), User);
	if (!User)
	{
		Original.Restore();
		return false;
	}

	User->SetVSyncEnabled(false);
	User->ApplySettings(false);
	User->SaveSettings();
	TestFalse(TEXT("V-Sync starts off"), User->IsVSyncEnabled());

	const bool bAfter = WS2VideoOptions::ToggleVSync();
	TestTrue(TEXT("toggle reports on"), bAfter);
	TestTrue(TEXT("live setting is on"), User->IsVSyncEnabled());

	UGameUserSettings* Fresh = ReloadFromDisk();
	TestTrue(TEXT("new start reads V-Sync on"), Fresh ? Fresh->IsVSyncEnabled() : false);

	const bool bSecond = WS2VideoOptions::ToggleVSync();
	TestFalse(TEXT("toggle reports off"), bSecond);
	TestFalse(TEXT("live setting is off"), User->IsVSyncEnabled());
	UGameUserSettings* FreshOff = ReloadFromDisk();
	TestFalse(TEXT("new start reads V-Sync off"), FreshOff ? FreshOff->IsVSyncEnabled() : true);

	Original.Restore();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2OptionsFrameLimitTest, "WS2.Options.FrameLimitCycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2OptionsFrameLimitTest::RunTest(const FString& Parameters)
{
	FOriginalOptions Original;
	Original.Capture();

	UGameUserSettings* User = UserSettings();
	TestNotNull(TEXT("game user settings"), User);
	if (!User)
	{
		Original.Restore();
		return false;
	}

	User->SetFrameRateLimit(60.f);
	User->ApplySettings(false);
	User->SaveSettings();
	TestEqual(TEXT("engine starts at 60"), Rounded(GEngine->GetMaxFPS()), 60);

	const int32 Expected[] = { 120, 144, 0, 60 };
	for (const int32 Next : Expected)
	{
		const float Applied = WS2VideoOptions::CycleFrameLimit();
		TestEqual(TEXT("button reports the next step"), Rounded(Applied), Next);
		TestEqual(TEXT("engine limit follows the button"), Rounded(GEngine->GetMaxFPS()), Next);
		UGameUserSettings* Fresh = ReloadFromDisk();
		TestEqual(TEXT("saved limit follows the button"), Rounded(Fresh ? Fresh->GetFrameRateLimit() : -1.f), Next);
	}

	Original.Restore();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2OptionsResetTest, "WS2.Options.ResetAllDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2OptionsResetTest::RunTest(const FString& Parameters)
{
	FOriginalOptions Original;
	Original.Capture();

	UGameUserSettings* User = UserSettings();
	TestNotNull(TEXT("game user settings"), User);
	if (!User)
	{
		Original.Restore();
		return false;
	}

	// Move every group away from its default first.
	WS2Settings::SetLevel(WS2Settings::EVolume::Master, .4f);
	WS2Settings::SetLevel(WS2Settings::EVolume::Music, .3f);
	WS2Settings::SetLevel(WS2Settings::EVolume::Effects, .5f);
	WS2Settings::SetColorVision(EColorVisionDeficiency::Deuteranope);
	WS2InterfaceStyle::SetTextPercent(135);
	WS2InterfaceStyle::SetLowVisionEnabled(true);
	WS2ImpactMotion::Cycle();
	WS2Settings::SetKey(WS2Settings::EBinding::Fire, EKeys::F);
	UWS2MusicSubsystem::SetMusicEnabled(false);
	User->SetVSyncEnabled(false);
	User->SetFrameRateLimit(144.f);
	User->SetResolutionScaleNormalized(.55f);
	const EWindowMode::Type AwayFromDefault = UGameUserSettings::GetDefaultWindowMode() == EWindowMode::Windowed
		? EWindowMode::WindowedFullscreen : EWindowMode::Windowed;
	User->SetFullscreenMode(AwayFromDefault);
	User->ApplySettings(false);
	User->SaveSettings();
	TestEqual(TEXT("render scale moved away before reset"), WS2VideoOptions::ResolutionScalePercent(), 55);

	TestEqual(TEXT("music is off before the reset"), UWS2MusicSubsystem::IsMusicEnabled(), false);
	TestEqual(TEXT("camera effects moved"), FString(WS2ImpactMotion::Label()) != FString(TEXT("KAMERAEFFEKTE VOLL")), true);

	WS2VideoOptions::ResetAll();

	TestEqual(TEXT("master volume"), Rounded(WS2Settings::Level(WS2Settings::EVolume::Master) * 100.f), 100);
	TestEqual(TEXT("music volume"), Rounded(WS2Settings::Level(WS2Settings::EVolume::Music) * 100.f), 100);
	TestEqual(TEXT("effects volume"), Rounded(WS2Settings::Level(WS2Settings::EVolume::Effects) * 100.f), 100);
	TestEqual(TEXT("colour vision"), static_cast<int32>(WS2Settings::ColorVision()), static_cast<int32>(EColorVisionDeficiency::NormalVision));
	TestEqual(TEXT("text size"), WS2InterfaceStyle::TextPercent(), 100);
	TestFalse(TEXT("low vision preset reset"), WS2InterfaceStyle::LowVisionEnabled());
	TestEqual(TEXT("camera effects"), FString(WS2ImpactMotion::Label()), FString(TEXT("KAMERAEFFEKTE VOLL")));
	for (int32 Index = 0; Index < static_cast<int32>(WS2Settings::EBinding::Count); ++Index)
	{
		const WS2Settings::EBinding Binding = static_cast<WS2Settings::EBinding>(Index);
		TestTrue(FString::Printf(TEXT("binding %d is back at its default"), Index),
			WS2Settings::Key(Binding) == WS2Settings::DefaultKey(Binding));
	}
	TestEqual(TEXT("display mode is back at its default"),
		static_cast<int32>(User->GetFullscreenMode()), static_cast<int32>(UGameUserSettings::GetDefaultWindowMode()));
	TestTrue(TEXT("music is on"), UWS2MusicSubsystem::IsMusicEnabled());
	TestTrue(TEXT("V-Sync is on"), User->IsVSyncEnabled());
	TestEqual(TEXT("frame rate is unlimited"), Rounded(User->GetFrameRateLimit()), 0);
	TestEqual(TEXT("engine frame rate is unlimited"), Rounded(GEngine->GetMaxFPS()), 0);

	UGameUserSettings* Fresh = ReloadFromDisk();
	TestTrue(TEXT("new start keeps V-Sync on"), Fresh ? Fresh->IsVSyncEnabled() : false);
	TestEqual(TEXT("new start keeps unlimited"), Rounded(Fresh ? Fresh->GetFrameRateLimit() : -1.f), 0);
	TestEqual(TEXT("new start keeps the default display mode"),
		static_cast<int32>(Fresh ? Fresh->GetFullscreenMode() : EWindowMode::Fullscreen),
		static_cast<int32>(UGameUserSettings::GetDefaultWindowMode()));
	bool bSavedMusic = false;
	TestTrue(TEXT("music flag saved"), GConfig && GConfig->GetBool(TEXT("WS2.Audio"), TEXT("MusicEnabled"), bSavedMusic, GGameUserSettingsIni));
	TestTrue(TEXT("saved music flag is on"), bSavedMusic);
	// UE's GetOverallScalabilityLevel includes resolution; the game's separate
	// resolution selector must not turn a uniform High preset into "Low".
	TestEqual(TEXT("quality groups are back at high"), WS2VideoOptions::QualityLevel(), 2);
	TestEqual(TEXT("saved quality groups are back at high"), WS2VideoOptions::QualityLevel(Fresh), 2);
	TestEqual(TEXT("render scale is back at 100"), WS2VideoOptions::ResolutionScalePercent(), 100);
	TestEqual(TEXT("new start keeps the default render scale"),
		Fresh ? FMath::RoundToInt(Fresh->GetResolutionScaleNormalized() * 100.f) : -1, 100);
	TestFalse(TEXT("pixel filter is off after the reset"), WS2VideoOptions::IsPixelFilterEnabled());

	Original.Restore();
	return true;
}

namespace
{
	int32 CVarValue(const TCHAR* Name)
	{
		const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name);
		return Variable ? Variable->GetInt() : -1;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2OptionsQualityTest, "WS2.Options.QualityCycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2OptionsQualityTest::RunTest(const FString& Parameters)
{
	FOriginalOptions Original;
	Original.Capture();
	UGameUserSettings* User = UserSettings();
	TestNotNull(TEXT("game user settings"), User);
	if (!User)
	{
		Original.Restore();
		return false;
	}

	const int32 StartLevel = 2;
	User->SetOverallScalabilityLevel(StartLevel);
	User->SetResolutionScaleNormalized(.70f);
	User->ApplySettings(false);
	User->SaveSettings();
	TestEqual(TEXT("quality ignores independently selected render scale"), WS2VideoOptions::QualityLevel(), 2);
	TestEqual(TEXT("starting render scale"), WS2VideoOptions::ResolutionScalePercent(), 70);

	const int32 Expected[] = { 3, 0, 1, 2 };
	for (const int32 Next : Expected)
	{
		TestEqual(TEXT("button reports the next quality level"), WS2VideoOptions::CycleQuality(), Next);
		TestEqual(TEXT("all live quality groups follow the button"), WS2VideoOptions::QualityLevel(), Next);
		TestEqual(TEXT("quality selection preserves live render scale"), WS2VideoOptions::ResolutionScalePercent(), 70);
		UGameUserSettings* Fresh = ReloadFromDisk();
		TestEqual(TEXT("all saved quality groups follow the button"), WS2VideoOptions::QualityLevel(Fresh), Next);
		TestEqual(TEXT("quality selection preserves saved render scale"),
			Fresh ? FMath::RoundToInt(Fresh->GetResolutionScaleNormalized() * 100.f) : -1, 70);
	}
	User->SetTextureQuality(1);
	TestEqual(TEXT("mixed quality groups report custom"), WS2VideoOptions::QualityLevel(), -1);
	TestEqual(TEXT("custom quality label"), FString(WS2VideoOptions::QualityLabel(-1)), FString(TEXT("INDIVIDUELL")));
	TestEqual(TEXT("cycling a custom preset selects low"), WS2VideoOptions::CycleQuality(), 0);
	TestEqual(TEXT("custom cycle still preserves render scale"), WS2VideoOptions::ResolutionScalePercent(), 70);
	TestEqual(TEXT("quality label"), FString(WS2VideoOptions::QualityLabel(0)), FString(TEXT("NIEDRIG")));
	TestEqual(TEXT("top quality label"), FString(WS2VideoOptions::QualityLabel(3)), FString(TEXT("EPISCH")));

	Original.Restore();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2OptionsResolutionTest, "WS2.Options.ResolutionScaleCycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2OptionsResolutionTest::RunTest(const FString& Parameters)
{
	FOriginalOptions Original;
	Original.Capture();
	UGameUserSettings* User = UserSettings();
	TestNotNull(TEXT("game user settings"), User);
	if (!User)
	{
		Original.Restore();
		return false;
	}

	User->SetOverallScalabilityLevel(2);
	User->SetResolutionScaleNormalized(1.f);
	User->ApplySettings(false);
	User->SaveSettings();
	TestEqual(TEXT("starts at 100 percent"), WS2VideoOptions::ResolutionScalePercent(), 100);
	TestEqual(TEXT("starts with high quality groups"), WS2VideoOptions::QualityLevel(), 2);

	const int32 Expected[] = { 85, 70, 55, 100 };
	for (const int32 Next : Expected)
	{
		TestEqual(TEXT("button reports the next scale"), WS2VideoOptions::CycleResolutionScale(), Next);
		TestEqual(TEXT("live scale follows the button"), WS2VideoOptions::ResolutionScalePercent(), Next);
		TestEqual(TEXT("render scale preserves live quality groups"), WS2VideoOptions::QualityLevel(), 2);
		UGameUserSettings* Fresh = ReloadFromDisk();
		TestEqual(TEXT("saved scale follows the button"),
			Fresh ? FMath::RoundToInt(Fresh->GetResolutionScaleNormalized() * 100.f) : -1, Next);
		TestEqual(TEXT("render scale preserves saved quality groups"), WS2VideoOptions::QualityLevel(Fresh), 2);
	}

	Original.Restore();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2OptionsPixelFilterTest, "WS2.Options.PixelFilter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2OptionsPixelFilterTest::RunTest(const FString& Parameters)
{
	FOriginalOptions Original;
	Original.Capture();

	const bool bWasEnabled = WS2VideoOptions::IsPixelFilterEnabled();
	if (bWasEnabled)
	{
		WS2VideoOptions::TogglePixelFilter();
	}
	// Reproduce a project-enforced default, as in DefaultEngine.ini. A normal
	// GameSetting write has lower priority and must not silently fail here.
	if (IConsoleVariable* AntiAliasing = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod")))
	{
		AntiAliasing->ClearFlags(ECVF_SetByMask);
		AntiAliasing->Set(2, ECVF_SetByProjectSetting);
		TestEqual(TEXT("anti aliasing starts with project priority"),
			static_cast<uint32>(AntiAliasing->GetFlags()) & static_cast<uint32>(ECVF_SetByMask),
			static_cast<uint32>(ECVF_SetByProjectSetting));
	}

	TestTrue(TEXT("filter turns on"), WS2VideoOptions::TogglePixelFilter());
	TestTrue(TEXT("filter is saved on"), WS2VideoOptions::IsPixelFilterEnabled());
	TestEqual(TEXT("point sampling is live"), CVarValue(TEXT("r.Upscale.Quality")), 0);
	TestEqual(TEXT("anti aliasing is off"), CVarValue(TEXT("r.AntiAliasingMethod")), 0);

	TestFalse(TEXT("filter turns off"), WS2VideoOptions::TogglePixelFilter());
	TestFalse(TEXT("filter is saved off"), WS2VideoOptions::IsPixelFilterEnabled());
	TestEqual(TEXT("smooth upscale is live again"), CVarValue(TEXT("r.Upscale.Quality")), 3);
	TestEqual(TEXT("project anti aliasing is back"), CVarValue(TEXT("r.AntiAliasingMethod")), 2);

	// Restore the settings and the original CVar values/priorities together.
	Original.Restore();
	return true;
}

#endif
