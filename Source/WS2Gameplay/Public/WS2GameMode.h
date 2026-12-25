#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WS2Benchmark.h"
#include "WS2CameraImpactTypes.h"
#include "WS2CoopSignals.h"
#include "WS2Data.h"
#include "WS2FirstSteps.h"
#include "WS2RunReport.h"
#include "WS2RunState.h"
#include "WS2RunModes.h"
#include "WS2StageOneFeel.h"
#include "WS2FrameProbe.h"
#include "WS2FireRateProof.h"
#include "WS2WeaponMuzzleProof.h"
#include "WS2IntermissionQueue.h"
#include "WS2GameMode.generated.h"

class AWS2Arena;
class AWS2Crowd;
class AWS2ArenaCamera;
class AWS2PlayerPawn;
class AWS2Henry;
class AWS2GameState;
class UWS2WaveDirector;
class UWS2WeaponComponent;
class UWS2SaveGame;
class UWS2SoloCheckpoint;
class AWS2PlayerController;

UCLASS()
class WS2GAMEPLAY_API AWS2GameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWS2GameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void InitGameState() override;
	virtual void StartPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual FString InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId,
		const FString& Options, const FString& Portal) override;
	virtual void Logout(AController* Exiting) override;
	virtual void Tick(float DeltaSeconds) override;
	bool TryParkLanReconnectPawn(AWS2PlayerController* Controller);
	void ClaimLanReconnect(AWS2PlayerController* Controller, const FGuid& RunId, const FString& Token);
	void AbandonLanReconnect(AWS2PlayerController* Controller);

	void AddKill(int32 Xp);
	void AddBossKill(const FString& BossId, int32 Material, int32 Xp);
	void AddMaterials(int32 Amount);
	int32 GetMaterialBalance(const AWS2PlayerPawn* Pawn) const;
	int32 GetMaterialPayoutCapacity() const;
	void TryShopSlap(AWS2PlayerPawn* Sender);
	bool MakeLanContinuation(AWS2PlayerController*& Recipient, TArray<uint8>& Bytes) const;
	void CollectMaterials(AWS2PlayerPawn* Collector, int32 Amount, TOptional<FVector> WorldOrigin = {});
	void OnPlayerDown(AWS2PlayerPawn* DownedPawn);
	void OnWaveCleared(bool bBossDefeated = false);
	void OnWaveStarted(int32 Wave, float Duration);
	void QueueCameraImpact(const FVector2D& ArenaPosition, EWS2CameraImpactKind Kind, int32 ShooterPlayerId = -1);
	void RequestHitStop(float Seconds);
	void RequestPerfectEvadeSlowMo();
	void OnEnemyKilled(const FString& EnemyId, const FString& EnemyName, bool bElite, bool bBoss, bool bBounty,
		int32 Xp, const FVector2D& ArenaPosition, AWS2PlayerPawn* Shooter, bool bArenaHazard, const FString& HazardName);
	bool SelectWaveContract(AWS2PlayerPawn* Chooser, uint8 Contract, int32 ExpectedPreviewWave);
	void NotifyPlayerDamaged(AWS2PlayerPawn* DamagedPawn);
	void OnSliceComplete();
	/** Labels the current frame for the frame-time proof (wave, shop, first-use...). */
	void SetFrameTag(const FString& Tag) { CurrentFrameTag = Tag; }
	void OpenShop(bool bLevelUp);
	bool PickShop(int32 Index, AWS2PlayerPawn* Buyer, int32 ExpectedRevision);
	bool RecycleShopWeapon(int32 Slot, AWS2PlayerPawn* Buyer, int32 ExpectedRevision);
	bool FuseShopWeapons(int32 Target, int32 Source, AWS2PlayerPawn* Buyer, int32 ExpectedRevision);
	void RerollShop(int32 ExpectedRevision, AWS2PlayerPawn* Buyer = nullptr);
	bool ToggleShopReservation(int32 Index, AWS2PlayerPawn* Buyer, int32 ExpectedRevision);
	void SkipShop(int32 ExpectedRevision, AWS2PlayerPawn* Buyer = nullptr);
	bool IsShopOpen() const { return bShopOpen; }
#if !UE_BUILD_SHIPPING
	/** Dev-only: grants one level and opens the level-up reward shop for the mobile state proof. */
	bool OpenProofLevelUpShop(AWS2PlayerPawn* Buyer);
	/** Dev-only: adds the Tesla partner weapon for the mobile fusion proof. */
	bool GrantProofFusionPartner(AWS2PlayerPawn* Buyer);
	/** Dev-only: offers real fusion partner cards (ready partner + missing ingredient) for the state proof. */
	bool ApplyProofFusionPartnerOffers(AWS2PlayerPawn* Buyer);
	/** Dev-only: restores the offers saved by ApplyProofFusionPartnerOffers. */
	bool RestoreProofShopOffers(AWS2PlayerPawn* Buyer);
	/** Dev-only: opens the rendered shop-rows proof; bTall gives the first item eight compare rows. */
	bool ApplyProofShopRows(AWS2PlayerPawn* Buyer, bool bTall);
#endif
	bool IsManualShopIntermission() const { return bShopOpen && !bProofMode; }
	bool IsManualWaveBreak() const { return !bProofMode && (bShopOpen || NextWaveStartsAt > 0.0); }
	void AddToast(const FString& Text, float Seconds = 2.4f);
	void ShowUpgradeBanner(const FString& Text, const FString& Subline, const FLinearColor& Color,
		int32 Pips, float Seconds);
	/** Sets the active co-op signal, emits its world cue and multicasts its local audio. */
	void ShowCoopSignal(WS2CoopSignals::EKind Kind, const AWS2PlayerPawn* Pawn, const FString& Detail = FString(),
		int32 TargetSlot = INDEX_NONE);
	bool ShouldSpawnBoss() const { return NoBossRequest <= 0; }

	/** Starts the shared wave/boss run. Clients call the server RPC on their controller. */
	void StartRun();
	/** Validates and applies a player-owned hero choice before a Brandmauer run. */
	bool ChooseBrandmauerLobbyHero(APlayerController* Controller, const FString& HeroId);
	static UWS2SoloCheckpoint* LoadValidSoloCheckpoint(bool bBrandmauer = false);
	bool IsBrandmauerMatch() const { return bBrandmauer; }
	bool IsWeaponFusionEnabled() const { return bWeaponFusionEnabled; }
	void RestartFinishedRun();
	bool IsRunStarted() const { return bRunStarted; }
	bool HasFinishedRun() const { return State.Outcome != EWS2RunOutcome::InProgress; }
	/** Fresh-profile guided first minutes: active until finished, skipped or legacy profile. */
	bool IsGuidedFirstStepsActive() const;
	/** Ends the guided flow for this profile permanently (never shown again). */
	void SkipGuidedFirstSteps();
	bool IsFullRun() const { return !bProofMode || bForceFullRun; }
	/** Re-reads the local profile after an export/import from the options menu. */
	void ReloadProfileFromDisk();
	bool CreateProfileBackupNow(FString& OutMessage);
	bool ExportProfileBackup(FString& OutMessage);
	bool ImportProfileBackup(FString& OutMessage);
	/** Read-only access to the loaded local profile (diagnostics export, options UI). */
	const UWS2SaveGame* GetProfile() const { return Profile; }
	EWS2RunMode GetRunMode() const { return RunMode; }
	int32 GetRunSeed() const { return RunSeed; }
	const FString& GetRunDateKey() const { return RunDateKey; }
	bool IsEndlessRun() const { return RunMode == EWS2RunMode::Endless; }
	bool IsWeaponAudioProofActive() const { return WeaponAudioProofTakes > 0; }
	bool UsesAutomatedPacing() const { return bProofMode; }
	/** Debug-only deterministic co-op acceptance run, enabled with -ws2netverify=1. */
	static bool IsNetVerifyRequested();
	bool IsNetVerifyActive() const { return bNetVerify; }
	/** Client coop-proof verdict, sent by the guest controller over the existing connection. */
	void ReceiveCoopProofClientVerdict(int32 InRunSerial, bool bInPass, int32 InWave, int32 InCleared, int32 InTarget,
		int32 InBestBefore, int32 InBest, int32 InLevelBefore, int32 InLevel, int32 InXpGain, bool bInNewBest,
		bool bInApplied, int32 InMedal, float InFraction, const FString& InTrack, const FString& InResultTrack,
		const FString& InSummary, const FString& InProgressDisplay, const FString& InSummaryDisplay);
	void NotifyNetVerifyPickup(AWS2PlayerPawn* Collector, int32 Amount, int32 CollectorTotal);

	const TArray<AWS2PlayerPawn*>& GetPlayerPawns() const { return PlayerPawns; }
	AWS2PlayerPawn* GetPlayerPawnFor(APlayerController* Controller) const;

	/** One shop session with the offers it presented (level-up proof row). */
	struct FShopEvent
	{
		int32 Wave = 0;
		int32 Level = 0;
		bool bLevelUp = false;
		FString OffersJson;
		FString Pick;
	};

	const FWS2RunState& GetState() const { return State; }
	/** Collects the finished run report, writes it under Saved/WS2 and exposes it read-only. */
	const FWS2RunReportData& GetRunReport() const { return RunReportData; }
	const FString& GetRunReportText() const { return RunReportText; }
	const FString& GetRunReportPath() const { return RunReportFilePath; }
	bool HasRunReport() const { return bRunReportAvailable; }
	bool SaveRunReportFile(FString& OutPath, FString& OutText);
	/** Replicated snapshot the HUD and proofs read on the server and on clients. */
	AWS2GameState* GetNetState() const { return NetState; }
	TSharedPtr<FWS2RunState> GetHudState() const { return HudState; }
	AWS2Arena* GetArena() const { return Arena; }
	AWS2Crowd* GetCrowd() const { return Crowd; }
	AWS2ArenaCamera* GetArenaCamera() const { return Camera; }
	UWS2WaveDirector* GetDirector() const { return Director; }
	AWS2PlayerPawn* GetPlayerPawn() const { return PlayerPawn; }

private:
	friend class FWS2WaveCombatReportTest;
	friend class FWS2WaveCombatReportFireTest;
	friend class FWS2WaveCombatReportHenryTest;
	friend class FWS2IntermissionIntegrationTest;
	friend class FWS2MuzzleMovementTest;
	friend class FWS2FusionGameplayTest;
	friend class FWS2UpgradeFeelGameplayTest;
	friend class FWS2ShopClarityGameplayTest;
	friend struct FWS2CoopSignalsTestAccess;
	friend struct FWS2ArenaAtmosphereTestAccess;
	friend struct FWS2RunProgressTestAccess;
	friend struct FWS2RunStatsTestAccess;
	friend struct FWS2FirstStepsTestAccess;
	friend class FWS2CoopSignalsShopTest;
	friend class FWS2CoopSignalsCombatTest;
	friend class FWS2BrandmauerWeaponsTest;
	friend class FWS2HeroWeaponsTest;
	friend struct FWS2WeaponRateProof;
	friend struct FWS2WeaponMuzzleProof;
	static constexpr int32 StartingMaterials = 46;
	void SpawnWorld();
	void EnsurePlayerForController(APlayerController* Controller);
	void SpawnPlayerForController(APlayerController* Controller, int32 Slot, const FString& HeroId);
	void SpawnHenryForPlayer(AWS2PlayerPawn* Pawn);
	void DestroyHenrys();
	void DestroyHenryFor(AWS2PlayerPawn* Pawn);
	bool HasActiveLanReconnectRun() const;
	void IssueLanReconnectCredential(APlayerController* Controller);
	void TickLanReconnect(double Now);
	void ResolveLanReconnectAsFresh(AWS2PlayerController* Controller, const TCHAR* Reason);
	void TraceLanReconnect(const TCHAR* Event, const AWS2PlayerPawn* Pawn, int32 Slot, const TCHAR* Reason = TEXT("")) const;
	FVector SpawnLocationForSlot(int32 Slot) const;
	FString HeroForSlot(int32 Slot) const;
	/**
	 * Applies the mode gate to one requested figure and traces a replacement.
	 * Source names the caller (join, request, spawn) so a LAN log shows which
	 * path handed out the fallback.
	 */
	FString ResolveHeroForMode(const FString& RequestedId, int32 Slot, const TCHAR* Source) const;
	void UpdateState(float DeltaSeconds);
	/** Resolves the replicated wave clock incl. bTimedWave and traces mode/wave/phase changes. */
	void PublishWaveClock();
	void UpdateNetState();
	int32 ResolvePlayerSlot(const AWS2PlayerPawn* Pawn) const;
	int32& MutableMaterialBalance(AWS2PlayerPawn* Pawn);
	void SyncMaterialView();
	void CheckAutomation(float RealTime);
	void TickWeaponAudioProof(float RealTime);
	void TickProfileTransferProof(float RealTime);
	void TickWeaponProjectileProof(float RealTime);
	void TickReloadProof(float RealTime);
	void TickShopIntermissionProof();
	void TickCampaignProof();
	void TickRunOutcomeProof();
	void TickCoopProgressProof();
	void NetVerifyTick(float RealTime);
	void SpawnNetVerifyTargets();
	void LogPerformance(float RealTime);
	void TickBenchmark(float RealTime);
	struct FPersonalShop;
	void BuildLevelRewardOffers();
	void RefillMerchant(AWS2PlayerPawn* Pawn, FPersonalShop& Personal);
	void SetPersonalOffers(AWS2PlayerPawn* Buyer, FPersonalShop& Personal, TArray<FWS2ShopOffer> Offers);
	/** Compatibility overload for callers without a buyer; compare rows stay empty. */
	void SetPersonalOffers(FPersonalShop& Personal, TArray<FWS2ShopOffer> Offers);
	/**
	 * Single refresh path for a buyer's shop offers. Optionally bumps the shop
	 * revision, re-links every card to it, updates weapon tiers and rebuilds the
	 * "aktuell → nach Kauf" rows against the buyer's current stats.
	 */
	void RefreshPersonalOffers(AWS2PlayerPawn* Buyer, FPersonalShop& Personal, bool bBumpRevision);
	void InitializeShopSessions();
	void AddMerchantParticipant(AWS2PlayerPawn* Pawn);
	void SyncHostShopView();
	void AdvanceRewardRound();
	void PruneIntermissionPlayers();
	/** True while the two-process LAN shop proof runs. */
	bool IsLanIntermissionProof() const;
	void RunStatShopProof();
	void TrackShopOffers(const TArray<FWS2ShopOffer>& Offers);
	FString DescribeOffersJson(const TArray<FWS2ShopOffer>& Offers) const;
	FString BuildLevelUpsJson() const;
	FString BuildShopPoolProofJson() const;
	void RunWeaponMatrix();
	void ApplyAllItems();
	bool HasStandingPlayers() const;
	void FinishRun(EWS2RunOutcome Outcome);
	void BuildRunReport();
	bool WriteRunReportFile(FString& OutPath);
	void LoadProfile();
	void CommitProfile();
	void PersistProfile();
	void PersistFirstStepsProfile();
	void RefreshFirstStepsState();
	bool TryCompleteFirstStep(WS2FirstSteps::EStep Step, const AWS2PlayerPawn* Actor);
	void UpdateGuidedFirstSteps();
	bool CanUseSoloCheckpoint() const;
	void SaveSoloCheckpoint();
	void RestoreSoloCheckpoint(const UWS2SoloCheckpoint& Save);
	void ClearOwnedSoloCheckpoint();
	FGuid SoloRunId;
	UPROPERTY()
	TObjectPtr<UWS2SoloCheckpoint> PendingSoloCheckpoint;

	UPROPERTY()
	AWS2Arena* Arena = nullptr;

	UPROPERTY()
	AWS2Crowd* Crowd = nullptr;

	UPROPERTY()
	AWS2ArenaCamera* Camera = nullptr;

	UPROPERTY()
	UWS2WaveDirector* Director = nullptr;

	UPROPERTY()
	AWS2PlayerPawn* PlayerPawn = nullptr;

	UPROPERTY()
	AWS2GameState* NetState = nullptr;

	/** Removes roster entries whose pawn no longer exists (client disconnect). */
	void PruneInvalidPlayerPawns();

	TArray<AWS2PlayerPawn*> PlayerPawns;

	UPROPERTY()
	TArray<TObjectPtr<AWS2Henry>> Henrys;
	TMap<APlayerController*, TWeakObjectPtr<AWS2PlayerPawn>> ControllerPawns;
	TMap<AWS2PlayerPawn*, double> PlayerRespawnTimers;

	TSharedPtr<FWS2RunState> HudState;
	FWS2RunState State;
	/** One trace line per clock-mode change; 255 forces the first one. */
	uint8 LastTracedClockMode = 255;
	int32 LastTracedClockWave = -1;
	int32 LastTracedClockBossPhase = -1;

	// Keep the absolute platform clock in double precision until taking the elapsed time.
	double RealStartTime = 0.0;
	float LastRealSeconds = 0.f;
	float StatsAccum = 0.f;
	int32 StatsFrames = 0;
	float NextLogAt = 5.f;
	float NextShotAt = 8.f;
	bool bShotTaken = false;
	bool bAbilityAutoCastDone = false;
	float AbilityAutoCastAt = -1.f;
	bool bShot2Taken = false;
	bool bBossShotTaken = false;
	bool bNoScreenshots = false;
	bool bBossWasAlive = false;
	float BossShotTimer = -1.f;
	FWS2BossEdgeTracker BossEdge;
	float WaveClearTimer = 0.f;
	double NextWaveStartsAt = 0.0;
	double BossWaveClearAt = 0.0;
	TSet<FString> BossRewardSeen;
	TSet<int32> BossWaveClearedSeen;
	bool bShopOpenedForWave = false;
	int32 ShopForWave = 0;
	bool bPendingOutcomeCleanup = false;
	double HitStopUntil = 0.0;
	double HitStopStartedAt = 0.0;
	double SlowMoUntil = 0.0;
	float SlowMoScale = 1.f;
	int32 PerfectSlowMoCount = 0;
	bool bBountySpawned = false;
	bool bBountyActive = false;
	int32 BountyWave = 0;
	double BountyDeadline = 0.0;
	FString BountyEnemyName;
	bool bContractTookDamage = false;
	bool bContractBonusPaid = false;
	int32 ContractChoiceWave = 0;
	void UpdateWavePreview();
	void SpawnBountyElite(int32 InWave);
	void ExpireBounty(bool bShowToast);
	FString AddContractReward(const WS2StageOne::FContractOutcome& Outcome, WS2StageOne::EWaveContract Contract);
	FString EvaluateWaveContractOnClear();
	float ActiveHitStopSeconds = 0.f;
	double NextHitStopAt = 0.0;
	double LastCameraImpactAt = -1.0;
	int32 CameraImpactSequence = 0;
	EWS2CameraImpactKind LastCameraImpactKind = EWS2CameraImpactKind::None;
	FWS2PendingCameraImpact PendingCameraImpact;
	void FlushCameraImpact(double Now);
	/** Baut den serverautoritativen Kampfbericht der abgeschlossenen Welle (ohne Shop-Blockade). */
	void CaptureWaveCombatReport();
	void GetReportPawns(TArray<AWS2PlayerPawn*>& OutPawns) const;
	void CompleteWaveClear();
	void StartManualWaveCountdown(bool bSaveCheckpoint = true);
	bool bClockStarted = false;
	int32 PerfRequest = 0;
	int32 InvulnRequest = 0;
	bool bBenchmark = false;
	bool bBenchmarkFinished = false;
	int32 BenchmarkSeconds = 4;
	int32 BenchmarkEnemies = 300;
	int32 BenchmarkStage = -1;
	double BenchmarkStageStartedAt = 0.0;
	TArray<float> BenchmarkStageFrames;
	TArray<WS2Benchmark::FStageResult> BenchmarkStages;
	bool bBenchmarkOriginalAuto = true;
	int32 BenchmarkOriginalQuality = 2;
	int32 BenchmarkOriginalDensity = 0;
	float BenchmarkOriginalRenderScale = 1.f;
	TArray<int32> BenchmarkOriginalQualityGroups;

	struct FPersonalShop
	{
		double LastSlapAt = -10.0;
		TArray<FWS2ShopOffer> Offers;
		int32 Revision = 0;
		int32 MerchantRerolls = 0;
		int32 ShopRerolls = 0;
		bool bDone = false;
	};
	struct FParkedLanPlayer
	{
		TWeakObjectPtr<AWS2PlayerPawn> Pawn;
		FGuid RunId;
		int32 Slot = INDEX_NONE;
		double ExpiresAt = 0.0;
		double ReviveSecondsLeft = -1.0;
		uint32 MerchantPhase = 0;
		bool bHasMerchant = false;
		FPersonalShop Merchant;
	};
	TMap<TWeakObjectPtr<APlayerController>, FString> ActiveLanReconnectCredentials;
	TMap<TWeakObjectPtr<APlayerController>, double> PendingLanReconnectClaims;
	TMap<FString, FParkedLanPlayer> ParkedLanReconnectPlayers;
	uint32 CurrentMerchantPhase = 0;
	TMap<AWS2PlayerPawn*, FPersonalShop> PersonalShops;
#if !UE_BUILD_SHIPPING
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, TArray<FWS2ShopOffer>> ProofSavedShopOffers;
#endif
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, TMap<int32, FWS2ShopOffer>> ShopReservations;
	TMap<TWeakObjectPtr<const AWS2PlayerPawn>, int32> PersonalMaterialBalances;
	FWS2IntermissionQueue<TWeakObjectPtr<AWS2PlayerPawn>> RewardQueue;
	int32 ShopRevisionCounter = 0;
	TArray<FWS2ShopOffer> ShopOffers;
	bool bShopOpen = false;
	bool bLevelUpShop = false;
	float ShopTimer = 0.f;
	double ShopIntermissionProofOpenedAt = -1.0;
	double ShopIntermissionProofDeadline = 0.0;
	int32 ShopIntermissionProofWallet = 0;
	int32 ShopIntermissionProofExpectedCost = 0;
	int32 ShopIntermissionProofRevision = 0;
	int32 ShopIntermissionProofWaveTwoStarts = 0;
	float ShopIntermissionProofHp = 0.f;
	uint8 ShopIntermissionProofPhase = 0;
	int32 ShopIntermissionProofEventsAtOpen = 0;
	double ShopIntermissionProofNextAutoPickAt = 0.0;
	float ShopIntermissionProofLastClockSeconds = -1.f;
	int32 ShopIntermissionProofClockSamples = 0;
	int32 ShopIntermissionProofClockDrops = 0;
	int32 CampaignProofShopRevision = INDEX_NONE;
	double CampaignProofShopOpenedAt = -1.0;
	bool bCampaignProofAnnounced = false;
	int32 CampaignProofObservedWave = -1;
	int32 CampaignProofWaveStartLogged = -1;
	double CampaignProofDamageAtWaveStart = 0.0;
	double CampaignProofMovementEpoch = -1.0;
	double CampaignProofPendingEvadeAt = -1.0;
	double CampaignProofPendingEvadeResolveAt = 0.0;
	int32 CampaignProofPendingEvadeSerial = -1;
	int32 CampaignProofPendingEvadeKind = -1;
	FVector2D CampaignProofPendingEvadeHeading = FVector2D::ZeroVector;
	FVector2D CampaignProofRangedHeading = FVector2D::ZeroVector;
	bool CampaignProofRingLatched = false;
	int32 CampaignProofRingSerial = -1;
	double CampaignProofRingAngle = 0.0;
	double CampaignProofRingAnchorTime = 0.0;
	double CampaignProofRingRadius = 150.0;
	double CampaignProofRingRate = 0.0;
	int32 CampaignProofDangerWave = -1;
	FString CampaignProofWeapon;
	int32 CampaignProofWeaponTier = INDEX_NONE;
	bool bCampaignProofFixedLoadout = false;
	bool bCampaignProofScaling = false;
	bool bCampaignProofDeterministic = false;
	bool bCampaignProofLoadoutApplied = false;
	int32 RunOutcomeProofStep = 0;
	double RunOutcomeProofAt = 0.0;
	double RunOutcomeProofStartedAt = 0.0;
	bool bCoopClientVerdictReceived = false;
	bool bCoopClientVerdictPass = false;
	int32 CoopClientVerdictRunSerial = 0;
	int32 CoopClientVerdictWave = 0;
	int32 CoopClientVerdictCleared = 0;
	int32 CoopClientVerdictTarget = 0;
	int32 CoopClientVerdictBestBefore = 0;
	int32 CoopClientVerdictBest = 0;
	int32 CoopClientVerdictLevelBefore = 0;
	int32 CoopClientVerdictLevel = 0;
	int32 CoopClientVerdictXpGain = 0;
	bool bCoopClientVerdictNewBest = false;
	bool bCoopClientVerdictApplied = false;
	int32 CoopClientVerdictMedal = 0;
	float CoopClientVerdictFraction = 0.f;
	FString CoopClientVerdictTrack;
	FString CoopClientVerdictResultTrack;
	FString CoopClientVerdictSummary;
	FString CoopClientVerdictProgressDisplay;
	FString CoopClientVerdictSummaryDisplay;
	float SliceTimer = 0.f;
	bool bVictoryReportWritten = false;
	int32 HitStopCount = 0;
	int32 AutoRequest = 0;
	int32 ShotRequest = 0;
	int32 EliteRequest = 0;
	int32 NoBossRequest = 0;
	int32 PendingLevelUps = 0;
	int32 QuitRequest = 0;
	FString ShopPicks = TEXT("");
	int32 RerollCount = 0;
	int32 ItemsApplied = 0;
	int32 WeaponTiersFired = 0;

	// Run report collection (local only, never saved or replicated).
	double RunStartedAt = 0.0;
	int32 RunMaterialsEarned = 0;
	int32 RunMaterialsSpent = 0;
	int32 RunMaterialsRefunded = 0;
	int32 RunReportRerolls = 0;
	TArray<FWS2RunReportPurchase> RunReportPurchases;
	TArray<FWS2RunReportFusion> RunReportFusions;
	FWS2RunReportData RunReportData;
	FString RunReportText;
	FString RunReportFilePath;
	bool bRunReportAvailable = false;

	// Content proof switches.
	int32 AllTypesRequest = 0;
	int32 BossProofRequest = 0;
	int32 ArmsRequest = 0;
	int32 ItemsRequest = 0;
	FString ScreenshotName;
	FString ArenaId;
	int32 ShopPoolWeapons = 0;
	int32 ShopPoolTiers = 0;
	int32 ShopPoolItems = 0;
	int32 ShopPoolStats = 0;
	bool bPoolLogged = false;

	// Level-up / shop-pool proof state (written to the arena result JSON).
	TArray<FShopEvent> ShopEvents;
	int32 LevelUpCount = 0;
	int32 LevelUpShops = 0;
	TSet<FString> OfferedWeaponIds;
	TSet<FString> OfferedTiers;
	TSet<FString> OfferedItemIds;
	TSet<FString> OfferedStatIds;
	TSet<FString> OfferedElements;

	// Co-op / session state.
	FString StartupOptions;
	FString RequestedHeroId;
	bool bAutostart = false;
	bool bBrandmauer = false;
	bool bWeaponFusionEnabled = false;
	EWS2RunMode RunMode = EWS2RunMode::Standard;
	int32 RunSeed = 0;
	FString RunDateKey;
	/** 0 normal, 1 schwer, 2 albtraum, 3 meister; scales enemies and rewards. */
	int32 ThreatTier = 0;
	/** Reward multipliers of the current arena event (1 when none is active). */
	float WaveEventXpMul = 1.f;
	float WaveEventMaterialMul = 1.f;
	bool bLanContinuationRun = false;
	bool bProofMode = false;
	bool bWaitForDiscovery = false;
	bool bForceFullRun = false;
	int32 WeaponAudioProofTakes = 0;
	int32 WeaponAudioProofIndex = 0;
	int32 WeaponAudioProofFired = 0;
	float WeaponAudioProofNextAt = 1.5f;
	bool bWeaponProjectileProof = false;
	int32 WeaponProjectileProofIndex = 0;
	int32 WeaponProjectileProofFired = 0;
	float WeaponProjectileProofNextAt = 1.5f;
	float WeaponProjectileProofCaptureAt = -1.f;
	FString WeaponProjectileProofCaptureId;
	FString WeaponProjectileProofDir;
	bool bReloadProof = false;
	bool bReloadProofStarted = false;
	bool bReloadProofFinished = false;
	float ReloadProofStartedAt = -1.f;
	float ReloadProofWaitUntil = -1.f;
	/** Fire-rate proof state; the struct and WS2FireRateProof.cpp own the run. */
	FWS2WeaponRateProof WeaponRateProof;
	/** Runtime muzzle/ring proof state; WS2WeaponMuzzleProof.cpp owns the run. */
	FWS2WeaponMuzzleProof MuzzleProof;
	bool bWorldReady = false;
	bool bRunStarted = false;
	int32 RunSerial = 0;
	bool bProfileCommitted = false;
	bool bNetVerify = false;
	/** True only for the automated peer proof: the host waits for player two before StartRun. */
	bool bRequirePeerBeforeRun = false;
	int32 NetVerifyRequest = 0;
	float NetVerifyStart = -1.f;
	float NetVerifySpawnTime = -1.f;
	bool bNetVerifySpawned = false;
	bool bNetVerifyPickupSpawned = false;
	bool bNetVerifyReserveSpawned = false;
	bool bNetVerifyWaveShifted = false;
	int32 NextPlayerSlot = 0;

	UPROPERTY()
	UWS2SaveGame* Profile = nullptr;
#if WITH_DEV_AUTOMATION_TESTS
	/** Automation seam: CommitProfile updates the in-memory profile without touching local save slots. */
	bool bSkipProfileStorage = false;
#endif
	/** Guided movement tracker: real horizontal travel of the local player pawn. */
	TWeakObjectPtr<AWS2PlayerPawn> FirstStepsMovePawn;
	FVector FirstStepsLastPos = FVector::ZeroVector;
	bool bFirstStepsHasLastPos = false;
	float FirstStepsMoved = 0.f;

	void WriteSliceResult();
	void WriteArenaResult();
	void WriteVictoryReport();

	struct FFrameSample
	{
		float Time = 0.f;
		float Ms = 0.f;
		FString Tag;
	};

	/** Percentiles use the post-startup distribution; hitches keep their tag. */
	FString BuildFrameStatsJson(float& OutP99Fps, float& OutWorstWindowFps,
		float& OutStartupMaxMs, float& OutSustainedMaxMs, bool& bOutPass) const;

	TArray<FFrameSample> FrameSamples;
	TArray<WS2FrameProbe::FSample> FrameProbeSamples;
	void WriteFrameProbe() const;
	double LastFrameClock = 0.0;
	FString CurrentFrameTag = TEXT("startup");
};
