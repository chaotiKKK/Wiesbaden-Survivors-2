#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Layout/Visibility.h"
#include "Misc/Attribute.h"
#include "Templates/Function.h"
#include "Widgets/Input/SButton.h"

class SWidget;
class UWorld;

namespace WS2TitleMenu
{
	struct FScreen
	{
		TSharedRef<SWidget> Widget;
		TSharedRef<SWidget> InitialFocus;
		/** Named title buttons for the dev-only menu proof. */
		TMap<FName, TSharedPtr<SButton>> Buttons;
	};

	struct FTitleActions
	{
		UWorld* World = nullptr;
		/** Direct entry: singleplayer and LAN are separate buttons on the title. */
		FSimpleDelegate OnSolo;
		FSimpleDelegate OnEndless;
		FSimpleDelegate OnDaily;
		FSimpleDelegate OnMultiplayer;
		FSimpleDelegate OnBrandmauer;
		FSimpleDelegate OnToggleWeaponFusion;
		TAttribute<FText> WeaponFusionLabel;
		FSimpleDelegate OnLoad;
		FSimpleDelegate OnOptions;
		FSimpleDelegate OnControls;
		FSimpleDelegate OnCredits;
		FSimpleDelegate OnExit;
		FSimpleDelegate OnVersionShortcut;
		TAttribute<EVisibility> UpdateVisibility;
		TAttribute<FText> UpdateLabel;
		TAttribute<EVisibility> UpdateProgressVisibility;
		TAttribute<TOptional<float>> UpdateProgress;
		TAttribute<FText> UpdateCheckStatus;
		TAttribute<FText> ReleaseNotes;
		TAttribute<FText> ReleaseTicker;
		FSimpleDelegate OnOpenUpdate;
		/** Button caption of the update banner: open, retry or loading. */
		TAttribute<FText> UpdateActionLabel;
		FSimpleDelegate OnDismissUpdate;
		/** Title button "Nach Update suchen": asks GitHub for a newer release now. */
		FSimpleDelegate OnCheckUpdates;
		bool bShowWhatsNew = false;
		FString WhatsNewVersion;
		TArray<FString> WhatsNewLines;
		FSimpleDelegate OnDismissWhatsNew;
		bool bBeta2Unlocked = false;
		TAttribute<bool> CanLoad{true};
		TAttribute<FText> LoadStatus;
	};

	struct FRunActions
	{
		FSimpleDelegate OnResume;
		FSimpleDelegate OnOptions;
		FSimpleDelegate OnTitle;
		FSimpleDelegate OnExit;
		TAttribute<FText> TitleLabel;
		/** "SOLO" or "LAN-KOOP · 3 SPIELER". */
		TAttribute<FText> RunMode;
		/** Wave, arena, level and loot for the paused run. */
		TAttribute<FText> RunStatus;
		/** Current keys, so the pause screen answers "how do I play?" itself. */
		TAttribute<FText> ControlHint;
		bool bNetworkGame = false;
	};

	TSharedRef<SWidget> MakeStudioIntro(FSimpleDelegate OnSkip = {});
	TSharedRef<SWidget> WithBackNavigation(const TSharedRef<SWidget>& Content, FSimpleDelegate OnBack);
	FScreen MakeTitle(const FTitleActions& Actions);
	FScreen MakeOptions(const TSharedRef<SWidget>& Settings, FSimpleDelegate OnBack,
		const TSharedPtr<SWidget>& Overlay = nullptr, TFunction<bool()> OnBackIntercept = nullptr);
	/**
	 * Visual gamepad layout. BindingWidget is called with a WS2Settings::EBinding
	 * index for every configurable button; fixed buttons are drawn muted.
	 */
	TSharedRef<SWidget> MakeGamepadLayout(bool bTouch, TFunction<TSharedRef<SWidget>(int32)> BindingWidget);
	/** Read-only key list, built from the live bindings. */
	FScreen MakeControls(FSimpleDelegate OnBack);
	FScreen MakeCredits(FSimpleDelegate OnBack);
	FScreen MakeRunMenu(const FRunActions& Actions);
}
