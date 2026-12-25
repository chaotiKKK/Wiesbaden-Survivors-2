#include "WS2ProfileBackup.h"

#include "WS2SaveGame.h"
#include "WS2RunModes.h"
#include "WS2WeaponFusion.h"

#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	const TCHAR* ProfileSlot = TEXT("WS2Profile");
	const TCHAR* BackupPrefix = TEXT("WS2ProfileBackup-");

	FString EscapeValue(const FString& Value)
	{
		FString Out = Value;
		Out.ReplaceInline(TEXT("\\"), TEXT("\\\\"));
		Out.ReplaceInline(TEXT("\n"), TEXT("\\n"));
		Out.ReplaceInline(TEXT("\r"), TEXT(""));
		return Out;
	}

	FString UnescapeValue(const FString& Value)
	{
		FString Out;
		Out.Reserve(Value.Len());
		for (int32 Index = 0; Index < Value.Len(); ++Index)
		{
			if (Value[Index] == TEXT('\\') && Value.IsValidIndex(Index + 1))
			{
				const TCHAR Next = Value[++Index];
				Out.AppendChar(Next == TEXT('n') ? TEXT('\n') : Next);
			}
			else
			{
				Out.AppendChar(Value[Index]);
			}
		}
		return Out;
	}

	void ReadInt(const TMap<FString, FString>& Values, const TCHAR* Key, int32& Out)
	{
		if (const FString* Found = Values.Find(Key))
		{
			Out = FCString::Atoi(**Found);
		}
	}

	FString JoinIntMap(const TMap<FString, int32>& Map)
	{
		TArray<FString> Parts;
		for (const TPair<FString, int32>& Entry : Map)
		{
			if (!Entry.Key.IsEmpty() && Entry.Key.Contains(TEXT("=" )) == false)
			{
				Parts.Add(FString::Printf(TEXT("%s:%d"), *Entry.Key, Entry.Value));
			}
		}
		Parts.Sort();
		return FString::Join(Parts, TEXT(","));
	}

	TMap<FString, int32> ParseIntMap(const FString& Value)
	{
		TMap<FString, int32> Map;
		TArray<FString> Parts;
		Value.ParseIntoArray(Parts, TEXT(","), true);
		for (const FString& Part : Parts)
		{
			FString Key;
			FString Number;
			if (Part.Split(TEXT(":"), &Key, &Number) && !Key.IsEmpty() && Number.IsNumeric())
			{
				Map.Add(Key, FMath::Max(0, FCString::Atoi(*Number)));
			}
		}
		return Map;
	}
}

FWS2ProfileSnapshot FWS2ProfileSnapshot::FromSaveGame(const UWS2SaveGame& Save)
{
	FWS2ProfileSnapshot Snapshot;
	Snapshot.BestWave = Save.BestWave;
	Snapshot.BestKills = Save.BestKills;
	Snapshot.Runs = Save.Runs;
	Snapshot.TotalKills = Save.TotalKills;
	Snapshot.BestArena = Save.BestArena;
	Snapshot.bArenaCleared = Save.bArenaCleared;
	Snapshot.BestEndlessWave = Save.BestEndlessWave;
	Snapshot.BestEndlessKills = Save.BestEndlessKills;
	Snapshot.DailyDateKey = Save.DailyDateKey;
	Snapshot.DailyBestWave = Save.DailyBestWave;
	Snapshot.DailyBestKills = Save.DailyBestKills;
	Snapshot.DailyBestScore = Save.DailyBestScore > 0
		? Save.DailyBestScore : WS2RunModes::DailyScore(Save.DailyBestWave, Save.DailyBestKills);
	Snapshot.HeroMasteryXp = Save.HeroMasteryXp;
	Snapshot.ArenaMedals = Save.ArenaMedals;
	Snapshot.SelectedThreatTier = Save.SelectedThreatTier;
	Snapshot.FirstStepsMask = Save.FirstStepsMask;
	Snapshot.bFirstStepsDone = Save.bFirstStepsDone;
	Snapshot.FirstStepsVersion = Save.FirstStepsVersion;
	Snapshot.DiscoveredFusions = Save.DiscoveredFusions;
	Snapshot.bHasDiscoveredFusions = true;
	return Snapshot;
}

void FWS2ProfileSnapshot::ApplyTo(UWS2SaveGame& Save) const
{
	Save.BestWave = BestWave;
	Save.BestKills = BestKills;
	Save.Runs = Runs;
	Save.TotalKills = TotalKills;
	Save.BestArena = BestArena;
	Save.bArenaCleared = bArenaCleared;
	Save.BestEndlessWave = BestEndlessWave;
	Save.BestEndlessKills = BestEndlessKills;
	Save.DailyDateKey = DailyDateKey;
	Save.DailyBestWave = DailyBestWave;
	Save.DailyBestKills = DailyBestKills;
	Save.DailyBestScore = DailyBestScore > 0
		? DailyBestScore : WS2RunModes::DailyScore(DailyBestWave, DailyBestKills);
	Save.HeroMasteryXp = HeroMasteryXp;
	Save.ArenaMedals = ArenaMedals;
	Save.SelectedThreatTier = SelectedThreatTier;
	Save.FirstStepsMask = FirstStepsMask;
	Save.bFirstStepsDone = bFirstStepsDone;
	Save.FirstStepsVersion = FirstStepsVersion;
	if (bHasDiscoveredFusions)
	{
		Save.DiscoveredFusions = DiscoveredFusions;
	}
}

const TCHAR* WS2ProfileBackup::FormatTag()
{
	return TEXT("ws2-profile-1");
}

FString WS2ProfileBackup::Serialize(const FWS2ProfileSnapshot& Snapshot)
{
	FString Text = FString(FormatTag()) + TEXT("\n");
	Text += FString::Printf(TEXT("bestWave=%d\n"), Snapshot.BestWave);
	Text += FString::Printf(TEXT("bestKills=%d\n"), Snapshot.BestKills);
	Text += FString::Printf(TEXT("runs=%d\n"), Snapshot.Runs);
	Text += FString::Printf(TEXT("totalKills=%d\n"), Snapshot.TotalKills);
	Text += FString::Printf(TEXT("bestArena=%s\n"), *EscapeValue(Snapshot.BestArena));
	Text += FString::Printf(TEXT("arenaCleared=%d\n"), Snapshot.bArenaCleared ? 1 : 0);
	Text += FString::Printf(TEXT("bestEndlessWave=%d\n"), Snapshot.BestEndlessWave);
	Text += FString::Printf(TEXT("bestEndlessKills=%d\n"), Snapshot.BestEndlessKills);
	Text += FString::Printf(TEXT("dailyDate=%s\n"), *EscapeValue(Snapshot.DailyDateKey));
	Text += FString::Printf(TEXT("dailyBestWave=%d\n"), Snapshot.DailyBestWave);
	Text += FString::Printf(TEXT("dailyBestKills=%d\n"), Snapshot.DailyBestKills);
	Text += FString::Printf(TEXT("dailyBestScore=%d\n"), Snapshot.DailyBestScore);
	Text += FString::Printf(TEXT("heroMastery=%s\n"), *JoinIntMap(Snapshot.HeroMasteryXp));
	Text += FString::Printf(TEXT("arenaMedals=%s\n"), *JoinIntMap(Snapshot.ArenaMedals));
	Text += FString::Printf(TEXT("threatTier=%d\n"), Snapshot.SelectedThreatTier);
	Text += FString::Printf(TEXT("firstStepsMask=%d\n"), Snapshot.FirstStepsMask);
	Text += FString::Printf(TEXT("firstStepsDone=%d\n"), Snapshot.bFirstStepsDone ? 1 : 0);
	Text += FString::Printf(TEXT("firstStepsVersion=%d\n"), Snapshot.FirstStepsVersion);
	Text += FString::Printf(TEXT("discoveredFusions=%s\n"), *EscapeValue(FString::Join(Snapshot.DiscoveredFusions, TEXT(","))));
	return Text;
}

bool WS2ProfileBackup::Parse(const FString& Text, FWS2ProfileSnapshot& OutSnapshot)
{
	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines, false);
	if (Lines.Num() == 0 || !Lines[0].TrimStartAndEnd().Equals(FormatTag(), ESearchCase::CaseSensitive))
	{
		return false;
	}
	TMap<FString, FString> Values;
	for (int32 Index = 1; Index < Lines.Num(); ++Index)
	{
		FString Key;
		FString Value;
		if (!Lines[Index].Split(TEXT("="), &Key, &Value))
		{
			continue;
		}
		Values.Add(Key.TrimStartAndEnd(), Value.TrimStartAndEnd());
	}
	FWS2ProfileSnapshot Snapshot;
	ReadInt(Values, TEXT("bestWave"), Snapshot.BestWave);
	ReadInt(Values, TEXT("bestKills"), Snapshot.BestKills);
	ReadInt(Values, TEXT("runs"), Snapshot.Runs);
	ReadInt(Values, TEXT("totalKills"), Snapshot.TotalKills);
	if (const FString* Value = Values.Find(TEXT("bestArena"))) Snapshot.BestArena = UnescapeValue(*Value);
	if (const FString* Value = Values.Find(TEXT("arenaCleared"))) Snapshot.bArenaCleared = FCString::Atoi(**Value) != 0;
	ReadInt(Values, TEXT("bestEndlessWave"), Snapshot.BestEndlessWave);
	ReadInt(Values, TEXT("bestEndlessKills"), Snapshot.BestEndlessKills);
	if (const FString* Value = Values.Find(TEXT("dailyDate"))) Snapshot.DailyDateKey = UnescapeValue(*Value);
	ReadInt(Values, TEXT("dailyBestWave"), Snapshot.DailyBestWave);
	ReadInt(Values, TEXT("dailyBestKills"), Snapshot.DailyBestKills);
	ReadInt(Values, TEXT("dailyBestScore"), Snapshot.DailyBestScore);
	if (const FString* Mastery = Values.Find(TEXT("heroMastery"))) Snapshot.HeroMasteryXp = ParseIntMap(*Mastery);
	if (const FString* Medals = Values.Find(TEXT("arenaMedals"))) Snapshot.ArenaMedals = ParseIntMap(*Medals);
	ReadInt(Values, TEXT("threatTier"), Snapshot.SelectedThreatTier);
	ReadInt(Values, TEXT("firstStepsMask"), Snapshot.FirstStepsMask);
	if (const FString* Value = Values.Find(TEXT("firstStepsDone"))) Snapshot.bFirstStepsDone = FCString::Atoi(**Value) != 0;
	ReadInt(Values, TEXT("firstStepsVersion"), Snapshot.FirstStepsVersion);
	if (const FString* Fusions = Values.Find(TEXT("discoveredFusions")))
	{
		// Old exports have no such line: the flag stays false and ApplyTo keeps the stored collection.
		Snapshot.bHasDiscoveredFusions = true;
		UnescapeValue(*Fusions).ParseIntoArray(Snapshot.DiscoveredFusions, TEXT(","), true);
		for (FString& Id : Snapshot.DiscoveredFusions)
		{
			Id.TrimStartAndEndInline();
		}
		Snapshot.DiscoveredFusions.RemoveAll([](const FString& Id) { return Id.IsEmpty(); });
		WS2WeaponFusion::NormalizeDiscoveredRecipes(Snapshot.DiscoveredFusions);
	}
	// Guard against a damaged export silently lowering a stored best.
	Snapshot.BestWave = FMath::Max(0, Snapshot.BestWave);
	Snapshot.BestKills = FMath::Max(0, Snapshot.BestKills);
	Snapshot.Runs = FMath::Max(0, Snapshot.Runs);
	Snapshot.TotalKills = FMath::Max(0, Snapshot.TotalKills);
	Snapshot.BestEndlessWave = FMath::Max(0, Snapshot.BestEndlessWave);
	Snapshot.BestEndlessKills = FMath::Max(0, Snapshot.BestEndlessKills);
	Snapshot.DailyBestWave = FMath::Max(0, Snapshot.DailyBestWave);
	Snapshot.DailyBestKills = FMath::Max(0, Snapshot.DailyBestKills);
	Snapshot.DailyBestScore = FMath::Max(0, Snapshot.DailyBestScore);
	if (Snapshot.DailyBestScore == 0 && Snapshot.DailyBestWave > 0)
	{
		// Old exports have no dailyBestScore line; derive the point best.
		Snapshot.DailyBestScore = WS2RunModes::DailyScore(Snapshot.DailyBestWave, Snapshot.DailyBestKills);
	}
	Snapshot.SelectedThreatTier = FMath::Clamp(Snapshot.SelectedThreatTier, 0, 3);
	Snapshot.FirstStepsMask = FMath::Clamp(Snapshot.FirstStepsMask, 0, (1 << 4) - 1);
	Snapshot.FirstStepsVersion = FMath::Max(0, Snapshot.FirstStepsVersion);
	OutSnapshot = MoveTemp(Snapshot);
	return true;
}

FString WS2ProfileBackup::BackupSlotName(const FDateTime& UtcNow)
{
	return FString::Printf(TEXT("%s%04d%02d%02d-%02d%02d%02d"), BackupPrefix,
		UtcNow.GetYear(), UtcNow.GetMonth(), UtcNow.GetDay(),
		UtcNow.GetHour(), UtcNow.GetMinute(), UtcNow.GetSecond());
}

bool WS2ProfileBackup::IsBackupSlotName(const FString& SlotName)
{
	return SlotName.StartsWith(BackupPrefix, ESearchCase::CaseSensitive)
		&& SlotName.Len() > FCString::Strlen(BackupPrefix);
}

int32 WS2ProfileBackup::PruneBackupSlots(TArray<FString>& Slots, int32 MaxKeep)
{
	// Fixed-width timestamps sort correctly as text; a same-second collision
	// suffix ("...-2") sorts in front of its base slot, so newest stays first.
	Slots.Sort([](const FString& A, const FString& B) { return A > B; });
	const int32 Keep = FMath::Max(0, MaxKeep);
	if (Slots.Num() <= Keep)
	{
		return 0;
	}
	const int32 Removed = Slots.Num() - Keep;
	Slots.SetNum(Keep);
	return Removed;
}

FString WS2ProfileBackup::DefaultExportPath()
{
	return FPaths::ProjectSavedDir() / TEXT("WS2/ProfileExport.ws2save");
}

bool WS2ProfileBackup::ExportSnapshotToFile(const FWS2ProfileSnapshot& Snapshot, const FString& Path, FString& OutError)
{
	OutError.Reset();
	if (Path.IsEmpty())
	{
		OutError = TEXT("Kein Exportpfad.");
		return false;
	}
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
	if (!FFileHelper::SaveStringToFile(Serialize(Snapshot), *Path,
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		OutError = TEXT("Exportdatei konnte nicht geschrieben werden.");
		return false;
	}
	return true;
}

bool WS2ProfileBackup::ImportSnapshotFromFile(const FString& Path, FWS2ProfileSnapshot& OutSnapshot, FString& OutError)
{
	OutError.Reset();
	FString Text;
	if (Path.IsEmpty() || !FFileHelper::LoadFileToString(Text, *Path))
	{
		OutError = TEXT("Exportdatei nicht gefunden.");
		return false;
	}
	if (!Parse(Text, OutSnapshot))
	{
		OutError = TEXT("Exportdatei ist keine gültige Sicherung.");
		return false;
	}
	return true;
}

TArray<FString> WS2ProfileBackup::ListBackupSlots()
{
	TArray<FString> Slots;
	const FString SaveDir = FPaths::ProjectSavedDir() / TEXT("SaveGames");
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(SaveDir / TEXT("WS2ProfileBackup-*.sav")), true, false);
	for (const FString& File : Files)
	{
		FString Slot = FPaths::GetBaseFilename(File);
		if (IsBackupSlotName(Slot))
		{
			Slots.AddUnique(Slot);
		}
	}
	PruneBackupSlots(Slots, TNumericLimits<int32>::Max());
	return Slots;
}

bool WS2ProfileBackup::SaveBackup(UWS2SaveGame* Profile, const FDateTime& UtcNow, FString* OutSlot)
{
	if (!Profile)
	{
		return false;
	}
	FString Slot = BackupSlotName(UtcNow);
	for (int32 Suffix = 2; UGameplayStatics::DoesSaveGameExist(Slot, 0) && Suffix < 100; ++Suffix)
	{
		Slot = FString::Printf(TEXT("%s-%d"), *BackupSlotName(UtcNow), Suffix);
	}
	if (!UGameplayStatics::SaveGameToSlot(Profile, Slot, 0))
	{
		return false;
	}
	if (OutSlot)
	{
		*OutSlot = Slot;
	}
	TArray<FString> Slots = ListBackupSlots();
	PruneBackupSlots(Slots, MaxBackups);
	// Delete every backup slot that is not in the kept newest list.
	TArray<FString> All;
	const FString SaveDir = FPaths::ProjectSavedDir() / TEXT("SaveGames");
	IFileManager::Get().FindFiles(All, *(SaveDir / TEXT("WS2ProfileBackup-*.sav")), true, false);
	for (const FString& File : All)
	{
		const FString Existing = FPaths::GetBaseFilename(File);
		if (IsBackupSlotName(Existing) && !Slots.Contains(Existing))
		{
			UGameplayStatics::DeleteGameInSlot(Existing, 0);
		}
	}
	return true;
}

UWS2SaveGame* WS2ProfileBackup::LoadNewestBackup()
{
	TArray<FString> Slots = ListBackupSlots();
	for (const FString& Slot : Slots)
	{
		if (UWS2SaveGame* Loaded = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, 0)))
		{
			return Loaded;
		}
	}
	return nullptr;
}

bool WS2ProfileBackup::ExportStoredProfile(FString& OutMessage)
{
	UWS2SaveGame* Stored = UGameplayStatics::DoesSaveGameExist(ProfileSlot, 0)
		? Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(ProfileSlot, 0))
		: nullptr;
	if (!Stored)
	{
		OutMessage = TEXT("Kein Spielstand zum Exportieren.");
		return false;
	}
	const FString Path = DefaultExportPath();
	FString Error;
	if (!ExportSnapshotToFile(FWS2ProfileSnapshot::FromSaveGame(*Stored), Path, Error))
	{
		OutMessage = TEXT("Export fehlgeschlagen: ") + Error;
		return false;
	}
	OutMessage = FString::Printf(TEXT("Exportiert: Bestwelle %d · %s"), Stored->BestWave, *Path);
	return true;
}

bool WS2ProfileBackup::ImportStoredProfile(FString& OutMessage)
{
	FWS2ProfileSnapshot Snapshot;
	FString Error;
	if (!ImportSnapshotFromFile(DefaultExportPath(), Snapshot, Error))
	{
		OutMessage = TEXT("Import fehlgeschlagen: ") + Error;
		return false;
	}
	UWS2SaveGame* Stored = UGameplayStatics::DoesSaveGameExist(ProfileSlot, 0)
		? Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(ProfileSlot, 0))
		: nullptr;
	if (Stored)
	{
		// Keep the old state recoverable before the import overwrites it.
		SaveBackup(Stored, FDateTime::UtcNow());
	}
	if (!Stored)
	{
		Stored = Cast<UWS2SaveGame>(UGameplayStatics::CreateSaveGameObject(UWS2SaveGame::StaticClass()));
	}
	if (!Stored)
	{
		OutMessage = TEXT("Import fehlgeschlagen: Spielstand konnte nicht angelegt werden.");
		return false;
	}
	Snapshot.ApplyTo(*Stored);
	if (!UGameplayStatics::SaveGameToSlot(Stored, ProfileSlot, 0))
	{
		OutMessage = TEXT("Import fehlgeschlagen: Speichern nicht möglich.");
		return false;
	}
	OutMessage = FString::Printf(TEXT("Importiert: Bestwelle %d · Endlos %d · Läufe %d"),
		Stored->BestWave, Stored->BestEndlessWave, Stored->Runs);
	return true;
}
