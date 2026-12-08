#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Layout/Visibility.h"
#include "Misc/Attribute.h"

class SWidget;

/**
 * Optional Brandmauer mode. The chronicle reports the real election, while
 * the arena and its two opening chapters tell the fictional Wiesbaden story.
 * Standalone QA can enter via -ws2brandmauer=1 (title) or =2 (direct run).
 */
namespace WS2Brandmauer
{
	/** Command-line value: 0 = off, 1 = show themed title, 2 = themed run directly. */
	int32 RequestLevel();

	/** True once the player left the title screen for a themed run. */
	bool HasStartedRun();
	void MarkRunStarted();

	/** Arena the themed run uses; must exist in Content/Data/arenas.json. */
	const TCHAR* ModArenaId();
	/** Hero the themed run uses; must exist in the shipping hero data. */
	const TCHAR* ModHeroId();
	/**
	 * The host selects the fictional machine skins before replicating the crowd.
	 * -ws2brandmauerskins=0 is available for comparison runs.
	 */
	bool UseEnemySkins();

	inline constexpr int32 ChamberSeats = 83;
	inline constexpr int32 MajorityVotes = ChamberSeats / 2 + 1;
	inline constexpr int32 FirstBallotVotes = 41;
	inline constexpr int32 SecondBallotVotes = 44;

	/** The election inspires the fictional names of the opening waves. */
	const TCHAR* ChapterForWave(int32 Wave);
	const TCHAR* BriefingForWave(int32 Wave);

	/** Short, kid-friendly explanation required before a round. */
	const TCHAR* CivicExplainer();
	/** Visible fiction marker used on screen, in files and in exports. */
	const TCHAR* FictionLabel();

	/**
	 * Optional update notice in the mod title. The base title and mod share the service,
	 * dismissal and verified package state. Leave Visibility unbound to hide it.
	 */
	struct FUpdateActions
	{
		TAttribute<EVisibility> Visibility;
		TAttribute<FText> Label;
		FSimpleDelegate OnOpen;
		FSimpleDelegate OnDismiss;
	};

	/** Animated 16:9 title. OnStart begins a normal run with the themed dressing. */
	TSharedRef<SWidget> MakeScreen(FSimpleDelegate OnStart, FSimpleDelegate OnQuit,
		const FUpdateActions& UpdateActions = FUpdateActions(), FSimpleDelegate OnLoad = FSimpleDelegate());

	/** Neutral OBS backdrops: "plenum" still or "ballot" loop. No UI text. */
	TSharedRef<SWidget> MakeObsBackdrop(const FString& Kind);

	/** In-run watermark and chapter title synchronized to the current wave. */
	TSharedRef<SWidget> MakeRunBadge(TAttribute<int32> Wave);
}
