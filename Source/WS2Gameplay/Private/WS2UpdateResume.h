#pragma once

#include "CoreMinimal.h"
#include "Misc/Paths.h"

// Pure rules for interrupted update transfers and background retries.
namespace WS2UpdateResume
{
	inline FString PartialFileName(const FString& PackageName)
	{
		return PackageName + TEXT(".part");
	}

	inline FString PartialPath(const FString& Folder, const FString& PackageName)
	{
		return Folder / PartialFileName(PackageName);
	}

	inline FString RangeHeader(int64 Offset)
	{
		return FString::Printf(TEXT("bytes=%lld-"), Offset);
	}

	// Accepts "bytes <start>-<end>/<total>" or "bytes <start>-<end>/*".
	inline bool ParseContentRange(const FString& Header, int64& OutStart, int64& OutEnd, int64& OutTotal)
	{
		const FString Trimmed = Header.TrimStartAndEnd();
		if (!Trimmed.StartsWith(TEXT("bytes "), ESearchCase::IgnoreCase))
		{
			return false;
		}
		FString RangePart;
		FString TotalPart;
		if (!Trimmed.Mid(6).TrimStartAndEnd().Split(TEXT("/"), &RangePart, &TotalPart))
		{
			return false;
		}
		FString StartPart;
		FString EndPart;
		if (!RangePart.TrimStartAndEnd().Split(TEXT("-"), &StartPart, &EndPart))
		{
			return false;
		}
		const auto IsNumber = [](const FString& Text)
		{
			if (Text.IsEmpty())
			{
				return false;
			}
			for (const TCHAR Char : Text)
			{
				if (!FChar::IsDigit(Char))
				{
					return false;
				}
			}
			return true;
		};
		TotalPart = TotalPart.TrimStartAndEnd();
		if (!IsNumber(StartPart) || !IsNumber(EndPart) || !(TotalPart == TEXT("*") || IsNumber(TotalPart)))
		{
			return false;
		}
		const int64 Start = FCString::Atoi64(*StartPart);
		const int64 End = FCString::Atoi64(*EndPart);
		const int64 Total = TotalPart == TEXT("*") ? -1 : FCString::Atoi64(*TotalPart);
		if (Start < 0 || End < Start || (Total >= 0 && Total <= End))
		{
			return false;
		}
		OutStart = Start;
		OutEnd = End;
		OutTotal = Total;
		return true;
	}

	// A partial file shorter than the package can be resumed; any other size
	// starts fresh (full files are verified through the saved-package path).
	inline int64 ResumeOffset(int64 PartialSize, int64 ExpectedSize)
	{
		return PartialSize > 0 && PartialSize < ExpectedSize ? PartialSize : 0;
	}

	// 3, 6, 12, 24, 30 ... seconds.
	inline int32 RetryDelaySeconds(int32 Attempt, int32 BaseSeconds = 3, int32 MaxSeconds = 30)
	{
		if (Attempt <= 0)
		{
			return 0;
		}
		int64 Delay = FMath::Max(1, BaseSeconds);
		for (int32 Index = 1; Index < Attempt && Delay < MaxSeconds; ++Index)
		{
			Delay = FMath::Min<int64>(Delay * 2, FMath::Max(1, MaxSeconds));
		}
		return static_cast<int32>(FMath::Min<int64>(Delay, FMath::Max(1, MaxSeconds)));
	}

	inline bool ShouldAutoRetry(int32 FailedAttempts, int32 MaxAttempts = 5)
	{
		return FailedAttempts < FMath::Max(0, MaxAttempts);
	}

	// The release folder that contains the packaged Windows build. Returns an
	// empty string in the editor or any folder that is not a release layout.
	inline FString ReleaseRootFromProjectDir(const FString& ProjectDir)
	{
		if (ProjectDir.IsEmpty())
		{
			return FString();
		}
		FString Root = FPaths::ConvertRelativePathToFull(FPaths::Combine(ProjectDir, TEXT("../../")));
		FPaths::NormalizeDirectoryName(Root);
		const bool bLooksLikeRelease = FPaths::FileExists(Root / TEXT("Windows/WiesbadenSurvivors2.exe"))
			|| FPaths::DirectoryExists(Root / TEXT("Windows/WiesbadenSurvivors2"));
		return bLooksLikeRelease ? Root : FString();
	}
}
