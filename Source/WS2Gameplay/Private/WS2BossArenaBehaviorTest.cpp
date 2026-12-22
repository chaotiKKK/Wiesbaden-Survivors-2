#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "UObject/UnrealType.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PlayerPawn.h"

namespace
{
	bool BossArenaNearly(float A, float B, float Tolerance = 0.05f)
	{
		return FMath::Abs(A - B) <= Tolerance;
	}

	void SetGameModeObjectProperty(AWS2GameMode* Mode, const TCHAR* Name, UObject* Value)
	{
		if (FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Mode->GetClass(), FName(Name)))
		{
			Property->SetObjectPropertyValue_InContainer(Mode, Value);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossArenaStatesTest, "WS2.Combat.Boss.ArenaStates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossArenaStatesTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Player = World->SpawnActor<AWS2PlayerPawn>();
	AWS2GameState* Net = World->SpawnActor<AWS2GameState>();
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd) ||
		!TestNotNull(TEXT("player"), Player) || !TestNotNull(TEXT("game state"), Net))
	{
		World->DestroyWorld(false);
		return false;
	}
	World->SetGameState(Net);
	TestTrue(TEXT("test GameState is installed"), World->GetGameState<AWS2GameState>() == Net);
	// Register a real GameMode through the public world API and link the test
	// arena to it, so GetArenaPos() maps world coordinates into arena space.
	UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
	World->SetGameInstance(GameInstance);
	World->GetWorldSettings()->DefaultGameMode = AWS2GameMode::StaticClass();
	World->SetGameMode(FURL());
	AWS2GameMode* Mode = World->GetAuthGameMode<AWS2GameMode>();
	if (!TestNotNull(TEXT("game mode"), Mode))
	{
		World->DestroyWorld(false);
		return false;
	}
	SetGameModeObjectProperty(Mode, TEXT("Arena"), Arena);
	if (!TestTrue(TEXT("game mode uses the test arena"), Mode->GetArena() == Arena))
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
	const WS2::FBossDef* Kurhaus = Db.FindBoss(TEXT("kurhaus"));
	const WS2::FBossDef* Nerobahn = Db.FindBoss(TEXT("nerobahn"));
	const WS2::FEnemyDef* Swarm = Db.FindEnemy(TEXT("swarm"));
	if (!TestNotNull(TEXT("kurhaus"), Kurhaus) || !TestNotNull(TEXT("nerobahn"), Nerobahn) ||
		!TestNotNull(TEXT("swarm"), Swarm) ||
		Kurhaus->Phases.Num() < 3 || Nerobahn->Phases.Num() < 1)
	{
		World->DestroyWorld(false);
		return false;
	}

	// Data contract: every boss phase names a supported arena state and add AI.
	const TArray<FString> States = {TEXT("burn"), TEXT("pull"), TEXT("slow"), TEXT("overdrive")};
	const TArray<FString> AddAIs = {TEXT("flanker"), TEXT("bomber"), TEXT("orbiter"), TEXT("guardian"), TEXT("runner")};
	TMap<FString, int32> StateCounts;
	TMap<FString, int32> AddAICounts;
	int32 PhaseCount = 0;
	for (const WS2::FBossDef& BossDef : Db.Bosses)
	{
		TestTrue(*FString::Printf(TEXT("%s has three phases"), *BossDef.Id), BossDef.Phases.Num() == 3);
		for (const WS2::FBossPhase& Phase : BossDef.Phases)
		{
			++PhaseCount;
			TestTrue(*FString::Printf(TEXT("%s phase %d has a supported arena state (%s)"),
				*BossDef.Id, PhaseCount, *Phase.ArenaState), States.Contains(Phase.ArenaState));
			TestTrue(*FString::Printf(TEXT("%s phase %d names its arena state"), *BossDef.Id, PhaseCount),
				!Phase.ArenaName.IsEmpty());
			TestTrue(*FString::Printf(TEXT("%s phase %d has a supported add AI (%s)"),
				*BossDef.Id, PhaseCount, *Phase.AddAI), AddAIs.Contains(Phase.AddAI));
			StateCounts.FindOrAdd(Phase.ArenaState)++;
			AddAICounts.FindOrAdd(Phase.AddAI)++;
		}
	}
	TestTrue(TEXT("boss phase data is present"), PhaseCount > 0);
	for (const FString& State : States)
	{
		TestTrue(*FString::Printf(TEXT("arena state %s appears in boss data"), *State), StateCounts.FindRef(State) > 0);
	}
	for (const FString& AddAI : AddAIs)
	{
		TestTrue(*FString::Printf(TEXT("add AI %s appears in boss data"), *AddAI), AddAICounts.FindRef(AddAI) > 0);
	}

	Arena->Blocks.Reset();
	const FVector2D Center = Arena->GetCenter();
	const auto PlacePlayerInArena = [Arena, Player](const FVector2D& ArenaPos)
	{
		const FVector2D WorldPos = Arena->ArenaToWorld(ArenaPos);
		Player->SetActorLocation(FVector(WorldPos.X, WorldPos.Y, 42.0));
	};
	PlacePlayerInArena(Center);
	Player->MaxHp = 1000.f;
	Player->Hp = 1000.f;
	Player->bDown = false;
	Player->bInvulnerable = true;
	Crowd->Init(Arena, Player, nullptr);

	// Runtime phase transitions must change the active arena info for every boss.
	for (const WS2::FBossDef& BossDef : Db.Bosses)
	{
		Crowd->ResetForRun();
		PlacePlayerInArena(Center + FVector2D(300.f, 0.f));
		Player->Hp = Player->MaxHp;
		Player->bDown = false;
		Player->bInvulnerable = true;
		const int32 BossSlot = Crowd->SpawnBoss(BossDef, Center, 1.f, true, 1.f);
		if (!TestTrue(*FString::Printf(TEXT("%s spawned"), *BossDef.Id), Crowd->Enemies.IsValidIndex(BossSlot)))
		{
			continue;
		}
		for (int32 PhaseIndex = 0; PhaseIndex < BossDef.Phases.Num(); ++PhaseIndex)
		{
			if (PhaseIndex > 0)
			{
				AWS2Crowd::FEnemy& BossEnemy = Crowd->Enemies[BossSlot];
				BossEnemy.Hp = BossEnemy.MaxHp * BossDef.Phases[PhaseIndex].At - 0.5f;
				BossEnemy.FireTimer = 10.f;
				BossEnemy.BossAttack.Reset();
				BossEnemy.ActiveBossCharge.Reset();
				Crowd->UpdateEnemies(0.01f);
				TestTrue(*FString::Printf(TEXT("%s reaches phase %d"), *BossDef.Id, PhaseIndex + 1),
					Crowd->Enemies.IsValidIndex(BossSlot) && Crowd->Enemies[BossSlot].Phase == PhaseIndex);
			}
			FString State, Name, AddAI;
			const bool bInfo = Crowd->GetActiveBossArenaInfo(State, Name, AddAI);
			TestTrue(*FString::Printf(TEXT("%s phase %d exposes state, name and add AI"),
				*BossDef.Id, PhaseIndex + 1),
				bInfo && State == BossDef.Phases[PhaseIndex].ArenaState
				&& Name == BossDef.Phases[PhaseIndex].ArenaName
				&& AddAI == BossDef.Phases[PhaseIndex].AddAI
				&& Crowd->GetActiveBossPhase() == PhaseIndex);
		}
	}

	// Burn: 1.7 damage per second to every living player, none while downed.
	Crowd->ResetForRun();
	PlacePlayerInArena(Center + FVector2D(400.f, 0.f));
	Player->MaxHp = 1000.f;
	Player->Hp = 1000.f;
	Player->Armor = 0.f;
	Player->DodgePct = 0.f;
	Player->bDown = false;
	Player->bInvulnerable = false;
	const int32 BurnSlot = Crowd->SpawnBoss(*Kurhaus, Center, 1.f, true, 1.f);
	if (TestTrue(TEXT("burn boss spawned"), Crowd->Enemies.IsValidIndex(BurnSlot)))
	{
		FString State, Name, AddAI;
		TestTrue(TEXT("kurhaus starts in burn"),
			Crowd->GetActiveBossArenaInfo(State, Name, AddAI) && State == TEXT("burn"));
		const float Before = Player->Hp;
		Crowd->UpdateBossArena(0.5f);
		TestTrue(TEXT("burn deals 1.7 damage per second to a living player"),
			BossArenaNearly(Before - Player->Hp, 1.7f * 0.5f, 0.02f));
		Player->bDown = true;
		Player->Hp = 900.f;
		Crowd->UpdateBossArena(0.5f);
		TestTrue(TEXT("downed player takes no burn damage"), BossArenaNearly(Player->Hp, 900.f, 0.001f));
	}

	// Pull: 82 units per second toward the boss, stopping inside the 90-unit core.
	Crowd->ResetForRun();
	Player->bInvulnerable = true;
	Player->bDown = false;
	const int32 PullSlot = Crowd->SpawnBoss(*Nerobahn, Center, 1.f, true, 1.f);
	if (TestTrue(TEXT("pull boss spawned"), Crowd->Enemies.IsValidIndex(PullSlot)))
	{
		FString State, Name, AddAI;
		TestTrue(TEXT("nerobahn starts in pull"),
			Crowd->GetActiveBossArenaInfo(State, Name, AddAI) && State == TEXT("pull"));
		const FVector2D PullStart = Center + FVector2D(400.f, 0.f);
		PlacePlayerInArena(PullStart);
		Crowd->UpdateBossArena(1.0f);
		const FVector2D PullAfter = Player->GetArenaPos();
		TestTrue(TEXT("pull moves a distant player 82 units toward the boss"),
			BossArenaNearly(static_cast<float>(FVector2D::Distance(PullStart, PullAfter)), 82.f, 0.1f) &&
			BossArenaNearly(PullAfter.X - PullStart.X, -82.f, 0.1f) &&
			BossArenaNearly(PullAfter.Y, PullStart.Y, 0.1f));
		const FVector2D CorePos = Center + FVector2D(80.f, 0.f);
		PlacePlayerInArena(CorePos);
		Crowd->UpdateBossArena(1.0f);
		TestTrue(TEXT("pull leaves a player inside the 90-unit core in place"),
			BossArenaNearly(static_cast<float>(FVector2D::Distance(CorePos, Player->GetArenaPos())), 0.f, 0.01f));
	}

	// Slow: adds move 1.12x faster, and the player moves 0.80x while a boss lives.
	Crowd->ResetForRun();
	PlacePlayerInArena(Center);
	Player->bInvulnerable = true;
	Player->bDown = false;
	Player->SpeedPct = 0.f;
	const int32 SlowBossSlot = Crowd->SpawnBoss(*Kurhaus, Center + FVector2D(0.f, 260.f), 1.f, true, 1.f);
	if (TestTrue(TEXT("slow-test boss spawned"), Crowd->Enemies.IsValidIndex(SlowBossSlot)))
	{
		const FVector2D AddStart = Center + FVector2D(-300.f, 0.f);
		const int32 AddSlot = Crowd->SpawnEnemy(*Swarm, AddStart, false, true);
		if (TestTrue(TEXT("slow-test add spawned"), Crowd->Enemies.IsValidIndex(AddSlot)))
		{
			Crowd->Enemies[AddSlot].BossAddAI = NAME_None;
			const auto MeasureAddStep = [&]() -> float
			{
				AWS2Crowd::FEnemy& Add = Crowd->Enemies[AddSlot];
				Add.Pos = AddStart;
				Add.Vel = FVector2D::ZeroVector;
				Add.SlowTime = 0.f;
				Add.SlowStrength = 0.f;
				Add.ShockTime = 0.f;
				Add.AbilityStunTime = 0.f;
				Crowd->RebuildGrid();
				Crowd->UpdateEnemies(0.1f);
				return static_cast<float>(FVector2D::Distance(AddStart, Crowd->Enemies[AddSlot].Pos));
			};
			const float BaseStep = MeasureAddStep();
			AWS2Crowd::FEnemy& SlowBoss = Crowd->Enemies[SlowBossSlot];
			SlowBoss.Hp = SlowBoss.MaxHp * Kurhaus->Phases[1].At - 0.5f;
			SlowBoss.FireTimer = 10.f;
			SlowBoss.BossAttack.Reset();
			SlowBoss.ActiveBossCharge.Reset();
			Crowd->UpdateEnemies(0.01f);
			FString State, Name, AddAI;
			TestTrue(TEXT("kurhaus phase 2 activates slow"),
				Crowd->GetActiveBossArenaInfo(State, Name, AddAI) && State == TEXT("slow"));
			const float SlowedAddStep = MeasureAddStep();
			TestTrue(TEXT("adds move at their base speed before slow"), BaseStep > 5.f);
			TestTrue(TEXT("slow makes adds 1.12x faster"),
				BossArenaNearly(SlowedAddStep / FMath::Max(BaseStep, 0.01f), 1.12f, 0.03f));
		}
	}
	const auto MeasurePlayerStep = [&]() -> float
	{
		Player->SetActorLocation(FVector(0.0, 0.0, 42.0));
		const FVector2D Before = Player->GetPos2D();
		Player->ApplyMovementStep(0.1f, FVector2D(1.0, 0.0));
		return static_cast<float>(FVector2D::Distance(Before, Player->GetPos2D()));
	};
	Net->bBossAlive = true;
	Net->BossArenaState = FName(TEXT("burn"));
	const float FreeStep = MeasurePlayerStep();
	Net->BossArenaState = FName(TEXT("slow"));
	const float SlowedStep = MeasurePlayerStep();
	TestTrue(TEXT("free player step is measurable"), FreeStep > 10.f);
	TestTrue(TEXT("slow reduces player movement to 0.80x"),
		BossArenaNearly(SlowedStep / FMath::Max(FreeStep, 0.01f), 0.80f, 0.02f));
	Net->bBossAlive = false;
	const float NoBossStep = MeasurePlayerStep();
	TestTrue(TEXT("slow applies only while a boss is alive"),
		BossArenaNearly(NoBossStep / FMath::Max(FreeStep, 0.01f), 1.0f, 0.01f));

	// Overdrive: 0.78x cooldown, 1.14x shot speed and 1.10x shot damage.
	Crowd->ResetForRun();
	PlacePlayerInArena(Center);
	Player->bInvulnerable = true;
	Player->bDown = false;
	Net->bBossAlive = true;
	Net->BossArenaState = NAME_None;
	const FVector2D BossPos = Center + FVector2D(0.f, 220.f);
	const int32 OverdriveSlot = Crowd->SpawnBoss(*Kurhaus, BossPos, 1.f, true, 1.f);
	if (TestTrue(TEXT("overdrive boss spawned"), Crowd->Enemies.IsValidIndex(OverdriveSlot)))
	{
		const auto CaptureAndResolve = [&](int32 PhaseIndex, float CadenceScale, float SpeedScale, float DamageScale)
		{
			AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[OverdriveSlot];
			Enemy.FireTimer = 10.f;
			Enemy.BossAttack.Reset();
			Enemy.ActiveBossCharge.Reset();
			Crowd->BeginBossWarning(Enemy, *Kurhaus, Player->GetArenaPos());
			if (!TestTrue(*FString::Printf(TEXT("phase %d warning plan has shots"), PhaseIndex + 1),
				Enemy.BossAttack.IsValid() && !Enemy.BossAttack->Shots.IsEmpty()))
			{
				return;
			}
			const TSharedPtr<AWS2Crowd::FBossAttackPlan> Plan = Enemy.BossAttack;
			const float PlannedSpeed = Plan->Shots[0].Speed;
			const float PlannedDamage = Plan->Shots[0].Damage;
			const float WarningSeconds = Plan->Warning.ImpactTime - Plan->Warning.StartTime;
			const float ExpectedTimer = FMath::Max(0.22f,
				Kurhaus->Phases[PhaseIndex].Cooldown * CadenceScale - WarningSeconds);
			const int32 BeforeShots = Crowd->EnemyProjectiles.Num();
			Crowd->ResolveBossWarning(Enemy, OverdriveSlot, *Kurhaus, Plan->Warning.ImpactTime);
			if (!TestTrue(*FString::Printf(TEXT("phase %d warning fires a shot"), PhaseIndex + 1),
				Crowd->EnemyProjectiles.Num() > BeforeShots))
			{
				return;
			}
			const AWS2Crowd::FEnemyShot& Fired = Crowd->EnemyProjectiles[BeforeShots];
			TestTrue(*FString::Printf(TEXT("phase %d shot speed matches %.2fx"), PhaseIndex + 1, SpeedScale),
				BossArenaNearly(static_cast<float>(Fired.Vel.Size()), PlannedSpeed * SpeedScale, 0.05f));
			TestTrue(*FString::Printf(TEXT("phase %d shot damage matches %.2fx"), PhaseIndex + 1, DamageScale),
				BossArenaNearly(Fired.Damage, PlannedDamage * DamageScale, 0.02f));
			TestTrue(*FString::Printf(TEXT("phase %d boss cooldown matches %.2fx"), PhaseIndex + 1, CadenceScale),
				BossArenaNearly(Enemy.FireTimer, ExpectedTimer, 0.01f));
		};
		CaptureAndResolve(0, 1.f, 1.f, 1.f);

		const auto AdvanceToPhase = [&](int32 TargetPhase)
		{
			AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[OverdriveSlot];
			Enemy.Hp = FMath::Min(Enemy.Hp, Enemy.MaxHp * Kurhaus->Phases[TargetPhase].At - 0.5f);
			Enemy.FireTimer = 10.f;
			Enemy.BossAttack.Reset();
			Enemy.ActiveBossCharge.Reset();
			Crowd->UpdateEnemies(0.01f);
			TestTrue(*FString::Printf(TEXT("overdrive boss reaches phase %d"), TargetPhase + 1),
				Crowd->Enemies.IsValidIndex(OverdriveSlot) && Crowd->Enemies[OverdriveSlot].Phase == TargetPhase);
		};
		AdvanceToPhase(1);
		AdvanceToPhase(2);
		FString State, Name, AddAI;
		TestTrue(TEXT("kurhaus final phase activates overdrive"),
			Crowd->GetActiveBossArenaInfo(State, Name, AddAI) && State == TEXT("overdrive"));
		CaptureAndResolve(2, 0.78f, 1.14f, 1.10f);
	}

	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossAddAITest, "WS2.Combat.Boss.AddAI",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossAddAITest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Player = World->SpawnActor<AWS2PlayerPawn>();
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd) ||
		!TestNotNull(TEXT("player"), Player))
	{
		World->DestroyWorld(false);
		return false;
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FBossDef* Kurhaus = Db.EnsureLoaded() ? Db.FindBoss(TEXT("kurhaus")) : nullptr;
	const WS2::FEnemyDef* Swarm = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("swarm")) : nullptr;
	if (!TestNotNull(TEXT("kurhaus"), Kurhaus) || !TestNotNull(TEXT("swarm"), Swarm))
	{
		World->DestroyWorld(false);
		return false;
	}
	Arena->Blocks.Reset();
	const FVector2D Center = Arena->GetCenter();
	Player->SetActorLocation(FVector(Center.X, Center.Y, 42.0));
	Player->MaxHp = 1000.f;
	Player->Hp = 1000.f;
	Player->bDown = false;
	Player->bInvulnerable = true;
	Crowd->Init(Arena, Player, nullptr);
	const float Dt = 0.1f;

	const auto SpawnAdd = [&](FName AddAI, const FVector2D& At) -> int32
	{
		const int32 Slot = Crowd->SpawnEnemy(*Swarm, At, false, true);
		if (Crowd->Enemies.IsValidIndex(Slot))
		{
			Crowd->Enemies[Slot].BossAddAI = AddAI;
			Crowd->Enemies[Slot].Pos = At;
			Crowd->RebuildGrid();
		}
		return Slot;
	};
	const auto StepAdd = [&](int32 Slot, const FVector2D& At)
	{
		Crowd->Enemies[Slot].Pos = At;
		Crowd->Enemies[Slot].Vel = FVector2D::ZeroVector;
		Crowd->Enemies[Slot].SlowTime = 0.f;
		Crowd->Enemies[Slot].SlowStrength = 0.f;
		Crowd->Enemies[Slot].ShockTime = 0.f;
		Crowd->RebuildGrid();
		Crowd->UpdateEnemies(Dt);
		return Crowd->Enemies[Slot].Pos - At;
	};

	// Plain chase baseline: no add AI keeps the authored speed.
	{
		Crowd->ResetForRun();
		const FVector2D Start = Center + FVector2D(-300.f, 0.f);
		const int32 Slot = SpawnAdd(NAME_None, Start);
		if (TestTrue(TEXT("baseline add spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			const float Speed = Crowd->Enemies[Slot].Speed;
			const FVector2D Delta = StepAdd(Slot, Start);
			TestTrue(TEXT("plain add chases the player at base speed"),
				BossArenaNearly(static_cast<float>(Delta.Size()), Speed * Dt, 0.1f) &&
				Delta.GetSafeNormal().Equals(FVector2D(1.f, 0.f), 0.01f));
		}
	}

	// Flanker: lateral orbit plus an inward pull outside its 390-unit ring.
	{
		Crowd->ResetForRun();
		const FVector2D Start = Center + FVector2D(-320.f, 0.f);
		const int32 Slot = SpawnAdd(FName(TEXT("flanker")), Start);
		if (TestTrue(TEXT("flanker spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			const float Speed = Crowd->Enemies[Slot].Speed;
			const FVector2D Chase(1.f, 0.f);
			const FVector2D Tangent(0.f, 1.f);
			const float Side = (Slot & 1) ? 1.f : -1.f;
			const float Radial = FMath::Clamp((320.f - 390.f) / 260.f, -1.f, 1.f);
			const FVector2D ExpectedDir = (Tangent * Side + Chase * Radial).GetSafeNormal();
			const FVector2D Delta = StepAdd(Slot, Start);
			TestTrue(TEXT("flanker follows its lateral orbit vector"),
				BossArenaNearly(static_cast<float>(FVector2D::Distance(Delta, ExpectedDir * Speed * 1.18f * Dt)), 0.f, 0.05f));
			TestTrue(TEXT("flanker moves sideways rather than straight at the player"),
				Delta.GetSafeNormal().Y * Side > 0.8f && FMath::Abs(Delta.Y) > FMath::Abs(Delta.X));
		}
	}

	// Orbiter: wider tangent circle with a slight inward steering and 1.04x speed.
	{
		Crowd->ResetForRun();
		const FVector2D Start = Center + FVector2D(-230.f, 0.f);
		const int32 Slot = SpawnAdd(FName(TEXT("orbiter")), Start);
		if (TestTrue(TEXT("orbiter spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			const float Speed = Crowd->Enemies[Slot].Speed;
			const FVector2D Chase(1.f, 0.f);
			const FVector2D Tangent(0.f, 1.f);
			const float Side = (Slot & 1) ? 1.f : -1.f;
			const float Radial = FMath::Clamp((230.f - 300.f) / 210.f, -1.f, 1.f);
			const FVector2D ExpectedDir = (Tangent * Side * 1.15f + Chase * Radial).GetSafeNormal();
			const FVector2D Delta = StepAdd(Slot, Start);
			TestTrue(TEXT("orbiter follows its orbit vector"),
				BossArenaNearly(static_cast<float>(FVector2D::Distance(Delta, ExpectedDir * Speed * 1.04f * Dt)), 0.f, 0.05f));
			TestTrue(TEXT("orbiter circles the player instead of charging"),
				Delta.GetSafeNormal().Y * Side > 0.8f && FMath::Abs(Delta.Y) > FMath::Abs(Delta.X));
		}
	}

	// Bomber: closes distance directly at 1.32x speed.
	{
		Crowd->ResetForRun();
		const FVector2D Start = Center + FVector2D(-300.f, 0.f);
		const int32 Slot = SpawnAdd(FName(TEXT("bomber")), Start);
		if (TestTrue(TEXT("bomber spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			const float Speed = Crowd->Enemies[Slot].Speed;
			const FVector2D Delta = StepAdd(Slot, Start);
			TestTrue(TEXT("bomber rushes the player at 1.32x speed"),
				BossArenaNearly(static_cast<float>(Delta.Size()), Speed * 1.32f * Dt, 0.1f) &&
				Delta.GetSafeNormal().Equals(FVector2D(1.f, 0.f), 0.01f));
		}
	}

	// Guardian: steps to the 185-unit guard point between boss and player.
	{
		Crowd->ResetForRun();
		const FVector2D PlayerPos = Center + FVector2D(450.f, 0.f);
		Player->SetActorLocation(FVector(PlayerPos.X, PlayerPos.Y, 42.0));
		const int32 BossSlot = Crowd->SpawnBoss(*Kurhaus, Center, 1.f, true, 1.f);
		if (TestTrue(TEXT("guardian-test boss spawned"), Crowd->Enemies.IsValidIndex(BossSlot)))
		{
			Crowd->Enemies[BossSlot].AbilityStunTime = 1000.f;
			Crowd->Enemies[BossSlot].FireTimer = 1000.f;
			Crowd->Enemies[BossSlot].BossAttack.Reset();
			const FVector2D GuardStart = Center + FVector2D(80.f, 200.f);
			const int32 GuardSlot = SpawnAdd(FName(TEXT("guardian")), GuardStart);
			if (TestTrue(TEXT("guardian spawned"), Crowd->Enemies.IsValidIndex(GuardSlot)))
			{
				const FVector2D GuardPoint = Center + (PlayerPos - Center).GetSafeNormal() * 185.f;
				const float Speed = Crowd->Enemies[GuardSlot].Speed;
				const FVector2D ExpectedDir = (GuardPoint - GuardStart).GetSafeNormal();
				const FVector2D Delta = StepAdd(GuardSlot, GuardStart);
				TestTrue(TEXT("guardian moves toward its guard point at 1.02x speed"),
					BossArenaNearly(static_cast<float>(FVector2D::Distance(Delta, ExpectedDir * Speed * 1.02f * Dt)), 0.f, 0.05f));
				for (int32 Tick = 0; Tick < 60; ++Tick)
				{
					Crowd->UpdateEnemies(0.05f);
				}
				const FVector2D GuardPos = Crowd->Enemies[GuardSlot].Pos;
				const FVector2D Axis = (PlayerPos - Center).GetSafeNormal();
				const FVector2D Lateral(-Axis.Y, Axis.X);
				const FVector2D FromBoss = GuardPos - Center;
				TestTrue(TEXT("guardian holds between boss and player"),
					FVector2D::Distance(GuardPos, GuardPoint) <= 45.f &&
					FVector2D::DotProduct(FromBoss, Axis) > 140.f &&
					FVector2D::DotProduct(FromBoss, Axis) < 230.f &&
					FMath::Abs(FVector2D::DotProduct(FromBoss, Lateral)) < 50.f);
				TestTrue(TEXT("guardian stays closer to the boss than to the player"),
					FVector2D::Distance(GuardPos, Center) < FVector2D::Distance(GuardPos, PlayerPos));
			}
		}
	}

	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossGuardianAuraTest, "WS2.Combat.Boss.GuardianAura",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossGuardianAuraTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Player = World->SpawnActor<AWS2PlayerPawn>();
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd) ||
		!TestNotNull(TEXT("player"), Player))
	{
		World->DestroyWorld(false);
		return false;
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FBossDef* Kurhaus = Db.EnsureLoaded() ? Db.FindBoss(TEXT("kurhaus")) : nullptr;
	const WS2::FEnemyDef* Swarm = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("swarm")) : nullptr;
	if (!TestNotNull(TEXT("kurhaus"), Kurhaus) || !TestNotNull(TEXT("swarm"), Swarm))
	{
		World->DestroyWorld(false);
		return false;
	}
	Arena->Blocks.Reset();
	const FVector2D Center = Arena->GetCenter();
	Player->SetActorLocation(FVector(Center.X, Center.Y, 42.0));
	Player->MaxHp = 1000.f;
	Player->Hp = 1000.f;
	Player->bInvulnerable = true;
	Crowd->Init(Arena, Player, nullptr);

	const int32 BossSlot = Crowd->SpawnBoss(*Kurhaus, Center, 1.f, true, 1.f, 0.f);
	const FVector2D NearPos = Center + FVector2D(280.f, 0.f);
	const FVector2D EdgePos = Center + FVector2D(439.f, 0.f);
	const FVector2D FarPos = Center + FVector2D(441.f, 0.f);
	const int32 NearSlot = Crowd->SpawnEnemy(*Swarm, NearPos, false, true);
	const int32 EdgeSlot = Crowd->SpawnEnemy(*Swarm, EdgePos, false, true);
	const int32 FarSlot = Crowd->SpawnEnemy(*Swarm, FarPos, false, true);
	if (!TestTrue(TEXT("guardian test fixtures spawned"),
		Crowd->Enemies.IsValidIndex(BossSlot) && Crowd->Enemies.IsValidIndex(NearSlot) &&
		Crowd->Enemies.IsValidIndex(EdgeSlot) && Crowd->Enemies.IsValidIndex(FarSlot)))
	{
		World->DestroyWorld(false);
		return false;
	}

	const auto ResetHealth = [&](int32 Slot, float Hp)
	{
		AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
		Enemy.MaxHp = Hp;
		Enemy.Hp = Hp;
		Enemy.Armor = 0.f;
		Enemy.Shield = 0.f;
		Enemy.MaxShield = 0.f;
		Enemy.AbilityMarkTime = 0.f;
		Enemy.bAlive = true;
	};
	const auto DealDamage = [&](int32 Slot) -> float
	{
		const float Before = Crowd->Enemies[Slot].Hp;
		Crowd->DamageEnemy(Slot, 100.f, false, FVector2D::ZeroVector, 0.f, FString(),
			0.f, 0.f, 0.f, 0.f, true, EWS2WeaponStyle::Brass, nullptr, nullptr, false, FString(), 0.f);
		return Before - Crowd->Enemies[Slot].Hp;
	};
	const float BossHp = Crowd->Enemies[BossSlot].MaxHp;
	ResetHealth(NearSlot, 1000.f);
	ResetHealth(EdgeSlot, 1000.f);
	ResetHealth(FarSlot, 1000.f);
	ResetHealth(BossSlot, BossHp);
	TestTrue(TEXT("near add takes full damage without a guardian"), BossArenaNearly(DealDamage(NearSlot), 100.f));
	TestTrue(TEXT("far add takes full damage without a guardian"), BossArenaNearly(DealDamage(FarSlot), 100.f));
	TestTrue(TEXT("boss takes full damage without a guardian"), BossArenaNearly(DealDamage(BossSlot), 100.f));

	const int32 GuardianSlot = Crowd->SpawnEnemy(*Swarm, Center + FVector2D(80.f, 0.f), false, true);
	if (!TestTrue(TEXT("guardian add spawned"), Crowd->Enemies.IsValidIndex(GuardianSlot)))
	{
		World->DestroyWorld(false);
		return false;
	}
	Crowd->Enemies[GuardianSlot].BossAddAI = FName(TEXT("guardian"));
	ResetHealth(GuardianSlot, 1000.f);

	ResetHealth(NearSlot, 1000.f);
	ResetHealth(EdgeSlot, 1000.f);
	ResetHealth(FarSlot, 1000.f);
	ResetHealth(BossSlot, BossHp);
	ResetHealth(GuardianSlot, 1000.f);
	TestTrue(TEXT("guardian shields a nearby add to 0.78x damage"), BossArenaNearly(DealDamage(NearSlot), 78.f));
	TestTrue(TEXT("guardian aura covers targets up to 360 units"), BossArenaNearly(DealDamage(EdgeSlot), 78.f));
	TestTrue(TEXT("guardian aura stops beyond 360 units"), BossArenaNearly(DealDamage(FarSlot), 100.f));
	TestTrue(TEXT("guardian shields the boss to 0.78x damage"), BossArenaNearly(DealDamage(BossSlot), 78.f));
	TestTrue(TEXT("guardian does not shield itself"), BossArenaNearly(DealDamage(GuardianSlot), 100.f));

	Crowd->Enemies[GuardianSlot].bAlive = false;
	Crowd->Enemies[GuardianSlot].Hp = 0.f;
	ResetHealth(NearSlot, 1000.f);
	ResetHealth(BossSlot, BossHp);
	TestTrue(TEXT("near add loses guardian protection after the guardian dies"), BossArenaNearly(DealDamage(NearSlot), 100.f));
	TestTrue(TEXT("boss loses guardian protection after the guardian dies"), BossArenaNearly(DealDamage(BossSlot), 100.f));

	World->DestroyWorld(false);
	return true;
}

#endif
