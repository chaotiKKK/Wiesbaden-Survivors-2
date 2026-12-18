#include "WS2TouchControls.h"

#include "WS2InterfaceStyle.h"

#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Styling/CoreStyle.h"
#include "SWS2FocusButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr TCHAR TouchSection[] = TEXT("WS2.Touch");
	constexpr int32 SizeSteps[] = { 85, 100, 115, 130 };
	constexpr int32 MarginSteps[] = { 0, 2, 4, 6 };

	const TCHAR* ControlKey(WS2Touch::EControl Control)
	{
		switch (Control)
		{
		case WS2Touch::EControl::DPadUp:    return TEXT("DPadUp");
		case WS2Touch::EControl::DPadDown:  return TEXT("DPadDown");
		case WS2Touch::EControl::DPadLeft:  return TEXT("DPadLeft");
		case WS2Touch::EControl::DPadRight: return TEXT("DPadRight");
		case WS2Touch::EControl::FaceA:     return TEXT("FaceA");
		case WS2Touch::EControl::FaceB:     return TEXT("FaceB");
		case WS2Touch::EControl::FaceX:     return TEXT("FaceX");
		case WS2Touch::EControl::FaceY:     return TEXT("FaceY");
		case WS2Touch::EControl::ShoulderL: return TEXT("ShoulderL");
		case WS2Touch::EControl::ShoulderR: return TEXT("ShoulderR");
		default:                            return TEXT("Unknown");
		}
	}

	const TCHAR* ActionKey(WS2Touch::EAction Action)
	{
		switch (Action)
		{
		case WS2Touch::EAction::MoveUp:     return TEXT("MoveUp");
		case WS2Touch::EAction::MoveDown:   return TEXT("MoveDown");
		case WS2Touch::EAction::MoveLeft:   return TEXT("MoveLeft");
		case WS2Touch::EAction::MoveRight:  return TEXT("MoveRight");
		case WS2Touch::EAction::Fire:       return TEXT("Fire");
		case WS2Touch::EAction::Ability:    return TEXT("Ability");
		case WS2Touch::EAction::Evade:      return TEXT("Evade");
		case WS2Touch::EAction::Slap:       return TEXT("Slap");
		case WS2Touch::EAction::ShopReroll: return TEXT("ShopReroll");
		case WS2Touch::EAction::ShopSkip:   return TEXT("ShopSkip");
		case WS2Touch::EAction::ShopClose:  return TEXT("ShopClose");
		case WS2Touch::EAction::Pause:      return TEXT("Pause");
		default:                            return TEXT("Unknown");
		}
	}

	bool ParseAction(const FString& Text, WS2Touch::EAction& Out)
	{
		for (int32 Index = 0; Index < WS2Touch::ActionCount; ++Index)
		{
			const WS2Touch::EAction Candidate = static_cast<WS2Touch::EAction>(Index);
			if (Text.Equals(ActionKey(Candidate), ESearchCase::IgnoreCase))
			{
				Out = Candidate;
				return true;
			}
		}
		return false;
	}

	int32 NearestStep(int32 Value, const int32* Steps, int32 StepCount)
	{
		int32 Best = Steps[0];
		int32 BestDelta = TNumericLimits<int32>::Max();
		for (int32 Index = 0; Index < StepCount; ++Index)
		{
			const int32 Delta = FMath::Abs(Value - Steps[Index]);
			if (Delta < BestDelta)
			{
				BestDelta = Delta;
				Best = Steps[Index];
			}
		}
		return Best;
	}

	TSharedRef<SWidget> TouchButton(WS2Touch::EAction Action, const TCHAR* Glyph, float Cell,
		const TSharedPtr<WS2Touch::FHandlers>& Handlers, bool bPrimary)
	{
		const float GlyphFont = FMath::Max(24.f, Cell * 0.36f);
		const float LabelFont = FMath::Max(12.f, Cell * 0.125f);
		return SNew(SBox).WidthOverride(Cell).HeightOverride(Cell).Padding(FMargin(2.f))
			[
				SNew(SWS2FocusButton)
				.ButtonStyle(&WS2InterfaceStyle::Button(bPrimary))
				.ContentPadding(FMargin(1.f))
				.TouchMethod(EButtonTouchMethod::Down)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.AccessibleText(FText::FromString(WS2Touch::ActionLabel(Action)))
				.IsEnabled_Lambda([Handlers, Action]
				{
					return !Handlers->IsEnabled || Handlers->IsEnabled(Action);
				})
				.OnPressed_Lambda([Handlers, Action]
				{
					if (Handlers->OnAction)
					{
						Handlers->OnAction(Action, true);
					}
				})
				.OnReleased_Lambda([Handlers, Action]
				{
					if (Handlers->OnAction)
					{
						Handlers->OnAction(Action, false);
					}
				})
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(Glyph))
						.Font_Lambda([GlyphFont] { return WS2InterfaceStyle::Font(GlyphFont); })
						.ColorAndOpacity(WS2InterfaceStyle::Text)
					]
									+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(2.f, 0.f)
				[
					SNew(SScaleBox).Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(WS2Touch::ActionLabel(Action)))
						.Font_Lambda([LabelFont] { return WS2InterfaceStyle::Font(LabelFont, false); })
						.ColorAndOpacity(WS2InterfaceStyle::Text)
					]
				]
			]
		];
	}

	TSharedRef<SWidget> EmptyCell(float Cell)
	{
		return SNew(SBox).WidthOverride(Cell).HeightOverride(Cell);
	}

	TSharedRef<SWidget> SlapButton(float Cell, const TSharedPtr<WS2Touch::FHandlers>& Handlers)
	{
		const float GlyphFont = FMath::Max(34.f, Cell * 0.32f);
		const float LabelFont = FMath::Max(16.f, Cell * 0.12f);
		return SNew(SBox).WidthOverride(Cell).HeightOverride(Cell)
			[
				SNew(SWS2FocusButton)
				.ButtonStyle(&WS2InterfaceStyle::Button(true))
				.ContentPadding(FMargin(6.f))
				.TouchMethod(EButtonTouchMethod::Down)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.AccessibleText(FText::FromString(TEXT("Schelle am Mitspieler")))
				.IsEnabled_Lambda([Handlers]
				{
					return !Handlers->IsEnabled || Handlers->IsEnabled(WS2Touch::EAction::Slap);
				})
				.OnPressed_Lambda([Handlers]
				{
					if (Handlers->OnAction)
					{
						Handlers->OnAction(WS2Touch::EAction::Slap, true);
					}
				})
				.OnReleased_Lambda([Handlers]
				{
					if (Handlers->OnAction)
					{
						Handlers->OnAction(WS2Touch::EAction::Slap, false);
					}
				})
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("Y")))
						.Font_Lambda([GlyphFont] { return WS2InterfaceStyle::Font(GlyphFont); })
						.ColorAndOpacity(WS2InterfaceStyle::Text)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(SScaleBox).Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("Schelle")))
							.Font_Lambda([LabelFont] { return WS2InterfaceStyle::Font(LabelFont); })
							.ColorAndOpacity(WS2InterfaceStyle::Text)
						]
					]
				]
			];
	}
}

namespace
{
	WS2Touch::EAction DefaultAction(WS2Touch::EControl Control)
	{
		switch (Control)
		{
		case WS2Touch::EControl::DPadUp:    return WS2Touch::EAction::MoveUp;
		case WS2Touch::EControl::DPadDown:  return WS2Touch::EAction::MoveDown;
		case WS2Touch::EControl::DPadLeft:  return WS2Touch::EAction::MoveLeft;
		case WS2Touch::EControl::DPadRight: return WS2Touch::EAction::MoveRight;
		case WS2Touch::EControl::FaceA:     return WS2Touch::EAction::Fire;
		case WS2Touch::EControl::FaceB:     return WS2Touch::EAction::ShopClose;
		case WS2Touch::EControl::FaceX:     return WS2Touch::EAction::Ability;
		case WS2Touch::EControl::FaceY:     return WS2Touch::EAction::Slap;
		case WS2Touch::EControl::ShoulderL: return WS2Touch::EAction::Evade;
		case WS2Touch::EControl::ShoulderR: return WS2Touch::EAction::ShopReroll;
		default:                            return WS2Touch::EAction::Count;
		}
	}
}

WS2Touch::FLayout::FLayout()
{
	for (int32 Index = 0; Index < ControlCount; ++Index)
	{
		Controls[Index] = DefaultAction(static_cast<EControl>(Index));
	}
}

WS2Touch::FLayout WS2Touch::Defaults()
{
	return FLayout();
}

bool WS2Touch::IsMoveAction(EAction Action)
{
	return Action == EAction::MoveUp || Action == EAction::MoveDown
		|| Action == EAction::MoveLeft || Action == EAction::MoveRight;
}

bool WS2Touch::IsCompatible(EControl Control, EAction Action)
{
	if (Action < EAction::MoveUp || Action >= EAction::Count)
	{
		return false;
	}
	const bool bDirectional = IsMoveAction(Action);
	switch (Control)
	{
	case EControl::DPadUp:
	case EControl::DPadDown:
	case EControl::DPadLeft:
	case EControl::DPadRight:
		return bDirectional;
	case EControl::FaceA:
	case EControl::FaceB:
	case EControl::FaceX:
	case EControl::FaceY:
	case EControl::ShoulderL:
	case EControl::ShoulderR:
		return !bDirectional;
	default:
		return false;
	}
}

WS2Touch::FLayout WS2Touch::Sanitize(const FLayout& In)
{
	FLayout Out = In;
	Out.SizePercent = NearestStep(In.SizePercent, SizeSteps, static_cast<int32>(UE_ARRAY_COUNT(SizeSteps)));
	Out.MarginPercent = NearestStep(In.MarginPercent, MarginSteps, static_cast<int32>(UE_ARRAY_COUNT(MarginSteps)));
	const FLayout Default = Defaults();

	bool Used[ActionCount] = {};
	for (int32 Index = 0; Index < ControlCount; ++Index)
	{
		const EAction Action = In.Controls[Index];
		const int32 ActionIndex = static_cast<int32>(Action);
		if (ActionIndex < 0 || ActionIndex >= ActionCount
			|| !IsCompatible(static_cast<EControl>(Index), Action) || Used[ActionIndex])
		{
			Out.Controls[Index] = Default.Controls[Index];
		}
		Used[static_cast<int32>(Out.Controls[Index])] = true;
	}
	// A reset default can still be taken by an earlier explicit choice; resolve
	// the remaining collision with the first unused compatible action.
	bool Taken[ActionCount] = {};
	for (int32 Index = 0; Index < ControlCount; ++Index)
	{
		const int32 Candidate = static_cast<int32>(Out.Controls[Index]);
		if (Candidate < 0 || Candidate >= ActionCount)
		{
			Out.Controls[Index] = Default.Controls[Index];
			continue;
		}
		if (!Taken[Candidate])
		{
			Taken[Candidate] = true;
			continue;
		}
		bool bResolved = false;
		for (int32 Step = 0; Step < ActionCount && !bResolved; ++Step)
		{
			const EAction Option = static_cast<EAction>((Candidate + Step + 1) % ActionCount);
			if (IsCompatible(static_cast<EControl>(Index), Option) && !Taken[static_cast<int32>(Option)])
			{
				Out.Controls[Index] = Option;
				Taken[static_cast<int32>(Option)] = true;
				bResolved = true;
			}
		}
	}
	return Out;
}

TMap<FString, FString> WS2Touch::ToConfig(const FLayout& Layout)
{
	TMap<FString, FString> Values;
	Values.Add(TEXT("Enabled"), Layout.bEnabled ? TEXT("1") : TEXT("0"));
	Values.Add(TEXT("SizePercent"), FString::FromInt(Layout.SizePercent));
	Values.Add(TEXT("MarginPercent"), FString::FromInt(Layout.MarginPercent));
	Values.Add(TEXT("LeftHanded"), Layout.bLeftHanded ? TEXT("1") : TEXT("0"));
	for (int32 Index = 0; Index < ControlCount; ++Index)
	{
		const EControl Control = static_cast<EControl>(Index);
		Values.Add(FString::Printf(TEXT("Control_%s"), ControlKey(Control)),
			ActionKey(Layout.Controls[Index]));
	}
	return Values;
}

WS2Touch::FLayout WS2Touch::FromConfig(const TMap<FString, FString>& Values)
{
	FLayout Layout = Defaults();
	auto Flag = [&Values](const TCHAR* Key, bool bFallback)
	{
		const FString* Value = Values.Find(Key);
		if (!Value)
		{
			return bFallback;
		}
		return Value->Equals(TEXT("1")) || Value->Equals(TEXT("true"), ESearchCase::IgnoreCase)
			|| Value->Equals(TEXT("on"), ESearchCase::IgnoreCase);
	};
	Layout.bEnabled = Flag(TEXT("Enabled"), Layout.bEnabled);
	Layout.bLeftHanded = Flag(TEXT("LeftHanded"), Layout.bLeftHanded);
	if (const FString* Value = Values.Find(TEXT("SizePercent")); Value && Value->IsNumeric())
	{
		Layout.SizePercent = FCString::Atoi(**Value);
	}
	if (const FString* Value = Values.Find(TEXT("MarginPercent")); Value && Value->IsNumeric())
	{
		Layout.MarginPercent = FCString::Atoi(**Value);
	}
	for (int32 Index = 0; Index < ControlCount; ++Index)
	{
		const EControl Control = static_cast<EControl>(Index);
		const FString Key = FString::Printf(TEXT("Control_%s"), ControlKey(Control));
		if (const FString* Value = Values.Find(Key))
		{
			EAction Parsed = EAction::Count;
			if (ParseAction(*Value, Parsed))
			{
				Layout.Controls[Index] = Parsed;
			}
		}
	}
	return Sanitize(Layout);
}

WS2Touch::FLayout WS2Touch::Load()
{
	if (!GConfig)
	{
		return Defaults();
	}
	TMap<FString, FString> Values;
	bool bEnabled = true;
	int32 SizePercent = 100;
	int32 MarginPercent = 2;
	bool bLeftHanded = false;
	GConfig->GetBool(TouchSection, TEXT("Enabled"), bEnabled, GGameUserSettingsIni);
	GConfig->GetInt(TouchSection, TEXT("SizePercent"), SizePercent, GGameUserSettingsIni);
	GConfig->GetInt(TouchSection, TEXT("MarginPercent"), MarginPercent, GGameUserSettingsIni);
	GConfig->GetBool(TouchSection, TEXT("LeftHanded"), bLeftHanded, GGameUserSettingsIni);
	Values.Add(TEXT("Enabled"), bEnabled ? TEXT("1") : TEXT("0"));
	Values.Add(TEXT("SizePercent"), FString::FromInt(SizePercent));
	Values.Add(TEXT("MarginPercent"), FString::FromInt(MarginPercent));
	Values.Add(TEXT("LeftHanded"), bLeftHanded ? TEXT("1") : TEXT("0"));
	for (int32 Index = 0; Index < ControlCount; ++Index)
	{
		const EControl Control = static_cast<EControl>(Index);
		FString Stored;
		if (GConfig->GetString(TouchSection,
			*FString::Printf(TEXT("Control_%s"), ControlKey(Control)), Stored, GGameUserSettingsIni))
		{
			Values.Add(FString::Printf(TEXT("Control_%s"), ControlKey(Control)), Stored);
		}
	}
	return FromConfig(Values);
}

void WS2Touch::Save(const FLayout& In)
{
	if (!GConfig)
	{
		return;
	}
	const FLayout Layout = Sanitize(In);
	const TMap<FString, FString> Values = ToConfig(Layout);
	for (const TPair<FString, FString>& Pair : Values)
	{
		if (Pair.Key == TEXT("Enabled") || Pair.Key == TEXT("LeftHanded"))
		{
			GConfig->SetBool(TouchSection, *Pair.Key, Pair.Value == TEXT("1"), GGameUserSettingsIni);
		}
		else if (Pair.Key == TEXT("SizePercent") || Pair.Key == TEXT("MarginPercent"))
		{
			GConfig->SetInt(TouchSection, *Pair.Key, FCString::Atoi(*Pair.Value), GGameUserSettingsIni);
		}
		else
		{
			GConfig->SetString(TouchSection, *Pair.Key, *Pair.Value, GGameUserSettingsIni);
		}
	}
	GConfig->Flush(false, GGameUserSettingsIni);
}

WS2Touch::FLayout WS2Touch::NextAction(const FLayout& In, EControl Control)
{
	FLayout Out = Sanitize(In);
	int32 Used[ActionCount] = {};
	for (int32 Index = 0; Index < ControlCount; ++Index)
	{
		if (static_cast<EControl>(Index) != Control)
		{
			Used[static_cast<int32>(Out.Controls[Index])]++;
		}
	}
	const int32 Current = static_cast<int32>(Out.Controls[static_cast<int32>(Control)]);
	for (int32 Step = 1; Step <= ActionCount; ++Step)
	{
		const EAction Option = static_cast<EAction>((Current + Step) % ActionCount);
		if (IsCompatible(Control, Option) && Used[static_cast<int32>(Option)] == 0)
		{
			Out.Controls[static_cast<int32>(Control)] = Option;
			break;
		}
	}
	return Out;
}

const TCHAR* WS2Touch::ActionLabel(EAction Action)
{
	switch (Action)
	{
	case EAction::MoveUp:     return TEXT("Vorwärts");
	case EAction::MoveDown:   return TEXT("Rückwärts");
	case EAction::MoveLeft:   return TEXT("Links");
	case EAction::MoveRight:  return TEXT("Rechts");
	case EAction::Fire:       return TEXT("Feuern");
	case EAction::Ability:    return TEXT("Fähigkeit");
	case EAction::Evade:      return TEXT("Ausweichen");
	case EAction::Slap:       return TEXT("Schelle");
	case EAction::ShopReroll: return TEXT("Neuwürfeln");
	case EAction::ShopSkip:   return TEXT("Fertig");
	case EAction::ShopClose:  return TEXT("Schließen");
	case EAction::Pause:      return TEXT("Pause");
	default:                  return TEXT("");
	}
}

const TCHAR* WS2Touch::ControlLabel(EControl Control)
{
	switch (Control)
	{
	case EControl::DPadUp:    return TEXT("Steuerkreuz oben");
	case EControl::DPadDown:  return TEXT("Steuerkreuz unten");
	case EControl::DPadLeft:  return TEXT("Steuerkreuz links");
	case EControl::DPadRight: return TEXT("Steuerkreuz rechts");
	case EControl::FaceA:     return TEXT("Taste A");
	case EControl::FaceB:     return TEXT("Taste B");
	case EControl::FaceX:     return TEXT("Taste X");
	case EControl::FaceY:     return TEXT("Taste Y");
	case EControl::ShoulderL: return TEXT("Schulter L");
	case EControl::ShoulderR: return TEXT("Schulter R");
	default:                  return TEXT("");
	}
}

bool WS2Touch::IsTouchLayoutRequested()
{
#if PLATFORM_ANDROID
	// Phones and tablets always use the touch HUD: larger menu/shop text and
	// on-screen controls stay readable even when a controller or keyboard is
	// attached and the engine reports desktop-style input.
	if (FPlatformMisc::SupportsTouchInput() || FPlatformMisc::GetUseVirtualJoysticks())
	{
		return true;
	}
#endif
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("ws2touchcontrols")))
	{
		return true;
	}
#endif
	return false;
}

FKey WS2Touch::SlapMouseKey()
{
	return EKeys::MiddleMouseButton;
}

bool WS2Touch::SlapGate(bool bShopOpen, bool bWaitingForPeers, bool bLevelUp, bool bMenu, bool bPause)
{
	return bShopOpen && bWaitingForPeers && !bLevelUp && !bMenu && !bPause;
}

void WS2Touch::FHoldState::Press(EAction Action)
{
	const int32 Index = static_cast<int32>(Action);
	if (Index >= 0 && Index < ActionCount && Counts[Index] < 255)
	{
		Counts[Index]++;
	}
}

void WS2Touch::FHoldState::Release(EAction Action)
{
	const int32 Index = static_cast<int32>(Action);
	if (Index >= 0 && Index < ActionCount && Counts[Index] > 0)
	{
		Counts[Index]--;
	}
}

void WS2Touch::FHoldState::Clear()
{
	for (int32 Index = 0; Index < ActionCount; ++Index)
	{
		Counts[Index] = 0;
	}
}

bool WS2Touch::FHoldState::IsHeld(EAction Action) const
{
	const int32 Index = static_cast<int32>(Action);
	return Index >= 0 && Index < ActionCount && Counts[Index] > 0;
}

int32 WS2Touch::FHoldState::HeldCount() const
{
	int32 Total = 0;
	for (int32 Index = 0; Index < ActionCount; ++Index)
	{
		Total += Counts[Index] > 0 ? 1 : 0;
	}
	return Total;
}

FVector2D WS2Touch::FHoldState::MoveAxis() const
{
	FVector2D Axis(
		(IsHeld(EAction::MoveRight) ? 1.0 : 0.0) - (IsHeld(EAction::MoveLeft) ? 1.0 : 0.0),
		(IsHeld(EAction::MoveUp) ? 1.0 : 0.0) - (IsHeld(EAction::MoveDown) ? 1.0 : 0.0));
	return Axis.GetSafeNormal();
}

TSharedRef<SWidget> WS2Touch::MakeOverlay(const FLayout& InLayout, FHandlers Handlers)
{
	const FLayout Layout = Sanitize(InLayout);
	const TSharedPtr<FHandlers> H = MakeShared<FHandlers>(MoveTemp(Handlers));
	const int32 EffectiveSize = EffectiveSizePercent(Layout.SizePercent, WS2InterfaceStyle::LowVisionEnabled());
	const float Scale = FMath::Clamp(static_cast<float>(EffectiveSize) / 100.f, 0.85f, 1.3f);
	const float Cell = FMath::RoundToFloat(92.f * Scale);
	const float Face = FMath::RoundToFloat(108.f * Scale);
	const float Margin = 8.f + Layout.MarginPercent * 7.f;
	const float ShopCell = FMath::RoundToFloat(176.f * Scale);

	const auto RunVisibility = [H]
	{
		return H->IsShopMode && H->IsShopMode() ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible;
	};
	const auto ShopVisibility = [H]
	{
		return H->IsShopMode && H->IsShopMode() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
	};

	const TSharedRef<SWidget> DPad = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			TouchButton(EAction::MoveUp, TEXT("^"), Cell, H, false)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ TouchButton(EAction::MoveLeft, TEXT("<"), Cell, H, false) ]
			+ SHorizontalBox::Slot().AutoWidth()[ EmptyCell(Cell) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TouchButton(EAction::MoveRight, TEXT(">"), Cell, H, false) ]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			TouchButton(EAction::MoveDown, TEXT("v"), Cell, H, false)
		];

	// A/B/X/Y diamond, with L and R on the outer edge of the middle row.
	const TSharedRef<SWidget> FaceCluster = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ EmptyCell(Face) ]
			+ SHorizontalBox::Slot().AutoWidth()[ EmptyCell(Face) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TouchButton(EAction::Slap, TEXT("Y"), Face, H, true) ]
			+ SHorizontalBox::Slot().AutoWidth()[ EmptyCell(Face) ]
			+ SHorizontalBox::Slot().AutoWidth()[ EmptyCell(Face) ]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ TouchButton(EAction::Evade, TEXT("L"), Face, H, false) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TouchButton(EAction::Ability, TEXT("X"), Face, H, false) ]
			+ SHorizontalBox::Slot().AutoWidth()[ EmptyCell(Face) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TouchButton(EAction::ShopClose, TEXT("B"), Face, H, false) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TouchButton(EAction::ShopReroll, TEXT("R"), Face, H, false) ]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ EmptyCell(Face) ]
			+ SHorizontalBox::Slot().AutoWidth()[ EmptyCell(Face) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TouchButton(EAction::Fire, TEXT("A"), Face, H, false) ]
			+ SHorizontalBox::Slot().AutoWidth()[ EmptyCell(Face) ]
			+ SHorizontalBox::Slot().AutoWidth()[ EmptyCell(Face) ]
		];

	// The shop stays readable: only the large Y appears, above the shop card.
	const TSharedRef<SWidget> ShopSlap = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SlapButton(ShopCell, H)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(ShopCell)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Nach dem Einkauf am Mitspieler")))
				.Font_Lambda([Scale] { return WS2InterfaceStyle::Font(FMath::Max(16.f, 18.f * Scale), false); })
				.ColorAndOpacity(WS2InterfaceStyle::Muted)
				.AutoWrapText(true)
			]
		];

	// The two clusters end at 58 % of the height. Below that band live the
	// virtual stick (left) and the thumb rest, so the controller never sits on
	// the stick's touch area regardless of the screen height.
	const TSharedRef<SWidget> RunLayer = SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(0.58f)
		[
			// Each cluster keeps its own screen edge; handedness only swaps which
			// cluster lives on the left edge. Aligning the swapped cluster inward
			// would push both clusters to the middle of the screen.
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(Margin, 0.f, 0.f, 0.f))
			[
				SNew(SBox).Visibility_Lambda(RunVisibility)
				[
					Layout.bLeftHanded ? StaticCastSharedRef<SWidget>(FaceCluster) : StaticCastSharedRef<SWidget>(DPad)
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(0.f, 0.f, Margin, 0.f))
			[
				SNew(SBox).Visibility_Lambda(RunVisibility)
				[
					Layout.bLeftHanded ? StaticCastSharedRef<SWidget>(DPad) : StaticCastSharedRef<SWidget>(FaceCluster)
				]
			]
		]
		+ SVerticalBox::Slot().FillHeight(0.42f)
		[
			SNullWidget::NullWidget
		];

	return SNew(SSafeZone)
		.Visibility(EVisibility::SelfHitTestInvisible)
		[
			SNew(SOverlay)
			.Visibility(EVisibility::SelfHitTestInvisible)
			+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)
			[
				RunLayer
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Top)
			.Padding(FMargin(0.f, 320.f, Margin, 0.f))
			[
				SNew(SBox).Visibility_Lambda(ShopVisibility)[ ShopSlap ]
			]
		];
}

TSharedRef<SWidget> WS2Touch::MakeSettingsSection(bool bTouch, TFunction<void()> OnChanged)
{
	const TSharedPtr<FLayout> Layout = MakeShared<FLayout>(Load());
	const TSharedPtr<TFunction<void()>> Changed = MakeShared<TFunction<void()>>(MoveTemp(OnChanged));
	const float TextSize = bTouch ? 24.f : 16.f;
	const auto Commit = [Layout, Changed]
	{
		Save(*Layout);
		if (*Changed)
		{
			(*Changed)();
		}
	};
	const auto Row = [TextSize, bTouch](const FString& Caption, TFunction<FText()> Value, TFunction<void()> Click) -> TSharedRef<SWidget>
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Caption))
				.AutoWrapText(true)
				.Font_Lambda([TextSize] { return WS2InterfaceStyle::Font(TextSize); })
				.ColorAndOpacity(WS2InterfaceStyle::Text)
			]
			+ SHorizontalBox::Slot().FillWidth(0.85f).VAlign(VAlign_Center)
			[
				SNew(SWS2FocusButton)
				.ButtonStyle(&WS2InterfaceStyle::Button())
				.ContentPadding(FMargin(14.f, bTouch ? 14.f : 9.f))
				.OnClicked_Lambda([Click]
				{
					Click();
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text_Lambda([Value] { return Value(); })
					.AutoWrapText(true)
					.Font_Lambda([TextSize] { return WS2InterfaceStyle::Font(TextSize, false); })
					.ColorAndOpacity(WS2InterfaceStyle::Text)
				]
			];
	};

	const float PreviewW = bTouch ? 108.f : 78.f;
	const float PreviewH = bTouch ? 82.f : 58.f;
	const float PreviewGlyph = bTouch ? 24.f : 17.f;
	const float PreviewLabel = bTouch ? 16.f : 11.f;
	const auto PreviewButton = [Layout, Commit, PreviewW, PreviewH, PreviewGlyph, PreviewLabel](EControl Control, const TCHAR* Glyph) -> TSharedRef<SWidget>
	{
		return SNew(SBox).WidthOverride(PreviewW).HeightOverride(PreviewH).Padding(FMargin(2.f))
			[
				SNew(SWS2FocusButton)
				.ButtonStyle(&WS2InterfaceStyle::Button())
				.ContentPadding(FMargin(2.f))
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				.OnClicked_Lambda([Layout, Control, Commit]
				{
					*Layout = NextAction(*Layout, Control);
					Commit();
					return FReply::Handled();
				})
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(Glyph))
						.Font_Lambda([PreviewGlyph] { return WS2InterfaceStyle::Font(PreviewGlyph); })
						.ColorAndOpacity(WS2InterfaceStyle::Text)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(2.f, 0.f)
					[
						SNew(SScaleBox).Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([Layout, Control] { return FText::FromString(ActionLabel(Layout->Controls[static_cast<int32>(Control)])); })
							.Font_Lambda([PreviewLabel] { return WS2InterfaceStyle::Font(PreviewLabel, false); })
							.ColorAndOpacity(WS2InterfaceStyle::Muted)
						]
					]
				]
			];
	};
	const auto Spacer = [PreviewW, PreviewH]() -> TSharedRef<SWidget>
	{
		return SNew(SBox).WidthOverride(PreviewW).HeightOverride(PreviewH);
	};
	const TSharedRef<SWidget> DPadPreview = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ PreviewButton(EControl::DPadUp, TEXT("^")) ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ PreviewButton(EControl::DPadLeft, TEXT("<")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Spacer() ]
			+ SHorizontalBox::Slot().AutoWidth()[ PreviewButton(EControl::DPadRight, TEXT(">")) ]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ PreviewButton(EControl::DPadDown, TEXT("v")) ];
	const TSharedRef<SWidget> FacePreview = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ PreviewButton(EControl::FaceY, TEXT("Y")) ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ PreviewButton(EControl::ShoulderL, TEXT("L")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ PreviewButton(EControl::FaceX, TEXT("X")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ PreviewButton(EControl::FaceB, TEXT("B")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ PreviewButton(EControl::ShoulderR, TEXT("R")) ]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ PreviewButton(EControl::FaceA, TEXT("A")) ];
	const TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);
	Body->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("TOUCH-LAYOUT · Tippe eine Taste, um ihre Aktion zu wechseln.")))
		.Font_Lambda([TextSize] { return WS2InterfaceStyle::Font(FMath::Max(18.f, TextSize - 4.f)); })
		.ColorAndOpacity(WS2InterfaceStyle::Accent)
		.AutoWrapText(true)
	];
	Body->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
	[
		SNew(SScaleBox)
		.Stretch(EStretch::ScaleToFit)
		.StretchDirection(EStretchDirection::DownOnly)
		.HAlign(HAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(WS2InterfaceStyle::Card())
			.Padding(FMargin(10.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ DPadPreview ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(18.f, 0.f)[ Spacer() ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ FacePreview ]
			]
		]
	];
	Body->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		Row(TEXT("Touch-Steuerung"),
			[Layout] { return FText::FromString(Layout->bEnabled ? TEXT("An") : TEXT("Aus")); },
			[Layout, Commit] { Layout->bEnabled = !Layout->bEnabled; Commit(); })
	];
	Body->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		Row(TEXT("Touch-Größe"),
			[Layout] { return FText::FromString(FString::Printf(TEXT("%d %%"), Layout->SizePercent)); },
			[Layout, Commit]
			{
				int32 Next = 100;
				for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(SizeSteps)); ++Index)
				{
					if (SizeSteps[Index] > Layout->SizePercent)
					{
						Next = SizeSteps[Index];
						break;
					}
					Next = SizeSteps[0];
				}
				Layout->SizePercent = Next;
				Commit();
			})
	];
	Body->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		Row(TEXT("Touch-Rand"),
			[Layout] { return FText::FromString(FString::Printf(TEXT("%d %%"), Layout->MarginPercent)); },
			[Layout, Commit]
			{
				int32 Next = MarginSteps[0];
				for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(MarginSteps)); ++Index)
				{
					if (MarginSteps[Index] > Layout->MarginPercent)
					{
						Next = MarginSteps[Index];
						break;
					}
				}
				Layout->MarginPercent = Next;
				Commit();
			})
	];
	Body->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		Row(TEXT("Touch-Hand"),
			[Layout] { return FText::FromString(Layout->bLeftHanded ? TEXT("Linkshänder") : TEXT("Rechtshänder")); },
			[Layout, Commit] { Layout->bLeftHanded = !Layout->bLeftHanded; Commit(); })
	];
	for (int32 Index = 0; Index < ControlCount; ++Index)
	{
		const EControl Control = static_cast<EControl>(Index);
		Body->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[
			Row(FString(ControlLabel(Control)),
				[Layout, Index] { return FText::FromString(ActionLabel(Layout->Controls[Index])); },
				[Layout, Control, Commit]
				{
					*Layout = NextAction(*Layout, Control);
					Commit();
				})
		];
	}
	Body->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
	[
		Row(TEXT("Touch-Standard wiederherstellen"),
			[] { return FText::FromString(TEXT("Zurücksetzen")); },
			[Layout, Commit]
			{
				const bool bEnabled = Layout->bEnabled;
				*Layout = Defaults();
				Layout->bEnabled = bEnabled;
				Commit();
			})
	];
	return Body;
}
