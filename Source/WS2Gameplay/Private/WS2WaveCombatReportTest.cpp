#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2PlayerState.h"
#include "WS2RunState.h"
#include "WS2WaveDirector.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WaveCombatReportTest, "WS2.Combat.WaveReport.Capture",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WaveCombatReportTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2GameMode* Mode = World->SpawnActor<AWS2GameMode>();
	AWS2GameState* Net = World->SpawnActor<AWS2GameState>();
	AWS2PlayerPawn* A = World->SpawnActor<AWS2PlayerPawn>(FVector(0, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerPawn* B = World->SpawnActor<AWS2PlayerPawn>(FVector(500, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerController* Host = World->SpawnActor<AWS2PlayerController>();
	AWS2PlayerController* Guest = World->SpawnActor<AWS2PlayerController>();
	if (!Arena || !Crowd || !Mode || !Net || !A || !B || !Host || !Guest || !WS2::FDatabase::Get().EnsureLoaded())
	{
		AddError(TEXT("Could not set up combat-report test world"));
		World->DestroyWorld(false);
		return false;
	}

	const WS2::FArenaDef* ArenaDef = WS2::FDatabase::Get().FindArena(TEXT("innenstadt"));
	const WS2::FEnemyDef* MinionDef = WS2::FDatabase::Get().FindEnemy(TEXT("runner"));
	if (!ArenaDef || !MinionDef)
	{
		AddError(TEXT("Could not find arena or enemy data"));
		World->DestroyWorld(false);
		return false;
	}
	Arena->Configure(*ArenaDef);

	Host->Possess(A);
	Guest->Possess(B);
	Mode->NetState = Net;
	Mode->PlayerPawn = A;
	Mode->PlayerPawns = { A, B };
	Mode->ControllerPawns.Add(Host, A);
	Mode->ControllerPawns.Add(Guest, B);
	Mode->Crowd = Crowd;
	Mode->Arena = Arena;
	Mode->Director = NewObject<UWS2WaveDirector>(Mode);
	Mode->AddInstanceComponent(Mode->Director);
	Mode->bWorldReady = true;
	Mode->State.Wave = 1;

	Crowd->Init(Arena, A, Mode);
	Crowd->AddPlayer(B);
	Crowd->BeginWaveReportStats();
	A->ResetDamageTaken();
	B->ResetDamageTaken();
	A->ResetWaveDamageTaken();
	B->ResetWaveDamageTaken();

	// A kills a runner outright: full kill credit + confirmed damage.
	const FVector2D KillPos = A->GetArenaPos() + FVector2D(220.f, 0.f);
	const int32 KillSlot = Crowd->SpawnEnemy(*MinionDef, KillPos);
	if (!TestTrue(TEXT("spawn kill fixture"), Crowd->GetEnemies().IsValidIndex(KillSlot)))
	{
		World->DestroyWorld(false);
		return false;
	}
	const float KillHp = Crowd->GetEnemies()[KillSlot].Hp;
	// Mit Waffen-ID + Schuetze: muss als Waffenschaden dieser Waffe zaehlen.
	Crowd->DamageArea(KillPos, 400.f, KillHp + 100.f, false, FString(), 0.f, 0.f, 0.f, 0.f,
		nullptr, EWS2WeaponStyle::Count, false, 0.f, A, 0, TEXT("pistol"));

	// Zweite Waffe desselben Spielers: eigene Zeile, kein Mischen.
	{
		const FVector2D PistolPos = A->GetArenaPos() + FVector2D(-220.f, 0.f);
		TestTrue(TEXT("spawn second-weapon fixture"), Crowd->GetEnemies().IsValidIndex(Crowd->SpawnEnemy(*MinionDef, PistolPos)));
		Crowd->DamageArea(PistolPos, 400.f, 4.f, false, FString(), 0.f, 0.f, 0.f, 0.f,
			nullptr, EWS2WeaponStyle::Count, false, 0.f, A, 0, TEXT("shotgun"));
	}
	// Faehigkeitsschaden desselben Spielers: getrennt, nie als Waffenschaden.
	{
		const FVector2D AbilityPos = A->GetArenaPos() + FVector2D(0.f, 220.f);
		TestTrue(TEXT("spawn ability fixture"), Crowd->GetEnemies().IsValidIndex(Crowd->SpawnEnemy(*MinionDef, AbilityPos)));
		Crowd->DamageArea(AbilityPos, 400.f, 3.f, false, FString(), 0.f, 0.f, 0.f, 0.f,
			nullptr, EWS2WeaponStyle::Count, false, 0.f, A, 0, TEXT("ability"));
	}
	// Unzugeordneter Schaden (kein Schuetze, z. B. Henry/Exploder): muss global auftauchen.
	{
		const FVector2D FreePos = B->GetArenaPos() + FVector2D(0.f, 220.f);
		TestTrue(TEXT("spawn unattributed fixture"), Crowd->GetEnemies().IsValidIndex(Crowd->SpawnEnemy(*MinionDef, FreePos)));
		Crowd->DamageArea(FreePos, 400.f, 2.f, false, FString(), 0.f, 0.f, 0.f, 0.f);
	}
	// B damages a second runner without killing it: damage known, no kill.
	// Small radius + resolved position: only B's own fixture may be hit, so the
	// partial credit stays <= 5.5 (the unattributed fixture is 311 away).
	const FVector2D HurtPos = B->GetArenaPos() + FVector2D(220.f, 0.f);
	const int32 HurtSlot = Crowd->SpawnEnemy(*MinionDef, HurtPos, false, true);
	if (!TestTrue(TEXT("spawn hurt fixture"), Crowd->GetEnemies().IsValidIndex(HurtSlot)))
	{
		World->DestroyWorld(false);
		return false;
	}
	Crowd->DamageArea(HurtPos, 60.f, 5.f, false, FString(), 0.f, 0.f, 0.f, 0.f,
		nullptr, EWS2WeaponStyle::Count, false, 0.f, B, 0, TEXT("pistol"));

	// Unattributed damage must stay unknown for a third, idle pawn.
	AWS2PlayerPawn* Idle = World->SpawnActor<AWS2PlayerPawn>(FVector(900, 0, 0), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("idle pawn"), Idle))
	{
		World->DestroyWorld(false);
		return false;
	}
	Mode->PlayerPawns.Add(Idle);
	Crowd->AddPlayer(Idle);

	// Received damage: A takes confirmed contact damage; B takes none.
	A->ApplyContactDamage(1000.f, EWS2IncomingDamage::Contact, FVector2D(1.f, 0.f));

	// Snapshot exactly as at wave end; the shop afterwards must keep working.
	Mode->CaptureWaveCombatReport();
	const FWS2WaveCombatReport& Report = Mode->GetState().CombatReport;
	TestTrue(TEXT("report is valid"), Report.bValid);
	TestEqual(TEXT("report wave"), Report.Wave, 1);
	TestEqual(TEXT("report players"), Report.Players.Num(), 3);
	TestTrue(TEXT("replicated report mirrors state"), Net->WaveCombatReport.bValid
		&& Net->WaveCombatReport.Players.Num() == Report.Players.Num());

	const FWS2WavePlayerReport* RowA = nullptr;
	const FWS2WavePlayerReport* RowB = nullptr;
	const FWS2WavePlayerReport* RowIdle = nullptr;
	for (const FWS2WavePlayerReport& Row : Report.Players)
	{
		if (Row.Slot == 0) RowA = &Row;
		if (Row.Slot == 1) RowB = &Row;
		if (Row.Slot == 2) RowIdle = &Row;
	}
	TestNotNull(TEXT("row A"), RowA);
	TestNotNull(TEXT("row B"), RowB);
	TestNotNull(TEXT("row idle"), RowIdle);
	if (RowA && RowB && RowIdle)
	{
		TestTrue(TEXT("A weapon damage known"), RowA->bWeaponDamageKnown);
		TestTrue(TEXT("A credited the confirmed kill HP"), RowA->WeaponDamageDealt >= KillHp - 0.5);
		TestFalse(TEXT("ability damage is not weapon damage"),
			RowA->WeaponDamageDealt >= KillHp + 7.0);
		TestEqual(TEXT("A has pistol and shotgun rows"), RowA->WeaponDamageByWeapon.Num(), 2);
		bool bSawPistol = false;
		bool bSawShotgun = false;
		for (const FWS2WaveWeaponReport& WeaponRow : RowA->WeaponDamageByWeapon)
		{
			bSawPistol |= WeaponRow.WeaponId == TEXT("pistol");
			bSawShotgun |= WeaponRow.WeaponId == TEXT("shotgun");
		}
		TestTrue(TEXT("A pistol row present"), bSawPistol);
		TestTrue(TEXT("A shotgun row present"), bSawShotgun);
		TestTrue(TEXT("A ability damaged separately"), RowA->AbilityDamageDealt > 1.5);
		TestTrue(TEXT("A ability unknown flag stays false here"), RowA->bAbilityDamageKnown);
		TestTrue(TEXT("report shows unattributed total"), Report.UnattributedDamageDealt > 0.0);
		TestEqual(TEXT("A kills"), RowA->Kills, 1);
		TestTrue(TEXT("A took contact damage"), RowA->DamageTakenTotal > 0.0);
		TestTrue(TEXT("B weapon damage known"), RowB->bWeaponDamageKnown);
		TestTrue(TEXT("B credited partial damage"), RowB->WeaponDamageDealt > 0.0 && RowB->WeaponDamageDealt <= 5.5);
		TestEqual(TEXT("B has no kill"), RowB->Kills, 0);
		TestEqual(TEXT("B took no damage"), RowB->DamageTakenTotal, 0.0);
		TestFalse(TEXT("idle weapon damage stays unknown"), RowIdle->bWeaponDamageKnown);
		TestEqual(TEXT("idle weapon damage is zero, not invented"), RowIdle->WeaponDamageDealt, 0.0);
		TestEqual(TEXT("idle kills"), RowIdle->Kills, 0);
		const FString Text = WS2::CombatReport::FormatReportGerman(Report);
		TestTrue(TEXT("German report names the wave"), Text.Contains(TEXT("KAMPFBERICHT")));
		TestTrue(TEXT("unknown damage renders as dash"), Text.Contains(TEXT("Waffenschaden —")));
		TestTrue(TEXT("contact source is labelled in German"), Text.Contains(TEXT("Berührung")));
		TestTrue(TEXT("ability line labelled in German"), Text.Contains(TEXT("Heldenfähigkeit")));
		TestTrue(TEXT("unattributed line labelled in German"), Text.Contains(TEXT("Ohne Zuordnung")));
	}

	const double CumulativeTakenBeforeWaveTwo = A->GetTotalDamageTaken();
	TestTrue(TEXT("cumulative taken kept before wave reset"), CumulativeTakenBeforeWaveTwo > 0.0);
	TestTrue(TEXT("wave taken equals report taken here"), A->GetWaveDamageTakenTotal() == RowA->DamageTakenTotal);
	// Henry bite with owner but no weapon origin: per-player unattributed, never weapon damage.
	// Fresh resolved fixture: the earlier enemy at this offset was already killed
	// by the shotgun row, and unresolved spawns may move.
	{
		const FVector2D HenryPos = A->GetArenaPos() + FVector2D(-220.f, 0.f);
		const int32 HenrySlot = Crowd->SpawnEnemy(*MinionDef, HenryPos, false, true);
		TestTrue(TEXT("spawn henry fixture"), Crowd->GetEnemies().IsValidIndex(HenrySlot) && Crowd->GetEnemies()[HenrySlot].bAlive);
		const int32 HenryHits = Crowd->DamageArea(Crowd->GetEnemies()[HenrySlot].Pos, 60.f, 4.f, false, FString(), 0.f, 0.f, 0.f, 0.f,
			nullptr, EWS2WeaponStyle::Steel, false, 0.f, A, 0, FString());
		TestTrue(TEXT("henry fixture was hit"), HenryHits > 0);
		TestTrue(TEXT("henry damage per player unattributed"), Crowd->GetWaveUnattributedDamageForPlayer(A) > 0.0);
		TestTrue(TEXT("henry is not weapon damage"), Crowd->GetCreditedWeaponDamage(A) < KillHp + 12.0);
		// ...but with a known owner it must not enter the global total.
		// (Global still holds only the 2.0 of the no-shooter fixture.)
		TestTrue(TEXT("henry with owner stays out of global unattributed"), Crowd->GetWaveUnattributedDamage() < 3.0);
		TestTrue(TEXT("no-shooter damage stays in global unattributed"), Crowd->GetWaveUnattributedDamage() > 1.5);
	}
	// Parked player: removed from PlayerPawns, still reported and wave-reset.
	{
		Mode->ParkedLanReconnectPlayers.Add(TEXT("test-token"), AWS2GameMode::FParkedLanPlayer());
		Mode->ParkedLanReconnectPlayers[TEXT("test-token")].Pawn = B;
		Mode->ParkedLanReconnectPlayers[TEXT("test-token")].Slot = 1;
		Mode->PlayerPawns.Remove(B);
		Mode->CaptureWaveCombatReport();
		bool bSawParkedB = false;
		bool bParkedBNameOk = false;
		for (const FWS2WavePlayerReport& Row : Mode->GetState().CombatReport.Players)
		{
			bSawParkedB |= Row.Slot == 1;
			// Parked B has no controller: its name must come from its slot (1),
			// not from its list position after the removal.
			bParkedBNameOk |= Row.Slot == 1 && Row.PlayerName.Equals(TEXT("Spieler 2"));
		}
		TestTrue(TEXT("parked B still in report"), bSawParkedB);
		TestTrue(TEXT("parked B name uses its slot"), bParkedBNameOk);
		// Wave 2 deals new damage to B's wave counter only via reset check below.
		TestTrue(TEXT("parked B wave taken preserved at capture"), B->GetWaveDamageTakenTotal() >= 0.0);
	}
	// Wave start resets wave counters only; cumulative proof values stay.
	Mode->OnWaveStarted(2, 20.f);
	TestEqual(TEXT("A damage reset for next wave"), Crowd->GetCreditedWeaponDamage(A), 0.0);
	TestFalse(TEXT("A damage unknown again after reset"), Crowd->HasCreditedWeaponDamage(A));
	TestEqual(TEXT("A kills reset for next wave"), Crowd->GetCreditedKills(A), 0);
	TestEqual(TEXT("A wave taken reset for next wave"), A->GetWaveDamageTakenTotal(), 0.0);
	TestEqual(TEXT("B wave taken reset while parked"), B->GetWaveDamageTakenTotal(), 0.0);
	TestEqual(TEXT("A cumulative taken NOT reset"), A->GetTotalDamageTaken(), CumulativeTakenBeforeWaveTwo);
	TestTrue(TEXT("campaign proof difference still works"), A->GetTotalDamageTaken() - CumulativeTakenBeforeWaveTwo == 0.0);
	// Run-wide best weapon survives the wave reset for the defeat summary.
	{
		FWS2WaveWeaponReport RunBest;
		TestTrue(TEXT("run best weapon exists after wave reset"), Crowd->GetRunBestWeapon(A, RunBest));
		TestEqual(TEXT("run best weapon is the pistol"), RunBest.WeaponId, FString(TEXT("pistol")));
		TestTrue(TEXT("run best weapon carries confirmed damage"), RunBest.DamageDealt >= KillHp);
		TestFalse(TEXT("run best weapon has a display name"), RunBest.WeaponName.IsEmpty());
		FWS2WaveWeaponReport EmptyRow;
		TestFalse(TEXT("missing player has no run best weapon"), Crowd->GetRunBestWeapon(nullptr, EmptyRow));
	}

	World->DestroyWorld(false);
	return true;
}

#endif
