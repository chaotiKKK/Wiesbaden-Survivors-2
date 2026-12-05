#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Rendering/RenderingCommon.h"

namespace WS2Settings
{
	enum class EVolume : uint8
	{
		Master,
		Music,
		Effects
	};

	enum class EBinding : uint8
	{
		MoveUp,
		MoveDown,
		MoveLeft,
		MoveRight,
		Fire,
		Evade,
		Ability,
		PadEvade,
		PadAbility,
		Count
	};

	float Level(EVolume Channel);
	void SetLevel(EVolume Channel, float Value);
	float MusicGain();
	float EffectsGain();
	EColorVisionDeficiency ColorVision();
	void SetColorVision(EColorVisionDeficiency Mode);
	void ApplyColorVision();
	FKey Key(EBinding Binding);
	FKey DefaultKey(EBinding Binding);
	bool SetKey(EBinding Binding, const FKey& Value);
	void ResetKeys();
	void Save();
}
