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
		EAction Controls[ControlCount];

		FLayout();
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
	FLayout Sanitize(const FLayout& In);
	FLayout Load();
	void Save(const FLayout& In);
	/** Next compatible, unused action for this control; the current one if none. */
	FLayout NextAction(const FLayout& In, EControl Control);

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

	/** Body for the options card "Touch-Steuerung"; calls OnChanged after a save. */
	TSharedRef<SWidget> MakeSettingsSection(bool bTouch, TFunction<void()> OnChanged);
}
