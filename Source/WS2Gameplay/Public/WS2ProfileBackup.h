#pragma once

#include "CoreMinimal.h"

class UWS2SaveGame;

/** Plain copy of the persistent profile fields for export/import and tests. */
struct FWS2ProfileSnapshot
{
	int32 BestWave = 0;
	int32 BestKills = 0;
	int32 Runs = 0;
	int32 TotalKills = 0;
	FString BestArena;
	bool bArenaCleared = false;
	int32 BestEndlessWave = 0;
	int32 BestEndlessKills = 0;
	FString DailyDateKey;
	int32 DailyBestWave = 0;
	int32 DailyBestKills = 0;
	int32 DailyBestScore = 0;
	TMap<FString, int32> HeroMasteryXp;
	TMap<FString, int32> ArenaMedals;
	int32 SelectedThreatTier = 0;
	int32 FirstStepsMask = 0;
	bool bFirstStepsDone = false;
	int32 FirstStepsVersion = 0;
	TArray<FString> DiscoveredFusions;
	/** False for old exports without the discoveredFusions line; ApplyTo then keeps the stored collection. */
	bool bHasDiscoveredFusions = false;

	static FWS2ProfileSnapshot FromSaveGame(const UWS2SaveGame& Save);
	void ApplyTo(UWS2SaveGame& Save) const;
};

/**
 * Local profile safety: timestamped backups in the SaveGames folder plus a
 * text export file that can be copied to another device and imported there.
 */
namespace WS2ProfileBackup
{
	WS2GAMEPLAY_API const TCHAR* FormatTag();
	WS2GAMEPLAY_API constexpr int32 MaxBackups = 5;

	WS2GAMEPLAY_API FString Serialize(const FWS2ProfileSnapshot& Snapshot);
	WS2GAMEPLAY_API bool Parse(const FString& Text, FWS2ProfileSnapshot& OutSnapshot);

	/** WS2ProfileBackup-YYYYMMDD-HHMMSS (UTC). */
	WS2GAMEPLAY_API FString BackupSlotName(const FDateTime& UtcNow);
	WS2GAMEPLAY_API bool IsBackupSlotName(const FString& SlotName);
	/** Sorts newest first and removes everything after MaxKeep; returns removed count. */
	WS2GAMEPLAY_API int32 PruneBackupSlots(TArray<FString>& Slots, int32 MaxKeep = MaxBackups);

	WS2GAMEPLAY_API FString DefaultExportPath();
	WS2GAMEPLAY_API bool ExportSnapshotToFile(const FWS2ProfileSnapshot& Snapshot, const FString& Path, FString& OutError);
	WS2GAMEPLAY_API bool ImportSnapshotFromFile(const FString& Path, FWS2ProfileSnapshot& OutSnapshot, FString& OutError);

	/** Writes one timestamped backup slot and prunes older backups. */
	WS2GAMEPLAY_API bool SaveBackup(UWS2SaveGame* Profile, const FDateTime& UtcNow, FString* OutSlot = nullptr);
	/** Loads the newest readable backup, or nullptr if none exists. */
	WS2GAMEPLAY_API UWS2SaveGame* LoadNewestBackup();
	/** Lists backup slots, newest first. */
	WS2GAMEPLAY_API TArray<FString> ListBackupSlots();

	/** Exports the stored WS2Profile slot to the default export file. */
	WS2GAMEPLAY_API bool ExportStoredProfile(FString& OutMessage);
	/** Imports the default export file into the stored WS2Profile slot. */
	WS2GAMEPLAY_API bool ImportStoredProfile(FString& OutMessage);
}
