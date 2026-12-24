#pragma once

#include "CoreMinimal.h"

/**
 * GROXS' four Russian curses. Shared by the ability cue that chooses the
 * line and the HUD that picks its emblem, so both always use the same order.
 */
namespace WS2Curses
{
	inline constexpr int32 Count = 4;

	inline const TCHAR* Line(int32 Sequence)
	{
		static const TCHAR* const Lines[Count] = {
			TEXT("Бляха-муха!"), TEXT("Твою мать!"), TEXT("Чёрт побери!"), TEXT("Да ёлки-палки!") };
		return Lines[Sequence % Count];
	}

	/** 1..4 for the four GROXS curses, 0 for any other speech. */
	inline int32 EmblemIndex(const FString& Speech)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (Speech == Line(Index))
			{
				return Index + 1;
			}
		}
		return 0;
	}
}
