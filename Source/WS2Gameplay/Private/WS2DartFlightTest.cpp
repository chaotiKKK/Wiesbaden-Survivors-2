#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2DartFlightTest, "WS2.Combat.Dart.FlightAndImpact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2DartFlightTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World)) { return false; }
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FEnemyDef* EnemyDef = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("walker")) : nullptr;
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd)
		|| !TestNotNull(TEXT("pawn"), Pawn) || !TestNotNull(TEXT("enemy"), EnemyDef))
	{
		World->DestroyWorld(false);
		return false;
	}
	Crowd->Init(Arena, nullptr, nullptr);
	UWS2WeaponComponent* Weapon = NewObject<UWS2WeaponComponent>(Pawn);
	Weapon->OwnerPawn = Pawn;

	for (int32 Case = 0; Case < 2; ++Case)
	{
		const FVector2D Start(250.0, Case ? 800.0 : 500.0);
		const FVector2D Desired = Start + FVector2D(Case ? 700.0 : 470.0, 0.0);
		Weapon->StartDartThrow(Start, Desired, false);
		TestTrue(TEXT("windup keeps a target"), Weapon->PendingDartOffset.IsSet());
		if (!Weapon->PendingDartOffset.IsSet()) { World->DestroyWorld(false); return false; }
		const FVector2D Aim = Weapon->ConsumePendingDartTarget(Start);
		TestTrue(TEXT("windup preserves target distance"), Aim.Equals(Desired, 0.01));
		const int32 Enemy = Crowd->SpawnEnemy(*EnemyDef, Desired, false, true);
		if (!TestTrue(TEXT("enemy spawned"), Crowd->GetEnemies().IsValidIndex(Enemy)))
		{
			World->DestroyWorld(false);
			return false;
		}
		const float HpBefore = Crowd->GetEnemies()[Enemy].Hp;
		const FVector Emitter(Arena->ArenaToWorld(Start), 100.0);
		const int32 Spawned = Crowd->SpawnProjectileEx(Start, FVector2D(1.0, 0.0), 1.f, 475.f,
			1, 0.f, 0.f, false, 0.f, 0.f, FString(), 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
			Pawn, 1.f, EWS2WeaponStyle::Brass, &Emitter, EWS2ProjectileSilhouette::Dart, &Aim);
		TestEqual(TEXT("one dart spawned"), Spawned, 1);
		for (int32 Step = 0; Step < 8; ++Step) { Crowd->UpdateProjectiles(0.05f); }
		TestEqual(TEXT("dart still flies well beyond its old premature expiry"), Crowd->GetProjectileCount(), 1);
		Crowd->UpdateNetSnapshot();
		TestEqual(TEXT("flight is present in the replicated snapshot"), Crowd->NetProjectiles.Rows.Num(), 1);
		if (Crowd->NetProjectiles.Rows.Num() == 1)
		{
			TestTrue(TEXT("replicated silhouette remains a dart"),
				Crowd->NetProjectiles.Rows[0].Silhouette == EWS2ProjectileSilhouette::Dart);
			TestTrue(TEXT("flight is above the floor"), Crowd->NetProjectiles.Rows[0].ViewPos.Z > 2.f);
		}
		for (int32 Step = 0; Step < 40 && Crowd->GetProjectileCount() > 0; ++Step)
		{
			Crowd->UpdateProjectiles(0.05f);
		}
		TestTrue(TEXT("dart deals damage at its aimed distance"), Crowd->GetEnemies()[Enemy].Hp < HpBefore);
		TestEqual(TEXT("dart ends at the enemy"), Crowd->GetProjectileCount(), 0);
	}
	TestTrue(TEXT("dart enemy impacts generate contact feedback"), Crowd->ActiveWeaponFx.ContainsByPredicate(
		[](const FWS2WeaponFx& Fx) { return Fx.Kind == EWS2WeaponFxKind::Impact; }));
	Crowd->UpdateNetSnapshot();
	TestTrue(TEXT("dart impact is included in the replicated effect snapshot"), Crowd->NetWeaponFx.ContainsByPredicate(
		[](const FWS2WeaponFx& Fx)
		{
			return Fx.Kind == EWS2WeaponFxKind::Impact
				&& FMath::IsNearlyEqual(Fx.Aperture, static_cast<float>(EWS2ProjectileSilhouette::Dart));
		}));

	// Extending the flight must not let it pass through world cover.
	const FVector2D CoverStart(250.0, 1100.0);
	const FVector2D CoverTarget(720.0, 1100.0);
	AWS2Arena::FBlock Block;
	Block.Min = FVector2D(420.0, 1060.0);
	Block.Max = FVector2D(440.0, 1140.0);
	Arena->Blocks.Add(Block);
	const int32 ProtectedEnemy = Crowd->SpawnEnemy(*EnemyDef, CoverTarget, false, true);
	if (!TestTrue(TEXT("protected enemy spawned"), Crowd->GetEnemies().IsValidIndex(ProtectedEnemy)))
	{
		World->DestroyWorld(false);
		return false;
	}
	const float ProtectedHp = Crowd->GetEnemies()[ProtectedEnemy].Hp;
	const int32 WallHitsBefore = Crowd->GetProjectileWallHits();
	const FVector CoverEmitter(Arena->ArenaToWorld(CoverStart), 100.0);
	Crowd->SpawnProjectileEx(CoverStart, FVector2D(1.0, 0.0), 1.f, 475.f,
		1, 0.f, 0.f, false, 0.f, 0.f, FString(), 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
		Pawn, 1.f, EWS2WeaponStyle::Brass, &CoverEmitter, EWS2ProjectileSilhouette::Dart, &CoverTarget);
	for (int32 Step = 0; Step < 40 && Crowd->GetProjectileCount() > 0; ++Step)
	{
		Crowd->UpdateProjectiles(0.05f);
	}
	TestEqual(TEXT("cover blocks the dart"), Crowd->GetProjectileWallHits(), WallHitsBefore + 1);
	TestEqual(TEXT("enemy behind cover takes no damage"), Crowd->GetEnemies()[ProtectedEnemy].Hp, ProtectedHp);
	World->DestroyWorld(false);
	return true;
}
#endif
