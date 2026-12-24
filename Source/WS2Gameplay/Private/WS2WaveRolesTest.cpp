#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Data.h"
#include "WS2Math.h"
#include "WS2WaveRoles.h"

namespace
{
	int32 FindEnemy(const WS2::FDatabase& Db, const TCHAR* Id)
	{
		for (int32 Index = 0; Index < Db.Enemies.Num(); ++Index)
		{
			if (Db.Enemies[Index].Id == Id)
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	int32 PackEntries(const TArray<WS2WaveRoles::FGroup>& Groups)
	{
		int32 Total = 0;
		for (const WS2WaveRoles::FGroup& Group : Groups)
		{
			Total += FMath::Max(1, Group.Pack);
		}
		return Total;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WaveRolesTest, "WS2.Wave.Roles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WaveRolesTest::RunTest(const FString& Parameters)
{
	using namespace WS2WaveRoles;
	TestTrue(TEXT("Waves 1-3 stay without a tactical role"),
		RoleForWave(1) == ERole::None && RoleForWave(2) == ERole::None && RoleForWave(3) == ERole::None);
	TestTrue(TEXT("Wave 4 opens with Schwarm"), RoleForWave(4) == ERole::Schwarm);
	TestTrue(TEXT("Wave 5 is Kessel"), RoleForWave(5) == ERole::Kessel);
	TestTrue(TEXT("Wave 6 is Belagerung"), RoleForWave(6) == ERole::Belagerung);
	TestTrue(TEXT("Role cycle repeats deterministically"),
		RoleForWave(7) == ERole::Schwarm && RoleForWave(10) == ERole::Schwarm
		&& RoleForWave(17) == ERole::Kessel && RoleForWave(20) == ERole::Kessel);
	for (int32 Wave = 4; Wave <= 18; Wave += 3)
	{
		bool bSchwarm = false;
		bool bKessel = false;
		bool bBelagerung = false;
		for (int32 Step = 0; Step < 3; ++Step)
		{
			const ERole Role = RoleForWave(Wave + Step);
			bSchwarm |= Role == ERole::Schwarm;
			bKessel |= Role == ERole::Kessel;
			bBelagerung |= Role == ERole::Belagerung;
		}
		TestTrue(TEXT("Every three consecutive role waves cover all three roles"), bSchwarm && bKessel && bBelagerung);
	}
	TestTrue(TEXT("Role text keys and summaries are filled"),
		FString(RoleKey(ERole::Schwarm)) == TEXT("schwarm") && FString(RoleName(ERole::Belagerung)) == TEXT("BELAGERUNG")
		&& !RoleSummary(ERole::Schwarm).IsEmpty() && !RoleSummary(ERole::Kessel).IsEmpty()
		&& !RoleSummary(ERole::Belagerung).IsEmpty() && RoleSummary(ERole::None).IsEmpty());
	TestEqual(TEXT("Schwarm target share is 600 per mille"), RoleThreatSharePermille(ERole::Schwarm), 600);
	TestEqual(TEXT("Kessel target share is 500 per mille"), RoleThreatSharePermille(ERole::Kessel), 500);
	TestEqual(TEXT("Belagerung target share is 450 per mille"), RoleThreatSharePermille(ERole::Belagerung), 450);
	TestTrue(TEXT("Role pools and predicates line up"),
		IsSchwarmType(TEXT("runner")) && IsSchwarmType(TEXT("swarm")) && IsKesselType(TEXT("tank"))
		&& IsKesselType(TEXT("shooter")) && IsBelagerungType(TEXT("mortar")) && IsBelagerungType(TEXT("tank"))
		&& !IsBelagerungType(TEXT("runner")) && !IsSchwarmType(TEXT("tank"))
		&& IsSwarmAgentType(TEXT("runner"), false) && !IsSwarmAgentType(TEXT("flyer"), true)
		&& !IsSwarmAgentType(TEXT("shardling"), false));
	TestEqual(TEXT("Threat costs hp half, damage double and armor triple rounded half up"),
		ThreatOf(WS2::FEnemyDef{ .Hp = 10.f, .Dmg = 2.f, .Armor = 1.f }), 12);
	TestEqual(TEXT("Threat rounds half up"), ThreatOf(WS2::FEnemyDef{ .Hp = 11.f, .Dmg = 2.f, .Armor = 1.f }), 13);
	WS2::FEnemyDef EmptyDef;
	EmptyDef.Hp = 0.f;
	EmptyDef.Dmg = 0.f;
	EmptyDef.Armor = 0.f;
	TestEqual(TEXT("Threat is at least one"), ThreatOf(EmptyDef), 1);

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	TestTrue(TEXT("Enemy database loads"), Db.EnsureLoaded() && Db.Enemies.Num() > 0);
	const int32 Healer = FindEnemy(Db, TEXT("healer"));
	const int32 Runner = FindEnemy(Db, TEXT("runner"));
	const int32 Tank = FindEnemy(Db, TEXT("tank"));
	TestTrue(TEXT("Test enemy types exist"), Healer != INDEX_NONE && Runner != INDEX_NONE && Tank != INDEX_NONE);
	if (Healer != INDEX_NONE && Runner != INDEX_NONE && Tank != INDEX_NONE)
	{
		TArray<FGroup> Groups;
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Groups.Add({ Tank, 1 });
		}
		for (int32 Index = 0; Index < 20; ++Index)
		{
			Groups.Add({ Healer, 1 });
		}
		const TArray<FGroup> Original = Groups;
		const int32 OriginalEntries = PackEntries(Groups);
		const FBudgetResult Result = ApplyRoleBudget(Groups, 5, Db, WS2ArenaEvents::EWavePattern::Mixed, false);
		TestEqual(TEXT("Role budget keeps entry count"), PackEntries(Groups), OriginalEntries);
		TestEqual(TEXT("Role budget keeps pack sequence"), Groups.Num(), Original.Num());
		bool bPackSame = Groups.Num() == Original.Num();
		for (int32 Index = 0; Index < FMath::Min(Groups.Num(), Original.Num()); ++Index)
		{
			bPackSame &= Groups[Index].Pack == Original[Index].Pack;
		}
		TestTrue(TEXT("Every group keeps its authored pack size"), bPackSame);
		TestTrue(TEXT("Kessel converts neutral groups into role types"),
			Result.RoleEntries > 0 && Result.RoleThreat > 0 && Result.RoleSharePermille > 0 && Result.Rest < Result.Budget);
		TestTrue(TEXT("Spend stays inside the five percent budget band"),
			FMath::Abs(Result.Spent - Result.Budget) * 1000 <= Result.Budget * ThreatBudgetBandPermille);
		TestTrue(TEXT("No base type vanishes"), [&]()
		{
			for (const FGroup& Old : Original)
			{
				bool bFound = false;
				for (const FGroup& New : Groups)
				{
					bFound |= New.DefIndex == Old.DefIndex;
				}
				if (!bFound) return false;
			}
			return true;
		}());
		TArray<FGroup> Second = Original;
		const FBudgetResult SecondResult = ApplyRoleBudget(Second, 5, Db, WS2ArenaEvents::EWavePattern::Mixed, false);
		bool bDeterministic = Groups.Num() == Second.Num() && Result.Budget == SecondResult.Budget
			&& Result.Spent == SecondResult.Spent;
		for (int32 Index = 0; Index < FMath::Min(Groups.Num(), Second.Num()); ++Index)
		{
			bDeterministic &= Groups[Index].DefIndex == Second[Index].DefIndex;
		}
		TestTrue(TEXT("Role budget is deterministic"), bDeterministic);

		TArray<FGroup> PatternGroups;
		for (int32 Index = 0; Index < 20; ++Index)
		{
			PatternGroups.Add({ Healer, 1 });
		}
		const FBudgetResult PatternResult = ApplyRoleBudget(PatternGroups, 5, Db,
			WS2ArenaEvents::EWavePattern::Ranged, true);
		int32 BeforeClass = 0;
		int32 AfterClass = 0;
		for (int32 Index = 0; Index < 20; ++Index)
		{
			BeforeClass += WS2ArenaEvents::IsPatternClassEnemy(WS2ArenaEvents::EWavePattern::Ranged,
				Db.EnemyByIndex(Original[Index].DefIndex).Id) ? Original[Index].Pack : 0;
			AfterClass += WS2ArenaEvents::IsPatternClassEnemy(WS2ArenaEvents::EWavePattern::Ranged,
				Db.EnemyByIndex(PatternGroups[Index].DefIndex).Id) ? PatternGroups[Index].Pack : 0;
		}
		TestEqual(TEXT("Pattern class entry count is preserved by role trades"), AfterClass, BeforeClass);
		TestTrue(TEXT("Pattern role budget still respects the band"),
			FMath::Abs(PatternResult.Spent - PatternResult.Budget) * 1000 <= PatternResult.Budget * ThreatBudgetBandPermille);

		TArray<FGroup> Opening = { { Runner, 2 }, { Healer, 1 } };
		const TArray<FGroup> OpeningBefore = Opening;
		ApplyRoleBudget(Opening, 2, Db, WS2ArenaEvents::EWavePattern::Mixed, false);
		TestTrue(TEXT("Opening waves keep their untouched groups"),
			Opening.Num() == OpeningBefore.Num() && Opening[0].DefIndex == OpeningBefore[0].DefIndex
			&& Opening[1].DefIndex == OpeningBefore[1].DefIndex);
	}

	TArray<FSwarmNeighbor> NoNeighbors;
	TestTrue(TEXT("Isolated swarm agents get no boid offset"),
		ComputeSwarmOffset(FVector2D::ZeroVector, NoNeighbors).IsNearlyZero());
	TArray<FSwarmNeighbor> OneNeighbor = { { FVector2D(30.f, 0.f), FVector2D::ZeroVector, 12.f } };
	TestTrue(TEXT("One neighbour is not enough for a swarm offset"),
		ComputeSwarmOffset(FVector2D::ZeroVector, OneNeighbor).IsNearlyZero());
	TArray<FSwarmNeighbor> Separating = {
		{ FVector2D(10.f, 0.f), FVector2D::ZeroVector, 12.f },
		{ FVector2D(20.f, 0.f), FVector2D::ZeroVector, 12.f } };
	const FVector2D SeparationOffset = ComputeSwarmOffset(FVector2D::ZeroVector, Separating);
	TestTrue(TEXT("Separation pushes an overlapping agent away from its neighbours"), SeparationOffset.X < 0.f);
	TArray<FSwarmNeighbor> Cohesive = {
		{ FVector2D(300.f, 0.f), FVector2D::ZeroVector, 12.f },
		{ FVector2D(300.f, 0.f), FVector2D::ZeroVector, 12.f } };
	const FVector2D CohesionOffset = ComputeSwarmOffset(FVector2D::ZeroVector, Cohesive);
	TestTrue(TEXT("Cohesion pulls toward the group centre with 0.15 weight"),
		FMath::IsNearlyEqual(CohesionOffset.X, 0.15f, 0.01f) && FMath::Abs(CohesionOffset.Y) < 0.001f);
	TArray<FSwarmNeighbor> Aligned = {
		{ FVector2D(300.f, 0.f), FVector2D(0.f, 1.f), 12.f },
		{ FVector2D(0.f, 300.f), FVector2D(0.f, 1.f), 12.f } };
	const FVector2D AlignmentOnly = ComputeSwarmOffset(FVector2D::ZeroVector, Aligned);
	TArray<FSwarmNeighbor> AlignedEight = Aligned;
	for (int32 Index = 0; Index < 6; ++Index)
	{
		AlignedEight.Add({ FVector2D(300.f, 0.f), FVector2D(0.f, 1.f), 12.f });
	}
	TArray<FSwarmNeighbor> AlignedMany = AlignedEight;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		AlignedMany.Add({ FVector2D(-300.f, 0.f), FVector2D(1.f, 0.f), 12.f });
	}
	TestTrue(TEXT("Alignment adds the mean neighbour direction"),
		AlignmentOnly.Y > 0.1f);
	TestTrue(TEXT("Neighbour cap uses only the first eight entries"),
		ComputeSwarmOffset(FVector2D::ZeroVector, AlignedEight).Equals(
			ComputeSwarmOffset(FVector2D::ZeroVector, AlignedMany), 0.001f));
	return true;
}

#endif
