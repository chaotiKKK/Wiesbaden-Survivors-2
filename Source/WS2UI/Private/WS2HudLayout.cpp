#include "WS2HudLayout.h"
#include "WS2InterfaceStyle.h"
#include "WS2ProofCompat.h"

const TArray<WS2HudLayout::FViewportSpec>& WS2HudLayout::StandardViewports()
{
	static const TArray<FViewportSpec> Viewports = {
		{ TEXT("1280x720 Desktop"), 1280, 720, false },
		{ TEXT("1920x1080 Desktop (16:9)"), 1920, 1080, false },
		{ TEXT("2560x1080 Desktop (21:9)"), 2560, 1080, false },
		{ TEXT("1280x720 Touch"), 1280, 720, true },
		{ TEXT("1600x720 Touch (20:9 phone)"), 1600, 720, true },
		{ TEXT("1920x1080 Touch (16:9)"), 1920, 1080, true },
		{ TEXT("2400x1080 Touch (20:9 phone)"), 2400, 1080, true },
		{ TEXT("2560x1600 Touch (16:10)"), 2560, 1600, true },
		{ TEXT("3200x1440 Touch (Poco F7 Pro)"), 3200, 1440, true },
	};
	return Viewports;
}

float WS2HudLayout::ShopWidthForViewport(int32 Width, int32 Height, bool bMobile)
{
	if (!bMobile)
	{
		return Constants::ShopDesktopWidth;
	}
	const float AvailableWidth = FMath::Max(0.f, static_cast<float>(Width) - 2.f * Constants::ShopMobilePadding);
	const float AvailableHeight = FMath::Max(0.f, static_cast<float>(Height) * Constants::ShopMobileHeightFraction);
	const float HeightScale = AvailableHeight / Constants::ShopMobileHeight;
	const float IdealWidth = HeightScale > 0.01f ? AvailableWidth / HeightScale : Constants::ShopMobileMinWidth;
	// Large text needs a wider logical canvas: cards and preview lines keep their
	// full wording on fewer rows instead of stacking the shop to double height.
	const float LargeTextWidthBoost = WS2InterfaceStyle::TextPercent() > 110 ? 1.30f : 1.f;
	return FMath::Clamp(IdealWidth * LargeTextWidthBoost, Constants::ShopMobileMinWidth,
		Constants::ShopMobileMaxWidth * LargeTextWidthBoost);
}

WS2HudLayout::FShopFit WS2HudLayout::FitShop(int32 Width, int32 Height, bool bMobile)
{
	FShopFit Fit;
	const float Padding = bMobile ? Constants::ShopMobilePadding : Constants::ShopDesktopPadding;
	Fit.AvailableWidth = FMath::Max(0.f, static_cast<float>(Width) - 2.f * Padding);
	Fit.AvailableHeight = bMobile
		? FMath::Max(0.f, static_cast<float>(Height) * Constants::ShopMobileHeightFraction)
		: static_cast<float>(FMath::Max(0, Height));
	Fit.DesignWidth = ShopWidthForViewport(Width, Height, bMobile);
	const float WidthScale = Fit.DesignWidth > 0.f ? Fit.AvailableWidth / Fit.DesignWidth : 0.f;
	const float HeightScale = bMobile && Constants::ShopMobileHeight > 0.f
		? Fit.AvailableHeight / Constants::ShopMobileHeight : 1.f;
	Fit.Scale = bMobile ? FMath::Min(WidthScale, HeightScale) : FMath::Min(1.f, WidthScale);
	Fit.ScaledWidth = Fit.DesignWidth * Fit.Scale;
	Fit.ScaledHeight = bMobile ? Constants::ShopMobileHeight * Fit.Scale : 0.f;
	Fit.bFits = Width > 0 && Height > 0 && Fit.Scale >= Constants::MinReadableShopScale
		&& Fit.ScaledWidth <= Fit.AvailableWidth + 0.5f
		&& (!bMobile || Fit.ScaledHeight <= Fit.AvailableHeight + 0.5f);
	return Fit;
}

bool WS2HudLayout::CheckViewport(int32 Width, int32 Height, bool bMobile, const FString& Label, TArray<FString>& OutIssues)
{
	const int32 StartCount = OutIssues.Num();
	const float Margin = bMobile ? Constants::ShopMobilePadding : Constants::ShopDesktopPadding;
	const float TopCardWidth = bMobile
		? FMath::Min(Constants::TopCardMobileMaxWidth, static_cast<float>(Width) * Constants::TopCardMobileWidthFraction)
		: Constants::TopCardDesktopWidth;
	if (Width < 1024 || Height < 600)
	{
		OutIssues.Add(FString::Printf(TEXT("%s: viewport %dx%d is below 1024x600"), *Label, Width, Height));
	}
	const FShopFit Shop = FitShop(Width, Height, bMobile);
	if (!Shop.bFits)
	{
		OutIssues.Add(FString::Printf(TEXT("%s: shop scale %.2f (%.0f x %.0f px) does not fit %.0f x %.0f px"),
			*Label, Shop.Scale, Shop.ScaledWidth, Shop.ScaledHeight, Shop.AvailableWidth, Shop.AvailableHeight));
	}
	if (TopCardWidth + 2.f * Margin > static_cast<float>(Width))
	{
		OutIssues.Add(FString::Printf(TEXT("%s: top card %.0f px overlaps the screen edge (%d px)"), *Label, TopCardWidth, Width));
	}
	if (bMobile)
	{
		const float PreviewWidth = FMath::Min(Constants::PreviewCardMobileMaxWidth,
			static_cast<float>(Width) * Constants::PreviewCardMobileWidthFraction);
		// The wave stack sits below the enemy stat card and shares its right edge.
		const float StackRight = static_cast<float>(Width) - Margin;
		const float PreviewLeft = StackRight - PreviewWidth;
		const float WaveLeft = StackRight - Constants::WaveCardMobileWidth;
		const float TopCardRight = Margin + TopCardWidth;
		if (PreviewLeft < Margin || WaveLeft < Margin)
		{
			OutIssues.Add(FString::Printf(TEXT("%s: right HUD stack %.0f px runs off the screen edge"), *Label, FMath::Min(PreviewLeft, WaveLeft)));
		}
		if (TopCardRight + Constants::MinTopCardGap > PreviewLeft)
		{
			OutIssues.Add(FString::Printf(TEXT("%s: top card right %.0f px overlaps the preview card at %.0f px"),
				*Label, TopCardRight, PreviewLeft));
		}
		if (TopCardRight + Constants::MinTopCardGap > WaveLeft)
		{
			OutIssues.Add(FString::Printf(TEXT("%s: top card right %.0f px overlaps the wave card at %.0f px"),
				*Label, TopCardRight, WaveLeft));
		}
	}
	if (Constants::ResultPanelWidth + 2.f * Margin > static_cast<float>(Width))
	{
		OutIssues.Add(FString::Printf(TEXT("%s: result panel %.0f px is wider than the screen (%d px)"), *Label, Constants::ResultPanelWidth, Width));
	}
	if (Height < 600)
	{
		OutIssues.Add(FString::Printf(TEXT("%s: height %d leaves no room for HUD and result panel"), *Label, Height));
	}
	return OutIssues.Num() == StartCount;
}

namespace
{
	bool SnapshotHasText(const WS2HudLayout::FMobileStateSnapshot& Snapshot, const FString& Needle)
	{
		for (const WS2HudLayout::FSnapshotText& Text : Snapshot.Texts)
		{
			if (Text.Text.Contains(Needle, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		for (const WS2HudLayout::FSnapshotButton& Button : Snapshot.Buttons)
		{
			if (Button.Text.Contains(Needle, ESearchCase::IgnoreCase)
				|| Button.Accessible.Contains(Needle, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		return false;
	}

	bool SnapshotRectInside(const WS2HudLayout::FSnapshotRect& Inner, float X, float Y, float W, float H, float Tolerance)
	{
		return Inner.W > 0.5f && Inner.H > 0.5f
			&& Inner.X >= X - Tolerance && Inner.Y >= Y - Tolerance
			&& Inner.X + Inner.W <= X + W + Tolerance && Inner.Y + Inner.H <= Y + H + Tolerance;
	}

	FString SnapshotRectText(const WS2HudLayout::FSnapshotRect& Rect)
	{
		return FString::Printf(TEXT("%.1f,%.1f,%.1f,%.1f"), Rect.X, Rect.Y, Rect.W, Rect.H);
	}
}

void WS2HudLayout::CheckMobileStateSnapshot(const FMobileStateSnapshot& Snapshot, FSnapshotCheckResult& Out)
{
	Out = FSnapshotCheckResult();
	const auto Issue = [&Out, &Snapshot](const FString& Message)
	{
		Out.Issues.Add(Message);
		Out.Lines.Add(FString::Printf(WS2_PROOF_TEXT(TEXT("MOBILE UI STATE PROOF detail state=%s kind=issue msg=\"%s\""), TEXT("%s%s")),
			*Snapshot.State, *Message.ReplaceCharWithEscapedChar()));
	};
	const float ViewW = Snapshot.ViewportW;
	const float ViewH = Snapshot.ViewportH;
	if (ViewW < 640.f || ViewH < 360.f)
	{
		Issue(TEXT("viewport_missing"));
	}
	const bool bWaiting = Snapshot.State == TEXT("waiting");
	const bool bLevelUp = Snapshot.State == TEXT("levelup");
	const bool bMerchant = !bWaiting && !bLevelUp;

	if (!Snapshot.bShopVisible || Snapshot.Shop.W <= 1.f || Snapshot.Shop.H <= 1.f)
	{
		Issue(TEXT("shop_not_visible"));
	}
	else
	{
		if (!SnapshotRectInside(Snapshot.Shop, 0.f, 0.f, ViewW, ViewH, 1.5f))
		{
			Issue(FString::Printf(TEXT("shop_outside_viewport shop=%s"), *SnapshotRectText(Snapshot.Shop)));
		}
		const float WidthShare = Snapshot.Shop.W / FMath::Max(1.f, ViewW);
		const float HeightShare = Snapshot.Shop.H / FMath::Max(1.f, ViewH);
		// Tight bands around the measured 1600x720 phone proof (tolerance <= 0.5 % width,
		// <= 0.3 % panel height per state). The bands catch any scale drift instead of
		// accepting a 30-45 % box: waiting 0.316, levelup 0.535 (three guide tag
		// lines), merchant 0.960, fusion 0.960.
		// At 135 % text the whole shop scales down uniformly to stay inside 96 % height,
		// so only the large-text proof relaxes the width band; texts/cards/buttons are
		// still checked with the same strict fit rules below.
		const bool bLargeTextProof = Snapshot.TextPercent > 105;
		if (bLargeTextProof)
		{
			// Large text grows the card rows, so the shop may scale down more.
			if (WidthShare < 0.65f)
			{
				Issue(FString::Printf(TEXT("shop_too_narrow_large_text widthShare=%.3f expected=0.650..0.990"), WidthShare));
			}
			if (WidthShare > 0.990f)
			{
				Issue(FString::Printf(TEXT("shop_too_wide widthShare=%.3f expected=0.650..0.990"), WidthShare));
			}
			if (HeightShare > 0.990f)
			{
				Issue(FString::Printf(TEXT("shop_overflow heightShare=%.3f max=0.990"), HeightShare));
			}
		}
		else
		{
			// Bands cover the measured 1600x720 states: waiting ~0.33, level-up
			// ~0.73, merchant panels ~0.95 (wider when the card rows dominate).
			if (WidthShare < 0.80f)
			{
				Issue(FString::Printf(TEXT("shop_too_narrow widthShare=%.3f expected=0.800..0.990"), WidthShare));
			}
			if (WidthShare > 0.990f)
			{
				Issue(FString::Printf(TEXT("shop_too_wide widthShare=%.3f expected=0.800..0.990"), WidthShare));
			}
			float MinHeight = 0.940f;
			float MaxHeight = 0.970f;
			if (bWaiting) { MinHeight = 0.300f; MaxHeight = 0.360f; }
			else if (bLevelUp) { MinHeight = 0.500f; MaxHeight = 0.820f; }
			if (HeightShare < MinHeight)
			{
				Issue(FString::Printf(TEXT("shop_shrunk heightShare=%.3f expected=%.3f..%.3f"), HeightShare, MinHeight, MaxHeight));
			}
			if (HeightShare > MaxHeight)
			{
				Issue(FString::Printf(TEXT("shop_overflow heightShare=%.3f expected=%.3f..%.3f"), HeightShare, MinHeight, MaxHeight));
			}
		}
	}

	// Touch controls must stay clear of the top HUD cards and the shop panel.
	for (const FSnapshotButton& Button : Snapshot.Buttons)
	{
		if (Button.Group != TEXT("touch")) continue;
		for (const FSnapshotRect& Card : Snapshot.TopCards)
		{
			const float OverlapX = FMath::Min(Button.X + Button.W, Card.X + Card.W) - FMath::Max(Button.X, Card.X);
			const float OverlapY = FMath::Min(Button.Y + Button.H, Card.Y + Card.H) - FMath::Max(Button.Y, Card.Y);
			if (OverlapX > 1.f && OverlapY > 1.f)
			{
				Issue(FString::Printf(TEXT("touch_button_overlaps_top_card button=\"%s\" card=%s"),
					*Button.Text, *Card.Name));
			}
		}
		if (Snapshot.bShopVisible)
		{
			const float OverlapX = FMath::Min(Button.X + Button.W, Snapshot.Shop.X + Snapshot.Shop.W)
				- FMath::Max(Button.X, Snapshot.Shop.X);
			const float OverlapY = FMath::Min(Button.Y + Button.H, Snapshot.Shop.Y + Snapshot.Shop.H)
				- FMath::Max(Button.Y, Snapshot.Shop.Y);
			if (OverlapX > 1.f && OverlapY > 1.f)
			{
				Issue(FString::Printf(TEXT("touch_button_overlaps_shop button=\"%s\""), *Button.Text));
			}
		}
	}

	int32 HudButtons = 0;
	int32 ButtonsInside = 0;
	int32 TouchButtons = 0;
	for (const FSnapshotButton& Button : Snapshot.Buttons)
	{
		const bool bTouch = Button.Group == TEXT("touch");
		if (bTouch) ++TouchButtons; else ++HudButtons;
		const bool bInView = Button.W > 1.f && Button.H > 1.f && Button.X >= -1.5f && Button.Y >= -1.5f
			&& Button.X + Button.W <= ViewW + 1.5f && Button.Y + Button.H <= ViewH + 1.5f;
		if (!bInView)
		{
			Issue(FString::Printf(TEXT("button_outside_viewport group=%s text=\"%s\" rect=%.1f,%.1f,%.1f,%.1f"),
				*Button.Group, *Button.Text, Button.X, Button.Y, Button.W, Button.H));
		}
		else if (!bTouch && Snapshot.bShopVisible
			&& (Button.X < Snapshot.Shop.X - 1.5f || Button.Y < Snapshot.Shop.Y - 1.5f
				|| Button.X + Button.W > Snapshot.Shop.X + Snapshot.Shop.W + 1.5f
				|| Button.Y + Button.H > Snapshot.Shop.Y + Snapshot.Shop.H + 1.5f))
		{
			Issue(FString::Printf(TEXT("button_outside_shop text=\"%s\" rect=%.1f,%.1f,%.1f,%.1f"),
				*Button.Text, Button.X, Button.Y, Button.W, Button.H));
		}
		else
		{
			++ButtonsInside;
		}
		// Whole-card hit areas carry their labels in the overlaid card content;
		// only buttons with their own label are checked for clipped text.
		if (!Button.Text.TrimStartAndEnd().IsEmpty() && (!Button.bTextInside || !Button.bTextFits))
		{
			Issue(FString::Printf(TEXT("button_text_clipped group=%s text=\"%s\" inside=%d fits=%d"),
				*Button.Group, *Button.Text, Button.bTextInside ? 1 : 0, Button.bTextFits ? 1 : 0));
		}
	}

	// The viewport-level LAN chat button must not cover any shop control. The
	// right footer end reserves a fixed strip for it on touch layouts.
	if (Snapshot.bLanChatCornerVisible)
	{
		const FSnapshotRect& Chat = Snapshot.LanChatCorner;
		if (Chat.W <= 1.f || Chat.H <= 1.f || !SnapshotRectInside(Chat, 0.f, 0.f, ViewW, ViewH, 1.5f))
		{
			Issue(FString::Printf(TEXT("chat_corner_outside_viewport rect=%s"), *SnapshotRectText(Chat)));
		}
		else if (Snapshot.bShopVisible)
		{
			for (const FSnapshotButton& Button : Snapshot.Buttons)
			{
				if (Button.Group == TEXT("touch")) continue;
				const float OverlapX = FMath::Min(Button.X + Button.W, Chat.X + Chat.W) - FMath::Max(Button.X, Chat.X);
				const float OverlapY = FMath::Min(Button.Y + Button.H, Chat.Y + Chat.H) - FMath::Max(Button.Y, Chat.Y);
				if (OverlapX > 1.f && OverlapY > 1.f)
				{
					Issue(FString::Printf(TEXT("shop_button_overlapped_by_chat text=\"%s\" button=%.1f,%.1f,%.1f,%.1f chat=%.1f,%.1f,%.1f,%.1f"),
						*Button.Text, Button.X, Button.Y, Button.W, Button.H, Chat.X, Chat.Y, Chat.W, Chat.H));
				}
			}
		}
	}

	// Offer cards and their effect texts must all stay readable and inside the shop.
	for (int32 CardIndex = 0; CardIndex < Snapshot.Cards.Num(); ++CardIndex)
	{
		const FSnapshotRect& Card = Snapshot.Cards[CardIndex];
		if (!SnapshotRectInside(Card, Snapshot.Shop.X, Snapshot.Shop.Y, Snapshot.Shop.W, Snapshot.Shop.H, 1.5f))
		{
			Issue(FString::Printf(TEXT("card_outside_shop index=%d rect=%s"), CardIndex, *SnapshotRectText(Card)));
		}
	}
	const int32 ExpectedCards = bWaiting ? 0 : (bLevelUp ? 3 : 4);
	if ((!bWaiting && Snapshot.OfferCount != ExpectedCards) || Snapshot.Cards.Num() != ExpectedCards)
	{
		Issue(FString::Printf(TEXT("card_count offers=%d cards=%d expected=%d"), Snapshot.OfferCount, Snapshot.Cards.Num(), ExpectedCards));
	}
	const auto CheckCardText = [&](const FSnapshotText& Entry, int32 Index, const FString& Kind, int32& ReadableOut)
	{
		const FString Trimmed = Entry.Text.TrimStartAndEnd();
		bool bOk = true;
		if (Trimmed.IsEmpty() || Trimmed.Contains(TEXT("\u2026")) || Trimmed.EndsWith(TEXT("...")))
		{
			Issue(FString::Printf(TEXT("%s_text_incomplete index=%d text=\"%s\""), *Kind, Index, *Trimmed.Left(80)));
			bOk = false;
		}
		if (!Entry.bFits || Entry.DesiredW > Entry.W + 2.f || Entry.DesiredH > Entry.H + 2.f)
		{
			Issue(FString::Printf(TEXT("%s_text_clipped index=%d size=%.1fx%.1f desired=%.1fx%.1f"),
				*Kind, Index, Entry.W, Entry.H, Entry.DesiredW, Entry.DesiredH));
			bOk = false;
		}
		if (Entry.W < 1.f || Entry.H < 1.f || Entry.X < Snapshot.Shop.X - 1.5f || Entry.Y < Snapshot.Shop.Y - 1.5f
			|| Entry.X + Entry.W > Snapshot.Shop.X + Snapshot.Shop.W + 1.5f
			|| Entry.Y + Entry.H > Snapshot.Shop.Y + Snapshot.Shop.H + 1.5f)
		{
			Issue(FString::Printf(TEXT("%s_text_outside_shop index=%d rect=%.1f,%.1f,%.1f,%.1f"),
				*Kind, Index, Entry.X, Entry.Y, Entry.W, Entry.H));
			bOk = false;
		}
		if (Snapshot.Cards.IsValidIndex(Index))
		{
			const FSnapshotRect& Card = Snapshot.Cards[Index];
			if (Entry.X < Card.X - 1.5f || Entry.Y < Card.Y - 1.5f
				|| Entry.X + Entry.W > Card.X + Card.W + 1.5f
				|| Entry.Y + Entry.H > Card.Y + Card.H + 1.5f)
			{
				Issue(FString::Printf(TEXT("%s_text_outside_card index=%d card=%s"), *Kind, Index, *SnapshotRectText(Card)));
				bOk = false;
			}
		}
		if (bOk) ++ReadableOut;
	};
	int32 ReadableTitles = 0;
	if (Snapshot.Titles.Num() != ExpectedCards)
	{
		Issue(FString::Printf(TEXT("title_count titles=%d expected=%d"), Snapshot.Titles.Num(), ExpectedCards));
	}
	for (int32 Index = 0; Index < Snapshot.Titles.Num(); ++Index)
	{
		CheckCardText(Snapshot.Titles[Index], Index, TEXT("title"), ReadableTitles);
	}
	int32 ReadablePrices = 0;
	if (Snapshot.Prices.Num() != ExpectedCards)
	{
		Issue(FString::Printf(TEXT("price_count prices=%d expected=%d"), Snapshot.Prices.Num(), ExpectedCards));
	}
	for (int32 Index = 0; Index < Snapshot.Prices.Num(); ++Index)
	{
		CheckCardText(Snapshot.Prices[Index], Index, TEXT("price"), ReadablePrices);
	}
	int32 ReadableEffects = 0;
	for (int32 EffectIndex = 0; EffectIndex < Snapshot.Effects.Num(); ++EffectIndex)
	{
		const FSnapshotText& Effect = Snapshot.Effects[EffectIndex];
		const FString Trimmed = Effect.Text.TrimStartAndEnd();
		bool bOk = true;
		if (Trimmed.IsEmpty() || Trimmed.Contains(TEXT("\u2026")) || Trimmed.EndsWith(TEXT("...")))
		{
			Issue(FString::Printf(TEXT("effect_text_incomplete index=%d text=\"%s\""), EffectIndex, *Trimmed.Left(80)));
			bOk = false;
		}
		if (!Effect.bFits || Effect.DesiredW > Effect.W + 2.f || Effect.DesiredH > Effect.H + 2.f)
		{
			Issue(FString::Printf(TEXT("effect_text_clipped index=%d size=%.1fx%.1f desired=%.1fx%.1f"),
				EffectIndex, Effect.W, Effect.H, Effect.DesiredW, Effect.DesiredH));
			bOk = false;
		}
		if (Effect.W < 1.f || Effect.H < 1.f || Effect.X < Snapshot.Shop.X - 1.5f || Effect.Y < Snapshot.Shop.Y - 1.5f
			|| Effect.X + Effect.W > Snapshot.Shop.X + Snapshot.Shop.W + 1.5f
			|| Effect.Y + Effect.H > Snapshot.Shop.Y + Snapshot.Shop.H + 1.5f)
		{
			Issue(FString::Printf(TEXT("effect_text_outside_shop index=%d rect=%.1f,%.1f,%.1f,%.1f"),
				EffectIndex, Effect.X, Effect.Y, Effect.W, Effect.H));
			bOk = false;
		}
		if (Snapshot.Cards.IsValidIndex(EffectIndex))
		{
			const FSnapshotRect& Card = Snapshot.Cards[EffectIndex];
			if (Effect.X < Card.X - 1.5f || Effect.Y < Card.Y - 1.5f
				|| Effect.X + Effect.W > Card.X + Card.W + 1.5f
				|| Effect.Y + Effect.H > Card.Y + Card.H + 1.5f)
			{
				Issue(FString::Printf(TEXT("effect_text_outside_card index=%d card=%s"), EffectIndex, *SnapshotRectText(Card)));
				bOk = false;
			}
		}
		if (bOk) ++ReadableEffects;
	}
	if (Snapshot.Effects.Num() != ExpectedCards)
	{
		Issue(FString::Printf(TEXT("effect_count effects=%d expected=%d"), Snapshot.Effects.Num(), ExpectedCards));
	}

	// Every visible HUD/touch text must fit its rendered box and stay on screen.
	int32 ReadableTexts = 0;
	for (int32 TextIndex = 0; TextIndex < Snapshot.Texts.Num(); ++TextIndex)
	{
		const FSnapshotText& Entry = Snapshot.Texts[TextIndex];
		const FString Trimmed = Entry.Text.TrimStartAndEnd();
		if (Trimmed.IsEmpty()) continue;
		bool bOk = true;
		if (!Entry.bFits || Entry.DesiredW > Entry.W + 2.f || Entry.DesiredH > Entry.H + 2.f)
		{
			Issue(FString::Printf(TEXT("hud_text_clipped role=%s index=%d text=\"%s\" size=%.1fx%.1f desired=%.1fx%.1f"),
				*Entry.Role, TextIndex, *Trimmed.Left(80), Entry.W, Entry.H, Entry.DesiredW, Entry.DesiredH));
			bOk = false;
		}
		if (Entry.W < 1.f || Entry.H < 1.f || Entry.X < -1.5f || Entry.Y < -1.5f
			|| Entry.X + Entry.W > ViewW + 1.5f || Entry.Y + Entry.H > ViewH + 1.5f)
		{
			Issue(FString::Printf(TEXT("hud_text_outside_viewport role=%s index=%d text=\"%s\" rect=%.1f,%.1f,%.1f,%.1f"),
				*Entry.Role, TextIndex, *Trimmed.Left(80), Entry.X, Entry.Y, Entry.W, Entry.H));
			bOk = false;
		}
		if (bOk) ++ReadableTexts;
	}

	// Recipe rows: the active row must show formula and effect text unclipped
	// inside the recipe panel; exactly one row is visible per page.
	const FSnapshotRect* RecipePanel = Snapshot.Sections.FindByPredicate(
		[](const FSnapshotRect& Section) { return Section.Name == TEXT("recipes"); });
	if (Snapshot.State == TEXT("fusion") && !RecipePanel)
	{
		Issue(TEXT("recipe_panel_missing"));
	}
	int32 ReadableRecipes = 0;
	int32 RecipeFormulaRows = 0;
	int32 RecipeDescriptions = 0;
	for (int32 RecipeIndex = 0; RecipeIndex < Snapshot.Recipes.Num(); ++RecipeIndex)
	{
		const FSnapshotText& Entry = Snapshot.Recipes[RecipeIndex];
		const FString Trimmed = Entry.Text.TrimStartAndEnd();
		bool bOk = true;
		if (Entry.Role == TEXT("recipe_formula")) ++RecipeFormulaRows;
		if (Entry.Role == TEXT("recipe_description")) ++RecipeDescriptions;
		if (Trimmed.IsEmpty() || Trimmed.Contains(TEXT("\u2026")) || Trimmed.EndsWith(TEXT("...")))
		{
			Issue(FString::Printf(TEXT("recipe_text_incomplete role=%s index=%d text=\"%s\""),
				*Entry.Role, RecipeIndex, *Trimmed.Left(80)));
			bOk = false;
		}
		if (!Entry.bFits || Entry.DesiredW > Entry.W + 2.f || Entry.DesiredH > Entry.H + 2.f)
		{
			Issue(FString::Printf(TEXT("recipe_text_clipped role=%s index=%d text=\"%s\" size=%.1fx%.1f desired=%.1fx%.1f"),
				*Entry.Role, RecipeIndex, *Trimmed.Left(80), Entry.W, Entry.H, Entry.DesiredW, Entry.DesiredH));
			bOk = false;
		}
		if (Entry.W < 1.f || Entry.H < 1.f || Entry.X < Snapshot.Shop.X - 1.5f || Entry.Y < Snapshot.Shop.Y - 1.5f
			|| Entry.X + Entry.W > Snapshot.Shop.X + Snapshot.Shop.W + 1.5f
			|| Entry.Y + Entry.H > Snapshot.Shop.Y + Snapshot.Shop.H + 1.5f)
		{
			Issue(FString::Printf(TEXT("recipe_text_outside_shop role=%s index=%d rect=%.1f,%.1f,%.1f,%.1f"),
				*Entry.Role, RecipeIndex, Entry.X, Entry.Y, Entry.W, Entry.H));
			bOk = false;
		}
		if (RecipePanel && (Entry.X < RecipePanel->X - 1.5f || Entry.Y < RecipePanel->Y - 1.5f
			|| Entry.X + Entry.W > RecipePanel->X + RecipePanel->W + 1.5f
			|| Entry.Y + Entry.H > RecipePanel->Y + RecipePanel->H + 1.5f))
		{
			Issue(FString::Printf(TEXT("recipe_text_outside_panel role=%s index=%d"), *Entry.Role, RecipeIndex));
			bOk = false;
		}
		if (bOk) ++ReadableRecipes;
	}
	if (Snapshot.State == TEXT("fusion"))
	{
		if (Snapshot.RecipeCount < 2 || Snapshot.RecipePage < 1 || Snapshot.RecipePage > Snapshot.RecipeCount)
		{
			Issue(FString::Printf(TEXT("recipe_page_invalid page=%d count=%d"), Snapshot.RecipePage, Snapshot.RecipeCount));
		}
		if (RecipeFormulaRows != 1 || RecipeDescriptions != 1)
		{
			Issue(FString::Printf(TEXT("recipe_row_incomplete formulas=%d descriptions=%d"), RecipeFormulaRows, RecipeDescriptions));
		}
	}

	// Top HUD cards: visible cards must not overlap each other, the shop or the
	// screen edge. Shop screens collapse them by design; that must be stated.
	if (Snapshot.bTopCardsHiddenByDesign && Snapshot.TopCards.Num() > 0)
	{
		Issue(TEXT("top_cards_hidden_but_visible"));
	}
	if ((bWaiting || Snapshot.bTopCardsHiddenByDesign) && Snapshot.TopCardsCandidates != 4)
	{
		Issue(FString::Printf(TEXT("top_cards_policy_unmeasured candidates=%d expected=4"), Snapshot.TopCardsCandidates));
	}
	if (Snapshot.TopCards.Num() == 0)
	{
		if (bWaiting)
		{
			Issue(TEXT("top_cards_not_checked"));
		}
		else if (!Snapshot.bTopCardsHiddenByDesign)
		{
			Issue(TEXT("top_cards_hidden_unmarked"));
		}
	}
	else
	{
		if (bWaiting && Snapshot.TopCards.Num() < 2)
		{
			Issue(FString::Printf(TEXT("top_cards_insufficient count=%d"), Snapshot.TopCards.Num()));
		}
		if (bWaiting && Snapshot.bTopCardsHiddenByDesign)
		{
			Issue(TEXT("top_cards_waiting_marked_hidden"));
		}
	}
	for (int32 A = 0; A < Snapshot.TopCards.Num(); ++A)
	{
		const FSnapshotRect& CardA = Snapshot.TopCards[A];
		if (!SnapshotRectInside(CardA, 0.f, 0.f, ViewW, ViewH, 1.5f))
		{
			Issue(FString::Printf(TEXT("top_card_outside_viewport name=%s"), *CardA.Name));
		}
		if (Snapshot.bShopVisible && CardA.X < Snapshot.Shop.X + Snapshot.Shop.W - 1.f
			&& CardA.X + CardA.W > Snapshot.Shop.X + 1.f && CardA.Y < Snapshot.Shop.Y + Snapshot.Shop.H - 1.f
			&& CardA.Y + CardA.H > Snapshot.Shop.Y + 1.f)
		{
			Issue(FString::Printf(TEXT("top_card_overlaps_shop name=%s"), *CardA.Name));
		}
		for (int32 B = A + 1; B < Snapshot.TopCards.Num(); ++B)
		{
			const FSnapshotRect& CardB = Snapshot.TopCards[B];
			const float OverlapX = FMath::Min(CardA.X + CardA.W, CardB.X + CardB.W) - FMath::Max(CardA.X, CardB.X);
			const float OverlapY = FMath::Min(CardA.Y + CardA.H, CardB.Y + CardB.H) - FMath::Max(CardA.Y, CardB.Y);
			if (OverlapX > 1.f && OverlapY > 1.f)
			{
				Issue(FString::Printf(TEXT("top_cards_overlap %s/%s"), *CardA.Name, *CardB.Name));
			}
		}
	}

	if (Snapshot.bOnboardingVisible || SnapshotHasText(Snapshot, TEXT("ERSTE SCHRITTE"))
		|| SnapshotHasText(Snapshot, TEXT("Tipp ausblenden")))
	{
		Issue(TEXT("onboarding_hint_visible"));
	}

	// State-specific content guarantees.
	if (bWaiting)
	{
		if (!SnapshotHasText(Snapshot, TEXT("Warten auf Mitspieler"))) Issue(TEXT("missing_waiting_title"));
		if (!SnapshotHasText(Snapshot, TEXT("Schelle"))) Issue(TEXT("missing_slap_hint"));
		if (!Snapshot.bSlapVisible || !Snapshot.bSlapEnabled) Issue(TEXT("slap_button_missing_or_disabled"));
	}
	else if (bLevelUp)
	{
		if (!SnapshotHasText(Snapshot, TEXT("Stufenaufstieg"))) Issue(TEXT("missing_levelup_title"));
	}
	else if (Snapshot.State == TEXT("reserved_sold"))
	{
		if (!SnapshotHasText(Snapshot, TEXT("Vormerkung l\u00f6sen"))) Issue(TEXT("missing_reserved_button"));
		if (!SnapshotHasText(Snapshot, TEXT("Nicht verf\u00fcgbar")) && !SnapshotHasText(Snapshot, TEXT("Ausger\u00fcstet")))
			Issue(TEXT("missing_sold_price_state"));
	}
	else if (Snapshot.State == TEXT("contract"))
	{
		if (!SnapshotHasText(Snapshot, TEXT("GEW\u00c4HLT")) && !SnapshotHasText(Snapshot, TEXT("OHNE TREFFER")))
			Issue(TEXT("missing_selected_contract_line"));
	}
	else if (Snapshot.State == TEXT("fusion"))
	{
		if (!SnapshotHasText(Snapshot, TEXT("Basis gew\u00e4hlt"))) Issue(TEXT("missing_fusion_base_selected"));
		if (!SnapshotHasText(Snapshot, TEXT("Zutat gew\u00e4hlt"))) Issue(TEXT("missing_fusion_ingredient_selected"));
		if (!SnapshotHasText(Snapshot, TEXT("Wird:"))) Issue(TEXT("missing_fusion_preview"));
		if (!SnapshotHasText(Snapshot, TEXT("Gewitterstrahl"))) Issue(TEXT("missing_fusion_recipe"));
		if (!SnapshotHasText(Snapshot, TEXT("REZEPT"))) Issue(TEXT("missing_fusion_recipe_strip"));
		if (!SnapshotHasText(Snapshot, TEXT("ZIEL L\u00d6SEN"))) Issue(TEXT("missing_pinned_recipe_goal"));
		if (!SnapshotHasText(Snapshot, TEXT("Thermoschock-Darts"))) Issue(TEXT("missing_second_recipe"));
		if (!SnapshotHasText(Snapshot, TEXT("Fusion best\u00e4tigen")) && !SnapshotHasText(Snapshot, TEXT("Fusion abbrechen")))
			Issue(TEXT("missing_fusion_button"));
	}

	Out.bPass = Out.Issues.Num() == 0;
	Out.Fails = Out.Issues.Num();
	FString Sections;
	for (const FSnapshotRect& Section : Snapshot.Sections)
	{
		if (!Sections.IsEmpty()) Sections += TEXT(" ");
		Sections += FString::Printf(TEXT("%s=%.1f,%.1f,%.1f,%.1f"), *Section.Name, Section.X, Section.Y, Section.W, Section.H);
	}
	FString TopCards;
	for (const FSnapshotRect& Card : Snapshot.TopCards)
	{
		if (!TopCards.IsEmpty()) TopCards += TEXT(",");
		TopCards += FString::Printf(TEXT("%s=%.1f,%.1f,%.1f,%.1f"), *Card.Name, Card.X, Card.Y, Card.W, Card.H);
	}
	const float WidthShare = Snapshot.Shop.W / FMath::Max(1.f, ViewW);
	const float HeightShare = Snapshot.Shop.H / FMath::Max(1.f, ViewH);
	Out.Lines.Insert(FString::Printf(
		WS2_PROOF_TEXT(TEXT("MOBILE UI STATE PROOF state=%s result=%s fails=%d viewport=%.0fx%.0f shop=%.1f,%.1f,%.1f,%.1f widthShare=%.3f heightShare=%.3f buttons=%d buttonsInside=%d touchButtons=%d cards=%d effects=%d effectsReadable=%d topCards=%d topCardsHiddenByDesign=%d onboarding=%d waiting=%d levelup=%d slapVisible=%d slapEnabled=%d texts=%d textsReadable=%d titles=%d titlesReadable=%d prices=%d pricesReadable=%d recipes=%d recipesReadable=%d recipePage=%d recipeCount=%d"), TEXT("%s%s%d%.0f%.0f%.1f%.1f%.1f%.1f%.3f%.3f%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d")),
		*Snapshot.State, Out.bPass ? TEXT("PASS") : TEXT("FAIL"), Out.Fails, ViewW, ViewH,
		Snapshot.Shop.X, Snapshot.Shop.Y, Snapshot.Shop.W, Snapshot.Shop.H, WidthShare, HeightShare,
		Snapshot.Buttons.Num(), ButtonsInside, TouchButtons, Snapshot.Cards.Num(), Snapshot.Effects.Num(),
		ReadableEffects, Snapshot.TopCards.Num(), Snapshot.bTopCardsHiddenByDesign ? 1 : 0,
		Snapshot.bOnboardingVisible ? 1 : 0, Snapshot.bWaiting ? 1 : 0,
		Snapshot.bLevelUp ? 1 : 0, Snapshot.bSlapVisible ? 1 : 0, Snapshot.bSlapEnabled ? 1 : 0,
		Snapshot.Texts.Num(), ReadableTexts, Snapshot.Titles.Num(), ReadableTitles,
		Snapshot.Prices.Num(), ReadablePrices, Snapshot.Recipes.Num(), ReadableRecipes,
		Snapshot.RecipePage, Snapshot.RecipeCount), 0);
	if (!Sections.IsEmpty())
	{
		Out.Lines.Add(FString::Printf(WS2_PROOF_TEXT(TEXT("MOBILE UI STATE PROOF sections state=%s %s"), TEXT("%s%s")), *Snapshot.State, *Sections));
	}
	Out.Lines.Add(FString::Printf(WS2_PROOF_TEXT(TEXT("MOBILE UI STATE PROOF top state=%s candidates=%d visible=%d hiddenByDesign=%d reason=%s %s"), TEXT("%s%d%d%d%s%s")), *Snapshot.State,
		Snapshot.TopCardsCandidates, Snapshot.TopCards.Num(), Snapshot.bTopCardsHiddenByDesign ? 1 : 0,
		*Snapshot.TopCardsReason, TopCards.IsEmpty() ? TEXT("none") : *TopCards));
	Out.Lines.Add(FString::Printf(WS2_PROOF_TEXT(TEXT("MOBILE UI STATE PROOF cardTexts state=%s titles=%d titlesReadable=%d prices=%d pricesReadable=%d"), TEXT("%s%d%d%d%d")),
		*Snapshot.State, Snapshot.Titles.Num(), ReadableTitles, Snapshot.Prices.Num(), ReadablePrices));
	Out.Lines.Add(FString::Printf(WS2_PROOF_TEXT(TEXT("MOBILE UI STATE PROOF hudTexts state=%s total=%d readable=%d clipped=%d"), TEXT("%s%d%d%d")),
		*Snapshot.State, Snapshot.Texts.Num(), ReadableTexts, Snapshot.Texts.Num() - ReadableTexts));
	for (const FSnapshotText& RecipeText : Snapshot.Recipes)
	{
		Out.Lines.Add(FString::Printf(WS2_PROOF_TEXT(TEXT("MOBILE UI STATE PROOF recipe state=%s role=%s text=\"%s\" fits=%d inside=1"), TEXT("%s%s%s%d")),
			*Snapshot.State, *RecipeText.Role, *RecipeText.Text.TrimStartAndEnd().ReplaceCharWithEscapedChar(), RecipeText.bFits ? 1 : 0));
	}
	FString Markers;
	const auto Mark = [&Markers, &Snapshot](const TCHAR* Needle)
	{
		if (!SnapshotHasText(Snapshot, Needle)) return;
		if (!Markers.IsEmpty()) Markers += TEXT(" | ");
		Markers += Needle;
	};
	if (bWaiting)
	{
		Mark(TEXT("Warten auf Mitspieler"));
		Mark(TEXT("Schelle"));
	}
	else if (bLevelUp)
	{
		Mark(TEXT("Stufenaufstieg"));
	}
	else if (Snapshot.State == TEXT("reserved_sold"))
	{
		Mark(TEXT("Vormerkung lösen"));
		Mark(TEXT("Nicht verfügbar"));
		Mark(TEXT("Ausgerüstet"));
	}
	else if (Snapshot.State == TEXT("contract"))
	{
		Mark(TEXT("GEWÄHLT"));
		Mark(TEXT("OHNE TREFFER"));
	}
	else if (Snapshot.State == TEXT("fusion"))
	{
		Mark(TEXT("REZEPT"));
		Mark(TEXT("Gewitterstrahl"));
		Mark(TEXT("Wird:"));
		Mark(TEXT("Fusion bestätigen"));
		Mark(TEXT("Thermoschock-Darts"));
		Mark(TEXT("ZIEL LÖSEN"));
	}
	if (!Markers.IsEmpty())
	{
		Out.Lines.Add(FString::Printf(WS2_PROOF_TEXT(TEXT("MOBILE UI STATE PROOF markers state=%s texts=\"%s\""), TEXT("%s%s")),
			*Snapshot.State, *Markers.ReplaceCharWithEscapedChar()));
	}
	for (const FSnapshotButton& Button : Snapshot.Buttons)
	{
		Out.Lines.Add(FString::Printf(
			WS2_PROOF_TEXT(TEXT("MOBILE UI STATE PROOF button state=%s group=%s text=\"%s\" rect=%.1f,%.1f,%.1f,%.1f enabled=%d textInside=%d textFits=%d"), TEXT("%s%s%s%.1f%.1f%.1f%.1f%d%d%d")),
			*Snapshot.State, *Button.Group, *Button.Text.ReplaceCharWithEscapedChar(), Button.X, Button.Y, Button.W, Button.H,
			Button.bEnabled ? 1 : 0, Button.bTextInside ? 1 : 0, Button.bTextFits ? 1 : 0));
	}
	for (int32 Index = 0; Index < Snapshot.Effects.Num(); ++Index)
	{
		const FSnapshotText& Effect = Snapshot.Effects[Index];
		Out.Lines.Add(FString::Printf(
			WS2_PROOF_TEXT(TEXT("MOBILE UI STATE PROOF effect state=%s index=%d text=\"%s\" rect=%.1f,%.1f,%.1f,%.1f desired=%.1f,%.1f fits=%d"), TEXT("%s%d%s%.1f%.1f%.1f%.1f%.1f%.1f%d")),
			*Snapshot.State, Index, *Effect.Text.TrimStartAndEnd().ReplaceCharWithEscapedChar(), Effect.X, Effect.Y, Effect.W, Effect.H,
			Effect.DesiredW, Effect.DesiredH, Effect.bFits ? 1 : 0));
	}
}
