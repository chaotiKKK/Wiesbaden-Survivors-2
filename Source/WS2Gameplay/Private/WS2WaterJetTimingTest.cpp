#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2WeaponVisualProfile.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WaterJetTimingTest, "WS2.Combat.WeaponEffects.WaterJetTiming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WaterJetTimingTest::RunTest(const FString& Parameters)
{
	using namespace WS2WeaponVisual;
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
	const FVector2D Origin = FVector2D::ZeroVector;
	const FVector2D Target(350.0, 0.0);
	const FVector Nozzle(Arena->ArenaToWorld(FVector2D(35.0, 0.0)), 42.0);
	const auto FireJet = [&](float Speed, const FVector& VisualOrigin)
	{
		Crowd->EmitWeaponFx(EWS2WeaponFxKind::WaterJet, EWS2WeaponStyle::Water, Origin, Target,
			24.f, 17.f, &VisualOrigin, Speed);
		return Crowd->ActiveWeaponFx.Last();
	};
	const FWS2WeaponFx Starter = FireJet(700.f, Nozzle);
	TestTrue(TEXT("the cue still starts at the physical nozzle"), Starter.Start.Equals(FVector2D(Nozzle)));
	TestTrue(TEXT("350 units at 700 units per second take 0.5 seconds"),
		FMath::IsNearlyEqual(Starter.WaterTravelSeconds, 0.5f));
	TestTrue(TEXT("after 100 ms the front is only one fifth along the visual path"),
		FMath::IsNearlyEqual(WaterJetSpan(Starter, 0.1f).Front, 0.2, 1.e-6));
	const FWaterJetSpan BeforeNextShot = WaterJetSpan(Starter, 0.30f);
	TestTrue(TEXT("the standard firing cadence keeps the jet fed at the nozzle"),
		BeforeNextShot.Tail == 0.0 && FMath::IsNearlyEqual(BeforeNextShot.Front, 0.60, 1.e-6));
	const FWaterJetSpan Midair = WaterJetSpan(Starter, 0.36f);
	TestTrue(TEXT("after release, the wet segment advances as a bounded pulse"),
		Midair.Tail > 0.0 && Midair.Front > Midair.Tail && Midair.Front < 1.0);
	TestTrue(TEXT("the front arrives at the nominal impact time and the tail remains behind"),
		WaterJetSpan(Starter, 0.5f).Front == 1.0 && WaterJetSpan(Starter, 0.5f).Tail < 1.0);
	TestTrue(TEXT("the jet is retained until its tail clears the endpoint"),
		FMath::IsNearlyEqual(WaterJetSpan(Starter, Lifetime(Starter)).Tail, 1.0, 1.e-6));
	TestTrue(TEXT("weapon speed upgrades move both the simulation and the visible front faster"),
		FMath::IsNearlyEqual(FireJet(1000.f, Nozzle).WaterTravelSeconds, 0.35f));

	AWS2Arena::FBlock Wall;
	Wall.Min = FVector2D(210.0, -30.0);
	Wall.Max = FVector2D(220.0, 30.0);
	Arena->Blocks.Add(Wall);
	const FWS2WeaponFx Clipped = FireJet(700.f, Nozzle);
	TestTrue(TEXT("the jet ends on the true cover face when the radius-expanded collider reaches it"),
		Clipped.End.Equals(Arena->ArenaToWorld(FVector2D(210.0, 0.0))) &&
		FMath::IsNearlyEqual(Clipped.WaterTravelSeconds, 201.f / 700.f));

	const FVector BeyondFace(Arena->ArenaToWorld(FVector2D(225.0, 0.0)), 42.0);
	const FWS2WeaponFx Protruding = FireJet(700.f, BeyondFace);
	TestTrue(TEXT("a nozzle beyond cover never sends the visual jet back toward the player"),
		Protruding.End.Equals(Protruding.Start));

	const FWS2WeaponFx Ability = FireJet(0.f, Nozzle);
	TestTrue(TEXT("untimed area ability retains its rapid full-spray animation"),
		Ability.WaterTravelSeconds == 0.f && FMath::IsNearlyEqual(Lifetime(Ability), 0.46f) &&
		WaterJetSpan(Ability, 0.1f).Front == 1.0);

	Arena->Blocks[0].Min = FVector2D(100.0, 10.0);
	Arena->Blocks[0].Max = FVector2D(110.0, 30.0);
	const FVector OffsetNozzle(Arena->ArenaToWorld(FVector2D(35.0, 28.0)), 42.0);
	const FWS2WeaponFx NozzleClipped = FireJet(700.f, OffsetNozzle);
	TestTrue(TEXT("the visual ray also respects cover that misses the centerline collider"),
		FMath::IsNearlyEqual(Arena->WorldToArena(NozzleClipped.End).X, 100.0) &&
		FMath::IsNearlyEqual(NozzleClipped.WaterTravelSeconds, 100.f / 700.f));
	World->DestroyWorld(false);
	return true;
}

#endif
