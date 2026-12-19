#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace WS2MenuAudio
{
	enum class ECue : uint8
	{
		Select,
		Confirm,
		Back,
		Unavailable,
		Purchase,
		Reward
	};

	void Play(UWorld* World, ECue Cue);
	/** Plays a UI cue scaled by an explicit gain (used for the music volume preview). */
	void PlayWithGain(UWorld* World, ECue Cue, float Gain);
	const TCHAR* CueAssetPath(ECue Cue);
}
