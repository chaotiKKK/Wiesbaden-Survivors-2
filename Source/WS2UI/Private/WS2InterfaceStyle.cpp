#include "WS2InterfaceStyle.h"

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

	struct FPanelAssets
	{
		TStrongObjectPtr<UTexture2D> Texture;
		TUniquePtr<FSlateBrush> Brush;
		FSlateRoundedBoxBrush Fallback;

		FPanelAssets()
			: Fallback(FLinearColor(0.003f, 0.015f, 0.045f, 0.97f), 14.f,
				FLinearColor(0.10f, 0.58f, 0.78f, 0.96f), 2.6f)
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

		const FSlateBrush* Get() const { return Brush ? Brush.Get() : &Fallback; }
	};

	struct FButtonAssets
	{
		FButtonStyle Primary;
		FButtonStyle Secondary;

		FButtonAssets()
		{
			const auto Surface = [](const FLinearColor& Fill, const FLinearColor& Border, float Thickness = 2.4f)
			{
				return FSlateRoundedBoxBrush(Fill, 9.f, Border, Thickness);
			};
			// Deep navy fills (texture-interior tone) with saturated neon edges so
			// buttons stay vivid after linear-to-sRGB display conversion.
			Primary = FButtonStyle()
				.SetNormal(Surface(FLinearColor(.006f, .032f, .085f), FLinearColor(1.f, .62f, .12f), 3.2f))
				.SetHovered(Surface(FLinearColor(.014f, .065f, .140f), FLinearColor(1.f, .82f, .36f), 3.4f))
				.SetPressed(Surface(FLinearColor(.003f, .018f, .055f), FLinearColor(.72f, .38f, .06f), 3.0f))
				.SetDisabled(Surface(FLinearColor(.004f, .012f, .025f), FLinearColor(.035f, .070f, .095f), 2.4f))
				.SetNormalForeground(WS2InterfaceStyle::Text).SetHoveredForeground(WS2InterfaceStyle::Text)
				.SetPressedForeground(WS2InterfaceStyle::Text).SetDisabledForeground(WS2InterfaceStyle::Muted)
				.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
			Secondary = FButtonStyle()
				.SetNormal(Surface(FLinearColor(.003f, .018f, .055f), FLinearColor(.09f, .58f, .80f), 2.8f))
				.SetHovered(Surface(FLinearColor(.010f, .048f, .110f), FLinearColor(1.f, .72f, .20f), 3.0f))
				.SetPressed(Surface(FLinearColor(.002f, .010f, .038f), FLinearColor(.05f, .42f, .62f), 2.6f))
				.SetDisabled(Surface(FLinearColor(.004f, .012f, .025f), FLinearColor(.035f, .070f, .095f), 2.4f))
				.SetNormalForeground(WS2InterfaceStyle::Text).SetHoveredForeground(WS2InterfaceStyle::Text)
				.SetPressedForeground(WS2InterfaceStyle::Text).SetDisabledForeground(WS2InterfaceStyle::Muted)
				.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
		}
	};
}

const FSlateBrush* WS2InterfaceStyle::Panel()
{
	static FPanelAssets Assets;
	return Assets.Get();
}

const FSlateBrush* WS2InterfaceStyle::Card()
{
	static const FSlateRoundedBoxBrush CardBrush(FLinearColor(0.003f, 0.017f, 0.048f, 0.90f), 10.f,
		FLinearColor(0.10f, 0.55f, 0.76f, 0.86f), 2.2f);
	return &CardBrush;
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
	if (bOutline || LowVisionEnabled())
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
