#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/PlayerController.h"
#include "WS2RunState.h"
#include "WS2PlayerController.generated.h"

class SWidget;
class SWS2Hud;
class AWS2ArenaCamera;
class AWS2GameState;
class AWS2PlayerPawn;
class UTouchInterface;
class UWS2LanReconnectClientSubsystem;
struct FWS2AbilityScreenPath;
enum class EWS2AbilityPathLayer : uint8;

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
	void ShowMenu();
	void HideMenu();
	void TogglePause();
	void RequestFire();
	void RequestAbility();
	void RequestEvade();
	int32 RecordMaterialPickup(int32 Amount);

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
	void PickShopOne() { PickShop(0); }
	void PickShopTwo() { PickShop(1); }
	void PickShopThree() { PickShop(2); }
	void PickShopFour() { PickShop(3); }
	void RerollShop();
	void ToggleShopReservation(int32 Index);
	void SkipShop();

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

protected:
	virtual void CreateTouchInterface() override;

	UFUNCTION(Server, Reliable)
	void ServerStartRun();

	UFUNCTION(Server, Reliable)
	void ServerPickShop(int32 Index, int32 ExpectedRevision);

	UFUNCTION(Server, Reliable)
	void ServerRecycleShopWeapon(int32 Slot, int32 ExpectedRevision);

	UFUNCTION(Server, Reliable)
	void ServerRerollShop(int32 ExpectedRevision);
	UFUNCTION(Server, Reliable)
	void ServerToggleShopReservation(int32 Index, int32 ExpectedRevision);

	UFUNCTION(Server, Reliable)
	void ServerReadyShop(int32 ExpectedRevision);


private:
	UFUNCTION()
	void OnRep_MaterialPickupTotal();

	void RefreshHudState();
	void PresentMenu(const TSharedRef<SWidget>& Screen, const TSharedRef<SWidget>& Focus);
	void ShowStudioIntro();
	void ShowLanWaitingLobby();
	void UpdateLanLobbyNetProof(const AWS2GameState* NetState);
	void ShowTitleMenu();
	void ShowOptionsMenu();
	void CloseRunOptions();
	void RefreshConfiguredKeys();
	void LoadSoloCheckpoint();
	void UpdateHudOverlayInput();
	void UpdateMobileTouchControls(const AWS2GameState* NetState);
	void ReleaseMobileTouchControls();
	bool HasRunOutcome() const;
	void RestartFinishedRun();
	void LeaveFinishedRun();
	void ReturnToTitle();
	void BeginLocalDeparture(bool bQuitGame);
	void FinishLocalDeparture();
	UWS2LanReconnectClientSubsystem* GetLanReconnectClient() const;
	void EscapeOrPause();
	void CancelShopOrLeaveRun();
	FText GetMaterialPickupText() const;
	TOptional<FVector2D> GetLocalPlayerMarkerPosition() const;
	void GatherAbilityCuePaths(TArray<FWS2AbilityScreenPath>& Paths, EWS2AbilityPathLayer PathLayer) const;
	bool AppendLocalDamageCuePaths(const AWS2GameState& NetState, TArray<FWS2AbilityScreenPath>& Paths) const;
	void CaptureLocalDamageCue(const AWS2GameState* NetState);
	void CaptureLocalAbilityCue(const AWS2GameState* NetState);
	void CaptureDartAbility(const AWS2GameState* NetState);
	void UpdateBossWarningProof(const AWS2GameState* NetState);
	void CaptureLocalPlayerMarker(const AWS2GameState* NetState);
	void CaptureShopProof();
	bool RefreshHiddenCaptureHud();
	void EnsureLocalView();
	void ShowClientLighting();
	void ShowPause();
	void HidePause();
	void StartSolo(const FString& HeroId, const FString& ArenaId, bool bResume = false);
	void HostLan(const FString& HeroId, const FString& ArenaId);
	void JoinLan(const FString& Address, const FString& HeroId);
	void StartLanDiscovery(bool bAutoJoin);
	void UpdateHostLoss();
	bool HasLiveServerLink() const;
	void BeginLanReconnect(int32 Wave, int32 Players);
	void UpdateNetVerify(float DeltaSeconds);
	void UpdatePauseVerify();
	void UpdateNetStatProof();
	void UpdateNetAbilityProof(const AWS2GameState* NetState);
	void UpdateShopIntermissionNetProof(const AWS2GameState* NetState);
	void UpdateRunOutcomeProof(const AWS2GameState* NetState);
	void SendVerifyKey(const FKey& Key, bool bPressed);

	TSharedPtr<SWidget> MenuWidget;
	TSharedPtr<SWS2Hud> HudWidget;
	TSharedPtr<SWidget> PauseWidget;
	TSharedPtr<FWS2RunState> HudState;
	TSharedPtr<SWidget> MobileActionWidget;
	TSharedPtr<SWidget> MobileMenuWidget;
	TArray<int32> ConfiguredActionIndices;
	TArray<FKey> AppliedMovementKeys;

	UPROPERTY(Transient)
	TObjectPtr<UTouchInterface> MobileTouchInterface;

	TOptional<bool> MobileTouchActive;
	FTimerHandle LanDepartureTimer;
	bool bLanDeparturePending = false;
	bool bQuitOnDeparture = false;

	// A cumulative receipt retains every collected unit when replication coalesces several pickups.
	UPROPERTY(ReplicatedUsing = OnRep_MaterialPickupTotal)
	int32 MaterialPickupTotal = 0;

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
	double ShopNetProofOpenedAt = -1.0;
	double ShopNetProofDeadline = 0.0;
	int32 ShopNetProofRevision = 0;
	int32 ShopNetProofMaterials = 0;
	int32 ShopNetProofCost = 0;
	uint8 ShopNetProofStage = 0;
	bool bShopProofRequested = false;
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
	FString BossWarningScreenshotName;
	FName BossWarningShotPattern;
	TSet<int32> SeenBossWarningSerials;
	mutable TSet<uint64> SeenSpawnWarningViews;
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
	bool bLanWaitingLobbyShown = false;
	bool bClientLightsSpawned = false;
	bool bLoggedRunState = false;
	bool bLoggedCadenceWaveView = false;
	bool bPausedByMe = false;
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
};
