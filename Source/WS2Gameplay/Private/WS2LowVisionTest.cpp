#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "WS2InterfaceStyle.h"
#include "WS2TouchControls.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LowVisionTest, "WS2.Options.LowVision",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LowVisionTest::RunTest(const FString& Parameters)
{
	if (!TestNotNull(TEXT("config cache"), GConfig)) { return false; }
	// Isolate disk writes AND restore the cached live choices, including on failure.
	struct FScopedPreferenceFixture
	{
		FString OriginalIni = GGameUserSettingsIni;
		int32 OriginalText = WS2InterfaceStyle::PreferredTextPercent();
		bool bOriginalLowVision = WS2InterfaceStyle::LowVisionEnabled();
		FString TestIni;
		FScopedPreferenceFixture()
		{
			TestIni = FConfigCacheIni::NormalizeConfigIniPath(FPaths::CreateTempFilename(
				*FPaths::ProjectSavedDir(), TEXT("WS2LowVision-"), TEXT(".ini")));
			GConfig->Add(TestIni, FConfigFile());
			GGameUserSettingsIni = TestIni;
		}
		~FScopedPreferenceFixture()
		{
			WS2InterfaceStyle::SetTextPercent(OriginalText);
			WS2InterfaceStyle::SetLowVisionEnabled(bOriginalLowVision);
			GGameUserSettingsIni = OriginalIni;
			GConfig->UnloadFile(TestIni);
			IFileManager::Get().Delete(*TestIni, false, true);
		}
	} Fixture;

	WS2InterfaceStyle::SetLowVisionEnabled(false);
	WS2InterfaceStyle::SetTextPercent(115);
	WS2InterfaceStyle::SetLowVisionEnabled(true);
	TestEqual(TEXT("larger effective text"), WS2InterfaceStyle::TextPercent(), 160);
	TestEqual(TEXT("personal text size remains"), WS2InterfaceStyle::PreferredTextPercent(), 115);
	TestEqual(TEXT("touch controls grow without saving a layout"), WS2Touch::EffectiveSizePercent(90, true), 130);
	GConfig->UnloadFile(Fixture.TestIni);
	bool bStored = false;
	TestTrue(TEXT("preset can be read from its settings file"), GConfig->GetBool(TEXT("WS2.Interface"), TEXT("LowVision"), bStored, Fixture.TestIni));
	TestTrue(TEXT("enabled preset persists"), bStored);
	WS2InterfaceStyle::SetLowVisionEnabled(false);
	TestEqual(TEXT("disabling restores personal text"), WS2InterfaceStyle::TextPercent(), 115);
	TestEqual(TEXT("disabling restores touch size"), WS2Touch::EffectiveSizePercent(90, false), 90);
	return true;
}
#endif
