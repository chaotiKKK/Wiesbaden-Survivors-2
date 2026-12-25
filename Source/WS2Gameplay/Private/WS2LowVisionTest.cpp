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
		bool bOriginalHighContrast = WS2InterfaceStyle::HighContrastEnabled();
		bool bOriginalReduceFlash = WS2InterfaceStyle::ReduceFlashEnabled();
		bool bOriginalEnemyDanger = WS2InterfaceStyle::EnemyDangerMarkersEnabled();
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
			WS2InterfaceStyle::SetHighContrastEnabled(bOriginalHighContrast);
			WS2InterfaceStyle::SetReduceFlashEnabled(bOriginalReduceFlash);
			WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(bOriginalEnemyDanger);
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

	// Independent high-contrast switch, text clamp and complete reset.
	WS2InterfaceStyle::SetLowVisionEnabled(false);
	WS2InterfaceStyle::SetHighContrastEnabled(false);
	TestFalse(TEXT("high contrast starts off in the fixture"), WS2InterfaceStyle::HighContrastActive());
	WS2InterfaceStyle::SetHighContrastEnabled(true);
	TestTrue(TEXT("high contrast can be enabled alone"), WS2InterfaceStyle::HighContrastEnabled());
	TestTrue(TEXT("high contrast activates the stronger surfaces"), WS2InterfaceStyle::HighContrastActive());
	bool bStoredContrast = false;
	TestTrue(TEXT("high contrast persists in WS2.Interface"),
		GConfig->GetBool(TEXT("WS2.Interface"), TEXT("HighContrast"), bStoredContrast, Fixture.TestIni)
		&& bStoredContrast);
	WS2InterfaceStyle::SetLowVisionEnabled(true);
	TestTrue(TEXT("low vision keeps contrast active"), WS2InterfaceStyle::HighContrastActive());
	WS2InterfaceStyle::SetLowVisionEnabled(false);
	TestTrue(TEXT("personal contrast choice returns after low vision"), WS2InterfaceStyle::HighContrastEnabled());
	WS2InterfaceStyle::SetHighContrastEnabled(false);
	TestFalse(TEXT("contrast can be switched off again"), WS2InterfaceStyle::HighContrastActive());

	WS2InterfaceStyle::SetTextPercent(200);
	TestEqual(TEXT("text size clamps above 135"), WS2InterfaceStyle::PreferredTextPercent(), 135);
	int32 StoredText = 0;
	TestTrue(TEXT("text size persists in WS2.Interface"),
		GConfig->GetInt(TEXT("WS2.Interface"), TEXT("TextPercent"), StoredText, Fixture.TestIni) && StoredText == 135);
	WS2InterfaceStyle::SetTextPercent(10);
	TestEqual(TEXT("text size clamps below 90"), WS2InterfaceStyle::PreferredTextPercent(), 90);
	WS2InterfaceStyle::SetReduceFlashEnabled(true);
	TestTrue(TEXT("reduce flash persists and scales flashes"),
		WS2InterfaceStyle::ReduceFlashEnabled() && FMath::IsNearlyEqual(WS2InterfaceStyle::FlashAlpha(1.f), 0.2f, 0.001f));
	bool bStoredFlash = false;
	TestTrue(TEXT("reduce flash is stored in WS2.Interface"),
		GConfig->GetBool(TEXT("WS2.Interface"), TEXT("ReduceFlash"), bStoredFlash, Fixture.TestIni) && bStoredFlash);

	// "Angriffswarnung für normale Gegner" starts off, persists and resets to off.
	TestFalse(TEXT("enemy danger markers start off"), WS2InterfaceStyle::EnemyDangerMarkersEnabled());
	WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(true);
	TestTrue(TEXT("enemy danger markers can be enabled"), WS2InterfaceStyle::EnemyDangerMarkersEnabled());
	bool bStoredDanger = false;
	TestTrue(TEXT("enemy danger markers persist in WS2.Interface"),
		GConfig->GetBool(TEXT("WS2.Interface"), TEXT("EnemyDangerMarkers"), bStoredDanger, Fixture.TestIni) && bStoredDanger);

	WS2InterfaceStyle::SetLowVisionEnabled(true);
	WS2InterfaceStyle::SetHighContrastEnabled(true);
	WS2InterfaceStyle::SetTextPercent(115);
	WS2InterfaceStyle::SetInterfaceScalePercent(125);
	WS2InterfaceStyle::SetOnboardingHidden(true);
	WS2InterfaceStyle::ResetPreferences();
	TestEqual(TEXT("reset restores 100 percent text"), WS2InterfaceStyle::PreferredTextPercent(), 100);
	TestEqual(TEXT("reset restores 100 percent HUD scale"), WS2InterfaceStyle::InterfaceScalePercent(), 100);
	TestFalse(TEXT("reset disables low vision"), WS2InterfaceStyle::LowVisionEnabled());
	TestFalse(TEXT("reset disables high contrast"), WS2InterfaceStyle::HighContrastEnabled());
	TestFalse(TEXT("reset disables reduced flash"), WS2InterfaceStyle::ReduceFlashEnabled());
	TestFalse(TEXT("reset disables enemy danger markers"), WS2InterfaceStyle::EnemyDangerMarkersEnabled());
	TestFalse(TEXT("reset re-enables onboarding tips"), WS2InterfaceStyle::OnboardingHidden());

	// The smallest touch setting still leaves a generous finger target.
	WS2Touch::FLayout SmallTouch = WS2Touch::Defaults();
	SmallTouch.SizePercent = 85;
	const WS2Touch::FOverlayMetrics SmallMetrics = WS2Touch::MeasureOverlay(SmallTouch, false,
		WS2Touch::EffectiveSizePercent(SmallTouch.SizePercent, false));
	TestTrue(TEXT("smallest touch cells stay above 48 logical pixels"),
		SmallMetrics.Cell - 4.f >= 48.f && SmallMetrics.Face - 4.f >= 48.f);
	TestTrue(TEXT("shop touch button stays above 64 logical pixels"), SmallMetrics.ShopCell >= 64.f);
	return true;
}
#endif
