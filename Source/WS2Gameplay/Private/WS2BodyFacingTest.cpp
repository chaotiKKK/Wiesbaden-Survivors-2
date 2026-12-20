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

	// The visible weapon follows the live aim instead of a stale shot vector,
	// and a standing hero squares up toward the enemies he is tracking.
	Pawn->AimDir = FVector2D(-1.0, 0.0);
	Pawn->WeaponFireView.Direction = FVector2D(0.0, -1.0);
	Pawn->WeaponFireView.WeaponId = FName(TEXT("pistol"));
	Pawn->WeaponFireView.FiredAt = 0.f;
	Pawn->UpdateBodyPresentation(0.05f, false, false);
	TestTrue(TEXT("standing body starts turning toward the live aim"),
		FMath::Abs(FMath::FindDeltaAngleDegrees(0.f, Pawn->BodyFacingYaw)) > 1.f
		&& FMath::Abs(FMath::FindDeltaAngleDegrees(0.f, Pawn->BodyFacingYaw)) < 179.f);
	TestTrue(TEXT("weapon aims along the live aim, not the stale shot direction"),
		Pawn->ResolveWeaponFacing(TEXT("pistol"), 0.f).Equals(FVector2D(-1.0, 0.0), 0.01));
	for (int32 Step = 0; Step < 8; ++Step) { Pawn->UpdateBodyPresentation(0.1f, false, false); }
	TestTrue(TEXT("standing body settles facing the live aim"),
		Pawn->BodyFacingDirection().Equals(FVector2D(-1.0, 0.0), 0.01));

	// Actual movement takes over the desired yaw, while presentation turns smoothly.
	Pawn->BodyFacingYaw = 0.f;
	Pawn->AimDir = FVector2D(-1.0, 0.0);
	Pawn->ApplyMovementStep(0.1f, FVector2D(0.0, 1.0));
	Pawn->UpdateBodyPresentation(0.1f, false, false);
	TestTrue(TEXT("turn is neither instant nor stationary"), Pawn->BodyFacingYaw > 1.f && Pawn->BodyFacingYaw < 89.f);
	for (int32 Step = 0; Step < 4; ++Step)
	{
		Pawn->ApplyMovementStep(0.1f, FVector2D(0.0, 1.0));
		Pawn->UpdateBodyPresentation(0.1f, false, false);
	}
	TestTrue(TEXT("body settles facing actual movement"), Pawn->BodyFacingDirection().Equals(FVector2D(0.0, 1.0), 0.01));
	Pawn->AimDir = FVector2D(1.0, 0.0);
	Pawn->UpdateBodyPresentation(0.1f, false, false);
	TestTrue(TEXT("stopping starts turning the body toward the new aim"),
		FMath::Abs(FMath::FindDeltaAngleDegrees(0.f, Pawn->BodyFacingYaw)) > 1.f
		&& FMath::Abs(FMath::FindDeltaAngleDegrees(0.f, Pawn->BodyFacingYaw)) < 89.f);
	for (int32 Step = 0; Step < 8; ++Step) { Pawn->UpdateBodyPresentation(0.1f, false, false); }
	TestTrue(TEXT("idle hero faces the enemy he is aiming at"),
		Pawn->BodyFacingDirection().Equals(FVector2D(1.0, 0.0), 0.01));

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
