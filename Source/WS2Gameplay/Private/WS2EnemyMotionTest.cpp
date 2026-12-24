#if WITH_DEV_AUTOMATION_TESTS

#include "Components/InstancedStaticMeshComponent.h"
#include "Misc/AutomationTest.h"
#include "WS2Crowd.h"
#include "WS2GroundBars.h"
#include "WS2SnapshotMotion.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2EnemyMotionTest, "WS2.Combat.EnemyMotion.PoseContinuity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2EnemyMotionTest::RunTest(const FString& Parameters)
{
	using namespace WS2SnapshotMotion;
	const FPose Confirmed{FVector(32.0, -18.0, 0.0), 9.0};
	const FPose Visible{FVector(8.0, -6.0, 0.0), 351.0};
	const FPose Midway = Interpolate(EnemyBlendOrigin(Confirmed, &Visible), Confirmed, 0.5);
	TestTrue(TEXT("Ordinary movement continues from the currently displayed position"),
		Midway.Position.Equals(FVector(20.0, -12.0, 0.0)));
	TestTrue(TEXT("Turning through 360 follows the short arc"),
		FMath::IsNearlyZero(Midway.Heading));

	const FPose Appeared = EnemyBlendOrigin(Confirmed, nullptr);
	TestTrue(TEXT("A life without a predecessor starts at its confirmed pose"),
		Appeared.Position.Equals(Confirmed.Position) && FMath::IsNearlyEqual(Appeared.Heading, Confirmed.Heading));

	const FPose Distant{FVector(500.0, -280.0, 0.0), 80.0};
	const FPose Repositioned = EnemyBlendOrigin(Confirmed, &Distant);
	TestTrue(TEXT("A large reposition does not drag the model through the arena"),
		Repositioned.Position.Equals(Confirmed.Position) && FMath::IsNearlyEqual(Repositioned.Heading, Confirmed.Heading));

	const double Duration = BlendDuration(6.0, 6.4, 10.0, 10.4);
	const FPose Settled = Interpolate(Visible, Confirmed, Progress(0.12, Duration));
	TestTrue(TEXT("Late packets cannot make an enemy extrapolate past its latest position"),
		Settled.Position.Equals(Confirmed.Position) && FMath::IsNearlyEqual(Settled.Heading, Confirmed.Heading));
	TestTrue(TEXT("An ordinary packet leaves one render frame beyond the snapshot interval"),
		FMath::IsNearlyEqual(BlendDuration(2.0, 2.05, 5.0, 5.04), 0.05 + 1.0 / 60.0));
	TestTrue(TEXT("A delayed packet continues past the former fifty-millisecond stop"),
		Progress(0.055, BlendDuration(2.0, 2.05, 5.0, 5.08)) < 0.75);
	TestTrue(TEXT("A WLAN packet following a 65 ms source step still has motion at 72 ms"),
		Progress(0.072, BlendDuration(2.0, 2.065, 5.0, 5.062)) < 1.0);
	TestTrue(TEXT("A lost packet cannot leave an enemy trailing for several ticks"),
		FMath::IsNearlyEqual(BlendDuration(2.0, 2.25, 5.0, 5.25), 0.10));
	TestTrue(TEXT("Locally displayed teammate stays at the previous rendered position as a packet arrives"),
		PawnBlendOrigin(Confirmed.Position, Visible.Position).Equals(Visible.Position));
	TestTrue(TEXT("A teammate teleport snaps directly to the new location"),
		PawnBlendOrigin(Confirmed.Position, Distant.Position).Equals(Confirmed.Position));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CrowdLayerTest, "WS2.Combat.EnemyMotion.InstanceLayers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CrowdLayerTest::RunTest(const FString& Parameters)
{
	UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>();
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetWorldLocation(FVector(100.0, -50.0, 10.0));
	TMap<UInstancedStaticMeshComponent*, TArray<FTransform>> Layers;
	TArray<FTransform>& Staged = Layers.Add(Mesh);
	for (const bool bWorldSpace : {false, true})
	{
		int32 Frame = 0;
		for (const int32 Count : {12, 12, 3, 17, 1, 0, 0, 2, 0})
		{
			++Frame;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Staged.Emplace(FVector(Index * 13.0, Frame * 5.0, 1.0));
			}
			AWS2Crowd::FlushInstanceLayers(Layers, bWorldSpace);
			TestTrue(TEXT("Staging is consumed even when a layer vanishes"), Staged.IsEmpty());
			TestEqual(TEXT("Instance count follows spawn and retirement"), Mesh->GetInstanceCount(), Count);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				FTransform Shown;
				TestTrue(TEXT("Indices preserve submission order and coordinate space"),
					Mesh->GetInstanceTransform(Index, Shown, bWorldSpace)
					&& Shown.GetLocation().Equals(FVector(Index * 13.0, Frame * 5.0, 1.0), 0.001));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2GroundLayerFlushTest, "WS2.Combat.EnemyMotion.GroundLayerFlush",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2GroundLayerFlushTest::RunTest(const FString& Parameters)
{
	UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>();
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetWorldLocation(FVector(100.0, -50.0, 10.0));
	for (const bool bWorldSpace : {false, true})
	{
		int32 Frame = 0;
		for (const int32 Count : {9, 9, 2, 14, 1, 0, 0, 3, 0})
		{
			++Frame;
			TArray<FTransform> Transforms;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Transforms.Emplace(FVector(Index * 17.0, Frame * 3.0, 2.0));
			}
			WS2GroundBars::FlushMesh(Mesh, Transforms, bWorldSpace);
			TestEqual(TEXT("Ground layer count follows spawn and retirement"), Mesh->GetInstanceCount(), Count);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				FTransform Shown;
				TestTrue(TEXT("In-place ground flush keeps submission order and transforms"),
					Mesh->GetInstanceTransform(Index, Shown, bWorldSpace)
					&& Shown.GetLocation().Equals(FVector(Index * 17.0, Frame * 3.0, 2.0), 0.001));
			}
		}
	}
	return true;
}

#endif
