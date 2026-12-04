#include "WS2EnemyNavigation.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossNavigationTest, "WS2.Navigation.BossClearance.BodyRadius",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossNavigationTest::RunTest(const FString& Parameters)
{
	const FVector2D Extent(1000, 840);
	const FBox2D Cover[] = {
		FBox2D(FVector2D(490, 233), FVector2D(510, 366)),
		FBox2D(FVector2D(490, 474), FVector2D(510, 607))
	};
	const FVector2D Start(245, 420);
	const FVector2D Targets[] = { FVector2D(760, 420), FVector2D(760, 92) };
	constexpr float BossRadius = 60.f;
	constexpr double StepLength = 6.0;
	FWS2EnemyNavigation Navigation;
	Navigation.Update(Extent, Cover, Targets, 0.f, BossRadius);

	const FVector2D WalkerStep = Navigation.Step(Start, 0, 15.f, StepLength);
	TestTrue(TEXT("A walker can take the shortcut through the opening"), WalkerStep.Equals(FVector2D(6.0, 0.0), 0.01));

	for (int32 TargetIndex = 0; TargetIndex < UE_ARRAY_COUNT(Targets); ++TargetIndex)
	{
		FVector2D Position = Start;
		const FVector2D Target = Targets[TargetIndex];
		bool bTookLongWay = false;
		bool bHitCover = false;
		double BestDistance = FVector2D::Distance(Start, Target);
		for (int32 StepIndex = 0; StepIndex < 285; ++StepIndex)
		{
			Position += Navigation.Step(Position, TargetIndex, BossRadius, StepLength);
			BestDistance = FMath::Min(BestDistance, FVector2D::Distance(Position, Target));
			if (FMath::Abs(Position.X - 500.0) < 10.0)
			{
				bTookLongWay |= Position.Y <= 173.0 || Position.Y >= 667.0;
			}
			for (const FBox2D& Block : Cover)
			{
				const FVector2D Margin(BossRadius - 0.02, BossRadius - 0.02);
				const FBox2D Interior(Block.Min - Margin, Block.Max + Margin);
				bHitCover |= Interior.IsInside(Position);
			}
		}

		TestTrue(TEXT("The boss takes the broad route around the cover"), bTookLongWay);
		TestFalse(TEXT("The boss body stays outside the cover"), bHitCover);
		TestTrue(TEXT("The boss reaches attack distance even when the pawn hugs the border"), BestDistance < 65.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossAisleApproachTest, "WS2.Navigation.BossClearance.AisleMouth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossAisleApproachTest::RunTest(const FString& Parameters)
{
	const FVector2D Extent(1000, 840);
	const FBox2D Cover[] = {
		FBox2D(FVector2D(410, 300), FVector2D(710, 385)),
		FBox2D(FVector2D(410, 455), FVector2D(710, 560))
	};
	const FVector2D Targets[] = { FVector2D(665, 420) };
	const FVector2D Target = Targets[0];
	constexpr float BossRadius = 46.f;
	constexpr double StepLength = 6.0;
	constexpr int32 StepBudget = 26;
	const FVector2D Clearance(BossRadius - 0.02, BossRadius - 0.02);

	FWS2EnemyNavigation Navigation;
	Navigation.Update(Extent, Cover, Targets, 0.f, BossRadius);

	// The pawn fits in the 70 cm aisle. The east entrance is nearer to the pawn,
	// but the boss starts west of the blockers and can reach that mouth cheaply.
	FVector2D Position(350, 540);
	bool bEnteredCover = false;
	for (int32 StepIndex = 0; StepIndex < StepBudget; ++StepIndex)
	{
		const FVector2D Previous = Position;
		Position += Navigation.Step(Position, 0, BossRadius, StepLength);
		for (const FBox2D& Block : Cover)
		{
			const FBox2D Forbidden(Block.Min - Clearance, Block.Max + Clearance);
			bEnteredCover |= Forbidden.IsInside(Position) || Forbidden.IsInside((Previous + Position) * 0.5);
		}
	}

	TestFalse(TEXT("The boss stays clear of both aisle blockers"), bEnteredCover);
	TestTrue(TEXT("The boss reaches the visible west mouth within 156 cm of travel"),
		Position.X <= 364.0 && FMath::Abs(Position.Y - Target.Y) <= 20.0 &&
		FVector2D::Distance(Position, Target) <= 330.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossMovingWallGapTest, "WS2.Navigation.BossClearance.MovingWallGap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossMovingWallGapTest::RunTest(const FString& Parameters)
{
	const FVector2D Extent(1700, 1400);
	const FBox2D RecordedWalls[] = {
		FBox2D(FVector2D(675, 587), FVector2D(925, 633)),
		FBox2D(FVector2D(725, 767), FVector2D(975, 813))
	};
	// With the tower's radius, the passable band is y=693..707 and lies between the grid rows.
	const FVector2D RecordedStart(845.308, 707);
	constexpr float BossRadius = 60.f;
	constexpr double StepLength = 6.0;
	constexpr double ApproachDistance = 65.0;
	constexpr int32 StepBudget = 190;
	const FVector2D Margin(BossRadius - 0.02, BossRadius - 0.02);

	for (const FVector2D Offset : {FVector2D::ZeroVector, FVector2D(13, 4)})
	{
		const FBox2D Walls[] = {
			FBox2D(RecordedWalls[0].Min + Offset, RecordedWalls[0].Max + Offset),
			FBox2D(RecordedWalls[1].Min + Offset, RecordedWalls[1].Max + Offset)
		};
		const FVector2D Targets[] = { FVector2D(320, 415) + Offset, FVector2D(1425, 982.263) + Offset };
		const FString Label = Offset.IsZero() ? TEXT("Marktturm gap") : TEXT("Marktturm gap translated off the original grid alignment");
		FWS2EnemyNavigation Navigation;
		Navigation.Update(Extent, Walls, Targets, 0.f, BossRadius);

		FVector2D Position = RecordedStart + Offset;
		bool bEnteredCover = false;
		double Distance = FVector2D::Distance(Position, Targets[0]);
		for (int32 StepIndex = 0; StepIndex < StepBudget && Distance > ApproachDistance; ++StepIndex)
		{
			const FVector2D Previous = Position;
			bool bDirect = true;
			Position += Navigation.Step(Position, 0, BossRadius, StepLength, &bDirect);
			if (StepIndex == 0)
			{
				TestFalse(Label + TEXT(" starts with the direct route blocked"), bDirect);
			}
			for (const FBox2D& Wall : Walls)
			{
				const FBox2D Forbidden(Wall.Min - Margin, Wall.Max + Margin);
				bEnteredCover |= Forbidden.IsInside(Position) || Forbidden.IsInside((Previous + Position) * 0.5);
			}
			Distance = FVector2D::Distance(Position, Targets[0]);
		}

		TestFalse(Label + TEXT(" keeps full body clearance while escaping"), bEnteredCover);
		TestTrue(Label + TEXT(" reaches the south-west player"), Distance <= ApproachDistance);
	}
	return true;
}

#endif
