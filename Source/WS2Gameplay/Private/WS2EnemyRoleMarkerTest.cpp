#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Data.h"
#include "WS2EnemyRoleMarker.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2EnemyRoleMarkerTest, "WS2.Combat.Clarity.EnemyRoleMarkers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2EnemyRoleMarkerTest::RunTest(const FString& Parameters)
{
	using E = EWS2EnemyRoleMarker;
	TestEqual(TEXT("shooter maps to its role"), WS2EnemyRoleMarker::ForId(TEXT("shooter")), E::Shooter);
	TestEqual(TEXT("spitter maps to its role"), WS2EnemyRoleMarker::ForId(TEXT("spitter")), E::Spitter);
	TestEqual(TEXT("mortar maps to its role"), WS2EnemyRoleMarker::ForId(TEXT("mortar")), E::Mortar);
	TestEqual(TEXT("healer maps to its role"), WS2EnemyRoleMarker::ForId(TEXT("healer")), E::Healer);
	TestEqual(TEXT("summoner maps to its role"), WS2EnemyRoleMarker::ForId(TEXT("summoner")), E::Summoner);
	TestEqual(TEXT("ordinary enemy has no role"), WS2EnemyRoleMarker::ForId(TEXT("walker")), E::None);

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	for (int32 Index = 0; Index < Db.Enemies.Num(); ++Index)
	{
		TestEqual(TEXT("def index and id agree"),
			WS2EnemyRoleMarker::ForDefIndex(Index), WS2EnemyRoleMarker::ForId(Db.Enemies[Index].Id));
	}
	TestEqual(TEXT("invalid def index has no role"), WS2EnemyRoleMarker::ForDefIndex(-1), E::None);

	TSet<FString> Colors;
	TMap<int32, int32> BarCounts;
	TSet<FString> Signatures;
	for (int32 RoleIndex = 1; RoleIndex < static_cast<int32>(E::Count); ++RoleIndex)
	{
		const E Role = static_cast<E>(RoleIndex);
		const FLinearColor Color = WS2EnemyRoleMarker::Color(Role);
		Colors.Add(FString::Printf(TEXT("%.2f/%.2f/%.2f"), Color.R, Color.G, Color.B));
		TestTrue(TEXT("each role has a label"), FString(WS2EnemyRoleMarker::Label(Role)).Len() > 0);
		TestEqual(TEXT("each role has arrow priority"), WS2EnemyRoleMarker::Priority(Role), 1);

		TArray<WS2EnemyRoleMarker::FBar> Bars;
		WS2EnemyRoleMarker::BuildBars(Role, 14.f, 0.0, Bars);
		TestTrue(TEXT("every role draws bars"), Bars.Num() > 0);
		BarCounts.Add(RoleIndex, Bars.Num());
		FString Signature;
		for (const WS2EnemyRoleMarker::FBar& Bar : Bars)
		{
			TestTrue(TEXT("bar centre stays outside the body"), Bar.Offset.Size() >= 18.0);
			TestTrue(TEXT("bar has positive size"), Bar.Length > 0.0 && Bar.Width > 0.0);
			Signature += FString::Printf(TEXT("%d/%.0f/%.0f;"), Bars.Num(),
				FMath::RoundToDouble(Bar.Length * 10.0), FMath::RoundToDouble(Bar.Width * 10.0));
		}
		Signatures.Add(Signature);
	}
	TestEqual(TEXT("role colours are distinct"), Colors.Num(), 5);
	TestEqual(TEXT("role shapes are distinct"), Signatures.Num(), 5);
	TestEqual(TEXT("shooter draws four tick marks"), BarCounts.FindRef(static_cast<int32>(E::Shooter)), 4);
	TestEqual(TEXT("spitter draws three bars"), BarCounts.FindRef(static_cast<int32>(E::Spitter)), 3);
	TestEqual(TEXT("mortar draws four corner brackets"), BarCounts.FindRef(static_cast<int32>(E::Mortar)), 8);
	TestEqual(TEXT("healer draws four diamonds"), BarCounts.FindRef(static_cast<int32>(E::Healer)), 4);
	TestEqual(TEXT("summoner draws six dots"), BarCounts.FindRef(static_cast<int32>(E::Summoner)), 6);
	TestEqual(TEXT("empty role has no priority"), WS2EnemyRoleMarker::Priority(E::None), 0);

	TArray<WS2EnemyRoleMarker::FBar> Unrotated, Rotated;
	WS2EnemyRoleMarker::BuildBars(E::Shooter, 14.f, 0.0, Unrotated);
	WS2EnemyRoleMarker::BuildBars(E::Shooter, 14.f, UE_DOUBLE_PI * 0.5, Rotated);
	TestTrue(TEXT("spin rotates the whole sign"), Unrotated.Num() == Rotated.Num() && Unrotated.Num() > 0
		&& !Unrotated[0].Offset.Equals(Rotated[0].Offset, 0.01));
	return true;
}
#endif
