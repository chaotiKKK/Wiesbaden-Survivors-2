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
	TestEqual(TEXT("Opening wave starts with a group of four"), BeatSize(1, 0), 4);
	TestEqual(TEXT("Alternate beats on the opening wave use five"), BeatSize(1, 1), 5);
	TestEqual(TEXT("Final timed waves open with four"), BeatSize(19, 0), 4);
	TestEqual(TEXT("Final timed waves support up to five at an entry"), BeatSize(19, 1), 5);
	TestEqual(TEXT("Empty queues have no scheduled time"), ScheduledSpawnTime(0, 0, 20.f, 1), 0.f);
	TestEqual(TEXT("Zero-length waves have no scheduled time"), ScheduledSpawnTime(0, 26, 0.f, 1), 0.f);
	TestTrue(TEXT("Opening arrival happens about one second in"),
		FMath::IsNearlyEqual(ScheduledSpawnTime(0, 26, 20.f, 1), 1.f));
	const float Final = ScheduledSpawnTime(25, 26, 20.f, 1);
	TestTrue(TEXT("Final arrival sustains pressure but leaves time for its warning"), Final >= 18.f && Final <= 19.36f);
	TArray<int32> Queue = {12, 14, 14, 20, 33, 40};
	const int32 Released[] = {0, 3};
	RemoveReleasedFromQueue(Queue, Released);
	TestTrue(TEXT("release leaves blocked entries and later entries in order, even with repeated enemy types"),
		Queue == TArray<int32>{14, 14, 33, 40});
	for (const float Duration : {1.f, 20.f, 45.f})
	{
		for (const int32 Wave : {1, 8, 19})
		{
			for (const int32 Count : {1, 2, 26, 120})
			{
				float Previous = 0.f;
				for (int32 Ordinal = 0; Ordinal < Count; ++Ordinal)
				{
					const float Time = ScheduledSpawnTime(Ordinal, Count, Duration, Wave);
					if (Time < Previous || Time < 0.f || Time > Duration)
					{
						AddError(FString::Printf(TEXT("Unordered or out-of-bounds spawn: wave=%d count=%d ordinal=%d"), Wave, Count, Ordinal));
						return false;
					}
					Previous = Time;
				}
			}
		}
	}
	return true;
}
#endif
