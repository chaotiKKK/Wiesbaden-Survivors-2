#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "WS2WhatsNew.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WhatsNewTest, "WS2.WhatsNew.OncePerVersion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WhatsNewTest::RunTest(const FString& Parameters)
{
	if (!TestNotNull(TEXT("config cache"), GConfig)) { return false; }
	struct FScopedIniFixture
	{
		FString OriginalIni = GGameUserSettingsIni;
		FString TestIni;
		FScopedIniFixture()
		{
			TestIni = FConfigCacheIni::NormalizeConfigIniPath(FPaths::CreateTempFilename(
				*FPaths::ProjectSavedDir(), TEXT("WS2WhatsNew-"), TEXT(".ini")));
			GConfig->Add(TestIni, FConfigFile());
			GGameUserSettingsIni = TestIni;
		}
		~FScopedIniFixture()
		{
			GGameUserSettingsIni = OriginalIni;
			GConfig->UnloadFile(TestIni);
			IFileManager::Get().Delete(*TestIni, false, true);
		}
	} Fixture;

	const TArray<FString> Lines = WS2WhatsNew::LinesFor(TEXT("1.1.27"));
	TestEqual(TEXT("release notes have four lines"), Lines.Num(), 4);
	for (const FString& Line : Lines)
	{
		TestFalse(TEXT("each note line has text"), Line.IsEmpty());
	}
	TestTrue(TEXT("a version without table notes has no lines"), WS2WhatsNew::LinesFor(TEXT("1.1.26")).IsEmpty());
	TestTrue(TEXT("heading names the running version"), WS2WhatsNew::Heading(TEXT("1.1.27")).ToString().Contains(TEXT("1.1.27")));
	TestTrue(TEXT("fresh install sees the notes"), WS2WhatsNew::ShouldShow(TEXT("1.1.27"), TEXT("")));
	TestTrue(TEXT("update from the previous version sees the notes"), WS2WhatsNew::ShouldShow(TEXT("1.1.27"), TEXT("1.1.26")));
	TestFalse(TEXT("the same version hides the notes"), WS2WhatsNew::ShouldShow(TEXT("1.1.27"), TEXT("1.1.27")));
	TestFalse(TEXT("a version without notes never opens the modal"), WS2WhatsNew::ShouldShow(TEXT("9.9.9"), TEXT("")));
	TestTrue(TEXT("title button opens the 1.1.27 dialog"), WS2WhatsNew::TitleButtonOpensDialog(TEXT("1.1.27")));
	TestFalse(TEXT("title button falls back to release notes for 1.1.26"), WS2WhatsNew::TitleButtonOpensDialog(TEXT("1.1.26")));
	TestFalse(TEXT("title button falls back for versions without notes"), WS2WhatsNew::TitleButtonOpensDialog(TEXT("9.9.9")));

	WS2WhatsNew::MarkSeen(TEXT("1.1.27"));
	TestEqual(TEXT("seen version is read back"), WS2WhatsNew::SeenVersion(), FString(TEXT("1.1.27")));
	GConfig->UnloadFile(Fixture.TestIni);
	FString Stored;
	TestTrue(TEXT("seen version is saved"), GConfig->GetString(TEXT("WS2.Update"), TEXT("SeenVersion"), Stored, Fixture.TestIni));
	TestEqual(TEXT("saved seen version matches"), Stored, FString(TEXT("1.1.27")));
	TestFalse(TEXT("confirmed notes stay hidden"), WS2WhatsNew::ShouldShow(TEXT("1.1.27"), Stored));
	TestFalse(TEXT("a version without table notes stays hidden"), WS2WhatsNew::ShouldShow(TEXT("1.1.28"), Stored));
	TestTrue(TEXT("welcome dialog auto-close time is positive"), WS2WhatsNew::WelcomeAutoCloseSeconds > 0.0);
	TestFalse(TEXT("welcome dialog waits before auto-close"), WS2WhatsNew::ShouldAutoClose(true, 5.0));
	TestTrue(TEXT("welcome dialog auto-closes after its time"), WS2WhatsNew::ShouldAutoClose(true, WS2WhatsNew::WelcomeAutoCloseSeconds));
	TestFalse(TEXT("reopened dialog stays open"), WS2WhatsNew::ShouldAutoClose(false, 100.0));
	return true;
}
#endif
