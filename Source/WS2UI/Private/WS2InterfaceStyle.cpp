#include "WS2InterfaceStyle.h"
#include "WS2ProofCompat.h"

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	constexpr TCHAR InterfaceSection[] = TEXT("WS2.Interface");
	constexpr TCHAR TextScaleKey[] = TEXT("TextPercent");
	constexpr TCHAR LowVisionKey[] = TEXT("LowVision");
	constexpr TCHAR HighContrastKey[] = TEXT("HighContrast");
	constexpr TCHAR ReduceFlashKey[] = TEXT("ReduceFlash");
	constexpr TCHAR EnemyDangerMarkersKey[] = TEXT("EnemyDangerMarkers");
	constexpr TCHAR ScreenShakeOffKey[] = TEXT("ScreenShakeOff");
	constexpr TCHAR InterfaceScaleKey[] = TEXT("InterfaceScalePercent");
	constexpr TCHAR OnboardingHiddenKey[] = TEXT("OnboardingHidden");
	constexpr TCHAR HudProfileKey[] = TEXT("HudProfile");

	int32 ClampInterfaceScale(int32 Percent)
	{
		return FMath::Clamp(Percent, 80, 140);
	}

	int32& HudProfilePreference()
	{
		static int32 Profile = []
		{
			int32 Saved = 0;
			if (GConfig)
			{
				GConfig->GetInt(InterfaceSection, HudProfileKey, Saved, GGameUserSettingsIni);
			}
			return FMath::Clamp(Saved, 0, 2);
		}();
		return Profile;
	}

#if !UE_BUILD_SHIPPING
	TOptional<int32> ProofTextPreference()
	{
		static const TOptional<int32> Proof = []() -> TOptional<int32>
		{
			int32 Value = 0;
			if (WS2_PROOF_VALUE("ws2textpercentproof=", Value))
			{
				const int32 Clamped = FMath::Clamp(Value, 90, 135);
				UE_LOG(LogTemp, Display, WS2_PROOF_TEXT(TEXT("WS2 TEXT PERCENT PROOF requested=%d applied=%d (not saved)"), TEXT("%d%d")), Value, Clamped);
				return Clamped;
			}
			return TOptional<int32>();
		}();
		return Proof;
	}
#endif

	int32& TextPreference()
	{
		static int32 Percent = []
		{
			int32 Saved = 100;
			if (GConfig)
			{
				GConfig->GetInt(InterfaceSection, TextScaleKey, Saved, GGameUserSettingsIni);
			}
			return FMath::Clamp(Saved, 90, 135);
		}();
		return Percent;
	}

	bool& LowVisionPreference()
	{
		static bool bEnabled = []
		{
			bool Value = false;
			if (GConfig) { GConfig->GetBool(InterfaceSection, LowVisionKey, Value, GGameUserSettingsIni); }
			return Value;
		}();
		return bEnabled;
	}

	bool& HighContrastPreference()
	{
		static bool bEnabled = []
		{
			bool Value = false;
			if (GConfig) { GConfig->GetBool(InterfaceSection, HighContrastKey, Value, GGameUserSettingsIni); }
			return Value;
		}();
		return bEnabled;
	}

	bool& ReduceFlashPreference()
	{
		static bool bEnabled = []
		{
			bool Value = false;
			if (GConfig) { GConfig->GetBool(InterfaceSection, ReduceFlashKey, Value, GGameUserSettingsIni); }
			return Value;
		}();
		return bEnabled;
	}

	bool& EnemyDangerMarkersPreference()
	{
		static bool bEnabled = []
		{
			bool Value = false;
			if (GConfig) { GConfig->GetBool(InterfaceSection, EnemyDangerMarkersKey, Value, GGameUserSettingsIni); }
			return Value;
		}();
		return bEnabled;
	}

	bool& ScreenShakeOffPreference()
	{
		static bool bEnabled = []
		{
			bool Value = false;
			if (GConfig) { GConfig->GetBool(InterfaceSection, ScreenShakeOffKey, Value, GGameUserSettingsIni); }
			return Value;
		}();
		return bEnabled;
	}

	int32& InterfaceScalePreference()
	{
		static int32 Percent = []
		{
			int32 Saved = 100;
			if (GConfig)
			{
				GConfig->GetInt(InterfaceSection, InterfaceScaleKey, Saved, GGameUserSettingsIni);
			}
			return ClampInterfaceScale(Saved);
		}();
		return Percent;
	}

	bool& OnboardingHiddenPreference()
	{
		static bool bHidden = []
		{
			bool Value = false;
			if (GConfig) { GConfig->GetBool(InterfaceSection, OnboardingHiddenKey, Value, GGameUserSettingsIni); }
			return Value;
		}();
		return bHidden;
	}

	struct FTextureBrush
	{
		TStrongObjectPtr<UTexture2D> Texture;
		TUniquePtr<FSlateBrush> Brush;

		void Load(const TCHAR* FileName, const FMargin& Margin)
		{
			const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/UI"), FileName);
			if (FPaths::FileExists(Path))
			{
				Texture.Reset(FImageUtils::ImportFileAsTexture2D(Path));
			}
			if (Texture.IsValid())
			{
				Brush = MakeUnique<FSlateBrush>();
				Brush->SetResourceObject(Texture.Get());
				Brush->ImageSize = FVector2D(Texture->GetSizeX(), Texture->GetSizeY());
				Brush->DrawAs = ESlateBrushDrawType::Box;
				Brush->Margin = Margin;
				Brush->TintColor = FSlateColor(FLinearColor::White);
			}
		}

		const FSlateBrush* Get() const { return Brush ? Brush.Get() : nullptr; }
	};

	struct FPanelAssets
	{
		TStrongObjectPtr<UTexture2D> Texture;
		TUniquePtr<FSlateBrush> Brush;
		FSlateRoundedBoxBrush Fallback;
		FSlateRoundedBoxBrush HighContrastFallback;

		FPanelAssets()
			: Fallback(FLinearColor(0.045f, 0.070f, 0.105f, 0.97f), 14.f,
				FLinearColor(0.36f, 0.44f, 0.52f, 0.96f), 2.f),
			  HighContrastFallback(FLinearColor(0.003f, 0.012f, 0.020f, 0.99f), 14.f,
				FLinearColor(1.f, 1.f, 1.f, 1.f), 3.f)
		{
			const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/UI/WS2_MenuPanel.png"));
			if (FPaths::FileExists(Path))
			{
				Texture.Reset(FImageUtils::ImportFileAsTexture2D(Path));
			}
			if (Texture.IsValid())
			{
				Brush = MakeUnique<FSlateBrush>();
				Brush->SetResourceObject(Texture.Get());
				Brush->ImageSize = FVector2D(Texture->GetSizeX(), Texture->GetSizeY());
				Brush->DrawAs = ESlateBrushDrawType::Box;
				Brush->Margin = FMargin(0.12f);
				Brush->TintColor = FSlateColor(FLinearColor::White);
			}
		}

		const FSlateBrush* Get(bool bHighContrast) const
		{
			return bHighContrast ? &HighContrastFallback : (Brush ? Brush.Get() : &Fallback);
		}
	};

	struct FCardAssets
	{
		FTextureBrush Texture;
		FSlateRoundedBoxBrush Fallback;
		FSlateRoundedBoxBrush HighContrastFallback;

		FCardAssets()
			: Fallback(FLinearColor(0.070f, 0.105f, 0.150f, 0.94f), 10.f,
				FLinearColor(0.28f, 0.36f, 0.45f, 0.92f), 1.6f),
			  HighContrastFallback(FLinearColor(0.005f, 0.018f, 0.030f, 0.98f), 10.f,
				FLinearColor(0.92f, 0.97f, 1.f, 1.f), 2.6f)
		{
			Texture.Load(TEXT("WS2_Card.png"), FMargin(0.12f));
		}

		const FSlateBrush* Get(bool bHighContrast) const
		{
			return bHighContrast ? &HighContrastFallback : (Texture.Get() ? Texture.Get() : &Fallback);
		}
	};

	struct FButtonAssets
	{
		FTextureBrush PrimaryNormal, PrimaryHovered, PrimaryPressed, PrimaryDisabled;
		FTextureBrush SecondaryNormal, SecondaryHovered, SecondaryPressed, SecondaryDisabled;
		FButtonStyle Primary;
		FButtonStyle Secondary;

		FButtonAssets()
		{
			const FMargin BoxMargin(0.08f, 0.22f, 0.08f, 0.22f);
			PrimaryNormal.Load(TEXT("WS2_ButtonPrimary.png"), BoxMargin);
			PrimaryHovered.Load(TEXT("WS2_ButtonPrimaryHover.png"), BoxMargin);
			PrimaryPressed.Load(TEXT("WS2_ButtonPrimaryPressed.png"), BoxMargin);
			PrimaryDisabled.Load(TEXT("WS2_ButtonPrimaryDisabled.png"), BoxMargin);
			SecondaryNormal.Load(TEXT("WS2_Button.png"), BoxMargin);
			SecondaryHovered.Load(TEXT("WS2_ButtonHover.png"), BoxMargin);
			SecondaryPressed.Load(TEXT("WS2_ButtonPressed.png"), BoxMargin);
			SecondaryDisabled.Load(TEXT("WS2_ButtonDisabled.png"), BoxMargin);

			const auto Surface = [](const FLinearColor& Fill, const FLinearColor& Border, float Thickness = 2.0f)
			{
				return FSlateRoundedBoxBrush(Fill, 9.f, Border, Thickness);
			};
			const FLinearColor PrimaryFill(.18f, .27f, .36f), PrimaryEdge(.52f, .62f, .72f);
			const FLinearColor SecondaryFill(.10f, .16f, .22f), SecondaryEdge(.33f, .44f, .55f);
			const FLinearColor DisabledFill(.08f, .11f, .15f), DisabledEdge(.20f, .25f, .31f);
			const FLinearColor HoverEdge(.84f, .73f, .53f);
			Primary = FButtonStyle()
				.SetNormal(PrimaryNormal.Get() ? *PrimaryNormal.Get() : Surface(PrimaryFill, PrimaryEdge))
				.SetHovered(PrimaryHovered.Get() ? *PrimaryHovered.Get() : Surface(PrimaryFill * 1.20f, HoverEdge))
				.SetPressed(PrimaryPressed.Get() ? *PrimaryPressed.Get() : Surface(PrimaryFill * 0.82f, PrimaryEdge))
				.SetDisabled(PrimaryDisabled.Get() ? *PrimaryDisabled.Get() : Surface(DisabledFill, DisabledEdge))
				.SetNormalForeground(WS2InterfaceStyle::Text).SetHoveredForeground(WS2InterfaceStyle::Text)
				.SetPressedForeground(WS2InterfaceStyle::Text).SetDisabledForeground(WS2InterfaceStyle::Muted)
				.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
			Secondary = FButtonStyle()
				.SetNormal(SecondaryNormal.Get() ? *SecondaryNormal.Get() : Surface(SecondaryFill, SecondaryEdge))
				.SetHovered(SecondaryHovered.Get() ? *SecondaryHovered.Get() : Surface(SecondaryFill * 1.22f, HoverEdge))
				.SetPressed(SecondaryPressed.Get() ? *SecondaryPressed.Get() : Surface(SecondaryFill * 0.84f, SecondaryEdge))
				.SetDisabled(SecondaryDisabled.Get() ? *SecondaryDisabled.Get() : Surface(DisabledFill, DisabledEdge))
				.SetNormalForeground(WS2InterfaceStyle::Text).SetHoveredForeground(WS2InterfaceStyle::Text)
				.SetPressedForeground(WS2InterfaceStyle::Text).SetDisabledForeground(WS2InterfaceStyle::Muted)
				.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
			if (!SecondaryNormal.Get())
			{
				UE_LOG(LogTemp, Display, TEXT("WS2 UI BUTTON fallback=rounded"));
			}
		}
	};
}

const FSlateBrush* WS2InterfaceStyle::Panel()
{
	static FPanelAssets Assets;
	return Assets.Get(HighContrastActive());
}

const FSlateBrush* WS2InterfaceStyle::Card()
{
	static FCardAssets Assets;
	return Assets.Get(HighContrastActive());
}

const FSlateBrush* WS2InterfaceStyle::ProgressFill()
{
	return FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
}

const FButtonStyle& WS2InterfaceStyle::Button(bool bPrimary)
{
	static FButtonAssets Assets;
	const auto Surface = [](const FLinearColor& Fill, const FLinearColor& Border, float Thickness = 2.4f)
	{
		return FSlateRoundedBoxBrush(Fill, 8.f, Border, Thickness);
	};
	static const FButtonStyle Primary = FButtonStyle()
		.SetNormal(Surface(FLinearColor(.24f, .34f, .44f), FLinearColor(.72f, .82f, .91f), 2.4f))
		.SetHovered(Surface(FLinearColor(.34f, .46f, .57f), FLinearColor(.97f, .88f, .68f), 2.6f))
		.SetPressed(Surface(FLinearColor(.16f, .24f, .32f), FLinearColor(.62f, .72f, .82f)))
		.SetDisabled(Surface(FLinearColor(.08f, .115f, .15f), FLinearColor(.22f, .29f, .36f)))
		.SetNormalForeground(Ink).SetHoveredForeground(Ink).SetPressedForeground(Ink)
		.SetDisabledForeground(Muted).SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
	static const FButtonStyle Secondary = FButtonStyle()
		.SetNormal(Surface(FLinearColor(.11f, .17f, .23f), FLinearColor(.42f, .54f, .65f), 2.2f))
		.SetHovered(Surface(FLinearColor(.19f, .27f, .35f), FLinearColor(.97f, .88f, .68f), 2.4f))
		.SetPressed(Surface(FLinearColor(.07f, .11f, .16f), FLinearColor(.45f, .56f, .66f)))
		.SetDisabled(Surface(FLinearColor(.07f, .10f, .14f), FLinearColor(.20f, .25f, .31f)))
		.SetNormalForeground(Text).SetHoveredForeground(Text).SetPressedForeground(Text)
		.SetDisabledForeground(Muted).SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
	static const FButtonStyle HighContrastPrimary = FButtonStyle()
		.SetNormal(Surface(FLinearColor(.82f, .90f, .79f), FLinearColor(1.f, 1.f, 1.f)))
		.SetHovered(Surface(FLinearColor(.96f, 1.f, .91f), FLinearColor(1.f, .85f, .20f)))
		.SetPressed(Surface(FLinearColor(.65f, .80f, .72f), FLinearColor(1.f, .85f, .20f)))
		.SetDisabled(Surface(FLinearColor(.06f, .115f, .15f), FLinearColor(.20f, .34f, .36f)))
		.SetNormalForeground(Ink).SetHoveredForeground(Ink).SetPressedForeground(Ink)
		.SetDisabledForeground(Muted).SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
	static const FButtonStyle HighContrast = FButtonStyle()
		.SetNormal(Surface(FLinearColor(.005f, .035f, .050f), FLinearColor(.80f, .96f, 1.f)))
		.SetHovered(Surface(FLinearColor(.035f, .14f, .17f), FLinearColor(1.f, .85f, .20f)))
		.SetPressed(Surface(FLinearColor(.018f, .09f, .12f), FLinearColor(1.f, .85f, .20f)))
		.SetDisabled(Surface(FLinearColor(.025f, .051f, .073f), FLinearColor(.12f, .19f, .21f)))
		.SetNormalForeground(FLinearColor::White).SetHoveredForeground(FLinearColor::White)
		.SetPressedForeground(FLinearColor::White).SetDisabledForeground(Muted)
		.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
	if (HighContrastActive()) { return bPrimary ? HighContrastPrimary : HighContrast; }
	return bPrimary ? Assets.Primary : Assets.Secondary;
}

FSlateFontInfo WS2InterfaceStyle::Font(float Points, bool bBold, bool bOutline)
{
	static const TSharedPtr<const FCompositeFont> Typeface = []
	{
		const FString Root = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/Fonts"));
		const FString Regular = FPaths::Combine(Root, TEXT("AtkinsonHyperlegibleNext-Regular.ttf"));
		const FString Bold = FPaths::Combine(Root, TEXT("AtkinsonHyperlegibleNext-Bold.ttf"));
		TSharedPtr<FCompositeFont> Font;
		if (FPaths::FileExists(Regular) && FPaths::FileExists(Bold))
		{
			Font = MakeShared<FCompositeFont>(TEXT("Regular"), Regular, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			Font->DefaultTypeface.Fonts.Emplace(TEXT("Bold"), Bold, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			if (const FCompositeFont* CoreFont = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 16.f).GetCompositeFont())
			{
				Font->FallbackTypeface.Typeface.Fonts = CoreFont->DefaultTypeface.Fonts;
			}
		}
		return TSharedPtr<const FCompositeFont>(Font);
	}();
	const float Size = Points * TextPercent() / 100.f;
	const FName Face = bBold ? TEXT("Bold") : TEXT("Regular");
	FSlateFontInfo Result = Typeface ? FSlateFontInfo(Typeface, Size, Face)
		: FCoreStyle::GetDefaultFontStyle(Face, Size);
	if (bOutline || HighContrastActive())
	{
		Result.OutlineSettings.OutlineSize = Size >= 30.f ? 3 : (Size >= 20.f ? 2 : 1);
		Result.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 1.f);
	}
	return Result;
}

FSlateFontInfo WS2InterfaceStyle::DisplayFont(float Points, bool bOutline)
{
	return Font(Points, true, bOutline);
}

int32 WS2InterfaceStyle::PreferredTextPercent()
{
#if !UE_BUILD_SHIPPING
	if (const TOptional<int32> Proof = ProofTextPreference())
	{
		return Proof.GetValue();
	}
#endif
	return TextPreference();
}

int32 WS2InterfaceStyle::TextPercent()
{
	const int32 Preferred = PreferredTextPercent();
	return LowVisionEnabled() ? FMath::Max(160, Preferred) : Preferred;
}

bool WS2InterfaceStyle::LowVisionEnabled()
{
#if !UE_BUILD_SHIPPING
	static const bool bProof = []()
	{
		if (WS2_PROOF_FLAG("ws2lowvisionproof"))
		{
			UE_LOG(LogTemp, Display, WS2_PROOF_TEXT(TEXT("WS2 LOW VISION PROOF active=1 (not saved)"), TEXT("")));
			return true;
		}
		return false;
	}();
	if (bProof)
	{
		return true;
	}
#endif
	return LowVisionPreference();
}

void WS2InterfaceStyle::SetLowVisionEnabled(bool bEnabled)
{
	if (LowVisionPreference() == bEnabled) { return; }
	LowVisionPreference() = bEnabled;
	if (GConfig)
	{
		GConfig->SetBool(InterfaceSection, LowVisionKey, bEnabled, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

bool WS2InterfaceStyle::HighContrastEnabled()
{
#if !UE_BUILD_SHIPPING
	static const bool bProof = []()
	{
		if (WS2_PROOF_FLAG("ws2highcontrastproof"))
		{
			UE_LOG(LogTemp, Display, WS2_PROOF_TEXT(TEXT("WS2 HIGH CONTRAST PROOF active=1 (not saved)"), TEXT("")));
			return true;
		}
		return false;
	}();
	if (bProof)
	{
		return true;
	}
#endif
	return HighContrastPreference();
}

void WS2InterfaceStyle::SetHighContrastEnabled(bool bEnabled)
{
	if (HighContrastPreference() == bEnabled) { return; }
	HighContrastPreference() = bEnabled;
	if (GConfig)
	{
		GConfig->SetBool(InterfaceSection, HighContrastKey, bEnabled, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

bool WS2InterfaceStyle::HighContrastActive()
{
	return LowVisionEnabled() || HighContrastEnabled();
}

void WS2InterfaceStyle::ResetPreferences()
{
	TextPreference() = 100;
	LowVisionPreference() = false;
	HighContrastPreference() = false;
	ReduceFlashPreference() = false;
	EnemyDangerMarkersPreference() = false;
	ScreenShakeOffPreference() = false;
	InterfaceScalePreference() = 100;
	OnboardingHiddenPreference() = false;
	HudProfilePreference() = 0;
	if (GConfig)
	{
		GConfig->SetInt(InterfaceSection, TextScaleKey, 100, GGameUserSettingsIni);
		GConfig->SetBool(InterfaceSection, LowVisionKey, false, GGameUserSettingsIni);
		GConfig->SetBool(InterfaceSection, HighContrastKey, false, GGameUserSettingsIni);
		GConfig->SetBool(InterfaceSection, ReduceFlashKey, false, GGameUserSettingsIni);
		GConfig->SetBool(InterfaceSection, EnemyDangerMarkersKey, false, GGameUserSettingsIni);
		GConfig->SetBool(InterfaceSection, ScreenShakeOffKey, false, GGameUserSettingsIni);
		GConfig->SetInt(InterfaceSection, InterfaceScaleKey, 100, GGameUserSettingsIni);
		GConfig->SetBool(InterfaceSection, OnboardingHiddenKey, false, GGameUserSettingsIni);
		GConfig->SetInt(InterfaceSection, HudProfileKey, 0, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

bool WS2InterfaceStyle::ReduceFlashEnabled()
{
#if !UE_BUILD_SHIPPING
	static const bool bProof = []()
	{
		if (WS2_PROOF_FLAG("ws2reduceflashproof"))
		{
			UE_LOG(LogTemp, Display, WS2_PROOF_TEXT(TEXT("WS2 REDUCE FLASH PROOF active=1 (not saved)"), TEXT("")));
			return true;
		}
		return false;
	}();
	if (bProof)
	{
		return true;
	}
#endif
	return ReduceFlashPreference();
}

void WS2InterfaceStyle::SetReduceFlashEnabled(bool bEnabled)
{
	if (ReduceFlashPreference() == bEnabled) { return; }
	ReduceFlashPreference() = bEnabled;
	if (GConfig)
	{
		GConfig->SetBool(InterfaceSection, ReduceFlashKey, bEnabled, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

float WS2InterfaceStyle::FlashScale()
{
	return ReduceFlashEnabled() ? 0.2f : 1.f;
}

bool WS2InterfaceStyle::EnemyDangerMarkersEnabled()
{
#if !UE_BUILD_SHIPPING
	static const bool bProof = []()
	{
		if (WS2_PROOF_FLAG("ws2dangerproof"))
		{
			UE_LOG(LogTemp, Display, WS2_PROOF_TEXT(TEXT("WS2 ENEMY DANGER MARKERS PROOF active=1 (not saved)"), TEXT("")));
			return true;
		}
		return false;
	}();
	if (bProof)
	{
		return true;
	}
#endif
	return EnemyDangerMarkersPreference();
}

void WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(bool bEnabled)
{
	if (EnemyDangerMarkersPreference() == bEnabled) { return; }
	EnemyDangerMarkersPreference() = bEnabled;
	if (GConfig)
	{
		GConfig->SetBool(InterfaceSection, EnemyDangerMarkersKey, bEnabled, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

bool WS2InterfaceStyle::ScreenShakeOffEnabled()
{
#if !UE_BUILD_SHIPPING
	static const bool bProof = []()
	{
		if (WS2_PROOF_FLAG("ws2shakeoffproof"))
		{
			UE_LOG(LogTemp, Display, WS2_PROOF_TEXT(TEXT("WS2 SCREEN SHAKE OFF PROOF active=1 (not saved)"), TEXT("")));
			return true;
		}
		return false;
	}();
	if (bProof)
	{
		return true;
	}
#endif
	return ScreenShakeOffPreference();
}

void WS2InterfaceStyle::SetScreenShakeOffEnabled(bool bEnabled)
{
	if (ScreenShakeOffPreference() == bEnabled) { return; }
	ScreenShakeOffPreference() = bEnabled;
	if (GConfig)
	{
		GConfig->SetBool(InterfaceSection, ScreenShakeOffKey, bEnabled, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

int32 WS2InterfaceStyle::InterfaceScalePercent()
{
#if !UE_BUILD_SHIPPING
	static const TOptional<int32> Proof = []() -> TOptional<int32>
	{
		int32 Value = 0;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2interfacescale="), Value))
		{
			const int32 Clamped = ClampInterfaceScale(Value);
			UE_LOG(LogTemp, Display, WS2_PROOF_TEXT(TEXT("WS2 INTERFACE SCALE PROOF requested=%d applied=%d (not saved)"), TEXT("%d%d")), Value, Clamped);
			return Clamped;
		}
		return TOptional<int32>();
	}();
	if (Proof.IsSet())
	{
		return Proof.GetValue();
	}
#endif
	return InterfaceScalePreference();
}

void WS2InterfaceStyle::SetInterfaceScalePercent(int32 Percent)
{
	const int32 Desired = ClampInterfaceScale(Percent);
	if (InterfaceScalePreference() != Desired)
	{
		InterfaceScalePreference() = Desired;
		if (GConfig)
		{
			GConfig->SetInt(InterfaceSection, InterfaceScaleKey, Desired, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}
}

float WS2InterfaceStyle::InterfaceScale()
{
	return static_cast<float>(InterfaceScalePercent()) / 100.f;
}

FSlateFontInfo WS2InterfaceStyle::HudFont(float Points, bool bBold, bool bOutline)
{
	return Font(Points * InterfaceScale(), bBold, bOutline);
}

float WS2InterfaceStyle::HudMetric(float Value)
{
	return Value * InterfaceScale();
}

bool WS2InterfaceStyle::OnboardingHidden()
{
	return OnboardingHiddenPreference();
}

void WS2InterfaceStyle::SetOnboardingHidden(bool bHidden)
{
	if (OnboardingHiddenPreference() == bHidden) { return; }
	OnboardingHiddenPreference() = bHidden;
	if (GConfig)
	{
		GConfig->SetBool(InterfaceSection, OnboardingHiddenKey, bHidden, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

float WS2InterfaceStyle::FlashAlpha(float BaseAlpha)
{
	return FMath::Clamp(BaseAlpha * FlashScale(), 0.f, 1.f);
}

WS2InterfaceStyle::EWS2HudProfile WS2InterfaceStyle::HudProfile()
{
	return static_cast<EWS2HudProfile>(FMath::Clamp(HudProfilePreference(), 0, 2));
}

void WS2InterfaceStyle::SetHudProfile(EWS2HudProfile Profile)
{
	const int32 Value = FMath::Clamp(static_cast<int32>(Profile), 0, 2);
	if (HudProfilePreference() == Value)
	{
		return;
	}
	HudProfilePreference() = Value;
	if (GConfig)
	{
		GConfig->SetInt(InterfaceSection, HudProfileKey, Value, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

WS2InterfaceStyle::EWS2HudProfile WS2InterfaceStyle::CycleHudProfile()
{
	const int32 Next = (static_cast<int32>(HudProfile()) + 1) % 3;
	SetHudProfile(static_cast<EWS2HudProfile>(Next));
	return HudProfile();
}

const TCHAR* WS2InterfaceStyle::HudProfileLabel()
{
	switch (HudProfile())
	{
	case EWS2HudProfile::Compact: return TEXT("KOMPAKT");
	case EWS2HudProfile::Minimal: return TEXT("MINIMAL");
	default: return TEXT("VOLL");
	}
}

bool WS2InterfaceStyle::HudProfileShowsFpsLine()
{
	return HudProfile() == EWS2HudProfile::Full;
}

bool WS2InterfaceStyle::HudProfileShowsTips()
{
	return HudProfile() == EWS2HudProfile::Full;
}

bool WS2InterfaceStyle::HudProfileShowsBuildBar()
{
	return HudProfile() != EWS2HudProfile::Minimal;
}

bool WS2InterfaceStyle::HudProfileShowsWavePreviewDuringWave()
{
	return HudProfile() == EWS2HudProfile::Full;
}

void WS2InterfaceStyle::SetTextPercent(int32 Percent)
{
#if !UE_BUILD_SHIPPING
	if (ProofTextPreference().IsSet())
	{
		return;
	}
#endif
	const int32 Desired = FMath::Clamp(Percent, 90, 135);
	if (TextPreference() != Desired)
	{
		TextPreference() = Desired;
		if (GConfig)
		{
			GConfig->SetInt(InterfaceSection, TextScaleKey, Desired, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}
}
