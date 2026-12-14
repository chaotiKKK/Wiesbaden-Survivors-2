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
	return true;
}
#endif
