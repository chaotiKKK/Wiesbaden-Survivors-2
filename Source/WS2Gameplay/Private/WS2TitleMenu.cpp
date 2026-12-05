#include "WS2TitleMenu.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageUtils.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#include <initializer_list>

namespace
{
	const FLinearColor TitleInk(0.012f, 0.020f, 0.034f, 1.f);
	const FLinearColor TitlePanel(0.027f, 0.041f, 0.063f, 0.96f);
	const FLinearColor TitleGold(1.f, 0.72f, 0.32f, 1.f);
	const FLinearColor TitleText(0.91f, 0.93f, 0.91f, 1.f);
	const FLinearColor TitleMuted(0.56f, 0.64f, 0.70f, 1.f);
	const TCHAR* const StudioName = TEXT("sebbos chaotiKKK game studios");
	const FText BirthdayDedication = FText::FromString(
		TEXT("gewidmet Sylvia Majewski aka SAM84, zum Geburtstag 05.Dezember 2026"));

	bool TitleUsesTouchLayout()
	{
#if PLATFORM_ANDROID || PLATFORM_IOS
		return true;
#elif !UE_BUILD_SHIPPING
		return FParse::Param(FCommandLine::Get(), TEXT("ws2mobiletitleproof"));
#else
		return false;
#endif
	}

	class SWS2BirthdayTicker : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2BirthdayTicker) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&)
		{
			Font = FCoreStyle::GetDefaultFontStyle("Bold", 18);
			Caption = BirthdayDedication.ToString();
			SetVisibility(EVisibility::HitTestInvisible);
			SetClipping(EWidgetClipping::ClipToBoundsAlways);
#if WITH_ACCESSIBILITY
			SetAccessibleBehavior(EAccessibleBehavior::Custom, BirthdayDedication);
#endif
			RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SWS2BirthdayTicker::Animate));
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(0.0, 46.0); }

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2D Size = Geometry.GetLocalSize();
			if (Size.X <= 1.0)
			{
				return Layer;
			}
			const FVector2D TextSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Caption, Font);
			const double Edge = FMath::Min(28.0, Size.X * 0.08);
			const double StartX = FMath::Max(Edge, (Size.X - TextSize.X) * 0.5);
			const double Speed = FMath::Clamp(Size.X * 0.085, 62.0, 112.0);
			const double Span = Size.X + TextSize.X + Edge;
			// Start at a readable position, then give every word time to cross the full width.
			const double Travel = FMath::Max(0.0, Elapsed - 1.65) * Speed;
			const double X = Size.X + Edge - FMath::Fmod(Size.X + Edge - StartX + Travel, Span);
			const double Y = (Size.Y - TextSize.Y) * 0.5 + 2.0;
			FSlateDrawElement::MakeText(Elements, Layer,
				Geometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(FVector2D(X, Y))),
				Caption, Font, ESlateDrawEffect::NoPixelSnapping, FLinearColor(1.f, 0.88f, 0.70f));

			// Fade the passing text into the matte strip before it reaches either screen edge.
			const FLinearColor Matte(0.021f, 0.030f, 0.044f);
			const FLinearColor ClearMatte(Matte.R, Matte.G, Matte.B, 0.f);
			const FVector2D Left(Edge, Size.Y);
			FSlateDrawElement::MakeGradient(Elements, Layer + 1,
				Geometry.ToPaintGeometry(Left, FSlateLayoutTransform()),
				{ {FVector2f::ZeroVector, Matte}, {FVector2f(Left), ClearMatte} }, Orient_Vertical);
			FSlateDrawElement::MakeGradient(Elements, Layer + 1,
				Geometry.ToPaintGeometry(Left, FSlateLayoutTransform(FVector2D(Size.X - Edge, 0.0))),
				{ {FVector2f::ZeroVector, ClearMatte}, {FVector2f(Left), Matte} }, Orient_Vertical);
			return Layer + 1;
		}

	private:
		EActiveTimerReturnType Animate(double, float DeltaTime)
		{
			Elapsed += DeltaTime;
			Invalidate(EInvalidateWidgetReason::Paint);
			return EActiveTimerReturnType::Continue;
		}

		FSlateFontInfo Font;
		FString Caption;
		double Elapsed = 0.0;
	};

	TSharedRef<SWidget> BirthdayTicker()
	{
		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		return SNew(SBorder)
			.BorderImage(White)
			.BorderBackgroundColor(FLinearColor(0.021f, 0.030f, 0.044f))
			.Padding(0.f)
			.Visibility(EVisibility::HitTestInvisible)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).HeightOverride(1.5f)
					[
						SNew(SImage).Image(White).ColorAndOpacity(FLinearColor(0.75f, 0.47f, 0.22f, 0.72f))
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SSafeZone).PadTop(false)[ SNew(SWS2BirthdayTicker) ]
				]
			];
	}

	const FButtonStyle& TitleButtonStyle(bool bPrimary)
	{
		static const FButtonStyle Primary = FButtonStyle()
			.SetNormal(FSlateColorBrush(FLinearColor(0.91f, 0.57f, 0.21f, 1.f)))
			.SetHovered(FSlateColorBrush(FLinearColor(1.f, 0.75f, 0.32f, 1.f)))
			.SetPressed(FSlateColorBrush(FLinearColor(0.73f, 0.42f, 0.13f, 1.f)))
			.SetDisabled(FSlateColorBrush(FLinearColor(0.22f, 0.24f, 0.28f, 1.f)))
			.SetNormalPadding(FMargin(0.f))
			.SetPressedPadding(FMargin(0.f));
		static const FButtonStyle Secondary = FButtonStyle()
			.SetNormal(FSlateColorBrush(FLinearColor(0.070f, 0.10f, 0.14f, 1.f)))
			.SetHovered(FSlateColorBrush(FLinearColor(0.15f, 0.17f, 0.19f, 1.f)))
			.SetPressed(FSlateColorBrush(FLinearColor(0.045f, 0.061f, 0.085f, 1.f)))
			.SetDisabled(FSlateColorBrush(FLinearColor(0.037f, 0.052f, 0.070f, 1.f)))
			.SetNormalPadding(FMargin(0.f))
			.SetPressedPadding(FMargin(0.f));
		return bPrimary ? Primary : Secondary;
	}

	TSharedRef<SButton> ActionButton(const TCHAR* Label, const FSimpleDelegate& OnActivate, bool bPrimary = false,
		const TAttribute<bool>& Enabled = TAttribute<bool>(true))
	{
		return SNew(SButton)
			.ButtonStyle(&TitleButtonStyle(bPrimary))
			.IsEnabled(Enabled)
			.IsFocusable(true)
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			.ContentPadding(FMargin(TitleUsesTouchLayout() ? 22.f : 17.f, 0.f))
			.AccessibleText(FText::FromString(Label))
			.OnClicked_Lambda([OnActivate]
			{
				OnActivate.ExecuteIfBound();
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", TitleUsesTouchLayout() ? 23 : 18))
				.ColorAndOpacity(bPrimary ? TitleInk : TitleText)
			];
	}

	TSharedRef<SWidget> ButtonRow(const TSharedRef<SButton>& Button)
	{
		return SNew(SBox).MinDesiredHeight(TitleUsesTouchLayout() ? 74.f : 56.f)[ Button ];
	}

	TSharedRef<SWidget> AmberRule()
	{
		return SNew(SBox).WidthOverride(78.f).HeightOverride(2.f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(TitleGold)
			];
	}

	class SWS2TitleBackdrop : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2TitleBackdrop) : _Animate(true) {}
			SLATE_ARGUMENT(bool, Animate)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			SetVisibility(EVisibility::HitTestInvisible);
			SetClipping(EWidgetClipping::ClipToBoundsAlways);
			bAnimate = Args._Animate;
			const FString ImagePath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("BirthdaySkyline.jpg"));
			if (FPaths::FileExists(ImagePath))
			{
				BackdropTexture.Reset(FImageUtils::ImportFileAsTexture2D(ImagePath));
				if (BackdropTexture.IsValid())
				{
					BackdropBrush = MakeUnique<FSlateImageBrush>(BackdropTexture.Get(),
						FVector2D(BackdropTexture->GetSizeX(), BackdropTexture->GetSizeY()));
				}
			}
			if (bAnimate)
			{
				RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SWS2TitleBackdrop::Advance));
			}
		}

		virtual FVector2D ComputeDesiredSize(float) const override
		{
			return FVector2D::ZeroVector;
		}

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2D Size = Geometry.GetLocalSize();
			if (Size.X <= 1.0 || Size.Y <= 1.0)
			{
				return Layer;
			}
			const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
			const double River = 0.73;
			FSlateDrawElement::MakeGradient(Elements, Layer, Geometry.ToPaintGeometry(),
				{ {FVector2f::ZeroVector, FLinearColor(0.008f, 0.014f, 0.033f)},
				  {FVector2f(0.f, Size.Y * 0.44), FLinearColor(0.033f, 0.067f, 0.124f)},
				  {FVector2f(0.f, Size.Y * River), FLinearColor(0.17f, 0.091f, 0.117f)},
				  {FVector2f(0.f, Size.Y * 0.75), FLinearColor(0.020f, 0.047f, 0.076f)},
				  {FVector2f(0.f, Size.Y), FLinearColor(0.006f, 0.015f, 0.031f)} }, Orient_Horizontal);

			const auto Rect = [&](double X, double Y, double Width, double Height, const FLinearColor& Tint)
			{
				FSlateDrawElement::MakeBox(Elements, Layer + 1,
					Geometry.ToPaintGeometry(FVector2D(Width, Height) * Size, FSlateLayoutTransform(FVector2D(X, Y) * Size)),
					White, ESlateDrawEffect::NoPixelSnapping, Tint);
			};
			const auto Line = [&](std::initializer_list<FVector2D> Normalized, const FLinearColor& Color, float Thickness,
				int32 LayerOffset = 2)
			{
				TArray<FVector2f> Points;
				Points.Reserve(static_cast<int32>(Normalized.size()));
				for (const FVector2D& Point : Normalized)
				{
					Points.Add(FVector2f(Point * Size));
				}
				FSlateDrawElement::MakeLines(Elements, Layer + LayerOffset, Geometry.ToPaintGeometry(),
					MoveTemp(Points), ESlateDrawEffect::NoPixelSnapping, Color, true, Thickness);
			};

			if (!BackdropBrush)
			{
				// From the south the Neroberg sits to the left of the city centre.
				const FLinearColor Ridge(0.021f, 0.057f, 0.082f);
				const FLinearColor Sandstone(0.38f, 0.275f, 0.235f);
				const FLinearColor Brick(0.255f, 0.092f, 0.104f);
				const FLinearColor WindowLight(0.94f, 0.52f, 0.17f, 0.86f);
				for (int32 Strip = 0; Strip < 72; ++Strip)
				{
					const double X = Strip / 72.0;
					const double Crest = 0.66 - 0.30 * FMath::Exp(-FMath::Square((X - 0.275) / 0.22))
						- 0.085 * FMath::Exp(-FMath::Square((X - 0.91) / 0.26));
					Rect(X, Crest, 1.0 / 72.0 + 1.0 / Size.X, River - Crest, Ridge);
				}
				for (int32 House = 0; House < 24; ++House)
				{
					const double X = 0.30 + House * 0.030;
					const double Eave = 0.59 + 0.017 * ((House * 7) % 4);
					Rect(X, Eave, 0.026, River - Eave, FLinearColor(0.057f, 0.074f, 0.102f));
					Line({{X, Eave}, {X + 0.013, Eave - 0.028}, {X + 0.026, Eave}},
						FLinearColor(0.25f, 0.27f, 0.33f, 0.55f), 1.1f);
					Rect(X + 0.008, Eave + 0.021, 0.0025, 0.009, WindowLight.CopyWithNewOpacity(0.42f));
					Rect(X + 0.017, Eave + 0.045, 0.0025, 0.010, WindowLight.CopyWithNewOpacity(0.28f));
				}

				// The Russian Church has a tall central cupola and four smaller onion domes.
				Rect(0.246, 0.312, 0.098, 0.088, Sandstone);
				Line({{0.242, 0.318}, {0.293, 0.278}, {0.348, 0.318}}, FLinearColor(0.68f, 0.43f, 0.25f), 2.f);
				for (int32 Dome = 0; Dome < 5; ++Dome)
				{
					const double X = 0.253 + Dome * 0.021;
					const double Base = Dome == 2 ? 0.254 : 0.288 + 0.014 * (Dome % 2);
					const double W = Dome == 2 ? 0.015 : 0.010;
					Rect(X - W * 0.62, Base, W * 1.24, 0.342 - Base, Sandstone);
					Line({{X - W, Base}, {X - W, Base - 0.021}, {X - W * 0.56, Base - 0.033},
						{X, Base - 0.048}, {X + W * 0.56, Base - 0.033}, {X + W, Base - 0.021}, {X + W, Base}},
						TitleGold, 2.5f);
					Line({{X, Base - 0.049}, {X, Base - 0.066}}, WindowLight, 1.5f);
					Line({{X - W * 0.30, Base - 0.060}, {X + W * 0.30, Base - 0.060}}, WindowLight, 1.2f);
					Rect(X - 0.002, 0.350, 0.004, 0.028, WindowLight.CopyWithNewOpacity(0.73f));
				}

				// Marktkirche: a tall main spire with four smaller brick towers.
				Rect(0.551, 0.548, 0.167, River - 0.548, Brick);
				for (int32 Spire = 0; Spire < 5; ++Spire)
				{
					const double X = 0.559 + Spire * 0.036;
					const double Top = Spire == 2 ? 0.320 : (Spire % 2 ? 0.403 : 0.459);
					Rect(X - 0.010, Top + 0.108, 0.020, River - Top - 0.108, Brick);
					Line({{X - 0.013, Top + 0.119}, {X, Top}, {X + 0.013, Top + 0.119}},
						FLinearColor(0.68f, 0.31f, 0.29f), 2.0f);
					Line({{X, Top}, {X, Top - 0.017}}, FLinearColor(0.58f, 0.49f, 0.52f), 1.1f);
					Rect(X - 0.0016, Top + 0.144, 0.0032, 0.027, WindowLight);
				}

				// Kurhaus: extended wings and the columned, triangular portico.
				Rect(0.755, 0.596, 0.211, River - 0.596, Sandstone);
				Rect(0.808, 0.552, 0.105, River - 0.552, FLinearColor(0.44f, 0.32f, 0.26f));
				Line({{0.804, 0.562}, {0.860, 0.510}, {0.917, 0.562}, {0.804, 0.562}},
					TitleGold.CopyWithNewOpacity(0.82f), 2.0f);
				for (int32 Pillar = 0; Pillar < 6; ++Pillar)
				{
					Rect(0.819 + 0.015 * Pillar, 0.568, 0.0045, 0.127, WindowLight.CopyWithNewOpacity(0.64f));
				}
				Rect(0.752, 0.695, 0.217, 0.006, WindowLight.CopyWithNewOpacity(0.72f));

				for (int32 Reflection = 0; Reflection < 25; ++Reflection)
				{
					const double X = 0.35 + (Reflection * 17 % 61) * 0.010;
					const double Y = 0.760 + (Reflection * 7 % 21) * 0.010;
					const float Flicker = bAnimate ? 0.63f + 0.27f * FMath::Sin(Elapsed * 1.3 + Reflection * 0.8) : 0.65f;
					Line({{X, Y}, {X + 0.019 + 0.009 * (Reflection % 4), Y}},
						FLinearColor(0.79f, 0.40f, 0.22f, Flicker * (0.25f - (Y - 0.76f) * 0.69f)), 1.4f);
				}
			}
			else
			{
				const FVector2D TextureSize(BackdropBrush->GetImageSize());
				const double Scale = FMath::Max(Size.X / TextureSize.X, Size.Y / TextureSize.Y);
				const FVector2D CoverSize = TextureSize * Scale;
				const FVector2D Offset = (Size - CoverSize) * 0.5;
				FSlateDrawElement::MakeBox(Elements, Layer + 3,
					Geometry.ToPaintGeometry(CoverSize, FSlateLayoutTransform(Offset)),
					BackdropBrush.Get(), ESlateDrawEffect::None, FLinearColor(0.89f, 0.89f, 0.94f));
			}

			if (bAnimate)
			{
				const FVector2D Origins[] = { {0.04, 0.16}, {1.01, 0.18}, {0.68, -0.02} };
				const FVector2D Impacts[] = { {0.77, 0.42}, {0.47, 0.48}, {0.93, 0.37} };
				const FLinearColor BeamColors[] = { FLinearColor(0.20f, 0.85f, 1.f), FLinearColor(1.f, 0.40f, 0.20f),
					FLinearColor(0.54f, 0.57f, 1.f) };
				for (int32 Beam = 0; Beam < UE_ARRAY_COUNT(Origins); ++Beam)
				{
					const double Phase = FMath::Fmod(Elapsed + 1.35 * Beam, 4.65);
					const FLinearColor Color = BeamColors[Beam];
					const FVector2D Impact = Impacts[Beam];
					if (Phase < 0.80)
					{
						const double Head = Phase / 0.80;
						const FVector2D Tip = FMath::Lerp(Origins[Beam], Impact, Head);
						const FVector2D Tail = FMath::Lerp(Origins[Beam], Impact, FMath::Max(0.0, Head - 0.37));
						Line({Tail, Tip}, Color.CopyWithNewOpacity(0.12f), 12.f, 4);
						Line({Tail, Tip}, Color.CopyWithNewOpacity(0.70f), 4.6f, 5);
						Line({FMath::Lerp(Tail, Tip, 0.26), Tip}, FLinearColor(0.81f, 0.95f, 1.f, 0.92f), 1.6f, 6);
					}
					else if (Phase < 1.72)
					{
						const double Age = (Phase - 0.80) / 0.92;
						const float Alpha = FMath::Square(1.f - static_cast<float>(Age));
						for (int32 Spark = 0; Spark < 14; ++Spark)
						{
							const double Angle = (Spark * 2.399963 + Beam);
							const double Radius = (0.018 + 0.008 * (Spark % 5)) * (0.22 + Age);
							const FVector2D Axis(FMath::Cos(Angle), 1.54 * FMath::Sin(Angle));
							const FVector2D Point = Impact + Axis * Radius + FVector2D(0.0, 0.018 * Age * Age);
							Line({Point - Axis * 0.012, Point}, Color.CopyWithNewOpacity(Alpha), 2.f, 6);
						}
					}
				}
			}

			// Keep the navigation surface dark without hiding the illuminated ridge above it.
			FSlateDrawElement::MakeGradient(Elements, Layer + 7, Geometry.ToPaintGeometry(),
				{ {FVector2f::ZeroVector, TitleInk.CopyWithNewOpacity(0.76f)},
				  {FVector2f(Size.X * 0.22, 0.f), TitleInk.CopyWithNewOpacity(0.61f)},
				  {FVector2f(Size.X * 0.47, 0.f), TitleInk.CopyWithNewOpacity(0.f)} }, Orient_Vertical);
			return Layer + 7;
		}

	private:
		EActiveTimerReturnType Advance(double, float DeltaTime)
		{
			Elapsed += DeltaTime;
			Invalidate(EInvalidateWidgetReason::Paint);
			return EActiveTimerReturnType::Continue;
		}

		bool bAnimate = true;
		double Elapsed = 0.0;
		TStrongObjectPtr<UTexture2D> BackdropTexture;
		TUniquePtr<FSlateImageBrush> BackdropBrush;
	};

	class SWS2StudioMark : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2StudioMark) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&)
		{
			SetVisibility(EVisibility::HitTestInvisible);
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(72.0, 64.0); }

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const auto MarkLine = [&](TArray<FVector2f> Points, const FLinearColor& Tint, float Thickness)
			{
				FSlateDrawElement::MakeLines(Elements, Layer, Geometry.ToPaintGeometry(), MoveTemp(Points),
					ESlateDrawEffect::None, Tint, true, Thickness);
			};
			MarkLine({{5, 39}, {24, 20}, {35, 29}, {49, 12}, {66, 30}}, TitleGold, 3.2f);
			MarkLine({{5, 48}, {24, 29}, {35, 38}, {49, 21}, {66, 39}}, TitleGold, 2.0f);
			MarkLine({{5, 53}, {66, 53}}, FLinearColor(0.45f, 0.48f, 0.49f, 1.f), 1.0f);
			return Layer;
		}
	};

	TSharedRef<SWidget> StudioLockup()
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[ SNew(SWS2StudioMark) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 11.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(StudioName))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 33))
				.ColorAndOpacity(TitleText)
			];
	}

	class SWS2StudioIntro : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2StudioIntro) {}
			SLATE_EVENT(FSimpleDelegate, OnSkip)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			OnSkip = InArgs._OnSkip;
			const FString ArtworkPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("StudioLogo.png"));
			Artwork.Reset(FImageUtils::ImportFileAsTexture2D(ArtworkPath));
			if (Artwork.IsValid())
			{
				ArtworkBrush = MakeUnique<FSlateImageBrush>(Artwork.Get(),
					FVector2D(Artwork->GetSizeX(), Artwork->GetSizeY()));
			}
			TSharedRef<SWidget> Logo = ArtworkBrush.IsValid()
				? StaticCastSharedRef<SWidget>(SNew(SImage).Image(ArtworkBrush.Get()).Visibility(EVisibility::HitTestInvisible))
				: StudioLockup();
			ChildSlot
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor::FromSRGBColor(FColor(5, 7, 13)))
				.Padding(ArtworkBrush.IsValid() ? FMargin(0.f) : FMargin(24.f))
				[
					SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
					.StretchDirection(ArtworkBrush.IsValid() ? EStretchDirection::Both : EStretchDirection::DownOnly)
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[ Logo ]
				]
			];
			RegisterActiveTimer(3.5f, FWidgetActiveTimerDelegate::CreateSP(this, &SWS2StudioIntro::FinishIntro));
		}

		virtual bool SupportsKeyboardFocus() const override { return true; }

		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent&) override { return Skip(); }
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { return Skip(); }
		virtual FReply OnTouchStarted(const FGeometry&, const FPointerEvent&) override { return Skip(); }

	private:
		FReply Skip()
		{
			if (!bCompleted)
			{
				bCompleted = true;
				const FSimpleDelegate Callback = OnSkip;
				Callback.ExecuteIfBound();
			}
			return FReply::Handled();
		}

		EActiveTimerReturnType FinishIntro(double, float)
		{
			Skip();
			return EActiveTimerReturnType::Stop;
		}

		FSimpleDelegate OnSkip;
		TStrongObjectPtr<UTexture2D> Artwork;
		TUniquePtr<FSlateImageBrush> ArtworkBrush;
		bool bCompleted = false;
	};

	class SWS2BackNavigation : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2BackNavigation) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
			SLATE_EVENT(FSimpleDelegate, OnBack)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			OnBack = InArgs._OnBack;
			ChildSlot[ InArgs._Content.Widget ];
		}

		virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
		{
			const FKey Key = Event.GetKey();
			if (Key == EKeys::Escape || Key == EKeys::Android_Back || Key == EKeys::Gamepad_FaceButton_Right)
			{
				const FSimpleDelegate Callback = OnBack;
				Callback.ExecuteIfBound();
				return FReply::Handled();
			}
			return SCompoundWidget::OnKeyDown(Geometry, Event);
		}

	private:
		FSimpleDelegate OnBack;
	};
}

TSharedRef<SWidget> WS2TitleMenu::MakeStudioIntro(FSimpleDelegate OnSkip)
{
	return SNew(SWS2StudioIntro).OnSkip(MoveTemp(OnSkip));
}

TSharedRef<SWidget> WS2TitleMenu::WithBackNavigation(const TSharedRef<SWidget>& Content, FSimpleDelegate OnBack)
{
	return SNew(SWS2BackNavigation).OnBack(MoveTemp(OnBack))[ Content ];
}

WS2TitleMenu::FScreen WS2TitleMenu::MakeTitle(const FTitleActions& Actions)
{
	const TSharedRef<SButton> Start = ActionButton(TEXT("Spiel starten"), Actions.OnStart, true);
	const TSharedRef<SButton> Load = ActionButton(TEXT("Laden"), Actions.OnLoad, false, Actions.CanLoad);
	const TSharedRef<SButton> Options = ActionButton(TEXT("Optionen"), Actions.OnOptions);
	const TSharedRef<SButton> Exit = ActionButton(TEXT("Beenden"), Actions.OnExit);
	const TAttribute<FText> LoadStatus = Actions.LoadStatus;
	const bool bTouch = TitleUsesTouchLayout();

	const TSharedRef<SWidget> Navigation = SNew(SSafeZone)
			.Padding(FMargin(bTouch ? 24.f : 44.f, 19.f))
			.PadBottom(false)
			[
				SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
				.HAlign(HAlign_Left).VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(bTouch ? 535.f : 420.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("WIESBADEN")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 48))
							.ColorAndOpacity(TitleText)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("SURVIVORS 2")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 43))
							.ColorAndOpacity(TitleGold)
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 0.f, 0.f, 17.f)
						[ AmberRule() ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
						[ ButtonRow(Start) ]
						+ SVerticalBox::Slot().AutoHeight()
						[ ButtonRow(Load) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Text(LoadStatus)
							.Visibility_Lambda([LoadStatus]
							{
								return LoadStatus.Get(FText::GetEmpty()).IsEmpty()
									? EVisibility::Collapsed : EVisibility::HitTestInvisible;
							})
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
							.ColorAndOpacity(TitleMuted)
								.WrapTextAt(bTouch ? 514.f : 400.f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 7.f, 0.f, 7.f)
						[ ButtonRow(Options) ]
						+ SVerticalBox::Slot().AutoHeight()
						[ ButtonRow(Exit) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 15.f, 0.f, 0.f)
						[
							SNew(STextBlock).Text(FText::FromString(StudioName))
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
							.ColorAndOpacity(TitleMuted)
						]
					]
				]
			];
	const TSharedRef<SWidget> Menu = SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SWS2TitleBackdrop) ]
		+ SOverlay::Slot()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().FillHeight(1.f)[ Navigation ]
			+ SVerticalBox::Slot().AutoHeight()[ BirthdayTicker() ]
		];
	return {Menu, Start};
}

WS2TitleMenu::FScreen WS2TitleMenu::MakeOptions(const TSharedRef<SWidget>& Settings, FSimpleDelegate OnBack)
{
	const TSharedRef<SButton> Back = ActionButton(TEXT("Zurück"), OnBack);
	const TSharedRef<SWidget> Menu = SNew(SWS2BackNavigation).OnBack(MoveTemp(OnBack))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[ SNew(SWS2TitleBackdrop).Animate(false) ]
			+ SOverlay::Slot()
			[
				SNew(SSafeZone)
				.Padding(FMargin(25.f, 18.f))
				[
					SNew(SScrollBox)
					.ScrollBarVisibility(EVisibility::Collapsed)
					+ SScrollBox::Slot().HAlign(HAlign_Left)
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(TitlePanel)
						.Padding(FMargin(22.f, 17.f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
							[
								SNew(STextBlock).Text(FText::FromString(TEXT("Optionen")))
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 34))
								.ColorAndOpacity(TitleText)
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 0.f, 0.f, 18.f)
							[ AmberRule() ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 17.f)
							[ Settings ]
							+ SVerticalBox::Slot().AutoHeight()
							[ ButtonRow(Back) ]
						]
					]
				]
			]
		];
	return {Menu, Back};
}
