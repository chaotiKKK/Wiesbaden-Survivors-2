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

		const float First = FMath::Min(Duration, 0.35f);
		if (Ordinal <= 0 || Count == 1)
		{
			return First;
		}

		const float TravelTime = FMath::Clamp(Duration * 0.17f, 4.5f, 6.5f);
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
}
