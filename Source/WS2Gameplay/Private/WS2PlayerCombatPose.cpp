#include "WS2PlayerPawn.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "AnimationRuntime.h"
#include "AnimSequencerInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "WS2PackageTrace.h"
#include "WS2HeroHandPose.h"
#include "WS2CharacterMotion.h"
#include "WS2HeroRigMaterial.h"
#include "WS2StageThreeMotion.h"
#include "WS2WeaponVisualProfile.h"

namespace
{
	const FName HeroGripBone(TEXT("grip_r"));
	const FName MeshyHandBone(TEXT("RightHand"));
	const FName UeHandBone(TEXT("hand_r"));
	constexpr float IdleMinLengthSeconds = 0.01f;

	float HitRollSide(const AActor& Actor)
	{
		return (Actor.GetUniqueID() & 1u) ? 1.f : -1.f;
	}

	bool HasUsableIdle(const UAnimSequence* Idle)
	{
		// The one-frame walk-baked take is ~0.0417 s; an absent or empty take
		// falls back to walk at a low rate. Keep this threshold in one place so
		// BuildHeroRig and UpdateHeroRig cannot drift.
		return Idle && Idle->GetPlayLength() > IdleMinLengthSeconds;
	}

	FName WeaponGripBone(const USkeletalMeshComponent& Rig)
	{
		// The delivered humans use the UE mannequin hand_r bone; older Meshy
		// characters use RightHand. Prefer an authored socket when present.
		const FName Candidates[] = {HeroGripBone, UeHandBone, MeshyHandBone};
		for (const FName Candidate : Candidates)
		{
			if (Rig.GetBoneIndex(Candidate) != INDEX_NONE)
			{
				return Candidate;
			}
		}
		return HeroGripBone;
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

	double ModelForwardYawOf(const USkeletalMesh& Mesh)
	{
		// Mirrors the hero preview: the shipped rigs face local +Y, so their
		// foot-to-toe reference vector is the real visual forward. Rendering the
		// rig with the raw movement yaw turned the run 90 degrees sideways.
		const FReferenceSkeleton& Ref = Mesh.GetRefSkeleton();
		const int32 Foot = Ref.FindBoneIndex(FName(TEXT("RightFoot"))) != INDEX_NONE
			? Ref.FindBoneIndex(FName(TEXT("RightFoot"))) : Ref.FindBoneIndex(FName(TEXT("foot_r")));
		const int32 Toe = Ref.FindBoneIndex(FName(TEXT("RightToeBase"))) != INDEX_NONE
			? Ref.FindBoneIndex(FName(TEXT("RightToeBase"))) : Ref.FindBoneIndex(FName(TEXT("ball_r")));
		if (Foot == INDEX_NONE || Toe == INDEX_NONE)
		{
			return 0.0;
		}
		const FVector FootPosition = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Foot).GetLocation();
		const FVector ToePosition = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Toe).GetLocation();
		return (ToePosition - FootPosition).GetSafeNormal2D().Rotation().Yaw;
	}

	FTransform RigPose(const FVector& Location, const FVector& Scale, const FVector2D& Facing,
		const WS2WeaponVisual::FAttackPose& Motion, float ModelForwardYaw,
		float ExtraPitch = 0.f, float ExtraRoll = 0.f, float ExtraZ = 0.f)
	{
		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Facing.Y, Facing.X)) - ModelForwardYaw;
		const FVector2D Right(-Facing.Y, Facing.X);
		const FVector2D Shift = -Facing * Motion.Back + Right * Motion.Side;
		FVector Posed = Location + FVector(Shift, Motion.Lift);
		Posed.Z += ExtraZ;
		return FTransform(FRotator(Motion.BodyPitch + ExtraPitch, Yaw, Motion.BodyRoll + ExtraRoll), Posed, Scale);
	}
}

void AWS2PlayerPawn::BuildHeroRig()
{
	bStableHeroRigValid = false;
	bStableWeaponAimRigValid = false;
	HeroRigForwardYaw = 0.f;
	const TCHAR* Name = *HeroId;
	double Height = 0.0;
	const bool bAkanusak = HeroId == TEXT("akanusak");
	const WS2::FHeroDef* HeroDef = WS2::FDatabase::Get().FindHero(HeroId);
	const FString RigName = HeroDef ? HeroDef->Rig : FString();
	if (!RigName.IsEmpty())
	{
		// Mod figures reuse a shipped Meshy rig instead of shipping a new body.
		Name = *RigName;
		Height = RigName == TEXT("Leonidas") ? 109.0 : RigName == TEXT("Sebastian") ? 133.0
			: RigName == TEXT("Ulrike") ? 120.0 : 126.0;
	}
	else if (HeroId == TEXT("leonidas") || bAkanusak)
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
	else if (HeroId == TEXT("jasmin"))
	{
		Name = TEXT("Jasmin");
		Height = 126.0;
	}
	else if (HeroId == TEXT("ulrike"))
	{
		Name = TEXT("Ulrike");
		Height = 120.0;
	}
	else if (HeroId == TEXT("bollwerk"))
	{
		// GROXS is the rebuilt Meshy hero; the save and proof id stays bollwerk.
		Name = TEXT("GROXS");
		Height = 148.0;
	}
	USkeletalMesh* Mesh = nullptr;
	UAnimSequence* Timeline = nullptr;
	HeroIdleClip = nullptr;
	HeroWalkClip = nullptr;
	HeroRunClip = nullptr;
	HeroCurrentClip = nullptr;
	bHeroSeparateClips = false;
	static const bool bLegacyRig = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyherovat"));
	bool bMeshy = false;
	if (!HeroId.IsEmpty() && !bLegacyRig && GetNetMode() != NM_DedicatedServer)
	{
		const FString LegacyRoot = TEXT("/Game/Art/Invasion");
		const FString MeshyRoot = bAkanusak ? TEXT("/Game/Beta2/Akanusak") : FString::Printf(TEXT("%s/Meshy/%s"), *LegacyRoot, Name);
		const FString Package = FString::Printf(TEXT("SK_%s"), Name);
		if (HeroId == TEXT("leonidas") || bAkanusak || HeroId == TEXT("sylvia") || HeroId == TEXT("sebbo") ||
			HeroId == TEXT("jasmin") || HeroId == TEXT("ulrike") || HeroId == TEXT("oe") || !RigName.IsEmpty() ||
			HeroId == TEXT("scharfschuetze") || HeroId == TEXT("marleen") || HeroId == TEXT("bollwerk"))
		{
			Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/%s.%s"),
				*MeshyRoot, *Package, *Package), nullptr, LOAD_NoWarn);
			Timeline = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s/%s_Anim.%s_Anim"),
				*MeshyRoot, *Package, *Package), nullptr, LOAD_NoWarn);
			bMeshy = Mesh != nullptr;
		}
		if (!Mesh)
		{
			Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *LegacyRoot, *Package, *Package));
			Timeline = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s/%s_Anim.%s_Anim"),
				*LegacyRoot, *Package, *Package));
		}
		if (HeroId == TEXT("jasmin") || HeroId == TEXT("ulrike"))
		{
			// These two delivered humanoids ship dedicated Idle/Walk/Run takes.
			// Prefer them over the broad timeline so the locomotion crossfade
			// runs on the authored takes even when a combined file is present.
			auto LoadSeparateClip = [&MeshyRoot, &Name](const TCHAR* Suffix)
			{
				const FString Asset = FString::Printf(TEXT("SK_%s_%s"), Name, Suffix);
				return LoadObject<UAnimSequence>(nullptr,
					*FString::Printf(TEXT("%s/%s.%s"), *MeshyRoot, *Asset, *Asset), nullptr, LOAD_NoWarn);
			};
			UAnimSequence* IdleTake = LoadSeparateClip(TEXT("Idle"));
			UAnimSequence* WalkTake = LoadSeparateClip(TEXT("Walk"));
			UAnimSequence* RunTake = LoadSeparateClip(TEXT("Run"));
			if (Mesh && IdleTake && WalkTake && RunTake)
			{
				HeroIdleClip = IdleTake;
				HeroWalkClip = WalkTake;
				HeroRunClip = RunTake;
				bHeroSeparateClips = true;
				bMeshy = true;
				Timeline = nullptr;
			}
		}
	}
	const bool bReady = Mesh && (Timeline || bHeroSeparateClips);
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

	HeroRigForwardYaw = static_cast<float>(ModelForwardYawOf(*Mesh));
	const FBoxSphereBounds Bounds = Mesh->GetImportedBounds();
	const double Scale = Height / FMath::Max(1.0, Bounds.BoxExtent.Z * 2.0);
	HeroRigBaseLocation = FVector(0.0, 0.0, (Bounds.BoxExtent.Z - Bounds.Origin.Z) * Scale);
	HeroRig->SetRelativeLocation(HeroRigBaseLocation);
	HeroRig->SetRelativeScale3D(FVector(Scale));
	if (bHeroSeparateClips)
	{
		// The delivered humans ship three separate takes. The sequencer instance
		// blends them as weighted tracks, so standing/walking/running crossfade
		// instead of hard-swapping one clip. If the native blend instance is not
		// available, fall back to the previous single-node swap.
		HeroRig->SetAnimInstanceClass(UAnimSequencerInstance::StaticClass());
		if (UAnimSequencerInstance* Anim = Cast<UAnimSequencerInstance>(HeroRig->GetAnimInstance()))
		{
			Anim->UpdateAnimTrack(HeroIdleClip, 0, 0.f, 1.f, false);
			Anim->UpdateAnimTrack(HeroWalkClip, 1, 0.f, 0.f, false);
			Anim->UpdateAnimTrack(HeroRunClip, 2, 0.f, 0.f, false);
			HeroCurrentClip = HeroIdleClip;
		}
		else if (HeroRig->IsRegistered())
		{
			HeroRig->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			const bool bIdleUsable = HasUsableIdle(HeroIdleClip);
			HeroCurrentClip = bIdleUsable ? HeroIdleClip : HeroWalkClip;
			HeroRig->PlayAnimation(HeroCurrentClip, true);
			HeroRig->SetPlayRate(bIdleUsable ? 0.8f : 0.25f);
		}
	}
	else
	{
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
				// Only a hand-mounted weapon without a ring slot follows the animated hand.
				// Ring weapons are placed by UpdateWeaponPresentation; mounting them to
				// the hand here would move the visible pipe (and its muzzle) away from
				// the ring pose between the pawn tick and the effect rendering.
				if (ResolveWeaponSlot(GetPresentedWeaponId(), WeaponFireView.WeaponSlot) != INDEX_NONE)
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
#if !UE_BUILD_SHIPPING
				static const bool bTraceHoseAnchor = FParse::Param(FCommandLine::Get(), TEXT("ws2hoseanchortrace"));
				static int32 HoseFinalTraceCount = 0;
				if (bTraceHoseAnchor && (GFrameCounter % 4u) == 0u && HoseFinalTraceCount < 750
					&& GetPresentedWeaponId() == TEXT("loeschwasser"))
				{
					if (const TOptional<FVector> Nozzle = GetRenderedWeaponEmitter(TEXT("loeschwasser"), EWS2WeaponStyle::Water))
					{
						++HoseFinalTraceCount;
						WS2PackageTrace::Write(FString::Printf(
							TEXT("HOSE ALIGN FINAL frame=%llu role=%s pawn=%s nozzle=(%.3f,%.3f,%.3f) ")
							TEXT("hand=(%.3f,%.3f,%.3f) correction=%.3f"),
							GFrameCounter, HasAuthority() ? TEXT("authority") : TEXT("client"), *GetName(),
							Nozzle->X, Nozzle->Y, Nozzle->Z, HandWorld.X, HandWorld.Y, HandWorld.Z,
							FVector::Distance(HandWorld, PriorGrip)));
					}
				}
#endif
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
	HeroIdleWeight = 1.f;
	HeroWalkWeight = 0.f;
	HeroRunClipWeight = 0.f;
	HitReactAge = -1.f;
	HitReactStrength = 0.f;
	HitReactCooldown = 0.f;
	LastPresentedHp = Hp;
	HeroAttackTime = 50.f / 24.f;
	HeroEvadeTime = 75.f / 24.f;
	const FString ClipTrace = bHeroSeparateClips
		? FString::Printf(TEXT("idle:%s,walk:%s,run:%s"), *GetNameSafe(HeroIdleClip), *GetNameSafe(HeroWalkClip), *GetNameSafe(HeroRunClip))
		: GetNameSafe(Timeline);
	WS2PackageTrace::Write(FString::Printf(
		TEXT("HERO RIG hero=%s mesh=%s clip=%s height=%.1f grip=%s forwardYaw=%.1f source=%s separateClips=%d clips=%d"),
		*HeroId, *GetNameSafe(Mesh), *ClipTrace, Height, *WeaponGripBone(*HeroRig).ToString(), HeroRigForwardYaw,
		bMeshy ? TEXT("meshy") : TEXT("blender"), bHeroSeparateClips ? 1 : 0,
		bHeroSeparateClips ? 3 : (Timeline ? 1 : 0)));
}

void AWS2PlayerPawn::UpdateHeroRig(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion,
	bool bMoving, bool bEvading, bool bAttack, float AttackPhase, float DeltaSeconds)
{
	if (!HeroRig->GetSkeletalMeshAsset() || (!HeroRigTimeline && !bHeroSeparateClips))
	{
		return;
	}

	const float Dt = FMath::Max(0.f, DeltaSeconds);
	const float CycleLength = 23.f / 24.f;
	const bool bGaitMoving = bMoving || bEvading;
	if (bGaitMoving && !bHeroGaitWasMoving)
	{
		// Start the run on the contact pose instead of mid-stride.
		HeroLocomotionClock = 0.f;
	}
	bHeroGaitWasMoving = bGaitMoving;
	HeroLocomotionClock = FMath::Fmod(HeroLocomotionClock +
		Dt * WS2CharacterMotion::GaitPlayRate(bGaitMoving, bEvading ? FMath::Max(VisualSpeed, 694.f) : VisualSpeed),
		CycleLength);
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

	const FVector2D FacingDir = Facing.GetSafeNormal();
	const FVector2D Right(-FacingDir.Y, FacingDir.X);
	const float ForwardDot = FVector2D::DotProduct(LastEvadeHeading, FacingDir);
	const float RightDot = FVector2D::DotProduct(LastEvadeHeading, Right);
	const float HitPulse = CurrentHitReactPulse();
	const float HitSide = HitRollSide(*this);
	const float ExtraPitch = VisualLeanPitch + WS2CharacterMotion::EvadeLeanPitch(HeroEvadeWeight, ForwardDot)
		+ WS2StageThree::HitReactPitchDegrees * HitPulse;
	const float ExtraRoll = VisualLeanRoll + WS2CharacterMotion::EvadeLeanRoll(HeroEvadeWeight, RightDot)
		+ WS2StageThree::HitReactRollDegrees * HitPulse * HitSide;
	const FVector RigLocation = HeroRigBaseLocation + FVector(Right.X, Right.Y, 0.0) * VisualSway
		- FVector(FacingDir.X, FacingDir.Y, 0.0) * (WS2StageThree::HitReactBackCm * HitPulse);
	const float ExtraZ = VisualBob - WS2StageThree::HitReactDipCm * HitPulse;
	// Keep one pose without cosmetic lean. Gameplay emitters and the eye beam use
	// this pose; only the rendered rig and the held weapon use the leaned one.
	StableHeroRigTransform = RigPose(HeroRigBaseLocation, HeroRig->GetRelativeScale3D(), Facing, Motion, HeroRigForwardYaw);
	bStableHeroRigValid = true;
	HeroRig->SetRelativeTransform(RigPose(RigLocation, HeroRig->GetRelativeScale3D(), Facing, Motion, HeroRigForwardYaw,
		ExtraPitch, ExtraRoll, ExtraZ));

	// Dev proof: report the stable gameplay origins next to the leaned visual
	// socket. The delta must grow with the cosmetic motion, while the stable
	// values stay on the un-leaned pose.
	static const bool bTraceOrigin = FParse::Param(FCommandLine::Get(), TEXT("ws2origintrace"));
	static double LastOriginTraceAt = -1.0;
	const double OriginNow = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (bTraceOrigin && OriginNow - LastOriginTraceAt >= 0.25)
	{
		LastOriginTraceAt = OriginNow;
		const FVector2D TraceDir = Facing.GetSafeNormal();
		const FVector Aim = FVector(TraceDir, 0.0) * 9.0;
		const FName Head(TEXT("Head"));
		const FVector StableEye = GetEyeBeamOrigin(TraceDir);
		const FVector VisualEye = HeroRig->GetBoneIndex(Head) != INDEX_NONE
			? HeroRig->GetSocketLocation(Head) + FVector(0.0, 0.0, 7.0) + Aim
			: GetActorLocation() + FVector(0.0, 0.0, 89.0) + Aim;
		const FTransform Anchor = VisualAnchor ? VisualAnchor->GetComponentTransform() : GetActorTransform();
		const TOptional<FVector> StableGrip = HeroRigGrip(Facing, Motion, false);
		const TOptional<FVector> VisualGrip = HeroRigGrip(Facing, Motion, true);
		const FVector StableGripWorld = StableGrip.IsSet() ? Anchor.TransformPosition(StableGrip.GetValue()) : FVector::ZeroVector;
		const FVector VisualGripWorld = VisualGrip.IsSet() ? Anchor.TransformPosition(VisualGrip.GetValue()) : FVector::ZeroVector;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("HERO ORIGIN pawn=%s eyeStable=(%.2f,%.2f,%.2f) eyeVisual=(%.2f,%.2f,%.2f) eyeDelta=%.3f "
				"gripStable=(%.2f,%.2f,%.2f) gripVisual=(%.2f,%.2f,%.2f) gripDelta=%.3f bob=%.2f leanPitch=%.2f leanRoll=%.2f speed=%.1f moving=%d"),
			*GetName(), StableEye.X, StableEye.Y, StableEye.Z, VisualEye.X, VisualEye.Y, VisualEye.Z,
			FVector::Distance(StableEye, VisualEye), StableGripWorld.X, StableGripWorld.Y, StableGripWorld.Z,
			VisualGripWorld.X, VisualGripWorld.Y, VisualGripWorld.Z,
			StableGrip.IsSet() && VisualGrip.IsSet() ? FVector::Distance(StableGripWorld, VisualGripWorld) : -1.f,
			VisualBob, VisualLeanPitch, VisualLeanRoll, VisualSpeed, bMoving ? 1 : 0));
	}

	if (bHeroSeparateClips)
	{
		// The humanoid candidates have no combined timeline and no authored
		// attack/evade take. Their Idle/Walk/Run takes crossfade as weighted
		// sequencer tracks; standing, starting and sprinting read as one motion.
		if (UAnimSequencerInstance* Anim = Cast<UAnimSequencerInstance>(HeroRig->GetAnimInstance()))
		{
			const WS2StageThree::FLocomotionBlend Target = WS2StageThree::LocomotionBlend(bGaitMoving, bEvading, VisualSpeed);
			const float Rate = bEvading ? 16.f : (bGaitMoving ? 11.f : 8.5f);
			HeroIdleWeight = WS2StageThree::BlendWeight(HeroIdleWeight, Target.Idle, Rate, Dt);
			HeroWalkWeight = WS2StageThree::BlendWeight(HeroWalkWeight, Target.Walk, Rate, Dt);
			HeroRunClipWeight = WS2StageThree::BlendWeight(HeroRunClipWeight, Target.Run, Rate, Dt);
			const float Sum = FMath::Max(0.0001f, HeroIdleWeight + HeroWalkWeight + HeroRunClipWeight);
			const float StridePhase = FMath::Frac(HeroLocomotionClock / CycleLength);
			const float IdleLength = HasUsableIdle(HeroIdleClip) ? HeroIdleClip->GetPlayLength() : 0.f;
			const float WalkLength = HeroWalkClip ? HeroWalkClip->GetPlayLength() : 0.f;
			const float RunLength = HeroRunClip ? HeroRunClip->GetPlayLength() : 0.f;
			const float IdleTime = IdleLength > 0.f ? FMath::Fmod(VisualMotionTime * 0.8f, IdleLength) : 0.f;
			const float WalkTime = WalkLength > 0.f ? StridePhase * WalkLength : 0.f;
			const float RunTime = RunLength > 0.f ? StridePhase * RunLength : 0.f;
			Anim->UpdateAnimTrack(HeroIdleClip, 0, IdleTime, HeroIdleWeight / Sum, false);
			Anim->UpdateAnimTrack(HeroWalkClip, 1, WalkTime, HeroWalkWeight / Sum, false);
			Anim->UpdateAnimTrack(HeroRunClip, 2, RunTime, HeroRunClipWeight / Sum, false);
			HeroCurrentClip = nullptr;
		}
		else
		{
			// Single-node fallback for devices without the native blend instance.
			// The stand file has no authored idle take. The candidate ships a
			// one-frame walk-baked SK_*_Idle instead; it plays at a low rate while
			// standing. Walk/run still select normally.
			const bool bIdleUsable = HasUsableIdle(HeroIdleClip);
			UAnimSequence* Desired = bIdleUsable ? HeroIdleClip : HeroWalkClip;
			if (bEvading)
			{
				Desired = HeroRunClip ? HeroRunClip : HeroIdleClip;
			}
			else if (bMoving)
			{
				Desired = (VisualSpeed < 170.f && HeroWalkClip) ? HeroWalkClip : (HeroRunClip ? HeroRunClip : HeroIdleClip);
			}
			if (Desired)
			{
				if (HeroCurrentClip != Desired)
				{
					HeroCurrentClip = Desired;
					HeroRig->SetAnimationMode(EAnimationMode::AnimationSingleNode);
					HeroRig->PlayAnimation(Desired, true);
				}
				const float ReferenceSpeed = Desired == HeroWalkClip ? 140.f : 260.f;
				const float PlayRate = !bGaitMoving && !bIdleUsable ? 0.25f
					: (Desired == HeroIdleClip ? 0.8f : FMath::Clamp(VisualSpeed / ReferenceSpeed, 0.65f, 1.8f));
				HeroRig->SetPlayRate(PlayRate);
			}
		}
	}
	else if (UAnimSequencerInstance* Anim = Cast<UAnimSequencerInstance>(HeroRig->GetAnimInstance()))
	{
		// Keep some locomotion visible during a running attack. While standing,
		// the full attack can play; evade remains a full-body action. Exponential
		// weight approaches remove the velocity jump between hold and release.
		HeroRunWeight = WS2StageThree::BlendWeight(HeroRunWeight, bMoving ? 1.f : 0.f, bMoving ? 12.f : 9.f, Dt);
		const float AttackTarget = bAttack && !bEvading ? (bMoving ? 0.72f : 1.f) : 0.f;
		HeroAttackWeight = WS2StageThree::BlendWeight(HeroAttackWeight, AttackTarget, bAttack ? 16.f : 10.f, Dt);
		HeroEvadeWeight = WS2CharacterMotion::EvadeBlend(HeroEvadeWeight, bEvading, 22.f, 7.f, Dt);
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

TOptional<FVector> AWS2PlayerPawn::HeroRigGrip(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion, bool bCosmetic) const
{
	const TOptional<FVector> Local = ReadGripInRigSpace(*HeroRig);
	if (!Local.IsSet())
	{
		return {};
	}
	const FVector2D FacingDir = Facing.GetSafeNormal();
	const FVector2D Right(-FacingDir.Y, FacingDir.X);
	if (!bCosmetic)
	{
		const FTransform Stable = bStableHeroRigValid ? StableHeroRigTransform
			: RigPose(HeroRigBaseLocation, HeroRig->GetRelativeScale3D(), Facing, Motion, HeroRigForwardYaw);
		return Stable.TransformPosition(Local.GetValue());
	}
	const float HitPulse = CurrentHitReactPulse();
	const float HitSide = HitRollSide(*this);
	const float ExtraPitch = VisualLeanPitch + WS2CharacterMotion::EvadeLeanPitch(HeroEvadeWeight,
		FVector2D::DotProduct(LastEvadeHeading, FacingDir)) + WS2StageThree::HitReactPitchDegrees * HitPulse;
	const float ExtraRoll = VisualLeanRoll + WS2CharacterMotion::EvadeLeanRoll(HeroEvadeWeight,
		FVector2D::DotProduct(LastEvadeHeading, Right)) + WS2StageThree::HitReactRollDegrees * HitPulse * HitSide;
	const FVector RigLocation = HeroRigBaseLocation + FVector(Right.X, Right.Y, 0.0) * VisualSway
		- FVector(FacingDir.X, FacingDir.Y, 0.0) * (WS2StageThree::HitReactBackCm * HitPulse);
	return RigPose(RigLocation, HeroRig->GetRelativeScale3D(), Facing, Motion, HeroRigForwardYaw,
		ExtraPitch, ExtraRoll, VisualBob - WS2StageThree::HitReactDipCm * HitPulse).TransformPosition(Local.GetValue());
}

float AWS2PlayerPawn::CurrentHitReactPulse() const
{
	return HitReactAge >= 0.f
		? FMath::Clamp(HitReactStrength, 0.f, 1.f) * WS2StageThree::HitReactPulse(HitReactAge)
		: 0.f;
}

TOptional<FVector> AWS2PlayerPawn::HeroAimGrip(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion) const
{
	const TOptional<FVector> Local = ReadGripInRigSpace(*HeroRig);
	if (!Local.IsSet()) { return {}; }
	const FTransform Stable = bStableWeaponAimRigValid ? StableWeaponAimRigTransform
		: RigPose(HeroRigBaseLocation, HeroRig->GetRelativeScale3D(), Facing, Motion, HeroRigForwardYaw);
	return Stable.TransformPosition(Local.GetValue());
}

int32 AWS2PlayerPawn::HeroLocomotionFrame(bool bMoving) const
{
	const FIntPoint Clip = HeroVat->Clip(bMoving ? TEXT("run") : TEXT("idle"), FIntPoint(0, 1));
	const int64 Frame = FMath::FloorToInt64(GetWorld()->GetTimeSeconds() * HeroVat->Fps);
	return Clip.X + static_cast<int32>(Frame % FMath::Max(Clip.Y, 1));
}

FTransform AWS2PlayerPawn::MakeHeroVisualPose(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion, bool bCosmetic) const
{
	const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Facing.Y, Facing.X));
	FVector Location = BodyCarryLocation;
	double VisualYaw = Yaw;
	const FVector2D Right(-Facing.Y, Facing.X);
	if (bHeroHandPose)
	{
		// The rig faces local +Y. Move the visual body through the recoil so its hand stays on the grip.
		VisualYaw -= 90.0;
		const FVector2D Shift = -Facing * Motion.Back + Right * Motion.Side;
		Location += FVector(Shift.X, Shift.Y, Motion.Lift);
	}
	if (bCosmetic)
	{
		// Visual-only weight: the collision capsule and the aim direction never move.
		const float HitPulse = CurrentHitReactPulse();
		const float HitSide = HitRollSide(*this);
		Location += FVector(Right.X, Right.Y, 0.0) * VisualSway;
		Location -= FVector(Facing.X, Facing.Y, 0.0) * (WS2StageThree::HitReactBackCm * HitPulse);
		Location.Z += VisualBob - WS2StageThree::HitReactDipCm * HitPulse;
		return FTransform(FRotator(Motion.BodyPitch + VisualLeanPitch + WS2StageThree::HitReactPitchDegrees * HitPulse,
			VisualYaw, Motion.BodyRoll + VisualLeanRoll + WS2StageThree::HitReactRollDegrees * HitPulse * HitSide),
			Location, Body->GetRelativeScale3D());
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

void AWS2PlayerPawn::UpdateVisualMotion(float DeltaSeconds, bool bMoving, bool bEvading, const FVector2D& Facing, float MeasuredSpeed)
{
	const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.1f);
	if (Dt <= 0.f)
	{
		return;
	}
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Facing.Y, Facing.X));
	if (!bVisualMotionReady)
	{
		bVisualMotionReady = true;
		VisualFacingYaw = Yaw;
	}
	const float DeltaYaw = FMath::UnwindDegrees(Yaw - VisualFacingYaw);
	VisualFacingYaw = Yaw;
	VisualTurnRate = FMath::FInterpTo(VisualTurnRate, FMath::Clamp(DeltaYaw / Dt, -1080.f, 1080.f), Dt, 10.f);

	VisualMotionTime += Dt;
	const float PreviousSpeed = VisualSpeed;
	const float TargetSpeed = (bMoving || bEvading) ? FMath::Min(MeasuredSpeed, 1000.f) : 0.f;
	VisualSpeed = FMath::FInterpTo(VisualSpeed, TargetSpeed, Dt, (bMoving || bEvading) ? 12.f : 8.f);
	const float Accel = FMath::Clamp((VisualSpeed - PreviousSpeed) / Dt, -3000.f, 3000.f);

	const bool bGaitMoving = bMoving || bEvading;
	const bool bWasMoving = bVisualWasMoving;
	if (bGaitMoving && !bWasMoving)
	{
		// Start the run on the contact pose instead of mid-stride.
		VisualGaitPhase = 0.f;
	}
	bVisualWasMoving = bGaitMoving;
	VisualGaitPhase = WS2CharacterMotion::AdvancePhase(VisualGaitPhase,
		WS2CharacterMotion::GaitPlayRate(bGaitMoving, bEvading ? FMath::Max(VisualSpeed, 694.f) : VisualSpeed), Dt);

	if (bEvading)
	{
		EvadeRecoveryAge = -1.f;
	}
	else
	{
		if (bVisualWasEvading)
		{
			EvadeRecoveryAge = 0.f;
		}
		if (EvadeRecoveryAge >= 0.f)
		{
			EvadeRecoveryAge += Dt;
			if (EvadeRecoveryAge >= 0.20f)
			{
				EvadeRecoveryAge = -1.f;
			}
		}
	}
	bVisualWasEvading = bEvading;

	if (bGaitMoving)
	{
		StopSettleAge = -1.f;
	}
	else if (bWasMoving)
	{
		StopSettleAge = 0.f;
	}
	else if (StopSettleAge >= 0.f)
	{
		StopSettleAge += Dt;
		if (StopSettleAge >= 0.24f)
		{
			StopSettleAge = -1.f;
		}
	}

	const float SpeedAlpha = FMath::Clamp(VisualSpeed / WS2CharacterMotion::BaseMoveSpeed, 0.f, 1.f);
	const float Stop = StopSettleAge >= 0.f ? WS2CharacterMotion::StopDip(StopSettleAge) : 0.f;
	const float EvadeRecovery = EvadeRecoveryAge >= 0.f ? WS2CharacterMotion::StopDip(EvadeRecoveryAge, 0.20f) : 0.f;
	// A hero without a usable rig (static mesh body) relies on this procedural
	// pose alone, so its run cycle gets a clearly stronger bounce, lean and roll.
	const bool bStaticBody = !HeroRig || !HeroRig->GetSkeletalMeshAsset();
	const float GaitBoost = bStaticBody ? 1.85f : 1.f;
	const float TargetBob = WS2CharacterMotion::FootfallLift(VisualGaitPhase) * 1.25f * GaitBoost * SpeedAlpha
		+ WS2CharacterMotion::IdleSway(VisualMotionTime, IdlePhaseOffset) * 0.30f * (1.f - SpeedAlpha)
		+ (bStaticBody ? FMath::Abs(FMath::Sin(VisualGaitPhase * UE_TWO_PI)) * 1.6f * SpeedAlpha : 0.f)
		+ (bEvading ? 0.4f : 0.f) - Stop * 1.0f - EvadeRecovery * 0.8f;
	VisualBob = FMath::FInterpTo(VisualBob, FMath::Clamp(TargetBob, -0.9f, bStaticBody ? 3.2f : 1.8f), Dt, 16.f);

	const float TargetRoll = WS2CharacterMotion::TurnRoll(VisualTurnRate)
		+ (bStaticBody ? WS2CharacterMotion::BodySway(VisualGaitPhase) * 1.8f * SpeedAlpha : 0.f);
	VisualLeanRoll = FMath::FInterpTo(VisualLeanRoll, TargetRoll, Dt, 9.f);
	const float TargetPitch = WS2CharacterMotion::AccelerationPitch(Accel) - Stop * 2.2f - EvadeRecovery * 1.5f
		- (bStaticBody ? 6.5f * SpeedAlpha : 0.f);
	VisualLeanPitch = FMath::FInterpTo(VisualLeanPitch, TargetPitch, Dt, 8.f);
	VisualSway = FMath::FInterpTo(VisualSway,
		WS2CharacterMotion::BodySway(VisualGaitPhase) * 0.55f * SpeedAlpha, Dt, 14.f);

	static const bool bTraceMotion = FParse::Param(FCommandLine::Get(), TEXT("ws2charactermotiontrace"));
	if (bTraceMotion && FMath::Fmod(VisualMotionTime, 0.25f) < Dt)
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("HERO MOTION role=%s pawn=%s hero=%s speed=%.1f gait=%.3f bob=%.2f pitch=%.2f roll=%.2f evade=%d moving=%d bodyYaw=%.1f aimYaw=%.1f forwardYaw=%.1f idleW=%.2f walkW=%.2f runW=%.2f hit=%.2f"),
			HasAuthority() ? TEXT("authority") : TEXT("client"), *GetName(), *HeroId,
			VisualSpeed, VisualGaitPhase, VisualBob, VisualLeanPitch, VisualLeanRoll,
			bEvading ? 1 : 0, bMoving ? 1 : 0, BodyFacingYaw,
			FMath::RadiansToDegrees(FMath::Atan2(AimDir.Y, AimDir.X)), HeroRigForwardYaw,
			HeroIdleWeight, HeroWalkWeight, HeroRunClipWeight, CurrentHitReactPulse()));
	}
}

void AWS2PlayerPawn::RememberBodyMovement(const FVector2D& WorldDisplacement)
{
	if (WorldDisplacement.ContainsNaN() || WorldDisplacement.IsNearlyZero(0.01)) { return; }
	const FVector2D Direction = WorldDisplacement.GetSafeNormal();
	if (HasAuthority()) { ReplicatedBodyMoveDirection = Direction; }
	if (IsLocallyControlled()) { LocalBodyMoveDirection = Direction; }
}

FVector2D AWS2PlayerPawn::BodyFacingDirection() const
{
	const double Radians = FMath::DegreesToRadians(static_cast<double>(BodyFacingYaw));
	return FVector2D(FMath::Cos(Radians), FMath::Sin(Radians));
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
	const float MeasuredSpeed = DeltaSeconds > KINDA_SMALL_NUMBER
		? static_cast<float>(FMath::Sqrt(DistanceSquared) / DeltaSeconds) : 0.f;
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

	// Short body flinch after real HP loss. It is cosmetic only: the stable
	// rig transform and the gameplay emitters stay on the un-leaned pose.
	if (LastPresentedHp < 0.f)
	{
		LastPresentedHp = Hp;
	}
	if (HitReactCooldown > 0.f)
	{
		HitReactCooldown = FMath::Max(0.f, HitReactCooldown - DeltaSeconds);
	}
	const float HpDrop = LastPresentedHp - Hp;
	LastPresentedHp = Hp;
	if (bDown)
	{
		HitReactAge = -1.f;
		HitReactStrength = 0.f;
	}
	else if (HpDrop > 0.25f && HitReactCooldown <= 0.f)
	{
		HitReactAge = 0.f;
		HitReactStrength = FMath::Clamp(0.35f + (HpDrop / FMath::Max(1.f, MaxHp)) * 5.f, 0.35f, 1.f);
		HitReactCooldown = 0.11f;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("HERO HIT REACT pawn=%s hero=%s drop=%.2f strength=%.2f hp=%.1f maxHp=%.1f"),
			*GetName(), *HeroId, HpDrop, HitReactStrength, Hp, MaxHp));
	}
	if (HitReactAge >= 0.f)
	{
		HitReactAge += DeltaSeconds;
#if !UE_BUILD_SHIPPING
		// Verification-only: capture the flinch near its peak from the close-up
		// character camera when `-ws2stage3hitshot=<file>` is set.
		static const FString HitShotPath = []()
		{
			FString Value;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2stage3hitshot="), Value) && !Value.IsEmpty())
			{
				return FPaths::ConvertRelativePathToFull(Value);
			}
			return FString();
		}();
		static bool bHitShotTaken = false;
		if (!HitShotPath.IsEmpty() && !bHitShotTaken && IsLocallyControlled()
			&& GetWorld() && GetWorld()->GetTimeSeconds() >= 8.0
			&& HitReactAge >= 0.07f && !FScreenshotRequest::IsScreenshotRequested())
		{
			bHitShotTaken = true;
			FScreenshotRequest::RequestScreenshot(HitShotPath, true, false);
			WS2PackageTrace::Write(FString::Printf(TEXT("STAGE3 HIT SHOT path=%s age=%.3f pulse=%.3f"),
				*HitShotPath, HitReactAge, CurrentHitReactPulse()));
		}
#endif
		if (HitReactAge >= WS2StageThree::HitReactDuration)
		{
			HitReactAge = -1.f;
			HitReactStrength = 0.f;
		}
	}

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
		const FString RecipeId = GetFusionRecipeIdForSlot(WeaponFireView.WeaponSlot);
		if (!RecipeId.IsEmpty())
		{
			BodyPoseStyle = WS2WeaponVisual::FusionStyleFor(RecipeId, BodyPoseStyle);
		}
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
	// Inputs have already been transformed to world movement and collision has
	// been resolved. The owner uses local prediction; observers use the
	// authority's replicated direction. Stopping holds the last real movement.
	const FVector2D Desired = IsLocallyControlled() ? LocalBodyMoveDirection : ReplicatedBodyMoveDirection;
	// Running faces the real movement. Standing turns the hero toward the live
	// aim, so he squares up to the enemies the weapon ring is tracking.
	const FVector2D DesiredFacing = (!bMoving && bCanMove && !AimDir.IsNearlyZero()) ? AimDir : Desired;
	if (!DesiredFacing.ContainsNaN() && !DesiredFacing.IsNearlyZero())
	{
		const float DesiredYaw = FMath::RadiansToDegrees(FMath::Atan2(DesiredFacing.Y, DesiredFacing.X));
		BodyFacingYaw = FMath::FixedTurn(BodyFacingYaw, DesiredYaw, 720.f * FMath::Clamp(DeltaSeconds, 0.f, 0.1f));
	}
	const FVector2D Facing = BodyFacingDirection();
	UpdateVisualMotion(DeltaSeconds, bMoving, bEvading, Facing, MeasuredSpeed);
	Body->SetRelativeTransform(MakeHeroVisualPose(Facing, Pose));
	const bool bAbilityPose = bCanMove && !bEvading && HeroAbilityCue.EndTime > HeroAbilityCue.StartTime
		&& HeroAbilityNow() >= HeroAbilityCue.StartTime
		&& HeroAbilityNow() < HeroAbilityCue.EndTime;
	const float AbilityPhase = bAbilityPose ? (HeroAbilityNow() - HeroAbilityCue.StartTime) / (HeroAbilityCue.EndTime - HeroAbilityCue.StartTime) : 0.f;
	const float RigPhase = WeaponFireView.bDartWindup && bAttack ? FMath::GetMappedRangeValueClamped(
		FVector2D(-0.07f, 0.0f), FVector2D(0.04f, 0.47f), Age) : (bAttack && AttackId == TEXT("dart") ? 0.47f + 0.53f * Phase : Phase);
	UpdateHeroRig(Facing, Pose, bMoving, bEvading, bAttack || bAbilityPose, bAbilityPose ? AbilityPhase : RigPhase, DeltaSeconds);
	if (bStableHeroRigValid)
	{
		const FVector2D AimFacing = ResolveWeaponFacing(AttackId, Phase);
		StableWeaponAimRigTransform = RigPose(HeroRigBaseLocation, HeroRig->GetRelativeScale3D(), AimFacing, Pose, HeroRigForwardYaw);
		bStableWeaponAimRigValid = true;
	}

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
