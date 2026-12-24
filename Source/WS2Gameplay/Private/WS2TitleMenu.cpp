#include "WS2TitleMenu.h"
#include "WS2ProofCompat.h"
#include "WS2AndroidDownloadQr.h"
#include "WS2Beta2VersionTaps.h"
#include "WS2InterfaceStyle.h"
#include "WS2Settings.h"
#include "WS2Share.h"
#include "WS2WhatsNew.h"

#include "Brushes/SlateImageBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "SWS2FocusButton.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

#include <initializer_list>

namespace
{
	const FLinearColor TitleInk(0.010f, 0.017f, 0.027f, 1.f);
	const FLinearColor TitleAccent = WS2InterfaceStyle::Accent;
	const FLinearColor TickerMatte(0.035f, 0.052f, 0.070f, 1.f);
	const FLinearColor TitleText = WS2InterfaceStyle::Text;
	const FLinearColor TitleMuted = WS2InterfaceStyle::Muted;
	const TCHAR* const StudioName = TEXT("sebbos chaotiKKK game studios");


	bool TitleUsesTouchLayout()
	{
		if (WS2_PROOF_FLAG("ws2mobiletitleproof"))
		{
			return true;
		}
#if PLATFORM_ANDROID || PLATFORM_IOS
		return true;
#else
		return false;
#endif
	}

	FVector2D TitleViewportSize()
	{
		FVector2D Size(1920.0, 1080.0);
		if (GEngine && GEngine->GameViewport)
		{
			FVector2D Actual(0.0, 0.0);
			GEngine->GameViewport->GetViewportSize(Actual);
			if (Actual.X > 1.0 && Actual.Y > 1.0)
			{
				Size = Actual;
			}
		}
		const float Scale = FSlateApplication::Get().GetApplicationScale();
		if (Scale > 0.01f)
		{
			Size /= Scale;
		}
		return Size;
	}

#if PLATFORM_WINDOWS
	// Brief, non-interactive companion-download card. The four-module quiet
	// zone is part of the generated matrix and remains white at every scale.
	class SWS2AndroidDownloadQr final : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2AndroidDownloadQr) {} SLATE_END_ARGS()
		void Construct(const FArguments&)
		{
			StartedAt = FPlatformTime::Seconds();
			SetVisibility(EVisibility::HitTestInvisible);
			RegisterActiveTimer(0.25f, FWidgetActiveTimerDelegate::CreateSP(this, &SWS2AndroidDownloadQr::Animate));
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			// Do not cover the navigation when a small desktop window or large DPI
			// scale leaves insufficient logical space for both menu and QR card.
			const TSharedPtr<SWindow> Window = FSlateApplication::Get().GetActiveTopLevelWindow();
			if (!Window.IsValid() || Window->GetClientSizeInScreen().X / FMath::Max(0.1f, Window->GetDPIScaleFactor()) < 900.f)
			{
				return Layer;
			}
			// Show for 16 seconds, then unobtrusively recur once every 90 seconds.
			if (FMath::Fmod(FPlatformTime::Seconds() - StartedAt, 90.0) >= 16.0) return Layer;
			const FVector2D View = Geometry.GetLocalSize();
			// Park the card in the top-right sky corner, clear of the title
			// logo on the left and the character faces in the middle.
			const double Module = View.Y >= 700.0 ? 3.0 : 2.0;
			const double QrSize = Module * WS2AndroidDownloadQr::Size;
			const FVector2D Size(QrSize + 50.0, QrSize + 45.0);
			if (View.X < Size.X + 16.0 || View.Y < Size.Y + 16.0) return Layer;
			const FVector2D Card(View.X - Size.X - 20.0, 16.0);
			const FVector2D Origin = Card + FVector2D((Size.X - QrSize) * 0.5, 23.0);
			const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
			FSlateDrawElement::MakeBox(Elements, Layer,
				Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Card)), White,
				ESlateDrawEffect::None, FLinearColor(0.006f, 0.039f, 0.056f, 0.96f));
			FSlateDrawElement::MakeText(Elements, Layer + 1,
				Geometry.ToPaintGeometry(FVector2D(Size.X - 12.0, 18.0), FSlateLayoutTransform(Card + FVector2D(6.0, 4.0))),
				FString(TEXT("ANDROID DOWNLOAD")), WS2InterfaceStyle::Font(11.f), ESlateDrawEffect::None, TitleAccent);
			FSlateDrawElement::MakeBox(Elements, Layer + 1,
				Geometry.ToPaintGeometry(FVector2D(QrSize, QrSize), FSlateLayoutTransform(Origin)), White,
				ESlateDrawEffect::None, FLinearColor::White);
			for (int32 Row = 0; Row < WS2AndroidDownloadQr::Size; ++Row)
			{
				for (int32 Column = 0; Column < WS2AndroidDownloadQr::Size; )
				{
					if (WS2AndroidDownloadQr::Rows[Row][Column] != TCHAR('1')) { ++Column; continue; }
					const int32 First = Column++;
					while (Column < WS2AndroidDownloadQr::Size && WS2AndroidDownloadQr::Rows[Row][Column] == TCHAR('1')) ++Column;
					const FVector2D At = Origin + FVector2D(First * Module, Row * Module);
					FSlateDrawElement::MakeBox(Elements, Layer + 2,
						Geometry.ToPaintGeometry(FVector2D((Column - First) * Module, Module), FSlateLayoutTransform(At)),
						White, ESlateDrawEffect::None, FLinearColor::Black);
				}
			}
			FSlateDrawElement::MakeText(Elements, Layer + 3,
				Geometry.ToPaintGeometry(FVector2D(Size.X - 12.0, 18.0), FSlateLayoutTransform(Card + FVector2D(6.0, 25.0 + QrSize))),
				FString(TEXT("MIT HANDY SCANNEN")), WS2InterfaceStyle::Font(10.f, false), ESlateDrawEffect::None, TitleText);
			return Layer + 3;
		}
	private:
		EActiveTimerReturnType Animate(double, float) { Invalidate(EInvalidateWidgetReason::Paint); return EActiveTimerReturnType::Continue; }
		double StartedAt = 0.0;
	};
#endif

	TSharedRef<SWidget> UpdateBanner(const WS2TitleMenu::FTitleActions& Actions)
	{
		if (!Actions.UpdateVisibility.IsBound())
		{
			return SNullWidget::NullWidget;
		}
		const bool bTouch = TitleUsesTouchLayout();
		const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
		const FSimpleDelegate OpenAction = Actions.OnOpenUpdate;
		const FSimpleDelegate DismissAction = Actions.OnDismissUpdate;
		const TAttribute<FText> ActionLabel = Actions.UpdateActionLabel;
		return SNew(SBorder)
			.BorderImage(White)
			.BorderBackgroundColor(FLinearColor(0.031f, 0.098f, 0.125f, 0.97f))
			.Padding(FMargin(bTouch ? 20.f : 16.f, bTouch ? 10.f : 7.f))
			.Visibility(Actions.UpdateVisibility)
			[
				SNew(SSafeZone).PadTop(false).PadBottom(false)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("UPDATE")))
						.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 24.f : 15.f, true, true); })
						.ColorAndOpacity(TitleAccent)
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(12.f, 0.f, 8.f, 0.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Text(Actions.UpdateLabel)
							.AutoWrapText(true)
							.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 13.f, false); })
							.ColorAndOpacity(TitleText)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
						[
							SNew(SBox).HeightOverride(bTouch ? 14.f : 9.f).Visibility(Actions.UpdateProgressVisibility)
							[ SNew(SProgressBar).Percent(Actions.UpdateProgress).FillColorAndOpacity(TitleAccent) ]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).MinDesiredHeight(bTouch ? 64.f : 34.f)
						[
							SNew(SWS2FocusButton).ButtonStyle(&WS2InterfaceStyle::Button(true))
							.ContentPadding(FMargin(bTouch ? 18.f : 12.f, bTouch ? 10.f : 5.f))
							.OnClicked_Lambda([OpenAction]
							{
								OpenAction.ExecuteIfBound();
								return FReply::Handled();
							})
							[
								// The same button opens the verified package or retries a failed
								// download, so its caption has to follow that state.
								SNew(STextBlock).Text_Lambda([ActionLabel]
								{
									const FText Value = ActionLabel.Get(FText::GetEmpty());
									return Value.IsEmpty() ? FText::FromString(TEXT("UPDATE ÖFFNEN")) : Value;
								})
								.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 12.f); })
							]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
					[
						SNew(SBox).MinDesiredHeight(bTouch ? 64.f : 34.f).VAlign(VAlign_Center)
						[
							SNew(SWS2FocusButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder")))
							.ContentPadding(FMargin(bTouch ? 10.f : 6.f, 0.f))
							.OnClicked_Lambda([DismissAction]
							{
								DismissAction.ExecuteIfBound();
								return FReply::Handled();
							})
							[
								SNew(STextBlock).Text(FText::FromString(TEXT("AUSBLENDEN")))
								.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 13.f); })
								.ColorAndOpacity(TitleMuted)
							]
						]
					]
				]
			];
	}

	TSharedRef<SWidget> VersionTicker(const WS2TitleMenu::FTitleActions& Actions)
	{
		const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
		FString Version;
		GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GGameIni);
		const FText Caption = FText::FromString(FString::Printf(TEXT("Version %s%s"),
			*Version, Actions.bBeta2Unlocked ? TEXT(" · Beta 2") : TEXT("")));
		TSharedRef<SWidget> VersionLabel = SNew(STextBlock).Text(Caption)
			.Justification(ETextJustify::Center)
			.Font_Lambda([] { return WS2InterfaceStyle::Font(TitleUsesTouchLayout() ? 21.f : 15.f, true, false); })
			.ColorAndOpacity(TitleMuted);
		if (Actions.OnVersionShortcut.IsBound())
		{
			const TSharedRef<WS2Beta2::FVersionTaps> Taps = MakeShared<WS2Beta2::FVersionTaps>();
			VersionLabel = SNew(SWS2FocusButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder")))
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				.ContentPadding(FMargin(12.f, 4.f))
				.OnClicked_Lambda([Taps, Shortcut = Actions.OnVersionShortcut]
				{
					if (Taps->Press(FPlatformTime::Seconds()))
					{
						Shortcut.ExecuteIfBound();
					}
					return FReply::Handled();
				})
				[VersionLabel];
		}
		return SNew(SBorder)
			.BorderImage(White)
			.BorderBackgroundColor(TickerMatte.CopyWithNewOpacity(0.96f))
			.Padding(0.f)
			[
				SNew(SSafeZone).PadTop(false)
				[
					SNew(SBox).HeightOverride(TitleUsesTouchLayout() ? 58.f : 42.f)
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						VersionLabel
					]
				]
			];
	}

	const FSlateBrush* TitlePanelBrush()
	{
		return WS2InterfaceStyle::Panel();
	}

	TSharedRef<SButton> ActionButton(const TCHAR* Label, const FSimpleDelegate& OnActivate, bool bPrimary = false,
		const TAttribute<bool>& Enabled = TAttribute<bool>(true), const TAttribute<FText>& LabelOverride = {})
	{
		const TAttribute<FText> Caption = LabelOverride.IsSet() ? LabelOverride : TAttribute<FText>(FText::FromString(Label));
		return SNew(SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button(bPrimary))
			.IsEnabled(Enabled)
			.IsFocusable(true)
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Center)
			.ContentPadding(FMargin(TitleUsesTouchLayout() ? 12.f : 12.f, 0.f))
			.AccessibleText(Caption)
			.OnClicked_Lambda([OnActivate]
			{
				OnActivate.ExecuteIfBound();
				return FReply::Handled();
			})
			[
				// Respect the accessibility font size when it fits, but never crop a
				// caption when the button is narrower than its desired text width.
				SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(Caption)
					.Font_Lambda([] { return WS2InterfaceStyle::DisplayFont(TitleUsesTouchLayout() ? 28.f : 20.f, false); })
					.Justification(ETextJustify::Center)
					.ColorAndOpacity(TitleText)
				]
			];
	}

	TSharedRef<SWidget> ButtonRow(const TSharedRef<SButton>& Button)
	{
		return SNew(SBox).MinDesiredHeight(TitleUsesTouchLayout() ? 88.f : 56.f)[ Button ];
	}

	TSharedRef<SWidget> ButtonPair(const TSharedRef<SButton>& Left, const TSharedRef<SButton>& Right)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 4.f, 0.f)[ ButtonRow(Left) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(4.f, 0.f, 0.f, 0.f)[ ButtonRow(Right) ];
	}

	TSharedRef<SButton> TextLink(const TCHAR* Label, const FSimpleDelegate& OnActivate)
	{
		return SNew(SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			.ContentPadding(FMargin(TitleUsesTouchLayout() ? 22.f : 14.f, TitleUsesTouchLayout() ? 10.f : 5.f))
			.AccessibleText(FText::FromString(Label))
			.OnClicked_Lambda([OnActivate]
			{
				OnActivate.ExecuteIfBound();
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(FText::FromString(Label))
				.Font_Lambda([] { return WS2InterfaceStyle::Font(TitleUsesTouchLayout() ? 21.f : 12.f, true, false); })
				.Justification(ETextJustify::Center)
				.ColorAndOpacity(TitleText)
			];
	}

	class SWS2TitleLogo : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2TitleLogo) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&)
		{
			SetVisibility(EVisibility::HitTestInvisible);
			const FString LogoPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/UI/WS2_TitleLogo.png"));
			if (FPaths::FileExists(LogoPath))
			{
				LogoTexture.Reset(FImageUtils::ImportFileAsTexture2D(LogoPath));
				if (LogoTexture.IsValid())
				{
					LogoBrush = MakeUnique<FSlateImageBrush>(LogoTexture.Get(),
						FVector2D(LogoTexture->GetSizeX(), LogoTexture->GetSizeY()));
				}
			}
		}

		virtual FVector2D ComputeDesiredSize(float) const override
		{
			return TitleUsesTouchLayout() ? FVector2D(704.0, 230.0) : FVector2D(480.0, 150.0);
		}

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2D Size = Geometry.GetLocalSize();
			if (Size.X < 4.0 || Size.Y < 4.0) { return Layer; }
			if (LogoBrush)
			{
				const FVector2D ImageSize = LogoBrush->GetImageSize();
				const float Scale = FMath::Min(
					static_cast<float>(Size.X / FMath::Max(1.0, ImageSize.X)),
					static_cast<float>(Size.Y / FMath::Max(1.0, ImageSize.Y)));
				const FVector2D DrawSize = ImageSize * Scale;
				const FVector2D At((Size.X - DrawSize.X) * 0.5, (Size.Y - DrawSize.Y) * 0.5);
				FSlateDrawElement::MakeBox(Elements, Layer + 4,
					Geometry.ToPaintGeometry(DrawSize, FSlateLayoutTransform(At)),
					LogoBrush.Get(), ESlateDrawEffect::NoPixelSnapping, FLinearColor::White);
				return Layer + 4;
			}
			const auto Measure = [](const FString& Text, const FSlateFontInfo& Font)
			{
				return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font);
			};
			const bool bTouch = TitleUsesTouchLayout();
			const FSlateFontInfo FirstFont = WS2InterfaceStyle::DisplayFont(bTouch ? 68.f : 48.f, true);
			const FSlateFontInfo SecondFont = WS2InterfaceStyle::DisplayFont(bTouch ? 54.f : 38.f, true);
			const FVector2D FirstSize = Measure(TEXT("WIESBADEN"), FirstFont);
			const FVector2D SecondSize = Measure(TEXT("SURVIVORS 2"), SecondFont);
			const float Total = static_cast<float>(FirstSize.Y + SecondSize.Y) + 4.f;
			const float FirstY = static_cast<float>((Size.Y - Total) * 0.5);
			FSlateDrawElement::MakeText(Elements, Layer + 1,
				Geometry.ToPaintGeometry(FirstSize, FSlateLayoutTransform(FVector2D((Size.X - FirstSize.X) * 0.5, FirstY))),
				TEXT("WIESBADEN"), FirstFont, ESlateDrawEffect::NoPixelSnapping, TitleText);
			const float SecondY = FirstY + static_cast<float>(FirstSize.Y) + 4.f;
			FSlateDrawElement::MakeText(Elements, Layer + 2,
				Geometry.ToPaintGeometry(SecondSize, FSlateLayoutTransform(FVector2D((Size.X - SecondSize.X) * 0.5, SecondY))),
				TEXT("SURVIVORS 2"), SecondFont, ESlateDrawEffect::NoPixelSnapping, TitleAccent);
			return Layer + 2;
		}

	private:
		TStrongObjectPtr<UTexture2D> LogoTexture;
		TUniquePtr<FSlateImageBrush> LogoBrush;
	};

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
			const FString ImagePath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("TitleWiesbaden.jpg"));
			if (FPaths::FileExists(ImagePath))
			{
				BackdropTexture.Reset(FImageUtils::ImportFileAsTexture2D(ImagePath));
				if (BackdropTexture.IsValid())
				{
					BackdropBrush = MakeUnique<FSlateImageBrush>(BackdropTexture.Get(),
						FVector2D(BackdropTexture->GetSizeX(), BackdropTexture->GetSizeY()));
				}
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
			if (BackdropBrush)
			{
				const FVector2D TextureSize = BackdropBrush->ImageSize;
				const double Scale = FMath::Max(Size.X / TextureSize.X, Size.Y / TextureSize.Y);
				const FVector2D DrawSize = TextureSize * Scale;
				const FVector2D At((Size.X - DrawSize.X) * 0.5, (Size.Y - DrawSize.Y) * 0.5);
				FSlateDrawElement::MakeBox(Elements, Layer,
					Geometry.ToPaintGeometry(DrawSize, FSlateLayoutTransform(At)),
					BackdropBrush.Get(), ESlateDrawEffect::NoPixelSnapping, FLinearColor::White);
			}
			else
			{
				FSlateDrawElement::MakeGradient(Elements, Layer, Geometry.ToPaintGeometry(),
					{ {FVector2f::ZeroVector, FLinearColor(0.055f, 0.105f, 0.145f)},
					  {FVector2f(0.f, Size.Y * 0.68f), FLinearColor(0.32f, 0.25f, 0.24f)},
					  {FVector2f(0.f, Size.Y), FLinearColor(0.035f, 0.055f, 0.075f)} }, Orient_Vertical);
			}
			// Soft top and bottom shading keeps logo and dock readable while
			// leaving the character group in the middle untouched.
			FSlateDrawElement::MakeGradient(Elements, Layer + 1, Geometry.ToPaintGeometry(),
				{ {FVector2f(0.f, 0.f), TitleInk.CopyWithNewOpacity(0.16f)},
				  {FVector2f(0.f, Size.Y * 0.30f), FLinearColor(0.f, 0.f, 0.f, 0.f)},
				  {FVector2f(0.f, Size.Y * 0.72f), FLinearColor(0.f, 0.f, 0.f, 0.f)},
				  {FVector2f(0.f, Size.Y), TitleInk.CopyWithNewOpacity(0.34f)} }, Orient_Vertical);
			return Layer + 1;
		}

	private:
		bool bAnimate = true;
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
			MarkLine({{5, 39}, {24, 20}, {35, 29}, {49, 12}, {66, 30}}, TitleAccent, 3.2f);
			MarkLine({{5, 48}, {24, 29}, {35, 38}, {49, 21}, {66, 39}}, TitleAccent, 2.0f);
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

	// Screenshots are staged in Content/Data, like the existing title artwork.
	// Keep both the transient texture and the brush alive while Slate uses them.
	class SWS2GuideScreenshot : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2GuideScreenshot) : _Height(0.f) {}
			SLATE_ARGUMENT(FString, FileName)
			SLATE_ARGUMENT(float, Height)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("Guide"), Args._FileName);
			Texture.Reset(FImageUtils::ImportFileAsTexture2D(Path));
			if (Texture.IsValid())
			{
				Brush = MakeUnique<FSlateImageBrush>(Texture.Get(), FVector2D(Texture->GetSizeX(), Texture->GetSizeY()));
				const float Height = Args._Height > 0.f ? Args._Height : (TitleUsesTouchLayout() ? 260.f : 220.f);
				ChildSlot
				[
					SNew(SBox).HeightOverride(Height).HAlign(HAlign_Center)
					[
						SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
						[ SNew(SImage).Image(Brush.Get()).Visibility(EVisibility::HitTestInvisible) ]
					]
				];
			}
			else
			{
				ChildSlot [ SNew(STextBlock).Text(FText::FromString(TEXT("Spielbild nicht verfügbar"))).ColorAndOpacity(TitleMuted).Justification(ETextJustify::Center) ];
			}
		}
	private:
		TStrongObjectPtr<UTexture2D> Texture;
		TUniquePtr<FSlateImageBrush> Brush;
	};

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

		FSimpleDelegate OnSkip;
		TStrongObjectPtr<UTexture2D> Artwork;
		TUniquePtr<FSlateImageBrush> ArtworkBrush;
		bool bCompleted = false;
	};

	/** Dimmed backdrop: a tap or click outside the panel closes the dialog. */
	class SWS2TapToDismiss : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2TapToDismiss) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
			SLATE_EVENT(FSimpleDelegate, OnDismiss)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			OnDismiss = InArgs._OnDismiss;
			ChildSlot[ InArgs._Content.Widget ];
		}

		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event) override
		{
			if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
			{
				const FSimpleDelegate Callback = OnDismiss;
				Callback.ExecuteIfBound();
				return FReply::Handled();
			}
			return FReply::Unhandled();
		}

		virtual FReply OnTouchStarted(const FGeometry&, const FPointerEvent&) override
		{
			const FSimpleDelegate Callback = OnDismiss;
			Callback.ExecuteIfBound();
			return FReply::Handled();
		}

	private:
		FSimpleDelegate OnDismiss;
	};

	/** Closes the startup welcome dialog after a fixed time so it can never block the title. */
	class SWS2WhatsNewAutoClose : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2WhatsNewAutoClose) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
			SLATE_EVENT(FSimpleDelegate, OnDismiss)
			SLATE_ARGUMENT(TSharedPtr<bool>, AutoCloseFlag)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			OnDismiss = InArgs._OnDismiss;
			AutoCloseFlag = InArgs._AutoCloseFlag;
			StartedAt = FPlatformTime::Seconds();
			ChildSlot[ InArgs._Content.Widget ];
			RegisterActiveTimer(0.25f, FWidgetActiveTimerDelegate::CreateSP(this, &SWS2WhatsNewAutoClose::OnAutoCloseTick));
		}

		EActiveTimerReturnType OnAutoCloseTick(double CurrentTime, float DeltaTime)
		{
			if (AutoCloseFlag.IsValid() && *AutoCloseFlag
				&& WS2WhatsNew::ShouldAutoClose(true, FPlatformTime::Seconds() - StartedAt))
			{
				const FSimpleDelegate Callback = OnDismiss;
				Callback.ExecuteIfBound();
				return EActiveTimerReturnType::Stop;
			}
			return EActiveTimerReturnType::Continue;
		}

	private:
		FSimpleDelegate OnDismiss;
		TSharedPtr<bool> AutoCloseFlag;
		double StartedAt = 0.0;
	};

	class SWS2BackNavigation : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2BackNavigation) : _CloseOnPauseKey(false) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
			SLATE_EVENT(FSimpleDelegate, OnBack)
			SLATE_ARGUMENT(TFunction<bool()>, OnBackIntercept)
			SLATE_ARGUMENT(bool, CloseOnPauseKey)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			OnBack = InArgs._OnBack;
			OnBackIntercept = InArgs._OnBackIntercept;
			bCloseOnPauseKey = InArgs._CloseOnPauseKey;
			ChildSlot[ InArgs._Content.Widget ];
		}

		virtual FReply OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
		{
			if (bCloseOnPauseKey && Event.GetKey() == WS2Settings::Key(WS2Settings::EBinding::Pause))
			{
				// A held key can repeat after it opened the pause screen.
				// Consume repeats without closing it again.
				if (!Event.IsRepeat())
				{
					const FSimpleDelegate Callback = OnBack;
					Callback.ExecuteIfBound();
				}
				return FReply::Handled();
			}
			return SCompoundWidget::OnPreviewKeyDown(Geometry, Event);
		}

		virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
		{
			const FKey Key = Event.GetKey();
			if (Key == EKeys::Escape || Key == EKeys::Android_Back || Key == EKeys::Gamepad_FaceButton_Right
				|| (bCloseOnPauseKey && Key == WS2Settings::Key(WS2Settings::EBinding::Pause)))
			{
				if (OnBackIntercept && OnBackIntercept())
				{
					return FReply::Handled();
				}
				const FSimpleDelegate Callback = OnBack;
				Callback.ExecuteIfBound();
				return FReply::Handled();
			}
			return SCompoundWidget::OnKeyDown(Geometry, Event);
		}

			private:
		FSimpleDelegate OnBack;
		TFunction<bool()> OnBackIntercept;
		bool bCloseOnPauseKey = false;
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

static WS2TitleMenu::FScreen MakeTitlePage(const FText& Heading, const TSharedRef<SWidget>& Content, FSimpleDelegate OnBack, bool bShowScrollControls = false, const TSharedPtr<SWidget>& Overlay = nullptr, TFunction<bool()> OnBackIntercept = nullptr);

WS2TitleMenu::FScreen WS2TitleMenu::MakeTitle(const FTitleActions& Actions)
{
	const bool bTouch = TitleUsesTouchLayout();
	// The first screen answers "allein oder mit Freunden?" without a detour.
	const TSharedRef<SButton> Solo = ActionButton(TEXT("EINZELSPIELER"), Actions.OnSolo, true, Actions.OnSolo.IsBound(), {});
	const TSharedRef<SButton> Endless = ActionButton(TEXT("ENDLOSMODUS"), Actions.OnEndless,
		false, Actions.OnEndless.IsBound(), {});
	const TSharedRef<SButton> Daily = ActionButton(TEXT("TÄGLICH"), Actions.OnDaily,
		false, Actions.OnDaily.IsBound(), {});
	const TSharedRef<SButton> Multiplayer = ActionButton(TEXT("MEHRSPIELER · ONLINE / LAN"), Actions.OnMultiplayer,
		false, Actions.OnMultiplayer.IsBound(), {});
	const TSharedRef<SButton> Brandmauer = ActionButton(TEXT("Brandmauer"), Actions.OnBrandmauer, false, true, {});
	const TSharedRef<SButton> Fusion = ActionButton(TEXT("Waffenfusion"), Actions.OnToggleWeaponFusion,
		false, Actions.OnToggleWeaponFusion.IsBound(), Actions.WeaponFusionLabel);
	const TSharedRef<SButton> Load = ActionButton(TEXT("Laden"), Actions.OnLoad, false, Actions.CanLoad, {});
	const TSharedRef<SButton> Options = ActionButton(TEXT("Optionen"), Actions.OnOptions, false, true, {});
	const TSharedRef<SButton> Controls = ActionButton(TEXT("Steuerung"), Actions.OnControls,
		false, Actions.OnControls.IsBound(), {});
	const TSharedRef<SButton> Exit = ActionButton(TEXT("Beenden"), Actions.OnExit, false, true, {});
	const TSharedRef<SButton> CheckUpdates = ActionButton(TEXT("Nach Update suchen"), Actions.OnCheckUpdates,
		false, Actions.OnCheckUpdates.IsBound(), {});
	const TSharedRef<SButton> Credits = TextLink(TEXT("MITWIRKENDE"), Actions.OnCredits);
	const bool bWhatsNewDialog = WS2WhatsNew::TitleButtonOpensDialog(Actions.WhatsNewVersion);
	const TSharedRef<bool> bShowWhatsNew = MakeShared<bool>(Actions.bShowWhatsNew && bWhatsNewDialog);
	const TSharedRef<bool> bWhatsNewAutoClose = MakeShared<bool>(Actions.bShowWhatsNew && bWhatsNewDialog);
	const FSimpleDelegate DismissWhatsNew = FSimpleDelegate::CreateLambda([bShowWhatsNew, Solo, OnDismiss = Actions.OnDismissWhatsNew]()
	{
		if (!*bShowWhatsNew)
		{
			return;
		}
		*bShowWhatsNew = false;
		OnDismiss.ExecuteIfBound();
		FSlateApplication::Get().SetKeyboardFocus(Solo);
	});
	const TSharedRef<SButton> WhatsNewOk = ActionButton(TEXT("Schließen"), DismissWhatsNew, true);
	const TSharedRef<SVerticalBox> WhatsNewLinesBox = SNew(SVerticalBox);
	for (const FString& Line : Actions.WhatsNewLines)
	{
		WhatsNewLinesBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("• ") + Line)).AutoWrapText(true)
			.Justification(ETextJustify::Center)
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 26.f : 19.f, false); })
			.ColorAndOpacity(TitleText)
		];
	}
	const TSharedRef<SWidget> WhatsNewModal = SNew(SWS2WhatsNewAutoClose)
		.OnDismiss(DismissWhatsNew)
		.AutoCloseFlag(bWhatsNewAutoClose)
		[
			SNew(SWS2BackNavigation).OnBack(DismissWhatsNew)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SWS2TapToDismiss).OnDismiss(DismissWhatsNew)
					[
						SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
						.BorderBackgroundColor(FLinearColor(0.002f, 0.010f, 0.022f, 0.82f)).Padding(0.f)
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SBox)
					.WidthOverride(TAttribute<FOptionalSize>::CreateLambda([bTouch]()
					{
						const FVector2D View = TitleViewportSize();
						return FOptionalSize(FMath::Clamp(View.X - 48.0, 260.0, bTouch ? 900.0 : 640.0));
					}))
					[
						SNew(SBorder).BorderImage(TitlePanelBrush())
						.Padding(bTouch ? FMargin(24.f) : FMargin(30.f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 12.f)
							[
								SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Was ist neu in %s"), *Actions.WhatsNewVersion)))
								.Justification(ETextJustify::Center)
								.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 34.f : 30.f); })
								.ColorAndOpacity(TitleAccent)
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(SBox)
								.HeightOverride(TAttribute<FOptionalSize>::CreateLambda([bTouch]()
								{
									const FVector2D View = TitleViewportSize();
									const double Reserve = bTouch ? 300.0 : 250.0;
									return FOptionalSize(FMath::Clamp(View.Y - Reserve, 40.0, bTouch ? 320.0 : 260.0));
								}))
								[
									SNew(SScrollBox)
									.ScrollBarVisibility(EVisibility::Visible)
									.EnableTouchScrolling(true)
									+ SScrollBox::Slot().Padding(0.f, 0.f, 8.f, 0.f)
									[ WhatsNewLinesBox ]
								]
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 0.f)
							[
								SNew(SBox).MinDesiredWidth(bTouch ? 320.f : 200.f)[ ButtonRow(WhatsNewOk) ]
							]
						]
					]
				]
			]
		];
	const TSharedRef<bool> bShowReleaseNotes = MakeShared<bool>(false);
	const TAttribute<FText> ReleaseNotes = Actions.ReleaseNotes;
	const FSimpleDelegate CloseNotes = FSimpleDelegate::CreateLambda([bShowReleaseNotes, Solo]
	{
		*bShowReleaseNotes = false;
		FSlateApplication::Get().SetKeyboardFocus(Solo);
	});
	TSharedRef<SVerticalBox> NotesContent = SNew(SVerticalBox);
	if (const WS2WhatsNew::FReleaseInfo* Info = WS2WhatsNew::FindReleaseInfo(Actions.WhatsNewVersion))
	{
		const auto InfoHeading = [bTouch](const TCHAR* Text) -> TSharedRef<SWidget>
		{
			return SNew(STextBlock).Text(FText::FromString(Text)).Justification(ETextJustify::Center)
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::DisplayFont(bTouch ? 38.f : 26.f, false); })
				.ColorAndOpacity(TitleAccent);
		};
		const auto InfoBody = [bTouch](const FString& Text, bool bMuted) -> TSharedRef<SWidget>
		{
			return SNew(STextBlock).Text(FText::FromString(Text)).AutoWrapText(true).Justification(ETextJustify::Center)
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 17.f, false); })
				.ColorAndOpacity(bMuted ? TitleMuted : TitleText);
		};
		const auto InfoBullet = [bTouch](const FString& Text) -> TSharedRef<SWidget>
		{
			return SNew(STextBlock).Text(FText::FromString(TEXT("• ") + Text)).AutoWrapText(true).Justification(ETextJustify::Center)
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 26.f : 17.f, false); })
				.ColorAndOpacity(TitleText);
		};
		const auto ShotCaption = [bTouch](const TCHAR* Text) -> TSharedRef<SWidget>
		{
			return SNew(STextBlock).Text(FText::FromString(Text)).AutoWrapText(true).Justification(ETextJustify::Center)
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 14.f, false); })
				.ColorAndOpacity(TitleMuted);
		};
		NotesContent->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 6.f)
		[
			SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Version %s · %s"), *Info->Version, *Info->Date)))
			.Justification(ETextJustify::Center)
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 25.f : 16.f, true, false); })
			.ColorAndOpacity(TitleText)
		];
		NotesContent->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 16.f)
		[ InfoBody(Info->Tagline, true) ];
		NotesContent->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 4.f)
		[ InfoHeading(TEXT("JASMIN & HENRY")) ];
		NotesContent->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 12.f)
		[ InfoBody(Info->FeatureRole, true) ];
		const float ShotHeight = bTouch ? 300.f : 236.f;
		NotesContent->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 16.f)
		[
			SNew(SBox).MaxDesiredWidth(bTouch ? 1240.f : 760.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ SNew(SWS2GuideScreenshot).FileName(TEXT("jasmin_henry.jpg")).Height(ShotHeight) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
					[ ShotCaption(TEXT("Heldenvorschau: Jasmin & Henry")) ]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(8.f, 0.f, 0.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ SNew(SWS2GuideScreenshot).FileName(TEXT("henry_einsatz.jpg")).Height(ShotHeight) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
					[ ShotCaption(TEXT("Im Einsatz: Henry sucht sich sein Ziel")) ]
				]
			]
		];
		NotesContent->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 8.f)
		[ InfoHeading(TEXT("SO FUNKTIONIERT SIE")) ];
		for (const FString& Line : Info->HowItWorks)
		{
			NotesContent->AddSlot().AutoHeight().Padding(10.f, 0.f, 10.f, 8.f)[ InfoBullet(Line) ];
		}
		NotesContent->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f, 0.f, 8.f)
		[ InfoHeading(TEXT("TECHNIKEN")) ];
		for (const FString& Line : Info->Techniques)
		{
			NotesContent->AddSlot().AutoHeight().Padding(10.f, 0.f, 10.f, 8.f)[ InfoBullet(Line) ];
		}
		NotesContent->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f, 0.f, 8.f)
		[ InfoHeading(TEXT("WEITERE NEUIGKEITEN")) ];
		for (const FString& Line : Info->OtherNews)
		{
			NotesContent->AddSlot().AutoHeight().Padding(10.f, 0.f, 10.f, 8.f)[ InfoBullet(Line) ];
		}
	}
	else
	{
		NotesContent->AddSlot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(ReleaseNotes).AutoWrapText(true).Justification(ETextJustify::Center)
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 18.f, false); })
			.ColorAndOpacity(TitleText)
		];
	}
	const FScreen NotesPage = MakeTitlePage(FText::FromString(TEXT("Was ist neu")), NotesContent, CloseNotes, true);
	const TSharedRef<SButton> WhatsNew = ActionButton(TEXT("Was ist neu"), FSimpleDelegate::CreateLambda(
		[bWhatsNewDialog, bShowWhatsNew, bWhatsNewAutoClose, OkFocus = WhatsNewOk, bShowReleaseNotes, NotesFocus = NotesPage.InitialFocus]()
		{
			UE_LOG(LogTemp, Display, TEXT("WS2 UITEST WHATSNEW open dialog=%d"), bWhatsNewDialog ? 1 : 0);
			if (bWhatsNewDialog)
			{
				*bWhatsNewAutoClose = false;
				*bShowWhatsNew = true;
				FSlateApplication::Get().SetKeyboardFocus(OkFocus);
			}
			else
			{
				*bShowReleaseNotes = true;
				FSlateApplication::Get().SetKeyboardFocus(NotesFocus);
			}
		}));
	const TSharedRef<bool> bShowGuide = MakeShared<bool>(false);
	const FSimpleDelegate CloseGuide = FSimpleDelegate::CreateLambda([bShowGuide, Solo]
	{
		*bShowGuide = false;
		FSlateApplication::Get().SetKeyboardFocus(Solo);
	});
	const FScreen GuidePage = MakeTitlePage(FText::FromString(TEXT("Wie spiele ich?")),
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[ SNew(SWS2GuideScreenshot).FileName(TEXT("kampf.jpg")) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("KAMPF IM KURPARK  ·  Deine Figur ist von Gegnern umgeben. Waffen zielen automatisch. Bewege dich weiter und nutze Ausweichen, um Abstand zu gewinnen.")))
			.AutoWrapText(true).Justification(ETextJustify::Center).Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 18.f, false); }).ColorAndOpacity(TitleText)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[ SNew(SWS2GuideScreenshot).FileName(TEXT("material.jpg")) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("MATERIAL AUF DEM BODEN  ·  Das türkisfarbene Sechseck links unten ist ein Materialfund. Gehe in seine Nähe: Es fliegt zu dir und wird eingesammelt. Material brauchst du im Shop. Schmale gelbe oder grüne Linien können die Schussrichtung von Gegnern zeigen; verlasse ihre Bahn. Bossangriffe können ebenfalls Bereiche ankündigen. Nicht jeder Angriff hat eine Bodenwarnung – bleibe in Bewegung.")))
			.AutoWrapText(true).Justification(ETextJustify::Center).Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 18.f, false); }).ColorAndOpacity(TitleText)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
		SNew(STextBlock).Text(FText::FromString(TEXT(
			"WILLKOMMEN IN WIESBADEN\n\n"
			"Wähle eine Figur und bestätige sie. Jede Figur startet mit eigenen Stärken und einer Waffe. "
			"Bewege dich mit Tastatur, Controller oder dem linken Touch-Stick. Weiche Gegnern und ihren Angriffen aus.\n\n"
			"KAMPF UND WELLEN\n\n"
			"Deine Waffen greifen Gegner in Reichweite automatisch an. Nutze deine Fähigkeiten und bleibe in Bewegung, "
			"bis die Welle überstanden ist. Sammle die fallengelassenen Credits und Erfahrung ein.\n\n"
			"STUFENAUFSTIEG UND SHOP\n\n"
			"Wähle beim Stufenaufstieg eine Verbesserung. Zwischen den Wellen kannst du im Shop Credits für "
			"Waffen und Gegenstände ausgeben. Achte auf Schaden, Reichweite, Tempo und deine Verteidigung.\n\n"
			"OPTIONAL: WAFFENFUSION\n\n"
			"Schalte Waffenfusion vor dem Start im Titelmenü ein. Im Wellen-Shop unter Waffenplätze zuerst die Basis, dann eine andere Waffe wählen und bestätigen. Die Basis bestimmt den Angriff, daher zählt die Reihenfolge. Eine Fusion kann bis zu vier Ursprungswaffen enthalten und nicht zerlegt werden. Jede zusätzliche Waffe gibt 10 % Schaden; passende Effekte bleiben begrenzt.\n\n"
			"Dart + Flammer = Glutpfeile; Dart + Frost = Frostpfeile; Glutpfeile + Frost = Thermoschock-Darts. Löschwasser + Tesla = Gewitterstrahl; Schrotflinte + Frost = Eisschrot. Andere Kombinationen heißen Experiment und erhalten eine begrenzte Mischung ohne eigenes Spezialrezept. Online und im LAN bestimmt der Host den Mutator.\n\n"
			"GEMEINSAM ONLINE ODER IM LAN\n\n"
			"Alle Geräte brauchen dieselbe Spielversion. Im LAN müssen sich die Geräte erreichen. "
			"Für das Internet leitet der Gastgeber UDP 7777 am Router auf seinen PC weiter und nennt die öffentliche IP. "
			"Eine Person eröffnet die Lobby, die anderen geben die IP ein oder suchen im LAN. Wenn alle bereit sind, startet der Host. "
			"Jede Person wählt ihre eigenen Belohnungen.\n\n"
			"PAUSE UND EINSTELLUNGEN\n\n"
			"Im Pausenmenü findest du Einstellungen und den Weg zurück ins Hauptmenü. Die Steuerung "
			"und Tastenbelegung kannst du unter Optionen anpassen. Die Touch-Oberfläche zeigt die verfügbaren Aktionen.\n\n"
			"TIPP: Die erste Welle ist zum Kennenlernen da. Später wird rechtzeitiges Ausweichen wichtiger!")))
		.AutoWrapText(true).Justification(ETextJustify::Center)
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 18.f, false); })
		.ColorAndOpacity(TitleText)
		], CloseGuide, true);
	const FSimpleDelegate OpenGuide = FSimpleDelegate::CreateLambda([bShowGuide, Focus = GuidePage.InitialFocus]
	{
		*bShowGuide = true;
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST GUIDE open"));
		FSlateApplication::Get().SetKeyboardFocus(Focus);
	});
	const TSharedRef<SButton> HowToPlay = ActionButton(TEXT("Wie spiele ich?"), OpenGuide, false, true, {});
	const TSharedRef<bool> bShowShare = MakeShared<bool>(false);
	const TSharedRef<FText> ShareStatus = MakeShared<FText>();
	const FSimpleDelegate CloseShare = FSimpleDelegate::CreateLambda([bShowShare, Solo]
	{
		*bShowShare = false;
		FSlateApplication::Get().SetKeyboardFocus(Solo);
	});
	const TSharedRef<SButton> CopyShareLink = ActionButton(TEXT("Android-Link kopieren"),
		FSimpleDelegate::CreateLambda([ShareStatus]
		{
			WS2Share::CopyAndroidLink();
			*ShareStatus = FText::FromString(TEXT("Link kopiert. Du kannst ihn jetzt in eine Nachricht einfügen."));
		}));
	const TSharedRef<SVerticalBox> ShareContent = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Teile den Android-Download mit Freunden. Eine Nachricht wird erst in der gewählten App versendet.")))
			.AutoWrapText(true).Justification(ETextJustify::Center)
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 18.f, false); })
			.ColorAndOpacity(TitleText)
		];
#if PLATFORM_ANDROID
	ShareContent->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		ButtonRow(ActionButton(TEXT("Teilen über …"), FSimpleDelegate::CreateStatic(&WS2Share::OpenAndroidChooser)))
	];
#elif PLATFORM_WINDOWS
	ShareContent->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		ButtonRow(ActionButton(TEXT("Android-App herunterladen"), FSimpleDelegate::CreateStatic(&WS2Share::OpenAndroidDownload)))
	];
	ShareContent->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		ButtonRow(ActionButton(TEXT("WhatsApp öffnen"), FSimpleDelegate::CreateStatic(&WS2Share::OpenWhatsApp)))
	];
	ShareContent->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		ButtonRow(ActionButton(TEXT("Telegram öffnen"), FSimpleDelegate::CreateStatic(&WS2Share::OpenTelegram)))
	];
#endif
	ShareContent->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ ButtonRow(CopyShareLink) ];
	ShareContent->AddSlot().AutoHeight()
	[
		SNew(STextBlock).Text_Lambda([ShareStatus] { return *ShareStatus; }).AutoWrapText(true).Justification(ETextJustify::Center)
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 24.f : 16.f, false); })
		.ColorAndOpacity(TitleAccent)
	];
	const FScreen SharePage = MakeTitlePage(FText::FromString(TEXT("Spiel teilen")), ShareContent, CloseShare, true);
	const FSimpleDelegate OpenShare = FSimpleDelegate::CreateLambda([bShowShare, Focus = SharePage.InitialFocus]
	{
		*bShowShare = true;
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST SHARE open"));
		FSlateApplication::Get().SetKeyboardFocus(Focus);
	});
	const TSharedRef<SButton> Share = ActionButton(TEXT("Spiel teilen"), OpenShare, false, true, {});

	const TAttribute<FText> UpdateCheckStatus = Actions.UpdateCheckStatus;
	const TAttribute<FText> LoadStatus = Actions.LoadStatus;
	const TSharedRef<SWidget> TitleLogo = SNew(SWS2TitleLogo);
	const FVector2D TitleView = TitleViewportSize();
	const bool bCompact = TitleView.Y < 560.0;
	const float DockButtonHeight = bTouch ? (bCompact ? 64.f : 76.f) : (bCompact ? 38.f : 50.f);
	const float PlateLogoW = bTouch ? (bCompact ? 230.f : 310.f) : (bCompact ? 260.f : 450.f);
	const float PlateLogoH = bTouch ? (bCompact ? 72.f : 97.f) : (bCompact ? 81.f : 141.f);
	// The main menu sits in a dock along the bottom edge so the character
	// group in the new title artwork stays visible. Logo and studio mark move
	// to the top-left corner over the skyline.
	const auto DockButton = [DockButtonHeight](const TSharedRef<SButton>& Button) -> TSharedRef<SWidget>
	{
		return SNew(SBox).MinDesiredHeight(DockButtonHeight)[ Button ];
	};
	const auto DockRow = [&DockButton](std::initializer_list<TSharedRef<SButton>> Buttons) -> TSharedRef<SWidget>
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		int32 Index = 0;
		const int32 Count = static_cast<int32>(Buttons.size());
		for (const TSharedRef<SButton>& Button : Buttons)
		{
			const float Left = Index == 0 ? 0.f : 3.f;
			const float Right = Index + 1 == Count ? 0.f : 3.f;
			Row->AddSlot().FillWidth(1.f).Padding(Left, 0.f, Right, 0.f)[ DockButton(Button) ];
			++Index;
		}
		return Row;
	};
	const TSharedRef<SWidget> LogoPlate = SNew(SBorder).BorderImage(TitlePanelBrush())
		.Padding(FMargin(bTouch ? 12.f : 16.f, bTouch ? 7.f : 10.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SBox).WidthOverride(PlateLogoW).HeightOverride(PlateLogoH)[ TitleLogo ]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 3.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(StudioName))
					.Justification(ETextJustify::Center)
					.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 19.f : 13.f, false, false); })
					.ColorAndOpacity(TitleMuted)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
				[
					SNew(SBox).MinDesiredHeight(bTouch ? 34.f : 26.f)[ Credits ]
				]
			]
		];
	const TSharedRef<SWidget> DockContent = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.05f).Padding(0.f, 0.f, 3.f, 0.f)[ DockButton(Solo) ]
			+ SHorizontalBox::Slot().FillWidth(1.35f).Padding(3.f, 0.f, 3.f, 0.f)[ DockButton(Multiplayer) ]
			+ SHorizontalBox::Slot().FillWidth(0.75f).Padding(3.f, 0.f, 0.f, 0.f)[ DockButton(Load) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(LoadStatus)
			.Visibility_Lambda([LoadStatus]
			{
				return LoadStatus.Get(FText::GetEmpty()).IsEmpty()
					? EVisibility::Collapsed : EVisibility::HitTestInvisible;
			})
			.Font_Lambda([bTouch, bCompact] { return WS2InterfaceStyle::Font(bTouch ? (bCompact ? 17.f : 20.f) : 13.f, false); })
			.Justification(ETextJustify::Center)
			.ColorAndOpacity(TitleMuted)
			.AutoWrapText(true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
		[
			DockRow({ Endless, Daily, Brandmauer, Fusion, Options, HowToPlay, Controls })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
		[
			DockRow({ Share, WhatsNew, CheckUpdates, Exit })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
		[
			SNew(STextBlock).Text(UpdateCheckStatus)
			.Visibility_Lambda([UpdateCheckStatus]
			{
				return UpdateCheckStatus.Get(FText::GetEmpty()).IsEmpty()
					? EVisibility::Collapsed : EVisibility::HitTestInvisible;
			})
			.Font_Lambda([bTouch, bCompact] { return WS2InterfaceStyle::Font(bTouch ? (bCompact ? 17.f : 20.f) : 13.f, false); })
			.Justification(ETextJustify::Center)
			.ColorAndOpacity(TitleMuted)
			.AutoWrapText(true)
		];
	const TSharedRef<SWidget> MenuDock = SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
		.BorderBackgroundColor(TitleInk.CopyWithNewOpacity(0.86f))
		.Padding(0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
				.BorderBackgroundColor(TitleAccent.CopyWithNewOpacity(0.55f))
				.Padding(0.f)
				[ SNew(SBox).HeightOverride(2.f) ]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SSafeZone).PadTop(false).PadBottom(false)
				.Padding(FMargin(bTouch ? 14.f : 24.f, bCompact ? 5.f : (bTouch ? 7.f : 9.f), bTouch ? 14.f : 24.f, bCompact ? 5.f : (bTouch ? 6.f : 7.f)))
				[
					SNew(SBox).HAlign(HAlign_Center)
					.WidthOverride(TAttribute<FOptionalSize>::CreateLambda([bTouch]()
					{
						const FVector2D View = TitleViewportSize();
						return FOptionalSize(FMath::Clamp(View.X - (bTouch ? 28.0 : 64.0), 280.0, bTouch ? 1240.0 : 1480.0));
					}))
					[ DockContent ]
				]
			]
		];
	const TSharedRef<SWidget> Navigation = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
		[
			SNew(SSafeZone).Padding(FMargin(bTouch ? 14.f : 22.f, bCompact ? 6.f : (bTouch ? 10.f : 14.f), 0.f, 0.f))
			[ LogoPlate ]
		]
		+ SOverlay::Slot().VAlign(VAlign_Bottom)
		[ MenuDock ];
	const TSharedRef<SWidget> Menu = SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SWS2TitleBackdrop) ]
		+ SOverlay::Slot()
		[
			SNew(SBox).IsEnabled_Lambda([bShowWhatsNew, bShowReleaseNotes, bShowGuide, bShowShare] { return !*bShowWhatsNew && !*bShowReleaseNotes && !*bShowGuide && !*bShowShare; })
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1.f)[ Navigation ]
				+ SVerticalBox::Slot().AutoHeight()[ UpdateBanner(Actions) ]
				+ SVerticalBox::Slot().AutoHeight()[ VersionTicker(Actions) ]
			]
		]
#if PLATFORM_WINDOWS
		+ SOverlay::Slot()
		[
			SNew(SWS2AndroidDownloadQr)
		]
#endif
		+ SOverlay::Slot()
		[
			SNew(SBox).Visibility_Lambda([bShowReleaseNotes]
			{
				return *bShowReleaseNotes ? EVisibility::Visible : EVisibility::Collapsed;
			})
			[ NotesPage.Widget ]
		]
		+ SOverlay::Slot()
		[
			SNew(SBox).Visibility_Lambda([bShowGuide]
			{
				return *bShowGuide ? EVisibility::Visible : EVisibility::Collapsed;
			})
			[ GuidePage.Widget ]
		]
		+ SOverlay::Slot()
		[
			SNew(SBox).Visibility_Lambda([bShowShare]
			{
				return *bShowShare ? EVisibility::Visible : EVisibility::Collapsed;
			})
			[ SharePage.Widget ]
		];
	const TSharedRef<SWidget> WithWhatsNew = SNew(SOverlay)
		+ SOverlay::Slot()[ Menu ]
		+ SOverlay::Slot()
		[
			SNew(SBox).Visibility_Lambda([bShowWhatsNew]
			{
				return *bShowWhatsNew ? EVisibility::Visible : EVisibility::Collapsed;
			})
			[ WhatsNewModal ]
		];
	const TSharedRef<SWidget> InitialFocus = *bShowWhatsNew
		? StaticCastSharedRef<SWidget>(WhatsNewOk) : StaticCastSharedRef<SWidget>(Solo);
	TMap<FName, TSharedPtr<SButton>> Buttons;
	Buttons.Add(TEXT("Solo"), TSharedPtr<SButton>(Solo));
	Buttons.Add(TEXT("Endless"), TSharedPtr<SButton>(Endless));
	Buttons.Add(TEXT("Daily"), TSharedPtr<SButton>(Daily));
	Buttons.Add(TEXT("Multiplayer"), TSharedPtr<SButton>(Multiplayer));
	Buttons.Add(TEXT("Brandmauer"), TSharedPtr<SButton>(Brandmauer));
	Buttons.Add(TEXT("Fusion"), TSharedPtr<SButton>(Fusion));
	Buttons.Add(TEXT("Load"), TSharedPtr<SButton>(Load));
	Buttons.Add(TEXT("Options"), TSharedPtr<SButton>(Options));
	Buttons.Add(TEXT("HowToPlay"), TSharedPtr<SButton>(HowToPlay));
	Buttons.Add(TEXT("Share"), TSharedPtr<SButton>(Share));
	Buttons.Add(TEXT("Controls"), TSharedPtr<SButton>(Controls));
	Buttons.Add(TEXT("WhatsNew"), TSharedPtr<SButton>(WhatsNew));
	Buttons.Add(TEXT("CheckUpdates"), TSharedPtr<SButton>(CheckUpdates));
	Buttons.Add(TEXT("Exit"), TSharedPtr<SButton>(Exit));
	Buttons.Add(TEXT("Credits"), TSharedPtr<SButton>(Credits));
	return {WithWhatsNew, InitialFocus, Buttons};
}

static WS2TitleMenu::FScreen MakeTitlePage(const FText& Heading, const TSharedRef<SWidget>& Content, FSimpleDelegate OnBack, bool bShowScrollControls,
	const TSharedPtr<SWidget>& Overlay, TFunction<bool()> OnBackIntercept)
{
	const bool bTouch = TitleUsesTouchLayout();
	const TSharedRef<SButton> Back = ActionButton(TEXT("Zurück"), OnBack);
	TSharedPtr<SScrollBox> ScrollBox;
	const TSharedRef<SWidget> ScrollingContent = SAssignNew(ScrollBox, SScrollBox)
		.ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll)
		.NavigationDestination(EDescendantScrollDestination::Center)
		+ SScrollBox::Slot().Padding(0.f, 4.f, 16.f, 16.f)
		[ Content ];
	TSharedRef<SWidget> ScrollControls = SNullWidget::NullWidget;
	if (bShowScrollControls)
	{
		const float Step = bTouch ? 280.f : 200.f;
		const FSimpleDelegate ScrollUp = FSimpleDelegate::CreateLambda([ScrollBox, Step]
		{
			ScrollBox->SetScrollOffset(FMath::Max(0.f, ScrollBox->GetScrollOffset() - Step));
		});
		const FSimpleDelegate ScrollDown = FSimpleDelegate::CreateLambda([ScrollBox, Step]
		{
			ScrollBox->SetScrollOffset(ScrollBox->GetScrollOffset() + Step);
		});
		ScrollControls = SNew(SBox).MaxDesiredWidth(bTouch ? 1080.f : 600.f).HAlign(HAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)[ ButtonRow(ActionButton(TEXT("Nach oben"), ScrollUp)) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6.f, 0.f, 0.f, 0.f)[ ButtonRow(ActionButton(TEXT("Nach unten"), ScrollDown)) ]
		];
	}
	const TSharedRef<SWidget> Menu = SNew(SWS2BackNavigation).OnBack(MoveTemp(OnBack)).OnBackIntercept(MoveTemp(OnBackIntercept))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[ SNew(SWS2TitleBackdrop).Animate(false) ]
			+ SOverlay::Slot()
			[
				SNew(SSafeZone)
				.Padding(FMargin(bTouch ? 26.f : 48.f, 18.f))
				[
					SNew(SOverlay)
					+ SOverlay::Slot().HAlign(HAlign_Center)
					[
						SNew(SBox).WidthOverride(bTouch ? 1280.f : 880.f)
						[
							SNew(SBorder)
							.BorderImage(TitlePanelBrush())
							.Padding(bTouch ? FMargin(34.f, 26.f) : FMargin(28.f, 22.f))
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 8.f)
								[
									SNew(STextBlock).Text(Heading)
									.Justification(ETextJustify::Center)
									.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 56.f : 38.f); })
									.ColorAndOpacity(TitleAccent)
								]
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 14.f)
								[
									SNew(SBox).MinDesiredWidth(bTouch ? 280.f : 180.f)
									[ ButtonRow(Back) ]
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, bShowScrollControls ? 10.f : 0.f)
								[ ScrollControls ]
								+ SVerticalBox::Slot().FillHeight(1.f)
								[ ScrollingContent ]
							]
						]
					]
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				Overlay.IsValid() ? Overlay.ToSharedRef() : StaticCastSharedRef<SWidget>(SNullWidget::NullWidget)
			]
		];
	return {Menu, Back};
}

WS2TitleMenu::FScreen WS2TitleMenu::MakeOptions(const TSharedRef<SWidget>& Settings, FSimpleDelegate OnBack,
	const TSharedPtr<SWidget>& Overlay, TFunction<bool()> OnBackIntercept)
{
	return MakeTitlePage(FText::FromString(TEXT("Optionen")), Settings, MoveTemp(OnBack), false, Overlay, MoveTemp(OnBackIntercept));
}

TSharedRef<SWidget> WS2TitleMenu::MakeGamepadLayout(bool bTouch, TFunction<TSharedRef<SWidget>(int32)> BindingWidget)
{
	const float K = bTouch ? 1.18f : 1.f;
	const float CaptionSize = bTouch ? 19.f : 12.f;
	const float ChipSize = bTouch ? 23.f : 15.f;
	const auto FixedChip = [CaptionSize, ChipSize](const TCHAR* Title, const TCHAR* Sub) -> TSharedRef<SWidget>
	{
		return SNew(SBorder).BorderImage(WS2InterfaceStyle::Card()).Padding(FMargin(8.f, 6.f))
			.HAlign(HAlign_Fill).VAlign(VAlign_Fill)
			[
				SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(Title)).Justification(ETextJustify::Center)
						.Font_Lambda([ChipSize] { return WS2InterfaceStyle::Font(ChipSize); })
						.ColorAndOpacity(WS2InterfaceStyle::Muted)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(Sub)).Justification(ETextJustify::Center)
						.Font_Lambda([CaptionSize] { return WS2InterfaceStyle::Font(CaptionSize, false); })
						.ColorAndOpacity(WS2InterfaceStyle::Muted)
					]
				]
			];
	};
	const TSharedRef<SWidget> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(5.f * K, 4.f * K))
		+ SUniformGridPanel::Slot(0, 0)[ FixedChip(TEXT("LT"), TEXT("fest")) ]
		+ SUniformGridPanel::Slot(1, 0)[ BindingWidget(static_cast<int32>(WS2Settings::EBinding::PadEvade)) ]
		+ SUniformGridPanel::Slot(2, 0)[ FixedChip(TEXT("RB"), TEXT("fest")) ]
		+ SUniformGridPanel::Slot(3, 0)[ FixedChip(TEXT("RT"), TEXT("fest")) ]
		+ SUniformGridPanel::Slot(0, 1)[ FixedChip(TEXT("L-Stick"), TEXT("Bewegen")) ]
		+ SUniformGridPanel::Slot(1, 1)[ FixedChip(TEXT("Back"), TEXT("fest")) ]
		+ SUniformGridPanel::Slot(2, 1)[ FixedChip(TEXT("Start"), TEXT("Pause")) ]
		+ SUniformGridPanel::Slot(3, 1)[ FixedChip(TEXT("R-Stick"), TEXT("fest")) ]
		+ SUniformGridPanel::Slot(0, 2)[ FixedChip(TEXT("X"), TEXT("fest")) ]
		+ SUniformGridPanel::Slot(1, 2)[ BindingWidget(static_cast<int32>(WS2Settings::EBinding::PadAbility)) ]
		+ SUniformGridPanel::Slot(2, 2)[ FixedChip(TEXT("B"), TEXT("Zurück")) ]
		+ SUniformGridPanel::Slot(3, 2)[ FixedChip(TEXT("A"), TEXT("Bestätigen")) ];
	return SNew(SBorder).BorderImage(WS2InterfaceStyle::Card()).Padding(FMargin(10.f, 8.f))
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(760.f * K)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Grid ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f, 0.f, 2.f)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("Steuerkreuz · Menü")))
						.Justification(ETextJustify::Center)
						.Font_Lambda([CaptionSize] { return WS2InterfaceStyle::Font(CaptionSize, false); })
						.ColorAndOpacity(WS2InterfaceStyle::Muted)
					]
				]
			]
		];
}

WS2TitleMenu::FScreen WS2TitleMenu::MakeControls(FSimpleDelegate OnBack)
{
	const bool bTouch = TitleUsesTouchLayout();
	const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	const auto KeyChip = [bTouch](const FText& Key) -> TSharedRef<SWidget>
	{
		return SNew(SBox).WidthOverride(bTouch ? 272.f : 170.f).HeightOverride(bTouch ? 60.f : 36.f)
			[
				SNew(SBorder).BorderImage(WS2InterfaceStyle::Card())
				.HAlign(HAlign_Fill).VAlign(VAlign_Fill)
				.Padding(FMargin(8.f, 4.f))
				[
					SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(Key).Justification(ETextJustify::Center)
						.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 25.f : 16.f, true); })
						.ColorAndOpacity(TitleText)
					]
				]
			];
	};
	const auto Row = [bTouch, &KeyChip](const TCHAR* Label, WS2Settings::EBinding Binding) -> TSharedRef<SWidget>
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.5f).HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0.f, 5.f, 12.f, 5.f)
			[
				SNew(STextBlock).Text(FText::FromString(Label)).Justification(ETextJustify::Right)
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 17.f, false); })
				.ColorAndOpacity(TitleText)
			]
			+ SHorizontalBox::Slot().FillWidth(0.5f).HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(12.f, 5.f)
			[ KeyChip(WS2Settings::KeyDisplay(Binding)) ];
	};
	const auto Heading = [bTouch](const TCHAR* Label) -> TSharedRef<SWidget>
	{
		return SNew(STextBlock).Text(FText::FromString(Label)).Justification(ETextJustify::Center)
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 28.f : 19.f); })
			.ColorAndOpacity(TitleAccent);
	};
	const auto LayoutBinding = [bTouch, White](int32 BindingIndex) -> TSharedRef<SWidget>
	{
		const WS2Settings::EBinding Binding = static_cast<WS2Settings::EBinding>(BindingIndex);
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 3.f)
			[
				SNew(STextBlock).Text(FText::FromString(WS2Settings::BindingLabel(Binding)))
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 18.f : 12.f, false); })
				.ColorAndOpacity(TitleMuted)
				.Justification(ETextJustify::Center)
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill).VAlign(VAlign_Fill)
			[
				SNew(SBorder).BorderImage(White)
				.BorderBackgroundColor(FLinearColor(0.028f, 0.098f, 0.130f, 0.94f))
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				.Padding(FMargin(8.f, 4.f))
				[
					SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Center)
					[
						SNew(STextBlock).Text(WS2Settings::KeyDisplay(Binding)).Justification(ETextJustify::Center)
						.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 21.f : 15.f, true); })
						.ColorAndOpacity(TitleText)
					]
				]
			];
	};
	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);
	Body->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 6.f)[ Heading(TEXT("GAMEPAD-LAYOUT")) ];
	Body->AddSlot().AutoHeight()[ MakeGamepadLayout(bTouch, LayoutBinding) ];
	Body->AddSlot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("Graue Tasten sind fest. Leuchtende Tasten lassen sich im Buttonmapping ändern.")))
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 21.f : 14.f, false); })
		.ColorAndOpacity(TitleMuted)
		.Justification(ETextJustify::Center)
		.AutoWrapText(true)
	];
	Body->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 20.f, 0.f, 6.f)[ Heading(TEXT("TASTATUR UND MAUS")) ];
	for (int32 Index = 0; Index <= static_cast<int32>(WS2Settings::EBinding::CameraToggle); ++Index)
	{
		const WS2Settings::EBinding Binding = static_cast<WS2Settings::EBinding>(Index);
		Body->AddSlot().AutoHeight()[ Row(WS2Settings::BindingLabel(Binding), Binding) ];
	}
	Body->AddSlot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("Buttonmapping: Optionen · Buttonmapping · Tastatur, Gamepad und Touch")))
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 15.f, false); })
		.ColorAndOpacity(TitleMuted)
		.Justification(ETextJustify::Center)
		.AutoWrapText(true)
	];
	return MakeTitlePage(FText::FromString(TEXT("Steuerung")), Body, MoveTemp(OnBack));
}

WS2TitleMenu::FScreen WS2TitleMenu::MakeCredits(FSimpleDelegate OnBack)
{
	const bool bTouch = TitleUsesTouchLayout();
	const auto CreditName = [bTouch](const TCHAR* Name) -> TSharedRef<SWidget>
	{
		return SNew(STextBlock).Text(FText::FromString(Name)).Justification(ETextJustify::Center)
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 35.f : 26.f, false); })
			.ColorAndOpacity(TitleText);
	};
	return MakeTitlePage(FText::FromString(TEXT("Mitwirkende")),
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f, 0.f, 16.f)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("Betatester"))).Justification(ETextJustify::Center)
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 29.f : 21.f); })
				.ColorAndOpacity(TitleAccent)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 14.f)
		[ CreditName(TEXT("1. Marleen")) ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[ CreditName(TEXT("2. S.A.M.")) ],
		MoveTemp(OnBack));
}

WS2TitleMenu::FScreen WS2TitleMenu::MakeRunMenu(const FRunActions& Actions)
{
	const bool bTouch = TitleUsesTouchLayout();
	const TSharedRef<SButton> Resume = ActionButton(TEXT("Weiterspielen"), Actions.OnResume, true);
	const TSharedRef<SButton> Options = ActionButton(TEXT("Optionen"), Actions.OnOptions);
	const TSharedRef<SButton> Title = ActionButton(TEXT("Zum Titelmenü"), Actions.OnTitle, false, true, Actions.TitleLabel);
	const TSharedRef<SButton> Exit = ActionButton(TEXT("Spiel beenden"), Actions.OnExit);
	const TSharedRef<SWidget> Screen = SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.005f, 0.01f, 0.026f, 0.67f))
			.Padding(0.f)
		]
		+ SOverlay::Slot()
		[
			SNew(SSafeZone)
			.Padding(FMargin(20.f))
			[
				SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
											SNew(SBox).WidthOverride(bTouch ? 880.f : 440.f)
					[
						SNew(SBorder)
						.BorderImage(TitlePanelBrush())
						.Padding(bTouch ? FMargin(34.f) : FMargin(22.f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 2.f)
							[
								SNew(STextBlock)
								.Text(FText::FromString(Actions.bNetworkGame ? TEXT("Spielmenü") : TEXT("Pause")))
								.Justification(ETextJustify::Center)
								.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 54.f : 34.f); })
								.ColorAndOpacity(TitleAccent)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)
							[
								SNew(STextBlock).Text(Actions.RunMode).Justification(ETextJustify::Center)
								.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 24.f : 14.f, true, false); })
								.ColorAndOpacity(TitleText)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
							[
								SNew(STextBlock).Text(Actions.RunStatus).Justification(ETextJustify::Center)
								.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 14.f, false, false); })
								.ColorAndOpacity(TitleMuted)
								.AutoWrapText(true)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
							[
								SNew(STextBlock)
								.Visibility(Actions.bNetworkGame ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
								.Text(FText::FromString(TEXT("Deine LAN-Partie läuft weiter.")))
								.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 24.f : 16.f, false); })
								.Justification(ETextJustify::Center)
								.ColorAndOpacity(TitleMuted)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ ButtonRow(Resume) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ ButtonRow(Options) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ ButtonRow(Title) ]
							+ SVerticalBox::Slot().AutoHeight()[ ButtonRow(Exit) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
							[
								SNew(STextBlock).Text(Actions.ControlHint).Justification(ETextJustify::Center)
								.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 13.f, false, false); })
								.ColorAndOpacity(TitleMuted)
								.AutoWrapText(true)
							]
						]
					]
				]
			]
		];
	return { SNew(SWS2BackNavigation).OnBack(Actions.OnResume).CloseOnPauseKey(true)[ Screen ], Resume };
}
