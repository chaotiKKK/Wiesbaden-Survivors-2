#include "WS2TitleMenu.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageUtils.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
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
			.ContentPadding(FMargin(17.f, 0.f))
			.AccessibleText(FText::FromString(Label))
			.OnClicked_Lambda([OnActivate]
			{
				OnActivate.ExecuteIfBound();
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
				.ColorAndOpacity(bPrimary ? TitleInk : TitleText)
			];
	}

	TSharedRef<SWidget> ButtonRow(const TSharedRef<SButton>& Button)
	{
		return SNew(SBox).MinDesiredHeight(52.f)[ Button ];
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
		SLATE_BEGIN_ARGS(SWS2TitleBackdrop) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&)
		{
			SetVisibility(EVisibility::HitTestInvisible);
		}

		virtual FVector2D ComputeDesiredSize(float) const override
		{
			return FVector2D::ZeroVector;
		}

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2D Size = Geometry.GetLocalSize();
			const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
			FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(), White, ESlateDrawEffect::None, TitleInk);

			// A low skyline and fine perspective lines leave the navigation area quiet.
			const auto Line = [&](std::initializer_list<FVector2D> Normalized, const FLinearColor& Color, float Thickness)
			{
				TArray<FVector2f> Points;
				Points.Reserve(static_cast<int32>(Normalized.size()));
				for (const FVector2D& Point : Normalized)
				{
					Points.Add(FVector2f(Point * Size));
				}
				FSlateDrawElement::MakeLines(Elements, Layer + 1, Geometry.ToPaintGeometry(),
					MoveTemp(Points), ESlateDrawEffect::None, Color, true, Thickness);
			};

			const FLinearColor Outline(0.25f, 0.32f, 0.39f, 0.68f);
			Line({{0.44, 0.80}, {0.52, 0.80}, {0.52, 0.69}, {0.58, 0.62}, {0.64, 0.69}, {0.64, 0.80},
				{0.67, 0.80}, {0.67, 0.67}, {0.70, 0.67}, {0.70, 0.58}, {0.724, 0.48}, {0.748, 0.58},
				{0.748, 0.67}, {0.779, 0.67}, {0.779, 0.80}, {0.81, 0.80}, {0.81, 0.72}, {0.862, 0.66},
				{0.915, 0.72}, {0.915, 0.80}, {0.98, 0.80}}, Outline, 1.8f);
			Line({{0.57, 0.80}, {0.57, 0.734}, {0.60, 0.734}, {0.60, 0.80}}, Outline, 1.2f);
			Line({{0.704, 0.632}, {0.743, 0.632}}, Outline, 1.2f);
			Line({{0.845, 0.80}, {0.845, 0.742}, {0.880, 0.742}, {0.880, 0.80}}, Outline, 1.2f);
			Line({{0.40, 0.82}, {0.98, 0.82}}, FLinearColor(0.56f, 0.37f, 0.17f, 0.58f), 1.4f);
			Line({{0.38, 0.91}, {0.64, 0.84}, {0.96, 0.91}}, Outline, 1.0f);
			Line({{0.55, 0.97}, {0.68, 0.84}, {0.98, 0.97}}, Outline, 1.0f);
			return Layer + 1;
		}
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

	const TSharedRef<SWidget> Navigation = SNew(SSafeZone)
			.Padding(FMargin(30.f, 20.f))
			.PadBottom(false)
			[
				SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
				.HAlign(HAlign_Left).VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(415.f)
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
							.WrapTextAt(402.f)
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
			+ SOverlay::Slot()[ SNew(SWS2TitleBackdrop) ]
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
