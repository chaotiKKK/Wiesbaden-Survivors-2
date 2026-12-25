#include "WS2GameState.h"
#include "WS2ProofCompat.h"

#include "Net/UnrealNetwork.h"
#include "WS2Audio.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2ArenaCamera.h"
#include "WS2ArenaProgression.h"
#include "WS2CameraImpact.h"
#include "WS2CameraImpactFilter.h"
#include "WS2CoopSignals.h"
#include "WS2ArenaAtmosphere.h"
#include "WS2ArenaRules.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerState.h"
#include "WS2DailyShare.h"
#include "WS2RunModes.h"
#include "WS2StageOneFeel.h"

AWS2GameState::AWS2GameState()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(10.f);
	SetMinNetUpdateFrequency(5.f);
}

void AWS2GameState::MulticastSfx_Implementation(uint8 Sfx, FVector Location)
{
	WS2Audio::Play(GetWorld(), static_cast<WS2Audio::ESfx>(Sfx), Location, 0.5f);
}

void AWS2GameState::MulticastCoopSignal_Implementation(uint8 Kind, int32 InSlot, int32 TargetSlot, FVector Location)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer || !WS2CoopSignals::IsValidKind(static_cast<int32>(Kind)))
	{
		return;
	}
	int32 LocalSlot = INDEX_NONE;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Local = It->Get();
		if (Local && Local->IsLocalController())
		{
			if (const AWS2PlayerState* LocalState = Local->GetPlayerState<AWS2PlayerState>())
			{
				LocalSlot = LocalState->Slot;
			}
			break;
		}
	}
	const WS2CoopSignals::EKind SignalKind = static_cast<WS2CoopSignals::EKind>(Kind);
	if (!WS2CoopSignals::ShouldPlayCueForLocal(SignalKind, InSlot, TargetSlot, LocalSlot))
	{
		return;
	}
	WS2Audio::Play(World, WS2Audio::CoopSignalCue(static_cast<int32>(Kind)), Location, 0.5f);
}

void AWS2GameState::MulticastArenaIntro_Implementation(int32 MoodSlot)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer
		|| !WS2ArenaAtmosphere::HasCue(MoodSlot))
	{
		return;
	}
	WS2Audio::Play(World, WS2Audio::ArenaMoodCue(MoodSlot), FVector::ZeroVector, 1.f);
}

void AWS2GameState::MulticastCameraImpact_Implementation(const FWS2CameraImpact& Impact)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const auto Skip = [&](const TCHAR* Reason)
	{
		if (WS2CameraImpact::TraceEnabled())
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT SKIP role=%s id=%d kind=%s reason=%s"),
				WS2CameraImpact::Role(*World), Impact.Sequence, WS2CameraImpact::Profile(Impact.Kind).Name, Reason));
		}
	};
	if (!bRunStarted || Impact.RunSerial != RunSerial || World->IsPaused() || bShopOpen ||
		(Outcome != EWS2RunOutcome::InProgress && Impact.Kind != EWS2CameraImpactKind::BossDown))
	{
		Skip(TEXT("inactive"));
		return;
	}
	if (World->GetNetMode() == NM_Client && FMath::Abs(GetServerWorldTimeSeconds() - Impact.ServerTime) > 0.35)
	{
		Skip(TEXT("expired"));
		return;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Local = It->Get();
		if (!Local || !Local->IsLocalController())
		{
			continue;
		}
		// A hit that names a specific shooter only shakes that player's camera;
		// shared impacts (ShooterPlayerId == -1) keep the old team-wide feel.
		const APlayerState* LocalState = Local->GetPlayerState<APlayerState>();
		const int32 LocalPlayerId = LocalState ? LocalState->GetPlayerId() : -1;
		if (!WS2CameraImpact::ShouldApply(Impact.ShooterPlayerId, LocalPlayerId))
		{
			continue;
		}
		if (AWS2ArenaCamera* Camera = Cast<AWS2ArenaCamera>(Local->GetViewTarget()))
		{
			Camera->ApplyCombatImpact(Impact, Local->GetPawn());
		}
		else
		{
			Skip(TEXT("inactive"));
		}
	}
}

void AWS2GameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWS2GameState, bRunStarted);
	DOREPLIFETIME_CONDITION(AWS2GameState, bBrandmauer, COND_InitialOnly);
	DOREPLIFETIME(AWS2GameState, bWeaponFusionEnabled);
	DOREPLIFETIME(AWS2GameState, Outcome);
	DOREPLIFETIME(AWS2GameState, RunSerial);
	DOREPLIFETIME(AWS2GameState, RunMode);
	DOREPLIFETIME(AWS2GameState, RunSeed);
	DOREPLIFETIME(AWS2GameState, DailyDateKey);
	DOREPLIFETIME(AWS2GameState, Wave);
	DOREPLIFETIME(AWS2GameState, WavesCleared);
	DOREPLIFETIME(AWS2GameState, WaveTarget);
	DOREPLIFETIME(AWS2GameState, WaveTimeLeft);
	DOREPLIFETIME(AWS2GameState, WaveClock);
	DOREPLIFETIME(AWS2GameState, NextWaveStartsAt);
	DOREPLIFETIME(AWS2GameState, WaveDuration);
	DOREPLIFETIME(AWS2GameState, bWaveActive);
	DOREPLIFETIME(AWS2GameState, bCatchUpPulseActive);
	DOREPLIFETIME(AWS2GameState, Kills);
	DOREPLIFETIME(AWS2GameState, Materials);
	DOREPLIFETIME(AWS2GameState, bPersonalMaterials);
	DOREPLIFETIME(AWS2GameState, AliveEnemies);
	DOREPLIFETIME(AWS2GameState, PeakEnemies);
	DOREPLIFETIME(AWS2GameState, Projectiles);
	DOREPLIFETIME(AWS2GameState, PickupsOnFloor);
	DOREPLIFETIME(AWS2GameState, AvgFps);
	DOREPLIFETIME(AWS2GameState, bBossAlive);
	DOREPLIFETIME(AWS2GameState, bEliteAlive);
	DOREPLIFETIME(AWS2GameState, BossName);
	DOREPLIFETIME(AWS2GameState, BossSignatureName);
	DOREPLIFETIME(AWS2GameState, BossHpPct);
	DOREPLIFETIME(AWS2GameState, BossPhase);
	DOREPLIFETIME(AWS2GameState, BossTask);
	DOREPLIFETIME(AWS2GameState, BossCounter);
	DOREPLIFETIME(AWS2GameState, BossAbilityName);
	DOREPLIFETIME(AWS2GameState, BossAbilityEffect);
	DOREPLIFETIME(AWS2GameState, BossShieldPct);
	DOREPLIFETIME(AWS2GameState, BossArenaState);
	DOREPLIFETIME(AWS2GameState, BossArenaName);
	DOREPLIFETIME(AWS2GameState, BossAddAI);
	DOREPLIFETIME(AWS2GameState, BossWorldPos);
	DOREPLIFETIME(AWS2GameState, BossWarnings);
	DOREPLIFETIME(AWS2GameState, SpawnTelegraphs);
	DOREPLIFETIME(AWS2GameState, CrowdSpawnTelegraphs);
	DOREPLIFETIME(AWS2GameState, ArenaName);
	DOREPLIFETIME(AWS2GameState, ArenaId);
	DOREPLIFETIME(AWS2GameState, ArenaMods);
	DOREPLIFETIME(AWS2GameState, ArenaExtent);
	DOREPLIFETIME(AWS2GameState, ArenaMoodLabel);
	DOREPLIFETIME(AWS2GameState, ArenaMoodTagline);
	DOREPLIFETIME(AWS2GameState, ArenaMoodColor);
	DOREPLIFETIME(AWS2GameState, ArenaIntroTime);
	DOREPLIFETIME(AWS2GameState, ArenaIntroDuration);
	DOREPLIFETIME(AWS2GameState, ArenaRuleLine);
	DOREPLIFETIME(AWS2GameState, Status);
	DOREPLIFETIME(AWS2GameState, Toast);
	DOREPLIFETIME(AWS2GameState, ToastTime);
	DOREPLIFETIME(AWS2GameState, UpgradeBannerText);
	DOREPLIFETIME(AWS2GameState, UpgradeBannerSubline);
	DOREPLIFETIME(AWS2GameState, UpgradeBannerColor);
	DOREPLIFETIME(AWS2GameState, UpgradeBannerPips);
	DOREPLIFETIME(AWS2GameState, UpgradeBannerTime);
	DOREPLIFETIME(AWS2GameState, UpgradeBannerDuration);
	DOREPLIFETIME(AWS2GameState, CoopSignalKind);
	DOREPLIFETIME(AWS2GameState, CoopSignalSlot);
	DOREPLIFETIME(AWS2GameState, CoopSignalSubject);
	DOREPLIFETIME(AWS2GameState, CoopSignalDetail);
	DOREPLIFETIME(AWS2GameState, CoopSignalTime);
	DOREPLIFETIME(AWS2GameState, CoopSignalDuration);
	DOREPLIFETIME(AWS2GameState, bShopOpen);
	DOREPLIFETIME(AWS2GameState, bLevelUp);
	DOREPLIFETIME(AWS2GameState, ShopOffers);
	DOREPLIFETIME(AWS2GameState, Players);
	DOREPLIFETIME(AWS2GameState, BestWave);
	DOREPLIFETIME(AWS2GameState, RunBestWaveBefore);
	DOREPLIFETIME(AWS2GameState, RunSummaryXpGain);
	DOREPLIFETIME(AWS2GameState, RunSummaryMedal);
	DOREPLIFETIME(AWS2GameState, bRunSummaryNewBest);
	DOREPLIFETIME(AWS2GameState, bRunSummaryProfileApplied);
	DOREPLIFETIME(AWS2GameState, BestKills);
	DOREPLIFETIME(AWS2GameState, TotalRuns);
	DOREPLIFETIME(AWS2GameState, BestEndlessWave);
	DOREPLIFETIME(AWS2GameState, DailyBestWave);
	DOREPLIFETIME(AWS2GameState, DailyBestKills);
	DOREPLIFETIME(AWS2GameState, DailyBestScore);
	DOREPLIFETIME(AWS2GameState, WaveCombatReport);
	DOREPLIFETIME(AWS2GameState, bWavePreviewValid);
	DOREPLIFETIME(AWS2GameState, PreviewWave);
	DOREPLIFETIME(AWS2GameState, bPreviewBossWave);
	DOREPLIFETIME(AWS2GameState, PreviewEvent);
	DOREPLIFETIME(AWS2GameState, PreviewPattern);
	DOREPLIFETIME(AWS2GameState, SelectedWaveContract);
	DOREPLIFETIME(AWS2GameState, ActiveWaveContract);
	DOREPLIFETIME(AWS2GameState, bBountyActive);
	DOREPLIFETIME(AWS2GameState, BountySecondsLeft);
	DOREPLIFETIME(AWS2GameState, BountyRewardText);
	DOREPLIFETIME(AWS2GameState, BountyEnemyName);
	DOREPLIFETIME(AWS2GameState, FreeRerolls);
	DOREPLIFETIME(AWS2GameState, FlowStage);
}

void AWS2GameState::BuildHudState(int32 InSlot, FWS2RunState& OutState) const
{
	// Keep the existing buffers and allocations. Rebuilding a complete
	// FWS2RunState every frame (many FStrings and arrays) caused allocator and
	// GC churn on phones. Fields that are only conditionally filled are reset
	// explicitly below.
	OutState.IncomingSpawns = 0;
	OutState.bIncomingSpawnsCatchUp = false;
	OutState.NextSpawnSeconds = 0.f;
	OutState.BossWarningSecondsLeft = 0.f;
	OutState.BossWarningText.Reset();
	OutState.BossWarningHint.Reset();
	OutState.ReviveSecondsLeft = 0.f;
	OutState.ShopRevision = 0;
	OutState.ShopRerolls = 0;
	OutState.bCanSkipShop = false;
	OutState.ShopOffers.Reset();
	OutState.ShopWeaponSlots.Reset();
	OutState.FusionRecipes.Reset();
	OutState.ShopHint.Reset();
	OutState.bWaitingForShopPeers = false;
	OutState.bCoopSignalSelf = false;
	OutState.CoopSignalText.Reset();
	OutState.CoopSignalSubline.Reset();
	OutState.CoopSignalColor = FLinearColor::White;
	OutState.NextArenaName.Reset();
	OutState.NextArenaLevel = 0;
	OutState.RunBestWeaponName.Reset();
	OutState.RunBestWeaponDamage = 0.0;
	OutState.RunDamageByWeapon.Reset();
	OutState.RunAbilityDamage = 0.0;
	OutState.RunUnattributedDamage = 0.0;
	OutState.RunReportSummary.Reset();
	OutState.RunReportPath.Reset();
	OutState.bRunReportAvailable = false;
	OutState.bGuidedFirstStepsActive = false;
	OutState.FirstStepsMask = 0;
	OutState.Hp = 100.f;
	OutState.MaxHp = 100.f;
	OutState.HeroName.Reset();
	OutState.WeaponName.Reset();
	OutState.PrimaryWeaponTier = INDEX_NONE;
	OutState.PrimaryFusionName.Reset();
	OutState.PrimaryFusionGains.Reset();
	OutState.SecondaryWeaponName.Reset();
	OutState.SecondaryWeaponId = NAME_None;
	OutState.SecondaryWeaponTier = INDEX_NONE;
	OutState.SecondaryFusionName.Reset();
	OutState.SecondaryCooldownLeft = 0.f;
	OutState.SecondaryCooldownLength = 0.f;
	OutState.bSecondaryWeaponReady = false;
	OutState.Level = 1;
	OutState.Xp = 0;
	OutState.XpNext = 55;
	OutState.bPlayerDown = false;
	OutState.Outcome = Outcome;
	OutState.RunSerial = RunSerial;
	OutState.RunMode = RunMode;
	OutState.RunSeed = RunSeed;
	OutState.DailyDateKey = DailyDateKey;
	OutState.BestEndlessWave = BestEndlessWave;
	OutState.DailyBestWave = DailyBestWave;
	OutState.DailyBestKills = DailyBestKills;
	OutState.DailyBestScore = DailyBestScore;
	OutState.Wave = Wave;
	OutState.WavesCleared = WavesCleared;
	OutState.WaveTarget = WaveTarget;
	OutState.WaveTimeLeft = WaveTimeLeft;
	OutState.Clock = WaveClock;
	OutState.WaveDuration = WaveDuration;
	OutState.bWaveActive = bWaveActive;
	OutState.bCatchUpPulseActive = bCatchUpPulseActive;
	// The HUD countdown reads the same replicated rows the floor hatch draws,
	// so the shown seconds always match the warning that is really running.
	if (const UWorld* World = GetWorld())
	{
		const double Now = GetServerWorldTimeSeconds();
		double EarliestImpact = TNumericLimits<double>::Max();
		const auto ScanTelegraphs = [&](const TArray<FWS2SpawnTelegraph>& Rows)
		{
			for (const FWS2SpawnTelegraph& Telegraph : Rows)
			{
				if (Now < Telegraph.StartTime - WS2SpawnTelegraphVisual::TelegraphPreWindowSeconds
					|| Now > Telegraph.ImpactTime + WS2SpawnTelegraphVisual::TelegraphPostWindowSeconds)
				{
					continue;
				}
				++OutState.IncomingSpawns;
				if (Telegraph.ImpactTime < EarliestImpact)
				{
					EarliestImpact = Telegraph.ImpactTime;
					OutState.bIncomingSpawnsCatchUp = WS2SpawnTelegraphVisual::IsCatchUp(Telegraph.Source);
				}
			}
		};
		ScanTelegraphs(SpawnTelegraphs);
		ScanTelegraphs(CrowdSpawnTelegraphs);
		if (EarliestImpact < TNumericLimits<double>::Max())
		{
			OutState.NextSpawnSeconds = static_cast<float>(FMath::Max(0.0, EarliestImpact - Now));
		}
		// The active boss attack becomes a plain-language HUD callout: pattern,
		// seconds to impact and the counter-play hint from the boss data.
		const FWS2BossWarning* ActiveWarning = nullptr;
		float BestRemaining = TNumericLimits<float>::Max();
		for (const FWS2BossWarning& Warning : BossWarnings)
		{
			if (Warning.Serial <= 0 || Warning.Ends.IsEmpty() || Warning.ImpactTime <= Warning.StartTime
				|| Now < Warning.StartTime || Now >= Warning.ImpactTime)
			{
				continue;
			}
			const float Remaining = static_cast<float>(Warning.ImpactTime - Now);
			if (Remaining < BestRemaining)
			{
				BestRemaining = Remaining;
				ActiveWarning = &Warning;
			}
		}
		if (ActiveWarning)
		{
			OutState.BossWarningSecondsLeft = BestRemaining;
			OutState.BossWarningText = FString::Printf(TEXT("%s · %.1f s"),
				*WS2RunModes::BossWarningLabel(ActiveWarning->Pattern, ActiveWarning->Style), BestRemaining);
			OutState.BossWarningHint = !ActiveWarning->Counter.IsEmpty() ? ActiveWarning->Counter : ActiveWarning->Task;
		}
	}
	OutState.Kills = Kills;
	OutState.bPersonalMaterials = bPersonalMaterials;
	OutState.Materials = bPersonalMaterials ? 0 : Materials;
	OutState.AliveEnemies = AliveEnemies;
	OutState.PeakEnemies = PeakEnemies;
	OutState.Projectiles = Projectiles;
	OutState.AvgFps = AvgFps;
	OutState.bBossAlive = bBossAlive;
	OutState.bEliteAlive = bEliteAlive;
	OutState.BossName = BossName;
	OutState.BossSignatureName = BossSignatureName;
	OutState.BossHpPct = BossHpPct;
	OutState.BossPhase = BossPhase;
	OutState.BossTask = BossTask;
	OutState.BossCounter = BossCounter;
	OutState.BossAbilityName = BossAbilityName;
	OutState.BossAbilityEffect = BossAbilityEffect;
	OutState.BossShieldPct = BossShieldPct;
	OutState.BossArenaName = BossArenaName;
	OutState.BossArenaEffect = BossArenaState == TEXT("burn") ? TEXT("Brennender Boden: ständiger Schaden, bleib in Bewegung")
		: BossArenaState == TEXT("pull") ? TEXT("Sog zur Bossmitte: arbeite gegen den Zug an")
		: BossArenaState == TEXT("slow") ? TEXT("Schwerkraftfeld: du bist langsamer, Adds schneller")
		: BossArenaState == TEXT("overdrive") ? TEXT("Überlastung: Boss feuert schneller und härter")
		: TEXT("");
	OutState.ArenaName = ArenaName;
	OutState.ArenaMods = ArenaMods;
	OutState.ArenaMoodLabel = ArenaMoodLabel;
	OutState.ArenaMoodTagline = ArenaMoodTagline;
	OutState.ArenaMoodColor = ArenaMoodColor;
	OutState.ArenaIntroTime = ArenaIntroTime;
	OutState.ArenaIntroDuration = ArenaIntroDuration;
	OutState.ArenaRuleLine = ArenaRuleLine;
	if (OutState.ArenaMoodLabel.IsEmpty())
	{
		// Joining or reconnecting before the mood fields replicate still gets
		// the same identity from the already replicated arena id.
		if (const WS2ArenaAtmosphere::FMood* Mood = WS2ArenaAtmosphere::Find(ArenaId))
		{
			OutState.ArenaMoodLabel = Mood->Label;
			OutState.ArenaMoodTagline = Mood->Tagline;
			OutState.ArenaMoodColor = Mood->Accent;
		}
	}
	if (OutState.ArenaRuleLine.IsEmpty())
	{
		// Joining before the rule fields replicate still gets the same rule.
		if (const WS2ArenaRules::FRule* Rule = WS2ArenaRules::Find(ArenaId))
		{
			OutState.ArenaRuleLine = WS2ArenaRules::BuildRuleLine(*Rule);
		}
	}
	OutState.Status = Status;
	OutState.Toast = Toast;
	OutState.ToastTime = ToastTime;
	OutState.UpgradeBannerText = UpgradeBannerText;
	OutState.UpgradeBannerSubline = UpgradeBannerSubline;
	OutState.UpgradeBannerColor = UpgradeBannerColor;
	OutState.UpgradeBannerPips = UpgradeBannerPips;
	OutState.UpgradeBannerTime = UpgradeBannerTime;
	OutState.UpgradeBannerDuration = UpgradeBannerDuration;
	OutState.bShopOpen = bShopOpen;
	OutState.bWeaponFusionEnabled = bWeaponFusionEnabled;
	OutState.bLevelUp = bLevelUp;
	if (!bPersonalMaterials && !ShopOffers.IsEmpty())
	{
		OutState.ShopOffers = ShopOffers;
		OutState.ShopRevision = ShopOffers[0].Revision;
	}
	OutState.bWaitingForShopPeers = false;

	OutState.CombatReport = WaveCombatReport;
	OutState.bWavePreviewValid = bWavePreviewValid;
	OutState.PreviewWave = PreviewWave;
	OutState.bPreviewBossWave = bPreviewBossWave;
	OutState.PreviewEvent = PreviewEvent;
	OutState.PreviewPattern = PreviewPattern;
	if (bWavePreviewValid)
	{
		WS2StageOne::FWavePreview Preview;
		Preview.Wave = PreviewWave;
		Preview.bBossWave = bPreviewBossWave;
		Preview.Event = static_cast<WS2ArenaEvents::EWaveEvent>(PreviewEvent);
		Preview.Pattern = static_cast<WS2ArenaEvents::EWavePattern>(PreviewPattern);
		OutState.PreviewHeadline = WS2StageOne::PreviewHeadline(Preview);
		OutState.PreviewDetail = WS2StageOne::PreviewDetail(Preview);
	}
	else
	{
		OutState.PreviewHeadline.Reset();
		OutState.PreviewDetail.Reset();
	}
	OutState.SelectedWaveContract = SelectedWaveContract;
	OutState.ActiveWaveContract = ActiveWaveContract;
	OutState.bBountyActive = bBountyActive;
	OutState.BountySecondsLeft = BountySecondsLeft;
	OutState.BountyRewardText = BountyRewardText;
	OutState.BountyEnemyName = BountyEnemyName;
	OutState.FreeRerolls = FreeRerolls;
	OutState.FlowStage = FlowStage;
	OutState.CoopSignalKind = CoopSignalKind;
	OutState.CoopSignalSlot = CoopSignalSlot;
	OutState.CoopSignalSubject = CoopSignalSubject;
	OutState.CoopSignalDetail = CoopSignalDetail;
	OutState.CoopSignalTime = CoopSignalTime;
	OutState.CoopSignalDuration = CoopSignalDuration;
	OutState.PartyLines.Reset(Players.Num());
	OutState.PartyRows.Reset(Players.Num());
	const double PartyNow = GetServerWorldTimeSeconds();
	const FWS2CoopPlayer* LocalPlayer = nullptr;
	for (const FWS2CoopPlayer& Player : Players)
	{
		if (Player.Slot == InSlot)
		{
			LocalPlayer = &Player;
		}
		OutState.PartyLines.Add(FString::Printf(TEXT("%s  %s  %.0f/%.0f%s"),
			*Player.HeroName,
			*Player.PlayerName,
			Player.Hp,
			Player.MaxHp,
			Player.bDown ? TEXT("  K. o.") : TEXT("")));
		FWS2PartyRow Row;
		Row.Slot = Player.Slot;
		Row.HeroName = Player.HeroName;
		Row.PlayerName = Player.PlayerName;
		Row.Hp = Player.Hp;
		Row.MaxHp = Player.MaxHp;
		Row.bDown = Player.bDown;
		Row.ReviveSecondsLeft = Player.bDown ? static_cast<float>(FMath::Max(0.0, Player.ReviveAt - PartyNow)) : 0.f;
		Row.bShopDone = Player.bShopDone;
		Row.bZugabeReady = Player.bZugabeReady;
		Row.bLocal = LocalPlayer == &Player;
		OutState.PartyRows.Add(Row);
	}
	if (WS2CoopSignals::IsValidKind(CoopSignalKind) && CoopSignalTime > 0.f)
	{
		const WS2CoopSignals::EKind SignalKind = static_cast<WS2CoopSignals::EKind>(CoopSignalKind);
		const WS2CoopSignals::FStyle& SignalStyle = WS2CoopSignals::Style(SignalKind);
		const bool bSelfSignal = LocalPlayer ? LocalPlayer->Slot == CoopSignalSlot : InSlot == CoopSignalSlot;
		const FString SignalSubject = LocalPlayer && bSelfSignal ? LocalPlayer->HeroName : CoopSignalSubject;
		OutState.bCoopSignalSelf = bSelfSignal;
		OutState.CoopSignalText = WS2CoopSignals::BuildHeadline(SignalKind, SignalSubject, bSelfSignal);
		OutState.CoopSignalSubline = WS2CoopSignals::BuildSubline(SignalKind, CoopSignalDetail);
		OutState.CoopSignalColor = SignalStyle.Accent;
	}
	OutState.MetaText.Reset();
	if (RunMode == EWS2RunMode::Endless)
	{
		OutState.MetaText.Appendf(TEXT("ENDLOSMODUS  ·  Seed %d  ·  Bestwelle %d"),
			RunSeed, FMath::Max(BestEndlessWave, 0));
	}
	else if (RunMode == EWS2RunMode::Daily)
	{
		const int32 TodayScore = WS2RunModes::DailyScore(OutState.Wave, OutState.Kills);
		OutState.MetaText.Appendf(TEXT("TÄGLICH %s  ·  Seed %d  ·  %s"),
			DailyDateKey.IsEmpty() ? TEXT("UTC") : *DailyDateKey, RunSeed,
			*WS2DailyShare::TodayBestLine(TodayScore, DailyBestScore));
	}
	else if (BestWave > 0)
	{
		OutState.MetaText.Appendf(TEXT("REKORD  Welle %d  -  %d besiegt  -  %d Runden"), BestWave, BestKills, TotalRuns);
	}
	else
	{
		OutState.MetaText.Appendf(TEXT("NOCH KEIN REKORD  -  %d Runden"), TotalRuns);
	}
	OutState.ProfileLevel = WS2ArenaProgression::ProfileLevel(BestWave);
	OutState.ProfileLevelBefore = WS2ArenaProgression::ProfileLevel(RunBestWaveBefore);
	OutState.BestWave = BestWave;
	OutState.RunBestWaveBefore = RunBestWaveBefore;
	OutState.RunSummaryXpGain = RunSummaryXpGain;
	OutState.RunSummaryMedal = RunSummaryMedal;
	OutState.bRunSummaryNewBest = bRunSummaryNewBest;
	OutState.bRunSummaryProfileApplied = bRunSummaryProfileApplied;
	OutState.bRunIsBrandmauer = bBrandmauer;
	OutState.RunUnlockedArenas.Reset();
	if (!bBrandmauer)
	{
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		if (!Db.bLoaded)
		{
			Db.EnsureLoaded();
		}
		if (const WS2::FArenaDef* NextArena = WS2ArenaProgression::NextArena(Db, BestWave))
		{
			OutState.NextArenaName = NextArena->Name;
			OutState.NextArenaLevel = WS2ArenaProgression::RequiredLevel(*NextArena);
		}
		if (bRunSummaryProfileApplied && RunMode == EWS2RunMode::Standard && BestWave > RunBestWaveBefore)
		{
			TArray<const WS2::FArenaDef*> Before;
			TArray<const WS2::FArenaDef*> After;
			WS2ArenaProgression::CollectUnlockedArenas(Db, RunBestWaveBefore, Before);
			WS2ArenaProgression::CollectUnlockedArenas(Db, BestWave, After);
			for (const WS2::FArenaDef* Arena : After)
			{
				if (!Arena)
				{
					continue;
				}
				const bool bHadBefore = Before.ContainsByPredicate([Arena](const WS2::FArenaDef* Old)
				{
					return Old && Old->Id == Arena->Id;
				});
				if (!bHadBefore)
				{
					if (!OutState.RunUnlockedArenas.IsEmpty())
					{
						OutState.RunUnlockedArenas += TEXT(", ");
					}
					OutState.RunUnlockedArenas += Arena->Name;
				}
			}
		}
	}

	if (LocalPlayer)
	{
		if (bPersonalMaterials) OutState.Materials = LocalPlayer->MaterialBalance;
		if (bShopOpen)
		{
			OutState.ShopOffers = LocalPlayer->PersonalShopOffers;
			OutState.ShopRevision = LocalPlayer->ShopOfferRevision;
			OutState.ShopRerolls = LocalPlayer->ShopRerolls;
			OutState.bCanSkipShop = !bLevelUp && !LocalPlayer->bShopDone;
			if (OutState.bCanSkipShop)
			{
				OutState.ShopWeaponSlots = LocalPlayer->ShopWeaponSlots;
				OutState.FusionRecipes = LocalPlayer->FusionRecipes;
				OutState.ShopHint = LocalPlayer->ShopSynergyHint;
				if (LocalPlayer->bShopWeaponSlotsFull)
				{
					if (!OutState.ShopHint.IsEmpty()) OutState.ShopHint += TEXT("\n");
					OutState.ShopHint += TEXT("Waffenplätze belegt. Aufwertungen bleiben möglich.");
				}
			}
			if (LocalPlayer->bShopDone)
			{
				OutState.bWaitingForShopPeers = true;
				if (!bLevelUp && NumPlayers() > 1)
				{
					OutState.ShopHint = TEXT("Geh zum Mitspieler. Y (Tastatur/Gamepad), Mittlere Maustaste oder Touch-Y gibt eine Schelle.");
				}
				for (FWS2ShopOffer& Offer : OutState.ShopOffers) Offer.bAvailable = false;
			}
		}
		if (bShopOpen && LocalPlayer->ShopOfferRevision == OutState.ShopRevision)
		{
			const int32 Count = FMath::Min(OutState.ShopOffers.Num(), FWS2CoopPlayer::ShopWeaponMaskCapacity);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				FWS2ShopOffer& Offer = OutState.ShopOffers[Index];
				if (Offer.Kind == TEXT("weapon") && Offer.Revision == LocalPlayer->ShopOfferRevision
					&& (LocalPlayer->ShopBlockedWeaponMask & (1u << Index)) != 0u)
				{
					Offer.bAvailable = false;
					Offer.bAlreadyEquipped = true;
				}
			}
		}
		OutState.Hp = LocalPlayer->Hp;
		OutState.MaxHp = LocalPlayer->MaxHp;
		OutState.HeroName = LocalPlayer->HeroName;
		OutState.WeaponName = LocalPlayer->WeaponName;
		OutState.PrimaryWeaponTier = LocalPlayer->PrimaryWeaponTier;
		OutState.PrimaryFusionName = LocalPlayer->PrimaryFusionName;
		OutState.PrimaryFusionGains = LocalPlayer->PrimaryFusionGains;
		OutState.SecondaryWeaponName = LocalPlayer->SecondaryWeaponName;
		OutState.SecondaryWeaponId = LocalPlayer->SecondaryWeaponId;
		OutState.SecondaryWeaponTier = LocalPlayer->SecondaryWeaponTier;
		OutState.SecondaryFusionName = LocalPlayer->SecondaryFusionName;
		OutState.SecondaryCooldownLeft = LocalPlayer->SecondaryCooldownLeft;
		OutState.SecondaryCooldownLength = LocalPlayer->SecondaryCooldownLength;
		OutState.bSecondaryWeaponReady = LocalPlayer->bSecondaryWeaponReady;
		OutState.Level = LocalPlayer->Level;
		OutState.Xp = LocalPlayer->Xp;
		OutState.XpNext = LocalPlayer->XpNext;
		OutState.bPlayerDown = LocalPlayer->bDown;
		if (LocalPlayer->bDown && Outcome == EWS2RunOutcome::InProgress)
		{
			OutState.ReviveSecondsLeft = static_cast<float>(FMath::Max(0.0, LocalPlayer->ReviveAt - GetServerWorldTimeSeconds()));
		}
	}
	else if (Players.Num() > 0)
	{
		const FWS2CoopPlayer& First = Players[0];
		OutState.Hp = First.Hp;
		OutState.MaxHp = First.MaxHp;
		OutState.HeroName = First.HeroName;
		OutState.WeaponName = First.WeaponName;
		OutState.PrimaryWeaponTier = First.PrimaryWeaponTier;
		OutState.PrimaryFusionName = First.PrimaryFusionName;
		OutState.PrimaryFusionGains = First.PrimaryFusionGains;
		OutState.SecondaryWeaponName = First.SecondaryWeaponName;
		OutState.SecondaryWeaponId = First.SecondaryWeaponId;
		OutState.SecondaryWeaponTier = First.SecondaryWeaponTier;
		OutState.SecondaryFusionName = First.SecondaryFusionName;
		OutState.SecondaryCooldownLeft = First.SecondaryCooldownLeft;
		OutState.SecondaryCooldownLength = First.SecondaryCooldownLength;
		OutState.bSecondaryWeaponReady = First.bSecondaryWeaponReady;
		OutState.Level = First.Level;
		OutState.Xp = First.Xp;
		OutState.XpNext = First.XpNext;
		OutState.bPlayerDown = First.bDown;
	}

	if (const FWS2CoopPlayer* SummaryPlayer = LocalPlayer ? LocalPlayer : (Players.Num() > 0 ? &Players[0] : nullptr))
	{
		OutState.RunBestWeaponName = SummaryPlayer->RunBestWeaponName;
		OutState.RunBestWeaponDamage = SummaryPlayer->RunBestWeaponDamage;
		OutState.RunDamageByWeapon = SummaryPlayer->RunWeaponDamageByWeapon;
		OutState.RunAbilityDamage = SummaryPlayer->RunAbilityDamage;
		OutState.RunUnattributedDamage = SummaryPlayer->RunUnattributedDamage;
	}
	if (OutState.HeroName.IsEmpty())
	{
		OutState.HeroName = TEXT("LEONIDAS");
	}
	if (OutState.WeaponName.IsEmpty())
	{
		OutState.WeaponName = TEXT("-");
	}
	static const FString HudStressMode = []()
	{
		FString Value;
		if (WS2_PROOF_VALUE("ws2hudstressproof=", Value))
		{
			return Value;
		}
		return FString();
	}();
	if (!HudStressMode.IsEmpty())
	{
		// Verification-only: long numeric values and every extra top-center line
		// at once, so clipping and overlap show up in a screenshot directly.
		const bool bStressCatchUp = HudStressMode != TEXT("normal");
		OutState.Wave = 19;
		OutState.IncomingSpawns = 1234;
		OutState.NextSpawnSeconds = 9.9f;
		OutState.bIncomingSpawnsCatchUp = bStressCatchUp;
		OutState.bCatchUpPulseActive = bStressCatchUp;
		OutState.AliveEnemies = 99999;
		OutState.PeakEnemies = 99999;
		OutState.Kills = 999999;
		OutState.bPersonalMaterials = false;
		OutState.Materials = 999999;
		OutState.AvgFps = 999.f;
		OutState.bBossAlive = HudStressMode == TEXT("boss") || HudStressMode == TEXT("catchupboss");
		OutState.bEliteAlive = false;
		if (OutState.bBossAlive)
		{
			OutState.BossName = TEXT("THERMALQUELLE");
			OutState.BossPhase = 3;
			OutState.BossHpPct = 1.f;
		}
	}
}

void AWS2GameState::GetCoopMarkers(int32 LocalSlot, TArray<FWS2CoopMarker>& OutMarkers) const
{
	OutMarkers.Reset();
	const double Now = GetServerWorldTimeSeconds();
	for (const FWS2CoopPlayer& Player : Players)
	{
		if (Player.Slot == LocalSlot || (!Player.bDown && !Player.bZugabeReady))
		{
			continue;
		}
		FWS2CoopMarker& Marker = OutMarkers.AddDefaulted_GetRef();
		Marker.WorldLocation = Player.WorldPos;
		Marker.Slot = Player.Slot;
		Marker.bDown = Player.bDown;
		Marker.bZugabeReady = Player.bZugabeReady;
		Marker.ReviveSecondsLeft = Player.bDown
			? static_cast<float>(FMath::Max(0.0, Player.ReviveAt - Now)) : 0.f;
	}
	OutMarkers.Sort([](const FWS2CoopMarker& A, const FWS2CoopMarker& B)
	{
		if (A.bDown != B.bDown)
		{
			return A.bDown;
		}
		return A.Slot < B.Slot;
	});
}
