#include "WS2GameMode.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WS2ArenaProgression.h"
#include "WS2ArenaRules.h"
#include "WS2Crowd.h"
#include "WS2GameState.h"
#include "WS2Mastery.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2PlayerState.h"
#include "WS2RunProgress.h"
#include "WS2RunReport.h"
#include "WS2RunState.h"
#include "WS2SaveGame.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2RunOutcomeProof, Log, All);

namespace
{
	enum ERunOutcomeProofStep : int32
	{
		AwaitingRoster,
		AwaitingFinalWindow,
		AwaitingRevive,
		AwaitingSecondKnockout,
		AwaitingVictory,
		HoldingOutcome,
		CheckingRestart,
		Finished
	};

	constexpr double StaggerSeconds = 0.8;
	constexpr double ReviveLowerBound = 3.10;
	constexpr double ReviveUpperBound = 3.65;
	constexpr double OutcomeHoldSeconds = 4.8;
	constexpr double QuickVictoryHoldSeconds = 0.8;
	constexpr double CoopProgressHoldSeconds = 2.5;
	constexpr double CoopClientReadyDelaySeconds = 6.5;
	constexpr double CoopClientVerdictTimeoutSeconds = 8.0;
	constexpr int32 CoopExpectedKills = 123;

	enum ECoopProgressProofStep : int32
	{
		CoopStepSetup = 0,
		CoopStepHold5,
		CoopStepHold10,
		CoopStepAwaitVictory,
		CoopStepHoldOutcome,
		CoopStepAwaitClientVerdict,
		CoopStepDone = 90
	};

	double EffectiveHoldSeconds(double DefaultSeconds)
	{
		float OverrideSeconds = 0.f;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2outcomehold="), OverrideSeconds) && OverrideSeconds >= 0.2f)
		{
			return FMath::Clamp(static_cast<double>(OverrideSeconds), 0.2, 120.0);
		}
		return DefaultSeconds;
	}

	void WriteRunProof(const FString& Line)
	{
		UE_LOG(LogWS2RunOutcomeProof, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	}

	FString NormalizeHudText(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len());
		for (const TCHAR Ch : In)
		{
			if (!FChar::IsWhitespace(Ch))
			{
				Out.AppendChar(Ch);
			}
		}
		return Out;
	}

	FString EscapeHudText(const FString& In)
	{
		return In.Replace(TEXT("\n"), TEXT("\\n"));
	}

	const TCHAR* OutcomeName(EWS2RunOutcome Outcome)
	{
		switch (Outcome)
		{
		case EWS2RunOutcome::Defeat: return TEXT("defeat");
		case EWS2RunOutcome::Victory: return TEXT("victory");
		default: return TEXT("in_progress");
		}
	}

	void ApplyProofDamage(AWS2PlayerPawn& Pawn)
	{
		Pawn.ApplyContactDamage(50000.f);
		// A hero with a one-shot emergency passive may survive the first hit.
		if (!Pawn.bDown)
		{
			Pawn.ApplyContactDamage(50000.f);
		}
	}

	bool CheckVictoryReports(const FString& ArenaId, int32 CompletedWave)
	{
		const FString SavedDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2"));
		const FString ArenaFilename = FString::Printf(TEXT("arena_%s.json"), *ArenaId);
		FString ArenaReport;
		FString SliceReport;
		const FString ArenaField = FString::Printf(TEXT("\"arena\": \"%s\""), *ArenaId);
		return FFileHelper::LoadFileToString(ArenaReport, *FPaths::Combine(SavedDir, ArenaFilename)) &&
			ArenaReport.Contains(ArenaField) && ArenaReport.Contains(TEXT("\"complete\": true,")) &&
			ArenaReport.Contains(FString::Printf(TEXT("\"waves\": %d,"), CompletedWave)) &&
			FFileHelper::LoadFileToString(SliceReport, *FPaths::Combine(SavedDir, TEXT("slice_result.json"))) &&
			SliceReport.Contains(ArenaField) && SliceReport.Contains(TEXT("\"sliceComplete\": true,")) &&
			SliceReport.Contains(FString::Printf(TEXT("\"wavesCompleted\": %d,"), CompletedWave));
	}
}

void AWS2GameMode::TickRunOutcomeProof()
{
	static const FString Mode = []
	{
		FString Value;
		FParse::Value(FCommandLine::Get(), TEXT("ws2runoutcomeproof="), Value);
		return Value;
	}();
	if (Mode == TEXT("coop"))
	{
		TickCoopProgressProof();
		return;
	}
	if (Mode.IsEmpty() || RunOutcomeProofStep == Finished || !bRunStarted || !Director || !Crowd)
	{
		return;
	}

	const bool bControl = Mode == TEXT("control");
	const bool bFinal = Mode == TEXT("final");
	const bool bSolo = Mode == TEXT("solo");
	const bool bQuickVictory = Mode == TEXT("victory_quick");
	const bool bVictory = Mode == TEXT("victory") || bQuickVictory;
	const int32 ExpectedPlayers = bSolo || bVictory ? 1 : 2;
	const int32 ExpectedWave = bFinal || bVictory ? Director->GetMaxWave() : (bControl || bSolo ? 1 : 4);
	const double Now = GetWorld()->GetTimeSeconds();
	const auto Finish = [&](bool bPass, const TCHAR* Reason)
	{
		const int32* ResultMedal = Profile ? Profile->ArenaMedals.Find(ArenaId) : nullptr;
		WriteRunProof(FString::Printf(TEXT("RUN OUTCOME PROOF RESULT mode=%s result=%s reason=%s run=%d outcome=%s wave=%d active=%d players=%d kills=%d level=%d xp=%d materials=%d profileRuns=%d medal=%d"),
			*Mode, bPass ? TEXT("PASS") : TEXT("FAIL"), Reason, RunSerial, OutcomeName(State.Outcome), Director->GetWave(),
			Director->IsWaveActive() ? 1 : 0, PlayerPawns.Num(), State.Kills, State.Level, State.Xp, State.Materials, Profile ? Profile->Runs : -1,
			ResultMedal ? *ResultMedal : 0));
		RunOutcomeProofStep = Finished;
	};
	if ((!bControl && !bFinal && !bSolo && !bVictory && Mode != TEXT("wipe")) || bProofMode || InvulnRequest > 0)
	{
		Finish(false, TEXT("invalid_mode_or_automation"));
		return;
	}

	AWS2PlayerPawn* Host = nullptr;
	AWS2PlayerPawn* Guest = nullptr;
	for (AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		const AController* Controller = IsValid(Pawn) ? Pawn->GetController() : nullptr;
		const AWS2PlayerState* PlayerState = Controller ? Controller->GetPlayerState<AWS2PlayerState>() : nullptr;
		if (PlayerState && PlayerState->Slot == 0)
		{
			Host = Pawn;
		}
		else if (PlayerState && PlayerState->Slot == 1)
		{
			Guest = Pawn;
		}
	}
	if (PlayerPawns.Num() != ExpectedPlayers || !Host || (ExpectedPlayers == 2 && !Guest))
	{
		if (RunOutcomeProofStep != AwaitingRoster || Now > 50.0)
		{
			Finish(false, TEXT("expected_roster_missing"));
		}
		return;
	}

	if (RunOutcomeProofStep == AwaitingRoster)
	{
		if (Now < 0.7)
		{
			return;
		}
		// The short boot wave can reach the shop before a LAN client joins.
		// Let that normal transition finish before placing the fixture wave.
		if (bShopOpen)
		{
			SkipShop(State.ShopRevision);
			return;
		}
		if (!Director->IsWaveActive() && Now <= 55.0)
		{
			return;
		}
		if (State.Outcome != EWS2RunOutcome::InProgress || RunSerial != 1 || !Profile || Profile->Runs != 0 ||
			!Director->IsWaveActive() || Host->bDown || Host->bInvulnerable || (Guest && (Guest->bDown || Guest->bInvulnerable)))
		{
			Finish(false, TEXT("fixture_requires_fresh_active_run"));
			return;
		}
		if ((bFinal || bVictory) && ShouldSpawnBoss())
		{
			Finish(false, TEXT("timed_final_requires_no_boss_flag"));
			return;
		}
		RestartFinishedRun();
		if (RunSerial != 1)
		{
			Finish(false, TEXT("active_run_wrongly_restarted"));
			return;
		}
		if (Director->GetWave() != ExpectedWave)
		{
			Crowd->ClearAll();
			Director->StartWave(ExpectedWave);
		}
		UWS2WeaponComponent* Weapon = Host->GetWeapon();
		if (!Weapon || Weapon->GetTier() != 0 || !Host->AddOrUpgradeWeapon(Weapon->GetWeaponId(), 1) || Weapon->GetTier() != 1)
		{
			Finish(false, TEXT("fixture_weapon_upgrade_failed"));
			return;
		}
		AddKill(State.XpNext);
		AddMaterials(41);
		if (State.Kills < 1 || State.Level < 2 || State.Materials < StartingMaterials + 41)
		{
			Finish(false, TEXT("fixture_progression_missing"));
			return;
		}
		Host->DodgePct = 0.f;
		if (Guest)
		{
			Guest->DodgePct = 0.f;
		}
		RunOutcomeProofStartedAt = Now;
		WriteRunProof(FString::Printf(TEXT("RUN OUTCOME PROOF READY mode=%s run=%d wave=%d maxWave=%d active=%d players=%d kills=%d level=%d materials=%d weaponTier=%d"),
			*Mode, RunSerial, Director->GetWave(), Director->GetMaxWave(), Director->IsWaveActive() ? 1 : 0,
			PlayerPawns.Num(), State.Kills, State.Level, State.Materials, Weapon->GetTier()));
#if !UE_BUILD_SHIPPING
		// Dev capture helper (-ws2proofmultidamage=1): seeds the real run damage
		// counters after the fixture run is fresh, so the normal crowd -> co-op
		// row -> HUD -> result panel path renders a full overview with top
		// sources and the bundled remainder row in the captured screenshot.
		{
			int32 MultiDamageFlag = 0;
			FParse::Value(FCommandLine::Get(), TEXT("ws2proofmultidamage="), MultiDamageFlag);
			static bool bMultiDamageInjected = false;
			if (MultiDamageFlag != 0 && !bMultiDamageInjected)
			{
				bMultiDamageInjected = true;
				TArray<FWS2WaveWeaponReport> FakeWeapons;
				const auto AddFake = [&FakeWeapons](const TCHAR* Id, double Damage)
				{
					FWS2WaveWeaponReport Row;
					Row.WeaponId = Id;
					Row.DamageDealt = Damage;
					FakeWeapons.Add(Row);
				};
				AddFake(TEXT("pistol"), 12500.0);
				AddFake(TEXT("shotgun"), 9800.0);
				AddFake(TEXT("smg"), 7600.0);
				AddFake(TEXT("chaingun"), 6100.0);
				AddFake(TEXT("sniper"), 4900.0);
				AddFake(TEXT("flamer"), 3700.0);
				AddFake(TEXT("medgun"), 2600.0);
				AddFake(TEXT("shredder"), 1800.0);
				// Weapons 40900 + ability 4200 + unattributed 900 = 54100 total:
				// top five are weapons; the aggregate row bundles 5 hidden sources.
				Crowd->AddRunDamageForProof(Host, FakeWeapons, 4200.0, 900.0);
				WriteRunProof(TEXT("RUN OUTCOME PROOF MULTIDAMAGE seeded=1 weapons=8 ability=4200 unattributed=900 total=54100"));
			}
		}
#endif
		RunOutcomeProofStep = bVictory ? AwaitingVictory : AwaitingFinalWindow;
		return;
	}

	const auto ObserveFinish = [&](EWS2RunOutcome Expected)
	{
		if (State.Outcome != Expected)
		{
			Finish(false, TEXT("unexpected_outcome"));
			return;
		}
		RunOutcomeProofAt = Now;
		RunOutcomeProofStep = HoldingOutcome;
		const int32* FinishMedal = Profile ? Profile->ArenaMedals.Find(ArenaId) : nullptr;
		WriteRunProof(FString::Printf(TEXT("RUN OUTCOME PROOF FINISHED mode=%s run=%d outcome=%s wave=%d pawnsDown=%d profileRuns=%d cleared=%d medal=%d"),
			*Mode, RunSerial, OutcomeName(State.Outcome), Director->GetWave(), static_cast<int32>(Host->bDown) + (Guest && Guest->bDown ? 1 : 0),
			Profile->Runs, Profile->bArenaCleared ? 1 : 0, FinishMedal ? *FinishMedal : 0));
	};

	if (RunOutcomeProofStep == AwaitingVictory)
	{
		if (State.Outcome != EWS2RunOutcome::InProgress)
		{
			ObserveFinish(EWS2RunOutcome::Victory);
		}
		else if (Now - RunOutcomeProofStartedAt > Director->GetWaveDuration() + 3.0)
		{
			Finish(false, TEXT("timed_victory_missing"));
		}
		return;
	}

	if (RunOutcomeProofStep == AwaitingFinalWindow)
	{
		if (bFinal && Director->GetWaveTimeLeft() > StaggerSeconds + 0.4)
		{
			return;
		}
		if (!Director->IsWaveActive() || Director->GetWave() != ExpectedWave || State.Outcome != EWS2RunOutcome::InProgress)
		{
			Finish(false, TEXT("knockout_window_missing"));
			return;
		}
		AWS2PlayerPawn& FirstPawn = Guest ? *Guest : *Host;
		ApplyProofDamage(FirstPawn);
		if (!FirstPawn.bDown || FirstPawn.Hp > 0.f)
		{
			Finish(false, TEXT("first_contact_did_not_knock_out"));
			return;
		}
		const int32 FiresBefore = Crowd->GetProjectileFires();
		FirstPawn.FireInput();
		FirstPawn.Heal(50.f);
		if (bControl)
		{
			AddKill(State.XpNext);
		}
		if (!FirstPawn.bDown || FirstPawn.Hp > 0.f || Crowd->GetProjectileFires() != FiresBefore)
		{
			Finish(false, TEXT("downed_player_acted_or_self_revived"));
			return;
		}
		WriteRunProof(FString::Printf(TEXT("RUN OUTCOME PROOF FIRST_DOWN mode=%s slot=%d run=%d wave=%d remaining=%.3f ownTimer=%d hp=%.2f"),
			*Mode, Guest ? 1 : 0, RunSerial, Director->GetWave(), Director->GetWaveTimeLeft(),
			PlayerRespawnTimers.Contains(&FirstPawn) ? 1 : 0, FirstPawn.Hp));
		if (bSolo)
		{
			ObserveFinish(EWS2RunOutcome::Defeat);
		}
		else if (State.Outcome != EWS2RunOutcome::InProgress || !PlayerRespawnTimers.Contains(Guest) || Host->bDown)
		{
			Finish(false, TEXT("single_knockout_did_not_arm_personal_revive"));
		}
		else
		{
			RunOutcomeProofAt = Now;
			RunOutcomeProofStep = bControl ? AwaitingRevive : AwaitingSecondKnockout;
		}
		return;
	}

	if (RunOutcomeProofStep == AwaitingRevive)
	{
		const double Elapsed = Now - RunOutcomeProofAt;
		if (State.Outcome != EWS2RunOutcome::InProgress || !Director->IsWaveActive() || Host->bDown || RunSerial != 1)
		{
			Finish(false, TEXT("single_knockout_broke_active_run"));
		}
		else if (!Guest->bDown)
		{
			const float HpBefore = Guest->Hp;
			Guest->ApplyContactDamage(30.f);
			const bool bProtected = FMath::IsNearlyEqual(HpBefore, Guest->Hp) && !Guest->bDown;
			WriteRunProof(FString::Printf(TEXT("RUN OUTCOME PROOF REVIVED mode=control elapsed=%.3f hpBefore=%.2f hpAfter=%.2f maxHp=%.2f protected=%d pending=%d"),
				Elapsed, HpBefore, Guest->Hp, Guest->MaxHp, bProtected ? 1 : 0, PlayerRespawnTimers.Contains(Guest) ? 1 : 0));
			const bool bPass = Elapsed >= ReviveLowerBound && Elapsed <= ReviveUpperBound &&
				!PlayerRespawnTimers.Contains(Guest) && FMath::IsNearlyEqual(HpBefore, Guest->MaxHp) && bProtected && Profile->Runs == 0;
			Finish(bPass, bPass ? TEXT("single_revive_protected_and_run_continued") : TEXT("single_revive_timing_or_protection_wrong"));
		}
		else if (Elapsed > ReviveUpperBound)
		{
			Finish(false, TEXT("personal_revive_missing"));
		}
		return;
	}

	if (RunOutcomeProofStep == AwaitingSecondKnockout)
	{
		if (!Guest->bDown || Host->bDown || !PlayerRespawnTimers.Contains(Guest) || State.Outcome != EWS2RunOutcome::InProgress)
		{
			Finish(false, TEXT("team_changed_before_second_knockout"));
			return;
		}
		const double Elapsed = Now - RunOutcomeProofAt;
		if (Elapsed < StaggerSeconds)
		{
			return;
		}
		const float Remaining = Director->GetWaveTimeLeft();
		if (bFinal && (Remaining <= 0.f || Remaining > 0.45f))
		{
			Finish(false, TEXT("final_clock_not_about_to_expire"));
			return;
		}
		ApplyProofDamage(*Host);
		WriteRunProof(FString::Printf(TEXT("RUN OUTCOME PROOF SECOND_DOWN mode=%s elapsed=%.3f run=%d wave=%d remainingBefore=%.3f pending=%d pawnsDown=%d"),
			*Mode, Elapsed, RunSerial, Director->GetWave(), Remaining, PlayerRespawnTimers.Num(),
			static_cast<int32>(Host->bDown) + static_cast<int32>(Guest->bDown)));
		if (!Host->bDown || !Guest->bDown || !PlayerRespawnTimers.IsEmpty())
		{
			Finish(false, TEXT("team_knockout_left_personal_revive_pending"));
			return;
		}
		ObserveFinish(EWS2RunOutcome::Defeat);
		return;
	}

	if (RunOutcomeProofStep == HoldingOutcome)
	{
		const EWS2RunOutcome Expected = bVictory ? EWS2RunOutcome::Victory : EWS2RunOutcome::Defeat;
		const double Held = Now - RunOutcomeProofAt;
		if (State.Outcome != Expected || Director->GetWave() != ExpectedWave || Director->IsWaveActive() ||
			bShopOpen || !PlayerRespawnTimers.IsEmpty() || RunSerial != 1 || Profile->Runs != 1 || Profile->bArenaCleared != bVictory ||
			(!bVictory && (!Host->bDown || Host->Hp > 0.f || (Guest && (!Guest->bDown || Guest->Hp > 0.f)))))
		{
			Finish(false, TEXT("terminal_state_changed_without_restart"));
			return;
		}
		const double HoldSeconds = EffectiveHoldSeconds(bQuickVictory ? QuickVictoryHoldSeconds : OutcomeHoldSeconds);
		if (Held < HoldSeconds)
		{
			return;
		}
		if (Crowd->GetAliveCount() != 0 || Crowd->GetProjectileCount() != 0)
		{
			Finish(false, TEXT("terminal_combat_not_cleared"));
			return;
		}
		const UWS2SaveGame* SavedProfile = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("WS2Profile"), 0));
		const int32 StoredBest = SavedProfile
			? (RunMode == EWS2RunMode::Daily ? SavedProfile->DailyBestWave
				: (RunMode == EWS2RunMode::Endless ? SavedProfile->BestEndlessWave : SavedProfile->BestWave))
			: -1;
		const bool bDaily = RunMode == EWS2RunMode::Daily;
		const bool bDailyDateOk = !SavedProfile || !bDaily || SavedProfile->DailyDateKey == RunDateKey;
		const int32 ExpectedDailyScore = bDaily ? WS2RunModes::DailyScore(ExpectedWave, State.Kills) : 0;
		const bool bDailyScoreOk = !SavedProfile || !bDaily
			|| (SavedProfile->DailyBestScore == ExpectedDailyScore && SavedProfile->DailyBestKills == State.Kills);
		if (!SavedProfile || SavedProfile->Runs != 1 || SavedProfile->bArenaCleared != bVictory
			|| StoredBest != ExpectedWave || !bDailyDateOk || !bDailyScoreOk)
		{
			Finish(false, TEXT("outcome_profile_not_persisted"));
			return;
		}
		const bool bMedalProof = bVictory && RunMode == EWS2RunMode::Standard && !ArenaId.IsEmpty();
		const int32 ExpectedMedal = bMedalProof ? WS2Mastery::MedalForClear(ThreatTier) : 0;
		const int32* ProfileMedalPtr = Profile->ArenaMedals.Find(ArenaId);
		const int32* SavedMedalPtr = SavedProfile->ArenaMedals.Find(ArenaId);
		const int32 ProfileMedal = ProfileMedalPtr ? *ProfileMedalPtr : 0;
		const int32 SavedMedal = SavedMedalPtr ? *SavedMedalPtr : 0;
		if (bMedalProof && (ProfileMedal != ExpectedMedal || SavedMedal != ExpectedMedal))
		{
			WriteRunProof(FString::Printf(TEXT("RUN OUTCOME PROOF MEDAL_MISMATCH mode=%s arena=%s threat=%d expectedMedal=%d profileMedal=%d savedMedal=%d profileMedals=%d savedMedals=%d"),
				*Mode, *ArenaId, ThreatTier, ExpectedMedal, ProfileMedal, SavedMedal,
				WS2Mastery::TotalMedals(Profile->ArenaMedals), WS2Mastery::TotalMedals(SavedProfile->ArenaMedals)));
			Finish(false, TEXT("victory_medal_not_awarded_or_persisted"));
			return;
		}
		{
			const FString ReportPath = GetRunReportPath();
			FString ReportFile;
			const FString ExpectedModeLine = FString(TEXT("Modus: ")) + WS2RunReport::ModeLabel(RunMode);
			const FString ExpectedOutcomeLine = FString(TEXT("Ergebnis: ")) + WS2RunReport::OutcomeLabel(State.Outcome);
			const bool bReportOk = HasRunReport() && !ReportPath.IsEmpty()
				&& ReportPath.StartsWith(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2")))
				&& FFileHelper::LoadFileToString(ReportFile, *ReportPath)
				&& ReportFile.Contains(TEXT("WS2 · RUNDENBERICHT"))
				&& ReportFile.Contains(ExpectedModeLine)
				&& ReportFile.Contains(ExpectedOutcomeLine)
				&& ReportFile.Contains(TEXT("Arena: "))
				&& ReportFile.Contains(TEXT("Held: "))
				&& ReportFile.Contains(TEXT("Dauer: "))
				&& ReportFile.Contains(TEXT("Kills: "))
				&& ReportFile.Contains(TEXT("Schaden je Waffe:"))
				&& ReportFile.Contains(TEXT("Käufe ("))
				&& ReportFile.Contains(TEXT("Fusionen ("))
				&& ReportFile.Contains(TEXT("Materialbilanz:"))
				&& ReportFile.Contains(TEXT("Profilzuwachs:"))
				&& ReportFile.Contains(TEXT("Profil-Level: "));
			WriteRunProof(FString::Printf(TEXT("RUN OUTCOME PROOF REPORT mode=%s result=%s path=%s bytes=%d summary=%d"),
				*Mode, bReportOk ? TEXT("PASS") : TEXT("FAIL"), *ReportPath, ReportFile.Len(), GetState().bRunReportAvailable ? 1 : 0));
			if (!bReportOk)
			{
				Finish(false, TEXT("run_report_missing_or_incomplete"));
				return;
			}
		}
		WriteRunProof(FString::Printf(TEXT("RUN OUTCOME PROOF HELD mode=%s elapsed=%.3f outcome=%s wave=%d profileRuns=%d cleared=%d arena=%s threat=%d medal=%d expectedMedal=%d savedMedal=%d medals=%d storedBest=%d dailyDate=%s endlessBest=%d dailyBest=%d dailyBestScore=%d expectedDailyScore=%d dailyBestKills=%d"),
			*Mode, Held, OutcomeName(State.Outcome), ExpectedWave, Profile->Runs, Profile->bArenaCleared ? 1 : 0,
			*ArenaId, ThreatTier, ProfileMedal, ExpectedMedal, SavedMedal, WS2Mastery::TotalMedals(Profile->ArenaMedals),
			StoredBest, SavedProfile->DailyDateKey.IsEmpty() ? TEXT("-") : *SavedProfile->DailyDateKey,
			SavedProfile->BestEndlessWave, SavedProfile->DailyBestWave, SavedProfile->DailyBestScore, ExpectedDailyScore, SavedProfile->DailyBestKills));

		APlayerController* HostController = Host->GetController<APlayerController>();
		APlayerController* GuestController = Guest ? Guest->GetController<APlayerController>() : nullptr;
		const AWS2PlayerState* HostState = HostController ? HostController->GetPlayerState<AWS2PlayerState>() : nullptr;
		const AWS2PlayerState* GuestState = GuestController ? GuestController->GetPlayerState<AWS2PlayerState>() : nullptr;
		const FString HostHero = Host->HeroId;
		const FString GuestHero = Guest ? Guest->HeroId : FString();
		const float PreviousHostMaxHp = Host->MaxHp;
		const float PreviousGuestMaxHp = Guest ? Guest->MaxHp : 0.f;
		RestartFinishedRun();
		if (bVictory)
		{
			if (!CheckVictoryReports(ArenaId, ExpectedWave))
			{
				Finish(false, TEXT("completed_victory_reports_missing_after_restart"));
				return;
			}
			WriteRunProof(FString::Printf(TEXT("RUN OUTCOME PROOF VICTORY_REPORTS mode=%s arena=%s wave=%d complete=1"),
				*Mode, *ArenaId, ExpectedWave));
		}
		AWS2PlayerPawn* NewHost = GetPlayerPawnFor(HostController);
		AWS2PlayerPawn* NewGuest = GuestController ? GetPlayerPawnFor(GuestController) : nullptr;
		const auto MatchesIdentity = [](APlayerController* Controller, const AWS2PlayerState* PreviousPlayerState,
			AWS2PlayerPawn* PreviousPawn, AWS2PlayerPawn* NewPawn, const FString& Hero, int32 Slot, float PreviousMaxHp)
		{
			return IsValid(Controller) && PreviousPlayerState && PreviousPlayerState->Slot == Slot &&
				Controller->GetPlayerState<AWS2PlayerState>() == PreviousPlayerState && IsValid(NewPawn) && NewPawn != PreviousPawn &&
				NewPawn == Controller->GetPawn() && NewPawn->HeroId == Hero && !NewPawn->bDown &&
				FMath::IsNearlyEqual(NewPawn->Hp, NewPawn->MaxHp) && NewPawn->MaxHp < PreviousMaxHp &&
				NewPawn->GetWeapon() && NewPawn->GetWeapon()->GetTier() == 0;
		};
		// A restart starts the arena rule again (e.g. kurpark "+8 Startmaterialien"),
		// so the expected clean-run budget includes the rule bonus.
		const int32 RestartMaterials = WS2ArenaRules::StartMaterialsFor(ArenaId, StartingMaterials);
		const bool bHostSame = MatchesIdentity(HostController, HostState, Host, NewHost, HostHero, 0, PreviousHostMaxHp);
		const bool bGuestSame = !GuestController || MatchesIdentity(GuestController, GuestState, Guest, NewGuest, GuestHero, 1, PreviousGuestMaxHp);
		WriteRunProof(FString::Printf(TEXT("RUN OUTCOME PROOF RESTART mode=%s run=%d outcome=%s wave=%d sameHost=%d sameGuest=%d players=%d kills=%d level=%d xp=%d materials=%d"),
			*Mode, RunSerial, OutcomeName(State.Outcome), Director->GetWave(), bHostSame ? 1 : 0, bGuestSame ? 1 : 0, PlayerPawns.Num(),
			State.Kills, State.Level, State.Xp, State.Materials));
		if (!bHostSame || !bGuestSame || (ExpectedPlayers == 2 && !GuestController) || RunSerial != 2 ||
			State.Kills != 0 || State.Level != 1 || State.Xp != 0 || State.Materials != RestartMaterials || bShopOpen)
		{
			Finish(false, TEXT("restart_did_not_reset_progress_or_preserve_players"));
			return;
		}
		RestartFinishedRun();
		RunOutcomeProofAt = Now;
		RunOutcomeProofStep = CheckingRestart;
		return;
	}

	if (RunOutcomeProofStep == CheckingRestart && Now - RunOutcomeProofAt >= 0.2)
	{
		const bool bPass = RunSerial == 2 && State.Outcome == EWS2RunOutcome::InProgress && Director->GetWave() == 1 &&
			Director->IsWaveActive() && !bShopOpen && Profile->Runs == 1 && PlayerRespawnTimers.IsEmpty();
		Finish(bPass, bPass ? TEXT("terminal_held_and_clean_run_restarted") : TEXT("restart_did_not_resume_wave_one_once"));
	}
}

void AWS2GameMode::TickCoopProgressProof()
{
	if (!HasAuthority() || !Director || !Crowd || RunOutcomeProofStep == CoopStepDone)
	{
		return;
	}
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	const auto Finish = [&](bool bPass, const TCHAR* Reason)
	{
		bool bFinalPass = bPass;
		const TCHAR* FinalReason = Reason;
		// Never report PASS unless this host received and accepted an explicit PASS
		// verdict from the guest over the live connection.
		if (bFinalPass && (!bCoopClientVerdictReceived || CoopClientVerdictRunSerial != RunSerial))
		{
			bFinalPass = false;
			FinalReason = TEXT("client_verdict_missing");
		}
		else if (bFinalPass && !bCoopClientVerdictPass)
		{
			bFinalPass = false;
			FinalReason = TEXT("client_verdict_failed");
		}
		FWS2RunState Hud;
		if (NetState)
		{
			NetState->BuildHudState(0, Hud);
		}
		WS2RunProgress::FCompletionInput Input;
		Input.RunMode = Hud.RunMode;
		Input.WavesCleared = Hud.WavesCleared;
		Input.WaveTarget = Hud.WaveTarget;
		Input.ProfileLevelBefore = Hud.ProfileLevelBefore;
		Input.ProfileLevelAfter = Hud.ProfileLevel;
		Input.MasteryXpGain = Hud.RunSummaryXpGain;
		Input.bNewBest = Hud.bRunSummaryNewBest;
		Input.bProfileApplied = Hud.bRunSummaryProfileApplied;
		Input.bBrandmauer = Hud.bRunIsBrandmauer;
		Input.UnlockedArenas = Hud.RunUnlockedArenas;
		Input.Medal = Hud.RunSummaryMedal;
		const FString ExpectedTrack = WS2RunProgress::BuildTrackLine(Hud.WavesCleared, Hud.WaveTarget, Hud.RunMode, Hud.Outcome, false);
		const FString ExpectedSummary = WS2RunProgress::BuildCompletionLine(Input);
		const int32* ResultMedal = Profile ? Profile->ArenaMedals.Find(ArenaId) : nullptr;
		WriteRunProof(FString::Printf(TEXT("RUN COOP PROOF RESULT mode=coop result=%s reason=%s run=%d outcome=%s wave=%d cleared=%d target=%d players=%d kills=%d profileRuns=%d bestWave=%d bestBefore=%d levelBefore=%d level=%d xpGain=%d newBest=%d applied=%d medal=%d profileMedal=%d clientVerdictReceived=%d clientVerdictPass=%d clientVerdictRun=%d unlocked=[%s] track=[%s] summary=[%s]"),
			bFinalPass ? TEXT("PASS") : TEXT("FAIL"), FinalReason, RunSerial, OutcomeName(State.Outcome), Director ? Director->GetWave() : -1,
			State.WavesCleared, State.WaveTarget, PlayerPawns.Num(), State.Kills, Profile ? Profile->Runs : -1,
			Profile ? Profile->BestWave : -1, Hud.RunBestWaveBefore, Hud.ProfileLevelBefore, Hud.ProfileLevel,
			Hud.RunSummaryXpGain, Hud.bRunSummaryNewBest ? 1 : 0, Hud.bRunSummaryProfileApplied ? 1 : 0,
			Hud.RunSummaryMedal, ResultMedal ? *ResultMedal : 0, bCoopClientVerdictReceived ? 1 : 0,
			bCoopClientVerdictPass ? 1 : 0, CoopClientVerdictRunSerial, *Hud.RunUnlockedArenas, *ExpectedTrack, *ExpectedSummary));
		RunOutcomeProofStep = CoopStepDone;
	};

	if (!bRunStarted)
	{
		if (Now > 120.0)
		{
			Finish(false, TEXT("coop_run_did_not_start"));
		}
		return;
	}

	AWS2PlayerPawn* Host = nullptr;
	AWS2PlayerPawn* Guest = nullptr;
	for (AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		const AController* Controller = IsValid(Pawn) ? Pawn->GetController() : nullptr;
		const AWS2PlayerState* PlayerState = Controller ? Controller->GetPlayerState<AWS2PlayerState>() : nullptr;
		if (PlayerState && PlayerState->Slot == 0)
		{
			Host = Pawn;
		}
		else if (PlayerState && PlayerState->Slot == 1)
		{
			Guest = Pawn;
		}
	}
	if (PlayerPawns.Num() != 2 || !Host || !Guest)
	{
		if (Now > 120.0)
		{
			Finish(false, TEXT("expected_coop_roster_missing"));
		}
		return;
	}
	Host->bInvulnerable = true;
	Guest->bInvulnerable = true;

	if (RunOutcomeProofStep == CoopStepSetup)
	{
		if (bShopOpen)
		{
			Finish(false, TEXT("unexpected_shop_before_fixture"));
			return;
		}
		if (Now > 120.0)
		{
			Finish(false, TEXT("coop_run_did_not_start"));
			return;
		}
		if (!Director->IsWaveActive() || State.Outcome != EWS2RunOutcome::InProgress)
		{
			return;
		}
		if (RunSerial != 1 || !Profile || Profile->Runs != 0 || State.WaveTarget != 20 || State.WavesCleared != 0 ||
			State.Wave != 1 || State.bRunSummaryProfileApplied)
		{
			Finish(false, TEXT("fixture_requires_fresh_coop_run"));
			return;
		}
		Crowd->ClearAll();
		if (RunOutcomeProofStartedAt <= 0.0)
		{
			RunOutcomeProofStartedAt = Now;
			return;
		}
		// The listen server logs the guest before the guest has finished its
		// map travel and built its HUD. Hold wave 1 empty until the client can
		// observe the starting 0/20 card, then drive the shared progress fixture.
		if (Now - RunOutcomeProofStartedAt < CoopClientReadyDelaySeconds)
		{
			return;
		}
		for (int32 Index = 0; Index < CoopExpectedKills; ++Index)
		{
			AddKill(20);
		}
		if (State.Kills != CoopExpectedKills)
		{
			Finish(false, TEXT("fixture_kills_missing"));
			return;
		}
		Crowd->ClearAll();
		Director->StartWave(5);
		Crowd->ClearAll();
		OnWaveCleared(true);
		BossWaveClearAt = 0.0;
		if (State.WavesCleared != 5 || State.Wave != 5 || State.Outcome != EWS2RunOutcome::InProgress || bShopOpen)
		{
			Finish(false, TEXT("progress_five_fixture_failed"));
			return;
		}
		WriteRunProof(FString::Printf(TEXT("RUN COOP PROOF PROGRESS step=5 run=%d wave=%d cleared=%d target=%d kills=%d players=%d"),
			RunSerial, State.Wave, State.WavesCleared, State.WaveTarget, State.Kills, PlayerPawns.Num()));
		RunOutcomeProofAt = Now;
		RunOutcomeProofStep = CoopStepHold5;
		return;
	}

	if (RunOutcomeProofStep == CoopStepHold5)
	{
		if (State.Outcome != EWS2RunOutcome::InProgress || State.WavesCleared != 5 || State.Wave != 5 || bShopOpen)
		{
			Finish(false, TEXT("progress_five_changed_during_hold"));
			return;
		}
		if (Now - RunOutcomeProofAt < CoopProgressHoldSeconds)
		{
			return;
		}
		Crowd->ClearAll();
		Director->StartWave(10);
		Crowd->ClearAll();
		OnWaveCleared(true);
		BossWaveClearAt = 0.0;
		if (State.WavesCleared != 10 || State.Wave != 10 || State.Outcome != EWS2RunOutcome::InProgress || bShopOpen)
		{
			Finish(false, TEXT("progress_ten_fixture_failed"));
			return;
		}
		WriteRunProof(FString::Printf(TEXT("RUN COOP PROOF PROGRESS step=10 run=%d wave=%d cleared=%d target=%d kills=%d players=%d"),
			RunSerial, State.Wave, State.WavesCleared, State.WaveTarget, State.Kills, PlayerPawns.Num()));
		RunOutcomeProofAt = Now;
		RunOutcomeProofStep = CoopStepHold10;
		return;
	}

	if (RunOutcomeProofStep == CoopStepHold10)
	{
		if (State.Outcome != EWS2RunOutcome::InProgress || State.WavesCleared != 10 || State.Wave != 10 || bShopOpen)
		{
			Finish(false, TEXT("progress_ten_changed_during_hold"));
			return;
		}
		if (Now - RunOutcomeProofAt < CoopProgressHoldSeconds)
		{
			return;
		}
		Crowd->ClearAll();
		Director->StartWave(20);
		Crowd->ClearAll();
		OnWaveCleared(true);
		if (State.WavesCleared != 20 || State.Wave != 20 || State.Outcome != EWS2RunOutcome::InProgress || bShopOpen)
		{
			Finish(false, TEXT("progress_twenty_fixture_failed"));
			return;
		}
		WriteRunProof(FString::Printf(TEXT("RUN COOP PROOF PROGRESS step=20 run=%d wave=%d cleared=%d target=%d kills=%d players=%d"),
			RunSerial, State.Wave, State.WavesCleared, State.WaveTarget, State.Kills, PlayerPawns.Num()));
		RunOutcomeProofStartedAt = Now;
		RunOutcomeProofStep = CoopStepAwaitVictory;
		return;
	}

	if (RunOutcomeProofStep == CoopStepAwaitVictory)
	{
		if (State.Outcome == EWS2RunOutcome::Victory)
		{
			const int32 ExpectedXp = WS2Mastery::XpGainForRun(State.Kills, true, ThreatTier);
			const int32 ExpectedMedal = WS2Mastery::MedalForClear(ThreatTier);
			const bool bHostOk = Director->GetWave() == 20 && State.WavesCleared == 20 && State.WaveTarget == 20 &&
				State.Wave == 20 && Profile && Profile->Runs == 1 && Profile->bArenaCleared && Profile->BestWave == 20 &&
				State.bRunSummaryProfileApplied && State.bRunSummaryNewBest && State.RunBestWaveBefore == 0 &&
				State.RunSummaryXpGain == ExpectedXp && State.RunSummaryMedal == ExpectedMedal && !bShopOpen;
			const UWS2SaveGame* SavedProfile = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("WS2Profile"), 0));
			const bool bSavedOk = SavedProfile && SavedProfile->Runs == 1 && SavedProfile->bArenaCleared &&
				SavedProfile->BestWave == 20 && SavedProfile->ArenaMedals.FindRef(ArenaId) == ExpectedMedal;
			if (!bHostOk || !bSavedOk)
			{
				Finish(false, TEXT("victory_profile_summary_mismatch"));
				return;
			}
			WriteRunProof(FString::Printf(TEXT("RUN COOP PROOF VICTORY outcome=victory wave=%d cleared=%d kills=%d expectedXp=%d expectedMedal=%d runs=%d best=%d saved=%d"),
				State.Wave, State.WavesCleared, State.Kills, ExpectedXp, ExpectedMedal, Profile->Runs, Profile->BestWave, bSavedOk ? 1 : 0));
			RunOutcomeProofAt = Now;
			RunOutcomeProofStep = CoopStepHoldOutcome;
			return;
		}
		if (State.Outcome != EWS2RunOutcome::InProgress || Now - RunOutcomeProofStartedAt > 5.0)
		{
			Finish(false, TEXT("timed_coop_victory_missing"));
		}
		return;
	}

	if (RunOutcomeProofStep == CoopStepHoldOutcome)
	{
		if (State.Outcome != EWS2RunOutcome::Victory)
		{
			Finish(false, TEXT("terminal_state_changed"));
			return;
		}
		const double HoldSeconds = EffectiveHoldSeconds(3.0);
		if (Now - RunOutcomeProofAt < HoldSeconds)
		{
			return;
		}
		if (!NetState)
		{
			Finish(false, TEXT("net_state_missing"));
			return;
		}
		FWS2RunState Hud;
		NetState->BuildHudState(0, Hud);
		const int32 ExpectedXp = WS2Mastery::XpGainForRun(State.Kills, true, ThreatTier);
		const int32 ExpectedMedal = WS2Mastery::MedalForClear(ThreatTier);
		const bool bNetOk = NetState->Outcome == EWS2RunOutcome::Victory && NetState->WavesCleared == 20 &&
			NetState->WaveTarget == 20 && NetState->bRunSummaryProfileApplied && NetState->bRunSummaryNewBest &&
			NetState->RunBestWaveBefore == 0 && NetState->RunSummaryXpGain == ExpectedXp &&
			NetState->RunSummaryMedal == ExpectedMedal && NetState->BestWave == 20;
		const bool bHudOk = Hud.Outcome == EWS2RunOutcome::Victory && Hud.WavesCleared == 20 && Hud.WaveTarget == 20 &&
			Hud.bRunSummaryProfileApplied && Hud.bRunSummaryNewBest && Hud.RunSummaryXpGain == ExpectedXp &&
			Hud.RunSummaryMedal == ExpectedMedal && Hud.BestWave == 20 &&
			Hud.ProfileLevel == WS2ArenaProgression::ProfileLevel(20) &&
			Hud.ProfileLevelBefore == WS2ArenaProgression::ProfileLevel(0) && !bShopOpen;
		if (!bNetOk || !bHudOk)
		{
			Finish(false, TEXT("host_hud_summary_mismatch"));
			return;
		}
		WriteRunProof(FString::Printf(TEXT("RUN COOP PROOF HOST_HUD run=%d outcome=victory cleared=%d target=%d bestBefore=%d best=%d levelBefore=%d level=%d xp=%d newBest=%d applied=%d medal=%d unlocked=[%s]"),
			Hud.RunSerial, Hud.WavesCleared, Hud.WaveTarget, Hud.RunBestWaveBefore, Hud.BestWave,
			Hud.ProfileLevelBefore, Hud.ProfileLevel, Hud.RunSummaryXpGain, Hud.bRunSummaryNewBest ? 1 : 0,
			Hud.bRunSummaryProfileApplied ? 1 : 0, Hud.RunSummaryMedal, *Hud.RunUnlockedArenas));
		RunOutcomeProofStartedAt = Now;
		RunOutcomeProofStep = CoopStepAwaitClientVerdict;
		return;
	}

	if (RunOutcomeProofStep == CoopStepAwaitClientVerdict)
	{
		if (State.Outcome != EWS2RunOutcome::Victory)
		{
			Finish(false, TEXT("terminal_state_changed"));
			return;
		}
		if (!bCoopClientVerdictReceived || CoopClientVerdictRunSerial != RunSerial)
		{
			if (Now - RunOutcomeProofStartedAt > CoopClientVerdictTimeoutSeconds)
			{
				Finish(false, TEXT("client_verdict_missing"));
			}
			return;
		}
		if (!bCoopClientVerdictPass)
		{
			Finish(false, TEXT("client_verdict_failed"));
			return;
		}
		if (!NetState)
		{
			Finish(false, TEXT("net_state_missing"));
			return;
		}
		// The verdict must carry the exact HUD values and visible result texts the
		// guest displayed, matching the host's authoritative final state.
		FWS2RunState Hud;
		NetState->BuildHudState(0, Hud);
		WS2RunProgress::FCompletionInput Input;
		Input.RunMode = Hud.RunMode;
		Input.WavesCleared = Hud.WavesCleared;
		Input.WaveTarget = Hud.WaveTarget;
		Input.ProfileLevelBefore = Hud.ProfileLevelBefore;
		Input.ProfileLevelAfter = Hud.ProfileLevel;
		Input.MasteryXpGain = Hud.RunSummaryXpGain;
		Input.bNewBest = Hud.bRunSummaryNewBest;
		Input.bProfileApplied = Hud.bRunSummaryProfileApplied;
		Input.bBrandmauer = Hud.bRunIsBrandmauer;
		Input.UnlockedArenas = Hud.RunUnlockedArenas;
		Input.Medal = Hud.RunSummaryMedal;
		const FString ExpectedTrack = WS2RunProgress::BuildTrackLine(Hud.WavesCleared, Hud.WaveTarget, Hud.RunMode, Hud.Outcome, false);
		const FString ExpectedCompactTrack = WS2RunProgress::BuildTrackLine(Hud.WavesCleared, Hud.WaveTarget, Hud.RunMode, Hud.Outcome, true);
		const FString ExpectedSummary = WS2RunProgress::BuildCompletionLine(Input);
		const FString ExpectedProgressNorm = NormalizeHudText(ExpectedTrack);
		const FString ExpectedSummaryNorm = NormalizeHudText(ExpectedSummary);
		const FString ClientProgressNorm = NormalizeHudText(CoopClientVerdictProgressDisplay);
		const FString ClientSummaryNorm = NormalizeHudText(CoopClientVerdictSummaryDisplay);
		const bool bDisplayMatch = !ClientProgressNorm.IsEmpty() && ClientProgressNorm == ExpectedProgressNorm &&
			ClientSummaryNorm == ExpectedSummaryNorm;
		const bool bMatch = CoopClientVerdictWave == State.Wave && CoopClientVerdictCleared == Hud.WavesCleared &&
			CoopClientVerdictTarget == Hud.WaveTarget && CoopClientVerdictBestBefore == Hud.RunBestWaveBefore &&
			CoopClientVerdictBest == Hud.BestWave && CoopClientVerdictLevelBefore == Hud.ProfileLevelBefore &&
			CoopClientVerdictLevel == Hud.ProfileLevel && CoopClientVerdictXpGain == Hud.RunSummaryXpGain &&
			bCoopClientVerdictNewBest == Hud.bRunSummaryNewBest &&
			bCoopClientVerdictApplied == Hud.bRunSummaryProfileApplied && CoopClientVerdictMedal == Hud.RunSummaryMedal &&
			FMath::IsNearlyEqual(CoopClientVerdictFraction, 1.f, 0.001f) &&
			(CoopClientVerdictTrack == ExpectedTrack || CoopClientVerdictTrack == ExpectedCompactTrack) &&
			CoopClientVerdictResultTrack == ExpectedTrack && CoopClientVerdictSummary == ExpectedSummary && bDisplayMatch;
		if (!bMatch)
		{
			Finish(false, TEXT("client_verdict_hud_mismatch"));
			return;
		}
		WriteRunProof(FString::Printf(TEXT("RUN COOP PROOF CLIENT_ACCEPTED run=%d clientResult=PASS displayMatch=1 wave=%d cleared=%d target=%d levelBefore=%d level=%d xp=%d newBest=%d applied=%d medal=%d fraction=%.3f resultTrack=[%s] summary=[%s] progressDisplay=[%s] summaryDisplay=[%s]"),
			RunSerial, CoopClientVerdictWave, CoopClientVerdictCleared, CoopClientVerdictTarget,
			CoopClientVerdictLevelBefore, CoopClientVerdictLevel, CoopClientVerdictXpGain,
			bCoopClientVerdictNewBest ? 1 : 0, bCoopClientVerdictApplied ? 1 : 0, CoopClientVerdictMedal,
			CoopClientVerdictFraction, *CoopClientVerdictResultTrack, *CoopClientVerdictSummary,
			*EscapeHudText(CoopClientVerdictProgressDisplay), *EscapeHudText(CoopClientVerdictSummaryDisplay)));
		Finish(true, TEXT("coop_progress_and_summary_client_confirmed"));
		return;
	}
}

void AWS2GameMode::ReceiveCoopProofClientVerdict(int32 InRunSerial, bool bInPass, int32 InWave, int32 InCleared,
	int32 InTarget, int32 InBestBefore, int32 InBest, int32 InLevelBefore, int32 InLevel, int32 InXpGain,
	bool bInNewBest, bool bInApplied, int32 InMedal, float InFraction, const FString& InTrack,
	const FString& InResultTrack, const FString& InSummary, const FString& InProgressDisplay,
	const FString& InSummaryDisplay)
{
	if (!HasAuthority() || bCoopClientVerdictReceived)
	{
		return;
	}
	bCoopClientVerdictReceived = true;
	bCoopClientVerdictPass = bInPass;
	CoopClientVerdictRunSerial = InRunSerial;
	CoopClientVerdictWave = InWave;
	CoopClientVerdictCleared = InCleared;
	CoopClientVerdictTarget = InTarget;
	CoopClientVerdictBestBefore = InBestBefore;
	CoopClientVerdictBest = InBest;
	CoopClientVerdictLevelBefore = InLevelBefore;
	CoopClientVerdictLevel = InLevel;
	CoopClientVerdictXpGain = InXpGain;
	bCoopClientVerdictNewBest = bInNewBest;
	bCoopClientVerdictApplied = bInApplied;
	CoopClientVerdictMedal = InMedal;
	CoopClientVerdictFraction = InFraction;
	CoopClientVerdictTrack = InTrack;
	CoopClientVerdictResultTrack = InResultTrack;
	CoopClientVerdictSummary = InSummary;
	CoopClientVerdictProgressDisplay = InProgressDisplay;
	CoopClientVerdictSummaryDisplay = InSummaryDisplay;
	WriteRunProof(FString::Printf(TEXT("RUN COOP PROOF CLIENT_VERDICT received=1 result=%s run=%d wave=%d cleared=%d target=%d bestBefore=%d best=%d levelBefore=%d level=%d xp=%d newBest=%d applied=%d medal=%d fraction=%.3f track=[%s] resultTrack=[%s] summary=[%s] progressDisplay=[%s] summaryDisplay=[%s]"),
		bInPass ? TEXT("PASS") : TEXT("FAIL"), InRunSerial, InWave, InCleared, InTarget, InBestBefore, InBest,
		InLevelBefore, InLevel, InXpGain, bInNewBest ? 1 : 0, bInApplied ? 1 : 0, InMedal, InFraction,
		*InTrack, *InResultTrack, *InSummary, *EscapeHudText(InProgressDisplay), *EscapeHudText(InSummaryDisplay)));
}
