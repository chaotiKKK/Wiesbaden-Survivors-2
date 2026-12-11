#pragma once

#include "CoreMinimal.h"
#include "Interfaces/IHttpRequest.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WS2UpdateCheck.h"
#include "WS2UpdateService.generated.h"

class FWS2UpdateArchive;

/**
 * Asks GitHub for the project's releases once per session and remembers the
 * newest one that is newer than this build.
 *
 * Only the public release list of the configured repository is requested: no
 * player data, no identifiers. The check never blocks the game thread, ignores
 * anything that is not a GitHub HTTPS release page and simply stays quiet when
 * offline.
 */
UCLASS()
class UWS2UpdateService final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	void EnsureStarted(const FString& InLocalVersion);
	void CheckNow(bool bManual = false);
	FText GetCheckStatusText() const;
	FText GetDownloadLabel() const;
	/** While active, an unset fraction means an indeterminate verification/transfer. */
	bool IsDownloadActive() const;
	TOptional<float> GetDownloadFraction() const;
	FText GetReleaseNotesText() const;
	FText GetReleaseTickerText() const;
	/** Caption of the banner button: open the verified package, retry, or loading. */
	FText GetActionLabel() const;
	bool HandleDownloadAction();

	bool IsUpdateAvailable() const { return Notice.bUpdateAvailable; }
	const WS2Update::FRelease& GetAvailableRelease() const { return Notice.Release; }

	virtual void Deinitialize() override;

private:
	void HandleResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnected);
	void StartDownload();
	void BeginDownload(const WS2Update::FPackage& Package, const FString& Folder);
	void FinishDownload(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnected);
	FString BuildEndpoint() const;
	static bool DisabledByCommandLine();

	FString LocalVersion;
	WS2Update::FNoticeState Notice;
	WS2Update::FRelease LatestPublished;
	FString DownloadDigest;
	FString DownloadedPath;
	TSharedPtr<FWS2UpdateArchive> DownloadStream;
	FHttpRequestPtr DownloadRequest;
	uint64 DownloadReceivedBytes = 0;
	int64 DownloadTotalBytes = 0;
	bool bDownloadPairedUpdates = false;
	bool bDownloadFailed = false;
	bool bVerifyingSavedPackage = false;
	bool bStarted = false;
	bool bInFlight = false;
	bool bShowCheckStatus = false;
	bool bCheckSucceeded = false;
	TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> HttpRequest;
};
