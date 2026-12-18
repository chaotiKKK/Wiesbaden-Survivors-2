#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2FocusPause.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2FocusPauseTest, "WS2.Menu.FocusLossPause",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2FocusPauseTest::RunTest(const FString& Parameters)
{
	using namespace WS2FocusPause;
	TestFalse(TEXT("foreground solo run keeps playing"), ShouldPause(true, true, true, false, false));
	TestTrue(TEXT("background solo run pauses"), ShouldPause(false, true, true, false, false));
	TestFalse(TEXT("LAN never pauses on focus loss"), ShouldPause(false, false, true, false, false));
	TestFalse(TEXT("an open pause menu is not paused twice"), ShouldPause(false, true, true, true, false));
	TestFalse(TEXT("the title menu keeps its own state"), ShouldPause(false, true, true, false, true));
	TestFalse(TEXT("a run that has not started does not pause"), ShouldPause(false, true, false, false, false));

	TestTrue(TEXT("a focus pause resumes when the window returns"), ShouldResume(true, true));
	TestFalse(TEXT("no resume while the window is still in the background"), ShouldResume(false, true));
	TestFalse(TEXT("a player made pause is not lifted"), ShouldResume(true, false));

	// Desktop: the window focus decides.
	TestTrue(TEXT("desktop window in focus is foreground"), IsForeground(true, true, true));
	TestFalse(TEXT("desktop window without focus is background"), IsForeground(false, true, true));
	// Android: window focus and the app event manager's running flag decide.
	TestTrue(TEXT("active Android app with window focus is foreground"), IsForeground(true, true, true));
	TestFalse(TEXT("Android app without window focus is background"), IsForeground(true, false, true));
	TestFalse(TEXT("suspended Android app is background"), IsForeground(true, true, false));
	TestFalse(TEXT("suspended Android app without window focus is background"), IsForeground(true, false, false));
	TestTrue(TEXT("Android background callback pauses before the app is suspended"),
		ShouldPause(IsForeground(true, true, false), true, true, false, false));
	TestTrue(TEXT("Android app back in focus resumes the focus pause"),
		ShouldResume(IsForeground(true, true, true), true));

	// Co-op: the background callback and the poll never pause a host or client.
	TestFalse(TEXT("co-op host stays running when the app goes to background"),
		ShouldPause(IsForeground(true, true, false), false, true, false, false));
	TestFalse(TEXT("co-op client stays running when the window loses focus"),
		ShouldPause(IsForeground(false, true, true), false, true, false, false));
	return true;
}
#endif
