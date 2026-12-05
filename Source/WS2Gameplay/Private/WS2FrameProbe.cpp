#include "WS2FrameProbe.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WS2GameMode.h"

namespace
{
	thread_local WS2FrameProbe::FTimings IntervalTimings;

	const TCHAR* ScopeNames[] = {
		TEXT("enemy_simulation_ms"), TEXT("navigation_ms"), TEXT("enemy_overlap_ms"),
		TEXT("friendly_shot_simulation_ms"), TEXT("crowd_render_ms"), TEXT("projectile_layer_setup_ms"),
		TEXT("weapon_effect_render_ms"), TEXT("effect_layer_setup_ms"), TEXT("trace_write_ms")
	};
	static_assert(UE_ARRAY_COUNT(ScopeNames) == WS2FrameProbe::ScopeCount);
}

bool WS2FrameProbe::IsEnabled()
{
	static const bool bEnabled = FParse::Param(FCommandLine::Get(), TEXT("ws2frameproof"));
	return bEnabled;
}

WS2FrameProbe::FTimings WS2FrameProbe::TakeTimings()
{
	const FTimings Result = IntervalTimings;
	IntervalTimings = {};
	return Result;
}

void WS2FrameProbe::RecordScreenshotRequest()
{
	if (IsEnabled())
	{
		++IntervalTimings.ScreenshotRequests;
	}
}

WS2FrameProbe::FScope::FScope(EScope InScope)
	: Scope(InScope), Started(IsEnabled() ? FPlatformTime::Seconds() : 0.0)
{
}

WS2FrameProbe::FScope::~FScope()
{
	if (Started > 0.0)
	{
		IntervalTimings.Milliseconds[static_cast<int32>(Scope)] += (FPlatformTime::Seconds() - Started) * 1000.0;
	}
}

void AWS2GameMode::WriteFrameProbe() const
{
	if (FrameProbeSamples.IsEmpty())
	{
		return;
	}

	FString Csv = TEXT("seconds,wall_ms,alive,screenshot_requests");
	for (const TCHAR* Name : ScopeNames)
	{
		Csv.AppendChar(TEXT(','));
		Csv += Name;
	}
	Csv.AppendChar(TEXT('\n'));
	Csv.Reserve(Csv.Len() + FrameProbeSamples.Num() * 92);
	for (const WS2FrameProbe::FSample& Sample : FrameProbeSamples)
	{
		Csv.Appendf(TEXT("%.6f,%.4f,%d,%d"), Sample.TimeSeconds, Sample.WallMilliseconds,
			Sample.Alive, Sample.Timings.ScreenshotRequests);
		for (const double Ms : Sample.Timings.Milliseconds)
		{
			Csv.Appendf(TEXT(",%.4f"), Ms);
		}
		Csv.AppendChar(TEXT('\n'));
	}

	const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2"));
	IFileManager::Get().MakeDirectory(*Directory, true);
	if (!FFileHelper::SaveStringToFile(Csv, *FPaths::Combine(Directory, TEXT("frame_proof.csv")),
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not write the WS2 frame proof to %s"), *Directory);
	}
}
