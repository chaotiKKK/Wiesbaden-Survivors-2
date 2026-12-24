#include "WS2PerfRecorder.h"

#include "Async/Async.h"
#include "HAL/CriticalSection.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"

namespace
{
	constexpr int32 FrameFlushCount = 180;
	constexpr int32 HapticFlushCount = 16;

	FCriticalSection GFileLock;
	TArray<FString> GPendingFrames;
	TArray<FString> GPendingHaptics;
	bool GHeaderWritten = false;

	FString OutputDir()
	{
		return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2"));
	}

	FString FramesPath()
	{
		return FPaths::Combine(OutputDir(), TEXT("perf_frames.csv"));
	}

	FString HapticsPath()
	{
		return FPaths::Combine(OutputDir(), TEXT("perf_haptics.csv"));
	}

	void EnsureHeader()
	{
		if (GHeaderWritten)
		{
			return;
		}
		GHeaderWritten = true;
		const FString Dir = OutputDir();
		IFileManager::Get().MakeDirectory(*Dir, true);
		FFileHelper::SaveStringToFile(TEXT("time_sec,frame_ms,wave,alive,shop,levelup,run,finished\n"),
			*FramesPath(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		FFileHelper::SaveStringToFile(TEXT("time_sec,event,duration_ms,usage,call_us\n"),
			*HapticsPath(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	void WriteChunks(const FString& FramesText, const FString& HapticsText)
	{
		FScopeLock Lock(&GFileLock);
		if (!FramesText.IsEmpty())
		{
			FFileHelper::SaveStringToFile(FramesText, *FramesPath(),
				FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(),
				EFileWrite::FILEWRITE_Append);
		}
		if (!HapticsText.IsEmpty())
		{
			FFileHelper::SaveStringToFile(HapticsText, *HapticsPath(),
				FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(),
				EFileWrite::FILEWRITE_Append);
		}
	}

	void FlushInternal(bool bBlocking)
	{
		if (!WS2PerfRecorder::IsEnabled())
		{
			return;
		}
		TArray<FString> Frames = MoveTemp(GPendingFrames);
		GPendingFrames.Reset();
		TArray<FString> Haptics = MoveTemp(GPendingHaptics);
		GPendingHaptics.Reset();
		if (Frames.IsEmpty() && Haptics.IsEmpty())
		{
			return;
		}
		FString FramesText;
		if (!Frames.IsEmpty())
		{
			FramesText = FString::Join(Frames, LINE_TERMINATOR);
			FramesText.Append(LINE_TERMINATOR);
		}
		FString HapticsText;
		if (!Haptics.IsEmpty())
		{
			HapticsText = FString::Join(Haptics, LINE_TERMINATOR);
			HapticsText.Append(LINE_TERMINATOR);
		}
		if (bBlocking)
		{
			WriteChunks(FramesText, HapticsText);
			return;
		}
		Async(EAsyncExecution::ThreadPool,
			[FramesText = MoveTemp(FramesText), HapticsText = MoveTemp(HapticsText)]()
			{
				WriteChunks(FramesText, HapticsText);
			});
	}
}

bool WS2PerfRecorder::IsEnabled()
{
	static const bool bEnabled = []()
	{
		bool bConfig = false;
		if (GConfig)
		{
			GConfig->GetBool(TEXT("WS2.Performance"), TEXT("FrameTrace"), bConfig, GGameUserSettingsIni);
		}
		return bConfig || FParse::Param(FCommandLine::Get(), TEXT("ws2perftrace"));
	}();
	return bEnabled;
}

void WS2PerfRecorder::RecordFrame(double EndTimeSeconds, double FrameMs, int32 Wave, int32 AliveEnemies,
	bool bShopOpen, bool bLevelUp, bool bRunStarted, bool bFinished)
{
	if (!IsEnabled())
	{
		return;
	}
	EnsureHeader();
	GPendingFrames.Add(FString::Printf(TEXT("%.6f,%.3f,%d,%d,%d,%d,%d,%d"),
		EndTimeSeconds, FrameMs, Wave, AliveEnemies, bShopOpen ? 1 : 0, bLevelUp ? 1 : 0, bRunStarted ? 1 : 0,
		bFinished ? 1 : 0));
	if (GPendingFrames.Num() >= FrameFlushCount)
	{
		FlushInternal(false);
	}
}

void WS2PerfRecorder::RecordHaptic(double TimeSeconds, const TCHAR* EventName, int32 DurationMs, const TCHAR* Usage, double CallUs)
{
	if (!IsEnabled())
	{
		return;
	}
	EnsureHeader();
	GPendingHaptics.Add(FString::Printf(TEXT("%.6f,%s,%d,%s,%.1f"),
		TimeSeconds, EventName, DurationMs, Usage, CallUs));
	if (GPendingHaptics.Num() >= HapticFlushCount)
	{
		FlushInternal(false);
	}
}

void WS2PerfRecorder::Flush()
{
	FlushInternal(false);
}

void WS2PerfRecorder::FlushBlocking()
{
	FlushInternal(true);
}
