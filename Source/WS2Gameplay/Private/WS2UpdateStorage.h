#pragma once

#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "WS2UpdateResume.h"

// Free-space rules and stale partial cleanup for the in-update download.
//
// The required space is derived from the package size announced by the release
// feed (FPackage::Size), so the 323 MB APK is not duplicated as a constant here.
namespace WS2UpdateStorage
{
	// Extra headroom on top of the remaining package bytes: the transfer streams
	// into a ".part" file next to the verified package, and the file system needs
	// slack for its metadata while the partial file grows to the full size.
	// Config/DefaultGame.ini [WS2.Update] PartReserveBytes overrides this value.
	inline constexpr int64 DefaultPartReserveBytes = 16LL * 1024LL * 1024LL;

	/**
	 * Bytes still needed before the transfer may start. PackageSize comes from
	 * the release feed, ExistingPartialBytes is a resumable ".part" already on
	 * disk (a complete or oversized partial is handled by BeginDownload without
	 * downloading its bytes again), and the reserve covers ".part" slack.
	 */
	inline int64 RequiredFreeBytes(int64 PackageSize, int64 ExistingPartialBytes = 0,
		int64 PartReserveBytes = DefaultPartReserveBytes)
	{
		const int64 Size = FMath::Max<int64>(0, PackageSize);
		const int64 Existing = FMath::Clamp<int64>(ExistingPartialBytes, 0, Size);
		return (Size - Existing) + FMath::Max<int64>(0, PartReserveBytes);
	}

	struct FDownloadSpaceDecision
	{
		bool bBlocked = false;
		int64 RequiredBytes = 0;
		uint64 FreeBytes = 0;
	};

	/** A failed free-space query does not block; the transfer reports its own errors then. */
	inline FDownloadSpaceDecision EvaluateDownload(int64 PackageSize, int64 ExistingPartialBytes,
		bool bSpaceKnown, uint64 FreeBytes, int64 PartReserveBytes = DefaultPartReserveBytes)
	{
		FDownloadSpaceDecision Decision;
		Decision.RequiredBytes = RequiredFreeBytes(PackageSize, ExistingPartialBytes, PartReserveBytes);
		Decision.FreeBytes = FreeBytes;
		Decision.bBlocked = bSpaceKnown && static_cast<uint64>(Decision.RequiredBytes) > FreeBytes;
		return Decision;
	}

	/** Clear user-facing message when the device is too full for the package. */
	inline FString InsufficientSpaceLabel(const FString& DisplayTag, int64 RequiredBytes, uint64 FreeBytes)
	{
		const uint64 MiB = 1024ULL * 1024ULL;
		const int64 Required = FMath::Max<int64>(0, RequiredBytes);
		const uint64 RequiredMiB = (static_cast<uint64>(Required) + MiB - 1) / MiB;
		const uint64 FreeMiB = FreeBytes / MiB;
		const int32 RequiredText = static_cast<int32>(FMath::Min<uint64>(RequiredMiB, static_cast<uint64>(MAX_int32)));
		const int32 FreeText = static_cast<int32>(FMath::Min<uint64>(FreeMiB, static_cast<uint64>(MAX_int32)));
		return FString::Printf(
			TEXT("Nicht genug Speicherplatz für Version %s: benötigt werden %d MB, verfügbar sind %d MB. Bitte Speicher freigeben und erneut versuchen."),
			*DisplayTag, RequiredText, FreeText);
	}

	/** True for a ".part" file that does not belong to the package being downloaded. */
	inline bool IsStalePartial(const FString& FileName, const FString& PackageName)
	{
		return FileName.EndsWith(TEXT(".part"), ESearchCase::IgnoreCase)
			&& !FileName.Equals(WS2UpdateResume::PartialFileName(PackageName), ESearchCase::IgnoreCase);
	}

	/**
	 * Deletes leftover ".part" files of other or older packages in Folder.
	 * The partial file of PackageName stays so an interrupted transfer can
	 * still resume with a Range request.
	 */
	inline int32 CleanupStalePartials(const FString& Folder, const FString& PackageName)
	{
		TArray<FString> Found;
		IFileManager::Get().FindFiles(Found, *(Folder / TEXT("*.part")), true, false);
		int32 Removed = 0;
		for (const FString& Name : Found)
		{
			if (IsStalePartial(Name, PackageName) && IFileManager::Get().Delete(*(Folder / Name), false, true, true))
			{
				++Removed;
			}
		}
		return Removed;
	}
}
