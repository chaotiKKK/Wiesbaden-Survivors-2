#pragma once

#include "CoreMinimal.h"
#include "WS2StageOneFeel.h"

/**
 * Tuning and presentation rules for the Flow meter. The table is the single
 * source for the pickup magnet, the complete ground aura geometry (segments,
 * arc sizes, widths, outline, ground height) and the short HUD callout on a
 * stage-up, so gameplay, renderer, HUD and tests stay aligned. Nothing here
 * changes damage, cooldowns, costs or rewards.
 */
namespace WS2FlowFeel
{
	/** Single source for the stage count: the Flow rules in WS2StageOne. */
	constexpr int32 MaxStage = WS2StageOne::MaxFlowStage;
	/** Stage-ups that show the short callout; the top stage uses the Zugabe banner. */
	constexpr int32 CalloutFirstStage = 1;
	constexpr int32 CalloutLastStage = MaxStage - 1;
	constexpr float PickupMagnetBaseRadius = 330.f;
	constexpr float PickupMagnetRadiusPerStage = 65.f;
	constexpr float PickupMagnetBaseSpeed = 900.f;
	constexpr float PickupMagnetSpeedPerStage = 90.f;
	constexpr float CalloutSeconds = 1.4f;
	constexpr float CalloutFadeInSeconds = 0.12f;
	constexpr float CalloutFadeOutSeconds = 0.35f;
	constexpr float CalloutOpacity = 0.95f;
	constexpr float CalloutReduceFlashOpacity = 0.72f;
	constexpr float ReduceFlashScale = 0.35f;

	struct FCallout
	{
		bool bShow = false;
		FString Text;
		FString Subline;
		FLinearColor Accent = FLinearColor::White;
		float Duration = CalloutSeconds;
	};

	/** Local HUD state machine: one short callout per stage-up, cleared on reset. */
	struct FCalloutState
	{
		int32 LastStage = 0;
		float Remaining = 0.f;
		float Duration = 0.f;
		FString Text;
		FString Subline;
		FLinearColor Accent = FLinearColor::White;
	};

	/**
	 * Complete look of one Flow stage. The pawn renders these values without
	 * any aura geometry of its own; stage 0 is the hidden default row.
	 */
	struct FAuraStyle
	{
		bool bVisible = false;
		FLinearColor Accent = FLinearColor::White;
		FLinearColor OutlineColor = FLinearColor(0.015f, 0.02f, 0.03f, 1.f);
		/** World height of the aura plane above the arena floor. */
		double GroundZ = 8.2;
		/** Ring radius before the pulse multiplier. */
		float Radius = 0.f;
		/** Equal arcs around the ring; one arc with no gap closes the ring. */
		int32 ArcCount = 0;
		/** Angular gap between arcs in radians; 0 closes the ring. */
		float ArcGapRadians = 0.f;
		/** Bars per arc; a closed ring uses this as its total bar count. */
		int32 SegmentsPerArc = 0;
		float BarWidth = 0.f;
		float BarHeight = 0.035f;
		/** Overlap of neighbouring bars as a fraction of one bar's angle. */
		float SegmentOverlap = 0.08f;
		/** Extra width and lower Z of the dark outline bar below each accent bar. */
		float OutlineExtraWidth = 2.4f;
		float OutlineZDrop = 0.04f;
		/** Radial crown pips outside the ring; four mark the ready Zugabe. */
		int32 CrownPips = 0;
		float PipInnerOffset = 0.f;
		float PipOuterOffset = 0.f;
		float PipWidth = 0.f;
		float PipZ = 0.f;
		float PipHeight = 0.f;
		float PipAngleOffsetRadians = 0.f;
		/** Rotation of the whole aura in radians per second. */
		float RotationSpeed = 0.35f;
		float PulseAmplitude = 0.f;
		float PulseHz = 0.f;
	};

	WS2CORE_API int32 ClampStage(int32 Stage);
	/** Pickup pull radius in world units. A bigger magnet only changes comfort. */
	WS2CORE_API float PickupMagnetRadius(int32 Stage);
	WS2CORE_API float PickupMagnetSpeed(int32 Stage);
	WS2CORE_API const FAuraStyle& AuraStyle(int32 Stage);
	/** Radius multiplier around 1.0; Reduced Flash keeps the motion calm. */
	WS2CORE_API float AuraPulse(double NowSeconds, int32 Stage, bool bReduceFlash);
	/** Only stages CalloutFirstStage..CalloutLastStage show the callout. */
	WS2CORE_API bool IsCalloutStage(int32 Stage);
	/** Single activity rule for the callout: the controller passes its state, the HUD reads only the timer. */
	WS2CORE_API bool IsCalloutActive(bool bLocalController, bool bOutcomeInProgress, bool bWaveActive, bool bShopOpen, bool bPlayerDown);
	WS2CORE_API FCallout BuildCallout(int32 Stage, int32 ChainKills);
	WS2CORE_API float CalloutAlpha(float TimeLeft, float Duration, bool bReduceFlash);
	WS2CORE_API void AdvanceCallout(FCalloutState& State, int32 Stage, int32 ChainKills, float DeltaSeconds, bool bActive);
}
