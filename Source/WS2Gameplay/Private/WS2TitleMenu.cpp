#include "WS2TitleMenu.h"
#include "WS2AndroidDownloadQr.h"
#include "WS2TitleInvasionAlpha.h"
#include "WS2TitleDanceStage.h"
#include "WS2Beta2VersionTaps.h"
#include "WS2InterfaceStyle.h"
#include "WS2Settings.h"
#include "WS2Share.h"
#include "WS2WhatsNew.h"

#include "Brushes/SlateImageBrush.h"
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
	const FLinearColor TitleInk(0.012f, 0.020f, 0.034f, 1.f);
	const FLinearColor TitlePanel(0.019f, 0.056f, 0.087f, 0.97f);
	const FLinearColor TitleAccent = WS2InterfaceStyle::Accent;
	const FLinearColor TickerMatte(0.006f, 0.028f, 0.060f);
	const FLinearColor TitleText(0.91f, 0.93f, 0.91f, 1.f);
	const FLinearColor TitleMuted = WS2InterfaceStyle::Muted;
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
			SLATE_ATTRIBUTE(FText, ReleaseInfo)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			ReleaseInfo = Args._ReleaseInfo;
			SetVisibility(EVisibility::HitTestInvisible);
			SetClipping(EWidgetClipping::ClipToBoundsAlways);
#if WITH_ACCESSIBILITY
			SetAccessibleBehavior(EAccessibleBehavior::Custom, BirthdayDedication);
#endif
			RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SWS2BirthdayTicker::Animate));
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(0.0, TitleUsesTouchLayout() ? 63.0 : 46.0); }

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2D Size = Geometry.GetLocalSize();
			if (Size.X <= 1.0)
			{
				return Layer;
			}
			const FSlateFontInfo Font = WS2InterfaceStyle::Font(TitleUsesTouchLayout() ? 27.f : 19.f, true, true);
			const FText Info = ReleaseInfo.Get(FText::GetEmpty());
			const FString Caption = BirthdayDedication.ToString() + (Info.IsEmpty() ? FString() : TEXT("     ✦     ") + Info.ToString());
			const FVector2D TextSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Caption, Font);
			const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
			const double Edge = FMath::Min(48.0, Size.X * 0.08);
			const double StartX = FMath::Max(Edge, (Size.X - TextSize.X) * 0.5);
			const double Speed = FMath::Clamp(Size.X * 0.067, 55.0, 100.0);
			const double CaptionSpacing = FMath::Max(118.0, Size.X * 0.21);
			const double Repeat = TextSize.X + CaptionSpacing;
			const double Travel = FMath::Max(0.0, Elapsed - 2.2) * Speed;
			const double X = FMath::Fmod(StartX - Travel, Repeat);
			const double Y = (Size.Y - TextSize.Y) * 0.5 + 2.0;
			const FLinearColor Sea(0.010f, 0.095f, 0.132f);
			FSlateDrawElement::MakeGradient(Elements, Layer, Geometry.ToPaintGeometry(),
				{{FVector2f::ZeroVector, TickerMatte}, {FVector2f(Size.X * 0.51, 0.f), Sea},
				 {FVector2f(Size.X, 0.f), TickerMatte}}, Orient_Vertical);

			const double Shine = FMath::Fmod(Elapsed * Size.X * 0.19, Size.X * 1.36) - Size.X * 0.18;
			const double RailHalf = Size.X * 0.17;
			FSlateDrawElement::MakeGradient(Elements, Layer + 1,
				Geometry.ToPaintGeometry(FVector2D(RailHalf * 2.0, 2.5), FSlateLayoutTransform(FVector2D(Shine - RailHalf, 0.0))),
				{{FVector2f::ZeroVector, FLinearColor(0.09f, 0.50f, 0.68f, 0.f)},
				 {FVector2f(RailHalf, 0.f), FLinearColor(0.44f, 1.0f, 0.96f, 0.96f)},
				 {FVector2f(RailHalf * 2.0, 0.f), FLinearColor(0.09f, 0.50f, 0.68f, 0.f)}}, Orient_Vertical);
			for (int32 Spark = 0; Spark < 12; ++Spark)
			{
				const double At = FMath::Fmod((Spark + 1) * Size.X * 0.083 + Elapsed * (13.0 + Spark), Size.X);
				const double Above = 6.0 + FMath::Fmod(Spark * 8.7 + Elapsed * (7.5 + Spark % 3), Size.Y - 12.0);
				const float Alpha = 0.18f + 0.10f * FMath::Sin(Elapsed * 2.5 + Spark);
				const double Width = Spark % 4 == 0 ? 2.8 : 1.4;
				FSlateDrawElement::MakeBox(Elements, Layer + 1,
					Geometry.ToPaintGeometry(FVector2D(Width, Width), FSlateLayoutTransform(FVector2D(At, Above))),
					White, ESlateDrawEffect::NoPixelSnapping, FLinearColor(0.24f, 0.90f, 0.97f, Alpha));
			}

			const auto DrawCaption = [&](double At)
			{
				const float Highlight = static_cast<float>(FMath::Clamp(1.0 - FMath::Abs(At + TextSize.X * 0.5 - Shine)
					/ FMath::Max(1.0, Size.X * 0.58), 0.0, 1.0));
				const FLinearColor Tint = FMath::Lerp(FLinearColor(0.54f, 0.92f, 0.96f), FLinearColor(0.83f, 1.0f, 0.99f), Highlight);
				FSlateDrawElement::MakeText(Elements, Layer + 2,
					Geometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(FVector2D(At, Y + 2.0))),
					Caption, Font, ESlateDrawEffect::NoPixelSnapping, FLinearColor(0.002f, 0.010f, 0.034f, 0.92f));
				FSlateDrawElement::MakeText(Elements, Layer + 3,
					Geometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(FVector2D(At, Y))),
					Caption, Font, ESlateDrawEffect::NoPixelSnapping, Tint);
			};
			if (X > 0.0 && X - Repeat + TextSize.X > 0.0)
			{
				DrawCaption(X - Repeat);
			}
			for (double At = X; At < Size.X; At += Repeat)
			{
				DrawCaption(At);
			}

			const FLinearColor ClearMatte = TickerMatte.CopyWithNewOpacity(0.f);
			const FVector2D FadeSize(Edge, Size.Y);
			FSlateDrawElement::MakeGradient(Elements, Layer + 4,
				Geometry.ToPaintGeometry(FadeSize, FSlateLayoutTransform()),
				{{FVector2f::ZeroVector, TickerMatte}, {FVector2f(FadeSize), ClearMatte}}, Orient_Vertical);
			FSlateDrawElement::MakeGradient(Elements, Layer + 4,
				Geometry.ToPaintGeometry(FadeSize, FSlateLayoutTransform(FVector2D(Size.X - Edge, 0.0))),
				{{FVector2f::ZeroVector, ClearMatte}, {FVector2f(FadeSize), TickerMatte}}, Orient_Vertical);
			return Layer + 4;
		}

	private:
		EActiveTimerReturnType Animate(double, float DeltaTime)
		{
			Elapsed += DeltaTime;
			Invalidate(EInvalidateWidgetReason::Paint);
			return EActiveTimerReturnType::Continue;
		}

		TAttribute<FText> ReleaseInfo;
		double Elapsed = 0.0;
	};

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
			// Use the very same cover transform as the skyline. Place the card
			// just above Ulrike's raised palm, not over the hand or navigation.
			const FVector2D ArtSize(1536.0, 864.0);
			const double Scale = FMath::Max(View.X / ArtSize.X, View.Y / ArtSize.Y);
			const FVector2D Cover = ArtSize * Scale;
			const FVector2D ArtOrigin = (View - Cover) * FVector2D(0.5, 0.30);
			const FVector2D Palm = ArtOrigin + Cover * FVector2D(0.758, 0.420);
			const double Module = Palm.Y >= 235.0 ? 3.0 : 2.0;
			const double QrSize = Module * WS2AndroidDownloadQr::Size;
			const FVector2D Size(QrSize + 50.0, QrSize + 45.0);
			if (Palm.X < Size.X * 0.5 || Palm.X > View.X + Size.X * 0.5 || Palm.Y < Size.Y + 8.0) return Layer;
			const FVector2D Card(FMath::Clamp(Palm.X - Size.X * 0.5, 8.0, View.X - Size.X - 8.0), Palm.Y - Size.Y - 6.0);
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

	TSharedRef<SWidget> BirthdayTicker(const WS2TitleMenu::FTitleActions& Actions)
	{
		const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
		FString Version;
		GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GGameIni);
		const FText Caption = FText::FromString(FString::Printf(TEXT("Version %s%s"),
			*Version, Actions.bBeta2Unlocked ? TEXT(" · Beta 2") : TEXT("")));
		TSharedRef<SWidget> VersionLabel = SNew(STextBlock).Text(Caption)
			.Font_Lambda([] { return WS2InterfaceStyle::Font(TitleUsesTouchLayout() ? 20.f : 14.f, true, true); })
			.ColorAndOpacity(FLinearColor(0.52f, 0.88f, 0.98f));
		if (Actions.OnVersionShortcut.IsBound())
		{
			const TSharedRef<WS2Beta2::FVersionTaps> Taps = MakeShared<WS2Beta2::FVersionTaps>();
			VersionLabel = SNew(SWS2FocusButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder")))
				.ContentPadding(0.f)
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
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
			[
				SNew(SSafeZone).PadTop(false).PadBottom(false)
				[
					SNew(SBorder).BorderImage(White).BorderBackgroundColor(TickerMatte.CopyWithNewOpacity(0.93f))
					.Padding(FMargin(TitleUsesTouchLayout() ? 22.f : 16.f, 4.f, 20.f, 5.f))
					[
						VersionLabel
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder).Padding(0.f).BorderImage(White).BorderBackgroundColor(TickerMatte)
				.Visibility(EVisibility::HitTestInvisible)
				[
					SNew(SSafeZone).PadTop(false)[SNew(SWS2BirthdayTicker).ReleaseInfo(Actions.ReleaseTicker)]
				]
			];
	}


	// This texture belongs only to the main title navigation. Keep both the
	// transient texture and the button styles alive for every Slate widget that
	// refers to them; the other menus keep their existing interface style.
	struct FTitleButtonSurfaces
	{
		TStrongObjectPtr<UTexture2D> Texture;
		FButtonStyle Primary;
		FButtonStyle Secondary;

		FTitleButtonSurfaces()
		{
			const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/UI/Meshy_Title_Button.png"));
			if (FPaths::FileExists(Path))
			{
				Texture.Reset(FImageUtils::ImportFileAsTexture2D(Path));
			}
			if (!Texture.IsValid())
			{
				UE_LOG(LogTemp, Display, TEXT("WS2 TITLE BUTTON fallback=rounded"));
				return;
			}
			UE_LOG(LogTemp, Display, TEXT("WS2 TITLE BUTTON source=meshy size=%dx%d mode=image"),
				Texture->GetSizeX(), Texture->GetSizeY());

			// Scale the complete artwork so the modelled frame remains visible.
			const auto Surface = [this](const FLinearColor& Tint)
			{
				return FSlateImageBrush(Texture.Get(), FVector2D(240.f, 72.f), FSlateColor(Tint));
			};
			const auto MakeStyle = [&Surface](bool bPrimary)
			{
				FButtonStyle Style = WS2InterfaceStyle::Button(bPrimary);
				Style.SetNormal(Surface(bPrimary ? FLinearColor(1.f, 1.f, 1.f) : FLinearColor(0.78f, 0.88f, 0.90f)))
					.SetHovered(Surface(FLinearColor(1.15f, 1.15f, 1.15f)))
					.SetPressed(Surface(FLinearColor(0.65f, 0.80f, 0.82f)))
					.SetDisabled(Surface(FLinearColor(0.35f, 0.42f, 0.44f)))
					.SetNormalForeground(TitleText).SetHoveredForeground(FLinearColor::White)
					.SetPressedForeground(TitleText).SetDisabledForeground(TitleMuted);
				return Style;
			};
			Primary = MakeStyle(true);
			Secondary = MakeStyle(false);
		}
	};

	FTitleButtonSurfaces& TitleButtonSurfaces()
	{
		static FTitleButtonSurfaces Surfaces;
		return Surfaces;
	}

	TSharedRef<SButton> ActionButton(const TCHAR* Label, const FSimpleDelegate& OnActivate, bool bPrimary = false,
		const TAttribute<bool>& Enabled = TAttribute<bool>(true), const TAttribute<FText>& LabelOverride = {},
		bool bTitleSurface = false)
	{
		const TAttribute<FText> Caption = LabelOverride.IsSet() ? LabelOverride : TAttribute<FText>(FText::FromString(Label));
		FTitleButtonSurfaces* Surfaces = bTitleSurface ? &TitleButtonSurfaces() : nullptr;
		const bool bHasTitleSurface = Surfaces && Surfaces->Texture.IsValid();
		const FButtonStyle& Style = bHasTitleSurface
			? (bPrimary ? Surfaces->Primary : Surfaces->Secondary) : WS2InterfaceStyle::Button(bPrimary);
		return SNew(SWS2FocusButton)
			.ButtonStyle(&Style)
			.IsEnabled(Enabled)
			.IsFocusable(true)
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Center)
			.ContentPadding(FMargin(bHasTitleSurface ? 72.f : (TitleUsesTouchLayout() ? 30.f : 17.f), 0.f))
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
				.HAlign(HAlign_Left).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(Caption)
					.Font_Lambda([bPrimary, bHasTitleSurface] { return WS2InterfaceStyle::Font(TitleUsesTouchLayout() ? 36.f : 22.f, true, bHasTitleSurface || !bPrimary); })
					.ShadowOffset(bPrimary && !bHasTitleSurface ? FVector2D::ZeroVector : FVector2D(0.0, 2.0))
					.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.68f))
					.ColorAndOpacity(bPrimary && !bHasTitleSurface ? TitleInk : TitleText)
				]
			];
	}

	TSharedRef<SWidget> ButtonRow(const TSharedRef<SButton>& Button)
	{
		return SNew(SBox).MinDesiredHeight(TitleUsesTouchLayout() ? 124.f : 58.f)[ Button ];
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
			const FString DataPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"));
			FString ImagePath = FPaths::Combine(DataPath, TEXT("BirthdaySkyline_Marleen.png"));
			if (!FPaths::FileExists(ImagePath))
			{
				ImagePath = FPaths::Combine(DataPath, TEXT("BirthdaySkyline.jpg"));
			}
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
				const FString CloudPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("InvasionCloud.png"));
				CloudTexture.Reset(FImageUtils::ImportFileAsTexture2D(CloudPath));
				if (CloudTexture.IsValid())
				{
					CloudBrush = MakeUnique<FSlateImageBrush>(CloudTexture.Get(), FVector2D(512.0, 256.0));
				}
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
						FLinearColor(1.f, .72f, .32f), 2.5f);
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
					FLinearColor(1.f, .72f, .32f, .82f), 2.0f);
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
				const FVector2D Offset = (Size - CoverSize) * FVector2D(0.5, 0.30);
				FSlateDrawElement::MakeBox(Elements, Layer + 3,
					Geometry.ToPaintGeometry(CoverSize, FSlateLayoutTransform(Offset)),
					BackdropBrush.Get(), ESlateDrawEffect::None, FLinearColor(0.89f, 0.89f, 0.94f));
			}

			if (bAnimate)
			{
				const FVector2D ArtSize = BackdropBrush ? FVector2D(BackdropBrush->GetImageSize()) : Size;
				const double Fit = FMath::Max(Size.X / ArtSize.X, Size.Y / ArtSize.Y);
				const FVector2D Cover = ArtSize * Fit;
				const FVector2D Origin = (Size - Cover) * FVector2D(0.5, 0.30);
				const auto Locate = [&](double X, double Y)
				{
					return (Origin + Cover * FVector2D(X, Y)) / Size;
				};
				if (CloudBrush)
				{
					for (int32 Index = 0; Index < 4; ++Index)
					{
						const double Drift = FMath::Fmod(Elapsed * (0.008 + 0.002 * Index) + Index * 0.34, 1.62) - 0.38;
						const double Width = 0.36 + Index * 0.026;
						const FVector2D Span = Cover * FVector2D(Width, Width * 0.58);
						const FVector2D Position = Origin + Cover * FVector2D(Drift, -0.07 + Index * 0.039);
						const float Glow = 0.10f + 0.065f * FMath::Square(FMath::Sin(Elapsed * 0.71 + Index));
						const FLinearColor Tint = Index % 2 == 0 ? FLinearColor(0.22f, 0.41f, 0.66f, Glow)
							: FLinearColor(0.61f, 0.30f, 0.66f, Glow);
						FSlateDrawElement::MakeBox(Elements, Layer + 4,
							Geometry.ToPaintGeometry(Span, FSlateLayoutTransform(Position)),
							CloudBrush.Get(), ESlateDrawEffect::NoPixelSnapping, Tint);
					}
				}
				// Wind-blown sparks add movement even between the UFO salvos.
				for (int32 Spark = 0; Spark < 12; ++Spark)
				{
					const double Travel = FMath::Fmod(Elapsed * (0.025 + 0.003 * (Spark % 3)) + Spark * 0.137, 1.0);
					const double X = 0.35 + Travel * 0.60;
					const double Y = 0.08 + 0.035 * (Spark % 7) + 0.010 * FMath::Sin(Elapsed * 1.8 + Spark);
					const float Glow = 0.32f + 0.22f * FMath::Sin(Elapsed * 2.4 + Spark);
					Line({Locate(X, Y), Locate(X - 0.007, Y - 0.003)}, FLinearColor(1.f, .55f, .22f, Glow), 1.6f, 5);
				}
				// The matching 3D stage owns the shot timing, beam muzzle and
				// city impact. Avoid a second, independently timed 2D laser pass.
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
		TStrongObjectPtr<UTexture2D> CloudTexture;
		TUniquePtr<FSlateImageBrush> CloudBrush;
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
		SLATE_BEGIN_ARGS(SWS2GuideScreenshot) {}
			SLATE_ARGUMENT(FString, FileName)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("Guide"), Args._FileName);
			Texture.Reset(FImageUtils::ImportFileAsTexture2D(Path));
			if (Texture.IsValid())
			{
				Brush = MakeUnique<FSlateImageBrush>(Texture.Get(), FVector2D(Texture->GetSizeX(), Texture->GetSizeY()));
				ChildSlot
				[
					SNew(SBox).HeightOverride(TitleUsesTouchLayout() ? 260.f : 220.f)
					[
						SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
						[ SNew(SImage).Image(Brush.Get()).Visibility(EVisibility::HitTestInvisible) ]
					]
				];
			}
			else
			{
				ChildSlot [ SNew(STextBlock).Text(FText::FromString(TEXT("Spielbild nicht verfügbar"))).ColorAndOpacity(TitleMuted) ];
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

	class SWS2BackNavigation : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2BackNavigation) : _CloseOnPauseKey(false) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
			SLATE_EVENT(FSimpleDelegate, OnBack)
			SLATE_ARGUMENT(bool, CloseOnPauseKey)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			OnBack = InArgs._OnBack;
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
				const FSimpleDelegate Callback = OnBack;
				Callback.ExecuteIfBound();
				return FReply::Handled();
			}
			return SCompoundWidget::OnKeyDown(Geometry, Event);
		}

	private:
		FSimpleDelegate OnBack;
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

static WS2TitleMenu::FScreen MakeTitlePage(const FText& Heading, const TSharedRef<SWidget>& Content, FSimpleDelegate OnBack, bool bShowScrollControls = false);

WS2TitleMenu::FScreen WS2TitleMenu::MakeTitle(const FTitleActions& Actions)
{
	const bool bTouch = TitleUsesTouchLayout();
	// The first screen answers "allein oder mit Freunden?" without a detour.
	const TSharedRef<SButton> Solo = ActionButton(TEXT("EINZELSPIELER"), Actions.OnSolo, true, Actions.OnSolo.IsBound(), {}, !bTouch);
	const TSharedRef<SButton> Multiplayer = ActionButton(TEXT("MEHRSPIELER · ONLINE / LAN"), Actions.OnMultiplayer,
		false, Actions.OnMultiplayer.IsBound(), {}, !bTouch);
	const TSharedRef<SButton> Brandmauer = ActionButton(TEXT("Brandmauer"), Actions.OnBrandmauer, false, true, {}, !bTouch);
	const TSharedRef<SButton> Fusion = ActionButton(TEXT("Waffenfusion"), Actions.OnToggleWeaponFusion,
		false, Actions.OnToggleWeaponFusion.IsBound(), Actions.WeaponFusionLabel, true);
	const TSharedRef<SButton> Load = ActionButton(TEXT("Laden"), Actions.OnLoad, false, Actions.CanLoad, {}, true);
	const TSharedRef<SButton> Options = ActionButton(TEXT("Optionen"), Actions.OnOptions, false, true, {}, true);
	const TSharedRef<SButton> Controls = ActionButton(TEXT("Steuerung"), Actions.OnControls,
		false, Actions.OnControls.IsBound(), {}, true);
	const TSharedRef<SButton> Exit = ActionButton(TEXT("Beenden"), Actions.OnExit, false, true, {}, true);
	const TSharedRef<SButton> Credits = ActionButton(TEXT("Mitwirkende"), Actions.OnCredits);
	const bool bWhatsNewDialog = WS2WhatsNew::TitleButtonOpensDialog(Actions.WhatsNewVersion);
	const TSharedRef<bool> bShowWhatsNew = MakeShared<bool>(Actions.bShowWhatsNew && bWhatsNewDialog);
	const FSimpleDelegate DismissWhatsNew = FSimpleDelegate::CreateLambda([bShowWhatsNew, Solo, OnDismiss = Actions.OnDismissWhatsNew]()
	{
		*bShowWhatsNew = false;
		OnDismiss.ExecuteIfBound();
		FSlateApplication::Get().SetKeyboardFocus(Solo);
	});
	const TSharedRef<SButton> WhatsNewOk = ActionButton(TEXT("OK"), DismissWhatsNew, true);
	const TSharedRef<SVerticalBox> WhatsNewLinesBox = SNew(SVerticalBox);
	for (const FString& Line : Actions.WhatsNewLines)
	{
		WhatsNewLinesBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("• ") + Line)).AutoWrapText(true)
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 28.f : 19.f, false); })
			.ColorAndOpacity(TitleText)
		];
	}
	const TSharedRef<SWidget> WhatsNewModal = SNew(SWS2BackNavigation).OnBack(DismissWhatsNew)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
			.BorderBackgroundColor(FLinearColor(0.002f, 0.010f, 0.022f, 0.82f)).Padding(0.f)
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(bTouch ? 900.f : 600.f)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
				.BorderBackgroundColor(TitlePanel)
				.Padding(bTouch ? FMargin(30.f) : FMargin(26.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
					[
						SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Was ist neu in %s"), *Actions.WhatsNewVersion)))
						.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 40.f : 30.f); })
						.ColorAndOpacity(TitleAccent)
					]
					+ SVerticalBox::Slot().AutoHeight()[ WhatsNewLinesBox ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f)
					[
						SNew(SBox).MinDesiredWidth(bTouch ? 260.f : 180.f)[ ButtonRow(WhatsNewOk) ]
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
	const FScreen NotesPage = MakeTitlePage(FText::FromString(TEXT("Was ist neu")),
		SNew(STextBlock).Text(ReleaseNotes).AutoWrapText(true)
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 18.f, false); })
		.ColorAndOpacity(TitleText), CloseNotes, true);
	const TSharedRef<SButton> WhatsNew = ActionButton(TEXT("Was ist neu"), FSimpleDelegate::CreateLambda(
		[bWhatsNewDialog, bShowWhatsNew, OkFocus = WhatsNewOk, bShowReleaseNotes, NotesFocus = NotesPage.InitialFocus]()
		{
			if (bWhatsNewDialog)
			{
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
			.AutoWrapText(true).Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 18.f, false); }).ColorAndOpacity(TitleText)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[ SNew(SWS2GuideScreenshot).FileName(TEXT("material.jpg")) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("MATERIAL AUF DEM BODEN  ·  Das türkisfarbene Sechseck links unten ist ein Materialfund. Gehe in seine Nähe: Es fliegt zu dir und wird eingesammelt. Material brauchst du im Shop. Schmale gelbe oder grüne Linien können die Schussrichtung von Gegnern zeigen; verlasse ihre Bahn. Bossangriffe können ebenfalls Bereiche ankündigen. Nicht jeder Angriff hat eine Bodenwarnung – bleibe in Bewegung.")))
			.AutoWrapText(true).Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 18.f, false); }).ColorAndOpacity(TitleText)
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
		.AutoWrapText(true)
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 18.f, false); })
		.ColorAndOpacity(TitleText)
		], CloseGuide, true);
	const FSimpleDelegate OpenGuide = FSimpleDelegate::CreateLambda([bShowGuide, Focus = GuidePage.InitialFocus]
	{
		*bShowGuide = true;
		FSlateApplication::Get().SetKeyboardFocus(Focus);
	});
	const TSharedRef<SButton> HowToPlay = ActionButton(TEXT("Wie spiele ich?"), OpenGuide);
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
			.AutoWrapText(true)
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
		SNew(STextBlock).Text_Lambda([ShareStatus] { return *ShareStatus; }).AutoWrapText(true)
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 24.f : 16.f, false); })
		.ColorAndOpacity(TitleAccent)
	];
	const FScreen SharePage = MakeTitlePage(FText::FromString(TEXT("Spiel teilen")), ShareContent, CloseShare, true);
	const FSimpleDelegate OpenShare = FSimpleDelegate::CreateLambda([bShowShare, Focus = SharePage.InitialFocus]
	{
		*bShowShare = true;
		FSlateApplication::Get().SetKeyboardFocus(Focus);
	});
	const TSharedRef<SButton> Share = ActionButton(TEXT("Spiel teilen"), OpenShare);

	const TAttribute<FText> UpdateCheckStatus = Actions.UpdateCheckStatus;
	const TAttribute<FText> LoadStatus = Actions.LoadStatus;
	TSharedRef<SWidget> StartModes = bTouch
		? StaticCastSharedRef<SWidget>(SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)[ButtonRow(Solo)]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(8.f, 0.f, 0.f, 0.f)[ButtonRow(Multiplayer)]
			]
			+ SVerticalBox::Slot().AutoHeight()[ButtonRow(Brandmauer)])
		: StaticCastSharedRef<SWidget>(SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)[ButtonRow(Solo)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)[ButtonRow(Multiplayer)]
		+ SVerticalBox::Slot().AutoHeight()[ButtonRow(Brandmauer)]);
	const TSharedRef<STextBlock> CityHeading = SNew(STextBlock)
		.Text(FText::FromString(TEXT("WIESBADEN"))).ShadowOffset(FVector2D(1.0, 3.0))
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 64.f : 50.f); })
		.ColorAndOpacity(TitleText);
	const TSharedRef<STextBlock> GameHeading = SNew(STextBlock)
		.Text(FText::FromString(TEXT("SURVIVORS 2"))).ShadowOffset(FVector2D(1.0, 3.0))
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 56.f : 44.f); })
		.ColorAndOpacity(TitleAccent);
	TSharedRef<SWidget> CityHeadingSlot = CityHeading;
	TSharedRef<SWidget> GameHeadingSlot = GameHeading;
	if (!bTouch)
	{
		// Large text must fit the fixed-width desktop navigation without
		// shrinking the buttons or changing the existing mobile layout.
		CityHeadingSlot = SNew(SScaleBox).HAlign(HAlign_Left).VAlign(VAlign_Center)
			.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)[ CityHeading ];
		GameHeadingSlot = SNew(SScaleBox).HAlign(HAlign_Left).VAlign(VAlign_Center)
			.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)[ GameHeading ];
	}

	const TSharedRef<SWidget> Navigation = SNew(SSafeZone)
			.Padding(FMargin(bTouch ? 24.f : 44.f, 19.f))
			.PadBottom(false)
			[
				SNew(SScrollBox)
				.ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll)
				.NavigationDestination(EDescendantScrollDestination::Center)
				+ SScrollBox::Slot()
				[
				SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
				.HAlign(HAlign_Left).VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(bTouch ? 744.f : 420.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							CityHeadingSlot
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
						[
							GameHeadingSlot
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 0.f, 0.f, 16.f)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("GEBURTSTAGSEDITION")))
							.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 26.f : 16.f); })
							.ShadowOffset(FVector2D(0.0, 2.0))
							.ColorAndOpacity(FLinearColor(.45f, .91f, .99f))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
						[ StartModes ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
						[ ButtonRow(Fusion) ]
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
							.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 14.f, false); })
							.ColorAndOpacity(TitleMuted)
							.WrapTextAt(bTouch ? 710.f : 400.f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 7.f, 0.f, 7.f)
						[ ButtonRow(Options) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
						[ ButtonRow(HowToPlay) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
						[ ButtonRow(Share) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
						[ ButtonRow(Controls) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
						[ ButtonRow(WhatsNew) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)
						[
							SNew(STextBlock).Text(UpdateCheckStatus)
							.Visibility_Lambda([UpdateCheckStatus]
							{
								return UpdateCheckStatus.Get(FText::GetEmpty()).IsEmpty()
									? EVisibility::Collapsed : EVisibility::HitTestInvisible;
							})
							.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 14.f, false); })
							.ColorAndOpacity(TitleMuted)
							.WrapTextAt(bTouch ? 710.f : 400.f)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[ ButtonRow(Exit) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 9.f, 0.f, 0.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
							[
								SNew(STextBlock).Text(FText::FromString(StudioName))
									.AutoWrapText(true)
									.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 21.f : 14.f, false); })
									.ColorAndOpacity(TitleMuted)
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f, 0.f, 0.f)
							[
								SNew(SBox).MinDesiredHeight(bTouch ? 72.f : 42.f)[ Credits ]
							]
						]
					]
				]
				]
			];
	TSharedRef<SWidget> DanceStage = SNullWidget::NullWidget;
	const bool bDanceMode = WS2Settings::DanceModeEnabled();
	UE_LOG(LogTemp, Display, TEXT("WS2 TITLE DANCE enabled=%d"), bDanceMode ? 1 : 0);
	if (bDanceMode)
	{
		DanceStage = SNew(SWS2TitleDanceStage).World(Actions.World);
	}
	const TSharedRef<SWidget> Menu = SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SWS2TitleBackdrop) ]
		+ SOverlay::Slot()[ DanceStage ]
		// Confine the 3D sky to the upper-right of the artwork, away from
		// navigation and the birthday ticker. A failed capture paints nothing.
		+ SOverlay::Slot()
		[
			SNew(SConstraintCanvas)
			.Visibility_Lambda([bShowWhatsNew, bShowReleaseNotes, bShowGuide, bShowShare]
			{
				return !*bShowWhatsNew && !*bShowReleaseNotes && !*bShowGuide && !*bShowShare
					&& !FParse::Param(FCommandLine::Get(), TEXT("ws2notitle3d"))
					? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
			// Full-screen transparent capture: no inset rectangle. The saucers,
			// laser shafts and city impacts are projected into the same artwork
			// coordinates as the skyline and remain beneath the menu and QR.
			+ SConstraintCanvas::Slot().Anchors(FAnchors(0.f, 0.f, 1.f, 1.f)).Offset(FMargin(0.f)).Alignment(FVector2D::ZeroVector)
			[ SNew(SWS2TitleInvasionAlpha).World(Actions.World) ]
		]
		+ SOverlay::Slot()
		[
			SNew(SBox).IsEnabled_Lambda([bShowWhatsNew, bShowReleaseNotes, bShowGuide, bShowShare] { return !*bShowWhatsNew && !*bShowReleaseNotes && !*bShowGuide && !*bShowShare; })
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1.f)[ Navigation ]
				+ SVerticalBox::Slot().AutoHeight()[ UpdateBanner(Actions) ]
				+ SVerticalBox::Slot().AutoHeight()[ BirthdayTicker(Actions) ]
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
	return {WithWhatsNew, InitialFocus};
}

static WS2TitleMenu::FScreen MakeTitlePage(const FText& Heading, const TSharedRef<SWidget>& Content, FSimpleDelegate OnBack, bool bShowScrollControls)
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
		ScrollControls = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)[ ButtonRow(ActionButton(TEXT("Nach oben"), ScrollUp)) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6.f, 0.f, 0.f, 0.f)[ ButtonRow(ActionButton(TEXT("Nach unten"), ScrollDown)) ];
	}
	const TSharedRef<SWidget> Menu = SNew(SWS2BackNavigation).OnBack(MoveTemp(OnBack))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[ SNew(SWS2TitleBackdrop).Animate(false) ]
			+ SOverlay::Slot()
			[
				SNew(SSafeZone)
				.Padding(FMargin(bTouch ? 26.f : 48.f, 18.f))
				[
					SNew(SOverlay)
					+ SOverlay::Slot().HAlign(bTouch ? HAlign_Center : HAlign_Left)
					[
						SNew(SBox).WidthOverride(bTouch ? 1120.f : 720.f)
						[
							SNew(SBorder)
							.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
							.BorderBackgroundColor(TitlePanel)
							.Padding(bTouch ? FMargin(29.f, 20.f) : FMargin(24.f))
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 17.f)
								[
									SNew(SHorizontalBox)
									+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
									[
										SNew(STextBlock).Text(Heading)
										.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 52.f : 38.f); })
										.ColorAndOpacity(TitleAccent)
									]
									+ SHorizontalBox::Slot().AutoWidth()
									[
										SNew(SBox).MinDesiredWidth(bTouch ? 190.f : 118.f)
										[ ButtonRow(Back) ]
									]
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
		];
	return {Menu, Back};
}

WS2TitleMenu::FScreen WS2TitleMenu::MakeOptions(const TSharedRef<SWidget>& Settings, FSimpleDelegate OnBack)
{
	return MakeTitlePage(FText::FromString(TEXT("Optionen")), Settings, MoveTemp(OnBack));
}

WS2TitleMenu::FScreen WS2TitleMenu::MakeControls(FSimpleDelegate OnBack)
{
	const bool bTouch = TitleUsesTouchLayout();
	const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	const auto KeyChip = [bTouch, White](const FText& Key) -> TSharedRef<SWidget>
	{
		return SNew(SBox).MinDesiredWidth(bTouch ? 250.f : 152.f).MinDesiredHeight(bTouch ? 60.f : 34.f)
			[
				SNew(SBorder).BorderImage(White)
				.BorderBackgroundColor(FLinearColor(0.028f, 0.098f, 0.130f, 0.94f))
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				.Padding(FMargin(10.f, 3.f))
				[
					SNew(STextBlock).Text(Key)
					.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 25.f : 16.f, true); })
					.ColorAndOpacity(TitleText)
				]
			];
	};
	const auto Row = [bTouch, &KeyChip](const TCHAR* Label, WS2Settings::EBinding Binding) -> TSharedRef<SWidget>
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0.f, 5.f)
			[
				SNew(STextBlock).Text(FText::FromString(Label))
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 27.f : 17.f, false); })
				.ColorAndOpacity(TitleText)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 5.f)
			[ KeyChip(WS2Settings::KeyDisplay(Binding)) ];
	};
	const auto Heading = [bTouch](const TCHAR* Label) -> TSharedRef<SWidget>
	{
		return SNew(STextBlock).Text(FText::FromString(Label))
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 28.f : 19.f); })
			.ColorAndOpacity(TitleAccent);
	};
	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);
	Body->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 6.f)[ Heading(TEXT("TASTATUR UND MAUS")) ];
	for (int32 Index = 0; Index <= static_cast<int32>(WS2Settings::EBinding::Pause); ++Index)
	{
		const WS2Settings::EBinding Binding = static_cast<WS2Settings::EBinding>(Index);
		Body->AddSlot().AutoHeight()[ Row(WS2Settings::BindingLabel(Binding), Binding) ];
	}
	Body->AddSlot().AutoHeight().Padding(0.f, 20.f, 0.f, 6.f)[ Heading(TEXT("GAMEPAD")) ];
	for (int32 Index = static_cast<int32>(WS2Settings::EBinding::PadEvade);
		Index < static_cast<int32>(WS2Settings::EBinding::Count); ++Index)
	{
		const WS2Settings::EBinding Binding = static_cast<WS2Settings::EBinding>(Index);
		Body->AddSlot().AutoHeight()[ Row(WS2Settings::BindingLabel(Binding), Binding) ];
	}
	Body->AddSlot().AutoHeight().Padding(0.f, 20.f, 0.f, 0.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("Tasten ändern: Optionen · Tastatur und Gamepad")))
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 15.f, false); })
		.ColorAndOpacity(TitleMuted)
		.AutoWrapText(true)
	];
	return MakeTitlePage(FText::FromString(TEXT("Steuerung")), Body, MoveTemp(OnBack));
}

WS2TitleMenu::FScreen WS2TitleMenu::MakeCredits(FSimpleDelegate OnBack)
{
	const bool bTouch = TitleUsesTouchLayout();
	const auto CreditName = [bTouch](const TCHAR* Name)
	{
		return SNew(STextBlock).Text(FText::FromString(Name))
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 35.f : 26.f, false); })
			.ColorAndOpacity(TitleText);
	};
	return MakeTitlePage(FText::FromString(TEXT("Mitwirkende")),
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 16.f)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("Betatester")))
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 29.f : 21.f); })
				.ColorAndOpacity(TitleAccent)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
		[ CreditName(TEXT("1. Marleen")) ]
		+ SVerticalBox::Slot().AutoHeight()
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
				[
					SNew(SBox).WidthOverride(bTouch ? 770.f : 440.f)
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(TitlePanel)
						.Padding(bTouch ? FMargin(29.f) : FMargin(22.f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)
							[
								SNew(STextBlock)
								.Text(FText::FromString(Actions.bNetworkGame ? TEXT("Spielmenü") : TEXT("Pause")))
								.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 51.f : 34.f); })
								.ColorAndOpacity(TitleAccent)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)
							[
								SNew(STextBlock).Text(Actions.RunMode)
								.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 24.f : 14.f, true, false); })
								.ColorAndOpacity(TitleText)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
							[
								SNew(STextBlock).Text(Actions.RunStatus)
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
								.ColorAndOpacity(TitleMuted)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ ButtonRow(Resume) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ ButtonRow(Options) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ ButtonRow(Title) ]
							+ SVerticalBox::Slot().AutoHeight()[ ButtonRow(Exit) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
							[
								SNew(STextBlock).Text(Actions.ControlHint)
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
