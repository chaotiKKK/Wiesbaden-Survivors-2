#pragma once

#include "CoreMinimal.h"

namespace WS2::WaveCadence
{
	/** Returns the wave-relative release time for the zero-based index in the authored queue. */
	float ScheduledSpawnTime(int32 Ordinal, int32 Count, float Duration, int32 Wave);

	int32 BeatSize(int32 Wave, int32 BeatIndex);
	/** Remove the successfully released queue positions, listed in ascending order. */
	void RemoveReleasedFromQueue(TArray<int32>& Queue, TConstArrayView<int32> ReleasedIndices);
	/** Gates run north, east, south, west in arena-local coordinates. */
	FVector2D EntrancePoint(const FVector2D& Extent, int32 Side, double Depth, double Lateral);
}
