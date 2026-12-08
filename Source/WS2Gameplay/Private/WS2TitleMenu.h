#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Layout/Visibility.h"
#include "Misc/Attribute.h"

class SWidget;

namespace WS2TitleMenu
{
	struct FScreen
	{
		TSharedRef<SWidget> Widget;
		TSharedRef<SWidget> InitialFocus;
	};

	struct FTitleActions
	{
		FSimpleDelegate OnStart;
		FSimpleDelegate OnBrandmauer;
		FSimpleDelegate OnLoad;
		FSimpleDelegate OnOptions;
		FSimpleDelegate OnCredits;
		FSimpleDelegate OnExit;
		FSimpleDelegate OnVersionShortcut;
		TAttribute<EVisibility> UpdateVisibility;
		TAttribute<FText> UpdateLabel;
		FSimpleDelegate OnCheckUpdate;
		TAttribute<FText> UpdateCheckStatus;
		FSimpleDelegate OnOpenUpdate;
		/** Button caption of the update banner: open, retry or loading. */
		TAttribute<FText> UpdateActionLabel;
		FSimpleDelegate OnDismissUpdate;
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
		bool bNetworkGame = false;
	};

	TSharedRef<SWidget> MakeStudioIntro(FSimpleDelegate OnSkip = {});
	TSharedRef<SWidget> WithBackNavigation(const TSharedRef<SWidget>& Content, FSimpleDelegate OnBack);
	FScreen MakeTitle(const FTitleActions& Actions);
	FScreen MakeOptions(const TSharedRef<SWidget>& Settings, FSimpleDelegate OnBack);
	FScreen MakeCredits(FSimpleDelegate OnBack);
	FScreen MakeRunMenu(const FRunActions& Actions);
}
