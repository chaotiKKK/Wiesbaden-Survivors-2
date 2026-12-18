#pragma once

#include "CoreMinimal.h"

/**
 * Pure statistics and recommendation policy for the dense-wave benchmark run
 * (-ws2benchmark). The runner feeds real frame times per quality tier; this
 * file computes the numbers and recommends the highest tier that reaches the
 * frame-rate target, or tier 0 when none does.
 */
namespace WS2Benchmark
{
	struct FFrameStats
	{
		int32 Frames = 0;
		float AvgFps = 0.f;
		float AvgFrameMs = 0.f;
		float P95FrameMs = 0.f;
		float MinFps = 0.f;
	};

	struct FStageResult
	{
		int32 Tier = 0;
		FFrameStats Stats;
	};

	/** Ignores zero, negative and non-finite frame times. */
	FFrameStats ComputeStats(const TArray<float>& FrameMs);
	bool MeetsTarget(const FFrameStats& Stats, float TargetFps = 60.f);
	int32 RecommendTier(const TArray<FStageResult>& Stages, float TargetFps = 60.f);
	FString BuildJson(const FString& ArenaId, int32 Enemies, float Seconds, float TargetFps,
		const TArray<FStageResult>& Stages, int32 RecommendedTier, const FString& Cpu,
		const FString& Gpu, const FString& Note);
}
