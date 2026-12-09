#if WITH_DEV_AUTOMATION_TESTS

#include "WS2FootstepCadence.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2FootstepCadenceTest, "WS2.Audio.FootstepCadence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2FootstepCadenceTest::RunTest(const FString& Parameters)
{
	FWS2FootstepCadence Cadence;
	TestFalse(TEXT("Half a stride is silent"), Cadence.Advance(70.f, 1.0, 0.16f, true));
	TestTrue(TEXT("Movement after a direction change completes one stride"), Cadence.Advance(70.f, 1.16, 0.16f, true));
	TestFalse(TEXT("No duplicate after the stride"), Cadence.Advance(1.f, 1.17, 0.01f, true));

	Cadence.Advance(100.f, 2.0, 0.10f, true);
	TestFalse(TEXT("Blocked movement is silent"), Cadence.Advance(0.f, 2.1, 0.1f, true));
	TestFalse(TEXT("Unblocking starts a fresh stride"), Cadence.Advance(50.f, 2.2, 0.1f, true));

	Cadence.Advance(80.f, 3.0, 0.1f, true);
	TestFalse(TEXT("Evading is silent"), Cadence.Advance(50.f, 3.1, 0.1f, false));
	TestFalse(TEXT("After evade the next stride starts fresh"), Cadence.Advance(50.f, 3.2, 0.1f, true));

	Cadence.Advance(80.f, 4.0, 0.1f, true);
	TestFalse(TEXT("An abnormally long frame does not create a burst"), Cadence.Advance(500.f, 4.5, 0.5f, true));
	TestFalse(TEXT("Movement after a long frame starts fresh"), Cadence.Advance(50.f, 4.6, 0.1f, true));

	Cadence.Advance(80.f, 5.0, 0.1f, true);
	TestFalse(TEXT("A stop between calls resets the previous distance"), Cadence.Advance(70.f, 5.5, 0.1f, true));
	TestFalse(TEXT("Shop or downed state is silent"), Cadence.Advance(200.f, 5.6, 0.1f, false));
	return true;
}

#endif
