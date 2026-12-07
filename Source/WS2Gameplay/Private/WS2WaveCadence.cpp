#include "WS2WaveCadence.h"

namespace WS2::WaveCadence
{
	namespace
	{
		struct FCadenceAnchor
		{
			float TimeFraction;
			float EarlyReleasedFraction;
			float LateReleasedFraction;
		};

		// Cumulative queue share at each fraction of the spawn window. The gentle
		// stretches leave room to move and collect before the next group arrives.
		constexpr FCadenceAnchor Anchors[] = {
			{0.16f, 0.19f, 0.16f},
			{0.32f, 0.34f, 0.31f},
			{0.42f, 0.38f, 0.35f},
			{0.60f, 0.60f, 0.57f},
			{0.68f, 0.64f, 0.62f},
			{0.87f, 0.81f, 0.80f},
			{1.00f, 1.00f, 1.00f}
		};
	}

	float ScheduledSpawnTime(int32 Ordinal, int32 Count, float Duration, int32 Wave)
	{
		if (Count <= 0 || Duration <= 0.f)
		{
			return 0.f;
		}

		// Give the opening telegraph enough time to read before the first group.
		const float First = FMath::Min(Duration, 1.f);
		if (Ordinal <= 0 || Count == 1)
		{
			return First;
		}

		// Keep the end of the wave active while still giving new arrivals time
		// to enter combat before the timed cleanup removes remaining enemies.
		const float TravelTime = FMath::Clamp(Duration * 0.10f, 2.f, 3.8f);
		const float Last = FMath::Max(First, Duration - TravelTime);
		if (Ordinal >= Count - 1)
		{
			return Last;
		}

		const float CampaignProgress = FMath::Clamp((static_cast<float>(Wave) - 1.f) / 19.f, 0.f, 1.f);
		const float DesiredShare = static_cast<float>(Ordinal) / (Count - 1);
		float PreviousTime = 0.f;
		float PreviousShare = 0.f;
		for (const FCadenceAnchor& Anchor : Anchors)
		{
			const float OfferedShare = FMath::Lerp(Anchor.EarlyReleasedFraction, Anchor.LateReleasedFraction, CampaignProgress);
			if (DesiredShare <= OfferedShare)
			{
				const float InSegment = (DesiredShare - PreviousShare) / (OfferedShare - PreviousShare);
				const float Time = FMath::Lerp(PreviousTime, Anchor.TimeFraction, InSegment);
				return FMath::Lerp(First, Last, Time);
			}
			PreviousTime = Anchor.TimeFraction;
			PreviousShare = OfferedShare;
		}
		return Last;
	}

	int32 BeatSize(int32 /*Wave*/, int32 BeatIndex)
	{
		// Cap individual bursts at five to keep placement, warning replication,
		// and rendering bounded on Android even in the final waves.
		return 4 + (BeatIndex % 3 == 1 ? 1 : 0);
	}

	void RemoveReleasedFromQueue(TArray<int32>& Queue, TConstArrayView<int32> ReleasedIndices)
	{
		for (int32 Index = ReleasedIndices.Num() - 1; Index >= 0; --Index)
		{
			Queue.RemoveAt(ReleasedIndices[Index], 1, EAllowShrinking::No);
		}
	}

	FVector2D EntrancePoint(const FVector2D& Extent, int32 Side, double Depth, double Lateral)
	{
		switch (Side)
		{
		case 0: return FVector2D(Extent.X * 0.5 + Lateral, Depth);
		case 1: return FVector2D(Extent.X - Depth, Extent.Y * 0.5 + Lateral);
		case 2: return FVector2D(Extent.X * 0.5 + Lateral, Extent.Y - Depth);
		default: return FVector2D(Depth, Extent.Y * 0.5 + Lateral);
		}
	}
}
