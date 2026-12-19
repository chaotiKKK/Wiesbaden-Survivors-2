#include "WS2ArenaCamera.h"

#include "Camera/CameraComponent.h"
#include "WS2Arena.h"

void AWS2ArenaCamera::SetArena(AWS2Arena* InArena)
{
	Arena = InArena;
}
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/CString.h"
#include "Misc/Parse.h"
#include "WS2CameraImpact.h"
#include "WS2CombatFeel.h"
#include "WS2CombatCameraFraming.h"
#include "WS2GameState.h"
#include "WS2ImpactMotionSettings.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2Henry.h"
#include "WS2StageThreeProofView.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Cam, Log, All);

namespace
{
	using namespace WS2::CombatFraming;
	constexpr double ArenaEdgeMargin = 105.0;
	constexpr double BossFramePlayerSpace = 0.75;
	constexpr double BossFrameTopSpace = 0.36;
	constexpr double BossFrameBottomSpace = 0.48;
	constexpr double BossFrameSideSpace = 0.58;
	constexpr double BossOverviewPitch = 81.0;
	const FVector ReferenceViewForward = FRotator(-LegacyPitch, 0.0, 0.0).Vector();
	const FVector2D ScreenUp = FVector2D(ReferenceViewForward.X, ReferenceViewForward.Y).GetSafeNormal();
	const FVector2D ScreenRight(-ScreenUp.Y, ScreenUp.X);

	bool UseLegacyFraming()
	{
		static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacycombatcamera"));
		return bLegacy;
	}

	const FRotator& GetViewRotation()
	{
		// Opt-in A/B preview. Keep the yaw and the input axes the same for both views.
		static const FRotator Rotation = []
		{
			FString PitchArgument;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2camerapitch="), PitchArgument) && FCString::IsNumeric(*PitchArgument))
			{
				const double DownwardPitch = FMath::Abs(FCString::Atod(*PitchArgument));
				if (FMath::IsFinite(DownwardPitch) && DownwardPitch > 0.0)
				{
					return FRotator(-FMath::Clamp(DownwardPitch, GameplayPitch, LegacyPitch), 0.0, 0.0);
				}
			}
			return FRotator(UseLegacyFraming() ? -LegacyPitch : -GameplayPitch, 0.0, 0.0);
		}();
		return Rotation;
	}

	float BlendAmount(float DeltaSeconds, float Rate)
	{
		return 1.f - FMath::Exp(-Rate * DeltaSeconds);
	}

	double ConstrainCenter(double Center, double HalfArena, const FAxisReach& Reach, double PlayerPosition)
	{
		const double Shift = (Reach.EdgePositive - Reach.EdgeNegative) * 0.5;
		const double Limit = FMath::Max(0.0, HalfArena + ArenaEdgeMargin - (Reach.EdgePositive + Reach.EdgeNegative) * 0.5);
		return FMath::Clamp(FMath::Clamp(Center, -Limit - Shift, Limit - Shift),
			PlayerPosition - Reach.Positive * 0.70, PlayerPosition + Reach.Negative * 0.70);
	}

	double ConstrainBossCenter(double Center, double HalfArena, const FAxisReach& Reach, double PlayerPosition,
		double BossPosition, double NegativeBossSpace, double PositiveBossSpace)
	{
		const double Shift = (Reach.EdgePositive - Reach.EdgeNegative) * 0.5;
		const double Limit = FMath::Max(0.0, HalfArena + ArenaEdgeMargin - (Reach.EdgePositive + Reach.EdgeNegative) * 0.5);
		const double MinCenter = FMath::Max3(-Limit - Shift, PlayerPosition - Reach.Positive * BossFramePlayerSpace,
			BossPosition - Reach.Positive * PositiveBossSpace);
		const double MaxCenter = FMath::Min3(Limit - Shift, PlayerPosition + Reach.Negative * BossFramePlayerSpace,
			BossPosition + Reach.Negative * NegativeBossSpace);
		// If the pair cannot fit, keep the normal player-follow frame on this axis.
		return MinCenter <= MaxCenter ? FMath::Clamp(Center, MinCenter, MaxCenter) : Center;
	}
}

AWS2ArenaCamera::AWS2ArenaCamera()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->SetFieldOfView(ReferenceFov);
	Camera->bConstrainAspectRatio = false;
	Camera->bOverrideAspectRatioAxisConstraint = true;
	Camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
	Camera->SetProjectionMode(ECameraProjectionMode::Perspective);
	Camera->PostProcessSettings.bOverride_MotionBlurAmount = true;
	Camera->PostProcessSettings.MotionBlurAmount = 0.f;
	Camera->PostProcessSettings.bOverride_VignetteIntensity = true;
	Camera->PostProcessSettings.VignetteIntensity = 0.35f;
	// Fixed exposure: equal min/max EV100 locks the eye adaptation, so the flat
	// emissive blockout palette never re-exposes between frames.
	Camera->PostProcessSettings.bOverride_AutoExposureMethod = true;
	Camera->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->PostProcessSettings.AutoExposureBias = 0.f;
	Camera->PostProcessSettings.bOverride_AutoExposureMinBrightness = true;
	Camera->PostProcessSettings.AutoExposureMinBrightness = 1.2f;
	Camera->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
	Camera->PostProcessSettings.AutoExposureMaxBrightness = 1.2f;
}

void AWS2ArenaCamera::BeginPlay()
{
	Super::BeginPlay();
	CurrentHeight = ComputeHeight(0);
	const FRotator& Rotation = GetViewRotation();
	SetActorRotation(Rotation);
	if (Rotation.Pitch != (UseLegacyFraming() ? -LegacyPitch : -GameplayPitch))
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA PITCH PREVIEW pitch=%.2f"), Rotation.Pitch));
	}
}

FVector2D AWS2ArenaCamera::ScreenToWorldMovement(const FVector2D& ScreenInput)
{
	return ScreenRight * ScreenInput.X + ScreenUp * ScreenInput.Y;
}

FVector2D AWS2ArenaCamera::WorldToScreenMovement(const FVector2D& WorldInput)
{
	return FVector2D(FVector2D::DotProduct(WorldInput, ScreenRight), FVector2D::DotProduct(WorldInput, ScreenUp));
}

void AWS2ArenaCamera::SetTargetPlayer(AWS2PlayerPawn* InPlayer)
{
	if (Player.Get() == InPlayer)
	{
		return;
	}
	if (AWS2PlayerPawn* Previous = Player.Get())
	{
		RemoveTickPrerequisiteActor(Previous);
	}
	Player = InPlayer;
	if (InPlayer)
	{
		AddTickPrerequisiteActor(InPlayer);
	}
	bFrameInitialized = false;
	Lead = FVector2D::ZeroVector;
	BossBlend = 0.f;
	BossDefeatFrameUntil = 0.0;
	bBossFrame = false;
	ActiveImpact = {};
	ShopSlapStartedAt = -1.0;
}

void AWS2ArenaCamera::SetArenaExtent(const FVector2D& InExtent)
{
	if (!InExtent.ContainsNaN() && InExtent.X > 0.0 && InExtent.Y > 0.0)
	{
		Extent = InExtent;
		CurrentHeight = ComputeHeight(0);
		bFrameInitialized = false;
	}
}

void AWS2ArenaCamera::RefreshViewportAspect()
{
	const APlayerController* Controller = Cast<APlayerController>(Player->GetController());
	int32 Width = 0;
	int32 Height = 0;
	if (Controller && Controller->IsLocalController())
	{
		Controller->GetViewportSize(Width, Height);
	}
	if (Width > 0 && Height > 0)
	{
		const float Aspect = static_cast<float>(Width) / Height;
		if (!FMath::IsNearlyEqual(Aspect, ViewAspect))
		{
			ViewAspect = Aspect;
			const float HalfFov = FMath::Atan(VerticalHalfTangent() * ViewAspect);
			Camera->SetFieldOfView(2.f * FMath::RadiansToDegrees(HalfFov));
		}
	}
}

float AWS2ArenaCamera::ComputeHeight(int32 AliveEnemies) const
{
	return static_cast<float>(WS2::CombatFraming::Height(Extent, AliveEnemies, BossBlend, UseLegacyFraming()));
}

void AWS2ArenaCamera::SetBossTarget(bool bActive, const FVector2D& WorldPosition, float HpPct)
{
	if (bActive != bBossFrame)
	{
		UE_LOG(LogWS2Cam, Display, TEXT("CAMERA boss-frame %s at (%.0f, %.0f) hp=%.0f%%"),
			bActive ? TEXT("enter") : TEXT("exit"), WorldPosition.X, WorldPosition.Y, HpPct * 100.f);
		if (bActive)
		{
			++BossFrames;
		}
	}
	bBossFrame = bActive;
	if (bBossFrame)
	{
		BossPos = WorldPosition;
	}
}

void AWS2ArenaCamera::HoldBossDefeatFrame(const FVector2D& WorldPosition, double Seconds)
{
	BossDefeatPosition = WorldPosition;
	BossDefeatFrameUntil = FPlatformTime::Seconds() + Seconds;
}

const TCHAR* AWS2ArenaCamera::DensityBand(int32 AliveEnemies) const
{
	if (AliveEnemies < 60)
	{
		return TEXT("calm");
	}
	return AliveEnemies < 180 ? TEXT("pressure") : TEXT("crowded");
}

void AWS2ArenaCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!Player.IsValid())
	{
		return;
	}

	RefreshViewportAspect();
	const AWS2GameState* NetState = GetWorld()->GetGameState<AWS2GameState>();
	const int32 Alive = NetState ? NetState->AliveEnemies : 0;
	if (GetNetMode() == NM_Client && NetState)
	{
		SetBossTarget(NetState->bBossAlive || NetState->bEliteAlive, NetState->BossWorldPos, NetState->BossHpPct);
	}

	const TCHAR* Band = DensityBand(Alive);
	if (Band != LastBand)
	{
		UE_LOG(LogWS2Cam, Display, TEXT("CAMERA dolly band=%s alive=%d height=%.0f"),
			Band, Alive, ComputeHeight(Alive));
		LastBand = Band;
		++DollyBands;
	}

	const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.10f);
	const FVector2D PlayerPosition = Player->GetPos2D();
	const FVector2D MovementLead = bFrameInitialized && Dt > UE_SMALL_NUMBER
		? ((PlayerPosition - PreviousPlayerPosition) * (0.18 / Dt)).GetClampedToMaxSize(78.0)
		: FVector2D::ZeroVector;
	PreviousPlayerPosition = PlayerPosition;
	const FVector2D TargetLead = Player->bDown ? FVector2D::ZeroVector
		: (Player->GetAimDir() * 58.0 + MovementLead).GetClampedToMaxSize(100.0);
	Lead = FMath::Lerp(Lead, TargetLead, BlendAmount(Dt, 6.f));
	if (!bLeadLogged && Lead.SizeSquared() > FMath::Square(32.0))
	{
		bLeadLogged = true;
		UE_LOG(LogWS2Cam, Display, TEXT("CAMERA aim-lead active offset=%.0f"), Lead.Size());
	}

	const bool bHoldDefeatFrame = FPlatformTime::Seconds() < BossDefeatFrameUntil &&
		NetState && NetState->bRunStarted && !NetState->bShopOpen && NetState->Outcome == EWS2RunOutcome::InProgress;
	const bool bTrackBoss = !Player->bDown && (bBossFrame || bHoldDefeatFrame);
	const FVector2D BossTarget = bHoldDefeatFrame ? BossDefeatPosition : BossPos;
	BossBlend = FMath::Lerp(BossBlend, bTrackBoss ? 1.f : 0.f, BlendAmount(Dt, 4.f));
	const float BaseHeight = ComputeHeight(Alive);
	// Level the view slightly while the boss dolly backs out, so the camera
	// can also move towards the enemy without losing the player at the near edge.
	FRotator ViewRotation = GetViewRotation();
	ViewRotation.Pitch = FMath::Lerp(ViewRotation.Pitch, FMath::Min(ViewRotation.Pitch, -BossOverviewPitch), static_cast<double>(BossBlend));
	const FVector ViewForward = ViewRotation.Vector();
	const FVector2D HalfTangent(VerticalHalfTangent(), VerticalHalfTangent() * ViewAspect);
	const FVector2D Separation = BossTarget - PlayerPosition;
	const double BossVerticalSpace = Separation.X >= 0.0 ? BossFrameTopSpace : BossFrameBottomSpace;
	const FFrameReach UnitReach = GroundReach(HalfTangent, 1.0, 0.0, ViewForward);
	const double PairVerticalReach = Separation.X >= 0.0
		? UnitReach.X.Negative * BossFramePlayerSpace + UnitReach.X.Positive * BossVerticalSpace
		: UnitReach.X.Positive * BossFramePlayerSpace + UnitReach.X.Negative * BossVerticalSpace;
	const double PairHeight = FMath::Max(
		FMath::Abs(Separation.X) / PairVerticalReach,
		FMath::Abs(Separation.Y) / (UnitReach.Y.Positive * (BossFramePlayerSpace + BossFrameSideSpace)));
	const double Dolly = FMath::Clamp(PairHeight - BaseHeight, 0.0, BaseHeight * BossExtraHeight);
	CurrentHeight = FMath::Lerp(CurrentHeight, static_cast<float>(BaseHeight + Dolly * BossBlend), BlendAmount(Dt, 2.2f));

	const FFrameReach FrameReach = GroundReach(HalfTangent, CurrentHeight, 0.0, ViewForward);
	const FVector2D DesiredCenter = PlayerPosition + Lead * (1.0 - BossBlend * 0.62) + Separation * (BossBlend * 0.44);
	FVector2D TargetCenter(
		ConstrainCenter(DesiredCenter.X, Extent.X * 0.5, FrameReach.X, PlayerPosition.X),
		ConstrainCenter(DesiredCenter.Y, Extent.Y * 0.5, FrameReach.Y, PlayerPosition.Y));
	if (bTrackBoss)
	{
		// The wave HUD occupies the top of the frame. Reserve extra room on that side.
		TargetCenter.X = ConstrainBossCenter(TargetCenter.X, Extent.X * 0.5, FrameReach.X, PlayerPosition.X,
			BossTarget.X, BossFrameBottomSpace, BossFrameTopSpace);
		TargetCenter.Y = ConstrainBossCenter(TargetCenter.Y, Extent.Y * 0.5, FrameReach.Y, PlayerPosition.Y,
			BossTarget.Y, BossFrameSideSpace, BossFrameSideSpace);
	}
	if (!bFrameInitialized)
	{
		FrameCenter = TargetCenter;
		bFrameInitialized = true;
	}
	FrameCenter = FMath::Lerp(FrameCenter, TargetCenter, BlendAmount(Dt, bTrackBoss ? 12.f : 9.f));

	const double ImpactAge = FPlatformTime::Seconds() - ImpactStartedAt;
	const WS2CameraImpact::FProfile& Impact = WS2CameraImpact::Profile(ActiveImpact.Kind);
	const bool bActiveRun = NetState && NetState->RunSerial == ActiveImpact.RunSerial && !NetState->bShopOpen &&
		(NetState->Outcome == EWS2RunOutcome::InProgress || ActiveImpact.Kind == EWS2CameraImpactKind::BossDown);
	if (!bActiveRun || Player->bDown || ImpactAge >= Impact.Duration)
	{
		ActiveImpact = {};
	}

	FVector2D Shake = FVector2D::ZeroVector;
	FVector2D Away = FVector2D::ZeroVector;
	float Height = CurrentHeight;
	if (ActiveImpact.Kind != EWS2CameraImpactKind::None)
	{
		const double Falloff = FMath::Square(1.0 - ImpactAge / Impact.Duration);
		const double Strength = Falloff * ImpactDistanceScale * WS2ImpactMotion::Scale();
		Away = (PlayerPosition - FVector2D(ActiveImpact.WorldOrigin)).GetSafeNormal();
		if (Away.IsNearlyZero())
		{
			Away = -ScreenUp;
		}
		const FVector2D Side(-Away.Y, Away.X);
		const double Phase = ImpactAge * 14.0 * UE_TWO_PI;
		Shake = (Away * (0.72 + FMath::Cos(Phase) * 0.28) + Side * (FMath::Sin(Phase) * 0.28)) *
			(Strength * Impact.Shake);
		Height *= 1.f - static_cast<float>(Strength * Impact.Punch * 0.07);
	}
	const double HurtAge = FPlatformTime::Seconds() - PlayerHurtStartedAt;
	if (const float HurtStrength = WS2CombatFeel::HurtShakeStrength(PlayerHurtSeverity, HurtAge); HurtStrength > 0.f)
	{
		// A hit on the player kicks the frame sideways and slightly up, faster and
		// shorter than a kill impact so it reads as damage rather than a reward.
		const float Strength = HurtStrength * WS2ImpactMotion::Scale();
		const FVector2D HurtRight(ScreenUp.Y, -ScreenUp.X);
		Shake += (HurtRight * FMath::Sin(HurtAge * UE_TWO_PI * 17.0)
			+ ScreenUp * (0.55f * FMath::Sin(HurtAge * UE_TWO_PI * 12.0))) * (24.0 * Strength);
	}
	const double SlapAge = FPlatformTime::Seconds() - ShopSlapStartedAt;
	if (NetState && NetState->bShopOpen && SlapAge >= 0.0 && SlapAge < 0.26)
	{
		const double Strength = 21.0 * FMath::Square(1.0 - SlapAge / 0.26) * WS2ImpactMotion::Scale();
		const FVector2D SlapRight(ScreenUp.Y, -ScreenUp.X);
		Shake += (SlapRight * FMath::Sin(SlapAge * UE_TWO_PI * 11.0)
			+ ScreenUp * (0.32 * FMath::Sin(SlapAge * UE_TWO_PI * 8.0))) * Strength;
	}
	const FFrameReach Safety = GroundReach(HalfTangent * 0.82, Height, Player->GetActorLocation().Z, ViewForward);
	// Protect the player in the actual frame, including the active zoom and shake.
	const auto KeepPlayerInFrame = [&](const FVector2D& Center)
	{
		return FVector2D(
			FMath::Clamp(Center.X, PlayerPosition.X - Safety.X.Positive, PlayerPosition.X + Safety.X.Negative),
			FMath::Clamp(Center.Y, PlayerPosition.Y - Safety.Y.Positive, PlayerPosition.Y + Safety.Y.Negative));
	};
	const FVector2D PresentCenter = KeepPlayerInFrame(FrameCenter + Shake);
	const FVector2D PitchOffset(ViewForward.X * (Height / -ViewForward.Z), ViewForward.Y * (Height / -ViewForward.Z));
	const FVector World(PresentCenter - PitchOffset, Height);

	ThirdBlend = FMath::Lerp(ThirdBlend, bThirdPerson && !Player->bDown ? 1.f : 0.f, BlendAmount(Dt, 7.f));
	FVector FinalWorld = World;
	FRotator FinalRotation = ViewRotation;
	if (ThirdBlend > 0.001f)
	{
		const FVector Up3 = FVector(ScreenUp.X, ScreenUp.Y, 0.0);
		const FVector Right3 = FVector(ScreenRight.X, ScreenRight.Y, 0.0);
		const FVector PlayerWorld = Player->GetActorLocation();
		const FVector DesiredThird = PlayerWorld - Up3 * 430.0 + Right3 * 70.0 + FVector(0.0, 0.0, 235.0) + FVector(Shake.X, Shake.Y, 0.0) * 0.6;
		const FVector ThirdView = ConstrainThirdPerson(PlayerWorld, DesiredThird);
		// Frame from the player chest so the character keeps the same screen
		// height when a wall or house pulls the lens in. The pitch lift and yaw
		// offset reproduce the open-field follow framing; as the lens closes in,
		// the view turns toward the player instead of sliding past the character.
		const double ThirdReach = FMath::Clamp((ThirdView - PlayerWorld).Size2D() / 430.0, 0.0, 1.0);
		FRotator ThirdRotation = (PlayerWorld + FVector(0.0, 0.0, 70.0) - ThirdView).Rotation();
		ThirdRotation.Pitch = FMath::Clamp(ThirdRotation.Pitch + 8.42, -89.0, 89.0);
		ThirdRotation.Yaw += 2.81 * ThirdReach;
		ThirdRotation.Roll = 0.0;
		FinalWorld = FMath::Lerp(World, ThirdView, static_cast<double>(ThirdBlend));
		FinalRotation = FQuat::Slerp(ViewRotation.Quaternion(), ThirdRotation.Quaternion(), ThirdBlend).Rotator();
	}
	SetActorLocationAndRotation(FinalWorld, FinalRotation);
	if (ActiveImpact.Kind != EWS2CameraImpactKind::None && !bImpactFrameTraced && WS2CameraImpact::TraceEnabled())
	{
		const FVector2D Motion = PresentCenter - KeepPlayerInFrame(FrameCenter);
		const float Zoom = CurrentHeight - Height;
		if (!Motion.IsNearlyZero() || Zoom > 0.f)
		{
			bImpactFrameTraced = true;
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMERA IMPACT FRAME role=%s id=%d kind=%s dx=%.2f dy=%.2f zoom=%.2f along=%.2f dilation=%.2f"),
				WS2CameraImpact::Role(*GetWorld()), ActiveImpact.Sequence, Impact.Name, Motion.X, Motion.Y,
				Zoom, FVector2D::DotProduct(Motion, Away), GetWorld()->GetWorldSettings()->GetEffectiveTimeDilation()));
		}
	}

	// Stage-three proof lens: a quarter-front close-up of the rendered hero.
	// The facing comes from the pawn's body-facing direction, not the rig's
	// component axis (the first skeletal lookup was the hidden legacy body).
	// The figure is framed between the top HUD cards and the bottom status row.
	// The normal arena camera and the existing charproof lens stay untouched
	// without the explicit `-ws2stage3view` switch.
	if (FParse::Param(FCommandLine::Get(), TEXT("ws2stage3view")))
	{
		const FVector2D BodyFacing = Player->GetBodyFacingDirection();
		const WS2StageThreeProof::FCloseUpView View = WS2StageThreeProof::FrontalCloseUp(
			Player->GetActorLocation(), BodyFacing);
		if (Camera)
		{
			Camera->SetFieldOfView(View.FOV);
		}
		SetActorLocationAndRotation(View.Location, (View.Target - View.Location).Rotation());
		static double LastStage3ViewTrace = -1.0;
		const double ViewNow = GetWorld()->GetTimeSeconds();
		if (ViewNow - LastStage3ViewTrace >= 0.4)
		{
			LastStage3ViewTrace = ViewNow;
			const USkeletalMeshComponent* VisibleRig = nullptr;
			TArray<USkeletalMeshComponent*> RigCandidates;
			Player->GetComponents(RigCandidates);
			for (USkeletalMeshComponent* Candidate : RigCandidates)
			{
				if (Candidate && Candidate->IsRegistered() && Candidate->IsVisible() && Candidate->GetSkeletalMeshAsset())
				{
					VisibleRig = Candidate;
					break;
				}
			}
			const FVector P = Player->GetActorLocation();
			const auto Bone = [VisibleRig, &P](const TCHAR* Name)
			{
				if (!VisibleRig || VisibleRig->GetBoneIndex(FName(Name)) == INDEX_NONE)
				{
					return FVector::ZeroVector;
				}
				return VisibleRig->GetSocketLocation(FName(Name)) - P;
			};
			const FVector RigRight = VisibleRig ? VisibleRig->GetRightVector() : FVector::ZeroVector;
			const FVector RigFwd = VisibleRig ? VisibleRig->GetForwardVector() : FVector::ZeroVector;
			const FVector Head = Bone(TEXT("Head"));
			const FVector FootR = Bone(TEXT("RightFoot"));
			const FVector ToeR = Bone(TEXT("RightToeBase"));
			const FVector HandR = Bone(TEXT("RightHand"));
			const FVector HandL = Bone(TEXT("LeftHand"));
			const FVector Ahead = P + FVector(BodyFacing.X, BodyFacing.Y, 0.0) * 100.0;
			FVector2D ScreenAhead = FVector2D::ZeroVector;
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				PC->ProjectWorldLocationToScreen(Ahead, ScreenAhead, true);
			}
			WS2PackageTrace::Write(FString::Printf(
				TEXT("STAGE3 VIEW facing=(%.2f,%.2f) rigRight=(%.2f,%.2f) rigFwd=(%.2f,%.2f) head=(%.1f,%.1f,%.1f) footR=(%.1f,%.1f,%.1f) toeR=(%.1f,%.1f,%.1f) handR=(%.1f,%.1f,%.1f) handL=(%.1f,%.1f,%.1f) aheadScreen=(%.0f,%.0f) camRel=(%.0f,%.0f,%.0f)"),
				BodyFacing.X, BodyFacing.Y, RigRight.X, RigRight.Y, RigFwd.X, RigFwd.Y,
				Head.X, Head.Y, Head.Z, FootR.X, FootR.Y, FootR.Z, ToeR.X, ToeR.Y, ToeR.Z,
				HandR.X, HandR.Y, HandR.Z, HandL.X, HandL.Y, HandL.Z, ScreenAhead.X, ScreenAhead.Y,
				View.Location.X - P.X, View.Location.Y - P.Y, View.Location.Z - P.Z));
		}
	}
	// Close-up proof view for the imported character review. The normal arena
	// camera stays untouched unless this explicit debug switch is present.
	else if (FParse::Param(FCommandLine::Get(), TEXT("ws2charproof")))
	{
		const bool bHenryProof = FParse::Param(FCommandLine::Get(), TEXT("ws2henryproof"));
		// The combat lens is a narrow 35-degree horizontal frame. Character
		// proofs need a normal lens so the figure fits without being clipped.
		Camera->SetFieldOfView(55.f);
		FVector Target = Player->GetActorLocation() + FVector(0.0, 0.0, 68.0);
		FVector View = Target + FVector(220.0, -220.0, 130.0);
		// Derive the proof angles from the visible rig, not the pawn: the rig
		// yaw follows the aim facing and can differ from the actor rotation.
		// The rig mesh faces local +Y, so its right vector is the body front.
		const USkeletalMeshComponent* Rig = Player->FindComponentByClass<USkeletalMeshComponent>();
		const FVector Forward = Rig && Rig->IsVisible()
			? Rig->GetRightVector() : Player->GetActorForwardVector();
		if (!bHenryProof && FParse::Param(FCommandLine::Get(), TEXT("ws2charfront")))
		{
			View = Target + Forward * 280.0 + FVector(0.0, 0.0, 120.0);
		}
		else if (!bHenryProof && FParse::Param(FCommandLine::Get(), TEXT("ws2charquarter")))
		{
			View = Target + Forward.RotateAngleAxis(45.0, FVector::UpVector) * 280.0 + FVector(0.0, 0.0, 130.0);
		}
		if (bHenryProof)
		{
			TActorIterator<AWS2Henry> It(GetWorld());
			if (It)
			{
				FVector Origin, ActorExtent;
				It->GetActorBounds(false, Origin, ActorExtent);
				Target = It->GetActorLocation() + FVector(0.0, 0.0, 26.0);
				static uint64 LastLog = 0;
				if (GFrameCounter - LastLog > 120)
				{
					LastLog = GFrameCounter;
					UE_LOG(LogTemp, Display, TEXT("HENRY CAM actor=(%.1f,%.1f,%.1f) bounds=(%.1f,%.1f,%.1f) target=(%.1f,%.1f,%.1f)"),
						Origin.X, Origin.Y, Origin.Z, ActorExtent.X, ActorExtent.Y, ActorExtent.Z, Target.X, Target.Y, Target.Z);
				}
			}
			View = Target + FVector(120.0, -190.0, 80.0);
		}
		SetActorLocationAndRotation(View, (Target - View).Rotation());
	}
}

FVector AWS2ArenaCamera::ConstrainThirdPerson(const FVector& PlayerWorld, const FVector& DesiredView) const
{
	if (!Arena.IsValid())
	{
		return DesiredView;
	}
	const AWS2Arena& A = *Arena;
	constexpr float CameraRadius = 22.f;
	// Cover pieces stay below the lens; perimeter walls, houses and tall moving
	// walls would clip or hide the player, so the lens stays in front of them.
	constexpr float MinBlockHeight = 110.f;
	constexpr double PivotHeight = 170.0;
	const FVector Pivot = PlayerWorld + FVector(0.0, 0.0, PivotHeight);
	const FVector2D P0 = A.WorldToArena(FVector2D(PlayerWorld.X, PlayerWorld.Y));
	const FVector2D P1 = A.WorldToArena(FVector2D(DesiredView.X, DesiredView.Y));
	const FVector2D Delta = P1 - P0;
	float T = 1.f;
	// Keep the lens inside the perimeter walls (same 70 unit wall margin as gameplay).
	const float Margin = 70.f + CameraRadius;
	const float MinX = Margin;
	const float MaxX = A.GetExtent().X - Margin;
	const float MinY = Margin;
	const float MaxY = A.GetExtent().Y - Margin;
	const auto ClipBound = [&T](float Origin, float Dir, float Min, float Max)
	{
		if (Dir > KINDA_SMALL_NUMBER)
		{
			T = FMath::Min(T, (Max - Origin) / Dir);
		}
		else if (Dir < -KINDA_SMALL_NUMBER)
		{
			T = FMath::Min(T, (Min - Origin) / Dir);
		}
	};
	ClipBound(P0.X, Delta.X, MinX, MaxX);
	ClipBound(P0.Y, Delta.Y, MinY, MaxY);
	const float SegmentLength = FMath::Max(1.f, static_cast<float>(Delta.Size()));
	for (const AWS2Arena::FBlock& Block : A.Blocks)
	{
		if (Block.Height < MinBlockHeight)
		{
			continue;
		}
		float TEnter = 0.f;
		float TExit = 1.f;
		bool bHit = true;
		for (int32 Axis = 0; Axis < 2 && bHit; ++Axis)
		{
			const double Origin = Axis == 0 ? P0.X : P0.Y;
			const double Dir = Axis == 0 ? Delta.X : Delta.Y;
			const double Lo = (Axis == 0 ? Block.Min.X : Block.Min.Y) - CameraRadius;
			const double Hi = (Axis == 0 ? Block.Max.X : Block.Max.Y) + CameraRadius;
			if (FMath::Abs(Dir) < 1e-6)
			{
				if (Origin < Lo || Origin > Hi)
				{
					bHit = false;
				}
				continue;
			}
			double T1 = (Lo - Origin) / Dir;
			double T2 = (Hi - Origin) / Dir;
			if (T1 > T2)
			{
				Swap(T1, T2);
			}
			TEnter = FMath::Max(TEnter, static_cast<float>(T1));
			TExit = FMath::Min(TExit, static_cast<float>(T2));
			if (TEnter > TExit)
			{
				bHit = false;
			}
		}
		if (bHit && TEnter <= T && TExit >= 0.f)
		{
			// Stop just before the inflated face; the camera never jumps to the
			// far side of a wall or house.
			T = FMath::Clamp(TEnter - 6.f / SegmentLength, 0.f, T);
		}
	}
	T = FMath::Clamp(T, 0.f, 1.f);
	if (T >= 0.999f)
	{
		return DesiredView;
	}
	FVector Clipped = Pivot + (DesiredView - Pivot) * static_cast<double>(T);
	// In front of a wall or house the lens cannot stay 430 units behind the
	// player. Lift it as it closes in so the view looks down on the player
	// instead of sitting inside the character.
	Clipped.Z += (1.0 - static_cast<double>(T)) * 140.0;
	return Clipped;
}

void AWS2ArenaCamera::ToggleThirdPerson()
{
	bThirdPerson = !bThirdPerson;
}

void AWS2ArenaCamera::PlayShopSlapShake()
{
	ShopSlapStartedAt = FPlatformTime::Seconds();
}

void AWS2ArenaCamera::PlayPlayerHurtShake(float Severity)
{
	PlayerHurtStartedAt = FPlatformTime::Seconds();
	PlayerHurtSeverity = FMath::Clamp(Severity, 0.f, 1.f);
}

void AWS2ArenaCamera::ApplyCombatImpact(const FWS2CameraImpact& Impact, const APawn* LocalPawn)
{
	const WS2CameraImpact::FProfile& Profile = WS2CameraImpact::Profile(Impact.Kind);
	const bool bTrace = WS2CameraImpact::TraceEnabled();
	const auto Skip = [&](const TCHAR* Reason)
	{
		if (bTrace)
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT SKIP role=%s id=%d kind=%s reason=%s"),
				WS2CameraImpact::Role(*GetWorld()), Impact.Sequence, Profile.Name, Reason));
		}
	};
	if (!Player.IsValid() || Player.Get() != LocalPawn || Player->bDown || Impact.Sequence <= LastImpactSequence)
	{
		Skip(TEXT("inactive"));
		return;
	}
	LastImpactSequence = Impact.Sequence;
	const float Preference = WS2ImpactMotion::Scale();
	if (Preference <= 0.f)
	{
		Skip(TEXT("off"));
		return;
	}
	const float DistanceScale = WS2CameraImpact::DistanceScale(
		FVector2D::Distance(FVector2D(Impact.WorldOrigin), Player->GetPos2D()), Profile);
	if (DistanceScale <= 0.f)
	{
		Skip(TEXT("far"));
		return;
	}

	const double Now = FPlatformTime::Seconds();
	const double Age = Now - ImpactStartedAt;
	if (ActiveImpact.RunSerial == Impact.RunSerial && ActiveImpact.Kind > Impact.Kind &&
		Age < WS2CameraImpact::Profile(ActiveImpact.Kind).Duration)
	{
		Skip(TEXT("priority"));
		return;
	}

	ActiveImpact = Impact;
	ImpactStartedAt = Now;
	ImpactDistanceScale = DistanceScale;
	bImpactFrameTraced = false;
	ShakeCount += Profile.Shake > 0.f ? 1 : 0;
	PunchCount += Profile.Punch > 0.f ? 1 : 0;
	if (bTrace)
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMERA IMPACT APPLY role=%s id=%d kind=%s origin=(%.1f,%.1f) scale=%.3f"),
			WS2CameraImpact::Role(*GetWorld()), Impact.Sequence, Profile.Name, Impact.WorldOrigin.X,
			Impact.WorldOrigin.Y, DistanceScale * Preference));
	}
}
