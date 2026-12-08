#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CombatOpeningTest, "WS2.Combat.Opening.Pressure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CombatOpeningTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	WS2::FDatabase& Database = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Walker = Database.EnsureLoaded() ? Database.FindEnemy(TEXT("walker")) : nullptr;
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd) ||
		!TestNotNull(TEXT("player"), Pawn) || !TestNotNull(TEXT("walker definition"), Walker))
	{
		World->DestroyWorld(false);
		return false;
	}

	Pawn->ApplyHeroStats(TEXT("leonidas"));
	TestEqual(TEXT("Leonidas adds his authored 10 LP to the base"), Pawn->MaxHp, 110.f);
	Pawn->ApplyHeroStats(TEXT("bollwerk"));
	TestEqual(TEXT("The highest positive bonus is applied in LP"), Pawn->MaxHp, 125.f);
	Pawn->ApplyHeroStats(TEXT("nova"));
	TestEqual(TEXT("A negative bonus stays proportional"), Pawn->MaxHp, 60.f);

	Crowd->Init(Arena, nullptr, nullptr);
	// Insert farthest first so the test distinguishes distance order from slot order.
	int32 Slots[6];
	for (int32 Index = 5; Index >= 0; --Index)
	{
		Slots[Index] = Crowd->SpawnEnemy(*Walker, FVector2D(60.0 + Index * 50.0, 0.0), false, true);
		if (!TestTrue(TEXT("test target spawned"), Crowd->GetEnemies().IsValidIndex(Slots[Index])))
		{
			World->DestroyWorld(false);
			return false;
		}
	}
	const FVector2D Start = FVector2D::ZeroVector;
	const FVector2D Aim(1.0, 0.0);
	const int32 WaterHits = Crowd->DamageLine(Start, Aim, 400.f, 10.f, false, FString(),
		0.45f, 0.f, 0.f, 0.f, nullptr, EWS2WeaponStyle::Water, 90.f, 12.f, true);
	TestEqual(TEXT("Pressure reaches four targets in a crowd"), WaterHits, 4);
	const auto HpAt = [Crowd, &Slots](int32 Index) { return Crowd->GetEnemies()[Slots[Index]].Hp; };
	TestEqual(TEXT("The front target takes full pressure"), HpAt(0), Walker->Hp - 10.f);
	TestTrue(TEXT("Pressure drops progressively through the four targets"),
		HpAt(0) < HpAt(1) && HpAt(1) < HpAt(2) && HpAt(2) < HpAt(3) && HpAt(3) < Walker->Hp);
	TestEqual(TEXT("The fifth target is outside the pressure budget"), HpAt(4), Walker->Hp);
	TestEqual(TEXT("The sixth target is outside the pressure budget"), HpAt(5), Walker->Hp);
	const int32 RailHits = Crowd->DamageLine(Start, Aim, 400.f, 1.f, false, FString(),
		0.f, 0.f, 0.f, 0.f, nullptr, EWS2WeaponStyle::Rail);
	TestEqual(TEXT("A rail line still pierces all targets"), RailHits, 6);
	World->DestroyWorld(false);
	return true;
}

#endif
