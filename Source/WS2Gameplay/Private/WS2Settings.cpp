#include "WS2Settings.h"

#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/ConfigCacheIni.h"
#include "Rendering/SlateRenderer.h"

namespace
{
	constexpr TCHAR AudioSection[] = TEXT("WS2.Audio");
	constexpr TCHAR InterfaceSection[] = TEXT("WS2.Interface");
	constexpr TCHAR ControlsSection[] = TEXT("WS2.Controls");
	constexpr TCHAR VisionKey[] = TEXT("ColorVision");
	constexpr TCHAR WideZoomKey[] = TEXT("IsometricWideZoom");
	constexpr TCHAR LegacyThirdPersonKey[] = TEXT("ThirdPersonCamera");
	const TCHAR* const VolumeKeys[] = { TEXT("MasterPercent"), TEXT("MusicPercent"), TEXT("EffectsPercent") };
	const TCHAR* const ControlKeys[] = { TEXT("MoveUp"), TEXT("MoveDown"), TEXT("MoveLeft"), TEXT("MoveRight"),
		TEXT("Fire"), TEXT("Evade"), TEXT("Ability"), TEXT("Chat"), TEXT("ShopSlap"),
		TEXT("ShopOne"), TEXT("ShopTwo"), TEXT("ShopThree"), TEXT("ShopFour"), TEXT("ShopReroll"), TEXT("ShopSkip"),
		TEXT("Pause"), TEXT("CameraToggle"), TEXT("PadEvade"), TEXT("PadAbility") };
	static_assert(UE_ARRAY_COUNT(ControlKeys) == static_cast<int32>(WS2Settings::EBinding::Count));

	bool IsAllowedKey(WS2Settings::EBinding Binding, const FKey& Key)
	{
		const bool bGamepad = Binding >= WS2Settings::EBinding::PadEvade;
		const bool bMovement = Binding <= WS2Settings::EBinding::MoveRight;
		const bool bMouseUnavailable = bMovement || Binding == WS2Settings::EBinding::Pause;
		if (!Key.IsValid() || Key.IsGamepadKey() != bGamepad || (bMouseUnavailable && Key.IsMouseButton())
			|| Key.IsAxis1D() || Key.IsAxis2D() || Key.IsAxis3D())
		{
			return false;
		}
		const FKey Reserved[] = { EKeys::Escape, EKeys::Enter, EKeys::Tab, EKeys::Android_Back,
			EKeys::F11,
			EKeys::MiddleMouseButton,
			EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::RightShift,
			EKeys::Gamepad_Special_Right, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right,
			EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right };
		for (const FKey& Fixed : Reserved)
		{
			if (Key == Fixed)
			{
				return false;
			}
		}
		return true;
	}

	struct FPreferences
	{
		int32 Levels[3] = { 100, 100, 100 };
		EColorVisionDeficiency Vision = EColorVisionDeficiency::NormalVision;
		FKey Control[UE_ARRAY_COUNT(ControlKeys)];
		bool bWideZoom = false;
		bool bNeedsSave = false;

		FPreferences()
		{
			LoadControls();
			if (!GConfig)
			{
				return;
			}
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Levels); ++Index)
			{
				GConfig->GetInt(AudioSection, VolumeKeys[Index], Levels[Index], GGameUserSettingsIni);
				Levels[Index] = FMath::Clamp(Levels[Index], 0, 100);
			}
			int32 StoredVision = static_cast<int32>(Vision);
			if (GConfig->GetInt(InterfaceSection, VisionKey, StoredVision, GGameUserSettingsIni)
				&& StoredVision >= static_cast<int32>(EColorVisionDeficiency::NormalVision)
				&& StoredVision <= static_cast<int32>(EColorVisionDeficiency::Tritanope))
			{
				Vision = static_cast<EColorVisionDeficiency>(StoredVision);
			}
			// The old third-person toggle is removed. Ignore its stored value so
			// every profile starts at the default isometric distance; the key is
			// dropped on the next save.
			GConfig->GetBool(InterfaceSection, WideZoomKey, bWideZoom, GGameUserSettingsIni);
		}

		void LoadControls()
		{
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Control); ++Index)
			{
				Control[Index] = WS2Settings::DefaultKey(static_cast<WS2Settings::EBinding>(Index));
			}
			if (!GConfig)
			{
				return;
			}
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Control); ++Index)
			{
				FString Stored;
				if (GConfig->GetString(ControlsSection, ControlKeys[Index], Stored, GGameUserSettingsIni))
				{
					const FKey Candidate{ FName(*Stored) };
					if (IsAllowedKey(static_cast<WS2Settings::EBinding>(Index), Candidate))
					{
						// New actions can default to a key already assigned by an older
						// version. Keep assignments unique, just as interactive rebinding does.
						for (int32 Other = 0; Other < UE_ARRAY_COUNT(Control); ++Other)
						{
							if (Other != Index && Control[Other] == Candidate)
							{
								if (IsAllowedKey(static_cast<WS2Settings::EBinding>(Other), Control[Index]))
								{
									Control[Other] = Control[Index];
								}
								else
								{
									// The previous value cannot be moved to the conflicting action.
									// Keep the already resolved, valid assignments.
									Stored.Reset();
								}
								break;
							}
						}
						if (!Stored.IsEmpty())
						{
							Control[Index] = Candidate;
						}
					}
				}
			}
		}
	};

	FPreferences& Preferences()
	{
		static FPreferences Value;
		return Value;
	}
}

float WS2Settings::Level(EVolume Channel)
{
	return Preferences().Levels[static_cast<uint8>(Channel)] / 100.f;
}

void WS2Settings::SetLevel(EVolume Channel, float Value)
{
	FPreferences& Prefs = Preferences();
	const uint8 Index = static_cast<uint8>(Channel);
	const int32 Desired = FMath::RoundToInt(FMath::Clamp(Value, 0.f, 1.f) * 100.f);
	if (Prefs.Levels[Index] != Desired)
	{
		Prefs.Levels[Index] = Desired;
		Prefs.bNeedsSave = true;
		if (GConfig)
		{
			GConfig->SetInt(AudioSection, VolumeKeys[Index], Desired, GGameUserSettingsIni);
		}
	}
}

float WS2Settings::MusicGain()
{
	return Level(EVolume::Master) * Level(EVolume::Music);
}

float WS2Settings::EffectsGain()
{
	return Level(EVolume::Master) * Level(EVolume::Effects);
}

EColorVisionDeficiency WS2Settings::ColorVision()
{
	return Preferences().Vision;
}

void WS2Settings::SetColorVision(EColorVisionDeficiency Mode)
{
	FPreferences& Prefs = Preferences();
	if (Prefs.Vision != Mode)
	{
		Prefs.Vision = Mode;
		Prefs.bNeedsSave = true;
		if (GConfig)
		{
			GConfig->SetInt(InterfaceSection, VisionKey, static_cast<int32>(Mode), GGameUserSettingsIni);
		}
		ApplyColorVision();
		Save();
	}
}

void WS2Settings::ApplyColorVision()
{
	if (FSlateApplication::IsInitialized())
	{
		if (const auto Renderer = FSlateApplication::Get().GetRenderer())
		{
			const EColorVisionDeficiency Mode = ColorVision();
			Renderer->SetColorVisionDeficiencyType(Mode, Mode == EColorVisionDeficiency::NormalVision ? 0 : 7, true, false);
		}
	}
}

bool WS2Settings::WideCameraZoom()
{
	return Preferences().bWideZoom;
}

void WS2Settings::SetWideCameraZoom(bool bEnabled)
{
	FPreferences& Prefs = Preferences();
	if (Prefs.bWideZoom != bEnabled)
	{
		Prefs.bWideZoom = bEnabled;
		Prefs.bNeedsSave = true;
		if (GConfig)
		{
			GConfig->SetBool(InterfaceSection, WideZoomKey, bEnabled, GGameUserSettingsIni);
			GConfig->RemoveKey(InterfaceSection, LegacyThirdPersonKey, GGameUserSettingsIni);
		}
		Save();
	}
}

FKey WS2Settings::DefaultKey(EBinding Binding)
{
	static const FKey Defaults[] = { EKeys::W, EKeys::S, EKeys::A, EKeys::D, EKeys::SpaceBar,
		EKeys::LeftShift, EKeys::Q, EKeys::T, EKeys::Y, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four,
		EKeys::R, EKeys::Zero, EKeys::P, EKeys::V, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_FaceButton_Top };
	static_assert(UE_ARRAY_COUNT(Defaults) == static_cast<int32>(EBinding::Count));
	return Defaults[static_cast<uint8>(Binding)];
}

FKey WS2Settings::Key(EBinding Binding)
{
	return Preferences().Control[static_cast<uint8>(Binding)];
}

#if WITH_DEV_AUTOMATION_TESTS
void WS2Settings::ReloadKeysForTest()
{
	Preferences().LoadControls();
}
#endif

const TCHAR* WS2Settings::BindingLabel(EBinding Binding)
{
	static const TCHAR* const Labels[] = { TEXT("Bewegen vorwärts"), TEXT("Bewegen rückwärts"),
		TEXT("Bewegen links"), TEXT("Bewegen rechts"), TEXT("Feuern"), TEXT("Ausweichen"),
		TEXT("Fähigkeit"), TEXT("Chat öffnen"), TEXT("Schelle im Shop"),
		TEXT("Shop: Angebot 1"), TEXT("Shop: Angebot 2"), TEXT("Shop: Angebot 3"), TEXT("Shop: Angebot 4"),
		TEXT("Shop: Neu würfeln"), TEXT("Shop: Überspringen"), TEXT("Pause zusätzlich zu ESC"),
		TEXT("Kamera-Zoom umschalten (isometrisch)"),
		TEXT("Gamepad: Ausweichen"), TEXT("Gamepad: Fähigkeit") };
	static_assert(UE_ARRAY_COUNT(Labels) == static_cast<int32>(EBinding::Count));
	return Labels[static_cast<uint8>(Binding)];
}

FText WS2Settings::KeyName(const FKey& Bound)
{
	const FString Name = Bound.GetFName().ToString();
	// UE names keys in English; the rest of this screen is German.
	struct FLabel { const TCHAR* Key; const TCHAR* German; };
	static const FLabel Labels[] = {
		{ TEXT("SpaceBar"), TEXT("Leertaste") },
		{ TEXT("LeftShift"), TEXT("Umschalt links") },
		{ TEXT("RightShift"), TEXT("Umschalt rechts") },
		{ TEXT("LeftControl"), TEXT("Strg links") },
		{ TEXT("LeftMouseButton"), TEXT("Maustaste links") },
		{ TEXT("RightMouseButton"), TEXT("Maustaste rechts") },
		{ TEXT("Gamepad_LeftShoulder"), TEXT("Schulter links") },
		{ TEXT("Gamepad_RightShoulder"), TEXT("Schulter rechts") },
		{ TEXT("Gamepad_FaceButton_Bottom"), TEXT("Gamepad A") },
		{ TEXT("Gamepad_FaceButton_Right"), TEXT("Gamepad B") },
		{ TEXT("Gamepad_FaceButton_Left"), TEXT("Gamepad X") },
		{ TEXT("Gamepad_FaceButton_Top"), TEXT("Gamepad Y") },
		{ TEXT("Gamepad_LeftTrigger"), TEXT("Trigger links") },
		{ TEXT("Gamepad_RightTrigger"), TEXT("Trigger rechts") },
		{ TEXT("Gamepad_LeftThumbstick"), TEXT("Stick links") },
		{ TEXT("Gamepad_RightThumbstick"), TEXT("Stick rechts") },
	};
	for (const FLabel& Entry : Labels)
	{
		if (Name == Entry.Key)
		{
			return FText::FromString(Entry.German);
		}
	}
	return Bound.GetDisplayName();
}

FText WS2Settings::KeyDisplay(EBinding Binding)
{
	return KeyName(Key(Binding));
}

void WS2Settings::ResetAll()
{
	SetLevel(EVolume::Master, 1.f);
	SetLevel(EVolume::Music, 1.f);
	SetLevel(EVolume::Effects, 1.f);
	SetColorVision(EColorVisionDeficiency::NormalVision);
	SetWideCameraZoom(false);
	ResetKeys();
	Save();
}

bool WS2Settings::SetKey(EBinding Binding, const FKey& Value)
{
	if (!IsAllowedKey(Binding, Value))
	{
		return false;
	}
	FPreferences& Prefs = Preferences();
	const uint8 Index = static_cast<uint8>(Binding);
	if (Prefs.Control[Index] == Value)
	{
		return true;
	}
	for (int32 Other = 0; Other < UE_ARRAY_COUNT(Prefs.Control); ++Other)
	{
		if (Prefs.Control[Other] == Value)
		{
			if (!IsAllowedKey(static_cast<EBinding>(Other), Prefs.Control[Index]))
			{
				return false;
			}
			Prefs.Control[Other] = Prefs.Control[Index];
			if (GConfig)
			{
				GConfig->SetString(ControlsSection, ControlKeys[Other], *Prefs.Control[Other].GetFName().ToString(), GGameUserSettingsIni);
			}
			break;
		}
	}
	Prefs.Control[Index] = Value;
	Prefs.bNeedsSave = true;
	if (GConfig)
	{
		GConfig->SetString(ControlsSection, ControlKeys[Index], *Value.GetFName().ToString(), GGameUserSettingsIni);
	}
	Save();
	return true;
}

void WS2Settings::ResetKeys()
{
	FPreferences& Prefs = Preferences();
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Prefs.Control); ++Index)
	{
		Prefs.Control[Index] = DefaultKey(static_cast<EBinding>(Index));
		if (GConfig)
		{
			GConfig->RemoveKey(ControlsSection, ControlKeys[Index], GGameUserSettingsIni);
		}
	}
	Prefs.bNeedsSave = true;
	Save();
}

void WS2Settings::ApplyMovementKeys(UPlayerInput& Input, TArray<FKey>& AppliedKeys)
{
	const FName Axes[] = { TEXT("MoveForward"), TEXT("MoveForward"), TEXT("MoveRight"), TEXT("MoveRight") };
	const float Signs[] = { 1.f, -1.f, -1.f, 1.f };
	if (AppliedKeys.IsEmpty())
	{
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Axes); ++Index)
		{
			AppliedKeys.Add(DefaultKey(static_cast<EBinding>(Index)));
		}
	}
	FKey Desired[UE_ARRAY_COUNT(Axes)];
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Axes); ++Index)
	{
		Desired[Index] = Key(static_cast<EBinding>(Index));
		if (Desired[Index] != AppliedKeys[Index])
		{
			// UPlayerInput::RemoveAxisMapping matches name + key, not scale.
			// Remove all old entries before adding any swapped destination.
			Input.RemoveAxisMapping(FInputAxisKeyMapping(Axes[Index], AppliedKeys[Index], Signs[Index]));
		}
	}
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Axes); ++Index)
	{
		if (Desired[Index] != AppliedKeys[Index])
		{
			Input.AddAxisMapping(FInputAxisKeyMapping(Axes[Index], Desired[Index], Signs[Index]));
			AppliedKeys[Index] = Desired[Index];
		}
	}
	Input.FlushPressedKeys();
	Input.ForceRebuildingKeyMaps();
}

void WS2Settings::Save()
{
	FPreferences& Prefs = Preferences();
	if (Prefs.bNeedsSave && GConfig)
	{
		GConfig->Flush(false, GGameUserSettingsIni);
		Prefs.bNeedsSave = false;
	}
}
