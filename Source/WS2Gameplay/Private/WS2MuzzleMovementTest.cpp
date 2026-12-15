#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2GameMode.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MuzzleMovementTest, "WS2.Combat.Muzzle.ResolvedMovement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MuzzleMovementTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("world"), World)) { return false; }
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2GameMode* Mode = World->SpawnActor<AWS2GameMode>();
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd)
		|| !TestNotNull(TEXT("game mode"), Mode) || !TestNotNull(TEXT("pawn"), Pawn))
	{
		World->DestroyWorld(false);
		return false;
	}
	Mode->Arena = Arena;
	Mode->Crowd = Crowd;
	Crowd->Init(Arena, Pawn, Mode);
	UWS2WeaponComponent* Weapon = NewObject<UWS2WeaponComponent>(Pawn);
	Weapon->OwnerPawn = Pawn;
	Weapon->GameMode = Mode;
	Weapon->SetWeapon(TEXT("pistol"), 0);
	if (!TestNotNull(TEXT("pistol definition"), Weapon->GetDef()))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Start on the near side of a solid wall; the final case keeps pressing it.
	AWS2Arena::FBlock Wall;
	Wall.Min = FVector2D(700, 400);
	Wall.Max = FVector2D(740, 600);
	Arena->Blocks.Add(Wall);
	const auto Place = [&](const FVector2D& Position)
	{
		Pawn->SetActorLocation(FVector(Arena->ArenaToWorld(Position), 42.0));
	};
	const auto FireAndCheck = [&](const TCHAR* Label, float ExpectedSize)
	{
		Crowd->ActiveWeaponFx.Reset();
		const FVector2D Origin = Pawn->GetArenaPos();
		Weapon->FireAt(Origin, Origin + FVector2D(200, 0), true);
		const FWS2WeaponFx* Muzzle = Crowd->ActiveWeaponFx.FindByPredicate(
			[](const FWS2WeaponFx& Fx) { return Fx.Kind == EWS2WeaponFxKind::Muzzle; });
		if (TestNotNull(Label, Muzzle))
		{
			TestTrue(FString::Printf(TEXT("%s uses resolved movement"), Label),
				FMath::IsNearlyEqual(Muzzle->Size, ExpectedSize));
		}
		Crowd->UpdateNetSnapshot();
		const FWS2WeaponFx* Replicated = Crowd->NetWeaponFx.FindByPredicate(
			[](const FWS2WeaponFx& Fx) { return Fx.Kind == EWS2WeaponFxKind::Muzzle; });
		if (TestNotNull(TEXT("muzzle included in replicated snapshot"), Replicated))
		{
			TestTrue(TEXT("client snapshot keeps the authoritative muzzle scale"),
				FMath::IsNearlyEqual(Replicated->Size, ExpectedSize));
		}
	};

	Place(FVector2D(500, 500));
	Pawn->ApplyMovementStep(0.02f, FVector2D::ZeroVector);
	FireAndCheck(TEXT("standing"), 1.0f);
	Pawn->ApplyMovementStep(0.02f, FVector2D(1, 0));
	TestTrue(TEXT("unobstructed movement changes position"), Pawn->MovedDuringLastStep());
	FireAndCheck(TEXT("moving"), 1.12f);
	Place(FVector2D(700 - Pawn->GetRadius(), 500));
	Pawn->ApplyMovementStep(0.02f, FVector2D(1, 0));
	TestTrue(TEXT("input still points into the wall"), !Pawn->GetLastMoveDirection().IsNearlyZero());
	TestFalse(TEXT("wall prevents actual movement"), Pawn->MovedDuringLastStep());
	FireAndCheck(TEXT("pressing against wall"), 1.0f);
	Pawn->ApplyMovementStep(0.02f, FVector2D(-1, 0));
	TestTrue(TEXT("moving away from the wall changes position"), Pawn->MovedDuringLastStep());
	Pawn->SetLanReconnectParked(true);
	TestFalse(TEXT("a parked disconnected player does not retain the last movement"), Pawn->MovedDuringLastStep());

	// The railgun is hitscan: it must still emit a muzzle flash next to its beam
	// so the barrel visibly fires instead of only drawing the beam.
	Pawn->SetLanReconnectParked(false);
	Weapon->SetWeapon(TEXT("railgun"), 0);
	Crowd->ActiveWeaponFx.Reset();
	Place(FVector2D(500, 500));
	const FVector2D RailOrigin = Pawn->GetArenaPos();
	Weapon->FireAt(RailOrigin, RailOrigin + FVector2D(200, 0), true);
	TestTrue(TEXT("railgun emits a muzzle flash cue"),
		Crowd->ActiveWeaponFx.ContainsByPredicate(
			[](const FWS2WeaponFx& Fx) { return Fx.Kind == EWS2WeaponFxKind::Muzzle; }));
	TestTrue(TEXT("railgun keeps its beam cue"),
		Crowd->ActiveWeaponFx.ContainsByPredicate(
			[](const FWS2WeaponFx& Fx) { return Fx.Kind == EWS2WeaponFxKind::Beam; }));

	World->DestroyWorld(false);
	return true;
}
#endif
