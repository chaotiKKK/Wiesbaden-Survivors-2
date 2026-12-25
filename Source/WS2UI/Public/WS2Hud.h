#pragma once

#include "Brushes/SlateImageBrush.h"
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "WS2HudLayout.h"
#include "WS2RunState.h"

namespace WS2 { struct FWeaponDef; }

class SBox;
class SBorder;
class SButton;
class SEditableTextBox;
class SHorizontalBox;
class SWS2ShopCompareBox;
class SScrollBox;
class STextBlock;
class SVerticalBox;
class UTexture2D;

struct FWS2AbilityScreenPath
{
	TArray<FVector2f> Points;
	FLinearColor Tint = FLinearColor::White;
	FString Label;
	FBox2D LabelSubjectBounds = FBox2D(ForceInit);
	bool bAccent = false;
	bool bLocal = false;
	bool bBossGuideArrow = false;
	int32 BossSerial = 0;
	/** Encoded WS2Danger::EKind + 1 for off-screen danger arrows; 0 = normal path. */
	int32 DangerKind = 0;
	/** WS2Danger::EPattern index: picks dashed/solid stroke and label pips. */
	int32 DangerPattern = 0;
};

enum class EWS2AbilityPathLayer : uint8
{
	World,
	ScreenEdge,
	LocalBlade,
	All
};

struct FWS2DamageNumberView
{
	FVector2D ViewportPosition = FVector2D::ZeroVector;
	float Amount = 0.f;
	float Radius = 12.f;
	float Age = 0.f;
	bool bCrit = false;
	int32 Hits = 1;
};

DECLARE_DELEGATE_TwoParams(FWS2GatherAbilityPaths, TArray<FWS2AbilityScreenPath>&, EWS2AbilityPathLayer);
DECLARE_DELEGATE_OneParam(FWS2GatherDamageNumbers, TArray<FWS2DamageNumberView>&);
DECLARE_DELEGATE_OneParam(FWS2PickShop, int32);
DECLARE_DELEGATE_TwoParams(FWS2FuseShop, int32, int32);
DECLARE_DELEGATE_OneParam(FWS2ChooseWaveContract, int32);
DECLARE_DELEGATE_OneParam(FWS2SaveRunReport, FString&);

/** Pure shop-card labels and rank colors; shared by the HUD and its tests. */
namespace WS2HudStyle
{
	WS2UI_API FLinearColor ShopRankColor(int32 Rank);
	WS2UI_API const TCHAR* ShopRarityName(int32 Rank);
	WS2UI_API FString WeaponCardKind(int32 OfferTier, int32 CurrentWeaponTier);
	/** Card label incl. hero-bound secondary weapons and synergy picks. */
	WS2UI_API FString WeaponOfferKind(const WS2::FWeaponDef& Weapon, int32 OfferTier, int32 CurrentWeaponTier, bool bSynergyWeapon);
	/** Existing starter texture used when a weapon ships without its own catalog icon. */
	WS2UI_API FString WeaponFallbackIconId(const FString& WeaponId);
	/** Readable color tint for the fallback icon; white when no fallback is needed. */
	WS2UI_API FLinearColor WeaponFallbackIconTint(const FString& WeaponId);
	/** Damage, cooldown and effect line for a weapon card, with upgrade comparison. */
	WS2UI_API FString WeaponOfferEffect(const WS2::FWeaponDef& Weapon, int32 OfferTier, int32 CurrentWeaponTier);
	/** HUD text of the secondary slot: name plus "Bereit" or remaining seconds. */
	WS2UI_API FString SecondaryWeaponStateText(const FString& Name, float CooldownLeft, bool bReady);
	/** 0..1 readiness fill of the secondary slot bar. */
	WS2UI_API float SecondaryWeaponCharge(float CooldownLeft, float CooldownLength, bool bReady);
	/** First-run hints: movement, shop, safe zone and secondary weapon. */
	WS2UI_API FString OnboardingHint(bool bMobile, const FString& MovementShortcut, const FString& SecondaryWeaponName);
	/** Seconds the first-run card stays open in active play before it folds away. */
	inline constexpr float OnboardingAutoHideSeconds = 8.f;
	/** Short reminder shown in the first shop. */
	WS2UI_API FString FirstShopHint();
	/** Goal and progress line on the result panel. */
	WS2UI_API FString DefeatGoalSummary(int32 ProfileLevel, int32 BestWave, const FString& NextArenaName,
		int32 NextArenaLevel, bool bBrandmauer);
	/** Best weapon line on the result panel. */
	WS2UI_API FString BestWeaponSummary(const FString& BestWeaponName, double Damage, const FString& CurrentWeaponName);
	/** Short build line for the shop: primary, secondary, fusion goal and donors. */
	WS2UI_API FString BuildSummary(const FString& PrimaryWeapon, int32 PrimaryTier, const FString& SecondaryWeapon,
		const FString& FusionGoalName, int32 DonorCount);
	/** One-line fusion overview: ready, started and open recipes. */
	WS2UI_API FString FusionOverview(const TArray<FWS2FusionRecipeView>& Recipes, bool bFusionEnabled);
	/** Mobile recipe strip line; names missing partners in every open state. */
	WS2UI_API FString MobileFusionRecipeLine(const FWS2FusionRecipeView& Recipe);
	/** Wrap width for the mobile "Danach:" row: full panel width minus insets and row padding. */
	WS2UI_API float MobileRecipeGainsWrapWidth(float ShopPanelWidth);
	/** Fusion decision help for one shop offer, derived from the real recipes and owned slots. */
	struct WS2UI_API FWS2OfferFusionInfo
	{
		/** Headline: "FUSION MIT DEINER WAFFE", "FUSIONSBASIS" or "FUSIONSZUTAT". */
		FString Tag;
		/** "Wird <Name> · Danach: <gains>" from the same recipe preview as the real fusion. */
		FString Preview;
		/** "Fehlt nur noch: <Name>" or "Fehlt: <Name, Name>"; empty when the fusion is ready. */
		FString Missing;
		FString RecipeId;
		bool bMatched = false;
		bool bReady = false;
		bool bWithOwnedWeapon = false;
		bool bMatchesGoal = false;
	};
	WS2UI_API FWS2OfferFusionInfo DescribeOfferFusion(const FString& OfferId, int32 OfferTier,
		const TArray<FWS2ShopWeaponSlot>& Slots, bool bFusionEnabled,
		const FString& GoalRecipeId = FString());
	/** Build guidance for a level-up card: what it strengthens, what is weak now. */
	struct WS2UI_API FLevelOfferGuide
	{
		FString Tag;
		bool bWeak = false;
	};
	WS2UI_API FLevelOfferGuide EvaluateLevelOffer(const FString& StatId, int32 PriorPicks,
		const TArray<FWS2FusionRecipeView>& Recipes, const TArray<FWS2ShopWeaponSlot>& Slots);
	/** Maximum simultaneous floating damage numbers painted by the HUD. */
	WS2UI_API int32 DamageNumberDrawLimit();
	/** Short build tip shown in the shop header. */
	WS2UI_API FString ShopBuildHelp(bool bFusionEnabled);
	/** One "aktuell → nach dem Kauf" line: "Schaden: 20 % → 30 % (+10 %)" / "(unverändert)". */
	WS2UI_API FString FormatOfferCompareLine(const FWS2OfferCompareRow& Row);
	/** 0 neutral/new, 1 improvement, 2 drawback, 3 unchanged. */
	WS2UI_API int32 OfferCompareKind(const FWS2OfferCompareRow& Row);
	/** Upcoming boss phase-switch HP fractions (0..1) not reached yet. */
	WS2UI_API TArray<float> BossPhaseMarksForThresholds(const TArray<float>& PhaseAt, int32 BossPhase);
	/** Caption under the boss bar: next switch threshold or "LETZTE PHASE". */
	WS2UI_API FString BossPhaseCaptionForThresholds(const TArray<float>& PhaseAt, int32 BossPhase);
	/** Upcoming switch marks of the active boss named in the HUD state. */
	WS2UI_API TArray<float> BossPhaseMarksFor(const FWS2RunState& State);
	/** Caption of the active boss named in the HUD state. */
	WS2UI_API FString BossPhaseCaptionFor(const FWS2RunState& State);
	/** "SAMMLUNG · x von y entdeckt"; y is the number of real recipes shown. */
	WS2UI_API FString FusionCollectionSummary(const TArray<FWS2FusionRecipeView>& Recipes, const TArray<FString>& DiscoveredIds);
	/** True when the profile has built this recipe. */
	WS2UI_API bool IsFusionRecipeDiscovered(const FWS2FusionRecipeView& Recipe, const TArray<FString>& DiscoveredIds);
}

/** Minimal slice HUD: HP, wave clock, materials, kills, enemy count, FPS. */
class WS2UI_API SWS2Hud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWS2Hud)
		: _MobileLayout(false)
	{}
		SLATE_ARGUMENT(bool, MobileLayout)
		SLATE_ARGUMENT(TSharedPtr<FWS2RunState>, State)
		SLATE_ATTRIBUTE(TOptional<FVector2D>, LocalPlayerMarker)
		SLATE_ATTRIBUTE(TOptional<FVector2D>, LocalPlayerHead)
		SLATE_ATTRIBUTE(FText, MaterialPickup)
		SLATE_ATTRIBUTE(FText, AbilityShortcut)
		SLATE_ATTRIBUTE(FText, EvadeShortcut)
		SLATE_ATTRIBUTE(FText, MovementShortcut)
		SLATE_EVENT(FWS2GatherAbilityPaths, GatherAbilityPaths)
		SLATE_EVENT(FWS2GatherDamageNumbers, GatherDamageNumbers)
		SLATE_EVENT(FWS2PickShop, OnPickShop)
		SLATE_EVENT(FWS2PickShop, OnToggleShopReservation)
		SLATE_EVENT(FWS2PickShop, OnRecycleShopWeapon)
		SLATE_EVENT(FWS2FuseShop, OnFuseShopWeapons)
		SLATE_EVENT(FSimpleDelegate, OnRerollShop)
		SLATE_EVENT(FWS2ChooseWaveContract, OnChooseWaveContract)
		SLATE_EVENT(FSimpleDelegate, OnSkipShop)
		SLATE_EVENT(FSimpleDelegate, OnSkipFirstSteps)
		SLATE_EVENT(FSimpleDelegate, OnRestartRun)
		SLATE_EVENT(FSimpleDelegate, OnLeaveRun)
		SLATE_EVENT(FWS2SaveRunReport, OnSaveCopyRunReport)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	FString GetShopProofSummary() const;
	bool IsShopInventoryOpen() const;
	bool IsMobileLayout() const { return bMobileLayout; }
	/** Bottom edge of the top-center HUD card stack as a fraction of the viewport height. */
	float GetTopHudStackBottomFraction() const;
	/** Keeps the right footer end clear while the viewport LAN chat button is offered. */
	void SetLanChatCornerVisible(bool bVisible);
	/** Tells the mobile HUD where the active touch profile sits so cards stay clear. */
	void SetMobileTouchHudParams(const WS2HudLayout::FMobileTouchHudParams& Params);
	/** Number of fusion recipe pages in the mobile pager (runtime, also in Shipping). */
	int32 GetMobileRecipeCount() const;
	/** Visibility rules of the saved HUD profile (Full / Compact / Minimal). */
	bool IsFpsLineVisible() const;
	bool IsBuildBarVisible() const;
	bool IsOnboardingHintVisible() const;
	bool IsWavePreviewVisible() const;
	/** True while the tip card itself is on screen (tips allowed and not auto-folded). */
	bool IsOnboardingCardVisible() const;
	/** True after the auto-fold when the tip can be opened again from the left card. */
	bool IsOnboardingRecallVisible() const;
	/** Opens the tip card again and keeps it open until the player hides it. */
	void ReopenOnboardingHint();
	/** Guided first minutes: one-sentence card outside the shop and compact strip inside. */
	bool IsGuidedFirstStepsCardVisible() const;
	bool IsGuidedFirstStepsShopVisible() const;
	FText GuidedFirstStepsHeaderText() const;
	FText GuidedFirstStepsText() const;
	FText GuidedFirstStepsShopText() const;
	float GuidedFirstStepsProgressValue() const;
#if !UE_BUILD_SHIPPING
	bool IsGuidedFirstStepsCardVisibleForTest() const { return IsGuidedFirstStepsCardVisible(); }
	bool IsGuidedFirstStepsShopVisibleForTest() const { return IsGuidedFirstStepsShopVisible(); }
	FString GetGuidedFirstStepsHeaderForTest() const { return GuidedFirstStepsHeaderText().ToString(); }
	FString GetGuidedFirstStepsTextForTest() const { return GuidedFirstStepsText().ToString(); }
	FString GetGuidedFirstStepsShopTextForTest() const { return GuidedFirstStepsShopText().ToString(); }
	float GetGuidedFirstStepsProgressForTest() const { return GuidedFirstStepsProgressValue(); }
	bool IsGuidedFirstStepsSkipBoundForTest() const { return OnSkipFirstSteps.IsBound(); }
#endif
#if !UE_BUILD_SHIPPING
	bool IsOnboardingCardVisibleForTest() const { return IsOnboardingCardVisible(); }
	bool IsOnboardingRecallVisibleForTest() const { return IsOnboardingRecallVisible(); }
	void AdvanceOnboardingForTest(float DeltaSeconds) { AdvanceOnboardingHint(DeltaSeconds); }
	/** Dev-only handles for the real-pointer shop click test and preview bounds. */
	TSharedPtr<SButton> GetShopPurchaseButton(int32 Index) const { return ShopPurchaseButtons.IsValidIndex(Index) ? ShopPurchaseButtons[Index] : nullptr; }
	TSharedPtr<SButton> GetShopReservationButton(int32 Index) const { return ShopReservationButtons.IsValidIndex(Index) ? ShopReservationButtons[Index] : nullptr; }
	TSharedPtr<SButton> GetShopRerollButton() const { return ShopRerollButton; }
	TSharedPtr<SButton> GetShopReadyButton() const { return ShopReadyButton; }
	TSharedPtr<SBox> GetPreviewCard() const { return LayoutPreviewCard; }
	/** Dev-only handles for the rendered mobile non-default state proof. */
	void GetMobileProofSectionWidgets(TArray<TPair<FString, TSharedPtr<SWidget>>>& Out) const;
	void GetMobileProofTopCardWidgets(TArray<TPair<FString, TSharedPtr<SWidget>>>& Out) const;
	void GetMobileProofCardWidgets(TArray<TSharedPtr<SWidget>>& Out) const;
	void GetMobileProofEffectTexts(TArray<TSharedPtr<STextBlock>>& Out) const;
	void GetMobileProofTitleTexts(TArray<TSharedPtr<STextBlock>>& Out) const;
	void GetMobileProofPriceTexts(TArray<TSharedPtr<STextBlock>>& Out) const;
	void GetMobileProofRecipeTexts(TArray<TPair<FString, TSharedPtr<STextBlock>>>& Out) const;
	TSharedPtr<SWidget> GetMobileProofShopWidget() const { return ShopPanelWidget; }
	TSharedPtr<SWidget> GetMobileProofRecipePanel() const { return LayoutShopRecipePanel; }
	TSharedPtr<SButton> GetShopFuseButton() const { return ShopFuseButton; }
	TSharedPtr<SButton> GetShopFusionGoalButton(int32 Index) const { return ShopFusionGoalButtons.IsValidIndex(Index) ? ShopFusionGoalButtons[Index] : nullptr; }
	TSharedPtr<SButton> GetShopFusionPrevButton() const { return ShopFusionPrevButton; }
	TSharedPtr<SButton> GetShopFusionNextButton() const { return ShopFusionNextButton; }
	TSharedPtr<SButton> GetShopInventoryButton(int32 Slot) const { return ShopInventoryButtons.IsValidIndex(Slot) ? ShopInventoryButtons[Slot] : nullptr; }
	bool IsMobileFusionSelectionActive() const { return bFusionSelection; }
	int32 GetMobileRecipePage() const { return ClampMobileRecipePage(); }
	FString GetMobileRecipeNameForPage(int32 Page) const;
	FString GetMobileFusionGoalId() const { return FusionGoalId; }
	bool IsPrimaryUpgradeBadgeVisible() const;
	bool IsSecondaryUpgradeBadgeVisible() const;
	bool IsPartyPanelVisible() const;
	FString GetPartyRowLineForTest(int32 Index) const;
	FLinearColor GetPartyRowColorForTest(int32 Index) const;
	bool IsCoopSignalBannerVisible() const;
	FString GetCoopSignalBannerTextForTest() const;
	FString GetCoopSignalBannerSublineForTest() const;
	FLinearColor GetCoopSignalBannerColorForTest() const;
	bool IsPartyStatusVisibleInWaiting() const;
	FString GetPartyStatusTextForTest() const;
	/** The painted texts below are built by the same getters the HUD uses. */
	FString GetStatusTextForTest() const;
	FString GetBossTextForTest() const;
	FString GetBuildBuffsTextForTest() const;
	FString GetFpsTextForTest() const;
	FString GetMaterialsTextForTest() const;
	FString GetUpgradeBannerDetailTextForTest() const;
	FString GetWavePreviewHeadlineTextForTest() const;
	FString GetWavePreviewDetailTextForTest() const;
	/** Rebuild counts of the memoized HUD texts: 0 status, 1 boss, 2 buffs, 3 fps, 4 materials, 5 upgrade detail, 6/7 preview. */
	int32 GetTextMemoRebuildCountForTest(int32 Index) const;
	bool IsFlowCalloutVisible() const;
	FString GetFlowCalloutTextForTest() const;
	FString GetFlowCalloutSublineForTest() const;
	FLinearColor GetFlowCalloutColorForTest() const;
	bool IsArenaIntroVisible() const;
	FString GetArenaIntroTitleForTest() const;
	FString GetArenaIntroSublineForTest() const;
	FString GetArenaIntroRuleForTest() const;
	FString GetArenaRuleLineForTest() const;
	FLinearColor GetArenaIntroColorForTest() const;
	FString GetArenaMoodLineForTest() const;
	FLinearColor GetArenaMoodColorForTest() const;
	FString GetRunProgressTextForTest() const;
	float GetRunProgressFractionForTest() const;
	FString GetResultProgressTextForTest() const;
	FString GetResultSummaryTextForTest() const;
	FString GetResultReportSummaryTextForTest() const;
	FString GetResultReportSummaryDisplayTextForTest() const;
	float GetResultReportSummaryDisplayHeightForTest() const;
	FString GetResultReportActionLabelForTest() const;
	/** Wrapped result strings exactly as the result panel renders them. */
	FString GetResultProgressDisplayTextForTest() const;
	FString GetResultSummaryDisplayTextForTest() const;
	/** Damage-per-source overview exactly as the result panel renders it (empty without data). */
	FString GetResultDamageBreakdownTextForTest() const;
	/** Arranged widgets of the damage-per-source block, for layout assertions. */
	TSharedPtr<STextBlock> GetResultDamageBreakdownHeadingWidgetForTest() const;
	TSharedPtr<STextBlock> GetResultDamageBreakdownTextWidgetForTest() const;
	TSharedPtr<SWidget> GetDeathCoachWidgetForTest() const;
	TSharedPtr<SWidget> GetResultPanelWidgetForTest() const;
	TSharedPtr<SScrollBox> GetResultScrollWidgetForTest() const;
	/** Boss phase marks and caption painted on the boss bar. */
	TArray<float> GetBossPhaseMarksForTest() const;
	FString GetBossPhaseMarkTextForTest() const;
	/** Fusion preview with the currently pending selection. */
	FString GetFusionPreviewTextForTest() const;
	void SetPendingFusionForTest(int32 Target, int32 Source);
	FString GetFusionCollectionSummaryForTest() const;
	/** Rendered "aktuell → nach Kauf" lines of the real card widget (desktop, mobile and screenreader). */
	int32 GetShopCompareRowCountForTest(int32 Index) const;
	FString GetShopCompareLineForTest(int32 Index, int32 Row) const;
	FString GetShopCardAccessibleTextForTest(int32 Index) const;
	/** Mobile recipe row: "Danach:" text and whether it wraps instead of clipping. */
	FString GetMobileRecipeGainsTextForTest() const;
	bool MobileRecipeGainsWrapEnabledForTest() const;
	/** Shop card fusion lines (headline, preview, missing) and the real widgets behind them. */
	FString GetShopFusionTagForTest(int32 Index) const;
	FString GetShopFusionPreviewForTest(int32 Index) const;
	FString GetShopFusionMissingForTest(int32 Index) const;
	TSharedPtr<STextBlock> GetShopFusionTagWidgetForTest(int32 Index) const;
	TSharedPtr<STextBlock> GetShopFusionPreviewWidgetForTest(int32 Index) const;
	TSharedPtr<STextBlock> GetShopFusionMissingWidgetForTest(int32 Index) const;
	/** Real Slate widgets and viewport override for geometry layout tests. */
	static void SetLogicalViewportForTest(const FVector2D& Size);
	TSharedPtr<SWidget> GetShopPanelWidgetForTest() const { return ShopPanelWidget; }
	TSharedPtr<SScrollBox> GetShopCardsRegionWidgetForTest() const;
	TSharedPtr<SWidget> GetShopCardsRowWidgetForTest() const;
	TSharedPtr<SWidget> GetShopCardWidgetForTest(int32 Index) const;
	TSharedPtr<STextBlock> GetShopCompareRowWidgetForTest(int32 Index, int32 Row) const;
	TSharedPtr<SWidget> GetMobileRecipeGainsWidgetForTest() const { return ShopRecipeGainsText; }
	TSharedPtr<SWidget> GetMobileRecipePanelWidgetForTest() const { return LayoutShopRecipePanel; }
	void UpdateShopCardsScrollLimitForTest();
	float GetShopCardsHeightLimitForTest() const { return ShopCardsHeightLimit; }
	float GetShopCardsRowMinHeightForTest() const { return ShopCardsRowMinHeight; }
#endif
	void AddMaterialFlight(FVector2D ViewportPosition, int32 Amount);
	void ClearMaterialFlights();
	/** Starts or extends the HUD paint clock for a new damage number. */
	void NotifyDamageNumber();
	void UpdateOverlayFocus(int32 UserIndex);
	bool CloseShopInventory();
	void PlayShopSlapFlash();
	/** Starts the local player-hurt flash in the colour of the damage source. */
	void PlayHurtFlash(float Severity, const FLinearColor& Tint);

private:
	/** Inputs of the fusion goal text; a text rebuilds only when these change. */
	struct FFusionGoalKey
	{
		bool bHasState = false;
		bool bFound = false;
		FString GoalId;
		FString Name;
		int32 Progress = 0;
		int32 Total = 0;
		bool bReady = false;
		bool bNearlyReady = false;
		FString Missing;
	};
	/** One buff chip as displayed: label plus the shown tenths of a second. */
	struct FBuildBuffKey
	{
		FString Label;
		int32 Tenths = 0;
	};
	struct FMaterialFlight
	{
		FVector2D ViewportPosition;
		double StartedAt;
		int32 Count;
		mutable bool bTracedFlight = false;
		mutable bool bTracedArrival = false;
	};
	int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	int32 PaintHurtOverlay(FSlateWindowElementList& OutDrawElements, const FGeometry& Geometry, int32 LayerId) const;
	int32 PaintPerfectEvade(FSlateWindowElementList& OutDrawElements, const FGeometry& Geometry, int32 LayerId, double Now) const;
	int32 PaintDamageNumbers(FSlateWindowElementList& OutDrawElements, const FGeometry& Geometry, int32 LayerId) const;
	void WriteHudLayoutTrace(const FString& Path, const FGeometry& RootGeometry) const;
	FVector2D LogicalViewportSize() const;
	float MobileTouchTopLeftShift() const;
	float MobileTouchStackRightInset() const;
	float MobileTouchStackReserve() const;
	float ResponsiveMobileWidth(float Preferred, float Fraction) const;
	float ResponsiveMobileShopWidth() const;
	EActiveTimerReturnType AdvanceTransientEffects(double CurrentTime, float DeltaTime);
	void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	void RebuildSynergyHintRows();
	void RebuildWeaponRows();
	void AdvanceOnboardingHint(float DeltaSeconds);
	bool IsGuidedFirstStepsVisible() const;
	void RequestTransientPaint();
	float OnboardingVisibleSeconds = 0.f;
	bool bOnboardingAutoDismissed = false;
	bool bOnboardingUserReopened = false;
	double ShopSlapFlashAt = -1.0;
	FLinearColor HurtTint = FLinearColor(0.86f, 0.06f, 0.05f);
	float HurtSeverity = 0.f;
	double HurtStartedAt = -1.0;
	mutable double PerfectEvadeBannerAt = -1.0;
	mutable float LastAdrenalineSecondsLeft = -1.f;
	float LastResponsiveLayoutScale = -1.f;
	TArray<FMaterialFlight, TInlineAllocator<8>> MaterialFlights;
	TSharedPtr<STextBlock> MaterialCounter;
	bool bTransientTimerActive = false;

	// Test-only anchors for the rendered evade HUD check. The proof samples these
	// actual widget rectangles; it does not scan for colours or text rows.
	TSharedPtr<SBox> LayoutCard;
	TSharedPtr<SVerticalBox> LayoutFlowRow;
	TSharedPtr<SVerticalBox> LayoutBuildBar;
	TSharedPtr<SVerticalBox> LayoutSynergyHints;
	TSharedPtr<SVerticalBox> LayoutWeaponRows;
	FString BuiltSynergyHint;
	FString BuiltWeaponName;
	FString BuiltFusionGains;
	bool bSynergyRowsBuilt = false;
	bool bWeaponRowsBuilt = false;
	TSharedPtr<SBox> LayoutPreviewCard;
	TSharedPtr<SBox> LayoutPreviewButtons;
	TSharedPtr<SBox> LayoutTopStack;
	TSharedPtr<SBox> LayoutWaveCard;
	TSharedPtr<SVerticalBox> LayoutPartyPanel;
	TSharedPtr<SBox> LayoutStatCard;
	TSharedPtr<SBox> LayoutShopHeader;
	TSharedPtr<SBorder> LayoutShopPreview;
	TSharedPtr<SWidget> LayoutShopCardsRow;
	TSharedPtr<SScrollBox> LayoutShopCardsScroll;
	/** Local design height where the cards region scrolls; 0 leaves cards uncapped. */
	float ShopCardsHeightLimit = 0.f;
	/** Minimum height of every shop card: the normal row height, or the four-row equivalent once extra rows cap the region. */
	float ShopCardsRowMinHeight = 0.f;
	TSharedPtr<SWidget> LayoutShopInventory;
	TSharedPtr<SWidget> LayoutShopFusionInfoRow;
	TSharedPtr<SWidget> LayoutShopRecipePanel;
	TSharedPtr<SWidget> LayoutShopSlotsRow;
	TSharedPtr<SWidget> LayoutShopFooter;
	TSharedPtr<SBox> LayoutDeathCoach;
	TSharedPtr<SBorder> LayoutResultPanel;
	TSharedPtr<SScrollBox> LayoutResultScroll;
	TSharedPtr<STextBlock> LayoutDamageHeading;
	TSharedPtr<STextBlock> LayoutDamageText;
	TSharedPtr<STextBlock> LayoutDeathCause;
	TSharedPtr<STextBlock> LayoutDeathTip;
	TSharedPtr<SVerticalBox> LayoutDodgeRow;
	TSharedPtr<SBox> LayoutDodgeBar;
	TSharedPtr<SVerticalBox> LayoutAdrenalineRow;
	TSharedPtr<SBox> LayoutAdrenalineBar;
	TSharedPtr<SBox> LayoutLevelRow;
	TSharedPtr<SBox> LayoutBossPanel;
	TSharedPtr<SBox> LayoutWeaponRow;
	TSharedPtr<SBox> LayoutSecondaryRow;
	mutable double NextLayoutTrace = 0.0;

	TArray<TSharedPtr<SButton>> ShopPurchaseButtons;
	TArray<TSharedPtr<SButton>> ShopReservationButtons;
	TArray<TSharedPtr<SButton>> ShopInventoryButtons;
	TSharedPtr<SButton> ShopRerollButton;
	TSharedPtr<SButton> ShopInventoryToggle;
	TSharedPtr<SButton> ShopReadyButton;
	TSharedPtr<SWidget> ShopPanelWidget;
	TSharedPtr<SButton> ShopRecipesButton;
	TSharedPtr<SButton> ShopFuseButton;
	TArray<TSharedPtr<SButton>> ShopFusionGoalButtons;
	TSharedPtr<SButton> ShopFusionPrevButton;
	TSharedPtr<SButton> ShopFusionNextButton;
	TSharedPtr<STextBlock> ShopRecipeFormulaText;
	TSharedPtr<STextBlock> ShopRecipeDescriptionText;
	TSharedPtr<STextBlock> ShopRecipeGainsText;
	TSharedPtr<STextBlock> ShopRecipePageText;
		TArray<TSharedPtr<STextBlock>> ShopEffectTexts;
	TArray<TSharedPtr<STextBlock>> ShopTitleTexts;
	TArray<TSharedPtr<STextBlock>> ShopPriceTexts;
	TArray<TSharedPtr<STextBlock>> ShopFusionTagTexts;
	TArray<TSharedPtr<STextBlock>> ShopFusionPreviewTexts;
	TArray<TSharedPtr<STextBlock>> ShopFusionMissingTexts;
	TArray<TSharedPtr<SWidget>> ShopCardWidgets;
	/** SBox wrapper of each shop card that applies the measured row minimum height. */
	TArray<TSharedPtr<SWidget>> ShopCardFrames;
	TArray<TSharedPtr<SWS2ShopCompareBox>> ShopCompareBoxes;
	TSharedPtr<SButton> RestartRunButton;
	TSharedPtr<SButton> LeaveRunButton;
	TSharedPtr<SButton> SaveReportButton;
	TSharedPtr<SEditableTextBox> DailyCodeBox;

	struct FShopCard
	{
		FText Title;
		FText Kind;
		FText Effect;
		const FSlateBrush* Portrait = nullptr;
		int32 Rank = 0;
		int32 Cost = INDEX_NONE;
		bool bAvailable = true;
		bool bAlreadyEquipped = false;
		bool bReserved = false;
		bool bShowFullEffect = false;
		FText BuildTag;
		/** Fusion lines computed from the recipe data and owned slots. */
		FText FusionTag;
		FText FusionPreview;
		FText FusionMissing;
		bool bWeak = false;
		/** "Aktuell → nach dem Kauf" lines for this card. */
		TArray<FText> CompareLines;
		TArray<int32> CompareKinds;
	};
	FText WaveText() const;
	FText TimerText() const;
	FText CatchUpText() const;
	FText SpawnWarningText() const;
	FText HpText() const;
	FText MaterialsText() const;
	FText KillsText() const;
	FText EnemyText() const;
	FText PeakEnemyText() const;
	FText FpsText() const;
	FText ArenaText() const;
	FText ArenaMoodText() const;
	FLinearColor ArenaMoodColor() const;
	FText ArenaIntroTitle() const;
	FText ArenaIntroSubline() const;
	FText ArenaIntroRule() const;
	FText ArenaRuleText() const;
	FLinearColor ArenaIntroColor() const;
	bool ArenaIntroVisible() const;
	FText FlowCalloutText() const;
	FText FlowCalloutSublineText() const;
	FLinearColor FlowCalloutColor() const;
	bool FlowCalloutVisible() const;
	FText OnboardingHintText() const;
	FText FirstShopHintText() const;
	FText BuildSummaryText() const;
	FText FusionOverviewText() const;
	FText ResultGoalText() const;
	bool RunProgressVisible() const;
	float RunProgressFraction() const;
	FText RunProgressText() const;
	float ResultProgressFraction() const;
	FText ResultProgressText() const;
	FText ResultSummaryText() const;
	/** Explicitly wrapped completion line so Slate measures every displayed line at 135 %. */
	FString ResultProgressDisplayText() const;
	FString ResultSummaryDisplayText() const;
	FString ResultGoalDisplayText() const;
	FString ResultBestWeaponDisplayText() const;
	float ResultSummaryDisplayHeight() const;
	FText ResultReportSummaryText() const;
	FString ResultReportSummaryDisplayText() const;
	float ResultReportSummaryDisplayHeight() const;
	FString DailyShareCode() const;
	FText ResultBestWeaponText() const;
	FString ResultDamageBreakdownText() const;
	/** Explicitly wrapped multi-line breakdown so Slate measures every displayed line at >100 % text. */
	FString ResultDamageBreakdownDisplayText() const;
	float ResultDamageBreakdownDisplayHeight() const;
	FText HeroText() const;
	FText WeaponText() const;
	const FSlateBrush* WeaponSpriteBrush() const;
	const FSlateBrush* WeaponPortrait(FName Id) const;
	const FSlateBrush* StatPortrait(FName Id) const;
	FText StatusText() const;
	FText LevelText() const;
	FText AbilityNameText() const;
	FText FlowText() const;
	float FlowCharge() const;
	FText SynergyTitleText() const;
	FText SynergyStateText() const;
	FText SynergyThresholdText() const;
	float BuildSynergyCharge() const;
	FText BuildBuffsText() const;
	FText WavePreviewHeadlineText() const;
	FText WavePreviewDetailText() const;
	FText SelectedContractText() const;
	FText ActiveContractText() const;
	FString ContractChoiceLabel(int32 Choice, bool bCompact = false) const;
	bool CanChooseContract() const;
	bool IsContractSelected(int32 Choice) const;
	TSharedRef<SWidget> ContractChoiceButton(int32 Choice);
	FText FreeRerollsText() const;
	FText DeathCoachCauseText() const;
	FText DeathCoachTipText() const;
	FText AbilityStateText() const;
	float AbilityCharge() const;
	TSharedRef<SWidget> AbilityCard();
	FText EvadeStateText() const;
	float EvadeCharge() const;
	FText AdrenalineStateText() const;
	float AdrenalineCharge() const;
	FText AdrenalineLabelText() const;
	FSlateColor AdrenalineLabelColor() const;
	FSlateColor AdrenalineCountdownColor() const;
	bool IsAdrenalineUrgent() const;
	TSharedRef<SWidget> EvadeCard();
	bool HasRunResult() const;
	FSlateColor RunResultColor() const;
	TSharedRef<SWidget> RunResultPanel();
	TSharedRef<SWidget> RevivePanel();
	FText PartyText() const;
	FText PartyRowLineText(int32 Index) const;
	FLinearColor PartyRowColor(int32 Index) const;
	float PartyRowHpFraction(int32 Index) const;
	TSharedRef<SWidget> PartyPanel();
	FText PartyStatusText() const;
	FText CoopSignalText() const;
	FText CoopSignalSublineText() const;
	FLinearColor CoopSignalColor() const;
	FText MetaText() const;
	FText BossText() const;
	FText BossAbilityText() const;
	FText BossAbilityEffectText() const;
	FText BossShieldText() const;
	FText ShopTitleText() const;
	FText ShopRerollText() const;
	bool AllShopOffersReserved() const;
	FText ShopPriceText(int32 Index) const;
	FText ShopShortageText(int32 Index) const;
	FSlateColor ShopPriceColor(int32 Index) const;
	const FShopCard* GetShopCard(int32 Index) const;
	const FSlateBrush* ShopItemPortrait(FName Id) const;
	TSharedRef<SWidget> ShopHeaderWidget();
	TSharedRef<SWidget> ShopOfferCard(int32 Index);
	TSharedRef<SWidget> ShopOfferCardMobile(int32 Index);
	TSharedRef<SWidget> ShopInventorySlot(int32 Slot);
	FText ShopInventorySlotTitle(int32 Slot) const;
	FText ShopInventorySlotAction(int32 Slot) const;
	mutable TArray<FWS2ShopOffer> CachedShopRows;
	mutable TArray<FShopCard> CachedShopCards;
	mutable FString CachedGuideKey;
	FText ToastText() const;
	FText UpgradeBannerText() const;
	FText UpgradeBannerDetailText() const;
	FLinearColor UpgradeBannerColor() const;
	FText UpgradeWeaponBadgeText() const;
	FText SecondaryUpgradeBadgeText() const;
	FLinearColor UpgradeBadgeColor() const;
	FLinearColor SecondaryUpgradeBadgeColor() const;
	FLinearColor UpgradeBadgeColorForTier(int32 TierIndex) const;
	EVisibility PrimaryUpgradeBadgeVisibility() const;
	EVisibility InlineSecondaryUpgradeBadgeVisibility() const;
	EVisibility CompactSecondaryUpgradeBadgeVisibility() const;
	FText FusionGoalText() const;
	FText FusionPreviewText() const;
	FText BossPhaseMarkText() const;
	FText FusionCollectionText() const;
	TSharedRef<SWidget> ShopCompareWidget(int32 Index);
	FText ShopCardAccessibleText(int32 Index) const;
	bool HasShopCardsWithExtraRows() const;
	void UpdateShopCardsScrollLimit();
	FText FusionOfferTag(int32 Index) const;
	FText FusionOfferPreview(int32 Index) const;
	FText FusionOfferMissing(int32 Index) const;
	TSharedRef<SWidget> FusionOfferTagWidget(int32 Index, float TagSize, float DetailSize, TFunction<float()> WrapWidth);
	TSharedRef<SWidget> FusionRecipePanel();
	TSharedRef<SWidget> FusionRecipeRow(int32 Index);
	TSharedRef<SWidget> FusionRecipeRowMobile();
	int32 MobileRecipeSlotIndex(int32 DisplaySlot) const;
	int32 ClampMobileRecipePage() const;
	void StepMobileRecipePage(int32 Delta);
	TSharedRef<SWidget> ShopRecipesControl();
	TSharedRef<SWidget> ShopFuseControl();
	float HpPercent() const;
	float BossPercent() const;

	struct FWeaponSprite
	{
		explicit FWeaponSprite(UTexture2D* InTexture, FLinearColor InTint = FLinearColor::White);
		TStrongObjectPtr<UObject> Texture;
		FSlateImageBrush Brush;
	};
	mutable TMap<FName, TUniquePtr<FWeaponSprite>> WeaponSprites;
	mutable TMap<FName, TUniquePtr<FWeaponSprite>> StatPortraits;
	mutable TMap<FName, TUniquePtr<FWeaponSprite>> ItemPortraits;

	// Memoized HUD texts: each getter rebuilds its text only when the inputs it
	// reads change. The cache compares current State values against the values
	// of the last built text, so the visible result equals a fresh build.
	mutable bool bFusionGoalMemoValid = false;
	mutable FFusionGoalKey FusionGoalMemoKey;
	mutable FText FusionGoalMemoText;
	mutable bool bStatusTextMemoValid = false;
	mutable bool bStatusTextMemoState = false;
	mutable FString StatusTextMemoStatus;
	mutable FText StatusTextMemoGoal;
	mutable FText StatusTextMemoText;
	mutable bool bBossTextMemoValid = false;
	mutable bool bBossTextMemoState = false;
	mutable bool bBossTextMemoBossAlive = false;
	mutable bool bBossTextMemoEliteAlive = false;
	mutable FString BossTextMemoName;
	mutable FString BossTextMemoSignature;
	mutable int32 BossTextMemoPhase = 0;
	mutable float BossTextMemoHpPct = 0.f;
	mutable FString BossTextMemoArena;
	mutable FString BossTextMemoArenaEffect;
	mutable FString BossTextMemoTask;
	mutable FString BossTextMemoCounter;
	mutable FText BossTextMemoText;
	mutable bool bMaterialsMemoValid = false;
	mutable bool bMaterialsMemoState = false;
	mutable int32 MaterialsMemoValue = 0;
	mutable FText MaterialsMemoText;
	mutable bool bFpsMemoValid = false;
	mutable bool bFpsMemoState = false;
	mutable float FpsMemoValue = 0.f;
	mutable FText FpsMemoText;
	mutable bool bBuildBuffsMemoValid = false;
	mutable bool bBuildBuffsMemoState = false;
	mutable TArray<FBuildBuffKey> BuildBuffsMemoInputs;
	mutable FText BuildBuffsMemoText;
	mutable bool bUpgradeDetailMemoValid = false;
	mutable bool bUpgradeDetailMemoState = false;
	mutable bool bUpgradeDetailMemoActive = false;
	mutable FString UpgradeDetailMemoSubline;
	mutable int32 UpgradeDetailMemoPips = 0;
	mutable FText UpgradeDetailMemoText;
	mutable bool bPreviewHeadlineMemoValid = false;
	mutable bool bPreviewHeadlineMemoState = false;
	mutable FString PreviewHeadlineMemoSource;
	mutable FText PreviewHeadlineMemoText;
	mutable bool bPreviewDetailMemoValid = false;
	mutable bool bPreviewDetailMemoState = false;
	mutable FString PreviewDetailMemoSource;
	mutable FText PreviewDetailMemoText;
#if !UE_BUILD_SHIPPING
	mutable int32 TextMemoRebuildCounts[8] = {};
#endif

	TSharedPtr<FWS2RunState> State;
	FWS2GatherDamageNumbers GatherDamageNumbers;
	TAttribute<FText> AbilityShortcut;
	TAttribute<FText> EvadeShortcut;
	TAttribute<FText> MovementShortcut;
	bool bMobileLayout = false;
	WS2HudLayout::FMobileTouchHudParams MobileTouchParams;
	mutable FString CachedResultSummarySource;
	mutable FString CachedResultSummaryDisplay;
	mutable int32 CachedResultSummaryPercent = -1;
	mutable bool bCachedResultSummaryMobile = false;
	bool bLanChatCornerVisible = false;
	int32 InventoryRun = INDEX_NONE;
	int32 InventoryWave = INDEX_NONE;
	int32 PendingRecycleSlot = INDEX_NONE;
	int32 PendingRecycleRevision = INDEX_NONE;
	bool bFusionSelection = false;
	bool bShowFusionRecipes = true;
	int32 MobileRecipePage = 0;
	FString FusionGoalId;
	int32 PendingFusionTarget = INDEX_NONE;
	int32 PendingFusionSource = INDEX_NONE;
	int32 PendingFusionRevision = INDEX_NONE;
	FWS2PickShop OnPickShop;
	FWS2PickShop OnToggleShopReservation;
	FWS2PickShop OnRecycleShopWeapon;
	FWS2FuseShop OnFuseShopWeapons;
	FSimpleDelegate OnRerollShop;
	FWS2ChooseWaveContract OnChooseWaveContract;
	FSimpleDelegate OnSkipShop;
	FSimpleDelegate OnSkipFirstSteps;
	FSimpleDelegate OnRestartRun;
	FSimpleDelegate OnLeaveRun;
	FWS2SaveRunReport OnSaveCopyRunReport;
};
