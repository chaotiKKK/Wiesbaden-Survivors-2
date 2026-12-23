#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MeleeBalanceTest, "WS2.Combat.Melee.RangeAndImpact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MeleeBalanceTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("world"), World)) return false;
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Walker = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("walker")) : nullptr;
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd)
		|| !TestNotNull(TEXT("pawn"), Pawn) || !TestNotNull(TEXT("walker"), Walker))
	{
		World->DestroyWorld(false);
		return false;
	}
	UWS2WeaponComponent* Weapon = NewObject<UWS2WeaponComponent>(Pawn);
	Weapon->OwnerPawn = Pawn;
	Weapon->SetWeapon(TEXT("knife"), 0);
	TestTrue(TEXT("knife uses configured shorter reach"), FMath::IsNearlyEqual(Weapon->GetRange(), 120.f));
	const float KnifeTierOneDamage = Weapon->GetDef() ? Weapon->GetDef()->GetTier(0).Damage : 0.f;
	TestTrue(TEXT("knife tier one damage reduced"), FMath::IsNearlyEqual(KnifeTierOneDamage, 9.18f));
	TestTrue(TEXT("knife tier one keeps the 1.1.60 +30 % step from the documented 7.06"),
		FMath::IsNearlyEqual(KnifeTierOneDamage, 9.18f) && FMath::IsNearlyEqual(KnifeTierOneDamage, 7.06f * 1.30f, 0.01f));
	Weapon->SetWeapon(TEXT("spear"), 0);
	TestTrue(TEXT("spear remains longer than knife"), FMath::IsNearlyEqual(Weapon->GetRange(), 165.f));
	Weapon->SetWeapon(TEXT("pistol"), 0);
	TestTrue(TEXT("ranged reach stays unchanged"), FMath::IsNearlyEqual(Weapon->GetRange(), 470.f));
	TestTrue(TEXT("range upgrade applied"), Pawn->ApplyStat(TEXT("range"), 50.f));
	TestTrue(TEXT("ranged upgrade remains unchanged"), FMath::IsNearlyEqual(Weapon->GetRange(), 705.f));
	Weapon->SetWeapon(TEXT("knife"), 0);
	TestTrue(TEXT("knife range bonus is bounded"), FMath::IsNearlyEqual(Weapon->GetRange(), 180.f));
	Pawn->ApplyStat(TEXT("range"), -50.f);

	Crowd->Init(Arena, Pawn, nullptr);
	const FVector2D Origin(300, 300);
	const float Reach = Weapon->GetRange();
	const float BodyRadius = Walker->Radius;
	const int32 Near = Crowd->SpawnEnemy(*Walker, Origin + FVector2D(Reach + BodyRadius - 1.f, 0), false, true);
	const int32 Far = Crowd->SpawnEnemy(*Walker, Origin + FVector2D(Reach + BodyRadius + 1.f, 0), false, true);
	const int32 Behind = Crowd->SpawnEnemy(*Walker, Origin - FVector2D(Reach * .5f, 0), false, true);
	if (!TestTrue(TEXT("range targets spawned"), Crowd->GetEnemies().IsValidIndex(Near)
		&& Crowd->GetEnemies().IsValidIndex(Far) && Crowd->GetEnemies().IsValidIndex(Behind)))
	{
		World->DestroyWorld(false);
		return false;
	}
	const float NearHp = Crowd->GetEnemies()[Near].Hp;
	const float FarHp = Crowd->GetEnemies()[Far].Hp;
	const float BehindHp = Crowd->GetEnemies()[Behind].Hp;
	const float Arc = Weapon->GetDef()->GetTier(0).Arc;
	Crowd->EmitWeaponFx(EWS2WeaponFxKind::Sweep, EWS2WeaponStyle::Steel,
		Origin, Origin + FVector2D(Reach, 0), Reach, Arc);
	TestTrue(TEXT("sweep visual uses the same reach and angle"), !Crowd->ActiveWeaponFx.IsEmpty()
		&& FMath::IsNearlyEqual(Crowd->ActiveWeaponFx.Last().Size, Reach)
		&& FMath::IsNearlyEqual(Crowd->ActiveWeaponFx.Last().Aperture, Arc));
	Crowd->DamageArc(Origin, FVector2D(1, 0), Reach, Arc, 1.f, false, FString(), 0.f, 0.f, 0.f, 0.f, 0.f);
	TestTrue(TEXT("body touching within reach takes damage"), Crowd->GetEnemies()[Near].Hp < NearHp);
	TestEqual(TEXT("body beyond reach takes no damage"), Crowd->GetEnemies()[Far].Hp, FarHp);
	TestEqual(TEXT("enemy behind arc takes no damage"), Crowd->GetEnemies()[Behind].Hp, BehindHp);
	World->DestroyWorld(false);
	return true;
}
#endif
