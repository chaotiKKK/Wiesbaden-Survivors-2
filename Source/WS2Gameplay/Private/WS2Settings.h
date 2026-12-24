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
	EColorVisionDeficiency ColorVision();
	void SetColorVision(EColorVisionDeficiency Mode);
	void ApplyColorVision();
	/** Persisted isometric zoom preference: false = fixed Brotato distance, true = wide. */
	bool WideCameraZoom();
	void SetWideCameraZoom(bool bEnabled);
	/** Compatibility aliases for older proof captures; map to the isometric wide zoom. */
	inline bool ThirdPersonCamera() { return WideCameraZoom(); }
	inline void SetThirdPersonCamera(bool bEnabled) { SetWideCameraZoom(bEnabled); }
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
	FText KeyName(const FKey& Key);
	FText KeyDisplay(EBinding Binding);
	/** Volumes, colour vision and keys back to their shipped defaults. */
	void ResetAll();
	void Save();
}
