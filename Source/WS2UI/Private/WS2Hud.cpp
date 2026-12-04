#include "WS2Hud.h"

#include "WS2Data.h"

#include "Brushes/SlateColorBrush.h"
#include "Engine/Texture2D.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Accessibility/SlateWidgetAccessibleTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Hud, Log, All);

namespace
{
	const FLinearColor LabelColor(0.56f, 0.66f, 0.77f, 1.f);
	const FLinearColor ValueColor(0.94f, 0.97f, 1.f, 1.f);
	const FLinearColor AccentColor(1.f, 0.82f, 0.32f, 1.f);
	const FLinearColor PanelColor(0.01f, 0.02f, 0.035f, 0.62f);
	const FLinearColor ShopPanel(0.013f, 0.022f, 0.038f, 0.96f);
	const FLinearColor ShopTile(0.036f, 0.056f, 0.082f, 1.f);
	const FLinearColor ShopKey(0.14f, 0.105f, 0.051f, 1.f);
	const FLinearColor RewardColor(0.48f, 0.90f, 0.69f, 1.f);
	const FLinearColor ShortageColor(1.f, 0.62f, 0.53f, 1.f);
	const FLinearColor ResultShade(0.005f, 0.014f, 0.023f, 0.72f);
	const FLinearColor ResultPanelColor(0.015f, 0.027f, 0.042f, 0.99f);
	constexpr int32 ShopSlotCount = 3;

	const FButtonStyle& ShopButtonStyle()
	{
		static const FButtonStyle Style = FButtonStyle(FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("Button"))
			.SetNormal(FSlateColorBrush(ShopTile))
			.SetHovered(FSlateColorBrush(FLinearColor(0.084f, 0.123f, 0.169f, 1.f)))
			.SetPressed(FSlateColorBrush(FLinearColor(0.12f, 0.1f, 0.054f, 1.f)))
			.SetDisabled(FSlateColorBrush(FLinearColor(0.026f, 0.04f, 0.061f, 1.f)))
			.SetNormalPadding(FMargin(0.f))
			.SetPressedPadding(FMargin(0.f));
		return Style;
	}

	FString DescribeWeaponOffer(const WS2::FWeaponTier& Tier)
	{
		FString Seconds = FString::Printf(TEXT("%.2f"), Tier.Cooldown);
		Seconds.ReplaceInline(TEXT("."), TEXT(","));
		return FString::Printf(TEXT("%.0f Basisschaden  ·  %s s Takt"), Tier.Damage, *Seconds);
	}

	FString DescribeItemOffer(const WS2::FItemDef& Item, const WS2::FDatabase& Db)
	{
		TArray<FString> Effects;
		for (const WS2::FStatDef& Stat : Db.Stats)
		{
			if (const float* Value = Item.Stats.Find(Stat.Id))
			{
				Effects.Add(FString::Printf(TEXT("%+.0f%s %s"), *Value, *Stat.Unit, *Stat.Name));
			}
		}
		return FString::Join(Effects, TEXT("  ·  "));
	}

	class SWS2AbilityTelegraphs final : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2AbilityTelegraphs) {}
			SLATE_EVENT(FWS2GatherAbilityPaths, GatherAbilityPaths)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			GatherAbilityPaths = InArgs._GatherAbilityPaths;
			ForceVolatile(true);
		}

	private:
		FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

		int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& DrawElements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			TArray<FWS2AbilityScreenPath> Paths;
			GatherAbilityPaths.ExecuteIfBound(Paths);
			const FVector2f Size(Geometry.GetLocalSize());
			const float DpiScale = Geometry.GetAccumulatedLayoutTransform().GetScale();
			const float Unit = FMath::Clamp(Size.Y * DpiScale / 900.f, 0.85f, 1.5f) / DpiScale;
			const FPaintGeometry PaintGeometry = Geometry.ToPaintGeometry();
			for (FWS2AbilityScreenPath& Path : Paths)
			{
				for (FVector2f& Point : Path.Points)
				{
					Point = FVector2f(Point.X * Size.X, Point.Y * Size.Y);
				}
				const bool bBossWarning = Path.BossSerial > 0;
				const float Opacity = Path.Tint.A * (Path.bAccent && !bBossWarning ? 0.58f : 1.f);
				const float Thickness = (bBossWarning ? (Path.bAccent ? 1.7f : 2.6f) : (Path.bAccent ? 1.1f : 2.f)) * Unit;
				const FLinearColor Edge(0.012f, 0.020f, 0.032f, Opacity);
				Path.Tint.A = Opacity;
				if (bBossWarning && !Path.bAccent)
				{
					const float DashLength = 12.f * Unit * DpiScale;
					FSlateDrawElement::MakeDashedLines(DrawElements, Layer, PaintGeometry, TArray<FVector2f>(Path.Points),
						ESlateDrawEffect::NoPixelSnapping, Edge, Thickness + 2.5f * Unit, DashLength);
					FSlateDrawElement::MakeDashedLines(DrawElements, Layer + 1, PaintGeometry, MoveTemp(Path.Points),
						ESlateDrawEffect::NoPixelSnapping, Path.Tint, Thickness, DashLength);
					continue;
				}
				FSlateDrawElement::MakeLines(DrawElements, Layer, PaintGeometry, Path.Points,
					ESlateDrawEffect::NoPixelSnapping, Edge, true, Thickness + 2.5f * Unit);
				FSlateDrawElement::MakeLines(DrawElements, Layer + 1, PaintGeometry, MoveTemp(Path.Points),
					ESlateDrawEffect::NoPixelSnapping, Path.Tint, true, Thickness);
			}
			return Paths.IsEmpty() ? Layer : Layer + 1;
		}

		FWS2GatherAbilityPaths GatherAbilityPaths;
	};

	class SWS2PlayerMarker final : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2PlayerMarker) {}
			SLATE_ATTRIBUTE(TOptional<FVector2D>, ViewportPosition)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			ViewportPosition = InArgs._ViewportPosition;
			ForceVolatile(true);
		}

	private:
		FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

		int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& DrawElements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const TOptional<FVector2D> Position = ViewportPosition.Get(TOptional<FVector2D>());
			if (!Position.IsSet())
			{
				return Layer;
			}

			const FVector2f Size(Geometry.GetLocalSize());
			const float DpiScale = Geometry.GetAccumulatedLayoutTransform().GetScale();
			const float Unit = FMath::Clamp(Size.Y * DpiScale / 900.f, 0.85f, 1.5f) / DpiScale;
			const float MarginX = FMath::Min(24.f * Unit, Size.X * 0.5f);
			const float MarginY = FMath::Min(33.f * Unit, Size.Y * 0.5f);
			const FVector2f Anchor(
				FMath::Clamp(static_cast<float>(Position->X) * Size.X, MarginX, Size.X - MarginX),
				FMath::Clamp(static_cast<float>(Position->Y) * Size.Y, MarginY, Size.Y - MarginY));
			const FPaintGeometry PaintGeometry = Geometry.ToPaintGeometry();
			auto DrawKeylined = [&](TArray<FVector2f> Points, const FLinearColor& Color, float Thickness)
			{
				for (FVector2f& Point : Points)
				{
					Point = Anchor + Point * Unit;
				}
				FSlateDrawElement::MakeLines(DrawElements, Layer, PaintGeometry, Points,
					ESlateDrawEffect::NoPixelSnapping, FLinearColor(0.012f, 0.018f, 0.028f, 0.96f), true, (Thickness + 3.f) * Unit);
				FSlateDrawElement::MakeLines(DrawElements, Layer + 1, PaintGeometry, MoveTemp(Points),
					ESlateDrawEffect::NoPixelSnapping, Color, true, Thickness * Unit);
			};

			// The open contour leaves the hero's silhouette and the nearby hit effects unobscured.
			DrawKeylined({ {-16.f, -8.f}, {-20.f, -2.f}, {-19.f, 7.f}, {-14.f, 13.f},
				{-6.f, 16.f}, {6.f, 16.f}, {14.f, 13.f}, {19.f, 7.f}, {20.f, -2.f}, {16.f, -8.f} },
				FLinearColor(0.82f, 0.91f, 1.f, 0.85f), 2.5f);
			DrawKeylined({ {-12.f, -28.f}, {0.f, -18.f}, {12.f, -28.f} },
				FLinearColor(1.f, 0.97f, 0.87f, 1.f), 3.5f);
			return Layer + 1;
		}

		TAttribute<TOptional<FVector2D>> ViewportPosition;
	};

	TSharedRef<SWidget> StatRow(const FString& Label, TAttribute<FText> Value,
		TAttribute<FText> Pickup = TAttribute<FText>())
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 1.f, 12.f, 1.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
				.ColorAndOpacity(LabelColor)
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(Value)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
				.ColorAndOpacity(ValueColor)
			];
		if (Pickup.IsSet())
		{
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text(Pickup)
				.Visibility_Lambda([Pickup] { return Pickup.Get(FText::GetEmpty()).IsEmpty()
					? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
				.ColorAndOpacity(RewardColor)
			];
		}
		return Row;
	}

	TSharedRef<SWidget> Card(TSharedRef<SWidget> Content)
	{
		return SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(PanelColor)
			.Padding(FMargin(14.f, 10.f))
			[ Content ];
	}

	TSharedRef<SWidget> RunStat(const TCHAR* Label, TAttribute<FText> Value)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text(MoveTemp(Value))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 35))
				.ColorAndOpacity(ValueColor)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
				.ColorAndOpacity(LabelColor)
			];
	}

	TSharedRef<SWidget> RunButtonText(const TCHAR* Label, const TCHAR* Shortcut, FLinearColor Color)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
				.ColorAndOpacity(Color)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Shortcut))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
				.ColorAndOpacity(LabelColor)
			];
	}
}

void SWS2Hud::Construct(const FArguments& InArgs)
{
	State = InArgs._State;
	bMobileLayout = InArgs._MobileLayout;
	OnPickShop = InArgs._OnPickShop;
	OnRerollShop = InArgs._OnRerollShop;
	OnSkipShop = InArgs._OnSkipShop;
	OnRestartRun = InArgs._OnRestartRun;
	OnLeaveRun = InArgs._OnLeaveRun;

	const TSharedRef<SWidget> Cards = SNew(SOverlay)
		// ----------------------------------------------------------- top left
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(bMobileLayout ? FMargin(14.f, 12.f) : FMargin(24.f, 20.f))
		[
			SNew(SBox).WidthOverride(bMobileLayout ? 210.f : 360.f)
			[
				Card(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return HeroText(); })
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 19))
						.ColorAndOpacity(AccentColor)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 2.f)
					[
						SNew(SBox).HeightOverride(9.f)
						[
							SNew(SProgressBar)
							.Percent_Lambda([this] { return HpPercent(); })
							.FillColorAndOpacity(FLinearColor(0.92f, 0.24f, 0.30f, 1.f))
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 8.f)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return HpText(); })
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
						.ColorAndOpacity(ValueColor)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
					[
						AbilityCard()
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
					[
						EvadeCard()
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
					[
						StatRow(TEXT("LEVEL"), TAttribute<FText>::CreateLambda([this] { return LevelText(); }))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return PartyText(); })
						.AutoWrapText(bMobileLayout)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
						.ColorAndOpacity(LabelColor)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return MetaText(); })
						.AutoWrapText(bMobileLayout)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 10))
						.ColorAndOpacity(FLinearColor(0.58f, 0.72f, 0.58f, 0.9f))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 1.f, 12.f, 1.f)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("WAFFE")))
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
							.ColorAndOpacity(LabelColor)
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(this, &SWS2Hud::WeaponText)
							.AutoWrapText(true)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
							.ColorAndOpacity(ValueColor)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
						[
							SNew(SImage)
							.Image(this, &SWS2Hud::WeaponSpriteBrush)
							.Visibility(EVisibility::HitTestInvisible)
						]
					]
				)
			]
		]

		// --------------------------------------------------------- top center
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0.f, bMobileLayout ? 12.f : 20.f))
		[
			SNew(SBox).WidthOverride(bMobileLayout ? 174.f : 360.f)
			[
				Card(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return ArenaText(); })
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
						.ColorAndOpacity(LabelColor)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return WaveText(); })
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 22))
						.ColorAndOpacity(ValueColor)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return TimerText(); })
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
						.ColorAndOpacity_Lambda([this]
						{
							return FSlateColor(State.IsValid() && State->WaveStartCountdown >= 0.f ? AccentColor : LabelColor);
						})
					]
				)
			]
		]

		// ---------------------------------------------------------- top right
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(bMobileLayout ? FMargin(14.f, 12.f) : FMargin(24.f, 20.f))
		[
			SNew(SBox).WidthOverride(bMobileLayout ? 151.f : 230.f)
			[
				Card(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ StatRow(TEXT("GEGNER"), TAttribute<FText>::CreateLambda([this] { return EnemyText(); })) ]
					+ SVerticalBox::Slot().AutoHeight()[ StatRow(TEXT("KILLS"), TAttribute<FText>::CreateLambda([this] { return KillsText(); })) ]
					+ SVerticalBox::Slot().AutoHeight()[ StatRow(TEXT("MATERIAL"), TAttribute<FText>::CreateLambda([this] { return MaterialsText(); }), InArgs._MaterialPickup) ]
					+ SVerticalBox::Slot().AutoHeight()[ StatRow(TEXT("FPS"), TAttribute<FText>::CreateLambda([this] { return FpsText(); })) ]
				)
			]
		]

		// --------------------------------------------------------- boss frame
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0.f, bMobileLayout ? 106.f : 128.f, 0.f, 0.f))
		[
			SNew(SBox).WidthOverride(bMobileLayout ? 310.f : 460.f)
			.Visibility_Lambda([this] { return State.IsValid() && State->bBossAlive ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				Card(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return BossText(); })
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
						.ColorAndOpacity(FLinearColor(1.f, 0.45f, 0.35f, 1.f))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f, 0.f, 0.f)
					[
						SNew(SBox).HeightOverride(7.f)
						[
							SNew(SProgressBar)
							.Percent_Lambda([this] { return BossPercent(); })
							.FillColorAndOpacity(FLinearColor(1.f, 0.32f, 0.28f, 1.f))
						]
					]
				)
			]
		]

		// --------------------------------------------------------------- shop
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
			.Padding(bMobileLayout ? FMargin(14.f, 0.f, 14.f, 24.f) : FMargin(24.f, 0.f, 24.f, 102.f))
		[
			SNew(SScaleBox)
			.HAlign(HAlign_Center).VAlign(VAlign_Bottom)
			.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
			.Visibility_Lambda([this] { return State.IsValid() && !HasRunResult() && State->bShopOpen && !State->ShopOffers.IsEmpty()
				? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SBox).WidthOverride(bMobileLayout ? 768.f : 1180.f)
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(ShopPanel)
					.Padding(FMargin(20.f, 15.f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text_Lambda([this] { return ShopTitleText(); })
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 27))
								.ColorAndOpacity(AccentColor)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text_Lambda([this] { return FText::FromString(FString::Printf(TEXT("%d Material"),
									State.IsValid() ? State->Materials : 0)); })
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 21))
								.ColorAndOpacity(ValueColor)
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 13.f, 0.f, 12.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)[ ShopOfferCard(0) ]
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6.f, 0.f)[ ShopOfferCard(1) ]
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6.f, 0.f, 0.f, 0.f)[ ShopOfferCard(2) ]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Left)
							[
								SNew(SButton)
								.ButtonStyle(&ShopButtonStyle())
								.ContentPadding(FMargin(14.f, 9.f))
								.IsEnabled_Lambda([this]
								{
									return State.IsValid() && OnRerollShop.IsBound() && State->Materials >= State->GetShopRerollCost();
								})
								.AccessibleText_Lambda([this] { return ShopRerollText(); })
								.OnClicked_Lambda([this] { OnRerollShop.ExecuteIfBound(); return FReply::Handled(); })
								[
									SNew(STextBlock)
									.Text_Lambda([this] { return ShopRerollText(); })
									.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
									.ColorAndOpacity(ValueColor)
								]
							]
							+ SHorizontalBox::Slot().AutoWidth().HAlign(HAlign_Right)
							[
								SNew(SButton)
								.ButtonStyle(&ShopButtonStyle())
								.ContentPadding(FMargin(14.f, 9.f))
								.Visibility_Lambda([this] { return State.IsValid() && State->bCanSkipShop && OnSkipShop.IsBound()
									? EVisibility::Visible : EVisibility::Collapsed; })
								.AccessibleText(FText::FromString(TEXT("Weiter ohne Kauf")))
								.OnClicked_Lambda([this] { OnSkipShop.ExecuteIfBound(); return FReply::Handled(); })
								[
									SNew(STextBlock)
									.Text(FText::FromString(TEXT("0  ·  Weiter ohne Kauf")))
									.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
									.ColorAndOpacity(AccentColor)
			]
			]
						]
					]
				]
			]
		]

		// -------------------------------------------------------- bottom center
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0.f, 0.f, 0.f, 42.f))
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([this] { return HasRunResult() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this] { return ToastText(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
				.ColorAndOpacity(FLinearColor(0.65f, 1.f, 0.78f, 0.95f))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this] { return StatusText(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20))
				.ColorAndOpacity(FLinearColor(1.f, 0.88f, 0.44f, 0.95f))
			]
		]

		// --------------------------------------------------------- bottom left
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(24.f, 0.f, 0.f, 24.f))
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("WASD / STICK  -  AUTO-FEUER  -  ARENA UEBERLEBEN")))
			.Visibility_Lambda([this] { return bMobileLayout || HasRunResult() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
			.ColorAndOpacity(LabelColor)
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(18.f, 185.f, 18.f, 0.f))
		[
			RevivePanel()
		]

		+ SOverlay::Slot(100)
		[
			RunResultPanel()
		];

	TSharedRef<SWidget> CardLayer = Cards;
	if (bMobileLayout)
	{
		CardLayer = SNew(SSafeZone).Visibility(EVisibility::SelfHitTestInvisible)
		[ Cards ];
	}

	// World overlays keep the full viewport projection even on a phone with insets.
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot(0)
		[
			SNew(SWS2AbilityTelegraphs)
			.GatherAbilityPaths(InArgs._GatherAbilityPaths)
			.Visibility(EVisibility::HitTestInvisible)
		]

		+ SOverlay::Slot(1)
		[
			SNew(SWS2PlayerMarker)
			.ViewportPosition(InArgs._LocalPlayerMarker)
			.Visibility(EVisibility::HitTestInvisible)
		]
		+ SOverlay::Slot(2)
		[ CardLayer ]
	];
}

bool SWS2Hud::HasRunResult() const
{
	return State.IsValid() && State->Outcome != EWS2RunOutcome::InProgress;
}

FSlateColor SWS2Hud::RunResultColor() const
{
	return State.IsValid() && State->Outcome == EWS2RunOutcome::Victory ? RewardColor : ShortageColor;
}

TSharedRef<SWidget> SWS2Hud::RunResultPanel()
{
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	return SNew(SBorder)
		.Visibility_Lambda([this] { return HasRunResult() ? EVisibility::Visible : EVisibility::Collapsed; })
		.BorderImage(White)
		.BorderBackgroundColor(ResultShade)
		.Padding(FMargin(26.f))
		[
			SNew(SScaleBox)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.Stretch(EStretch::ScaleToFit)
			.StretchDirection(EStretchDirection::DownOnly)
			[
				SNew(SBox).WidthOverride(662.f)
				[
					SNew(SBorder)
					.BorderImage(White)
					.BorderBackgroundColor(ResultPanelColor)
					.Padding(FMargin(32.f, 26.f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return ArenaText(); })
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
							.ColorAndOpacity(LabelColor)
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 18.f)
						[
							SNew(STextBlock)
							.Text_Lambda([this]
							{
								return FText::FromString(State.IsValid() && State->Outcome == EWS2RunOutcome::Victory
									? TEXT("Arena geschafft") : TEXT("Runde verloren"));
							})
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 42))
							.ColorAndOpacity_Lambda([this] { return RunResultColor(); })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 15.f)
						[
							SNew(SBox).HeightOverride(2.f)
							[
								SNew(SBorder).BorderImage(White).Padding(FMargin(0.f))
								.BorderBackgroundColor_Lambda([this] { return RunResultColor(); })
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 22.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f)
							[
								RunStat(TEXT("WELLE"), TAttribute<FText>::CreateLambda([this]
								{
									return State.IsValid() ? FText::AsNumber(State->Wave) : FText::GetEmpty();
								}))
							]
							+ SHorizontalBox::Slot().FillWidth(1.f)
							[
								RunStat(TEXT("BESIEGT"), TAttribute<FText>::CreateLambda([this] { return KillsText(); }))
							]
							+ SHorizontalBox::Slot().FillWidth(1.f)
							[
								RunStat(TEXT("LEVEL"), TAttribute<FText>::CreateLambda([this]
								{
									return State.IsValid() ? FText::AsNumber(State->Level) : FText::GetEmpty();
								}))
							]
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 12.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return State.IsValid() && !State->bCanRestartRun
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text(FText::FromString(TEXT("Warte auf den Host.")))
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
							.ColorAndOpacity(LabelColor)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)
							[
								SNew(SButton)
								.ButtonStyle(&ShopButtonStyle())
								.ContentPadding(FMargin(14.f, 12.f))
								.Visibility_Lambda([this] { return State.IsValid() && State->bCanRestartRun && OnRestartRun.IsBound()
									? EVisibility::Visible : EVisibility::Collapsed; })
								.AccessibleText(FText::FromString(TEXT("Erneut spielen")))
								.OnClicked_Lambda([this] { OnRestartRun.ExecuteIfBound(); return FReply::Handled(); })
								[ RunButtonText(TEXT("Erneut spielen"), TEXT("Enter / A"), AccentColor) ]
							]
							+ SHorizontalBox::Slot().FillWidth(1.f)
							[
								SNew(SButton)
								.ButtonStyle(&ShopButtonStyle())
								.ContentPadding(FMargin(14.f, 12.f))
								.IsEnabled_Lambda([this] { return OnLeaveRun.IsBound(); })
								.AccessibleText(FText::FromString(TEXT("Zum Hauptmenü")))
								.OnClicked_Lambda([this] { OnLeaveRun.ExecuteIfBound(); return FReply::Handled(); })
								[ RunButtonText(TEXT("Zum Hauptmenü"), TEXT("Esc / B"), ValueColor) ]
							]
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SWS2Hud::RevivePanel()
{
	return SNew(SBorder)
		.Visibility_Lambda([this] { return State.IsValid() && State->bPlayerDown && !HasRunResult()
			? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(ResultPanelColor)
		.Padding(FMargin(20.f, 12.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Ausgeschaltet")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20))
				.ColorAndOpacity(ShortageColor)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]
				{
					const int32 TenthsLeft = State.IsValid() ? FMath::CeilToInt(State->ReviveSecondsLeft * 10.f) : 0;
					return TenthsLeft > 0
						? FText::FromString(FString::Printf(TEXT("Wiederbelebung in %d,%d s"), TenthsLeft / 10, TenthsLeft % 10))
						: FText::FromString(TEXT("Wiederbelebung …"));
				})
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 15))
				.ColorAndOpacity(ValueColor)
			]
		];
}

TSharedRef<SWidget> SWS2Hud::AbilityCard()
{
	return SNew(SBorder)
		.Visibility_Lambda([this] {
			return State.IsValid() && State->bWaveActive && !State->bShopOpen && !State->Ability.Name.IsEmpty()
				? EVisibility::Visible : EVisibility::Collapsed;
		})
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(ShopTile)
		.Padding(FMargin(8.f, 5.f))
		.ToolTipText_Lambda([this] {
			return State.IsValid() ? FText::FromString(State->Ability.Description) : FText::GetEmpty();
		})
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text_Lambda([this] { return AbilityNameText(); })
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
					.ColorAndOpacity(ValueColor)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text_Lambda([this] { return AbilityStateText(); })
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
					.ColorAndOpacity_Lambda([this] {
						return FSlateColor(AbilityCharge() >= 1.f && State.IsValid() && !State->bPlayerDown
							? RewardColor : LabelColor);
					})
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
			[
				SNew(SBox)
				.HeightOverride(4.f)
				.Visibility_Lambda([this] {
					return State.IsValid() && State->Ability.bAvailable && !State->Ability.bPassive
						? EVisibility::HitTestInvisible : EVisibility::Collapsed;
				})
				[
					SNew(SProgressBar)
					.Percent_Lambda([this] { return AbilityCharge(); })
					.FillColorAndOpacity(RewardColor)
				]
			]
		];
}

FText SWS2Hud::EvadeStateText() const
{
	const float CooldownLeft = State.IsValid() ? State->EvadeCooldownLeft : 0.f;
	if (CooldownLeft <= 0.f)
	{
		return FText::FromString(TEXT("Bereit"));
	}
	const int32 TenthsLeft = FMath::CeilToInt(CooldownLeft * 10.f);
	return FText::FromString(FString::Printf(TEXT("%d,%d s"), TenthsLeft / 10, TenthsLeft % 10));
}

float SWS2Hud::EvadeCharge() const
{
	if (!State.IsValid() || State->EvadeCooldownLength <= 0.f)
	{
		return 1.f;
	}
	return FMath::Clamp(1.f - State->EvadeCooldownLeft / State->EvadeCooldownLength, 0.f, 1.f);
}

TSharedRef<SWidget> SWS2Hud::EvadeCard()
{
	return SNew(SBorder)
		.Visibility_Lambda([this] {
			return State.IsValid() && State->bEvadeAvailable ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		.AccessibleParams(FAccessibleWidgetData(TAttribute<FText>::CreateLambda([this] {
			return FText::Format(
				FText::FromString(bMobileLayout ? TEXT("Ausweichen, {0}")
					: TEXT("Ausweichen, Umschalttaste oder linke Schultertaste, {0}")), EvadeStateText());
		}), TAttribute<FText>(), false))
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(ShopTile)
		.Padding(FMargin(8.f, 5.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Ausweichen")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
				.ColorAndOpacity(ValueColor)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)
			[
				SNew(SBox)
				.WidthOverride(bMobileLayout ? 34.f : 56.f)
				.HeightOverride(4.f)
				[
					SNew(SProgressBar)
					.Percent_Lambda([this] { return EvadeCharge(); })
					.FillColorAndOpacity(RewardColor)
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this] {
					return bMobileLayout ? EvadeStateText()
						: FText::Format(FText::FromString(TEXT("Shift / LB  ·  {0}")), EvadeStateText());
				})
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
				.ColorAndOpacity_Lambda([this] {
					return FSlateColor(EvadeCharge() >= 1.f ? RewardColor : LabelColor);
				})
			]
		];
}

FText SWS2Hud::AbilityNameText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	const FWS2AbilityHudState& Ability = State->Ability;
	return FText::FromString(Ability.Rank > 1
		? FString::Printf(TEXT("%s  ·  Stufe %d"), *Ability.Name, Ability.Rank)
		: Ability.Name);
}

FText SWS2Hud::AbilityStateText() const
{
	if (!State.IsValid() || !State->Ability.bAvailable)
	{
		return FText::FromString(TEXT("Nicht verfügbar"));
	}
	if (State->Ability.bPassive)
	{
		const FWS2AbilityHudState& Ability = State->Ability;
		if (Ability.CooldownLeft > KINDA_SMALL_NUMBER)
		{
			return FText::FromString(FString::Printf(TEXT("Passiv  ·  %d s"), FMath::CeilToInt(Ability.CooldownLeft)));
		}
		return FText::FromString(Ability.bSpentThisWave ? TEXT("Nächste Welle") : TEXT("Passiv"));
	}
	if (State->bPlayerDown)
	{
		return FText::FromString(TEXT("Ausgefallen"));
	}
	const float Cooldown = State->Ability.CooldownLeft;
	if (bMobileLayout)
	{
		return Cooldown > KINDA_SMALL_NUMBER ? FText::FromString(FString::Printf(TEXT("%d s"), FMath::CeilToInt(Cooldown)))
			: FText::FromString(TEXT("Bereit"));
	}
	return FText::FromString(Cooldown > KINDA_SMALL_NUMBER
		? FString::Printf(TEXT("Q / Y  ·  %d s"), FMath::CeilToInt(Cooldown))
		: FString(TEXT("Q / Y  ·  Bereit")));
}

float SWS2Hud::AbilityCharge() const
{
	if (!State.IsValid() || !State->Ability.bAvailable || State->Ability.bPassive)
	{
		return 0.f;
	}
	const FWS2AbilityHudState& Ability = State->Ability;
	return Ability.CooldownTotal > KINDA_SMALL_NUMBER
		? FMath::Clamp(1.f - Ability.CooldownLeft / Ability.CooldownTotal, 0.f, 1.f)
		: 1.f;
}

FText SWS2Hud::HeroText() const
{
	return State.IsValid() ? FText::FromString(State->HeroName) : FText::GetEmpty();
}

FText SWS2Hud::HpText() const
{
	return State.IsValid()
		? FText::FromString(FString::Printf(TEXT("%.0f / %.0f LP"), State->Hp, State->MaxHp))
		: FText::GetEmpty();
}

FText SWS2Hud::LevelText() const
{
	return State.IsValid()
		? FText::FromString(FString::Printf(TEXT("%d  (%d / %d EP)"), State->Level, State->Xp, State->XpNext))
		: FText::GetEmpty();
}

FText SWS2Hud::PartyText() const
{
	if (!State.IsValid() || State->PartyLines.Num() == 0)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Join(State->PartyLines, TEXT("\n")));
}

FText SWS2Hud::MetaText() const
{
	return State.IsValid() ? FText::FromString(State->MetaText) : FText::GetEmpty();
}

FText SWS2Hud::WeaponText() const
{
	return State.IsValid() ? FText::FromString(State->WeaponName) : FText::GetEmpty();
}

SWS2Hud::FWeaponSprite::FWeaponSprite(UTexture2D* InTexture)
	: Texture(InTexture)
	, Brush(InTexture, FVector2D(56.0, 56.0))
{
}

const FSlateBrush* SWS2Hud::WeaponSpriteBrush() const
{
	const FName Id = State.IsValid() ? State->PresentedWeaponId : NAME_None;
	if (Id.IsNone())
	{
		return nullptr;
	}
	if (const TUniquePtr<FWeaponSprite>* Cached = WeaponSprites.Find(Id))
	{
		return (*Cached) ? &(*Cached)->Brush : nullptr;
	}

	const FString Key = Id.ToString();
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!Db.EnsureLoaded())
	{
		return nullptr;
	}
	TUniquePtr<FWeaponSprite>& Cached = WeaponSprites.Add(Id);
	if (!Db.Heroes.ContainsByPredicate([&Key](const WS2::FHeroDef& Hero) { return Hero.StartWeapon == Key; }))
	{
		return nullptr;
	}

	const FString Asset = TEXT("T_WS2Starter_") + Key;
	const FString Path = FString::Printf(TEXT("/Game/Art/Weapons/Starter/%s.%s"), *Asset, *Asset);
	UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Texture)
	{
		return nullptr;
	}

	Cached = MakeUnique<FWeaponSprite>(Texture);
	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponvisualtrace"));
	if (bTrace)
	{
		UE_LOG(LogWS2Hud, Display, TEXT("WEAPON HUD SPRITE id=%s asset=%s"), *Key, *Texture->GetPathName());
	}
	return &Cached->Brush;
}

FText SWS2Hud::ArenaText() const
{
	return State.IsValid() ? FText::FromString(State->ArenaName) : FText::GetEmpty();
}

FText SWS2Hud::WaveText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	if (State->WaveStartCountdown >= 0.f)
	{
		return FText::FromString(FString::Printf(TEXT("WELLE %d"), State->Wave + 1));
	}
	return FText::FromString(State->bShopOpen && !State->bWaveActive
		? FString::Printf(TEXT("WELLE %d GESCHAFFT"), State->Wave)
		: FString::Printf(TEXT("WELLE %d"), State->Wave));
}

FText SWS2Hud::TimerText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	if (State->WaveStartCountdown >= 0.f)
	{
		const int32 Seconds = FMath::CeilToInt(State->WaveStartCountdown);
		return Seconds > 0
			? FText::FromString(FString::Printf(TEXT("Start in %d s"), Seconds))
			: FText::FromString(TEXT("Startet …"));
	}
	if (State->bShopOpen && !State->bWaveActive)
	{
		return FText::FromString(FString::Printf(TEXT("Vorbereitung auf Welle %d"), State->Wave + 1));
	}
	return FText::FromString(FString::Printf(TEXT("%.0f s  |  %d Gegner aktiv"), FMath::CeilToFloat(State->WaveTimeLeft), State->AliveEnemies));
}

FText SWS2Hud::EnemyText() const
{
	return State.IsValid() ? FText::FromString(FString::Printf(TEXT("%d  (peak %d)"), State->AliveEnemies, State->PeakEnemies)) : FText::GetEmpty();
}

FText SWS2Hud::KillsText() const
{
	return State.IsValid() ? FText::FromString(FString::Printf(TEXT("%d"), State->Kills)) : FText::GetEmpty();
}

FText SWS2Hud::MaterialsText() const
{
	return State.IsValid() ? FText::FromString(FString::Printf(TEXT("%d"), State->Materials)) : FText::GetEmpty();
}

FText SWS2Hud::FpsText() const
{
	return State.IsValid() ? FText::FromString(FString::Printf(TEXT("%.0f"), State->AvgFps)) : FText::GetEmpty();
}

FText SWS2Hud::StatusText() const
{
	return State.IsValid() ? FText::FromString(State->Status) : FText::GetEmpty();
}

FText SWS2Hud::BossText() const
{
	return State.IsValid()
		? FText::FromString(FString::Printf(TEXT("%s  P%d  %.0f%%"), *State->BossName, State->BossPhase, State->BossHpPct * 100.f))
		: FText::GetEmpty();
}

float SWS2Hud::BossPercent() const
{
	return State.IsValid() ? FMath::Clamp(State->BossHpPct, 0.f, 1.f) : 0.f;
}

FText SWS2Hud::ShopTitleText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(State->bLevelUp ? TEXT("Level-up") : TEXT("Shop"));
}

FText SWS2Hud::ShopRerollText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	const int32 Cost = State->GetShopRerollCost();
	const int32 Missing = Cost - State->Materials;
	return FText::FromString(Missing > 0
		? FString::Printf(TEXT("R  ·  Neue Angebote  ·  %d Material  ·  %d fehlen"), Cost, Missing)
		: FString::Printf(TEXT("R  ·  Neue Angebote  ·  %d Material"), Cost));
}

const SWS2Hud::FShopCard* SWS2Hud::GetShopCard(int32 Index) const
{
	if (!State.IsValid() || !State->bShopOpen || Index < 0 || Index >= ShopSlotCount)
	{
		return nullptr;
	}

	if (CachedShopRows != State->ShopOffers)
	{
		CachedShopRows = State->ShopOffers;
		CachedShopCards.Reset(ShopSlotCount);
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		Db.EnsureLoaded();

		for (int32 Slot = 0; Slot < FMath::Min(CachedShopRows.Num(), ShopSlotCount); ++Slot)
		{
			const FWS2ShopOffer& Offer = CachedShopRows[Slot];
			FShopCard& Card = CachedShopCards.AddDefaulted_GetRef();
			Card.Title = FText::FromString(Offer.Label);
			Card.Effect = FText::FromString(Offer.Effect);
			Card.Cost = Offer.Cost;
			Card.bAvailable = Offer.bAvailable;
			Card.bAlreadyEquipped = Offer.bAlreadyEquipped;

			if (Offer.Kind == TEXT("weapon"))
			{
				Card.Kind = FText::FromString(FString::Printf(TEXT("WAFFE · STUFE %d"), Offer.Tier + 1));
				if (const WS2::FWeaponDef* Weapon = Db.FindWeapon(Offer.Id))
				{
					Card.Title = FText::FromString(Weapon->Name);
					if (Offer.Effect.IsEmpty() && Weapon->Tiers.IsValidIndex(Offer.Tier))
					{
						Card.Effect = FText::FromString(DescribeWeaponOffer(Weapon->Tiers[Offer.Tier]));
					}
				}
			}
			else if (Offer.Kind == TEXT("item"))
			{
				Card.Kind = FText::FromString(TEXT("GEGENSTAND"));
				if (const WS2::FItemDef* Item = Db.FindItem(Offer.Id))
				{
					Card.Title = FText::FromString(Item->Name);
					if (Offer.Effect.IsEmpty())
					{
						Card.Effect = FText::FromString(DescribeItemOffer(*Item, Db));
					}
				}
			}
			else if (Offer.Kind == TEXT("stat"))
			{
				Card.Kind = FText::FromString(TEXT("STATWERT"));
			}
		}
	}

	return CachedShopCards.IsValidIndex(Index) && !CachedShopCards[Index].Title.IsEmpty()
		? &CachedShopCards[Index] : nullptr;
}

FText SWS2Hud::ShopPriceText(int32 Index) const
{
	const FShopCard* Card = GetShopCard(Index);
	if (!Card)
	{
		return FText::GetEmpty();
	}
	if (!Card->bAvailable)
	{
		return FText::FromString(Card->bAlreadyEquipped ? TEXT("Bereits ausgerüstet") : TEXT("Nicht verfügbar"));
	}
	if (Card->Cost == INDEX_NONE)
	{
		return FText::GetEmpty();
	}
	if (Card->Cost == 0)
	{
		return FText::FromString(TEXT("Kostenlos"));
	}
	return FText::FromString(FString::Printf(TEXT("%d Material"), Card->Cost));
}

FText SWS2Hud::ShopShortageText(int32 Index) const
{
	const FShopCard* Card = GetShopCard(Index);
	if (!Card || !Card->bAvailable || Card->Cost <= State->Materials)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("%d fehlen"), Card->Cost - State->Materials));
}

FSlateColor SWS2Hud::ShopPriceColor(int32 Index) const
{
	const FShopCard* Card = GetShopCard(Index);
	if (!Card || Card->Cost == INDEX_NONE || !Card->bAvailable)
	{
		return LabelColor;
	}
	if (Card->Cost == 0)
	{
		return RewardColor;
	}
	return Card->Cost > State->Materials ? ValueColor : AccentColor;
}

TSharedRef<SWidget> SWS2Hud::ShopOfferCard(int32 Index)
{
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	return SNew(SOverlay)
		.Visibility_Lambda([this, Index] { return GetShopCard(Index) ? EVisibility::Visible : EVisibility::Collapsed; })
		+ SOverlay::Slot()
		[
			SNew(SButton)
			.IsEnabled_Lambda([this, Index]
			{
				const FShopCard* Card = GetShopCard(Index);
				return Card && Card->bAvailable && Card->Cost >= 0 && Card->Cost <= State->Materials && OnPickShop.IsBound();
			})
			.AccessibleText_Lambda([this, Index]
			{
				const FShopCard* Card = GetShopCard(Index);
				if (!Card)
				{
					return FText::GetEmpty();
				}
				FString Description = FString::Printf(TEXT("%s. %s. %s. %s"),
					*Card->Kind.ToString(), *Card->Title.ToString(), *Card->Effect.ToString(), *ShopPriceText(Index).ToString());
				const FText Shortage = ShopShortageText(Index);
				if (!Shortage.IsEmpty())
				{
					Description += TEXT(". ") + Shortage.ToString();
				}
				return FText::FromString(MoveTemp(Description));
			})
			.ButtonStyle(&ShopButtonStyle())
			.OnClicked_Lambda([this, Index] { OnPickShop.ExecuteIfBound(Index); return FReply::Handled(); })
		]
		// Keep the labels readable when the button itself is disabled.
		+ SOverlay::Slot().Padding(FMargin(16.f, 13.f))
		[
			SNew(SVerticalBox)
			.Visibility(EVisibility::HitTestInvisible)
			.AccessibleParams(FAccessibleWidgetData(EAccessibleBehavior::NotAccessible, EAccessibleBehavior::NotAccessible, false))
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBorder)
					.BorderImage(White)
					.Visibility_Lambda([this, Index]
					{
						const FShopCard* Card = GetShopCard(Index);
						return Card && Card->bAvailable ? EVisibility::HitTestInvisible : EVisibility::Hidden;
					})
					.BorderBackgroundColor(ShopKey)
					.Padding(FMargin(7.f, 2.f))
					[
						SNew(STextBlock)
						.Text(FText::AsNumber(Index + 1))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
						.ColorAndOpacity(AccentColor)
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(7.f, 0.f, 0.f, 0.f)
				[
					SNew(STextBlock)
					.Text_Lambda([this, Index] { const FShopCard* Card = GetShopCard(Index); return Card ? Card->Kind : FText::GetEmpty(); })
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
					.ColorAndOpacity(LabelColor)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this, Index] { const FShopCard* Card = GetShopCard(Index); return Card ? Card->Title : FText::GetEmpty(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 23))
				.ColorAndOpacity(ValueColor)
				.WrapTextAt(bMobileLayout ? 198.f : 326.f)
				.WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
			]
			+ SVerticalBox::Slot().FillHeight(1.f).Padding(0.f, 5.f, 0.f, 10.f)
			[
				SNew(SBox).MinDesiredHeight(52.f).VAlign(VAlign_Top)
				[
					SNew(STextBlock)
					.Text_Lambda([this, Index] { const FShopCard* Card = GetShopCard(Index); return Card ? Card->Effect : FText::GetEmpty(); })
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 18))
					.ColorAndOpacity(ValueColor)
					.WrapTextAt(bMobileLayout ? 198.f : 326.f)
					.WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder)
				.BorderImage(White)
				.BorderBackgroundColor(ShopPanel)
				.Padding(FMargin(10.f, 5.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this, Index] { return ShopPriceText(Index); })
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 19))
						.ColorAndOpacity_Lambda([this, Index] { return ShopPriceColor(Index); })
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 0.f, 0.f)
					[
						SNew(STextBlock)
						.Text_Lambda([this, Index] { return ShopShortageText(Index); })
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
						.ColorAndOpacity(ShortageColor)
					]
				]
			]
		];
}

FString SWS2Hud::GetShopProofSummary() const
{
	if (!State.IsValid() || !State->bShopOpen)
	{
		return FString();
	}

	TArray<FString> Costs;
	TArray<FString> Available;
	TArray<FString> Owned;
	int32 Affordable = 0;
	for (int32 Index = 0; Index < FMath::Min(State->ShopOffers.Num(), ShopSlotCount); ++Index)
	{
		const FShopCard* Card = GetShopCard(Index);
		if (!Card || Card->Cost == INDEX_NONE)
		{
			return FString();
		}
		Costs.Add(FString::FromInt(Card->Cost));
		Available.Add(Card->bAvailable ? TEXT("1") : TEXT("0"));
		Owned.Add(Card->bAlreadyEquipped ? TEXT("1") : TEXT("0"));
		Affordable += Card->bAvailable && Card->Cost <= State->Materials ? 1 : 0;
	}
	return Costs.IsEmpty() ? FString() : FString::Printf(
		TEXT("SHOP HUD mode=%s cards=%d affordable=%d materials=%d costs=%s available=%s owned=%s"),
		State->bLevelUp ? TEXT("levelup") : TEXT("shop"), Costs.Num(), Affordable,
		State->Materials, *FString::Join(Costs, TEXT(",")), *FString::Join(Available, TEXT(",")),
		*FString::Join(Owned, TEXT(",")));
}

FText SWS2Hud::ToastText() const
{
	return State.IsValid() && State->ToastTime > 0.f ? FText::FromString(State->Toast) : FText::GetEmpty();
}

float SWS2Hud::HpPercent() const
{
	return State.IsValid() && State->MaxHp > 0.f ? FMath::Clamp(State->Hp / State->MaxHp, 0.f, 1.f) : 0.f;
}
