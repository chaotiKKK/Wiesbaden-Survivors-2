#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2FusionHitTest, "WS2.Mutator.WeaponFusion.ActualStatus",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2FusionHitTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("world"), World)) return false;
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Walker = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("walker")) : nullptr;
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd)
		|| !TestNotNull(TEXT("pawn"), Pawn) || !TestNotNull(TEXT("walker"), Walker))
	{
		World->DestroyWorld(false);
		return false;
	}
	Crowd->Init(Arena, Pawn, nullptr);
	const int32 Thermal = Crowd->SpawnEnemy(*Walker, FVector2D(100, 100), false, true);
	const int32 Fire = Crowd->SpawnEnemy(*Walker, FVector2D(300, 100), false, true);
	if (!TestTrue(TEXT("targets spawned"), Crowd->Enemies.IsValidIndex(Thermal) && Crowd->Enemies.IsValidIndex(Fire)))
	{
		World->DestroyWorld(false);
		return false;
	}
	Crowd->DamageEnemy(Thermal, 1.f, false, FVector2D(1, 0), 0.f, TEXT("fire_ice"), .9f, 2.f, 0.f, 0.f,
		false, EWS2WeaponStyle::Ember, nullptr, Pawn);
	Crowd->DamageEnemy(Fire, 1.f, false, FVector2D(1, 0), 0.f, TEXT("fire"), .9f, 2.f, 0.f, 0.f,
		false, EWS2WeaponStyle::Ember, nullptr, Pawn);
	TestTrue(TEXT("thermal hit causes burn and slow"), Crowd->Enemies[Thermal].BurnDps >= 2.f
		&& Crowd->Enemies[Thermal].BurnTime > 0.f && Crowd->Enemies[Thermal].SlowTime >= .9f);
	TestTrue(TEXT("ordinary fire still burns without slow"), Crowd->Enemies[Fire].BurnDps >= 2.f
		&& Crowd->Enemies[Fire].SlowTime == 0.f);
	World->DestroyWorld(false);
	return true;
}
#endif
