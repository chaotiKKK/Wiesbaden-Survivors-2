#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"

namespace WS2LanLobbyRules
{
	// This decision runs on the authoritative controller, never on a client.
	inline bool CanStart(bool bIsLocalController, ENetMode NetMode, bool bRunStarted, int32 Players)
	{
		return bIsLocalController && NetMode == NM_ListenServer && !bRunStarted && Players >= 2;
	}
}
