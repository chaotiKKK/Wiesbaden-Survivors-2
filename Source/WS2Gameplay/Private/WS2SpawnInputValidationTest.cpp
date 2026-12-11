#if WITH_DEV_AUTOMATION_TESTS
#include <limits>
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SpawnInputValidationTest, "WS2.Combat.Crowd.SpawnInputValidation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SpawnInputValidationTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("test world"), World)) return false;
    AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
    AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
    WS2::FDatabase& Db = WS2::FDatabase::Get();
    if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd) ||
        !TestTrue(TEXT("database loads"), Db.EnsureLoaded()) ||
        !TestTrue(TEXT("enemy and boss data available"), !Db.Enemies.IsEmpty() && !Db.Bosses.IsEmpty()))
    {
        World->DestroyWorld(false);
        return false;
    }
    Crowd->Init(Arena, nullptr, nullptr);
    const FVector2D GoodPos(50.f, 60.f);
    FVector2D NanPos = GoodPos;
    NanPos.X = std::numeric_limits<double>::quiet_NaN();
    FVector2D InfPos = GoodPos;
    InfPos.Y = std::numeric_limits<double>::infinity();
    WS2::FEnemyDef Enemy = Db.Enemies[0];
    WS2::FBossDef Boss = Db.Bosses[0];
    for (const bool bResolved : {false, true})
    {
        TestEqual(TEXT("enemy rejects NaN position"), Crowd->SpawnEnemy(Enemy, NanPos, false, bResolved), INDEX_NONE);
        TestEqual(TEXT("enemy rejects infinite position"), Crowd->SpawnEnemy(Enemy, InfPos, false, bResolved), INDEX_NONE);
        TestEqual(TEXT("boss rejects NaN position"), Crowd->SpawnBoss(Boss, NanPos, 1.f, bResolved), INDEX_NONE);
        TestEqual(TEXT("boss rejects infinite position"), Crowd->SpawnBoss(Boss, InfPos, 1.f, bResolved), INDEX_NONE);
        for (const float Radius : {0.f, -1.f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity()})
        {
            WS2::FEnemyDef InvalidEnemy = Enemy;
            WS2::FBossDef InvalidBoss = Boss;
            InvalidEnemy.Radius = Radius;
            InvalidBoss.Radius = Radius;
            TestEqual(TEXT("enemy rejects invalid radius"), Crowd->SpawnEnemy(InvalidEnemy, GoodPos, false, bResolved), INDEX_NONE);
            TestEqual(TEXT("boss rejects invalid radius"), Crowd->SpawnBoss(InvalidBoss, GoodPos, 1.f, bResolved), INDEX_NONE);
        }
    }
    TestEqual(TEXT("invalid inputs never spawn a living actor"), Crowd->GetAliveCount(), 0);
    TestTrue(TEXT("valid resolved enemy still spawns"), Crowd->SpawnEnemy(Enemy, GoodPos, false, true) != INDEX_NONE);
    TestTrue(TEXT("valid resolved boss still spawns"), Crowd->SpawnBoss(Boss, GoodPos, 1.f, true) != INDEX_NONE);
    TestEqual(TEXT("valid controls are alive"), Crowd->GetAliveCount(), 2);
    World->DestroyWorld(false);
    return true;
}
#endif
