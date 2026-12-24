#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Hud.h"
#include "WS2InterfaceStyle.h"
#include "WS2RunState.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2HudProfileTest, "WS2.HUD.Profile.VisibilityRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2HudProfileTest::RunTest(const FString& Parameters)
{
	using E = WS2InterfaceStyle::EWS2HudProfile;
	const E OriginalProfile = WS2InterfaceStyle::HudProfile();
	const bool bOriginalOnboardingHidden = WS2InterfaceStyle::OnboardingHidden();
	struct FGuard
	{
		E Profile;
		bool bOnboardingHidden;
		~FGuard()
		{
			WS2InterfaceStyle::SetHudProfile(Profile);
			WS2InterfaceStyle::SetOnboardingHidden(bOnboardingHidden);
		}
	} Guard{OriginalProfile, bOriginalOnboardingHidden};
	WS2InterfaceStyle::SetOnboardingHidden(false);

	TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>();
	Model->Status = TEXT("WELLE 1");
	Model->Wave = 1;
	Model->bWaveActive = true;
	Model->bWavePreviewValid = false;
	Model->BuildBar.SynergyState = TEXT("SCHUSSWAFFEN 1/3");
	Model->BuildBar.Buffs.Add({TEXT("ANGRIFF"), 4.0f});
	TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(Model).MobileLayout(false);

	WS2InterfaceStyle::SetHudProfile(E::Full);
	TestEqual(TEXT("full label"), FString(WS2InterfaceStyle::HudProfileLabel()), FString(TEXT("VOLL")));
	TestTrue(TEXT("full profile shows the FPS line"), Hud->IsFpsLineVisible());
	TestTrue(TEXT("full profile shows the build bar"), Hud->IsBuildBarVisible());
	TestTrue(TEXT("full profile shows the onboarding tip"), Hud->IsOnboardingHintVisible());
	Model->bWavePreviewValid = true;
	TestTrue(TEXT("full profile shows the preview during a wave"), Hud->IsWavePreviewVisible());
	TestFalse(TEXT("preview hides the onboarding tip"), Hud->IsOnboardingHintVisible());

	WS2InterfaceStyle::SetHudProfile(E::Compact);
	TestEqual(TEXT("compact label"), FString(WS2InterfaceStyle::HudProfileLabel()), FString(TEXT("KOMPAKT")));
	TestFalse(TEXT("compact hides the FPS line"), Hud->IsFpsLineVisible());
	TestTrue(TEXT("compact keeps the build bar"), Hud->IsBuildBarVisible());
	Model->bWavePreviewValid = false;
	TestFalse(TEXT("compact hides the onboarding tip"), Hud->IsOnboardingHintVisible());
	Model->bWavePreviewValid = true;
	TestFalse(TEXT("compact hides the preview during a wave"), Hud->IsWavePreviewVisible());
	Model->bWaveActive = false;
	TestTrue(TEXT("compact still shows the preview outside a wave"), Hud->IsWavePreviewVisible());
	Model->bWaveActive = true;

	WS2InterfaceStyle::SetHudProfile(E::Minimal);
	TestEqual(TEXT("minimal label"), FString(WS2InterfaceStyle::HudProfileLabel()), FString(TEXT("MINIMAL")));
	TestFalse(TEXT("minimal hides the FPS line"), Hud->IsFpsLineVisible());
	TestFalse(TEXT("minimal hides the build bar"), Hud->IsBuildBarVisible());
	TestFalse(TEXT("minimal hides the preview during a wave"), Hud->IsWavePreviewVisible());
	Model->bWaveActive = false;
	TestTrue(TEXT("minimal keeps the preview outside a wave"), Hud->IsWavePreviewVisible());
	Model->bWaveActive = true;
	TestFalse(TEXT("minimal hides the onboarding tip"), Hud->IsOnboardingHintVisible());

	WS2InterfaceStyle::SetHudProfile(E::Full);
	TestEqual(TEXT("cycle full to compact"), WS2InterfaceStyle::CycleHudProfile(), E::Compact);
	TestEqual(TEXT("cycle compact to minimal"), WS2InterfaceStyle::CycleHudProfile(), E::Minimal);
	TestEqual(TEXT("cycle minimal to full"), WS2InterfaceStyle::CycleHudProfile(), E::Full);

	TSharedRef<SWS2Hud> Mobile = SNew(SWS2Hud).State(Model).MobileLayout(true);
	TestFalse(TEXT("mobile never shows the FPS line"), Mobile->IsFpsLineVisible());
	return true;
}
#endif
