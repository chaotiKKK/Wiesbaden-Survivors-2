#pragma once

#include "CoreMinimal.h"

/**
 * Shared co-op signal language. One table drives HUD banner, world ground cue,
 * audio cue and the out-of-view marker so every representation stays aligned.
 */
namespace WS2CoopSignals
{
	enum class EKind : uint8
	{
		Down = 0,
		Revive,
		Ready,
		Slap,
		Ability,
		ZugabeReady,
		Zugabe,
		Evade,
		Count
	};

	enum class EEmblem : uint8
	{
		DownCross = 0,
		RevivePlus,
		ReadyCheck,
		SlapRings,
		AbilityBurst,
		ZugabeReadyCrown,
		ZugabeFlare,
		EvadeSwish,
		Count
	};

	inline constexpr int32 KindCount = static_cast<int32>(EKind::Count);
	inline constexpr int32 SlotCount = 4;
	inline constexpr float DownReviveSeconds = 3.2f;
	inline constexpr float ReduceFlashPulseScale = 0.35f;
	inline constexpr float ReduceFlashBannerScale = 0.72f;

	struct FStyle
	{
		EKind Kind = EKind::Down;
		const TCHAR* Id = TEXT("");
		const TCHAR* Label = TEXT("");
		const TCHAR* CueName = TEXT("");
		FLinearColor Accent = FLinearColor::White;
		float Duration = 1.2f;
		float PulseScale = 1.0f;
		int32 CueSlot = 0;
		EEmblem Emblem = EEmblem::DownCross;
	};

	WS2CORE_API bool Validate(FString* OutError = nullptr);
	WS2CORE_API bool IsValidKind(EKind Kind);
	WS2CORE_API bool IsValidKind(int32 RawKind);
	WS2CORE_API const FStyle& Style(EKind Kind);
	WS2CORE_API const FStyle& StyleAt(int32 RawKind);
	/** Stable slot identification colour shared by HUD party row, marker and arrow. */
	WS2CORE_API FLinearColor SlotColor(int32 Slot);
	WS2CORE_API FString BuildHeadline(EKind Kind, const FString& SubjectName, bool bSelf);
	WS2CORE_API FString BuildSubline(EKind Kind, const FString& Detail);
	WS2CORE_API FString BuildPartyState(bool bDown, float ReviveSecondsLeft, bool bShopDone,
		bool bZugabeReady, bool bShopOpen);
	WS2CORE_API FString BuildDownMarkerLabel(float ReviveSecondsLeft);
	WS2CORE_API float PulseAmplitude(bool bReduceFlash);
	/** 0 at the ends, 1 at half duration scaled by the reduced-flash level. */
	WS2CORE_API float PulseEnvelope(float Age, float Duration, bool bReduceFlash);
	WS2CORE_API float BannerOpacity(float TimeLeft, float Duration, bool bReduceFlash);
	/**
	 * Local audio filtering. The sender confirms own shop actions (Ready, Slap);
	 * other own kinds already have dedicated feedback. A slap target already gets
	 * the melee hit and impact feedback and skips the shared cue.
	 */
	WS2CORE_API bool ShouldPlayCueForLocal(EKind Kind, int32 SignalSlot, int32 TargetSlot, int32 LocalSlot);
}
