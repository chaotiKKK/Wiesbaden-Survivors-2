#pragma once

#include "CoreMinimal.h"
#include "WS2StageThreeMotion.h"

/**
 * Pure math for the stage-three character proof pictures. The close-up lens
 * sits in front of the visible rig, looks slightly up past the chest so the
 * whole figure stays below the top HUD cards, and keeps a quarter angle so
 * the body turn and the aim direction of the weapon ring read in one frame.
 * None of this is active without the proof command-line flags.
 */
namespace WS2StageThreeProof
{
	inline constexpr float CloseUpFOV = 50.f;
	inline constexpr float CloseUpDistanceCm = 390.f;
	inline constexpr float CloseUpCameraHeightCm = 120.f;
	inline constexpr float CloseUpTargetHeightCm = 64.f;
	inline constexpr float CloseUpQuarterAngleDeg = 24.f;
	// Proof-only slow motion: at WARP frame times the short attack recoil is
	// otherwise shorter than one rendered frame and cannot be photographed.
	inline constexpr float PoseProofTimeDilation = 0.08f;
	inline constexpr double PoseShotHoldSeconds = 0.35;
	// The proof fires only after the standing body has turned toward the live
	// aim, so attack and flinch frames show the gun aimed with the torso rather
	// than across a half-turned body.
	inline constexpr float PoseAimAlignDot = 0.98f;

	inline bool IsAimAlignedWithFacing(const FVector2D& Facing, const FVector2D& Aim)
	{
		if (Facing.IsNearlyZero() || Aim.IsNearlyZero())
		{
			return false;
		}
		return FVector2D::DotProduct(Facing.GetSafeNormal(), Aim.GetSafeNormal()) >= PoseAimAlignDot;
	}

	// The proof run removes the viewport HUD so no card or coin popup can cover
	// the figure. These margins keep the complete silhouette and the weapon
	// ring inside the frame with air around them. The visible boots-to-head
	// silhouette of the humanoid rigs is about 100-106 cm of the 120-126 cm
	// rig height.
	inline constexpr float VisibleHeroTopCm = 100.f;
	inline constexpr float FrameTopMarginFraction = 0.12f;
	inline constexpr float FrameBottomMarginFraction = 0.94f;
	inline constexpr float FrameSideMarginFraction = 0.05f;

	struct FCloseUpView
	{
		FVector Location = FVector::ZeroVector;
		FVector Target = FVector::ZeroVector;
		float FOV = CloseUpFOV;
	};

	inline FCloseUpView FrontalCloseUp(const FVector& PlayerBase, const FVector2D& BodyFront)
	{
		const FVector2D Front = BodyFront.ContainsNaN() || BodyFront.IsNearlyZero()
			? FVector2D(1.0, 0.0) : BodyFront.GetSafeNormal();
		const FVector2D CameraDirection = Front.GetRotated(CloseUpQuarterAngleDeg);
		FCloseUpView View;
		View.Target = PlayerBase + FVector(0.0, 0.0, CloseUpTargetHeightCm);
		View.Location = PlayerBase
			+ FVector(CameraDirection.X, CameraDirection.Y, 0.0) * CloseUpDistanceCm
			+ FVector(0.0, 0.0, CloseUpCameraHeightCm);
		View.FOV = CloseUpFOV;
		return View;
	}

	/** Screen fraction of a world point (0..1, origin top-left) for a 16:9 frame. */
	inline bool ProjectToFractions(const FCloseUpView& View, const FVector& PlayerBase,
		const FVector& WorldPoint, FVector2D& OutFraction, float Aspect = 16.f / 9.f)
	{
		const FVector Forward = (View.Target - View.Location).GetSafeNormal();
		const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward).GetSafeNormal();
		const FVector Up = FVector::CrossProduct(Forward, Right).GetSafeNormal();
		const FVector Relative = WorldPoint - View.Location;
		const double Depth = FVector::DotProduct(Relative, Forward);
		if (!FMath::IsFinite(Depth) || Depth <= 1.0 || Aspect <= 0.f)
		{
			return false;
		}
		const double TanHalfHorizontal = FMath::Tan(FMath::DegreesToRadians(View.FOV * 0.5f));
		const double TanHalfVertical = TanHalfHorizontal / Aspect;
		const double Horizontal = FVector::DotProduct(Relative, Right) / (Depth * TanHalfHorizontal);
		const double Vertical = FVector::DotProduct(Relative, Up) / (Depth * TanHalfVertical);
		OutFraction = FVector2D(0.5 + 0.5 * Horizontal, 0.5 - 0.5 * Vertical);
		return FMath::IsFinite(OutFraction.X) && FMath::IsFinite(OutFraction.Y);
	}

	/** True when the figure and the whole weapon ring sit inside the proof frame with margins. */
	inline bool IsCharacterInProofFrame(const FCloseUpView& View, const FVector& PlayerBase,
		float CharacterHeightCm, float RingHalfWidthCm, float Aspect = 16.f / 9.f)
	{
		if (CharacterHeightCm <= 0.f || RingHalfWidthCm < 0.f)
		{
			return false;
		}
		FVector2D Head;
		FVector2D Feet;
		if (!ProjectToFractions(View, PlayerBase, PlayerBase + FVector(0.0, 0.0, CharacterHeightCm), Head, Aspect)
			|| !ProjectToFractions(View, PlayerBase, PlayerBase, Feet, Aspect))
		{
			return false;
		}
		const FVector Forward = (View.Target - View.Location).GetSafeNormal();
		const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward).GetSafeNormal();
		const FVector Chest = PlayerBase + FVector(0.0, 0.0, CharacterHeightCm * 0.55f);
		FVector2D LeftEdge;
		FVector2D RightEdge;
		FVector2D Centre;
		if (!ProjectToFractions(View, PlayerBase, Chest - Right * RingHalfWidthCm, LeftEdge, Aspect)
			|| !ProjectToFractions(View, PlayerBase, Chest + Right * RingHalfWidthCm, RightEdge, Aspect)
			|| !ProjectToFractions(View, PlayerBase, Chest, Centre, Aspect))
		{
			return false;
		}
		const float FigureHeight = Feet.Y - Head.Y;
		return Head.Y >= FrameTopMarginFraction && Feet.Y <= FrameBottomMarginFraction
			&& Head.Y < Feet.Y && FigureHeight >= 0.25f && FigureHeight <= 0.62f
			&& LeftEdge.X >= FrameSideMarginFraction && RightEdge.X <= 1.f - FrameSideMarginFraction
			&& Centre.X >= 0.42f && Centre.X <= 0.58f;
	}

	enum class EPoseShot : uint8
	{
		// The run comes first: it carries the hero away from the spawn hedge
		// onto open ground, so the following standing, attack and hit frames
		// show the boots and legs without scenery in front of them.
		Running = 0,
		Standing,
		Attack,
		Hit,
		Count
	};

	inline const TCHAR* PoseShotName(EPoseShot Shot)
	{
		switch (Shot)
		{
		case EPoseShot::Standing: return TEXT("standing");
		case EPoseShot::Running: return TEXT("running");
		case EPoseShot::Attack: return TEXT("attack");
		case EPoseShot::Hit: return TEXT("hit");
		default: return TEXT("unknown");
		}
	}

	inline FString PoseShotPath(const FString& Prefix, EPoseShot Shot)
	{
		return FString::Printf(TEXT("%s_%s.png"), *Prefix, PoseShotName(Shot));
	}

	struct FPoseObservation
	{
		bool bActiveGameplay = false;
		bool bDown = false;
		bool bMoving = false;
		bool bEvading = false;
		float VisualSpeed = 0.f;
		float IdleWeight = 1.f;
		float RunWeight = 0.f;
		bool bAttackActive = false;
		float AttackAge = 0.f;
		float AttackDuration = 0.f;
		float HitAge = -1.f;
		float HitStrength = 0.f;
		float FacingAimDot = 1.f;
	};

	/** State gate for one proof picture: the shown pose must be fully present. */
	inline bool IsPoseShotReady(EPoseShot Shot, const FPoseObservation& Observation)
	{
		if (Observation.bDown)
		{
			return false;
		}
		switch (Shot)
		{
		case EPoseShot::Standing:
			return Observation.bActiveGameplay && !Observation.bMoving && !Observation.bEvading
				&& Observation.VisualSpeed <= 25.f && Observation.IdleWeight >= 0.55f
				&& Observation.HitAge < 0.f
				&& Observation.FacingAimDot >= PoseAimAlignDot;
		case EPoseShot::Running:
			return Observation.bActiveGameplay && Observation.bMoving && !Observation.bEvading
				&& Observation.VisualSpeed >= 180.f && Observation.RunWeight >= 0.55f
				&& Observation.HitAge < 0.f;
		case EPoseShot::Attack:
			// Request near the accent of the short starter recoil so the captured
			// next frame still shows the readable attack pose, not the return.
			return Observation.bActiveGameplay && Observation.bAttackActive
				&& Observation.AttackDuration > 0.f
				&& Observation.AttackAge >= 0.02f
				&& Observation.AttackAge <= Observation.AttackDuration * 0.92f
				&& Observation.HitAge < 0.f;
		case EPoseShot::Hit:
			// Request at the flinch peak window; the next rendered frame still has
			// a strong pulse instead of the first barely visible percent.
			return Observation.bActiveGameplay && Observation.HitAge >= 0.025f
				&& Observation.HitAge <= WS2StageThree::HitReactDuration * 0.6f
				&& Observation.HitStrength >= 0.35f
				&& WS2StageThree::HitReactPulse(Observation.HitAge) >= 0.75f;
		default:
			return false;
		}
	}
}
