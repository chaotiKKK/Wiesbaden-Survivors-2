#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "WS2ProfileBackup.h"
#include "WS2RunModes.h"
#include "WS2SaveGame.h"
#include "WS2WeaponFusion.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ProfileBackupTest, "WS2.Profile.BackupAndTransfer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ProfileBackupTest::RunTest(const FString& Parameters)
{
	using namespace WS2ProfileBackup;
	FWS2ProfileSnapshot Source;
	Source.BestWave = 14;
	Source.BestKills = 321;
	Source.Runs = 7;
	Source.TotalKills = 2048;
	Source.BestArena = TEXT("kurpark");
	Source.bArenaCleared = true;
	Source.BestEndlessWave = 33;
	Source.BestEndlessKills = 512;
	Source.DailyDateKey = TEXT("2026-12-18");
	Source.DailyBestWave = 6;
	Source.DailyBestKills = 88;
	Source.DailyBestScore = WS2RunModes::DailyScore(6, 88);
	Source.HeroMasteryXp.Add(TEXT("Leonidas"), 753);
	Source.ArenaMedals.Add(TEXT("kurpark"), 2);
	Source.SelectedThreatTier = 1;

	const FString Text = Serialize(Source);
	TestTrue(TEXT("Export text carries the format tag"), Text.StartsWith(FormatTag()));
	FWS2ProfileSnapshot Parsed;
	TestTrue(TEXT("Serialized profile parses"), Parse(Text, Parsed));
	TestEqual(TEXT("Best wave survives"), Parsed.BestWave, Source.BestWave);
	TestEqual(TEXT("Best kills survive"), Parsed.BestKills, Source.BestKills);
	TestEqual(TEXT("Runs survive"), Parsed.Runs, Source.Runs);
	TestEqual(TEXT("Total kills survive"), Parsed.TotalKills, Source.TotalKills);
	TestEqual(TEXT("Arena survives"), Parsed.BestArena, Source.BestArena);
	TestTrue(TEXT("Arena clear survives"), Parsed.bArenaCleared);
	TestEqual(TEXT("Endless best survives"), Parsed.BestEndlessWave, Source.BestEndlessWave);
	TestEqual(TEXT("Endless kills survive"), Parsed.BestEndlessKills, Source.BestEndlessKills);
	TestEqual(TEXT("Daily date survives"), Parsed.DailyDateKey, Source.DailyDateKey);
	TestEqual(TEXT("Daily best survives"), Parsed.DailyBestWave, Source.DailyBestWave);
	TestEqual(TEXT("Daily kills survive"), Parsed.DailyBestKills, Source.DailyBestKills);
	TestEqual(TEXT("Daily score survives"), Parsed.DailyBestScore, Source.DailyBestScore);
	TestTrue(TEXT("Export carries the daily score line"), Text.Contains(FString::Printf(TEXT("dailyBestScore=%d"), Source.DailyBestScore)));
	// Backward compatibility: an old export without dailyBestScore still parses and derives the score.
	FWS2ProfileSnapshot Legacy;
	TestTrue(TEXT("Old export without daily score parses"), Parse(TEXT("ws2-profile-1\ndailyDate=2026-12-18\ndailyBestWave=4\ndailyBestKills=25"), Legacy));
	TestEqual(TEXT("Old export derives the daily score"), Legacy.DailyBestScore, WS2RunModes::DailyScore(4, 25));
	TestEqual(TEXT("Hero mastery survives"), Parsed.HeroMasteryXp.FindRef(TEXT("Leonidas")), 753);
	TestEqual(TEXT("Arena medals survive"), Parsed.ArenaMedals.FindRef(TEXT("kurpark")), 2);
	TestEqual(TEXT("Selected threat tier survives"), Parsed.SelectedThreatTier, 1);

	FWS2ProfileSnapshot Rejected;
	TestFalse(TEXT("Garbage text is rejected"), Parse(TEXT("not-a-profile\nbestWave=99"), Rejected));
	FWS2ProfileSnapshot Clamped;
	TestTrue(TEXT("Negative values parse safely"), Parse(TEXT("ws2-profile-1\nbestWave=-5\ndailyBestWave=-2"), Clamped));
	TestEqual(TEXT("Negative wave clamps to zero"), Clamped.BestWave, 0);
	TestEqual(TEXT("Negative daily wave clamps to zero"), Clamped.DailyBestWave, 0);

	const FDateTime First(2026, 12, 18, 10, 11, 12);
	TestEqual(TEXT("Backup slot uses UTC timestamp"), BackupSlotName(First), FString(TEXT("WS2ProfileBackup-20261218-101112")));
	TestTrue(TEXT("Backup slot is recognized"), IsBackupSlotName(BackupSlotName(First)));
	TestFalse(TEXT("Main profile slot is not a backup"), IsBackupSlotName(TEXT("WS2Profile")));
	TArray<FString> Slots;
	for (int32 Day = 10; Day <= 18; ++Day)
	{
		Slots.Add(FString::Printf(TEXT("WS2ProfileBackup-202612%02d-120000"), Day));
	}
	Slots.Add(TEXT("WS2ProfileBackup-20261218-120000-2"));
	const int32 Removed = PruneBackupSlots(Slots, MaxBackups);
	TestEqual(TEXT("Prune removes all but five backups"), Removed, static_cast<int32>(5));
	TestEqual(TEXT("Prune keeps five slots"), Slots.Num(), MaxBackups);
	TestEqual(TEXT("Newest same-second backup stays first"), Slots[0], FString(TEXT("WS2ProfileBackup-20261218-120000-2")));
	TestEqual(TEXT("Newest backup date stays"), Slots[1], FString(TEXT("WS2ProfileBackup-20261218-120000")));
	TestEqual(TEXT("Oldest kept backup is the fifth newest"), Slots.Last(), FString(TEXT("WS2ProfileBackup-20261215-120000")));

	const FString ExportPath = FPaths::ProjectSavedDir() / TEXT("WS2/ProfileBackupAutomationTest.ws2save");
	FString Error;
	TestTrue(TEXT("Export writes a file"), ExportSnapshotToFile(Source, ExportPath, Error));
	TestTrue(TEXT("Exported file exists"), IFileManager::Get().FileExists(*ExportPath));
	FWS2ProfileSnapshot Imported;
	TestTrue(TEXT("Export file imports"), ImportSnapshotFromFile(ExportPath, Imported, Error));
	TestEqual(TEXT("Imported best wave matches"), Imported.BestWave, Source.BestWave);
	TestEqual(TEXT("Imported daily date matches"), Imported.DailyDateKey, Source.DailyDateKey);
	TestFalse(TEXT("Missing file fails with a message"), ImportSnapshotFromFile(ExportPath + TEXT(".missing"), Imported, Error));
	TestFalse(TEXT("Missing file explains the failure"), Error.IsEmpty());
	IFileManager::Get().Delete(*ExportPath, false, true, true);

	// Simulated device change: export in device directory A and import in a
	// fresh device directory B, then persist and reload on device B.
	const FString DeviceADir = FPaths::ProjectSavedDir() / TEXT("WS2/DeviceA");
	const FString DeviceBDir = FPaths::ProjectSavedDir() / TEXT("WS2/DeviceB");
	const FString DeviceExport = DeviceADir / TEXT("ProfileExport.ws2save");
	TestTrue(TEXT("Device A exports profile"), ExportSnapshotToFile(Source, DeviceExport, Error));
	FWS2ProfileSnapshot ImportedOnB;
	TestTrue(TEXT("Device B imports device A export"), ImportSnapshotFromFile(DeviceExport, ImportedOnB, Error));
	TestEqual(TEXT("Device B keeps mastery"), ImportedOnB.HeroMasteryXp.FindRef(TEXT("Leonidas")), 753);
	TestEqual(TEXT("Device B keeps medals"), ImportedOnB.ArenaMedals.FindRef(TEXT("kurpark")), 2);
	TestEqual(TEXT("Device B keeps threat tier"), ImportedOnB.SelectedThreatTier, 1);
	const FString DeviceBStored = DeviceBDir / TEXT("ProfileImportCopy.ws2save");
	TestTrue(TEXT("Device B persists imported snapshot"), ExportSnapshotToFile(ImportedOnB, DeviceBStored, Error));
	FWS2ProfileSnapshot ReloadedOnB;
	TestTrue(TEXT("Device B reloads persisted snapshot"), ImportSnapshotFromFile(DeviceBStored, ReloadedOnB, Error));
	TestEqual(TEXT("Device B reload keeps best wave"), ReloadedOnB.BestWave, Source.BestWave);
	TestEqual(TEXT("Device B reload keeps arena clear"), ReloadedOnB.bArenaCleared, Source.bArenaCleared);
	TestEqual(TEXT("Device B reload keeps mastery"), ReloadedOnB.HeroMasteryXp.FindRef(TEXT("Leonidas")), 753);
	IFileManager::Get().Delete(*DeviceExport, false, true, true);
	IFileManager::Get().Delete(*DeviceBStored, false, true, true);

	// Fusion collection: survives export/import; old exports keep the stored collection.
	FWS2ProfileSnapshot WithFusions = Source;
	WithFusions.DiscoveredFusions = { TEXT("dart_glut"), TEXT("wasser_tesla") };
	WithFusions.bHasDiscoveredFusions = true;
	const FString FusionText = Serialize(WithFusions);
	TestTrue(TEXT("Export carries the discovered fusions line"), FusionText.Contains(TEXT("discoveredFusions=dart_glut,wasser_tesla")));
	FWS2ProfileSnapshot ParsedFusions;
	TestTrue(TEXT("Export with fusions parses"), Parse(FusionText, ParsedFusions));
	TestTrue(TEXT("Parsed export marks the collection as present"), ParsedFusions.bHasDiscoveredFusions);
	TestEqual(TEXT("Parsed export keeps both discovered recipes"), ParsedFusions.DiscoveredFusions.Num(), 2);
	UWS2SaveGame* Stored = NewObject<UWS2SaveGame>(GetTransientPackage());
	Stored->DiscoveredFusions = { TEXT("dart_frost") };
	ParsedFusions.ApplyTo(*Stored);
	TestTrue(TEXT("Import replaces the stored collection"), Stored->DiscoveredFusions.Contains(TEXT("dart_glut"))
		&& !Stored->DiscoveredFusions.Contains(TEXT("dart_frost")));
	FWS2ProfileSnapshot LegacyFusions;
	TestTrue(TEXT("Old export without fusions parses"), Parse(TEXT("ws2-profile-1\nbestWave=9\nfirstStepsVersion=1"), LegacyFusions));
	TestFalse(TEXT("Old export does not claim a fusion collection"), LegacyFusions.bHasDiscoveredFusions);
	TestTrue(TEXT("Old export parses without invented discoveries"), LegacyFusions.DiscoveredFusions.IsEmpty());
	LegacyFusions.ApplyTo(*Stored);
	TestEqual(TEXT("Old export keeps another legacy field"), Stored->BestWave, 9);
	TestTrue(TEXT("Old export keeps the stored fusion collection"), Stored->DiscoveredFusions.Contains(TEXT("dart_glut")));
	FWS2ProfileSnapshot DirtyFusions;
	TestTrue(TEXT("Dirty fusion export parses"), Parse(TEXT("ws2-profile-1\ndiscoveredFusions=dart_glut,dart_glut,unbekannt,dart_frost"), DirtyFusions));
	TestTrue(TEXT("Dirty export is normalized to real unique recipes"), DirtyFusions.DiscoveredFusions.Num() == 2
		&& DirtyFusions.DiscoveredFusions.Contains(TEXT("dart_glut")) && DirtyFusions.DiscoveredFusions.Contains(TEXT("dart_frost"))
		&& !DirtyFusions.DiscoveredFusions.Contains(TEXT("unbekannt")));

	// Save-slot round trip: the collection persists across a restart.
	UWS2SaveGame* SavedProfile = NewObject<UWS2SaveGame>(GetTransientPackage());
	SavedProfile->BestWave = 12;
	SavedProfile->DiscoveredFusions = { TEXT("dart_glut"), TEXT("schrot_frost") };
	const FString FusionSlot = TEXT("WS2FusionCollectionTest");
	TestTrue(TEXT("Fusion profile saves to a slot"), UGameplayStatics::SaveGameToSlot(SavedProfile, FusionSlot, 0));
	UWS2SaveGame* ReloadedProfile = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(FusionSlot, 0));
	if (TestNotNull(TEXT("Fusion profile reloads from the slot"), ReloadedProfile))
	{
		TestEqual(TEXT("Reload keeps the legacy fields"), ReloadedProfile->BestWave, 12);
		TestEqual(TEXT("Reload keeps the fusion collection"), ReloadedProfile->DiscoveredFusions.Num(), 2);
		TestTrue(TEXT("Reload keeps each discovered recipe"), ReloadedProfile->DiscoveredFusions.Contains(TEXT("dart_glut"))
			&& ReloadedProfile->DiscoveredFusions.Contains(TEXT("schrot_frost")));
		TestEqual(TEXT("Reloaded collection matches real recipes"),
			WS2WeaponFusion::CountDiscoveredRecipes(ReloadedProfile->DiscoveredFusions), 2);
	}
	UGameplayStatics::DeleteGameInSlot(FusionSlot, 0);
	// Old-format save object: the engine default leaves the new field empty, all legacy fields load.
	UWS2SaveGame* LegacySave = NewObject<UWS2SaveGame>(GetTransientPackage());
	LegacySave->BestWave = 7;
	TestTrue(TEXT("Old-format save object loads with an empty valid collection"),
		LegacySave->BestWave == 7 && LegacySave->DiscoveredFusions.IsEmpty()
		&& WS2WeaponFusion::CountDiscoveredRecipes(LegacySave->DiscoveredFusions) == 0);
	return true;
}
#endif
