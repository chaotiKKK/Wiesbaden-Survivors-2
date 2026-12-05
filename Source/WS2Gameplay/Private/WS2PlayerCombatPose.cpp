#include "WS2PlayerPawn.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2PackageTrace.h"
#include "WS2HeroHandPose.h"
#include "WS2WeaponVisualProfile.h"

namespace
{
	const FName HeroGripBone(TEXT("grip_r"));
	const FName MeshyHandBone(TEXT("RightHand"));

	FName WeaponGripBone(const USkeletalMeshComponent& Rig)
	{
		return Rig.GetBoneIndex(HeroGripBone) != INDEX_NONE ? HeroGripBone : MeshyHandBone;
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
	if (HeroId == TEXT("leonidas"))
	{
		Name = TEXT("Leonidas");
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
		const FString MeshyRoot = FString::Printf(TEXT("%s/Meshy/%s"), *LegacyRoot, Name);
		const FString Package = FString::Printf(TEXT("SK_%s"), Name);
		if (HeroId == TEXT("leonidas") || HeroId == TEXT("sylvia") || HeroId == TEXT("sebbo") ||
			HeroId == TEXT("scharfschuetze"))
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
	HeroRig->SetSkeletalMeshAsset(bReady ? Mesh : nullptr);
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
	HeroRig->PlayAnimation(Timeline, false);
	HeroRig->SetPlayRate(0.f);
	HeroLocomotionClock = 0.f;
	HeroRigBlendTime = 0.f;
	WS2PackageTrace::Write(FString::Printf(TEXT("HERO RIG hero=%s mesh=%s clip=%s height=%.1f grip=%d source=%s"),
		*HeroId, *GetNameSafe(Mesh), *GetNameSafe(Timeline), Height, HeroRig->GetBoneIndex(WeaponGripBone(*HeroRig)),
		bMeshy ? TEXT("meshy") : TEXT("blender")));
}

void AWS2PlayerPawn::UpdateHeroRig(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion,
	bool bMoving, bool bEvading, bool bAttack, float AttackPhase, float DeltaSeconds)
{
	UAnimSingleNodeInstance* Anim = HeroRig->GetSingleNodeInstance();
	if (!HeroRig->GetSkeletalMeshAsset() || !Anim)
	{
		return;
	}

	HeroLocomotionClock += DeltaSeconds * (bMoving ? 1.55f : 0.72f);
	HeroRigBlendTime = bEvading ? FMath::Min(0.67f, HeroRigBlendTime + DeltaSeconds * 3.17f) : 0.f;
	const float Cycle = FMath::Fmod(HeroLocomotionClock, 23.f / 24.f);
	float PoseTime = bMoving ? 25.f / 24.f + Cycle : Cycle;
	if (bEvading)
	{
		PoseTime = 75.f / 24.f + HeroRigBlendTime;
	}
	else if (bAttack)
	{
		PoseTime = 50.f / 24.f + AttackPhase * 23.f / 24.f;
	}

	HeroRig->SetRelativeTransform(RigPose(HeroRigBaseLocation, HeroRig->GetRelativeScale3D(), Facing, Motion));
	Anim->SetPosition(PoseTime, false);
}

TOptional<FVector> AWS2PlayerPawn::HeroRigGrip(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion) const
{
	const USkeletalMesh* Mesh = HeroRig->GetSkeletalMeshAsset();
	if (!Mesh)
	{
		return {};
	}
	const FName Grip = WeaponGripBone(*HeroRig);
	if (HeroRig->GetBoneIndex(Grip) == INDEX_NONE)
	{
		return {};
	}
	const FVector Local = HeroRig->GetSocketTransform(Grip, RTS_Component).GetLocation();
	const FBoxSphereBounds Bounds = Mesh->GetImportedBounds();
	const FBox Reachable = Bounds.GetBox().ExpandBy(Bounds.BoxExtent.Z * 0.5);
	if (!Reachable.IsInsideOrOn(Local))
	{
		return {};
	}
	return RigPose(HeroRigBaseLocation, HeroRig->GetRelativeScale3D(), Facing, Motion).TransformPosition(Local);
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

	const FVector Location = GetActorLocation();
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
