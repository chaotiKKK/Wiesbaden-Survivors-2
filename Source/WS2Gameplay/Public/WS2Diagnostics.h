#pragma once

#include "CoreMinimal.h"
#include "WS2ProfileBackup.h"

/** Values shown in the options diagnostics card and checked by automation. */
struct FWS2DiagnosticsSnapshot
{
	float Fps = 0.f;
	float FrameMs = 0.f;
	FString QualityLabel = TEXT("HOCH");
	bool bAutoQuality = true;
	FString Device;
	FString SessionStartUtc;
	FString LastCrashUtc;
};

/** All inputs of the compact, shareable diagnostic report. */
struct FWS2DiagnosticsExportRequest
{
	FWS2DiagnosticsSnapshot Snapshot;
	FWS2ProfileSnapshot Profile;
	bool bHasProfile = false;
	/** Empty fields fall back to build version / platform / build config. */
	FString Version;
	FString Platform;
	FString BuildConfig;
	/** Optional short description of the current run. */
	FString CurrentRun;
	/** Optional state directory for marker files (defaults to Saved/WS2). */
	FString StateDir;
	/** Tests and proofs can inject deterministic log lines instead of reading the live log. */
	FString LogTextOverride;
	bool bUseLogTextOverride = false;
	FDateTime UtcNow;

	FWS2DiagnosticsExportRequest()
		: UtcNow(FDateTime::UtcNow())
	{
	}
};

/**
 * Diagnostics: FPS, quality tier, device, session marker and the previous
 * unclean session. The export adds profile/progress values and the newest log
 * lines into one compact UTF-8 text file. No network, no automatic upload.
 */
namespace WS2Diagnostics
{
	WS2GAMEPLAY_API FString DefaultStateDir();
	WS2GAMEPLAY_API FString DefaultExportDir();
	WS2GAMEPLAY_API FString DeviceSummary();
	WS2GAMEPLAY_API FString Format(const FWS2DiagnosticsSnapshot& Snapshot);

	/** Writes the running marker; an existing running marker becomes LastCrash.txt. */
	WS2GAMEPLAY_API void BeginSession(const FDateTime& NowUtc, const FString& StateDir = FString());
	WS2GAMEPLAY_API void MarkCleanExit(const FString& StateDir = FString());
	WS2GAMEPLAY_API FString LastCrashText(const FString& StateDir = FString());
	WS2GAMEPLAY_API FString SessionStartText(const FString& StateDir = FString());

	/** Reads the newest readable game log and returns its tail (or empty). */
	WS2GAMEPLAY_API FString CollectLogTail(int32 MaxLines = 80, FString* OutLogPath = nullptr);

	/** Builds the complete report text with sections [SYSTEM], [SITZUNG], [PROFIL], [LOG]. */
	WS2GAMEPLAY_API FString FormatPackage(const FWS2DiagnosticsExportRequest& Request, const FString& LogText);

	/**
	 * Writes a real non-empty report file. OutputDir empty uses Saved/WS2.
	 * OutMessage is always player-readable (success path/bytes hint or failure).
	 */
	WS2GAMEPLAY_API bool ExportPackageFile(const FWS2DiagnosticsExportRequest& Request, const FString& OutputDir,
		FString& OutPath, FString& OutMessage, FString* OutError = nullptr);
}
