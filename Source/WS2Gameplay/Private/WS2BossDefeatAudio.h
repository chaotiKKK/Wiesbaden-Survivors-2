#pragma once

#include "CoreMinimal.h"

namespace WS2BossDefeatAudio
{
	/** Creates a deterministic mono PCM clip for a stone or bronze boss collapse. */
	void Build(TArray<int16>& OutPCM, int32 SampleRate, bool bMetallic);
}
