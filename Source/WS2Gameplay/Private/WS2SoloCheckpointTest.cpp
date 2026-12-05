#include "WS2SaveGame.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SoloCheckpointSerialization, "WS2.Run.SoloCheckpoint.Serialization",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SoloCheckpointSerialization::RunTest(const FString& Parameters)
{
	UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
	Save->Version = UWS2SoloCheckpoint::CurrentVersion;
	Save->RunId = FGuid::NewGuid();
	Save->Generation = 3;
	Save->ArenaId = TEXT("warmerdamm");
	Save->HeroId = TEXT("leonidas");
	Save->NextWave = 3;
	Save->Materials = 39;
	Save->Pawn.Hp = 52.75f;
	Save->Pawn.Stats.Add(TEXT("maxHp"), 112.f);
	FWS2SoloWeaponCheckpoint& Weapon = Save->Pawn.Weapons.AddDefaulted_GetRef();
	Weapon.Id = TEXT("pistol");
	Weapon.Tier = 2;
	Weapon.Cooldown = 0.35f;
	Weapon.Rng = 501;
	FWS2SoloWeaponCheckpoint& Dart = Save->Pawn.Weapons.AddDefaulted_GetRef();
	Dart.Id = TEXT("dart");
	Dart.Cooldown = 0.75f;
	Dart.Rng = 722;
	Dart.DartRoundsRemaining = 0;
	Save->Pawn.bHasDartStarterRules = true;
	Save->RosterRng = 77123;

	TArray<uint8> Bytes;
	if (!TestTrue(TEXT("Checkpoint serializes"), UGameplayStatics::SaveGameToMemory(Save, Bytes)))
	{
		return false;
	}
	const UWS2SoloCheckpoint* Copy = Cast<UWS2SoloCheckpoint>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("Checkpoint deserializes as its own type"), Copy))
	{
		return false;
	}
	TestTrue(TEXT("Identity survives"), Copy->RunId == Save->RunId && Copy->Generation == 3
		&& Copy->ArenaId == Save->ArenaId && Copy->HeroId == Save->HeroId);
	TestTrue(TEXT("Progress survives"), Copy->NextWave == 3 && Copy->Materials == 39 && Copy->RosterRng == 77123);
	TestTrue(TEXT("Stats and exact weapon state survive"), Copy->Pawn.Hp == 52.75f
		&& Copy->Pawn.Stats.FindRef(TEXT("maxHp")) == 112.f && Copy->Pawn.Weapons.Num() == 2
		&& Copy->Pawn.Weapons[0].Id == TEXT("pistol") && Copy->Pawn.Weapons[0].Tier == 2
		&& Copy->Pawn.Weapons[0].Cooldown == 0.35f && Copy->Pawn.Weapons[0].Rng == 501);
	TestTrue(TEXT("A partially elapsed reload and the current starter rules survive"),
		Copy->Pawn.bHasDartStarterRules && Copy->Pawn.Weapons.Num() == 2 && Copy->Pawn.Weapons[1].Id == TEXT("dart")
		&& Copy->Pawn.Weapons[1].DartRoundsRemaining == 0 && Copy->Pawn.Weapons[1].Cooldown == 0.75f);
	TestTrue(TEXT("Legacy checkpoint defaults leave the Dart magazine unspecified"),
		!FWS2SoloPawnCheckpoint{}.bHasDartStarterRules && FWS2SoloWeaponCheckpoint{}.DartRoundsRemaining == INDEX_NONE);
	TestFalse(TEXT("A partial checkpoint cannot be offered for loading"), Copy->IsValidForCurrentData());
	TestFalse(TEXT("A default or obsolete in-memory checkpoint cannot load"), NewObject<UWS2SoloCheckpoint>()->IsValidForCurrentData());
	return true;
}
#endif
