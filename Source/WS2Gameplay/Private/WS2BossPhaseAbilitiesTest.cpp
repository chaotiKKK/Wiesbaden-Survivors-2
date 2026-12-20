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
#include "WS2PackageTrace.h"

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

	// Wave-5 matrix (Docs/Fernkampf-Messung-20261219.md): only_bulwark_s shows
	// phase-1 bulwark extended Petra's phase 1; base_r/both_off_r show the
	// clamped phase-3 blink killed Bollwerk. Pin the data choice that removes it.
	const WS2::FBossDef* Bergbahn = Db.FindBoss(TEXT("bergbahn"));
	if (TestNotNull(TEXT("bergbahn boss data present"), Bergbahn) &&
		TestEqual(TEXT("bergbahn has three phases"), Bergbahn->Phases.Num(), 3))
	{
		TestTrue(TEXT("bergbahn phase 1 uses rally instead of bulwark"),
			WS2BossAbilities::Parse(Bergbahn->Phases[0].Ability) == WS2BossAbilities::EAbility::Rally);
		TestTrue(TEXT("bergbahn phase 2 uses mend"),
			WS2BossAbilities::Parse(Bergbahn->Phases[1].Ability) == WS2BossAbilities::EAbility::Mend);
		TestTrue(TEXT("bergbahn phase 3 uses blink"),
			WS2BossAbilities::Parse(Bergbahn->Phases[2].Ability) == WS2BossAbilities::EAbility::Blink);
	}

	// Blink landing helpers: flank first, safe distance enforced, no landing on the player.
	{
		const FVector2D PlayerPos = FVector2D(400.f, 400.f);
		const FVector2D FromPos = FVector2D(300.f, 400.f);
		const FVector2D Flank = WS2BossAbilities::BlinkTarget(PlayerPos, FromPos, 280.f, 1, 0);
		TestTrue(TEXT("first blink candidate is the flank at phase distance"),
			Nearly(static_cast<float>(Flank.X), 400.f, 0.5f) && Nearly(static_cast<float>(Flank.Y), 680.f, 0.5f));
		TestTrue(TEXT("blink landing accepts the full flank distance"),
			WS2BossAbilities::IsSafeBlinkLanding(Flank, PlayerPos, 280.f));
		TestTrue(TEXT("blink landing rejects a clamped point near the player"),
			!WS2BossAbilities::IsSafeBlinkLanding(PlayerPos + FVector2D(20.f, 20.f), PlayerPos, 280.f));
		TestTrue(TEXT("blink minimum landing distance is 120 or 75 percent of the phase distance"),
			Nearly(WS2BossAbilities::BlinkMinLandingDistance(340.f), 255.f, 0.01f) &&
			Nearly(WS2BossAbilities::BlinkMinLandingDistance(100.f), 120.f, 0.01f));
		TestTrue(TEXT("blink candidate angles cover both flanks and the far side"),
			WS2BossAbilities::BlinkCandidateDegrees(1, 0) == 90.f &&
			WS2BossAbilities::BlinkCandidateDegrees(1, 1) == -90.f &&
			WS2BossAbilities::BlinkCandidateDegrees(1, 6) == 180.f &&
			WS2BossAbilities::BlinkCandidateDegrees(-1, 0) == -90.f &&
			WS2BossAbilities::BlinkCandidateDegrees(1, 11) == 0.f &&
			WS2BossAbilities::BlinkCandidateDegrees(1, WS2BossAbilities::BlinkCandidateCount) == 0.f);
		TestTrue(TEXT("BossVolleyHitGuard is pinned to the 0.22 s literal"),
			WS2BossAbilities::BossVolleyHitGuard == 0.22f);
		TestTrue(TEXT("BlinkRetryDelay is pinned to the 1.5 s literal"),
			WS2BossAbilities::BlinkRetryDelay == 1.5f);
	}

	Arena->Blocks.Reset();
	const WS2::FArenaDef OriginalArenaDef = Arena->GetDef();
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
			TArray<FString> Captured;
			WS2PackageTrace::GCaptureLines = &Captured;
			Crowd->UpdateBoss(Enemy, Slot, 0.01f, PlayerPos);
			WS2PackageTrace::GCaptureLines = nullptr;
			const float ExpectedDistance = WS2BossAbilities::BlinkDistance(0);
			const float DistanceToPlayer = static_cast<float>(FVector2D::Distance(Enemy.Pos, PlayerPos));
			const FString* BlinkLine = Captured.FindByPredicate([](const FString& Line)
				{ return Line.Contains(TEXT("BOSS ABILITY boss=")) && Line.Contains(TEXT("ability=blink")); });
			if (TestNotNull(TEXT("blink ability trace line"), BlinkLine))
			{
				const auto ReadFloat = [](const FString& Line, const TCHAR* Key, float& Out)
				{
					const int32 At = Line.Find(Key, ESearchCase::CaseSensitive);
					if (At == INDEX_NONE)
					{
						return false;
					}
					Out = FCString::Atof(*Line.Mid(At + FCString::Strlen(Key)));
					return true;
				};
				float LoggedLanding = 0.f;
				float LoggedMinLanding = 0.f;
				TestTrue(TEXT("blink trace logs landingDistance"),
					ReadFloat(*BlinkLine, TEXT("landingDistance="), LoggedLanding));
				TestTrue(TEXT("blink trace logs minLanding"),
					ReadFloat(*BlinkLine, TEXT("minLanding="), LoggedMinLanding));
				TestTrue(TEXT("blink trace landingDistance matches the actual landing"),
					Nearly(LoggedLanding, DistanceToPlayer, 0.5f));
				TestTrue(TEXT("blink trace landingDistance respects minLanding"),
					LoggedLanding >= LoggedMinLanding - 0.5f);
			}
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

	// Blink in a corner: the flank target is clamped by the arena bounds, so the
	// ability rotates to a safe landing instead of jumping onto the player.
	{
		const int32 Slot = SpawnBossAtPhase(*Nerobahn, 0);
		if (TestTrue(TEXT("corner blink boss spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
			const FVector2D Extent = Arena->GetExtent();
			const FVector2D CornerPlayer(120.f, 120.f);
			PlacePlayerInArena(CornerPlayer);
			Enemy.Pos = FVector2D(420.f, 420.f);
			Enemy.Vel = FVector2D::ZeroVector;
			PrepareCast(Slot, 0.05f);
			const int32 CastsBefore = CurrentCasts();
			const FVector2D PlayerPos = Player->GetArenaPos();
			Crowd->UpdateBoss(Enemy, Slot, 0.01f, PlayerPos);
			const float ExpectedDistance = WS2BossAbilities::BlinkDistance(0);
			const float LandingDistance = static_cast<float>(FVector2D::Distance(Enemy.Pos, PlayerPos));
			TestTrue(TEXT("corner blink keeps the safe landing distance"),
				LandingDistance >= WS2BossAbilities::BlinkMinLandingDistance(ExpectedDistance) - 1.f);
			TestTrue(TEXT("corner blink stays inside the arena bounds"),
				Enemy.Pos.X >= Enemy.Radius && Enemy.Pos.X <= Extent.X - Enemy.Radius &&
				Enemy.Pos.Y >= Enemy.Radius && Enemy.Pos.Y <= Extent.Y - Enemy.Radius);
			TestEqual(TEXT("corner blink counts as an ability cast"), CurrentCasts(), CastsBefore + 1);
		}
	}

	// Blink with no safe landing: in a tiny arena every candidate is clamped
	// near the player, so the boss stays in place, retries after 1.5 s and
	// writes the skip marker to the trace.
	{
		const int32 Slot = SpawnBossAtPhase(*Nerobahn, 0);
		if (TestTrue(TEXT("skip blink boss spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			WS2::FArenaDef TinyDef;
			TinyDef.Id = TEXT("kurpark");
			TinyDef.W = 320.f;
			TinyDef.H = 320.f;
			Arena->Configure(TinyDef);
			Arena->Blocks.Reset();
			PlacePlayerInArena(FVector2D(160.f, 160.f));
			AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
			Enemy.Pos = FVector2D(300.f, 160.f);
			Enemy.Vel = FVector2D::ZeroVector;
			PrepareCast(Slot, 0.05f);
			const int32 CastsBefore = CurrentCasts();
			const FVector2D OldPos = Enemy.Pos;
			const FVector2D PlayerPos = Player->GetArenaPos();
			TestTrue(TEXT("skip test player stands in the tiny arena center"),
				Nearly(static_cast<float>(PlayerPos.X), 160.f, 1.f) &&
				Nearly(static_cast<float>(PlayerPos.Y), 160.f, 1.f));
			TArray<FString> Captured;
			WS2PackageTrace::GCaptureLines = &Captured;
			Crowd->UpdateBoss(Enemy, Slot, 0.01f, PlayerPos);
			WS2PackageTrace::GCaptureLines = nullptr;
			TestTrue(TEXT("unsafe blink leaves the boss position unchanged"),
				Nearly(static_cast<float>(FVector2D::Distance(Enemy.Pos, OldPos)), 0.f, 0.01f));
			TestTrue(TEXT("unsafe blink retries after 1.5 s"),
				Nearly(Enemy.BossAbilityTimer, 1.5f, 0.001f) &&
				WS2BossAbilities::BlinkRetryDelay == 1.5f);
			TestEqual(TEXT("unsafe blink is not counted as an ability cast"), CurrentCasts(), CastsBefore);
			const bool bSkipTraced = Captured.ContainsByPredicate([](const FString& Line)
				{ return Line.Contains(TEXT("ability=blink")) && Line.Contains(TEXT("skipped=no_safe_landing")); });
			TestTrue(TEXT("unsafe blink writes skipped=no_safe_landing to the trace"), bSkipTraced);
			if (!bSkipTraced)
			{
				for (const FString& Line : Captured)
				{
					AddInfo(Line);
				}
			}
			Arena->Configure(OriginalArenaDef);
			Arena->Blocks.Reset();
		}
	}

	// Boss volley burst guard: several fan shots hitting in the same frame deal
	// one hit only; the 0.22 s window runs on the projectile clock advanced by
	// UpdateEnemyProjectiles. After the hit at t=0.20 s the guard is still closed
	// 0.21 s later (t=0.41 s < 0.42 s) and open 0.02 s after that (t=0.43 s),
	// so the timing discriminates the 0.22 s window without writing private state.
	{
		TestTrue(TEXT("BossVolleyHitGuard is pinned to the 0.22 s literal"),
			WS2BossAbilities::BossVolleyHitGuard == 0.22f);
		Crowd->ResetForRun();
		PlacePlayerInArena(Center + FVector2D(300.f, 0.f));
		Player->MaxHp = 1000.f;
		Player->Hp = 1000.f;
		Player->Armor = 0.f;
		Player->DodgePct = 0.f;
		Player->bDown = false;
		Player->bInvulnerable = false;
		const FVector2D PlayerPos = Player->GetArenaPos();
		for (int32 ShotIndex = 0; ShotIndex < 3; ++ShotIndex)
		{
			Crowd->FireEnemyShot(PlayerPos + FVector2D(-40.f - ShotIndex * 6.f, 0.f), FVector2D(1.f, 0.f),
				300.f, 10.f, FLinearColor::White, 9.f, false, true);
		}
		const float Before = Player->Hp;
		Crowd->UpdateEnemyProjectiles(0.2f);
		TestTrue(TEXT("simultaneous boss volley shots deal one hit only"),
			Nearly(Before - Player->Hp, 15.f, 0.1f) && Crowd->EnemyProjectiles.IsEmpty());

		// 0.21 s after the hit: the next volley shot overlaps the player at the
		// end of the step but the guard still blocks and consumes it (0.41 s).
		const float HpAfterFirstVolley = Player->Hp;
		Crowd->FireEnemyShot(PlayerPos + FVector2D(-30.f, 0.f), FVector2D(1.f, 0.f),
			300.f, 10.f, FLinearColor::White, 9.f, false, true);
		Crowd->UpdateEnemyProjectiles(0.21f);
		TestTrue(TEXT("boss volley guard blocks 0.21 s after the hit"),
			Nearly(HpAfterFirstVolley - Player->Hp, 0.f, 0.001f) && Crowd->EnemyProjectiles.IsEmpty());

		// 0.02 s later (0.43 s): the window is open again and the next volley
		// shot lands, again only by advancing projectile time.
		Crowd->FireEnemyShot(PlayerPos + FVector2D(-30.f, 0.f), FVector2D(1.f, 0.f),
			300.f, 10.f, FLinearColor::White, 9.f, false, true);
		const float BeforeSecond = Player->Hp;
		Crowd->UpdateEnemyProjectiles(0.02f);
		TestTrue(TEXT("boss volley hits again 0.02 s after the blocked probe"),
			Nearly(BeforeSecond - Player->Hp, 15.f, 0.1f) && Crowd->EnemyProjectiles.IsEmpty());

		// Control: ordinary shots are not affected by the boss-volley guard and
		// both overlapping in the same frame deal damage.
		Crowd->ResetForRun();
		PlacePlayerInArena(Center + FVector2D(300.f, 0.f));
		Player->MaxHp = 1000.f;
		Player->Hp = 1000.f;
		Player->Armor = 0.f;
		Player->DodgePct = 0.f;
		Player->bDown = false;
		Player->bInvulnerable = false;
		const FVector2D ControlPos = Player->GetArenaPos();
		for (int32 ShotIndex = 0; ShotIndex < 2; ++ShotIndex)
		{
			Crowd->FireEnemyShot(ControlPos + FVector2D(-40.f - ShotIndex * 6.f, 0.f), FVector2D(1.f, 0.f),
				300.f, 10.f, FLinearColor::White, 9.f, false, false);
		}
		const float BeforeControl = Player->Hp;
		Crowd->UpdateEnemyProjectiles(0.2f);
		TestTrue(TEXT("ordinary shots in the same frame both hit"),
			Nearly(BeforeControl - Player->Hp, 30.f, 0.1f));
	}

	// Co-op order: a guarded player must not consume the volley shot before an
	// unguarded partner overlapping in the same frame is checked.
	{
		Crowd->ResetForRun();
		PlacePlayerInArena(Center + FVector2D(300.f, 0.f));
		AWS2PlayerPawn* Partner = World->SpawnActor<AWS2PlayerPawn>();
		if (TestNotNull(TEXT("co-op partner pawn"), Partner))
		{
			const FVector2D WorldPos = Arena->ArenaToWorld(Center + FVector2D(300.f, 0.f));
			Partner->SetActorLocation(FVector(WorldPos.X, WorldPos.Y, 42.0));
			for (AWS2PlayerPawn* Member : {Player, Partner})
			{
				Member->MaxHp = 1000.f;
				Member->Hp = 1000.f;
				Member->Armor = 0.f;
				Member->DodgePct = 0.f;
				Member->bDown = false;
				Member->bInvulnerable = false;
			}
			Crowd->AddPlayer(Partner);
			const FVector2D PlayerPos = Player->GetArenaPos();
			const FVector2D PartnerPos = Partner->GetArenaPos();
			TestTrue(TEXT("co-op partner stands at the shared hit point"),
				Nearly(static_cast<float>(FVector2D::Distance(PlayerPos, PartnerPos)), 0.f, 1.f));
			for (int32 ShotIndex = 0; ShotIndex < 2; ++ShotIndex)
			{
				Crowd->FireEnemyShot(PlayerPos + FVector2D(-40.f - ShotIndex * 6.f, 0.f), FVector2D(1.f, 0.f),
					300.f, 10.f, FLinearColor::White, 9.f, false, true);
			}
			const float PlayerBefore = Player->Hp;
			const float PartnerBefore = Partner->Hp;
			Crowd->UpdateEnemyProjectiles(0.2f);
			TestTrue(TEXT("first volley shot hits the first player"),
				Nearly(PlayerBefore - Player->Hp, 15.f, 0.1f));
			TestTrue(TEXT("guarded first player does not consume the shot before the unguarded partner"),
				Nearly(PartnerBefore - Partner->Hp, 15.f, 0.1f) && Crowd->EnemyProjectiles.IsEmpty());
			Crowd->RemovePlayer(Partner);
			World->DestroyActor(Partner);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossAbilityPresentationTest, "WS2.Combat.Boss.AbilityPresentation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossAbilityPresentationTest::RunTest(const FString& Parameters)
{
	using namespace WS2BossAbilities;
	// HUD and toast copy: every supported ability names its mechanic and effect.
	const TArray<EAbility> Supported = { EAbility::Bulwark, EAbility::Mend, EAbility::Blink, EAbility::Rally };
	for (const EAbility Ability : Supported)
	{
		const FString Effect = EffectText(Ability);
		const FString CastToast = ToastText(Ability, false);
		const FString PhaseToast = ToastText(Ability, true);
		TestTrue(*FString::Printf(TEXT("%s has a non-empty effect text"), Key(Ability)), !Effect.IsEmpty());
		TestTrue(*FString::Printf(TEXT("%s cast toast names ability and effect"), Key(Ability)),
			CastToast.Contains(DisplayName(Ability)) && CastToast.Contains(Effect));
		TestTrue(*FString::Printf(TEXT("%s phase toast names ability and effect"), Key(Ability)),
			PhaseToast.Contains(TEXT("NEUE PHASE")) && PhaseToast.Contains(DisplayName(Ability)) && PhaseToast.Contains(Effect));
	}
	TestEqual(TEXT("shield HUD line shows percent"), ShieldHudText(0.5f), FString(TEXT("SCHILD 50 %")));
	TestTrue(TEXT("shield HUD line hides at zero"), ShieldHudText(0.f).IsEmpty());
	TestEqual(TEXT("shield ring fills all segments at full"), WS2BossShieldVisual::FilledSegments(1.f), WS2BossShieldVisual::RingSegments);
	TestEqual(TEXT("shield ring is empty at zero"), WS2BossShieldVisual::FilledSegments(0.f), 0);

	// Shared shield visual state machine: active start pulse, cast pulse and break end.
	{
		WS2BossShieldVisual::FState State;
		const WS2BossShieldVisual::FFrame Start = WS2BossShieldVisual::Advance(State, 0.57f, 0, 0, 10.0);
		TestTrue(TEXT("first active shield frame is visible with a start pulse"), Start.bActive && Start.bPulseEdge && Start.Pulse > 0.99f);
		const WS2BossShieldVisual::FFrame Decay = WS2BossShieldVisual::Advance(State, 0.57f, 0, 0, 10.1);
		TestTrue(TEXT("shield pulse decays without a new edge"), !Decay.bPulseEdge && Decay.Pulse > 0.80f && Decay.Pulse < 1.f);
		const WS2BossShieldVisual::FFrame Pulse = WS2BossShieldVisual::Advance(State, 0.79f, 1, 0, 10.2);
		TestTrue(TEXT("pulse serial restarts the pulse and tracks the new fill"), Pulse.bPulseEdge && Pulse.Pulse > 0.99f && Nearly(Pulse.Pct, 0.79f, 0.001f));
		const WS2BossShieldVisual::FFrame PulseDone = WS2BossShieldVisual::Advance(State, 0.79f, 1, 0, 10.9);
		TestTrue(TEXT("pulse ends within PulseDuration"), FMath::IsNearlyZero(PulseDone.Pulse, 0.001f));
		const WS2BossShieldVisual::FFrame Break = WS2BossShieldVisual::Advance(State, 0.f, 1, 1, 11.0);
		TestTrue(TEXT("break serial starts the visible end burst and hides the active ring"), Break.bBreakEdge && !Break.bActive && Break.Break > 0.99f);
		const WS2BossShieldVisual::FFrame BreakDone = WS2BossShieldVisual::Advance(State, 0.f, 1, 1, 11.8);
		TestTrue(TEXT("break burst ends within BreakDuration"), FMath::IsNearlyZero(BreakDone.Break, 0.001f));
	}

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
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!Db.EnsureLoaded())
	{
		AddError(TEXT("Could not load the game database"));
		World->DestroyWorld(false);
		return false;
	}
	const WS2::FBossDef* Kurhaus = Db.FindBoss(TEXT("kurhaus"));
	const WS2::FBossDef* Kochbrunnen = Db.FindBoss(TEXT("kochbrunnen"));
	if (!TestNotNull(TEXT("kurhaus"), Kurhaus) || !TestNotNull(TEXT("kochbrunnen"), Kochbrunnen) ||
		Kochbrunnen->Phases.Num() < 2)
	{
		World->DestroyWorld(false);
		return false;
	}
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
	Player->bInvulnerable = true;
	Crowd->Init(Arena, Player, nullptr);

	// Bulwark HUD state, announcements, replicated snapshot and break end.
	Crowd->ResetForRun();
	PlacePlayerInArena(Center + FVector2D(300.f, 0.f));
	const int32 Slot = Crowd->SpawnBoss(*Kurhaus, Center, 1.f, true, 1.f);
	if (TestTrue(TEXT("kurhaus spawned"), Crowd->Enemies.IsValidIndex(Slot)))
	{
		AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
		TArray<AWS2Crowd::FBossAbilityAnnouncement> Announcements;
		Crowd->DrainBossAbilityAnnouncements(Announcements);
		TestTrue(TEXT("phase start announces the ability"), Announcements.Num() >= 1 &&
			Announcements.Last().Ability == EAbility::Bulwark && Announcements.Last().bPhaseStart);
		if (!Announcements.IsEmpty())
		{
			const FString PhaseToast = ToastText(Announcements.Last().Ability, Announcements.Last().bPhaseStart);
			TestTrue(TEXT("phase start toast has name and effect"),
				PhaseToast.Contains(TEXT("SCHILDWALL")) && PhaseToast.Contains(TEXT("Schild absorbiert")));
		}
		FString Key, Name, Effect;
		float ShieldPct = 0.f;
		TestTrue(TEXT("active boss ability is exposed for the HUD"), Crowd->GetActiveBossAbility(Key, Name, Effect, ShieldPct));
		TestEqual(TEXT("active ability key"), Key, FString(TEXT("bulwark")));
		TestEqual(TEXT("active ability name"), Name, FString(TEXT("SCHILDWALL")));
		TestTrue(TEXT("active ability effect"), Effect.Contains(TEXT("Schild absorbiert")));
		TestTrue(TEXT("initial shield fraction matches the phase start"),
			Nearly(ShieldPct, WS2BossAbilities::BulwarkFraction(0) / WS2BossAbilities::BulwarkMaxFraction(0), 0.01f));

		Crowd->UpdateNetSnapshot();
		const auto FindRow = [Crowd](uint64 Life) -> const FWS2NetEnemy*
		{
			for (const FWS2NetEnemy& Row : Crowd->NetEnemies.Rows)
			{
				if (Row.Life == Life) return &Row;
			}
			return nullptr;
		};
		const FWS2NetEnemy* Row = FindRow(Enemy.Life);
		if (TestNotNull(TEXT("boss row in the replicated snapshot"), Row))
		{
			TestTrue(TEXT("snapshot carries the active shield"), Row->ShieldPct > 0 && Row->ShieldPulseSerial == 0 && Row->ShieldBreakSerial == 0);
		}

		const float ShieldBeforePulse = ShieldPct;
		Enemy.BossAbilityTimer = 0.f;
		Enemy.FireTimer = 10.f;
		Enemy.BossAttack.Reset();
		Enemy.ActiveBossCharge.Reset();
		Crowd->DrainBossAbilityAnnouncements(Announcements);
		Crowd->UpdateBoss(Enemy, Slot, 0.01f, Player->GetArenaPos());
		TestEqual(TEXT("bulwark pulse increments the visual pulse serial"), static_cast<int32>(Enemy.ShieldPulseSerial), 1);
		Crowd->DrainBossAbilityAnnouncements(Announcements);
		TestTrue(TEXT("pulse announces a cast"), Announcements.Num() >= 1 &&
			Announcements.Last().Ability == EAbility::Bulwark && !Announcements.Last().bPhaseStart);
		if (!Announcements.IsEmpty())
		{
			const FString CastToast = ToastText(Announcements.Last().Ability, Announcements.Last().bPhaseStart);
			TestTrue(TEXT("cast toast has name and effect"),
				CastToast.Contains(TEXT("SCHILDWALL")) && CastToast.Contains(TEXT("Schild absorbiert")) && CastToast.Contains(TEXT("Puls +6 %")));
		}
		TestTrue(TEXT("active ability shield fraction rises with the pulse"),
			Crowd->GetActiveBossAbility(Key, Name, Effect, ShieldPct) && ShieldPct > ShieldBeforePulse + 0.1f);
		Crowd->UpdateNetSnapshot();
		Row = FindRow(Enemy.Life);
		if (TestNotNull(TEXT("boss row after pulse"), Row))
		{
			TestTrue(TEXT("snapshot shield rises with the pulse"), Row->ShieldPct > 0 && Row->ShieldPulseSerial == 1);
		}

		const float ShieldToBreak = Enemy.Shield;
		Crowd->DamageEnemy(Slot, ShieldToBreak + 1.f, false, FVector2D::ZeroVector, 0.f, FString(),
			0.f, 0.f, 0.f, 0.f, true, EWS2WeaponStyle::Brass, nullptr, nullptr, false, FString(), 0.f);
		TestTrue(TEXT("breaking the shield ends it before HP"), FMath::IsNearlyZero(Enemy.Shield, 0.01f));
		TestEqual(TEXT("breaking the shield increments the break serial"), static_cast<int32>(Enemy.ShieldBreakSerial), 1);
		Crowd->UpdateNetSnapshot();
		Row = FindRow(Enemy.Life);
		if (TestNotNull(TEXT("boss row after break"), Row))
		{
			TestTrue(TEXT("snapshot ends the shield and keeps the break serial"), Row->ShieldPct == 0 && Row->ShieldBreakSerial == 1);
		}
		TestTrue(TEXT("ability stays named after the shield breaks"), Crowd->GetActiveBossAbility(Key, Name, Effect, ShieldPct) &&
			Name == TEXT("SCHILDWALL") && ShieldPct <= 0.001f);
		TestTrue(TEXT("HUD hides the shield line at zero"), ShieldHudText(ShieldPct).IsEmpty());
	}

	// A phase transition ends an active shield and switches the HUD ability.
	{
		Crowd->ResetForRun();
		PlacePlayerInArena(Center + FVector2D(300.f, 0.f));
		Player->Hp = Player->MaxHp;
		Player->bDown = false;
		Player->bInvulnerable = true;
		const int32 PhaseSlot = Crowd->SpawnBoss(*Kochbrunnen, Center, 1.f, true, 1.f);
		if (TestTrue(TEXT("kochbrunnen spawned"), Crowd->Enemies.IsValidIndex(PhaseSlot)))
		{
			AWS2Crowd::FEnemy& Target = Crowd->Enemies[PhaseSlot];
			TestTrue(TEXT("kochbrunnen starts with a shield"), Target.Shield > 0.f);
			Target.Hp = Target.MaxHp * Kochbrunnen->Phases[1].At - 0.5f;
			Target.FireTimer = 10.f;
			Target.BossAttack.Reset();
			Target.ActiveBossCharge.Reset();
			Crowd->UpdateEnemies(0.01f);
			TestTrue(TEXT("phase change ends the old shield and records a break"),
				Target.Shield <= 0.001f && Target.ShieldBreakSerial >= 1);
			const EAbility NextAbility = Parse(Kochbrunnen->Phases[1].Ability);
			FString Key, Name, Effect;
			float ShieldPct = 1.f;
			TestTrue(TEXT("phase change updates the active ability"), Crowd->GetActiveBossAbility(Key, Name, Effect, ShieldPct));
			TestEqual(TEXT("phase change HUD name"), Name, FString(DisplayName(NextAbility)));
			TestTrue(TEXT("non-bulwark phase has no shield percentage"), ShieldPct <= 0.001f);
		}
	}

	// The replicated HUD state carries the ability name, effect and shield fraction.
	{
		Net->bBossAlive = true;
		Net->BossAbilityName = TEXT("SCHILDWALL");
		Net->BossAbilityEffect = TEXT("Schild absorbiert · Puls +6 %");
		Net->BossShieldPct = 0.57f;
		FWS2RunState Hud;
		Net->BuildHudState(0, Hud);
		TestEqual(TEXT("replicated HUD ability name"), Hud.BossAbilityName, FString(TEXT("SCHILDWALL")));
		TestEqual(TEXT("replicated HUD ability effect"), Hud.BossAbilityEffect, FString(TEXT("Schild absorbiert · Puls +6 %")));
		TestTrue(TEXT("replicated HUD shield fraction"), Nearly(Hud.BossShieldPct, 0.57f, 0.001f));
	}

	World->DestroyWorld(false);
	return true;
}

#endif
