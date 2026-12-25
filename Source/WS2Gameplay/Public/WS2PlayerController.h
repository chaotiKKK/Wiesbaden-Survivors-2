#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/PlayerController.h"
#include "Layout/Visibility.h"
#include "WS2Audio.h"
#include "WS2AutoQuality.h"
#include "WS2FlowFeel.h"
#include "WS2LanChatRules.h"
#include "WS2MovementInput.h"
#include "WS2PlayMode.h"
#include "WS2RunState.h"
#include "WS2TouchControls.h"
#include "WS2PlayerController.generated.h"

class SButton;
class SWidget;
class SWS2Hud;
class SEditableTextBox;
class SScrollBox;
class AWS2ArenaCamera;
class AWS2GameState;
class AWS2PlayerPawn;
class UTouchInterface;
class UWS2LanReconnectClientSubsystem;
struct FWS2AbilityScreenPath;
struct FWS2DamageNumberView;
namespace WS2Update { struct FRelease; }
enum class EWS2AbilityPathLayer : uint8;

USTRUCT()
struct FWS2MaterialPickupReceipt
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Total = 0;

	UPROPERTY()
	FVector_NetQuantize WorldOrigin = FVector::ZeroVector;

	UPROPERTY()
	bool bHasWorldOrigin = false;
};

UCLASS()
class WS2GAMEPLAY_API AWS2PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AWS2PlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PawnLeavingGame() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void ShowHud(const TSharedPtr<FWS2RunState>& InState);
	/** Kept for existing callers; enters the party screen in singleplayer mode. */
	void ShowMenu();
	void ShowSoloMenu();
	void StartEndless();
	void StartDaily();
	void ShowMultiplayerMenu();
	void HideMenu();
	void TogglePause();
	/** Pauses a solo run when the window goes to the background. */
	void TickFocusPause();
	void RequestFire();
	void RequestAbility();
	bool CanRequestEvade() const;
	void RequestEvade();
	int32 RecordMaterialPickup(int32 Amount, TOptional<FVector> WorldOrigin = {});
	/** Replays the host's session-only history to a newly joined controller. */
	void ReplayLanChatTo(AWS2PlayerController* Recipient);

	UFUNCTION(Client, Reliable)
	void ClientReceiveReconnectCredential(FGuid RunId, const FString& Token);

	UFUNCTION(Client, Reliable)
	void ClientRequestReconnectClaim(FGuid RunId);

	UFUNCTION(Client, Reliable)
	void ClientReconnectClaimResult(bool bRestored);

	UFUNCTION(Server, Reliable)
	void ServerClaimReconnect(FGuid RunId, const FString& Token);

	UFUNCTION(Server, Reliable)
	void ServerAbandonReconnect();

	UFUNCTION(Client, Reliable)
	void ClientAcknowledgeReconnectAbandon();

	virtual void SetupInputComponent() override;

	void PickShop(int32 Index);
	void RecycleShopWeapon(int32 Slot);
	void FuseShopWeapons(int32 Target, int32 Source);
	void PickShopOne() { PickShop(0); }
	void PickShopTwo() { PickShop(1); }
	void PickShopThree() { PickShop(2); }
	void PickShopFour() { PickShop(3); }
	void RerollShop();
	void ChooseWaveContract(int32 Contract);
	void ToggleShopReservation(int32 Index);
	void SkipShop();
	void SkipFirstSteps();
	void RequestShopSlap();

	UFUNCTION(Server, Unreliable)
	void ServerRequestShopSlap();

	UFUNCTION(Client, Unreliable)
	void ClientPlayShopSlap();

	UFUNCTION(Client, Reliable)
	void ClientPlayShopChoice(bool bApplied, bool bLevelUp);

	UFUNCTION(Client, Reliable)
	void ClientHaptic(uint8 Event);

	UFUNCTION(Client, Reliable)
	void ClientRecordFusionDiscovery(const FString& RecipeId);

	UFUNCTION(Client, Reliable)
	void ClientReceiveLanContinuation(FGuid TransferId, const TArray<uint8>& Bytes);

	UFUNCTION(Server, Reliable)
	void ServerAcknowledgeLanContinuation(FGuid TransferId);

	UFUNCTION(Exec)
	void WS2Perf(int32 Value);

	UFUNCTION(Exec)
	void WS2Spawn(int32 Count);

	UFUNCTION(Exec)
	void WS2Host(const FString& ArenaId);

	UFUNCTION(Exec)
	void WS2Join(const FString& Address);

	UFUNCTION(Exec)
	void WS2Start();

	/** Re-runs the GitHub release check; the banner updates when it returns. */
	UFUNCTION(Exec)
	void WS2CheckForUpdates();

	/** Opens the release page of the newest known update in the browser. */
	UFUNCTION(Exec)
	void WS2OpenUpdatePage();

	/** Read-only Adrenalin value from the local HUD state, for HUD/render proofs. */
	float GetHudAdrenalineSecondsLeft() const;
	/** Effective boss guide band below the measured top HUD stack, as a viewport-height fraction. */
	float GetBossHudSafeTopFraction() const;
	/** Measured bottom edge of the rendered top HUD card stack as a viewport-height fraction (0 if not laid out yet). */
	float GetTopHudStackBottomFraction() const;
	/** Proof helper: pixel bounds of the BOSS guide arrow and its label, plus the label count. */
	bool GetBossThreatArrowScreenBounds(FBox2D& OutPixelBounds, int32& OutLabelCount) const;

protected:
	virtual void CreateTouchInterface() override;

	UFUNCTION(Server, Reliable)
	void ServerStartRun();

	/** Sends the local coop-proof verdict with the real HUD values and visible texts to the host. */
	UFUNCTION(Server, Reliable)
	void ServerSubmitCoopProofVerdict(int32 InRunSerial, bool bInPass, int32 InWave, int32 InCleared, int32 InTarget,
		int32 InBestBefore, int32 InBest, int32 InLevelBefore, int32 InLevel, int32 InXpGain, bool bInNewBest,
		bool bInApplied, int32 InMedal, float InFraction, const FString& InTrack, const FString& InResultTrack,
		const FString& InSummary, const FString& InProgressDisplay, const FString& InSummaryDisplay);

	/** Only the owner may ask the host to change their own waiting-lobby hero. */
	UFUNCTION(Server, Reliable)
	void ServerChooseLobbyHero(const FString& RequestedHeroId);

	UFUNCTION(Server, Reliable)
	void ServerSetLobbyReady(bool bReady);
	/** Host-only: removes a guest from the waiting lobby. */
	UFUNCTION(Server, Reliable)
	void ServerKickLobbyPlayer(int32 Slot);
	/** Host confirmation of the visible lobby settings before the start. */
	bool bLanSettingsConfirmed = false;
	bool bKeepRelayHostOnHostLan = false;
	FString PendingRelayHostHero;
	FString PendingRelayHostArena;
	FString PendingRelayJoinHero;
	double PendingRelayDeadline = 0.0;
	FString LastRelayNotice;

	UFUNCTION(Server, Reliable)
	void ServerPickShop(int32 Index, int32 ExpectedRevision);

	UFUNCTION(Server, Reliable)
	void ServerRecycleShopWeapon(int32 Slot, int32 ExpectedRevision);

	UFUNCTION(Server, Reliable)
	void ServerFuseShopWeapons(int32 Target, int32 Source, int32 ExpectedRevision);

	UFUNCTION(Server, Reliable)
	void ServerRerollShop(int32 ExpectedRevision);
	UFUNCTION(Server, Reliable)
	void ServerChooseWaveContract(uint8 Contract, int32 ExpectedPreviewWave);
	UFUNCTION(Server, Reliable)
	void ServerToggleShopReservation(int32 Index, int32 ExpectedRevision);

	UFUNCTION(Server, Reliable)
	void ServerReadyShop(int32 ExpectedRevision);


private:
	friend struct FWS2ScreenShakeOffTestAccess;
	UFUNCTION(Server, Reliable)
	void ServerSendLanChat(const FString& Text);

	UFUNCTION(Client, Reliable)
	void ClientReceiveLanChat(const FString& Sender, const FString& Text);

	UFUNCTION()
	void OnRep_MaterialPickupReceipt();

	void RefreshHudState();
	void TickAutoQuality(float DeltaSeconds);
	void UpdateHudCapture();
	void UpdateDamageNumberCapture();
	void PresentMenu(const TSharedRef<SWidget>& Screen, const TSharedRef<SWidget>& Focus);
	void ShowStudioIntro();
	/** Optional visual mod start; only reached through -ws2brandmauer=1. */
	void ShowBrandmauer();
	/** Neutral OBS backdrop (plenum/ballot) for -ws2brandmauerobs=. */
	void ShowBrandmauerObs(const FString& Kind);
	void ShowLanWaitingLobby();
	void ShowPartyMenu(WS2PlayMode::EMode Mode);
	void UpdateLanLobbyNetProof(const AWS2GameState* NetState);
	void ShowTitleMenu();
	void ShowCreditsMenu();
	void ShowOptionsMenu();
	TSharedRef<SWidget> BuildReadabilityOptionsBody(bool bTouch);
	void ShowControlsMenu();
	void CloseRunOptions();
	void RefreshConfiguredKeys();
	void LoadSoloCheckpoint();
	void UpdateHudOverlayInput();
	void UpdateLanChat(const AWS2GameState* NetState);
	void OpenLanChat();
	void CloseLanChat();
	void RemoveLanChat();
	void SendLanChat();
	/** Shared path for the in-game overlay and the lobby field. */
	bool SubmitLanChatText(const FString& Raw);
	/** Readable, scrollable history plus input for the LAN waiting lobby. */
	TSharedRef<SWidget> MakeLobbyChatPanel(bool bTouch);
	bool IsLanChatAvailable() const;
	void UpdateMobileTouchControls(const AWS2GameState* NetState);
	void ReleaseMobileTouchControls();
	/** Drops the overlay so the next tick rebuilds it from the saved layout. */
	void RebuildMobileTouchControls();
	void HandleTouchAction(WS2Touch::EAction Action, bool bPressed);
	bool IsTouchActionEnabled(WS2Touch::EAction Action) const;
	void ApplyTouchMovement();
	bool HasRunOutcome() const;
	void RestartFinishedRun();
	void LeaveFinishedRun();
	void SaveCopyRunReport(FString& OutFeedback);
	void ReturnToTitle();
	void BeginLocalDeparture(bool bQuitGame);
	void FinishLocalDeparture();
	void ContinueLanAsSolo();
	UWS2LanReconnectClientSubsystem* GetLanReconnectClient() const;
	const WS2Update::FRelease* FindAvailableUpdate() const;
	void OpenUpdateRelease();
	void DismissUpdate();
#if !UE_BUILD_SHIPPING
	/** Dev-only: -ws2dismissat / -ws2openat / -ws2recheckat at a fixed time. */
	void ScheduleUpdateSeams();
	/** Dev-only: -ws2uitest exercises every title button with real Slate input. */
	void StartTitleMenuUiTest(const TMap<FName, TSharedPtr<SButton>>& InButtons);
	void StepTitleMenuUiTest();
	void StepTitleFocusUiTest();
	void FinishTitleMenuUiTest();
	/** Dev-only: -ws2menutest clicks through Solo, Multiplayer and Brandmauer menus. */
	void TickMenuUiTest();
	/** Dev-only: -ws2shopclicktest buys, rerolls, reserves and closes the shop by real Slate click. */
	void TickShopUiTest(const AWS2GameState* NetState);
	TMap<FName, TSharedPtr<SButton>> UiTestButtons;
	TArray<FName> UiTestOrder;
	int32 UiTestIndex = 0;
	int32 UiFocusStep = 0;
	bool bUiTestStarted = false;
	bool bUiTestRunning = false;
	FTimerHandle UiTestTimer;
#endif
	FString RunningVersion() const;
	EVisibility UpdateBannerVisibility() const;
	FText UpdateBannerLabel() const;

	FString DismissedUpdateTag;
	mutable FString CachedRunningVersion;
	mutable FString CachedUpdateLabelTag;
	mutable FText CachedUpdateLabel;
	mutable FString CachedVisibilityTag;
	mutable FString CachedVisibilityDismissed;
	mutable bool bCachedNoticeDue = false;
	void EscapeOrPause();
	/** Switches between top-down and third-person camera (local view only). */
	void ToggleCameraMode();
	/** Shipping-safe release proof driver for HUD stress shots, title flows and the third-person camera. */
	void TickReleaseProof();
	void TickMobileHudStateProof();
	void CancelShopOrLeaveRun();
	FText GetMaterialPickupText() const;
	TOptional<FVector2D> GetLocalPlayerMarkerPosition() const;
	TOptional<FVector2D> GetLocalPlayerHeadPosition() const;
	void AppendLocalBladePath(const AWS2PlayerPawn& LocalPawn, TArray<FWS2AbilityScreenPath>& Paths) const;
	TOptional<FVector2D> ProjectHudPosition(const FVector& WorldPosition) const;
	void GatherDamageNumbers(TArray<FWS2DamageNumberView>& Out) const;
	void GatherAbilityCuePaths(TArray<FWS2AbilityScreenPath>& Paths, EWS2AbilityPathLayer PathLayer) const;
	bool AppendLocalDamageCuePaths(const AWS2GameState& NetState, TArray<FWS2AbilityScreenPath>& Paths) const;
	void CaptureLocalDamageCue(const AWS2GameState* NetState);
	void CaptureLocalAbilityCue(const AWS2GameState* NetState);
	void CaptureDartAbility(const AWS2GameState* NetState);
	void UpdateBossWarningProof(const AWS2GameState* NetState);
	/** Dev-only: captures real non-boss ground danger markers with -ws2dangerproof (option on). */
	void UpdateDangerMarkerProof();
	void CaptureLocalPlayerMarker(const AWS2GameState* NetState);
	void CaptureShopProof();
	bool RefreshHiddenCaptureHud();
	void EnsureLocalView();
	void ShowClientLighting();
	void ShowPause();
	void HidePause();
	void StartSolo(const FString& HeroId, const FString& ArenaId, bool bResume = false,
		EWS2RunMode Mode = EWS2RunMode::Standard, int32 Seed = 0);
	void HostLan(const FString& HeroId, const FString& ArenaId);
	void HostRelay(const FString& HeroId, const FString& ArenaId);
	void JoinLan(const FString& Address, const FString& HeroId);
	bool BeginRelayJoin(const FString& RelayHost, int32 RelayPort, const FString& Code, const FString& HeroId, bool bStandard = false);
	void TickRelaySession(float DeltaSeconds);
	void ShowRelayFallbackMessage(const FString& Reason);
	class UWS2RelaySubsystem* GetRelaySubsystem() const;
	void StartLanDiscovery(bool bAutoJoin);
	void UpdateHostLoss();
	bool HasLiveServerLink() const;
	void BeginLanReconnect(int32 Wave, int32 Players);
	void UpdateNetVerify(float DeltaSeconds);
	void UpdatePauseVerify();
	void UpdateFocusPauseProof();
	bool IsFocusPauseDisabled() const;
	void TryFocusPause(bool bForceBackground);
	void HandleAppBackgrounded();
	void HandleAppForegrounded();
	void UpdateNetStatProof();
	void UpdateNetAbilityProof(const AWS2GameState* NetState);
	void UpdateShopIntermissionNetProof(const AWS2GameState* NetState);
	void UpdateRunOutcomeProof(const AWS2GameState* NetState);
	void SendVerifyKey(const FKey& Key, bool bPressed);

	TSharedPtr<SWidget> MenuWidget;
	TSharedPtr<SWidget> BrandmauerBadge;
	TSharedPtr<SWS2Hud> HudWidget;
	TSharedPtr<SWidget> PauseWidget;
	TSharedPtr<FWS2RunState> HudState;
	/** Remote guest cache of the local profile's fusion collection. */
	int32 CollectionCacheRun = INDEX_NONE;
	int32 CollectionCacheRevision = INDEX_NONE;
	TArray<FString> CollectionCacheIds;
	/** Buffered local ability press (last 0.15 s of cooldown). */
	FWS2AbilityInput AbilityInput;
	WS2FlowFeel::FCalloutState FlowCallout;
	TSharedPtr<SWidget> MobileTouchWidget;
	uint32 LastHudDamageNumberRevision = 0;
	double HudCaptureFirstSampleAt = -1.0;
	double HudCaptureReadyAt = -1.0;
	bool bHudCaptureShadersFinished = false;
	bool bHudCaptureRequested = false;
	bool bDamageNumberCaptureRequested = false;
	TSharedPtr<SWidget> MobileMenuWidget;
	WS2Touch::FLayout TouchLayout;
	WS2Touch::FHoldState TouchHold;
	TOptional<bool> MobileTouchShopMode;
	bool bTouchLayoutLoaded = false;
	bool bTouchDroveMove = false;
	TSharedPtr<SWidget> LanChatWidget;
	TSharedPtr<SEditableTextBox> LanChatInput;
	TSharedPtr<SScrollBox> LanChatScroll;
	/** Input and scroll box of the lobby chat; reused across menu rebuilds. */
	TSharedPtr<SEditableTextBox> LobbyChatInput;
	TSharedPtr<SScrollBox> LobbyChatScroll;
	TWeakPtr<SWidget> LanChatPreviousFocus;
	TArray<WS2LanChat::FLine> LanChatHistory;
	FText LanChatTranscript;
	FText LanChatLatest;
	double LanChatLastReceivedAt = -1.0;
	double LanChatLastSentAt = -1.0;
	double LanChatLastAcceptedAt = -1.0;
	bool bLanChatOpen = false;
	TArray<int32> ConfiguredActionIndices;
	TArray<FKey> AppliedMovementKeys;

	UPROPERTY(Transient)
	TObjectPtr<UTouchInterface> MobileTouchInterface;

	TOptional<bool> MobileTouchActive;
	FTimerHandle StudioIntroTimer;
	FTimerHandle LanDepartureTimer;
	bool bLanDeparturePending = false;
	bool bQuitOnDeparture = false;
	FGuid OutgoingLanContinuation;
	FTimerHandle LanContinuationTimer;

	// A cumulative receipt retains every collected unit when replication coalesces several pickups.
	UPROPERTY(ReplicatedUsing = OnRep_MaterialPickupReceipt)
	FWS2MaterialPickupReceipt MaterialPickupReceipt;

	int32 LastMaterialPickupTotal = 0;
	int32 MaterialPickupBatch = 0;
	FText MaterialPickupText;
	double MaterialPickupUntil = 0.0;

	bool bHudOverlayHasInput = false;
	bool bLeavingFinishedRun = false;
	bool bRunOutcomeProof = false;
	int32 LastTracedRunSerial = 0;
	EWS2RunOutcome LastTracedRunOutcome = EWS2RunOutcome::InProgress;
	bool bLastTracedRevivePending = false;
	FString RunOutcomeScreenshotName;
	FString RunProgressScreenshotName;
	int32 RunProgressScreenshotWave = 5;
	FString LastTracedProgressSignature;
#if !UE_BUILD_SHIPPING
	int32 LastCoopClientProofRun = 0;
	FString CoopVerdictOverride;
#endif
	double ShopNetProofOpenedAt = -1.0;
	double ShopNetProofDeadline = 0.0;
	int32 ShopNetProofRevision = 0;
	int32 ShopNetProofMaterials = 0;
	int32 ShopNetProofCost = 0;
	uint8 ShopNetProofStage = 0;
	/** Largest replicated countdown value the guest HUD received; proves the clock is fed. */
	float ShopNetProofMaxClockSeconds = 0.f;
	float ShopNetProofMinClockSeconds = 10.f;
	float ShopNetProofLastClockSeconds = -1.f;
	int32 ShopNetProofClockDrops = 0;
	bool bShopNetProofClockWentBackwards = false;
	double ShopNetProofNextReadyAt = 0.0;
	bool bShopProofRequested = false;
	bool bMobileUiProofForceWaiting = false;
#if !UE_BUILD_SHIPPING
	bool bMobileUiProofChat = false;
#endif
	FString ShopProofScreenshotName;
	bool bNetStatProof = false;
	int32 NetStatProofRevision = 0;
	float NetStatProofMaxHp = 0.f;
	bool bNetAbilityProof = false;
	bool bNetAbilityProofInputSent = false;
	FString NetAbilityProofHero;
	FString AbilityScreenshotName;
	FString DamageScreenshotName;
	mutable TWeakObjectPtr<AWS2PlayerPawn> LastDamageViewPawn;
	mutable uint16 LastDamageViewSequence = 0;
	uint16 LastHurtHudSequence = 0;
	bool bLastHudLevelUp = false;
	FString BossWarningScreenshotName;
	FName BossWarningShotPattern;
	TSet<int32> SeenBossWarningSerials;
	double BossWarningVisibleSince = 0.0;
	int32 VisibleBossWarningSerial = 0;
	bool bBossWarningTrace = false;
	bool bDartFlightCaptured = false;
	bool bBullseyeCaptured = false;

	FString LocatorScreenshotName;
	int32 LocatorMinEnemies = 0;
	double LocatorReadySince = 0.0;

	TWeakObjectPtr<AWS2ArenaCamera> LocalCamera;
	FVector2D LastArenaExtent = FVector2D::ZeroVector;
	bool bHudCreated = false;
	bool bMenuVisible = false;
	bool bSelectedBrandmauer = false;
	bool bLanWaitingLobbyShown = false;
	bool bClientLightsSpawned = false;
	bool bLoggedCadenceWaveView = false;
	bool bPausedByMe = false;
	/** True while the pause menu was opened by a lost window focus. */
	bool bPausedForFocusLoss = false;
	/** True while the pause was opened by the Android background callback. */
	bool bPausedByAppBackground = false;
	bool bRunOptionsOpen = false;
	bool bConfirmReturnToTitle = false;
	bool bNetVerify = false;
	bool bNetVerifyStarted = false;
	float NetVerifyElapsed = 0.f;
	bool bNetVerifyKeyDown = false;
	bool bNetVerifyKeyUp = false;
	bool bNetVerifyFired = false;
	bool bNetVerifyEvade = false;
	bool bNetVerifyQuit = false;
	bool bNetVerifyOtherMoved = false;
	bool bNetVerifyHostSeen = false;
	bool bNetVerifyLocalProbe = false;
	FVector NetVerifyOtherStart = FVector::ZeroVector;
	TWeakObjectPtr<AWS2PlayerPawn> NetVerifyOtherPawn;
	int32 NetVerifyLastWave = -1;
	int32 NetVerifyLastMaterials = -1;
	int32 NetVerifyLastPickups = -1;
	int32 NetVerifyLastAlive = -1;
	int32 NetVerifyLastProjectiles = -1;
	int32 NetVerifyLastPlayers = -1;
	int32 NetVerifyPeakPlayers = 0;
	bool bNetVerifyRequirePeer = false;
	bool bNetVerifyJoinTimedOut = false;
	double NetVerifyWallStart = 0.0;
	float NetVerifyJoinTimeout = 0.f;
	float NetVerifyWindow = 10.5f;
	float NetVerifyStateTimer = 0.f;
	TArray<int32> NetVerifyLastLevels;
	bool bPauseVerify = false;
	int32 PauseVerifyStage = 0;
	double PauseVerifyWall = 0.0;
	FVector PauseVerifyLocation = FVector::ZeroVector;
	float PauseVerifyWorldTime = 0.f;
	float PauseVerifyWaveTime = 0.f;
	FDelegateHandle AppBackgroundDelegateHandle;
	FDelegateHandle AppForegroundDelegateHandle;
	bool bFocusPauseProof = false;
	int32 FocusPauseProofStage = 0;
	double FocusPauseProofWall = 0.0;
	double FocusPauseProofBackgroundWall = 0.0;
	double FocusPauseProofResumeWall = 0.0;
	float FocusPauseProofWorld = 0.f;
	float FocusPauseProofWaveTime = 0.f;
	int32 FocusPauseProofWave = 0;
	FVector FocusPauseProofPawn = FVector::ZeroVector;
	float FocusPauseProofHp = 0.f;
	int32 FocusPauseProofAlive = 0;
	int32 FocusPauseProofKills = 0;
	uint64 FocusPauseProofEnemyLife = 0;
	FVector2D FocusPauseProofEnemyPos = FVector2D::ZeroVector;
	float FocusPauseProofEnemyHp = 0.f;
	bool FocusPauseProofHoldEnemySeen = false;
	double FocusPauseProofHoldWall = 0.0;
	float FocusPauseProofHoldWorld = 0.f;
	float FocusPauseProofHoldWaveTime = 0.f;
	FVector FocusPauseProofHoldPawn = FVector::ZeroVector;
	float FocusPauseProofHoldHp = 0.f;
	int32 FocusPauseProofHoldAlive = 0;
	int32 FocusPauseProofHoldKills = 0;
	FVector2D FocusPauseProofHoldEnemyPos = FVector2D::ZeroVector;
	float FocusPauseProofHoldEnemyHp = 0.f;
	bool FocusPauseProofHoldOk = false;
	bool FocusPauseProofResumeOk = false;
	bool FocusPauseProofPollOk = false;
	float FocusPauseProofPollWorld = 0.f;
	double FocusPauseProofPollLossWall = 0.0;
	double FocusPauseProofPollResumeWall = 0.0;
	float FocusPauseProofPollResumeWorld = 0.f;
	WS2AutoQuality::FController AutoQualityController;
	bool bAutoQualityInitialized = false;
	WS2Audio::FSecondaryReadyCueTracker SecondaryReadyCue;
};
