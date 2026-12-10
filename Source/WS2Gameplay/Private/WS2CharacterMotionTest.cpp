#if WITH_DEV_AUTOMATION_TESTS

#include "WS2CharacterMotion.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CharacterMotionTest, "WS2.Combat.CharacterMotion.Feel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CharacterMotionTest::RunTest(const FString& Parameters)
{
	using namespace WS2CharacterMotion;

	TestTrue(TEXT("The moving atlas rate follows the base stride"),
		FMath::IsNearlyEqual(RunPlayRate(BaseMoveSpeed), BaseRunPlayRate, 0.001f));
	const float CyclesPerSecond = RunPlayRate(BaseMoveSpeed) / RunCycleSeconds;
	const float Stride = BaseMoveSpeed / (2.f * CyclesPerSecond);
	TestTrue(TEXT("The rendered stride matches the 140 cm footstep cadence"), Stride >= 135.f && Stride <= 145.f);
	TestTrue(TEXT("A haste buff speeds the cycle up"),
		RunPlayRate(BaseMoveSpeed * 1.5f) > RunPlayRate(BaseMoveSpeed));
	TestTrue(TEXT("A slow keeps the cycle readable"),
		RunPlayRate(BaseMoveSpeed * 0.2f) >= BaseRunPlayRate * MinRunPlayRate - 0.001f);
	TestTrue(TEXT("An extreme slow cannot freeze the legs"),
		RunPlayRate(1.f) > 0.5f);
	TestTrue(TEXT("An extreme haste cannot turn the run into a blur"),
		RunPlayRate(5000.f) <= BaseRunPlayRate * MaxRunPlayRate + 0.001f);
	TestTrue(TEXT("Standing uses the idle breathing rate"),
		FMath::IsNearlyEqual(GaitPlayRate(false, BaseMoveSpeed), BaseIdlePlayRate));

	const float QuarterTurn = AdvancePhase(0.f, BaseRunPlayRate, RunCycleSeconds * 0.25f / BaseRunPlayRate);
	TestTrue(TEXT("Phase advances in authored cycles"), FMath::IsNearlyEqual(QuarterTurn, 0.25f, 0.001f));
	TestTrue(TEXT("Phase wraps after a full cycle"),
		AdvancePhase(0.95f, BaseRunPlayRate, RunCycleSeconds * 0.1f / BaseRunPlayRate) < 0.1f);
	TestTrue(TEXT("A zero frame keeps the phase"), FMath::IsNearlyEqual(AdvancePhase(0.4f, 2.f, 0.f), 0.4f));

	TestTrue(TEXT("The footfall starts at contact"), FMath::IsNearlyZero(FootfallLift(0.f)));
	TestTrue(TEXT("The passing pose lifts the body"), FMath::IsNearlyEqual(FootfallLift(0.25f), 1.f));
	TestTrue(TEXT("The second contact is low again"), FMath::IsNearlyZero(FootfallLift(0.5f)));

	TestTrue(TEXT("No turn has no bank"), FMath::IsNearlyZero(TurnRoll(0.f)));
	TestTrue(TEXT("A hard right turn banks right"), TurnRoll(360.f) > 0.f);
	TestTrue(TEXT("The bank is bounded"), FMath::IsNearlyEqual(TurnRoll(1000.f), 6.f));
	TestTrue(TEXT("A hard left turn banks left"), FMath::IsNearlyEqual(TurnRoll(-1000.f), -6.f));

	TestTrue(TEXT("Acceleration leans forward"), AccelerationPitch(1000.f) < 0.f);
	TestTrue(TEXT("Braking leans back"), AccelerationPitch(-1000.f) > 0.f);
	TestTrue(TEXT("The acceleration lean is bounded"), FMath::IsNearlyEqual(AccelerationPitch(10000.f), -4.f));

	TestTrue(TEXT("The stop dip starts at zero"), FMath::IsNearlyZero(StopDip(0.f)));
	TestTrue(TEXT("The stop dip peaks in the window"), StopDip(0.12f) > 0.9f);
	TestTrue(TEXT("The stop dip ends at zero"), FMath::IsNearlyZero(StopDip(0.24f)));
	TestTrue(TEXT("A negative age has no dip"), FMath::IsNearlyZero(StopDip(-0.1f)));

	const float DashIn = EvadeBlend(0.f, true, 22.f, 7.f, 0.12f);
	TestTrue(TEXT("The dash pose arrives inside the dash"), DashIn > 0.9f);
	const float DashOut = EvadeBlend(1.f, false, 22.f, 7.f, 0.30f);
	TestTrue(TEXT("The recovery releases slower than the entry"), DashOut > 0.05f && DashOut < 0.25f);
	TestTrue(TEXT("The release is slower than a symmetric fade at the same time"),
		EvadeBlend(1.f, false, 22.f, 7.f, 0.12f) > EvadeBlend(1.f, false, 22.f, 22.f, 0.12f));
	TestTrue(TEXT("A forward dodge leans forward"), EvadeLeanPitch(1.f, 1.f) < 0.f);
	TestTrue(TEXT("A backward dodge leans back"), EvadeLeanPitch(1.f, -1.f) > 0.f);
	TestTrue(TEXT("The dodge lean is bounded"), FMath::IsNearlyEqual(EvadeLeanPitch(1.f, 2.f), -12.f));
	TestTrue(TEXT("The dodge roll is bounded"), FMath::IsNearlyEqual(EvadeLeanRoll(1.f, 2.f), 7.f));

	TestTrue(TEXT("The idle sway stays periodic"), FMath::IsNearlyEqual(IdleSway(1.f / 0.22f, 0.f), 0.f, 0.05f));

	TestTrue(TEXT("Faster enemies cycle faster"), EnemyGaitPlayRate(200.f) > EnemyGaitPlayRate(50.f));
	TestTrue(TEXT("The enemy cycle stays bounded"), EnemyGaitPlayRate(10000.f) <= 2.1f);
	TestTrue(TEXT("A standing enemy has no speed scale"), FMath::IsNearlyZero(EnemySpeedScale(0.f)));
	TestTrue(TEXT("The enemy speed scale is bounded"), FMath::IsNearlyEqual(EnemySpeedScale(1000.f), 1.f));
	TestTrue(TEXT("A moving enemy bobs"), FMath::Abs(EnemyBob(0.125f, 1.f)) > 1.f);
	TestTrue(TEXT("The enemy bob is bounded"), FMath::Abs(EnemyBob(0.125f, 5.f)) <= 2.4f);
	TestTrue(TEXT("The enemy roll is bounded"), FMath::Abs(EnemyRoll(0.25f, 5.f)) <= 1.8f);
	TestTrue(TEXT("Enemy forward lean is bounded"), FMath::IsNearlyEqual(EnemyLeanPitch(5.f), -5.f));

	TestTrue(TEXT("A spawn starts small"), FMath::IsNearlyZero(SpawnEase(0.f)));
	TestTrue(TEXT("A spawn is full size after the window"), FMath::IsNearlyEqual(SpawnEase(0.25f), 1.f));
	TestTrue(TEXT("The spawn ease never overshoots"), FMath::IsNearlyEqual(SpawnEase(1.f), 1.f));
	return true;
}

#endif
