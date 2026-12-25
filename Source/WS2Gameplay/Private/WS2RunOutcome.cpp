#include "WS2GameMode.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "WS2Arena.h"
#include "WS2ArenaProgression.h"
#include "WS2ArenaRules.h"
#include "WS2RunReport.h"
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
	// The report reads the finished state and the committed profile values only.
	BuildRunReport();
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

void AWS2GameMode::BuildRunReport()
{
	FWS2RunReportData& Report = RunReportData;
	Report.RunMode = RunMode;
	Report.Outcome = State.Outcome;
	Report.ArenaId = ArenaId;
	Report.ArenaName = State.ArenaName.IsEmpty() ? ArenaId : State.ArenaName;
	Report.HeroName = State.HeroName;
	Report.DailyDateKey = RunDateKey;
	Report.RunSeed = RunSeed;
	Report.Wave = State.Wave;
	Report.WaveTarget = State.WaveTarget;
	Report.WavesCleared = State.WavesCleared;
	Report.DurationSeconds = RunStartedAt > 0.0 ? FMath::Max(0.0, FPlatformTime::Seconds() - RunStartedAt) : 0.0;
	Report.Kills = State.Kills;
	Report.Level = State.Level;
	Report.bBrandmauer = bBrandmauer;
	Report.DeathCause.Reset();
	Report.DeathTip.Reset();
	if (State.Outcome == EWS2RunOutcome::Defeat)
	{
		const AWS2PlayerPawn* CausePawn = nullptr;
		for (const AWS2PlayerPawn* Pawn : PlayerPawns)
		{
			if (!IsValid(Pawn))
			{
				continue;
			}
			if (!CausePawn && (!Pawn->GetDeathSourceName().IsEmpty() || !Pawn->GetDeathAttackName().IsEmpty()
				|| Pawn->GetDeathDamage() > 0.f))
			{
				CausePawn = Pawn;
			}
		}
		if (!CausePawn)
		{
			for (const AWS2PlayerPawn* Pawn : PlayerPawns)
			{
				if (IsValid(Pawn) && Pawn->bDown)
				{
					CausePawn = Pawn;
					break;
				}
			}
		}
		if (CausePawn)
		{
			const WS2StageOne::FDeathCoach Coach = WS2StageOne::MakeDeathCoach(CausePawn->GetDeathSourceName(),
				CausePawn->GetDeathAttackName(), CausePawn->GetDeathDamage(), CausePawn->GetDeathDamageKind());
			Report.DeathCause = Coach.CauseLine;
			Report.DeathTip = Coach.Tip;
		}
	}

	Report.Weapons.Reset();
	if (Crowd)
	{
		TMap<FString, FWS2RunReportWeapon> ByWeapon;
		for (const AWS2PlayerPawn* Pawn : PlayerPawns)
		{
			if (!IsValid(Pawn))
			{
				continue;
			}
			TArray<FWS2WaveWeaponReport> Rows;
			Crowd->GetRunWeaponDamageByWeapon(const_cast<AWS2PlayerPawn*>(Pawn), Rows);
			for (const FWS2WaveWeaponReport& Row : Rows)
			{
				if (!(Row.DamageDealt > 0.0))
				{
					continue;
				}
				const FString Key = Row.WeaponId.IsEmpty() ? Row.WeaponName : Row.WeaponId;
				FWS2RunReportWeapon& Entry = ByWeapon.FindOrAdd(Key);
				if (Entry.WeaponId.IsEmpty())
				{
					Entry.WeaponId = Row.WeaponId;
					Entry.Name = Row.WeaponName;
				}
				Entry.Damage += Row.DamageDealt;
			}
		}
		for (const TPair<FString, FWS2RunReportWeapon>& Pair : ByWeapon)
		{
			if (Pair.Value.Damage > 0.0)
			{
				Report.Weapons.Add(Pair.Value);
			}
		}
		Report.Weapons.Sort([](const FWS2RunReportWeapon& A, const FWS2RunReportWeapon& B)
		{
			if (A.Damage == B.Damage)
			{
				return A.Name < B.Name;
			}
			return A.Damage > B.Damage;
		});
	}

	Report.Purchases = RunReportPurchases;
	Report.Fusions = RunReportFusions;
	Report.Rerolls = RunReportRerolls;
	Report.MaterialsStart = StartingMaterials * (State.bPersonalMaterials ? FMath::Max(1, PlayerPawns.Num()) : 1);
	Report.MaterialsEarned = RunMaterialsEarned;
	Report.MaterialsSpent = RunMaterialsSpent;
	Report.MaterialsRefunded = RunMaterialsRefunded;
	if (State.bPersonalMaterials)
	{
		int32 Total = 0;
		for (const AWS2PlayerPawn* Pawn : PlayerPawns)
		{
			if (IsValid(Pawn))
			{
				Total += GetMaterialBalance(Pawn);
			}
		}
		Report.MaterialsEnd = Total;
	}
	else
	{
		Report.MaterialsEnd = State.Materials;
	}
	if (!Report.bProfileApplied && Profile)
	{
		const int32 CurrentBest = RunMode == EWS2RunMode::Endless ? Profile->BestEndlessWave
			: (RunMode == EWS2RunMode::Daily ? Profile->DailyBestWave : Profile->BestWave);
		Report.ProfileLevelBefore = WS2ArenaProgression::ProfileLevel(CurrentBest);
		Report.ProfileLevelAfter = Report.ProfileLevelBefore;
		Report.BestWaveBefore = CurrentBest;
		Report.BestWaveAfter = CurrentBest;
	}

	RunReportText = WS2RunReport::FormatText(Report);
	State.RunReportSummary = WS2RunReport::BuildSummary(Report);
	State.RunReportPath.Reset();
	State.bRunReportAvailable = !RunReportText.IsEmpty();
	bRunReportAvailable = State.bRunReportAvailable;
#if WITH_DEV_AUTOMATION_TESTS
	if (!bSkipProfileStorage)
#endif
	{
		FString WrittenPath;
		WriteRunReportFile(WrittenPath);
	}
	if (HudState.IsValid())
	{
		HudState->RunReportSummary = State.RunReportSummary;
		HudState->RunReportPath = State.RunReportPath;
		HudState->bRunReportAvailable = State.bRunReportAvailable;
	}
}

bool AWS2GameMode::WriteRunReportFile(FString& OutPath)
{
	if (RunReportText.IsEmpty())
	{
		OutPath.Reset();
		return false;
	}
	const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2"));
	IFileManager::Get().MakeDirectory(*Directory, true);
	if (RunReportFilePath.IsEmpty())
	{
		RunReportFilePath = FPaths::Combine(Directory,
			WS2RunReport::BuildFileName(RunReportData, FDateTime::UtcNow(), RunSerial));
	}
	const bool bSaved = FFileHelper::SaveStringToFile(RunReportText, *RunReportFilePath,
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	if (bSaved)
	{
		State.RunReportPath = RunReportFilePath;
		if (!bRunReportAvailable)
		{
			State.bRunReportAvailable = true;
		}
		UE_LOG(LogWS2RunOutcome, Display, TEXT("RUN REPORT saved path=%s mode=%s outcome=%s wave=%d kills=%d"),
			*RunReportFilePath, *WS2RunReport::ModeLabel(RunReportData.RunMode),
			*WS2RunReport::OutcomeLabel(RunReportData.Outcome), RunReportData.Wave, RunReportData.Kills);
		OutPath = RunReportFilePath;
	}
	else
	{
		UE_LOG(LogWS2RunOutcome, Warning, TEXT("RUN REPORT save failed path=%s"), *RunReportFilePath);
		OutPath.Reset();
	}
	return bSaved;
}

bool AWS2GameMode::SaveRunReportFile(FString& OutPath, FString& OutText)
{
	OutPath.Reset();
	OutText.Reset();
	if (!bRunReportAvailable || RunReportText.IsEmpty())
	{
		return false;
	}
	OutPath = RunReportFilePath;
	OutText = RunReportText;
	return WriteRunReportFile(OutPath);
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
	WS2ArenaRules::ApplyToRunState(State, ArenaId, StartingMaterials, true, true);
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
