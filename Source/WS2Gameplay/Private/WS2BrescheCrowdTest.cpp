#if WITH_DEV_AUTOMATION_TESTS
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2CombatDepth.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"
#include "WS2StatusGlyphs.h"

namespace
{
	void PrepareBrescheTarget(AWS2Crowd::FEnemy& Enemy, float Threshold, float Hp = 100.f)
	{
		Enemy.MaxHp = Hp;
		Enemy.Hp = Hp;
		Enemy.Armor = 0.f;
		Enemy.Shield = 0.f;
		Enemy.MaxShield = 0.f;
		Enemy.AbilityMarkTime = 0.f;
		Enemy.AbilityStunTime = 0.f;
		Enemy.BurnTime = 0.f;
		WS2CombatDepth::InitBresche(Enemy.Bresche, Threshold);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BrescheCrowdTest, "WS2.Combat.Bresche.CrowdIntegration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BrescheCrowdTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Shooter = World->SpawnActor<AWS2PlayerPawn>();
	WS2::FDatabase& Database = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Walker = Database.EnsureLoaded() ? Database.FindEnemy(TEXT("walker")) : nullptr;
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd)
		|| !TestNotNull(TEXT("shooter"), Shooter) || !TestNotNull(TEXT("walker definition"), Walker))
	{
		World->DestroyWorld(false);
		return false;
	}
	Shooter->SetActorLocation(FVector(0.0, 0.0, 0.0));
	Crowd->Init(Arena, Shooter, nullptr);
	const FVector2D Base = Shooter->GetArenaPos();
	const auto Spawn = [&](const FVector2D& Offset)
	{
		const int32 Slot = Crowd->SpawnEnemy(*Walker, Base + Offset, false, true);
		if (Crowd->Enemies.IsValidIndex(Slot))
		{
			PrepareBrescheTarget(Crowd->Enemies[Slot], 40.f);
		}
		return Slot;
	};
	const int32 Core = Spawn(FVector2D(0.f, 0.f));
	const int32 Neighbor = Spawn(FVector2D(120.f, 0.f));
	const int32 Far = Spawn(FVector2D(0.f, 260.f));
	const int32 FarNear = Spawn(FVector2D(80.f, 260.f));
	const int32 Boss = Spawn(FVector2D(0.f, -260.f));
	const int32 BossNear = Spawn(FVector2D(80.f, -260.f));
	if (!TestTrue(TEXT("all bresche targets spawned"), Crowd->Enemies.IsValidIndex(Core) && Crowd->Enemies.IsValidIndex(Neighbor)
		&& Crowd->Enemies.IsValidIndex(Far) && Crowd->Enemies.IsValidIndex(FarNear)
		&& Crowd->Enemies.IsValidIndex(Boss) && Crowd->Enemies.IsValidIndex(BossNear)))
	{
		World->DestroyWorld(false);
		return false;
	}
	const FVector2D Dir(1.0, 0.0);
	const auto HitFrom = [&](int32 Slot, float Damage, AWS2PlayerPawn* From, bool bCrit = false, bool bPeriodic = false)
	{
		return Crowd->DamageEnemy(Slot, Damage, bCrit, Dir, 0.f, FString(), 0.f, 0.f, 0.f, 0.f, bPeriodic,
			EWS2WeaponStyle::Count, nullptr, From, false, TEXT("breschetest"));
	};
	const auto Hit = [&](int32 Slot, float Damage, bool bCrit = false, bool bPeriodic = false)
	{
		return HitFrom(Slot, Damage, Shooter, bCrit, bPeriodic);
	};

	const auto SnapshotRow = [&](uint64 Life) -> const FWS2NetEnemy*
	{
		return Crowd->NetEnemies.Rows.FindByPredicate([Life](const FWS2NetEnemy& Row) { return Row.Life == Life; });
	};

	// ---- Direct hits build pressure, break, stun and amplify damage ----
	TestTrue(TEXT("first direct hit removes twenty"), FMath::IsNearlyEqual(Hit(Core, 20.f), 20.f, 1e-3f));
	TestTrue(TEXT("non-lethal direct hit builds pressure"), FMath::IsNearlyEqual(Crowd->Enemies[Core].Bresche.Pressure, 20.f, 1e-3f));
	TestFalse(TEXT("guard holds below threshold"), Crowd->Enemies[Core].Bresche.IsBrittle());
	TestTrue(TEXT("no stun before break"), Crowd->Enemies[Core].AbilityStunTime <= 0.f);
	TestTrue(TEXT("pressure gain starts the short visual pulse"),
		FMath::IsNearlyEqual(Crowd->Enemies[Core].BrescheFeedback, WS2StatusGlyphs::PressurePulseSeconds, 1e-4f));
	TestTrue(TEXT("half pressure reports half fill"),
		FMath::IsNearlyEqual(WS2CombatDepth::PressureFraction(Crowd->Enemies[Core].Bresche), 0.5f, 1e-3f));
	Crowd->UpdateNetSnapshot();
	const FWS2NetEnemy* HalfRow = SnapshotRow(Crowd->Enemies[Core].Life);
	if (TestNotNull(TEXT("half-pressure enemy is in the network snapshot"), HalfRow))
	{
		TestEqual(TEXT("snapshot carries half pressure as 128 of 255"), static_cast<int32>(HalfRow->BreschePct), 128);
		TestTrue(TEXT("half pressure is not marked brittle"), (HalfRow->StatusFlags & (1u << 5)) == 0);
	}
	TestTrue(TEXT("second direct hit removes twenty"), FMath::IsNearlyEqual(Hit(Core, 20.f), 20.f, 1e-3f));
	TestTrue(TEXT("guard breaks at threshold"), Crowd->Enemies[Core].Bresche.IsBrittle());
	TestTrue(TEXT("brittle guard reports no pressure fill"),
		FMath::IsNearlyEqual(WS2CombatDepth::PressureFraction(Crowd->Enemies[Core].Bresche), 0.f, 1e-5f));
	Crowd->UpdateNetSnapshot();
	const FWS2NetEnemy* BrittleRow = SnapshotRow(Crowd->Enemies[Core].Life);
	if (TestNotNull(TEXT("brittle enemy is in the network snapshot"), BrittleRow))
	{
		TestEqual(TEXT("snapshot clears pressure after the break"), static_cast<int32>(BrittleRow->BreschePct), 0);
		TestTrue(TEXT("snapshot marks the brittle status bit"), (BrittleRow->StatusFlags & (1u << 5)) != 0);
	}
	TestTrue(TEXT("break stuns non-boss"), FMath::IsNearlyEqual(Crowd->Enemies[Core].AbilityStunTime, WS2CombatDepth::BreakStunSeconds, 1e-3f));
	TestTrue(TEXT("pressure resets on break"), FMath::IsNearlyEqual(Crowd->Enemies[Core].Bresche.Pressure, 0.f));
	TestTrue(TEXT("brittle hit is amplified to thirteen"), FMath::IsNearlyEqual(Hit(Core, 10.f), 13.f, 1e-3f));
	TestTrue(TEXT("core hp reflects amplified damage"), FMath::IsNearlyEqual(Crowd->Enemies[Core].Hp, 47.f, 1e-3f));
	TestTrue(TEXT("hits during brittle keep pressure empty"), Crowd->Enemies[Core].Bresche.Pressure <= 0.f);

	// ---- Bosses turn brittle and take bonus damage, but are never stunned or shattered ----
	PrepareBrescheTarget(Crowd->Enemies[Boss], 40.f, 1000.f);
	Crowd->Enemies[Boss].bBoss = true;
	Crowd->Enemies[Boss].BossIndex = -1;
	TestTrue(TEXT("boss first hit removes twenty-five"), FMath::IsNearlyEqual(Hit(Boss, 25.f), 25.f, 1e-3f));
	TestTrue(TEXT("boss second hit breaks"), FMath::IsNearlyEqual(Hit(Boss, 15.f), 15.f, 1e-3f));
	TestTrue(TEXT("boss turns brittle"), Crowd->Enemies[Boss].Bresche.IsBrittle());
	TestTrue(TEXT("boss is not stunned by break"), Crowd->Enemies[Boss].AbilityStunTime <= 0.f);
	TestTrue(TEXT("boss brittle hit is amplified"), FMath::IsNearlyEqual(Hit(Boss, 10.f), 13.f, 1e-3f));
	PrepareBrescheTarget(Crowd->Enemies[BossNear], 40.f);
	TestTrue(TEXT("seed boss neighbour"), FMath::IsNearlyEqual(Hit(BossNear, 20.f), 20.f, 1e-3f));
	TestTrue(TEXT("boss can be killed while brittle"), Hit(Boss, 2000.f) > 100.f);
	TestFalse(TEXT("boss is dead"), Crowd->Enemies[Boss].bAlive);
	TestTrue(TEXT("boss death does not shatter neighbours"), FMath::IsNearlyEqual(Crowd->Enemies[BossNear].Bresche.Pressure, 20.f, 1e-3f)
		&& !Crowd->Enemies[BossNear].Bresche.IsBrittle());

	// ---- Periodic ticks and unattributed hits build no pressure ----
	TestTrue(TEXT("periodic tick deals damage"), FMath::IsNearlyEqual(Hit(Far, 20.f, false, true), 20.f, 1e-3f));
	TestTrue(TEXT("periodic tick adds no pressure"), Crowd->Enemies[Far].Bresche.Pressure <= 0.f);
	TestTrue(TEXT("unattributed hit deals damage"), FMath::IsNearlyEqual(HitFrom(Far, 20.f, nullptr), 20.f, 1e-3f));
	TestTrue(TEXT("unattributed hit adds no pressure"), Crowd->Enemies[Far].Bresche.Pressure <= 0.f);

	// ---- Brittle kill shatters into nearby guards, not outside the radius ----
	PrepareBrescheTarget(Crowd->Enemies[Neighbor], 40.f);
	TestTrue(TEXT("seed neighbour at thirty"), FMath::IsNearlyEqual(Hit(Neighbor, 30.f), 30.f, 1e-3f));
	TestTrue(TEXT("neighbour holds at thirty"), FMath::IsNearlyEqual(Crowd->Enemies[Neighbor].Bresche.Pressure, 30.f, 1e-3f));
	TestTrue(TEXT("neighbour pressure gain starts its pulse"),
		FMath::IsNearlyEqual(Crowd->Enemies[Neighbor].BrescheFeedback, WS2StatusGlyphs::PressurePulseSeconds, 1e-4f));
	PrepareBrescheTarget(Crowd->Enemies[Far], 40.f);
	TestTrue(TEXT("seed far guard at twenty"), FMath::IsNearlyEqual(Hit(Far, 20.f), 20.f, 1e-3f));
	TestTrue(TEXT("core is still brittle before the kill"), Crowd->Enemies[Core].Bresche.IsBrittle());
	TestTrue(TEXT("brittle kill applies capped overkill"), FMath::IsNearlyEqual(Hit(Core, 60.f), 47.f, 1e-3f));
	TestFalse(TEXT("core died"), Crowd->Enemies[Core].bAlive);
	TestTrue(TEXT("neighbour breaks from shatter splash"), Crowd->Enemies[Neighbor].Bresche.IsBrittle());
	TestTrue(TEXT("shatter stun is shorter than a direct break"), FMath::IsNearlyEqual(Crowd->Enemies[Neighbor].AbilityStunTime, WS2CombatDepth::ShatterStunSeconds, 1e-3f));
	TestTrue(TEXT("shatter splash deals no hp damage"), FMath::IsNearlyEqual(Crowd->Enemies[Neighbor].Hp, 70.f, 1e-3f));
	TestTrue(TEXT("guard outside the radius is untouched"), FMath::IsNearlyEqual(Crowd->Enemies[Far].Bresche.Pressure, 20.f, 1e-3f)
		&& !Crowd->Enemies[Far].Bresche.IsBrittle());
	Crowd->UpdateNetSnapshot();
	const FWS2NetEnemy* NeighborRow = SnapshotRow(Crowd->Enemies[Neighbor].Life);
	if (TestNotNull(TEXT("shattered neighbour is in the snapshot"), NeighborRow))
	{
		TestEqual(TEXT("shatter clears neighbour pressure in the snapshot"), static_cast<int32>(NeighborRow->BreschePct), 0);
		TestTrue(TEXT("shattered neighbour carries the brittle status bit"), (NeighborRow->StatusFlags & (1u << 5)) != 0);
	}
	const FWS2NetEnemy* FarRow = SnapshotRow(Crowd->Enemies[Far].Life);
	if (TestNotNull(TEXT("guard outside the radius is in the snapshot"), FarRow))
	{
		TestEqual(TEXT("untouched guard keeps half pressure in the snapshot"), static_cast<int32>(FarRow->BreschePct), 128);
		TestTrue(TEXT("untouched guard is not brittle in the snapshot"), (FarRow->StatusFlags & (1u << 5)) == 0);
	}

	// ---- A non-brittle kill does not shatter (threshold stays above the lethal HP) ----
	PrepareBrescheTarget(Crowd->Enemies[FarNear], 150.f);
	TestTrue(TEXT("seed non-brittle neighbour"), FMath::IsNearlyEqual(Hit(FarNear, 20.f), 20.f, 1e-3f));
	TestTrue(TEXT("non-brittle target dies"), Hit(FarNear, 200.f) > 0.f && !Crowd->Enemies[FarNear].bAlive);
	TestFalse(TEXT("dead target never turned brittle"), Crowd->Enemies[FarNear].Bresche.IsBrittle());
	TestTrue(TEXT("non-brittle death sends no splash"), FMath::IsNearlyEqual(Crowd->Enemies[Far].Bresche.Pressure, 20.f, 1e-3f)
		&& !Crowd->Enemies[Far].Bresche.IsBrittle());

	// ---- Actual pressure drawing emits the ring layers and hides them once brittle ----
	{
		UInstancedStaticMeshComponent* TrackLayer = NewObject<UInstancedStaticMeshComponent>(Crowd);
		UInstancedStaticMeshComponent* FillLayer = NewObject<UInstancedStaticMeshComponent>(Crowd);
		UInstancedStaticMeshComponent* PulseLayer = NewObject<UInstancedStaticMeshComponent>(Crowd);
		Crowd->BrescheTrackLayer = TrackLayer;
		Crowd->BrescheFillLayer = FillLayer;
		Crowd->BreschePulseLayer = PulseLayer;
		const FVector2D Center(100.0, 200.0);
		const float BodyRadii[] = { 8.f, 10.f, 11.f, 13.f, 19.f, 46.f, 48.f, 50.f, 52.f, 54.f, 56.f, 58.f, 60.f };
		for (int32 RadiusIndex = 0; RadiusIndex < (int32)(sizeof(BodyRadii) / sizeof(BodyRadii[0])); ++RadiusIndex)
		{
			const float BodyRadius = BodyRadii[RadiusIndex];
			Crowd->EnemyInstanceLayers.Reset();
			Crowd->DrawBreschePressure(Center, BodyRadius, 0, 0.5f, 1.f);
			const TArray<FTransform>* Track = Crowd->EnemyInstanceLayers.Find(TrackLayer);
			const TArray<FTransform>* Fill = Crowd->EnemyInstanceLayers.Find(FillLayer);
			const TArray<FTransform>* Sparks = Crowd->EnemyInstanceLayers.Find(PulseLayer);
			TestTrue(TEXT("pressure draw emits the full twelve-segment track"),
				Track && Track->Num() == WS2StatusGlyphs::PressureRingSegments);
			TestTrue(TEXT("half pressure draw emits six bars plus the tip marker"),
				Fill && Fill->Num() == WS2StatusGlyphs::PressureRingSegments / 2 + 1);
			TestTrue(TEXT("pressure gain draw emits four pulse sparks"), Sparks && Sparks->Num() == 4);
			if (Fill && !Fill->IsEmpty())
			{
				TestFalse(TEXT("pressure bar transforms are finite"), Fill->Last().GetLocation().ContainsNaN());
			}
			// Quarter fill ends at screen-right (+Y): the fill runs clockwise from 12 o'clock.
			Crowd->EnemyInstanceLayers.Reset();
			Crowd->DrawBreschePressure(Center, BodyRadius, 0, 0.25f, 0.f);
			const TArray<FTransform>* QuarterFill = Crowd->EnemyInstanceLayers.Find(FillLayer);
			if (TestTrue(TEXT("quarter pressure emits three bars plus the tip marker"),
				QuarterFill && QuarterFill->Num() == WS2StatusGlyphs::PressureRingSegments / 4 + 1))
			{
				const FVector Tip = QuarterFill->Last().GetLocation();
				const float LaneRadius = WS2StatusGlyphs::PressureRingLayout(BodyRadius).PressureRadius;
				TestTrue(TEXT("quarter fill tip sits clockwise at screen-right"),
					FMath::IsNearlyEqual(Tip.X, Center.X, 0.01) && FMath::IsNearlyEqual(Tip.Y, Center.Y + LaneRadius + 0.4, 0.05));
			}
			TestFalse(TEXT("quarter pressure draw without pulse emits no sparks"), Crowd->EnemyInstanceLayers.Contains(PulseLayer));
			Crowd->EnemyInstanceLayers.Reset();
			Crowd->DrawBreschePressure(Center, BodyRadius, 0, 0.f, 1.f);
			TestEqual(TEXT("empty pressure draws no ring instances"), Crowd->EnemyInstanceLayers.Num(), 0);
			Crowd->EnemyInstanceLayers.Reset();
			Crowd->DrawBreschePressure(Center, BodyRadius, (1u << 5), 0.5f, 1.f);
			TestEqual(TEXT("brittle flag draws no pressure ring instances"), Crowd->EnemyInstanceLayers.Num(), 0);
		}
		Crowd->BrescheTrackLayer = nullptr;
		Crowd->BrescheFillLayer = nullptr;
		Crowd->BreschePulseLayer = nullptr;
		Crowd->EnemyInstanceLayers.Reset();
	}

	// ---- Guest pulse detection from replicated pressure bytes ----
	{
		const double Now = World->GetTimeSeconds();
		const uint64 ClientLife = Crowd->Enemies[Far].Life;
		const auto SetGuestPct = [&](uint8 Pct)
		{
			Crowd->NetEnemies.Rows.Reset();
			FWS2NetEnemy GuestRow;
			GuestRow.Life = ClientLife;
			GuestRow.BreschePct = Pct;
			Crowd->NetEnemies.Rows.Add(GuestRow);
			Crowd->NetEnemies.SampleAt = Now;
			Crowd->BeginClientEnemySnapshot();
		};
		SetGuestPct(0);
		TestFalse(TEXT("empty pressure starts no client pulse"), Crowd->ClientBreschePulseUntil.Contains(ClientLife));
		SetGuestPct(64);
		TestTrue(TEXT("first pressure byte starts a client pulse"), Crowd->ClientBreschePulseUntil.Contains(ClientLife)
			&& Crowd->ClientBreschePulseUntil.FindRef(ClientLife) > Now);
		SetGuestPct(48);
		TestTrue(TEXT("falling pressure keeps the running client pulse"), Crowd->ClientBreschePulseUntil.Contains(ClientLife));
		SetGuestPct(0);
		TestFalse(TEXT("empty or brittle pressure clears the client pulse"), Crowd->ClientBreschePulseUntil.Contains(ClientLife));
		SetGuestPct(96);
		TestTrue(TEXT("renewed pressure starts a client pulse again"), Crowd->ClientBreschePulseUntil.Contains(ClientLife));
		Crowd->NetEnemies.Rows.Reset();
		Crowd->BeginClientEnemySnapshot();
		TestFalse(TEXT("retired life clears its client pressure memory"),
			Crowd->ClientBreschePct.Contains(ClientLife) && Crowd->ClientBreschePulseUntil.Contains(ClientLife));
	}

	World->DestroyWorld(false);
	return true;
}
#endif
