#include "WS2PlayerPawn.h"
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
#include "WS2WeaponComponent.h"
#include "WS2WeaponVisualProfile.h"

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
			return FTransform(Rotation, Hand.GetValue());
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
			FVector(At.X, At.Y, FMath::Clamp(Top * 0.58, 32.0, 86.0) + Pose.Lift));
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

	struct FCarryMount
	{
		FVector Offset;
		FRotator Angle;
	};

	const FCarryMount WeaponMounts[] = {
		{FVector(-5.0, -24.0, -20.0), FRotator(14.0, 83.0, -20.0)},
		{FVector(-22.0, 17.0, 10.0), FRotator(58.0, 35.0, 0.0)},
		{FVector(-22.0, -17.0, 8.0), FRotator(54.0, -35.0, 0.0)},
		{FVector(-28.0, 1.0, 1.0), FRotator(75.0, 4.0, 0.0)},
		{FVector(-12.0, 25.0, -17.0), FRotator(16.0, 83.0, 0.0)},
		{FVector(-24.0, -19.0, -12.0), FRotator(-26.0, -40.0, 0.0)},
	};
	static_assert(UE_ARRAY_COUNT(WeaponMounts) == FWS2ShopWeaponSlot::Count);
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
	if (WeaponFacingSequence != WeaponFireView.Sequence)
	{
		WeaponFacingSequence = WeaponFireView.Sequence;
		WeaponRecoveryTurn.Reset();
		BladePresentationSide = 0;
	}
	return WS2WeaponVisual::RecoveryFacing(Id, WeaponFireView.Direction, AimDir, Phase, WeaponRecoveryTurn);
}

void AWS2PlayerPawn::PrepareDartThrow(const FVector2D& Direction, float Delay)
{
	WeaponFireView.WeaponId = FName(TEXT("dart"));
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

void AWS2PlayerPawn::PlayWeaponAttack(const FString& Id, const FVector2D& Direction, EWS2WeaponStyle Style)
{
	if (!HasAuthority())
	{
		return;
	}
	const bool bFinishDartThrow = WeaponFireView.bDartWindup && Id == TEXT("dart");
	WeaponFireView.WeaponId = FName(*Id);
	WeaponFireView.Direction = Direction.IsNearlyZero() ? AimDir : Direction;
	WeaponFireView.FiredAt = HeroAbilityNow();
	WeaponFireView.bDartWindup = false;
	if (!bFinishDartThrow)
	{
		++WeaponFireView.Sequence;
	}
	ForceNetUpdate();
	MulticastPlaySfx(static_cast<uint8>(WS2WeaponVisual::SoundFor(Id, Style)), GetActorLocation());
}

FVector AWS2PlayerPawn::GetEyeBeamOrigin(const FVector2D& Direction) const
{
	const FName Head(TEXT("Head"));
	FVector Location = GetActorLocation() + FVector(0.0, 0.0, 89.0);
	if (HeroRig->GetBoneIndex(Head) != INDEX_NONE)
	{
		const FVector HeadLocal = HeroRig->GetSocketTransform(Head, RTS_Component).GetLocation();
		const FTransform Stable = bStableHeroRigValid ? StableHeroRigTransform : HeroRig->GetRelativeTransform();
		const FVector Anchor = VisualAnchor ? VisualAnchor->GetComponentTransform().TransformPosition(
			Stable.TransformPosition(HeadLocal)) : Stable.TransformPosition(HeadLocal);
		Location = Anchor + FVector(0.0, 0.0, 7.0);
	}
	return Location + FVector(Direction.GetSafeNormal(), 0.0) * 9.0;
}

FVector AWS2PlayerPawn::GetWeaponEmitterWorld(const FString& Id, const FVector2D& Direction, EWS2WeaponStyle Style)
{
	const FVector2D Facing = Direction.IsNearlyZero() ? FVector2D(1.0, 0.0) : Direction.GetSafeNormal();
	const WS2WeaponVisual::FAttackPose Motion = WS2WeaponVisual::AttackPose(Id, Style, false, 0.f);
	TOptional<FVector> Hand = HeroRigGrip(Facing, Motion, false);
	if (!Hand.IsSet() && bHeroHandPose && UseAnimatedGrip())
	{
		const int32 Frame = HeroLocomotionFrame(MovingPoseLeft > 0.f);
		// FireAt computes effects before publishing the new attack sequence, so use its contact pose.
		Hand = MakeHeroVisualPose(Facing, Motion, false).TransformPosition(WS2HeroHandPose::LocalHand(Frame, HeroVat->Extent));
	}
	// The VAT fallback has no rig hand. Sample the same stable body pose for the
	// gameplay origin, not the leaned component that the player sees.
	const FTransform StableBody = MakeHeroVisualPose(Facing, Motion, false);
	const FTransform Pose = HeldWeaponPose(Body, Facing, Motion, Hand, &StableBody);
	const FVector Local = WS2WeaponVisual::EmitterLocal(Id, Style);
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

TOptional<FVector> AWS2PlayerPawn::GetRenderedWeaponEmitter(const FString& Id, EWS2WeaponStyle Style) const
{
	if (!HeldWeapon || LoadedWeaponLook != FName(*Id) || !HeldWeapon->IsVisible())
	{
		return {};
	}
	return HeldWeapon->GetComponentTransform().TransformPosition(WS2WeaponVisual::EmitterLocal(Id, Style));
}

void AWS2PlayerPawn::UpdateWeaponPresentation()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const FString Id = GetPresentedWeaponId();
	// Include the replicated fusion recipe in the cache key so the mesh reloads
	// when a weapon is fused or recycled.
	FName FusionRecipeId = NAME_None;
	const int32 PresentedSlot = CarriedWeaponIds.IndexOfByKey(FName(*Id));
	if (CarriedFusionRecipeIds.IsValidIndex(PresentedSlot))
	{
		FusionRecipeId = CarriedFusionRecipeIds[PresentedSlot];
	}
	const FName Key(*Id);
	const FName CacheKey = FusionRecipeId.IsNone() ? Key : FName(*(Id + TEXT("|") + FusionRecipeId.ToString()));
	const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(Id);
	const FString& Kind = Def ? Def->Kind : FString();
	const FString Element = Def && !Def->Tiers.IsEmpty() ? Def->Tiers[0].Element : FString();
	const EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(Id, Kind, Element);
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
		UStaticMesh* Mesh = Key.IsNone() ? nullptr : LoadObject<UStaticMesh>(nullptr, *MeshPath);
		HeldWeapon->SetStaticMesh(Mesh);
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
	UpdateCarriedWeaponPresentation(Key);
	if (bHideHeldWeapon)
	{
		UpdateBladeForeground();
		return;
	}

	const float Phase = bRecent ? FMath::Clamp(Age / Duration, 0.f, 1.f) : 1.f;
	const FVector2D Facing = ResolveWeaponFacing(Id, Phase);
	const WS2WeaponVisual::FAttackPose Motion = bDartReloading
		? WS2WeaponVisual::ReloadPose(Id, ReloadProgress)
		: WS2WeaponVisual::AttackPose(Id, Style, bSwing, bRecent ? Age : Duration);
	TOptional<FVector> Hand = HeroRigGrip(Facing, Motion, true);
	if (!Hand.IsSet() && bHeroHandPose && HeroPinnedFrame != INDEX_NONE)
	{
		Hand = Body->GetRelativeTransform().TransformPosition(WS2HeroHandPose::LocalHand(HeroPinnedFrame, HeroVat->Extent));
	}
	HeldWeapon->SetRelativeTransform(HeldWeaponPose(Body, Facing, Motion, Hand));
#if !UE_BUILD_SHIPPING
	// Verification-only: capture the visible magazine reload at its midpoint.
	static const FString ReloadShotStem = []()
	{
		FString Value;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2reloadproofshot="), Value) && !Value.IsEmpty())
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
			WS2PackageTrace::Write(FString::Printf(TEXT("RELOAD PROOF SHOT path=%s left=%.3f visible=%d"),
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
		const bool bHandMounted = Hand.IsSet() && UseAnimatedGrip();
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
	if (bTraceGrip && Hand.IsSet() && WeaponFireView.Sequence <= 6 && WeaponFireView.FiredAt >= 0.f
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
				if (bTraceGrip && Hand.IsSet())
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

void AWS2PlayerPawn::UpdateCarriedWeaponPresentation(FName HeldKey)
{
	TOptional<FTransform> Torso;
	for (int32 Slot = 0; Slot < CarriedWeapons.Num(); ++Slot)
	{
		UStaticMeshComponent* Carry = CarriedWeapons[Slot];
		const FName Id = CarriedWeaponIds.IsValidIndex(Slot) ? CarriedWeaponIds[Slot] : NAME_None;
		if (Id != LoadedCarriedWeaponIds[Slot])
		{
			LoadedCarriedWeaponIds[Slot] = Id;
			const FString ModelWeaponId = Id.IsNone() ? FString() : Id.ToString();
			const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(ModelWeaponId);
			UStaticMesh* Mesh = nullptr;
			if (Def && Id != FName(TEXT("giftblick")))
			{
				const FString Element = Def->Tiers.IsEmpty() ? FString() : Def->Tiers[0].Element;
				const EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(ModelWeaponId, Def->Kind, Element);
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
			if (TraceWeaponPresentation())
			{
				WS2PackageTrace::Write(FString::Printf(
					TEXT("WEAPON CARRY role=%s pawn=%s slot=%d id=%s asset=%s"),
					HasAuthority() ? TEXT("authority") : TEXT("client"), *GetName(), Slot,
					*Id.ToString(), *GetPathNameSafe(Mesh)));
			}
		}

		const UStaticMesh* Mesh = Carry->GetStaticMesh();
		const bool bVisible = !bDown && Mesh && Id != HeldKey;
		Carry->SetHiddenInGame(!bVisible);
		if (!bVisible)
		{
			continue;
		}
		if (!Torso.IsSet())
		{
			const USkeletalMesh* RigMesh = HeroRig->GetSkeletalMeshAsset();
			if (RigMesh)
			{
				const double Height = RigMesh->GetImportedBounds().BoxExtent.Z * 2.0 * HeroRig->GetComponentScale().Z;
				const FVector Origin = WeaponCarryBone.IsNone()
					? VisualAnchor->GetComponentLocation() + HeroRig->GetUpVector() * (Height * 0.69)
					: HeroRig->GetSocketLocation(WeaponCarryBone);
				Torso.Emplace(HeroRig->GetComponentQuat(), Origin, FVector(FMath::Clamp(Height / 115.0, 0.8, 1.35)));
			}
			else
			{
				const double Height = Body->Bounds.BoxExtent.Z * 2.0;
				const FVector Origin = Body->Bounds.Origin + Body->GetUpVector() * (Height * 0.18);
				const FQuat Facing = Body->GetComponentQuat() * FRotator(0.0, bHeroHandPose ? 90.0 : 0.0, 0.0).Quaternion();
				Torso.Emplace(Facing, Origin, FVector(FMath::Clamp(Height / 115.0, 0.8, 1.35)));
			}
		}
		const FTransform& Frame = Torso.GetValue();
		const FCarryMount& Mount = WeaponMounts[Slot];
		const FBoxSphereBounds Bounds = Mesh->GetBounds();
		const double Length = Bounds.BoxExtent.GetMax() * 2.0;
		const double Scale = Frame.GetScale3D().Z * FMath::Min(0.84, 36.0 / FMath::Max(Length, 1.0));
		const FQuat Rotation = Frame.GetRotation() * Mount.Angle.Quaternion();
		const FVector Center = Frame.TransformPosition(Mount.Offset);
		Carry->SetWorldTransform(FTransform(Rotation, Center - Rotation.RotateVector(Bounds.Origin * Scale), FVector(Scale)));
	}
}
