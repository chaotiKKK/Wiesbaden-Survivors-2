#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "WS2CharacterMotion.h"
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

	// The shipped Meshy rigs face local +Y. Rendering them with the raw movement
	// yaw turned the whole run sideways; the rendered forward must match facing.
	Pawn->UpdateHeroRig(FVector2D(0.f, 1.f), WS2WeaponVisual::FAttackPose{}, true, false, false, 0.f, 0.04f);
	const FReferenceSkeleton& Ref = Rig->GetSkeletalMeshAsset()->GetRefSkeleton();
	const int32 Foot = Ref.FindBoneIndex(FName(TEXT("RightFoot"))) != INDEX_NONE
		? Ref.FindBoneIndex(FName(TEXT("RightFoot"))) : Ref.FindBoneIndex(FName(TEXT("foot_r")));
	const int32 Toe = Ref.FindBoneIndex(FName(TEXT("RightToeBase"))) != INDEX_NONE
		? Ref.FindBoneIndex(FName(TEXT("RightToeBase"))) : Ref.FindBoneIndex(FName(TEXT("ball_r")));
	if (TestTrue(TEXT("rig exposes a foot and toe reference"), Foot != INDEX_NONE && Toe != INDEX_NONE))
	{
		const FVector FootPosition = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Foot).GetLocation();
		const FVector ToePosition = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Toe).GetLocation();
		const FVector LocalForward = (ToePosition - FootPosition).GetSafeNormal2D();
		const FVector WorldForward = Rig->GetComponentTransform().TransformVectorNoScale(LocalForward).GetSafeNormal2D();
		TestTrue(TEXT("rendered rig forward follows the movement facing"),
			WorldForward.Equals(FVector(0.0, 1.0, 0.0), 0.01));
		TestTrue(TEXT("rig forward offset matches the shipped mesh orientation"),
			FMath::Abs(Pawn->HeroRigForwardYaw) > 45.f);
	}

	// The firearm origin must not ride on the cosmetic lean. Pose the same
	// skeleton twice: once leaned, once neutral. The visible rig moves, the
	// authoritative grip and head origins stay put.
	Pawn->VisualSpeed = WS2CharacterMotion::BaseMoveSpeed;
	Pawn->VisualBob = 1.4f;
	Pawn->VisualSway = 0.7f;
	Pawn->VisualLeanPitch = -8.f;
	Pawn->VisualLeanRoll = 5.f;
	Pawn->UpdateHeroRig(FVector2D(1.f, 0.f), WS2WeaponVisual::FAttackPose{}, true, false, false, 0.f, 0.f);
	Rig->TickAnimation(0.f, false);
	Rig->RefreshBoneTransforms();
	const FTransform LeanedPose = Rig->GetRelativeTransform();
	const FVector LeanedEye = Pawn->GetEyeBeamOrigin(FVector2D(1.f, 0.f));
	const FVector LeanedEmitter = Pawn->GetWeaponEmitterWorld(TEXT("dart"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Brass);

	Pawn->VisualSpeed = WS2CharacterMotion::BaseMoveSpeed;
	Pawn->VisualBob = 0.f;
	Pawn->VisualSway = 0.f;
	Pawn->VisualLeanPitch = 0.f;
	Pawn->VisualLeanRoll = 0.f;
	Pawn->UpdateHeroRig(FVector2D(1.f, 0.f), WS2WeaponVisual::FAttackPose{}, true, false, false, 0.f, 0.f);
	Rig->TickAnimation(0.f, false);
	Rig->RefreshBoneTransforms();
	const FTransform NeutralPose = Rig->GetRelativeTransform();
	TestFalse(TEXT("the cosmetic pose actually leans"), LeanedPose.Equals(NeutralPose, 0.01f));
	TestTrue(TEXT("the eye beam ignores the cosmetic lean"),
		LeanedEye.Equals(Pawn->GetEyeBeamOrigin(FVector2D(1.f, 0.f)), 0.01f));
	TestTrue(TEXT("the weapon emitter ignores the cosmetic lean"),
		LeanedEmitter.Equals(Pawn->GetWeaponEmitterWorld(TEXT("dart"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Brass), 0.01f));

	// Body turning is visual; changing it must not drag the aim-oriented
	// authoritative projectile origin away from the unchanged aim.
	Pawn->AimDir = FVector2D(1.f, 0.f);
	Pawn->WeaponFireView.FiredAt = -1.f;
	Pawn->BodyFacingYaw = 0.f;
	Pawn->UpdateBodyPresentation(0.f, false, false);
	const FVector ForwardEmitter = Pawn->GetWeaponEmitterWorld(TEXT("dart"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Brass);
	Pawn->BodyFacingYaw = 90.f;
	Pawn->UpdateBodyPresentation(0.f, false, false);
	TestTrue(TEXT("body turn leaves the aim-oriented projectile origin unchanged"),
		ForwardEmitter.Equals(Pawn->GetWeaponEmitterWorld(TEXT("dart"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Brass), 0.01f));

	Pawn->ApplyHeroStats(TEXT("sylvia"));
	const FName ReserveName(TEXT("CarriedWeapon1"));
	TestNotNull(TEXT("buy a secondary weapon"), Pawn->AddOrUpgradeWeapon(TEXT("shotgun"), 0));
	Pawn->UpdateWeaponPresentation();
	UStaticMeshComponent* Reserve = FindObjectFast<UStaticMeshComponent>(Pawn, ReserveName);
	if (TestNotNull(TEXT("secondary has a physical carry mount"), Reserve))
	{
		TestTrue(TEXT("secondary is visible while the primary is in hand"),
			!Reserve->bHiddenInGame && Reserve->GetStaticMesh() != nullptr);
		const UStaticMesh* SecondaryMesh = Reserve->GetStaticMesh();
		const FVector BeforeMove = Reserve->GetComponentLocation();
		const FVector Translation(25.f, 18.f, 0.f);
		Pawn->SetActorLocation(Pawn->GetActorLocation() + Translation);
		Pawn->UpdateWeaponPresentation();
		TestTrue(TEXT("the carry mount follows the moving pawn"),
			Reserve->GetComponentLocation().Equals(BeforeMove + Translation, 0.05));
		Pawn->PlayWeaponAttack(TEXT("shotgun"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Scatter);
		Pawn->UpdateWeaponPresentation();
		const UStaticMesh* FiredMesh = Pawn->HeldWeapon->GetStaticMesh();
		TestTrue(TEXT("firing replaces exactly the secondary slot without a duplicate"),
			Reserve->bHiddenInGame && FiredMesh == SecondaryMesh);
		const auto* PrimaryMount = FindObjectFast<UStaticMeshComponent>(Pawn, FName(TEXT("CarriedWeapon0")));
		TestTrue(TEXT("the primary stays visible while the secondary is active"),
			PrimaryMount && !PrimaryMount->bHiddenInGame && PrimaryMount->GetStaticMesh());
		TestTrue(TEXT("recycle the last presented secondary"), Pawn->RecycleSecondaryWeapon(1));
		TestTrue(TEXT("recycled slot no longer retains the old weapon's facing"),
			Pawn->CarriedWeaponFacings.IsValidIndex(1) && Pawn->CarriedWeaponFacings[1].WeaponId.IsNone()
			&& Pawn->CarriedWeaponFacings[1].Direction.IsNearlyZero());
		Pawn->UpdateWeaponPresentation();
		const UStaticMesh* ReequippedMesh = Pawn->HeldWeapon->GetStaticMesh();
		TestTrue(TEXT("recycled weapon leaves the mount and the hand"),
			Reserve->bHiddenInGame && Pawn->GetPresentedWeaponId() == TEXT("dart") &&
			ReequippedMesh && ReequippedMesh != SecondaryMesh);
	}
	// Six separate slots remain visible, even when IDs happen to match.
	Pawn->CarriedWeaponIds.Init(FName(TEXT("shotgun")), 6);
	Pawn->PlayWeaponAttack(TEXT("shotgun"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Scatter, 2);
	Pawn->UpdateWeaponPresentation();
	TArray<FVector> RingPositions;
	for (int32 Slot = 0; Slot < 6; ++Slot)
	{
		const FName Name(*FString::Printf(TEXT("CarriedWeapon%d"), Slot));
		const UStaticMeshComponent* Carry = FindObjectFast<UStaticMeshComponent>(Pawn, Name);
		if (!TestNotNull(TEXT("ring component exists"), Carry)) continue;
		TestEqual(TEXT("only the active slot is replaced by the firing mesh"), Carry->bHiddenInGame, Slot == 2);
		RingPositions.Add(Slot == 2 ? Pawn->HeldWeapon->GetComponentLocation() : Carry->GetComponentLocation());
	}
	TestEqual(TEXT("all six slots have a visible position"), RingPositions.Num(), 6);
	for (int32 A = 0; A < RingPositions.Num(); ++A)
	{
		for (int32 B = A + 1; B < RingPositions.Num(); ++B)
		{
			TestTrue(TEXT("weapon slots remain separated"), FVector::Dist2D(RingPositions[A], RingPositions[B]) > 40.0);
		}
	}
	TestEqual(TEXT("the active duplicate is identified by its slot"), Pawn->WeaponFireView.WeaponSlot, 2);
	const FVector ShotOrigin = Pawn->GetWeaponEmitterWorld(TEXT("shotgun"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Scatter, 2);
	const TOptional<FVector> VisibleOrigin = Pawn->GetRenderedWeaponEmitter(TEXT("shotgun"), EWS2WeaponStyle::Scatter);
	TestTrue(TEXT("shot origin agrees with the active weapon"), VisibleOrigin.IsSet() && FVector::Dist(ShotOrigin, VisibleOrigin.GetValue()) < 4.0);
	Pawn->AimDir = FVector2D(0.f, -1.f);
	TestTrue(TEXT("the active weapon returns to the live aim direction after recovery"),
		Pawn->ResolveWeaponFacing(TEXT("shotgun"), 1.f).Equals(FVector2D(0.f, -1.f), 0.01));
	Pawn->UpdateWeaponPresentation();
	TestTrue(TEXT("the active ring weapon turns toward the live aim after recovery"),
		FMath::Abs(FMath::FindDeltaAngleDegrees(Pawn->HeldWeapon->GetRelativeRotation().Yaw, -90.f)) < 0.5f);
	Pawn->PlayWeaponAttack(TEXT("shotgun"), FVector2D(0.f, 1.f), EWS2WeaponStyle::Scatter, 4);
	Pawn->UpdateWeaponPresentation();
	const UStaticMeshComponent* EarlierSlot = FindObjectFast<UStaticMeshComponent>(Pawn, FName(TEXT("CarriedWeapon2")));
	TestTrue(TEXT("a reserve duplicate slot also tracks the live aim instead of its last shot"), EarlierSlot
		&& !EarlierSlot->bHiddenInGame
		&& FMath::Abs(FMath::FindDeltaAngleDegrees(EarlierSlot->GetRelativeRotation().Yaw, -90.f)) < 0.5f);
	TestTrue(TEXT("the active weapon follows live aim even while its shot vector differs"),
		FMath::Abs(FMath::FindDeltaAngleDegrees(Pawn->HeldWeapon->GetRelativeRotation().Yaw, -90.f)) < 0.5f);
	TestTrue(TEXT("the new shot direction is stored separately for each slot"),
		Pawn->CarriedWeaponFacings.IsValidIndex(4)
		&& Pawn->CarriedWeaponFacings[2].Direction.Equals(FVector2D(1.f, 0.f))
		&& Pawn->CarriedWeaponFacings[4].Direction.Equals(FVector2D(0.f, 1.f)));
	// Two hose weapons must keep two muzzle points, each on the drawn pipe.
	Pawn->CarriedWeaponIds.Init(FName(TEXT("loeschwasser")), 6);
	Pawn->PlayWeaponAttack(TEXT("loeschwasser"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Water, 1);
	Pawn->UpdateWeaponPresentation();
	const TOptional<FVector> HoseOne = Pawn->GetRenderedWeaponEmitter(TEXT("loeschwasser"), EWS2WeaponStyle::Water, 1);
	const TOptional<FVector> HoseTwo = Pawn->GetRenderedWeaponEmitter(TEXT("loeschwasser"), EWS2WeaponStyle::Water, 2);
	TestTrue(TEXT("two hose weapons keep two muzzle points"), HoseOne.IsSet() && HoseTwo.IsSet()
		&& FVector::Dist(HoseOne.GetValue(), HoseTwo.GetValue()) > 20.0);
	TestTrue(TEXT("the fired hose uses the drawn muzzle"),
		HoseOne.IsSet() && FVector::Dist(Pawn->GetWeaponEmitterWorld(TEXT("loeschwasser"),
			FVector2D(1.f, 0.f), EWS2WeaponStyle::Water, 1), HoseOne.GetValue()) < 1.0);
	World->DestroyWorld(false);
	return true;
}

#endif
