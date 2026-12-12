#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2Henry.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2PlayerState.h"
#include "WS2RunState.h"
#include "WS2WaveDirector.h"

// Real Henry bite: a real AWS2Henry owned by the Jasmin pawn (spawned through
// the production SpawnHenryForPlayer path) damages a fresh enemy through the
// production Bite()/DamageArea booking. The bite must land in the owner's
// per-player unattributed counter only. It must not raise the global total:
// the global total counts damage with unknown player origin only.
// A bite with no owner must raise the global total instead.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WaveCombatReportHenryTest, "WS2.Combat.WaveReport.HenryBite",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WaveCombatReportHenryTest::RunTest(const FString& Parameters)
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
	AWS2PlayerPawn* Jasmin = World->SpawnActor<AWS2PlayerPawn>(FVector(0, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerPawn* Other = World->SpawnActor<AWS2PlayerPawn>(FVector(500, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerController* Host = World->SpawnActor<AWS2PlayerController>();
	AWS2PlayerController* Guest = World->SpawnActor<AWS2PlayerController>();
	if (!Arena || !Crowd || !Mode || !Net || !Jasmin || !Other || !Host || !Guest
		|| !WS2::FDatabase::Get().EnsureLoaded())
	{
		AddError(TEXT("Could not set up Henry test world"));
		World->DestroyWorld(false);
		return false;
	}
	const WS2::FArenaDef* ArenaDef = WS2::FDatabase::Get().FindArena(TEXT("innenstadt"));
	const WS2::FEnemyDef* MinionDef = WS2::FDatabase::Get().FindEnemy(TEXT("walker"));
	if (!ArenaDef || !MinionDef)
	{
		AddError(TEXT("Could not find arena or enemy data"));
		World->DestroyWorld(false);
		return false;
	}
	Arena->Configure(*ArenaDef);

	Jasmin->HeroId = TEXT("jasmin");
	Jasmin->SelectedHeroId = TEXT("jasmin");
	Host->Possess(Jasmin);
	Guest->Possess(Other);
	Mode->NetState = Net;
	Mode->PlayerPawn = Jasmin;
	Mode->PlayerPawns = { Jasmin, Other };
	Mode->ControllerPawns.Add(Host, Jasmin);
	Mode->ControllerPawns.Add(Guest, Other);
	Mode->Crowd = Crowd;
	Mode->Arena = Arena;
	Mode->Director = NewObject<UWS2WaveDirector>(Mode);
	Mode->AddInstanceComponent(Mode->Director);
	Mode->bWorldReady = true;
	Mode->State.Wave = 1;
	Mode->State.Outcome = EWS2RunOutcome::InProgress;

	Crowd->Init(Arena, Jasmin, Mode);
	Crowd->AddPlayer(Other);
	Crowd->BeginWaveReportStats();

	// Production spawn path: needs a started run and Jasmin as hero.
	Mode->bRunStarted = true;
	Mode->SpawnHenryForPlayer(Jasmin);
	AWS2Henry* Henry = nullptr;
	for (const TObjectPtr<AWS2Henry>& Candidate : Mode->Henrys)
	{
		if (IsValid(Candidate) && Candidate->GetOwner() == Jasmin)
		{
			Henry = Candidate;
		}
	}
	if (!TestNotNull(TEXT("real Henry spawned for Jasmin via SpawnHenryForPlayer"), Henry))
	{
		World->DestroyWorld(false);
		return false;
	}
	// The bare test world has no authority GameMode, so BeginPlay could not
	// resolve Crowd/Arena. Wire the same references here (friend test access);
	// production wiring is BeginPlay/Tick from GetAuthGameMode.
	if (!Henry->Crowd) { Henry->Crowd = Crowd; }
	if (!Henry->Arena) { Henry->Arena = Arena; }
	if (!Henry->GameMode) { Henry->GameMode = Mode; }
	if (!Henry->OwnerPawn) { Henry->OwnerPawn = Jasmin; }
	Henry->DogArena = Jasmin->GetArenaPos();
	TestTrue(TEXT("Henry rig wired to crowd"), Henry->Crowd == Crowd);
	TestTrue(TEXT("Henry owner is the Jasmin pawn"), Henry->GetOwner() == Jasmin);

	// Fresh resolved target at the bite point: boss/walker HP is far above a
	// 6-damage bite, so the enemy stays alive and the hit is unambiguous.
	const FVector2D BitePos = Jasmin->GetArenaPos() + FVector2D(20.f, 0.f);
	const int32 BiteSlot = Crowd->SpawnEnemy(*MinionDef, BitePos, false, true);
	if (!TestTrue(TEXT("spawn bite fixture"),
		Crowd->GetEnemies().IsValidIndex(BiteSlot) && Crowd->GetEnemies()[BiteSlot].bAlive))
	{
		World->DestroyWorld(false);
		return false;
	}
	const float HpBefore = Crowd->GetEnemies()[BiteSlot].Hp;
	const double UnattribJasminBefore = Crowd->GetWaveUnattributedDamageForPlayer(Jasmin);
	const double UnattribOtherBefore = Crowd->GetWaveUnattributedDamageForPlayer(Other);
	const double GlobalBefore = Crowd->GetWaveUnattributedDamage();
	const double WeaponBefore = Crowd->GetCreditedWeaponDamage(Jasmin);

	// The real bite entry point (private in production, friend here).
	Henry->Bite(BiteSlot, World->GetTimeSeconds());

	const float HpAfter = Crowd->GetEnemies().IsValidIndex(BiteSlot) ? Crowd->GetEnemies()[BiteSlot].Hp : 0.f;
	const double UnattribJasmin = Crowd->GetWaveUnattributedDamageForPlayer(Jasmin);
	const double UnattribOther = Crowd->GetWaveUnattributedDamageForPlayer(Other);
	TestTrue(TEXT("real bite damaged the target"), HpAfter < HpBefore);
	TestTrue(TEXT("bite booked per-player unattributed for owner"), UnattribJasmin > UnattribJasminBefore);
	TestTrue(TEXT("bite did not book for the other player"), UnattribOther == UnattribOtherBefore);
	TestTrue(TEXT("bite with owner does not raise global unattributed"), Crowd->GetWaveUnattributedDamage() == GlobalBefore);
	TestTrue(TEXT("bite is not weapon damage"), Crowd->GetCreditedWeaponDamage(Jasmin) == WeaponBefore);
	TestFalse(TEXT("owner has no credited weapon damage from bite"), Crowd->HasCreditedWeaponDamage(Jasmin));

	TArray<FWS2WaveWeaponReport> Rows;
	Crowd->GetWaveWeaponDamageByWeapon(Jasmin, Rows);
	TestTrue(TEXT("no weapon row created by bite"), Rows.IsEmpty());

	Mode->CaptureWaveCombatReport();
	double ReportUnattrib = -1.0;
	double ReportGlobal = -1.0;
	bool bSawJasmin = false;
	for (const FWS2WavePlayerReport& Row : Mode->GetState().CombatReport.Players)
	{
		// Jasmin is slot 1 in this fixture (Host possesses the first pawn);
		// match by hero name instead of assuming a slot number.
		if (Row.HeroName.Contains(TEXT("Jasmin")) || Row.Slot == 0)
		{
			bSawJasmin = true;
			ReportUnattrib = Row.UnattributedDamageDealt;
		}
	}
	ReportGlobal = Mode->GetState().CombatReport.UnattributedDamageDealt;
	TestTrue(TEXT("owner row present in report"), bSawJasmin);
	TestTrue(TEXT("report shows per-player unattributed from real bite"), ReportUnattrib > 0.0);
	TestTrue(TEXT("report global excludes damage with known owner"), ReportGlobal == GlobalBefore);

	// Same bite path with no owner: damage with unknown player origin.
	// It must raise only the global total. It must not enter any player row.
	{
		const double OwnerUnattribBeforeNoOwner = Crowd->GetWaveUnattributedDamageForPlayer(Jasmin);
		const double GlobalBeforeNoOwner = Crowd->GetWaveUnattributedDamage();
		const int32 NoOwnerSlot = Crowd->SpawnEnemy(*MinionDef, Jasmin->GetArenaPos() + FVector2D(20.f, 0.f), false, true);
		if (!TestTrue(TEXT("spawn no-owner bite fixture"),
			Crowd->GetEnemies().IsValidIndex(NoOwnerSlot) && Crowd->GetEnemies()[NoOwnerSlot].bAlive))
		{
			World->DestroyWorld(false);
			return false;
		}
		const float NoOwnerHpBefore = Crowd->GetEnemies()[NoOwnerSlot].Hp;
		// OwnerPawn empty and no GetOwner(): Bite passes no shooter.
		Henry->OwnerPawn = nullptr;
		Henry->SetOwner(nullptr);
		Henry->Bite(NoOwnerSlot, World->GetTimeSeconds() + 2.0);
		const float NoOwnerHpAfter = Crowd->GetEnemies().IsValidIndex(NoOwnerSlot) ? Crowd->GetEnemies()[NoOwnerSlot].Hp : 0.f;
		TestTrue(TEXT("bite without owner damaged the target"), NoOwnerHpAfter < NoOwnerHpBefore);
		TestTrue(TEXT("bite without owner raises global unattributed"), Crowd->GetWaveUnattributedDamage() > GlobalBeforeNoOwner);
		TestTrue(TEXT("bite without owner adds no per-player unattributed"), Crowd->GetWaveUnattributedDamageForPlayer(Jasmin) == OwnerUnattribBeforeNoOwner);
		TestFalse(TEXT("bite without owner is not weapon damage"), Crowd->HasCreditedWeaponDamage(Jasmin));
	}

	World->DestroyWorld(false);
	return true;
}

#endif
