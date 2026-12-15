#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2PlayerPawn.h"
#include "WS2ProjectileCover.h"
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

	// Two hose weapons must keep two streams, each with its own nozzle.
	const FVector SecondNozzle(Arena->ArenaToWorld(FVector2D(-35.0, 0.0)), 55.0);
	Crowd->SustainWaterHose(*Pawn, SecondNozzle, Target, 0.30f, 20.f, 3, FName(TEXT("loeschwasser")));
	TestEqual(TEXT("a second hose weapon opens its own stream"), Crowd->ActiveWeaponFx.Num(), 2);
	const FWS2WeaponFx* SecondStream = Crowd->ActiveWeaponFx.FindByPredicate([](const FWS2WeaponFx& Fx)
	{
		return Fx.WaterHoseSlot == 3;
	});
	TestTrue(TEXT("each hose keeps its own nozzle"),
		SecondStream && SecondStream->Start.Equals(FVector2D(SecondNozzle)));
	TestTrue(TEXT("the first hose keeps its own stream"),
		Crowd->ActiveWeaponFx[0].WaterHoseSlot == INDEX_NONE);
	Crowd->SustainWaterHose(*Pawn, SecondNozzle, Target, 0.30f, 20.f, 3, FName(TEXT("loeschwasser")));
	TestEqual(TEXT("a second pressure tick keeps both streams alive"), Crowd->ActiveWeaponFx.Num(), 2);

	// A jet that crosses an enemy sprays on that body, not only on the ground
	// at its far end. The damage reach stays unchanged.
	{
		AWS2Crowd::FEnemy Dummy;
		Dummy.bAlive = true;
		Dummy.Pos = FVector2D(180.0, 0.0);
		Dummy.Radius = 12.f;
		Dummy.Hp = Dummy.MaxHp = 100000.f;
		Crowd->Enemies.Add(Dummy);
		const FVector2D BodyReach = Crowd->SustainWaterHose(*Pawn, Nozzle, Target, 0.30f, 20.f);
		TestEqual(TEXT("an enemy does not shorten the damage reach"), BodyReach, Target);
		const FWS2WeaponFx* BodySplash = nullptr;
		for (int32 Index = Crowd->ActiveWeaponFx.Num() - 1; Index >= 0; --Index)
		{
			const FWS2WeaponFx& Fx = Crowd->ActiveWeaponFx[Index];
			if (Fx.Kind == EWS2WeaponFxKind::Impact && Fx.Style == EWS2WeaponStyle::Water)
			{
				BodySplash = &Fx;
				break;
			}
		}
		TestNotNull(TEXT("an enemy contact produces a water splash"), BodySplash);
		if (BodySplash)
		{
			TestTrue(TEXT("the enemy splash sits on the hit body"),
				FVector2D::Distance(BodySplash->Start, Arena->ArenaToWorld(FVector2D(180.0, 0.0))) < 2.0);
			TestTrue(TEXT("the enemy splash sits at chest height, not on the floor"),
				BodySplash->StartHeight > 35.f && BodySplash->StartHeight < 90.f);
		}
		Crowd->Enemies.Pop(EAllowShrinking::No);
	}

	// The hose muzzle must sit inside the drawn pipe.
	const FVector Muzzle = MuzzleLocal(TEXT("loeschwasser"), EWS2WeaponStyle::Water);
	TestTrue(TEXT("the hose muzzle points forward"), Muzzle.X > 1.0);
	if (const UStaticMesh* HoseMesh = LoadObject<UStaticMesh>(nullptr,
		*StarterMeshPath(ModelId(TEXT("loeschwasser"), EWS2WeaponStyle::Water))))
	{
		const FBox HoseBox = HoseMesh->GetBoundingBox();
		TestTrue(TEXT("the hose muzzle never floats ahead of the model tip"),
			HoseBox.IsValid && HoseBox.IsInsideOrOn(Muzzle));
	}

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
	TestEqual(TEXT("the fresh pressure impulse remains pinned to the authoritative impact"),
		WaterHoseCenter(MotionSample, LiveNozzle, MotionSample.End, 3.0, 1.0), MotionSample.End);

	FWS2WeaponFx AimTurn = MotionSample;
	AimTurn.Start = FVector2D::ZeroVector;
	AimTurn.End = FVector2D(420.0, 80.0);
	const FVector2D BeforeTurn(210.0, 0.0);
	TestTrue(TEXT("the middle of the water carries its previous path through the pressure tick"),
		WaterHoseCenter(AimTurn, FVector2D::ZeroVector, AimTurn.End, 3.0, 0.5).Equals(BeforeTurn));
	TestTrue(TEXT("the middle of the water settles to the new path after the travel time"),
		WaterHoseCenter(AimTurn, FVector2D::ZeroVector, AimTurn.End, 3.20, 0.5).Equals(FVector2D(210.0, 40.0)));

	// Recreate fresh impulse frame 178 / draw frame 179. The wall is synthetic:
	// this tests a possible cover-edge divergence, not an observed mis-hit.
	const FVector2D AuthorityStart(29.417, 97.653);
	const FVector2D RenderedStart(71.528, 135.244);
	const FVector2D SampleTarget(-299.702, 667.429);
	AWS2Arena::FBlock SyntheticEdge;
	SyntheticEdge.Min = FVector2D(-105.0, 360.0);
	SyntheticEdge.Max = FVector2D(-95.0, 400.0);
	TArray<AWS2Arena::FBlock> SyntheticBlocks;
	SyntheticBlocks.Add(SyntheticEdge);
	WS2ProjectileCover::FHit AuthorityContact;
	WS2ProjectileCover::FHit RenderContact;
	TestFalse(TEXT("sampled authority ray clears the hypothetical cover edge"),
		WS2ProjectileCover::FirstContact(AuthorityStart, SampleTarget, 0.f, SyntheticBlocks, AuthorityContact));
	TestTrue(TEXT("the sampled visual ray can encounter that same edge"),
		WS2ProjectileCover::FirstContact(RenderedStart, SampleTarget, 0.f, SyntheticBlocks, RenderContact));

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
