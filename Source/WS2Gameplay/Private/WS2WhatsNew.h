#pragma once

#include "CoreMinimal.h"

/**
 * Short per-version notes shown once on the title screen. The text lives in a
 * small code table, so the hint needs no network request.
 */
namespace WS2WhatsNew
{
	struct FReleaseInfo
	{
		FString Version;
		FString Date;
		FString Tagline;
		FString FeatureTitle;
		FString FeatureRole;
		TArray<FString> HowItWorks;
		TArray<FString> Techniques;
		TArray<FString> OtherNews;
	};

	/** Empty for a version without notes. */
	TArray<FString> LinesFor(const FString& Version);
	bool HasNotes(const FString& Version);
	FText Heading(const FString& Version);

	/** Structured release page with screenshots and Jasmin/Henry details. Null if the version has no page. */
	const FReleaseInfo* FindReleaseInfo(const FString& Version);

	/** True when the title button reopens the per-version dialog instead of the release-notes page. */
	bool TitleButtonOpensDialog(const FString& Version);

	/** True once per version, including after a fresh install. */
	bool ShouldShow(const FString& RunningVersion, const FString& SeenVersion);
	FString SeenVersion();
	void MarkSeen(const FString& Version);

	/** Seconds after which the startup welcome dialog closes by itself. */
	constexpr double WelcomeAutoCloseSeconds = 20.0;
	/** Only the startup welcome closes by itself; a reopened dialog stays until closed. */
	bool ShouldAutoClose(bool bStartupDialog, double ElapsedSeconds);
}
