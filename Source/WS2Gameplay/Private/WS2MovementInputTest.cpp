#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2MovementInput.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MovementInputTest, "WS2.Movement.BufferedEvadeAndLanInput",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MovementInputTest::RunTest(const FString& Parameters)
{
	FWS2EvadeInput Evade;
	Evade.Press(0.25f, 0.0);
	TestFalse(TEXT("early press cannot schedule another dodge"), Evade.IsPending());
	Evade.Press(0.12f, 1.0);
	TestFalse(TEXT("no early dodge before cooldown ends"), Evade.Consume(0.02f, 1.1, true));
	TestTrue(TEXT("mobile frame crossing the boundary still dodges"), Evade.Consume(0.f, 1.15, true));
	TestFalse(TEXT("one press only dodges once"), Evade.Consume(0.f, 1.16, true));
	Evade.Press(0.05f, 2.0);
	TestFalse(TEXT("overlay cancels pending input"), Evade.Consume(0.01f, 2.04, false));
	TestFalse(TEXT("closing overlay cannot resurrect a press"), Evade.Consume(0.f, 2.06, true));
	Evade.Press(0.01f, 3.0);
	TestFalse(TEXT("no stale press after long stall"), Evade.Consume(0.f, 4.0, true));
	Evade.Press(0.f, 5.0);
	TestTrue(TEXT("ready button fires on first step"), Evade.Consume(0.f, 5.0, true));

	FWS2AbilityInput Ability;
	Ability.Press(0.30f, 0.0);
	TestFalse(TEXT("ability press far before ready is not buffered"), Ability.IsPending());
	Ability.Press(0.14f, 1.0);
	TestFalse(TEXT("buffered ability does not fire before cooldown ends"), Ability.Consume(0.02f, 1.05, true));
	TestTrue(TEXT("buffered ability fires when ready"), Ability.Consume(0.f, 1.15, true));
	TestFalse(TEXT("one ability press fires once"), Ability.Consume(0.f, 1.16, true));
	Ability.Press(0.05f, 2.0);
	TestFalse(TEXT("overlay cancels buffered ability"), Ability.Consume(0.01f, 2.02, false));
	TestFalse(TEXT("closing overlay cannot resurrect ability press"), Ability.Consume(0.f, 2.03, true));
	Ability.Press(0.01f, 3.0);
	TestFalse(TEXT("no stale ability press after long stall"), Ability.Consume(0.f, 4.0, true));
	Ability.Press(0.f, 5.0);
	TestTrue(TEXT("ready ability fires on first step"), Ability.Consume(0.f, 5.0, true));

	for (int32 Hz : {30, 60, 120, 144})
	{
		FWS2MoveCadence Sender;
		const float Dt = 1.f / Hz;
		const FVector2D Forward(0.0, 1.0);
		TestFalse(TEXT("no idle traffic"), Sender.ShouldSend(FVector2D::ZeroVector, Dt));
		TestTrue(TEXT("start immediately"), Sender.ShouldSend(Forward, Dt));
		TestTrue(TEXT("next frame covers lost start"), Sender.ShouldSend(Forward, Dt));
		int32 Sends = 0;
		int32 SilentFrames = 0;
		for (int32 Index = 0; Index < Hz; ++Index)
		{
			if (Sender.ShouldSend(Forward, Dt))
			{
				++Sends;
				SilentFrames = 0;
			}
			else
			{
				++SilentFrames;
				TestTrue(TEXT("host stays supplied between refreshes"), SilentFrames * Dt <= 0.051f);
			}
		}
		TestTrue(TEXT("constant movement sends at most 20 refreshes per second"), Sends <= 20);
		TestTrue(TEXT("instant reversal"), Sender.ShouldSend(-Forward, Dt));
		TestTrue(TEXT("instant stop"), Sender.ShouldSend(FVector2D::ZeroVector, Dt));
		TestTrue(TEXT("next frame covers lost stop"), Sender.ShouldSend(FVector2D::ZeroVector, Dt));
		TestFalse(TEXT("stopped player stays quiet"), Sender.ShouldSend(FVector2D::ZeroVector, 0.5f));
	}
	return true;
}
#endif
