#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"

namespace WS2LanLobbyRules
{
	// This decision runs on the authoritative controller, never on a client.
	// bAllReady must be true when every connected player has marked ready.
	inline bool CanStart(bool bIsLocalController, ENetMode NetMode, bool bRunStarted, int32 Players, bool bAllReady)
	{
		return bIsLocalController && NetMode == NM_ListenServer && !bRunStarted && Players >= 2 && bAllReady;
	}

	// Server-authoritative: true only when at least one player and all of them are ready.
	inline bool AllPlayersReady(const TArray<bool>& ReadyStates)
	{
		if (ReadyStates.Num() == 0)
		{
			return false;
		}
		for (bool bReady : ReadyStates)
		{
			if (!bReady)
			{
				return false;
			}
		}
		return true;
	}

	// Number of ready players; used for UI counters and host gating.
	inline int32 CountReady(const TArray<bool>& ReadyStates)
	{
		int32 Count = 0;
		for (bool bReady : ReadyStates)
		{
			if (bReady) { ++Count; }
		}
		return Count;
	}
}
