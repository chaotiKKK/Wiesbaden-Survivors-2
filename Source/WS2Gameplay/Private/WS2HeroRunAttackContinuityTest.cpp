#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponVisualProfile.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2HeroRunAttackContinuityTest, "WS2.Combat.HeroAnimation.RunDuringAttack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2HeroRunAttackContinuityTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
	AWS2PlayerPawn* Control = World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
	if (!TestNotNull(TEXT("hero pawn"), Pawn) || !TestNotNull(TEXT("control pawn"), Control))
	{
		World->DestroyWorld(false);
		return false;
	}
	Pawn->HeroId = TEXT("sylvia");
	Pawn->BuildHeroRig();
	Control->HeroId = TEXT("sylvia");
	Control->BuildHeroRig();
	USkeletalMeshComponent* Rig = Pawn->HeroRig;
	USkeletalMeshComponent* ControlRig = Control->HeroRig;
	if (!TestNotNull(TEXT("real Sylvia rig"), Rig->GetSkeletalMeshAsset()) ||
		!TestNotNull(TEXT("real control rig"), ControlRig->GetSkeletalMeshAsset()))
	{
		World->DestroyWorld(false);
		return false;
	}
	Rig->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	ControlRig->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	TArray<FVector> Start;
	double LargestChange = 0.0;
	double LargestAttackDifference = 0.0;
	for (int32 Frame = 0; Frame < 15; ++Frame)
	{
		// A held attack pose isolates the running track: if the attack replaces
		// locomotion, every bone remains frozen despite continued movement.
		Pawn->UpdateHeroRig(FVector2D(1.f, 0.f), WS2WeaponVisual::FAttackPose{}, true, false, true, 0.5f, 0.04f);
		Control->UpdateHeroRig(FVector2D(1.f, 0.f), WS2WeaponVisual::FAttackPose{}, true, false, false, 0.f, 0.04f);
		Rig->TickAnimation(0.04f, false);
		ControlRig->TickAnimation(0.04f, false);
		Rig->RefreshBoneTransforms();
		ControlRig->RefreshBoneTransforms();
		if (Frame == 5)
		{
			for (int32 Bone = 0; Bone < Rig->GetNumBones(); ++Bone)
			{
				Start.Add(Rig->GetBoneTransform(Bone).GetLocation());
			}
		}
		else if (Frame > 5)
		{
			for (int32 Bone = 0; Bone < Start.Num(); ++Bone)
			{
				LargestChange = FMath::Max(LargestChange,
					FVector::Dist(Start[Bone], Rig->GetBoneTransform(Bone).GetLocation()));
				LargestAttackDifference = FMath::Max(LargestAttackDifference,
					FVector::Dist(ControlRig->GetBoneTransform(Bone).GetLocation(), Rig->GetBoneTransform(Bone).GetLocation()));
			}
		}
	}
	TestTrue(TEXT("the real skeleton keeps moving during a held attack"), LargestChange > 0.05);
	TestTrue(TEXT("the attack changes the running pose independently of the control pawn"), LargestAttackDifference > 0.05);
	World->DestroyWorld(false);
	return true;
}

#endif
