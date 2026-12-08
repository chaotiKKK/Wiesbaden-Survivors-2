#include "WS2PlayerPawn.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "AnimSequencerInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2PackageTrace.h"
#include "WS2HeroHandPose.h"
#include "WS2HeroRigMaterial.h"
#include "WS2WeaponVisualProfile.h"

namespace
{
	const FName HeroGripBone(TEXT("grip_r"));
	const FName MeshyHandBone(TEXT("RightHand"));

	FName WeaponGripBone(const USkeletalMeshComponent& Rig)
	{
		return Rig.GetBoneIndex(HeroGripBone) != INDEX_NONE ? HeroGripBone : MeshyHandBone;
	}

	TOptional<FVector> ReadGripInRigSpace(const USkeletalMeshComponent& Rig)
	{
		const USkeletalMesh* Mesh = Rig.GetSkeletalMeshAsset();
		if (!Mesh)
		{
			return {};
		}
		const FName Grip = WeaponGripBone(Rig);
		if (Rig.GetBoneIndex(Grip) == INDEX_NONE)
		{
			return {};
		}
		const FVector Local = Rig.GetSocketTransform(Grip, RTS_Component).GetLocation();
		const FBoxSphereBounds Bounds = Mesh->GetImportedBounds();
		if (!Bounds.GetBox().ExpandBy(Bounds.BoxExtent.Z * 0.5).IsInsideOrOn(Local))
		{
			return {};
		}
		return Local;
	}

	FTransform RigPose(const FVector& Location, const FVector& Scale, const FVector2D& Facing,
		const WS2WeaponVisual::FAttackPose& Motion)
	{
		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Facing.Y, Facing.X));
		const FVector2D Right(-Facing.Y, Facing.X);
		const FVector2D Shift = -Facing * Motion.Back + Right * Motion.Side;
		return FTransform(FRotator(Motion.BodyPitch, Yaw, Motion.BodyRoll),
			Location + FVector(Shift, Motion.Lift), Scale);
	}
}

void AWS2PlayerPawn::BuildHeroRig()
{
	const TCHAR* Name = *HeroId;
	double Height = 0.0;
	const bool bAkanusak = HeroId == TEXT("akanusak");
	if (HeroId == TEXT("leonidas") || bAkanusak)
	{
		Name = bAkanusak ? TEXT("Akanusak") : TEXT("Leonidas");
		Height = 109.0;
	}
	else if (HeroId == TEXT("sylvia"))
	{
		Name = TEXT("Sylvia");
		Height = 126.0;
	}
	else if (HeroId == TEXT("sebbo"))
	{
		Name = TEXT("Sebastian");
		Height = 133.0;
	}
	USkeletalMesh* Mesh = nullptr;
	UAnimSequence* Timeline = nullptr;
	static const bool bLegacyRig = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyherovat"));
	bool bMeshy = false;
	if (!HeroId.IsEmpty() && !bLegacyRig && GetNetMode() != NM_DedicatedServer)
	{
		const FString LegacyRoot = TEXT("/Game/Art/Invasion");
		const FString MeshyRoot = bAkanusak ? TEXT("/Game/Beta2/Akanusak") : FString::Printf(TEXT("%s/Meshy/%s"), *LegacyRoot, Name);
		const FString Package = FString::Printf(TEXT("SK_%s"), Name);
		if (HeroId == TEXT("leonidas") || bAkanusak || HeroId == TEXT("sylvia") || HeroId == TEXT("sebbo") ||
			HeroId == TEXT("scharfschuetze") || HeroId == TEXT("marleen"))
		{
			Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/%s.%s"),
				*MeshyRoot, *Package, *Package), nullptr, LOAD_NoWarn);
			Timeline = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s/%s_Anim.%s_Anim"),
				*MeshyRoot, *Package, *Package), nullptr, LOAD_NoWarn);
			bMeshy = Mesh && Timeline;
		}
		if (!bMeshy)
		{
			Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *LegacyRoot, *Package, *Package));
			Timeline = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s/%s_Anim.%s_Anim"),
				*LegacyRoot, *Package, *Package));
		}
	}
	const bool bReady = Mesh && Timeline;
	if (bReady && Height <= 0.0)
	{
		Height = FMath::Clamp(Mesh->GetImportedBounds().BoxExtent.Z * 1.44, 99.0, 156.0);
	}
	// A replicated hero selection can replace one rig with another. Destroy
	// the old instance first so its tracks cannot retain the previous skeleton.
	if (FinalizedGripHandle.IsValid())
	{
		HeroRig->UnregisterOnBoneTransformsFinalizedDelegate(FinalizedGripHandle);
		FinalizedGripHandle.Reset();
	}
	HeroRig->SetAnimInstanceClass(nullptr);
	HeroRig->SetSkeletalMeshAsset(bReady ? Mesh : nullptr);
	WeaponCarryBone = NAME_None;
	if (bReady)
	{
		const FName CarryBones[] = {TEXT("Chest"), TEXT("Spine2"), TEXT("Spine_02"), TEXT("Spine1"), TEXT("Spine")};
		for (const FName Bone : CarryBones)
		{
			if (HeroRig->GetBoneIndex(Bone) != INDEX_NONE)
			{
				WeaponCarryBone = Bone;
				break;
			}
		}
	}
	ApplyMeshyHeroMaterial(*HeroRig);
	HeroRigTimeline = bReady ? Timeline : nullptr;
	HeroRig->SetVisibility(bReady);
	HeroRig->SetComponentTickEnabled(bReady);
	Body->SetVisibility(!bReady);
	if (!bReady)
	{
		return;
	}

	const FBoxSphereBounds Bounds = Mesh->GetImportedBounds();
	const double Scale = Height / FMath::Max(1.0, Bounds.BoxExtent.Z * 2.0);
	HeroRigBaseLocation = FVector(0.0, 0.0, (Bounds.BoxExtent.Z - Bounds.Origin.Z) * Scale);
	HeroRig->SetRelativeLocation(HeroRigBaseLocation);
	HeroRig->SetRelativeScale3D(FVector(Scale));
	// Each track samples a different part of the same imported timeline. The
	// sequencer instance blends the evaluated skeletal poses, not their times.
	HeroRig->SetAnimInstanceClass(UAnimSequencerInstance::StaticClass());
	if (UAnimSequencerInstance* Anim = Cast<UAnimSequencerInstance>(HeroRig->GetAnimInstance()))
	{
		Anim->UpdateAnimTrack(Timeline, 0, 0.f, 1.f, false);
	}
	else if (HeroRig->IsRegistered())
	{
		// Keep the previous single-node presentation if the native blend
		// instance could not be initialized on this device.
		HeroRig->PlayAnimation(Timeline, false);
		HeroRig->SetPlayRate(0.f);
	}
	static const bool bOldMount = FParse::Param(FCommandLine::Get(), TEXT("ws2legacygripmount"));
	if (!bOldMount)
	{
		// The pawn's tick changes the animation inputs. Their evaluated pose is
		// available here, after the skeletal component has finalized its bones.
		FinalizedGripHandle = HeroRig->RegisterOnBoneTransformsFinalizedDelegate(
			FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(this, [this]
			{
				if (IsActorBeingDestroyed() || !HeroRig->IsRegistered() || !HeldWeapon->IsRegistered()
					|| HeldWeapon->bHiddenInGame || !HeldWeapon->GetStaticMesh())
				{
					return;
				}
				const TOptional<FVector> Hand = ReadGripInRigSpace(*HeroRig);
				if (!Hand.IsSet())
				{
					return;
				}
				const FVector HandWorld = HeroRig->GetComponentTransform().TransformPosition(Hand.GetValue());
				const FVector PriorGrip = HeldWeapon->GetComponentLocation();
				// Update the hand anchor only. Facing and recoil are authored by the weapon path.
				HeldWeapon->SetWorldLocation(HandWorld);
				if (BladeForegroundView.IsValid())
				{
					UpdateBladeForeground();
				}
				static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2finalgriptrace"));
				if (bTrace && WeaponFireView.FiredAt >= 0.f && FinalizedGripTraceCount < 240)
				{
					++FinalizedGripTraceCount;
					WS2PackageTrace::Write(FString::Printf(
						TEXT("HERO GRIP FINAL role=%s hero=%s weapon=%s seq=%d frame=%llu before=%.4f after=%.4f"),
						HasAuthority() ? TEXT("authority") : TEXT("client"), *HeroId, *GetPresentedWeaponId(),
						WeaponFireView.Sequence, GFrameCounter,
						FVector::Distance(HandWorld, PriorGrip), FVector::Distance(HandWorld, HeldWeapon->GetComponentLocation())));
				}
			}));
	}
	HeroLocomotionClock = 0.f;
	HeroRigBlendTime = 0.f;
	HeroRunWeight = 0.f;
	HeroAttackWeight = 0.f;
	HeroEvadeWeight = 0.f;
	HeroAttackTime = 50.f / 24.f;
	HeroEvadeTime = 75.f / 24.f;
	WS2PackageTrace::Write(FString::Printf(TEXT("HERO RIG hero=%s mesh=%s clip=%s height=%.1f grip=%d source=%s"),
		*HeroId, *GetNameSafe(Mesh), *GetNameSafe(Timeline), Height, HeroRig->GetBoneIndex(WeaponGripBone(*HeroRig)),
		bMeshy ? TEXT("meshy") : TEXT("blender")));
}

void AWS2PlayerPawn::UpdateHeroRig(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion,
	bool bMoving, bool bEvading, bool bAttack, float AttackPhase, float DeltaSeconds)
{
	if (!HeroRig->GetSkeletalMeshAsset() || !HeroRigTimeline)
	{
		return;
	}

	const float Dt = FMath::Max(0.f, DeltaSeconds);
	const float CycleLength = 23.f / 24.f;
	HeroLocomotionClock = FMath::Fmod(HeroLocomotionClock + Dt * (bMoving ? 1.55f : 0.72f), CycleLength);
	HeroRigBlendTime = bEvading ? FMath::Min(0.67f, HeroRigBlendTime + Dt * 3.17f) : 0.f;
	const float Cycle = HeroLocomotionClock;
	if (bEvading)
	{
		HeroEvadeTime = 75.f / 24.f + HeroRigBlendTime;
	}
	if (bAttack && !bEvading)
	{
		HeroAttackTime = 50.f / 24.f + FMath::Clamp(AttackPhase, 0.f, 1.f) * CycleLength;
	}

	HeroRig->SetRelativeTransform(RigPose(HeroRigBaseLocation, HeroRig->GetRelativeScale3D(), Facing, Motion));
	if (UAnimSequencerInstance* Anim = Cast<UAnimSequencerInstance>(HeroRig->GetAnimInstance()))
	{
		// Keep some locomotion visible during a running attack. While standing,
		// the full attack can play; evade remains a full-body action.
		constexpr float BlendSpeed = 8.f;
		HeroRunWeight = FMath::FInterpConstantTo(HeroRunWeight, bMoving ? 1.f : 0.f, Dt, BlendSpeed);
		const float AttackTarget = bAttack && !bEvading ? (bMoving ? 0.72f : 1.f) : 0.f;
		HeroAttackWeight = FMath::FInterpConstantTo(HeroAttackWeight, AttackTarget, Dt, BlendSpeed);
		HeroEvadeWeight = FMath::FInterpConstantTo(HeroEvadeWeight, bEvading ? 1.f : 0.f, Dt, BlendSpeed);
		const float ActionAvailable = 1.f - HeroEvadeWeight;
		const float LocomotionWeight = ActionAvailable * (1.f - HeroAttackWeight);
		Anim->UpdateAnimTrack(HeroRigTimeline, 0, Cycle, LocomotionWeight * (1.f - HeroRunWeight), false);
		Anim->UpdateAnimTrack(HeroRigTimeline, 1, 25.f / 24.f + Cycle, LocomotionWeight * HeroRunWeight, false);
		Anim->UpdateAnimTrack(HeroRigTimeline, 2, HeroAttackTime, ActionAvailable * HeroAttackWeight, false);
		Anim->UpdateAnimTrack(HeroRigTimeline, 3, HeroEvadeTime, HeroEvadeWeight, false);
	}
	else if (UAnimSingleNodeInstance* SingleNodeAnim = HeroRig->GetSingleNodeInstance())
	{
		const float PoseTime = bEvading ? HeroEvadeTime : (bAttack ? HeroAttackTime : (bMoving ? 25.f / 24.f + Cycle : Cycle));
		SingleNodeAnim->SetPosition(PoseTime, false);
	}
}

TOptional<FVector> AWS2PlayerPawn::HeroRigGrip(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion) const
{
	const TOptional<FVector> Local = ReadGripInRigSpace(*HeroRig);
	if (!Local.IsSet())
	{
		return {};
	}
	return RigPose(HeroRigBaseLocation, HeroRig->GetRelativeScale3D(), Facing, Motion).TransformPosition(Local.GetValue());
}

int32 AWS2PlayerPawn::HeroLocomotionFrame(bool bMoving) const
{
	const FIntPoint Clip = HeroVat->Clip(bMoving ? TEXT("run") : TEXT("idle"), FIntPoint(0, 1));
	const int64 Frame = FMath::FloorToInt64(GetWorld()->GetTimeSeconds() * HeroVat->Fps);
	return Clip.X + static_cast<int32>(Frame % FMath::Max(Clip.Y, 1));
}

FTransform AWS2PlayerPawn::MakeHeroVisualPose(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion) const
{
	const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Facing.Y, Facing.X));
	FVector Location = BodyCarryLocation;
	double VisualYaw = Yaw;
	if (bHeroHandPose)
	{
		// The rig faces local +Y. Move the visual body through the recoil so its hand stays on the grip.
		VisualYaw -= 90.0;
		const FVector2D Right(-Facing.Y, Facing.X);
		const FVector2D Shift = -Facing * Motion.Back + Right * Motion.Side;
		Location += FVector(Shift.X, Shift.Y, Motion.Lift);
	}
	return FTransform(FRotator(Motion.BodyPitch, VisualYaw, Motion.BodyRoll), Location, Body->GetRelativeScale3D());
}

void AWS2PlayerPawn::SetHeroClip(const FString& Clip, int32 PinnedFrame)
{
	if (!BodyMid || (Clip == HeroClip && PinnedFrame == HeroPinnedFrame))
	{
		return;
	}

	const bool bWasPinned = HeroPinnedFrame != INDEX_NONE;
	const bool bPin = PinnedFrame != INDEX_NONE;
	const FIntPoint Range = HeroVat ? HeroVat->Clip(Clip, FIntPoint(0, HeroVat->Frames)) : FIntPoint(0, 16);
	const int32 TextureFrame = bHeroHandPose && bPin ? WS2HeroHandPose::TextureRow(PinnedFrame) : PinnedFrame;
	BodyMid->SetScalarParameterValue(TEXT("VATStart"), bPin ? TextureFrame : Range.X);
	if (Clip != HeroClip || bPin != bWasPinned)
	{
		// The existing VAT shader can sample one fixed row. Only locomotion
		// uses its looping material clock. Melee follows the server shot clock.
		BodyMid->SetScalarParameterValue(TEXT("VATCount"), bPin ? 1 : Range.Y);
		BodyMid->SetScalarParameterValue(TEXT("VATFps"), bPin ? 0.f : (HeroVat ? HeroVat->Fps : 24.f));
	}
	HeroClip = Clip;
	HeroPinnedFrame = PinnedFrame;
}

void AWS2PlayerPawn::UpdateBodyPresentation(float DeltaSeconds, bool bEvading, bool bGameplaySuspended)
{
	if (GetNetMode() == NM_DedicatedServer || !Body)
	{
		return;
	}

	const FVector Location = VisualAnchor->GetComponentLocation();
	const double DistanceSquared = FVector::DistSquared2D(Location, LastBodyPoseLocation);
	LastBodyPoseLocation = Location;
	// Remote transforms can arrive on any render tick. Briefly keep the
	// run animation active between movement updates.
	const double MoveThreshold = FMath::Max(0.1, 24.0 * FMath::Min(DeltaSeconds, 0.05f));
	MovingPoseLeft = DistanceSquared >= FMath::Square(MoveThreshold) ? 0.10f
		: FMath::Max(0.f, MovingPoseLeft - DeltaSeconds);
	const bool bCanMove = !bDown && !bGameplaySuspended;
	if (!bCanMove)
	{
		MovingPoseLeft = 0.f;
	}
	const bool bMoving = bCanMove && (bEvading || MovingPoseLeft > 0.f);
	const bool bInterrupt = !bCanMove || bEvading;

	const float FiredAt = WeaponFireView.FiredAt;
	if (bInterrupt)
	{
		InterruptedFireAt = FiredAt;
	}
	if (WeaponFireView.WeaponId != BodyPoseWeaponId)
	{
		BodyPoseWeaponId = WeaponFireView.WeaponId;
		const FString Id = BodyPoseWeaponId.ToString();
		const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(Id);
		const FString Kind = Def ? Def->Kind : FString();
		const FString Element = Def && !Def->Tiers.IsEmpty() ? Def->Tiers[0].Element : FString();
		BodyPoseStyle = WS2WeaponVisual::StyleFor(Id, Kind, Element);
		bBodySwing = Kind == TEXT("melee");
		BodyAttackDuration = WS2WeaponVisual::AttackDuration(Id, BodyPoseStyle, bBodySwing);
	}

	const float Age = HeroAbilityNow() - FiredAt;
	const bool bAttack = FiredAt >= 0.f && FiredAt != InterruptedFireAt && Age >= -0.07f && Age < BodyAttackDuration;
	const float Phase = bAttack ? FMath::Clamp(Age / BodyAttackDuration, 0.f, 1.f) : 1.f;
	const FIntPoint* SwingFrames = bAttack && bBodySwing && HeroVat ? HeroVat->Clips.Find(TEXT("attack")) : nullptr;
	if (SwingFrames && SwingFrames->Y > 0)
	{
		// Firing resolves melee damage immediately. Begin on the advance of
		// the authored strike and play its follow-through as a one-shot.
		const int32 StrikeFrame = SwingFrames->Y / 2;
		const int32 Frame = FMath::FloorToInt(FMath::Lerp(static_cast<float>(StrikeFrame),
			static_cast<float>(SwingFrames->Y) - 0.01f, Phase));
		SetHeroClip(TEXT("attack"), SwingFrames->X + Frame);
	}
	else
	{
		SetHeroClip(bMoving ? TEXT("run") : TEXT("idle"), bHeroHandPose ? HeroLocomotionFrame(bMoving) : INDEX_NONE);
	}

	const FString AttackId = bAttack ? BodyPoseWeaponId.ToString() : FString();
	const WS2WeaponVisual::FAttackPose Pose = bAttack
		? WS2WeaponVisual::AttackPose(AttackId, BodyPoseStyle, bBodySwing, Age)
		: WS2WeaponVisual::FAttackPose{};
	const FVector2D Facing = ResolveWeaponFacing(AttackId, Phase);
	Body->SetRelativeTransform(MakeHeroVisualPose(Facing, Pose));
	const bool bAbilityPose = bCanMove && !bEvading && HeroAbilityCue.EndTime > HeroAbilityCue.StartTime
		&& HeroAbilityNow() >= HeroAbilityCue.StartTime
		&& HeroAbilityNow() < HeroAbilityCue.EndTime;
	const float AbilityPhase = bAbilityPose ? (HeroAbilityNow() - HeroAbilityCue.StartTime) / (HeroAbilityCue.EndTime - HeroAbilityCue.StartTime) : 0.f;
	const float RigPhase = WeaponFireView.bDartWindup && bAttack ? FMath::GetMappedRangeValueClamped(
		FVector2D(-0.07f, 0.0f), FVector2D(0.04f, 0.47f), Age) : (bAttack && AttackId == TEXT("dart") ? 0.47f + 0.53f * Phase : Phase);
	UpdateHeroRig(Facing, Pose, bMoving, bEvading, bAttack || bAbilityPose, bAbilityPose ? AbilityPhase : RigPhase, DeltaSeconds);

	static const bool bTracePose = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponposetrace"));
	if (!bTracePose || FiredAt < 0.f || BodyPoseTraceCount >= 192)
	{
		return;
	}

	const int32 Sequence = WeaponFireView.Sequence;
	if (Sequence != BodyPoseTraceSequence)
	{
		BodyPoseTraceSequence = Sequence;
		BodyPoseTraceStage = INDEX_NONE;
	}
	const TCHAR* Stage = nullptr;
	if (bAttack && BodyPoseTraceStage == INDEX_NONE)
	{
		BodyPoseTraceStage = 0;
		Stage = TEXT("start");
	}
	else if (bAttack && Phase >= 0.35f && BodyPoseTraceStage == 0)
	{
		BodyPoseTraceStage = 1;
		Stage = TEXT("motion");
	}
	else if (!bAttack && (BodyPoseTraceStage == 0 || BodyPoseTraceStage == 1))
	{
		BodyPoseTraceStage = 2;
		Stage = FiredAt == InterruptedFireAt ? TEXT("interrupt") : TEXT("recover");
	}
	if (Stage)
	{
		++BodyPoseTraceCount;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("WEAPON POSE VIEW role=%s pawn=%s id=%s seq=%d stage=%s mode=%s clip=%s row=%d age=%.3f phase=%.3f pitch=%.2f roll=%.2f"),
			HasAuthority() ? TEXT("authority") : TEXT("client"), *GetName(), *BodyPoseWeaponId.ToString(),
			Sequence, Stage, bBodySwing ? TEXT("melee") : TEXT("recoil"), *HeroClip, HeroPinnedFrame,
			Age, Phase, Pose.BodyPitch, Pose.BodyRoll));
	}
}
