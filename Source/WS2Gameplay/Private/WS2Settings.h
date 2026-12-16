#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Rendering/RenderingCommon.h"

class UPlayerInput;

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
		Chat,
		ShopSlap,
		ShopOne,
		ShopTwo,
		ShopThree,
		ShopFour,
		ShopReroll,
		ShopSkip,
		Pause,
		CameraToggle,
		PadEvade,
		PadAbility,
		Count
	};

	float Level(EVolume Channel);
	void SetLevel(EVolume Channel, float Value);
	float MusicGain();
	float EffectsGain();
	/** Optional cosmetic dance mode on the title screen and behind the arena fence. */
	bool DanceModeEnabled();
	void SetDanceModeEnabled(bool bEnabled);
	void ToggleDanceMode();
	EColorVisionDeficiency ColorVision();
	void SetColorVision(EColorVisionDeficiency Mode);
	void ApplyColorVision();
	FKey Key(EBinding Binding);
	FKey DefaultKey(EBinding Binding);
	bool SetKey(EBinding Binding, const FKey& Value);
	void ResetKeys();
	/** Update all four axis bindings together so swapping opposing keys is safe. */
	void ApplyMovementKeys(UPlayerInput& Input, TArray<FKey>& AppliedKeys);
#if WITH_DEV_AUTOMATION_TESTS
	void ReloadKeysForTest();
#endif
	/** German action name, shared by the settings list and the controls page. */
	const TCHAR* BindingLabel(EBinding Binding);
	/** Key name as the player should read it. */
	FText KeyDisplay(EBinding Binding);
	/** Volumes, colour vision and keys back to their shipped defaults. */
	void ResetAll();
	void Save();
}
