#include "WS2FlowFeel.h"

#include "WS2GroundMarkers.h"

namespace
{
	using namespace WS2FlowFeel;

	static_assert(MaxStage == WS2StageOne::MaxFlowStage, "Flow feel must follow the Flow stage count from WS2StageOneFeel.");
	static_assert(CalloutLastStage >= CalloutFirstStage, "The callout range must contain at least one stage.");

	FAuraStyle MakeArcAura(const FLinearColor& Accent, float Radius, int32 ArcCount, float ArcGap,
		int32 SegmentsPerArc, float BarWidth, float PulseAmplitude, float PulseHz)
	{
		FAuraStyle Style;
		Style.bVisible = true;
		Style.Accent = Accent;
		Style.Radius = Radius;
		Style.ArcCount = ArcCount;
		Style.ArcGapRadians = ArcGap;
		Style.SegmentsPerArc = SegmentsPerArc;
		Style.BarWidth = BarWidth;
		Style.PulseAmplitude = PulseAmplitude;
		Style.PulseHz = PulseHz;
		return Style;
	}

	FAuraStyle MakeRingAura(const FLinearColor& Accent, float Radius, int32 Segments, float BarWidth,
		int32 CrownPips, float PulseAmplitude, float PulseHz)
	{
		FAuraStyle Style = MakeArcAura(Accent, Radius, 1, 0.f, Segments, BarWidth, PulseAmplitude, PulseHz);
		Style.CrownPips = CrownPips;
		Style.PipInnerOffset = 9.f;
		Style.PipOuterOffset = 25.f;
		Style.PipWidth = 5.f;
		Style.PipZ = 0.03f;
		Style.PipHeight = 0.10f;
		Style.PipAngleOffsetRadians = PI * 0.25f;
		return Style;
	}

	// Keep in stage order (0..MaxStage). Accents come from the shared
	// WS2GroundMarkers palette and follow the blue -> violet -> magenta ramp;
	// every aura value the pawn renders comes from this table (outline, ground
	// height, bars and pips).
	const FAuraStyle AuraStyles[MaxStage + 1] =
	{
		FAuraStyle(),
		MakeArcAura(WS2GroundMarkers::Color(WS2GroundMarkers::EColor::FlowStage1), 66.f, 3, 0.46f, 5, 3.8f, 0.04f, 1.6f),
		MakeArcAura(WS2GroundMarkers::Color(WS2GroundMarkers::EColor::FlowStage2), 76.f, 6, 0.30f, 4, 4.6f, 0.07f, 2.0f),
		MakeRingAura(WS2GroundMarkers::Color(WS2GroundMarkers::EColor::FlowStage3), 86.f, 18, 5.4f, 4, 0.14f, 2.4f)
	};

	void ClearCallout(FCalloutState& State)
	{
		State.Remaining = 0.f;
		State.Duration = 0.f;
		State.Text.Reset();
		State.Subline.Reset();
		State.Accent = FLinearColor::White;
	}
}

int32 WS2FlowFeel::ClampStage(int32 Stage)
{
	return FMath::Clamp(Stage, 0, MaxStage);
}

float WS2FlowFeel::PickupMagnetRadius(int32 Stage)
{
	return PickupMagnetBaseRadius + PickupMagnetRadiusPerStage * static_cast<float>(ClampStage(Stage));
}

float WS2FlowFeel::PickupMagnetSpeed(int32 Stage)
{
	return PickupMagnetBaseSpeed + PickupMagnetSpeedPerStage * static_cast<float>(ClampStage(Stage));
}

const WS2FlowFeel::FAuraStyle& WS2FlowFeel::AuraStyle(int32 Stage)
{
	return AuraStyles[ClampStage(Stage)];
}

float WS2FlowFeel::AuraPulse(double NowSeconds, int32 Stage, bool bReduceFlash)
{
	const FAuraStyle& Style = AuraStyle(Stage);
	if (!Style.bVisible || Style.PulseAmplitude <= 0.f)
	{
		return 1.f;
	}
	const float Amplitude = Style.PulseAmplitude * (bReduceFlash ? ReduceFlashScale : 1.f);
	return 1.f + Amplitude * FMath::Sin(static_cast<float>(NowSeconds) * UE_TWO_PI * Style.PulseHz);
}

bool WS2FlowFeel::IsCalloutStage(int32 Stage)
{
	const int32 Clamped = ClampStage(Stage);
	return Clamped >= CalloutFirstStage && Clamped <= CalloutLastStage;
}

bool WS2FlowFeel::IsCalloutActive(bool bLocalController, bool bOutcomeInProgress, bool bWaveActive, bool bShopOpen, bool bPlayerDown)
{
	return bLocalController && bOutcomeInProgress && bWaveActive && !bShopOpen && !bPlayerDown;
}

WS2FlowFeel::FCallout WS2FlowFeel::BuildCallout(int32 Stage, int32 ChainKills)
{
	FCallout Result;
	const int32 Clamped = ClampStage(Stage);
	if (!IsCalloutStage(Clamped))
	{
		return Result;
	}
	const int32 Kills = FMath::Max(0, ChainKills);
	const int32 Goal = WS2StageOne::FlowThresholdForStage(MaxStage);
	const int32 Remaining = FMath::Max(0, Goal - Kills);
	Result.bShow = true;
	Result.Text = FString::Printf(TEXT("IM FLUSS · STUFE %d/%d"), Clamped, MaxStage);
	Result.Subline = FString::Printf(TEXT("Kette %d · noch %d bis ZUGABE"), Kills, Remaining);
	Result.Accent = AuraStyle(Clamped).Accent;
	Result.Duration = CalloutSeconds;
	return Result;
}

float WS2FlowFeel::CalloutAlpha(float TimeLeft, float Duration, bool bReduceFlash)
{
	if (TimeLeft <= 0.f || Duration <= 0.f)
	{
		return 0.f;
	}
	const float Left = FMath::Min(TimeLeft, Duration);
	const float Age = Duration - Left;
	float Alpha = 1.f;
	if (Age < CalloutFadeInSeconds)
	{
		Alpha = FMath::Clamp(Age / CalloutFadeInSeconds, 0.f, 1.f);
	}
	if (Left < CalloutFadeOutSeconds)
	{
		Alpha = FMath::Min(Alpha, FMath::Clamp(Left / CalloutFadeOutSeconds, 0.f, 1.f));
	}
	return FMath::Clamp(Alpha * (bReduceFlash ? CalloutReduceFlashOpacity : CalloutOpacity), 0.f, 1.f);
}

void WS2FlowFeel::AdvanceCallout(FCalloutState& State, int32 Stage, int32 ChainKills, float DeltaSeconds, bool bActive)
{
	const int32 Clamped = ClampStage(Stage);
	const float Dt = FMath::Max(0.f, DeltaSeconds);
	if (!bActive)
	{
		State.LastStage = Clamped;
		ClearCallout(State);
		return;
	}
	State.Remaining = FMath::Max(0.f, State.Remaining - Dt);
	if (Clamped > State.LastStage)
	{
		const FCallout Callout = BuildCallout(Clamped, ChainKills);
		if (Callout.bShow)
		{
			State.Text = Callout.Text;
			State.Subline = Callout.Subline;
			State.Accent = Callout.Accent;
			State.Duration = Callout.Duration;
			State.Remaining = Callout.Duration;
		}
		else
		{
			ClearCallout(State);
		}
		State.LastStage = Clamped;
	}
	else if (Clamped < State.LastStage)
	{
		// Any drop clears the banner; only a new stage-up opens one again.
		State.LastStage = Clamped;
		ClearCallout(State);
	}
	if (State.Remaining <= 0.f && !State.Text.IsEmpty())
	{
		ClearCallout(State);
	}
}
