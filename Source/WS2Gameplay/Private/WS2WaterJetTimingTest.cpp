#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2PlayerPawn.h"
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
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	if (!TestNotNull(TEXT("hose owner"), Pawn))
	{
		World->DestroyWorld(false);
		return false;
	}
	const FVector2D End = Crowd->SustainWaterHose(*Pawn, Nozzle, Target, 0.30f, 20.f);
	TestEqual(TEXT("clear space keeps the requested reach"), End, Target);
	TestEqual(TEXT("the stream starts at the physical nozzle"), Crowd->ActiveWeaponFx.Last().Start, FVector2D(Nozzle));
	const FWS2WeaponFx& Initial = Crowd->ActiveWeaponFx.Last();
	TestTrue(TEXT("the front reaches full length smoothly"), WaterJetFront(Initial, 0.09f) == 1.0);
	TestTrue(TEXT("a fresh stream grows in from the nozzle"), WaterJetFront(Initial, 0.02f) < 1.0);
	TestTrue(TEXT("no gaps between pressure ticks"), Lifetime(Initial) > 0.30f);
	const float StartedAt = Initial.StartedAt;
	Crowd->SustainWaterHose(*Pawn, Nozzle, Target + FVector2D(10.0, 0.0), 0.30f, 20.f);
	TestEqual(TEXT("a pressure tick refreshes the same stream"), Crowd->ActiveWeaponFx.Num(), 1);
	TestEqual(TEXT("flow animation is not restarted by a pressure tick"), Crowd->ActiveWeaponFx.Last().StartedAt, StartedAt);

	FWS2WeaponFx MotionSample;
	MotionSample.Start = FVector2D(0.0, 80.0);
	MotionSample.End = FVector2D(420.0, 80.0);
	MotionSample.PreviousHoseStart = FVector2D::ZeroVector;
	MotionSample.PreviousHoseEnd = FVector2D(420.0, 0.0);
	MotionSample.HoseSampleAt = 3.f;
	MotionSample.PreviousHoseAt = 2.85f;
	const FVector2D LiveNozzle(0.0, 98.0);
	TestEqual(TEXT("moving spray is pinned to the live nozzle"),
		WaterHoseCenter(MotionSample, LiveNozzle, MotionSample.End, 3.0, 0.0), LiveNozzle);
	TestTrue(TEXT("water already in flight retains its previous path when the nozzle moves"),
		WaterHoseCenter(MotionSample, LiveNozzle, MotionSample.End, 3.0, 0.85).Y < 48.0);
	TestEqual(TEXT("the head catches up after the travel time"),
		WaterHoseCenter(MotionSample, LiveNozzle, MotionSample.End, 3.20, 1.0), MotionSample.End);

	AWS2Arena::FBlock Wall;
	Wall.Min = FVector2D(210.0, -30.0);
	Wall.Max = FVector2D(220.0, 30.0);
	Arena->Blocks.Add(Wall);
	const FVector2D Clipped = Crowd->SustainWaterHose(*Pawn, Nozzle, Target, 0.30f, 20.f);
	TestTrue(TEXT("pressure damage and the visual stream terminate at the same cover face"),
		FMath::IsNearlyEqual(Clipped.X, Wall.Min.X) &&
		Crowd->ActiveWeaponFx[0].End.Equals(Arena->ArenaToWorld(Clipped)));
	TestTrue(TEXT("cover produces a wet impact"), Crowd->ActiveWeaponFx.Last().Kind == EWS2WeaponFxKind::CoverSplash);

	Crowd->EmitWeaponFx(EWS2WeaponFxKind::WaterJet, EWS2WeaponStyle::Water, Origin, Target, 38.f, 86.f, &Nozzle);
	const FWS2WeaponFx& Ability = Crowd->ActiveWeaponFx.Last();
	TestTrue(TEXT("a legacy one-shot water cue still expires normally"),
		Ability.WaterHoseSeconds == 0.f && FMath::IsNearlyEqual(Lifetime(Ability), 0.46f));
	World->DestroyWorld(false);
	return true;
}

#endif
