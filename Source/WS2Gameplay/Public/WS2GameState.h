#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/GameStateBase.h"
#include "WS2CameraImpactTypes.h"
#include "WS2RunState.h"
#include "WS2GameState.generated.h"

/** One replicated co-op player row. */
USTRUCT()
struct FWS2CoopPlayer
{
	GENERATED_BODY()

	static constexpr int32 ShopWeaponMaskCapacity = 8;

	UPROPERTY()
	int32 Slot = 0;

	UPROPERTY()
	int32 MaterialBalance = 0;

	UPROPERTY()
	FString PlayerName;

	UPROPERTY()
	FString HeroId;

	UPROPERTY()
	FString HeroName;

	UPROPERTY()
	FString WeaponName;

	UPROPERTY()
	int32 PrimaryWeaponTier = INDEX_NONE;

	UPROPERTY()
	FString PrimaryFusionName;

	UPROPERTY()
	FString PrimaryFusionGains;

	UPROPERTY()
	FString SecondaryWeaponName;

	UPROPERTY()
	FName SecondaryWeaponId = NAME_None;

	UPROPERTY()
	int32 SecondaryWeaponTier = INDEX_NONE;

	UPROPERTY()
	FString SecondaryFusionName;

	UPROPERTY()
	float SecondaryCooldownLeft = 0.f;

	UPROPERTY()
	float SecondaryCooldownLength = 0.f;

	UPROPERTY()
	bool bSecondaryWeaponReady = false;

	// Run-wide best weapon (confirmed damage) for the result summary.
	UPROPERTY()
	FString RunBestWeaponName;

	UPROPERTY()
	double RunBestWeaponDamage = 0.0;

	// Run-wide damage breakdown for the result overview: per-weapon rows plus
	// hero ability and player-attributed unattributed damage.
	UPROPERTY()
	TArray<FWS2WaveWeaponReport> RunWeaponDamageByWeapon;

	UPROPERTY()
	double RunAbilityDamage = 0.0;

	UPROPERTY()
	double RunUnattributedDamage = 0.0;

	UPROPERTY()
	float Hp = 100.f;

	UPROPERTY()
	float MaxHp = 100.f;

	/** World position of the pawn, used for the co-op world marker and arrow. */
	UPROPERTY()
	FVector WorldPos = FVector::ZeroVector;

	/** True while the flow meter arms a free hero ability (Zugabe). */
	UPROPERTY()
	bool bZugabeReady = false;

	UPROPERTY()
	int32 Level = 1;

	UPROPERTY()
	int32 Xp = 0;

	UPROPERTY()
	int32 XpNext = 55;

	UPROPERTY()
	int32 Kills = 0;

	UPROPERTY()
	bool bDown = false;

	UPROPERTY()
	double ReviveAt = 0.0;

	// Indexed by the shared shop's offer order and valid for this revision.
	UPROPERTY()
	int32 ShopOfferRevision = INDEX_NONE;

	UPROPERTY()
	int32 ShopRerolls = 0;

	UPROPERTY()
	uint8 ShopBlockedWeaponMask = 0;

	UPROPERTY()
	bool bShopDone = false;

	UPROPERTY()
	bool bShopWeaponSlotsFull = false;

	UPROPERTY()
	FString ShopSynergyHint;

	UPROPERTY()
	TArray<FWS2ShopOffer> PersonalShopOffers;
	UPROPERTY()
	TArray<FWS2ShopWeaponSlot> ShopWeaponSlots;

	UPROPERTY()
	TArray<FWS2FusionRecipeView> FusionRecipes;

	// Kampfbericht: nur zuverlässig erfasste Werte dieser Welle.
	UPROPERTY()
	FWS2WavePlayerReport WaveReport;
};

/** One off-screen co-op marker target: a downed or Zugabe-ready teammate. */
struct FWS2CoopMarker
{
	FVector WorldLocation = FVector::ZeroVector;
	int32 Slot = INDEX_NONE;
	bool bDown = false;
	bool bZugabeReady = false;
	float ReviveSecondsLeft = 0.f;
};

/**
 * Replicated view of the shared run. The game mode remains the authority; every
 * client builds its HUD from this snapshot, so joining mid-run needs no game mode
 * access and no custom client-side simulation.
 */
UCLASS()
class WS2GAMEPLAY_API AWS2GameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AWS2GameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Builds the exact HUD snapshot for one player slot. */
	void BuildHudState(int32 InSlot, FWS2RunState& OutState) const;
	/** Non-local teammates that need an edge marker (downed first, then Zugabe ready). */
	void GetCoopMarkers(int32 LocalSlot, TArray<FWS2CoopMarker>& OutMarkers) const;
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSfx(uint8 Sfx, FVector Location);
	/** Local audio for a co-op signal; each client filters its own actions. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastCoopSignal(uint8 Kind, int32 InSlot, int32 TargetSlot, FVector Location);
	/** Local arena atmosphere intro sound once at run start. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastArenaIntro(int32 MoodSlot);
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastCameraImpact(const FWS2CameraImpact& Impact);

	int32 NumPlayers() const { return Players.Num(); }

	UPROPERTY(Replicated)
	bool bRunStarted = false;

	UPROPERTY(Replicated)
	bool bBrandmauer = false;

	UPROPERTY(Replicated)
	bool bWeaponFusionEnabled = false;

	UPROPERTY(Replicated)
	EWS2RunOutcome Outcome = EWS2RunOutcome::InProgress;

	UPROPERTY(Replicated)
	int32 RunSerial = 0;

	UPROPERTY(Replicated)
	EWS2RunMode RunMode = EWS2RunMode::Standard;

	UPROPERTY(Replicated)
	int32 RunSeed = 0;

	UPROPERTY(Replicated)
	FString DailyDateKey;

	UPROPERTY(Replicated)
	int32 Wave = 1;

	UPROPERTY(Replicated)
	int32 WavesCleared = 0;

	UPROPERTY(Replicated)
	int32 WaveTarget = 0;

	UPROPERTY(Replicated)
	float WaveTimeLeft = 0.f;

	/** Server-owned clock incl. bTimedWave; HUD, WAVE CLOCK trace and proofs read it. */
	UPROPERTY(Replicated)
	FWS2WaveClock WaveClock;

	UPROPERTY(Replicated)
	double NextWaveStartsAt = 0.0;

	UPROPERTY(Replicated)
	float WaveDuration = 20.f;

	UPROPERTY(Replicated)
	bool bWaveActive = false;

	/** True while the director runs the closing catch-up pulse; drives the HUD timer hint. */
	UPROPERTY(Replicated)
	bool bCatchUpPulseActive = false;

	UPROPERTY(Replicated)
	int32 Kills = 0;

	UPROPERTY(Replicated)
	int32 Materials = 0;

	UPROPERTY(Replicated)
	bool bPersonalMaterials = false;

	UPROPERTY(Replicated)
	int32 AliveEnemies = 0;

	UPROPERTY(Replicated)
	int32 PeakEnemies = 0;

	UPROPERTY(Replicated)
	int32 Projectiles = 0;

	UPROPERTY(Replicated)
	int32 PickupsOnFloor = 0;

	UPROPERTY(Replicated)
	float AvgFps = 0.f;

	UPROPERTY(Replicated)
	bool bBossAlive = false;

	/** True while a slice elite (elite/juggernaut) lives; separate from a named boss. */
	UPROPERTY(Replicated)
	bool bEliteAlive = false;

	UPROPERTY(Replicated)
	FString BossName;

	UPROPERTY(Replicated)
	FString BossSignatureName;

	UPROPERTY(Replicated)
	float BossHpPct = 0.f;

	UPROPERTY(Replicated)
	int32 BossPhase = 0;

	UPROPERTY(Replicated)
	FString BossTask;

	UPROPERTY(Replicated)
	FString BossCounter;

	UPROPERTY(Replicated)
	FString BossAbilityName;

	UPROPERTY(Replicated)
	FString BossAbilityEffect;

	/** Remaining bulwark shield as a fraction of its phase cap, 0 when no shield lives. */
	UPROPERTY(Replicated)
	float BossShieldPct = 0.f;

	UPROPERTY(Replicated)
	FName BossArenaState;

	UPROPERTY(Replicated)
	FString BossArenaName;

	UPROPERTY(Replicated)
	FString BossAddAI;

	UPROPERTY(Replicated)
	FVector2D BossWorldPos = FVector2D::ZeroVector;

	UPROPERTY(Replicated)
	TArray<FWS2BossWarning> BossWarnings;

	/** Short-lived hatched spawn previews for the next wave beat. */
	UPROPERTY(Replicated)
	TArray<FWS2SpawnTelegraph> SpawnTelegraphs;

	/** Hatched previews for summoner and boss-add spawns outside the wave beat. */
	UPROPERTY(Replicated)
	TArray<FWS2SpawnTelegraph> CrowdSpawnTelegraphs;

	UPROPERTY(Replicated)
	FString ArenaName = TEXT("KURPARK");

	UPROPERTY(Replicated)
	FString ArenaId = TEXT("kurpark");

	UPROPERTY(Replicated)
	FString ArenaMods;

	UPROPERTY(Replicated)
	FVector2D ArenaExtent = FVector2D(1900.f, 1500.f);

	UPROPERTY(Replicated)
	FString ArenaMoodLabel;

	UPROPERTY(Replicated)
	FString ArenaMoodTagline;

	UPROPERTY(Replicated)
	FLinearColor ArenaMoodColor = FLinearColor::White;

	UPROPERTY(Replicated)
	float ArenaIntroTime = 0.f;

	UPROPERTY(Replicated)
	float ArenaIntroDuration = 0.f;

	/** Active arena special rule as a ready-to-show line. */
	UPROPERTY(Replicated)
	FString ArenaRuleLine;

	UPROPERTY(Replicated)
	FString Status;

	UPROPERTY(Replicated)
	FString Toast;

	UPROPERTY(Replicated)
	float ToastTime = 0.f;

	UPROPERTY(Replicated)
	FString UpgradeBannerText;

	UPROPERTY(Replicated)
	FString UpgradeBannerSubline;

	UPROPERTY(Replicated)
	FLinearColor UpgradeBannerColor = FLinearColor::White;

	UPROPERTY(Replicated)
	int32 UpgradeBannerPips = 0;


	UPROPERTY(Replicated)
	float UpgradeBannerTime = 0.f;

	UPROPERTY(Replicated)
	float UpgradeBannerDuration = 0.f;

	// Active co-op signal, replicated so every client renders the same banner.
	UPROPERTY(Replicated)
	int32 CoopSignalKind = INDEX_NONE;

	UPROPERTY(Replicated)
	int32 CoopSignalSlot = INDEX_NONE;

	UPROPERTY(Replicated)
	FString CoopSignalSubject;

	UPROPERTY(Replicated)
	FString CoopSignalDetail;

	UPROPERTY(Replicated)
	float CoopSignalTime = 0.f;

	UPROPERTY(Replicated)
	float CoopSignalDuration = 0.f;

	UPROPERTY(Replicated)
	bool bShopOpen = false;

	UPROPERTY(Replicated)
	bool bLevelUp = false;

	UPROPERTY(Replicated)
	TArray<FWS2ShopOffer> ShopOffers;

	UPROPERTY(Replicated)
	TArray<FWS2CoopPlayer> Players;

	UPROPERTY(Replicated)
	int32 BestWave = 0;

	UPROPERTY(Replicated)
	int32 RunBestWaveBefore = 0;

	UPROPERTY(Replicated)
	int32 RunSummaryXpGain = 0;

	UPROPERTY(Replicated)
	int32 RunSummaryMedal = 0;

	UPROPERTY(Replicated)
	bool bRunSummaryNewBest = false;

	UPROPERTY(Replicated)
	bool bRunSummaryProfileApplied = false;

	UPROPERTY(Replicated)
	int32 BestKills = 0;

	UPROPERTY(Replicated)
	int32 TotalRuns = 0;

	UPROPERTY(Replicated)
	int32 BestEndlessWave = 0;

	UPROPERTY(Replicated)
	int32 DailyBestWave = 0;

	UPROPERTY(Replicated)
	int32 DailyBestKills = 0;

	UPROPERTY(Replicated)
	int32 DailyBestScore = 0;

	/** Optionaler Kampfbericht der letzten abgeschlossenen Welle (repliziert, reconnectsicher). */
	UPROPERTY(Replicated)
	FWS2WaveCombatReport WaveCombatReport;

	// Stage one feel: shared wave preview, contracts, bounty, free rerolls, flow.
	UPROPERTY(Replicated)
	bool bWavePreviewValid = false;
	UPROPERTY(Replicated)
	int32 PreviewWave = 0;
	UPROPERTY(Replicated)
	bool bPreviewBossWave = false;
	UPROPERTY(Replicated)
	uint8 PreviewEvent = 0;
	UPROPERTY(Replicated)
	uint8 PreviewPattern = 0;
	UPROPERTY(Replicated)
	uint8 SelectedWaveContract = 0;
	UPROPERTY(Replicated)
	uint8 ActiveWaveContract = 0;
	UPROPERTY(Replicated)
	bool bBountyActive = false;
	UPROPERTY(Replicated)
	float BountySecondsLeft = 0.f;
	UPROPERTY(Replicated)
	FString BountyRewardText;
	UPROPERTY(Replicated)
	FString BountyEnemyName;
	UPROPERTY(Replicated)
	int32 FreeRerolls = 0;
	/** Highest flow stage among living pawns; drives the music pressure layer. */
	UPROPERTY(Replicated)
	int32 FlowStage = 0;
};
