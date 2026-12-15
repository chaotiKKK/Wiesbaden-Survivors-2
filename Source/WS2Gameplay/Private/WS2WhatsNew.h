#pragma once

#include "CoreMinimal.h"

/**
 * Short per-version notes shown once on the title screen. The text lives in a
 * small code table, so the hint needs no network request.
 */
namespace WS2WhatsNew
{
	/** Empty for a version without notes. */
	TArray<FString> LinesFor(const FString& Version);
	bool HasNotes(const FString& Version);
	FText Heading(const FString& Version);

	/** True when the title button reopens the per-version dialog instead of the release-notes page. */
	bool TitleButtonOpensDialog(const FString& Version);

	/** True once per version, including after a fresh install. */
	bool ShouldShow(const FString& RunningVersion, const FString& SeenVersion);
	FString SeenVersion();
	void MarkSeen(const FString& Version);
}
