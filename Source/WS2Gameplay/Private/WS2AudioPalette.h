#pragma once

#include "WS2Audio.h"

namespace WS2Audio::Palette
{
	constexpr int32 SampleRate = 22050;
	constexpr int32 VariationCount = 3;

	/** Synthesizes one deterministic mono PCM clip. Runtime gain is applied by the mixer. */
	void Generate(ESfx Sfx, int32 Variation, TArray<int16>& OutPcm);
}
