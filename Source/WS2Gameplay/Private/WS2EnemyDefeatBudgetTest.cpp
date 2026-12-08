#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2EnemyDefeatBudgetTest, "WS2.Combat.EnemyDefeat.DenseBurst",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2EnemyDefeatBudgetTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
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
	WS2::FEnemyDef Def;
	Def.Id = TEXT("runner");
	AWS2Crowd::FEnemy Enemy;
	Enemy.Radius = 12.f;
	for (int32 Index = 0; Index < 20; ++Index)
	{
		Enemy.Pos = FVector2D(100.0 + (Index % 5) * 90.0, 100.0 + (Index / 5) * 90.0);
		Crowd->PublishEnemyDefeat(Enemy, Def, FVector2D(1.0, 0.0), EWS2WeaponStyle::Ember);
	}
	TestEqual(TEXT("twenty separated kills in one game tick retain their own visible cue"),
		Crowd->ActiveEnemyDefeats.Num(), 20);
	const FVector2D FirstAnchor = Crowd->ActiveEnemyDefeats[0].Start;
	const float FirstTime = Crowd->ActiveEnemyDefeats[0].StartedAt;
	for (int32 Index = 0; Index < 31; ++Index)
	{
		const int32 Cell = Index % 10;
		Enemy.Pos = FVector2D(109.0 + (Cell % 5) * 90.0, 111.0 + (Cell / 5) * 90.0);
		Crowd->PublishEnemyDefeat(Enemy, Def, FVector2D(1.0, 0.0), EWS2WeaponStyle::Ember);
	}
	TestEqual(TEXT("nearby kills share a cue when the rich effects are already busy"), Crowd->ActiveEnemyDefeats.Num(), 20);
	TestTrue(TEXT("a merged cue keeps its original position and animation clock"),
		Crowd->ActiveEnemyDefeats[0].Start.Equals(FirstAnchor) && Crowd->ActiveEnemyDefeats[0].StartedAt == FirstTime);
	int32 RichCues = 0;
	int32 TotalKills = 0;
	for (const FWS2WeaponFx& Cue : Crowd->ActiveEnemyDefeats)
	{
		TotalKills += Cue.DefeatCount;
		RichCues += Cue.bDetailedDefeat ? 1 : 0;
	}
	TestEqual(TEXT("all 51 kills contribute to the markers and splashes"), TotalKills, 51);
	TestEqual(TEXT("ordinary rich effects leave space for pressure effects"), RichCues, 9);
	Crowd->UpdateNetSnapshot();
	int32 NetKills = 0;
	for (const FWS2WeaponFx& Cue : Crowd->NetWeaponFx)
	{
		if (Cue.Kind == EWS2WeaponFxKind::EnemyDefeat)
		{
			NetKills += Cue.DefeatCount;
		}
	}
	TestEqual(TEXT("the LAN snapshot carries all grouped kills"), NetKills, TotalKills);
	// Give distant kills their own markers until the whole shared area is busy.
	for (int32 Index = 0; Index < 12; ++Index)
	{
		Enemy.Pos = FVector2D(100.0 + Index * 90.0, 650.0);
		Crowd->PublishEnemyDefeat(Enemy, Def, FVector2D(1.0, 0.0), EWS2WeaponStyle::Ember);
	}
	TestEqual(TEXT("overflow cannot exceed 28 visible cues"), Crowd->ActiveEnemyDefeats.Num(), 28);
	TestTrue(TEXT("overflow leaves the freshest displayed burst intact"),
		Crowd->ActiveEnemyDefeats[0].Start.Equals(FirstAnchor));
	Enemy.bElite = true;
	Enemy.Pos = FVector2D(490.0, 310.0);
	Crowd->PublishEnemyDefeat(Enemy, Def, FVector2D(0.0, 1.0), EWS2WeaponStyle::Ember);
	TestEqual(TEXT("an elite kill receives its own rich cue even when ordinary marks fill the pool"),
		Crowd->ActiveEnemyDefeats.Last().Start, Arena->ArenaToWorld(Enemy.Pos));
	TestTrue(TEXT("the priority cue retains its fragments and burst"), Crowd->ActiveEnemyDefeats.Last().bDetailedDefeat);
	TestEqual(TEXT("priority admission also respects the full cue budget"), Crowd->ActiveEnemyDefeats.Num(), 28);
	World->DestroyWorld(false);
	return true;
}

#endif
