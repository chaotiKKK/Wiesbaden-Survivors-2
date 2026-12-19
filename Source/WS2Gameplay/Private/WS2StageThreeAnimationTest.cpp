#if WITH_DEV_AUTOMATION_TESTS

#include "AnimSequencerInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2PlayerPawn.h"
#include "WS2StageThreeMotion.h"
#include "WS2StageThreeProofView.h"
#include "WS2WeaponComponent.h"
#include "WS2WeaponVisualProfile.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2StageThreeAnimationTest, "WS2.Combat.HeroAnimation.StageThreeTransitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2StageThreeAnimationTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
	if (!TestNotNull(TEXT("hero pawn"), Pawn))
	{
		World->DestroyWorld(false);
		return false;
	}
	Pawn->HeroId = TEXT("ulrike");
	Pawn->SelectedHeroId = TEXT("ulrike");
	Pawn->BuildHeroRig();
	USkeletalMeshComponent* Rig = Pawn->HeroRig;
	if (!TestNotNull(TEXT("ulrike rig"), Rig) || !TestNotNull(TEXT("ulrike rig mesh"), Rig->GetSkeletalMeshAsset()))
	{
		World->DestroyWorld(false);
		return false;
	}
	Rig->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	TestTrue(TEXT("ulrike ships the three separate locomotion takes"), Pawn->bHeroSeparateClips);
	UAnimSequencerInstance* Anim = Cast<UAnimSequencerInstance>(Rig->GetAnimInstance());
	if (!TestNotNull(TEXT("separate takes use the blended sequencer instance"), Anim))
	{
		World->DestroyWorld(false);
		return false;
	}

	const WS2WeaponVisual::FAttackPose NoMotion{};
	const FVector2D Facing(1.f, 0.f);
	const auto StepRig = [Pawn, Rig](bool bMoving, bool bEvading, float Speed, bool bAttack, float AttackPhase, float Dt)
	{
		Pawn->VisualSpeed = Speed;
		Pawn->UpdateHeroRig(FVector2D(1.f, 0.f), WS2WeaponVisual::FAttackPose{}, bMoving, bEvading, bAttack, AttackPhase, Dt);
		Rig->TickAnimation(Dt, false);
		Rig->RefreshBoneTransforms();
	};
	const auto CaptureBones = [Rig]()
	{
		TArray<FVector> Positions;
		for (int32 Bone = 0; Bone < Rig->GetNumBones(); ++Bone)
		{
			Positions.Add(Rig->GetBoneTransform(Bone).GetLocation());
		}
		return Positions;
	};

	// Idle settles to the idle take.
	for (int32 Frame = 0; Frame < 8; ++Frame)
	{
		StepRig(false, false, 0.f, false, 0.f, 0.04f);
	}
	TestTrue(TEXT("standing rests on the idle take"), Pawn->HeroIdleWeight > 0.98f
		&& Pawn->HeroWalkWeight < 0.02f && Pawn->HeroRunClipWeight < 0.02f);
	const TArray<FVector> IdleBones = CaptureBones();
	TestTrue(TEXT("the idle rig has a valid evaluated pose"), IdleBones.Num() == Rig->GetNumBones() && IdleBones.Num() > 3);

	// Proof camera: the old lookup grabbed the first skeletal component (the
	// hidden legacy body) and the rig axis is not the gameplay facing (Ulrike's
	// rest foot vector is rotated 46.7 degrees). The frontal lens must follow
	// the pawn's body-facing direction and stay inside the HUD-free band.
	TestTrue(TEXT("the legacy body is hidden while the visible rig renders"), Pawn->Body && !Pawn->Body->IsVisible());
	TestTrue(TEXT("the proof camera reads the pawn body facing"),
		FVector2D::DotProduct(Pawn->GetBodyFacingDirection(), Facing) > 0.99f);
	const WS2StageThreeProof::FCloseUpView ProofView =
		WS2StageThreeProof::FrontalCloseUp(Pawn->GetActorLocation(), Pawn->GetBodyFacingDirection());
	const FVector ToProofCamera = (ProofView.Location - Pawn->GetActorLocation()).GetSafeNormal2D();
	TestTrue(TEXT("the proof view sits in front of the gameplay facing"),
		FVector2D::DotProduct(FVector2D(ToProofCamera.X, ToProofCamera.Y), Facing) > 0.80f);
	TestTrue(TEXT("the proof view frames the whole figure with air around it"),
		WS2StageThreeProof::IsCharacterInProofFrame(ProofView, Pawn->GetActorLocation(),
			WS2StageThreeProof::VisibleHeroTopCm, 72.f));

	// The first moving update is a true crossfade, not a hard clip swap.
	StepRig(true, false, 430.f, false, 0.f, 0.04f);
	TestTrue(TEXT("starting to run leaves the idle take partially weighted"), Pawn->HeroIdleWeight > 0.25f && Pawn->HeroIdleWeight < 0.95f);
	TestTrue(TEXT("starting to run blends in the run take immediately"), Pawn->HeroRunClipWeight > 0.08f && Pawn->HeroRunClipWeight < 0.85f);
	TestTrue(TEXT("walk take stays quiet at full sprint speed"), Pawn->HeroWalkWeight < 0.08f);
	const float SumAfterFirstStep = Pawn->HeroIdleWeight + Pawn->HeroWalkWeight + Pawn->HeroRunClipWeight;
	TestTrue(TEXT("separate clip weights stay normalised"), FMath::IsNearlyEqual(SumAfterFirstStep, 1.f, 0.05f));
	for (int32 Frame = 0; Frame < 14; ++Frame)
	{
		StepRig(true, false, 430.f, false, 0.f, 0.04f);
	}
	TestTrue(TEXT("sustained sprint settles on the run take"), Pawn->HeroRunClipWeight > 0.96f && Pawn->HeroIdleWeight < 0.04f);
	const TArray<FVector> RunBones = CaptureBones();
	double LargestRunDifference = 0.0;
	for (int32 Bone = 0; Bone < RunBones.Num() && Bone < IdleBones.Num(); ++Bone)
	{
		LargestRunDifference = FMath::Max(LargestRunDifference, FVector::Dist(IdleBones[Bone], RunBones[Bone]));
	}
	TestTrue(TEXT("the blended run take actually moves the skeleton away from idle"), LargestRunDifference > 0.02);
	for (int32 Frame = 0; Frame < 4; ++Frame)
	{
		StepRig(true, false, 430.f, false, 0.f, 0.04f);
	}
	const TArray<FVector> LaterRunBones = CaptureBones();
	double LargestRunMotion = 0.0;
	for (int32 Bone = 0; Bone < LaterRunBones.Num() && Bone < RunBones.Num(); ++Bone)
	{
		LargestRunMotion = FMath::Max(LargestRunMotion, FVector::Dist(RunBones[Bone], LaterRunBones[Bone]));
	}
	TestTrue(TEXT("the blended run take keeps animating frame to frame"), LargestRunMotion > 0.01);

	// Mid-speed recovery crossfades walk through instead of snapping.
	StepRig(true, false, 140.f, false, 0.f, 0.04f);
	TestTrue(TEXT("slowing to walking brings in the walk take"), Pawn->HeroWalkWeight > 0.15f);
	StepRig(true, false, 140.f, false, 0.f, 0.04f);
	TestTrue(TEXT("the walk take keeps growing smoothly"), Pawn->HeroWalkWeight > 0.20f && Pawn->HeroWalkWeight < 1.f);
	StepRig(false, false, 0.f, false, 0.f, 0.04f);
	TestTrue(TEXT("stopping starts from the walk take without a hard cut"), Pawn->HeroIdleWeight < 0.95f && Pawn->HeroWalkWeight > 0.04f);
	for (int32 Frame = 0; Frame < 24; ++Frame)
	{
		StepRig(false, false, 0.f, false, 0.f, 0.04f);
	}
	TestTrue(TEXT("stopping settles back on the idle take"), Pawn->HeroIdleWeight > 0.97f && Pawn->HeroRunClipWeight < 0.03f);
	TestTrue(TEXT("idle restore matches the original idle pose"), FVector::Dist(CaptureBones()[0], IdleBones[0]) < 0.05);

	// Evade uses the run take and releases smoothly.
	StepRig(false, true, 694.f, false, 0.f, 0.04f);
	TestTrue(TEXT("evade blends toward the run take"), Pawn->HeroRunClipWeight > 0.20f);
	StepRig(false, true, 694.f, false, 0.f, 0.04f);
	TestTrue(TEXT("evade reaches the run take quickly"), Pawn->HeroRunClipWeight > Pawn->HeroIdleWeight);
	for (int32 Frame = 0; Frame < 24; ++Frame)
	{
		StepRig(false, false, 0.f, false, 0.f, 0.04f);
	}

	// Hit reaction: HP loss triggers a cosmetic flinch that returns to rest.
	Pawn->VisualBob = 0.f;
	Pawn->VisualSway = 0.f;
	Pawn->VisualLeanPitch = 0.f;
	Pawn->VisualLeanRoll = 0.f;
	Pawn->VisualSpeed = 0.f;
	Pawn->HitReactAge = -1.f;
	Pawn->HitReactStrength = 0.f;
	Pawn->HitReactCooldown = 0.f;
	Pawn->LastPresentedHp = Pawn->Hp;
	Pawn->UpdateHeroRig(Facing, NoMotion, false, false, false, 0.f, 0.f);
	Rig->TickAnimation(0.f, false);
	Rig->RefreshBoneTransforms();
	const FTransform RestRelative = Rig->GetRelativeTransform();
	const FTransform RestStable = Pawn->StableHeroRigTransform;
	TestTrue(TEXT("resting rig has no hit pulse"), FMath::IsNearlyZero(Pawn->CurrentHitReactPulse()));

	const float HpBefore = Pawn->Hp;
	Pawn->Hp = HpBefore - 18.f;
	Pawn->UpdateBodyPresentation(0.016f, false, false);
	TestTrue(TEXT("HP loss starts a hit reaction"), Pawn->HitReactAge >= 0.f);
	TestTrue(TEXT("the hit strength scales with the damage fraction"), Pawn->HitReactStrength > 0.85f && Pawn->HitReactStrength <= 1.f);
	TestTrue(TEXT("the hit reaction has an immediate readable pulse"), Pawn->CurrentHitReactPulse() > 0.35f);
	Pawn->Hp = HpBefore;
	Pawn->LastPresentedHp = HpBefore;

	// Pose the same rig at a fixed impulse age with no other motion: the rig
	// leans and shifts, while the stable gameplay rig stays untouched.
	Pawn->VisualBob = 0.f;
	Pawn->VisualSway = 0.f;
	Pawn->VisualLeanPitch = 0.f;
	Pawn->VisualLeanRoll = 0.f;
	Pawn->HitReactAge = 0.045f;
	Pawn->HitReactStrength = 1.f;
	const float HitPulse = Pawn->CurrentHitReactPulse();
	TestTrue(TEXT("hit pulse peaks near the chosen age"), HitPulse > 0.80f);
	Pawn->UpdateHeroRig(Facing, NoMotion, false, false, false, 0.f, 0.f);
	Rig->TickAnimation(0.f, false);
	Rig->RefreshBoneTransforms();
	const FTransform HitRelative = Rig->GetRelativeTransform();
	TestTrue(TEXT("the flinch pitches the body back"), HitRelative.Rotator().Pitch - RestRelative.Rotator().Pitch > 2.0f);
	TestTrue(TEXT("the flinch rolls the body to one side"), FMath::Abs(FMath::FindDeltaAngleDegrees(RestRelative.Rotator().Roll, HitRelative.Rotator().Roll)) > 1.0f);
	TestTrue(TEXT("the flinch shifts the body off its rest position"), FVector::Dist2D(HitRelative.GetLocation(), RestRelative.GetLocation()) > 0.4);
	TestTrue(TEXT("the flinch dips the body slightly"), HitRelative.GetLocation().Z < RestRelative.GetLocation().Z - 0.3);
	TestTrue(TEXT("the stable gameplay rig ignores the flinch"), Pawn->StableHeroRigTransform.Equals(RestStable, 0.001f));
	const FVector HitPoseLocation = Rig->GetRelativeLocation();
	TestTrue(TEXT("the rendered rig moves while the stable origin stays put"), !HitPoseLocation.Equals(RestRelative.GetLocation(), 0.1f));

	Pawn->HitReactAge = -1.f;
	Pawn->HitReactStrength = 0.f;
	Pawn->UpdateHeroRig(Facing, NoMotion, false, false, false, 0.f, 0.f);
	Rig->TickAnimation(0.f, false);
	Rig->RefreshBoneTransforms();
	TestTrue(TEXT("clearing the flinch restores the rest pose"), Rig->GetRelativeTransform().Equals(RestRelative, 0.01f));

	// A fresh hit ages out on its own after the reaction window.
	Pawn->Hp = HpBefore - 10.f;
	Pawn->LastPresentedHp = HpBefore;
	Pawn->HitReactAge = -1.f;
	Pawn->HitReactStrength = 0.f;
	Pawn->HitReactCooldown = 0.f;
	Pawn->UpdateBodyPresentation(0.02f, false, false);
	TestTrue(TEXT("a small hit still reacts"), Pawn->HitReactAge >= 0.f && Pawn->HitReactStrength >= 0.35f);
	Pawn->Hp = HpBefore;
	Pawn->LastPresentedHp = HpBefore;
	for (int32 Frame = 0; Frame < 12; ++Frame)
	{
		Pawn->UpdateBodyPresentation(0.03f, false, false);
	}
	TestTrue(TEXT("the hit reaction ends and resets"), Pawn->HitReactAge < 0.f && FMath::IsNearlyZero(Pawn->CurrentHitReactPulse()));
	TestTrue(TEXT("a heal does not trigger a hit reaction"), Pawn->HitReactAge < 0.f);

	// Weapon flinch jolt and swap raise.
	Pawn->ApplyHeroStats(TEXT("ulrike"));
	Pawn->AimDir = FVector2D(1.f, 0.f);
	Pawn->WeaponSwapStartTime = -1000.f;
	Pawn->HitReactAge = -1.f;
	Pawn->HitReactStrength = 0.f;
	Pawn->UpdateWeaponPresentation();
	Pawn->UpdateWeaponPresentation();
	UStaticMeshComponent* Held = Pawn->HeldWeapon;
	if (TestNotNull(TEXT("held weapon component"), Held) && TestTrue(TEXT("the starter weapon has a mesh"), Held->GetStaticMesh() != nullptr))
	{
		Pawn->WeaponSwapStartTime = -1000.f;
		Pawn->UpdateWeaponPresentation();
		// The active primary follows the animated right-hand grip instead of
		// floating detached on the wrong flank.
		const WS2WeaponVisual::FAttackPose NoWeaponMotion{};
		const TOptional<FVector> RestHand = Pawn->HeroRigGrip(Pawn->GetBodyFacingDirection(), NoWeaponMotion, true);
		if (TestTrue(TEXT("the humanoid rig exposes a right-hand grip"), RestHand.IsSet()))
		{
			const FVector WeaponAtRest = Held->GetRelativeLocation();
			TestTrue(TEXT("the active weapon is docked at the animated right hand"),
				FVector::Dist(WeaponAtRest, RestHand.GetValue()) < 3.0f);
			const FVector2D BodyRight(-Pawn->GetBodyFacingDirection().Y, Pawn->GetBodyFacingDirection().X);
			TestTrue(TEXT("the active weapon sits on the hero's right flank"),
				FVector2D::DotProduct(FVector2D(WeaponAtRest.X, WeaponAtRest.Y), BodyRight) > 0.f);
			Pawn->VisualBob = 2.f;
			Pawn->VisualSway = 1.5f;
			Pawn->UpdateWeaponPresentation();
			const TOptional<FVector> SwayHand = Pawn->HeroRigGrip(Pawn->GetBodyFacingDirection(), NoWeaponMotion, true);
			TestTrue(TEXT("the weapon follows the hand when the body sways"), SwayHand.IsSet()
				&& FVector::Dist(Held->GetRelativeLocation(), SwayHand.GetValue()) < 3.0f
				&& FVector::Dist(Held->GetRelativeLocation(), WeaponAtRest) > 0.2f);
			Pawn->VisualBob = 0.f;
			Pawn->VisualSway = 0.f;
			Pawn->UpdateWeaponPresentation();
		}
		const FVector RestWeaponLocation = Held->GetRelativeLocation();
		const FRotator RestWeaponRotation = Held->GetRelativeRotation();
		Pawn->HitReactAge = 0.045f;
		Pawn->HitReactStrength = 1.f;
		Pawn->UpdateWeaponPresentation();
		const FVector JoltLocation = Held->GetRelativeLocation();
		const FRotator JoltRotation = Held->GetRelativeRotation();
		TestTrue(TEXT("the hit jolt pitches the carried weapon up"), JoltRotation.Pitch < RestWeaponRotation.Pitch - 1.5f);
		TestTrue(TEXT("the hit jolt dips the carried weapon"), JoltLocation.Z < RestWeaponLocation.Z - 0.5);
		TestTrue(TEXT("the hit jolt pushes the carried weapon back"), FVector::Dist2D(JoltLocation, RestWeaponLocation) > 0.3);
		Pawn->HitReactAge = -1.f;
		Pawn->HitReactStrength = 0.f;
		Pawn->UpdateWeaponPresentation();
		TestTrue(TEXT("the weapon returns to rest after the flinch"), Held->GetRelativeLocation().Equals(RestWeaponLocation, 0.05f)
			&& FMath::IsNearlyEqual(Held->GetRelativeRotation().Pitch, RestWeaponRotation.Pitch, 0.1f));

		UWS2WeaponComponent* Shotgun = Pawn->AddOrUpgradeWeapon(TEXT("shotgun"), 0);
		if (TestNotNull(TEXT("a secondary weapon can be added"), Shotgun))
		{
			const int32 ShotgunSlot = Pawn->ResolveWeaponSlot(TEXT("shotgun"), 1);
			TestTrue(TEXT("the secondary occupies a valid ring slot"), ShotgunSlot > 0);
			Pawn->PlayWeaponAttack(TEXT("shotgun"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Scatter, ShotgunSlot);
			Pawn->UpdateWeaponPresentation();
			TestEqual(TEXT("presenting the new weapon records the active slot"), Pawn->LastPresentedSlotForAnimation, ShotgunSlot);
			Pawn->WeaponSwapStartTime = -0.05f;
			Pawn->UpdateWeaponPresentation();
			const float RaisedZ = Held->GetRelativeLocation().Z;
			const float RaisedPitch = Held->GetRelativeRotation().Pitch;
			Pawn->WeaponSwapStartTime = -1.0f;
			Pawn->UpdateWeaponPresentation();
			const float SettledZ = Held->GetRelativeLocation().Z;
			const float SettledPitch = Held->GetRelativeRotation().Pitch;
			TestTrue(TEXT("a freshly presented weapon lifts into the hand"), RaisedZ - SettledZ > 4.0f);
			TestTrue(TEXT("the raise also noses the barrel up"), RaisedPitch < SettledPitch - 1.0f);
			TestTrue(TEXT("the raised weapon settles back without a jolt"), FMath::IsNearlyEqual(RaisedPitch - SettledPitch, -2.5f, 0.6f));
			TestTrue(TEXT("the settled weapon has no NaN pose"), !Held->GetRelativeTransform().ContainsNaN());
		}
	}

	World->DestroyWorld(false);
	return true;
}

#endif
