#include "WS2InterfaceStyle.h"

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/CompositeFont.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

namespace
{
	constexpr TCHAR InterfaceSection[] = TEXT("WS2.Interface");
	constexpr TCHAR TextScaleKey[] = TEXT("TextPercent");
	constexpr TCHAR LowVisionKey[] = TEXT("LowVision");

#if !UE_BUILD_SHIPPING
	TOptional<int32> ProofTextPreference()
	{
		static const TOptional<int32> Proof = []() -> TOptional<int32>
		{
			int32 Value = 0;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2textpercentproof="), Value))
			{
				const int32 Clamped = FMath::Clamp(Value, 90, 135);
				UE_LOG(LogTemp, Display, TEXT("WS2 TEXT PERCENT PROOF requested=%d applied=%d (not saved)"), Value, Clamped);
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
}

const FSlateBrush* WS2InterfaceStyle::ProgressFill()
{
	return FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
}

const FButtonStyle& WS2InterfaceStyle::Button(bool bPrimary)
{
	const auto Surface = [](const FLinearColor& Fill, const FLinearColor& Border, float Thickness = 2.4f)
	{
		return FSlateRoundedBoxBrush(Fill, 8.f, Border, Thickness);
	};
	static const FButtonStyle Primary = FButtonStyle()
		.SetNormal(Surface(FLinearColor(.46f, .92f, .98f), FLinearColor(.96f, 1.f, 1.f), 2.6f))
		.SetHovered(Surface(FLinearColor(.72f, 1.f, 1.f), FLinearColor(1.f, .94f, .42f), 2.8f))
		.SetPressed(Surface(FLinearColor(.28f, .74f, .84f), FLinearColor(.78f, 1.f, 1.f)))
		.SetDisabled(Surface(FLinearColor(.06f, .115f, .15f), FLinearColor(.18f, .34f, .40f)))
		.SetNormalForeground(Ink).SetHoveredForeground(Ink).SetPressedForeground(Ink)
		.SetDisabledForeground(Muted).SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
	static const FButtonStyle Secondary = FButtonStyle()
		.SetNormal(Surface(FLinearColor(.020f, .105f, .165f), FLinearColor(.38f, .86f, .96f), 2.4f))
		.SetHovered(Surface(FLinearColor(.065f, .235f, .320f), FLinearColor(1.f, .94f, .42f), 2.6f))
		.SetPressed(Surface(FLinearColor(.012f, .075f, .130f), FLinearColor(.50f, .92f, 1.f)))
		.SetDisabled(Surface(FLinearColor(.025f, .051f, .073f), FLinearColor(.10f, .19f, .24f)))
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
	if (LowVisionEnabled()) { return bPrimary ? HighContrastPrimary : HighContrast; }
	return bPrimary ? Primary : Secondary;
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
	if (bOutline || LowVisionEnabled())
	{
		Result.OutlineSettings.OutlineSize = Size >= 30.f ? 3 : (Size >= 20.f ? 2 : 1);
		Result.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 1.f);
	}
	return Result;
}

FSlateFontInfo WS2InterfaceStyle::DisplayFont(float Points, bool bOutline)
{
	static const TSharedPtr<const FCompositeFont> Typeface = []
	{
		const FString Root = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/Fonts"));
		const FString Display = FPaths::Combine(Root, TEXT("WS2NeonRidge.ttf"));
		const FString Regular = FPaths::Combine(Root, TEXT("AtkinsonHyperlegibleNext-Regular.ttf"));
		const FString Bold = FPaths::Combine(Root, TEXT("AtkinsonHyperlegibleNext-Bold.ttf"));
		TSharedPtr<FCompositeFont> Font;
		if (FPaths::FileExists(Display))
		{
			Font = MakeShared<FCompositeFont>(TEXT("Regular"), Display, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			Font->DefaultTypeface.Fonts.Emplace(TEXT("Bold"), Display, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			// Keep the body face as fallback for any glyph the display face does not carry.
			if (FPaths::FileExists(Regular))
			{
				Font->FallbackTypeface.Typeface.Fonts.Emplace(TEXT("Regular"), Regular, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			}
			if (FPaths::FileExists(Bold))
			{
				Font->FallbackTypeface.Typeface.Fonts.Emplace(TEXT("Bold"), Bold, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			}
			if (const FCompositeFont* CoreFont = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 16.f).GetCompositeFont())
			{
				Font->FallbackTypeface.Typeface.Fonts.Append(CoreFont->DefaultTypeface.Fonts);
			}
		}
		return TSharedPtr<const FCompositeFont>(Font);
	}();
	const float Size = Points * TextPercent() / 100.f;
	FSlateFontInfo Result = Typeface ? FSlateFontInfo(Typeface, Size, TEXT("Regular"))
		: Font(Points, true, bOutline);
	if (bOutline || LowVisionEnabled())
	{
		Result.OutlineSettings.OutlineSize = Size >= 34.f ? 4 : (Size >= 22.f ? 2 : 1);
		Result.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 1.f);
	}
	return Result;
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
