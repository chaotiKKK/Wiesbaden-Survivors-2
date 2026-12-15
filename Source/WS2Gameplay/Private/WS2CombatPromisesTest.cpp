#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"

namespace
{
	UWorld* MakePromiseTestWorld()
	{
		return UWorld::CreateWorld(EWorldType::Game, false);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SignalHierarchyTest, "WS2.Combat.WeaponFx.SignalHierarchy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SignalHierarchyTest::RunTest(const FString& Parameters)
{
	UWorld* World = MakePromiseTestWorld();
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd))
	{
		World->DestroyWorld(false);
		return false;
	}
	Crowd->Init(Arena, nullptr, nullptr);
	Crowd->ActiveWeaponFx.Reset();
	const float Now = World->GetTimeSeconds();
	const auto AddQueueEntry = [&](EWS2WeaponFxKind Kind, int32 Slot, float StartedAt)
	{
		FWS2WeaponFx Fx;
		Fx.Kind = Kind;
		Fx.Style = EWS2WeaponStyle::Brass;
		Fx.SourceSlot = Slot;
		Fx.StartedAt = StartedAt;
		Fx.Start = FVector2D(10.f, 10.f);
		Fx.End = FVector2D(40.f, 10.f);
		Crowd->ActiveWeaponFx.Add(Fx);
	};
	for (int32 Index = 0; Index < 90; ++Index)
	{
		AddQueueEntry(EWS2WeaponFxKind::Impact, INDEX_NONE, Now);
	}
	for (int32 Index = 0; Index < 6; ++Index)
	{
		AddQueueEntry(EWS2WeaponFxKind::Muzzle, 0, Now);
	}
	TestEqual(TEXT("fixture fills the effect queue"), Crowd->ActiveWeaponFx.Num(), 96);

	// A full queue must drop decoration before a muzzle cue. The ring weapon's
	// slot travels with the cue so the renderer can draw only a small flash.
	Crowd->EmitWeaponFx(EWS2WeaponFxKind::Muzzle, EWS2WeaponStyle::Brass, FVector2D(20.f, 20.f),
		FVector2D(50.f, 20.f), 1.f, 0.f, nullptr, 1);
	int32 Impacts = 0;
	int32 Muzzles = 0;
	int32 SideSlots = 0;
	for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
	{
		Impacts += Fx.Kind == EWS2WeaponFxKind::Impact ? 1 : 0;
		Muzzles += Fx.Kind == EWS2WeaponFxKind::Muzzle ? 1 : 0;
		SideSlots += Fx.SourceSlot == 1 ? 1 : 0;
	}
	TestEqual(TEXT("queue stays bounded"), Crowd->ActiveWeaponFx.Num(), 96);
	TestEqual(TEXT("decoration is evicted first"), Impacts, 89);
	TestEqual(TEXT("primary and side muzzle cues survive"), Muzzles, 7);
	TestEqual(TEXT("side arm slot is stored"), SideSlots, 1);
	TestEqual(TEXT("new cue carries slot 1"), Crowd->ActiveWeaponFx.Last().SourceSlot, 1);

	// Without decoration left, the queue may drop an old transient core cue.
	Crowd->ActiveWeaponFx.Reset();
	for (int32 Index = 0; Index < 96; ++Index)
	{
		AddQueueEntry(EWS2WeaponFxKind::Muzzle, 0, Now);
	}
	Crowd->EmitWeaponFx(EWS2WeaponFxKind::Muzzle, EWS2WeaponStyle::Brass, FVector2D(20.f, 20.f),
		FVector2D(50.f, 20.f), 1.f, 0.f, nullptr, 2);
	TestEqual(TEXT("core-only queue remains bounded"), Crowd->ActiveWeaponFx.Num(), 96);
	TestEqual(TEXT("new core cue is kept"), Crowd->ActiveWeaponFx.Last().SourceSlot, 2);

	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SlowStrengthTest, "WS2.Combat.Slow.TierStrength",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SlowStrengthTest::RunTest(const FString& Parameters)
{
	UWorld* World = MakePromiseTestWorld();
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Swarm = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("swarm")) : nullptr;
	if (!TestNotNull(TEXT("test world"), World) || !TestNotNull(TEXT("swarm"), Swarm))
	{
		if (World) World->DestroyWorld(false);
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd) || !TestNotNull(TEXT("pawn"), Pawn))
	{
		World->DestroyWorld(false);
		return false;
	}
	// Open field: this test measures movement speed, not cover navigation.
	Arena->Blocks.Reset();
	const FVector2D Center = Arena->GetExtent() * 0.5;
	// Without a game mode the test pawn's arena position is its actor XY.
	Pawn->SetActorLocation(FVector(Center.X, Center.Y, 42.0));
	Crowd->Init(Arena, Pawn, nullptr);
	const int32 EnemyIndex = Crowd->SpawnEnemy(*Swarm, Center + FVector2D(-160.f, 0.f), false, true);
	if (!TestTrue(TEXT("target spawned"), Crowd->Enemies.IsValidIndex(EnemyIndex)))
	{
		World->DestroyWorld(false);
		return false;
	}
	AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[EnemyIndex];
	const auto ResetEnemy = [&](const FVector2D& Position)
	{
		Enemy.Pos = Position;
		Enemy.Hp = Enemy.MaxHp = 500.f;
		Enemy.Armor = 0.f;
		Enemy.SlowTime = 0.f;
		Enemy.SlowStrength = 0.f;
		Enemy.BurnTime = 0.f;
		Enemy.BurnDps = 0.f;
		Enemy.ShockTime = 0.f;
		Enemy.AbilityStunTime = 0.f;
		Crowd->RebuildGrid();
	};
	const auto ApplyTierSlow = [&](const WS2::FWeaponTier& Tier, float Seconds, float Strength)
	{
		const FString Element = Tier.Element.IsEmpty() ? FString(TEXT("ice")) : Tier.Element;
		Crowd->DamageArea(Enemy.Pos, 10.f, 0.f, false, Element, Seconds, 0.f, 0.f, 0.f, nullptr,
			EWS2WeaponStyle::Frost, false, 0.f, Pawn, 0, FString(TEXT("slow-test")), Strength);
	};

	const TCHAR* SlowWeaponIds[] = {TEXT("frost"), TEXT("bierwerfer"), TEXT("ratschlaege")};
	for (const TCHAR* Id : SlowWeaponIds)
	{
		const WS2::FWeaponDef* Def = Db.FindWeapon(Id);
		if (!TestNotNull(*FString::Printf(TEXT("weapon %s"), Id), Def))
		{
			continue;
		}
		for (int32 TierIndex = 0; TierIndex < Def->Tiers.Num(); ++TierIndex)
		{
			const WS2::FWeaponTier& Tier = Def->GetTier(TierIndex);
			ResetEnemy(Center + FVector2D(-160.f, 0.f));
			ApplyTierSlow(Tier, Tier.SlowTime, Tier.Slow);
			TestTrue(*FString::Printf(TEXT("%s T%d applies its authored slow time"), Id, TierIndex),
				FMath::IsNearlyEqual(Enemy.SlowTime, Tier.SlowTime, 0.001f));
			TestTrue(*FString::Printf(TEXT("%s T%d applies its authored slow strength %.2f"), Id, TierIndex, Tier.Slow),
				FMath::IsNearlyEqual(Enemy.SlowStrength, Tier.Slow, 0.001f));
		}
	}

	// Unchanged default for abilities and legacy status sources: 45 % slow.
	ResetEnemy(Center + FVector2D(-160.f, 0.f));
	Crowd->ApplyAbilityImpact(Enemy.Pos, FVector2D(1.f, 0.f), 40.f, 360.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, false, Pawn);
	TestTrue(TEXT("ability keeps the old 45 % slow strength"), FMath::IsNearlyEqual(Enemy.SlowStrength, 0.45f, 0.001f));
	TestTrue(TEXT("ability slow duration is kept"), FMath::IsNearlyEqual(Enemy.SlowTime, 1.f, 0.001f));

	// Stronger slows replace weaker ones; weaker ones neither weaken nor extend
	// a stronger slow. Equal strength refreshes duration.
	ResetEnemy(Center + FVector2D(-160.f, 0.f));
	ApplyTierSlow(WS2::FWeaponTier(), 1.0f, 0.6f);
	ApplyTierSlow(WS2::FWeaponTier(), 5.0f, 0.3f);
	TestTrue(TEXT("weaker slow does not weaken the active slow"), FMath::IsNearlyEqual(Enemy.SlowStrength, 0.6f, 0.001f));
	TestTrue(TEXT("weaker slow does not extend the active slow"), FMath::IsNearlyEqual(Enemy.SlowTime, 1.0f, 0.001f));
	ApplyTierSlow(WS2::FWeaponTier(), 2.0f, 0.7f);
	TestTrue(TEXT("stronger slow replaces the active slow"), FMath::IsNearlyEqual(Enemy.SlowStrength, 0.7f, 0.001f));
	TestTrue(TEXT("stronger slow replaces duration"), FMath::IsNearlyEqual(Enemy.SlowTime, 2.0f, 0.001f));

	// Actual movement uses the stored strength: 60 % slow means 40 % speed.
	const FVector2D Start = Center + FVector2D(180.f, 0.f);
	ResetEnemy(Start);
	Crowd->UpdateEnemies(0.1f);
	const double FreeMove = FVector2D::Distance(Start, Enemy.Pos);
	TestTrue(TEXT("unslowed target moves toward the player"), FreeMove > 1.0);
	ResetEnemy(Start);
	Enemy.SlowTime = 2.f;
	Enemy.SlowStrength = 0.6f;
	Crowd->UpdateEnemies(0.1f);
	const double SlowedMove = FVector2D::Distance(Start, Enemy.Pos);
	TestTrue(TEXT("slow factor matches the stored 60 % strength"), FMath::IsNearlyEqual(SlowedMove / FreeMove, 0.4, 0.06));

	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BounceTest, "WS2.Combat.Shredder.Bounce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BounceTest::RunTest(const FString& Parameters)
{
	UWorld* World = MakePromiseTestWorld();
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Walker = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("walker")) : nullptr;
	const WS2::FWeaponDef* Shredder = Db.EnsureLoaded() ? Db.FindWeapon(TEXT("shredder")) : nullptr;
	if (!TestNotNull(TEXT("test world"), World) || !TestNotNull(TEXT("walker"), Walker) || !TestNotNull(TEXT("shredder"), Shredder))
	{
		if (World) World->DestroyWorld(false);
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd))
	{
		World->DestroyWorld(false);
		return false;
	}
	Arena->Blocks.Reset();
	Crowd->Init(Arena, nullptr, nullptr);
	const FVector2D Center = Arena->GetExtent() * 0.5;
	const FVector2D Corners[4] = {
		Center + FVector2D(-70.f, -70.f), Center + FVector2D(-70.f, 70.f),
		Center + FVector2D(70.f, 70.f), Center + FVector2D(70.f, -70.f)
	};
	TArray<int32> SpawnedSlots;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const int32 Slot = Crowd->SpawnEnemy(*Walker, Corners[Index], false, true);
		if (!TestTrue(TEXT("bounce target spawned"), Crowd->Enemies.IsValidIndex(Slot)))
		{
			World->DestroyWorld(false);
			return false;
		}
		Crowd->Enemies[Slot].Pos = Corners[Index];
		SpawnedSlots.Add(Slot);
	}
	TestEqual(TEXT("four bounce targets exist"), Crowd->Enemies.Num(), 4);

	const FVector2D Start = Center + FVector2D(-190.f, -70.f);
	const FVector2D Aim(1.f, 0.f);
	for (int32 TierIndex = 0; TierIndex < Shredder->Tiers.Num(); ++TierIndex)
	{
		const WS2::FWeaponTier& Tier = Shredder->GetTier(TierIndex);
		const int32 Bounces = FMath::Max(0, FMath::RoundToInt(Tier.Bounce));
		Crowd->Projectiles.Reset();
		for (int32 Index = 0; Index < Crowd->Enemies.Num(); ++Index)
		{
			AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Index];
			const int32 Corner = SpawnedSlots.IndexOfByKey(Index);
			Enemy.Pos = Corners[Corner >= 0 ? Corner : 0];
			Enemy.Hp = Enemy.MaxHp = 500.f;
			Enemy.Armor = 0.f;
			Enemy.SlowTime = 0.f;
			Enemy.SlowStrength = 0.f;
			Enemy.bAlive = true;
		}
		Crowd->RebuildGrid();
		const int32 Spawned = Crowd->SpawnProjectileEx(Start, Aim, Tier.Damage, Tier.Speed, 1, 0.f, 0.f, false, 0.f,
			Tier.BlastRadius, Tier.Element, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, nullptr, 1.f, EWS2WeaponStyle::Brass,
			nullptr, EWS2ProjectileSilhouette::Family, nullptr, FString(TEXT("shredder")), 0.f, Bounces);
		TestEqual(*FString::Printf(TEXT("T%d spawns one grenade"), TierIndex), Spawned, 1);
		for (int32 Step = 0; Step < 500 && Crowd->Projectiles.Num() > 0; ++Step)
		{
			Crowd->UpdateProjectiles(0.02f);
		}
		TestEqual(*FString::Printf(TEXT("T%d projectile ends after its bounces"), TierIndex), Crowd->Projectiles.Num(), 0);
		TArray<float> Losses;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Losses.Add(500.f - Crowd->Enemies[Index].Hp);
		}
		Losses.Sort();
		TArray<float> Expected;
		const int32 ExpectedHits = FMath::Min(4, Bounces + 1);
		for (int32 Hit = 0; Hit < ExpectedHits; ++Hit)
		{
			// Direct hit plus the 60 % blast on the hit body itself; each bounce
			// reduces the next impact by 45 %.
			Expected.Add(Tier.Damage * 1.6f * FMath::Pow(0.55f, static_cast<float>(Hit)));
		}
		while (Expected.Num() < 4)
		{
			Expected.Add(0.f);
		}
		Expected.Sort();
		for (int32 Index = 0; Index < 4; ++Index)
		{
			TestTrue(*FString::Printf(TEXT("T%d target %d loss %.2f matches %.2f (hits=%d)"), TierIndex, Index,
				Losses[Index], Expected[Index], ExpectedHits),
				FMath::IsNearlyEqual(Losses[Index], Expected[Index], 0.05f));
		}
	}

	// A grenade with a bounce left reflects off cover instead of dying there.
	Crowd->Projectiles.Reset();
	AWS2Arena::FBlock Wall;
	Wall.Min = FVector2D(Center.X + 20.f, Center.Y + 140.f);
	Wall.Max = FVector2D(Center.X + 40.f, Center.Y + 200.f);
	Arena->Blocks.Add(Wall);
	const FVector2D WallStart = Center + FVector2D(-150.f, 170.f);
	const int32 HitsBefore = Crowd->GetProjectileWallHits();
	Crowd->SpawnProjectileEx(WallStart, Aim, 10.f, 400.f, 1, 0.f, 0.f, false, 0.f, 0.f, FString(),
		0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, nullptr, 1.f, EWS2WeaponStyle::Brass, nullptr, EWS2ProjectileSilhouette::Family,
		nullptr, FString(), 0.f, 1);
	for (int32 Step = 0; Step < 120 && Crowd->GetProjectileWallHits() == HitsBefore; ++Step)
	{
		Crowd->UpdateProjectiles(0.02f);
	}
	TestEqual(TEXT("bouncing grenade hits the wall once"), Crowd->GetProjectileWallHits(), HitsBefore + 1);
	TestEqual(TEXT("bouncing grenade survives the wall contact"), Crowd->Projectiles.Num(), 1);
	TestTrue(TEXT("reflected grenade turns away from the wall"),
		!Crowd->Projectiles.IsEmpty() && Crowd->Projectiles[0].Vel.X < 0.f);

	Crowd->Projectiles.Reset();
	Crowd->SpawnProjectileEx(WallStart, Aim, 10.f, 400.f, 1, 0.f, 0.f, false, 0.f, 0.f, FString(),
		0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, nullptr, 1.f, EWS2WeaponStyle::Brass, nullptr, EWS2ProjectileSilhouette::Family,
		nullptr, FString(), 0.f, 0);
	for (int32 Step = 0; Step < 120 && Crowd->Projectiles.Num() > 0; ++Step)
	{
		Crowd->UpdateProjectiles(0.02f);
	}
	TestEqual(TEXT("a grenade without bounces still ends on cover"), Crowd->Projectiles.Num(), 0);

	World->DestroyWorld(false);
	return true;
}

#endif
