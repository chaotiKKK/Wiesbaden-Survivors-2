#include "WS2WaveCadence.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WaveEntryTest, "WS2.Combat.WaveEntry.RimBeats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WaveEntryTest::RunTest(const FString& Parameters)
{
	using namespace WS2::WaveCadence;
	const FVector2D Extent(1900.0, 1500.0);
	const double Depth = 100.0;
	const double Lateral = 60.0;
	TestTrue(TEXT("North gate uses the near Y rim and its X offset"),
		EntrancePoint(Extent, 0, Depth, Lateral).Equals(FVector2D(1010.0, 100.0)));
	TestTrue(TEXT("East gate uses the far X rim and its Y offset"),
		EntrancePoint(Extent, 1, Depth, Lateral).Equals(FVector2D(1800.0, 810.0)));
	TestTrue(TEXT("South gate uses the far Y rim and its X offset"),
		EntrancePoint(Extent, 2, Depth, Lateral).Equals(FVector2D(1010.0, 1400.0)));
	TestTrue(TEXT("West gate uses the near X rim and its Y offset"),
		EntrancePoint(Extent, 3, Depth, Lateral).Equals(FVector2D(100.0, 810.0)));
	TestEqual(TEXT("Opening wave starts with a pair"), BeatSize(1, 0), 2);
	TestEqual(TEXT("Alternate beats on the opening wave use a trio"), BeatSize(1, 1), 3);
	TestEqual(TEXT("Final timed waves open with four"), BeatSize(19, 0), 4);
	TestEqual(TEXT("Final timed waves support up to five at an entry"), BeatSize(19, 1), 5);
	return true;
}
#endif
