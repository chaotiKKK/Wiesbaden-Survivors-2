#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WS2WeaponCadence.h"
#include "WS2WeaponVisualProfile.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WeaponCadenceTest, "WS2.Combat.WeaponCadence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WeaponCadenceTest::RunTest(const FString&)
{
	using namespace WS2WeaponCadence;
	float Idle = 0.1f;
	for (int32 Frame = 0; Frame < 180; ++Frame) Idle = Advance(Idle, 1.f / 60.f);
	TestEqual(TEXT("Standing out of range never banks a second shot"), AfterShot(Idle, 0.17f), 0.17f);
	TestEqual(TEXT("A stalled frame cannot queue catch-up shots"), AfterShot(Advance(0.01f, 0.4f), 0.17f), 0.17f);

	constexpr float Draw = WS2WeaponVisual::DartWindupSeconds;
	TestEqual(TEXT("From rest the full dart draw is visible"), Windup(Idle, Draw), Draw);
	for (const int32 Hz : {30, 60, 120})
	{
		const float Dt = 1.f / Hz;
		for (const float Interval : {0.17f, 0.18f, 0.19f, 0.20f})
		{
			float Remaining = Draw;
			bool bPreparing = true;
			int32 Shots = 0;
			for (int32 Frame = 1; Frame <= 3 * Hz && Shots < 12; ++Frame)
			{
				Remaining = Advance(Remaining, Dt);
				if (!bPreparing && Remaining <= Draw)
				{
					Remaining = Windup(Remaining, Draw);
					bPreparing = true;
				}
				else if (bPreparing && Remaining <= 0.f)
				{
					const float Drift = Frame * Dt - (Draw + Shots * Interval);
					TestTrue(TEXT("Dart contact stays within one frame of its scheduled time"),
						Drift > -0.0001f && Drift <= Dt + 0.0001f);
					++Shots;
					bPreparing = false;
					Remaining = AfterShot(Remaining, Interval);
				}
			}
			TestEqual(TEXT("Every dart in the magazine is released"), Shots, 12);
		}
	}
	return true;
}

#endif
