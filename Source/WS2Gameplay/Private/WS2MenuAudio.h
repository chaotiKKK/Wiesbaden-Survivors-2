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
}
