#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Net/UnrealNetwork.h"
#include "WS2Arena.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BodyFacingTest, "WS2.Movement.BodyFacing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BodyFacingTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World)) { return false; }
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	if (!TestNotNull(TEXT("pawn"), Pawn) || !TestNotNull(TEXT("arena"), Arena))
	{
		World->DestroyWorld(false);
		return false;
	}
	WS2::FDatabase::Get().EnsureLoaded();

	// Enemy retargeting and firing can change weapon aim without turning the body.
	Pawn->AimDir = FVector2D(-1.0, 0.0);
	Pawn->WeaponFireView.Direction = FVector2D(0.0, -1.0);
	Pawn->WeaponFireView.WeaponId = FName(TEXT("pistol"));
	Pawn->WeaponFireView.FiredAt = 0.f;
	Pawn->UpdateBodyPresentation(0.05f, false, false);
	TestTrue(TEXT("stationary body ignores enemy aim"), Pawn->BodyFacingDirection().Equals(FVector2D(1.0, 0.0), 0.01));
	TestTrue(TEXT("firing direction remains independent"),
		Pawn->ResolveWeaponFacing(TEXT("pistol"), 0.f).Equals(FVector2D(0.0, -1.0), 0.01));

	// Actual movement changes the desired yaw, while presentation turns smoothly.
	Pawn->ApplyMovementStep(0.1f, FVector2D(0.0, 1.0));
	Pawn->UpdateBodyPresentation(0.1f, false, false);
	TestTrue(TEXT("turn is neither instant nor stationary"), Pawn->BodyFacingYaw > 1.f && Pawn->BodyFacingYaw < 89.f);
	for (int32 Step = 0; Step < 4; ++Step) { Pawn->UpdateBodyPresentation(0.1f, false, false); }
	TestTrue(TEXT("body settles facing actual movement"), Pawn->BodyFacingDirection().Equals(FVector2D(0.0, 1.0), 0.01));
	Pawn->AimDir = FVector2D(1.0, 0.0);
	Pawn->UpdateBodyPresentation(0.1f, false, false);
	TestTrue(TEXT("stopping retains movement facing despite retargeting"), Pawn->BodyFacingDirection().Equals(FVector2D(0.0, 1.0), 0.01));

	// An attempted move into the boundary is not actual movement and must not
	// overwrite the last direction.
	const float RightEdge = static_cast<float>(Arena->GetExtent().X * 0.5 - 70.0 - Pawn->Radius);
	Pawn->SetActorLocation(FVector(RightEdge, 0.0, 42.0));
	Pawn->ApplyMovementStep(0.1f, FVector2D(1.0, 0.0));
	TestTrue(TEXT("blocked input does not replace movement direction"),
		Pawn->ReplicatedBodyMoveDirection.Equals(FVector2D(0.0, 1.0), 0.01));

	// This isolated world has no net driver. Mirror FRepLayout::InitFromClass:
	// assign the class replication indices before asking the class default object
	// to enumerate lifetime conditions. Otherwise unrelated properties still
	// have index zero and FLifetimeProperty's duplicate checks assert.
	UClass* PawnClass = AWS2PlayerPawn::StaticClass();
	PawnClass->SetUpRuntimeReplicationData();
	const FProperty* DirectionProperty = FindFProperty<FProperty>(PawnClass, TEXT("ReplicatedBodyMoveDirection"));
	const AWS2PlayerPawn* PawnDefault = PawnClass->GetDefaultObject<AWS2PlayerPawn>();
	TestTrue(TEXT("body direction has a valid replicated class index"), DirectionProperty
		&& DirectionProperty->HasAnyPropertyFlags(CPF_Net)
		&& PawnClass->ClassReps.IsValidIndex(DirectionProperty->RepIndex)
		&& PawnClass->ClassReps[DirectionProperty->RepIndex].Property == DirectionProperty);
	TArray<FLifetimeProperty> Properties;
	if (PawnDefault) { PawnDefault->GetLifetimeReplicatedProps(Properties); }
	TestTrue(TEXT("server body direction replicates to observers, skipping predicted owner"),
		DirectionProperty && Properties.ContainsByPredicate([DirectionProperty](const FLifetimeProperty& Property)
		{
			return Property.RepIndex == DirectionProperty->RepIndex && Property.Condition == COND_SkipOwner;
		}));
	const FProperty* SlotFacingsProperty = FindFProperty<FProperty>(PawnClass, TEXT("CarriedWeaponFacings"));
	TestTrue(TEXT("latest per-slot shot facings are registered for owner and observers"), SlotFacingsProperty
		&& SlotFacingsProperty->HasAnyPropertyFlags(CPF_Net)
		&& Properties.ContainsByPredicate([SlotFacingsProperty](const FLifetimeProperty& Property)
		{
			return Property.RepIndex == SlotFacingsProperty->RepIndex && Property.Condition == COND_None;
		}));
	World->DestroyWorld(false);
	return true;
}
#endif
