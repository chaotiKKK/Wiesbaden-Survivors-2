#include "WS2PlayerPawn.h"
#include "WS2ProofCompat.h"
#include "WS2WeaponFusion.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WS2Dart.h"
#include "WS2GameState.h"
#include "WS2HeroHandPose.h"
#include "WS2PackageTrace.h"
#include "WS2StageThreeMotion.h"
#include "WS2WeaponComponent.h"
#include "WS2WeaponVisualProfile.h"
#include "WS2WeaponSlotPresentation.h"

namespace
{
	bool TraceWeaponPresentation()
	{
		static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponvisualtrace"));
		return bTrace;
	}

	bool UseAnimatedGrip()
	{
		static const bool bOldMount = FParse::Param(FCommandLine::Get(), TEXT("ws2legacygripmount"));
		return !bOldMount;
	}

	FTransform HeldWeaponPose(const UStaticMeshComponent* Body, const FVector2D& Facing,
		const WS2WeaponVisual::FAttackPose& Pose, const TOptional<FVector>& Hand,
		const FTransform* StableBody = nullptr)
	{
		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Facing.Y, Facing.X));
		const FRotator Rotation = WS2WeaponVisual::HeldRotation(Yaw, Pose);
		if (Hand.IsSet() && UseAnimatedGrip())
		{
			return FTransform(Rotation, Hand.GetValue(), FVector(0.58f));
		}

		const FVector BodyLocation = StableBody ? StableBody->GetLocation()
			: (Body ? Body->GetRelativeLocation() : FVector::ZeroVector);
		const FVector BodyScale = StableBody ? StableBody->GetScale3D()
			: (Body ? Body->GetRelativeScale3D() : FVector::OneVector);
		const double Top = Body && Body->GetStaticMesh()
			? BodyLocation.Z + Body->GetStaticMesh()->GetBounds().BoxExtent.Z * BodyScale.Z
			: 68.0;
		const FVector2D Right(-Facing.Y, Facing.X);
		const FVector2D At = Facing * (12.0 - Pose.Back) + Right * (16.0 + Pose.Side);
		return FTransform(Rotation,
			FVector(At.X, At.Y, FMath::Clamp(Top * 0.58, 32.0, 86.0) + Pose.Lift), FVector(0.58f));
	}

	void PresentExposedBlade(const FString& Id, UStaticMeshComponent& Weapon, const FVector& Torso,
		APlayerController& View, float Phase, int8& TurnSide)
	{
		const FVector Grip = Weapon.GetComponentLocation();
		FVector2D GripPixel;
		FVector2D TorsoPixel;
		if (!View.ProjectWorldLocationToScreen(Grip, GripPixel) || !View.ProjectWorldLocationToScreen(Torso, TorsoPixel))
		{
			return;
		}

		// Choose a follow-through away from the torso in the actual local view.
		// The hand origin and the authority's hit arc are independent of this turn.
		const FVector2D Gap = GripPixel - TorsoPixel;
		const FVector2D Outward = Gap.SizeSquared() >= 16.0 ? Gap.GetSafeNormal() : FVector2D(0.94, 0.342);
		const double Length = Weapon.GetStaticMesh()->GetBoundingBox().Max.X * Weapon.GetComponentScale().X;
		const FRotator Original = Weapon.GetComponentRotation();
		const auto FacingScore = [&](const FRotator& Rotation, FVector2D& Tip)
		{
			if (!View.ProjectWorldLocationToScreen(Grip + Rotation.Vector() * Length, Tip))
			{
				return -1.0;
			}
			return FVector2D::DotProduct((Tip - GripPixel).GetSafeNormal(), Outward);
		};
		FVector2D OriginalTip = GripPixel;
		const double Before = FacingScore(Original, OriginalTip);
		FRotator Presented = Original;
		const double FollowThrough = 1.0 - FMath::SmoothStep(0.68, 1.0, static_cast<double>(Phase));
		const double Visibility = FMath::SmoothStep(0.0, 0.95, 0.32 - Before);
		if (Visibility > 0.0)
		{
			constexpr double MaximumTurn = 104.0;
			if (TurnSide == 0)
			{
				FVector2D Candidate;
				const double Left = FacingScore(FRotator(Original.Pitch, Original.Yaw - MaximumTurn, Original.Roll), Candidate);
				const double Right = FacingScore(FRotator(Original.Pitch, Original.Yaw + MaximumTurn, Original.Roll), Candidate);
				TurnSide = Right >= Left ? 1 : -1;
			}
			Presented.Yaw += TurnSide * MaximumTurn * FMath::Sqrt(Visibility) * FollowThrough;
		}
		const double FaceTurn = Id == TEXT("kettensaege") ? 23.0 : 13.0;
		Presented.Roll += FaceTurn * FollowThrough;
		Weapon.SetWorldRotation(Presented);

		static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2bladevisibilitytrace"));
		if (!bTrace)
		{
			return;
		}
		FVector2D TipPixel = GripPixel;
		const double After = FacingScore(Presented, TipPixel);
		const AWS2GameState* State = View.GetWorld()->GetGameState<AWS2GameState>();
		WS2PackageTrace::Write(FString::Printf(
			TEXT("BLADE VIEW id=%s phase=%.3f alive=%d before=%.3f after=%.3f grip=(%.1f,%.1f) body=(%.1f,%.1f) tip=(%.1f,%.1f)"),
			*Id, Phase, State ? State->AliveEnemies : 0, Before, After,
			GripPixel.X, GripPixel.Y, TorsoPixel.X, TorsoPixel.Y, TipPixel.X, TipPixel.Y));
		static const FString ShotStem = []
		{
			FString Value;
			FParse::Value(FCommandLine::Get(), TEXT("ws2bladeshots="), Value);
			return Value;
		}();
		static TSet<FString> Captured;
		if (!ShotStem.IsEmpty() && !Captured.Contains(Id) && Phase >= 0.22f && Phase <= 0.62f
			&& After >= 0.36 && Before < 0.28 && !FScreenshotRequest::IsScreenshotRequested())
		{
			Captured.Add(Id);
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%s.png"), *ShotStem, *Id), true, false);
		}
	}

	constexpr float HeldWeaponScale = 0.58f;
	constexpr float RingWeaponScale = 0.50f;

	bool UseStageThreeProofHandWeapon()
	{
		static const bool bRequested = []()
		{
			FString Prefix;
			return FParse::Param(FCommandLine::Get(), TEXT("ws2stage3view"))
				|| (FParse::Value(FCommandLine::Get(), TEXT("ws2stage3poseshots="), Prefix) && !Prefix.IsEmpty());
		}();
		return bRequested;
	}

	bool ShouldDockActiveWeaponInHand(int32 HeldSlot, const TArray<FName>& CarriedIds)
	{
		// A lone weapon is carried in the hero's right hand. The proof lens keeps
		// that hand dock even when the test loadout fills all six ring slots; a
		// full loadout keeps every slot on the separated ring.
		if (HeldSlot == INDEX_NONE || UseStageThreeProofHandWeapon())
		{
			return true;
		}
		int32 Occupied = 0;
		for (const FName& Id : CarriedIds)
		{
			if (!Id.IsNone())
			{
				++Occupied;
			}
		}
		return Occupied <= 1;
	}

	// The loadout ring is locked to the body: it turns with the hero, while
	// every barrel follows the live aim. Slot 0 rides beside the weapon hand so
	// the primary reads as carried instead of parked on a separate platform.
	FVector2D WeaponRingDirection(int32 Slot, const FVector2D& BodyFacing)
	{
		// Slot 0 is docked at the hand; slots 1-5 fill the opposite flank and
		// the front/back pairs so every pair keeps a wide, readable spacing.
		static const double Angles[] = { -90.0, -30.0, 30.0, 150.0, -150.0, 90.0 };
		const int32 Index = ((Slot % 6) + 6) % 6;
		const double Angle = FMath::DegreesToRadians(Angles[Index]);
		const FVector2D Forward = BodyFacing.IsNearlyZero() ? FVector2D(1.0, 0.0) : BodyFacing.GetSafeNormal();
		const FVector2D Right(-Forward.Y, Forward.X);
		return Forward * FMath::Cos(Angle) + Right * FMath::Sin(Angle);
	}

	float RingHandHeight(const FVector& RigBaseLocation)
	{
		return FMath::Clamp(static_cast<float>(RigBaseLocation.Z) * 0.92f, 46.f, 68.f);
	}

	FLinearColor WeaponFlatColor(const FString& Id, EWS2WeaponStyle Style, const FString& RecipeId = FString())
	{
		FLinearColor Color = RecipeId.IsEmpty() ? WS2WeaponVisual::WeaponColor(Id, Style)
			: WS2WeaponVisual::FusionTint(RecipeId, Style);
		// Keep the authored hue but make it read as a colour, not a white
		// silhouette: the old lift washed pale swatches out under the arena light.
		FLinearColor Hsv = Color.LinearRGBToHSV();
		Hsv.G = FMath::Max(Hsv.G, 0.94f);
		Hsv.B = FMath::Clamp(Hsv.B, 0.45f, 0.72f);
		Color = Hsv.HSVToLinearRGB();
		Color.A = 1.f;
		return Color;
	}

	void ApplyWeaponTint(UStaticMeshComponent* Component, const FString& Id, EWS2WeaponStyle Style,
		const FString& RecipeId = FString())
	{
		if (!Component || !Component->GetStaticMesh())
		{
			return;
		}
		static TStrongObjectPtr<UMaterialInterface> FlatMaterial;
		if (!FlatMaterial.IsValid())
		{
			// Lit tint material: the shared M_WS2Color is unlit and pale authored
			// weapon colours bloomed to white under the arena exposure.
			FlatMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2WeaponTint.M_WS2WeaponTint")));
			if (!FlatMaterial.IsValid())
			{
				FlatMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color")));
			}
		}
		if (!FlatMaterial.IsValid())
		{
			return;
		}
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(FlatMaterial.Get(), Component);
		if (!Mid)
		{
			return;
		}
		const FLinearColor Tint = WeaponFlatColor(Id, Style, RecipeId);
		Mid->SetVectorParameterValue(TEXT("Color"), Tint);
		const int32 Slots = Component->GetStaticMesh()->GetStaticMaterials().Num();
		for (int32 Slot = 0; Slot < Slots; ++Slot)
		{
			Component->SetMaterial(Slot, Mid);
		}
		Component->MarkRenderStateDirty();
		UE_LOG(LogTemp, Warning, TEXT("WS2 WEAPON TINT id=%s mesh=%s slots=%d material=%s color=(%.3f,%.3f,%.3f)"),
			*Id, *GetNameSafe(Component->GetStaticMesh()), Slots, *GetNameSafe(FlatMaterial.Get()),
			Tint.R, Tint.G, Tint.B);
	}

	FTransform WeaponRingPose(int32 Slot, const FVector2D& BodyFacing, const FVector2D& Aim,
		const WS2WeaponVisual::FAttackPose& Motion, float HoverTime, float HandHeight,
		float HitJolt, float SwapLift, const TOptional<FVector>& HandAnchor)
	{
		const FVector2D Body = BodyFacing.IsNearlyZero() ? FVector2D(1.0, 0.0) : BodyFacing.GetSafeNormal();
		const FVector2D Facing = Aim.IsNearlyZero() ? Body : Aim.GetSafeNormal();
		const FVector2D Right(-Facing.Y, Facing.X);
		const FVector2D BodyRight(-Body.Y, Body.X);
		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Facing.Y, Facing.X));
		if (HandAnchor.IsSet())
		{
			// The active weapon sits in the animated right hand. The hand anchor
			// already carries the rig pose, locomotion bob, lean and hit pulse, so
			// only the short local swap lift and a small weapon lag are added here.
			const FVector Hand = HandAnchor.GetValue();
			const double Hover = FMath::Sin(HoverTime * 2.3 + Slot * 1.37) * 0.6;
			FVector Position = Hand + FVector(0.0, 0.0, Hover + SwapLift - HitJolt * 0.8);
			Position -= FVector(Facing.X, Facing.Y, 0.0) * (HitJolt * 1.0);
			FRotator Rotation = WS2WeaponVisual::HeldRotation(Yaw, Motion);
			Rotation.Pitch -= HitJolt * 3.0 + (SwapLift / WS2StageThree::WeaponSwapLiftCm) * 2.5;
			Rotation.Roll += FMath::Sin(HoverTime * 1.7 + Slot * 0.9) * 0.6
				+ HitJolt * 2.0 * ((Slot & 1) ? 1.f : -1.f);
			return FTransform(Rotation, Position, FVector(RingWeaponScale));
		}
		// Weapons without a hand dock fan out on a body-locked ring around the
		// hero: every pair keeps a wide, readable spacing.
		const FVector2D Anchor = WeaponRingDirection(Slot, Body) * 56.0;
		const double Height = FMath::Clamp(HandHeight + 11.0, 58.0, 76.0);
		// Each floating weapon breathes on its own phase so the rack feels alive.
		const double Hover = FMath::Sin(HoverTime * 2.3 + Slot * 1.37) * 1.5;
		const double Drift = FMath::Sin(HoverTime * 1.1 + Slot * 2.11) * 0.7;
		const FVector2D Position = Anchor + BodyRight * Drift - Facing * Motion.Back + Right * Motion.Side
			- Facing * (HitJolt * WS2StageThree::HitReactBackCm);
		FRotator Rotation = WS2WeaponVisual::HeldRotation(Yaw, Motion);
		// A short flinch jolt tilts the barrel up and rolls the weapon ring; the
		// raise lift after a swap settles the new primary into the hand.
		Rotation.Pitch -= HitJolt * WS2StageThree::WeaponHitPitchDegrees;
		Rotation.Pitch -= (SwapLift / WS2StageThree::WeaponSwapLiftCm) * 2.5;
		Rotation.Roll += FMath::Sin(HoverTime * 1.7 + Slot * 0.9) * 1.1
			+ HitJolt * WS2StageThree::WeaponHitRollDegrees * ((Slot & 1) ? 1.f : -1.f);
		return FTransform(Rotation, FVector(Position.X, Position.Y,
			Height + Hover + Motion.Lift + SwapLift - HitJolt * WS2StageThree::WeaponHitDipCm), FVector(RingWeaponScale));
	}

}

int32 AWS2PlayerPawn::GetWeaponSlot(const UWS2WeaponComponent* Candidate) const
{
	for (int32 Slot = 0; Slot < Weapons.Num(); ++Slot)
	{
		if (Weapons[Slot] == Candidate) return Slot;
	}
	return INDEX_NONE;
}

int32 AWS2PlayerPawn::ResolveWeaponSlot(const FString& Id, int32 PreferredSlot) const
{
	const FName Key(*Id);
	if (CarriedWeaponIds.IsValidIndex(PreferredSlot) && CarriedWeaponIds[PreferredSlot] == Key) return PreferredSlot;
	return Key.IsNone() ? INDEX_NONE : CarriedWeaponIds.IndexOfByKey(Key);
}

FString AWS2PlayerPawn::GetPresentedWeaponId() const
{
	if (!WeaponFireView.WeaponId.IsNone())
	{
		return WeaponFireView.WeaponId.ToString();
	}
	if (!CarriedWeaponIds.IsEmpty() && !CarriedWeaponIds[0].IsNone())
	{
		return CarriedWeaponIds[0].ToString();
	}
	return Weapon ? Weapon->GetWeaponId() : FString();
}

FVector2D AWS2PlayerPawn::ResolveWeaponFacing(const FString& Id, float Phase)
{
	(void)Phase;
	if (WeaponFacingSequence != WeaponFireView.Sequence)
	{
		WeaponFacingSequence = WeaponFireView.Sequence;
		BladePresentationSide = 0;
	}
	// Every barrel follows the live aim, including after the recoil ends. The
	// stored shot direction is only a fallback for a missing aim vector.
	const FVector2D Aim = AimDir.GetSafeNormal();
	if (!Aim.IsNearlyZero())
	{
		return Aim;
	}
	if ((WeaponFireView.bDartWindup || WeaponFireView.FiredAt >= 0.f)
		&& WeaponFireView.WeaponId == FName(*Id) && !WeaponFireView.Direction.IsNearlyZero())
	{
		return WeaponFireView.Direction.GetSafeNormal();
	}
	return WS2WeaponSlotPresentation::Facing(CarriedWeaponFacings, ResolveWeaponSlot(Id, WeaponFireView.WeaponSlot), FName(*Id), AimDir);
}

void AWS2PlayerPawn::PrepareDartThrow(const FVector2D& Direction, float Delay, int32 Slot)
{
	WeaponFireView.WeaponId = FName(TEXT("dart"));
	WeaponFireView.WeaponSlot = ResolveWeaponSlot(TEXT("dart"), Slot);
	WeaponFireView.Direction = Direction;
	WeaponFireView.FiredAt = HeroAbilityNow() + Delay;
	WeaponFireView.bDartWindup = true;
	++WeaponFireView.Sequence;
	ForceNetUpdate();
}

void AWS2PlayerPawn::CancelDartThrow()
{
	if (WeaponFireView.bDartWindup)
	{
		WeaponFireView.bDartWindup = false;
		WeaponFireView.FiredAt = -1.f;
		ForceNetUpdate();
	}
}

void AWS2PlayerPawn::PlayWeaponAttack(const FString& Id, const FVector2D& Direction, EWS2WeaponStyle Style, int32 Slot)
{
	if (!HasAuthority())
	{
		return;
	}
	const bool bFinishDartThrow = WeaponFireView.bDartWindup && Id == TEXT("dart");
	WeaponFireView.WeaponId = FName(*Id);
	WeaponFireView.WeaponSlot = ResolveWeaponSlot(Id, Slot);
	WeaponFireView.Direction = Direction.IsNearlyZero() ? AimDir : Direction;
	WeaponFireView.FiredAt = HeroAbilityNow();
	if (CarriedWeaponFacings.IsValidIndex(WeaponFireView.WeaponSlot))
	{
		FWS2WeaponSlotFacing& SlotFacing = CarriedWeaponFacings[WeaponFireView.WeaponSlot];
		SlotFacing.WeaponId = WeaponFireView.WeaponId;
		SlotFacing.Direction = WeaponFireView.Direction.GetSafeNormal();
		SlotFacing.FiredAt = WeaponFireView.FiredAt;
	}
	WeaponFireView.bDartWindup = false;
	if (!bFinishDartThrow)
	{
		++WeaponFireView.Sequence;
	}
	ForceNetUpdate();
	MulticastPlaySfx(static_cast<uint8>(WS2WeaponVisual::SoundFor(Id, Style)), GetActorLocation());
}

void AWS2PlayerPawn::PresentWeaponId(const FString& Id, int32 Slot)
{
	// The eye beam has no barrel and must not turn the held model. It still
	// owns the presented slot, otherwise the previous weapon stays in hand.
	WeaponFireView.WeaponId = FName(*Id);
	WeaponFireView.WeaponSlot = ResolveWeaponSlot(Id, Slot);
	WeaponFireView.Direction = FVector2D::ZeroVector;
	WeaponFireView.FiredAt = -1.f;
	WeaponFireView.bDartWindup = false;
	++WeaponFireView.Sequence;
	ForceNetUpdate();
}

FVector AWS2PlayerPawn::GetEyeBeamOrigin(const FVector2D& Direction) const
{
	const FName Head(TEXT("Head"));
	FVector Location = GetActorLocation() + FVector(0.0, 0.0, 89.0);
	if (HeroRig->GetBoneIndex(Head) != INDEX_NONE)
	{
		const FVector HeadLocal = HeroRig->GetSocketTransform(Head, RTS_Component).GetLocation();
		const FTransform Stable = bStableWeaponAimRigValid ? StableWeaponAimRigTransform
			: (bStableHeroRigValid ? StableHeroRigTransform : HeroRig->GetRelativeTransform());
		const FVector Anchor = VisualAnchor ? VisualAnchor->GetComponentTransform().TransformPosition(
			Stable.TransformPosition(HeadLocal)) : Stable.TransformPosition(HeadLocal);
		Location = Anchor + FVector(0.0, 0.0, 7.0);
	}
	return Location + FVector(Direction.GetSafeNormal(), 0.0) * 9.0;
}

FVector AWS2PlayerPawn::GetWeaponEmitterWorld(const FString& Id, const FVector2D& Direction, EWS2WeaponStyle Style, int32 Slot)
{
	// The drawn weapon defines its own muzzle. Every shot, flash and stream
	// leaves the barrel the player sees, and two equal weapons keep two muzzles.
	if (const TOptional<FVector> Rendered = GetRenderedWeaponEmitter(Id, Style, Slot))
	{
		return Rendered.GetValue();
	}
	const FVector2D Facing = Direction.IsNearlyZero() ? FVector2D(1.0, 0.0) : Direction.GetSafeNormal();
	const WS2WeaponVisual::FAttackPose Motion = WS2WeaponVisual::AttackPose(Id, Style, false, 0.f);
	const int32 RingSlot = ResolveWeaponSlot(Id, Slot);
	FTransform Pose;
	if (RingSlot != INDEX_NONE)
	{
		TOptional<FVector> RingHand;
		if (ShouldDockActiveWeaponInHand(RingSlot, CarriedWeaponIds)
			&& RingSlot == ResolveWeaponSlot(GetPresentedWeaponId(), WeaponFireView.WeaponSlot))
		{
			RingHand = HeroRigGrip(BodyFacingDirection(), Motion, true);
		}
		Pose = WeaponRingPose(RingSlot, BodyFacingDirection(), Facing, Motion, VisualMotionTime,
			RingHandHeight(HeroRigBaseLocation), 0.f, 0.f, RingHand);
	}
	else
	{
		// Only hand-mounted equipment needs a bone or VAT sample. Keep the
		// authority's muzzle independent from the cosmetic lean.
		TOptional<FVector> Hand = HeroAimGrip(Facing, Motion);
		const FTransform StableBody = MakeHeroVisualPose(Facing, Motion, false);
		if (!Hand.IsSet() && bHeroHandPose && UseAnimatedGrip())
		{
			const int32 Frame = HeroLocomotionFrame(MovingPoseLeft > 0.f);
			Hand = StableBody.TransformPosition(WS2HeroHandPose::LocalHand(Frame, HeroVat->Extent));
		}
		Pose = HeldWeaponPose(Body, Facing, Motion, Hand, &StableBody);
	}
	FVector Local = WS2WeaponVisual::MuzzleLocal(Id, Style);
	if (CarriedFusionRecipeIds.IsValidIndex(RingSlot) && !CarriedFusionRecipeIds[RingSlot].IsNone())
	{
		const FVector Fused = WS2WeaponVisual::FusedEmitterLocal(CarriedFusionRecipeIds[RingSlot].ToString());
		if (!Fused.IsNearlyZero()) Local = Fused;
	}
	// Sampling the shot's contact pose must not overwrite the visible grip set
	// by the current animation. The held model lives under the pawn root.
	const USceneComponent* Parent = HeldWeapon->GetAttachParent();
	const FTransform ParentTransform = Parent ? Parent->GetComponentTransform() : GetActorTransform();
	const FVector World = ParentTransform.TransformPosition(Pose.TransformPosition(Local));
	if (TraceWeaponPresentation())
	{
		const FName Key(*Id);
		if (!TracedWeaponEmitters.Contains(Key))
		{
			TracedWeaponEmitters.Add(Key);
			const FVector Expected = GetActorTransform().TransformPosition(Pose.TransformPosition(Local));
			WS2PackageTrace::Write(FString::Printf(
				TEXT("WEAPON EMITTER role=authority pawn=%s id=%s local=(%.2f,%.2f,%.2f) origin=(%.2f,%.2f,%.2f) error=%.3f"),
				*GetName(), *Id, Local.X, Local.Y, Local.Z, World.X, World.Y, World.Z, FVector::Distance(World, Expected)));
		}
	}
	return World;
}

const UStaticMeshComponent* AWS2PlayerPawn::GetRenderedWeaponComponent(const FString& Id, int32 Slot) const
{
	// LoadedWeaponLook may be a fused cache key (id|recipe); accept any recipe.
	const FString Look = LoadedWeaponLook.ToString();
	const bool bHeldMatchesId = (LoadedWeaponLook == FName(*Id)) ||
		Look.StartsWith(Id + TEXT("|")) || (Look == Id);
	// Without an explicit slot follow the presented weapon. An explicit slot
	// wins, so a stream keeps the muzzle of the weapon that actually fired.
	const int32 HeldSlot = ResolveWeaponSlot(GetPresentedWeaponId(), WeaponFireView.WeaponSlot);
	const int32 WantedSlot = (Slot != INDEX_NONE) ? Slot : HeldSlot;
	const bool bHeldIsWanted = HeldWeapon && bHeldMatchesId && !HeldWeapon->bHiddenInGame
		&& HeldWeapon->IsVisible() && WantedSlot == HeldSlot;
	if (bHeldIsWanted)
	{
		return HeldWeapon;
	}
	// A maintained stream outlives the shot that started it. Follow the
	// visible slot when a different weapon takes over the primary mesh.
	const UStaticMeshComponent* Carry = CarriedWeapons.IsValidIndex(WantedSlot) ? CarriedWeapons[WantedSlot].Get() : nullptr;
	if (!Carry || !Carry->IsVisible() || Carry->bHiddenInGame || !Carry->GetStaticMesh()
		|| !LoadedCarriedWeaponIds.IsValidIndex(WantedSlot) || LoadedCarriedWeaponIds[WantedSlot] != FName(*Id))
	{
		return nullptr;
	}
	return Carry;
}

TOptional<FVector> AWS2PlayerPawn::GetRenderedWeaponEmitter(const FString& Id, EWS2WeaponStyle Style, int32 Slot) const
{
	const UStaticMeshComponent* Comp = GetRenderedWeaponComponent(Id, Slot);
	if (!Comp)
	{
		return {};
	}
	FVector Local = WS2WeaponVisual::MuzzleLocal(Id, Style);
	if (Comp == HeldWeapon.Get())
	{
		const FString Look = LoadedWeaponLook.ToString();
		const int32 Separator = Look.Find(TEXT("|"));
		if (Separator != INDEX_NONE)
		{
			const FVector Fused = WS2WeaponVisual::FusedEmitterLocal(Look.Mid(Separator + 1));
			if (!Fused.IsNearlyZero()) Local = Fused;
		}
	}
	else
	{
		const int32 HeldSlot = ResolveWeaponSlot(GetPresentedWeaponId(), WeaponFireView.WeaponSlot);
		const int32 UsedSlot = (Slot != INDEX_NONE) ? Slot : HeldSlot;
		if (LoadedCarriedFusionRecipeIds.IsValidIndex(UsedSlot) && !LoadedCarriedFusionRecipeIds[UsedSlot].IsNone())
		{
			const FVector Fused = WS2WeaponVisual::FusedEmitterLocal(LoadedCarriedFusionRecipeIds[UsedSlot].ToString());
			if (!Fused.IsNearlyZero()) Local = Fused;
		}
	}
	return Comp->GetComponentTransform().TransformPosition(Local);
}

void AWS2PlayerPawn::UpdateWeaponPresentation()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const FString Id = GetPresentedWeaponId();
	// Resolve the held slot through the same mapping used for the ring pose and
	// the emitter. IndexOfByKey would pick the first duplicate weapon id and
	// read the wrong recipe; the preferred replicated slot keeps them aligned.
	const int32 HeldSlot = ResolveWeaponSlot(Id, WeaponFireView.WeaponSlot);
	const float Now = HeroAbilityNow();
	const float PresentDt = LastWeaponPresentationAt >= 0.f
		? FMath::Clamp(Now - LastWeaponPresentationAt, 0.f, 0.1f) : 0.f;
	LastWeaponPresentationAt = Now;
	if (!LastPresentedWeaponForAnimation.IsEmpty()
		&& (Id != LastPresentedWeaponForAnimation || HeldSlot != LastPresentedSlotForAnimation))
	{
		WeaponSwapStartTime = Now;
	}
	LastPresentedWeaponForAnimation = Id;
	LastPresentedSlotForAnimation = HeldSlot;
	const float SwapLift = WS2StageThree::WeaponSwapLift(Now - WeaponSwapStartTime);
	const float HitJolt = CurrentHitReactPulse();
	// Include the replicated fusion recipe in the cache key so the mesh reloads
	// when a weapon is fused or recycled.
	FName FusionRecipeId = NAME_None;
	if (CarriedFusionRecipeIds.IsValidIndex(HeldSlot))
	{
		FusionRecipeId = CarriedFusionRecipeIds[HeldSlot];
	}
	const FName Key(*Id);
	const FName CacheKey = FusionRecipeId.IsNone() ? Key : FName(*(Id + TEXT("|") + FusionRecipeId.ToString()));
	const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(Id);
	const FString& Kind = Def ? Def->Kind : FString();
	const FString Element = Def && !Def->Tiers.IsEmpty() ? Def->Tiers[0].Element : FString();
	EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(Id, Kind, Element);
	if (!FusionRecipeId.IsNone())
	{
		Style = WS2WeaponVisual::FusionStyleFor(FusionRecipeId.ToString(), Style);
	}
	if (CacheKey != LoadedWeaponLook)
	{
		LoadedWeaponLook = CacheKey;
		const FString ModelId = WS2WeaponVisual::ModelId(Id, Style);
		// Fused weapons use their imported Meshy mesh instead of the starter mesh.
		FString MeshPath = WS2WeaponVisual::StarterMeshPath(ModelId);
		if (!FusionRecipeId.IsNone())
		{
			const FString FusedPath = WS2WeaponVisual::FusedMeshPath(FusionRecipeId.ToString());
			if (!FusedPath.IsEmpty())
			{
				MeshPath = FusedPath;
			}
		}
		// A change of active slot usually just reuses an already loaded carry mesh.
		const bool bReuse = CarriedWeapons.IsValidIndex(HeldSlot) && LoadedCarriedWeaponIds[HeldSlot] == Key
			&& LoadedCarriedFusionRecipeIds[HeldSlot] == FusionRecipeId;
		UStaticMesh* Mesh = bReuse ? CarriedWeapons[HeldSlot]->GetStaticMesh() : nullptr;
		if (!Mesh && !Key.IsNone()) Mesh = LoadObject<UStaticMesh>(nullptr, *MeshPath);
		HeldWeapon->SetStaticMesh(Mesh);
		ApplyWeaponTint(HeldWeapon, Id, Style, FusionRecipeId.IsNone() ? FString() : FusionRecipeId.ToString());
		if (!HasAuthority() && Def)
		{
			WS2Audio::PrimeCue(GetWorld(), WS2WeaponVisual::SoundFor(Id, Style));
		}
		if (TraceWeaponPresentation())
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("WEAPON MODEL role=%s pawn=%s id=%s family=%s asset=%s"),
				HasAuthority() ? TEXT("authority") : TEXT("client"), *GetName(), *Id,
				WS2WeaponVisual::Profile(Style).Family, *GetPathNameSafe(Mesh)));
		}
	}
	const bool bHideHeldWeapon = bDown || HeldWeapon->GetStaticMesh() == nullptr;
	const float Age = HeroAbilityNow() - WeaponFireView.FiredAt;
	const bool bSwing = Kind == TEXT("melee");
	const float Duration = WS2WeaponVisual::AttackDuration(Id, Style, bSwing);
	const bool bRecent = WeaponFireView.FiredAt >= 0.f && WeaponFireView.FiredAt != InterruptedFireAt && Age >= -0.07f &&
		Age < Duration;
	const bool bDartInFlight = Id == TEXT("dart") && bRecent && !WeaponFireView.bDartWindup && Age >= 0.f && Age < 0.044f;
	const bool bDartReloading = Id == TEXT("dart") && WeaponFireView.bDartReloading;
	const float ReloadProgress = bDartReloading
		? 1.f - FMath::Clamp(GetDartReloadSecondsLeft() / WS2Dart::ReloadSeconds, 0.f, 1.f) : 0.f;
	const bool bCrateReleased = Id == TEXT("getraenkekisten") && bRecent && Age >= 0.f && Age < 0.30f;
	HeldWeapon->SetHiddenInGame(bHideHeldWeapon || bDartInFlight || bCrateReleased);
	BladeForegroundView.Reset();
	BladeEdgeOpacity = 0.f;
	const float Phase = bRecent ? FMath::Clamp(Age / Duration, 0.f, 1.f) : 1.f;
	const FVector2D AimFacing = ResolveWeaponFacing(Id, Phase);
	FVector2D Facing = AimFacing;
	if (!AimFacing.IsNearlyZero())
	{
		const float TargetYaw = FMath::RadiansToDegrees(FMath::Atan2(AimFacing.Y, AimFacing.X));
		const bool bNewWeapon = LastFacingWeaponId != FName(*Id) || LastFacingWeaponSlot != HeldSlot;
		// Snap to the shot line while firing so the visible barrel and every
		// emitter match the authoritative aim; idle tracking eases the arm.
		if (!bVisualWeaponFacingReady || bNewWeapon || PresentDt <= 0.f || bRecent)
		{
			VisualWeaponFacingYaw = TargetYaw;
			bVisualWeaponFacingReady = true;
		}
		else
		{
			VisualWeaponFacingYaw = FMath::FixedTurn(VisualWeaponFacingYaw, TargetYaw, 540.f * PresentDt);
		}
		LastFacingWeaponId = FName(*Id);
		LastFacingWeaponSlot = HeldSlot;
		const float YawRadians = FMath::DegreesToRadians(VisualWeaponFacingYaw);
		VisualWeaponFacing = FVector2D(FMath::Cos(YawRadians), FMath::Sin(YawRadians));
		Facing = VisualWeaponFacing;
	}
	// Carried and ring slots follow the freshly resolved facing, so a shot
	// fired from a carried slot also leaves its drawn muzzle on the shot line.
	UpdateCarriedWeaponPresentation(HeldSlot);
	if (bHideHeldWeapon)
	{
		UpdateBladeForeground();
		return;
	}
	const WS2WeaponVisual::FAttackPose Motion = bDartReloading
		? WS2WeaponVisual::ReloadPose(Id, ReloadProgress)
		: WS2WeaponVisual::AttackPose(Id, Style, bSwing, bRecent ? Age : Duration);
	TOptional<FVector> Hand;
	if (ShouldDockActiveWeaponInHand(HeldSlot, CarriedWeaponIds))
	{
		Hand = HeroRigGrip(BodyFacingDirection(), Motion, true);
		if (!Hand.IsSet() && bHeroHandPose && HeroPinnedFrame != INDEX_NONE)
		{
			Hand = Body->GetRelativeTransform().TransformPosition(WS2HeroHandPose::LocalHand(HeroPinnedFrame, HeroVat->Extent));
		}
		if (!Hand.IsSet() && HeldSlot != INDEX_NONE)
		{
			const FVector2D BodyDir = BodyFacingDirection().IsNearlyZero() ? FVector2D(1.0, 0.0) : BodyFacingDirection().GetSafeNormal();
			const FVector2D BodyRight(-BodyDir.Y, BodyDir.X);
			const FVector2D Fallback = BodyDir * 10.0 + BodyRight * 20.0;
			Hand = FVector(Fallback.X, Fallback.Y, RingHandHeight(HeroRigBaseLocation));
		}
	}
	HeldWeapon->SetRelativeTransform(HeldSlot == INDEX_NONE ? HeldWeaponPose(Body, Facing, Motion, Hand)
		: WeaponRingPose(HeldSlot, BodyFacingDirection(), Facing, Motion, VisualMotionTime,
			RingHandHeight(HeroRigBaseLocation), HitJolt, SwapLift, Hand));
#if !UE_BUILD_SHIPPING
	// Verification-only: capture the visible magazine reload at its midpoint.
	static const FString ReloadShotStem = []()
	{
		FString Value;
		if (WS2_PROOF_VALUE("ws2reloadproofshot=", Value) && !Value.IsEmpty())
		{
			return FPaths::ConvertRelativePathToFull(Value);
		}
		return FString();
	}();
	static bool bReloadShotRequested = false;
	if (!ReloadShotStem.IsEmpty() && !bReloadShotRequested && bDartReloading && IsLocallyControlled()
		&& !FScreenshotRequest::IsScreenshotRequested())
	{
		const float Left = GetDartReloadSecondsLeft();
		if (Left <= WS2Dart::ReloadSeconds * 0.62f && Left >= WS2Dart::ReloadSeconds * 0.38f)
		{
			bReloadShotRequested = true;
			bReloadPoseCaptured = HeldWeapon->IsVisible();
			const FString ShotPath = ReloadShotStem + TEXT(".png");
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(ShotPath), true);
			FScreenshotRequest::RequestScreenshot(ShotPath, true, false);
			WS2PackageTrace::Write(FString::Printf(WS2_PROOF_TEXT(TEXT("RELOAD PROOF SHOT path=%s left=%.3f visible=%d"), TEXT("%s%.3f%d")),
				*ShotPath, Left, bReloadPoseCaptured ? 1 : 0));
		}
	}
#endif
	if (bRecent && (Id == TEXT("knife") || Id == TEXT("kettensaege")))
	{
		if (APlayerController* View = GetWorld()->GetFirstPlayerController(); View && View->IsLocalController())
		{
			const FVector Torso = HeroRig->GetSkeletalMeshAsset() ? HeroRig->Bounds.Origin : Body->Bounds.Origin;
			PresentExposedBlade(Id, *HeldWeapon, Torso, *View, Phase, BladePresentationSide);
			BladeForegroundView = View;
			BladeEdgeOpacity = FMath::SmoothStep(0.02f, 0.16f, Phase) * (1.f - FMath::SmoothStep(0.67f, 0.98f, Phase));
		}
	}
	UpdateBladeForeground();

	static const bool bTraceMotion = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponmotiontrace"));
	if (bTraceMotion && WeaponFireView.FiredAt >= 0.f && WeaponFireView.Sequence <= 6
		&& Age >= -0.07f && Age <= Duration + 0.035f)
	{
		const FVector Position = HeldWeapon->GetRelativeLocation();
		const FRotator Rotation = HeldWeapon->GetRelativeRotation();
		const FVector2D Horizontal(Position.X, Position.Y);
		const FVector2D Right(-Facing.Y, Facing.X);
		const bool bHandMounted = HeldSlot == INDEX_NONE && Hand.IsSet() && UseAnimatedGrip();
		const FVector VisualShift = Body->GetRelativeLocation() - BodyCarryLocation;
		const FVector2D MeasuredShift(VisualShift.X, VisualShift.Y);
		const double Back = bHandMounted ? -FVector2D::DotProduct(MeasuredShift, Facing)
			: 12.0 - FVector2D::DotProduct(Horizontal, Facing);
		const double Side = bHandMounted ? FVector2D::DotProduct(MeasuredShift, Right)
			: FVector2D::DotProduct(Horizontal, Right) - 16.0;
		const double FacingYaw = FMath::RadiansToDegrees(FMath::Atan2(Facing.Y, Facing.X));
		const FVector Emitter = HeldWeapon->GetComponentTransform().TransformPosition(WS2WeaponVisual::EmitterLocal(Id, Style));
		WS2PackageTrace::Write(FString::Printf(
			TEXT("WEAPON MOTION role=%s pawn=%s id=%s seq=%d age=%.5f phase=%.5f duration=%.3f ")
			TEXT("back=%.3f side=%.3f height=%.3f pitch=%.3f yaw=%.3f roll=%.3f bodyPitch=%.3f bodyRoll=%.3f ")
			TEXT("facing=%.3f emitter=(%.3f,%.3f,%.3f)"),
			HasAuthority() ? TEXT("authority") : TEXT("client"), *GetName(), *Id, WeaponFireView.Sequence, Age, Phase, Duration,
			Back, Side,
			Position.Z, Rotation.Pitch, FMath::FindDeltaAngleDegrees(FacingYaw, Rotation.Yaw), Rotation.Roll,
			Body->GetRelativeRotation().Pitch, Body->GetRelativeRotation().Roll, FacingYaw, Emitter.X, Emitter.Y, Emitter.Z));
	}

	static const bool bTraceGrip = FParse::Param(FCommandLine::Get(), TEXT("ws2griptrace"));
	if (bTraceGrip && HeldSlot == INDEX_NONE && Hand.IsSet() && WeaponFireView.Sequence <= 6 && WeaponFireView.FiredAt >= 0.f
		&& Age >= -0.07f && Age <= Duration + 0.05f)
	{
		const FVector HandWorld = GetActorTransform().TransformPosition(Hand.GetValue());
		const FVector GripWorld = HeldWeapon->GetComponentLocation();
		const APlayerController* View = GetWorld()->GetFirstPlayerController();
		FVector2D HandScreen = FVector2D::ZeroVector;
		FVector2D GripScreen = FVector2D::ZeroVector;
		const bool bProjected = View && View->ProjectWorldLocationToScreen(HandWorld, HandScreen)
			&& View->ProjectWorldLocationToScreen(GripWorld, GripScreen);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("HERO GRIP role=%s pawn=%s id=%s seq=%d age=%.5f bound=%d clip=%s frame=%d texRow=%d ")
			TEXT("facing=(%.3f,%.3f) hand=(%.3f,%.3f,%.3f) grip=(%.3f,%.3f,%.3f) gap=%.4f ")
			TEXT("onScreen=%d wristPx=(%.2f,%.2f) gripPx=(%.2f,%.2f)"),
			HasAuthority() ? TEXT("authority") : TEXT("client"), *GetName(), *Id, WeaponFireView.Sequence, Age,
			UseAnimatedGrip() ? 1 : 0, *HeroClip, HeroPinnedFrame, WS2HeroHandPose::TextureRow(HeroPinnedFrame),
			Facing.X, Facing.Y, HandWorld.X, HandWorld.Y, HandWorld.Z, GripWorld.X, GripWorld.Y, GripWorld.Z,
			FVector::Dist(HandWorld, GripWorld), bProjected ? 1 : 0, HandScreen.X, HandScreen.Y, GripScreen.X, GripScreen.Y));
	}

	static const FString ShotBase = []()
	{
		FString Value;
		FParse::Value(FCommandLine::Get(), TEXT("ws2weaponmotionshots="), Value);
		return Value;
	}();
	if (!ShotBase.IsEmpty() && IsLocallyControlled() && WeaponFireView.Sequence == 1 && Age >= 0.f
		&& Age <= Duration + 0.05f && !FScreenshotRequest::IsScreenshotRequested())
	{
		static uint8 Captured = 0;
		if (!bRecent && (Captured == 0 || Age < Duration))
		{
			return;
		}
		const uint8 Stage = (Captured == 0 && bRecent) || Phase < 0.20f ? 0 : Phase < 0.68f ? 1 : Phase < 1.f ? 2 : 3;
		const uint8 StageBit = 1 << Stage;
		if (const APlayerController* ViewController = Cast<APlayerController>(GetController()); ViewController && !(Captured & StageBit))
		{
			const FBoxSphereBounds Bounds = HeldWeapon->GetStaticMesh()->GetBounds();
			const FVector Tip = bSwing ? Bounds.Origin + FVector(Bounds.BoxExtent.X, 0.0, 0.0)
				: WS2WeaponVisual::EmitterLocal(Id, Style);
			FVector2D HeroScreen;
			FVector2D GripScreen;
			FVector2D TipScreen;
			if (ViewController->ProjectWorldLocationToScreen(Body->GetComponentLocation(), HeroScreen)
				&& ViewController->ProjectWorldLocationToScreen(HeldWeapon->GetComponentLocation(), GripScreen)
				&& ViewController->ProjectWorldLocationToScreen(HeldWeapon->GetComponentTransform().TransformPosition(Tip), TipScreen))
			{
				Captured |= StageBit;
				WS2PackageTrace::Write(FString::Printf(
					TEXT("WEAPON MOTION SHOT role=%s pawn=%s id=%s seq=%d stage=%u age=%.5f phase=%.5f ")
					TEXT("hero=(%.2f,%.2f) grip=(%.2f,%.2f) tip=(%.2f,%.2f)"),
					HasAuthority() ? TEXT("authority") : TEXT("client"), *GetName(), *Id, WeaponFireView.Sequence,
					Stage, Age, Phase, HeroScreen.X, HeroScreen.Y, GripScreen.X, GripScreen.Y, TipScreen.X, TipScreen.Y));
				if (bTraceGrip && HeldSlot == INDEX_NONE && Hand.IsSet())
				{
					FVector2D HandScreen;
					if (ViewController->ProjectWorldLocationToScreen(
						GetActorTransform().TransformPosition(Hand.GetValue()), HandScreen))
					{
						WS2PackageTrace::Write(FString::Printf(
							TEXT("HERO GRIP SHOT id=%s stage=%u frame=%d hand=(%.3f,%.3f) grip=(%.3f,%.3f)"),
							*Id, Stage, HeroPinnedFrame, HandScreen.X, HandScreen.Y, GripScreen.X, GripScreen.Y));
					}
				}
				FScreenshotRequest::RequestScreenshot(
					FString::Printf(TEXT("%s_%s_%d.png"), *ShotBase, *Id, Stage), false, false);
			}
		}
	}
}

bool AWS2PlayerPawn::GetActiveBladeEdge(FVector& Grip, FVector& Tip, float& Opacity, bool& bSaw) const
{
	const UStaticMesh* Mesh = HeldWeapon->GetStaticMesh();
	if (BladeEdgeOpacity <= 0.f || !Mesh || HeldWeapon->bHiddenInGame)
	{
		return false;
	}

	const FTransform Transform = HeldWeapon->GetComponentTransform();
	Grip = Transform.GetLocation();
	Tip = Transform.TransformPosition(FVector(Mesh->GetBoundingBox().Max.X, 0.0, 0.0));
	Opacity = BladeEdgeOpacity;
	bSaw = WeaponFireView.WeaponId == FName(TEXT("kettensaege"));
	return true;
}

void AWS2PlayerPawn::UpdateBladeForeground()
{
	APlayerController* View = BladeForegroundView.Get();
	UStaticMesh* Mesh = HeldWeapon->GetStaticMesh();
	if (!View || !Mesh || !View->PlayerCameraManager || View->PlayerCameraManager->IsOrthographic()
		|| HeldWeapon->bHiddenInGame)
	{
		HeldWeapon->SetVisibility(true);
		BladeForeground->SetHiddenInGame(true);
		return;
	}

	const FTransform Grip = HeldWeapon->GetComponentTransform();
	const FVector Camera = View->PlayerCameraManager->GetCameraLocation();
	const FVector Anchor = Grip.GetLocation();
	constexpr double ForegroundHeight = 235.0;
	if (Camera.Z <= ForegroundHeight + 40.0 || Anchor.Z >= ForegroundHeight)
	{
		HeldWeapon->SetVisibility(true);
		BladeForeground->SetHiddenInGame(true);
		return;
	}

	// A uniform transform about the eye preserves the screen position of
	// every vertex, including the hand pivot. Only presentation depth changes.
	const double Scale = (Camera.Z - ForegroundHeight) / (Camera.Z - Anchor.Z);
	const FVector NearAnchor = Camera + (Anchor - Camera) * Scale;
	if (BladeForeground->GetStaticMesh() != Mesh)
	{
		BladeForeground->SetStaticMesh(Mesh);
		const int32 Slots = Mesh->GetStaticMaterials().Num();
		for (int32 Slot = 0; Slot < Slots; ++Slot)
		{
			BladeForeground->SetMaterial(Slot, HeldWeapon->GetMaterial(Slot));
		}
	}
	BladeForeground->SetWorldTransform(FTransform(Grip.GetRotation(), NearAnchor, Grip.GetScale3D() * Scale));
	HeldWeapon->SetVisibility(false);
	BladeForeground->SetHiddenInGame(false);

	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2bladevisibilitytrace"));
	if (bTrace)
	{
		FVector2D Hand;
		FVector2D Foreground;
		if (View->ProjectWorldLocationToScreen(Anchor, Hand) && View->ProjectWorldLocationToScreen(NearAnchor, Foreground))
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("BLADE FOREGROUND id=%s errorPx=%.4f physicalZ=%.1f presentationZ=%.1f"),
				*GetPresentedWeaponId(), FVector2D::Distance(Hand, Foreground), Anchor.Z, NearAnchor.Z));
		}
	}
}

void AWS2PlayerPawn::UpdateCarriedWeaponPresentation(int32 HeldSlot)
{
	const float Now = HeroAbilityNow();
	for (int32 Slot = 0; Slot < CarriedWeapons.Num(); ++Slot)
	{
		UStaticMeshComponent* Carry = CarriedWeapons[Slot];
		const FName Id = CarriedWeaponIds.IsValidIndex(Slot) ? CarriedWeaponIds[Slot] : NAME_None;
		const FName RecipeId = (CarriedFusionRecipeIds.IsValidIndex(Slot) ? CarriedFusionRecipeIds[Slot] : NAME_None);
		// The carried slot mesh depends on both the weapon id and the fusion
		// recipe. Replication of those two arrays can arrive separately, so the
		// cache must key on both; an unchanged id with a new recipe still
		// reloads the slot model.
		if (Id != LoadedCarriedWeaponIds[Slot] || RecipeId != LoadedCarriedFusionRecipeIds[Slot])
		{
			LoadedCarriedWeaponIds[Slot] = Id;
			LoadedCarriedFusionRecipeIds[Slot] = RecipeId;
			const FString ModelWeaponId = Id.IsNone() ? FString() : Id.ToString();
			const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(ModelWeaponId);
			UStaticMesh* Mesh = nullptr;
			EWS2WeaponStyle CarryStyle = EWS2WeaponStyle::Brass;
			if (Def)
			{
				const FString Element = Def->Tiers.IsEmpty() ? FString() : Def->Tiers[0].Element;
				EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(ModelWeaponId, Def->Kind, Element);
				if (CarriedFusionRecipeIds.IsValidIndex(Slot) && !CarriedFusionRecipeIds[Slot].IsNone())
				{
					Style = WS2WeaponVisual::FusionStyleFor(CarriedFusionRecipeIds[Slot].ToString(), Style);
				}
				CarryStyle = Style;
				const FString Model = WS2WeaponVisual::ModelId(ModelWeaponId, Style);
				FString MeshPath = WS2WeaponVisual::StarterMeshPath(Model);
				if (CarriedFusionRecipeIds.IsValidIndex(Slot) && !CarriedFusionRecipeIds[Slot].IsNone())
				{
					const FString FusedPath = WS2WeaponVisual::FusedMeshPath(CarriedFusionRecipeIds[Slot].ToString());
					if (!FusedPath.IsEmpty()) MeshPath = FusedPath;
				}
				Mesh = LoadObject<UStaticMesh>(nullptr, *MeshPath);
			}
			Carry->SetStaticMesh(Mesh);
			if (Mesh) { ApplyWeaponTint(Carry, ModelWeaponId, CarryStyle, RecipeId.IsNone() ? FString() : RecipeId.ToString()); }
			if (TraceWeaponPresentation())
			{
				WS2PackageTrace::Write(FString::Printf(
					TEXT("WEAPON CARRY role=%s pawn=%s slot=%d id=%s asset=%s"),
					HasAuthority() ? TEXT("authority") : TEXT("client"), *GetName(), Slot,
					*Id.ToString(), *GetPathNameSafe(Mesh)));
			}
		}

		const UStaticMesh* Mesh = Carry->GetStaticMesh();
		const FWS2WeaponSlotFacing* Shot = CarriedWeaponFacings.IsValidIndex(Slot) ? &CarriedWeaponFacings[Slot] : nullptr;
		const bool bHasShot = Shot && Shot->WeaponId == Id && Shot->FiredAt >= 0.f && Shot->FiredAt != InterruptedFireAt;
		const float Age = bHasShot ? FMath::Max(0.f, Now - Shot->FiredAt) : 0.f;
		const bool bReleased = bHasShot && ((Id == TEXT("dart") && Age < 0.044f)
			|| (Id == TEXT("getraenkekisten") && Age < 0.30f));
		const bool bVisible = !bDown && Mesh && Slot != HeldSlot && !bReleased;
		Carry->SetHiddenInGame(!bVisible);
		if (!bVisible)
		{
			continue;
		}
		const FVector2D BodyFacing = BodyFacingDirection();
		const FVector2D Facing = bVisualWeaponFacingReady && !VisualWeaponFacing.IsNearlyZero()
			? VisualWeaponFacing.GetSafeNormal()
			: !AimDir.IsNearlyZero() ? AimDir.GetSafeNormal()
			: WS2WeaponSlotPresentation::Facing(CarriedWeaponFacings, Slot, Id, WeaponRingDirection(Slot, BodyFacing));
		WS2WeaponVisual::FAttackPose Motion{};
		if (Id == TEXT("dart") && WeaponFireView.bDartReloading)
		{
			Motion = WS2WeaponVisual::ReloadPose(TEXT("dart"),
				1.f - FMath::Clamp(GetDartReloadSecondsLeft() / WS2Dart::ReloadSeconds, 0.f, 1.f));
		}
		else if (bHasShot && Age < 0.4f)
		{
			// The longest authored return currently lasts 360 ms. Slots which
			// have settled need no database lookup or per-frame pose sampling.
			if (const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(Id.ToString()))
			{
				EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(Def->Id, Def->Kind,
					Def->Tiers.IsEmpty() ? FString() : Def->Tiers[0].Element);
				if (RecipeId != NAME_None)
				{
					Style = WS2WeaponVisual::FusionStyleFor(RecipeId.ToString(), Style);
				}
				const bool bSwing = Def->Kind == TEXT("melee");
				if (Age < WS2WeaponVisual::AttackDuration(Def->Id, Style, bSwing))
				{
					Motion = WS2WeaponVisual::AttackPose(Def->Id, Style, bSwing, Age);
				}
			}
		}
		Carry->SetRelativeTransform(WeaponRingPose(Slot, BodyFacing, Facing, Motion, VisualMotionTime,
			RingHandHeight(HeroRigBaseLocation), CurrentHitReactPulse(), 0.f, TOptional<FVector>()));
	}
}
