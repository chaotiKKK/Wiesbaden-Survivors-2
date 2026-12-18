#pragma once

#include "CoreMinimal.h"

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

/**
 * Lightweight error report data: FPS, quality tier, device, session start and
 * the previous unclean session. No network, no personal data.
 */
namespace WS2Diagnostics
{
	WS2GAMEPLAY_API FString DefaultStateDir();
	WS2GAMEPLAY_API FString DeviceSummary();
	WS2GAMEPLAY_API FString Format(const FWS2DiagnosticsSnapshot& Snapshot);

	/** Writes the running marker; an existing running marker becomes LastCrash.txt. */
	WS2GAMEPLAY_API void BeginSession(const FDateTime& NowUtc, const FString& StateDir = FString());
	WS2GAMEPLAY_API void MarkCleanExit(const FString& StateDir = FString());
	WS2GAMEPLAY_API FString LastCrashText(const FString& StateDir = FString());
	WS2GAMEPLAY_API FString SessionStartText(const FString& StateDir = FString());
}
