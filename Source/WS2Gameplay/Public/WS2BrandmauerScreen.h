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
 *
 * Two mod-exclusive heroes are selectable before the run. The normal roster
 * never shows them; the mod roster never shows a shipping hero.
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

	/** Stable ids of the two mod-exclusive heroes. */
	const TCHAR* DefaultModHeroId();
	bool IsModHero(const FString& HeroId);
	int32 ModHeroCount();
	const TCHAR* ModHeroIdAt(int32 Index);

	/** Selects one of the mod heroes. Unknown ids keep the current choice. */
	void SelectModHero(const FString& HeroId);

	/** Currently selected mod hero; -ws2brandmauerhero=<id> wins when valid. */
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
		/** Dynamic caption: HERUNTERLADEN, loading, retry, install or open. */
		TAttribute<FText> ActionLabel;
		TAttribute<EVisibility> ProgressVisibility;
		TAttribute<TOptional<float>> Progress;
		FSimpleDelegate OnOpen;
		FSimpleDelegate OnDismiss;
	};

	/** Starts the run with the chosen hero id; unbound falls back to OnStart. */
	DECLARE_DELEGATE_OneParam(FDeploy, const FString&);

	/** Animated 16:9 title with the mod-exclusive figure selection. */
	TSharedRef<SWidget> MakeScreen(FSimpleDelegate OnStart, FSimpleDelegate OnQuit,
		const FUpdateActions& UpdateActions = FUpdateActions(), FSimpleDelegate OnLoad = FSimpleDelegate(),
		FDeploy OnDeploy = FDeploy());

	/** Neutral OBS backdrops: "plenum" still or "ballot" loop. No UI text. */
	TSharedRef<SWidget> MakeObsBackdrop(const FString& Kind);

	/** In-run watermark and chapter title synchronized to the current wave. */
	TSharedRef<SWidget> MakeRunBadge(TAttribute<int32> Wave);
}
