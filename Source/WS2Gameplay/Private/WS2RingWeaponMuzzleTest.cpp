#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponVisualProfile.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2RingWeaponMuzzleTest, "WS2.Combat.WeaponRing.GripMount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2RingWeaponMuzzleTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator,
		SpawnParameters);
	if (!TestNotNull(TEXT("hero pawn"), Pawn))
	{
		World->DestroyWorld(false);
		return false;
	}
	Pawn->HeroId = TEXT("sylvia");
	Pawn->BuildHeroRig();
	USkeletalMeshComponent* Rig = Pawn->HeroRig;
	if (!TestNotNull(TEXT("hero rig"), Rig) || !TestNotNull(TEXT("rig mesh"), Rig->GetSkeletalMeshAsset()))
	{
		World->DestroyWorld(false);
		return false;
	}
	Rig->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	// Six ring weapons, with the hose presented from slot 1. The evaluated hero
	// pose must never pull a ring weapon back to the animated hand: that moved
	// the visible pipe and its muzzle away from the ring pose.
	Pawn->CarriedWeaponIds.Init(FName(TEXT("loeschwasser")), 6);
	Pawn->AimDir = FVector2D(1.f, 0.f);
	Pawn->PlayWeaponAttack(TEXT("loeschwasser"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Water, 1);
	Pawn->UpdateWeaponPresentation();
	UStaticMeshComponent* Held = Pawn->HeldWeapon;
	if (!TestNotNull(TEXT("held weapon"), Held) || !TestTrue(TEXT("held mesh"), Held->GetStaticMesh() != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}
	const FVector RingLocation = Held->GetComponentLocation();
	const TOptional<FVector> RingMuzzle = Pawn->GetRenderedWeaponEmitter(TEXT("loeschwasser"),
		EWS2WeaponStyle::Water, 1);
	TestTrue(TEXT("the ring weapon has a rendered muzzle"), RingMuzzle.IsSet());

	// Finalized bones run the grip callback in the real game every frame.
	for (int32 Frame = 0; Frame < 4; ++Frame)
	{
		Rig->TickAnimation(0.04f, false);
		Rig->RefreshBoneTransforms();
	}
	TestTrue(TEXT("the visible ring weapon stays at its ring pose after the hero rig updates"),
		Held->GetComponentLocation().Equals(RingLocation, 0.1f));
	const TOptional<FVector> StableMuzzle = Pawn->GetRenderedWeaponEmitter(TEXT("loeschwasser"),
		EWS2WeaponStyle::Water, 1);
	TestTrue(TEXT("the rendered muzzle stays on the ring weapon"), RingMuzzle.IsSet() && StableMuzzle.IsSet()
		&& FVector::Dist(RingMuzzle.GetValue(), StableMuzzle.GetValue()) < 0.1f);
	TestTrue(TEXT("the shot origin still agrees with the ring muzzle"), StableMuzzle.IsSet()
		&& FVector::Dist(Pawn->GetWeaponEmitterWorld(TEXT("loeschwasser"), FVector2D(1.f, 0.f),
			EWS2WeaponStyle::Water, 1), StableMuzzle.GetValue()) < 1.0f);

	// The same guard must hold for every other ring slot.
	for (int32 Slot = 0; Slot < 6; ++Slot)
	{
		if (Slot == 1)
		{
			continue;
		}
		Pawn->PlayWeaponAttack(TEXT("loeschwasser"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Water, Slot);
		Pawn->UpdateWeaponPresentation();
		const FVector SlotLocation = Pawn->HeldWeapon->GetComponentLocation();
		Rig->TickAnimation(0.04f, false);
		Rig->RefreshBoneTransforms();
		TestTrue(TEXT("each ring slot keeps its drawn weapon through the rig update"),
			Pawn->HeldWeapon->GetComponentLocation().Equals(SlotLocation, 0.1f));
	}

	World->DestroyWorld(false);
	return true;
}

#endif
