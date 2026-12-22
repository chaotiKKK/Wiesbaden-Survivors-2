#include "WS2GameMode.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2CoopSignals.h"
#include "WS2Crowd.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2PlayerState.h"
#include "WS2SaveGame.h"
#include "WS2WaveDirector.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2RunOutcome, Log, All);

bool AWS2GameMode::HasStandingPlayers() const
{
	return PlayerPawns.ContainsByPredicate([](const AWS2PlayerPawn* Pawn)
	{
		return IsValid(Pawn) && !Pawn->bDown;
	});
}

void AWS2GameMode::OnPlayerDown(AWS2PlayerPawn* DownedPawn)
{
	if (!bRunStarted || HasFinishedRun() || !IsValid(DownedPawn))
	{
		return;
	}
	if (!HasStandingPlayers())
	{
		FinishRun(EWS2RunOutcome::Defeat);
		return;
	}
	constexpr double ReviveDelay = static_cast<double>(WS2CoopSignals::DownReviveSeconds);
	PlayerRespawnTimers.Add(DownedPawn, GetWorld()->GetTimeSeconds() + ReviveDelay);
	if (NetState)
	{
		NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::Down), DownedPawn->GetActorLocation());
	}
	AddToast(FString::Printf(TEXT("%s ist ausgeschaltet"), *DownedPawn->GetHeroName()), 2.2f);
	ShowCoopSignal(WS2CoopSignals::EKind::Down, DownedPawn);
}

void AWS2GameMode::FinishRun(EWS2RunOutcome Outcome)
{
	if (!bRunStarted || HasFinishedRun())
	{
		return;
	}
	const bool bWon = Outcome == EWS2RunOutcome::Victory;
	State.Outcome = Outcome;
	if (Director)
	{
		State.Wave = Director->GetWave();
		Director->StopRun(bWon);
	}
	State.bWaveActive = false;
	State.WaveTimeLeft = 0.f;
	State.Status = bWon ? TEXT("ARENA GESCHAFFT") : TEXT("VERSUCH BEENDET");
	State.ToastTime = 0.f;
	bShopOpen = false;
	bLevelUpShop = false;
	ExpireBounty(false);
	State.ActiveWaveContract = 0;
	bContractTookDamage = false;
	bContractBonusPaid = false;
	ShopOffers.Reset();
	ShopTimer = 0.f;
	WaveClearTimer = 0.f;
	NextWaveStartsAt = 0.0;
	BossWaveClearAt = 0.0;
	PlayerRespawnTimers.Reset();
	// Damage can finish a run while Crowd is iterating projectile or enemy arrays.
	bPendingOutcomeCleanup = true;
	SliceTimer = bWon ? 3.f : 0.f;
	SetFrameTag(bWon ? TEXT("arena-complete") : TEXT("arena-defeat"));
	State.RunBestWaveBefore = 0;
	State.RunSummaryXpGain = 0;
	State.RunSummaryMedal = 0;
	State.bRunSummaryNewBest = false;
	State.bRunSummaryProfileApplied = false;
	// CommitProfile is the single owner of the profile delta and fills the
	// completion summary from the profile update that really happened.
	CommitProfile();
	ClearOwnedSoloCheckpoint();

	if (NetState)
	{
		NetState->MulticastSfx(static_cast<uint8>(bWon ? WS2Audio::ESfx::Win : WS2Audio::ESfx::Defeat),
			FVector::ZeroVector);
	}
	if (bWon)
	{
		UE_LOG(LogWS2RunOutcome, Display, TEXT("ARENA COMPLETE arena=%s after wave %d (%d kills, %d shots, %d hits)"),
			*ArenaId, State.Wave, State.Kills, Crowd ? Crowd->GetProjectileFires() : 0, Crowd ? Crowd->GetProjectileHits() : 0);
	}
	const FString Marker = FString::Printf(TEXT("RUN OUTCOME run=%d outcome=%s wave=%d kills=%d level=%d players=%d materials=%d"),
		RunSerial, bWon ? TEXT("victory") : TEXT("defeat"), State.Wave, State.Kills, State.Level, PlayerPawns.Num(), State.Materials);
	UE_LOG(LogWS2RunOutcome, Display, TEXT("%s"), *Marker);
	WS2PackageTrace::Write(Marker);
}

void AWS2GameMode::RestartFinishedRun()
{
	if (!HasFinishedRun() || !Director || PlayerPawns.IsEmpty())
	{
		return;
	}

	struct FReturningPlayer
	{
		APlayerController* Controller = nullptr;
		int32 Slot = 0;
		FString HeroId;
	};
	TArray<FReturningPlayer> Returning;
	for (AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		APlayerController* Controller = IsValid(Pawn) ? Pawn->GetController<APlayerController>() : nullptr;
		if (const AWS2PlayerState* PS = Controller ? Controller->GetPlayerState<AWS2PlayerState>() : nullptr)
		{
			Returning.Add({Controller, PS->Slot, Pawn->SelectedHeroId});
		}
	}
	if (Returning.IsEmpty())
	{
		return;
	}
	WriteVictoryReport();
	Returning.Sort([](const FReturningPlayer& A, const FReturningPlayer& B) { return A.Slot < B.Slot; });

	if (Crowd)
	{
		Crowd->ResetForRun();
	}
	if (Arena)
	{
		Arena->ResetForRun();
	}
	for (AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		if (IsValid(Pawn))
		{
			if (Crowd)
			{
				Crowd->RemovePlayer(Pawn);
			}
			Pawn->Destroy();
		}
	}
	PlayerPawns.Reset();
	ControllerPawns.Reset();
	PlayerPawn = nullptr;

	const FString ArenaName = State.ArenaName;
	const FString ArenaMods = State.ArenaMods;
	const int32 ContinuingShopRevision = State.ShopRevision;
	State = FWS2RunState();
	State.ArenaName = ArenaName;
	State.ArenaMods = ArenaMods;
	State.ShopRevision = ContinuingShopRevision;
	State.Materials = StartingMaterials;
	ShopPicks.Reset();
	ShopEvents.Reset();
	OfferedWeaponIds.Reset();
	OfferedTiers.Reset();
	OfferedItemIds.Reset();
	OfferedStatIds.Reset();
	OfferedElements.Reset();
	LevelUpCount = LevelUpShops = PendingLevelUps = 0;
	RerollCount = ItemsApplied = WeaponTiersFired = 0;
	HitStopCount = 0;
	HitStopUntil = 0.0;
	HitStopStartedAt = 0.0;
	ActiveHitStopSeconds = 0.f;
	NextHitStopAt = 0.0;
	SlowMoUntil = 0.0;
	SlowMoScale = 1.f;
	bBountySpawned = false;
	bBountyActive = false;
	BountyWave = 0;
	BountyDeadline = 0.0;
	BountyEnemyName.Reset();
	bContractTookDamage = false;
	bContractBonusPaid = false;
	ContractChoiceWave = 0;
	LastCameraImpactAt = -1.0;
	LastCameraImpactKind = EWS2CameraImpactKind::None;
	PendingCameraImpact = {};
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	SliceTimer = 0.f;
	BossEdge.Reset();
	BossShotTimer = -1.f;
	bBossShotTaken = bBossWasAlive = false;
	bShotTaken = bShot2Taken = bAbilityAutoCastDone = false;
	bPendingOutcomeCleanup = false;
	bClockStarted = false;
	StatsFrames = 0;
	StatsAccum = 0.f;
	LastFrameClock = 0.0;
	FrameSamples.Reset();
	FrameProbeSamples.Reset();

	for (const FReturningPlayer& Player : Returning)
	{
		SpawnPlayerForController(Player.Controller, Player.Slot, Player.HeroId);
	}
	bRunStarted = false;
	WS2Audio::Reset(GetWorld());
	StartRun();
	UpdateState(0.f);
	UpdateNetState();
	WS2PackageTrace::Write(FString::Printf(TEXT("RUN RESTART run=%d wave=%d players=%d materials=%d"),
		RunSerial, State.Wave, PlayerPawns.Num(), State.Materials));
}
