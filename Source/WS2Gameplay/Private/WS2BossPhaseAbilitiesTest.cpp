#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "UObject/UnrealType.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2BossAbilities.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PlayerPawn.h"

namespace
{
	bool Nearly(float A, float B, float Tolerance = 0.05f)
	{
		return FMath::Abs(A - B) <= Tolerance;
	}

	void SetBossTestGameModeObjectProperty(AWS2GameMode* Mode, const TCHAR* Name, UObject* Value)
	{
		if (FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Mode->GetClass(), FName(Name)))
		{
			Property->SetObjectPropertyValue_InContainer(Mode, Value);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossPhaseAbilitiesTest, "WS2.Combat.Boss.PhaseAbilities",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossPhaseAbilitiesTest::RunTest(const FString& Parameters)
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
	SetBossTestGameModeObjectProperty(Mode, TEXT("Arena"), Arena);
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
		!TestNotNull(TEXT("swarm"), Swarm) || Kurhaus->Phases.Num() < 3 || Nerobahn->Phases.Num() < 2)
	{
		World->DestroyWorld(false);
		return false;
	}

	// Data and helper contract: every boss phase names a supported ability and
	// each boss uses three different mechanics.
	const TArray<WS2BossAbilities::EAbility> Supported = {
		WS2BossAbilities::EAbility::Bulwark,
		WS2BossAbilities::EAbility::Mend,
		WS2BossAbilities::EAbility::Blink,
		WS2BossAbilities::EAbility::Rally
	};
	TMap<uint8, int32> AbilityCounts;
	int32 PhaseCount = 0;
	for (const WS2::FBossDef& BossDef : Db.Bosses)
	{
		TestTrue(*FString::Printf(TEXT("%s has three phases"), *BossDef.Id), BossDef.Phases.Num() == 3);
		TArray<WS2BossAbilities::EAbility> Distinct;
		for (const WS2::FBossPhase& Phase : BossDef.Phases)
		{
			++PhaseCount;
			const WS2BossAbilities::EAbility Ability = WS2BossAbilities::Parse(Phase.Ability);
			TestTrue(*FString::Printf(TEXT("%s phase %d has a supported ability (%s)"),
				*BossDef.Id, PhaseCount, *Phase.Ability), WS2BossAbilities::IsSupported(Ability));
			TestTrue(*FString::Printf(TEXT("%s phase %d has ability key and display name"),
				*BossDef.Id, PhaseCount),
				!FString(WS2BossAbilities::Key(Ability)).IsEmpty() &&
				!FString(WS2BossAbilities::DisplayName(Ability)).IsEmpty());
			TestTrue(*FString::Printf(TEXT("%s phase %d ability cooldown and delay are positive"),
				*BossDef.Id, PhaseCount),
				WS2BossAbilities::Cooldown(Ability, 0) > 0.f && WS2BossAbilities::InitialDelay(Ability, 0) > 0.f);
			AbilityCounts.FindOrAdd(static_cast<uint8>(Ability))++;
			Distinct.AddUnique(Ability);
		}
		TestTrue(*FString::Printf(TEXT("%s uses three different phase abilities"), *BossDef.Id),
			Distinct.Num() == 3);
	}
	TestTrue(TEXT("boss phase data is present"), PhaseCount > 0);
	for (const WS2BossAbilities::EAbility Ability : Supported)
	{
		TestTrue(*FString::Printf(TEXT("boss ability %s appears in boss data"), WS2BossAbilities::Key(Ability)),
			AbilityCounts.FindRef(static_cast<uint8>(Ability)) > 0);
	}
	TestTrue(TEXT("parse trims and lowercases ability keys"),
		WS2BossAbilities::Parse(TEXT(" BULWARK ")) == WS2BossAbilities::EAbility::Bulwark);
	TestTrue(TEXT("unknown ability falls back to none"),
		WS2BossAbilities::Parse(TEXT("unknown")) == WS2BossAbilities::EAbility::None);
	TestEqual(TEXT("none key"), FString(WS2BossAbilities::Key(WS2BossAbilities::EAbility::None)), FString(TEXT("none")));

	Arena->Blocks.Reset();
	const FVector2D Center = Arena->GetCenter();
	const auto PlacePlayerInArena = [Arena, Player](const FVector2D& ArenaPos)
	{
		const FVector2D WorldPos = Arena->ArenaToWorld(ArenaPos);
		Player->SetActorLocation(FVector(WorldPos.X, WorldPos.Y, 42.0));
	};
	PlacePlayerInArena(Center + FVector2D(300.f, 0.f));
	Player->MaxHp = 1000.f;
	Player->Hp = 1000.f;
	Player->Armor = 0.f;
	Player->DodgePct = 0.f;
	Player->bDown = false;
	Player->bInvulnerable = true;
	Crowd->Init(Arena, Player, nullptr);

	const auto SpawnBossAtPhase = [&](const WS2::FBossDef& BossDef, int32 PhaseIndex) -> int32
	{
		Crowd->ResetForRun();
		PlacePlayerInArena(Center + FVector2D(300.f, 0.f));
		Player->Hp = Player->MaxHp;
		Player->bDown = false;
		Player->bInvulnerable = true;
		const int32 Slot = Crowd->SpawnBoss(BossDef, Center, 1.f, true, 1.f);
		if (Slot == INDEX_NONE)
		{
			return INDEX_NONE;
		}
		for (int32 Current = 0; Current < PhaseIndex; ++Current)
		{
			AWS2Crowd::FEnemy& BossEnemy = Crowd->Enemies[Slot];
			BossEnemy.Hp = BossEnemy.MaxHp * BossDef.Phases[Current + 1].At - 0.5f;
			BossEnemy.FireTimer = 10.f;
			BossEnemy.BossAttack.Reset();
			BossEnemy.ActiveBossCharge.Reset();
			Crowd->UpdateEnemies(0.01f);
		}
		return Slot;
	};
	const auto PrepareCast = [&](int32 Slot, float FireTimer = 10.f)
	{
		AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
		Enemy.BossAbilityTimer = 0.f;
		Enemy.FireTimer = FireTimer;
		Enemy.BossAttack.Reset();
		Enemy.ActiveBossCharge.Reset();
	};
	const auto CurrentCasts = [&]() -> int32
	{
		const TArray<AWS2Crowd::FBossRuntime>& Runtimes = Crowd->GetBossRuntimes();
		return Runtimes.IsEmpty() ? 0 : Runtimes.Last().AbilityCasts;
	};

	// Runtime phase log and HUD task for each boss and phase.
	for (const WS2::FBossDef& BossDef : Db.Bosses)
	{
		Crowd->ResetForRun();
		PlacePlayerInArena(Center + FVector2D(300.f, 0.f));
		Player->Hp = Player->MaxHp;
		Player->bDown = false;
		Player->bInvulnerable = true;
		const int32 RuntimeSlot = Crowd->SpawnBoss(BossDef, Center, 1.f, true, 1.f);
		if (!TestTrue(*FString::Printf(TEXT("%s spawned"), *BossDef.Id), Crowd->Enemies.IsValidIndex(RuntimeSlot)))
		{
			continue;
		}
		for (int32 PhaseIndex = 0; PhaseIndex < BossDef.Phases.Num(); ++PhaseIndex)
		{
			if (PhaseIndex > 0)
			{
				AWS2Crowd::FEnemy& BossEnemy = Crowd->Enemies[RuntimeSlot];
				BossEnemy.Hp = BossEnemy.MaxHp * BossDef.Phases[PhaseIndex].At - 0.5f;
				BossEnemy.FireTimer = 10.f;
				BossEnemy.BossAttack.Reset();
				BossEnemy.ActiveBossCharge.Reset();
				Crowd->UpdateEnemies(0.01f);
			}
			const WS2BossAbilities::EAbility ExpectedAbility = WS2BossAbilities::Parse(BossDef.Phases[PhaseIndex].Ability);
			const TArray<AWS2Crowd::FBossRuntime>& Runtimes = Crowd->GetBossRuntimes();
			const bool bRuntimeMatches = !Runtimes.IsEmpty() &&
				Runtimes.Last().PhaseAbilities.Num() == PhaseIndex + 1 &&
				Runtimes.Last().PhaseAbilities.Last() == ExpectedAbility;
			TestTrue(*FString::Printf(TEXT("%s phase %d records ability in its runtime log"),
				*BossDef.Id, PhaseIndex + 1), bRuntimeMatches);
			FString Task, Counter;
			const bool bTask = Crowd->GetActiveBossTask(Task, Counter);
			TestTrue(*FString::Printf(TEXT("%s phase %d HUD task includes ability %s"),
				*BossDef.Id, PhaseIndex + 1, WS2BossAbilities::DisplayName(ExpectedAbility)),
				bTask && Task.StartsWith(BossDef.Phases[PhaseIndex].Task) &&
				Task.Contains(FString(WS2BossAbilities::DisplayName(ExpectedAbility))));
		}
	}

	// Bulwark: phase start grants a shield, damage drains the shield before HP,
	// and a pulse restores up to the cap.
	{
		const int32 Slot = SpawnBossAtPhase(*Kurhaus, 0);
		if (TestTrue(TEXT("bulwark boss spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
			const float ExpectedShield = Enemy.MaxHp * WS2BossAbilities::BulwarkFraction(0);
			const float ExpectedMaxShield = Enemy.MaxHp * WS2BossAbilities::BulwarkMaxFraction(0);
			TestTrue(TEXT("bulwark phase starts with a partial shield"), Nearly(Enemy.Shield, ExpectedShield, 0.1f));
			TestTrue(TEXT("bulwark phase sets the shield cap"), Nearly(Enemy.MaxShield, ExpectedMaxShield, 0.1f));
			const float HpBefore = Enemy.Hp;
			const float ShieldBefore = Enemy.Shield;
			Crowd->DamageEnemy(Slot, 40.f, false, FVector2D::ZeroVector, 0.f, FString(),
				0.f, 0.f, 0.f, 0.f, true, EWS2WeaponStyle::Brass, nullptr, nullptr, false, FString(), 0.f);
			TestTrue(TEXT("bulwark shield absorbs damage before HP"),
				Nearly(Enemy.Shield, ShieldBefore - 40.f, 0.1f) && Nearly(Enemy.Hp, HpBefore, 0.01f));
			PrepareCast(Slot);
			const int32 CastsBefore = CurrentCasts();
			const float PulseBase = Enemy.Shield;
			Crowd->UpdateBoss(Enemy, Slot, 0.01f, Player->GetArenaPos());
			const float PulseExpected = FMath::Min(Enemy.MaxShield, PulseBase + Enemy.MaxHp * WS2BossAbilities::BulwarkPulseFraction);
			TestTrue(TEXT("bulwark pulse restores shield up to the cap"),
				Nearly(Enemy.Shield, PulseExpected, 0.1f) && Enemy.Shield <= Enemy.MaxShield + 0.1f);
			TestEqual(TEXT("bulwark pulse counts as an ability cast"), CurrentCasts(), CastsBefore + 1);
			TestTrue(TEXT("bulwark pulse resets its cooldown"), Enemy.BossAbilityTimer > 1.f);
		}
	}

	// Mend: heals the boss and a nearby add, and publishes a heal cue.
	{
		const int32 Slot = SpawnBossAtPhase(*Nerobahn, 1);
		if (TestTrue(TEXT("mend boss spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			const int32 AddSlot = Crowd->SpawnEnemy(*Swarm, Center + FVector2D(120.f, 0.f), false, true);
			if (TestTrue(TEXT("mend add spawned"), Crowd->Enemies.IsValidIndex(AddSlot)))
			{
				AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
				AWS2Crowd::FEnemy& Add = Crowd->Enemies[AddSlot];
				Enemy.Hp = Enemy.MaxHp - 400.f;
				Add.Hp = 10.f;
				PrepareCast(Slot);
				const int32 CastsBefore = CurrentCasts();
				const int32 CuesBefore = Crowd->HealCues.Num();
				const float BossHpBefore = Enemy.Hp;
				const float AddHpBefore = Add.Hp;
				Crowd->UpdateBoss(Enemy, Slot, 0.01f, Player->GetArenaPos());
				const float ExpectedAmount = WS2BossAbilities::MendAmount(Enemy.MaxHp, 1);
				const float ExpectedBossHp = FMath::Min(Enemy.MaxHp, BossHpBefore + ExpectedAmount);
				const float ExpectedAddHp = FMath::Min(Add.MaxHp, AddHpBefore + ExpectedAmount);
				TestTrue(TEXT("mend heals the boss by the phase amount"), Nearly(Enemy.Hp, ExpectedBossHp, 0.1f));
				TestTrue(TEXT("mend heals a nearby add"), Nearly(Add.Hp, ExpectedAddHp, 0.1f) && Add.Hp > AddHpBefore);
				TestTrue(TEXT("mend publishes a visible heal cue"), Crowd->HealCues.Num() > CuesBefore);
				TestTrue(TEXT("mend sets the boss heal pose timestamp"), Enemy.HealPoseUntil > 0.0);
				TestEqual(TEXT("mend counts as an ability cast"), CurrentCasts(), CastsBefore + 1);
			}
		}
	}

	// Blink: teleports to the player's flank, respects arena bounds and holds
	// the next attack back for the escape window.
	{
		const int32 Slot = SpawnBossAtPhase(*Nerobahn, 0);
		if (TestTrue(TEXT("blink boss spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
			PrepareCast(Slot, 0.05f);
			const int32 CastsBefore = CurrentCasts();
			const FVector2D OldPos = Enemy.Pos;
			const FVector2D PlayerPos = Player->GetArenaPos();
			Crowd->UpdateBoss(Enemy, Slot, 0.01f, PlayerPos);
			const float ExpectedDistance = WS2BossAbilities::BlinkDistance(0);
			const float DistanceToPlayer = static_cast<float>(FVector2D::Distance(Enemy.Pos, PlayerPos));
			TestTrue(TEXT("blink moves the boss a meaningful distance"),
				FVector2D::Distance(OldPos, Enemy.Pos) > 100.f);
			TestTrue(TEXT("blink lands on the player flank at the phase distance"),
				Nearly(DistanceToPlayer, ExpectedDistance, 6.f));
			TestTrue(TEXT("blink stays inside the arena bounds"),
				Enemy.Pos.X >= Enemy.Radius && Enemy.Pos.X <= Arena->GetExtent().X - Enemy.Radius &&
				Enemy.Pos.Y >= Enemy.Radius && Enemy.Pos.Y <= Arena->GetExtent().Y - Enemy.Radius);
			TestTrue(TEXT("blink holds the next attack for the escape window"),
				Enemy.FireTimer >= WS2BossAbilities::BlinkFireDelay - 0.02f && !Enemy.BossAttack.IsValid());
			TestEqual(TEXT("blink counts as an ability cast"), CurrentCasts(), CastsBefore + 1);
		}
	}

	// Rally: nearby adds gain a visible haste buff and move faster; a far add
	// outside the radius stays untouched.
	{
		const int32 Slot = SpawnBossAtPhase(*Kurhaus, 1);
		if (TestTrue(TEXT("rally boss spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			const FVector2D NearPos = Center + FVector2D(-450.f, 0.f);
			const FVector2D FarPos = Center + FVector2D(0.f, 700.f);
			const int32 NearSlot = Crowd->SpawnEnemy(*Swarm, NearPos, false, true);
			const int32 FarSlot = Crowd->SpawnEnemy(*Swarm, FarPos, false, true);
			if (TestTrue(TEXT("rally adds spawned"), Crowd->Enemies.IsValidIndex(NearSlot) && Crowd->Enemies.IsValidIndex(FarSlot)))
			{
				AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
				PrepareCast(Slot);
				const int32 CastsBefore = CurrentCasts();
				Crowd->UpdateBoss(Enemy, Slot, 0.01f, Player->GetArenaPos());
				const float ExpectedDuration = WS2BossAbilities::RallyDuration(1);
				const float ExpectedMultiplier = WS2BossAbilities::RallyHasteMultiplier(1);
				TestTrue(TEXT("rally hastes a nearby add"),
					Crowd->Enemies[NearSlot].HasteTime > 0.f &&
					Nearly(Crowd->Enemies[NearSlot].HasteTime, ExpectedDuration, 0.05f) &&
					Nearly(Crowd->Enemies[NearSlot].HasteMul, ExpectedMultiplier, 0.001f));
				TestTrue(TEXT("rally leaves an add outside its radius untouched"),
					Crowd->Enemies[FarSlot].HasteTime == 0.f && Crowd->Enemies[FarSlot].HasteMul == 1.f);
				TestEqual(TEXT("rally counts as an ability cast"), CurrentCasts(), CastsBefore + 1);

				PlacePlayerInArena(Center + FVector2D(400.f, 0.f));
				AWS2Crowd::FEnemy& Near = Crowd->Enemies[NearSlot];
				const float NearSpeed = Near.Speed;
				Near.Pos = NearPos;
				Near.Vel = FVector2D::ZeroVector;
				Near.SlowTime = 0.f;
				Near.SlowStrength = 0.f;
				Near.ShockTime = 0.f;
				Near.AbilityStunTime = 0.f;
				Crowd->Enemies[Slot].FireTimer = 10.f;
				Crowd->Enemies[Slot].BossAbilityTimer = 10.f;
				Crowd->RebuildGrid();
				Crowd->UpdateEnemies(0.1f);
				const float Step = static_cast<float>(FVector2D::Distance(NearPos, Crowd->Enemies[NearSlot].Pos));
				// Kurhaus phase 2 also runs the slow arena state (+12 % add speed).
				TestTrue(TEXT("rallied add moves at its hasted speed"),
					Nearly(Step, NearSpeed * 1.12f * ExpectedMultiplier * 0.1f, 0.6f));
				TestTrue(TEXT("rally haste duration ticks down"), Crowd->Enemies[NearSlot].HasteTime < ExpectedDuration);
			}
		}
	}

	// Stun pauses the ability clock and the cast until the stun ends.
	{
		const int32 Slot = SpawnBossAtPhase(*Kurhaus, 0);
		if (TestTrue(TEXT("stun boss spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
			const float InitialShield = Enemy.Shield;
			const int32 CastsBefore = CurrentCasts();
			PrepareCast(Slot);
			Enemy.AbilityStunTime = 0.5f;
			Crowd->UpdateEnemies(0.05f);
			TestEqual(TEXT("stun prevents an ability cast"), CurrentCasts(), CastsBefore);
			TestTrue(TEXT("stun freezes the ability timer"), Nearly(Enemy.BossAbilityTimer, 0.f, 0.001f));
			TestTrue(TEXT("stun prevents a shield pulse"), Nearly(Enemy.Shield, InitialShield, 0.01f));

			Enemy.AbilityStunTime = 0.f;
			PrepareCast(Slot);
			Crowd->UpdateEnemies(0.05f);
			TestEqual(TEXT("ability casts after the stun ends"), CurrentCasts(), CastsBefore + 1);
			TestTrue(TEXT("ability timer restarts after the stun"), Enemy.BossAbilityTimer > 1.f);
			TestTrue(TEXT("shield pulse landed after the stun"), Enemy.Shield > InitialShield);
		}
	}

	World->DestroyWorld(false);
	return true;
}

#endif
