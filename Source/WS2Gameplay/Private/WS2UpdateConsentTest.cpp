#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2UpdateConsent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpdateConsentTest, "WS2.Update.AndroidConsent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpdateConsentTest::RunTest(const FString& Parameters)
{
	using namespace WS2UpdateConsent;
	TestTrue(TEXT("windows keeps the automatic download"), CanAutoStart(true, false, false));
	TestFalse(TEXT("android waits without approval"), CanAutoStart(true, true, false));
	TestTrue(TEXT("android starts after approval"), CanAutoStart(true, true, true));
	TestFalse(TEXT("paired flag gates windows"), CanAutoStart(false, false, true));
	TestFalse(TEXT("paired flag gates android"), CanAutoStart(false, true, true));
	TestTrue(TEXT("approval matches the exact release tag"), IsApproved(TEXT("v1.1.50"), TEXT("v1.1.50")));
	TestFalse(TEXT("empty approval is no consent"), IsApproved(TEXT(""), TEXT("v1.1.50")));
	TestFalse(TEXT("approval does not carry to a newer release"), IsApproved(TEXT("v1.1.50"), TEXT("v1.1.51")));

	TestTrue(TEXT("disabled download hides the action"),
		SelectAction(false, true, true, false, false, false, false) == EAction::Hidden);
	TestTrue(TEXT("missing update hides the action"),
		SelectAction(true, false, true, false, false, false, false) == EAction::Hidden);
	TestTrue(TEXT("android without consent offers download"),
		SelectAction(true, true, true, false, false, false, false) == EAction::Download);
	TestTrue(TEXT("active download shows loading"),
		SelectAction(true, true, true, false, true, false, false) == EAction::Loading);
	TestTrue(TEXT("scheduled retry shows loading"),
		SelectAction(true, true, true, true, true, true, false) == EAction::Loading);
	TestTrue(TEXT("failed android download offers retry"),
		SelectAction(true, true, true, true, false, true, false) == EAction::Retry);
	TestTrue(TEXT("verified android package installs"),
		SelectAction(true, true, true, true, false, false, true) == EAction::Install);
	TestTrue(TEXT("verified windows package opens"),
		SelectAction(true, true, false, true, false, false, true) == EAction::Open);
	TestTrue(TEXT("windows failure offers retry"),
		SelectAction(true, true, false, true, false, true, false) == EAction::Retry);

	const FString Pending = PendingLabel(TEXT("1.1.50"), static_cast<int64>(323) * 1024 * 1024);
	TestTrue(TEXT("pending label names the release"), Pending.Contains(TEXT("Version 1.1.50 ist verfügbar")));
	TestTrue(TEXT("pending label shows the APK size"), Pending.Contains(TEXT("323 MB")));
	TestTrue(TEXT("pending label recommends WLAN"), Pending.Contains(TEXT("WLAN")));
	TestTrue(TEXT("negative size stays readable"), PendingLabel(TEXT("1.1.50"), -5).Contains(TEXT("0 MB")));
	return true;
}
#endif
