#include "WS2Hud.h"
#include "WS2AbilityTuning.h"
#include "WS2ArenaAtmosphere.h"
#include "WS2ArenaRules.h"
#include "WS2BossAbilities.h"
#include "WS2InterfaceStyle.h"
#include "WS2HudLayout.h"

#include "WS2CombatFeel.h"
#include "WS2CoopSignals.h"
#include "WS2CurseLines.h"
#include "WS2DailyShare.h"
#include "WS2Data.h"
#include "WS2Dart.h"
#include "WS2EvadeFeel.h"
#include "WS2FirstSteps.h"
#include "WS2FlowFeel.h"
#include "WS2StageOneFeel.h"
#include "WS2RunDamage.h"
#include "WS2RunModes.h"
#include "WS2RunProgress.h"
#include "WS2UpgradeFeel.h"
#include "WS2WeaponFusion.h"

#include "Brushes/SlateColorBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Slate/SGameLayerManager.h"
#include "UObject/StrongObjectPtr.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Accessibility/SlateWidgetAccessibleTypes.h"
#include "Widgets/Images/SImage.h"
#include "SWS2FocusButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Hud, Log, All);

namespace
{
	UTexture2D* LoadCatalogIcon(const TCHAR* Folder, const FString& Id)
	{
		const FString Filename = FPaths::ProjectContentDir() / TEXT("Data/Icons") / Folder / (Id.ToLower() + TEXT(".png"));
		return FPaths::FileExists(Filename) ? FImageUtils::ImportFileAsTexture2D(Filename) : nullptr;
	}

	const FLinearColor LabelColor(0.56f, 0.66f, 0.77f, 1.f);
	const FLinearColor ValueColor(0.94f, 0.97f, 1.f, 1.f);
	const FLinearColor AccentColor = WS2InterfaceStyle::Accent;
	const FLinearColor CatchUpWarningColor = WS2CombatReadability::MarkerStyle(
		WS2CombatReadability::EMarker::EnemyAttack).AlertColor;
	const FLinearColor PanelColor(0.008f, 0.033f, 0.066f, 0.75f);
	const FLinearColor ShopPanel(0.009f, 0.037f, 0.064f, 0.97f);
	const FLinearColor ShopTile(0.025f, 0.090f, 0.132f, 1.f);
	const FLinearColor ShopKey(0.022f, 0.143f, 0.178f, 1.f);
	const FLinearColor RewardColor(0.48f, 0.90f, 0.69f, 1.f);
	constexpr double ShopSlapFlashSeconds = 0.23;
	constexpr double MaterialOrbFlightSeconds = 0.39;
	constexpr double MaterialOrbSpacingSeconds = 0.044;
	constexpr double MaterialArrivalSeconds = 0.15;
	constexpr int32 MaxMaterialFlights = 8;
	const FLinearColor ShortageColor(1.f, 0.62f, 0.53f, 1.f);
	const FLinearColor ResultShade(0.005f, 0.014f, 0.023f, 0.72f);

	FString WrapHudTextToWidth(const FString& Text, const FSlateFontInfo& Font, float MaxWidth)
	{
		if (Text.IsEmpty() || MaxWidth <= 0.f || !FSlateApplication::IsInitialized())
		{
			return Text;
		}
		const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		TArray<FString> Words;
		Text.ParseIntoArray(Words, TEXT(" "), true);
		FString Out;
		FString Line;
		for (const FString& Word : Words)
		{
			const FString Candidate = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
			if (!Line.IsEmpty() && Measure->Measure(Candidate, Font).X > MaxWidth)
			{
				if (!Out.IsEmpty())
				{
					Out += TEXT("\n");
				}
				Out += Line;
				Line = Word;
			}
			else
			{
				Line = Candidate;
			}
		}
		if (!Line.IsEmpty())
		{
			if (!Out.IsEmpty())
			{
				Out += TEXT("\n");
			}
			Out += Line;
		}
		return Out;
	}

	float MeasureWrappedHudTextHeight(const FString& WrappedText, const FSlateFontInfo& Font)
	{
		if (WrappedText.IsEmpty() || !FSlateApplication::IsInitialized())
		{
			return 0.f;
		}
		TArray<FString> Lines;
		WrappedText.ParseIntoArray(Lines, TEXT("\n"), false);
		const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		// Slate's wrapped STextBlock under-measures multi-line height above 100 %
		// text on the scaled desktop result panel (SScaleBox, down-only). Measure
		// one glyph row and reserve the full Slate line step (about 2x the glyph
		// box, plus a small margin) for every wrapped line. The touch result
		// panel scrolls at design size and needs no reserve.
		const float GlyphHeight = FMath::Max(1.f, static_cast<float>(Measure->Measure(TEXT("Ag"), Font).Y));
		return FMath::CeilToFloat(GlyphHeight * FMath::Max(1, Lines.Num()) * 2.25f) + 6.f;
	}
	const FLinearColor ResultPanelColor(0.015f, 0.027f, 0.042f, 0.99f);
	constexpr int32 ShopSlotCount = WS2::MerchantOfferCount;
	// Mobile picks its logical shop width from the viewport so the ScaleBox
	// fills the usable screen instead of staying a small panel in the middle.
	constexpr float ShopDesktopWidth = 1180.f;
	constexpr float ShopPanelInset = 48.f;
	constexpr float ShopMobilePanelInset = 16.f;
	constexpr float ShopMobileVerticalInset = 3.f;
	constexpr float ShopCardGap = 12.f;
	constexpr float ShopCardTextInset = 16.f;

	/** Horizontal swipe/drag area for the one-row mobile recipe pager. */
	class SWS2RecipeSwipePanel final : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2RecipeSwipePanel) : _SwipeThreshold(64.f) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
			SLATE_EVENT(FSimpleDelegate, OnSwipeLeft)
			SLATE_EVENT(FSimpleDelegate, OnSwipeRight)
			SLATE_ARGUMENT(float, SwipeThreshold)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			OnSwipeLeft = InArgs._OnSwipeLeft;
			OnSwipeRight = InArgs._OnSwipeRight;
			SwipeThreshold = InArgs._SwipeThreshold;
			ChildSlot[InArgs._Content.Widget];
		}

		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event) override
		{
			if (Event.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
			SwipeStart = Event.GetScreenSpacePosition();
			bSwipeTracking = true;
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}

		virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent& Event) override
		{
			if (!bSwipeTracking) return FReply::Unhandled();
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event) override
		{
			if (!bSwipeTracking) return FReply::Unhandled();
			bSwipeTracking = false;
			const FVector2D Delta = Event.GetScreenSpacePosition() - SwipeStart;
			if (FMath::Abs(Delta.X) >= FMath::Abs(Delta.Y))
			{
				if (Delta.X <= -SwipeThreshold) OnSwipeLeft.ExecuteIfBound();
				else if (Delta.X >= SwipeThreshold) OnSwipeRight.ExecuteIfBound();
			}
			return FReply::Handled().ReleaseMouseCapture();
		}

		virtual void OnMouseCaptureLost(const FCaptureLostEvent&) override
		{
			bSwipeTracking = false;
		}

	private:
		FSimpleDelegate OnSwipeLeft;
		FSimpleDelegate OnSwipeRight;
		FVector2D SwipeStart = FVector2D::ZeroVector;
		float SwipeThreshold = 64.f;
		bool bSwipeTracking = false;
	};

	/** Bright phase-switch ticks painted on top of the boss health bar. */
	class SWS2BossPhaseMarks final : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2BossPhaseMarks) {}
			SLATE_ATTRIBUTE(TArray<float>, Marks)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			Marks = InArgs._Marks;
			ForceVolatile(true);
		}

	private:
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& DrawElements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const TArray<float> Values = Marks.Get();
			const FVector2D Size = Geometry.GetLocalSize();
			if (Values.IsEmpty() || Size.X <= 0.f || Size.Y <= 0.f) return Layer;
			const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
			const float BarHeight = static_cast<float>(Size.Y) + 2.f;
			int32 Painted = Layer;
			for (const float At : Values)
			{
				if (!(At > 0.f && At < 1.f)) continue;
				const float X = static_cast<float>(Size.X) * At;
				FSlateDrawElement::MakeBox(DrawElements, ++Painted,
					Geometry.ToPaintGeometry(FVector2f(6.f, BarHeight), FSlateLayoutTransform(FVector2f(X - 3.f, -1.f))),
					White, ESlateDrawEffect::None, FLinearColor(0.03f, 0.04f, 0.06f, 0.92f));
				FSlateDrawElement::MakeBox(DrawElements, ++Painted,
					Geometry.ToPaintGeometry(FVector2f(2.f, BarHeight), FSlateLayoutTransform(FVector2f(X - 1.f, -1.f))),
					White, ESlateDrawEffect::None, FLinearColor(1.f, 0.93f, 0.62f, 1.f));
			}
			return Painted;
		}

		TAttribute<TArray<float>> Marks;
	};

	FString FormatCooldown(float Cooldown)
	{
		FString Seconds = FString::Printf(TEXT("%.2f"), Cooldown);
		Seconds.ReplaceInline(TEXT("."), TEXT(","));
		return Seconds;
	}

	/** One decimal place, rounded up, with the German comma. */
	FString FormatTenthsSeconds(float Seconds)
	{
		const int32 Tenths = FMath::CeilToInt(FMath::Max(0.f, Seconds) * 10.f);
		return FString::Printf(TEXT("%d,%d s"), Tenths / 10, Tenths % 10);
	}

	/**
	 * Single German number formatter for the HUD. Fixed decimals keep the card
	 * texts unchanged; trimming turns "0.65" into "0,65" and "10.00" into "10"
	 * for the shop comparison rows.
	 */
	FString FormatGermanFloat(float Value, int32 Decimals, bool bTrimTrailingZeros = false)
	{
		const int32 Places = FMath::Clamp(Decimals, 0, 2);
		FString Text;
		if (Places <= 0) Text = FString::Printf(TEXT("%.0f"), Value);
		else if (Places == 1) Text = FString::Printf(TEXT("%.1f"), Value);
		else Text = FString::Printf(TEXT("%.2f"), Value);
		if (bTrimTrailingZeros)
		{
			while (Text.EndsWith(TEXT("0"))) Text.LeftChopInline(1);
			if (Text.EndsWith(TEXT("."))) Text.LeftChopInline(1);
			if (Text == TEXT("-0")) Text = TEXT("0");
		}
		Text.ReplaceInline(TEXT("."), TEXT(","));
		return Text;
	}

	FString WeaponKindLabel(const FString& Kind)
	{
		if (Kind == TEXT("melee")) return TEXT("Nahkampf");
		if (Kind == TEXT("aura")) return TEXT("Aura");
		if (Kind == TEXT("hitscan")) return TEXT("Strahl");
		if (Kind == TEXT("stream")) return TEXT("Wasserstrahl");
		if (Kind == TEXT("cone")) return TEXT("Kegel");
		if (Kind == TEXT("chain")) return TEXT("Kettenblitz");
		if (Kind == TEXT("projectile")) return TEXT("Geschoss");
		if (Kind == TEXT("charge")) return TEXT("Ladung");
		return Kind;
	}

	FString DescribeItemOffer(const WS2::FItemDef& Item, const WS2::FDatabase& Db)
	{
		TArray<FString> Effects;
		for (const WS2::FStatDef& Stat : Db.Stats)
		{
			if (const float* Value = Item.Stats.Find(Stat.Id))
			{
				if (Stat.Id == TEXT("abilityCdMod") && *Value > 0.f)
				{
					const float Reduction = 100.f * (1.f - WS2AbilityTuning::CooldownFactor(*Value));
					Effects.Add(FString::Printf(TEXT("bis zu %.0f %% weniger Abklingzeit"), Reduction));
					continue;
				}
				Effects.Add(FString::Printf(TEXT("%+.0f%s %s"), *Value, *Stat.Unit, *Stat.Name));
			}
		}
		return FString::Join(Effects, TEXT("  ·  "));
	}

	FVector2D PlayerMarkerAnchor(const FVector2D& Position, const FVector2D& Size, double Unit)
	{
		const double MarginX = FMath::Min(24.0 * Unit, Size.X * 0.5);
		const double MarginY = FMath::Min(33.0 * Unit, Size.Y * 0.5);
		return FVector2D(FMath::Clamp(Position.X * Size.X, MarginX, Size.X - MarginX),
			FMath::Clamp(Position.Y * Size.Y, MarginY, Size.Y - MarginY));
	}

	FBox2D PlaceBullseyeLabel(const FBox2D& View, const FBox2D& Impact, const FBox2D& Marker,
		const FVector2D& TextSize, double Gap)
	{
		const FVector2D Half = TextSize * 0.5;
		const FVector2D Center = Impact.GetCenter();
		const FVector2D Choices[] = {
			{Center.X, Impact.Min.Y - Gap - Half.Y},
			{Center.X, Impact.Max.Y + Gap + Half.Y},
			{Impact.Max.X + Gap + Half.X, Center.Y},
			{Impact.Min.X - Gap - Half.X, Center.Y},
		};
		const FVector2D MinCenter = View.Min + Half;
		const FVector2D MaxCenter(FMath::Max(MinCenter.X, View.Max.X - Half.X),
			FMath::Max(MinCenter.Y, View.Max.Y - Half.Y));
		double LeastOverlap = TNumericLimits<double>::Max();
		FBox2D Best;
		for (const FVector2D& Choice : Choices)
		{
			const FVector2D Fit(FMath::Clamp(Choice.X, MinCenter.X, MaxCenter.X),
				FMath::Clamp(Choice.Y, MinCenter.Y, MaxCenter.Y));
			const FBox2D Label(Fit - Half, Fit + Half);
			const double Overlap = Label.Overlap(Impact).GetArea()
				+ (Marker.bIsValid ? 2.0 * Label.Overlap(Marker).GetArea() : 0.0);
			if (Overlap < LeastOverlap)
			{
				Best = Label;
				LeastOverlap = Overlap;
			}
			if (Overlap <= 0.0)
			{
				break;
			}
		}
		return Best;
	}

	class SWS2AbilityTelegraphs final : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2AbilityTelegraphs) {}
			SLATE_EVENT(FWS2GatherAbilityPaths, GatherAbilityPaths)
			SLATE_ARGUMENT(EWS2AbilityPathLayer, PathLayer)
			SLATE_ATTRIBUTE(TOptional<FVector2D>, LocalPlayerMarker)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			GatherAbilityPaths = InArgs._GatherAbilityPaths;
			PathLayer = InArgs._PathLayer;
			LocalPlayerMarker = InArgs._LocalPlayerMarker;
			ForceVolatile(true);
		}

	private:
		FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

		int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& DrawElements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			TArray<FWS2AbilityScreenPath> Paths;
			GatherAbilityPaths.ExecuteIfBound(Paths, PathLayer);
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
				if (!Path.Label.IsEmpty() && !Path.Points.IsEmpty())
				{
					FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", FMath::RoundToInt(19.f * Unit));
					Font.OutlineSettings.OutlineSize = FMath::Max(1, FMath::RoundToInt(2.f * Unit));
					Font.OutlineSettings.OutlineColor = FLinearColor(0.012f, 0.02f, 0.032f, Path.Tint.A);
					const FVector2D TextSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Path.Label, Font);
					FVector2D TopLeft = FVector2D(Path.Points[0]) - FVector2D(TextSize.X * 0.5, TextSize.Y);
					if (Path.Label == TEXT("BULLSEYE"))
					{
						const FVector2D ViewSize(Size);
						const double Inset = FMath::Min(6.0 * Unit, 0.25 * FMath::Min(ViewSize.X, ViewSize.Y));
						const FVector2D Padding(Inset, Inset);
						const FBox2D View(Padding, ViewSize - Padding);
						const TOptional<FVector2D> PlayerPosition = LocalPlayerMarker.Get(TOptional<FVector2D>());
						FBox2D Marker(ForceInit);
						if (PlayerPosition.IsSet())
						{
							const FVector2D Anchor = PlayerMarkerAnchor(PlayerPosition.GetValue(), ViewSize, Unit);
							Marker = FBox2D(Anchor + FVector2D(-27.0, -36.0) * Unit,
								Anchor + FVector2D(27.0, 23.0) * Unit);
						}
						const FBox2D& Subject = Path.LabelSubjectBounds;
						const FVector2D Anchor = FVector2D(Path.Points[0]) + FVector2D(0.0, 22.0 * Unit);
						const FBox2D Impact = Subject.bIsValid
							? FBox2D(Subject.Min * ViewSize, Subject.Max * ViewSize) : FBox2D(Anchor, Anchor);
						const double Outline = Font.OutlineSettings.OutlineSize;
						const FBox2D Label = PlaceBullseyeLabel(View, Impact, Marker,
							TextSize + FVector2D(Outline * 2.0, Outline * 2.0), 5.0 * Unit);
						TopLeft = Label.Min + FVector2D(Outline, Outline);
						TraceBullseyeLayout(View, Label, Impact, Marker, DpiScale);
					}
					if (Path.DangerKind > 0 && !Path.bBossGuideArrow)
					{
						// Shape pips beside the danger label: distinguishes kinds
						// without relying on colour, even on a small touch screen.
						const int32 Pattern = FMath::Max(0, Path.DangerPattern);
						const int32 Pips = 1 + (Pattern % 4);
						const float PipWidth = FMath::Max(1.6f, 2.2f * Unit);
						const float PipGap = 4.0f * Unit;
						const float PipHeight = FMath::Max(6.0f, TextSize.Y * 0.52f);
						const float PipTop = TopLeft.Y + TextSize.Y * 0.24f;
						const float StartX = TopLeft.X - (Pips * (PipWidth + PipGap)) - 2.0f * Unit;
						for (int32 Pip = 0; Pip < Pips; ++Pip)
						{
							const float X = StartX + Pip * (PipWidth + PipGap);
							TArray<FVector2f> Line;
							Line.Emplace(X, PipTop);
							Line.Emplace(X, PipTop + PipHeight);
							FSlateDrawElement::MakeLines(DrawElements, Layer, PaintGeometry, Line,
								ESlateDrawEffect::NoPixelSnapping, FLinearColor(0.012f, 0.02f, 0.032f, Path.Tint.A),
								true, PipWidth + 2.0f * Unit);
							FSlateDrawElement::MakeLines(DrawElements, Layer + 1, PaintGeometry, MoveTemp(Line),
								ESlateDrawEffect::NoPixelSnapping, Path.Tint, true, PipWidth);
						}
					}
					FSlateDrawElement::MakeText(DrawElements, Layer + 1,
						Geometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(TopLeft)),
						Path.Label, Font, ESlateDrawEffect::NoPixelSnapping, Path.Tint);
					continue;
				}
				const bool bBossWarning = Path.BossSerial > 0;
				const bool bDangerArrow = Path.DangerKind > 0 && !bBossWarning;
				const float Opacity = Path.Tint.A * (Path.bAccent && !bBossWarning && !bDangerArrow ? 0.58f : 1.f);
				float LineWidth = bBossWarning ? (Path.bAccent ? 1.7f : 2.6f) : (bDangerArrow ? 2.7f : (Path.bAccent ? 1.1f : 2.f));
				if (bBossWarning)
				{
					// Dashed boss warnings breathe in width; ReduceFlash lowers the pulse
					// but never touches the readable base stroke or the dark outline.
					const float PulseScale = WS2CombatReadability::IntensityScale(
						WS2CombatReadability::EMarker::BossAttack, WS2InterfaceStyle::ReduceFlashEnabled());
					const float Pulse = FMath::Sin(static_cast<float>(FPlatformTime::Seconds()) * 8.5f);
					LineWidth *= 1.f + 0.10f * PulseScale * Pulse;
				}
				const float Thickness = (PathLayer == EWS2AbilityPathLayer::LocalBlade ? 2.8f : LineWidth) * Unit;
				const FLinearColor EdgeColor = bBossWarning
					? WS2CombatReadability::MarkerStyle(WS2CombatReadability::EMarker::BossAttack).Outline
					: FLinearColor(0.012f, 0.020f, 0.032f);
				const FLinearColor Edge(EdgeColor.R, EdgeColor.G, EdgeColor.B, Opacity);
				Path.Tint.A = Opacity;
				if ((bBossWarning && !Path.bAccent) || (bDangerArrow && (Path.DangerPattern % 2 == 0)))
				{
					const float DashLength = (bBossWarning ? 12.f : 9.f) * Unit * DpiScale;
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

		void TraceBullseyeLayout(const FBox2D& View, const FBox2D& Label, const FBox2D& Impact,
			const FBox2D& Marker, double DpiScale) const
		{
			static const FString TracePath = []
			{
				FString Path;
				FParse::Value(FCommandLine::Get(), TEXT("ws2bullseyelayout="), Path);
				if (!Path.IsEmpty())
				{
					IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
				}
				return Path;
			}();
			if (TracePath.IsEmpty())
			{
				return;
			}
			const double Now = FPlatformTime::Seconds();
			if (Now < NextLayoutTrace)
			{
				return;
			}
			NextLayoutTrace = Now + 0.12;
			const auto PixelBounds = [DpiScale](const FBox2D& Box)
			{
				return FString::Printf(TEXT("%.1f,%.1f,%.1f,%.1f"), Box.Min.X * DpiScale, Box.Min.Y * DpiScale,
					Box.Max.X * DpiScale, Box.Max.Y * DpiScale);
			};
			const bool bFits = View.Min.X <= Label.Min.X && View.Min.Y <= Label.Min.Y
				&& Label.Max.X <= View.Max.X && Label.Max.Y <= View.Max.Y;
			const FString Line = FString::Printf(
				TEXT("BULLSEYE LAYOUT frame=%llu time=%.6f view=%s label=%s impact=%s marker=%s fits=%d markerOverlap=%d impactOverlap=%d\n"),
				static_cast<uint64>(GFrameCounter), Now, *PixelBounds(View), *PixelBounds(Label), *PixelBounds(Impact),
				Marker.bIsValid ? *PixelBounds(Marker) : TEXT("none"), bFits ? 1 : 0,
				Marker.bIsValid && Label.Overlap(Marker).GetArea() > 0.0 ? 1 : 0,
				Label.Overlap(Impact).GetArea() > 0.0 ? 1 : 0);
			FFileHelper::SaveStringToFile(Line, *TracePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
				&IFileManager::Get(), EFileWrite::FILEWRITE_Append);
		}

		FWS2GatherAbilityPaths GatherAbilityPaths;
		EWS2AbilityPathLayer PathLayer = EWS2AbilityPathLayer::World;
		TAttribute<TOptional<FVector2D>> LocalPlayerMarker;
		mutable double NextLayoutTrace = 0.0;
	};

	class SWS2PlayerMarker final : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2PlayerMarker) {}
			SLATE_ATTRIBUTE(TOptional<FVector2D>, ViewportPosition)
			SLATE_ATTRIBUTE(TOptional<FVector2D>, HeadPosition)
			SLATE_ATTRIBUTE(FString, SpeechText)
			SLATE_ATTRIBUTE(float, HealthPercent)
			SLATE_ATTRIBUTE(bool, PlayerDown)
			SLATE_ATTRIBUTE(FString, PlayerName)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			ViewportPosition = InArgs._ViewportPosition;
			HeadPosition = InArgs._HeadPosition;
			SpeechText = InArgs._SpeechText;
			HealthPercent = InArgs._HealthPercent;
			PlayerDown = InArgs._PlayerDown;
			PlayerName = InArgs._PlayerName;
			PreloadCurseIcons();
			ForceVolatile(true);
		}

		private:
		// The four Meshy emblems are decoded and uploaded once when the HUD is
		// constructed, never inside OnPaint. The widget owns the UTextures through
		// TStrongObjectPtr, so there is no AddToRoot lifetime leak.
		void PreloadCurseIcons()
		{
			for (int32 Index = 1; Index <= WS2Curses::Count; ++Index)
			{
				const FString Filename = FPaths::ProjectContentDir() / TEXT("Data/Icons/Curses")
					/ FString::Printf(TEXT("curse_%02d.png"), Index);
				if (!FPaths::FileExists(Filename))
				{
					continue;
				}
				UTexture2D* Texture = FImageUtils::ImportFileAsTexture2D(Filename);
				if (!Texture)
				{
					continue;
				}
				CurseTextures[Index - 1].Reset(Texture);
				TUniquePtr<FSlateBrush> Brush = MakeUnique<FSlateBrush>();
				Brush->SetResourceObject(Texture);
				Brush->DrawAs = ESlateBrushDrawType::Image;
				Brush->Tiling = ESlateBrushTileType::NoTile;
				Brush->ImageSize = FVector2D(Texture->GetSizeX(), Texture->GetSizeY());
				CurseBrushes[Index - 1] = MoveTemp(Brush);
			}
		}

		const FSlateBrush* CurseBrush(int32 Index) const
		{
			return Index >= 1 && Index <= WS2Curses::Count ? CurseBrushes[Index - 1].Get() : nullptr;
		}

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
			const FVector2f Anchor(PlayerMarkerAnchor(Position.GetValue(), FVector2D(Size), Unit));
			FVector2f HeadAnchor = Anchor;
			if (const TOptional<FVector2D> Head = HeadPosition.Get(TOptional<FVector2D>()); Head.IsSet())
			{
				HeadAnchor = FVector2f(PlayerMarkerAnchor(Head.GetValue(), FVector2D(Size), Unit));
			}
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

			// WoW-style nameplate health bar above the head: framed bar, green to
			// yellow to red, pulsing below 25 %, empty while the player is down.
			{
				const float Pct = FMath::Clamp(PlayerDown.Get(false) ? 0.f : HealthPercent.Get(1.f), 0.f, 1.f);
				const float BarW = 92.f * Unit;
				const float BarH = 12.f * Unit;
				const float Border = 2.f * Unit;
				const FVector2D BarTopLeft(HeadAnchor.X - BarW * 0.5f, HeadAnchor.Y - 30.f * Unit);
				const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
				FLinearColor Fill(0.22f, 0.78f, 0.24f, 1.f);
				if (Pct < 0.55f) Fill = FLinearColor(0.92f, 0.76f, 0.16f, 1.f);
				if (Pct < 0.25f)
				{
					const float Pulse = 0.5f + 0.5f * FMath::Sin(static_cast<float>(FPlatformTime::Seconds()) * 9.f);
					Fill = FLinearColor(0.95f, 0.16f + 0.10f * Pulse, 0.12f, 1.f);
				}
				FSlateDrawElement::MakeBox(DrawElements, Layer,
					Geometry.ToPaintGeometry(FVector2f(BarW, BarH), FSlateLayoutTransform(FVector2f(BarTopLeft))),
					White, ESlateDrawEffect::NoPixelSnapping, FLinearColor(0.015f, 0.012f, 0.012f, 0.96f));
				FSlateDrawElement::MakeBox(DrawElements, Layer + 1,
					Geometry.ToPaintGeometry(FVector2f(BarW - Border * 2.f, BarH - Border * 2.f),
						FSlateLayoutTransform(FVector2f(BarTopLeft.X + Border, BarTopLeft.Y + Border))),
					White, ESlateDrawEffect::NoPixelSnapping, FLinearColor(0.08f, 0.07f, 0.07f, 0.96f));
				const float FillW = (BarW - Border * 2.f) * Pct;
				if (FillW > 0.1f)
				{
					const float FillH = BarH - Border * 2.f;
					FSlateDrawElement::MakeBox(DrawElements, Layer + 2,
						Geometry.ToPaintGeometry(FVector2f(FillW, FillH),
							FSlateLayoutTransform(FVector2f(BarTopLeft.X + Border, BarTopLeft.Y + Border))),
						White, ESlateDrawEffect::NoPixelSnapping, Fill);
					// Soft top highlight gives the bar the classic bevelled nameplate look.
					FSlateDrawElement::MakeBox(DrawElements, Layer + 3,
						Geometry.ToPaintGeometry(FVector2f(FillW, FillH * 0.42f),
							FSlateLayoutTransform(FVector2f(BarTopLeft.X + Border, BarTopLeft.Y + Border))),
						White, ESlateDrawEffect::NoPixelSnapping, FLinearColor(1.f, 1.f, 1.f, 0.20f));
				}
				// Percent inside the bar and the hero name above it.
				const FSlateFontInfo PctFont = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), FMath::Max(7, FMath::RoundToInt(9.f * Unit)));
				const FString PctText = FString::Printf(TEXT("%d %%"), FMath::RoundToInt(Pct * 100.f));
				const FVector2D PctSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(PctText, PctFont);
				FSlateDrawElement::MakeText(DrawElements, Layer + 4,
					Geometry.ToPaintGeometry(PctSize, FSlateLayoutTransform(FVector2D(BarTopLeft.X + (BarW - static_cast<float>(PctSize.X)) * 0.5f,
						BarTopLeft.Y + (BarH - static_cast<float>(PctSize.Y)) * 0.5f))),
					PctText, PctFont, ESlateDrawEffect::NoPixelSnapping, FLinearColor(1.f, 1.f, 1.f, 0.98f));
				const FString NameText = PlayerName.Get(FString());
				if (!NameText.IsEmpty())
				{
					const FSlateFontInfo NameFont = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), FMath::Max(8, FMath::RoundToInt(11.f * Unit)));
					const FVector2D NameSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(NameText, NameFont);
					const FVector2D NameAt(BarTopLeft.X + (BarW - static_cast<float>(NameSize.X)) * 0.5f, BarTopLeft.Y - static_cast<float>(NameSize.Y) - 2.f * Unit);
					FSlateDrawElement::MakeText(DrawElements, Layer + 5,
						Geometry.ToPaintGeometry(NameSize, FSlateLayoutTransform(NameAt + FVector2D(1.0, 1.0))),
						NameText, NameFont, ESlateDrawEffect::NoPixelSnapping, FLinearColor(0.f, 0.f, 0.f, 0.85f));
					FSlateDrawElement::MakeText(DrawElements, Layer + 6,
						Geometry.ToPaintGeometry(NameSize, FSlateLayoutTransform(NameAt)),
						NameText, NameFont, ESlateDrawEffect::NoPixelSnapping, FLinearColor(1.f, 0.97f, 0.87f, 1.f));
				}
			}

			// The open contour leaves the hero's silhouette and the nearby hit effects unobscured.
			DrawKeylined({ {-16.f, -8.f}, {-20.f, -2.f}, {-19.f, 7.f}, {-14.f, 13.f},
				{-6.f, 16.f}, {6.f, 16.f}, {14.f, 13.f}, {19.f, 7.f}, {20.f, -2.f}, {16.f, -8.f} },
				FLinearColor(0.82f, 0.91f, 1.f, 0.85f), 2.5f);
			DrawKeylined({ {-12.f, -28.f}, {0.f, -18.f}, {12.f, -28.f} },
				FLinearColor(1.f, 0.97f, 0.87f, 1.f), 3.5f);

			const FString Speech = SpeechText.Get(FString());
			if (!Speech.IsEmpty())
			{
				const FVector2D ViewSize(Size.X, Size.Y);
				const FVector2D Player(HeadAnchor.X, HeadAnchor.Y);
				const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", FMath::RoundToInt(15.f * Unit));
				const FVector2D TextSize = FSlateApplication::Get().GetRenderer()
					->GetFontMeasureService()->Measure(Speech, Font);
				const int32 Curse = WS2Curses::EmblemIndex(Speech);
				const FSlateBrush* CurseEmblem = CurseBrush(Curse);
				const bool bCurse = CurseEmblem != nullptr;
				const float PadX = 12.f * Unit;
				const float PadY = 7.f * Unit;
				const float Gap = 7.f * Unit;
				const float IconSize = FMath::Max(40.f * Unit, static_cast<float>(TextSize.Y) + PadY * 2.f - 4.f * Unit);
				const float TextHeight = static_cast<float>(TextSize.Y) + PadY * 2.f;
				const float BubbleHeight = bCurse ? FMath::Max(TextHeight, IconSize + 6.f * Unit) : TextHeight;
				const FVector2D BubbleSize = bCurse
					? FVector2D(PadX + IconSize + Gap + TextSize.X + PadX, BubbleHeight)
					: FVector2D(TextSize.X + PadX * 2.f, BubbleHeight);
				FVector2D TopLeft(Player.X - BubbleSize.X * 0.5f, Player.Y - 64.f * Unit - BubbleSize.Y);
				const bool bBelow = TopLeft.Y < 4.f * Unit;
				if (bBelow)
				{
					TopLeft.Y = Player.Y + 24.f * Unit;
				}
				TopLeft.X = FMath::Clamp(TopLeft.X, 4.f * Unit,
					FMath::Max(4.f * Unit, ViewSize.X - BubbleSize.X - 4.f * Unit));

				const float TailHalf = 9.f * Unit;
				const FVector2D TailBase(Player.X, bBelow ? TopLeft.Y : TopLeft.Y + BubbleSize.Y);
				const FVector2D TailTip(Player.X, bBelow ? Player.Y + 8.f * Unit : Player.Y - 16.f * Unit);
				const TArray<FVector2f> Tail = {
					FVector2f(static_cast<float>(TailBase.X - TailHalf), static_cast<float>(TailBase.Y)),
					FVector2f(static_cast<float>(TailTip.X), static_cast<float>(TailTip.Y)),
					FVector2f(static_cast<float>(TailBase.X + TailHalf), static_cast<float>(TailBase.Y)) };
				const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
				const FLinearColor Border(0.02f, 0.02f, 0.03f, 0.96f);
				// GROXS curses carry his RAM shirt colours; Jasmin's phrases stay cream.
				const FLinearColor Fill = bCurse
					? FLinearColor(1.f, 0.8235f, 0.1216f, 0.99f)
					: FLinearColor(1.f, 0.97f, 0.87f, 0.98f);
				const int32 BubbleLayer = Layer + 2;
				FSlateDrawElement::MakeLines(DrawElements, BubbleLayer, Geometry.ToPaintGeometry(), Tail,
					ESlateDrawEffect::NoPixelSnapping, Border, true, 4.f * Unit);
				FSlateDrawElement::MakeLines(DrawElements, BubbleLayer + 1, Geometry.ToPaintGeometry(), Tail,
					ESlateDrawEffect::NoPixelSnapping, Fill, true, 2.f * Unit);
				FSlateDrawElement::MakeBox(DrawElements, BubbleLayer + 2,
					Geometry.ToPaintGeometry(BubbleSize, FSlateLayoutTransform(TopLeft)), White,
					ESlateDrawEffect::NoPixelSnapping, Border);
				FSlateDrawElement::MakeBox(DrawElements, BubbleLayer + 3,
					Geometry.ToPaintGeometry(BubbleSize - FVector2D(4.f * Unit),
						FSlateLayoutTransform(TopLeft + FVector2D(2.f * Unit))), White,
					ESlateDrawEffect::NoPixelSnapping, Fill);
				FVector2D TextAt(TopLeft.X + PadX, TopLeft.Y + PadY);
				int32 TextLayer = BubbleLayer + 4;
				int32 NextLayer = BubbleLayer + 5;
				if (bCurse)
				{
					FSlateBrush IconBrush = *CurseEmblem;
					IconBrush.ImageSize = FVector2D(IconSize, IconSize);
					FSlateDrawElement::MakeBox(DrawElements, BubbleLayer + 4,
						Geometry.ToPaintGeometry(FVector2D(IconSize, IconSize),
							FSlateLayoutTransform(FVector2D(TopLeft.X + PadX,
								TopLeft.Y + (BubbleHeight - IconSize) * 0.5f))),
						&IconBrush, ESlateDrawEffect::NoPixelSnapping, FLinearColor::White);
					TextAt = FVector2D(TopLeft.X + PadX + IconSize + Gap,
						TopLeft.Y + (BubbleHeight - static_cast<float>(TextSize.Y)) * 0.5f);
					TextLayer = BubbleLayer + 5;
					NextLayer = BubbleLayer + 6;
				}
				FSlateDrawElement::MakeText(DrawElements, TextLayer,
					Geometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(TextAt)),
					Speech, Font, ESlateDrawEffect::NoPixelSnapping, FLinearColor(0.03f, 0.02f, 0.03f));
				return NextLayer;
			}
			return Layer + 1;
		}

		TAttribute<TOptional<FVector2D>> ViewportPosition;
		TAttribute<TOptional<FVector2D>> HeadPosition;
		TAttribute<FString> SpeechText;
		TAttribute<float> HealthPercent;
		TAttribute<bool> PlayerDown;
		TAttribute<FString> PlayerName;
		TStrongObjectPtr<UTexture2D> CurseTextures[WS2Curses::Count];
		TUniquePtr<FSlateBrush> CurseBrushes[WS2Curses::Count];
	};

	TSharedRef<SWidget> StatRow(bool bMobile, const FString& Label, TAttribute<FText> Value,
		TAttribute<FText> Pickup = TAttribute<FText>(), TSharedPtr<STextBlock>* CounterWidget = nullptr)
	{
		TSharedRef<STextBlock> ValueText = SNew(STextBlock)
			.Text(Value)
			.Font_Lambda([bMobile] { return WS2InterfaceStyle::HudFont(bMobile ? 26.f : 15.f); })
			.ColorAndOpacity(ValueColor);
		if (CounterWidget)
		{
			*CounterWidget = ValueText;
		}
		TSharedRef<SWidget> ValueSlot = ValueText;
		if (!bMobile)
		{
			// Long counts stay inside the fixed card instead of spilling past
			// the right edge or pushing a pickup badge out of view.
			ValueSlot = SNew(SScaleBox).HAlign(HAlign_Left).VAlign(VAlign_Center)
				.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
				[ ValueText ];
		}
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 1.f, 12.f, 1.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font_Lambda([bMobile] { return WS2InterfaceStyle::HudFont(bMobile ? 24.f : 11.f, false); })
				.ColorAndOpacity(LabelColor)
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[ ValueSlot ];
		if (Pickup.IsSet())
		{
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text(Pickup)
				.Visibility_Lambda([Pickup] { return Pickup.Get(FText::GetEmpty()).IsEmpty()
					? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
				.Font_Lambda([bMobile] { return WS2InterfaceStyle::HudFont(bMobile ? 22.f : 13.f); })
				.ColorAndOpacity(RewardColor)
			];
		}
		if (bMobile)
		{
			// Long values or a large text preference must stay inside the fixed HUD card.
			return SNew(SScaleBox).HAlign(HAlign_Left).VAlign(VAlign_Center)
				.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
				[ Row ];
		}
		return Row;
	}

	TSharedRef<SWidget> Card(TSharedRef<SWidget> Content)
	{
		return SNew(SBorder)
			.BorderImage(WS2InterfaceStyle::Card())
			.Padding(FMargin(16.f, 12.f))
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

	TSharedRef<SWidget> RunButtonText(const TCHAR* Label, const TCHAR* Shortcut, FLinearColor Color, bool bMobile)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Justification(ETextJustify::Center)
				.Text(FText::FromString(Label))
				.Font(WS2InterfaceStyle::HudFont(bMobile ? 17.f : 15.f))
				.ColorAndOpacity(Color)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 0.f)
			[
				SNew(STextBlock).Justification(ETextJustify::Center)
				.Text(FText::FromString(Shortcut))
				.Font(WS2InterfaceStyle::HudFont(bMobile ? 14.f : 12.f, false))
				.ColorAndOpacity(LabelColor)
			];
	}

	/** Splits the weapon list ("A + B") into rows; fusion brackets stay together. */
	void SplitWeaponRows(const FString& WeaponName, TArray<FString>& OutRows)
	{
		OutRows.Reset();
		const FString Rest = WeaponName.TrimStartAndEnd();
		if (Rest.IsEmpty())
		{
			return;
		}
		int32 Depth = 0;
		int32 Start = 0;
		for (int32 Index = 0; Index < Rest.Len(); ++Index)
		{
			const TCHAR Ch = Rest[Index];
			if (Ch == TEXT('['))
			{
				++Depth;
			}
			else if (Ch == TEXT(']'))
			{
				Depth = FMath::Max(0, Depth - 1);
			}
			if (Depth == 0 && Index + 2 < Rest.Len() && Rest[Index] == TEXT(' ')
				&& Rest[Index + 1] == TEXT('+') && Rest[Index + 2] == TEXT(' '))
			{
				const FString Part = Rest.Mid(Start, Index - Start).TrimStartAndEnd();
				if (!Part.IsEmpty())
				{
					OutRows.Add(Part);
				}
				Index += 2;
				Start = Index + 1;
			}
		}
		const FString Tail = Rest.Mid(Start).TrimStartAndEnd();
		if (!Tail.IsEmpty())
		{
			OutRows.Add(Tail);
		}
	}
}

FLinearColor WS2HudStyle::ShopRankColor(int32 Rank)
{
	switch (Rank)
	{
	case 1: return FLinearColor(0.52f, 0.75f, 0.82f);
	case 2: return FLinearColor(0.30f, 0.88f, 0.78f);
	case 3: return FLinearColor(0.61f, 0.69f, 1.f);
	case 4: return FLinearColor(1.f, 0.72f, 0.34f);
	case 5: return FLinearColor(0.93f, 0.56f, 1.f);
	default: return LabelColor;
	}
}

const TCHAR* WS2HudStyle::ShopRarityName(int32 Rank)
{
	switch (Rank)
	{
	case 2: return TEXT("UNGEWÖHNLICH");
	case 3: return TEXT("SELTEN");
	case 4: return TEXT("LEGENDÄR");
	default: return TEXT("GEWÖHNLICH");
	}
}

FString WS2HudStyle::WeaponCardKind(int32 OfferTier, int32 CurrentWeaponTier)
{
	return CurrentWeaponTier != INDEX_NONE
		? FString::Printf(TEXT("AUSBAU · STUFE %d AUF %d"), CurrentWeaponTier + 1, OfferTier + 1)
		: FString::Printf(TEXT("WAFFE · STUFE %d"), OfferTier + 1);
}

FString WS2HudStyle::WeaponOfferKind(const WS2::FWeaponDef& Weapon, int32 OfferTier, int32 CurrentWeaponTier, bool bSynergyWeapon)
{
	if (CurrentWeaponTier == INDEX_NONE && !Weapon.RequiredHero.IsEmpty())
	{
		return FString::Printf(TEXT("ZWEITWAFFE · STUFE %d"), OfferTier + 1);
	}
	if (bSynergyWeapon && CurrentWeaponTier == INDEX_NONE)
	{
		return FString::Printf(TEXT("STUFE %d · PASSEND"), OfferTier + 1);
	}
	return WeaponCardKind(OfferTier, CurrentWeaponTier);
}

FString WS2HudStyle::WeaponFallbackIconId(const FString& WeaponId)
{
	// The mod and hero-bound catalog weapons have no own PNG/T_ texture yet.
	// They reuse an existing starter sprite and carry their catalog color as a
	// clear tint.
	if (WeaponId == TEXT("brandmauer_schildstoss")) return TEXT("wrench");
	if (WeaponId == TEXT("brandmauer_ordnungsgewehr")) return TEXT("sniper");
	if (WeaponId == TEXT("leonidas_schaumfaecher")) return TEXT("loeschwasser");
	if (WeaponId == TEXT("david_goliathschleuder")) return TEXT("sniper");
	if (WeaponId == TEXT("petra_ruestungsbrecher")) return TEXT("hammer");
	return FString();
}

FLinearColor WS2HudStyle::WeaponFallbackIconTint(const FString& WeaponId)
{
	if (WeaponFallbackIconId(WeaponId).IsEmpty())
	{
		return FLinearColor::White;
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	const WS2::FWeaponDef* Def = Db.FindWeapon(WeaponId);
	if (!Def || Def->Color.Len() < 6)
	{
		return FLinearColor::White;
	}
	FString Value = Def->Color;
	Value.RemoveFromStart(TEXT("#"));
	if (Value.Len() < 6)
	{
		return FLinearColor::White;
	}
	const FLinearColor Color(
		FParse::HexNumber(*Value.Mid(0, 2)) / 255.f,
		FParse::HexNumber(*Value.Mid(2, 2)) / 255.f,
		FParse::HexNumber(*Value.Mid(4, 2)) / 255.f, 1.f);
	// Keep the existing sprite readable while making the weapon color clear.
	return FLinearColor(
		FMath::Lerp(1.f, Color.R, 0.7f),
		FMath::Lerp(1.f, Color.G, 0.7f),
		FMath::Lerp(1.f, Color.B, 0.7f), 1.f);
}

FString WS2HudStyle::WeaponOfferEffect(const WS2::FWeaponDef& Weapon, int32 OfferTier, int32 CurrentWeaponTier)
{
	if (!Weapon.Tiers.IsValidIndex(OfferTier))
	{
		return FString();
	}
	const WS2::FWeaponTier& Tier = Weapon.Tiers[OfferTier];
	const WS2::FWeaponTier* Current = Weapon.Tiers.IsValidIndex(CurrentWeaponTier) ? &Weapon.Tiers[CurrentWeaponTier] : nullptr;
	FString Text;
	if (Current)
	{
		Text = FString::Printf(TEXT("Schaden %.0f → %.0f  ·  Takt %s → %s s"),
			Current->Damage, Tier.Damage, *FormatGermanFloat(Current->Cooldown, 2), *FormatGermanFloat(Tier.Cooldown, 2));
	}
	else
	{
		Text = FString::Printf(TEXT("%sSchaden %.0f  ·  Takt %s s"),
			Weapon.RequiredHero.IsEmpty() ? TEXT("") : TEXT("Zweitwaffe: "),
			Tier.Damage, *FormatGermanFloat(Tier.Cooldown, 2));
	}
	TArray<FString> Effects;
	if (!Weapon.Kind.IsEmpty())
	{
		Effects.Add(FString::Printf(TEXT("Wirkung: %s"), *WeaponKindLabel(Weapon.Kind)));
	}
	if (Weapon.Id == TEXT("giftblick"))
	{
		Effects.Add(FString::Printf(TEXT("Gift %.0f/s für 3 s"), Tier.Burn));
	}
	else if (Tier.Burn > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("Brand %.0f/s"), Tier.Burn));
	}
	if (Tier.Slow > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("Verlangsamt %.0f %% für %s s"), Tier.Slow * 100.f, *FormatGermanFloat(Tier.SlowTime, 1)));
	}
	if (Tier.Stun > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("Betäubt %s s"), *FormatGermanFloat(Tier.Stun, 1)));
	}
	if (Tier.Chain > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("Kette auf %.0f Ziele"), Tier.Chain));
	}
	if (Tier.Pellets > 1)
	{
		Effects.Add(FString::Printf(TEXT("%d Projektile"), Tier.Pellets));
	}
	if (Tier.Pierce > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("Durchschlag %.0f"), Tier.Pierce));
	}
	if (Tier.ArmorPierce > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("Rüstungsdurchdringung %.0f %%"), Tier.ArmorPierce * 100.f));
	}
	if (Tier.Lifesteal > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("Heilt %.0f"), Tier.Lifesteal));
	}
	if (Tier.Knockback > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("Rückstoß %.0f"), Tier.Knockback));
	}
	if (Tier.BlastRadius > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("Fläche %.0f"), Tier.BlastRadius));
	}
	if (Tier.Heal > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("Heilung %.0f"), Tier.Heal));
	}
	if (!Effects.IsEmpty())
	{
		Text += TEXT("\n") + FString::Join(Effects, TEXT(" · "));
	}
	return Text;
}

FString WS2HudStyle::SecondaryWeaponStateText(const FString& Name, float CooldownLeft, bool bReady)
{
	const FString DisplayName = Name.IsEmpty() ? FString(TEXT("-")) : Name;
	if (bReady || CooldownLeft <= 0.f)
	{
		return DisplayName + TEXT(" · Bereit");
	}
	const int32 Tenths = FMath::CeilToInt(FMath::Max(0.f, CooldownLeft) * 10.f);
	return FString::Printf(TEXT("%s · %d,%d s"), *DisplayName, Tenths / 10, Tenths % 10);
}

float WS2HudStyle::SecondaryWeaponCharge(float CooldownLeft, float CooldownLength, bool bReady)
{
	if (bReady || CooldownLength <= 0.f)
	{
		return 1.f;
	}
	return 1.f - FMath::Clamp(CooldownLeft / CooldownLength, 0.f, 1.f);
}

FString WS2HudStyle::OnboardingHint(bool bMobile, const FString& MovementShortcut, const FString& SecondaryWeaponName)
{
	const FString Move = MovementShortcut.IsEmpty()
		? FString(bMobile ? TEXT("Stick") : TEXT("WASD")) : MovementShortcut;
	const FString SecondaryLine = SecondaryWeaponName.IsEmpty()
		? FString(TEXT("ZWEITWAFFE · Im Laden kaufen; sie kämpft automatisch mit"))
		: FString::Printf(TEXT("ZWEITWAFFE · aktiv: %s"), *SecondaryWeaponName);
	return FString::Printf(TEXT("ERSTE SCHRITTE\nBEWEGUNG · %s\nLADEN · Zwischen den Wellen öffnet der Händler\nSCHUTZBEREICH · Zwischen den Wellen bist du sicher\n%s"),
		*Move, *SecondaryLine);
}

FString WS2HudStyle::FirstShopHint()
{
	return TEXT("ERSTER LADEN · Kauf eine Zweitwaffe oder ein Angebot. Mit Fertig geht es weiter.");
}

FString WS2HudStyle::DefeatGoalSummary(int32 ProfileLevel, int32 BestWave, const FString& NextArenaName,
	int32 NextArenaLevel, bool bBrandmauer)
{
	if (bBrandmauer)
	{
		return FString::Printf(TEXT("Ziel · Brandmauer-Arena · Profil-Level %d · Bestwelle %d"),
			ProfileLevel, BestWave);
	}
	if (!NextArenaName.IsEmpty() && NextArenaLevel > 0)
	{
		return FString::Printf(TEXT("Ziel · Nächste Arena: %s ab Level %d · Profil-Level %d · Bestwelle %d"),
			*NextArenaName, NextArenaLevel, ProfileLevel, BestWave);
	}
	return FString::Printf(TEXT("Ziel · Alle Arenen freigeschaltet · Profil-Level %d · Bestwelle %d"),
		ProfileLevel, BestWave);
}

FString WS2HudStyle::BestWeaponSummary(const FString& BestWeaponName, double Damage, const FString& CurrentWeaponName)
{
	if (Damage > 0.0 && !BestWeaponName.IsEmpty())
	{
		return FString::Printf(TEXT("Beste Waffe: %s · %.0f Schaden"), *BestWeaponName, Damage);
	}
	const FString Current = CurrentWeaponName.IsEmpty() ? FString(TEXT("-")) : CurrentWeaponName;
	return FString::Printf(TEXT("Beste Waffe: noch kein Schaden erfasst (%s)"), *Current);
}

FString WS2HudStyle::BuildSummary(const FString& PrimaryWeapon, int32 PrimaryTier, const FString& SecondaryWeapon,
	const FString& FusionGoalName, int32 DonorCount)
{
	const FString Primary = PrimaryWeapon.IsEmpty() ? FString(TEXT("-")) : PrimaryWeapon;
	const FString Secondary = SecondaryWeapon.IsEmpty() ? FString(TEXT("keine")) : SecondaryWeapon;
	const FString Goal = FusionGoalName.IsEmpty() ? FString(TEXT("frei kombinierbar")) : FusionGoalName;
	FString Text = FString::Printf(TEXT("DEIN BUILD · %s · Stufe %d · Zweitwaffe: %s · Fusion: %s"),
		*Primary, FMath::Max(1, PrimaryTier + 1), *Secondary, *Goal);
	if (DonorCount > 0)
	{
		Text += FString::Printf(TEXT(" · %d Zutaten eingebaut"), DonorCount);
	}
	return Text;
}

FString WS2HudStyle::FusionOverview(const TArray<FWS2FusionRecipeView>& Recipes, bool bFusionEnabled)
{
	if (!bFusionEnabled)
	{
		return FString();
	}
	if (Recipes.IsEmpty())
	{
		return FString(TEXT("FUSIONEN · noch keine Rezepte"));
	}
	int32 Ready = 0;
	int32 Started = 0;
	int32 Nearly = 0;
	for (const FWS2FusionRecipeView& Recipe : Recipes)
	{
		if (Recipe.bReady) ++Ready;
		else if (Recipe.bNearlyReady) ++Nearly;
		else if (Recipe.Progress > 0) ++Started;
	}
	const int32 Open = FMath::Max(0, Recipes.Num() - Ready - Nearly - Started);
	return FString::Printf(TEXT("FUSIONEN · %d bereit · %d gleich so weit · %d angefangen · %d offen · Rezepte im Laden"),
		Ready, Nearly, Started, Open);
}

FString WS2HudStyle::MobileFusionRecipeLine(const FWS2FusionRecipeView& Recipe)
{
	const FString Head = FString::Printf(TEXT("REZEPT · %s · %s %d/%d"),
		*Recipe.Name, *Recipe.Status, Recipe.Progress, Recipe.Total);
	if (!Recipe.bReady && !Recipe.bActive && !Recipe.Missing.IsEmpty())
	{
		// Open recipes name the missing partners instead of repeating the whole
		// ingredient list. This is shorter than the old single-line formula, so
		// it fits the phone row even at 135 % text.
		return Head + (Recipe.bNearlyReady
			? FString::Printf(TEXT(" · Fehlt nur noch: %s"), *Recipe.Missing)
			: FString::Printf(TEXT(" · Fehlt: %s"), *Recipe.Missing));
	}
	return FString::Printf(TEXT("%s · %s"), *Head, *Recipe.Formula);
}

float WS2HudStyle::MobileRecipeGainsWrapWidth(float ShopPanelWidth)
{
	// Panel insets (2 x 16), recipe border (2 x 8), slot padding (2 x 5),
	// the row padding (2 x 10) and a small safety margin stay outside the text.
	return FMath::Max(160.f, ShopPanelWidth - 100.f);
}

#if !UE_BUILD_SHIPPING
static FVector2D GWS2TestLogicalViewport(0.0, 0.0);
#endif

namespace
{
	TArray<WS2WeaponFusion::FSlot> OfferFusionSlots(const TArray<FWS2ShopWeaponSlot>& Slots)
	{
		TArray<WS2WeaponFusion::FSlot> Result;
		for (const FWS2ShopWeaponSlot& View : Slots)
		{
			if (View.WeaponId.IsEmpty())
			{
				continue;
			}
			WS2WeaponFusion::FSlot& Slot = Result.AddDefaulted_GetRef();
			Slot.Base.Id = View.WeaponId;
			Slot.Base.Tier = View.Tier != INDEX_NONE ? View.Tier : 0;
			for (int32 DonorIndex = 0; DonorIndex < View.DonorIds.Num(); ++DonorIndex)
			{
				FWS2FusionIngredient& Donor = Slot.Donors.AddDefaulted_GetRef();
				Donor.Id = View.DonorIds[DonorIndex];
				Donor.Tier = View.DonorTiers.IsValidIndex(DonorIndex) ? View.DonorTiers[DonorIndex] : 0;
			}
		}
		return Result;
	}

	bool OfferFusionOwned(const TArray<WS2WeaponFusion::FSlot>& Slots, const FString& WeaponId)
	{
		for (const WS2WeaponFusion::FSlot& Slot : Slots)
		{
			if (Slot.Base.Id == WeaponId)
			{
				return true;
			}
			for (const FWS2FusionIngredient& Donor : Slot.Donors)
			{
				if (Donor.Id == WeaponId)
				{
					return true;
				}
			}
		}
		return false;
	}

	bool OfferFusionOwnsBase(const TArray<WS2WeaponFusion::FSlot>& Slots, const FString& BaseId)
	{
		return Slots.ContainsByPredicate([&BaseId](const WS2WeaponFusion::FSlot& Slot)
		{
			return Slot.Base.Id == BaseId;
		});
	}

	// The inventory after buying the offer: an owned weapon upgrades its slot
	// tier, anything else fills a free slot or opens a new one.
	TArray<WS2WeaponFusion::FSlot> OfferFusionAfterBuy(const TArray<WS2WeaponFusion::FSlot>& Owned,
		const FString& OfferId, int32 OfferTier)
	{
		TArray<WS2WeaponFusion::FSlot> After = Owned;
		for (WS2WeaponFusion::FSlot& Slot : After)
		{
			if (Slot.Base.Id == OfferId)
			{
				Slot.Base.Tier = FMath::Max(Slot.Base.Tier, FMath::Max(0, OfferTier));
				return After;
			}
		}
		WS2WeaponFusion::FSlot Fresh;
		Fresh.Base.Id = OfferId;
		Fresh.Base.Tier = FMath::Max(0, OfferTier);
		for (WS2WeaponFusion::FSlot& Slot : After)
		{
			if (Slot.Base.Id.IsEmpty())
			{
				Slot = Fresh;
				return After;
			}
		}
		After.Add(Fresh);
		return After;
	}
}

WS2HudStyle::FWS2OfferFusionInfo WS2HudStyle::DescribeOfferFusion(const FString& OfferId, int32 OfferTier,
	const TArray<FWS2ShopWeaponSlot>& Slots, bool bFusionEnabled, const FString& GoalRecipeId)
{
	FWS2OfferFusionInfo Info;
	if (!bFusionEnabled || OfferId.IsEmpty())
	{
		return Info;
	}
	const TArray<WS2WeaponFusion::FRecipe>& Recipes = WS2WeaponFusion::Recipes();
	if (Recipes.IsEmpty())
	{
		return Info;
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	const auto NameOf = [&Db](const FString& Id)
	{
		const WS2::FWeaponDef* Def = Db.FindWeapon(Id);
		return Def ? Def->Name : Id;
	};
	const TArray<WS2WeaponFusion::FSlot> Owned = OfferFusionSlots(Slots);
	const TArray<WS2WeaponFusion::FSlot> After = OfferFusionAfterBuy(Owned, OfferId, OfferTier);
	struct FCandidate
	{
		const WS2WeaponFusion::FRecipe* Recipe = nullptr;
		bool bGoal = false;
		bool bWithOwnedWeapon = false;
		bool bReady = false;
		bool bOfferIsBase = false;
		TArray<FString> Missing;
		int32 Order = 0;
	};
	TArray<FCandidate> Candidates;
	for (int32 Order = 0; Order < Recipes.Num(); ++Order)
	{
		const WS2WeaponFusion::FRecipe& Recipe = Recipes[Order];
		const bool bOfferIsBase = Recipe.Base == OfferId;
		const bool bOfferIsRequired = Recipe.Requires.Contains(OfferId);
		if (!bOfferIsBase && !bOfferIsRequired)
		{
			continue;
		}
		const bool bOwnsBase = OfferFusionOwnsBase(Owned, Recipe.Base);
		const bool bGoal = !GoalRecipeId.IsEmpty() && Recipe.Id == GoalRecipeId;
		// An ingredient offer only matters when its base is already held; a
		// pinned goal recipe still points at its missing ingredient.
		if (bOfferIsRequired && !bOwnsBase && !bGoal)
		{
			continue;
		}
		FCandidate Candidate;
		Candidate.Recipe = &Recipe;
		Candidate.Order = Order;
		Candidate.bGoal = bGoal;
		Candidate.bOfferIsBase = bOfferIsBase;
		if (!bOfferIsBase && !bOwnsBase)
		{
			Candidate.Missing.Add(Recipe.Base);
		}
		for (const FString& Required : Recipe.Requires)
		{
			if (Required == OfferId)
			{
				continue; // Comes with this purchase.
			}
			if (!OfferFusionOwned(After, Required))
			{
				Candidate.Missing.Add(Required);
			}
		}
		Candidate.bReady = Candidate.Missing.IsEmpty();
		const bool bOwnsPartner = Recipe.Requires.ContainsByPredicate([&Owned](const FString& Required)
		{
			return OfferFusionOwned(Owned, Required);
		});
		Candidate.bWithOwnedWeapon = bOwnsBase || (bOfferIsBase && bOwnsPartner);
		Candidates.Add(MoveTemp(Candidate));
	}
	if (Candidates.IsEmpty())
	{
		return Info;
	}
	// Goal recipe first, then offers that fuse with a held weapon, ready
	// fusions, fewer missing partners and the more specific recipe.
	Candidates.Sort([](const FCandidate& A, const FCandidate& B)
	{
		if (A.bGoal != B.bGoal) return A.bGoal;
		if (A.bWithOwnedWeapon != B.bWithOwnedWeapon) return A.bWithOwnedWeapon;
		if (A.bReady != B.bReady) return A.bReady;
		if (A.Missing.Num() != B.Missing.Num()) return A.Missing.Num() < B.Missing.Num();
		if (A.Recipe->Requires.Num() != B.Recipe->Requires.Num()) return A.Recipe->Requires.Num() > B.Recipe->Requires.Num();
		return A.Order < B.Order;
	});
	const FCandidate& Best = Candidates[0];
	const WS2WeaponFusion::FRecipe& Recipe = *Best.Recipe;
	Info.bMatched = true;
	Info.RecipeId = Recipe.Id;
	Info.bReady = Best.bReady;
	Info.bWithOwnedWeapon = Best.bWithOwnedWeapon;
	Info.bMatchesGoal = Best.bGoal;
	if (Best.bWithOwnedWeapon)
	{
		Info.Tag = TEXT("FUSION MIT DEINER WAFFE");
	}
	else if (Best.bOfferIsBase)
	{
		Info.Tag = TEXT("FUSIONSBASIS");
	}
	else
	{
		Info.Tag = TEXT("FUSIONSZUTAT");
	}
	const FString Gains = WS2WeaponFusion::PreviewRecipeGains(Recipe, After);
	Info.Preview = Gains.IsEmpty()
		? FString::Printf(TEXT("Wird %s"), *Recipe.Name)
		: FString::Printf(TEXT("Wird %s · Danach: %s"), *Recipe.Name, *Gains);
	if (Best.Missing.Num() == 1)
	{
		Info.Missing = FString::Printf(TEXT("Fehlt nur noch: %s"), *NameOf(Best.Missing[0]));
	}
	else if (Best.Missing.Num() > 1)
	{
		TArray<FString> Names;
		for (const FString& Id : Best.Missing)
		{
			Names.Add(NameOf(Id));
		}
		Info.Missing = FString::Printf(TEXT("Fehlt: %s"), *FString::Join(Names, TEXT(", ")));
	}
	return Info;
}

int32 WS2HudStyle::DamageNumberDrawLimit()
{
	return 28;
}

WS2HudStyle::FLevelOfferGuide WS2HudStyle::EvaluateLevelOffer(const FString& StatId, int32 PriorPicks,
	const TArray<FWS2FusionRecipeView>& Recipes, const TArray<FWS2ShopWeaponSlot>& Slots)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	const WS2::FWeaponDef* Primary = nullptr;
	FString PrimaryId;
	bool bAnyMelee = false;
	bool bAnyRanged = false;
	bool bAnyBlast = false;
	bool bAnyElement = false;
	const auto InspectWeapon = [&Db, &bAnyMelee, &bAnyRanged, &bAnyBlast, &bAnyElement](const FString& Id)
	{
		const WS2::FWeaponDef* Def = Db.FindWeapon(Id);
		if (!Def) return;
		const bool bMelee = Def->Kind == TEXT("melee") || Def->Kind == TEXT("aura");
		bAnyMelee |= bMelee;
		bAnyRanged |= !bMelee;
		for (const WS2::FWeaponTier& Tier : Def->Tiers)
		{
			if (Tier.BlastRadius > 0.f) bAnyBlast = true;
			if (!Tier.Element.IsEmpty()) bAnyElement = true;
		}
	};
	for (const FWS2ShopWeaponSlot& Slot : Slots)
	{
		if (Slot.WeaponId.IsEmpty()) continue;
		if (!Primary)
		{
			Primary = Db.FindWeapon(Slot.WeaponId);
			PrimaryId = Slot.WeaponId;
		}
		InspectWeapon(Slot.WeaponId);
		for (const FString& Donor : Slot.DonorIds) InspectWeapon(Donor);
	}
	const FString PrimaryName = Primary ? Primary->Name : (PrimaryId.IsEmpty() ? FString(TEXT("deine Waffe")) : PrimaryId);
	FString Direction = TEXT("STÄRKT DEINEN BUILD");
	bool bCompatible = true;
	if (StatId == TEXT("ranged") && !bAnyRanged && bAnyMelee)
	{
		bCompatible = false;
	}
	else if (StatId == TEXT("melee") && !bAnyMelee && bAnyRanged)
	{
		bCompatible = false;
	}
	else if (StatId == TEXT("expSize") && !bAnyBlast)
	{
		bCompatible = false;
	}
	else if (StatId == TEXT("elem") && !bAnyElement)
	{
		bCompatible = false;
	}
	if (bCompatible)
	{
		if (StatId == TEXT("ranged") || StatId == TEXT("melee") || StatId == TEXT("dmgP")
			|| StatId == TEXT("atkSpd") || StatId == TEXT("crit") || StatId == TEXT("critDmg")
			|| StatId == TEXT("pierce") || StatId == TEXT("elem") || StatId == TEXT("expSize")
			|| StatId == TEXT("lifesteal") || StatId == TEXT("range") || StatId == TEXT("knock"))
		{
			Direction = FString::Printf(TEXT("STÄRKT %s"), *PrimaryName.ToUpper());
		}
		else if (StatId == TEXT("abilityRank") || StatId == TEXT("abilityCdMod"))
		{
			Direction = TEXT("STÄRKT DEINE FÄHIGKEIT");
		}
		else
		{
			Direction = TEXT("SICHERT DEINEN BUILD");
		}
	}
	const bool bRepeatWeak = PriorPicks >= 3;
	FLevelOfferGuide Guide;
	Guide.bWeak = !bCompatible || bRepeatWeak;
	if (Guide.bWeak)
	{
		FString Reason;
		if (!bCompatible) Reason = StatId == TEXT("melee") ? TEXT("Waffe kämpft auf Distanz")
			: StatId == TEXT("ranged") ? TEXT("Waffe kämpft im Nahkampf")
			: StatId == TEXT("expSize") ? TEXT("keine Explosionswaffe")
			: TEXT("keine Elementarwaffe");
		if (bRepeatWeak) Reason = Reason.IsEmpty() ? TEXT("oft gewählt") : Reason + TEXT(", oft gewählt");
		Guide.Tag = FString::Printf(TEXT("BRINGT JETZT WENIG · %s"), *Reason);
	}
	else
	{
		Guide.Tag = Direction;
		for (const FWS2FusionRecipeView& Recipe : Recipes)
		{
			if (Recipe.bNearlyReady && !Recipe.bReady && !Recipe.bActive)
			{
				Guide.Tag += FString::Printf(TEXT(" · FUSION NAH: %s"), *Recipe.Name.ToUpper());
				break;
			}
		}
	}
	return Guide;
}

FString WS2HudStyle::ShopBuildHelp(bool bFusionEnabled)
{
	return bFusionEnabled
		? FString(TEXT("BUILD-TIPP · Basis + Zutaten ergeben eine Fusion. Die Basis bestimmt den Angriff, die Reihenfolge zählt. Passende Angebote sind mit FUSION MIT DEINER WAFFE oder FUSIONSBASIS markiert; die Karte zeigt die entstehende Fusion und fehlende Partner."))
		: FString(TEXT("BUILD-TIPP · Waffen mit höherer Stufe machen mehr Schaden; eine Zweitwaffe kämpft automatisch mit."));
}

namespace
{
	FString CompareUnitSuffix(const FString& Unit)
	{
		if (Unit == TEXT("%")) return FString(TEXT(" %"));
		if (Unit == TEXT("s")) return FString(TEXT(" s"));
		return FString();
	}

	const WS2::FBossDef* HudBossDefByName(const FString& BossName)
	{
		if (BossName.IsEmpty()) return nullptr;
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		Db.EnsureLoaded();
		for (const WS2::FBossDef& Boss : Db.Bosses)
		{
			if (Boss.Name == BossName) return &Boss;
		}
		return nullptr;
	}

	TArray<float> HudBossPhaseThresholds(const WS2::FBossDef& Boss)
	{
		TArray<float> Thresholds;
		Thresholds.Reserve(Boss.Phases.Num());
		for (const WS2::FBossPhase& Phase : Boss.Phases) Thresholds.Add(Phase.At);
		return Thresholds;
	}
}

FString WS2HudStyle::FormatOfferCompareLine(const FWS2OfferCompareRow& Row)
{
	const FString Suffix = CompareUnitSuffix(Row.Unit);
	const auto Show = [&Suffix](float Value) { return FormatGermanFloat(Value, 2, true) + Suffix; };
	if (!Row.bHasBefore)
	{
		return FString::Printf(TEXT("%s: – → %s"), *Row.Label, *Show(Row.After));
	}
	const FString Text = FString::Printf(TEXT("%s: %s → %s"), *Row.Label, *Show(Row.Before), *Show(Row.After));
	if (Row.bUnchanged)
	{
		return Text + TEXT(" (unverändert)");
	}
	const float Delta = Row.After - Row.Before;
	const TCHAR* Sign = Delta > 0.f ? TEXT("+") : TEXT("−");
	return FString::Printf(TEXT("%s (%s%s%s)"), *Text, Sign, *FormatGermanFloat(FMath::Abs(Delta), 2, true), *Suffix);
}

int32 WS2HudStyle::OfferCompareKind(const FWS2OfferCompareRow& Row)
{
	if (!Row.bHasBefore) return 0;
	if (Row.bUnchanged) return 3;
	const bool bDecreased = Row.After < Row.Before;
	const bool bDrawback = Row.bLowerIsBetter ? !bDecreased : bDecreased;
	return bDrawback ? 2 : 1;
}

TArray<float> WS2HudStyle::BossPhaseMarksForThresholds(const TArray<float>& PhaseAt, int32 BossPhase)
{
	TArray<float> Marks;
	const int32 Active = FMath::Max(1, BossPhase);
	for (int32 Index = Active; Index < PhaseAt.Num(); ++Index)
	{
		const float At = PhaseAt[Index];
		if (At > 0.f && At < 1.f) Marks.Add(At);
	}
	return Marks;
}

FString WS2HudStyle::BossPhaseCaptionForThresholds(const TArray<float>& PhaseAt, int32 BossPhase)
{
	if (PhaseAt.Num() <= 1) return FString();
	const int32 Active = FMath::Clamp(BossPhase, 1, PhaseAt.Num());
	if (Active >= PhaseAt.Num()) return FString(TEXT("LETZTE PHASE"));
	const float NextAt = PhaseAt[Active];
	if (!(NextAt > 0.f && NextAt < 1.f)) return FString();
	return FString::Printf(TEXT("NÄCHSTER PHASENWECHSEL · PHASE %d BEI %d %%"), Active + 1, FMath::RoundToInt(NextAt * 100.f));
}

TArray<float> WS2HudStyle::BossPhaseMarksFor(const FWS2RunState& State)
{
	const WS2::FBossDef* Boss = HudBossDefByName(State.BossName);
	return Boss ? BossPhaseMarksForThresholds(HudBossPhaseThresholds(*Boss), State.BossPhase) : TArray<float>();
}

FString WS2HudStyle::BossPhaseCaptionFor(const FWS2RunState& State)
{
	const WS2::FBossDef* Boss = HudBossDefByName(State.BossName);
	return Boss ? BossPhaseCaptionForThresholds(HudBossPhaseThresholds(*Boss), State.BossPhase) : FString();
}

FString WS2HudStyle::FusionCollectionSummary(const TArray<FWS2FusionRecipeView>& Recipes, const TArray<FString>& DiscoveredIds)
{
	return FString::Printf(TEXT("SAMMLUNG · %d von %d entdeckt"),
		WS2WeaponFusion::CountDiscoveredRecipes(DiscoveredIds), Recipes.Num());
}

bool WS2HudStyle::IsFusionRecipeDiscovered(const FWS2FusionRecipeView& Recipe, const TArray<FString>& DiscoveredIds)
{
	return WS2WeaponFusion::IsRecipeDiscovered(Recipe.Id, DiscoveredIds);
}

FVector2D SWS2Hud::LogicalViewportSize() const
{
#if !UE_BUILD_SHIPPING
	if (GWS2TestLogicalViewport.X > 1.0 && GWS2TestLogicalViewport.Y > 1.0)
	{
		return GWS2TestLogicalViewport;
	}
#endif
	// The HUD lives in the Slate local layer below the game viewport DPI scaler.
	// Its persistent host geometry gives the correct logical size even on the
	// first frame after the HUD was rebuilt.
	if (GEngine && GEngine->GameViewport)
	{
		if (const TSharedPtr<IGameLayerManager> Layer = GEngine->GameViewport->GetGameLayerManager())
		{
			const FVector2D Host = Layer->GetViewportWidgetHostGeometry().GetLocalSize();
			if (Host.X > 1.0 && Host.Y > 1.0)
			{
				return Host;
			}
		}
	}
	const FVector2D Local = GetCachedGeometry().GetLocalSize();
	if (Local.X > 1.0 && Local.Y > 1.0)
	{
		return Local;
	}
	FVector2D Raw(1600.0, 720.0);
	if (GEngine && GEngine->GameViewport)
	{
		FVector2D Actual(0.0, 0.0);
		GEngine->GameViewport->GetViewportSize(Actual);
		if (Actual.X > 1.0 && Actual.Y > 1.0)
		{
			Raw = Actual;
		}
	}
	return Raw;
}

float SWS2Hud::ResponsiveMobileWidth(float Preferred, float Fraction) const
{
	const FVector2D View = LogicalViewportSize();
	return FMath::Min(Preferred, static_cast<float>(View.X) * Fraction);
}

float SWS2Hud::ResponsiveMobileShopWidth() const
{
	const FVector2D View = LogicalViewportSize();
	const float BaseWidth = WS2HudLayout::ShopWidthForViewport(FMath::RoundToInt(View.X), FMath::RoundToInt(View.Y), true);
	// Fusion tag/preview/missing rows add card height. At 100 % text the normal
	// canvas is already capped by the viewport aspect; widen it moderately so
	// the extra rows neither shrink the shop below the documented widthShare
	// threshold (0.80) nor pull the inventory panel out of its 0.94..0.97 height
	// band. Large text already uses the 1.30 boost in ShopWidthForViewport.
	if (WS2InterfaceStyle::TextPercent() <= 110 && State.IsValid() && State->bShopOpen)
	{
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FShopCard* Card = GetShopCard(Index);
			if (Card && (!Card->FusionTag.IsEmpty() || !Card->FusionPreview.IsEmpty()
				|| !Card->FusionMissing.IsEmpty()))
			{
				return FMath::Min(BaseWidth * 1.12f, WS2HudLayout::Constants::ShopMobileMaxWidth * 1.12f);
			}
		}
	}
	return BaseWidth;
}

void SWS2Hud::SetLanChatCornerVisible(bool bVisible)
{
	if (bLanChatCornerVisible == bVisible)
	{
		return;
	}
	bLanChatCornerVisible = bVisible;
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SWS2Hud::SetMobileTouchHudParams(const WS2HudLayout::FMobileTouchHudParams& Params)
{
	if (MobileTouchParams == Params)
	{
		return;
	}
	MobileTouchParams = Params;
	Invalidate(EInvalidateWidgetReason::Layout);
}

float SWS2Hud::MobileTouchTopLeftShift() const
{
	if (!bMobileLayout || !MobileTouchParams.bActive)
	{
		return 0.f;
	}
	// Shop waiting keeps its centered cards; the run clusters are hidden there.
	if (State.IsValid() && State->bShopOpen)
	{
		return 0.f;
	}
	const FVector2D View = LogicalViewportSize();
	if (View.X <= 1.f || View.Y <= 1.f)
	{
		return 0.f;
	}
	const WS2HudLayout::FMobileTouchHudParams& P = MobileTouchParams;
	const float BandBottom = 0.58f * View.Y;
	bool bHasCluster = false;
	float ClusterLeft = 0.f, ClusterRight = 0.f, ClusterTop = 0.f;
	const auto AddCluster = [&](float X, float Y, float W, float H)
	{
		if (!bHasCluster)
		{
			ClusterLeft = X; ClusterRight = X + W; ClusterTop = Y;
			bHasCluster = true;
			return;
		}
		ClusterLeft = FMath::Min(ClusterLeft, X);
		ClusterRight = FMath::Max(ClusterRight, X + W);
		ClusterTop = FMath::Min(ClusterTop, Y);
	};
	if (!P.bLeftHanded)
	{
		if (!P.bOneHand)
		{
			AddCluster(P.Margin + P.DPadOffsetX, BandBottom - 3.f * P.Cell + P.DPadOffsetY,
				3.f * P.Cell, 3.f * P.Cell);
		}
	}
	else if (P.bOneHand)
	{
		AddCluster(P.Margin + P.FaceOffsetX, BandBottom - 3.f * P.Face + P.FaceOffsetY,
			5.f * P.Face, 3.f * P.Face);
		AddCluster(P.Margin + 5.f * P.Face + P.DPadOffsetX, BandBottom - 3.f * P.Cell + P.DPadOffsetY,
			3.f * P.Cell, 3.f * P.Cell);
	}
	else
	{
		AddCluster(P.Margin + P.FaceOffsetX, BandBottom - 3.f * P.Face + P.FaceOffsetY,
			5.f * P.Face, 3.f * P.Face);
	}
	if (!bHasCluster)
	{
		return 0.f;
	}
	const float Share = WS2InterfaceStyle::LowVisionEnabled() ? 0.232f : 0.305f;
	const float CardLeft = 14.f;
	// The top-left slot starts below the 12-unit overlay padding and keeps 6 units bottom padding.
	const float CardBottom = 12.f + Share * (View.Y - 12.f) - 6.f;
	const float CardWidth = FMath::Min(WS2InterfaceStyle::HudMetric(WS2HudLayout::Constants::TopCardMobileMaxWidth),
		View.X * WS2HudLayout::Constants::TopCardMobileWidthFraction);
	const float Gap = 10.f;
	if (ClusterTop >= CardBottom + Gap)
	{
		return 0.f;
	}
	if (ClusterRight <= CardLeft || ClusterLeft >= CardLeft + CardWidth)
	{
		return 0.f;
	}
	return FMath::Max(0.f, ClusterRight + Gap - CardLeft);
}

float SWS2Hud::MobileTouchStackRightInset() const
{
	if (!bMobileLayout || !MobileTouchParams.bActive)
	{
		return 0.f;
	}
	if (State.IsValid() && State->bShopOpen)
	{
		// Waiting for peers keeps the top wave card clear of the large Y on the right.
		return State->bWaitingForShopPeers ? MobileTouchParams.ShopSlapReserve : 0.f;
	}
	if (MobileTouchParams.bOneHand)
	{
		return 0.f;
	}
	// Only the left-handed two-hand layout puts the D-pad in the upper-right band.
	if (!MobileTouchParams.bLeftHanded)
	{
		return 0.f;
	}
	const WS2HudLayout::FMobileTouchHudParams& P = MobileTouchParams;
	// Keep 10 units between the stack and the D-pad; the cards column already keeps 14 to the edge.
	return FMath::Max(0.f, P.Margin + 3.f * P.Cell + 10.f - 14.f - P.DPadOffsetX);
}

float SWS2Hud::MobileTouchStackReserve() const
{
	const float Base = WS2InterfaceStyle::LowVisionEnabled()
		? WS2HudLayout::Constants::MobileTopStackBottomReserveLowVision
		: WS2HudLayout::Constants::MobileTopStackBottomReserve;
	if (!bMobileLayout || !MobileTouchParams.bActive)
	{
		return Base;
	}
	if (State.IsValid() && State->bShopOpen)
	{
		return Base;
	}
	return FMath::Max(Base, MobileTouchParams.MenuBottom + MobileTouchParams.MenuHeight + 10.f);
}

void SWS2Hud::AddMaterialFlight(FVector2D ViewportPosition, int32 Amount)
{
	if (MaterialFlights.Num() == MaxMaterialFlights)
	{
		return;
	}
	const int32 OrbCount = Amount >= 5 ? 3 : FMath::Min(Amount, 2);
	MaterialFlights.Add({ViewportPosition, FPlatformTime::Seconds(), OrbCount});
	RequestTransientPaint();
}

void SWS2Hud::NotifyDamageNumber()
{
	RequestTransientPaint();
}

void SWS2Hud::PlayShopSlapFlash()
{
	ShopSlapFlashAt = FPlatformTime::Seconds();
	RequestTransientPaint();
}

void SWS2Hud::PlayHurtFlash(float Severity, const FLinearColor& Tint)
{
	HurtSeverity = FMath::Clamp(Severity, 0.f, 1.f);
	HurtTint = Tint;
	HurtStartedAt = FPlatformTime::Seconds();
	RequestTransientPaint();
}

void SWS2Hud::RequestTransientPaint()
{
	if (!bTransientTimerActive)
	{
		bTransientTimerActive = true;
		RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SWS2Hud::AdvanceTransientEffects));
	}
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SWS2Hud::ClearMaterialFlights()
{
	MaterialFlights.Reset();
	Invalidate(EInvalidateWidgetReason::Paint);
}

EActiveTimerReturnType SWS2Hud::AdvanceTransientEffects(double, float)
{
	const double Now = FPlatformTime::Seconds();
	MaterialFlights.RemoveAll([Now](const FMaterialFlight& Flight)
	{
		return Now - Flight.StartedAt >= MaterialOrbFlightSeconds
			+ (Flight.Count - 1) * MaterialOrbSpacingSeconds + MaterialArrivalSeconds;
	});
	Invalidate(EInvalidateWidgetReason::Paint);
	const bool bHurtFading = HurtStartedAt >= 0.0 && Now - HurtStartedAt < WS2CombatFeel::HurtFlashSeconds() + 0.2;
	const bool bLowHealth = State.IsValid() && State->Hp > 0.f && !State->bShopOpen && !HasRunResult() &&
		HpPercent() < WS2CombatFeel::LowHealthFraction();
	bool bDamageNumbersActive = false;
	if (GatherDamageNumbers.IsBound())
	{
		TArray<FWS2DamageNumberView> ActiveNumbers;
		GatherDamageNumbers.Execute(ActiveNumbers);
		bDamageNumbersActive = !ActiveNumbers.IsEmpty();
	}
	bTransientTimerActive = !MaterialFlights.IsEmpty() || Now - ShopSlapFlashAt < ShopSlapFlashSeconds ||
		bHurtFading || bLowHealth || bDamageNumbersActive;
	return bTransientTimerActive ? EActiveTimerReturnType::Continue : EActiveTimerReturnType::Stop;
}

int32 SWS2Hud::PaintDamageNumbers(FSlateWindowElementList& OutDrawElements, const FGeometry& Geometry, int32 LayerId) const
{
	if (!GatherDamageNumbers.IsBound() || !State.IsValid() || State->bShopOpen || HasRunResult())
	{
		return LayerId;
	}
	TArray<FWS2DamageNumberView> Numbers;
	GatherDamageNumbers.Execute(Numbers);
	if (Numbers.IsEmpty())
	{
		return LayerId;
	}
	const int32 DrawLimit = WS2HudStyle::DamageNumberDrawLimit();
	if (Numbers.Num() > DrawLimit)
	{
		Numbers.Sort([](const FWS2DamageNumberView& A, const FWS2DamageNumberView& B) { return A.Age < B.Age; });
		Numbers.SetNum(DrawLimit);
	}
	const FVector2D Size = Geometry.GetLocalSize();
	if (Size.X <= 0.0 || Size.Y <= 0.0)
	{
		return LayerId;
	}
	const float Dpi = Geometry.GetAccumulatedLayoutTransform().GetScale();
	const float Unit = FMath::Clamp(static_cast<float>(Size.Y) * Dpi / 900.f, 0.85f, 1.5f) / Dpi;
	constexpr double Lifetime = 0.78;
	constexpr double FadeTime = 0.24;
	int32 Layer = LayerId;
	for (const FWS2DamageNumberView& Number : Numbers)
	{
		if (Number.Age < 0.f || Number.Age >= Lifetime)
		{
			continue;
		}
		const float Alpha = static_cast<float>(FMath::Clamp((Lifetime - Number.Age) / FadeTime, 0.0, 1.0));
		const float Pop = 1.f + (Number.bCrit ? 0.34f : 0.22f)
			* static_cast<float>(1.0 - FMath::SmoothStep(0.0, 0.14, static_cast<double>(Number.Age)));
		const float Rise = 50.f * static_cast<float>(FMath::SmoothStep(0.0, Lifetime, static_cast<double>(Number.Age)));
		const FString Text = Number.Hits > 1
			? FString::Printf(TEXT("%d ×%d"), FMath::Max(1, FMath::RoundToInt(Number.Amount)), Number.Hits)
			: FString::FromInt(FMath::Max(1, FMath::RoundToInt(Number.Amount)));
		FSlateFontInfo Font = WS2InterfaceStyle::HudFont((Number.bCrit ? 23.f : 17.f) * Unit * Pop, true, true);
		Font.OutlineSettings.OutlineSize = FMath::Max(2, FMath::RoundToInt((Number.bCrit ? 3.f : 2.5f) * Unit));
		Font.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, Alpha);
		const FVector2D TextSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font);
		if (TextSize.X <= 0.0 || TextSize.Y <= 0.0)
		{
			continue;
		}
		const FVector2D Anchor(Number.ViewportPosition.X * Size.X, Number.ViewportPosition.Y * Size.Y);
		const double Lift = (28.0 + Number.Radius * 0.75) * Unit + Rise * Unit;
		FVector2D TopLeft(Anchor.X - TextSize.X * 0.5, Anchor.Y - Lift - TextSize.Y);
		TopLeft.X = FMath::Clamp(TopLeft.X, 4.0 * Unit, FMath::Max(4.0 * Unit, Size.X - TextSize.X - 4.0 * Unit));
		TopLeft.Y = FMath::Clamp(TopLeft.Y, 4.0 * Unit, FMath::Max(4.0 * Unit, Size.Y - TextSize.Y - 4.0 * Unit));
		const FLinearColor Color = Number.bCrit ? FLinearColor(1.f, 0.86f, 0.16f, Alpha) : FLinearColor(1.f, 1.f, 1.f, Alpha);
		FSlateDrawElement::MakeText(OutDrawElements, ++Layer,
			Geometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(TopLeft)), Text, Font,
			ESlateDrawEffect::NoPixelSnapping, Color);
	}
	return Layer;
}

int32 SWS2Hud::PaintHurtOverlay(FSlateWindowElementList& OutDrawElements, const FGeometry& Geometry, int32 LayerId) const
{
	if (!State.IsValid() || State->bShopOpen || HasRunResult())
	{
		return LayerId;
	}
	const FVector2D Size = Geometry.GetLocalSize();
	if (Size.X <= 0.0 || Size.Y <= 0.0)
	{
		return LayerId;
	}
	const double Now = FPlatformTime::Seconds();
	const WS2CombatFeel::FHurtView Hurt = WS2CombatFeel::HurtFeedback(
		HurtSeverity, Now - HurtStartedAt, HpPercent(), Now);
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FPaintGeometry Full = Geometry.ToPaintGeometry();
	int32 Layer = LayerId;
	const float TintAlpha = WS2InterfaceStyle::FlashAlpha(Hurt.TintAlpha);
	if (TintAlpha > 0.002f)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, ++Layer, Full, White, ESlateDrawEffect::None,
			HurtTint.CopyWithNewOpacity(TintAlpha));
	}
	if (Hurt.Pulse > 0.002f)
	{
		// The heartbeat is a frame, not a wash: it stays readable next to the
		// existing damage arcs, never hides the arena and stays red even when the
		// last hit was poison, so danger does not inherit a damage-source colour.
		const FLinearColor FrameTint(0.86f, 0.045f, 0.05f,
			WS2InterfaceStyle::FlashAlpha(0.16f * Hurt.Pulse));
		const double BandWidth = Size.X * 0.03;
		const double BandHeight = Size.Y * 0.03;
		const auto Band = [&](double X, double Y, double Width, double Height)
		{
			FSlateDrawElement::MakeBox(OutDrawElements, Layer + 1,
				Geometry.ToPaintGeometry(FVector2f(static_cast<float>(Width), static_cast<float>(Height)),
					FSlateLayoutTransform(FVector2f(static_cast<float>(X), static_cast<float>(Y)))),
				White, ESlateDrawEffect::None, FrameTint);
		};
		Band(0.0, 0.0, Size.X, BandHeight);
		Band(0.0, Size.Y - BandHeight, Size.X, BandHeight);
		Band(0.0, 0.0, BandWidth, Size.Y);
		Band(Size.X - BandWidth, 0.0, BandWidth, Size.Y);
		Layer += 1;
	}
	// The down state belongs to the revive panel; a dark overlay here would sit on
	// top of it and make the one readable message harder to read.
	return Layer;
}

int32 SWS2Hud::PaintPerfectEvade(FSlateWindowElementList& OutDrawElements, const FGeometry& Geometry,
	int32 LayerId, double Now) const
{
	// A perfect dodge is a discrete event, but the HUD only sees the Adrenalin
	// clock. A jump of more than half a second is a new surge: the remaining
	// time only falls, and the evade cooldown is longer than the jump window.
	if (State.IsValid())
	{
		const float AdrenalineLeft = State->AdrenalineSecondsLeft;
		if (LastAdrenalineSecondsLeft >= 0.f && AdrenalineLeft > LastAdrenalineSecondsLeft + 0.5f)
		{
			PerfectEvadeBannerAt = Now;
		}
		LastAdrenalineSecondsLeft = AdrenalineLeft;
	}
	if (!State.IsValid() || State->bShopOpen || State->bPlayerDown || HasRunResult()
		|| PerfectEvadeBannerAt < 0.0)
	{
		return LayerId;
	}
	constexpr double BannerSeconds = 1.15;
	constexpr double FadeSeconds = 0.25;
	const double Age = Now - PerfectEvadeBannerAt;
	if (Age < 0.0 || Age >= BannerSeconds)
	{
		return LayerId;
	}
	const FVector2D Size = Geometry.GetLocalSize();
	if (Size.X <= 0.0 || Size.Y <= 0.0)
	{
		return LayerId;
	}
	const float Alpha = static_cast<float>(FMath::Clamp((BannerSeconds - Age) / FadeSeconds, 0.0, 1.0));
	const float Dpi = Geometry.GetAccumulatedLayoutTransform().GetScale();
	const float Unit = FMath::Clamp(static_cast<float>(Size.Y) * Dpi / 900.f, 0.85f, 1.5f) / Dpi;
	const FString Text(TEXT("PERFEKT AUSGEWICHEN"));
	const FSlateFontInfo Font = WS2InterfaceStyle::HudFont(22.f * Unit, true);
	const FVector2D TextSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font);
	if (TextSize.X <= 0.0 || TextSize.Y <= 0.0)
	{
		return LayerId;
	}
	const float PadX = 24.f * Unit;
	const float PadY = 10.f * Unit;
	const float BoxWidth = static_cast<float>(TextSize.X) + PadX * 2.f;
	const float BoxHeight = static_cast<float>(TextSize.Y) + PadY * 2.f;
	const float X = (static_cast<float>(Size.X) - BoxWidth) * 0.5f;
	const float Y = FMath::Max(static_cast<float>(Size.Y) * 0.12f, 84.f * Unit);
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	int32 Layer = LayerId;
	FSlateDrawElement::MakeBox(OutDrawElements, ++Layer,
		Geometry.ToPaintGeometry(FVector2D(BoxWidth, BoxHeight), FSlateLayoutTransform(FVector2D(X, Y))),
		White, ESlateDrawEffect::None, WS2InterfaceStyle::Adrenaline.CopyWithNewOpacity(0.55f * Alpha));
	FSlateDrawElement::MakeBox(OutDrawElements, ++Layer,
		Geometry.ToPaintGeometry(FVector2D(BoxWidth - 4.f * Unit, BoxHeight - 4.f * Unit),
			FSlateLayoutTransform(FVector2D(X + 2.f * Unit, Y + 2.f * Unit))),
		White, ESlateDrawEffect::None, FLinearColor(0.012f, 0.02f, 0.032f, 0.92f * Alpha));
	FSlateDrawElement::MakeText(OutDrawElements, ++Layer,
		Geometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(FVector2D(X + PadX, Y + PadY))),
		Text, Font, ESlateDrawEffect::NoPixelSnapping, FLinearColor(1.f, 0.90f, 0.64f, Alpha));
	return Layer;
}

int32 SWS2Hud::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
#if !UE_BUILD_SHIPPING
	static const FString HudLayoutPath = []()
	{
		FString Value;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2hudlayout="), Value) && !Value.IsEmpty())
		{
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(Value), true);
		}
		return Value;
	}();
	if (!HudLayoutPath.IsEmpty())
	{
		const double LayoutNow = FPlatformTime::Seconds();
		if (LayoutNow >= NextLayoutTrace)
		{
			NextLayoutTrace = LayoutNow + 0.1;
			WriteHudLayoutTrace(HudLayoutPath, AllottedGeometry);
		}
	}
#endif
	// Floating damage numbers belong to the arena layer, not above HUD cards.
	// Paint them before the widgets so a card never looks overprinted by "14 ×5".
	const double Now = FPlatformTime::Seconds();
	int32 BaseLayer = PaintDamageNumbers(OutDrawElements, AllottedGeometry, LayerId);
	BaseLayer = SCompoundWidget::OnPaint(
		Args, AllottedGeometry, MyCullingRect, OutDrawElements, BaseLayer, InWidgetStyle, bParentEnabled);
	const double FlashAge = Now - ShopSlapFlashAt;
	if (State.IsValid() && State->bShopOpen && FlashAge >= 0.0 && FlashAge < ShopSlapFlashSeconds)
	{
		const float Alpha = WS2InterfaceStyle::FlashAlpha(0.43f * FMath::Square(1.f - static_cast<float>(FlashAge / ShopSlapFlashSeconds)));
		FSlateDrawElement::MakeBox(OutDrawElements, ++BaseLayer, AllottedGeometry.ToPaintGeometry(),
			FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, FLinearColor(1.f, 0.028f, 0.045f, Alpha));
	}
	BaseLayer = PaintHurtOverlay(OutDrawElements, AllottedGeometry, BaseLayer);
	BaseLayer = PaintPerfectEvade(OutDrawElements, AllottedGeometry, BaseLayer, Now);
	if (MaterialFlights.IsEmpty() || !MaterialCounter.IsValid() || !State.IsValid() || State->bShopOpen || HasRunResult())
	{
		return BaseLayer;
	}

	const FGeometry& CounterGeometry = MaterialCounter->GetCachedGeometry();
	const FVector2D CounterSize(CounterGeometry.GetLocalSize().ComponentMin(MaterialCounter->GetDesiredSize()));
	if (CounterSize.X <= 0.0 || CounterSize.Y <= 0.0)
	{
		return BaseLayer;
	}
	const FVector2D Destination(AllottedGeometry.AbsoluteToLocal(CounterGeometry.LocalToAbsolute(CounterSize * 0.5)));
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const float Dpi = AllottedGeometry.GetAccumulatedLayoutTransform().GetScale();
	const float Unit = FMath::Clamp(static_cast<float>(Size.Y) * Dpi / 720.f, 0.78f, 1.65f) / Dpi;
	const int32 Layer = BaseLayer + 1;
	const FPaintGeometry Canvas = AllottedGeometry.ToPaintGeometry();
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const auto DrawOrb = [&](FVector2D Center, float Diameter, int32 OrbLayer, const FLinearColor& Color)
	{
		const FPaintGeometry Geometry = AllottedGeometry.ToPaintGeometry(FVector2f(Diameter, Diameter),
			FSlateLayoutTransform(FVector2f(Center - FVector2D(Diameter * 0.5))));
		FSlateDrawElement::MakeRotatedBox(OutDrawElements, OrbLayer, Geometry, White,
			ESlateDrawEffect::NoPixelSnapping, UE_PI / 4.f, TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement, Color);
	};

	static const FString ShotPath = []
	{
		FString Value;
		FParse::Value(FCommandLine::Get(), TEXT("ws2materialshot="), Value);
		return Value;
	}();
	static const bool bProof = FParse::Param(FCommandLine::Get(), TEXT("ws2materialflighttrace")) || !ShotPath.IsEmpty();
	static bool bRequestedShot = false;
	float Arrival = 0.f;
	for (const FMaterialFlight& Flight : MaterialFlights)
	{
		const FVector2D Start = Flight.ViewportPosition * Size;
		for (int32 Index = 0; Index < Flight.Count; ++Index)
		{
			const double Age = Now - Flight.StartedAt - Index * MaterialOrbSpacingSeconds;
			if (Age < 0.0)
			{
				continue;
			}
			if (Age >= MaterialOrbFlightSeconds)
			{
				const float Pulse = 1.f - static_cast<float>((Age - MaterialOrbFlightSeconds) / MaterialArrivalSeconds);
				Arrival = FMath::Max(Arrival, Pulse);
				if (bProof && !Flight.bTracedArrival)
				{
					Flight.bTracedArrival = true;
					UE_LOG(LogWS2Hud, Display, TEXT("MATERIAL HUD ARRIVAL target=(%.1f,%.1f) counter=\"%s\""),
						Destination.X, Destination.Y, *MaterialCounter->GetText().ToString());
				}
				continue;
			}

			const auto PositionAt = [&](double T)
			{
				const double Travel = T * (0.65 + 0.35 * T);
				const double Arc = 4.0 * T * (1.0 - T);
				const FVector2D Lift((Index - 1) * Size.Y * 0.045, -Size.Y * (0.12 + Index * 0.026));
				return FMath::Lerp(Start, Destination, Travel) + Lift * Arc;
			};
			const double Progress = Age / MaterialOrbFlightSeconds;
			const FVector2D Position = PositionAt(Progress);
			const FVector2D Tail = PositionAt(FMath::Max(0.0, Progress - 0.10));
			const float OrbSize = Unit * FMath::Lerp(14.0f, 7.0f, static_cast<float>(Progress));
			const FLinearColor Glow(0.21f, 1.f, 0.57f, 0.60f);
			FSlateDrawElement::MakeLines(OutDrawElements, Layer, Canvas, {FVector2f(Tail), FVector2f(Position)},
				ESlateDrawEffect::NoPixelSnapping, Glow, true, 3.5f * Unit);
			DrawOrb(Position, OrbSize + 4.f * Unit, Layer + 1, FLinearColor(0.015f, 0.052f, 0.051f, 0.96f));
			DrawOrb(Position, OrbSize, Layer + 2, FLinearColor(0.26f, 1.f, 0.62f, 1.f));
			DrawOrb(Position - FVector2D(0.8, 1.3) * Unit, OrbSize * 0.40f, Layer + 3, FLinearColor(0.96f, 1.f, 0.78f, 1.f));
			if (bProof && !Flight.bTracedFlight && Progress >= 0.32 && Progress < 0.69)
			{
				Flight.bTracedFlight = true;
				UE_LOG(LogWS2Hud, Display, TEXT("MATERIAL HUD FLIGHT start=(%.1f,%.1f) orb=(%.1f,%.1f) target=(%.1f,%.1f) orbs=%d canvas=(%.1f,%.1f)"),
					Start.X, Start.Y, Position.X, Position.Y, Destination.X, Destination.Y, Flight.Count, Size.X, Size.Y);
				if (GFrameCounter >= 165 && !bRequestedShot && !ShotPath.IsEmpty() && !FScreenshotRequest::IsScreenshotRequested())
				{
					bRequestedShot = true;
					FScreenshotRequest::RequestScreenshot(ShotPath, true, false);
				}
			}
		}
	}
	if (Arrival > 0.f)
	{
		const FVector2f Center(Destination);
		const float W = static_cast<float>(CounterSize.X * CounterGeometry.GetAccumulatedLayoutTransform().GetScale() / Dpi) * 0.5f;
		const float H = static_cast<float>(CounterSize.Y * CounterGeometry.GetAccumulatedLayoutTransform().GetScale() / Dpi) * 0.5f;
		const FVector2f Extent(W + (8.f - 4.f * Arrival) * Unit, H + (5.f - 4.f * Arrival) * Unit);
		const FVector2f NW = Center - Extent;
		const FVector2f SE = Center + Extent;
		FSlateDrawElement::MakeLines(OutDrawElements, Layer + 3, Canvas, {NW, {SE.X, NW.Y}, SE, {NW.X, SE.Y}, NW},
			ESlateDrawEffect::NoPixelSnapping, FLinearColor(0.34f, 1.f, 0.64f, Arrival * 0.94f), true, 1.8f * Unit);
	}
	return Layer + 3;
}

float SWS2Hud::GetTopHudStackBottomFraction() const
{
	// Measure the real rendered stack (wave card, contract/bounty cards, boss
	// panel, boss warning card) instead of guessing from the viewport height.
	// The stack sits inside a scale-to-fit box, so its cached geometry already
	// includes every resolution, interface-scale and aspect-ratio adjustment.
	if (!LayoutTopStack.IsValid())
	{
		return 0.f;
	}
	const FGeometry& RootGeometry = GetCachedGeometry();
	const FGeometry& StackGeometry = LayoutTopStack->GetCachedGeometry();
	const FVector2D RootLocal = RootGeometry.GetLocalSize();
	const FVector2D StackLocal = StackGeometry.GetLocalSize();
	if (RootLocal.Y <= 0.0 || StackLocal.Y <= 0.0 || StackLocal.X <= 0.0)
	{
		return 0.f;
	}
	const FVector2D BottomAbsolute = StackGeometry.LocalToAbsolute(FVector2D(StackLocal.X * 0.5, StackLocal.Y));
	const FVector2D BottomLocal = RootGeometry.AbsoluteToLocal(BottomAbsolute);
	const double Fraction = BottomLocal.Y / RootLocal.Y;
	return FMath::IsFinite(Fraction) && Fraction > 0.0 && Fraction < 0.90 ? static_cast<float>(Fraction) : 0.f;
}

void SWS2Hud::WriteHudLayoutTrace(const FString& Path, const FGeometry& RootGeometry) const
{
	// The screenshot is window-relative, but Slate absolute coordinates are
	// desktop-relative. Remove the window origin so the proof can sample the
	// capture directly.
	FVector2D WindowOrigin = FVector2D::ZeroVector;
	if (const TSharedPtr<SWindow> Window = FSlateApplication::Get().FindWidgetWindow(SharedThis(this)))
	{
		WindowOrigin = Window->GetPositionInScreen();
	}
	const auto Rect = [&WindowOrigin](const TSharedPtr<SWidget>& Widget)
	{
		if (!Widget.IsValid())
		{
			return FString(TEXT("none"));
		}
		const FGeometry& Geometry = Widget->GetCachedGeometry();
		if (Geometry.GetLocalSize().X <= 0.f || Geometry.GetLocalSize().Y <= 0.f)
		{
			return FString(TEXT("none"));
		}
		const FVector2D Position = Geometry.LocalToAbsolute(FVector2D::ZeroVector) - WindowOrigin;
		const FVector2D Size = Geometry.GetAbsoluteSize();
		return FString::Printf(TEXT("%.2f,%.2f,%.2f,%.2f"), Position.X, Position.Y, Size.X, Size.Y);
	};
	// The rects are already window-relative; the capture root starts at 0,0.
	const FVector2D RootPosition = FVector2D::ZeroVector;
	const FVector2D RootSize = RootGeometry.GetAbsoluteSize();
	const FString Line = FString::Printf(
		TEXT("HUD LAYOUT root=%.2f,%.2f,%.2f,%.2f dpi=%.3f window=%.1f,%.1f card=%s dodgeRow=%s dodgeBar=%s ")
		TEXT("adrenalineRow=%s adrenalineBar=%s levelRow=%s weaponRow=%s secondaryRow=%s ")
		TEXT("flow=%s buildBar=%s preview=%s previewButtons=%s deathCoach=%s deathCause=%s deathTip=%s shop=%s boss=%s time=%.6f\n"),
		RootPosition.X, RootPosition.Y, RootSize.X, RootSize.Y,
		RootGeometry.GetAccumulatedLayoutTransform().GetScale(),
		WindowOrigin.X, WindowOrigin.Y,
		*Rect(LayoutCard), *Rect(LayoutDodgeRow), *Rect(LayoutDodgeBar),
		*Rect(LayoutAdrenalineRow), *Rect(LayoutAdrenalineBar),
		*Rect(LayoutLevelRow), *Rect(LayoutWeaponRow), *Rect(LayoutSecondaryRow),
		*Rect(LayoutFlowRow), *Rect(LayoutBuildBar), *Rect(LayoutPreviewCard), *Rect(LayoutPreviewButtons),
		*Rect(LayoutDeathCoach), *Rect(LayoutDeathCause), *Rect(LayoutDeathTip), *Rect(ShopPanelWidget),
		*Rect(LayoutBossPanel), FPlatformTime::Seconds());
	FFileHelper::SaveStringToFile(Line, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(), EFileWrite::FILEWRITE_Append);
}

void SWS2Hud::UpdateOverlayFocus(int32 UserIndex)
{
	if (!State.IsValid() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	FSlateApplication& Slate = FSlateApplication::Get();
	const TSharedPtr<SWidget> Focused = Slate.GetUserFocusedWidget(UserIndex);
	TArray<TSharedPtr<SButton>, TInlineAllocator<24>> Candidates;
	if (HasRunResult())
	{
		Candidates.Add(RestartRunButton);
		Candidates.Add(LeaveRunButton);
	}
	else if (State->bShopOpen && !State->bWaitingForShopPeers)
	{
		Candidates.Append(ShopPurchaseButtons);
		if (IsShopInventoryOpen())
		{
			Candidates.Append(ShopInventoryButtons);
			Candidates.Add(ShopRecipesButton);
			Candidates.Add(ShopFuseButton);
			Candidates.Append(ShopFusionGoalButtons);
		}
		if (!State->bLevelUp)
		{
			Candidates.Append(ShopReservationButtons);
			Candidates.Add(ShopReadyButton);
			Candidates.Add(ShopRerollButton);
		}
	}
	const auto CanFocus = [](const TSharedPtr<SWidget>& Widget)
	{
		return Widget.IsValid() && Widget->GetVisibility().IsVisible() && Widget->IsEnabled();
	};
	for (const TSharedPtr<SButton>& Button : Candidates)
	{
		if (Focused == Button && CanFocus(Button))
		{
			return;
		}
	}
	// Recipes, fusion and fusion-goal buttons are shop buttons too. While focus
	// sits on a visible, enabled widget inside the shop panel, keep it so the
	// controller can move between all of them instead of being pulled back to
	// the first offer on every tick.
	if (State->bShopOpen && ShopPanelWidget.IsValid() && Focused.IsValid() && Focused != ShopPanelWidget
		&& ShopPanelWidget->HasFocusedDescendants() && CanFocus(Focused))
	{
		return;
	}
	for (const TSharedPtr<SButton>& Button : Candidates)
	{
		if (CanFocus(Button) && Slate.SetUserFocus(UserIndex, Button, EFocusCause::Navigation))
		{
			return;
		}
	}
	if (Focused.IsValid() && HasUserFocusedDescendants(UserIndex))
	{
		Slate.SetUserFocusToGameViewport(UserIndex, EFocusCause::SetDirectly);
	}
}

bool SWS2Hud::CloseShopInventory()
{
	if (!IsShopInventoryOpen())
	{
		return false;
	}
	InventoryRun = InventoryWave = PendingRecycleSlot = PendingRecycleRevision = INDEX_NONE;
	bFusionSelection = false;
	PendingFusionTarget = PendingFusionSource = PendingFusionRevision = INDEX_NONE;
	return true;
}

void SWS2Hud::Construct(const FArguments& InArgs)
{
	State = InArgs._State;
	bMobileLayout = InArgs._MobileLayout;
	// Desktop opens the fusion view without the recipe list so the cards keep
	// their readable scale; the Rezepte button in the fusion row toggles it.
	// Mobile keeps the paged recipe panel visible in fusion selection.
	bShowFusionRecipes = bMobileLayout;
	AbilityShortcut = InArgs._AbilityShortcut;
	EvadeShortcut = InArgs._EvadeShortcut;
	MovementShortcut = InArgs._MovementShortcut;
	GatherDamageNumbers = InArgs._GatherDamageNumbers;
	OnPickShop = InArgs._OnPickShop;
	OnRecycleShopWeapon = InArgs._OnRecycleShopWeapon;
	OnFuseShopWeapons = InArgs._OnFuseShopWeapons;
	OnRerollShop = InArgs._OnRerollShop;
	OnChooseWaveContract = InArgs._OnChooseWaveContract;
	OnToggleShopReservation = InArgs._OnToggleShopReservation;
	OnSkipShop = InArgs._OnSkipShop;
	OnSkipFirstSteps = InArgs._OnSkipFirstSteps;
	OnRestartRun = InArgs._OnRestartRun;
	OnLeaveRun = InArgs._OnLeaveRun;
	OnSaveCopyRunReport = InArgs._OnSaveCopyRunReport;
	ShopPurchaseButtons.SetNum(ShopSlotCount);
	ShopReservationButtons.SetNum(ShopSlotCount);
	ShopCardFrames.SetNum(ShopSlotCount);
	ShopInventoryButtons.SetNum(FWS2ShopWeaponSlot::Count);
	ShopFusionGoalButtons.SetNum(8);

	// Weapon rows are rebuilt in Tick whenever the weapon list changes, so the
	// row count follows the data instead of a fixed slot limit.
	TSharedRef<SWidget> WeaponLabelSlot = SNew(SScaleBox)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		.Stretch(EStretch::ScaleToFitX)
		.StretchDirection(EStretchDirection::DownOnly)
		[
			SAssignNew(LayoutWeaponRows, SVerticalBox)
		];

	// Keep long arena names and wave captions within the mobile card at every
	// text preference; desktop retains its original centered text widgets.
	const auto FitMobileCenterLabel = [this](const TSharedRef<SWidget>& Label) -> TSharedRef<SWidget>
	{
		if (bMobileLayout || WS2InterfaceStyle::LowVisionEnabled())
		{
			return SNew(SScaleBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
				.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
				[ Label ];
		}
		return Label;
	};

				// High-text mobile cards use the wider 360 card so the fitted rule text
		// stays at least as large as the 100 % rule text after the stack scale.
		const auto MobileWaveCardWidth = [this]() -> float
		{
			return WS2InterfaceStyle::TextPercent() > 100
				? 360.f : WS2HudLayout::Constants::WaveCardMobileWidth;
		};

		// Measure mobile wave rule rows directly so a scaled TopStack never clips
		// the centered rule label (nested ScaleToFitX boxes under-scale there).
		const auto FitMobileRuleFont = [this, MobileWaveCardWidth](float BasePoints) -> FSlateFontInfo
	{
		const FSlateFontInfo BaseFont = WS2InterfaceStyle::HudFont(BasePoints, true);
		if (!bMobileLayout || !FSlateApplication::IsInitialized())
		{
			return BaseFont;
		}
		const FString Rule = ArenaRuleText().ToString();
		const FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer();
		if (Rule.IsEmpty() || !Renderer)
		{
			return BaseFont;
		}
		TArray<FString> Lines;
		Rule.ParseIntoArray(Lines, TEXT("\n"), false);
		const TSharedRef<FSlateFontMeasure> Measure = Renderer->GetFontMeasureService();
		float Widest = 0.f;
		for (const FString& Line : Lines)
		{
			Widest = FMath::Max(Widest, static_cast<float>(Measure->Measure(Line, BaseFont).X));
		}
		// Card width minus 2 x 16 card padding and 12 safety.
		const float Available = WS2InterfaceStyle::HudMetric(MobileWaveCardWidth()) - 44.f;
		if (Widest <= Available || Widest <= 0.f)
		{
			return BaseFont;
		}
		return WS2InterfaceStyle::HudFont(BasePoints * Available / Widest, true);
	};

	// Long preview lines (boss and arena events) shrink to one line on desktop
	// instead of wrapping a single trailing word; touch keeps wrapping.
	const auto FitPreviewLine = [this](const TSharedRef<SWidget>& Label) -> TSharedRef<SWidget>
	{
		if (bMobileLayout)
		{
			return Label;
		}
		return SNew(SScaleBox)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.Stretch(EStretch::ScaleToFitX)
			.StretchDirection(EStretchDirection::DownOnly)
			[ Label ];
	};

	// The card itself stays visible. The shop hides the outer slot instead, so
	// the mobile scale wrapper keeps a non-zero desired size across shop visits.
	TSharedRef<SWidget> TopLeftCard = SAssignNew(LayoutCard, SBox)
		.WidthOverride_Lambda([this]() -> FOptionalSize
		{
			if (!bMobileLayout)
			{
				return FOptionalSize(WS2InterfaceStyle::HudMetric(380.f));
			}
			// Narrow phone screens shrink the card just enough to keep the
			// centered wave and preview cards clear to the right.
			return FOptionalSize(ResponsiveMobileWidth(
				WS2InterfaceStyle::HudMetric(WS2HudLayout::Constants::TopCardMobileMaxWidth),
				WS2HudLayout::Constants::TopCardMobileWidthFraction));
		})
		.Visibility(EVisibility::SelfHitTestInvisible)
		[
				Card(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return HeroText(); })
						.Visibility_Lambda([this] { return bMobileLayout && WS2InterfaceStyle::LowVisionEnabled()
							? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 28.f : 19.f); })
						.ColorAndOpacity(AccentColor)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 2.f)
					[
						SNew(SBox).HeightOverride(9.f)
						[
							SNew(SProgressBar)
							.FillImage(WS2InterfaceStyle::ProgressFill())
							.Percent_Lambda([this] { return HpPercent(); })
							.FillColorAndOpacity(FLinearColor(0.92f, 0.24f, 0.30f, 1.f))
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 8.f)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return HpText(); })
						.Visibility_Lambda([this] { return bMobileLayout && WS2InterfaceStyle::LowVisionEnabled()
							? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 13.f, false); })
						.ColorAndOpacity(ValueColor)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)
					[
						SAssignNew(LayoutFlowRow, SVerticalBox)
						.Visibility_Lambda([this] { return State.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return FlowText(); })
							.AutoWrapText(true)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 12.f, true); })
							.ColorAndOpacity_Lambda([this] { return State.IsValid() && State->bFlowZugabeReady
								? FLinearColor(1.f, 0.86f, 0.32f, 1.f) : LabelColor; })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
						[
							SNew(SBox).HeightOverride(bMobileLayout ? 6.f : 5.f)
							[
								SNew(SProgressBar)
								.FillImage(WS2InterfaceStyle::ProgressFill())
								.Percent_Lambda([this] { return FlowCharge(); })
								.FillColorAndOpacity_Lambda([this] { return State.IsValid() && State->bFlowZugabeReady
									? FLinearColor(1.f, 0.82f, 0.30f, 1.f) : FLinearColor(0.42f, 0.78f, 1.f, 1.f); })
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)
					[
						SAssignNew(LayoutBuildBar, SVerticalBox)
						.Visibility_Lambda([this] { return IsBuildBarVisible()
							? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return !SynergyTitleText().IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text_Lambda([this] { return SynergyTitleText(); })
							.AutoWrapText(false)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 11.f, false); })
							.ColorAndOpacity_Lambda([this] { return State.IsValid() && State->BuildBar.bSynergyActive
								? RewardColor : LabelColor; })
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SScaleBox)
							.HAlign(HAlign_Left)
							.VAlign(VAlign_Center)
							.Stretch(EStretch::ScaleToFitX)
							.StretchDirection(EStretchDirection::DownOnly)
							.Visibility_Lambda([this] { return !SynergyStateText().IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							[
								SNew(STextBlock)
								.Text_Lambda([this] { return SynergyStateText(); })
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 11.f, false); })
								.ColorAndOpacity_Lambda([this] { return State.IsValid() && State->BuildBar.bSynergyActive
									? RewardColor : LabelColor; })
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SScaleBox)
							.HAlign(HAlign_Left)
							.VAlign(VAlign_Center)
							.Stretch(EStretch::ScaleToFitX)
							.StretchDirection(EStretchDirection::DownOnly)
							.Visibility_Lambda([this] { return !SynergyThresholdText().IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							[
								SNew(STextBlock)
								.Text_Lambda([this] { return SynergyThresholdText(); })
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 11.f, false); })
								.ColorAndOpacity(LabelColor)
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SAssignNew(LayoutSynergyHints, SVerticalBox)
							.Visibility_Lambda([this] { return !bMobileLayout && State.IsValid() && !State->BuildBar.SynergyHint.IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 2.f)
						[
							SNew(SBox).HeightOverride(4.f)
							.Visibility_Lambda([this] { return State.IsValid() && !State->BuildBar.SynergyState.IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							[
								SNew(SProgressBar)
								.FillImage(WS2InterfaceStyle::ProgressFill())
								.Percent_Lambda([this] { return BuildSynergyCharge(); })
								.FillColorAndOpacity(FLinearColor(0.56f, 0.86f, 0.62f, 1.f))
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return State.IsValid() && !State->BuildBar.Buffs.IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text_Lambda([this] { return BuildBuffsText(); })
							.AutoWrapText(true)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 18.f : 11.f, false); })
							.ColorAndOpacity(FLinearColor(1.f, 0.78f, 0.46f, 1.f))
						]
					]
					// The touch HUD keeps the top-left card compact so the large on-screen
					// controls never cover the player's status rows.
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
					[
						SNew(SBox)
						.Visibility_Lambda([this] { return bMobileLayout ? EVisibility::Collapsed : EVisibility::Visible; })
						[ AbilityCard() ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
					[
						SNew(SBox)
						.Visibility_Lambda([this] { return bMobileLayout ? EVisibility::Collapsed : EVisibility::Visible; })
						[ EvadeCard() ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
					[
						SAssignNew(LayoutLevelRow, SBox)
						.Visibility_Lambda([this] { return bMobileLayout || WS2InterfaceStyle::LowVisionEnabled()
							? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
						[
							StatRow(bMobileLayout, TEXT("LEVEL"), TAttribute<FText>::CreateLambda([this] { return LevelText(); }))
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
					[
						SNew(SBox)
						.Visibility_Lambda([this] { return State.IsValid() && State->PartyRows.Num() > 1
							? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
						[
							PartyPanel()
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return MetaText(); })
						.Visibility_Lambda([this] { return bMobileLayout ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
						.AutoWrapText(bMobileLayout)
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 10.f, false); })
						.ColorAndOpacity(FLinearColor(0.58f, 0.72f, 0.58f, 0.9f))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)
					[
						SAssignNew(LayoutWeaponRow, SBox)
						.Visibility_Lambda([this] { return bMobileLayout || WS2InterfaceStyle::LowVisionEnabled()
							? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(bMobileLayout ? FMargin(0.f) : FMargin(0.f, 1.f, 12.f, 1.f))
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("WAFFE")))
							.Visibility(bMobileLayout ? EVisibility::Collapsed : EVisibility::HitTestInvisible)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 11.f, false); })
							.ColorAndOpacity(LabelColor)
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							WeaponLabelSlot
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
						[
							SNew(SBox)
							.WidthOverride(bMobileLayout ? FOptionalSize(36.f) : FOptionalSize())
							.HeightOverride(bMobileLayout ? FOptionalSize(36.f) : FOptionalSize())
							.Visibility_Lambda([this] { return bMobileLayout ? EVisibility::Collapsed
								: (WeaponSpriteBrush() ? EVisibility::HitTestInvisible : EVisibility::Collapsed); })
							[
								SNew(SImage).Image(this, &SWS2Hud::WeaponSpriteBrush)
							]
						]
						]
					]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return PrimaryUpgradeBadgeVisibility(); })
							.Text_Lambda([this] { return UpgradeWeaponBadgeText(); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 18.f : 10.f, false); })
							.ColorAndOpacity_Lambda([this] { return UpgradeBadgeColor(); })
							.AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, 2.f)
						[
							SNew(SVerticalBox)
							.Visibility_Lambda([this] { return !bMobileLayout && State.IsValid() && State->DartRounds != INDEX_NONE
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
							[
								SNew(STextBlock)
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 11.f); })
								.ColorAndOpacity_Lambda([this] { return State.IsValid() && State->DartReloadLeft > 0.f
									? FLinearColor(1.f, 0.70f, 0.37f) : FLinearColor(1.f, 0.82f, 0.74f); })
								.Text_Lambda([this] {
									if (!State.IsValid()) { return FText::GetEmpty(); }
									return State->DartReloadLeft > 0.f ? FText::FromString(TEXT("Darts · Nachladen"))
										: FText::FromString(FString::Printf(TEXT("Darts · %d/%d"), State->DartRounds, WS2Dart::MagazineSize));
								})
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(SBox).HeightOverride(4.f)
								[
									SNew(SProgressBar)
									.FillImage(WS2InterfaceStyle::ProgressFill())
									.FillColorAndOpacity_Lambda([this] { return State.IsValid() && State->DartReloadLeft > 0.f
										? FLinearColor(1.f, 0.57f, 0.19f) : FLinearColor(0.82f, 0.16f, 0.25f); })
									.Percent_Lambda([this] {
										if (!State.IsValid()) { return 0.f; }
																				return State->DartReloadLeft > 0.f
											? 1.f - FMath::Clamp(State->DartReloadLeft / WS2Dart::ReloadSeconds, 0.f, 1.f)
											: FMath::Clamp(static_cast<float>(State->DartRounds) / WS2Dart::MagazineSize, 0.f, 1.f);
									})
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, 2.f)
						[
							SAssignNew(LayoutSecondaryRow, SBox)
							[
								SNew(SVerticalBox)
								.Visibility_Lambda([this] { return !bMobileLayout && !WS2InterfaceStyle::LowVisionEnabled()
									&& State.IsValid() && State->SecondaryWeaponTier != INDEX_NONE
									? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
								+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
								[
									SNew(SScaleBox)
									.HAlign(HAlign_Left)
									.VAlign(VAlign_Center)
									.Stretch(EStretch::ScaleToFitX)
									.StretchDirection(EStretchDirection::DownOnly)
									[
										SNew(STextBlock)
										.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 11.f); })
										.ColorAndOpacity_Lambda([this] { return State.IsValid() && State->bSecondaryWeaponReady
											? FLinearColor(0.54f, 0.93f, 0.68f) : FLinearColor(1.f, 0.70f, 0.37f); })
										.AutoWrapText(bMobileLayout)
										.Text_Lambda([this] {
											if (!State.IsValid()) { return FText::GetEmpty(); }
											return FText::FromString(TEXT("ZWEITWAFFE · ") + WS2HudStyle::SecondaryWeaponStateText(
												State->SecondaryWeaponName, State->SecondaryCooldownLeft, State->bSecondaryWeaponReady));
										})
									]
								]
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(SBox).HeightOverride(4.f)
									[
										SNew(SProgressBar)
										.FillImage(WS2InterfaceStyle::ProgressFill())
										.FillColorAndOpacity_Lambda([this] { return State.IsValid() && State->bSecondaryWeaponReady
											? FLinearColor(0.35f, 0.86f, 0.58f) : FLinearColor(1.f, 0.57f, 0.19f); })
										.Percent_Lambda([this] {
											if (!State.IsValid()) { return 0.f; }
											return WS2HudStyle::SecondaryWeaponCharge(
												State->SecondaryCooldownLeft, State->SecondaryCooldownLength, State->bSecondaryWeaponReady);
										})
									]
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
								[
									SNew(STextBlock)
									.Visibility_Lambda([this] { return InlineSecondaryUpgradeBadgeVisibility(); })
									.Text_Lambda([this] { return SecondaryUpgradeBadgeText(); })
									.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(10.f, false); })
									.ColorAndOpacity_Lambda([this] { return SecondaryUpgradeBadgeColor(); })
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, 2.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return CompactSecondaryUpgradeBadgeVisibility(); })
							.Text_Lambda([this] { return SecondaryUpgradeBadgeText(); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 15.f : 10.f, false); })
							.ColorAndOpacity_Lambda([this] { return SecondaryUpgradeBadgeColor(); })
							.AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
						[
							SNew(SBox)
							.Visibility_Lambda([this] { return IsOnboardingRecallVisible()
								? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
							[
								SNew(SWS2FocusButton)
								.ButtonStyle(&WS2InterfaceStyle::Button())
								.ContentPadding(FMargin(9.f, 4.f))
								.AccessibleText(FText::FromString(TEXT("Tipp anzeigen")))
								.OnClicked_Lambda([this]
								{
									ReopenOnboardingHint();
									return FReply::Handled();
								})
								[
									SNew(STextBlock)
									.Text(FText::FromString(TEXT("Tipp anzeigen")))
									.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(10.f); })
									.ColorAndOpacity(AccentColor)
								]
							]
						]
					)
			];
	// The touch HUD keeps the top-left card above the twin-stick D-pad row.
	// The clusters end at 58 % of the height and are up to 3 x 92 Slate units
	// tall (130 % low-vision size), so the card gets the remaining strip above
	// them and scales down only as far as needed.
	const float TopLeftShare = WS2InterfaceStyle::LowVisionEnabled() ? 0.232f : 0.305f;
	TSharedRef<SWidget> TopLeftSlot = TopLeftCard;
	if (bMobileLayout)
	{
		TopLeftSlot = SNew(SVerticalBox)
			+ SVerticalBox::Slot().FillHeight(TopLeftShare).HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SScaleBox)
				.HAlign(HAlign_Left)
				.VAlign(VAlign_Top)
				.Stretch(EStretch::ScaleToFit)
				.StretchDirection(EStretchDirection::DownOnly)
				.Visibility(EVisibility::SelfHitTestInvisible)
				[
					TopLeftCard
				]
			]
			+ SVerticalBox::Slot().FillHeight(1.f - TopLeftShare)
			[
				SNullWidget::NullWidget
			];
	}
	TopLeftSlot = SNew(SBox)
		.Visibility_Lambda([this] { return State.IsValid() && State->bShopOpen && !State->bWaitingForShopPeers
			? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
		[
			TopLeftSlot
		];
	const EHorizontalAlignment StackAlign = bMobileLayout ? HAlign_Right : HAlign_Center;
	const TSharedRef<SWidget> TopStackWidget =
			SNew(SScaleBox)
			.HAlign(StackAlign)
			.VAlign(VAlign_Top)
			.Stretch(EStretch::ScaleToFit)
			.StretchDirection(EStretchDirection::DownOnly)
			.Visibility(EVisibility::SelfHitTestInvisible)
			[
				SAssignNew(LayoutTopStack, SBox)
				.Visibility(EVisibility::SelfHitTestInvisible)
				[
					SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(StackAlign).Padding(0.f, 0.f, 0.f, bMobileLayout ? 4.f : 5.f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor_Lambda([this]
				{
					const FLinearColor Tint = CoopSignalColor();
					return FLinearColor(0.025f, 0.032f, 0.052f,
						FMath::Clamp(0.72f * Tint.A + 0.14f * (Tint.A > 0.f ? 1.f : 0.f), 0.f, 0.88f));
				})
				.Padding(FMargin(bMobileLayout ? 12.f : 16.f, bMobileLayout ? 2.f : 4.f))
				.Visibility_Lambda([this] { return CoopSignalText().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return CoopSignalText(); })
						.Justification(ETextJustify::Center)
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 23.f : 17.f, true); })
						.ColorAndOpacity_Lambda([this] { return FSlateColor(CoopSignalColor()); })
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return CoopSignalSublineText(); })
						.Visibility_Lambda([this] { return CoopSignalSublineText().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
						.Justification(ETextJustify::Center)
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 12.f, false); })
						.ColorAndOpacity_Lambda([this] { return FSlateColor(CoopSignalColor()); })
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(StackAlign).Padding(0.f, 0.f, 0.f, bMobileLayout ? 4.f : 5.f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor_Lambda([this]
				{
					return FLinearColor(0.028f, 0.032f, 0.048f, 0.88f * FlowCalloutColor().A);
				})
				.Padding(0.f)
				.Visibility_Lambda([this] { return FlowCalloutVisible() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor_Lambda([this] { return FlowCalloutColor(); })
						.Padding(FMargin(bMobileLayout ? 3.f : 2.f, 0.f))
						[
							SNew(SSpacer).Size(FVector2D(1.f, bMobileLayout ? 44.f : 32.f))
						]
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpacer).Size(FVector2D(bMobileLayout ? 9.f : 8.f, 1.f))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return FlowCalloutText(); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 14.f, true); })
							.ColorAndOpacity_Lambda([this] { return FSlateColor(FlowCalloutColor()); })
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return FlowCalloutSublineText(); })
							.Visibility_Lambda([this] { return FlowCalloutSublineText().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 17.f : 11.f, false); })
							.ColorAndOpacity_Lambda([this]
							{
								FLinearColor Color = FlowCalloutColor();
								Color.A *= 0.86f;
								return FSlateColor(Color);
							})
						]
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpacer).Size(FVector2D(bMobileLayout ? 12.f : 10.f, 1.f))
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(StackAlign).Padding(0.f, 0.f, 0.f, bMobileLayout ? 4.f : 5.f)
			[
				SNew(SBox)
				.WidthOverride_Lambda([this]() -> FOptionalSize
				{
					// Mobile high-text mode places the stack beside the stat card.
					// Only one-hand-left needs a capped intro card: its top-left card
					// sits right next to the stack. Other profiles keep the natural
					// width so the subline does not wrap and the stack stays taller.
					const bool bTightTopLeft = bMobileLayout && MobileTouchParams.bActive
						&& MobileTouchParams.bLeftHanded && MobileTouchParams.bOneHand;
					return bMobileLayout && WS2InterfaceStyle::TextPercent() > 100 && bTightTopLeft
						? FOptionalSize(WS2InterfaceStyle::HudMetric(550.f))
						: FOptionalSize();
				})
				[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor_Lambda([this]
				{
					return FLinearColor(0.028f, 0.032f, 0.048f, 0.88f * ArenaIntroColor().A);
				})
				.Padding(0.f)
				.Visibility_Lambda([this] { return ArenaIntroVisible() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor_Lambda([this] { return ArenaIntroColor(); })
						.Padding(FMargin(bMobileLayout ? 3.f : 2.f, 0.f))
						[
							SNew(SSpacer).Size(FVector2D(1.f, bMobileLayout ? 44.f : 32.f))
						]
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpacer).Size(FVector2D(bMobileLayout ? 9.f : 8.f, 1.f))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return ArenaIntroTitle(); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 14.f, true); })
							.ColorAndOpacity_Lambda([this] { return FSlateColor(ArenaIntroColor()); })
							.AutoWrapText(TAttribute<bool>::CreateLambda([this] { return bMobileLayout && WS2InterfaceStyle::TextPercent() > 100; }))
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return ArenaIntroSubline(); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 17.f : 11.f, false); })
							.AutoWrapText(TAttribute<bool>::CreateLambda([this] { return bMobileLayout && WS2InterfaceStyle::TextPercent() > 100; }))
							.ColorAndOpacity_Lambda([this]
							{
								FLinearColor Color = ArenaIntroColor();
								Color.A *= 0.86f;
								return FSlateColor(Color);
							})
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return ArenaIntroRule(); })
							.Visibility_Lambda([this]
							{
								return ArenaIntroRule().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
							})
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 15.f : 10.f, true); })
							.AutoWrapText(true)
							.ColorAndOpacity_Lambda([this]
							{
								FLinearColor Color = ArenaIntroColor();
								Color.A *= 0.94f;
								return FSlateColor(Color);
							})
						]
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpacer).Size(FVector2D(bMobileLayout ? 12.f : 10.f, 1.f))
					]
				]
			]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(StackAlign)
			[
									SAssignNew(LayoutWaveCard, SBox).WidthOverride_Lambda([this, MobileWaveCardWidth]() -> FOptionalSize
						{
							return FOptionalSize(WS2InterfaceStyle::HudMetric(
								bMobileLayout ? MobileWaveCardWidth() : 360.f));
						})
						.Visibility_Lambda([this] { return State.IsValid() && State->bShopOpen && !State->bWaitingForShopPeers
							? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
			[
				Card(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(bMobileLayout ? HAlign_Fill : HAlign_Center)
					[
						FitMobileCenterLabel(SNew(STextBlock)
						.Text_Lambda([this] { return ArenaText(); })
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 11.f, false); })
						.ColorAndOpacity(LabelColor))
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(bMobileLayout ? HAlign_Fill : HAlign_Center)
					[
						FitMobileCenterLabel(SNew(STextBlock)
						.Text_Lambda([this] { return ArenaMoodText(); })
						.Visibility_Lambda([this] { return ArenaMoodText().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 16.f : 10.f, false); })
						.ColorAndOpacity_Lambda([this] { return FSlateColor(ArenaMoodColor()); }))
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(bMobileLayout ? HAlign_Fill : HAlign_Center)
					[
						FitMobileCenterLabel(SNew(STextBlock)
						.Text_Lambda([this] { return ArenaRuleText(); })
						.Visibility_Lambda([this] { return ArenaRuleText().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
						.Justification(ETextJustify::Center)
						.Font_Lambda([this, FitMobileRuleFont] { return bMobileLayout ? FitMobileRuleFont(14.f) : WS2InterfaceStyle::HudFont(9.f, true); })
						.ColorAndOpacity_Lambda([this]
						{
							FLinearColor Color = ArenaMoodColor();
							Color.A *= 0.88f;
							return FSlateColor(Color);
						}))
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(bMobileLayout ? HAlign_Fill : HAlign_Center)
					[
						FitMobileCenterLabel(SNew(STextBlock)
						.Text_Lambda([this] { return WaveText(); })
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 31.f : 22.f); })
						.ColorAndOpacity(ValueColor))
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return TimerText(); })
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 40.f : 24.f, true); })
						.ColorAndOpacity_Lambda([this]() -> FSlateColor
						{
							if (State.IsValid() && State->Clock.Mode == EWS2WaveClockMode::Timed)
							{
								return FSlateColor(FLinearColor(1.f, 0.18f, 0.14f, 1.f));
							}
							if (State.IsValid() && State->bCatchUpPulseActive)
							{
								return FSlateColor(CatchUpWarningColor);
							}
							return FSlateColor(State.IsValid() && State->Clock.Mode == EWS2WaveClockMode::Countdown ? AccentColor : LabelColor);
						})
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill).Padding(0.f, 2.f, 0.f, 0.f)
					[
						SNew(SBox)
						.HeightOverride(bMobileLayout ? 4.f : 3.f)
						.Visibility_Lambda([this] { return RunProgressVisible() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
						[
							SNew(SProgressBar)
							.FillImage(WS2InterfaceStyle::ProgressFill())
							.Percent_Lambda([this] { return RunProgressFraction(); })
							.FillColorAndOpacity(RewardColor)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 0.f)
					[
						FitMobileCenterLabel(SNew(STextBlock)
						.Visibility_Lambda([this] { return RunProgressVisible() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
						.Text_Lambda([this] { return RunProgressText(); })
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 16.f : 10.f, false); })
						.ColorAndOpacity(LabelColor))
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill)
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(FLinearColor(0.20f, 0.04f, 0.012f, 0.88f))
						.Padding(FMargin(0.f, bMobileLayout ? 5.f : 3.f))
						.Visibility_Lambda([this]
						{
							return State.IsValid() && State->bWaveActive && !State->bShopOpen && State->IncomingSpawns > 0
								? EVisibility::HitTestInvisible : EVisibility::Collapsed;
						})
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(SSpacer).Size(FVector2D(bMobileLayout ? 14.f : 8.f, 1.f))
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
							[
								SNew(SScaleBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
								.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
								[
									SNew(SBox).Padding(FMargin(3.f, 0.f))
									[
										SNew(STextBlock)
										.Justification(ETextJustify::Center)
										.Text_Lambda([this] { return SpawnWarningText(); })
										.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 24.f : 13.f, true); })
										.ColorAndOpacity(FLinearColor(1.f, 0.84f, 0.42f, 1.f))
									]
								]
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(SSpacer).Size(FVector2D(bMobileLayout ? 14.f : 8.f, 1.f))
							]
						]
					]
										+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill)
					[
						SNew(SBox)
						.Visibility_Lambda([this]
						{
							return State.IsValid() && State->bCatchUpPulseActive
								? EVisibility::HitTestInvisible : EVisibility::Collapsed;
						})
						[
							SNew(SScaleBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
							.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
							[
								SNew(STextBlock)
								.Justification(ETextJustify::Center)
								.Text_Lambda([this] { return CatchUpText(); })
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 11.f, false); })
								.ColorAndOpacity(CatchUpWarningColor)
							]
						]
					]
								)
			]
		]
			+ SVerticalBox::Slot().AutoHeight().HAlign(StackAlign).Padding(0.f, 6.f, 0.f, 0.f)
			[
				// Touch keeps wrapping instead of scaling; the responsive width
				// keeps the longest event detail line clear of the top-left card.
				SAssignNew(LayoutPreviewCard, SBox)
				.WidthOverride_Lambda([this]() -> FOptionalSize
				{
					if (!bMobileLayout)
					{
						return FOptionalSize(WS2InterfaceStyle::HudMetric(WS2HudLayout::Constants::PreviewCardDesktopWidth));
					}
					return FOptionalSize(ResponsiveMobileWidth(
						WS2InterfaceStyle::HudMetric(WS2HudLayout::Constants::PreviewCardMobileMaxWidth),
						WS2HudLayout::Constants::PreviewCardMobileWidthFraction));
				})
				.Visibility_Lambda([this] { return IsWavePreviewVisible()
					? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
				[
					Card(SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(SBox).WidthOverride_Lambda([this]() -> FOptionalSize
							{
								if (!bMobileLayout)
								{
									return FOptionalSize(WS2InterfaceStyle::HudMetric(560.f));
								}
								const float CardWidth = ResponsiveMobileWidth(
									WS2InterfaceStyle::HudMetric(WS2HudLayout::Constants::PreviewCardMobileMaxWidth),
									WS2HudLayout::Constants::PreviewCardMobileWidthFraction);
								return FOptionalSize(FMath::Max(WS2InterfaceStyle::HudMetric(220.f), CardWidth - WS2InterfaceStyle::HudMetric(62.f)));
							})
							[
								FitPreviewLine(SNew(STextBlock)
									.Justification(ETextJustify::Center)
									.AutoWrapText(bMobileLayout)
									.Text_Lambda([this] { return WavePreviewHeadlineText(); })
									.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 23.f : 15.f, true); })
									.ColorAndOpacity(FLinearColor(1.f, 0.86f, 0.42f, 1.f)))
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
						[
							FitPreviewLine(SNew(STextBlock)
								.Text_Lambda([this] { return WavePreviewDetailText(); })
								.Justification(ETextJustify::Center)
								.AutoWrapText(bMobileLayout)
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 18.f : 11.f, false); })
								.ColorAndOpacity(ValueColor))
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 3.f, 0.f, 0.f)
						[
							SNew(SBox).WidthOverride_Lambda([this]() -> FOptionalSize
							{
								if (!bMobileLayout)
								{
									return FOptionalSize(WS2InterfaceStyle::HudMetric(560.f));
								}
								const float CardWidth = ResponsiveMobileWidth(
									WS2InterfaceStyle::HudMetric(WS2HudLayout::Constants::PreviewCardMobileMaxWidth),
									WS2HudLayout::Constants::PreviewCardMobileWidthFraction);
								return FOptionalSize(FMath::Max(WS2InterfaceStyle::HudMetric(220.f), CardWidth - WS2InterfaceStyle::HudMetric(62.f)));
							})
							[
								SNew(STextBlock)
								.Visibility_Lambda([this] { return !SelectedContractText().IsEmpty()
									? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
								.Text_Lambda([this] { return SelectedContractText(); })
								.Justification(ETextJustify::Center)
								.AutoWrapText(true)
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 18.f : 11.f, true); })
								.ColorAndOpacity(RewardColor)
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f, 0.f, 0.f)
						[
							SAssignNew(LayoutPreviewButtons, SBox)
							.Visibility_Lambda([this] { return CanChooseContract() && State->SelectedWaveContract == 0 ? EVisibility::Visible : EVisibility::Collapsed; })
							[
								StaticCastSharedRef<SWidget>(SNew(SHorizontalBox)
									+ SHorizontalBox::Slot().FillWidth(1.f)[ ContractChoiceButton(1) ])
							]
						]
					)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(StackAlign).Padding(0.f, 5.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(WS2InterfaceStyle::HudMetric(bMobileLayout ? 480.f : 460.f))
				.Visibility_Lambda([this] { return State.IsValid() && State->ActiveWaveContract != 0 && State->bWaveActive
					&& !State->bShopOpen && !HasRunResult() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[
					Card(SNew(STextBlock)
						.Text_Lambda([this] { return ActiveContractText(); })
						.Justification(ETextJustify::Center)
						.AutoWrapText(true)
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 14.f, true); })
						.ColorAndOpacity(RewardColor))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(StackAlign).Padding(0.f, 6.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(WS2InterfaceStyle::HudMetric(bMobileLayout ? 520.f : 450.f))
				// Touch players get the essential controls without a dismissible card
				// covering the middle of wave 1; desktop keeps the option-controlled tip,
				// and the card folds away after the first seconds of active play.
				.Visibility_Lambda([this] { return IsOnboardingCardVisible()
					? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
				[
					Card(SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return OnboardingHintText(); })
							.Justification(ETextJustify::Center)
							.AutoWrapText(true)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 12.f, false); })
							.ColorAndOpacity(ValueColor)
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 6.f, 0.f, 0.f)
						[
							SNew(SWS2FocusButton)
							.ButtonStyle(&WS2InterfaceStyle::Button())
							.ContentPadding(bMobileLayout ? FMargin(16.f, 10.f) : FMargin(10.f, 5.f))
							.AccessibleText(FText::FromString(TEXT("Tipp ausblenden")))
							.OnClicked_Lambda([this]
							{
								WS2InterfaceStyle::SetOnboardingHidden(true);
								Invalidate(EInvalidateWidgetReason::Visibility);
								return FReply::Handled();
							})
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("Tipp ausblenden")))
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 18.f : 11.f); })
								.ColorAndOpacity(AccentColor)
							]
						])
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(StackAlign).Padding(0.f, 6.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(WS2InterfaceStyle::HudMetric(bMobileLayout ? 520.f : 450.f))
				.Visibility_Lambda([this] { return IsGuidedFirstStepsCardVisible()
					? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
				[
					Card(SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return GuidedFirstStepsHeaderText(); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 13.f, true); })
							.ColorAndOpacity(AccentColor)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 4.f)
						[
							SNew(SBox).HeightOverride(4.f)
							[
								SNew(SProgressBar)
								.FillImage(WS2InterfaceStyle::ProgressFill())
								.Percent_Lambda([this] { return GuidedFirstStepsProgressValue(); })
								.FillColorAndOpacity(RewardColor)
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return GuidedFirstStepsText(); })
							.Justification(ETextJustify::Center)
							.AutoWrapText(true)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 13.f, false); })
							.ColorAndOpacity(ValueColor)
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 6.f, 0.f, 0.f)
						[
							SNew(SWS2FocusButton)
							.ButtonStyle(&WS2InterfaceStyle::Button())
							.ContentPadding(bMobileLayout ? FMargin(16.f, 10.f) : FMargin(10.f, 5.f))
							.AccessibleText(FText::FromString(WS2FirstSteps::SkipLabel()))
							.OnClicked_Lambda([this]
							{
								OnSkipFirstSteps.ExecuteIfBound();
								return FReply::Handled();
							})
							[
								SNew(STextBlock)
								.Text(FText::FromString(WS2FirstSteps::SkipLabel()))
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 18.f : 11.f); })
								.ColorAndOpacity(AccentColor)
							]
						])
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(StackAlign).Padding(0.f, 10.f, 0.f, 0.f)
			[
				SAssignNew(LayoutBossPanel, SBox).WidthOverride(WS2InterfaceStyle::HudMetric(bMobileLayout ? 480.f : 460.f))
				.Visibility_Lambda([this] { return State.IsValid() && !State->bShopOpen && State->bBossAlive ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[
					Card(SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill)
						[
							SNew(SScaleBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
							.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
							[
								SNew(STextBlock)
								.Justification(ETextJustify::Center)
								.Text_Lambda([this] { return BossText(); })
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 23.f : 15.f); })
								.ColorAndOpacity(FLinearColor(1.f, 0.45f, 0.35f, 1.f))
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f, 0.f, 0.f)
						[
							SNew(SBox).HeightOverride(10.f)
							[
								// Phase-switch ticks sit on top of the health bar; reached
								// thresholds drop out as soon as BossPhase advances.
								SNew(SOverlay)
								+ SOverlay::Slot()
								[
									SNew(SProgressBar)
									.FillImage(WS2InterfaceStyle::ProgressFill())
									.Percent_Lambda([this] { return BossPercent(); })
									.FillColorAndOpacity(FLinearColor(1.f, 0.32f, 0.28f, 1.f))
								]
								+ SOverlay::Slot()
								[
									SNew(SWS2BossPhaseMarks)
									.Marks(TAttribute<TArray<float>>::CreateLambda([this]
									{
										return State.IsValid() && State->bBossAlive
											? WS2HudStyle::BossPhaseMarksFor(*State) : TArray<float>();
									}))
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this]
							{
								return State.IsValid() && State->bBossAlive && !BossPhaseMarkText().IsEmpty()
									? EVisibility::HitTestInvisible : EVisibility::Collapsed;
							})
							.Text_Lambda([this] { return BossPhaseMarkText(); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 18.f : 12.f); })
							.ColorAndOpacity(FLinearColor(1.f, 0.86f, 0.55f, 1.f))
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
						[
							SNew(SHorizontalBox)
							.Visibility_Lambda([this] { return State.IsValid() && State->bBossAlive && !State->BossAbilityName.IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text_Lambda([this] { return BossAbilityText(); })
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 13.f); })
								.ColorAndOpacity(FLinearColor(0.56f, 0.90f, 1.f, 1.f))
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
							[
								SNew(STextBlock)
								.Visibility_Lambda([this] { return BossShieldText().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
								.Text_Lambda([this] { return BossShieldText(); })
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 13.f); })
								.ColorAndOpacity(FLinearColor(0.82f, 0.97f, 1.f, 1.f))
							]
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return State.IsValid() && State->bBossAlive && !State->BossAbilityEffect.IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text_Lambda([this] { return BossAbilityEffectText(); })
							.Justification(ETextJustify::Center)
							// Fixed inner width instead of AutoWrapText: the one-line effect
							// must not inherit a cached wrap width from a longer ability at
							// this auto-width slot, which inflated the measured HUD stack.
							.WrapTextAt_Lambda([this] { return bMobileLayout ? 440.f : 400.f; })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 16.f : 11.f, false); })
							.ColorAndOpacity(FLinearColor(0.78f, 0.92f, 0.97f, 1.f))
						]
					)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(StackAlign).Padding(0.f, 5.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(WS2InterfaceStyle::HudMetric(bMobileLayout ? 480.f : 460.f))
				.Visibility_Lambda([this] { return State.IsValid() && !State->bShopOpen && !State->BossWarningText.IsEmpty() && !HasRunResult()
					? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[
					Card(SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return FText::FromString(State.IsValid() ? State->BossWarningText : FString()); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 25.f : 18.f); })
							.ColorAndOpacity(FLinearColor(1.f, 0.82f, 0.24f, 1.f))
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return State.IsValid() && !State->BossWarningHint.IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text_Lambda([this] { return FText::FromString(State.IsValid() ? State->BossWarningHint : FString()); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 13.f, false); })
							.ColorAndOpacity(FLinearColor(1.f, 0.93f, 0.82f, 1.f))
							.WrapTextAt_Lambda([this] { return bMobileLayout ? 440.f : 400.f; })
							.Justification(ETextJustify::Center)
						]
					)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(StackAlign).Padding(18.f, 20.f, 18.f, 0.f)
			[
				RevivePanel()
			]
				]
			];
	// The shop/low-vision hide sits on a wrapper OUTSIDE the SScaleBox. Putting
	// the visibility lambda on the SScaleBox's direct child left the card slot
	// sized but unpainted after the first shop closed (on device the enemy/stat
	// card vanished for the rest of the run).
	const TSharedRef<SWidget> StatCardWidget =
			SNew(SBox)
			.Visibility_Lambda([this] { return (State.IsValid() && State->bShopOpen)
				|| (bMobileLayout && WS2InterfaceStyle::LowVisionEnabled())
				? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
			[
				SNew(SScaleBox)
				.HAlign(HAlign_Right)
				.VAlign(VAlign_Top)
				.Stretch(EStretch::ScaleToFit)
				.StretchDirection(EStretchDirection::DownOnly)
				.Visibility(EVisibility::SelfHitTestInvisible)
				[
					SAssignNew(LayoutStatCard, SBox).WidthOverride(WS2InterfaceStyle::HudMetric(bMobileLayout ? 350.f : 230.f))
					.Visibility(EVisibility::SelfHitTestInvisible)
					[
						Card(SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ StatRow(bMobileLayout, TEXT("GEGNER"), TAttribute<FText>::CreateLambda([this] { return EnemyText(); })) ]
							+ SVerticalBox::Slot().AutoHeight()[ StatRow(bMobileLayout, TEXT("BESIEGT"), TAttribute<FText>::CreateLambda([this] { return KillsText(); })) ]
							+ SVerticalBox::Slot().AutoHeight()[ StatRow(bMobileLayout, TEXT("MATERIAL"), TAttribute<FText>::CreateLambda([this] { return MaterialsText(); }), InArgs._MaterialPickup, &MaterialCounter) ]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(SBox).Visibility_Lambda([this] { return IsFpsLineVisible()
									? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
								[ StatRow(false, TEXT("FPS Ø"), TAttribute<FText>::CreateLambda([this] { return FpsText(); })) ]
							]
						)
					]
				]
			];
	const TSharedRef<SWidget> CardsBody = bMobileLayout
		? StaticCastSharedRef<SWidget>(SNew(SOverlay)
			.Visibility(EVisibility::SelfHitTestInvisible)
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top)
			[
				StatCardWidget
			]
			+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)
			.Padding(TAttribute<FMargin>::CreateLambda([this, StatCardWidget]() -> FMargin
			{
				const bool bStatVisible = !(State.IsValid() && State->bShopOpen)
					&& !(bMobileLayout && WS2InterfaceStyle::LowVisionEnabled());
				const float Gap = WS2InterfaceStyle::HudMetric(WS2HudLayout::Constants::TopStackGap);
				const float Reserve = MobileTouchStackReserve();
				// From 115/135 % text the stack sits beside the stat card and uses
				// the full height down to the touch reserve, so the intro/wave cards
				// do not shrink below the 100 % rule-text size.
				if (bStatVisible && WS2InterfaceStyle::TextPercent() > 100)
				{
					const FVector2D StatDesired = StatCardWidget->GetDesiredSize();
					const float RightPad = FMath::Max(MobileTouchStackRightInset(),
						StatDesired.X + WS2InterfaceStyle::HudMetric(WS2HudLayout::Constants::MinTopCardGap));
					// Extra 10 logical keeps a clear gap above the touch menu button
					// for the right/one-hand-right intro stack.
					return FMargin(0.f, 0.f, RightPad, Reserve + WS2InterfaceStyle::HudMetric(10.f));
				}
				const float StatH = bStatVisible ? StatCardWidget->GetDesiredSize().Y : 0.f;
				return FMargin(0.f, StatH + Gap, MobileTouchStackRightInset(), Reserve);
			}))
			[
				TopStackWidget
			])
		: StaticCastSharedRef<SWidget>(SNew(SOverlay)
			.Visibility(EVisibility::SelfHitTestInvisible)
			+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(0.f, 20.f, 0.f, 40.f)
			[
				TopStackWidget
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(24.f, 20.f)
			[
				StatCardWidget
			]);
	const TSharedRef<SWidget> Cards = SNew(SOverlay)
		// ----------------------------------------------------------- top left
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(bMobileLayout ? VAlign_Fill : VAlign_Top)
		.Padding(TAttribute<FMargin>::CreateLambda([this]() -> FMargin
		{
			if (!bMobileLayout)
			{
				return FMargin(24.f, 20.f);
			}
			const FVector2D View = LogicalViewportSize();
			const float Left = 14.f + MobileTouchTopLeftShift();
			float Right = 0.f;
			if (View.X > 1.f)
			{
				const float PreviewWidth = ResponsiveMobileWidth(
					WS2InterfaceStyle::HudMetric(WS2HudLayout::Constants::PreviewCardMobileMaxWidth),
					WS2HudLayout::Constants::PreviewCardMobileWidthFraction);
				const float StackLeft = View.X - 14.f - MobileTouchStackRightInset() - PreviewWidth;
				const float Limit = StackLeft - WS2HudLayout::Constants::MinTopCardGap;
				if (Limit > Left + 1.f)
				{
					Right = FMath::Max(0.f, View.X - Limit);
				}
			}
			return FMargin(Left, 12.f, Right, 0.f);
		}))
		[
			TopLeftSlot
		]

		// ------------------------------------------------- top right column
		// Mobile: stat card top right, wave stack right-aligned directly below
		// it in the same column. Desktop: stack centered, stat card top right.
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)
		.Padding(bMobileLayout ? FMargin(14.f, 12.f, 14.f, 0.f) : FMargin(0.f))
		[
			CardsBody
		]

		// --------------------------------------------------------------- shop
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
							.Padding(bMobileLayout ? FMargin(14.f, 0.f, 14.f, 10.f) : FMargin(24.f, 0.f, 24.f, 34.f))
		[
							SNew(SBox).HeightOverride_Lambda([this]() -> FOptionalSize
				{
					// Mobile reserves 96 % of the height so the ScaleBox fills the
					// screen; desktop keeps the previous 94 % cap and scales down only.
					const FVector2D Viewport = LogicalViewportSize();
					return FOptionalSize(Viewport.Y > 0.f ? Viewport.Y * (bMobileLayout ? .96f : .94f) : 600.f);
				})
				[
				SNew(SScaleBox)
				.HAlign(HAlign_Center).VAlign(VAlign_Bottom)
				.Stretch(EStretch::ScaleToFit)
				.StretchDirection(bMobileLayout ? EStretchDirection::Both : EStretchDirection::DownOnly)
				.Visibility_Lambda([this] { return State.IsValid() && !HasRunResult() && State->bShopOpen &&
					(State->bWaitingForShopPeers || !State->ShopOffers.IsEmpty() || !State->ShopWeaponSlots.IsEmpty())
					? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
				[
																				SNew(SBox).WidthOverride_Lambda([this]() -> FOptionalSize
						{
						return FOptionalSize(bMobileLayout ? ResponsiveMobileShopWidth() : ShopDesktopWidth);
					})
					.MinDesiredHeight_Lambda([this]() -> FOptionalSize
					{
						// Mobile merchant states keep one full-size panel so extra rows
						// (contracts, fusion selection) never shrink the shop.
						return FOptionalSize(bMobileLayout && IsShopInventoryOpen() ? WS2HudLayout::Constants::ShopMobileHeight : 0.f);
					})
					[
							SAssignNew(ShopPanelWidget, SVerticalBox)
							+ SVerticalBox::Slot().FillHeight(1.f)
							[
												SNew(SBorder)
						.BorderImage(WS2InterfaceStyle::Panel())
						.Padding(bMobileLayout
							? FMargin(ShopMobilePanelInset, ShopMobileVerticalInset)
							: FMargin(ShopPanelInset, 26.f))
						[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SAssignNew(LayoutShopHeader, SBox)
							[
								ShopHeaderWidget()
							]
						]

						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, bMobileLayout ? 1.f : 4.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return State.IsValid() && State->FreeRerolls > 0
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text_Lambda([this] { return FreeRerollsText(); })
							.Justification(ETextJustify::Center)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 22.f : 17.f, true); })
							.ColorAndOpacity(RewardColor)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 8.f, 0.f, 0.f)
						[
							SAssignNew(LayoutShopPreview, SBorder)
							.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
							.BorderBackgroundColor(FLinearColor(0.03f, 0.09f, 0.13f, 0.90f))
							.Padding(bMobileLayout ? FMargin(9.f, 1.f) : FMargin(12.f, 8.f))
							.Visibility_Lambda([this] { return State.IsValid() && State->bWavePreviewValid
								? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
								[
									SNew(STextBlock)
									.Text_Lambda([this]
									{
										if (!bMobileLayout) return WavePreviewHeadlineText();
										const FString Detail = WavePreviewDetailText().ToString();
										return Detail.IsEmpty() ? WavePreviewHeadlineText()
											: FText::FromString(WavePreviewHeadlineText().ToString() + TEXT("  ·  ") + Detail);
									})
									.Justification(ETextJustify::Center)
									.AutoWrapText(true)
									.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 16.f, true); })
									.ColorAndOpacity(FLinearColor(1.f, 0.86f, 0.42f, 1.f))
								]
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 1.f, 0.f, 0.f)
								[
									SNew(SBox).Visibility_Lambda([this] { return bMobileLayout ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
									[
										SNew(STextBlock)
										.Text_Lambda([this] { return WavePreviewDetailText(); })
										.Justification(ETextJustify::Center)
										.AutoWrapText(true)
										.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 17.f : 13.f, false); })
										.ColorAndOpacity(ValueColor)
									]
								]
																		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 6.f, 0.f, 0.f)
										[
											SNew(SHorizontalBox)
											.Visibility_Lambda([this] { return CanChooseContract() && State->SelectedWaveContract == 0 ? EVisibility::Visible : EVisibility::Collapsed; })
									+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 4.f, 0.f)[ ContractChoiceButton(1) ]
								]
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 3.f, 0.f, 0.f)
								[
									SNew(STextBlock)
									.Visibility_Lambda([this] { return !SelectedContractText().IsEmpty()
										? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
									.Text_Lambda([this] { return SelectedContractText(); })
									.Justification(ETextJustify::Center)
									.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 13.f, true); })
									.ColorAndOpacity(RewardColor)
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 4.f, 0.f, 0.f)
						[
							SNew(SHorizontalBox)
							.Visibility_Lambda([this] { return IsGuidedFirstStepsShopVisible()
								? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text_Lambda([this] { return GuidedFirstStepsShopText(); })
								.Justification(ETextJustify::Center)
								.AutoWrapText(true)
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 15.f, true); })
								.ColorAndOpacity(AccentColor)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
							[
								SNew(SWS2FocusButton)
								.ButtonStyle(&WS2InterfaceStyle::Button())
								.ContentPadding(bMobileLayout ? FMargin(14.f, 8.f) : FMargin(10.f, 5.f))
								.AccessibleText(FText::FromString(WS2FirstSteps::SkipLabel()))
								.OnClicked_Lambda([this]
								{
									OnSkipFirstSteps.ExecuteIfBound();
									return FReply::Handled();
								})
								[
									SNew(STextBlock)
									.Text(FText::FromString(WS2FirstSteps::SkipLabel()))
									.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 18.f : 12.f); })
									.ColorAndOpacity(AccentColor)
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 4.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							// Mobile keeps the shop cards dominant; the compact header and
							// inventory already carry the same information.
							.Visibility_Lambda([this] { return !bMobileLayout && !FirstShopHintText().IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text_Lambda([this] { return FirstShopHintText(); })
							.Justification(ETextJustify::Center)
							.AutoWrapText(true)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 16.f); })
							.ColorAndOpacity(AccentColor)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 4.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return !bMobileLayout && !BuildSummaryText().IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text_Lambda([this] { return BuildSummaryText(); })
							.Justification(ETextJustify::Center)
							.AutoWrapText(true)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 15.f, false); })
							.ColorAndOpacity(ValueColor)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 0.f : 2.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return bMobileLayout || FusionOverviewText().IsEmpty()
								? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
							.Text_Lambda([this] { return FusionOverviewText(); })
							.Justification(ETextJustify::Center)
							.AutoWrapText(true)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 14.f, false); })
							.ColorAndOpacity(LabelColor)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 0.f : 2.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return !bMobileLayout && State.IsValid() && State->bShopOpen && !State->bLevelUp && !State->bWaitingForShopPeers
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text_Lambda([this] { return FText::FromString(WS2HudStyle::ShopBuildHelp(State.IsValid() && State->bWeaponFusionEnabled)); })
							.Justification(ETextJustify::Center)
							.AutoWrapText(true)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 13.f, false); })
							.ColorAndOpacity(LabelColor)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 4.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return State.IsValid() && !State->ShopHint.IsEmpty()
								&& (!bMobileLayout || State->bWaitingForShopPeers)
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text_Lambda([this] { return State.IsValid() ? FText::FromString(State->ShopHint) : FText::GetEmpty(); })
							.Justification(ETextJustify::Center)
							.AutoWrapText(true)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 16.f); })
							.ColorAndOpacity(LabelColor)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 3.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return State.IsValid() && State->bWaitingForShopPeers
								&& State->PartyRows.Num() > 1 && !PartyStatusText().IsEmpty()
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text_Lambda([this] { return PartyStatusText(); })
							.Justification(ETextJustify::Center)
							.AutoWrapText(true)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 14.f, false); })
							.ColorAndOpacity(LabelColor)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 4.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return ToastText().IsEmpty()
								? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
							.Text_Lambda([this] { return ToastText(); })
							.Justification(ETextJustify::Center)
							.AutoWrapText(true)
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 23.f : 17.f); })
							.ColorAndOpacity(RewardColor)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 2.f, 0.f, 0.f)
						[
							SNew(SVerticalBox)
							.Visibility_Lambda([this] { return UpgradeBannerText().IsEmpty()
								? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								SNew(STextBlock)
								.Text_Lambda([this] { return UpgradeBannerText(); })
								.Justification(ETextJustify::Center)
								.AutoWrapText(true)
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 25.f : 20.f, true); })
								.ColorAndOpacity_Lambda([this] { return UpgradeBannerColor(); })
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								SNew(STextBlock)
								.Text_Lambda([this] { return UpgradeBannerDetailText(); })
								.Visibility_Lambda([this] { return UpgradeBannerDetailText().IsEmpty()
									? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
								.Justification(ETextJustify::Center)
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 14.f, false); })
								.ColorAndOpacity_Lambda([this] { return UpgradeBannerColor(); })
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 13.f, 0.f, bMobileLayout ? 1.f : 12.f)
						[
							SNew(SBox)
							.MaxDesiredHeight_Lambda([this]() -> FOptionalSize
							{
								// No extra compare rows: leave the natural card height untouched.
								if (!HasShopCardsWithExtraRows()) return FOptionalSize();
								// First frame before the measured four-row equivalent exists:
								// use a conservative cap so the shop never opens heavily scaled.
								const float Limit = ShopCardsHeightLimit > 1.f ? ShopCardsHeightLimit
									: (bMobileLayout ? 300.f : 310.f);
								return FOptionalSize(Limit);
							})
							[
								SAssignNew(LayoutShopCardsScroll, SScrollBox)
								.ScrollBarAlwaysVisible(false)
								+ SScrollBox::Slot()
								[
									SAssignNew(LayoutShopCardsRow, SHorizontalBox)
									.Visibility_Lambda([this] { return State.IsValid() && !State->bWaitingForShopPeers && !State->ShopOffers.IsEmpty()
										? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
									// VAlign Top plus the measured row minimum keeps the normal cards
									// exactly as tall as in a shop without extra rows: a tall card
									// scrolls inside the capped region instead of stretching them.
									+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Top).Padding(0.f, 0.f, ShopCardGap * 0.5f, 0.f)
									[
										SAssignNew(ShopCardFrames[0], SBox).MinDesiredHeight_Lambda([this]() -> FOptionalSize
										{
											return ShopCardsRowMinHeight > 1.f ? FOptionalSize(ShopCardsRowMinHeight) : FOptionalSize();
										})[ ShopOfferCard(0) ]
									]
									+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Top).Padding(ShopCardGap * 0.5f, 0.f)
									[
										SAssignNew(ShopCardFrames[1], SBox).MinDesiredHeight_Lambda([this]() -> FOptionalSize
										{
											return ShopCardsRowMinHeight > 1.f ? FOptionalSize(ShopCardsRowMinHeight) : FOptionalSize();
										})[ ShopOfferCard(1) ]
									]
									+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Top).Padding(ShopCardGap * 0.5f, 0.f)
									[
										SAssignNew(ShopCardFrames[2], SBox).MinDesiredHeight_Lambda([this]() -> FOptionalSize
										{
											return ShopCardsRowMinHeight > 1.f ? FOptionalSize(ShopCardsRowMinHeight) : FOptionalSize();
										})[ ShopOfferCard(2) ]
									]
									+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Top).Padding(ShopCardGap * 0.5f, 0.f, 0.f, 0.f)
									[
										SAssignNew(ShopCardFrames[3], SBox).MinDesiredHeight_Lambda([this]() -> FOptionalSize
										{
											return ShopCardsRowMinHeight > 1.f ? FOptionalSize(ShopCardsRowMinHeight) : FOptionalSize();
										})[ ShopOfferCard(3) ]
									]
									+ SHorizontalBox::Slot().AutoWidth()
									[
										SNew(SSpacer).Size_Lambda([this]() -> FVector2D
										{
											return bMobileLayout && bLanChatCornerVisible && State.IsValid() && State->bLevelUp
												? FVector2D(WS2HudLayout::Constants::LanChatShopReserve, 1.f) : FVector2D::ZeroVector;
										})
									]
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 10.f)
						[
							SAssignNew(LayoutShopInventory, SVerticalBox)
							.Visibility_Lambda([this] { return State.IsValid() && !State->bWaitingForShopPeers && State->bCanSkipShop
								&& !State->ShopWeaponSlots.IsEmpty() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
							+ SVerticalBox::Slot().AutoHeight().Padding(5.f, 0.f, 5.f, bMobileLayout ? 1.f : 8.f)
							[
								SAssignNew(LayoutShopFusionInfoRow, SHorizontalBox)
								.Visibility_Lambda([this]
								{
									if (!(State.IsValid() && State->bWeaponFusionEnabled && IsShopInventoryOpen())) return EVisibility::Collapsed;
									return bMobileLayout && !bFusionSelection ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible;
								})
								+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
								[
									bMobileLayout
										? StaticCastSharedRef<SWidget>(SNew(SScaleBox).HAlign(HAlign_Left).VAlign(VAlign_Center)
											.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
											[
												SNew(STextBlock).AutoWrapText(false)
												.Visibility_Lambda([this] { return State.IsValid() && State->bWeaponFusionEnabled && bFusionSelection
													? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
												.Text_Lambda([this]
												{
													const FString Preview = FusionPreviewText().ToString();
													return FText::FromString(Preview.IsEmpty() ? TEXT("Fusion: Basis wählen, dann Zutat.") : Preview);
												})
												.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(19.f, false); })
												.ColorAndOpacity(AccentColor)
											])
										: StaticCastSharedRef<SWidget>(SNew(STextBlock).AutoWrapText(true)
											.Visibility_Lambda([this] { return State.IsValid() && State->bWeaponFusionEnabled && bFusionSelection
												? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
											.Text(FText::FromString(TEXT("Erst Basis, dann Zutat wählen und bestätigen. Die Basis bestimmt den Angriff; Reihenfolge zählt. Maximal vier Waffen, Fusion nicht zerlegbar.")))
											.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(15.f, false); })
											.ColorAndOpacity(LabelColor))
								]
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 0.f, 0.f)
								[
									bMobileLayout ? StaticCastSharedRef<SWidget>(SNullWidget::NullWidget) : ShopRecipesControl()
								]
							]
							+ SVerticalBox::Slot().AutoHeight()[ FusionRecipePanel() ]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SAssignNew(LayoutShopSlotsRow, SHorizontalBox)
								+ SHorizontalBox::Slot().FillWidth(1.f)[ShopInventorySlot(0)]
								+ SHorizontalBox::Slot().FillWidth(1.f)[ShopInventorySlot(1)]
								+ SHorizontalBox::Slot().FillWidth(1.f)[ShopInventorySlot(2)]
								+ SHorizontalBox::Slot().FillWidth(1.f)[ShopInventorySlot(3)]
								+ SHorizontalBox::Slot().FillWidth(1.f)[ShopInventorySlot(4)]
								+ SHorizontalBox::Slot().FillWidth(1.f)[ShopInventorySlot(5)]
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(5.f, 0.f, 5.f, 0.f)
							[
								SNew(STextBlock).AutoWrapText(true)
								.Visibility_Lambda([this] { return IsShopInventoryOpen() && bFusionSelection && !bMobileLayout
									? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
								.Text_Lambda([this] { return FusionPreviewText(); })
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(15.f); })
								.ColorAndOpacity(AccentColor)
							]
						]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, bMobileLayout ? 0.f : 6.f)
							[
								bMobileLayout ? StaticCastSharedRef<SWidget>(SNullWidget::NullWidget) : ShopFuseControl()
							]
							+ SVerticalBox::Slot().FillHeight(bMobileLayout ? 1.f : 0.f)
							[
								SNullWidget::NullWidget
							]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SAssignNew(LayoutShopFooter, SHorizontalBox)
							.Visibility_Lambda([this] { return State.IsValid() && !State->bLevelUp && !State->bWaitingForShopPeers
								? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
							+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Left)
							[
								SAssignNew(ShopRerollButton, SWS2FocusButton)
								.ButtonStyle(&WS2InterfaceStyle::Button())
								.ContentPadding(bMobileLayout ? FMargin(16.f, 4.f) : FMargin(14.f, 9.f))
								.Visibility_Lambda([this] { return State.IsValid() && !State->bLevelUp && State->bCanSkipShop
									? EVisibility::Visible : EVisibility::Collapsed; })
								.IsEnabled_Lambda([this]
								{
									return State.IsValid() && !State->bLevelUp && State->bCanSkipShop && OnRerollShop.IsBound()
										&& !AllShopOffersReserved() && (State->FreeRerolls > 0 || State->Materials >= State->GetShopRerollCost());
								})
								.AccessibleText_Lambda([this] { return ShopRerollText(); })
								.OnClicked_Lambda([this] { OnRerollShop.ExecuteIfBound(); return FReply::Handled(); })
								[
									SNew(STextBlock)
									.Text_Lambda([this] { return ShopRerollText(); })
									.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 22.f : 16.f); })
									.ColorAndOpacity(ValueColor)
								]
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f)
							[
								SAssignNew(ShopInventoryToggle, SWS2FocusButton)
								.ButtonStyle(&WS2InterfaceStyle::Button())
								.ContentPadding(bMobileLayout ? FMargin(22.f, 14.f) : FMargin(14.f, 9.f))
								.Visibility(EVisibility::Collapsed)
								.AccessibleText_Lambda([this] { return FText::FromString(IsShopInventoryOpen() ? TEXT("Angebote") : TEXT("Waffenplätze")); })
								.OnClicked_Lambda([this]
								{
									if (State.IsValid() && !CloseShopInventory())
									{
										InventoryRun = State->RunSerial;
										InventoryWave = State->Wave;
										bFusionSelection = false;
										PendingFusionTarget = PendingFusionSource = PendingFusionRevision = INDEX_NONE;
									}
									return FReply::Handled();
								})
								[
									SNew(STextBlock)
									.Text_Lambda([this] { return FText::FromString(IsShopInventoryOpen() ? TEXT("Angebote") : TEXT("Waffenplätze")); })
									.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 24.f : 16.f); })
									.ColorAndOpacity(AccentColor)
								]
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
							[
								bMobileLayout ? ShopRecipesControl() : StaticCastSharedRef<SWidget>(SNullWidget::NullWidget)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
							[
								bMobileLayout ? ShopFuseControl() : StaticCastSharedRef<SWidget>(SNullWidget::NullWidget)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).HAlign(HAlign_Right)
							[
								SAssignNew(ShopReadyButton, SWS2FocusButton)
								.ButtonStyle(&WS2InterfaceStyle::Button())
								.ContentPadding(bMobileLayout ? FMargin(20.f, 4.f) : FMargin(14.f, 9.f))
								.Visibility_Lambda([this] { return State.IsValid() && State->bCanSkipShop && OnSkipShop.IsBound()
									? EVisibility::Visible : EVisibility::Collapsed; })
								.AccessibleText(FText::FromString(TEXT("Fertig")))
								.OnClicked_Lambda([this] { OnSkipShop.ExecuteIfBound(); return FReply::Handled(); })
								[
									SNew(STextBlock)
									.Text(FText::FromString(bMobileLayout ? TEXT("Fertig") : TEXT("0  ·  Fertig")))
									.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 22.f : 16.f); })
									.ColorAndOpacity(AccentColor)
								]
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(SSpacer).Size_Lambda([this]() -> FVector2D
								{
									return bMobileLayout && bLanChatCornerVisible
										? FVector2D(WS2HudLayout::Constants::LanChatShopReserve, 1.f) : FVector2D::ZeroVector;
								})
							]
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
			.Visibility_Lambda([this] { return HasRunResult() || (State.IsValid() && State->bShopOpen)
				? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SBox).HAlign(HAlign_Center).WidthOverride(bMobileLayout ? 900.f : 760.f)
				[
					SNew(STextBlock)
					.Text_Lambda([this] { return ToastText(); })
					.Visibility_Lambda([this] { return ToastText().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
					.Justification(ETextJustify::Center)
					.AutoWrapText(false)
					.WrapTextAt_Lambda([this] { return bMobileLayout ? 900.f : 760.f; })
					.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 24.f : 16.f); })
					.ColorAndOpacity(FLinearColor(0.65f, 1.f, 0.78f, 0.95f))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this] { return StatusText(); })
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 29.f : 20.f); })
				.ColorAndOpacity(FLinearColor(1.f, 0.88f, 0.44f, 0.95f))
			]
		]

		// --------------------------------------------------------- bottom left
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(24.f, 0.f, 0.f, 24.f))
		[
			SNew(STextBlock)
			.Text_Lambda([this] { return FText::Format(FText::FromString(TEXT("{0} / Stick  ·  Automatisches Feuer  ·  Arena überleben")),
				MovementShortcut.Get(FText::FromString(TEXT("WASD")))); })
			.Visibility_Lambda([this] { return bMobileLayout || HasRunResult() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 11.f, false); })
			.ColorAndOpacity(LabelColor)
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
			.PathLayer(EWS2AbilityPathLayer::World)
			.LocalPlayerMarker(InArgs._LocalPlayerMarker)
			.Visibility(EVisibility::HitTestInvisible)
		]

		+ SOverlay::Slot(1)
		[
			SNew(SWS2PlayerMarker)
			.ViewportPosition(InArgs._LocalPlayerMarker)
			.HeadPosition(InArgs._LocalPlayerHead)
			.SpeechText_Lambda([this] { return State.IsValid() ? State->Ability.SpeechText : FString(); })
			.HealthPercent_Lambda([this] { return State.IsValid() && State->MaxHp > 0.f
				? FMath::Clamp(State->Hp / State->MaxHp, 0.f, 1.f) : 1.f; })
			.PlayerDown_Lambda([this] { return State.IsValid() && State->bPlayerDown; })
			.PlayerName_Lambda([this] { return State.IsValid() ? State->HeroName : FString(); })
			.Visibility(EVisibility::HitTestInvisible)
		]
		+ SOverlay::Slot(2)
		[ CardLayer ]
		+ SOverlay::Slot(3)
		[
			SNew(SWS2AbilityTelegraphs)
			.GatherAbilityPaths(InArgs._GatherAbilityPaths)
			.PathLayer(EWS2AbilityPathLayer::ScreenEdge)
			.Visibility(EVisibility::HitTestInvisible)
		]
		+ SOverlay::Slot(4)
		[
			SNew(SWS2AbilityTelegraphs)
			.GatherAbilityPaths(InArgs._GatherAbilityPaths)
			.PathLayer(EWS2AbilityPathLayer::LocalBlade)
			.Visibility(EVisibility::HitTestInvisible)
		]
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
	const TSharedRef<FText> DailyFeedback = MakeShared<FText>();
	const TSharedRef<FText> ReportFeedback = MakeShared<FText>();
	const auto OwnDailyCard = [this]() -> WS2DailyShare::FCard
	{
		if (!State.IsValid())
		{
			return WS2DailyShare::FCard();
		}
		return WS2DailyShare::MakeCard(State->DailyDateKey, State->RunSeed,
			State->Wave, State->Kills, State->Level, State->Materials);
	};
	const auto CopyDailyCode = [this, OwnDailyCard, DailyFeedback]()
	{
		if (!State.IsValid() || State->RunMode != EWS2RunMode::Daily)
		{
			return;
		}
		const WS2DailyShare::FCard Own = OwnDailyCard();
		const FString Code = WS2DailyShare::Format(Own);
		FPlatformApplicationMisc::ClipboardCopy(*Code);
		*DailyFeedback = FText::FromString(TEXT("Tageskarte kopiert – Code im Chat teilen."));
		UE_LOG(LogWS2Hud, Display, TEXT("DAILY SHARE COPY result=PASS date=%s seed=%d score=%d code=%s"),
			*Own.DateKey, Own.Seed, Own.Score, *Code);
	};
	const auto CompareDailyCode = [this, OwnDailyCard, DailyFeedback]()
	{
		if (!State.IsValid() || State->RunMode != EWS2RunMode::Daily)
		{
			return;
		}
		const WS2DailyShare::FCard Own = OwnDailyCard();
		const FString Input = DailyCodeBox.IsValid() ? DailyCodeBox->GetText().ToString() : FString();
		const WS2DailyShare::FParseResult Parsed = WS2DailyShare::Parse(Input);
		if (!Parsed.bOk)
		{
			const FString Message = FString::Printf(TEXT("Ungültiger Code: %s"), *Parsed.Error);
			*DailyFeedback = FText::FromString(Message);
			UE_LOG(LogWS2Hud, Display, TEXT("DAILY SHARE COMPARE result=FAIL valid=0 reason=%s ownScore=%d"),
				*Parsed.Error, Own.Score);
			return;
		}
		const FString Comparison = WS2DailyShare::CompareText(Parsed.Card, Own);
		*DailyFeedback = FText::FromString(Comparison);
		UE_LOG(LogWS2Hud, Display, TEXT("DAILY SHARE COMPARE result=PASS valid=1 friendDate=%s friendSeed=%d friendScore=%d ownScore=%d friendWave=%d friendKills=%d friendLevel=%d friendMaterials=%d text=%s"),
			*Parsed.Card.DateKey, Parsed.Card.Seed, Parsed.Card.Score, Own.Score,
			Parsed.Card.Wave, Parsed.Card.Kills, Parsed.Card.Level, Parsed.Card.Materials, *Comparison.ReplaceCharWithEscapedChar());
	};
	const auto BuildRestartButton = [this]() -> TSharedRef<SWidget>
	{
		return SAssignNew(RestartRunButton, SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.ContentPadding(FMargin(14.f, 12.f))
			.Visibility_Lambda([this] { return State.IsValid() && State->bCanRestartRun && OnRestartRun.IsBound()
				? EVisibility::Visible : EVisibility::Collapsed; })
			.AccessibleText(FText::FromString(TEXT("Erneut spielen")))
			.OnClicked_Lambda([this] { OnRestartRun.ExecuteIfBound(); return FReply::Handled(); })
			[ RunButtonText(TEXT("Erneut spielen"), TEXT("Enter / A"), AccentColor, bMobileLayout) ];
	};
	const auto BuildLeaveButton = [this]() -> TSharedRef<SWidget>
	{
		return SAssignNew(LeaveRunButton, SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.ContentPadding(FMargin(14.f, 12.f))
			.IsEnabled_Lambda([this] { return OnLeaveRun.IsBound(); })
			.AccessibleText(FText::FromString(TEXT("Zum Hauptmenü")))
			.OnClicked_Lambda([this] { OnLeaveRun.ExecuteIfBound(); return FReply::Handled(); })
			[ RunButtonText(TEXT("Zum Hauptmenü"), TEXT("Esc / B"), ValueColor, bMobileLayout) ];
	};
	const auto BuildSaveReportButton = [this, ReportFeedback]() -> TSharedRef<SWidget>
	{
		return SAssignNew(SaveReportButton, SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.ContentPadding(FMargin(12.f, 8.f))
			.Visibility_Lambda([this] { return HasRunResult() && State.IsValid() && State->bRunReportAvailable
				&& OnSaveCopyRunReport.IsBound() ? EVisibility::Visible : EVisibility::Collapsed; })
			.AccessibleText(FText::FromString(TEXT("Bericht speichern/kopieren")))
			.OnClicked_Lambda([this, ReportFeedback]()
			{
				FString Feedback;
				OnSaveCopyRunReport.ExecuteIfBound(Feedback);
				*ReportFeedback = FText::FromString(Feedback);
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Bericht speichern/kopieren")))
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 14.f); })
				.ColorAndOpacity(AccentColor)
			];
	};
	TSharedRef<SWidget> PanelContent = SNew(SBox).WidthOverride(760.f)
		[
			SNew(SBorder)
			.BorderImage(WS2InterfaceStyle::Panel())
			.Padding(FMargin(40.f, 30.f))
			[
				SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([this] { return ArenaText(); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 24.f : 16.f, false); })
							.ColorAndOpacity(LabelColor)
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 18.f)
						[
							SNew(SBox).WidthOverride(680.f)
							[
								SNew(STextBlock)
								.Justification(ETextJustify::Center)
								.AutoWrapText(true)
								.Text_Lambda([this]
								{
									if (State.IsValid() && State->RunMode == EWS2RunMode::Endless)
									{
										return FText::FromString(TEXT("Endlosrunde beendet"));
									}
									if (State.IsValid() && State->RunMode == EWS2RunMode::Daily)
									{
										return FText::FromString(State->Outcome == EWS2RunOutcome::Victory
											? TEXT("Tageslauf geschafft") : TEXT("Tageslauf beendet"));
									}
									return FText::FromString(State.IsValid() && State->Outcome == EWS2RunOutcome::Victory
										? TEXT("Arena geschafft") : TEXT("Runde verloren"));
								})
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 44.f : 42.f); })
								.ColorAndOpacity_Lambda([this] { return RunResultColor(); })
							]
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
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f)
						[
							SNew(SBox).WidthOverride(680.f)
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(SBox).HeightOverride(5.f)
									.Visibility_Lambda([this] { return HasRunResult() && State.IsValid() && State->WaveTarget > 0
										? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
									[
										SNew(SProgressBar)
										.FillImage(WS2InterfaceStyle::ProgressFill())
										.Percent_Lambda([this] { return ResultProgressFraction(); })
										.FillColorAndOpacity_Lambda([this] { return RunResultColor(); })
									]
								]
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 5.f, 0.f, 0.f)
								[
									SNew(SBox).WidthOverride(680.f)
									.MinDesiredHeight_Lambda([this]() -> FOptionalSize
									{
										return HasRunResult() && !bMobileLayout && WS2InterfaceStyle::TextPercent() > 100
											? FOptionalSize(MeasureWrappedHudTextHeight(ResultProgressDisplayText(),
												WS2InterfaceStyle::HudFont(bMobileLayout ? 23.f : 16.f, true)))
											: FOptionalSize(0.f);
									})
									[
										SNew(STextBlock)
										.Visibility_Lambda([this] { return HasRunResult() && !ResultProgressText().IsEmpty()
											? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
										.Text_Lambda([this] { return FText::FromString(ResultProgressDisplayText()); })
										.Justification(ETextJustify::Center)
										.AutoWrapText(false)
										.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 23.f : 16.f, true); })
										.ColorAndOpacity(ValueColor)
									]
								]
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
								[
									SNew(SBox).WidthOverride(680.f)
									.MinDesiredHeight_Lambda([this]() -> FOptionalSize
									{
										return HasRunResult() && !bMobileLayout && WS2InterfaceStyle::TextPercent() > 100
											? FOptionalSize(ResultSummaryDisplayHeight()) : FOptionalSize(0.f);
									})
									[
										SNew(STextBlock)
										.Visibility_Lambda([this] { return HasRunResult() && !ResultSummaryText().IsEmpty()
											? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
										.Text_Lambda([this] { return FText::FromString(ResultSummaryDisplayText()); })
										.Justification(ETextJustify::Center)
										.AutoWrapText(false)
										.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 14.f, false); })
										.ColorAndOpacity(RewardColor)
									]
								]
							]
						]
						// A fixed width lets Slate measure wrapped lines before arranging
						// the next slot; otherwise wrapped result lines overlap the buttons.
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 5.f)
						[
							SNew(SBox).WidthOverride(680.f)
							.MinDesiredHeight_Lambda([this]() -> FOptionalSize
							{
								return HasRunResult() && !bMobileLayout && WS2InterfaceStyle::TextPercent() > 100
									? FOptionalSize(MeasureWrappedHudTextHeight(ResultGoalDisplayText(),
										WS2InterfaceStyle::HudFont(bMobileLayout ? 22.f : 15.f, false)))
									: FOptionalSize(0.f);
							})
							[
								SNew(STextBlock)
								.Visibility_Lambda([this] { return HasRunResult() && !ResultGoalText().IsEmpty()
									? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
								.Text_Lambda([this] { return FText::FromString(ResultGoalDisplayText()); })
								.Justification(ETextJustify::Center)
								.AutoWrapText(false)
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 22.f : 15.f, false); })
								.ColorAndOpacity(ValueColor)
							]
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 14.f)
						[
							SNew(SBox).WidthOverride(680.f)
							.MinDesiredHeight_Lambda([this]() -> FOptionalSize
							{
								return HasRunResult() && !bMobileLayout && WS2InterfaceStyle::TextPercent() > 100
									? FOptionalSize(MeasureWrappedHudTextHeight(ResultBestWeaponDisplayText(),
										WS2InterfaceStyle::HudFont(bMobileLayout ? 24.f : 17.f)))
									: FOptionalSize(0.f);
							})
							[
								SNew(STextBlock)
								.Visibility_Lambda([this] { return HasRunResult() && !ResultBestWeaponText().IsEmpty()
									? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
								.Text_Lambda([this] { return FText::FromString(ResultBestWeaponDisplayText()); })
								.Justification(ETextJustify::Center)
								.AutoWrapText(false)
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 24.f : 17.f); })
								.ColorAndOpacity(RewardColor)
							]
						]
						// Damage per source: sorted rows, limited to the top sources with one
						// bundled remainder row; own wrapped block so it never overlaps the
						// death coach or the buttons below.
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 12.f)
						[
							SNew(SBorder)
							.Visibility_Lambda([this] { return HasRunResult() && !ResultDamageBreakdownText().IsEmpty()
								? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
							.BorderImage(White)
							.BorderBackgroundColor(FLinearColor(0.025f, 0.07f, 0.095f, 0.94f))
							.Padding(FMargin(10.f, 8.f))
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
								[
									SAssignNew(LayoutDamageHeading, STextBlock)
									.Text(FText::FromString(WS2RunDamage::PanelHeading()))
									.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 14.f, true); })
									.ColorAndOpacity(LabelColor)
								]
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 3.f, 0.f, 0.f)
								[
									SNew(SBox).WidthOverride(660.f)
									.MinDesiredHeight_Lambda([this]() -> FOptionalSize
									{
										// Above 100 % text the scaled panel under-measures multi-line text;
										// reserve the full line height for every displayed line.
										return HasRunResult() && !bMobileLayout && !ResultDamageBreakdownDisplayText().IsEmpty()
											&& WS2InterfaceStyle::TextPercent() > 100
											? FOptionalSize(ResultDamageBreakdownDisplayHeight()) : FOptionalSize(0.f);
									})
									[
										SAssignNew(LayoutDamageText, STextBlock)
										.Text_Lambda([this] { return FText::FromString(ResultDamageBreakdownDisplayText()); })
										.Justification(ETextJustify::Center)
										.AutoWrapText(false)
										.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 14.f, false); })
										.ColorAndOpacity(ValueColor)
									]
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 12.f)
						[
							SNew(SBorder)
							.Visibility_Lambda([this] { return State.IsValid() && State->Outcome == EWS2RunOutcome::Defeat
								&& !State->DeathCauseText.IsEmpty() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
							.BorderImage(White)
							.BorderBackgroundColor(FLinearColor(0.20f, 0.035f, 0.03f, 0.94f))
							.Padding(FMargin(10.f, 10.f))
							[
								SAssignNew(LayoutDeathCoach, SBox).WidthOverride(660.f)
								[
									SNew(SVerticalBox)
									+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
									[
										SNew(STextBlock)
										.Text(FText::FromString(TEXT("TODES-COACH")))
										.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 23.f : 15.f, true); })
										.ColorAndOpacity(ShortageColor)
									]
									+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
									[
										SNew(SBox).WidthOverride(656.f)
										[
											SAssignNew(LayoutDeathCause, STextBlock)
											.Text_Lambda([this] { return DeathCoachCauseText(); })
											.Justification(ETextJustify::Center)
											.AutoWrapText(true)
											.WrapTextAt(656.f)
											.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 22.f : 15.f, true); })
											.ColorAndOpacity(ValueColor)
										]
									]
									+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
									[
										SNew(SBox).WidthOverride(656.f)
										[
											SAssignNew(LayoutDeathTip, STextBlock)
											.Text_Lambda([this] { return DeathCoachTipText(); })
											.Justification(ETextJustify::Center)
											.Margin(FMargin(0.f, 0.f, 0.f, 10.f))
											.AutoWrapText(true)
											.WrapTextAt(656.f)
											.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(
												bMobileLayout ? (WS2InterfaceStyle::LowVisionEnabled() ? 17.5f : 19.f) : 14.f, false); })
											.ColorAndOpacity(FLinearColor(1.f, 0.90f, 0.72f, 1.f))
										]
									]
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 12.f)
						[
							SNew(SBorder)
							.Visibility_Lambda([this] { return State.IsValid() && State->RunMode == EWS2RunMode::Daily && HasRunResult()
								? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
							.BorderImage(White)
							.BorderBackgroundColor(FLinearColor(0.03f, 0.09f, 0.13f, 0.94f))
							.Padding(FMargin(12.f, 10.f))
							[
								SNew(SBox).WidthOverride(680.f)
								[
									SNew(SVerticalBox)
									+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
									[
										SNew(STextBlock)
										.Text(FText::FromString(TEXT("Tages-Challenge teilen")))
										.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 22.f : 14.f); })
										.ColorAndOpacity(AccentColor)
									]
									+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 6.f)
									[
										SNew(STextBlock)
										.Text_Lambda([this] { return FText::FromString(DailyShareCode()); })
										.Justification(ETextJustify::Center)
										.AutoWrapText(true)
										.WrapTextAt(660.f)
										.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 12.f, false); })
										.ColorAndOpacity(ValueColor)
									]
									+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 8.f)
									[
										SNew(SWS2FocusButton)
										.ButtonStyle(&WS2InterfaceStyle::Button())
										.ContentPadding(FMargin(12.f, 8.f))
										.AccessibleText(FText::FromString(TEXT("Tageskarte kopieren")))
										.OnClicked_Lambda([CopyDailyCode]() { CopyDailyCode(); return FReply::Handled(); })
										[
											SNew(STextBlock)
											.Text(FText::FromString(TEXT("Tageskarte kopieren")))
											.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 14.f); })
											.ColorAndOpacity(AccentColor)
										]
									]
									+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)
									[
										SNew(SHorizontalBox)
										+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
										[
											SAssignNew(DailyCodeBox, SEditableTextBox)
											.HintText(FText::FromString(TEXT("Code eines Freundes einfügen")))
											.Font(WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 13.f, false, false))
											.Padding(FMargin(8.f, 5.f))
											.ClearKeyboardFocusOnCommit(false)
											.VirtualKeyboardTrigger(EVirtualKeyboardTrigger::OnAllFocusEvents)
											.OnTextCommitted_Lambda([CompareDailyCode](const FText&, ETextCommit::Type Commit)
											{
												if (Commit == ETextCommit::OnEnter)
												{
													CompareDailyCode();
												}
											})
										]
										+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
										[
											SNew(SWS2FocusButton)
											.ButtonStyle(&WS2InterfaceStyle::Button())
											.ContentPadding(FMargin(12.f, 8.f))
											.AccessibleText(FText::FromString(TEXT("Code vergleichen")))
											.OnClicked_Lambda([CompareDailyCode]() { CompareDailyCode(); return FReply::Handled(); })
											[
												SNew(STextBlock)
												.Text(FText::FromString(TEXT("Vergleichen")))
												.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 14.f); })
												.ColorAndOpacity(ValueColor)
											]
										]
									]
									+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)
									[
										SNew(STextBlock)
										.Text_Lambda([DailyFeedback] { return *DailyFeedback; })
										.Visibility_Lambda([DailyFeedback] { return DailyFeedback->IsEmpty()
											? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
										.AutoWrapText(true)
										.WrapTextAt(660.f)
										.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 13.f, false); })
										.ColorAndOpacity(ValueColor)
									]
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 10.f)
						[
							SNew(SBorder)
							.Visibility_Lambda([this] { return HasRunResult() && !ResultReportSummaryText().IsEmpty()
								? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
							.BorderImage(White)
							.BorderBackgroundColor(FLinearColor(0.025f, 0.07f, 0.095f, 0.94f))
							.Padding(FMargin(10.f, 8.f))
							[
								SNew(SBox).WidthOverride(660.f)
								.MinDesiredHeight_Lambda([this]() -> FOptionalSize
								{
									return HasRunResult() && !bMobileLayout && WS2InterfaceStyle::TextPercent() > 100
										? FOptionalSize(ResultReportSummaryDisplayHeight()) : FOptionalSize(0.f);
								})
								[
									SNew(STextBlock)
									.Text_Lambda([this] { return FText::FromString(ResultReportSummaryDisplayText()); })
									.Justification(ETextJustify::Center)
									.AutoWrapText(false)
									.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 17.f : 13.f, false); })
									.ColorAndOpacity(ValueColor)
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 10.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								BuildSaveReportButton()
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
							[
								SNew(STextBlock)
								.Text_Lambda([ReportFeedback] { return *ReportFeedback; })
								.Visibility_Lambda([ReportFeedback] { return ReportFeedback->IsEmpty()
									? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
								.AutoWrapText(true)
								.WrapTextAt(660.f)
								.Justification(ETextJustify::Center)
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 13.f, false); })
								.ColorAndOpacity(RewardColor)
							]
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 12.f)
						[
							SNew(STextBlock)
							.Visibility_Lambda([this] { return State.IsValid() && !State->bCanRestartRun
								? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							.Text(FText::FromString(TEXT("Warte auf den Gastgeber.")))
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 14.f, false); })
							.ColorAndOpacity(LabelColor)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							bMobileLayout && WS2InterfaceStyle::LowVisionEnabled()
							? SNew(SBox)
								[
									SNew(SVerticalBox)
									+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ BuildRestartButton() ]
									+ SVerticalBox::Slot().AutoHeight()[ BuildLeaveButton() ]
								]
							: SNew(SBox)
								[
									SNew(SHorizontalBox)
									+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)[ BuildRestartButton() ]
									+ SHorizontalBox::Slot().FillWidth(1.f)[ BuildLeaveButton() ]
								]
						]
					]
		];

	if (bMobileLayout)
	{
		// Touch result screen: keep the full design size so text stays readable
		// at 100 % and 135 %, and scroll vertically instead of shrinking the
		// whole panel to a fraction of its size.
		return SAssignNew(LayoutResultPanel, SBorder)
			.Visibility_Lambda([this] { return HasRunResult() ? EVisibility::Visible : EVisibility::Collapsed; })
			.BorderImage(White)
			.BorderBackgroundColor(ResultShade)
			.Padding(FMargin(8.f))
			[
				SAssignNew(LayoutResultScroll, SScrollBox)
				.Orientation(Orient_Vertical)
				.ScrollBarAlwaysVisible(true)
				.ScrollBarThickness(FVector2D(6.f, 6.f))
				+ SScrollBox::Slot().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 8.f)
				[
					PanelContent
				]
			];
	}
	return SAssignNew(LayoutResultPanel, SBorder)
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
				PanelContent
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
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 29.f : 20.f); })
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
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 23.f : 15.f, false); })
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
				SNew(STextBlock)
				.Text_Lambda([this] { return AbilityNameText(); })
				.AutoWrapText(true)
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 13.f); })
				.ColorAndOpacity(ValueColor)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, 0.f)
			[
				SNew(SScaleBox)
				.HAlign(HAlign_Left)
				.VAlign(VAlign_Center)
				.Stretch(EStretch::ScaleToFitX)
				.StretchDirection(EStretchDirection::DownOnly)
				[
					SNew(STextBlock)
					.Text_Lambda([this] { return AbilityStateText(); })
					.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 11.f); })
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
					.FillImage(WS2InterfaceStyle::ProgressFill())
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
	return FText::FromString(FormatTenthsSeconds(CooldownLeft));
}

float SWS2Hud::EvadeCharge() const
{
	if (!State.IsValid() || State->EvadeCooldownLength <= 0.f)
	{
		return 1.f;
	}
	return FMath::Clamp(1.f - State->EvadeCooldownLeft / State->EvadeCooldownLength, 0.f, 1.f);
}

FText SWS2Hud::AdrenalineStateText() const
{
	return FText::FromString(FormatTenthsSeconds(State.IsValid() ? State->AdrenalineSecondsLeft : 0.f));
}

float SWS2Hud::AdrenalineCharge() const
{
	if (!State.IsValid())
	{
		return 0.f;
	}
	const float Length = State->AdrenalineLength > KINDA_SMALL_NUMBER
		? State->AdrenalineLength : WS2EvadeFeel::AdrenalineSeconds();
	return Length > KINDA_SMALL_NUMBER
		? FMath::Clamp(State->AdrenalineSecondsLeft / Length, 0.f, 1.f)
		: 0.f;
}

namespace
{
	FLinearColor AdrenalineUrgentTint()
	{
		const float Now = static_cast<float>(FPlatformTime::Seconds());
		const float Pulse = 0.62f + 0.38f * (0.5f + 0.5f * FMath::Sin(Now * 18.f));
		return FLinearColor(1.f, 0.20f, 0.07f, Pulse);
	}
}

bool SWS2Hud::IsAdrenalineUrgent() const
{
	return State.IsValid() && State->AdrenalineSecondsLeft > KINDA_SMALL_NUMBER
		&& State->AdrenalineSecondsLeft <= 0.65f;
}

FText SWS2Hud::AdrenalineLabelText() const
{
	return FText::FromString(IsAdrenalineUrgent() ? TEXT("LÄUFT AB") : TEXT("Adrenalin"));
}

FSlateColor SWS2Hud::AdrenalineLabelColor() const
{
	if (IsAdrenalineUrgent())
	{
		return FSlateColor(AdrenalineUrgentTint());
	}
	const bool bActive = State.IsValid() && State->AdrenalineSecondsLeft > KINDA_SMALL_NUMBER;
	return FSlateColor(bActive ? WS2InterfaceStyle::Adrenaline
		: FLinearColor(WS2InterfaceStyle::Adrenaline.R, WS2InterfaceStyle::Adrenaline.G,
			WS2InterfaceStyle::Adrenaline.B, 0.55f));
}

FSlateColor SWS2Hud::AdrenalineCountdownColor() const
{
	if (IsAdrenalineUrgent())
	{
		return FSlateColor(AdrenalineUrgentTint());
	}
	if (!State.IsValid() || State->AdrenalineSecondsLeft <= KINDA_SMALL_NUMBER)
	{
		return LabelColor;
	}
	return FSlateColor(WS2InterfaceStyle::Adrenaline);
}

TSharedRef<SWidget> SWS2Hud::EvadeCard()
{
	// Dodge cooldown and Adrenalin are two different timers. Each gets its own
	// row and bar so the gold bar always shows the remaining surge time and the
	// green bar always shows the dodge recharge.
	const TSharedRef<SWidget> DodgeName = SNew(STextBlock)
		.Text(FText::FromString(TEXT("Ausweichen")))
		.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 13.f); })
		.ColorAndOpacity(ValueColor);
	const TSharedRef<SWidget> DodgeStatus = SNew(STextBlock)
		.Text_Lambda([this] { return EvadeStateText(); })
		.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 11.f); })
		.ColorAndOpacity_Lambda([this] {
			return FSlateColor(EvadeCharge() >= 1.f ? RewardColor : LabelColor);
		});
	const TSharedRef<SWidget> DodgeCharge = SNew(SProgressBar)
		.Percent_Lambda([this] { return EvadeCharge(); })
		.FillImage(WS2InterfaceStyle::ProgressFill())
		.FillColorAndOpacity(RewardColor);
	// The row keeps its place when the surge is over, so the card never jumps
	// at the moment a perfect dodge starts or ends. The empty bar shows zero.
	const TSharedRef<SVerticalBox> AdrenalineSection = SAssignNew(LayoutAdrenalineRow, SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this] { return AdrenalineLabelText(); })
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 12.f, true); })
				.ColorAndOpacity_Lambda([this] { return AdrenalineLabelColor(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this] { return AdrenalineStateText(); })
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 11.f); })
				.ColorAndOpacity_Lambda([this] { return AdrenalineCountdownColor(); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
		[
			SAssignNew(LayoutAdrenalineBar, SBox).HeightOverride(4.f)
			[
				SNew(SProgressBar)
				.Percent_Lambda([this] { return AdrenalineCharge(); })
				.FillImage(WS2InterfaceStyle::ProgressFill())
				.FillColorAndOpacity_Lambda([this] {
					return State.IsValid() && State->AdrenalineSecondsLeft > KINDA_SMALL_NUMBER
						? FLinearColor(WS2InterfaceStyle::Adrenaline)
						: FLinearColor(WS2InterfaceStyle::Adrenaline.R, WS2InterfaceStyle::Adrenaline.G,
							WS2InterfaceStyle::Adrenaline.B, 0.35f);
				})
			]
		];

	// The key hint gets its own small line. The label and the cooldown then
	// fit the card at every resolution and never clip at the border.
	const TSharedRef<SVerticalBox> DodgeHeader = SAssignNew(LayoutDodgeRow, SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f).VAlign(VAlign_Center)
			[ DodgeName ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[ DodgeStatus ]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Text_Lambda([this] {
				return EvadeShortcut.Get(FText::FromString(TEXT("Umschalt L / Schulter L")));
			})
			.Visibility(bMobileLayout ? EVisibility::Collapsed : EVisibility::HitTestInvisible)
			.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(11.f, false); })
			.ColorAndOpacity(LabelColor)
		];

	const TSharedRef<SWidget> Content = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[ DodgeHeader ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
		[
			SAssignNew(LayoutDodgeBar, SBox).HeightOverride(4.f)
			[ DodgeCharge ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 7.f, 0.f, 0.f)
		[ AdrenalineSection ];

	return SNew(SBorder)
		.Visibility_Lambda([this] {
			return State.IsValid() && State->bEvadeAvailable ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		.AccessibleParams(FAccessibleWidgetData(TAttribute<FText>::CreateLambda([this] {
			FText Text = bMobileLayout ? FText::Format(FText::FromString(TEXT("Ausweichen, {0}")), EvadeStateText())
				: FText::Format(FText::FromString(TEXT("Ausweichen, {0}, {1}")),
					EvadeShortcut.Get(FText::FromString(TEXT("Umschalt L / Schulter L"))), EvadeStateText());
			if (State.IsValid() && State->AdrenalineSecondsLeft > KINDA_SMALL_NUMBER)
			{
				Text = FText::Format(FText::FromString(TEXT("{0}, Adrenalin {1}")), Text, AdrenalineStateText());
			}
			return Text;
		}), TAttribute<FText>(), false))
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(ShopTile)
		.Padding(FMargin(8.f, 5.f))
		[ Content ];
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
	if (State->bFlowZugabeReady)
	{
		return FText::FromString(bMobileLayout ? TEXT("ZUGABE · 0 s") : TEXT("ZUGABE  ·  0 Abklingzeit"));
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
	const FText Status = Cooldown > KINDA_SMALL_NUMBER
		? FText::FromString(FString::Printf(TEXT("%d s"), FMath::CeilToInt(Cooldown)))
		: FText::FromString(TEXT("Bereit"));
	return FText::Format(FText::FromString(TEXT("{0}  ·  {1}")),
		AbilityShortcut.Get(FText::FromString(TEXT("Q / Pad oben"))), Status);
}

float SWS2Hud::AbilityCharge() const
{
	if (!State.IsValid() || !State->Ability.bAvailable)
	{
		return 0.f;
	}
	if (State->bFlowZugabeReady)
	{
		return 1.f;
	}
	if (State->Ability.bPassive)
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

FText SWS2Hud::PartyRowLineText(int32 Index) const
{
	if (!State.IsValid() || !State->PartyRows.IsValidIndex(Index))
	{
		return FText::GetEmpty();
	}
	const FWS2PartyRow& Row = State->PartyRows[Index];
	const FString Who = Row.bLocal ? FString::Printf(TEXT("DU · %s"), *Row.HeroName) : Row.HeroName;
	const FString StateTag = WS2CoopSignals::BuildPartyState(Row.bDown, Row.ReviveSecondsLeft, Row.bShopDone,
		Row.bZugabeReady, State->bShopOpen);
	FString Line = FString::Printf(TEXT("%s  %.0f/%.0f LP"), *Who, FMath::Max(0.f, Row.Hp), FMath::Max(1.f, Row.MaxHp));
	if (!StateTag.IsEmpty())
	{
		Line += FString::Printf(TEXT(" · %s"), *StateTag);
	}
	return FText::FromString(Line);
}

FLinearColor SWS2Hud::PartyRowColor(int32 Index) const
{
	if (!State.IsValid() || !State->PartyRows.IsValidIndex(Index))
	{
		return LabelColor;
	}
	const FWS2PartyRow& Row = State->PartyRows[Index];
	if (Row.bDown)
	{
		return WS2CoopSignals::Style(WS2CoopSignals::EKind::Down).Accent;
	}
	if (State->bShopOpen && Row.bShopDone)
	{
		return WS2CoopSignals::Style(WS2CoopSignals::EKind::Ready).Accent;
	}
	if (Row.bZugabeReady)
	{
		return WS2CoopSignals::Style(WS2CoopSignals::EKind::ZugabeReady).Accent;
	}
	return LabelColor;
}

float SWS2Hud::PartyRowHpFraction(int32 Index) const
{
	if (!State.IsValid() || !State->PartyRows.IsValidIndex(Index))
	{
		return 0.f;
	}
	const FWS2PartyRow& Row = State->PartyRows[Index];
	return FMath::Clamp(Row.Hp / FMath::Max(1.f, Row.MaxHp), 0.f, 1.f);
}

TSharedRef<SWidget> SWS2Hud::PartyPanel()
{
	TSharedRef<SVerticalBox> Panel = SAssignNew(LayoutPartyPanel, SVerticalBox);
	constexpr int32 MaxRows = 4;
	for (int32 Index = 0; Index < MaxRows; ++Index)
	{
		Panel->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, bMobileLayout ? 4.f : 2.f)
		[
			SNew(SHorizontalBox)
			.Visibility_Lambda([this, Index]
			{
				return State.IsValid() && State->PartyRows.Num() > 1 && State->PartyRows.IsValidIndex(Index)
					? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Fill).Padding(0.f, 0.f, 5.f, 0.f)
			[
				SNew(SBox).WidthOverride(4.f).HeightOverride(bMobileLayout ? 26.f : 18.f)
				[
					SNew(SImage)
					.Image(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.ColorAndOpacity_Lambda([this, Index]
					{
						const FLinearColor SlotTint = State.IsValid() && State->PartyRows.IsValidIndex(Index)
							? WS2CoopSignals::SlotColor(State->PartyRows[Index].Slot) : FLinearColor::White;
						return FSlateColor(SlotTint);
					})
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text_Lambda([this, Index] { return PartyRowLineText(Index); })
					.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 17.f : 11.f, false); })
					.ColorAndOpacity_Lambda([this, Index] { return FSlateColor(PartyRowColor(Index)); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 3.f : 2.f, 0.f, 0.f)
				[
					SNew(SBox).HeightOverride(bMobileLayout ? 5.f : 3.f)
					[
						SNew(SProgressBar)
						.FillImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.Percent_Lambda([this, Index] { return PartyRowHpFraction(Index); })
						.FillColorAndOpacity_Lambda([this, Index] { return FSlateColor(PartyRowColor(Index)); })
					]
				]
			]
		];
	}
	return Panel;
}

FText SWS2Hud::PartyStatusText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	if (State->PartyRows.Num() > 1)
	{
		TArray<FString> Parts;
		for (const FWS2PartyRow& Row : State->PartyRows)
		{
			const FString StateTag = WS2CoopSignals::BuildPartyState(Row.bDown, Row.ReviveSecondsLeft, Row.bShopDone,
				Row.bZugabeReady, State->bShopOpen);
			Parts.Add(StateTag.IsEmpty() ? Row.HeroName : FString::Printf(TEXT("%s %s"), *Row.HeroName, *StateTag));
		}
		return FText::FromString(FString::Join(Parts, TEXT(" · ")));
	}
	return PartyText();
}

FText SWS2Hud::CoopSignalText() const
{
	if (!State.IsValid() || State->CoopSignalTime <= 0.f || State->CoopSignalText.IsEmpty())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(State->CoopSignalText);
}

FText SWS2Hud::CoopSignalSublineText() const
{
	if (!State.IsValid() || State->CoopSignalTime <= 0.f || State->CoopSignalSubline.IsEmpty())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(State->CoopSignalSubline);
}

FLinearColor SWS2Hud::CoopSignalColor() const
{
	if (!State.IsValid())
	{
		return FLinearColor::White;
	}
	FLinearColor Color = State->CoopSignalColor;
	Color.A = FMath::Clamp(WS2CoopSignals::BannerOpacity(State->CoopSignalTime, State->CoopSignalDuration,
		WS2InterfaceStyle::ReduceFlashEnabled()), 0.f, 1.f);
	return Color;
}

FText SWS2Hud::MetaText() const
{
	return State.IsValid() ? FText::FromString(State->MetaText) : FText::GetEmpty();
}

FText SWS2Hud::WeaponText() const
{
	return State.IsValid() ? FText::FromString(State->WeaponName) : FText::GetEmpty();
}

SWS2Hud::FWeaponSprite::FWeaponSprite(UTexture2D* InTexture, FLinearColor InTint)
	: Texture(InTexture)
	, Brush(InTexture, FVector2D(56.0, 56.0), InTint)
{
}

const FSlateBrush* SWS2Hud::WeaponSpriteBrush() const
{
	return WeaponPortrait(State.IsValid() ? State->PresentedWeaponId : NAME_None);
}

const FSlateBrush* SWS2Hud::WeaponPortrait(FName Id) const
{
	if (Id.IsNone())
	{
		return nullptr;
	}
	if (const TUniquePtr<FWeaponSprite>* Cached = WeaponSprites.Find(Id))
	{
		return (*Cached) ? &(*Cached)->Brush : nullptr;
	}

	const FString Key = Id.ToString();
	TUniquePtr<FWeaponSprite>& Cached = WeaponSprites.Add(Id);
	const FString Asset = TEXT("T_WS2Starter_") + Key;
	const FString Path = FString::Printf(TEXT("/Game/Art/Weapons/Starter/%s.%s"), *Asset, *Asset);
	UTexture2D* Texture = LoadCatalogIcon(TEXT("Weapons"), Key);
	if (!Texture)
	{
		Texture = LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	FLinearColor Tint = FLinearColor::White;
	if (!Texture)
	{
		const FString FallbackKey = WS2HudStyle::WeaponFallbackIconId(Key);
		if (!FallbackKey.IsEmpty())
		{
			const FString FallbackAsset = TEXT("T_WS2Starter_") + FallbackKey;
			const FString FallbackPath = FString::Printf(TEXT("/Game/Art/Weapons/Starter/%s.%s"),
				*FallbackAsset, *FallbackAsset);
			Texture = LoadObject<UTexture2D>(nullptr, *FallbackPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (Texture)
			{
				Tint = WS2HudStyle::WeaponFallbackIconTint(Key);
			}
		}
	}
	if (!Texture)
	{
		return nullptr;
	}

	Cached = MakeUnique<FWeaponSprite>(Texture, Tint);
	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponvisualtrace"));
	if (bTrace)
	{
		UE_LOG(LogWS2Hud, Display, TEXT("WEAPON HUD SPRITE id=%s asset=%s fallback=%d tint=%.2f,%.2f,%.2f"),
			*Key, *Texture->GetPathName(), Tint.Equals(FLinearColor::White, 0.001f) ? 0 : 1,
			Tint.R, Tint.G, Tint.B);
	}
	return &Cached->Brush;
}

const FSlateBrush* SWS2Hud::StatPortrait(FName Id) const
{
	if (const TUniquePtr<FWeaponSprite>* Cached = StatPortraits.Find(Id))
	{
		return *Cached ? &(*Cached)->Brush : nullptr;
	}
	TUniquePtr<FWeaponSprite>& Cached = StatPortraits.Add(Id);
	if (UTexture2D* Texture = LoadCatalogIcon(TEXT("Stats"), Id.ToString()))
	{
		Cached = MakeUnique<FWeaponSprite>(Texture);
	}
	return Cached ? &Cached->Brush : nullptr;
}

const FSlateBrush* SWS2Hud::ShopItemPortrait(FName Id) const
{
	if (const TUniquePtr<FWeaponSprite>* Cached = ItemPortraits.Find(Id))
	{
		return *Cached ? &(*Cached)->Brush : nullptr;
	}
	const FString Asset = TEXT("T_WS2Shop_") + Id.ToString();
	const FString Path = FString::Printf(TEXT("/Game/Art/Shop/%s.%s"), *Asset, *Asset);
	UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	TUniquePtr<FWeaponSprite>& Cached = ItemPortraits.Add(Id);
	if (Texture)
	{
		Cached = MakeUnique<FWeaponSprite>(Texture);
	}
	return Cached ? &Cached->Brush : nullptr;
}

FText SWS2Hud::ArenaText() const
{
	return State.IsValid() ? FText::FromString(State->ArenaName) : FText::GetEmpty();
}

FText SWS2Hud::ArenaMoodText() const
{
	return State.IsValid() && !State->ArenaMoodLabel.IsEmpty()
		? FText::FromString(State->ArenaMoodLabel) : FText::GetEmpty();
}

FLinearColor SWS2Hud::ArenaMoodColor() const
{
	if (!State.IsValid())
	{
		return FLinearColor::White;
	}
	FLinearColor Color = State->ArenaMoodColor;
	Color.A = 1.f;
	return Color;
}

FText SWS2Hud::FlowCalloutText() const
{
	return FlowCalloutVisible() ? FText::FromString(State->FlowCalloutText) : FText::GetEmpty();
}

FText SWS2Hud::FlowCalloutSublineText() const
{
	return FlowCalloutVisible() && !State->FlowCalloutSubline.IsEmpty()
		? FText::FromString(State->FlowCalloutSubline) : FText::GetEmpty();
}

bool SWS2Hud::FlowCalloutVisible() const
{
	// Single activity rule: the controller clears FlowCalloutTime whenever the
	// callout must hide (shop, down phase, inactive wave, run outcome), so the
	// HUD only trusts the timer and the text that belongs to it.
	return State.IsValid() && State->FlowCalloutTime > 0.f && !State->FlowCalloutText.IsEmpty();
}

FLinearColor SWS2Hud::FlowCalloutColor() const
{
	if (!State.IsValid())
	{
		return FLinearColor(1.f, 1.f, 1.f, 0.f);
	}
	FLinearColor Color = State->FlowCalloutColor;
	Color.A = FlowCalloutVisible()
		? WS2FlowFeel::CalloutAlpha(State->FlowCalloutTime, State->FlowCalloutDuration,
			WS2InterfaceStyle::ReduceFlashEnabled())
		: 0.f;
	return Color;
}

FText SWS2Hud::ArenaIntroTitle() const
{
	if (!State.IsValid() || State->ArenaMoodLabel.IsEmpty())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2ArenaAtmosphere::BuildIntroTitle(
		State->ArenaName, FString(State->ArenaMoodLabel)));
}

	FText SWS2Hud::ArenaIntroSubline() const
{
	return State.IsValid() ? FText::FromString(State->ArenaMoodTagline) : FText::GetEmpty();
}

FText SWS2Hud::ArenaIntroRule() const
{
	if (!State.IsValid() || State->ArenaRuleLine.IsEmpty())
	{
		return FText::GetEmpty();
	}
	// The stored rule line is one line; both cards show the rule header and its
	// effect on separate lines (the wave card keeps its scale guard for large text).
	return FText::FromString(WS2ArenaRules::BuildRuleCardText(State->ArenaRuleLine));
}

FText SWS2Hud::ArenaRuleText() const
{
	return ArenaIntroRule();
}

bool SWS2Hud::ArenaIntroVisible() const
{
	return State.IsValid() && State->ArenaIntroTime > 0.f && !State->ArenaMoodLabel.IsEmpty()
		&& !State->bShopOpen && State->Outcome == EWS2RunOutcome::InProgress;
}

FLinearColor SWS2Hud::ArenaIntroColor() const
{
	if (!State.IsValid())
	{
		return FLinearColor::White;
	}
	FLinearColor Color = State->ArenaMoodColor;
	Color.A = ArenaIntroVisible()
		? WS2ArenaAtmosphere::IntroOpacity(State->ArenaIntroTime, State->ArenaIntroDuration,
			WS2InterfaceStyle::ReduceFlashEnabled())
		: 0.f;
	return Color;
}

FText SWS2Hud::GuidedFirstStepsHeaderText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2FirstSteps::BuildHeader(State->FirstStepsMask));
}

FText SWS2Hud::GuidedFirstStepsText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	const FString Move = bMobileLayout ? FString(TEXT("Stick / Steuerkreuz"))
		: MovementShortcut.Get(FText::FromString(TEXT("WASD / Pfeiltasten"))).ToString();
	return FText::FromString(WS2FirstSteps::BuildStepText(
		WS2FirstSteps::CurrentStep(State->FirstStepsMask), bMobileLayout, Move));
}

FText SWS2Hud::GuidedFirstStepsShopText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	const FString Move = bMobileLayout ? FString(TEXT("Stick / Steuerkreuz"))
		: MovementShortcut.Get(FText::FromString(TEXT("WASD / Pfeiltasten"))).ToString();
	return FText::FromString(WS2FirstSteps::BuildShopStepText(State->FirstStepsMask, bMobileLayout, Move));
}

float SWS2Hud::GuidedFirstStepsProgressValue() const
{
	return State.IsValid() ? WS2FirstSteps::Progress(State->FirstStepsMask) : 0.f;
}

FText SWS2Hud::OnboardingHintText() const
{
	if (!IsOnboardingCardVisible())
	{
		return FText::GetEmpty();
	}
	const FString Move = bMobileLayout
		? FString(TEXT("Stick / Steuerkreuz"))
		: MovementShortcut.Get(FText::FromString(TEXT("WASD"))).ToString();
	return FText::FromString(WS2HudStyle::OnboardingHint(bMobileLayout, Move, State->SecondaryWeaponName));
}

FText SWS2Hud::FirstShopHintText() const
{
	if (!State.IsValid() || !State->bShopOpen || State->Wave != 1 || State->bLevelUp
		|| State->SecondaryWeaponTier != INDEX_NONE)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2HudStyle::FirstShopHint());
}

FText SWS2Hud::BuildSummaryText() const
{
	if (!State.IsValid() || !State->bShopOpen || State->bWaitingForShopPeers || State->bLevelUp)
	{
		return FText::GetEmpty();
	}
	FString PrimaryName;
	FString SecondaryName;
	int32 PrimaryTier = INDEX_NONE;
	int32 Donors = 0;
	for (const FWS2ShopWeaponSlot& Slot : State->ShopWeaponSlots)
	{
		if (Slot.WeaponId.IsEmpty())
		{
			continue;
		}
		Donors += Slot.DonorIds.Num();
		if (PrimaryName.IsEmpty())
		{
			PrimaryName = Slot.Label.IsEmpty() ? Slot.WeaponId : Slot.Label;
			PrimaryTier = Slot.Tier;
		}
		else if (SecondaryName.IsEmpty())
		{
			SecondaryName = Slot.Label.IsEmpty() ? Slot.WeaponId : Slot.Label;
		}
	}
	if (PrimaryName.IsEmpty() && State->ShopWeaponSlots.Num() == 0)
	{
		return FText::GetEmpty();
	}
	if (PrimaryName.IsEmpty())
	{
		PrimaryName = State->WeaponName;
		PrimaryTier = 0;
	}
	FString GoalName;
	if (!FusionGoalId.IsEmpty())
	{
		for (const FWS2FusionRecipeView& Recipe : State->FusionRecipes)
		{
			if (Recipe.Id == FusionGoalId) { GoalName = Recipe.Name; break; }
		}
	}
	return FText::FromString(WS2HudStyle::BuildSummary(PrimaryName, PrimaryTier, SecondaryName, GoalName, Donors));
}

FText SWS2Hud::FusionOverviewText() const
{
	if (!State.IsValid() || !State->bShopOpen || State->bWaitingForShopPeers || !State->bWeaponFusionEnabled)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2HudStyle::FusionOverview(State->FusionRecipes, State->bWeaponFusionEnabled));
}

bool SWS2Hud::RunProgressVisible() const
{
	return State.IsValid() && State->WaveTarget > 0 && !HasRunResult();
}

float SWS2Hud::RunProgressFraction() const
{
	if (!State.IsValid())
	{
		return 0.f;
	}
	return WS2RunProgress::ProgressFraction(State->WavesCleared, State->WaveTarget, State->RunMode, State->Outcome);
}

FText SWS2Hud::RunProgressText() const
{
	if (!State.IsValid() || State->WaveTarget <= 0)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2RunProgress::BuildTrackLine(State->WavesCleared, State->WaveTarget,
		State->RunMode, State->Outcome, bMobileLayout));
}

float SWS2Hud::ResultProgressFraction() const
{
	if (!State.IsValid() || State->WaveTarget <= 0)
	{
		return 0.f;
	}
	return WS2RunProgress::ProgressFraction(State->WavesCleared, State->WaveTarget, State->RunMode, State->Outcome);
}

FText SWS2Hud::ResultProgressText() const
{
	if (!State.IsValid() || !HasRunResult() || State->WaveTarget <= 0)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2RunProgress::BuildTrackLine(State->WavesCleared, State->WaveTarget,
		State->RunMode, State->Outcome, false));
}

FText SWS2Hud::ResultSummaryText() const
{
	if (!State.IsValid() || !HasRunResult() || State->WaveTarget <= 0)
	{
		return FText::GetEmpty();
	}
	WS2RunProgress::FCompletionInput Input;
	Input.RunMode = State->RunMode;
	Input.WavesCleared = State->WavesCleared;
	Input.WaveTarget = State->WaveTarget;
	Input.ProfileLevelBefore = State->ProfileLevelBefore;
	Input.ProfileLevelAfter = State->ProfileLevel;
	Input.MasteryXpGain = State->RunSummaryXpGain;
	Input.bNewBest = State->bRunSummaryNewBest;
	Input.bProfileApplied = State->bRunSummaryProfileApplied;
	Input.bBrandmauer = State->bRunIsBrandmauer;
	Input.UnlockedArenas = State->RunUnlockedArenas;
	Input.Medal = State->RunSummaryMedal;
	return FText::FromString(WS2RunProgress::BuildCompletionLine(Input));
}

FString SWS2Hud::ResultSummaryDisplayText() const
{
	const FString Source = ResultSummaryText().ToString();
	const int32 Percent = WS2InterfaceStyle::TextPercent();
	if (Source == CachedResultSummarySource && Percent == CachedResultSummaryPercent &&
		bCachedResultSummaryMobile == bMobileLayout)
	{
		return CachedResultSummaryDisplay;
	}
	CachedResultSummarySource = Source;
	CachedResultSummaryPercent = Percent;
	bCachedResultSummaryMobile = bMobileLayout;
	CachedResultSummaryDisplay = WrapHudTextToWidth(Source,
		WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 14.f, false), 640.f);
	return CachedResultSummaryDisplay;
}

float SWS2Hud::ResultSummaryDisplayHeight() const
{
	return MeasureWrappedHudTextHeight(ResultSummaryDisplayText(),
		WS2InterfaceStyle::HudFont(bMobileLayout ? 21.f : 14.f, false));
}

FText SWS2Hud::ResultReportSummaryText() const
{
	if (!State.IsValid() || !HasRunResult() || !State->bRunReportAvailable || State->RunReportSummary.IsEmpty())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(State->RunReportSummary);
}

FString SWS2Hud::ResultReportSummaryDisplayText() const
{
	return WrapHudTextToWidth(ResultReportSummaryText().ToString(),
		WS2InterfaceStyle::HudFont(bMobileLayout ? 17.f : 13.f, false), 640.f);
}

float SWS2Hud::ResultReportSummaryDisplayHeight() const
{
	return MeasureWrappedHudTextHeight(ResultReportSummaryDisplayText(),
		WS2InterfaceStyle::HudFont(bMobileLayout ? 17.f : 13.f, false));
}

FString SWS2Hud::ResultProgressDisplayText() const
{
	return WrapHudTextToWidth(ResultProgressText().ToString(),
		WS2InterfaceStyle::HudFont(bMobileLayout ? 23.f : 16.f, true), 640.f);
}

FString SWS2Hud::ResultGoalDisplayText() const
{
	return WrapHudTextToWidth(ResultGoalText().ToString(),
		WS2InterfaceStyle::HudFont(bMobileLayout ? 22.f : 15.f, false), 640.f);
}

FString SWS2Hud::ResultBestWeaponDisplayText() const
{
	return WrapHudTextToWidth(ResultBestWeaponText().ToString(),
		WS2InterfaceStyle::HudFont(bMobileLayout ? 24.f : 17.f), 640.f);
}

FText SWS2Hud::ResultGoalText() const
{
	if (!State.IsValid() || !HasRunResult())
	{
		return FText::GetEmpty();
	}
	if (State->RunMode == EWS2RunMode::Endless)
	{
		return FText::FromString(FString::Printf(TEXT("Endlosmodus · Seed %d · Bestwelle %d"),
			State->RunSeed, FMath::Max(State->BestEndlessWave, State->Wave)));
	}
	if (State->RunMode == EWS2RunMode::Daily)
	{
		const int32 TodayScore = WS2RunModes::DailyScore(State->Wave, State->Kills);
		const int32 BestScore = FMath::Max(State->DailyBestScore, TodayScore);
		return FText::FromString(FString::Printf(TEXT("Tägliche Herausforderung %s · Seed %d · %s"),
			State->DailyDateKey.IsEmpty() ? TEXT("UTC") : *State->DailyDateKey, State->RunSeed,
			*WS2DailyShare::TodayBestLine(TodayScore, BestScore)));
	}
	return FText::FromString(WS2HudStyle::DefeatGoalSummary(State->ProfileLevel, State->BestWave,
		State->NextArenaName, State->NextArenaLevel, State->bRunIsBrandmauer));
}

FString SWS2Hud::DailyShareCode() const
{
	if (!State.IsValid() || State->RunMode != EWS2RunMode::Daily)
	{
		return FString();
	}
	return WS2DailyShare::Format(WS2DailyShare::MakeCard(State->DailyDateKey, State->RunSeed,
		State->Wave, State->Kills, State->Level, State->Materials));
}

FText SWS2Hud::ResultBestWeaponText() const
{
	if (!State.IsValid() || !HasRunResult())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2HudStyle::BestWeaponSummary(State->RunBestWeaponName,
		State->RunBestWeaponDamage, State->WeaponName));
}

FString SWS2Hud::ResultDamageBreakdownText() const
{
	if (!State.IsValid() || !HasRunResult())
	{
		return FString();
	}
	const WS2RunDamage::FSummary Summary = WS2RunDamage::Build(State->RunDamageByWeapon,
		State->RunAbilityDamage, State->RunUnattributedDamage);
	FString Out;
	for (const WS2RunDamage::FLine& Line : Summary.Lines)
	{
		if (!Out.IsEmpty())
		{
			Out += TEXT("\n");
		}
		Out += WS2RunDamage::FormatLine(Line);
	}
	return Out;
}

FString SWS2Hud::ResultDamageBreakdownDisplayText() const
{
	const FString Source = ResultDamageBreakdownText();
	if (Source.IsEmpty() || !FSlateApplication::IsInitialized())
	{
		return Source;
	}
	// Wrap each row on its own so the explicit row breaks survive and Slate
	// never has to re-wrap the block on the scaled mobile result panel.
	const FSlateFontInfo Font = WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 14.f, false);
	TArray<FString> Lines;
	Source.ParseIntoArray(Lines, TEXT("\n"), false);
	for (FString& Line : Lines)
	{
		Line = WrapHudTextToWidth(Line, Font, 640.f);
	}
	return FString::Join(Lines, TEXT("\n"));
}

float SWS2Hud::ResultDamageBreakdownDisplayHeight() const
{
	// Only called for the desktop panel (guard: !bMobileLayout && TextPercent > 100).
	return MeasureWrappedHudTextHeight(ResultDamageBreakdownDisplayText(),
		WS2InterfaceStyle::HudFont(14.f, false));
}

#if !UE_BUILD_SHIPPING
FString SWS2Hud::GetResultDamageBreakdownTextForTest() const
{
	return ResultDamageBreakdownText();
}

TSharedPtr<STextBlock> SWS2Hud::GetResultDamageBreakdownHeadingWidgetForTest() const
{
	return LayoutDamageHeading;
}

TSharedPtr<STextBlock> SWS2Hud::GetResultDamageBreakdownTextWidgetForTest() const
{
	return LayoutDamageText;
}

TSharedPtr<SWidget> SWS2Hud::GetDeathCoachWidgetForTest() const
{
	return LayoutDeathCoach;
}

TSharedPtr<SWidget> SWS2Hud::GetResultPanelWidgetForTest() const
{
	return LayoutResultPanel;
}

TSharedPtr<SScrollBox> SWS2Hud::GetResultScrollWidgetForTest() const
{
	return LayoutResultScroll;
}
#endif

FText SWS2Hud::WaveText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	const TCHAR* ModeSuffix = State->RunMode == EWS2RunMode::Endless ? TEXT(" · ENDLOS")
		: (State->RunMode == EWS2RunMode::Daily ? TEXT(" · TÄGLICH") : TEXT(""));
	// Active arena event: the status line reads "WELLE n · EVENT".
	FString EventSuffix;
	if (State->Status.Contains(TEXT(" · ")))
	{
		FString StatusHead;
		FString StatusTail;
		State->Status.Split(TEXT(" · "), &StatusHead, &StatusTail);
		if (!StatusTail.IsEmpty()) EventSuffix = FString::Printf(TEXT(" · %s"), *StatusTail);
	}
	if (State->Clock.Mode == EWS2WaveClockMode::Countdown)
	{
		return FText::FromString(FString::Printf(TEXT("WELLE %d%s%s"), State->Wave + 1, *EventSuffix, ModeSuffix));
	}
	return FText::FromString(!bMobileLayout && State->bShopOpen && !State->bWaveActive
		? FString::Printf(TEXT("WELLE %d GESCHAFFT%s%s"), State->Wave, *EventSuffix, ModeSuffix)
		: FString::Printf(TEXT("WELLE %d%s%s"), State->Wave, *EventSuffix, ModeSuffix));
}

FText SWS2Hud::TimerText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	// Formatting lives in WS2::WaveClock::FormatHud, which renders running-wave
	// seconds only when Clock.bTimedWave is set; the pre-wave countdown is a
	// separate mode. The automation test pins both texts without the widget.
	return FText::FromString(WS2::WaveClock::FormatHud(State->Clock, State->Wave, State->bShopOpen,
		State->bWaveActive, State->bLevelUp, bMobileLayout, State->AliveEnemies));
}

FText SWS2Hud::CatchUpText() const
{
	if (!State.IsValid() || !State->bCatchUpPulseActive)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2SpawnTelegraphVisual::CatchUpTimerLabel());
}

FText SWS2Hud::SpawnWarningText() const
{
	if (!State.IsValid() || State->IncomingSpawns <= 0)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2SpawnTelegraphVisual::FormatSpawnWarning(
		State->IncomingSpawns, State->NextSpawnSeconds, State->bIncomingSpawnsCatchUp));
}

FText SWS2Hud::EnemyText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("%d / max %d"), State->AliveEnemies, State->PeakEnemies));
}

FText SWS2Hud::PeakEnemyText() const
{
	return State.IsValid() ? FText::AsNumber(State->PeakEnemies) : FText::GetEmpty();
}

FText SWS2Hud::KillsText() const
{
	return State.IsValid() ? FText::FromString(FString::Printf(TEXT("%d"), State->Kills)) : FText::GetEmpty();
}

FText SWS2Hud::MaterialsText() const
{
	// Rebuild only when the material count (or state validity) changes.
	const bool bHasState = State.IsValid();
	const int32 Materials = bHasState ? State->Materials : 0;
	if (bMaterialsMemoValid && bMaterialsMemoState == bHasState && MaterialsMemoValue == Materials)
	{
		return MaterialsMemoText;
	}
#if !UE_BUILD_SHIPPING
	++TextMemoRebuildCounts[4];
#endif
	bMaterialsMemoValid = true;
	bMaterialsMemoState = bHasState;
	MaterialsMemoValue = Materials;
	MaterialsMemoText = bHasState ? FText::FromString(FString::Printf(TEXT("%d"), State->Materials)) : FText::GetEmpty();
	return MaterialsMemoText;
}

FText SWS2Hud::FpsText() const
{
	// Rebuild only when the averaged frame rate changes.
	const bool bHasState = State.IsValid();
	const float AvgFps = bHasState ? State->AvgFps : 0.f;
	if (bFpsMemoValid && bFpsMemoState == bHasState && FpsMemoValue == AvgFps)
	{
		return FpsMemoText;
	}
#if !UE_BUILD_SHIPPING
	++TextMemoRebuildCounts[3];
#endif
	bFpsMemoValid = true;
	bFpsMemoState = bHasState;
	FpsMemoValue = AvgFps;
	FpsMemoText = bHasState ? FText::FromString(FString::Printf(TEXT("%.0f"), State->AvgFps)) : FText::GetEmpty();
	return FpsMemoText;
}

FText SWS2Hud::StatusText() const
{
	// Rebuild only when the status line or the fusion goal text changes.
	const bool bHasState = State.IsValid();
	const FText Goal = FusionGoalText();
	if (bStatusTextMemoValid && bStatusTextMemoState == bHasState
		&& (!bHasState || (StatusTextMemoStatus == State->Status && StatusTextMemoGoal.IdenticalTo(Goal))))
	{
		return StatusTextMemoText;
	}
#if !UE_BUILD_SHIPPING
	++TextMemoRebuildCounts[0];
#endif
	bStatusTextMemoValid = true;
	bStatusTextMemoState = bHasState;
	StatusTextMemoStatus = bHasState ? State->Status : FString();
	StatusTextMemoGoal = Goal;
	FString Text = bHasState ? State->Status : FString();
	const FString GoalString = Goal.ToString();
	if (!GoalString.IsEmpty())
	{
		if (!Text.IsEmpty()) Text += TEXT("\n");
		Text += GoalString;
	}
	StatusTextMemoText = FText::FromString(Text);
	return StatusTextMemoText;
}

FText SWS2Hud::BossText() const
{
	// Rebuild only when a boss or elite field shown in the line changes.
	const bool bHasState = State.IsValid();
	const bool bBossAlive = bHasState && State->bBossAlive;
	const bool bEliteAlive = false;
	if (bBossTextMemoValid && bBossTextMemoState == bHasState && bBossTextMemoBossAlive == bBossAlive
		&& bBossTextMemoEliteAlive == bEliteAlive
		&& (!bHasState || (BossTextMemoName == State->BossName
			&& BossTextMemoSignature == State->BossSignatureName
			&& BossTextMemoPhase == State->BossPhase
			&& BossTextMemoHpPct == State->BossHpPct
			&& BossTextMemoArena == State->BossArenaName
			&& BossTextMemoArenaEffect == State->BossArenaEffect
			&& BossTextMemoTask == State->BossTask
			&& BossTextMemoCounter == State->BossCounter)))
	{
		return BossTextMemoText;
	}
#if !UE_BUILD_SHIPPING
	++TextMemoRebuildCounts[1];
#endif
	bBossTextMemoValid = true;
	bBossTextMemoState = bHasState;
	bBossTextMemoBossAlive = bBossAlive;
	bBossTextMemoEliteAlive = bEliteAlive;
	BossTextMemoName = bHasState ? State->BossName : FString();
	BossTextMemoSignature = bHasState ? State->BossSignatureName : FString();
	BossTextMemoPhase = bHasState ? State->BossPhase : 0;
	BossTextMemoHpPct = bHasState ? State->BossHpPct : 0.f;
	BossTextMemoArena = bHasState ? State->BossArenaName : FString();
	BossTextMemoArenaEffect = bHasState ? State->BossArenaEffect : FString();
	BossTextMemoTask = bHasState ? State->BossTask : FString();
	BossTextMemoCounter = bHasState ? State->BossCounter : FString();
	if (bBossAlive)
	{
		FString Text = FString::Printf(TEXT("BOSS · %s"), *State->BossName);
		if (!State->BossSignatureName.IsEmpty()) Text += FString::Printf(TEXT("  ·  %s"), *State->BossSignatureName);
		Text += FString::Printf(TEXT("  ·  PHASE %d  ·  %.0f%%"), State->BossPhase, State->BossHpPct * 100.f);
		if (!State->BossArenaName.IsEmpty()) Text += FString::Printf(TEXT("  ·  ARENAZUSTAND: %s"), *State->BossArenaName);
		if (!State->BossArenaEffect.IsEmpty()) Text += FString::Printf(TEXT(" (%s)"), *State->BossArenaEffect);
		if (!State->BossTask.IsEmpty()) Text += FString::Printf(TEXT("  ·  %s"), *State->BossTask);
		if (!State->BossCounter.IsEmpty()) Text += FString::Printf(TEXT("  ·  %s"), *State->BossCounter);
		BossTextMemoText = FText::FromString(Text);
	}
	else
	{
		BossTextMemoText = FText::GetEmpty();
	}
	return BossTextMemoText;
}

float SWS2Hud::BossPercent() const
{
	return State.IsValid() ? FMath::Clamp(State->BossHpPct, 0.f, 1.f) : 0.f;
}

FText SWS2Hud::BossAbilityText() const
{
	if (!State.IsValid() || !State->bBossAlive || State->BossAbilityName.IsEmpty())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("FÄHIGKEIT · %s"), *State->BossAbilityName));
}

FText SWS2Hud::BossAbilityEffectText() const
{
	if (!State.IsValid() || !State->bBossAlive || State->BossAbilityEffect.IsEmpty())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(State->BossAbilityEffect);
}

FText SWS2Hud::BossShieldText() const
{
	if (!State.IsValid() || !State->bBossAlive || State->BossShieldPct <= 0.f)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2BossAbilities::ShieldHudText(State->BossShieldPct));
}

FText SWS2Hud::ShopTitleText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	if (State->bWaitingForShopPeers)
	{
		return FText::FromString(TEXT("Warten auf Mitspieler …"));
	}
	if (State->bLevelUp) return FText::FromString(TEXT("Stufenaufstieg · Übersicht"));
	return FText::FromString(IsShopInventoryOpen() ? TEXT("Händler · Waffen & Angebote") : TEXT("Händler"));
}

bool SWS2Hud::IsShopInventoryOpen() const
{
	// Brotato-style overview: weapon slots, offers, recipes, reroll and skip
	// stay on the same screen while the shop is open.
	return State.IsValid() && State->bShopOpen && State->bCanSkipShop && !State->ShopWeaponSlots.IsEmpty();
}

FText SWS2Hud::ShopInventorySlotTitle(int32 Slot) const
{
	if (!State.IsValid() || !State->ShopWeaponSlots.IsValidIndex(Slot)) return FText::GetEmpty();
	const FWS2ShopWeaponSlot& Weapon = State->ShopWeaponSlots[Slot];
	if (Weapon.Tier == INDEX_NONE) return FText::FromString(FString::Printf(TEXT("Platz %d · frei"), Slot + 1));
	return FText::FromString(FString::Printf(TEXT("%s · Stufe %d"), *Weapon.Label, Weapon.Tier + 1));
}

FText SWS2Hud::ShopInventorySlotAction(int32 Slot) const
{
	if (!State.IsValid() || !State->ShopWeaponSlots.IsValidIndex(Slot)) return FText::GetEmpty();
	const FWS2ShopWeaponSlot& Weapon = State->ShopWeaponSlots[Slot];
	if (bFusionSelection && State->bWeaponFusionEnabled)
	{
		if (Weapon.Tier == INDEX_NONE) return FText::GetEmpty();
		if (PendingFusionRevision != State->ShopRevision) return FText::FromString(TEXT("Auswahl veraltet · abbrechen"));
		if (PendingFusionTarget == INDEX_NONE) return FText::FromString(TEXT("Als Basis wählen"));
		if (Slot == PendingFusionTarget) return FText::FromString(TEXT("Basis gewählt"));
		if (Slot == 0) return FText::FromString(TEXT("Primärwaffe nur als Basis"));
		if (State->ShopWeaponSlots.IsValidIndex(PendingFusionTarget)
			&& Weapon.FusionIngredientCount + State->ShopWeaponSlots[PendingFusionTarget].FusionIngredientCount > 4)
			return FText::FromString(TEXT("Maximal vier Zutaten"));
		return FText::FromString(Slot == PendingFusionSource ? TEXT("Zutat gewählt") : TEXT("Als Zutat wählen"));
	}
	if (Slot == 0) return FText::FromString(TEXT("Primärwaffe · geschützt"));
	if (Weapon.Refund <= 0) return FText::GetEmpty();
	const bool bConfirming = PendingRecycleSlot == Slot && PendingRecycleRevision == State->ShopRevision;
	return FText::FromString(FString::Printf(TEXT("%s · +%d Material"), bConfirming ? TEXT("Bestätigen") : TEXT("Zerlegen"), Weapon.Refund));
}

TSharedRef<SWidget> SWS2Hud::ShopInventorySlot(int32 Slot)
{
	const auto SlotFont = [this](const FString& Text, float BaseSize)
	{
		const FSlateFontInfo Font = WS2InterfaceStyle::HudFont(BaseSize);
		const FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer();
		if (!Renderer || Text.IsEmpty())
		{
			return Font;
		}
		const float Column = (ResponsiveMobileShopWidth() - 2.f * ShopMobilePanelInset) / 6.f;
		const float Available = FMath::Max(60.f, Column - 36.f);
		const float Measured = static_cast<float>(Renderer->GetFontMeasureService()->Measure(Text, Font).X);
		return Measured > Available ? WS2InterfaceStyle::HudFont(BaseSize * Available / Measured) : Font;
	};
	return 		SNew(SBox).Padding(bMobileLayout ? 1.f : 5.f).MinDesiredHeight(bMobileLayout ? 40.f : 48.f)
	[
		SAssignNew(ShopInventoryButtons[Slot], SWS2FocusButton)
		.ButtonStyle(&WS2InterfaceStyle::Button())
					.ContentPadding(bMobileLayout ? FMargin(6.f, 2.f) : FMargin(10.f, 7.f))
		.IsEnabled_Lambda([this, Slot]
		{
			return IsShopInventoryOpen() && State->ShopWeaponSlots.IsValidIndex(Slot)
				&& (bFusionSelection && State->bWeaponFusionEnabled
					? State->ShopWeaponSlots[Slot].Tier != INDEX_NONE && PendingFusionRevision == State->ShopRevision
						&& (PendingFusionTarget == INDEX_NONE || Slot == PendingFusionTarget
							|| (Slot != 0 && State->ShopWeaponSlots.IsValidIndex(PendingFusionTarget)
								&& State->ShopWeaponSlots[Slot].FusionIngredientCount
									+ State->ShopWeaponSlots[PendingFusionTarget].FusionIngredientCount <= 4))
					: State->ShopWeaponSlots[Slot].Refund > 0 && OnRecycleShopWeapon.IsBound());
		})
		.AccessibleText_Lambda([this, Slot]
		{
			return FText::FromString(ShopInventorySlotTitle(Slot).ToString() + TEXT(". ") + ShopInventorySlotAction(Slot).ToString());
		})
		.OnClicked_Lambda([this, Slot]
		{
			if (IsShopInventoryOpen() && State->ShopWeaponSlots.IsValidIndex(Slot) && bFusionSelection
				&& State->bWeaponFusionEnabled && PendingFusionRevision == State->ShopRevision
				&& State->ShopWeaponSlots[Slot].Tier != INDEX_NONE)
			{
				if (PendingFusionTarget == INDEX_NONE) PendingFusionTarget = Slot;
				else if (Slot == PendingFusionTarget) PendingFusionTarget = PendingFusionSource = INDEX_NONE;
				else if (Slot != 0) PendingFusionSource = Slot;
			}
			else if (IsShopInventoryOpen() && State->ShopWeaponSlots.IsValidIndex(Slot) && State->ShopWeaponSlots[Slot].Refund > 0 && !bFusionSelection)
			{
				const bool bConfirmed = PendingRecycleSlot == Slot && PendingRecycleRevision == State->ShopRevision;
				PendingRecycleSlot = bConfirmed ? INDEX_NONE : Slot;
				PendingRecycleRevision = bConfirmed ? INDEX_NONE : State->ShopRevision;
				if (bConfirmed) OnRecycleShopWeapon.ExecuteIfBound(Slot);
			}
			return FReply::Handled();
		})
		[
								SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						bMobileLayout
							? StaticCastSharedRef<SWidget>(SNew(STextBlock).AutoWrapText(false)
								.Text_Lambda([this, Slot] { return ShopInventorySlotTitle(Slot); })
								.Font_Lambda([this, Slot, SlotFont] { return SlotFont(ShopInventorySlotTitle(Slot).ToString(), 19.f); })
								.ColorAndOpacity(ValueColor))
							: StaticCastSharedRef<SWidget>(SNew(STextBlock).AutoWrapText(true)
								.Text_Lambda([this, Slot] { return ShopInventorySlotTitle(Slot); })
								.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(18.f); })
								.ColorAndOpacity(ValueColor))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 1.f : 4.f, 0.f, 0.f)
					[
						bMobileLayout
							? StaticCastSharedRef<SWidget>(SNew(STextBlock).AutoWrapText(false)
								.Text_Lambda([this, Slot] { return ShopInventorySlotAction(Slot); })
								.Font_Lambda([this, Slot, SlotFont] { return SlotFont(ShopInventorySlotAction(Slot).ToString(), 16.f); })
								.ColorAndOpacity(AccentColor))
							: StaticCastSharedRef<SWidget>(SNew(STextBlock).AutoWrapText(true)
						.Text_Lambda([this, Slot] { return ShopInventorySlotAction(Slot); })
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(15.f); })
						.ColorAndOpacity(AccentColor))
			]
		]
	];
}

FText SWS2Hud::ShopRerollText() const
{
	if (!State.IsValid())
	{
		return FText::GetEmpty();
	}
	if (AllShopOffersReserved()) return FText::FromString(TEXT("Alle Angebote vorgemerkt"));
	const FString Prefix = bMobileLayout ? FString() : TEXT("R  ·  ");
	if (State->FreeRerolls > 0)
	{
		return FText::FromString(FString::Printf(TEXT("%sNeue Angebote  ·  GRATIS-REROLL (%d)"), *Prefix, State->FreeRerolls));
	}
	const int32 Cost = State->GetShopRerollCost();
	const int32 Missing = Cost - State->Materials;
	return FText::FromString(Missing > 0
		? FString::Printf(TEXT("%sNeue Angebote  ·  %d Material  ·  %d fehlen"), *Prefix, Cost, Missing)
		: FString::Printf(TEXT("%sNeue Angebote  ·  %d Material"), *Prefix, Cost));
}

bool SWS2Hud::AllShopOffersReserved() const
{
	if (!State.IsValid() || State->ShopOffers.Num() != ShopSlotCount) return false;
	return !State->ShopOffers.ContainsByPredicate([](const FWS2ShopOffer& Offer) { return !Offer.bReserved; });
}

const SWS2Hud::FShopCard* SWS2Hud::GetShopCard(int32 Index) const
{
	if (!State.IsValid() || !State->bShopOpen || Index < 0 || Index >= ShopSlotCount)
	{
		return nullptr;
	}

	FString GuideKey = State->bLevelUp ? TEXT("levelup") : TEXT("shop");
	GuideKey += State->bWeaponFusionEnabled ? TEXT("|f1") : TEXT("|f0");
	GuideKey += TEXT("|goal:") + FusionGoalId;
	// Fusion tags depend on the recipe progress and the owned slots in every
	// shop, so the cards rebuild whenever those inputs change.
	for (const FWS2FusionRecipeView& Recipe : State->FusionRecipes)
	{
		GuideKey += FString::Printf(TEXT("|%s:%d/%d:%d%d%d"), *Recipe.Id, Recipe.Progress, Recipe.Total,
			Recipe.bReady ? 1 : 0, Recipe.bNearlyReady ? 1 : 0, Recipe.bActive ? 1 : 0);
	}
	for (const FWS2ShopWeaponSlot& Slot : State->ShopWeaponSlots)
	{
		GuideKey += FString::Printf(TEXT("|%s:%d"), *Slot.WeaponId, Slot.Tier);
		for (const FString& Donor : Slot.DonorIds)
		{
			GuideKey += FString::Printf(TEXT("+%s"), *Donor);
		}
	}
	if (CachedShopRows != State->ShopOffers || CachedGuideKey != GuideKey)
	{
		CachedShopRows = State->ShopOffers;
		CachedGuideKey = GuideKey;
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
			Card.bReserved = Offer.bReserved;
			for (const FWS2OfferCompareRow& Row : Offer.Compare)
			{
				Card.CompareLines.Add(FText::FromString(WS2HudStyle::FormatOfferCompareLine(Row)));
				Card.CompareKinds.Add(WS2HudStyle::OfferCompareKind(Row));
			}

			if (Offer.Kind == TEXT("weapon"))
			{
				Card.bShowFullEffect = true;
				Card.Rank = Offer.Tier + 1;
				Card.Portrait = WeaponPortrait(FName(*Offer.Id));
				Card.Kind = FText::FromString(WS2HudStyle::WeaponOfferKind(
					WS2::FWeaponDef{}, Offer.Tier, Offer.CurrentWeaponTier, Offer.bSynergyWeapon));
				if (const WS2::FWeaponDef* Weapon = Db.FindWeapon(Offer.Id))
				{
					Card.Title = FText::FromString(Weapon->Name);
					Card.Kind = FText::FromString(WS2HudStyle::WeaponOfferKind(*Weapon, Offer.Tier, Offer.CurrentWeaponTier, Offer.bSynergyWeapon));
					if (Offer.Effect.IsEmpty() && Weapon->Tiers.IsValidIndex(Offer.Tier))
					{
						Card.Effect = FText::FromString(WS2HudStyle::WeaponOfferEffect(*Weapon, Offer.Tier, Offer.CurrentWeaponTier));
					}
				}
			}
			else if (Offer.Kind == TEXT("item"))
			{
				Card.Kind = FText::FromString(TEXT("GEGENSTAND"));
				if (const WS2::FItemDef* Item = Db.FindItem(Offer.Id))
				{
					Card.Rank = Item->Rarity;
					Card.Portrait = ShopItemPortrait(FName(*Item->Id));
					Card.Kind = FText::FromString(WS2HudStyle::ShopRarityName(Card.Rank));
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
				Card.Portrait = StatPortrait(FName(*Offer.Id));
				if (State->bLevelUp)
				{
					const WS2HudStyle::FLevelOfferGuide Guide = WS2HudStyle::EvaluateLevelOffer(
						Offer.Id, Offer.PriorPicks, State->FusionRecipes, State->ShopWeaponSlots);
					Card.BuildTag = FText::FromString(Guide.Tag);
					Card.bWeak = Guide.bWeak;
				}
			}
			if (State->bWeaponFusionEnabled)
			{
				const WS2HudStyle::FWS2OfferFusionInfo Fusion = WS2HudStyle::DescribeOfferFusion(
					Offer.Id, Offer.Tier, State->ShopWeaponSlots, State->bWeaponFusionEnabled, FusionGoalId);
				Card.FusionTag = FText::FromString(Fusion.Tag);
				Card.FusionPreview = FText::FromString(Fusion.Preview);
				Card.FusionMissing = FText::FromString(Fusion.Missing);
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
		return FText::FromString(Card->bAlreadyEquipped ? TEXT("Ausgerüstet") : TEXT("Nicht verfügbar"));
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

TSharedRef<SWidget> SWS2Hud::ShopHeaderWidget()
{
	TSharedRef<SWidget> Title = SNew(SScaleBox).HAlign(HAlign_Left).VAlign(VAlign_Center)
		.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
		[
			SNew(STextBlock)
			.Text_Lambda([this] { return ShopTitleText(); })
			.Justification(bMobileLayout ? ETextJustify::Left : ETextJustify::Center)
			.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 33.f : 27.f); })
			.ColorAndOpacity(AccentColor)
		];
	TSharedRef<SWidget> Materials = SNew(STextBlock).Justification(ETextJustify::Right)
		.Text_Lambda([this]
		{
			if (!State.IsValid()) return FText::GetEmpty();
			return FText::FromString(State->bPersonalMaterials
				? FString::Printf(TEXT("Dein Material  %d"), State->Materials)
				: FString::Printf(TEXT("%d Material"), State->Materials));
		})
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 24.f : 21.f); })
		.ColorAndOpacity(ValueColor);
	if (bMobileLayout)
	{
		// One header row keeps the shop cards tall enough to read on a phone.
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				Title
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)
			[
				Materials
			];
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Title ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Materials ];
}

/**
 * Data-driven comparison rows of one shop card. The child list is rebuilt when
 * the card's rows or kinds change, so an item with any number of changed values
 * shows every line; cards with up to four rows keep the old spacing.
 */
class SWS2ShopCompareBox final : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWS2ShopCompareBox) {}
		SLATE_ARGUMENT(TFunction<void(const TArray<FText>*&, const TArray<int32>*&)>, GetRows)
		SLATE_ARGUMENT(TFunction<FSlateFontInfo()>, RowFont)
		SLATE_ARGUMENT(FLinearColor, ValueColor)
		SLATE_ARGUMENT(FLinearColor, ImprovementColor)
		SLATE_ARGUMENT(FLinearColor, DrawbackColor)
		SLATE_ARGUMENT(FLinearColor, NeutralColor)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		GetRows = InArgs._GetRows;
		RowFont = InArgs._RowFont;
		ValueColor = InArgs._ValueColor;
		ImprovementColor = InArgs._ImprovementColor;
		DrawbackColor = InArgs._DrawbackColor;
		NeutralColor = InArgs._NeutralColor;
		ChildSlot[ SAssignNew(Box, SVerticalBox) ];
		SyncRows();
	}

	/** Rebuilds the row widgets only when the card's compare rows changed. */
	void SyncRows()
	{
		if (!GetRows || !Box.IsValid()) return;
		const TArray<FText>* SourceText = nullptr;
		const TArray<int32>* SourceKinds = nullptr;
		GetRows(SourceText, SourceKinds);
		static const TArray<FText> NoText;
		static const TArray<int32> NoKinds;
		const TArray<FText>& Lines = SourceText ? *SourceText : NoText;
		const TArray<int32>& Kinds = SourceKinds ? *SourceKinds : NoKinds;
		bool bSame = CachedLines.Num() == Lines.Num() && CachedKinds == Kinds;
		if (bSame)
		{
			for (int32 Index = 0; Index < Lines.Num(); ++Index)
			{
				if (!CachedLines[Index].EqualTo(Lines[Index]))
				{
					bSame = false;
					break;
				}
			}
		}
		if (bSame) return;
		CachedLines = Lines;
		CachedKinds = Kinds;
		RowWidgets.Reset();
		Box->ClearChildren();
		for (int32 Row = 0; Row < CachedLines.Num(); ++Row)
		{
			const int32 Kind = CachedKinds.IsValidIndex(Row) ? CachedKinds[Row] : 0;
			const FLinearColor Color = Kind == 3 ? NeutralColor : (Kind == 2 ? DrawbackColor : (Kind == 1 ? ImprovementColor : ValueColor));
			TSharedPtr<STextBlock> RowText;
			// Each comparison row stays one line and shrinks only inside its row when
			// the text size grows. Wrapped rows would stack the cards to double height
			// at 135 % text on a 100 % HUD and push the whole shop below the readable width.
			Box->AddSlot().AutoHeight().Padding(0.f, Row == 0 ? 0.f : RowGap, 0.f, 0.f)
			[
				SNew(SScaleBox)
				.Stretch(EStretch::ScaleToFitX)
				.StretchDirection(EStretchDirection::DownOnly)
				[
					SAssignNew(RowText, STextBlock)
					.Text(CachedLines[Row])
					.Font_Lambda([this] { return RowFont ? RowFont() : FSlateFontInfo(); })
					.ColorAndOpacity(Color)
				]
			];
			RowWidgets.Add(MoveTemp(RowText));
		}
		Invalidate(EInvalidateWidgetReason::Layout);
	}

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
	{
		SyncRows();
	}

	/** One row gap between consecutive comparison lines. */
	static constexpr float RowGap = 1.f;

	/** The real row widgets built for the card, not a copy of the model data. */
	int32 GetRowCount() const { return RowWidgets.Num(); }
	int32 GetRowCountForTest() const { return GetRowCount(); }
	/** Height of all rows after VisibleRows, including their gaps. */
	float GetExtraHeightBeyondRows(int32 VisibleRows) const
	{
		float Extra = 0.f;
		for (int32 Row = VisibleRows; Row < RowWidgets.Num(); ++Row)
		{
			if (RowWidgets[Row].IsValid())
			{
				Extra += static_cast<float>(RowWidgets[Row]->GetDesiredSize().Y) + RowGap;
			}
		}
		return Extra;
	}
	TSharedPtr<STextBlock> GetRowWidgetForTest(int32 Row) const
	{
		return RowWidgets.IsValidIndex(Row) ? RowWidgets[Row] : nullptr;
	}
	FString GetLineForTest(int32 Row) const
	{
		return RowWidgets.IsValidIndex(Row) && RowWidgets[Row].IsValid() ? RowWidgets[Row]->GetText().ToString() : FString();
	}

private:
	TFunction<void(const TArray<FText>*&, const TArray<int32>*&)> GetRows;
	TFunction<FSlateFontInfo()> RowFont;
	FLinearColor ValueColor = FLinearColor::White;
	FLinearColor ImprovementColor = FLinearColor::White;
	FLinearColor DrawbackColor = FLinearColor::White;
	FLinearColor NeutralColor = FLinearColor::White;
	TSharedPtr<SVerticalBox> Box;
	TArray<TSharedPtr<STextBlock>> RowWidgets;
	TArray<FText> CachedLines;
	TArray<int32> CachedKinds;
};

FText SWS2Hud::ShopCardAccessibleText(int32 Index) const
{
	const FShopCard* Card = GetShopCard(Index);
	if (!Card)
	{
		return FText::GetEmpty();
	}
	FString Description = FString::Printf(TEXT("%s. %s. %s. %s"),
		*Card->Kind.ToString(), *Card->Title.ToString(), *Card->Effect.ToString(), *ShopPriceText(Index).ToString());
		if (!Card->BuildTag.IsEmpty())
	{
		Description += TEXT(". ") + Card->BuildTag.ToString();
	}
	else
	{
		for (const FText* FusionLine : { &Card->FusionTag, &Card->FusionPreview, &Card->FusionMissing })
		{
			if (!FusionLine->IsEmpty())
			{
				Description += TEXT(". ") + FusionLine->ToString();
			}
		}
	}
	// Every comparison row speaks, no matter how many the card carries.
	for (const FText& Compare : Card->CompareLines)
	{
		Description += TEXT(". ") + Compare.ToString();
	}
	const FText Shortage = ShopShortageText(Index);
	if (!Shortage.IsEmpty())
	{
		Description += TEXT(". ") + Shortage.ToString();
	}
	return FText::FromString(MoveTemp(Description));
}

TSharedRef<SWidget> SWS2Hud::ShopCompareWidget(int32 Index)
{
	ShopCompareBoxes.SetNum(FMath::Max(ShopCompareBoxes.Num(), Index + 1));
	const auto GetRows = [this, Index](const TArray<FText>*& Lines, const TArray<int32>*& Kinds)
	{
		const FShopCard* Card = GetShopCard(Index);
		Lines = Card ? &Card->CompareLines : nullptr;
		Kinds = Card ? &Card->CompareKinds : nullptr;
	};
	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
		.BorderBackgroundColor(ShopPanel)
		.Padding(FMargin(6.f, 3.f))
		.Visibility_Lambda([this, Index]
		{
			const FShopCard* Card = GetShopCard(Index);
			return Card && !Card->CompareLines.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		[
			SAssignNew(ShopCompareBoxes[Index], SWS2ShopCompareBox)
			.GetRows(GetRows)
			.RowFont([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 15.5f : 12.f, false); })
			.ValueColor(ValueColor)
			.ImprovementColor(RewardColor)
			.DrawbackColor(ShortageColor)
			.NeutralColor(LabelColor)
		];
}

TSharedRef<SWidget> SWS2Hud::ShopOfferCardMobile(int32 Index)
{
	ShopCardWidgets.SetNum(FMath::Max(ShopCardWidgets.Num(), Index + 1));
	ShopEffectTexts.SetNum(FMath::Max(ShopEffectTexts.Num(), Index + 1));
	ShopTitleTexts.SetNum(FMath::Max(ShopTitleTexts.Num(), Index + 1));
	ShopPriceTexts.SetNum(FMath::Max(ShopPriceTexts.Num(), Index + 1));
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const float PortraitSize = WS2InterfaceStyle::HudMetric(54.f);
	const auto CardWidth = [this]
	{
		const int32 Columns = State.IsValid() && State->bLevelUp ? 3 : ShopSlotCount;
		return (ResponsiveMobileShopWidth() - 2.f * ShopMobilePanelInset - (Columns - 1) * ShopCardGap) / Columns;
	};
	const auto TextWidth = [CardWidth]
	{
		return FMath::Max(80.f, CardWidth() - 2.f * ShopCardTextInset);
	};
	const auto HeaderTextWidth = [TextWidth, PortraitSize]
	{
		return FMath::Max(60.f, TextWidth() - PortraitSize - 10.f);
	};
	const TSharedRef<SWidget> CardContent = SNew(SVerticalBox)
		.Visibility(EVisibility::HitTestInvisible)
		.AccessibleParams(FAccessibleWidgetData(EAccessibleBehavior::NotAccessible, EAccessibleBehavior::NotAccessible, false))
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SBox).WidthOverride(PortraitSize).HeightOverride(PortraitSize)
				.Visibility_Lambda([this, Index]
				{
					const FShopCard* Card = GetShopCard(Index);
					return Card && Card->Portrait ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
				})
				[
					SNew(SBorder).BorderImage(White).BorderBackgroundColor(ShopTile).Padding(0.f)
					[
						SNew(SImage).Image_Lambda([this, Index]
						{
							const FShopCard* Card = GetShopCard(Index);
							return Card ? Card->Portrait : nullptr;
						})
					]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Top)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SScaleBox).HAlign(HAlign_Left).VAlign(VAlign_Top)
					.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
					[
						SNew(STextBlock)
						.Text_Lambda([this, Index] { const FShopCard* Card = GetShopCard(Index); return Card ? Card->Kind : FText::GetEmpty(); })
						.AutoWrapText(false)
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(17.f); })
						.ColorAndOpacity_Lambda([this, Index]
						{
							const FShopCard* Card = GetShopCard(Index);
							return FSlateColor(Card && Card->bWeak ? LabelColor : WS2HudStyle::ShopRankColor(Card ? Card->Rank : 0));
						})
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
				[
					SNew(SScaleBox).HAlign(HAlign_Left).VAlign(VAlign_Top)
					.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
					[
						SAssignNew(ShopTitleTexts[Index], STextBlock)
						.Text_Lambda([this, Index] { const FShopCard* Card = GetShopCard(Index); return Card ? Card->Title : FText::GetEmpty(); })
						.Font_Lambda([this, Index, HeaderTextWidth]
						{
							const float BaseSize = 23.f;
							const FSlateFontInfo Font = WS2InterfaceStyle::HudFont(BaseSize);
							const FShopCard* Card = GetShopCard(Index);
							const FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer();
							if (!Card || !Renderer) return Font;
							TArray<FString> Words;
							Card->Title.ToString().ParseIntoArrayWS(Words);
							const TSharedRef<FSlateFontMeasure> Measure = Renderer->GetFontMeasureService();
							float Widest = 0.f;
							for (const FString& Word : Words)
							{
								Widest = FMath::Max(Widest, static_cast<float>(Measure->Measure(Word, Font).X));
							}
							const float Available = HeaderTextWidth() - 4.f;
							return Widest > Available ? WS2InterfaceStyle::HudFont(BaseSize * Available / Widest) : Font;
						})
						.ColorAndOpacity(ValueColor)
						// Long mobile titles shrink to one line instead of growing the card.
						.AutoWrapText(false)
						.WrapTextAt_Lambda([HeaderTextWidth] { return HeaderTextWidth(); })
						.WrappingPolicy(ETextWrappingPolicy::DefaultWrapping)
					]
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, 1.f)
		[
			SNew(SBox).MinDesiredHeight(24.f).VAlign(VAlign_Top)
			[
				SAssignNew(ShopEffectTexts[Index], STextBlock)
				.AutoWrapText(true)
				.Text_Lambda([this, Index]
				{
					const FShopCard* Card = GetShopCard(Index);
					return Card ? Card->Effect : FText::GetEmpty();
				})
				.Font_Lambda([this, Index]
				{
					const FShopCard* Card = GetShopCard(Index);
					const int32 EffectChars = Card ? Card->Effect.ToString().Len() : 0;
					return WS2InterfaceStyle::HudFont(EffectChars > 110 ? 14.f : (EffectChars > 80 ? 15.f : 16.f), false);
				})
				.ColorAndOpacity(ValueColor)
				.WrapTextAt_Lambda([TextWidth] { return FMath::Max(80.f, TextWidth() - 8.f); })
									.WrappingPolicy(ETextWrappingPolicy::DefaultWrapping)
				]
			]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 3.f)
		[
			ShopCompareWidget(Index)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
		[
			FusionOfferTagWidget(Index, 20.f, 17.f, [TextWidth] { return TextWidth(); })
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNullWidget::NullWidget
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(White)
			.BorderBackgroundColor(ShopPanel)
			.Padding(FMargin(8.f, 1.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(SScaleBox).HAlign(HAlign_Left).VAlign(VAlign_Center)
					.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
					[
						SAssignNew(ShopPriceTexts[Index], STextBlock)
						.Text_Lambda([this, Index] { return ShopPriceText(Index); })
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(23.f); })
						.ColorAndOpacity_Lambda([this, Index] { return ShopPriceColor(Index); })
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
				[
					SNew(STextBlock)
					.Text_Lambda([this, Index] { return ShopShortageText(Index); })
					.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(21.f); })
					.ColorAndOpacity(ShortageColor)
				]
			]
		];
	const TSharedRef<SWidget> Purchase = SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SAssignNew(ShopPurchaseButtons[Index], SWS2FocusButton)
			.IsEnabled_Lambda([this, Index]
			{
				const FShopCard* Card = GetShopCard(Index);
				return Card && Card->bAvailable && Card->Cost >= 0 && Card->Cost <= State->Materials && OnPickShop.IsBound();
			})
			.AccessibleText_Lambda([this, Index] { return ShopCardAccessibleText(Index); })
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.OnClicked_Lambda([this, Index] { OnPickShop.ExecuteIfBound(Index); return FReply::Handled(); })
		]
		+ SOverlay::Slot().Padding(FMargin(12.f, 2.f))
		[
			CardContent
		];
	return SAssignNew(ShopCardWidgets[Index], SVerticalBox)
		.Visibility_Lambda([this, Index] { return GetShopCard(Index) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
		+ SVerticalBox::Slot().FillHeight(1.f)[ Purchase ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, 0.f)
		[
			SAssignNew(ShopReservationButtons[Index], SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.ContentPadding(FMargin(8.f, 1.f))
			.ButtonColorAndOpacity_Lambda([this, Index]
			{
				const FShopCard* Card = GetShopCard(Index);
				return FSlateColor(Card && Card->bReserved ? FLinearColor(0.65f, 1.f, 0.96f) : FLinearColor::White);
			})
			.HAlign(HAlign_Center)
			.Visibility_Lambda([this, Index]
			{
				const FShopCard* Card = GetShopCard(Index);
				return Card && !State->bLevelUp && (Card->bAvailable || Card->bReserved)
					&& OnToggleShopReservation.IsBound() ? EVisibility::Visible : EVisibility::Collapsed;
			})
			.ToolTipText(FText::FromString(TEXT("Behält die Karte und ihren Preis bei neuen Angeboten und in der nächsten Kaufpause.")))
			.OnClicked_Lambda([this, Index] { OnToggleShopReservation.ExecuteIfBound(Index); return FReply::Handled(); })
			[
				SNew(STextBlock)
				.Text_Lambda([this, Index]
				{
					const FShopCard* Card = GetShopCard(Index);
					return FText::FromString(Card && Card->bReserved ? TEXT("Vormerkung lösen") : TEXT("Vormerken"));
				})
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(19.f); })
				.ColorAndOpacity(AccentColor)
			]
		];
}

TSharedRef<SWidget> SWS2Hud::ShopOfferCard(int32 Index)
{
	ShopCardWidgets.SetNum(FMath::Max(ShopCardWidgets.Num(), Index + 1));
	if (bMobileLayout)
	{
		return ShopOfferCardMobile(Index);
	}
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const float PortraitSize = WS2InterfaceStyle::HudMetric(bMobileLayout ? 86.f : 72.f);
	const auto TextWidth = [this]
	{
		const int32 Columns = State.IsValid() && State->bLevelUp ? 3 : ShopSlotCount;
		const float Inset = bMobileLayout ? ShopMobilePanelInset : ShopPanelInset;
		return ((bMobileLayout ? ResponsiveMobileShopWidth() : ShopDesktopWidth) - 2.f * Inset
			- (Columns - 1) * ShopCardGap) / Columns - 2.f * ShopCardTextInset;
	};
	// Wrap at word boundaries and fit individual long labels without shrinking the card.
	const auto FitShopLabel = [](TSharedRef<SWidget> Text) -> TSharedRef<SWidget>
	{
		return SNew(SScaleBox).HAlign(HAlign_Left).VAlign(VAlign_Top)
			.Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
			[ Text ];
	};
	// Keep the effect inside its two-line area so it never slides under the price bar.
	const auto ShortEffect = [](const FText& Effect)
	{
		FString Text = Effect.ToString().Replace(TEXT("\n"), TEXT(" · "));
		constexpr int32 MaxChars = 56;
		if (Text.Len() <= MaxChars) return FText::FromString(MoveTemp(Text));
		int32 Cut = MaxChars;
		while (Cut > 0 && !FChar::IsWhitespace(Text[Cut])) --Cut;
		if (Cut < 28) Cut = MaxChars;
		return FText::FromString(Text.Left(Cut).TrimEnd() + TEXT("…"));
	};
	const auto Purchase = SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SAssignNew(ShopPurchaseButtons[Index], SWS2FocusButton)
			.IsEnabled_Lambda([this, Index]
			{
				const FShopCard* Card = GetShopCard(Index);
				return Card && Card->bAvailable && Card->Cost >= 0 && Card->Cost <= State->Materials && OnPickShop.IsBound();
			})
			.AccessibleText_Lambda([this, Index] { return ShopCardAccessibleText(Index); })
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.OnClicked_Lambda([this, Index] { OnPickShop.ExecuteIfBound(Index); return FReply::Handled(); })
		]
		// Keep the labels readable when the button itself is disabled.
		+ SOverlay::Slot().Padding(FMargin(ShopCardTextInset, bMobileLayout ? 6.f : 8.f))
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
						if (bMobileLayout) return EVisibility::Collapsed;
						const FShopCard* Card = GetShopCard(Index);
						return Card && Card->bAvailable ? EVisibility::HitTestInvisible : EVisibility::Hidden;
					})
					.BorderBackgroundColor(ShopKey)
					.Padding(FMargin(7.f, 2.f))
					[
						SNew(STextBlock)
						.Text(FText::AsNumber(Index + 1))
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 23.f : 15.f); })
						.ColorAndOpacity(AccentColor)
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(7.f, 0.f, 0.f, 0.f)
				[
					SNew(STextBlock)
					.Text_Lambda([this, Index] { const FShopCard* Card = GetShopCard(Index); return Card ? Card->Kind : FText::GetEmpty(); })
					.Font_Lambda([this, Index, TextWidth]
					{
						const float BaseSize = bMobileLayout ? 20.f : 14.f;
						const FSlateFontInfo Font = WS2InterfaceStyle::HudFont(BaseSize);
						const FShopCard* Card = GetShopCard(Index);
						const FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer();
						if (!Card || !Renderer) return Font;
						const float TextW = static_cast<float>(Renderer->GetFontMeasureService()->Measure(Card->Kind.ToString(), Font).X);
						const float Available = FMath::Max(40.f, TextWidth() - (bMobileLayout ? 48.f : 34.f));
						return TextW > Available ? WS2InterfaceStyle::HudFont(BaseSize * Available / TextW) : Font;
					})
					.ColorAndOpacity_Lambda([this, Index]
					{
						const FShopCard* Card = GetShopCard(Index);
						return FSlateColor(Card && Card->bWeak ? LabelColor : WS2HudStyle::ShopRankColor(Card ? Card->Rank : 0));
					})
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 4.f : 6.f, 0.f, 0.f)
			[
				SNew(SBox).HeightOverride(PortraitSize)
				.Visibility_Lambda([this, Index]
				{
					const FShopCard* Card = GetShopCard(Index);
					return Card && Card->Portrait ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
				})
				[
					SNew(SBorder).BorderImage(White).BorderBackgroundColor(ShopTile)
					.HAlign(HAlign_Center).VAlign(VAlign_Fill).Padding(0.f)
					[
						SNew(SBox).WidthOverride(PortraitSize)
						[
							SNew(SImage).Image_Lambda([this, Index]
							{
								const FShopCard* Card = GetShopCard(Index);
								return Card ? Card->Portrait : nullptr;
							})
						]
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, bMobileLayout ? 4.f : 6.f, 0.f, 0.f)
			[
				FitShopLabel(
					SNew(STextBlock)
					.Text_Lambda([this, Index] { const FShopCard* Card = GetShopCard(Index); return Card ? Card->Title : FText::GetEmpty(); })
					.Font_Lambda([this, Index, TextWidth]
					{
						const float BaseSize = 	bMobileLayout ? 29.f : 20.f;
						const FSlateFontInfo Font = WS2InterfaceStyle::HudFont(BaseSize);
						const FShopCard* Card = GetShopCard(Index);
						const FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer();
						if (!Card || !Renderer) return Font;
						TArray<FString> Words;
						Card->Title.ToString().ParseIntoArrayWS(Words);
						const TSharedRef<FSlateFontMeasure> Measure = Renderer->GetFontMeasureService();
						float Widest = 0.f;
						for (const FString& Word : Words)
						{
							Widest = FMath::Max(Widest, static_cast<float>(Measure->Measure(Word, Font).X));
						}
						const float Available = TextWidth() - 6.f;
						return Widest > Available ? WS2InterfaceStyle::HudFont(BaseSize * Available / Widest) : Font;
					})
					.ColorAndOpacity(ValueColor)
					.WrapTextAt_Lambda(TextWidth)
					.WrappingPolicy(ETextWrappingPolicy::DefaultWrapping))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, bMobileLayout ? 6.f : 10.f)
			[
				SNew(SBox).MinDesiredHeight(bMobileLayout ? 32.f : 40.f).VAlign(VAlign_Top)
				[
					SNew(STextBlock)
					.AutoWrapText(true)
					.Text_Lambda([this, Index, ShortEffect]
					{
						const FShopCard* Card = GetShopCard(Index);
						if (!Card) return FText::GetEmpty();
						return Card->bShowFullEffect ? Card->Effect : ShortEffect(Card->Effect);
					})
					.Font_Lambda([this, Index]
					{
						const FShopCard* Card = GetShopCard(Index);
						const bool bFullEffect = Card && Card->bShowFullEffect;
						if (!bFullEffect) return WS2InterfaceStyle::HudFont(bMobileLayout ? 23.f : 16.f, false);
						const int32 EffectChars = Card->Effect.ToString().Len();
						const float Size = bMobileLayout ? (EffectChars > 100 ? 18.f : 20.f) : (EffectChars > 100 ? 12.f : 13.f);
						return WS2InterfaceStyle::HudFont(Size, false);
					})
					.ColorAndOpacity(ValueColor)
					.WrapTextAt_Lambda([TextWidth] { return FMath::Max(80.f, TextWidth() - 12.f); })
					.WrappingPolicy(ETextWrappingPolicy::DefaultWrapping)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 6.f)
			[
				ShopCompareWidget(Index)
			]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
			[
				FusionOfferTagWidget(Index, bMobileLayout ? 20.f : 13.f, bMobileLayout ? 17.f : 11.5f,
					[TextWidth] { return TextWidth(); })
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNullWidget::NullWidget
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder)
				.BorderImage(White)
				.BorderBackgroundColor(ShopPanel)
				.Padding(FMargin(10.f, 5.f))
				[
					FitShopLabel(
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([this, Index] { return ShopPriceText(Index); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 28.f : 19.f); })
							.ColorAndOpacity_Lambda([this, Index] { return ShopPriceColor(Index); })
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Text_Lambda([this, Index] { return ShopShortageText(Index); })
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 24.f : 16.f); })
							.ColorAndOpacity(ShortageColor)
						])
				]
			]
		];
	return SAssignNew(ShopCardWidgets[Index], SVerticalBox)
		.Visibility_Lambda([this, Index] { return GetShopCard(Index) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
		+ SVerticalBox::Slot().FillHeight(1.f)[ Purchase ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
		[
			SAssignNew(ShopReservationButtons[Index], SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.ContentPadding(bMobileLayout ? FMargin(9.f, 10.f) : FMargin(7.f, 5.f))
			.ButtonColorAndOpacity_Lambda([this, Index]
			{
				const FShopCard* Card = GetShopCard(Index);
				return FSlateColor(Card && Card->bReserved ? FLinearColor(0.65f, 1.f, 0.96f) : FLinearColor::White);
			})
			.HAlign(HAlign_Center)
			.Visibility_Lambda([this, Index]
			{
				const FShopCard* Card = GetShopCard(Index);
				return Card && !State->bLevelUp && (Card->bAvailable || Card->bReserved)
					&& OnToggleShopReservation.IsBound() ? EVisibility::Visible : EVisibility::Collapsed;
			})
			.ToolTipText(FText::FromString(TEXT("Behält die Karte und ihren Preis bei neuen Angeboten und in der nächsten Kaufpause.")))
			.OnClicked_Lambda([this, Index] { OnToggleShopReservation.ExecuteIfBound(Index); return FReply::Handled(); })
			[
				SNew(STextBlock)
				.Text_Lambda([this, Index]
				{
					const FShopCard* Card = GetShopCard(Index);
					return FText::FromString(Card && Card->bReserved ? TEXT("Vormerkung lösen") : TEXT("Vormerken"));
				})
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 24.f : 16.f); })
				.ColorAndOpacity(AccentColor)
			]
		];
}

TSharedRef<SWidget> SWS2Hud::ShopRecipesControl()
{
	return SAssignNew(ShopRecipesButton, SWS2FocusButton)
		.ButtonStyle(&WS2InterfaceStyle::Button())
		.ContentPadding(bMobileLayout ? FMargin(12.f, 6.f) : FMargin(10.f, 7.f))
		.Visibility_Lambda([this] { return State.IsValid() && State->bWeaponFusionEnabled && IsShopInventoryOpen()
			&& (!bMobileLayout || bFusionSelection) ? EVisibility::Visible : EVisibility::Collapsed; })
		.AccessibleText_Lambda([this] { return FText::FromString(bShowFusionRecipes ? TEXT("Rezepte schließen") : TEXT("Rezepte")); })
		.OnClicked_Lambda([this] { bShowFusionRecipes = !bShowFusionRecipes; return FReply::Handled(); })
		[
			SNew(STextBlock)
			.Text_Lambda([this] { return FText::FromString(bShowFusionRecipes ? TEXT("Rezepte schließen") : TEXT("Rezepte")); })
			.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 22.f : 16.f); })
			.ColorAndOpacity(AccentColor)
		];
}

TSharedRef<SWidget> SWS2Hud::ShopFuseControl()
{
	return SAssignNew(ShopFuseButton, SWS2FocusButton)
		.ButtonStyle(&WS2InterfaceStyle::Button())
		.ContentPadding(bMobileLayout ? FMargin(12.f, 6.f) : FMargin(12.f, 9.f))
		.Visibility_Lambda([this] { return IsShopInventoryOpen() && State->bWeaponFusionEnabled && OnFuseShopWeapons.IsBound()
			? EVisibility::Visible : EVisibility::Collapsed; })
		.AccessibleText_Lambda([this]
		{
			return FText::FromString(!bFusionSelection ? TEXT("Waffen fusionieren")
				: PendingFusionTarget != INDEX_NONE && PendingFusionSource != INDEX_NONE && State.IsValid()
					&& PendingFusionRevision == State->ShopRevision ? TEXT("Fusion bestätigen") : TEXT("Fusion abbrechen"));
		})
		.OnClicked_Lambda([this]
		{
			if (!State.IsValid()) return FReply::Handled();
			const bool bConfirm = bFusionSelection && PendingFusionRevision == State->ShopRevision
				&& PendingFusionTarget != INDEX_NONE && PendingFusionSource != INDEX_NONE;
			if (bConfirm)
			{
				const int32 Target = PendingFusionTarget, Source = PendingFusionSource;
				bFusionSelection = false;
				PendingFusionTarget = PendingFusionSource = PendingFusionRevision = INDEX_NONE;
				OnFuseShopWeapons.ExecuteIfBound(Target, Source);
			}
			else if (bFusionSelection)
			{
				bFusionSelection = false;
				PendingFusionTarget = PendingFusionSource = PendingFusionRevision = INDEX_NONE;
			}
			else
			{
				bFusionSelection = true;
				MobileRecipePage = 0;
				PendingFusionTarget = PendingFusionSource = INDEX_NONE;
				PendingFusionRevision = State->ShopRevision;
				PendingRecycleSlot = PendingRecycleRevision = INDEX_NONE;
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text_Lambda([this]
			{
				return FText::FromString(!bFusionSelection ? TEXT("Waffen fusionieren")
					: PendingFusionTarget != INDEX_NONE && PendingFusionSource != INDEX_NONE && State.IsValid()
						&& PendingFusionRevision == State->ShopRevision ? TEXT("Fusion bestätigen") : TEXT("Fusion abbrechen"));
			})
			.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 22.f : 16.f); })
			.ColorAndOpacity(AccentColor)
		];
}

#if !UE_BUILD_SHIPPING
void SWS2Hud::GetMobileProofSectionWidgets(TArray<TPair<FString, TSharedPtr<SWidget>>>& Out) const
{
	const auto Add = [&Out](const TCHAR* Name, const TSharedPtr<SWidget>& Widget)
	{
		if (Widget.IsValid()) Out.Emplace(FString(Name), Widget);
	};
	Add(TEXT("shop"), ShopPanelWidget);
	Add(TEXT("header"), LayoutShopHeader);
	Add(TEXT("preview"), LayoutShopPreview);
	Add(TEXT("cards"), LayoutShopCardsRow);
	Add(TEXT("inventory"), LayoutShopInventory);
	Add(TEXT("fusionInfo"), LayoutShopFusionInfoRow);
	Add(TEXT("recipes"), LayoutShopRecipePanel);
	Add(TEXT("slots"), LayoutShopSlotsRow);
	Add(TEXT("footer"), LayoutShopFooter);
}

void SWS2Hud::GetMobileProofTopCardWidgets(TArray<TPair<FString, TSharedPtr<SWidget>>>& Out) const
{
	const auto Add = [&Out](const TCHAR* Name, const TSharedPtr<SWidget>& Widget)
	{
		if (Widget.IsValid()) Out.Emplace(FString(Name), Widget);
	};
	Add(TEXT("left"), LayoutCard);
	Add(TEXT("wave"), LayoutWaveCard);
	Add(TEXT("preview"), LayoutPreviewCard);
	Add(TEXT("stats"), LayoutStatCard);
}

void SWS2Hud::GetMobileProofCardWidgets(TArray<TSharedPtr<SWidget>>& Out) const
{
	Out.Reset();
	for (const TSharedPtr<SWidget>& Widget : ShopCardWidgets)
	{
		if (Widget.IsValid()) Out.Add(Widget);
	}
}

void SWS2Hud::GetMobileProofEffectTexts(TArray<TSharedPtr<STextBlock>>& Out) const
{
	Out.Reset();
	for (const TSharedPtr<STextBlock>& Text : ShopEffectTexts)
	{
		if (Text.IsValid()) Out.Add(Text);
	}
}

void SWS2Hud::GetMobileProofTitleTexts(TArray<TSharedPtr<STextBlock>>& Out) const
{
	Out.Reset();
	for (const TSharedPtr<STextBlock>& Text : ShopTitleTexts)
	{
		if (Text.IsValid()) Out.Add(Text);
	}
}

void SWS2Hud::GetMobileProofPriceTexts(TArray<TSharedPtr<STextBlock>>& Out) const
{
	Out.Reset();
	for (const TSharedPtr<STextBlock>& Text : ShopPriceTexts)
	{
		if (Text.IsValid()) Out.Add(Text);
	}
}

void SWS2Hud::GetMobileProofRecipeTexts(TArray<TPair<FString, TSharedPtr<STextBlock>>>& Out) const
{
	Out.Reset();
	if (ShopRecipeFormulaText.IsValid()) Out.Emplace(TEXT("recipe_formula"), ShopRecipeFormulaText);
	if (ShopRecipeDescriptionText.IsValid()) Out.Emplace(TEXT("recipe_description"), ShopRecipeDescriptionText);
	if (ShopRecipePageText.IsValid()) Out.Emplace(TEXT("recipe_page"), ShopRecipePageText);
}
#endif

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

TSharedRef<SWidget> SWS2Hud::FusionRecipePanel()
{
	if (bMobileLayout)
	{
		// One complete recipe row per page keeps formula and effect text fully
		// readable without clipping a neighbor row. Swipe or use the arrows.
		TSharedRef<SWidget> Row = FusionRecipeRowMobile();
		TSharedRef<SWidget> Panel = SNew(SVerticalBox)
			.Visibility_Lambda([this]
			{
				return State.IsValid() && State->bWeaponFusionEnabled && IsShopInventoryOpen() && bShowFusionRecipes && bFusionSelection
					? EVisibility::Visible : EVisibility::Collapsed;
			})
			+ SVerticalBox::Slot().AutoHeight().Padding(5.f, 0.f, 5.f, 0.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this] { return FusionCollectionText(); })
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(14.f, false); })
				.ColorAndOpacity(RewardColor)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(5.f, 0.f, 5.f, 1.f)
			[
				SNew(SWS2RecipeSwipePanel)
				.OnSwipeLeft_Lambda([this] { StepMobileRecipePage(1); })
				.OnSwipeRight_Lambda([this] { StepMobileRecipePage(-1); })
				[
					Row
				]
			];
		LayoutShopRecipePanel = Panel;
		return Panel;
	}
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 Index = 0; Index < 8; ++Index)
	{
		Rows->AddSlot().AutoHeight()[ FusionRecipeRow(Index) ];
	}
	TSharedRef<SWidget> Panel = SNew(SVerticalBox)
		.Visibility_Lambda([this]
		{
			return State.IsValid() && State->bWeaponFusionEnabled && IsShopInventoryOpen() && bShowFusionRecipes
				? EVisibility::Visible : EVisibility::Collapsed;
		})
		+ SVerticalBox::Slot().AutoHeight().Padding(5.f, 0.f, 5.f, 2.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("REZEPTE · Basis zuerst, dann Zutaten")))
			.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(15.f); })
			.ColorAndOpacity(LabelColor)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(5.f, 0.f, 5.f, 4.f)
		[
			SNew(STextBlock)
			.Text_Lambda([this] { return FusionCollectionText(); })
			.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(14.f, false); })
			.ColorAndOpacity(RewardColor)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).MaxDesiredHeight(170.f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()[ Rows ]
			]
		];
	LayoutShopRecipePanel = Panel;
	return Panel;
}

TSharedRef<SWidget> SWS2Hud::FusionRecipeRow(int32 Index)
{
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	return SNew(SBorder)
		.BorderImage(White)
		.BorderBackgroundColor(ShopPanel)
		.Padding(FMargin(8.f, 6.f))
		.Visibility_Lambda([this, Index]
		{
			return State.IsValid() && State->FusionRecipes.IsValidIndex(Index)
				? EVisibility::Visible : EVisibility::Collapsed;
		})
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).AutoWrapText(true)
					.Text_Lambda([this, Index]
					{
						if (!State.IsValid() || !State->FusionRecipes.IsValidIndex(Index)) return FText::GetEmpty();
						const FWS2FusionRecipeView& Recipe = State->FusionRecipes[Index];
						return FText::FromString(FString::Printf(TEXT("%s  ·  %s  %d/%d%s"),
							*Recipe.Name, *Recipe.Status, Recipe.Progress, Recipe.Total,
							WS2HudStyle::IsFusionRecipeDiscovered(Recipe, State->DiscoveredFusions) ? TEXT("  ·  ENTDECKT") : TEXT("")));
					})
					.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 24.f : 16.f); })
					.ColorAndOpacity_Lambda([this, Index]
					{
						if (!State.IsValid() || !State->FusionRecipes.IsValidIndex(Index)) return FSlateColor(ValueColor);
						const FWS2FusionRecipeView& Recipe = State->FusionRecipes[Index];
						if (Recipe.bReady || Recipe.bActive) return FSlateColor(RewardColor);
						if (Recipe.bNearlyReady) return FSlateColor(FLinearColor(1.f, 0.78f, 0.35f, 1.f));
						return FSlateColor(ValueColor);
					})
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
				[
					SNew(STextBlock).AutoWrapText(true)
					.Text_Lambda([this, Index]
					{
						return State.IsValid() && State->FusionRecipes.IsValidIndex(Index)
							? FText::FromString(State->FusionRecipes[Index].Formula) : FText::GetEmpty();
					})
					.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 22.f : 14.f, false); })
					.ColorAndOpacity(AccentColor)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
				[
					SNew(STextBlock).AutoWrapText(true)
					.Text_Lambda([this, Index]
					{
						return State.IsValid() && State->FusionRecipes.IsValidIndex(Index)
							? FText::FromString(State->FusionRecipes[Index].Description) : FText::GetEmpty();
					})
					.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 22.f : 14.f, false); })
					.ColorAndOpacity(LabelColor)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
				[
					SNew(STextBlock).AutoWrapText(true)
					.Visibility_Lambda([this, Index]
					{
						return State.IsValid() && State->FusionRecipes.IsValidIndex(Index)
							&& !State->FusionRecipes[Index].PreviewGains.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
					})
					.Text_Lambda([this, Index]
					{
						return State.IsValid() && State->FusionRecipes.IsValidIndex(Index)
							? FText::FromString(FString(TEXT("Danach: ")) + State->FusionRecipes[Index].PreviewGains) : FText::GetEmpty();
					})
					.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 13.f, false); })
					.ColorAndOpacity(RewardColor)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).AutoWrapText(true)
					.Visibility_Lambda([this, Index]
					{
						return State.IsValid() && State->FusionRecipes.IsValidIndex(Index)
							&& !State->FusionRecipes[Index].Missing.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
					})
					.Text_Lambda([this, Index]
					{
						if (!State.IsValid() || !State->FusionRecipes.IsValidIndex(Index)) return FText::GetEmpty();
						const FWS2FusionRecipeView& Recipe = State->FusionRecipes[Index];
						return FText::FromString((Recipe.bNearlyReady && !Recipe.bReady ? TEXT("Fehlt nur noch: ") : TEXT("Fehlt: ")) + Recipe.Missing);
					})
					.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 20.f : 13.f, false); })
					.ColorAndOpacity_Lambda([this, Index]
					{
						return State.IsValid() && State->FusionRecipes.IsValidIndex(Index) && State->FusionRecipes[Index].bNearlyReady
							? FSlateColor(FLinearColor(1.f, 0.78f, 0.35f, 1.f)) : FSlateColor(ShortageColor);
					})
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(220.f)
				[
					SAssignNew(ShopFusionGoalButtons[Index], SWS2FocusButton)
					.ButtonStyle(&WS2InterfaceStyle::Button())
					.ContentPadding(bMobileLayout ? FMargin(8.f, 6.f) : FMargin(7.f, 4.f))
					.AccessibleText_Lambda([this, Index]
					{
						const bool bPinned = State.IsValid() && State->FusionRecipes.IsValidIndex(Index)
							&& FusionGoalId == State->FusionRecipes[Index].Id;
						return FText::FromString(bPinned ? TEXT("ZIEL LÖSEN") : TEXT("ZIEL"));
					})
					.OnClicked_Lambda([this, Index]
					{
						if (!State.IsValid() || !State->FusionRecipes.IsValidIndex(Index)) return FReply::Handled();
						const FString Id = State->FusionRecipes[Index].Id;
						FusionGoalId = FusionGoalId == Id ? FString() : Id;
						return FReply::Handled();
					})
					[
						SNew(STextBlock)
						.Text_Lambda([this, Index]
						{
							const bool bPinned = State.IsValid() && State->FusionRecipes.IsValidIndex(Index)
								&& FusionGoalId == State->FusionRecipes[Index].Id;
							return FText::FromString(bPinned ? TEXT("ZIEL LÖSEN") : TEXT("ZIEL"));
						})
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(	bMobileLayout ? 14.f : 12.f); })
						.ColorAndOpacity(AccentColor)
					]
				]
			]
		];
}

int32 SWS2Hud::ClampMobileRecipePage() const
{
	const int32 Count = GetMobileRecipeCount();
	return Count > 0 ? FMath::Clamp(MobileRecipePage, 0, Count - 1) : 0;
}

int32 SWS2Hud::GetMobileRecipeCount() const
{
	return State.IsValid() ? FMath::Min(State->FusionRecipes.Num(), 8) : 0;
}

#if !UE_BUILD_SHIPPING
FString SWS2Hud::GetMobileRecipeNameForPage(int32 Page) const
{
	if (!State.IsValid() || Page < 0) return FString();
	const int32 Index = MobileRecipeSlotIndex(Page);
	return State->FusionRecipes.IsValidIndex(Index) ? State->FusionRecipes[Index].Name : FString();
}
#endif

void SWS2Hud::StepMobileRecipePage(int32 Delta)
{
	const int32 Count = GetMobileRecipeCount();
	if (Count <= 0)
	{
		MobileRecipePage = 0;
		return;
	}
	MobileRecipePage = FMath::Clamp(ClampMobileRecipePage() + Delta, 0, Count - 1);
}

int32 SWS2Hud::MobileRecipeSlotIndex(int32 DisplaySlot) const
{
	if (!State.IsValid() || DisplaySlot < 0) return INDEX_NONE;
	const int32 Count = FMath::Min(State->FusionRecipes.Num(), 8);
	TArray<int32> Order;
	Order.Reserve(Count);
	for (int32 Pass = 0; Pass < 4; ++Pass)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (Order.Contains(Index)) continue;
			const FWS2FusionRecipeView& Recipe = State->FusionRecipes[Index];
			const bool bMatch = Pass == 0 ? (Recipe.bActive || Recipe.bReady)
				: Pass == 1 ? Recipe.bNearlyReady
				: Pass == 2 ? Recipe.Progress > 0 : true;
			if (bMatch) Order.Add(Index);
		}
	}
	return Order.IsValidIndex(DisplaySlot) ? Order[DisplaySlot] : INDEX_NONE;
}

TSharedRef<SWidget> SWS2Hud::FusionRecipeRowMobile()
{
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const auto RecipeAt = [this]() -> const FWS2FusionRecipeView*
	{
		const int32 Index = MobileRecipeSlotIndex(ClampMobileRecipePage());
		return State.IsValid() && State->FusionRecipes.IsValidIndex(Index) ? &State->FusionRecipes[Index] : nullptr;
	};
	const auto GoalLabel = [this, RecipeAt]()
	{
		const FWS2FusionRecipeView* Recipe = RecipeAt();
		const bool bPinned = Recipe && FusionGoalId == Recipe->Id;
		return FText::FromString(bPinned ? TEXT("ZIEL LÖSEN") : TEXT("ZIEL"));
	};
	const auto GainsWrapWidth = [this]
	{
		return WS2HudStyle::MobileRecipeGainsWrapWidth(ResponsiveMobileShopWidth());
	};
	return SNew(SBorder)
		.BorderImage(White)
		.BorderBackgroundColor(ShopPanel)
		.Padding(FMargin(8.f, 1.f))
		.Visibility_Lambda([this]
		{
			return State.IsValid() && State->bWeaponFusionEnabled && IsShopInventoryOpen() && bFusionSelection
				&& GetMobileRecipeCount() > 0 ? EVisibility::Visible : EVisibility::Collapsed;
		})
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SAssignNew(ShopFusionPrevButton, SWS2FocusButton)
					.ButtonStyle(&WS2InterfaceStyle::Button())
					.ContentPadding(FMargin(10.f, 1.f))
					.AccessibleText(FText::FromString(TEXT("Vorheriges Rezept")))
					.IsEnabled_Lambda([this] { return ClampMobileRecipePage() > 0; })
					.OnClicked_Lambda([this] { StepMobileRecipePage(-1); return FReply::Handled(); })
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("‹")))
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(16.f); })
						.ColorAndOpacity(AccentColor)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
				[
					SAssignNew(ShopRecipePageText, STextBlock)
					.Text_Lambda([this]
					{
						return FText::FromString(FString::Printf(TEXT("%d/%d"), ClampMobileRecipePage() + 1, FMath::Max(1, GetMobileRecipeCount())));
					})
					.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(14.f, false); })
					.ColorAndOpacity(LabelColor)
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(10.f, 0.f, 10.f, 0.f)
				[
					// The formula and its effect share one line when they fit and wrap
					// as whole blocks at 135 % text or on narrow phones. No ScaleBox
					// clipping: every word stays inside the row and the arrows stay put.
					SNew(SWrapBox).HAlign(HAlign_Left).UseAllottedSize(true)
					+ SWrapBox::Slot().VAlign(VAlign_Center)
					[
						SAssignNew(ShopRecipeFormulaText, STextBlock).AutoWrapText(false)
						.Text_Lambda([RecipeAt]
						{
							const FWS2FusionRecipeView* Recipe = RecipeAt();
							return Recipe ? FText::FromString(WS2HudStyle::MobileFusionRecipeLine(*Recipe)) : FText::GetEmpty();
						})
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(14.f, false); })
						.ColorAndOpacity_Lambda([RecipeAt]
						{
							const FWS2FusionRecipeView* Recipe = RecipeAt();
							if (Recipe && (Recipe->bReady || Recipe->bActive)) return RewardColor;
							if (Recipe && Recipe->bNearlyReady) return FLinearColor(1.f, 0.78f, 0.35f, 1.f);
							return ValueColor;
						})
					]
					+ SWrapBox::Slot().VAlign(VAlign_Center)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("  —  ")))
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(13.f, false); })
							.ColorAndOpacity(LabelColor)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SAssignNew(ShopRecipeDescriptionText, STextBlock).AutoWrapText(false)
							.Text_Lambda([RecipeAt]
							{
								const FWS2FusionRecipeView* Recipe = RecipeAt();
								return FText::FromString(Recipe ? Recipe->Description : FString());
							})
							.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(13.f, false); })
							.ColorAndOpacity(LabelColor)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(SSpacer).Size(FVector2D(8.f, 1.f))
						]
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SAssignNew(ShopFusionNextButton, SWS2FocusButton)
					.ButtonStyle(&WS2InterfaceStyle::Button())
					.ContentPadding(FMargin(10.f, 1.f))
					.AccessibleText(FText::FromString(TEXT("Nächstes Rezept")))
					.IsEnabled_Lambda([this] { return ClampMobileRecipePage() + 1 < GetMobileRecipeCount(); })
					.OnClicked_Lambda([this] { StepMobileRecipePage(1); return FReply::Handled(); })
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("›")))
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(16.f); })
						.ColorAndOpacity(AccentColor)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
				[
					SAssignNew(ShopFusionGoalButtons[0], SWS2FocusButton)
					.ButtonStyle(&WS2InterfaceStyle::Button())
					.ContentPadding(FMargin(8.f, 3.f))
					.AccessibleText_Lambda(GoalLabel)
					.OnClicked_Lambda([this, RecipeAt]
					{
						const FWS2FusionRecipeView* Recipe = RecipeAt();
						if (!Recipe) return FReply::Handled();
						FusionGoalId = FusionGoalId == Recipe->Id ? FString() : Recipe->Id;
						return FReply::Handled();
					})
					[
						SNew(STextBlock)
						.Text_Lambda(GoalLabel)
						.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(14.f); })
						.ColorAndOpacity(AccentColor)
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(10.f, 0.f, 10.f, 0.f)
			[
				// Own full-width wrapping row: on narrow phones the preview wraps at
				// its bound width instead of clipping at the row edge.
				SAssignNew(ShopRecipeGainsText, STextBlock).AutoWrapText(true)
				.WrapTextAt_Lambda(GainsWrapWidth)
				.Visibility_Lambda([RecipeAt]
				{
					const FWS2FusionRecipeView* Recipe = RecipeAt();
					return Recipe && !Recipe->PreviewGains.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
				})
				.Text_Lambda([RecipeAt]
				{
					const FWS2FusionRecipeView* Recipe = RecipeAt();
					return Recipe ? FText::FromString(FString(TEXT("Danach: ")) + Recipe->PreviewGains) : FText::GetEmpty();
				})
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(13.f, false); })
				.ColorAndOpacity(RewardColor)
			]
		];
}

FText SWS2Hud::FusionGoalText() const
{
	// Rebuild only when the selected goal recipe or its shown progress changes.
	const bool bHasState = State.IsValid();
	const FWS2FusionRecipeView* Found = nullptr;
	if (bHasState && !FusionGoalId.IsEmpty())
	{
		for (const FWS2FusionRecipeView& Recipe : State->FusionRecipes)
		{
			if (Recipe.Id != FusionGoalId) continue;
			Found = &Recipe;
			break;
		}
	}
	FFusionGoalKey& Memo = FusionGoalMemoKey;
	if (bFusionGoalMemoValid && Memo.bHasState == bHasState && Memo.bFound == (Found != nullptr)
		&& (!Found || (Memo.GoalId == FusionGoalId && Memo.Name == Found->Name
			&& Memo.Progress == Found->Progress && Memo.Total == Found->Total
			&& Memo.bReady == Found->bReady && Memo.bNearlyReady == Found->bNearlyReady
			&& Memo.Missing == Found->Missing)))
	{
		return FusionGoalMemoText;
	}
	bFusionGoalMemoValid = true;
	Memo.bHasState = bHasState;
	Memo.bFound = Found != nullptr;
	if (!Found)
	{
		FusionGoalMemoText = FText::GetEmpty();
		return FusionGoalMemoText;
	}
	Memo.GoalId = FusionGoalId;
	Memo.Name = Found->Name;
	Memo.Progress = Found->Progress;
	Memo.Total = Found->Total;
	Memo.bReady = Found->bReady;
	Memo.bNearlyReady = Found->bNearlyReady;
	Memo.Missing = Found->Missing;
	FString Text = FString::Printf(TEXT("FUSION-ZIEL: %s  %d/%d"), *Found->Name, Found->Progress, Found->Total);
	if (Found->bReady) Text += TEXT("  ·  BEREIT");
	else if (Found->bNearlyReady)
	{
		Text += TEXT("  ·  GLEICH SO WEIT");
		if (!Found->Missing.IsEmpty()) Text += TEXT("  ·  fehlt nur noch: ") + Found->Missing;
	}
	else if (!Found->Missing.IsEmpty()) Text += TEXT("  ·  fehlt: ") + Found->Missing;
	FusionGoalMemoText = FText::FromString(Text);
	return FusionGoalMemoText;
}

FText SWS2Hud::BossPhaseMarkText() const
{
	return State.IsValid() ? FText::FromString(WS2HudStyle::BossPhaseCaptionFor(*State)) : FText::GetEmpty();
}

FText SWS2Hud::FusionCollectionText() const
{
	if (!State.IsValid()) return FText::GetEmpty();
	return FText::FromString(WS2HudStyle::FusionCollectionSummary(State->FusionRecipes, State->DiscoveredFusions));
}

FText SWS2Hud::FusionPreviewText() const
{
	if (!State.IsValid() || !bFusionSelection || PendingFusionRevision != State->ShopRevision) return FText::GetEmpty();
	if (!State->ShopWeaponSlots.IsValidIndex(PendingFusionTarget) || !State->ShopWeaponSlots.IsValidIndex(PendingFusionSource))
	{
		return FText::FromString(TEXT("Wird: Basis wählen, dann Zutat"));
	}
	const FWS2ShopWeaponSlot& Target = State->ShopWeaponSlots[PendingFusionTarget];
	const FWS2ShopWeaponSlot& Source = State->ShopWeaponSlots[PendingFusionSource];
	TArray<FString> Donors = Target.DonorIds;
	Donors.Add(Source.WeaponId);
	Donors.Append(Source.DonorIds);
	// "Danach" comes from the same merge and tier build the shop fusion applies.
	TArray<WS2WeaponFusion::FSlot> Slots;
	for (const FWS2ShopWeaponSlot& SlotView : State->ShopWeaponSlots)
	{
		WS2WeaponFusion::FSlot& Slot = Slots.AddDefaulted_GetRef();
		Slot.Base.Id = SlotView.WeaponId;
		Slot.Base.Tier = SlotView.Tier != INDEX_NONE ? SlotView.Tier : 0;
		for (int32 DonorIndex = 0; DonorIndex < SlotView.DonorIds.Num(); ++DonorIndex)
		{
			FWS2FusionIngredient& Donor = Slot.Donors.AddDefaulted_GetRef();
			Donor.Id = SlotView.DonorIds[DonorIndex];
			Donor.Tier = SlotView.DonorTiers.IsValidIndex(DonorIndex) ? SlotView.DonorTiers[DonorIndex] : 0;
		}
	}
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const auto Allowed = [&Db](const FWS2FusionIngredient& Ingredient)
	{
		const WS2::FWeaponDef* Def = Db.FindWeapon(Ingredient.Id);
		return Def && Def->Tiers.IsValidIndex(Ingredient.Tier);
	};
	const FString Gains = WS2WeaponFusion::PreviewFusionGains(Slots, PendingFusionTarget, PendingFusionSource,
		State->bWeaponFusionEnabled, Allowed);
	const FString GainsSuffix = Gains.IsEmpty() ? FString() : FString::Printf(TEXT("  ·  Danach: %s"), *Gains);
	for (const FWS2FusionRecipeView& Recipe : State->FusionRecipes)
	{
		if (Recipe.BaseId != Target.WeaponId) continue;
		bool bAll = true;
		for (const FString& Required : Recipe.Requires)
		{
			if (!Donors.Contains(Required)) { bAll = false; break; }
		}
		if (bAll) return FText::FromString(FString::Printf(TEXT("Wird: %s · %s%s"), *Recipe.Name, *Recipe.Description, *GainsSuffix));
	}
	return FText::FromString(FString::Printf(TEXT("Wird: Experiment · %d Zutaten, keine Rezeptwirkung%s"), Donors.Num() + 1, *GainsSuffix));
}

TSharedRef<SWidget> SWS2Hud::FusionOfferTagWidget(int32 Index, float TagSize, float DetailSize, TFunction<float()> WrapWidth)
{
	ShopFusionTagTexts.SetNum(FMath::Max(ShopFusionTagTexts.Num(), Index + 1));
	ShopFusionPreviewTexts.SetNum(FMath::Max(ShopFusionPreviewTexts.Num(), Index + 1));
	ShopFusionMissingTexts.SetNum(FMath::Max(ShopFusionMissingTexts.Num(), Index + 1));
	const auto WrapAt = [WrapWidth]() { return FMath::Max(80.f, WrapWidth() - 6.f); };
	return SNew(SVerticalBox)
		.Visibility_Lambda([this, Index] { return FusionOfferTag(Index).IsEmpty()
			? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
		+ SVerticalBox::Slot().AutoHeight()
		[
			SAssignNew(ShopFusionTagTexts[Index], STextBlock)
			.AutoWrapText(true)
			.WrapTextAt_Lambda(WrapAt)
			.WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
			.Text_Lambda([this, Index] { return FusionOfferTag(Index); })
			.Font_Lambda([this, TagSize] { return WS2InterfaceStyle::HudFont(TagSize); })
			.ColorAndOpacity_Lambda([this, Index]
			{
				const FShopCard* Card = GetShopCard(Index);
				return FSlateColor(Card && Card->bWeak ? ShortageColor : AccentColor);
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, 0.f)
		[
			SAssignNew(ShopFusionPreviewTexts[Index], STextBlock)
			.AutoWrapText(true)
			.WrapTextAt_Lambda(WrapAt)
			.WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
			.Visibility_Lambda([this, Index] { return FusionOfferPreview(Index).IsEmpty()
				? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			.Text_Lambda([this, Index] { return FusionOfferPreview(Index); })
			.Font_Lambda([this, DetailSize] { return WS2InterfaceStyle::HudFont(DetailSize, false); })
			.ColorAndOpacity(RewardColor)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, 0.f)
		[
			SAssignNew(ShopFusionMissingTexts[Index], STextBlock)
			.AutoWrapText(true)
			.WrapTextAt_Lambda(WrapAt)
			.WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
			.Visibility_Lambda([this, Index] { return FusionOfferMissing(Index).IsEmpty()
				? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			.Text_Lambda([this, Index] { return FusionOfferMissing(Index); })
			.Font_Lambda([this, DetailSize] { return WS2InterfaceStyle::HudFont(DetailSize, false); })
			.ColorAndOpacity(ShortageColor)
		];
}

FText SWS2Hud::FusionOfferTag(int32 Index) const
{
	const FShopCard* Card = GetShopCard(Index);
	if (!Card) return FText::GetEmpty();
	return Card->BuildTag.IsEmpty() ? Card->FusionTag : Card->BuildTag;
}

FText SWS2Hud::FusionOfferPreview(int32 Index) const
{
	const FShopCard* Card = GetShopCard(Index);
	return Card && Card->BuildTag.IsEmpty() ? Card->FusionPreview : FText::GetEmpty();
}

FText SWS2Hud::FusionOfferMissing(int32 Index) const
{
	const FShopCard* Card = GetShopCard(Index);
	return Card && Card->BuildTag.IsEmpty() ? Card->FusionMissing : FText::GetEmpty();
}

FText SWS2Hud::ToastText() const
{
	return State.IsValid() && State->ToastTime > 0.f ? FText::FromString(State->Toast) : FText::GetEmpty();
}

FText SWS2Hud::UpgradeBannerText() const
{
	return State.IsValid() && State->UpgradeBannerTime > 0.f
		? FText::FromString(State->UpgradeBannerText) : FText::GetEmpty();
}

FText SWS2Hud::UpgradeBannerDetailText() const
{
	// Rebuild only when the banner visibility, subline or pip count changes.
	const bool bHasState = State.IsValid();
	const bool bActive = bHasState && State->UpgradeBannerTime > 0.f;
	if (bUpgradeDetailMemoValid && bUpgradeDetailMemoState == bHasState && bUpgradeDetailMemoActive == bActive
		&& (!bActive || (UpgradeDetailMemoSubline == State->UpgradeBannerSubline
			&& UpgradeDetailMemoPips == State->UpgradeBannerPips)))
	{
		return UpgradeDetailMemoText;
	}
#if !UE_BUILD_SHIPPING
	++TextMemoRebuildCounts[5];
#endif
	bUpgradeDetailMemoValid = true;
	bUpgradeDetailMemoState = bHasState;
	bUpgradeDetailMemoActive = bActive;
	UpgradeDetailMemoSubline = bActive ? State->UpgradeBannerSubline : FString();
	UpgradeDetailMemoPips = bActive ? State->UpgradeBannerPips : 0;
	if (!bActive)
	{
		UpgradeDetailMemoText = FText::GetEmpty();
		return UpgradeDetailMemoText;
	}
	FString Detail = State->UpgradeBannerSubline;
	const FString Pips = WS2UpgradeFeel::PipMarks(State->UpgradeBannerPips);
	if (!Pips.IsEmpty())
	{
		Detail += Detail.IsEmpty() ? Pips : FString(TEXT("  ·  ")) + Pips;
	}
	UpgradeDetailMemoText = FText::FromString(Detail);
	return UpgradeDetailMemoText;
}

FLinearColor SWS2Hud::UpgradeBannerColor() const
{
	if (!State.IsValid())
	{
		return FLinearColor::White;
	}
	FLinearColor Color = State->UpgradeBannerColor;
	Color.A = FMath::Clamp(WS2UpgradeFeel::BannerOpacity(State->UpgradeBannerTime, State->UpgradeBannerDuration,
		WS2InterfaceStyle::ReduceFlashEnabled()), 0.f, 1.f);
	return Color;
}

FText SWS2Hud::UpgradeWeaponBadgeText() const
{
	if (!State.IsValid() || State->PrimaryWeaponTier == INDEX_NONE)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2UpgradeFeel::BuildWeaponBadge(State->PrimaryWeaponTier, State->PrimaryFusionName));
}

FText SWS2Hud::SecondaryUpgradeBadgeText() const
{
	if (!State.IsValid() || State->SecondaryWeaponTier == INDEX_NONE)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2UpgradeFeel::BuildWeaponBadge(State->SecondaryWeaponTier, State->SecondaryFusionName));
}

FLinearColor SWS2Hud::UpgradeBadgeColorForTier(int32 TierIndex) const
{
	if (!State.IsValid())
	{
		return FLinearColor::White;
	}
	const int32 SafeTier = TierIndex == INDEX_NONE ? 0 : TierIndex;
	FLinearColor Color = WS2UpgradeFeel::TierStyle(SafeTier).Accent;
	Color.A = 0.95f;
	return Color;
}

FLinearColor SWS2Hud::UpgradeBadgeColor() const
{
	return UpgradeBadgeColorForTier(State.IsValid() ? State->PrimaryWeaponTier : INDEX_NONE);
}

FLinearColor SWS2Hud::SecondaryUpgradeBadgeColor() const
{
	return UpgradeBadgeColorForTier(State.IsValid() ? State->SecondaryWeaponTier : INDEX_NONE);
}

EVisibility SWS2Hud::PrimaryUpgradeBadgeVisibility() const
{
	return UpgradeWeaponBadgeText().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
}

EVisibility SWS2Hud::InlineSecondaryUpgradeBadgeVisibility() const
{
	if (bMobileLayout || WS2InterfaceStyle::LowVisionEnabled() || SecondaryUpgradeBadgeText().IsEmpty())
	{
		return EVisibility::Collapsed;
	}
	return EVisibility::HitTestInvisible;
}

EVisibility SWS2Hud::CompactSecondaryUpgradeBadgeVisibility() const
{
	if (!(bMobileLayout || WS2InterfaceStyle::LowVisionEnabled()) || SecondaryUpgradeBadgeText().IsEmpty())
	{
		return EVisibility::Collapsed;
	}
	return EVisibility::HitTestInvisible;
}

bool SWS2Hud::IsFpsLineVisible() const
{
	return !bMobileLayout && WS2InterfaceStyle::HudProfileShowsFpsLine();
}

bool SWS2Hud::IsBuildBarVisible() const
{
	return State.IsValid() && State->BuildBar.HasContent() && WS2InterfaceStyle::HudProfileShowsBuildBar();
}

bool SWS2Hud::IsGuidedFirstStepsVisible() const
{
	return State.IsValid() && State->bGuidedFirstStepsActive
		&& !WS2FirstSteps::IsAllCompleted(State->FirstStepsMask)
		&& State->Outcome == EWS2RunOutcome::InProgress
		&& !WS2InterfaceStyle::OnboardingHidden() && WS2InterfaceStyle::HudProfileShowsTips();
}

bool SWS2Hud::IsGuidedFirstStepsCardVisible() const
{
	return IsGuidedFirstStepsVisible() && State.IsValid() && !State->bShopOpen;
}

bool SWS2Hud::IsGuidedFirstStepsShopVisible() const
{
	return IsGuidedFirstStepsVisible() && State.IsValid() && State->bShopOpen && !State->bLevelUp;
}

bool SWS2Hud::IsOnboardingHintVisible() const
{
	return !bMobileLayout && State.IsValid() && State->Wave <= 1 && !State->bShopOpen
		&& !State->bGuidedFirstStepsActive
		&& !State->bWavePreviewValid && !State->bThirdPersonCamera && !HasRunResult()
		&& !WS2InterfaceStyle::OnboardingHidden() && WS2InterfaceStyle::HudProfileShowsTips();
}

bool SWS2Hud::IsOnboardingCardVisible() const
{
	return IsOnboardingHintVisible() && !bOnboardingAutoDismissed;
}

bool SWS2Hud::IsOnboardingRecallVisible() const
{
	return IsOnboardingHintVisible() && bOnboardingAutoDismissed;
}

void SWS2Hud::ReopenOnboardingHint()
{
	OnboardingVisibleSeconds = 0.f;
	bOnboardingAutoDismissed = false;
	bOnboardingUserReopened = true;
	Invalidate(EInvalidateWidgetReason::Visibility);
}

void SWS2Hud::AdvanceOnboardingHint(float DeltaSeconds)
{
	if (bOnboardingAutoDismissed || bOnboardingUserReopened || DeltaSeconds <= 0.f)
	{
		return;
	}
	if (!IsOnboardingHintVisible() || !State.IsValid() || !State->bWaveActive)
	{
		return;
	}
	OnboardingVisibleSeconds += DeltaSeconds;
	if (OnboardingVisibleSeconds >= WS2HudStyle::OnboardingAutoHideSeconds)
	{
		bOnboardingAutoDismissed = true;
		Invalidate(EInvalidateWidgetReason::Visibility);
	}
}

bool SWS2Hud::IsWavePreviewVisible() const
{
	return State.IsValid() && State->bWavePreviewValid && !State->bShopOpen && !HasRunResult()
		&& (WS2InterfaceStyle::HudProfileShowsWavePreviewDuringWave() || !State->bWaveActive);
}

#if !UE_BUILD_SHIPPING
bool SWS2Hud::IsPrimaryUpgradeBadgeVisible() const
{
	return PrimaryUpgradeBadgeVisibility() != EVisibility::Collapsed;
}

bool SWS2Hud::IsSecondaryUpgradeBadgeVisible() const
{
	return InlineSecondaryUpgradeBadgeVisibility() != EVisibility::Collapsed
		|| CompactSecondaryUpgradeBadgeVisibility() != EVisibility::Collapsed;
}

bool SWS2Hud::IsPartyPanelVisible() const
{
	return State.IsValid() && State->PartyRows.Num() > 1;
}

FString SWS2Hud::GetPartyRowLineForTest(int32 Index) const
{
	return PartyRowLineText(Index).ToString();
}

FLinearColor SWS2Hud::GetPartyRowColorForTest(int32 Index) const
{
	return PartyRowColor(Index);
}

bool SWS2Hud::IsCoopSignalBannerVisible() const
{
	return !CoopSignalText().IsEmpty();
}

FString SWS2Hud::GetCoopSignalBannerTextForTest() const
{
	return CoopSignalText().ToString();
}

FString SWS2Hud::GetCoopSignalBannerSublineForTest() const
{
	return CoopSignalSublineText().ToString();
}

FLinearColor SWS2Hud::GetCoopSignalBannerColorForTest() const
{
	return CoopSignalColor();
}

bool SWS2Hud::IsPartyStatusVisibleInWaiting() const
{
	return State.IsValid() && State->bWaitingForShopPeers && State->PartyRows.Num() > 1 && !PartyStatusText().IsEmpty();
}

FString SWS2Hud::GetStatusTextForTest() const { return StatusText().ToString(); }
FString SWS2Hud::GetBossTextForTest() const { return BossText().ToString(); }
FString SWS2Hud::GetBuildBuffsTextForTest() const { return BuildBuffsText().ToString(); }
FString SWS2Hud::GetFpsTextForTest() const { return FpsText().ToString(); }
FString SWS2Hud::GetMaterialsTextForTest() const { return MaterialsText().ToString(); }
FString SWS2Hud::GetUpgradeBannerDetailTextForTest() const { return UpgradeBannerDetailText().ToString(); }
FString SWS2Hud::GetWavePreviewHeadlineTextForTest() const { return WavePreviewHeadlineText().ToString(); }
FString SWS2Hud::GetWavePreviewDetailTextForTest() const { return WavePreviewDetailText().ToString(); }
int32 SWS2Hud::GetTextMemoRebuildCountForTest(int32 Index) const
{
	return Index >= 0 && Index < 8 ? TextMemoRebuildCounts[Index] : -1;
}

FString SWS2Hud::GetPartyStatusTextForTest() const
{
	return PartyStatusText().ToString();
}

bool SWS2Hud::IsArenaIntroVisible() const
{
	return ArenaIntroVisible();
}

FString SWS2Hud::GetArenaIntroTitleForTest() const
{
	return ArenaIntroTitle().ToString();
}

FString SWS2Hud::GetArenaIntroSublineForTest() const
{
	return ArenaIntroSubline().ToString();
}

FString SWS2Hud::GetArenaIntroRuleForTest() const
{
	return ArenaIntroRule().ToString();
}

FString SWS2Hud::GetArenaRuleLineForTest() const
{
	return ArenaRuleText().ToString();
}

FLinearColor SWS2Hud::GetArenaIntroColorForTest() const
{
	return ArenaIntroColor();
}

FString SWS2Hud::GetArenaMoodLineForTest() const
{
	return ArenaMoodText().ToString();
}

FLinearColor SWS2Hud::GetArenaMoodColorForTest() const
{
	return ArenaMoodColor();
}

bool SWS2Hud::IsFlowCalloutVisible() const
{
	return FlowCalloutVisible();
}

FString SWS2Hud::GetFlowCalloutTextForTest() const
{
	return FlowCalloutText().ToString();
}

FString SWS2Hud::GetFlowCalloutSublineForTest() const
{
	return FlowCalloutSublineText().ToString();
}

FLinearColor SWS2Hud::GetFlowCalloutColorForTest() const
{
	return FlowCalloutColor();
}

FString SWS2Hud::GetRunProgressTextForTest() const
{
	return RunProgressText().ToString();
}

float SWS2Hud::GetRunProgressFractionForTest() const
{
	return RunProgressFraction();
}

FString SWS2Hud::GetResultProgressTextForTest() const
{
	return ResultProgressText().ToString();
}

FString SWS2Hud::GetResultSummaryTextForTest() const
{
	return ResultSummaryText().ToString();
}

FString SWS2Hud::GetResultReportSummaryTextForTest() const
{
	return ResultReportSummaryText().ToString();
}

FString SWS2Hud::GetResultReportSummaryDisplayTextForTest() const
{
	return ResultReportSummaryDisplayText();
}

float SWS2Hud::GetResultReportSummaryDisplayHeightForTest() const
{
	return ResultReportSummaryDisplayHeight();
}

FString SWS2Hud::GetResultReportActionLabelForTest() const
{
	return FString(TEXT("Bericht speichern/kopieren"));
}

FString SWS2Hud::GetResultProgressDisplayTextForTest() const
{
	return ResultProgressDisplayText();
}

FString SWS2Hud::GetResultSummaryDisplayTextForTest() const
{
	return ResultSummaryDisplayText();
}

TArray<float> SWS2Hud::GetBossPhaseMarksForTest() const
{
	return State.IsValid() ? WS2HudStyle::BossPhaseMarksFor(*State) : TArray<float>();
}

FString SWS2Hud::GetBossPhaseMarkTextForTest() const
{
	return BossPhaseMarkText().ToString();
}

FString SWS2Hud::GetFusionPreviewTextForTest() const
{
	return FusionPreviewText().ToString();
}

void SWS2Hud::SetPendingFusionForTest(int32 Target, int32 Source)
{
	bFusionSelection = true;
	PendingFusionTarget = Target;
	PendingFusionSource = Source;
	PendingFusionRevision = State.IsValid() ? State->ShopRevision : INDEX_NONE;
}

FString SWS2Hud::GetFusionCollectionSummaryForTest() const
{
	return FusionCollectionText().ToString();
}

int32 SWS2Hud::GetShopCompareRowCountForTest(int32 Index) const
{
	if (ShopCompareBoxes.IsValidIndex(Index) && ShopCompareBoxes[Index].IsValid())
	{
		ShopCompareBoxes[Index]->SyncRows();
		return ShopCompareBoxes[Index]->GetRowCountForTest();
	}
	const FShopCard* Card = GetShopCard(Index);
	return Card ? Card->CompareLines.Num() : 0;
}

FString SWS2Hud::GetShopCompareLineForTest(int32 Index, int32 Row) const
{
	if (ShopCompareBoxes.IsValidIndex(Index) && ShopCompareBoxes[Index].IsValid())
	{
		ShopCompareBoxes[Index]->SyncRows();
		return ShopCompareBoxes[Index]->GetLineForTest(Row);
	}
	const FShopCard* Card = GetShopCard(Index);
	return Card && Card->CompareLines.IsValidIndex(Row) ? Card->CompareLines[Row].ToString() : FString();
}

FString SWS2Hud::GetShopCardAccessibleTextForTest(int32 Index) const
{
	return ShopCardAccessibleText(Index).ToString();
}

FString SWS2Hud::GetMobileRecipeGainsTextForTest() const
{
	return ShopRecipeGainsText.IsValid() ? ShopRecipeGainsText->GetText().ToString() : FString();
}

bool SWS2Hud::MobileRecipeGainsWrapEnabledForTest() const
{
	return ShopRecipeGainsText.IsValid() && ShopRecipeGainsText->GetAutoWrapText();
}

FString SWS2Hud::GetShopFusionTagForTest(int32 Index) const
{
	return FusionOfferTag(Index).ToString();
}

FString SWS2Hud::GetShopFusionPreviewForTest(int32 Index) const
{
	return FusionOfferPreview(Index).ToString();
}

FString SWS2Hud::GetShopFusionMissingForTest(int32 Index) const
{
	return FusionOfferMissing(Index).ToString();
}

TSharedPtr<STextBlock> SWS2Hud::GetShopFusionTagWidgetForTest(int32 Index) const
{
	return ShopFusionTagTexts.IsValidIndex(Index) ? ShopFusionTagTexts[Index] : nullptr;
}

TSharedPtr<STextBlock> SWS2Hud::GetShopFusionPreviewWidgetForTest(int32 Index) const
{
	return ShopFusionPreviewTexts.IsValidIndex(Index) ? ShopFusionPreviewTexts[Index] : nullptr;
}

TSharedPtr<STextBlock> SWS2Hud::GetShopFusionMissingWidgetForTest(int32 Index) const
{
	return ShopFusionMissingTexts.IsValidIndex(Index) ? ShopFusionMissingTexts[Index] : nullptr;
}

void SWS2Hud::SetLogicalViewportForTest(const FVector2D& Size)
{
	GWS2TestLogicalViewport = Size;
}
#endif

bool SWS2Hud::HasShopCardsWithExtraRows() const
{
	if (!State.IsValid() || !State->bShopOpen || State->bWaitingForShopPeers) return false;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FShopCard* Card = GetShopCard(Index);
		if (Card && Card->CompareLines.Num() > 4) return true;
	}
	return false;
}

void SWS2Hud::UpdateShopCardsScrollLimit()
{
	if (!State.IsValid() || !State->bShopOpen || State->bWaitingForShopPeers || !LayoutShopCardsRow.IsValid())
	{
		if (ShopCardsHeightLimit != 0.f || ShopCardsRowMinHeight != 0.f)
		{
			ShopCardsHeightLimit = 0.f;
			ShopCardsRowMinHeight = 0.f;
			Invalidate(EInvalidateWidgetReason::Layout);
			for (const TSharedPtr<SWidget>& Frame : ShopCardFrames)
			{
				if (Frame.IsValid()) Frame->Invalidate(EInvalidateWidgetReason::Layout);
			}
		}
		return;
	}
	float Limit = 0.f;
	float MaxCardHeight = 0.f;
	bool bHasExtraRows = false;
	const int32 CardCount = FMath::Min(ShopCardWidgets.Num(), 4);
	for (int32 Index = 0; Index < CardCount; ++Index)
	{
		if (!GetShopCard(Index) || !ShopCardWidgets[Index].IsValid()) continue;
		const float CardHeight = static_cast<float>(ShopCardWidgets[Index]->GetDesiredSize().Y);
		if (CardHeight < 1.f) continue;
		MaxCardHeight = FMath::Max(MaxCardHeight, CardHeight);
		float ExtraHeight = 0.f;
		if (ShopCompareBoxes.IsValidIndex(Index) && ShopCompareBoxes[Index].IsValid()
			&& ShopCompareBoxes[Index]->GetRowCount() > 4)
		{
			bHasExtraRows = true;
			ExtraHeight = ShopCompareBoxes[Index]->GetExtraHeightBeyondRows(4);
		}
		Limit = FMath::Max(Limit, CardHeight - ExtraHeight);
	}
	if (!bHasExtraRows)
	{
		Limit = 0.f;
	}
	// Without extra rows all cards keep the old equal row height (the tallest
	// card). With extra rows every card keeps the height it has with four
	// rows, so the cards next to a tall card stay visually unchanged.
	const float MinHeight = bHasExtraRows ? Limit : MaxCardHeight;
	if (FMath::Abs(Limit - ShopCardsHeightLimit) > 0.5f || FMath::Abs(MinHeight - ShopCardsRowMinHeight) > 0.5f)
	{
		ShopCardsHeightLimit = Limit;
		ShopCardsRowMinHeight = MinHeight;
		Invalidate(EInvalidateWidgetReason::Layout);
		// The minimum lives on the card frames; mark them dirty so the bound
		// MinDesiredHeight attribute is polled again.
		for (const TSharedPtr<SWidget>& Frame : ShopCardFrames)
		{
			if (Frame.IsValid()) Frame->Invalidate(EInvalidateWidgetReason::Layout);
		}
	}
}

#if !UE_BUILD_SHIPPING
void SWS2Hud::UpdateShopCardsScrollLimitForTest()
{
	UpdateShopCardsScrollLimit();
	Invalidate(EInvalidateWidgetReason::Layout);
}

TSharedPtr<SScrollBox> SWS2Hud::GetShopCardsRegionWidgetForTest() const
{
	return LayoutShopCardsScroll;
}

TSharedPtr<SWidget> SWS2Hud::GetShopCardsRowWidgetForTest() const
{
	return LayoutShopCardsRow;
}

TSharedPtr<SWidget> SWS2Hud::GetShopCardWidgetForTest(int32 Index) const
{
	return ShopCardWidgets.IsValidIndex(Index) ? ShopCardWidgets[Index] : nullptr;
}

TSharedPtr<STextBlock> SWS2Hud::GetShopCompareRowWidgetForTest(int32 Index, int32 Row) const
{
	if (ShopCompareBoxes.IsValidIndex(Index) && ShopCompareBoxes[Index].IsValid())
	{
		ShopCompareBoxes[Index]->SyncRows();
		return ShopCompareBoxes[Index]->GetRowWidgetForTest(Row);
	}
	return nullptr;
}
#endif

FText SWS2Hud::FlowText() const
{
	if (!State.IsValid()) return FText::GetEmpty();
	return FText::FromString(FString::Printf(TEXT("FLOW · %s"), *WS2StageOne::FlowLabel(State->FlowStage)));
}

float SWS2Hud::FlowCharge() const
{
	return State.IsValid() ? FMath::Clamp(State->FlowProgress, 0.f, 1.f) : 0.f;
}

FText SWS2Hud::SynergyTitleText() const
{
	if (!State.IsValid() || State->BuildBar.SynergyState.IsEmpty())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(State->BuildBar.SynergyTitle.IsEmpty()
		? FString(TEXT("SYNERGIE")) : State->BuildBar.SynergyTitle);
}

FText SWS2Hud::SynergyStateText() const
{
	if (!State.IsValid() || State->BuildBar.SynergyState.IsEmpty())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(State->BuildBar.SynergyState);
}

FText SWS2Hud::SynergyThresholdText() const
{
	if (!State.IsValid() || State->BuildBar.SynergyState.IsEmpty() || State->BuildBar.bSynergyActive)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(WS2StageOne::SynergyThresholdLabel());
}

void SWS2Hud::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	// Re-run the responsive layout when the root layout scale changes (for
	// example after an orientation or resolution change).
	const float LayoutScale = AllottedGeometry.GetAccumulatedLayoutTransform().GetScale();
	if (LayoutScale > 0.01f && !FMath::IsNearlyEqual(LayoutScale, LastResponsiveLayoutScale, 0.001f))
	{
		LastResponsiveLayoutScale = LayoutScale;
		Invalidate(EInvalidateWidgetReason::Layout);
	}
	RebuildSynergyHintRows();
	RebuildWeaponRows();
	UpdateShopCardsScrollLimit();
	AdvanceOnboardingHint(InDeltaTime);
}

void SWS2Hud::RebuildSynergyHintRows()
{
	if (!LayoutSynergyHints.IsValid())
	{
		return;
	}
	static const FString EmptyText;
	const FString& Hint = State.IsValid() ? State->BuildBar.SynergyHint : EmptyText;
	if (bSynergyRowsBuilt && Hint == BuiltSynergyHint)
	{
		return;
	}
	bSynergyRowsBuilt = true;
	BuiltSynergyHint = Hint;
	LayoutSynergyHints->ClearChildren();
	TArray<FString> Lines;
	WS2StageOne::SynergyHintLines(Hint, Lines);
	for (const FString& Line : Lines)
	{
		LayoutSynergyHints->AddSlot().AutoHeight()
		[
			SNew(SScaleBox)
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			.Stretch(EStretch::ScaleToFitX)
			.StretchDirection(EStretchDirection::DownOnly)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Line))
				.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 19.f : 11.f, false); })
				.ColorAndOpacity_Lambda([this] { return State.IsValid() && State->BuildBar.bSynergyActive
					? RewardColor : LabelColor; })
			]
		];
	}
}

void SWS2Hud::RebuildWeaponRows()
{
	if (!LayoutWeaponRows.IsValid())
	{
		return;
	}
	static const FString EmptyText;
	const FString& WeaponName = State.IsValid() ? State->WeaponName : EmptyText;
	const FString& Gains = State.IsValid() ? State->PrimaryFusionGains : EmptyText;
	if (bWeaponRowsBuilt && WeaponName == BuiltWeaponName && Gains == BuiltFusionGains)
	{
		return;
	}
	bWeaponRowsBuilt = true;
	BuiltWeaponName = WeaponName;
	BuiltFusionGains = Gains;
	LayoutWeaponRows->ClearChildren();
	TArray<FString> Rows;
	SplitWeaponRows(WeaponName, Rows);
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FString Line = Index == 0 ? Rows[Index] : FString(TEXT("+ ")) + Rows[Index];
		LayoutWeaponRows->AddSlot().AutoHeight()
		[
			SNew(STextBlock)
			.Text(FText::FromString(Line))
			.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 23.f : 15.f); })
			.ColorAndOpacity(ValueColor)
		];
	}
	if (!Gains.IsEmpty())
	{
		LayoutWeaponRows->AddSlot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Gains))
			.AutoWrapText(true)
			.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 20.f : 12.f, true); })
			.ColorAndOpacity(FLinearColor(0.98f, 0.80f, 0.30f, 1.f))
		];
	}
}

float SWS2Hud::BuildSynergyCharge() const
{
	return State.IsValid() ? FMath::Clamp(State->BuildBar.SynergyProgress, 0.f, 1.f) : 0.f;
}

FText SWS2Hud::BuildBuffsText() const
{
	// Rebuild only when the buff chips change, including their shown tenths.
	const bool bHasState = State.IsValid();
	const int32 Num = bHasState ? State->BuildBar.Buffs.Num() : 0;
	bool bSame = bBuildBuffsMemoValid && bBuildBuffsMemoState == bHasState
		&& BuildBuffsMemoInputs.Num() == Num;
	if (bSame)
	{
		for (int32 Index = 0; Index < Num; ++Index)
		{
			const FWS2BuildBuffHud& Buff = State->BuildBar.Buffs[Index];
			const FBuildBuffKey& Cached = BuildBuffsMemoInputs[Index];
			const int32 Tenths = FMath::CeilToInt(FMath::Max(0.f, Buff.SecondsLeft) * 10.f);
			if (Cached.Tenths != Tenths || Cached.Label != Buff.Label)
			{
				bSame = false;
				break;
			}
		}
	}
	if (bSame)
	{
		return BuildBuffsMemoText;
	}
#if !UE_BUILD_SHIPPING
	++TextMemoRebuildCounts[2];
#endif
	bBuildBuffsMemoValid = true;
	bBuildBuffsMemoState = bHasState;
	BuildBuffsMemoInputs.SetNum(Num);
	for (int32 Index = 0; Index < Num; ++Index)
	{
		const FWS2BuildBuffHud& Buff = State->BuildBar.Buffs[Index];
		BuildBuffsMemoInputs[Index].Label = Buff.Label;
		BuildBuffsMemoInputs[Index].Tenths = FMath::CeilToInt(FMath::Max(0.f, Buff.SecondsLeft) * 10.f);
	}
	if (Num == 0)
	{
		BuildBuffsMemoText = FText::GetEmpty();
		return BuildBuffsMemoText;
	}
	TArray<FString> Parts;
	Parts.Reserve(Num);
	for (const FWS2BuildBuffHud& Buff : State->BuildBar.Buffs)
	{
		Parts.Add(WS2StageOne::FormatBuffChip(Buff.Label, Buff.SecondsLeft));
	}
	BuildBuffsMemoText = FText::FromString(TEXT("BUFFS · ") + FString::Join(Parts, TEXT("  ·  ")));
	return BuildBuffsMemoText;
}

FText SWS2Hud::WavePreviewHeadlineText() const
{
	// Rebuild only when the preview headline text changes.
	const bool bHasState = State.IsValid();
	if (bPreviewHeadlineMemoValid && bPreviewHeadlineMemoState == bHasState
		&& (!bHasState || PreviewHeadlineMemoSource == State->PreviewHeadline))
	{
		return PreviewHeadlineMemoText;
	}
#if !UE_BUILD_SHIPPING
	++TextMemoRebuildCounts[6];
#endif
	bPreviewHeadlineMemoValid = true;
	bPreviewHeadlineMemoState = bHasState;
	PreviewHeadlineMemoSource = bHasState ? State->PreviewHeadline : FString();
	PreviewHeadlineMemoText = bHasState ? FText::FromString(State->PreviewHeadline) : FText::GetEmpty();
	return PreviewHeadlineMemoText;
}

FText SWS2Hud::WavePreviewDetailText() const
{
	// Rebuild only when the preview detail text changes.
	const bool bHasState = State.IsValid();
	if (bPreviewDetailMemoValid && bPreviewDetailMemoState == bHasState
		&& (!bHasState || PreviewDetailMemoSource == State->PreviewDetail))
	{
		return PreviewDetailMemoText;
	}
#if !UE_BUILD_SHIPPING
	++TextMemoRebuildCounts[7];
#endif
	bPreviewDetailMemoValid = true;
	bPreviewDetailMemoState = bHasState;
	PreviewDetailMemoSource = bHasState ? State->PreviewDetail : FString();
	PreviewDetailMemoText = bHasState ? FText::FromString(State->PreviewDetail) : FText::GetEmpty();
	return PreviewDetailMemoText;
}

FText SWS2Hud::SelectedContractText() const
{
	if (!State.IsValid() || !WS2StageOne::IsValidContractChoice(State->SelectedWaveContract))
	{
		return FText::GetEmpty();
	}
	const auto Choice = static_cast<WS2StageOne::EWaveContract>(State->SelectedWaveContract);
	return FText::FromString(FString::Printf(TEXT("GEWÄHLT · %s · %s"), *WS2StageOne::ContractName(Choice), *WS2StageOne::ContractRewardText(Choice)));
}

FText SWS2Hud::ActiveContractText() const
{
	if (!State.IsValid() || !WS2StageOne::IsValidContractChoice(State->ActiveWaveContract))
	{
		return FText::GetEmpty();
	}
	const auto Choice = static_cast<WS2StageOne::EWaveContract>(State->ActiveWaveContract);
	return FText::FromString(FString::Printf(TEXT("AUFTRAG · %s · %s"), *WS2StageOne::ContractName(Choice), *WS2StageOne::ContractRewardText(Choice)));
}

FString SWS2Hud::ContractChoiceLabel(int32 Choice, bool bCompact) const
{
	if (!WS2StageOne::IsValidContractChoice(static_cast<uint8>(Choice)))
	{
		return FString();
	}
	const auto Contract = static_cast<WS2StageOne::EWaveContract>(Choice);
	FString Label = WS2StageOne::ContractName(Contract);
	if (IsContractSelected(Choice))
	{
		Label += TEXT(" · GEWÄHLT");
	}
	if (bCompact)
	{
		// Two lines on touch: name and reward together, description below.
		Label += TEXT(" · ") + WS2StageOne::ContractRewardText(Contract);
		Label += TEXT("\n") + WS2StageOne::ContractDescription(Contract);
		return Label;
	}
	Label += TEXT("\n") + WS2StageOne::ContractDescription(Contract);
	Label += TEXT("\n") + WS2StageOne::ContractRewardText(Contract);
	return Label;
}

bool SWS2Hud::CanChooseContract() const
{
	return State.IsValid() && State->bWavePreviewValid && !State->bWaveActive
		&& State->Outcome == EWS2RunOutcome::InProgress && OnChooseWaveContract.IsBound();
}

bool SWS2Hud::IsContractSelected(int32 Choice) const
{
	return State.IsValid() && State->SelectedWaveContract == static_cast<uint8>(Choice);
}

TSharedRef<SWidget> SWS2Hud::ContractChoiceButton(int32 Choice)
{
	return SNew(SWS2FocusButton)
		.ButtonStyle(&WS2InterfaceStyle::Button())
		.ContentPadding(bMobileLayout ? FMargin(8.f, 2.f) : FMargin(8.f, 6.f))
		.IsEnabled_Lambda([this] { return CanChooseContract() && State->SelectedWaveContract == 0; })
		.AccessibleText_Lambda([this, Choice] { return FText::FromString(ContractChoiceLabel(Choice)); })
		.OnClicked_Lambda([this, Choice]
		{
			if (CanChooseContract() && State->SelectedWaveContract == 0)
			{
				OnChooseWaveContract.ExecuteIfBound(Choice);
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text_Lambda([this, Choice] { return FText::FromString(ContractChoiceLabel(Choice, bMobileLayout)); })
			.Justification(ETextJustify::Center)
			.AutoWrapText(true)
			.Font_Lambda([this] { return WS2InterfaceStyle::HudFont(bMobileLayout ? 18.f : 11.f, false); })
			.ColorAndOpacity_Lambda([this, Choice] { return IsContractSelected(Choice) ? RewardColor : ValueColor; })
		];
}

FText SWS2Hud::FreeRerollsText() const
{
	if (!State.IsValid() || State->FreeRerolls <= 0) return FText::GetEmpty();
	return FText::FromString(FString::Printf(TEXT("GRATIS-REROLLS · %d"), State->FreeRerolls));
}

FText SWS2Hud::DeathCoachCauseText() const
{
	return State.IsValid() ? FText::FromString(State->DeathCauseText) : FText::GetEmpty();
}

FText SWS2Hud::DeathCoachTipText() const
{
	if (!State.IsValid() || State->DeathTipText.IsEmpty()) return FText::GetEmpty();
	return FText::FromString(TEXT("TIPP · ") + State->DeathTipText);
}

float SWS2Hud::HpPercent() const
{
	return State.IsValid() && State->MaxHp > 0.f ? FMath::Clamp(State->Hp / State->MaxHp, 0.f, 1.f) : 0.f;
}
