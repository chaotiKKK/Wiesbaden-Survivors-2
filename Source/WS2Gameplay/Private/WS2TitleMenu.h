#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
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
		FSimpleDelegate OnLoad;
		FSimpleDelegate OnOptions;
		FSimpleDelegate OnExit;
		TAttribute<bool> CanLoad{true};
		TAttribute<FText> LoadStatus;
	};

	TSharedRef<SWidget> MakeStudioIntro(FSimpleDelegate OnSkip = {});
	TSharedRef<SWidget> WithBackNavigation(const TSharedRef<SWidget>& Content, FSimpleDelegate OnBack);
	FScreen MakeTitle(const FTitleActions& Actions);
	FScreen MakeOptions(const TSharedRef<SWidget>& Settings, FSimpleDelegate OnBack);
}
