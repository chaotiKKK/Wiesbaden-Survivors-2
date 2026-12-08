#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"

class SWidget;

/**
 * "Einreissen der Brandmauer" — optional visual mod for the existing arena game.
 *
 * The mod never replaces the run: movement, weapons, enemy AI, waves, drops,
 * level-ups, the merchant and bosses all stay the shipping game. Only the
 * presentation is re-skinned: an animated 16:9 parliament title screen, a
 * parliament dressing for the arena and a visible fiction disclaimer.
 *
 * Opt-in only, through -ws2brandmauer=1 (title) or -ws2brandmauer=2 (direct
 * themed run, used by automated captures). Nothing is written to the normal
 * beta save files.
 */
namespace WS2Brandmauer
{
	/** Command-line value: 0 = off, 1 = show themed title, 2 = themed run directly. */
	int32 RequestLevel();

	/** True while the optional mod start is active (title or run). */
	bool IsActive();

	/** True once the player left the title screen for a themed run. */
	bool HasStartedRun();
	void MarkRunStarted();

	/** Arena the themed run uses; must exist in Content/Data/arenas.json. */
	const TCHAR* ModArenaId();
	/** Hero the themed run uses; must exist in the shipping hero data. */
	const TCHAR* ModHeroId();
	/** The mod never reads or writes the beta save slots. */
	bool UsesBetaSaveSlot();
	/**
	 * Opt-in machine skins (-ws2brandmauerskins=1): the horde's shapes become
	 * the mod's fictional slate runner, brass shield automaton and light core.
	 * Off by default, so the shipped enemy visuals stay untouched.
	 */
	bool UseEnemySkins();

	/** Short, kid-friendly explanation required before a round. */
	const TCHAR* CivicExplainer();
	/** Visible fiction marker used on screen, in files and in exports. */
	const TCHAR* FictionLabel();

	/** Animated 16:9 title. OnStart begins a normal run with the themed dressing. */
	TSharedRef<SWidget> MakeScreen(FSimpleDelegate OnStart, FSimpleDelegate OnQuit);

	/** Neutral OBS backdrops: "plenum" still or "ballot" loop. No UI text. */
	TSharedRef<SWidget> MakeObsBackdrop(const FString& Kind);

	/** In-run watermark: FIKTIVES SZENARIO plus the civic one-liner. */
	TSharedRef<SWidget> MakeRunBadge();
}
