#include "WS2Benchmark.h"

namespace
{
	FString EscapeJson(const FString& Value)
	{
		FString Out = Value;
		Out.ReplaceInline(TEXT("\\"), TEXT("\\\\"));
		Out.ReplaceInline(TEXT("\""), TEXT("\\\""));
		Out.ReplaceInline(TEXT("\n"), TEXT("\\n"));
		Out.ReplaceInline(TEXT("\r"), TEXT(""));
		return Out;
	}

	const TCHAR* TierLabel(int32 Tier)
	{
		static const TCHAR* Labels[] = { TEXT("NIEDRIG"), TEXT("MITTEL"), TEXT("HOCH"), TEXT("EPISCH") };
		return Labels[FMath::Clamp(Tier, 0, 3)];
	}
}

WS2Benchmark::FFrameStats WS2Benchmark::ComputeStats(const TArray<float>& FrameMs)
{
	FFrameStats Stats;
	TArray<float> Valid;
	Valid.Reserve(FrameMs.Num());
	double SumMs = 0.0;
	for (const float Ms : FrameMs)
	{
		if (FMath::IsFinite(Ms) && Ms > 0.f)
		{
			Valid.Add(Ms);
			SumMs += Ms;
		}
	}
	Stats.Frames = Valid.Num();
	if (Stats.Frames == 0)
	{
		return Stats;
	}
	Valid.Sort();
	Stats.AvgFrameMs = static_cast<float>(SumMs / Stats.Frames);
	Stats.AvgFps = Stats.AvgFrameMs > 0.f ? 1000.f / Stats.AvgFrameMs : 0.f;
	const int32 P95Index = FMath::Clamp(FMath::FloorToInt(0.95f * Stats.Frames), 0, Stats.Frames - 1);
	Stats.P95FrameMs = Valid[P95Index];
	Stats.MinFps = Valid.Last() > 0.f ? 1000.f / Valid.Last() : 0.f;
	return Stats;
}

bool WS2Benchmark::MeetsTarget(const FFrameStats& Stats, float TargetFps)
{
	return Stats.Frames > 0 && Stats.AvgFps >= TargetFps;
}

int32 WS2Benchmark::RecommendTier(const TArray<FStageResult>& Stages, float TargetFps)
{
	int32 Best = 0;
	for (const FStageResult& Stage : Stages)
	{
		if (Stage.Tier > Best && MeetsTarget(Stage.Stats, TargetFps))
		{
			Best = Stage.Tier;
		}
	}
	return Best;
}

FString WS2Benchmark::BuildJson(const FString& ArenaId, int32 Enemies, float Seconds, float TargetFps,
	const TArray<FStageResult>& Stages, int32 RecommendedTier, const FString& Cpu,
	const FString& Gpu, const FString& Note)
{
	FString Rows;
	for (int32 Index = 0; Index < Stages.Num(); ++Index)
	{
		const FStageResult& Stage = Stages[Index];
		const bool bMeets = MeetsTarget(Stage.Stats, TargetFps);
		Rows += FString::Printf(
			TEXT("    { \"tier\": %d, \"quality\": \"%s\", \"frames\": %d, \"avgFps\": %.2f, \"avgFrameMs\": %.2f, \"p95FrameMs\": %.2f, \"minFps\": %.2f, \"meetsTarget\": %s }%s\n"),
			Stage.Tier, TierLabel(Stage.Tier), Stage.Stats.Frames, Stage.Stats.AvgFps,
			Stage.Stats.AvgFrameMs, Stage.Stats.P95FrameMs, Stage.Stats.MinFps,
			bMeets ? TEXT("true") : TEXT("false"),
			Index + 1 < Stages.Num() ? TEXT(",") : TEXT(""));
	}
	return FString::Printf(
		TEXT("{\n  \"arena\": \"%s\",\n  \"enemies\": %d,\n  \"secondsPerTier\": %.2f,\n  \"targetFps\": %.1f,\n  \"targetFrameMs\": %.3f,\n  \"recommendedTier\": %d,\n  \"recommendedQuality\": \"%s\",\n  \"stages\": [\n%s  ],\n  \"cpu\": \"%s\",\n  \"gpu\": \"%s\",\n  \"note\": \"%s\"\n}\n"),
		*EscapeJson(ArenaId), Enemies, Seconds, TargetFps, TargetFps > 0.f ? 1000.f / TargetFps : 0.f,
		RecommendedTier, TierLabel(RecommendedTier), *Rows,
		*EscapeJson(Cpu), *EscapeJson(Gpu), *EscapeJson(Note));
}
