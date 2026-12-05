#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2VolleyImpactBudgetTest, "WS2.Combat.Impact.TwelveDartVolley",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2VolleyImpactBudgetTest::RunTest(const FString& Parameters)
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
	for (int32 Index = 0; Index < 12; ++Index)
	{
		Crowd->EmitWeaponFx(EWS2WeaponFxKind::Impact, EWS2WeaponStyle::Brass,
			FVector2D::ZeroVector, FVector2D(Index * 10.f, 0.f), 1.f, 0.f);
	}
	TestEqual(TEXT("all twelve impacts survive a simultaneous volley"), Crowd->ActiveWeaponFx.Num(), 12);
	for (int32 Index = 0; Index < 10; ++Index)
	{
		Crowd->EmitWeaponFx(EWS2WeaponFxKind::Impact, EWS2WeaponStyle::Brass,
			FVector2D::ZeroVector, FVector2D(Index * 10.f, 0.f), 1.f, 0.f);
	}
	TestEqual(TEXT("the per-frame effect budget stays bounded"), Crowd->ActiveWeaponFx.Num(), 16);
	World->DestroyWorld(false);
	return true;
}

#endif
