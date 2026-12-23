#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Templates/Function.h"

class SWidget;

/**
 * Optional on-screen controller for touch devices.
 *
 * The overlay never replaces the existing virtual stick. It adds the actions
 * that the game already knows from keyboard and gamepad: D-pad movement, A/B/X/Y,
 * L/R and the shop "Schelle" (Y). Every button is rebindable in the options and
 * the layout is stored in GGameUserSettingsIni under [WS2.Touch].
 *
 * The shop slap itself stays server-authoritative: the touch Y only calls
 * AWS2PlayerController::RequestShopSlap(), which sends ServerRequestShopSlap.
 * Range (145 cm), line of sight and the 0.82 s cooldown remain in
 * AWS2GameMode::TryShopSlap().
 */
namespace WS2Touch
{
	enum class EAction : uint8
	{
		MoveUp,
		MoveDown,
		MoveLeft,
		MoveRight,
		Fire,
		Ability,
		Evade,
		Slap,
		ShopReroll,
		ShopSkip,
		ShopClose,
		Pause,
		Count
	};

	enum class EControl : uint8
	{
		DPadUp,
		DPadDown,
		DPadLeft,
		DPadRight,
		FaceA,
		FaceB,
		FaceX,
		FaceY,
		ShoulderL,
		ShoulderR,
		Count
	};

	constexpr int32 ActionCount = static_cast<int32>(EAction::Count);
	constexpr int32 ControlCount = static_cast<int32>(EControl::Count);

	struct FLayout
	{
		bool bEnabled = true;
		int32 SizePercent = 100;
		int32 MarginPercent = 2;
		bool bLeftHanded = false;
		/** Both clusters sit on the same screen edge for one-handed play. */
		bool bOneHand = false;
		/** Short haptic tick on touch presses; off means silent buttons. */
		bool bVibration = true;
		/** Cluster offsets in percent of one cell (-100..100, 25 % steps). */
		int32 DPadOffsetX = 0;
		int32 DPadOffsetY = 0;
		int32 FaceOffsetX = 0;
		int32 FaceOffsetY = 0;
		EAction Controls[ControlCount];

		FLayout();
	};

	enum class EPreset : uint8
	{
		BothHands,
		OneHandRight,
		OneHandLeft,
		Count
	};

	/**
	 * Per-action finger count. Two fingers on two directions must not cancel
	 * each other, and releasing one finger must not release the other.
	 */
	struct FHoldState
	{
		uint8 Counts[ActionCount] = {};

		void Press(EAction Action);
		void Release(EAction Action);
		void Clear();
		bool IsHeld(EAction Action) const;
		int32 HeldCount() const;
		/** X = right, Y = forward, matching the pawn's screen-space input. */
		FVector2D MoveAxis() const;
	};

	FLayout Defaults();
	/** The accessibility preset increases on-screen controls without changing the saved layout. */
	inline int32 EffectiveSizePercent(int32 SavedPercent, bool bLowVision)
	{
		return FMath::Clamp(bLowVision ? FMath::Max(SavedPercent, 130) : SavedPercent, 85, 130);
	}
	/** Logical bottom gap that keeps the action-button labels above the screen edge. */
	inline constexpr float BottomEdgeInset = 30.f;
	FLayout Sanitize(const FLayout& In);
	FLayout Load();
	void Save(const FLayout& In);
	/** Next compatible, unused action for this control; the current one if none. */
	FLayout NextAction(const FLayout& In, EControl Control);
	EPreset PresetFor(const FLayout& In);
	FLayout ApplyPreset(const FLayout& In, EPreset Preset);
	const TCHAR* PresetLabel(EPreset Preset);
	/** Moves the D-pad or face cluster by one of the saved offset steps. */
	FLayout NudgeCluster(const FLayout& In, bool bFaceCluster, int32 DeltaXPercent, int32 DeltaYPercent);
	/** Plays one short haptic tick when vibration is enabled; no-op on desktop. */
	void PlayHaptic(const FLayout& In);

	bool IsCompatible(EControl Control, EAction Action);
	bool IsMoveAction(EAction Action);
	const TCHAR* ActionLabel(EAction Action);
	const TCHAR* ControlLabel(EControl Control);

	/** True on a touch device, or on desktop with -ws2touchcontrols (dev builds). */
	bool IsTouchLayoutRequested();

	/** Mouse shortcut for the same action; Windows middle mouse button. */
	FKey SlapMouseKey();

	/** Same gate as AWS2PlayerController::RequestShopSlap(). */
	bool SlapGate(bool bShopOpen, bool bWaitingForPeers, bool bLevelUp, bool bMenu, bool bPause);

	/** Flat, versionable form for GGameUserSettingsIni and tests. */
	TMap<FString, FString> ToConfig(const FLayout& Layout);
	FLayout FromConfig(const TMap<FString, FString>& Values);

	struct FHandlers
	{
		/** bPressed is true on finger down, false on finger up. */
		TFunction<void(EAction, bool)> OnAction;
		TFunction<bool(EAction)> IsEnabled;
		TFunction<bool()> IsShopMode;
	};

	/** Run controller, or the single large Y button while the shop is open. */
	TSharedRef<SWidget> MakeOverlay(const FLayout& Layout, FHandlers Handlers);

	/** Screen-edge metrics of the touch overlay; shared with the layout check. */
	struct FOverlayMetrics
	{
		float Scale = 1.f;
		float Cell = 92.f;
		float Face = 108.f;
		float Margin = 22.f;
		float ShopCell = 176.f;
		float DPadWidth() const { return Cell * 3.f; }
		float FaceWidth() const { return Face * 5.f; }
		float ClusterWidth() const { return DPadWidth() + FaceWidth(); }
		float ContentWidth() const { return ClusterWidth() + 2.f * Margin; }
		float GapAtWidth(float ViewportWidth) const { return ViewportWidth - ContentWidth(); }
	};
	WS2GAMEPLAY_API FOverlayMetrics MeasureOverlay(const FLayout& Layout, bool bLowVision, int32 EffectiveSize);

	/** Body for the options card "Touch-Steuerung"; calls OnChanged after a save. */
	TSharedRef<SWidget> MakeSettingsSection(bool bTouch, TFunction<void()> OnChanged);
}
