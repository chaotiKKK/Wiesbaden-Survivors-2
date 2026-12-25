#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "UObject/UnrealType.h"
#include "WS2Arena.h"
#include "WS2ArenaRules.h"
#include "WS2ArenaProgression.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2Hud.h"
#include "WS2InterfaceStyle.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2PlayerState.h"
#include "WS2Progression.h"
#include "WS2RunProgress.h"
#include "WS2RunState.h"
#include "WS2SaveGame.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

struct FWS2RunProgressTestAccess
{
	static void PrepareMode(AWS2GameMode& Mode, AWS2GameState* Net, AWS2Crowd* Crowd, AWS2Arena* Arena,
		AWS2PlayerPawn* Pawn, AWS2PlayerController* PC)
	{
		Mode.NetState = Net;
		Mode.Crowd = Crowd;
		Mode.Arena = Arena;
		Mode.PlayerPawn = Pawn;
		Mode.PlayerPawns = { Pawn };
		Mode.ControllerPawns.Add(PC, Pawn);
		Mode.bWorldReady = true;
		Mode.Director = NewObject<UWS2WaveDirector>(&Mode);
		Mode.AddInstanceComponent(Mode.Director);
		Mode.State.Materials = Mode.StartingMaterials;
	}
	static int32 StartingMaterials(const AWS2GameMode& Mode) { return Mode.StartingMaterials; }
	static void SetArenaId(AWS2GameMode& Mode, const FString& Id, const FString& Name)
	{
		Mode.ArenaId = Id;
		Mode.State.ArenaName = Name;
	}
	static void UpdateNetState(AWS2GameMode& Mode) { Mode.UpdateNetState(); }
	static void SetProfile(AWS2GameMode& Mode, UWS2SaveGame* InProfile)
	{
		Mode.Profile = InProfile;
		Mode.bProfileCommitted = false;
	}
	static void SetSkipProfileStorage(AWS2GameMode& Mode, bool bSkip)
	{
#if WITH_DEV_AUTOMATION_TESTS
		Mode.bSkipProfileStorage = bSkip;
#endif
	}
	static UWS2SoloCheckpoint* QueueSoloCheckpoint(AWS2GameMode& Mode, AWS2Arena& Arena,
		AWS2PlayerPawn& Pawn, int32 NextWave, bool bLanContinuation = false)
	{
		UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>(&Mode);
		Save->Version = 1;
		Save->Generation = 1;
		Save->bLanContinuation = bLanContinuation;
		Save->bBrandmauer = false;
		Save->bWeaponFusionEnabled = false;
		Save->RunId = FGuid::NewGuid();
		Save->ArenaId = Arena.GetDef().Id;
		Save->HeroId = Pawn.HeroId;
		Save->NextWave = NextWave;
		Save->Materials = 77;
		Save->Kills = 23;
		Save->Level = 2;
		Save->Xp = 10;
		Save->XpNext = WS2::Progression::NextLevelXp(2);
		Save->Rerolls = 1;
		Save->FreeRerolls = 2;
		Save->ShopRevision = 3;
		Save->ItemsApplied = 4;
		Save->LevelUpShops = 1;
		Save->PeakEnemies = 9;
		Save->ShopPicks = TEXT("x");
		Save->RosterRng = 123456;
		Save->PlacementRng = 654321;
		Pawn.CaptureSoloCheckpoint(Save->Pawn);
		Mode.PendingSoloCheckpoint = Save;
		return Save;
	}
	static UWS2SoloCheckpoint* GetPendingSoloCheckpoint(const AWS2GameMode& Mode)
	{
		return Mode.PendingSoloCheckpoint;
	}
	static void SetKills(AWS2GameMode& Mode, int32 Kills) { Mode.State.Kills = Kills; }
	static void SuppressVictoryReportWrite(AWS2GameMode& Mode)
	{
		// Automation seam: skip the result report files during the restart test.
		Mode.bVictoryReportWritten = true;
	}
	static void CompleteBossClear(AWS2GameMode& Mode)
	{
		Mode.BossWaveClearAt = 0.0;
		Mode.CompleteWaveClear();
	}
	static void DisableAutoFire(AWS2PlayerPawn& Pawn)
	{
		for (UWS2WeaponComponent* Slot : Pawn.Weapons)
		{
			if (Slot)
			{
				Slot->SetAutoFireEnabled(false);
			}
		}
	}
	static void BuildVisual(AWS2PlayerPawn& Pawn) { Pawn.BuildVisual(); }
};

namespace
{
	bool RunProgressHasNetProperty(const UClass* Class, const TCHAR* Name)
	{
		const FProperty* Property = Class ? Class->FindPropertyByName(FName(Name)) : nullptr;
		return Property && Property->HasAnyPropertyFlags(CPF_Net);
	}

	void TestRunProgressReplicationContract(FAutomationTestBase& Test)
	{
		const TCHAR* Fields[] = { TEXT("WavesCleared"), TEXT("WaveTarget"), TEXT("RunBestWaveBefore"),
			TEXT("RunSummaryXpGain"), TEXT("RunSummaryMedal"), TEXT("bRunSummaryNewBest"),
			TEXT("bRunSummaryProfileApplied") };
		for (const TCHAR* Field : Fields)
		{
			Test.TestTrue(*FString::Printf(TEXT("game state replicates %s"), Field),
				RunProgressHasNetProperty(AWS2GameState::StaticClass(), Field));
		}
		AWS2GameState::StaticClass()->SetUpRuntimeReplicationData();
		TArray<FLifetimeProperty> RepProps;
		if (const AWS2GameState* StateDefaults = GetDefault<AWS2GameState>())
		{
			StateDefaults->GetLifetimeReplicatedProps(RepProps);
		}
		for (const TCHAR* Field : Fields)
		{
			const FProperty* ReplicatedField = AWS2GameState::StaticClass()->FindPropertyByName(FName(Field));
			const bool bRegistered = ReplicatedField != nullptr && RepProps.ContainsByPredicate(
				[ReplicatedField](const FLifetimeProperty& Prop)
				{
					return Prop.RepIndex == ReplicatedField->RepIndex;
				});
			Test.TestTrue(*FString::Printf(TEXT("game state lifetime props include %s"), Field), bRegistered);
		}
	}

	struct FRunProgressWorld
	{
		UWorld* World = nullptr;
		AWS2GameMode* Mode = nullptr;
		AWS2GameState* Net = nullptr;
		AWS2PlayerController* PC = nullptr;
		AWS2PlayerPawn* Pawn = nullptr;
		AWS2Arena* Arena = nullptr;
		AWS2Crowd* Crowd = nullptr;

		~FRunProgressWorld()
		{
			if (World)
			{
				World->DestroyWorld(false);
			}
		}
	};

	bool SetupRunProgressWorld(FRunProgressWorld& Out, const FString& ArenaId)
	{
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		if (!Db.EnsureLoaded())
		{
			return false;
		}
		Out.World = UWorld::CreateWorld(EWorldType::Game, false);
		if (!Out.World)
		{
			return false;
		}
		UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
		Out.World->SetGameInstance(GameInstance);
		Out.World->GetWorldSettings()->DefaultGameMode = AWS2GameMode::StaticClass();
		Out.World->SetGameMode(FURL());
		Out.Mode = Out.World->GetAuthGameMode<AWS2GameMode>();
		Out.Net = Out.World->SpawnActor<AWS2GameState>();
		Out.PC = Out.World->SpawnActor<AWS2PlayerController>();
		AWS2PlayerState* PlayerState = Out.World->SpawnActor<AWS2PlayerState>();
		Out.Pawn = Out.World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator);
		Out.Arena = Out.World->SpawnActor<AWS2Arena>();
		Out.Crowd = Out.World->SpawnActor<AWS2Crowd>();
		const WS2::FArenaDef* Def = Db.FindArena(ArenaId);
		if (!Out.Mode || !Out.Net || !Out.PC || !PlayerState || !Out.Pawn || !Out.Arena || !Out.Crowd || !Def)
		{
			return false;
		}
		PlayerState->Slot = 0;
		Out.PC->SetPlayerState(PlayerState);
		Out.World->SetGameState(Out.Net);
		Out.Arena->Configure(*Def);
		Out.Arena->Blocks.Reset();
		Out.Crowd->Init(Out.Arena, Out.Pawn, Out.Mode);
		FWS2RunProgressTestAccess::DisableAutoFire(*Out.Pawn);
		Out.PC->Possess(Out.Pawn);
		Out.Pawn->HeroId = TEXT("leonidas");
		Out.Pawn->SelectedHeroId = TEXT("leonidas");
		Out.Pawn->ApplyHeroStats(TEXT("leonidas"));
		FWS2RunProgressTestAccess::BuildVisual(*Out.Pawn);
		FWS2RunProgressTestAccess::PrepareMode(*Out.Mode, Out.Net, Out.Crowd, Out.Arena, Out.Pawn, Out.PC);
		FWS2RunProgressTestAccess::SetArenaId(*Out.Mode, Def->Id, Def->Name);
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FW2RunProgressModelTest, "WS2.Progress.ModelAndReplication",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FW2RunProgressModelTest::RunTest(const FString&)
{
	using namespace WS2RunProgress;
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loads"), Db.EnsureLoaded()))
	{
		return false;
	}

	TestEqual(TEXT("standard target is 20 waves"), DefaultWaveTarget(EWS2RunMode::Standard), 20);
	TestEqual(TEXT("daily target is 20 waves"), DefaultWaveTarget(EWS2RunMode::Daily), 20);
	TestEqual(TEXT("endless target is the 999 ceiling"), DefaultWaveTarget(EWS2RunMode::Endless), 999);
	TestEqual(TEXT("first boss milestone is wave 5"), NextBossWave(0, 20, EWS2RunMode::Standard), 5);
	TestEqual(TEXT("boss milestone after wave 4 is wave 5"), NextBossWave(4, 20, EWS2RunMode::Standard), 5);
	TestEqual(TEXT("boss milestone after wave 5 is wave 10"), NextBossWave(5, 20, EWS2RunMode::Standard), 10);
	TestEqual(TEXT("boss milestone after wave 19 is wave 20"), NextBossWave(19, 20, EWS2RunMode::Standard), 20);
	TestEqual(TEXT("completed run has no next boss"), NextBossWave(20, 20, EWS2RunMode::Standard), 0);
	TestEqual(TEXT("short slice still points at wave 5"), NextBossWave(2, 5, EWS2RunMode::Standard), 5);
	TestEqual(TEXT("endless boss milestones repeat every five waves"), NextBossWave(5, 999, EWS2RunMode::Endless), 10);
	TestEqual(TEXT("endless boss after wave 12 is wave 15"), NextBossWave(12, 999, EWS2RunMode::Endless), 15);
	TestTrue(TEXT("standard fraction is cleared waves over target"),
		FMath::IsNearlyEqual(ProgressFraction(7, 20, EWS2RunMode::Standard, EWS2RunOutcome::InProgress), 0.35f));
	TestTrue(TEXT("victory fills the progress bar"),
		FMath::IsNearlyEqual(ProgressFraction(7, 20, EWS2RunMode::Standard, EWS2RunOutcome::Victory), 1.f));
	TestTrue(TEXT("endless fraction rises monotonically toward the next boss"),
		ProgressFraction(0, 999, EWS2RunMode::Endless, EWS2RunOutcome::InProgress) == 0.f
		&& ProgressFraction(5, 999, EWS2RunMode::Endless, EWS2RunOutcome::InProgress)
			> ProgressFraction(4, 999, EWS2RunMode::Endless, EWS2RunOutcome::InProgress)
		&& FMath::IsNearlyEqual(ProgressFraction(7, 999, EWS2RunMode::Endless, EWS2RunOutcome::InProgress), 7.f / 12.f)
		&& ProgressFraction(6, 999, EWS2RunMode::Endless, EWS2RunOutcome::InProgress)
			> ProgressFraction(5, 999, EWS2RunMode::Endless, EWS2RunOutcome::InProgress));

	TestEqual(TEXT("desktop track line names waves and next boss"),
		BuildTrackLine(7, 20, EWS2RunMode::Standard, EWS2RunOutcome::InProgress, false),
		FString(TEXT("WELLEN 7/20 · Nächster Boss: Welle 10")));
	TestEqual(TEXT("compact track line fits the mobile card"),
		BuildTrackLine(7, 20, EWS2RunMode::Standard, EWS2RunOutcome::InProgress, true),
		FString(TEXT("7/20 · Boss 10")));
	TestEqual(TEXT("finished track line closes the arena"),
		BuildTrackLine(20, 20, EWS2RunMode::Standard, EWS2RunOutcome::Victory, false),
		FString(TEXT("WELLEN 20/20 · Arena abgeschlossen")));
	TestEqual(TEXT("last wave announces the arena finish"),
		BuildTrackLine(19, 20, EWS2RunMode::Standard, EWS2RunOutcome::InProgress, false),
		FString(TEXT("WELLEN 19/20 · Letzte Welle: Arena-Abschluss")));
	TestEqual(TEXT("daily track line uses the daily prefix"),
		BuildTrackLine(5, 20, EWS2RunMode::Daily, EWS2RunOutcome::InProgress, false),
		FString(TEXT("TAGESLAUF 5/20 · Nächster Boss: Welle 10")));
	TestEqual(TEXT("endless track line names the next boss"),
		BuildTrackLine(7, 999, EWS2RunMode::Endless, EWS2RunOutcome::InProgress, false),
		FString(TEXT("ENDLOS · 7 Wellen · Nächster Boss: Welle 10")));
	TestEqual(TEXT("compact endless line names the next boss"),
		BuildTrackLine(7, 999, EWS2RunMode::Endless, EWS2RunOutcome::InProgress, true),
		FString(TEXT("Endlos 7 · Boss 10")));

	// Completion line formatting.
	{
		FCompletionInput Input;
		Input.RunMode = EWS2RunMode::Standard;
		Input.WavesCleared = 20;
		Input.WaveTarget = 20;
		Input.bProfileApplied = false;
		TestEqual(TEXT("unapplied completion shows the wave track only"),
			BuildCompletionLine(Input), FString(TEXT("Fortschritt · 20/20 Wellen")));
	}
	{
		FCompletionInput Input;
		Input.RunMode = EWS2RunMode::Standard;
		Input.WavesCleared = 20;
		Input.WaveTarget = 20;
		Input.ProfileLevelBefore = 3;
		Input.ProfileLevelAfter = 11;
		Input.MasteryXpGain = 220;
		Input.bNewBest = true;
		Input.bProfileApplied = true;
		Input.UnlockedArenas = TEXT("WARMER DAMM");
		Input.Medal = 1;
		TestEqual(TEXT("applied completion connects waves, level, xp, record, unlock and medal"),
			BuildCompletionLine(Input),
			FString(TEXT("Fortschritt · 20/20 Wellen · Profil-Level 3 auf 11 · +220 Meisterschaft · Neue Bestwelle · Neu freigeschaltet: WARMER DAMM · Arena-Medaille: Bronze")));
	}
	{
		FCompletionInput Input;
		Input.RunMode = EWS2RunMode::Standard;
		Input.WavesCleared = 7;
		Input.WaveTarget = 20;
		Input.ProfileLevelBefore = 6;
		Input.ProfileLevelAfter = 6;
		Input.MasteryXpGain = 40;
		Input.bProfileApplied = true;
		TestEqual(TEXT("unchanged level is not repeated on defeat"),
			BuildCompletionLine(Input), FString(TEXT("Fortschritt · 7/20 Wellen · +40 Meisterschaft")));
	}
	{
		FCompletionInput Input;
		Input.RunMode = EWS2RunMode::Daily;
		Input.WavesCleared = 5;
		Input.WaveTarget = 20;
		Input.bProfileApplied = true;
		Input.bNewBest = true;
		Input.MasteryXpGain = 12;
		TestTrue(TEXT("daily best uses the daily wording"),
			BuildCompletionLine(Input).Contains(TEXT("Neuer Tagesrekord")));
	}

	// Replication contract.
	TestRunProgressReplicationContract(*this);
	FWS2RunState DefaultState;
	TestTrue(TEXT("run state starts without progress summary"),
		DefaultState.WavesCleared == 0 && DefaultState.WaveTarget == 0
		&& !DefaultState.bRunSummaryProfileApplied && !DefaultState.bRunSummaryNewBest);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FW2RunProgressRuntimeTest, "WS2.Progress.RuntimeFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FW2RunProgressRuntimeTest::RunTest(const FString&)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loads"), Db.EnsureLoaded()))
	{
		return false;
	}
	auto ExpectedUnlocked = [&Db](int32 BeforeWave, int32 AfterWave)
	{
		TArray<const WS2::FArenaDef*> Before;
		TArray<const WS2::FArenaDef*> After;
		WS2ArenaProgression::CollectUnlockedArenas(Db, BeforeWave, Before);
		WS2ArenaProgression::CollectUnlockedArenas(Db, AfterWave, After);
		FString Names;
		for (const WS2::FArenaDef* Arena : After)
		{
			if (Arena && !Before.ContainsByPredicate([Arena](const WS2::FArenaDef* Old)
			{
				return Old && Old->Id == Arena->Id;
			}))
			{
				if (!Names.IsEmpty())
				{
					Names += TEXT(", ");
				}
				Names += Arena->Name;
			}
		}
		return Names;
	};

	// --- Full run through StartRun, boss milestones and the final wave clear.
	{
		FRunProgressWorld Fixture;
		if (!TestTrue(TEXT("run progress world starts"), SetupRunProgressWorld(Fixture, TEXT("warmerdamm"))))
		{
			return false;
		}
		UWS2SaveGame* FakeProfile = NewObject<UWS2SaveGame>(Fixture.Mode);
		FakeProfile->BestWave = 4;
		FakeProfile->BestKills = 120;
		FakeProfile->Runs = 3;
		FakeProfile->TotalKills = 500;
		FWS2RunProgressTestAccess::SetProfile(*Fixture.Mode, FakeProfile);
		FWS2RunProgressTestAccess::SetSkipProfileStorage(*Fixture.Mode, true);

		Fixture.Mode->StartRun();
		if (!TestTrue(TEXT("run starts"), Fixture.Mode->IsRunStarted()))
		{
			return false;
		}
		const FWS2RunState& Started = Fixture.Mode->GetState();
		TestEqual(TEXT("start clears the wave count"), Started.WavesCleared, 0);
		TestEqual(TEXT("start sets the full wave target"), Started.WaveTarget, 20);
		TestTrue(TEXT("start clears the completion summary"),
			!Started.bRunSummaryProfileApplied && !Started.bRunSummaryNewBest
			&& Started.RunSummaryXpGain == 0 && Started.RunSummaryMedal == 0);
		FWS2RunProgressTestAccess::UpdateNetState(*Fixture.Mode);
		TestEqual(TEXT("net state carries cleared waves"), Fixture.Net->WavesCleared, 0);
		TestEqual(TEXT("net state carries the wave target"), Fixture.Net->WaveTarget, 20);
		FWS2RunState Hud;
		Fixture.Net->BuildHudState(0, Hud);
		TestEqual(TEXT("HUD state carries cleared waves"), Hud.WavesCleared, 0);
		TestEqual(TEXT("HUD state carries the wave target"), Hud.WaveTarget, 20);
		TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>(Hud);
		TSharedRef<SWS2Hud> DesktopHud = SNew(SWS2Hud).State(Model).MobileLayout(false);
		TestEqual(TEXT("wave card starts at 0/20 with the first boss ahead"),
			DesktopHud->GetRunProgressTextForTest(), FString(TEXT("WELLEN 0/20 · Nächster Boss: Welle 5")));
		TestTrue(TEXT("wave card progress starts empty"),
			FMath::IsNearlyZero(DesktopHud->GetRunProgressFractionForTest()));
		TestTrue(TEXT("no result progress before the run ends"),
			DesktopHud->GetResultProgressTextForTest().IsEmpty() && DesktopHud->GetResultSummaryTextForTest().IsEmpty());
		TSharedRef<SWS2Hud> MobileHud = SNew(SWS2Hud).State(Model).MobileLayout(true);
		TestEqual(TEXT("mobile wave card uses the compact track line"),
			MobileHud->GetRunProgressTextForTest(), FString(TEXT("0/20 · Boss 5")));

		// Real boss wave 5 clear: progress advances, shop/result stay closed.
		Fixture.Mode->OnWaveStarted(5, 30.f);
		Fixture.Mode->OnWaveCleared(true);
		TestEqual(TEXT("boss clear records five cleared waves"), Fixture.Mode->GetState().WavesCleared, 5);
		TestTrue(TEXT("boss clear keeps the run in progress"),
			Fixture.Mode->GetState().Outcome == EWS2RunOutcome::InProgress);
		FWS2RunProgressTestAccess::UpdateNetState(*Fixture.Mode);
		Fixture.Net->BuildHudState(0, Hud);
		*Model = Hud;
		TestEqual(TEXT("wave card shows 5/20 and the next boss"),
			DesktopHud->GetRunProgressTextForTest(), FString(TEXT("WELLEN 5/20 · Nächster Boss: Welle 10")));
		TestTrue(TEXT("wave card progress reaches one quarter"),
			FMath::IsNearlyEqual(DesktopHud->GetRunProgressFractionForTest(), 0.25f));
		TestEqual(TEXT("mobile wave card shows 5/20 and boss 10"),
			MobileHud->GetRunProgressTextForTest(), FString(TEXT("5/20 · Boss 10")));

		// Boss wave 10 clear; repeating the same clear must not advance twice.
		Fixture.Mode->OnWaveStarted(10, 30.f);
		Fixture.Mode->OnWaveCleared(true);
		Fixture.Mode->OnWaveCleared(true);
		TestEqual(TEXT("boss clear records ten cleared waves once"), Fixture.Mode->GetState().WavesCleared, 10);
		FWS2RunProgressTestAccess::UpdateNetState(*Fixture.Mode);
		Fixture.Net->BuildHudState(0, Hud);
		*Model = Hud;
		TestEqual(TEXT("wave card shows 10/20 and the next boss"),
			DesktopHud->GetRunProgressTextForTest(), FString(TEXT("WELLEN 10/20 · Nächster Boss: Welle 15")));
		TestTrue(TEXT("wave card progress reaches one half"),
			FMath::IsNearlyEqual(DesktopHud->GetRunProgressFractionForTest(), 0.5f));

		// Final boss wave 20: cleared count reaches the goal, boss delay completes the run.
		UWS2WaveDirector* Director = Fixture.Mode->GetDirector();
		if (!TestNotNull(TEXT("wave director exists"), Director))
		{
			return false;
		}
		Director->StartWave(20);
		Fixture.Mode->OnWaveCleared(true);
		TestEqual(TEXT("final boss clear records twenty cleared waves"), Fixture.Mode->GetState().WavesCleared, 20);
		FWS2RunProgressTestAccess::UpdateNetState(*Fixture.Mode);
		Fixture.Net->BuildHudState(0, Hud);
		*Model = Hud;
		TestEqual(TEXT("wave card closes the arena at 20/20"),
			DesktopHud->GetRunProgressTextForTest(), FString(TEXT("WELLEN 20/20 · Arena abgeschlossen")));
		TestTrue(TEXT("wave card fills at 20/20"),
			FMath::IsNearlyEqual(DesktopHud->GetRunProgressFractionForTest(), 1.f));

		// Real FinishRun -> CommitProfile updates the fake profile in memory; only
		// the disk/backup write is skipped by the automation seam.
		FWS2RunProgressTestAccess::SetKills(*Fixture.Mode, 120);
		FWS2RunProgressTestAccess::CompleteBossClear(*Fixture.Mode);
		const FWS2RunState& Finished = Fixture.Mode->GetState();
		TestTrue(TEXT("final wave clear finishes with victory"), Finished.Outcome == EWS2RunOutcome::Victory);
		TestEqual(TEXT("finished run keeps twenty cleared waves"), Finished.WavesCleared, 20);
		TestTrue(TEXT("victory records the applied profile summary"), Finished.bRunSummaryProfileApplied);
		TestEqual(TEXT("victory records the best wave before the run"), Finished.RunBestWaveBefore, 4);
		TestTrue(TEXT("victory records a new best"), Finished.bRunSummaryNewBest);
		TestEqual(TEXT("victory records the earned bronze medal"), Finished.RunSummaryMedal, 1);
		TestEqual(TEXT("victory records kill and victory mastery"),
			Finished.RunSummaryXpGain, Finished.Kills + 100);
		const FWS2RunReportData& VictoryReport = Fixture.Mode->GetRunReport();
		TestTrue(TEXT("victory builds a run report"), Fixture.Mode->HasRunReport()
			&& VictoryReport.Outcome == EWS2RunOutcome::Victory && VictoryReport.RunMode == EWS2RunMode::Standard);
		TestEqual(TEXT("report carries arena, hero, wave and kills"),
			VictoryReport.ArenaId, FString(TEXT("warmerdamm")));
		TestEqual(TEXT("report carries wave goal"), VictoryReport.WaveTarget, 20);
		TestEqual(TEXT("report carries kills"), VictoryReport.Kills, Finished.Kills);
		TestTrue(TEXT("report carries profile growth"), VictoryReport.bProfileApplied
			&& VictoryReport.bNewBest && VictoryReport.MasteryXpGain == Finished.RunSummaryXpGain
			&& VictoryReport.Medal == Finished.RunSummaryMedal);
		TestTrue(TEXT("report carries the material balance"),
			VictoryReport.MaterialsStart == 46 && VictoryReport.MaterialsEnd == Finished.Materials);
		TestTrue(TEXT("state carries the compact report summary"),
			Finished.bRunReportAvailable && !Finished.RunReportSummary.IsEmpty()
			&& Finished.RunReportSummary.Contains(TEXT("Bericht · Sieg · Standard"))
			&& Finished.RunReportSummary.Contains(TEXT("Welle 20/20")));
		{
			TSharedPtr<FWS2RunState> ReportModel = MakeShared<FWS2RunState>(Finished);
			TSharedRef<SWS2Hud> ReportHud = SNew(SWS2Hud).State(ReportModel).MobileLayout(false);
			TestEqual(TEXT("result panel shows the compact report summary"),
				ReportHud->GetResultReportSummaryTextForTest(), Finished.RunReportSummary);
			TestTrue(TEXT("result panel summary wraps inside the result width"),
				!ReportHud->GetResultReportSummaryDisplayTextForTest().IsEmpty()
				&& ReportHud->GetResultReportSummaryDisplayHeightForTest() > 0.f);
			TestEqual(TEXT("result panel names the save/copy action"),
				ReportHud->GetResultReportActionLabelForTest(), FString(TEXT("Bericht speichern/kopieren")));
		}
		FWS2RunProgressTestAccess::UpdateNetState(*Fixture.Mode);
		TestTrue(TEXT("net state carries the finished outcome"), Fixture.Net->Outcome == EWS2RunOutcome::Victory);
		TestEqual(TEXT("net state carries 20 cleared waves"), Fixture.Net->WavesCleared, 20);
		TestEqual(TEXT("net state carries the completion xp"), Fixture.Net->RunSummaryXpGain, Finished.Kills + 100);
		TestEqual(TEXT("net state carries the completion medal"), Fixture.Net->RunSummaryMedal, 1);
		TestTrue(TEXT("net state carries the new best flag"), Fixture.Net->bRunSummaryNewBest);
		TestTrue(TEXT("net state carries the applied summary flag"), Fixture.Net->bRunSummaryProfileApplied);
		Fixture.Net->BuildHudState(0, Hud);
		*Model = Hud;
		TestEqual(TEXT("result progress closes the arena"),
			DesktopHud->GetResultProgressTextForTest(), FString(TEXT("WELLEN 20/20 · Arena abgeschlossen")));
		TestTrue(TEXT("result progress bar is full"),
			FMath::IsNearlyEqual(DesktopHud->GetRunProgressFractionForTest(), 1.f));
		TestEqual(TEXT("CommitProfile applies the run to the profile"),
			FakeProfile->Runs, 4);
		TestEqual(TEXT("CommitProfile adds the run kills to the profile"),
			FakeProfile->TotalKills, 500 + Finished.Kills);
		TestEqual(TEXT("CommitProfile updates the profile best wave"),
			FakeProfile->BestWave, 20);
		TestEqual(TEXT("CommitProfile updates the profile best kills"),
			FakeProfile->BestKills, Finished.Kills);
		TestEqual(TEXT("CommitProfile records the best arena"),
			FakeProfile->BestArena, FString(TEXT("warmerdamm")));
		TestTrue(TEXT("CommitProfile marks the arena cleared"), FakeProfile->bArenaCleared);
		TestEqual(TEXT("CommitProfile upgrades the arena medal to bronze"),
			FakeProfile->ArenaMedals.FindRef(TEXT("warmerdamm")), 1);
		TestEqual(TEXT("CommitProfile adds the mastery xp to the hero"),
			FakeProfile->HeroMasteryXp.FindRef(Finished.HeroName), Finished.Kills + 100);
		const FString ExpectedVictoryUnlocked = ExpectedUnlocked(4, 20);
		TestFalse(TEXT("best wave 20 unlocks new arenas"), ExpectedVictoryUnlocked.IsEmpty());
		TestEqual(TEXT("HUD state carries the level before the run"),
			Hud.ProfileLevelBefore, WS2ArenaProgression::ProfileLevel(4));
		TestEqual(TEXT("HUD state carries the level after the run"),
			Hud.ProfileLevel, WS2ArenaProgression::ProfileLevel(20));
		TestEqual(TEXT("HUD state lists the newly unlocked arenas"),
			Hud.RunUnlockedArenas, ExpectedVictoryUnlocked);
		const FString ExpectedVictorySummary = FString::Printf(
			TEXT("Fortschritt · 20/20 Wellen · Profil-Level %d auf %d · +%d Meisterschaft · Neue Bestwelle · Neu freigeschaltet: %s · Arena-Medaille: Bronze"),
			WS2ArenaProgression::ProfileLevel(4), WS2ArenaProgression::ProfileLevel(20),
			Finished.Kills + 100, *ExpectedVictoryUnlocked);
		TestEqual(TEXT("result summary links waves, level, mastery, record, unlock and medal"),
			DesktopHud->GetResultSummaryTextForTest(), ExpectedVictorySummary);
		TestEqual(TEXT("mobile result summary matches the desktop summary"),
			MobileHud->GetResultSummaryTextForTest(), ExpectedVictorySummary);
	}

	// --- Real defeat path through OnPlayerDown -> FinishRun keeps cleared waves.
	{
		FRunProgressWorld Fixture;
		if (!TestTrue(TEXT("defeat world starts"), SetupRunProgressWorld(Fixture, TEXT("warmerdamm"))))
		{
			return false;
		}
		UWS2SaveGame* FakeProfile = NewObject<UWS2SaveGame>(Fixture.Mode);
		FakeProfile->BestWave = 4;
		FakeProfile->BestKills = 120;
		FakeProfile->ArenaMedals.Add(TEXT("warmerdamm"), 1);
		FWS2RunProgressTestAccess::SetProfile(*Fixture.Mode, FakeProfile);
		FWS2RunProgressTestAccess::SetSkipProfileStorage(*Fixture.Mode, true);
		Fixture.Mode->StartRun();
		if (!TestTrue(TEXT("defeat run starts"), Fixture.Mode->IsRunStarted()))
		{
			return false;
		}
		Fixture.Mode->OnWaveStarted(5, 30.f);
		Fixture.Mode->OnWaveCleared(true);
		TestEqual(TEXT("defeat run cleared the boss wave"), Fixture.Mode->GetState().WavesCleared, 5);
		FWS2RunProgressTestAccess::SetKills(*Fixture.Mode, 37);
		UWS2WaveDirector* Director = Fixture.Mode->GetDirector();
		if (!TestNotNull(TEXT("wave director exists"), Director))
		{
			return false;
		}
		Director->StartWave(8);
		Fixture.Pawn->bDown = true;
		Fixture.Mode->OnPlayerDown(Fixture.Pawn);
		const FWS2RunState& Finished = Fixture.Mode->GetState();
		TestTrue(TEXT("last standing player down finishes with defeat"), Finished.Outcome == EWS2RunOutcome::Defeat);
		TestEqual(TEXT("defeat keeps the cleared waves"), Finished.WavesCleared, 5);
		TestEqual(TEXT("defeat records the wave reached"), Finished.Wave, 8);
		TestTrue(TEXT("defeat records the applied profile summary"), Finished.bRunSummaryProfileApplied);
		TestTrue(TEXT("defeat on a higher wave sets a new best"), Finished.bRunSummaryNewBest);
		TestEqual(TEXT("defeat grants kill mastery"), Finished.RunSummaryXpGain, 37);
		TestEqual(TEXT("defeat never grants a clear medal"), Finished.RunSummaryMedal, 0);
		TestEqual(TEXT("CommitProfile records the defeat in the profile"), FakeProfile->Runs, 1);
		TestEqual(TEXT("CommitProfile counts the defeat kills"), FakeProfile->TotalKills, 37);
		TestEqual(TEXT("CommitProfile updates the best wave on defeat"), FakeProfile->BestWave, 8);
		TestEqual(TEXT("CommitProfile keeps the existing bronze medal on defeat"),
			FakeProfile->ArenaMedals.FindRef(TEXT("warmerdamm")), 1);
		TestEqual(TEXT("CommitProfile grants kill mastery on defeat"),
			FakeProfile->HeroMasteryXp.FindRef(Finished.HeroName), 37);
		FWS2RunProgressTestAccess::UpdateNetState(*Fixture.Mode);
		TestTrue(TEXT("net state carries the defeat outcome"), Fixture.Net->Outcome == EWS2RunOutcome::Defeat);
		TestEqual(TEXT("net state keeps five cleared waves on defeat"), Fixture.Net->WavesCleared, 5);
		TestEqual(TEXT("net state carries the defeat mastery"), Fixture.Net->RunSummaryXpGain, 37);
		TestTrue(TEXT("net state carries the defeat record flag"), Fixture.Net->bRunSummaryNewBest);
		FWS2RunState Hud;
		Fixture.Net->BuildHudState(0, Hud);
		TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>(Hud);
		TSharedRef<SWS2Hud> ResultHud = SNew(SWS2Hud).State(Model).MobileLayout(false);
		TestEqual(TEXT("defeat result shows the waves cleared before the loss"),
			ResultHud->GetResultProgressTextForTest(), FString(TEXT("WELLEN 5/20 · Nächster Boss: Welle 10")));
		TestTrue(TEXT("defeat result progress reaches one quarter"),
			FMath::IsNearlyEqual(ResultHud->GetRunProgressFractionForTest(), 0.25f));
		const FString ExpectedDefeatUnlocked = ExpectedUnlocked(4, 8);
		const FString ExpectedDefeatSummary = ExpectedDefeatUnlocked.IsEmpty()
			? FString::Printf(TEXT("Fortschritt · 5/20 Wellen · Profil-Level %d auf %d · +37 Meisterschaft · Neue Bestwelle"),
				WS2ArenaProgression::ProfileLevel(4), WS2ArenaProgression::ProfileLevel(8))
			: FString::Printf(TEXT("Fortschritt · 5/20 Wellen · Profil-Level %d auf %d · +37 Meisterschaft · Neue Bestwelle · Neu freigeschaltet: %s"),
				WS2ArenaProgression::ProfileLevel(4), WS2ArenaProgression::ProfileLevel(8), *ExpectedDefeatUnlocked);
		TestEqual(TEXT("defeat result summary shows level, mastery, record and unlocks"),
			ResultHud->GetResultSummaryTextForTest(), ExpectedDefeatSummary);
		const FWS2RunReportData& DefeatReport = Fixture.Mode->GetRunReport();
		TestTrue(TEXT("defeat builds a run report"), Fixture.Mode->HasRunReport()
			&& DefeatReport.Outcome == EWS2RunOutcome::Defeat && DefeatReport.Wave == 8);
		TestTrue(TEXT("defeat report carries cleared waves and fallback lists"),
			DefeatReport.WavesCleared == 5 && DefeatReport.Weapons.IsEmpty()
			&& DefeatReport.Purchases.IsEmpty() && DefeatReport.Fusions.IsEmpty());
		TestTrue(TEXT("defeat state carries the compact report summary"),
			Finished.bRunReportAvailable && Finished.RunReportSummary.Contains(TEXT("Bericht · Niederlage · Standard"))
			&& Finished.RunReportSummary.Contains(TEXT("Welle 8/20")));
		TSharedPtr<FWS2RunState> DefeatReportModel = MakeShared<FWS2RunState>(Finished);
		TSharedRef<SWS2Hud> DefeatReportHud = SNew(SWS2Hud).State(DefeatReportModel).MobileLayout(true);
		TestEqual(TEXT("mobile result panel shows the compact report summary"),
			DefeatReportHud->GetResultReportSummaryTextForTest(), Finished.RunReportSummary);
	}
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FW2RunProgressRestartTest, "WS2.Progress.RestartFinishedRun",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FW2RunProgressRestartTest::RunTest(const FString&)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loads"), Db.EnsureLoaded()))
	{
		return false;
	}
	FRunProgressWorld Fixture;
	if (!TestTrue(TEXT("restart world starts"), SetupRunProgressWorld(Fixture, TEXT("warmerdamm"))))
	{
		return false;
	}
	UWS2SaveGame* FakeProfile = NewObject<UWS2SaveGame>(Fixture.Mode);
	FakeProfile->BestWave = 4;
	FakeProfile->BestKills = 120;
	FWS2RunProgressTestAccess::SetProfile(*Fixture.Mode, FakeProfile);
	FWS2RunProgressTestAccess::SetSkipProfileStorage(*Fixture.Mode, true);
	Fixture.Mode->StartRun();
	if (!TestTrue(TEXT("restart source run starts"), Fixture.Mode->IsRunStarted()))
	{
		return false;
	}
	// Finish with a real victory so every progress and summary field, including
	// the earned medal, is nonzero before RestartFinishedRun resets them.
	FWS2RunProgressTestAccess::SetKills(*Fixture.Mode, 120);
	UWS2WaveDirector* Director = Fixture.Mode->GetDirector();
	if (!TestNotNull(TEXT("wave director exists"), Director))
	{
		return false;
	}
	Director->StartWave(20);
	Fixture.Mode->OnWaveCleared(true);
	FWS2RunProgressTestAccess::CompleteBossClear(*Fixture.Mode);
	const FWS2RunState& Finished = Fixture.Mode->GetState();
	if (!TestTrue(TEXT("restart source run is finished with victory"),
		Finished.Outcome == EWS2RunOutcome::Victory))
	{
		return false;
	}
	TestEqual(TEXT("finished run kept cleared waves"), Finished.WavesCleared, 20);
	TestEqual(TEXT("finished run kept the wave target"), Finished.WaveTarget, 20);
	TestEqual(TEXT("finished run kept the best wave before"), Finished.RunBestWaveBefore, 4);
	TestEqual(TEXT("finished run kept the mastery xp"), Finished.RunSummaryXpGain, 220);
	TestEqual(TEXT("finished run kept the earned medal"), Finished.RunSummaryMedal, 1);
	TestTrue(TEXT("finished run kept the new best flag"), Finished.bRunSummaryNewBest);
	TestTrue(TEXT("finished run kept the applied summary flag"), Finished.bRunSummaryProfileApplied);
	TestTrue(TEXT("finished run has a report summary and data"),
		Fixture.Mode->HasRunReport() && Finished.bRunReportAvailable
		&& Finished.RunReportSummary.Contains(TEXT("Bericht · Sieg · Standard"))
		&& Fixture.Mode->GetRunReport().Outcome == EWS2RunOutcome::Victory);
	FWS2RunProgressTestAccess::UpdateNetState(*Fixture.Mode);
	TestEqual(TEXT("finished net state has twenty cleared waves"), Fixture.Net->WavesCleared, 20);
	TestEqual(TEXT("finished net state has the mastery xp"), Fixture.Net->RunSummaryXpGain, 220);
	TestEqual(TEXT("finished net state has the medal"), Fixture.Net->RunSummaryMedal, 1);
	TestTrue(TEXT("finished net state has the applied summary flag"), Fixture.Net->bRunSummaryProfileApplied);

	FWS2RunProgressTestAccess::SuppressVictoryReportWrite(*Fixture.Mode);
	Fixture.Mode->RestartFinishedRun();
	const FWS2RunState& Restarted = Fixture.Mode->GetState();
	TestTrue(TEXT("restart starts a fresh run"), Fixture.Mode->IsRunStarted());
	TestTrue(TEXT("restart clears the finished outcome"), Restarted.Outcome == EWS2RunOutcome::InProgress);
	TestEqual(TEXT("restart clears the cleared wave count"), Restarted.WavesCleared, 0);
	TestEqual(TEXT("restart reinitializes the wave target"), Restarted.WaveTarget, 20);
	TestEqual(TEXT("restart keeps the arena rule line"), Restarted.ArenaRuleLine,
		WS2ArenaRules::BuildRuleLine(TEXT("warmerdamm")));
	TestTrue(TEXT("restart keeps the arena rule name"), Restarted.ArenaRuleLine.Contains(TEXT("Abendgold")));
	TestEqual(TEXT("restart keeps the arena start-material bonus"), Restarted.Materials,
		FWS2RunProgressTestAccess::StartingMaterials(*Fixture.Mode) + 12);
	TestEqual(TEXT("restart keeps the arena free rerolls"), Restarted.FreeRerolls, 0);
	TestEqual(TEXT("restart starts at wave one"), Restarted.Wave, 1);
	TestEqual(TEXT("restart keeps the director aligned at wave one"), Director->GetWave(), 1);
	TestEqual(TEXT("restart clears the best wave before"), Restarted.RunBestWaveBefore, 0);
	TestEqual(TEXT("restart clears the summary xp"), Restarted.RunSummaryXpGain, 0);
	TestEqual(TEXT("restart clears the summary medal"), Restarted.RunSummaryMedal, 0);
	TestFalse(TEXT("restart clears the new best flag"), Restarted.bRunSummaryNewBest);
	TestFalse(TEXT("restart clears the applied summary flag"), Restarted.bRunSummaryProfileApplied);
	TestTrue(TEXT("restart clears the unlocked arenas"), Restarted.RunUnlockedArenas.IsEmpty());
	TestTrue(TEXT("restart clears the report summary and availability"),
		Restarted.RunReportSummary.IsEmpty() && !Restarted.bRunReportAvailable
		&& !Fixture.Mode->HasRunReport());
	TestTrue(TEXT("restart resets the in-memory report data"),
		Fixture.Mode->GetRunReport().Outcome == EWS2RunOutcome::InProgress
		&& Fixture.Mode->GetRunReport().Wave == 0);
	TestEqual(TEXT("restart respawns exactly one player pawn"), Fixture.Mode->GetPlayerPawns().Num(), 1);
	AWS2PlayerPawn* RestartedPawn = Fixture.Mode->GetPlayerPawn();
	TestTrue(TEXT("restart respawns a valid possessed pawn"),
		IsValid(RestartedPawn) && RestartedPawn->GetController() == Fixture.PC);
	TestEqual(TEXT("restart keeps the profile best wave untouched"), FakeProfile->BestWave, 20);

	TestTrue(TEXT("restarted net state is in progress"), Fixture.Net->Outcome == EWS2RunOutcome::InProgress);
	TestTrue(TEXT("restarted net state reports a running run"), Fixture.Net->bRunStarted);
	TestEqual(TEXT("restarted net state clears the cleared wave count"), Fixture.Net->WavesCleared, 0);
	TestEqual(TEXT("restarted net state carries the wave target"), Fixture.Net->WaveTarget, 20);
	TestEqual(TEXT("restarted net state clears the best wave before"), Fixture.Net->RunBestWaveBefore, 0);
	TestEqual(TEXT("restarted net state clears the summary xp"), Fixture.Net->RunSummaryXpGain, 0);
	TestEqual(TEXT("restarted net state clears the summary medal"), Fixture.Net->RunSummaryMedal, 0);
	TestFalse(TEXT("restarted net state clears the new best flag"), Fixture.Net->bRunSummaryNewBest);
	TestFalse(TEXT("restarted net state clears the applied summary flag"), Fixture.Net->bRunSummaryProfileApplied);

	FWS2RunState Hud;
	Fixture.Net->BuildHudState(0, Hud);
	TestEqual(TEXT("restarted HUD state carries zero cleared waves"), Hud.WavesCleared, 0);
	TestEqual(TEXT("restarted HUD state carries the wave target"), Hud.WaveTarget, 20);
	TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>(Hud);
	TSharedRef<SWS2Hud> DesktopHud = SNew(SWS2Hud).State(Model).MobileLayout(false);
	TestEqual(TEXT("restarted wave card starts at 0/20"), DesktopHud->GetRunProgressTextForTest(),
		FString(TEXT("WELLEN 0/20 · Nächster Boss: Welle 5")));
	TestTrue(TEXT("restarted wave card progress is empty"),
		FMath::IsNearlyZero(DesktopHud->GetRunProgressFractionForTest()));
	TestTrue(TEXT("restarted HUD has no result text"),
		DesktopHud->GetResultProgressTextForTest().IsEmpty()
		&& DesktopHud->GetResultSummaryTextForTest().IsEmpty());
	TestRunProgressReplicationContract(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FW2RunProgressSoloResumeTest, "WS2.Progress.SoloResume",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FW2RunProgressSoloResumeTest::RunTest(const FString&)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loads"), Db.EnsureLoaded()))
	{
		return false;
	}
	// Normal Solo resume: NextWave 8 resumes after wave 7 with the full target.
	{
		FRunProgressWorld Fixture;
		if (!TestTrue(TEXT("solo resume world starts"), SetupRunProgressWorld(Fixture, TEXT("warmerdamm"))))
		{
			return false;
		}
		UWS2SaveGame* FakeProfile = NewObject<UWS2SaveGame>(Fixture.Mode);
		FWS2RunProgressTestAccess::SetProfile(*Fixture.Mode, FakeProfile);
		FWS2RunProgressTestAccess::SetSkipProfileStorage(*Fixture.Mode, true);
		UWS2SoloCheckpoint* Save = FWS2RunProgressTestAccess::QueueSoloCheckpoint(
			*Fixture.Mode, *Fixture.Arena, *Fixture.Pawn, 8);
		if (!TestTrue(TEXT("normal solo checkpoint is valid for the current data"),
			Save && Save->IsValidForCurrentData()))
		{
			return false;
		}
		Fixture.Mode->StartRun();
		if (!TestTrue(TEXT("solo resume run starts"), Fixture.Mode->IsRunStarted()))
		{
			return false;
		}
		const FWS2RunState& Resumed = Fixture.Mode->GetState();
		UWS2WaveDirector* Director = Fixture.Mode->GetDirector();
		TestTrue(TEXT("resume keeps the run in progress"), Resumed.Outcome == EWS2RunOutcome::InProgress);
		TestEqual(TEXT("resume sets cleared waves to next wave minus one"), Resumed.WavesCleared, 7);
		TestEqual(TEXT("resume sets the state wave to next wave minus one"), Resumed.Wave, 7);
		TestEqual(TEXT("resume keeps the wave director aligned"), Director ? Director->GetWave() : -1, 7);
		TestEqual(TEXT("resume initializes the full wave target"), Resumed.WaveTarget, 20);
		TestEqual(TEXT("resume restores materials"), Resumed.Materials, Save->Materials);
		TestEqual(TEXT("resume restores kills"), Resumed.Kills, Save->Kills);
		TestEqual(TEXT("resume restores the hero level"), Resumed.Level, Save->Level);
		TestTrue(TEXT("resume clears the completion summary"),
			!Resumed.bRunSummaryProfileApplied && !Resumed.bRunSummaryNewBest
			&& Resumed.RunSummaryXpGain == 0 && Resumed.RunSummaryMedal == 0
			&& Resumed.RunBestWaveBefore == 0);
		TestTrue(TEXT("resume consumes the pending checkpoint"),
			FWS2RunProgressTestAccess::GetPendingSoloCheckpoint(*Fixture.Mode) == nullptr);
		TestEqual(TEXT("resume net state carries cleared waves"), Fixture.Net->WavesCleared, 7);
		TestEqual(TEXT("resume net state carries the wave target"), Fixture.Net->WaveTarget, 20);
		TestEqual(TEXT("resume net state carries the resumed wave"), Fixture.Net->Wave, 7);
		TestTrue(TEXT("resume net state stays in progress"), Fixture.Net->Outcome == EWS2RunOutcome::InProgress);
		FWS2RunState Hud;
		Fixture.Net->BuildHudState(0, Hud);
		TestEqual(TEXT("resume HUD state carries cleared waves"), Hud.WavesCleared, 7);
		TestEqual(TEXT("resume HUD state carries the wave target"), Hud.WaveTarget, 20);
		TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>(Hud);
		TSharedRef<SWS2Hud> DesktopHud = SNew(SWS2Hud).State(Model).MobileLayout(false);
		TestEqual(TEXT("resume wave card shows 7/20 and the next boss"),
			DesktopHud->GetRunProgressTextForTest(), FString(TEXT("WELLEN 7/20 · Nächster Boss: Welle 10")));
		TestTrue(TEXT("resume progress bar reaches 35 percent"),
			FMath::IsNearlyEqual(DesktopHud->GetRunProgressFractionForTest(), 0.35f));
		TestTrue(TEXT("resume HUD has no result text"),
			DesktopHud->GetResultProgressTextForTest().IsEmpty()
			&& DesktopHud->GetResultSummaryTextForTest().IsEmpty());
		TSharedRef<SWS2Hud> MobileHud = SNew(SWS2Hud).State(Model).MobileLayout(true);
		TestEqual(TEXT("resume mobile wave card uses the compact track line"),
			MobileHud->GetRunProgressTextForTest(), FString(TEXT("7/20 · Boss 10")));
	}

	// Edge case NextWave 1: the cleared count clamps to zero, not -1.
	{
		FRunProgressWorld Fixture;
		if (!TestTrue(TEXT("edge solo resume world starts"), SetupRunProgressWorld(Fixture, TEXT("warmerdamm"))))
		{
			return false;
		}
		UWS2SaveGame* FakeProfile = NewObject<UWS2SaveGame>(Fixture.Mode);
		FWS2RunProgressTestAccess::SetProfile(*Fixture.Mode, FakeProfile);
		FWS2RunProgressTestAccess::SetSkipProfileStorage(*Fixture.Mode, true);
		UWS2SoloCheckpoint* EdgeSave = FWS2RunProgressTestAccess::QueueSoloCheckpoint(
			*Fixture.Mode, *Fixture.Arena, *Fixture.Pawn, 1, true);
		if (!TestTrue(TEXT("next wave 1 LAN continuation checkpoint is valid for the current data"),
			EdgeSave && EdgeSave->IsValidForCurrentData()))
		{
			return false;
		}
		Fixture.Mode->StartRun();
		if (!TestTrue(TEXT("edge solo resume run starts"), Fixture.Mode->IsRunStarted()))
		{
			return false;
		}
		const FWS2RunState& Resumed = Fixture.Mode->GetState();
		UWS2WaveDirector* Director = Fixture.Mode->GetDirector();
		TestEqual(TEXT("next wave 1 clamps cleared waves to zero"), Resumed.WavesCleared, 0);
		TestEqual(TEXT("next wave 1 keeps the state wave at zero"), Resumed.Wave, 0);
		TestEqual(TEXT("next wave 1 keeps the wave director at zero"), Director ? Director->GetWave() : -1, 0);
		TestEqual(TEXT("next wave 1 initializes the full wave target"), Resumed.WaveTarget, 20);
		TestTrue(TEXT("next wave 1 leaves the completion summary clear"),
			!Resumed.bRunSummaryProfileApplied && !Resumed.bRunSummaryNewBest
			&& Resumed.RunSummaryXpGain == 0 && Resumed.RunSummaryMedal == 0);
		TestEqual(TEXT("next wave 1 net state carries zero cleared waves"), Fixture.Net->WavesCleared, 0);
		TestEqual(TEXT("next wave 1 net state carries the wave target"), Fixture.Net->WaveTarget, 20);
		FWS2RunState Hud;
		Fixture.Net->BuildHudState(0, Hud);
		TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>(Hud);
		TSharedRef<SWS2Hud> DesktopHud = SNew(SWS2Hud).State(Model).MobileLayout(false);
		TestEqual(TEXT("next wave 1 wave card starts at 0/20"), DesktopHud->GetRunProgressTextForTest(),
			FString(TEXT("WELLEN 0/20 · Nächster Boss: Welle 5")));
		TestTrue(TEXT("next wave 1 progress bar starts empty"),
			FMath::IsNearlyZero(DesktopHud->GetRunProgressFractionForTest()));
		TSharedRef<SWS2Hud> MobileHud = SNew(SWS2Hud).State(Model).MobileLayout(true);
		TestEqual(TEXT("next wave 1 mobile wave card uses the compact line"),
			MobileHud->GetRunProgressTextForTest(), FString(TEXT("0/20 · Boss 5")));
	}
	return true;
}
#endif
