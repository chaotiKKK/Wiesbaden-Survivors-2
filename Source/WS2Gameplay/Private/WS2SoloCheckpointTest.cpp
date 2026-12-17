#include "WS2SaveGame.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "WS2PlayerPawn.h"
#include "WS2Progression.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SoloCheckpointSerialization, "WS2.Run.SoloCheckpoint.Serialization",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SoloCheckpointSerialization::RunTest(const FString& Parameters)
{
	UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
	Save->Version = UWS2SoloCheckpoint::CurrentVersion;
	Save->bWeaponFusionEnabled = true;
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
	FWS2FusionIngredient& SavedDonor = Weapon.FusionDonors.AddDefaulted_GetRef();
	SavedDonor.Id = TEXT("shotgun");
	SavedDonor.Tier = 1;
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
	TestTrue(TEXT("fusion preference and original donor tier survive"), Copy->bWeaponFusionEnabled
		&& Copy->Pawn.Weapons[0].FusionDonors.Num() == 1
		&& Copy->Pawn.Weapons[0].FusionDonors[0].Id == TEXT("shotgun")
		&& Copy->Pawn.Weapons[0].FusionDonors[0].Tier == 1);
	TestTrue(TEXT("Legacy checkpoint defaults leave the Dart magazine unspecified"),
		!FWS2SoloPawnCheckpoint{}.bHasDartStarterRules && FWS2SoloWeaponCheckpoint{}.DartRoundsRemaining == INDEX_NONE);
	TestFalse(TEXT("A partial checkpoint cannot be offered for loading"), Copy->IsValidForCurrentData());
	TestFalse(TEXT("A default or obsolete in-memory checkpoint cannot load"), NewObject<UWS2SoloCheckpoint>()->IsValidForCurrentData());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SoloCheckpointTierFiveTest, "WS2.Solo.Checkpoint.TierFive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SoloCheckpointTierFiveTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("tier five checkpoint world"), World)) return false;
	AWS2PlayerPawn* Survivor = World->SpawnActor<AWS2PlayerPawn>();
	if (!TestNotNull(TEXT("tier five survivor"), Survivor))
	{
		World->DestroyWorld(false);
		return false;
	}
	Survivor->ApplyHeroStats(TEXT("leonidas"));
	UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
	Save->Version = 1;
	Save->bWeaponFusionEnabled = false;
	Save->Generation = 1;
	Save->RunId = FGuid::NewGuid();
	Save->ArenaId = TEXT("warmerdamm");
	Save->HeroId = TEXT("leonidas");
	Save->NextWave = 17;
	Save->Materials = 123;
	Save->Kills = 456;
	Save->Level = 1;
	Save->Xp = 0;
	Save->XpNext = WS2::Progression::NextLevelXp(1);
	Save->RosterRng = 77123;
	Save->PlacementRng = 374817;
	Survivor->CaptureSoloCheckpoint(Save->Pawn);
	if (!TestTrue(TEXT("captured loadout has six weapon slots"), Save->Pawn.Weapons.Num() == 6)
		|| !TestTrue(TEXT("starter weapon is present"), !Save->Pawn.Weapons[0].Id.IsEmpty()))
	{
		World->DestroyWorld(false);
		return false;
	}
	Save->Pawn.Weapons[0].Tier = 4;
	TestTrue(TEXT("tier V checkpoint is valid for the current data"), Save->IsValidForCurrentData());
	TArray<uint8> Bytes;
	if (!TestTrue(TEXT("tier V checkpoint serializes"), UGameplayStatics::SaveGameToMemory(Save, Bytes)))
	{
		World->DestroyWorld(false);
		return false;
	}
	const UWS2SoloCheckpoint* Copy = Cast<UWS2SoloCheckpoint>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (TestNotNull(TEXT("tier V checkpoint deserializes as its own type"), Copy))
	{
		TestEqual(TEXT("tier V survives the save/load round trip"), Copy->Pawn.Weapons[0].Tier, 4);
		TestTrue(TEXT("loaded tier V checkpoint remains valid"), Copy->IsValidForCurrentData());
	}
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LanContinuationSerialization, "WS2.LAN.HostContinuation.Snapshot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LanContinuationSerialization::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("LAN snapshot world"), World))
	{
		return false;
	}
	AWS2PlayerPawn* Survivor = World->SpawnActor<AWS2PlayerPawn>();
	if (!TestNotNull(TEXT("surviving guest"), Survivor))
	{
		World->DestroyWorld(false);
		return false;
	}
	Survivor->ApplyHeroStats(TEXT("sylvia"));

	UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
	Save->Version = UWS2SoloCheckpoint::CurrentVersion;
	Save->Generation = 1;
	Save->RunId = FGuid::NewGuid();
	Save->ArenaId = TEXT("warmerdamm");
	Save->HeroId = TEXT("sylvia");
	Save->NextWave = 1;
	Save->Materials = 37;
	Save->Kills = 5;
	Save->Level = 1;
	Save->Xp = 3;
	Save->XpNext = WS2::Progression::NextLevelXp(1);
	Save->RosterRng = 77123;
	Save->PlacementRng = 374817;
	Survivor->CaptureSoloCheckpoint(Save->Pawn);
	TestTrue(TEXT("A wave-one multiplayer recovery must carry an explicit continuation"), Save->SerializeLanContinuation().IsEmpty());
	Save->bLanContinuation = true;
	Save->bWeaponFusionEnabled = true;
	FWS2FusionIngredient& LanDonor = Save->Pawn.Weapons[0].FusionDonors.AddDefaulted_GetRef();
	LanDonor.Id = TEXT("pistol");
	LanDonor.Tier = 0;
	const TArray<uint8> Bytes = Save->SerializeLanContinuation();
	const UWS2SoloCheckpoint* Copy = UWS2SoloCheckpoint::ReadLanContinuation(Bytes);
	if (TestNotNull(TEXT("The complete authoritative guest snapshot round trips"), Copy))
	{
		TestTrue(TEXT("Guest loadout and wave progress survive"), Copy->NextWave == 1 && Copy->Materials == 37
			&& Copy->Kills == 5 && Copy->Xp == 3 && Copy->Pawn.Weapons[0].Id == TEXT("dart")
			&& Copy->Pawn.Weapons[0].DartRoundsRemaining == Save->Pawn.Weapons[0].DartRoundsRemaining);
		TestTrue(TEXT("LAN continuation retains fusion and original donor"), Copy->bWeaponFusionEnabled
			&& Copy->Pawn.Weapons[0].FusionDonors.Num() == 1
			&& Copy->Pawn.Weapons[0].FusionDonors[0].Id == TEXT("pistol"));
		Save->bWeaponFusionEnabled = false;
		TestTrue(TEXT("mutator-off save rejects fused items"), Save->SerializeLanContinuation().IsEmpty());
		Save->bWeaponFusionEnabled = true;
		Save->Pawn.Weapons[1].Id = TEXT("pistol");
		TestTrue(TEXT("a donor duplicated in another slot is rejected"), Save->SerializeLanContinuation().IsEmpty());
		Save->Pawn.Weapons[1].Id.Reset();
		Save->Pawn.Weapons[0].FusionDonors.Reset();
		Save->bWeaponFusionEnabled = false;
		Save->Version = 1;
		TestFalse(TEXT("legacy unfused LAN continuation remains readable"), Save->SerializeLanContinuation().IsEmpty());
		TArray<uint8> Invalid = Bytes;
		Invalid.Add(1);
		TestNull(TEXT("Trailing upload data is rejected"), UWS2SoloCheckpoint::ReadLanContinuation(Invalid));
	}
	World->DestroyWorld(false);
	return true;
}
#endif
