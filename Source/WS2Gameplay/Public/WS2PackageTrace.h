#pragma once

#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/DateTime.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WS2FrameProbe.h"

namespace WS2PackageTrace
{
	/** Test hook: when set, every trace line is copied here before the file write. */
	inline TArray<FString>* GCaptureLines = nullptr;

	/** Cached -ws2trace=<file> path; parsed once instead of on every trace call. */
	inline const FString& TracePath()
	{
		static const FString Cached = []()
		{
			FString Value;
			FParse::Value(FCommandLine::Get(), TEXT("ws2trace="), Value);
			return Value;
		}();
		return Cached;
	}

	/** True when file tracing or the test capture hook is active. */
	inline bool IsEnabled()
	{
		return GCaptureLines != nullptr || !TracePath().IsEmpty();
	}

	/** Appends one acceptance line to the path passed with -ws2trace=<file>. */
	inline void Write(const FString& Line)
	{
		if (GCaptureLines)
		{
			GCaptureLines->Add(Line);
		}
		const FString& Path = TracePath();
		if (Path.IsEmpty())
		{
			return;
		}

#if !UE_BUILD_SHIPPING
		const WS2FrameProbe::FScope Timing(WS2FrameProbe::EScope::TraceWrite);
#endif
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
		const FString Prefix = FString::Printf(TEXT("[%s pid=%d pkg=%s] "),
			*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
			FPlatformProcess::GetCurrentProcessId(), *FPaths::ProjectDir());
		FString Out = Prefix + Line;
		Out.Append(LINE_TERMINATOR);
		bool bWritten = false;
		for (int32 Attempt = 0; Attempt < 5 && !bWritten; ++Attempt)
		{
			bWritten = FFileHelper::SaveStringToFile(Out, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
				&IFileManager::Get(), EFileWrite::FILEWRITE_Append);
			if (!bWritten)
			{
				// Another process reading the trace can make one append fail; a proof
				// RESULT marker must not be lost to that short race.
				FPlatformProcess::Sleep(0.02f);
			}
		}
		if (!bWritten)
		{
			const FString Fallback = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2PackageTrace.log"));
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(Fallback), true);
			FFileHelper::SaveStringToFile(Out, *Fallback, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
				&IFileManager::Get(), EFileWrite::FILEWRITE_Append);
		}
	}
}
