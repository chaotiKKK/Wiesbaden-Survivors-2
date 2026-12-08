#pragma once

#include "CoreMinimal.h"

/**
 * Pure helpers behind the in-game update notice.
 *
 * The gameplay side fetches GitHub's release list; everything that decides
 * "is this release newer than the running build?" lives here so it can be
 * tested without a network or a world.
 */
namespace WS2Update
{
	struct FVersion
	{
		int32 Major = 0;
		int32 Minor = 0;
		int32 Patch = 0;
		/** Dot-separated pre-release identifiers, e.g. {"Beta", "1"}. Empty for a final release. */
		TArray<FString> Prerelease;
		bool bValid = false;
	};

	struct FRelease
	{
		FString Tag;
		FString Url;
	};

	/** The service's whole notice state: one valid feed answer decides it. */
	struct FNoticeState
	{
		bool bUpdateAvailable = false;
		FRelease Release;
	};

	/** Accepts "0.6.0", "v0.6.0", "0.6.0-Beta1", "1.2.3-rc.2". */
	WS2CORE_API FVersion ParseVersion(const FString& Text);

	/** Negative when A is older, zero when equal, positive when A is newer. */
	WS2CORE_API int32 CompareVersions(const FVersion& A, const FVersion& B);

	/** True only when both versions parse and Remote is strictly newer than Local. */
	WS2CORE_API bool IsNewer(const FString& LocalVersion, const FString& RemoteTag);

	/** The banner rule: newer than this build and not the release the player already postponed. */
	WS2CORE_API bool ShouldShowNotice(const FString& LocalVersion, const FString& RemoteTag, const FString& DismissedTag);

	/** Parses GitHub's /releases array; drafts and entries without tag/url are skipped, an empty array is a valid empty feed. */
	WS2CORE_API bool ParseReleases(const FString& Json, TArray<FRelease>& OutReleases, FString& OutError);

	/** Picks the highest release strictly newer than LocalVersion; drafts never win. */
	WS2CORE_API bool SelectNewest(const TArray<FRelease>& Releases, const FString& LocalVersion, FRelease& OutRelease);

	/** Replaces State with the answer: a valid feed without a newer release clears it. */
	WS2CORE_API void ApplyCheckResult(const TArray<FRelease>& Releases, const FString& LocalVersion, FNoticeState& State);

	/** "v0.6.0-Beta1" -> "0.6.0-Beta1"; leaves other text untouched. */
	WS2CORE_API FString DisplayVersion(const FString& Tag);

	/** HTTPS anywhere, plain HTTP only for a loopback host (local test feed). */
	WS2CORE_API bool IsAllowedEndpoint(const FString& Url);
}
