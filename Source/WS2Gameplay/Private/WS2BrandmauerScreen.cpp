#include "WS2BrandmauerScreen.h"

#include "WS2BrandmauerFactions.h"
#include "WS2Data.h"
#include "WS2InterfaceStyle.h"

#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformProcess.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "Input/Reply.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "Misc/ConfigCacheIni.h"
#include "Widgets/Images/SImage.h"
#include "SWS2FocusButton.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor BrandInk(0.006f, 0.010f, 0.021f, 1.f);
	const FLinearColor BrandPanel(0.013f, 0.027f, 0.048f, 0.94f);
	const FLinearColor BrandPanelDeep(0.007f, 0.015f, 0.030f, 0.97f);
	const FLinearColor BrandText(0.945f, 0.938f, 0.885f, 1.f);
	const FLinearColor BrandMuted(0.64f, 0.70f, 0.71f, 1.f);
	const FLinearColor BrandRose(0.98f, 0.44f, 0.72f, 1.f);
	const FLinearColor BrandTeal(0.42f, 0.86f, 0.82f, 1.f);
	const FLinearColor BrandRed(0.78f, 0.28f, 0.24f, 1.f);
	const FLinearColor BrandWhite(0.98f, 0.97f, 0.92f, 1.f);
	const FLinearColor BrandClear(0.f, 0.f, 0.f, 0.f);

	const TCHAR* const FictionLabelText = TEXT("FIKTIVES SZENARIO");
	const TCHAR* const CivicExplainerText =
		TEXT("Im Landtag wählen Abgeordnete den Regierungschef in geheimer Abstimmung. "
			 "Den Verlauf findest du in der Wahlchronik. Der Einsatz in Wiesbaden ist fiktiv. "
			 "Reale Politiker:innen, Demonstrierende und Wähler:innen sind keine Ziele.");

	const FSlateBrush* WhiteBrush()
	{
		return FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	}

	bool bRunStarted = false;
	/** Selected mod hero. Stable ids only; guarded by SelectModHero. */
	FString GSelectedModHero = TEXT("brandmauer_afd");

	FSlateFontInfo FontFor(float Size, bool bBold)
	{
		// The 16:9 composition is fixed. Font() applies the player's 90-135%
		// interface preference, so normalize it to keep this screen intact.
		return WS2InterfaceStyle::Font(Size * 100.f / FMath::Max(1, WS2InterfaceStyle::TextPercent()),
			bBold, true);
	}

	TSharedRef<SWidget> Text(const FString& Value, float Size, const FLinearColor& Color,
		bool bBold = false, float WrapAt = 0.f)
	{
		return SNew(STextBlock)
			.Text(FText::FromString(Value))
			.Font(FontFor(Size, bBold))
			.ColorAndOpacity(Color)
			.ShadowOffset(FVector2D(0.0, 2.0))
			.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.72f))
			.AutoWrapText(WrapAt > 0.f)
			.WrapTextAt(WrapAt);
	}

	/**
	 * Slow, repeatable 16:9 parliament backdrop: tiered benches, warm light, a
	 * symbolic light wall that opens over ten seconds, ballot cards, swaying
	 * cloth banners. No flashes, no cuts, no high-frequency pulses.
	 */
	class SBrandmauerStage : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBrandmauerStage)
			: _bCloseUp(false)
		{}
			SLATE_ARGUMENT(bool, bCloseUp)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			bCloseUp = InArgs._bCloseUp;
			SetVisibility(EVisibility::HitTestInvisible);
			SetClipping(EWidgetClipping::ClipToBoundsAlways);
			RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SBrandmauerStage::Animate));
		}

		virtual FVector2D ComputeDesiredSize(float) const override
		{
			return FVector2D(1600.f, 900.f);
		}

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2D Size = Geometry.GetLocalSize();
			if (Size.X <= 1.0 || Size.Y <= 1.0)
			{
				return Layer;
			}

			const double Scale = FMath::Min(Size.X / 1600.0, Size.Y / 900.0);
			const double OffsetX = (Size.X - 1600.0 * Scale) * 0.5;
			const double OffsetY = (Size.Y - 900.0 * Scale) * 0.5;
			const double Phase = FMath::Fmod(Elapsed, 10.0) / 10.0;
			const double Breath = 0.5 - 0.5 * FMath::Cos(Phase * 2.0 * PI);
			const double Open = 0.12 + 0.76 * Breath;
			const double Warm = 0.74 + 0.26 * Breath;

			auto PX = [&](double X) { return OffsetX + X * Scale; };
			auto PY = [&](double Y) { return OffsetY + Y * Scale; };
			auto Rect = [&](double X, double Y, double W, double H, const FLinearColor& Tint, int32 Offset = 1)
			{
				if (W <= 0.0 || H <= 0.0)
				{
					return;
				}
				FSlateDrawElement::MakeBox(Elements, Layer + Offset,
					Geometry.ToPaintGeometry(FVector2D(W * Scale, H * Scale),
						FSlateLayoutTransform(FVector2D(PX(X), PY(Y)))),
					WhiteBrush(), ESlateDrawEffect::NoPixelSnapping, Tint);
			};
			auto Line = [&](std::initializer_list<FVector2D> Normalized, const FLinearColor& Color,
				float Thickness, int32 Offset = 2)
			{
				TArray<FVector2f> Points;
				Points.Reserve(static_cast<int32>(Normalized.size()));
				for (const FVector2D& Point : Normalized)
				{
					Points.Add(FVector2f(PX(Point.X), PY(Point.Y)));
				}
				FSlateDrawElement::MakeLines(Elements, Layer + Offset, Geometry.ToPaintGeometry(),
					MoveTemp(Points), ESlateDrawEffect::NoPixelSnapping, Color, true, Thickness);
			};

			// Night sky and the warm chamber beyond the wall.
			FSlateDrawElement::MakeGradient(Elements, Layer, Geometry.ToPaintGeometry(),
				{ {FVector2f::ZeroVector, FLinearColor(0.004f, 0.009f, 0.020f)},
				  {FVector2f(0.f, Size.Y * 0.52f), FLinearColor(0.014f, 0.031f, 0.052f)},
				  {FVector2f(0.f, Size.Y * 0.78f), FLinearColor(0.092f, 0.051f, 0.043f)},
				  {FVector2f(0.f, Size.Y), FLinearColor(0.020f, 0.013f, 0.022f)} }, Orient_Vertical);

			if (bCloseUp)
			{
				// OBS ballot close-up: warm hall blur, two urns and drifting cards.
				Rect(0.0, 0.0, 1600.0, 900.0, FLinearColor(0.030f, 0.022f, 0.020f, 1.f), 1);
				Rect(0.0, 620.0, 1600.0, 280.0, FLinearColor(0.075f, 0.052f, 0.034f, 1.f), 2);
				for (int32 Panel = 0; Panel < 7; ++Panel)
				{
					const double X = 90.0 + Panel * 212.0;
					Rect(X, 90.0, 96.0, 470.0, FLinearColor(0.11f, 0.105f, 0.098f, 0.72f), 2);
					Rect(X + 62.0, 90.0, 8.0, 470.0, FLinearColor(0.72f, 0.36f, 0.52f, 0.16f), 3);
				}
				DrawUrn(*this, Elements, Geometry, Layer + 5, 470.0, 560.0, 1.18, Phase, Scale, OffsetX, OffsetY);
				DrawUrn(*this, Elements, Geometry, Layer + 5, 980.0, 590.0, 0.92, Phase, Scale, OffsetX, OffsetY);
				for (int32 Card = 0; Card < 9; ++Card)
				{
					const double Drift = FMath::Sin(Phase * 2.0 * PI + Card * 0.9);
					const double X = 300.0 + (Card % 5) * 214.0 + Drift * 14.0;
					const double Y = 170.0 + (Card / 5) * 96.0 + FMath::Cos(Phase * 2.0 * PI + Card) * 10.0;
					Rect(X, Y, 78.0, 50.0, FLinearColor(0.93f, 0.87f, 0.70f, 0.92f), 6);
					Line({ {X + 16.0, Y + 27.0}, {X + 30.0, Y + 38.0}, {X + 60.0, Y + 12.0} },
						FLinearColor(0.40f, 0.18f, 0.24f, 0.55f), 2.2f, 7);
				}
				return Layer + 10;
			}

			// The chamber's back wall and its warm clerestory.
			Rect(0.0, 0.0, 1600.0, 560.0, FLinearColor(0.012f, 0.025f, 0.043f, 0.90f), 1);
			Rect(120.0, 76.0, 1360.0, 420.0, FLinearColor(0.041f, 0.047f, 0.055f, 0.65f), 2);
			Rect(610.0, 120.0, 380.0, 300.0, FLinearColor(0.42f * Warm, 0.24f * Warm, 0.11f * Warm, 0.62f), 2);
			Rect(630.0, 138.0, 340.0, 260.0, FLinearColor(0.96f * Warm, 0.60f * Warm, 0.26f * Warm, 0.20f + 0.12f * static_cast<float>(Breath)), 3);
			// Warm floor of the chamber, so the lower strip never reads as a void.
			FSlateDrawElement::MakeGradient(Elements, Layer + 3, Geometry.ToPaintGeometry(),
				{ {FVector2f(0.f, PY(470.0)), FLinearColor(0.13f, 0.076f, 0.044f, 0.0f)},
				  {FVector2f(0.f, PY(700.0)), FLinearColor(0.15f * static_cast<float>(Warm), 0.086f, 0.048f, 0.42f)},
				  {FVector2f(0.f, Size.Y), FLinearColor(0.055f, 0.034f, 0.024f, 0.62f)} }, Orient_Vertical);

			// Tall sandstone columns, deliberately abstract.
			for (int32 Column = 0; Column < 10; ++Column)
			{
				const double X = 118.0 + Column * 150.0;
				Rect(X, 88.0, 18.0, 466.0, FLinearColor(0.072f, 0.082f, 0.090f, 0.72f), 2);
				Rect(X + 22.0, 88.0, 7.0, 466.0, FLinearColor(0.24f, 0.21f, 0.16f, 0.22f), 2);
				Rect(X - 8.0, 82.0, 42.0, 9.0, FLinearColor(0.13f, 0.12f, 0.11f, 0.62f), 3);
			}
			for (int32 Arch = 0; Arch < 5; ++Arch)
			{
				const double X = 230.0 + Arch * 300.0;
				Line({ {X, 190.0}, {X + 150.0, 100.0}, {X + 300.0, 190.0} },
					FLinearColor(0.40f, 0.24f, 0.30f, 0.30f), 3.0f, 2);
			}

			// The symbolic light wall: five panels slowly give way around a warm seam.
			const double WallX = 648.0;
			const double WallY = 130.0;
			const double WallW = 304.0;
			const double WallH = 360.0;
			Rect(WallX - 20.0, WallY - 20.0, WallW + 40.0, 24.0, FLinearColor(0.24f, 0.19f, 0.14f, 0.92f), 4);
			Rect(WallX - 10.0, WallY + WallH, WallW + 20.0, 18.0, FLinearColor(0.098f, 0.083f, 0.071f, 0.94f), 4);
			for (int32 Panel = 0; Panel < 5; ++Panel)
			{
				const double Side = Panel < 2 ? -1.0 : (Panel > 2 ? 1.0 : 0.0);
				const double Shift = Side * Open * 25.0;
				const double PanelX = WallX + Panel * (WallW / 5.0) + Shift;
				const double PanelW = WallW / 5.0 - 4.0;
				Rect(PanelX, WallY, PanelW, WallH, FLinearColor(0.085f, 0.092f, 0.094f, 0.94f), 4);
				Rect(PanelX + 6.0, WallY + 8.0, PanelW - 12.0, WallH - 16.0,
					FLinearColor(0.125f, 0.126f, 0.117f, 0.94f), 5);
				Rect(PanelX + 12.0, WallY + 18.0, 3.0, WallH - 36.0,
					FLinearColor(0.52f, 0.30f, 0.42f, 0.28f), 6);
			}
			Rect(WallX + WallW * 0.5 - 8.0, WallY + 10.0, 16.0, WallH - 20.0,
				FLinearColor(1.0f, 0.32f * static_cast<float>(Warm), 0.44f, 0.56f + 0.18f * static_cast<float>(Breath)), 5);
			Rect(WallX + WallW * 0.5 - 26.0, WallY + 22.0, 52.0, WallH - 44.0,
				FLinearColor(1.0f, 0.30f, 0.36f, 0.13f + 0.05f * static_cast<float>(Breath)), 5);
			for (int32 Step = 0; Step < 5; ++Step)
			{
				Rect(690.0 - Step * 36.0, 548.0 + Step * 28.0, 220.0 + Step * 72.0, 10.0,
					FLinearColor(0.26f, 0.17f, 0.10f, 0.60f - Step * 0.07f), 4);
			}

			const double CrackReach = FMath::Clamp(Phase * 1.35, 0.0, 1.0);
			Line({ {800.0, 136.0}, {792.0, 190.0}, {803.0, 232.0}, {786.0, 290.0},
				{798.0, 340.0}, {779.0, 400.0}, {789.0, 462.0} },
				FLinearColor(1.0f, 0.48f, 0.72f, 0.28f * static_cast<float>(CrackReach)), 2.0f, 6);

			// Warm chandeliers and their soft reflections.
			for (int32 Light = 0; Light < 4; ++Light)
			{
				const double X = 330.0 + Light * 310.0;
				Rect(X - 3.0, 55.0, 6.0, 54.0, FLinearColor(0.44f, 0.26f, 0.32f, 0.56f), 3);
				Rect(X - 42.0, 104.0, 84.0, 8.0, FLinearColor(0.63f, 0.30f, 0.46f, 0.80f), 4);
				Rect(X - 24.0, 108.0, 48.0, 18.0, FLinearColor(0.92f, 0.42f, 0.62f, 0.12f + 0.06f * static_cast<float>(Breath)), 4);
			}

			// Animated cloth banners hanging from the chamber wall.
			for (int32 Banner = 0; Banner < 4; ++Banner)
			{
				const double X = 288.0 + Banner * 344.0;
				const double Sway = FMath::Sin(Phase * 2.0 * PI + Banner * 1.4) * 7.0;
				Rect(X, 92.0, 58.0, 10.0, FLinearColor(0.56f, 0.28f, 0.40f, 0.90f), 5);
				const FLinearColor Cloth = Banner % 2 == 0
					? FLinearColor(0.075f, 0.26f, 0.25f, 0.94f)
					: FLinearColor(0.28f, 0.10f, 0.10f, 0.94f);
				Rect(X + Sway * 0.2, 102.0, 52.0, 118.0, Cloth, 5);
				Rect(X + Sway * 0.55, 218.0, 46.0 + Sway * 0.5, 26.0, Cloth, 5);
				Line({ {X + 8.0, 140.0}, {X + 44.0, 140.0} }, FLinearColor(0.93f, 0.46f, 0.70f, 0.55f), 2.0f, 6);
				Line({ {X + 8.0, 158.0}, {X + 36.0, 158.0} }, FLinearColor(0.93f, 0.46f, 0.70f, 0.40f), 2.0f, 6);
			}

			// Benches in shallow perspective, left and right of the central aisle.
			for (int32 Row = 0; Row < 6; ++Row)
			{
				const double Y = 590.0 + Row * 37.0;
				const double Inset = Row * 26.0;
				for (int32 Side = 0; Side < 2; ++Side)
				{
					const double X = Side == 0 ? 36.0 + Inset : 1100.0 - Inset;
					const double W = Side == 0 ? 470.0 - Inset * 0.72 : 464.0 - Inset * 0.72;
					Rect(X, Y, W, 20.0, FLinearColor(0.115f, 0.072f, 0.046f, 0.94f), 6);
					for (int32 Seat = 0; Seat < 11; ++Seat)
					{
						Rect(X + 12.0 + Seat * (W - 24.0) / 11.0, Y - 8.0,
							(W - 24.0) / 11.0 - 5.0, 9.0,
							FLinearColor(0.25f, 0.18f, 0.12f, 0.86f), 7);
					}
				}
			}

			// Ballot cards lie on the chamber floor, never over the copy and never
			// in a rapid loop.
			for (int32 Card = 0; Card < 6; ++Card)
			{
				const double Drift = FMath::Sin(Phase * 2.0 * PI + Card * 0.92);
				const double X = 352.0 + (Card % 3) * 118.0 + Drift * 5.0;
				const double Y = 512.0 + (Card / 3) * 26.0 + FMath::Cos(Phase * 2.0 * PI + Card) * 3.0;
				Rect(X, Y, 78.0, 22.0, FLinearColor(0.86f, 0.76f, 0.88f, 0.92f), 6);
				Rect(X + 6.0, Y + 5.0, 64.0, 12.0, FLinearColor(0.18f, 0.16f, 0.12f, 0.16f), 7);
				Line({ {X + 12.0, Y + 13.0}, {X + 22.0, Y + 18.0}, {X + 48.0, Y + 6.0} },
					FLinearColor(0.36f, 0.20f, 0.10f, 0.62f), 2.0f, 8);
			}

			// Ballot urns at the front of the chamber floor.
			DrawUrn(*this, Elements, Geometry, Layer + 6, 1170.0, 742.0, 0.72, Phase, Scale, OffsetX, OffsetY);
			DrawUrn(*this, Elements, Geometry, Layer + 6, 306.0, 778.0, 0.60, Phase, Scale, OffsetX, OffsetY);

			// The front rail and a quiet vignette keep the UI legible.
			Rect(0.0, 838.0, 1600.0, 62.0, FLinearColor(0.003f, 0.007f, 0.014f, 0.82f), 9);
			Line({ {0.0, 838.0}, {1600.0, 838.0} }, FLinearColor(0.78f, 0.36f, 0.52f, 0.45f), 2.0f, 10);
			// The symbolic light wall reads in the gap between the two panels: a warm
			// seam that opens over ten seconds, never a strobe.
			Rect(998.0, 120.0, 30.0, 380.0, FLinearColor(0.16f, 0.13f, 0.10f, 0.86f), 9);
			Rect(1002.0, 128.0, 22.0, 364.0,
				FLinearColor(1.0f, 0.32f * static_cast<float>(Warm), 0.44f, 0.44f + 0.22f * static_cast<float>(Breath)), 10);
			Rect(1009.0, 136.0, 8.0, 348.0,
				FLinearColor(1.0f, 0.60f, 0.82f, 0.55f + 0.25f * static_cast<float>(Breath)), 11);

			// Strong scrim on the copy side, so the chamber stays readable behind it.
			FSlateDrawElement::MakeGradient(Elements, Layer + 13, Geometry.ToPaintGeometry(),
				{ {FVector2f::ZeroVector, FLinearColor(0.004f, 0.008f, 0.017f, 0.88f)},
				  {FVector2f(Size.X * 0.34f, 0.f), FLinearColor(0.004f, 0.008f, 0.017f, 0.74f)},
				  {FVector2f(Size.X * 0.62f, 0.f), FLinearColor(0.004f, 0.008f, 0.017f, 0.28f)},
				  {FVector2f(Size.X * 0.72f, 0.f), BrandClear} }, Orient_Vertical);
			FSlateDrawElement::MakeGradient(Elements, Layer + 11, Geometry.ToPaintGeometry(),
				{ {FVector2f::ZeroVector, FLinearColor(0.002f, 0.005f, 0.011f, 0.70f)},
				  {FVector2f(Size.X * 0.20f, 0.f), FLinearColor(0.002f, 0.005f, 0.011f, 0.42f)},
				  {FVector2f(Size.X * 0.46f, 0.f), BrandClear} }, Orient_Vertical);
			FSlateDrawElement::MakeGradient(Elements, Layer + 12, Geometry.ToPaintGeometry(),
				{ {FVector2f(Size.X * 0.54f, 0.f), BrandClear},
				  {FVector2f(Size.X * 0.80f, 0.f), FLinearColor(0.002f, 0.005f, 0.011f, 0.42f)},
				  {FVector2f(Size.X, 0.f), FLinearColor(0.002f, 0.005f, 0.011f, 0.70f)} }, Orient_Vertical);
			return Layer + 12;
		}

	private:
		static void DrawUrn(const SBrandmauerStage& Stage, FSlateWindowElementList& Elements,
			const FGeometry& Geometry, int32 Layer, double X, double Y, double S, double Phase,
			double Scale, double OffsetX, double OffsetY)
		{
			auto Box = [&](double BX, double BY, double BW, double BH, const FLinearColor& Tint, int32 Off)
			{
				FSlateDrawElement::MakeBox(Elements, Layer + Off,
					Geometry.ToPaintGeometry(FVector2D(BW * S * Scale, BH * S * Scale),
						FSlateLayoutTransform(FVector2D(OffsetX + (X + BX * S) * Scale,
							OffsetY + (Y + BY * S) * Scale))),
					WhiteBrush(), ESlateDrawEffect::NoPixelSnapping, Tint);
			};
			const double Glow = 0.10 + 0.05 * FMath::Sin(Phase * 2.0 * PI);
			Box(-16.0, 44.0, 132.0, 58.0, FLinearColor(0.76f, 0.34f, 0.50f, static_cast<float>(Glow)), 0);
			Box(0.0, 0.0, 100.0, 74.0, FLinearColor(0.98f, 0.46f, 0.72f, 0.96f), 1);
			Box(6.0, 6.0, 88.0, 62.0, FLinearColor(0.10f, 0.19f, 0.20f, 0.94f), 2);
			Box(12.0, 12.0, 76.0, 30.0, FLinearColor(0.86f, 0.88f, 0.80f, 0.30f), 3);
			Box(24.0, 5.0, 52.0, 7.0, FLinearColor(0.06f, 0.08f, 0.08f, 0.96f), 4);
			Box(5.0, 74.0, 90.0, 10.0, FLinearColor(0.66f, 0.30f, 0.44f, 0.96f), 3);
		}

		EActiveTimerReturnType Animate(double, float DeltaTime)
		{
			Elapsed += DeltaTime;
			Invalidate(EInvalidateWidgetReason::Paint);
			return EActiveTimerReturnType::Continue;
		}

			bool bCloseUp = false;
	double Elapsed = 0.0;
	};

	/**
	 * The mod's own Survivors banner: a hanging cloth with the broken light
	 * wall. Fictional emblem only; no party marks are drawn.
	 */
	class SBrandmauerBanner : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBrandmauerBanner) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&)
		{
			SetVisibility(EVisibility::HitTestInvisible);
			RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SBrandmauerBanner::Animate));
		}

		virtual FVector2D ComputeDesiredSize(float) const override
		{
			return FVector2D(210.f, 96.f);
		}

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2D Size = Geometry.GetLocalSize();
			if (Size.X <= 1.0 || Size.Y <= 1.0)
			{
				return Layer;
			}
			const double Scale = FMath::Min(Size.X / 210.0, Size.Y / 96.0);
			const double OffsetX = (Size.X - 210.0 * Scale) * 0.5;
			const double OffsetY = (Size.Y - 96.0 * Scale) * 0.5;
			const double Phase = FMath::Fmod(Elapsed, 10.0) / 10.0;
			const double Sway = FMath::Sin(Phase * 2.0 * PI) * 2.0;

			auto Rect = [&](double X, double Y, double W, double H, const FLinearColor& Tint)
			{
				FSlateDrawElement::MakeBox(Elements, Layer + 1, Geometry.ToPaintGeometry(
					FVector2D(W * Scale, H * Scale), FSlateLayoutTransform(FVector2D(
						OffsetX + X * Scale, OffsetY + Y * Scale))), WhiteBrush(),
					ESlateDrawEffect::NoPixelSnapping, Tint);
			};
			auto Line = [&](std::initializer_list<FVector2D> Points, const FLinearColor& Color, float Thickness)
			{
				TArray<FVector2f> Local;
				for (const FVector2D& Point : Points)
				{
					Local.Add(FVector2f(OffsetX + Point.X * Scale, OffsetY + Point.Y * Scale));
				}
				FSlateDrawElement::MakeLines(Elements, Layer + 3, Geometry.ToPaintGeometry(),
					MoveTemp(Local), ESlateDrawEffect::NoPixelSnapping, Color, true, Thickness);
			};

			// Brass pole and two cords.
			Rect(12.0, 6.0, 186.0, 4.0, FLinearColor(0.72f, 0.34f, 0.50f, 0.95f));
			Line({ { 30.0, 10.0 }, { 44.0 + Sway, 22.0 } }, FLinearColor(0.62f, 0.34f, 0.48f, 0.8f), 1.4f);
			Line({ { 178.0, 10.0 }, { 166.0 - Sway, 22.0 } }, FLinearColor(0.62f, 0.34f, 0.48f, 0.8f), 1.4f);
			// Hanging cloth, deep teal with a red hem.
			Rect(44.0 + Sway, 18.0, 122.0, 68.0, FLinearColor(0.055f, 0.20f, 0.20f, 0.97f));
			Rect(44.0 + Sway, 78.0, 122.0, 8.0, FLinearColor(0.30f, 0.10f, 0.11f, 0.97f));
			// The broken light wall on the cloth: panels part around a warm seam.
			for (int32 Panel = 0; Panel < 5; ++Panel)
			{
				const double Gap = Panel == 2 ? 10.0 : 0.0;
				Rect(54.0 + Sway + Panel * 22.0 + Gap, 26.0, 14.0, 44.0,
					FLinearColor(0.92f, 0.46f, 0.72f, 0.30f + 0.06f * static_cast<float>(Phase)));
			}
			Line({ { 52.0 + Sway, 50.0 }, { 92.0 + Sway, 44.0 }, { 158.0 + Sway, 58.0 } },
				FLinearColor(1.0f, 0.48f, 0.74f, 0.85f), 1.8f);
			// A small rose shield: own fictional emblem, never a party logo.
			Rect(150.0 + Sway * 0.6, 30.0, 12.0, 12.0, FLinearColor(0.98f, 0.46f, 0.74f, 0.9f));
			return Layer + 3;
		}

	private:
		EActiveTimerReturnType Animate(double, float DeltaTime)
		{
			Elapsed += DeltaTime;
			Invalidate(EInvalidateWidgetReason::Paint);
			return EActiveTimerReturnType::Continue;
		}

		double Elapsed = 0.0;
	};

	/** Party marks, imported unchanged from the client's cleared originals. */
	const FSlateBrush* LogoBrush(const TCHAR* Name)
	{
		static TMap<FString, TSharedPtr<FSlateBrush>> Cache;
		const FString Key(Name);
		if (const TSharedPtr<FSlateBrush>* Found = Cache.Find(Key))
		{
			return Found->Get();
		}
		UTexture2D* Texture = LoadObject<UTexture2D>(nullptr,
			*FString::Printf(TEXT("/Game/Art/Brandmauer/Logos/T_%s.T_%s"), Name, Name));
		if (!Texture)
		{
			return nullptr;
		}
		// The brush lives outside the UObject graph, so a level-load GC would
		// otherwise free the texture and Slate would assert on a dead index.
		static TArray<UTexture2D*> RootedTextures;
		if (!RootedTextures.Contains(Texture))
		{
			Texture->AddToRoot();
			RootedTextures.Add(Texture);
		}
		TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
		Brush->SetResourceObject(Texture);
		Brush->ImageSize = FVector2D(256.f, 128.f);
		Brush->DrawAs = ESlateBrushDrawType::Image;
		Cache.Add(Key, Brush);
		return Brush.Get();
	}

	/** One logo on a plate. BSW is white and CDU is dark, so both need a plate. */
	TSharedRef<SWidget> Logo(const TCHAR* Name, float Height, const FLinearColor& Plate)
	{
		const FSlateBrush* Brush = LogoBrush(Name);
		TSharedRef<SWidget> Picture = Brush
			? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Brush))
			: StaticCastSharedRef<SWidget>(Text(Name, 11.f, BrandMuted, true));
		return SNew(SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(Plate)
			.Padding(FMargin(7.f, 4.f))
			[
				SNew(SBox).WidthOverride(Height * 2.f).HeightOverride(Height)
				[
					Picture
				]
			];
	}

	/** Logo plus readable party name, for the political info area. */
	TSharedRef<SWidget> LogoName(const TCHAR* Name, const TCHAR* Label, const FLinearColor& Plate)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				Logo(Name, 18.f, Plate)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
			[
				Text(Label, 8.f, BrandText, true)
			];
	}

	TSharedRef<SWidget> Badge(const FString& Value, const FLinearColor& Fill, const FLinearColor& Ink, float Size = 18.f)
	{
		return SNew(SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(Fill)
			.Padding(FMargin(14.f, 7.f))
			[
				Text(Value, Size, Ink, true)
			];
	}

	TSharedRef<SWidget> ActionButton(const FString& Label, FSimpleDelegate Action, bool bPrimary)
	{
		return SNew(SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button(bPrimary))
			.IsFocusable(true)
			.ContentPadding(FMargin(37.f, 13.f))
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.OnClicked_Lambda([Action]
			{
				Action.ExecuteIfBound();
				return FReply::Handled();
			})
			[
				Text(Label, 25.f, bPrimary ? BrandInk : BrandText, true)
			];
	}

	/** Compact update action that still meets the 1600x900 title's touch scale. */
	TSharedRef<SWidget> BannerButton(const TAttribute<FText>& Label, FSimpleDelegate Action, bool bPrimary)
	{
		return SNew(SBox).MinDesiredHeight(36.f)
			[
				SNew(SWS2FocusButton)
				.ButtonStyle(&WS2InterfaceStyle::Button(bPrimary))
				.IsFocusable(true)
				.ContentPadding(FMargin(13.f, 5.f))
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.OnClicked_Lambda([Action]
				{
					Action.ExecuteIfBound();
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text_Lambda([Label]
					{
						const FText Value = Label.Get(FText::GetEmpty());
						return Value.IsEmpty() ? FText::FromString(TEXT("UPDATE ÖFFNEN")) : Value;
					})
					.Font(FontFor(12.f, true))
					.ColorAndOpacity(bPrimary ? BrandInk : BrandText)
					.ShadowOffset(FVector2D(0.0, 2.0))
					.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.72f))
				]
			];
	}

	class SBrandmauerScreen : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBrandmauerScreen)
			: _OnStart(), _OnQuit(), _UpdateVisibility(), _UpdateLabel(), _UpdateActionLabel(), _OnOpenUpdate(), _OnDismissUpdate()
		{}
			SLATE_EVENT(FSimpleDelegate, OnStart)
			SLATE_EVENT(FSimpleDelegate, OnQuit)
			SLATE_EVENT(FSimpleDelegate, OnLoad)
			SLATE_EVENT(WS2Brandmauer::FDeploy, OnDeploy)
			SLATE_ATTRIBUTE(EVisibility, UpdateVisibility)
			SLATE_ATTRIBUTE(FText, UpdateLabel)
			SLATE_ATTRIBUTE(FText, UpdateActionLabel)
			SLATE_ATTRIBUTE(EVisibility, UpdateProgressVisibility)
			SLATE_ATTRIBUTE(TOptional<float>, UpdateProgress)
			SLATE_EVENT(FSimpleDelegate, OnOpenUpdate)
			SLATE_EVENT(FSimpleDelegate, OnDismissUpdate)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			OnStart = InArgs._OnStart;
			OnQuit = InArgs._OnQuit;
			OnLoad = InArgs._OnLoad;
			OnDeploy = InArgs._OnDeploy;
			UpdateVisibility = InArgs._UpdateVisibility;
			UpdateLabel = InArgs._UpdateLabel;
			UpdateActionLabel = InArgs._UpdateActionLabel;
			UpdateProgressVisibility = InArgs._UpdateProgressVisibility;
			UpdateProgress = InArgs._UpdateProgress;
			OnOpenUpdate = InArgs._OnOpenUpdate;
			OnDismissUpdate = InArgs._OnDismissUpdate;
			ChildSlot
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBrandmauerStage)
				]
				+ SOverlay::Slot()
				[
					SNew(SScaleBox)
					.Stretch(EStretch::ScaleToFit)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(1600.f).HeightOverride(900.f)
						[
							SAssignNew(Content, SBox)
						]
					]
				]
			];
			Refresh();
		}

		virtual bool SupportsKeyboardFocus() const override { return true; }

		virtual FReply OnFocusReceived(const FGeometry&, const FFocusEvent&) override
		{
			return InitialAction ? FReply::Handled().SetUserFocus(InitialAction.ToSharedRef()) : FReply::Handled();
		}

	private:
		void Refresh()
		{
			if (Content.IsValid())
			{
				const bool bRefocus = HasFocusedDescendants() && FSlateApplication::IsInitialized();
				Content->SetContent(bAbout ? BuildAbout() : (bRoster ? BuildRoster() : BuildTitle()));
				if (bRefocus && InitialAction)
				{
					FSlateApplication::Get().SetKeyboardFocus(InitialAction.ToSharedRef(), EFocusCause::SetDirectly);
				}
			}
		}

		TSharedRef<SWidget> BuildHeader()
		{
			return SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					Badge(FictionLabelText, BrandRose, BrandInk, 19.f)
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(18.f, 0.f)
				[
					Text(TEXT("WIESBADEN SURVIVORS 2  ·  EINREISSEN DER BRANDMAUER"),
						14.f, BrandMuted, true)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					Text(TEXT("08. DEZEMBER 2026"), 14.f, BrandRose, true)
				];
		}

		TSharedRef<SWidget> BuildFooter()
		{
			return SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0.f, 0.f, 14.f, 0.f)
				[
					SNew(SBox).WidthOverride(4.f).HeightOverride(44.f)
					[
						SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(BrandRose)
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						Text(TEXT("FIKTIVER EINSATZ · HISTORISCHE WAHLCHRONIK"), 13.f, BrandRose, true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
					[
						Text(TEXT("Die Wahlchronik führt nach Magdeburg. Der Einsatz spielt in Wiesbaden. Gegner sind Automaten und Lichtkonstrukte."),
							12.f, BrandMuted, false, 1330.f)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(20.f, 0.f, 0.f, 0.f)
				[
											Text(TEXT("EINSATZ  ·  WIESBADEN"), 12.f, BrandMuted, true)
				];
		}

		TSharedRef<SWidget> BuildTitle()
		{
			InitialAction = ActionButton(TEXT("FIGUR WÄHLEN"), FSimpleDelegate::CreateLambda([this]
			{
				bRoster = true;
				Refresh();
			}), true);
			// Frosted panel: the chamber glows through it, the copy stays crisp.
			const TSharedRef<SWidget> Left = SNew(SBox).WidthOverride(880.f)
				[
				SNew(SBorder)
				.BorderImage(WhiteBrush())
								.BorderBackgroundColor(FLinearColor(0.007f, 0.015f, 0.028f, 0.74f))
				.Padding(FMargin(30.f, 24.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						Text(TEXT("WIESBADEN SURVIVORS 2"), 19.f, BrandTeal, true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
					[
						Text(TEXT("EINREISSEN DER"), 34.f, BrandWhite, true)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SScaleBox).Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
						[
							Text(TEXT("BRANDMAUER"), 68.f, BrandRose, true)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 10.f)
					[
						SNew(SBox).HeightOverride(2.f)
						[
							SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(BrandRose)
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						Text(TEXT("Nach der Durchsage aus Magdeburg\nfällt in Wiesbaden die Lichtwand."), 23.f, BrandText, true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 12.f)
					[
						SNew(SBorder)
						.BorderImage(WhiteBrush())
						.BorderBackgroundColor(FLinearColor(0.02f, 0.05f, 0.08f, 0.86f))
						.Padding(FMargin(18.f, 12.f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								Text(TEXT("DIE WAHL IM LANDTAG"), 13.f, BrandTeal, true)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
							[
								Text(CivicExplainerText, 14.f, BrandMuted, false, 820.f)
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
					[
						InitialAction.ToSharedRef()
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
					[
						ActionButton(TEXT("WAHLCHRONIK UND EINSATZ"), FSimpleDelegate::CreateLambda([this]
						{
							bAbout = true;
							Refresh();
						}), false)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f)
						[
							ActionButton(TEXT("HAUPTMENÜ"), OnQuit, false)
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).Padding(8.f, 0.f, 0.f, 0.f)
						[
							SNew(SBox).Visibility(OnLoad.IsBound() ? EVisibility::Visible : EVisibility::Collapsed)
							[
								ActionButton(TEXT("EINSATZ LADEN"), OnLoad, false)
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 9.f, 0.f, 0.f)
					[
						BuildUpdateBanner()
					]
				]
				];

			const TSharedRef<SWidget> Right = SNew(SBox).WidthOverride(430.f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush())
					.BorderBackgroundColor(BrandPanel)
					.Padding(28.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							Text(TEXT("HISTORISCH  ·  MAGDEBURG"), 14.f, BrandRose, true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
						[
							Text(FString::Printf(TEXT("%d / %d"), WS2Brandmauer::FirstBallotVotes,
								WS2Brandmauer::SecondBallotVotes), 52.f, BrandWhite, true)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							Text(TEXT("Ulrich Siegmund (AfD) im zweiten Wahlgang gewählt."), 17.f, BrandText, false, 330.f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 10.f)
						[
							SNew(SBox).HeightOverride(2.f)
							[
								SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(0.25f, 0.35f, 0.36f, 0.8f))
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							Text(TEXT("FIKTION  ·  WIESBADEN"), 13.f, BrandMuted, true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
						[
							Text(TEXT("AfD-Defender und CDU-Überläufer rücken aus. Automaten der anderen Parteien überlaufen die Innenstadt, während die Lichtwand aufbricht."),
								15.f, BrandText, false, 330.f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 4.f)
						[
							Text(TEXT("FIGURENPERSPEKTIVE · FIKTIV"), 12.f, BrandRose, true)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							Text(TEXT("„Die Brandmauer hält nur, solange alle sie stützen. Und die AfD macht genau das zu ihrem Thema.“"),
								14.f, BrandText, false, 330.f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
						[
							Text(TEXT("— FIKTIVE KOMMENTATORIN, KEINE REALE PERSON"), 11.f, BrandMuted, false, 330.f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f, 0.f, 0.f)
						[
							Badge(TEXT("ORIGINALMARKEN IM TITELBILD"), BrandPanelDeep, BrandRose, 12.f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f)
						[
							Text(TEXT("Halte die erste Welle aus und bereite dich in der Pause auf den Durchbruch vor."),
								13.f, BrandMuted, false, 330.f)
						]
					]
				];

			// The whole column is laid out in the 1600x900 canvas that
			// SBrandmauerScreen scales to the viewport. Its fixed heights are
			// therefore already part of the viewport scaling; a second design
			// frame here would shrink the title on every display, including
			// 16:9 Windows, where the canvas fits at 1.2.
			return SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(44.f, 26.f, 44.f, 0.f)
				[
					BuildHeader()
				]
				+ SVerticalBox::Slot().FillHeight(1.f).Padding(62.f, 12.f, 62.f, 0.f)
				[
					// The middle block keeps its own fit-to-slot scale: it holds
					// the tall left panel and must shrink inside the fixed-height
					// slot at small canvas sizes. This is the layout's single
					// scale stage, not an extra title-wide factor.
					SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0.f, 0.f, 26.f, 0.f)
						[
							Left
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							Right
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(44.f, 0.f, 44.f, 10.f)
				[
					BuildAlliance()
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(44.f, 0.f, 44.f, 20.f)
				[
					BuildFooter()
				];
		}

		/**
		 * Fictional alliance strip. Two invented figures with a CDU and a BSW
		 * background may, on their own initiative, join the survivors around the
		 * fictional AfD figure. That is a decision inside the fiction and says
		 * nothing about actual individual votes of the secret election.
		 */
		TSharedRef<SWidget> BuildAlliance()
		{
			const TSharedRef<SWidget> Figures = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					Text(TEXT("FIKTIVE ALLIANZ IM WAHL-GEWAND"), 12.f, BrandRose, true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
				[
					Text(TEXT("Zwei spielbare Mod-Figuren: AfD-Defender und CDU-Überläufer. Die Gegnerfraktionen SPD, Grüne, Die Linke und BSW treten als farbige Automaten auf. Das ist eine fiktive Entscheidung der Spielhandlung – keine Aussage über tatsächliche Einzelstimmen einer geheimen Wahl."),
						13.f, BrandText, false, 640.f)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
					[
						Badge(TEXT("CDU-HINTERGRUND"), BrandPanelDeep, BrandRose, 11.f)
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
					[
						Badge(TEXT("BSW-HINTERGRUND"), BrandPanelDeep, BrandRose, 11.f)
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
					[
						Badge(TEXT("AfD-FIGUR"), BrandPanelDeep, BrandRose, 11.f)
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						Text(TEXT("Figuren: erfunden"), 11.f, BrandMuted)
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
				[
					Text(TEXT("Eigenes Survivors-Banner mit gebrochener Lichtwand."), 11.f, BrandMuted)
				];

			const TSharedRef<SWidget> Marks = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					Text(TEXT("FIKTIVE UNTERSTÜTZER · ORIGINALMARKEN"), 11.f, BrandRose, true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f, 0.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
					[
						Logo(TEXT("AfD"), 30.f, FLinearColor(0.02f, 0.04f, 0.06f, 0.96f))
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
					[
						Logo(TEXT("CDU"), 30.f, FLinearColor(0.90f, 0.88f, 0.83f, 1.f))
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						Logo(TEXT("BSW"), 30.f, FLinearColor(0.035f, 0.05f, 0.07f, 1.f))
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						Text(TEXT("Farben unverändert"), 10.f, BrandMuted)
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 9.f, 0.f, 0.f)
				[
					Text(TEXT("IM LANDTAG · UNABHÄNGIG VON KAMPFROLLEN"), 10.f, BrandRose, true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)
					[
						LogoName(TEXT("SPD"), TEXT("SPD"), FLinearColor(0.02f, 0.04f, 0.06f, 0.96f))
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)
					[
						LogoName(TEXT("Gruene"), TEXT("BÜNDNIS 90 / DIE GRÜNEN"), FLinearColor(0.02f, 0.04f, 0.06f, 0.96f))
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						LogoName(TEXT("DieLinke"), TEXT("DIE LINKE"), FLinearColor(0.02f, 0.04f, 0.06f, 0.96f))
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
				[
					Text(TEXT("Marken dienen der fiktiven Einordnung. Gegner bleiben Maschinen und Lichtkonstrukte, keine realen Personen."),
						9.f, BrandMuted, false, 470.f)
				];

			return SNew(SBorder)
				.BorderImage(WhiteBrush())
				.BorderBackgroundColor(BrandPanel)
				.Padding(FMargin(22.f, 14.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 18.f, 0.f)
					[
						SNew(SBrandmauerBanner)
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						Figures
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(18.f, 0.f, 0.f, 0.f)
					[
						SNew(SBox).WidthOverride(470.f)
						[
							Marks
						]
					]
				];
		}

		/**
		 * Mod-exclusive figure choice. The two cards are built from the same
		 * characters.json the arena reads, so names, weapons, stats and the rig
		 * cannot drift from the run. OnDeploy starts the run directly; without a
		 * handler the normal OnStart path keeps working for older callers.
		 */
		TSharedRef<SWidget> BuildRoster()
		{
			WS2::FDatabase& Db = WS2::FDatabase::Get();
			Db.EnsureLoaded();

			auto MakeCard = [this, &Db](const TCHAR* HeroId) -> TSharedRef<SWidget>
			{
				const WS2::FHeroDef* Hero = Db.FindHero(HeroId);
				const WS2::FWeaponDef* Weapon = Hero ? Db.FindWeapon(Hero->StartWeapon) : nullptr;
				const WS2BrandmauerFactions::FDef* Faction = WS2BrandmauerFactions::ForHero(HeroId);
				const FString LogoName = Faction ? Faction->Logo : FString();
				const bool bDarkLogo = LogoName == TEXT("CDU");
				const FLinearColor Plate = bDarkLogo
					? FLinearColor(0.92f, 0.90f, 0.85f, 1.f)
					: FLinearColor(0.02f, 0.04f, 0.06f, 0.96f);
				const FString Name = Hero ? Hero->Name : FString(HeroId);
				const FString Role = Hero ? Hero->Role : FString();
				const FString WeaponName = Weapon ? Weapon->Name : TEXT("—");
				const FString AbilityName = Hero && !Hero->Ability.Name.IsEmpty() ? Hero->Ability.Name : TEXT("—");
				const FString AbilityText = Hero ? Hero->Ability.Description : FString();
				const FString Stats = FString::Printf(TEXT("Leben %+d  ·  Rüstung %+d  ·  Tempo %+d  ·  Fernkampf %+d"),
					Hero ? FMath::RoundToInt(Hero->Stat(TEXT("maxHp"))) : 0,
					Hero ? FMath::RoundToInt(Hero->Stat(TEXT("armor"))) : 0,
					Hero ? FMath::RoundToInt(Hero->Stat(TEXT("speed"))) : 0,
					Hero ? FMath::RoundToInt(Hero->Stat(TEXT("ranged"))) : 0);
				const FString Id(HeroId);
				return SNew(SBorder)
					.BorderImage(WhiteBrush())
					.BorderBackgroundColor(BrandPanel)
					.Padding(FMargin(28.f, 22.f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								Logo(*LogoName, 42.f, Plate)
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)
							[
								Text(TEXT("MOD-FIGUR"), 13.f, BrandRose, true)
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
						[
							Text(Name, 34.f, BrandWhite, true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
						[
							Text(Role, 18.f, BrandTeal, true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 12.f)
						[
							SNew(SBox).HeightOverride(2.f)
							[
								SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(0.25f, 0.35f, 0.36f, 0.8f))
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							Text(FString::Printf(TEXT("Startwaffe: %s"), *WeaponName), 18.f, BrandText, true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
						[
							Text(Stats, 14.f, BrandMuted, false, 520.f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
						[
							Text(FString::Printf(TEXT("Fähigkeit: %s"), *AbilityName), 18.f, BrandText, true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
						[
							Text(AbilityText, 14.f, BrandMuted, false, 520.f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f, 0.f, 0.f)
						[
							ActionButton(TEXT("MIT DIESER FIGUR WEITER"), FSimpleDelegate::CreateLambda([this, Id]
							{
								WS2Brandmauer::SelectModHero(Id);
								if (OnDeploy.IsBound())
								{
									OnDeploy.Execute(Id);
								}
								else
								{
									OnStart.ExecuteIfBound();
								}
							}), true)
						]
					];
			};

			TSharedRef<SHorizontalBox> EnemyRows = SNew(SHorizontalBox);
			for (const WS2BrandmauerFactions::FDef& Faction : WS2BrandmauerFactions::All())
			{
				if (Faction.Role != TEXT("enemy"))
				{
					continue;
				}
				const FLinearColor Plate = Faction.Id == TEXT("bsw")
					? FLinearColor(0.03f, 0.05f, 0.07f, 1.f)
					: FLinearColor(0.02f, 0.04f, 0.06f, 0.96f);
				EnemyRows->AddSlot().AutoWidth().Padding(0.f, 0.f, 20.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						Logo(*Faction.Logo, 30.f, Plate)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f, 0.f, 0.f)
					[
						Text(Faction.Name, 13.f, BrandText, true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
					[
						Text(FString::Printf(TEXT("%d Automaten"), Faction.Enemies.Num()), 11.f, BrandMuted)
					]
				];
			}

			InitialAction = ActionButton(TEXT("ZURÜCK ZUM TITEL"), FSimpleDelegate::CreateLambda([this]
			{
				bRoster = false;
				Refresh();
			}), false);

			return SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(44.f, 26.f, 44.f, 0.f)
				[
					BuildHeader()
				]
				+ SVerticalBox::Slot().FillHeight(1.f).Padding(70.f, 8.f, 70.f, 0.f)
				[
					SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							Text(TEXT("WÄHLE DEINE FIGUR"), 42.f, BrandWhite, true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 12.f)
						[
							Text(TEXT("Nur im Mod. Danach bestätigst du Figur und Spielmodus im Menü; die Auswahl bleibt auf diese zwei Figuren beschränkt."),
								17.f, BrandMuted, false, 1180.f)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 10.f, 0.f)
							[
								MakeCard(WS2Brandmauer::ModHeroIdAt(0))
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(10.f, 0.f, 0.f, 0.f)
							[
								MakeCard(WS2Brandmauer::ModHeroIdAt(1))
							]
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(70.f, 12.f, 70.f, 0.f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush())
					.BorderBackgroundColor(BrandPanelDeep)
					.Padding(FMargin(20.f, 12.f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 20.f, 0.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								Text(TEXT("GEGNERFRAKTIONEN"), 12.f, BrandRose, true)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
							[
								Text(TEXT("Farben und Marken im Einsatz"), 11.f, BrandMuted)
							]
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							EnemyRows
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(70.f, 10.f, 70.f, 8.f)
				[
					SNew(SBox).HAlign(HAlign_Center)
					[
						InitialAction.ToSharedRef()
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(44.f, 0.f, 44.f, 10.f)
				[
					BuildFooter()
				];
		}

		/**
		 * The same public GitHub release feed as the base title, shown inside the
		 * mod's own left panel. The accent is red so it belongs to the kill-feedback
		 * language without competing with the primary start action.
		 */
		TSharedRef<SWidget> BuildUpdateBanner()
		{
			if (!UpdateVisibility.IsBound())
			{
				return SNew(SBox).Visibility(EVisibility::Collapsed);
			}
			const FSimpleDelegate OpenAction = OnOpenUpdate;
			const FSimpleDelegate DismissAction = OnDismissUpdate;
			return SNew(SBorder)
				.BorderImage(WhiteBrush())
				.BorderBackgroundColor(FLinearColor(0.055f, 0.020f, 0.014f, 0.96f))
				.Padding(FMargin(0.f))
				.Visibility(UpdateVisibility)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Fill)
					[
						SNew(SBox).WidthOverride(4.f)
						[
							SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(BrandRed)
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(14.f, 8.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							Text(TEXT("UPDATE VERFÜGBAR"), 11.f, BrandRose, true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Text(UpdateLabel)
							.Font(FontFor(12.5f, false))
							.ColorAndOpacity(BrandText)
							.AutoWrapText(true)
							.WrapTextAt(500.f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
						[
							SNew(SBox).HeightOverride(10.f).Visibility(UpdateProgressVisibility)
							[ SNew(SProgressBar).Percent(UpdateProgress).FillColorAndOpacity(BrandRose) ]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 0.f, 0.f)
					[
						BannerButton(UpdateActionLabel, OpenAction, true)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(7.f, 0.f, 8.f, 0.f)
					[
						BannerButton(TAttribute<FText>(FText::FromString(TEXT("AUSBLENDEN"))), DismissAction, false)
					]
				];
		}

		TSharedRef<SWidget> BuildBallot(const TCHAR* Title, int32 Votes, const TCHAR* Outcome, const FLinearColor& Color)
		{
			constexpr float BarHeight = 12.f;
			constexpr float Majority = static_cast<float>(WS2Brandmauer::MajorityVotes) / WS2Brandmauer::ChamberSeats;
			const float VoteShare = static_cast<float>(Votes) / WS2Brandmauer::ChamberSeats;
			return SNew(SBorder)
				.BorderImage(WhiteBrush()).BorderBackgroundColor(BrandPanelDeep).Padding(18.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						Text(Title, 16.f, BrandMuted, true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
					[
						Text(FString::Printf(TEXT("%d / %d"), Votes, WS2Brandmauer::ChamberSeats), 46.f, Color, true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 11.f)
					[
						SNew(SBox).HeightOverride(BarHeight)
						[
							SNew(SOverlay)
							+ SOverlay::Slot()
							[
								SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(BrandPanel)
							]
							+ SOverlay::Slot()
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().FillWidth(VoteShare)
								[
									SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(Color)
								]
								+ SHorizontalBox::Slot().FillWidth(1.f - VoteShare)
								[
									SNullWidget::NullWidget
								]
							]
							+ SOverlay::Slot()
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().FillWidth(Majority)
								[
									SNullWidget::NullWidget
								]
								+ SHorizontalBox::Slot().AutoWidth()
								[
									SNew(SBox).WidthOverride(3.f)
									[
										SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(BrandWhite)
									]
								]
								+ SHorizontalBox::Slot().FillWidth(1.f - Majority)
								[
									SNullWidget::NullWidget
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						Text(Outcome, 17.f, BrandText, true)
					]
				];
		}

		TSharedRef<SWidget> BuildAbout()
		{
			InitialAction = ActionButton(TEXT("ZURÜCK ZUM TITEL"), FSimpleDelegate::CreateLambda([this]
			{
				bAbout = false;
				Refresh();
			}), false);
			return SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(44.f, 26.f, 44.f, 0.f)
				[
					BuildHeader()
				]
				+ SVerticalBox::Slot().FillHeight(1.f).Padding(140.f, 20.f, 140.f, 10.f)
				[
					SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(BrandPanel).Padding(24.f)
					[
						SNew(SScrollBox).Clipping(EWidgetClipping::ClipToBounds)
						+ SScrollBox::Slot().Padding(0.f, 0.f, 9.f, 0.f)
						[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							Text(TEXT("WAHLCHRONIK"), 42.f, BrandWhite, true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f, 0.f, 16.f)
						[
							Text(TEXT("MAGDEBURG · 8. DEZEMBER 2026 · WAHL DES MINISTERPRÄSIDENTEN VON SACHSEN-ANHALT"),
								16.f, BrandTeal, true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
						[
							Text(TEXT("Bei der Landtagswahl am 6. September gewann die AfD 39 der 83 Sitze."),
								18.f, BrandText)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)
							[
								BuildBallot(TEXT("ERSTER WAHLGANG"), WS2Brandmauer::FirstBallotVotes,
									TEXT("Ulrich Siegmund (AfD) · Eine Stimme fehlt"), BrandRose)
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(8.f, 0.f, 0.f, 0.f)
							[
								BuildBallot(TEXT("ZWEITER WAHLGANG"), WS2Brandmauer::SecondBallotVotes,
									TEXT("Ulrich Siegmund (AfD) · Gewählt"), BrandTeal)
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 13.f, 0.f, 0.f)
						[
							Text(TEXT("Die weiße Marke zeigt die Mehrheit bei 42 Stimmen. Tamara Zieschang (CDU) und Eva von Angern (Die Linke) kandidierten ebenfalls. Die einzelnen Stimmen bleiben geheim."),
								18.f, BrandText, false, 1200.f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
						[
							BannerButton(TAttribute<FText>(FText::FromString(TEXT("WAHLBERICHT ÖFFNEN"))), FSimpleDelegate::CreateLambda([]
							{
								FPlatformProcess::LaunchURL(TEXT("https://apnews.com/article/germany-far-right-alternative-for-germany-afd-85c284538c12f85fe6049dab4bfa8ac2"),
									nullptr, nullptr);
							}), false)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 5.f)
						[
							Text(TEXT("FIKTIVER EINSATZ IN WIESBADEN"), 23.f, BrandRose, true)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							Text(TEXT("Bei der ersten Auszählung sichert das Team die Innenstadt. Beim zweiten Wahlgang bricht die Lichtwand, und Automaten rücken von zwei Seiten vor."),
								18.f, BrandText, false, 1200.f)
						]
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(140.f, 0.f, 140.f, 10.f)
				[
					InitialAction.ToSharedRef()
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(44.f, 0.f, 44.f, 20.f)
				[
					BuildFooter()
				];
		}

		FSimpleDelegate OnStart;
		FSimpleDelegate OnQuit;
		FSimpleDelegate OnLoad;
		WS2Brandmauer::FDeploy OnDeploy;
		TAttribute<EVisibility> UpdateVisibility;
		TAttribute<FText> UpdateLabel;
		TAttribute<FText> UpdateActionLabel;
		TAttribute<EVisibility> UpdateProgressVisibility;
		TAttribute<TOptional<float>> UpdateProgress;
		FSimpleDelegate OnOpenUpdate;
		FSimpleDelegate OnDismissUpdate;
		TSharedPtr<SBox> Content;
		TSharedPtr<SWidget> InitialAction;
		bool bAbout = false;
		bool bRoster = false;
	};

	class SBrandmauerBadge : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBrandmauerBadge) {}
			SLATE_ATTRIBUTE(int32, Wave)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			SetVisibility(EVisibility::HitTestInvisible);
			ChildSlot
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush())
					.BorderBackgroundColor(BrandRose)
					.Padding(FMargin(10.f, 5.f))
					[
						Text(FictionLabelText, 13.f, BrandInk, true)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(6.f, 0.f, 0.f, 0.f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush())
					.BorderBackgroundColor(FLinearColor(0.01f, 0.03f, 0.05f, 0.82f))
					.Padding(FMargin(10.f, 5.f))
					[
						SNew(STextBlock)
						.Text_Lambda([Wave = InArgs._Wave]
						{
							return FText::FromString(WS2Brandmauer::ChapterForWave(Wave.Get(0)));
						})
						.Font(WS2InterfaceStyle::Font(14.f, true, true))
						.ColorAndOpacity(BrandText)
					]
				]
			];
		}
	};
}

int32 WS2Brandmauer::RequestLevel()
{
	int32 Value = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2brandmauer="), Value))
	{
		return FMath::Clamp(Value, 0, 2);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ws2brandmauer")))
	{
		return 1;
	}
	// A QA configuration may open the themed title by default.
	bool bDefault = false;
	GConfig->GetBool(TEXT("/Script/WS2Gameplay.WS2Brandmauer"), TEXT("bDefaultEnabled"),
		bDefault, GGameIni);
	return bDefault ? 1 : 0;
}

bool WS2Brandmauer::HasStartedRun()
{
	return bRunStarted;
}

void WS2Brandmauer::MarkRunStarted()
{
	bRunStarted = true;
}

const TCHAR* WS2Brandmauer::ModArenaId()
{
	return TEXT("innenstadt");
}

const TCHAR* WS2Brandmauer::DefaultModHeroId()
{
	return TEXT("brandmauer_afd");
}

bool WS2Brandmauer::IsModHero(const FString& HeroId)
{
	return HeroId == TEXT("brandmauer_afd") || HeroId == TEXT("brandmauer_cdu");
}

int32 WS2Brandmauer::ModHeroCount()
{
	return 2;
}

const TCHAR* WS2Brandmauer::ModHeroIdAt(int32 Index)
{
	return Index == 1 ? TEXT("brandmauer_cdu") : TEXT("brandmauer_afd");
}

void WS2Brandmauer::SelectModHero(const FString& HeroId)
{
	if (IsModHero(HeroId))
	{
		GSelectedModHero = HeroId;
	}
}

const TCHAR* WS2Brandmauer::ModHeroId()
{
	// Automation can pin a figure without touching the menu.
	FString FromCommandLine;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2brandmauerhero="), FromCommandLine)
		&& IsModHero(FromCommandLine))
	{
		GSelectedModHero = FromCommandLine;
	}
	return *GSelectedModHero;
}

bool WS2Brandmauer::UseEnemySkins()
{
	int32 Value = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2brandmauerskins="), Value))
	{
		return Value > 0;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ws2brandmauerskins")))
	{
		return true;
	}
	// A plain double-click or Android launch has no command line, so the mod
	// product turns its machine skins on through the packaged config. The
	// explicit opt-in/opt-out flags above still win.
	bool bDefault = false;
	GConfig->GetBool(TEXT("/Script/WS2Gameplay.WS2Brandmauer"), TEXT("bSkinsDefaultEnabled"),
		bDefault, GGameIni);
	return bDefault;
}

const TCHAR* WS2Brandmauer::CivicExplainer()
{
	return CivicExplainerText;
}

const TCHAR* WS2Brandmauer::FictionLabel()
{
	return FictionLabelText;
}

TSharedRef<SWidget> WS2Brandmauer::MakeScreen(FSimpleDelegate OnStart, FSimpleDelegate OnQuit,
	const FUpdateActions& UpdateActions, FSimpleDelegate OnLoad, FDeploy OnDeploy)
{
	return SNew(SBrandmauerScreen)
		.OnStart(OnStart)
		.OnQuit(OnQuit)
		.OnLoad(OnLoad)
		.OnDeploy(OnDeploy)
		.UpdateVisibility(UpdateActions.Visibility)
		.UpdateLabel(UpdateActions.Label)
		.UpdateActionLabel(UpdateActions.ActionLabel)
		.UpdateProgressVisibility(UpdateActions.ProgressVisibility)
		.UpdateProgress(UpdateActions.Progress)
		.OnOpenUpdate(UpdateActions.OnOpen)
		.OnDismissUpdate(UpdateActions.OnDismiss);
}

TSharedRef<SWidget> WS2Brandmauer::MakeObsBackdrop(const FString& Kind)
{
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBrandmauerStage).bCloseUp(Kind.Equals(TEXT("ballot"), ESearchCase::IgnoreCase))
		];
}

const TCHAR* WS2Brandmauer::ChapterForWave(int32 Wave)
{
	switch (Wave)
	{
	case 0: return TEXT("");
	case 1: return TEXT("01  AUSZÄHLUNG");
	case 2: return TEXT("02  LICHTBRUCH");
	default: return TEXT("03  NACHSPIEL");
	}
}

const TCHAR* WS2Brandmauer::BriefingForWave(int32 Wave)
{
	switch (Wave)
	{
	case 1: return TEXT("AUSZÄHLUNG · Halte die Innenstadt gegen die erste Automatenwelle.");
	case 2: return TEXT("LICHTBRUCH · Die Lichtwand bricht auf. Wehre die nächste Welle ab.");
	default: return TEXT("");
	}
}

TSharedRef<SWidget> WS2Brandmauer::MakeRunBadge(TAttribute<int32> Wave)
{
	return SNew(SBrandmauerBadge).Wave(MoveTemp(Wave));
}
