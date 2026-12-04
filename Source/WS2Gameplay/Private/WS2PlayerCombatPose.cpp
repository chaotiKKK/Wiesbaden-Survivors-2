#include "WS2PlayerPawn.h"

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2PackageTrace.h"
#include "WS2HeroHandPose.h"
#include "WS2WeaponVisualProfile.h"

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
