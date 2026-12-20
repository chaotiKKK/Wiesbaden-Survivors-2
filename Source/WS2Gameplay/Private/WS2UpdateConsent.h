#pragma once

#include "CoreMinimal.h"

// Pure rules for the explicit update download on Android.
namespace WS2UpdateConsent
{
	// Windows keeps the automatic download; Android waits for an explicit tap.
	inline bool CanAutoStart(bool bDownloadPairedUpdates, bool bAndroid, bool bApproved)
	{
		return bDownloadPairedUpdates && (!bAndroid || bApproved);
	}

	// Consent belongs to one release tag; a newer feed needs a fresh tap.
	inline bool IsApproved(const FString& ApprovedTag, const FString& ReleaseTag)
	{
		return !ApprovedTag.IsEmpty() && ApprovedTag == ReleaseTag;
	}

	enum class EAction
	{
		Hidden,
		Loading,
		Download,
		Retry,
		Install,
		Open
	};

	inline EAction SelectAction(bool bDownloadPairedUpdates, bool bUpdateAvailable, bool bAndroid,
		bool bHasConsent, bool bActive, bool bFailed, bool bDownloaded)
	{
		if (!bDownloadPairedUpdates || !bUpdateAvailable)
		{
			return EAction::Hidden;
		}
		if (bActive)
		{
			return EAction::Loading;
		}
		if (bAndroid && !bHasConsent && !bFailed && !bDownloaded)
		{
			return EAction::Download;
		}
		if (bFailed || !bDownloaded)
		{
			return EAction::Retry;
		}
		return bAndroid ? EAction::Install : EAction::Open;
	}

	inline FString PendingLabel(const FString& DisplayTag, int64 Size)
	{
		const double Megabytes = static_cast<double>(FMath::Max<int64>(0, Size)) / (1024.0 * 1024.0);
		return FString::Printf(
			TEXT("Version %s ist verfügbar · %.0f MB · Download über WLAN empfohlen."), *DisplayTag, Megabytes);
	}
}
