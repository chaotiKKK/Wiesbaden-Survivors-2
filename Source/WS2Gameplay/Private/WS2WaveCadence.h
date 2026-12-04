#pragma once

#include "CoreMinimal.h"

namespace WS2::WaveCadence
{
	/** Returns the wave-relative release time for the zero-based index in the authored queue. */
	float ScheduledSpawnTime(int32 Ordinal, int32 Count, float Duration, int32 Wave);
}
