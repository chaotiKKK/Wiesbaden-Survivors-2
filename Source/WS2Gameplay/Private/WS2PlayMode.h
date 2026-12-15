#pragma once

#include "CoreMinimal.h"

/**
 * The two ways into a run. The title screen offers both directly; the party
 * screen keeps its mode visible in the heading and in the actions it shows.
 *
 * The rules live in a header so the UI and the automation test read the same
 * decision instead of two copies.
 */
namespace WS2PlayMode
{
	enum class EMode : uint8
	{
		Solo,
		Multiplayer
	};

	inline bool ShowsSoloControls(EMode Mode)
	{
		return Mode == EMode::Solo;
	}

	inline bool ShowsLanControls(EMode Mode)
	{
		return Mode == EMode::Multiplayer;
	}

	inline const TCHAR* Heading(EMode Mode)
	{
		return Mode == EMode::Solo ? TEXT("EINZELSPIELER") : TEXT("MEHRSPIELER · ONLINE / LAN");
	}

	inline const TCHAR* StartLabel(EMode Mode)
	{
		return Mode == EMode::Solo ? TEXT("EINZELSPIELER STARTEN") : TEXT("ONLINE-PARTIE ERÖFFNEN");
	}

	inline const TCHAR* Hint(EMode Mode)
	{
		return Mode == EMode::Solo
			? TEXT("Du spielst allein. Kein Netzwerk, keine Wartezeit.")
			: TEXT("Gastgeber öffnet die Runde. Mitspieler geben die öffentliche IP ein oder suchen im LAN.");
	}

	inline EMode Toggle(EMode Mode)
	{
		return Mode == EMode::Solo ? EMode::Multiplayer : EMode::Solo;
	}
}
