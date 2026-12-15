#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveCadence.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossPartyDamageTest, "WS2.Combat.Boss.PartyDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossPartyDamageTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Players[4] = {
		World->SpawnActor<AWS2PlayerPawn>(FVector(0, 0, 0), FRotator::ZeroRotator),
		World->SpawnActor<AWS2PlayerPawn>(FVector(100, 0, 0), FRotator::ZeroRotator),
		World->SpawnActor<AWS2PlayerPawn>(FVector(200, 0, 0), FRotator::ZeroRotator),
		World->SpawnActor<AWS2PlayerPawn>(FVector(300, 0, 0), FRotator::ZeroRotator)
	};
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd) ||
		!Players[0] || !Players[1] || !Players[2] || !Players[3])
	{
		World->DestroyWorld(false);
		return false;
	}

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!Db.EnsureLoaded())
	{
		AddError(TEXT("Could not load the game database"));
		World->DestroyWorld(false);
		return false;
	}
	const WS2::FBossDef* Boss = Db.FindBoss(TEXT("kurhaus"));
	const WS2::FEnemyDef* Minion = Db.FindEnemy(TEXT("runner"));
	const WS2::FArenaDef* ArenaDef = Db.FindArena(TEXT("innenstadt"));
	if (!Boss || !Minion || !ArenaDef || Boss->Phases.Num() < 3 ||
		Boss->Phases[2].Summon.IsEmpty() || Boss->Phases[2].Summon != Minion->Id)
	{
		AddError(TEXT("Could not find the boss, summon and arena data"));
		World->DestroyWorld(false);
		return false;
	}
	Arena->Configure(*ArenaDef);
	Crowd->Init(Arena, Players[0], nullptr);
	for (int32 Index = 1; Index < 4; ++Index)
	{
		Crowd->AddPlayer(Players[Index]);
	}

	const auto SetParty = [Crowd, &Players](int32 Count)
	{
		for (int32 Index = 1; Index < 4; ++Index)
		{
			Crowd->RemovePlayer(Players[Index]);
		}
		for (int32 Index = 1; Index < Count; ++Index)
		{
			Crowd->AddPlayer(Players[Index]);
		}
	};
	const auto Nearly = [](float A, float B)
	{
		return FMath::IsNearlyEqual(A, B, 0.001f);
	};

	for (const int32 PartySize : {1, 2, 4})
	{
		SetParty(PartySize);
		const float Scale = WS2::WaveCadence::BossDamageScale(PartySize);
		const int32 Slot = Crowd->SpawnBoss(*Boss, Arena->GetCenter(), 1.f, true, Scale);
		if (!TestTrue(FString::Printf(TEXT("%d-player boss spawned"), PartySize),
			Crowd->GetEnemies().IsValidIndex(Slot)))
		{
			Crowd->ClearAll();
			continue;
		}

		AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
		TestTrue(FString::Printf(TEXT("%d-player boss base damage uses the shared ramp"), PartySize),
			Nearly(Enemy.Damage, Boss->Dmg * Scale) && Nearly(Enemy.DamageScale, Scale));

		Enemy.Phase = 0;
		Crowd->BeginBossWarning(Enemy, *Boss, Arena->GetCenter());
		if (!TestTrue(FString::Printf(TEXT("%d-player phase plan exists"), PartySize),
			Enemy.BossAttack.IsValid()))
		{
			Crowd->ClearAll();
			continue;
		}
		const float PhaseShotDamage = FMath::Max(6.f, Boss->Phases[0].BulletDamage) * Scale;
		TestTrue(FString::Printf(TEXT("%d-player phase bullets use the shared boss ramp"), PartySize),
			!Enemy.BossAttack->Shots.IsEmpty() &&
			Nearly(Enemy.BossAttack->Shots[0].Damage, PhaseShotDamage));

		Enemy.Phase = 1;
		Enemy.BossAttack.Reset();
		Crowd->BeginBossWarning(Enemy, *Boss, Arena->GetCenter());
		const float ChargeDamage = FMath::Max(16.f, Boss->Dmg) * Scale;
		TestTrue(FString::Printf(TEXT("%d-player charge damage uses the shared boss ramp"), PartySize),
			Enemy.BossAttack.IsValid() && Nearly(Enemy.BossAttack->ChargeDamage, ChargeDamage));

		if (PartySize == 4)
		{
			// A mid-fight party change must not rewrite the scale captured at spawn.
			SetParty(1);
		}
		Enemy.Phase = 2;
		Enemy.DamageScale = 1.f;
		Enemy.BossAttack.Reset();
		Crowd->BeginBossWarning(Enemy, *Boss, Arena->GetCenter());
		if (!TestTrue(FString::Printf(TEXT("%d-player summon phase plan exists"), PartySize),
			Enemy.BossAttack.IsValid() && !Boss->Phases[2].Summon.IsEmpty() &&
			!Enemy.BossAttack->Shots.IsEmpty()))
		{
			Crowd->ClearAll();
			continue;
		}
		const float UnscaledSummonShot = Enemy.BossAttack->Shots[0].Damage;
		Enemy.DamageScale = Scale;
		Enemy.BossAttack.Reset();
		Crowd->BeginBossWarning(Enemy, *Boss, Arena->GetCenter());
		if (!TestTrue(FString::Printf(TEXT("%d-player summon phase plan rebuilt"), PartySize),
			Enemy.BossAttack.IsValid() && !Enemy.BossAttack->Shots.IsEmpty()))
		{
			Crowd->ClearAll();
			continue;
		}
		TestTrue(FString::Printf(TEXT("%d-player summon-phase bullets use the shared boss ramp"), PartySize),
			Nearly(Enemy.BossAttack->Shots[0].Damage, UnscaledSummonShot * Scale));
		const float ResolveAt = Enemy.BossAttack->Warning.ImpactTime;
		Crowd->ResolveBossWarning(Enemy, Slot, *Boss, ResolveAt);
		TestTrue(FString::Printf(TEXT("%d-player boss queues summons with its stored ramp"), PartySize),
			Crowd->BossSummons.Num() == 1 && Nearly(Crowd->BossSummons[0].DamageScale, Scale));
		Crowd->Tick(0.01f);
		const int32 MinionDefIndex = Db.Enemies.IndexOfByPredicate(
			[Minion](const WS2::FEnemyDef& Candidate) { return Candidate.Id == Minion->Id; });
		const auto CountMinions = [&]()
		{
			int32 Count = 0;
			for (const AWS2Crowd::FEnemy& Candidate : Crowd->GetEnemies())
			{
				if (Candidate.DefIndex == MinionDefIndex && !Candidate.bBoss)
				{
					++Count;
				}
			}
			return Count;
		};
		// Boss adds now spawn behind a visible hatched telegraph; the spawn must
		// wait for that warning window and keep the stored party ramp.
		TestTrue(FString::Printf(TEXT("%d-player boss add spawn waits for the hatched telegraph"), PartySize),
			Crowd->PendingCrowdSpawns.Num() == 2 && CountMinions() == 0
			&& Crowd->PendingCrowdSpawns[0].Source == EWS2SpawnTelegraphSource::BossAdd
			&& Crowd->PendingCrowdSpawns[0].BossAddAI == FName(*Boss->Phases[2].AddAI));
		for (AWS2Crowd::FPendingCrowdSpawn& Pending : Crowd->PendingCrowdSpawns)
		{
			Pending.SpawnAt = 0.0;
		}
		Crowd->Tick(0.01f);
		int32 Summoned = 0;
		for (const AWS2Crowd::FEnemy& Candidate : Crowd->GetEnemies())
		{
			if (Candidate.DefIndex == MinionDefIndex && !Candidate.bBoss)
			{
				++Summoned;
				TestTrue(FString::Printf(TEXT("%d-player boss summon damage uses the shared ramp"), PartySize),
					Nearly(Candidate.DamageScale, Scale) && Nearly(Candidate.Damage, Minion->Dmg * Scale));
			}
		}
		TestTrue(FString::Printf(TEXT("%d-player boss summoned its minions"), PartySize), Summoned == 2);

		Crowd->ClearAll();
	}

	World->DestroyWorld(false);
	return true;
}

#endif
