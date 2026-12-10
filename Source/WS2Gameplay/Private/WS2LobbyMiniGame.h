#pragma once

#include "CoreMinimal.h"
#include "WS2LobbyMiniGameRules.h"
#include "Widgets/SCompoundWidget.h"

/**
 * Optional memory game for the LAN waiting lobby.
 *
 * Local only, no reward, no network traffic and no active timer: it cannot
 * delay start or chat, and every card is a normal focusable button, so touch,
 * keyboard and gamepad all work.
 */
class SWS2LobbyMiniGame : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWS2LobbyMiniGame) : _TouchLayout(false) {}
		SLATE_ARGUMENT(bool, TouchLayout)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeCard(int32 Index);
	TSharedRef<SWidget> MakeStatusRow() const;

	TSharedPtr<WS2LobbyMiniGame::FBoard> Board;
	bool bTouchLayout = false;
};
