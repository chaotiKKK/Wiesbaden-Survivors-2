#pragma once

#include "Brushes/SlateImageBrush.h"
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "WS2RunState.h"

class SButton;
class STextBlock;
class UTexture2D;

struct FWS2AbilityScreenPath
{
	TArray<FVector2f> Points;
	FLinearColor Tint = FLinearColor::White;
	FString Label;
	FBox2D LabelSubjectBounds = FBox2D(ForceInit);
	bool bAccent = false;
	bool bLocal = false;
	int32 BossSerial = 0;
};

enum class EWS2AbilityPathLayer : uint8
{
	World,
	ScreenEdge,
	LocalBlade,
	All
};

DECLARE_DELEGATE_TwoParams(FWS2GatherAbilityPaths, TArray<FWS2AbilityScreenPath>&, EWS2AbilityPathLayer);
DECLARE_DELEGATE_OneParam(FWS2PickShop, int32);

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
		SLATE_ATTRIBUTE(FText, MaterialPickup)
		SLATE_ATTRIBUTE(FText, AbilityShortcut)
		SLATE_ATTRIBUTE(FText, EvadeShortcut)
		SLATE_ATTRIBUTE(FText, MovementShortcut)
		SLATE_EVENT(FWS2GatherAbilityPaths, GatherAbilityPaths)
		SLATE_EVENT(FWS2PickShop, OnPickShop)
		SLATE_EVENT(FWS2PickShop, OnToggleShopReservation)
		SLATE_EVENT(FWS2PickShop, OnRecycleShopWeapon)
		SLATE_EVENT(FSimpleDelegate, OnRerollShop)
		SLATE_EVENT(FSimpleDelegate, OnSkipShop)
		SLATE_EVENT(FSimpleDelegate, OnRestartRun)
		SLATE_EVENT(FSimpleDelegate, OnLeaveRun)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	FString GetShopProofSummary() const;
	bool IsShopInventoryOpen() const;
	void AddMaterialFlight(FVector2D ViewportPosition, int32 Amount);
	void ClearMaterialFlights();
	void UpdateOverlayFocus(int32 UserIndex);
	bool CloseShopInventory();
	void PlayShopSlapFlash();
	/** Starts the local player-hurt flash in the colour of the damage source. */
	void PlayHurtFlash(float Severity, const FLinearColor& Tint);

private:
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
	EActiveTimerReturnType AdvanceTransientEffects(double CurrentTime, float DeltaTime);
	void RequestTransientPaint();
	double ShopSlapFlashAt = -1.0;
	FLinearColor HurtTint = FLinearColor(0.86f, 0.06f, 0.05f);
	float HurtSeverity = 0.f;
	double HurtStartedAt = -1.0;
	TArray<FMaterialFlight, TInlineAllocator<8>> MaterialFlights;
	TSharedPtr<STextBlock> MaterialCounter;
	bool bTransientTimerActive = false;

	TArray<TSharedPtr<SButton>> ShopPurchaseButtons;
	TArray<TSharedPtr<SButton>> ShopReservationButtons;
	TArray<TSharedPtr<SButton>> ShopInventoryButtons;
	TSharedPtr<SButton> ShopRerollButton;
	TSharedPtr<SButton> ShopInventoryToggle;
	TSharedPtr<SButton> ShopReadyButton;
	TSharedPtr<SButton> RestartRunButton;
	TSharedPtr<SButton> LeaveRunButton;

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
	};
	FText WaveText() const;
	FText TimerText() const;
	FText HpText() const;
	FText MaterialsText() const;
	FText KillsText() const;
	FText EnemyText() const;
	FText PeakEnemyText() const;
	FText FpsText() const;
	FText ArenaText() const;
	FText HeroText() const;
	FText WeaponText() const;
	const FSlateBrush* WeaponSpriteBrush() const;
	const FSlateBrush* WeaponPortrait(FName Id) const;
	const FSlateBrush* StatPortrait(FName Id) const;
	FText StatusText() const;
	FText LevelText() const;
	FText AbilityNameText() const;
	FText AbilityStateText() const;
	float AbilityCharge() const;
	TSharedRef<SWidget> AbilityCard();
	FText EvadeStateText() const;
	float EvadeCharge() const;
	TSharedRef<SWidget> EvadeCard();
	bool HasRunResult() const;
	FSlateColor RunResultColor() const;
	TSharedRef<SWidget> RunResultPanel();
	TSharedRef<SWidget> RevivePanel();
	FText PartyText() const;
	FText MetaText() const;
	FText BossText() const;
	FText ShopTitleText() const;
	FText ShopRerollText() const;
	bool AllShopOffersReserved() const;
	FText ShopPriceText(int32 Index) const;
	FText ShopShortageText(int32 Index) const;
	FSlateColor ShopPriceColor(int32 Index) const;
	const FShopCard* GetShopCard(int32 Index) const;
	const FSlateBrush* ShopItemPortrait(FName Id) const;
	TSharedRef<SWidget> ShopOfferCard(int32 Index);
	TSharedRef<SWidget> ShopInventorySlot(int32 Slot);
	FText ShopInventorySlotTitle(int32 Slot) const;
	FText ShopInventorySlotAction(int32 Slot) const;
	mutable TArray<FWS2ShopOffer> CachedShopRows;
	mutable TArray<FShopCard> CachedShopCards;
	FText ToastText() const;
	float HpPercent() const;
	float BossPercent() const;

	struct FWeaponSprite
	{
		explicit FWeaponSprite(UTexture2D* InTexture);
		TStrongObjectPtr<UObject> Texture;
		FSlateImageBrush Brush;
	};
	mutable TMap<FName, TUniquePtr<FWeaponSprite>> WeaponSprites;
	mutable TMap<FName, TUniquePtr<FWeaponSprite>> StatPortraits;
	mutable TMap<FName, TUniquePtr<FWeaponSprite>> ItemPortraits;

	TSharedPtr<FWS2RunState> State;
	TAttribute<FText> AbilityShortcut;
	TAttribute<FText> EvadeShortcut;
	TAttribute<FText> MovementShortcut;
	bool bMobileLayout = false;
	int32 InventoryRun = INDEX_NONE;
	int32 InventoryWave = INDEX_NONE;
	int32 PendingRecycleSlot = INDEX_NONE;
	int32 PendingRecycleRevision = INDEX_NONE;
	FWS2PickShop OnPickShop;
	FWS2PickShop OnToggleShopReservation;
	FWS2PickShop OnRecycleShopWeapon;
	FSimpleDelegate OnRerollShop;
	FSimpleDelegate OnSkipShop;
	FSimpleDelegate OnRestartRun;
	FSimpleDelegate OnLeaveRun;
};
