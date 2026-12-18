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
		int32 OriginalScale = WS2InterfaceStyle::InterfaceScalePercent();
		bool bOriginalOnboardingHidden = WS2InterfaceStyle::OnboardingHidden();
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
			WS2InterfaceStyle::SetInterfaceScalePercent(OriginalScale);
			WS2InterfaceStyle::SetOnboardingHidden(bOriginalOnboardingHidden);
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

	// Whole-HUD size is its own persisted choice and scales HUD text/metrics.
	const float Font100 = WS2InterfaceStyle::HudFont(20.f).Size;
	WS2InterfaceStyle::SetInterfaceScalePercent(125);
	TestEqual(TEXT("HUD scale clamps inside 80-140"), WS2InterfaceStyle::InterfaceScalePercent(), 125);
	TestTrue(TEXT("HUD scale grows HUD fonts"), WS2InterfaceStyle::HudFont(20.f).Size > Font100 * 1.2f);
	TestTrue(TEXT("HUD scale grows HUD metrics"), FMath::IsNearlyEqual(WS2InterfaceStyle::HudMetric(400.f), 500.f, 0.01f));
	int32 StoredScale = 0;
	TestTrue(TEXT("HUD scale persists in WS2.Interface"),
		GConfig->GetInt(TEXT("WS2.Interface"), TEXT("InterfaceScalePercent"), StoredScale, Fixture.TestIni)
		&& StoredScale == 125);
	WS2InterfaceStyle::SetInterfaceScalePercent(999);
	TestEqual(TEXT("HUD scale clamps above 140"), WS2InterfaceStyle::InterfaceScalePercent(), 140);
	WS2InterfaceStyle::SetInterfaceScalePercent(100);

	// First-run tips close in the HUD and stay closed until re-enabled.
	TestFalse(TEXT("onboarding tips start visible"), WS2InterfaceStyle::OnboardingHidden());
	WS2InterfaceStyle::SetOnboardingHidden(true);
	TestTrue(TEXT("onboarding tips can be hidden"), WS2InterfaceStyle::OnboardingHidden());
	bool bStoredHidden = false;
	TestTrue(TEXT("hidden onboarding tips persist in WS2.Interface"),
		GConfig->GetBool(TEXT("WS2.Interface"), TEXT("OnboardingHidden"), bStoredHidden, Fixture.TestIni)
		&& bStoredHidden);
	WS2InterfaceStyle::SetOnboardingHidden(false);
	TestFalse(TEXT("onboarding tips can be shown again"), WS2InterfaceStyle::OnboardingHidden());
	return true;
}
#endif
