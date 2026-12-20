#include "WS2UpdateService.h"
#include "WS2UpdateApplyScript.h"
#include "WS2UpdateConsent.h"
#include "WS2UpdateProgress.h"
#include "WS2UpdateResume.h"
#include "WS2UpdateStorage.h"

#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "HttpModule.h"
#include "Internationalization/Text.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Misc/ScopeLock.h"
#include "Serialization/Archive.h"

#if WITH_DEV_AUTOMATION_TESTS && (PLATFORM_WINDOWS || PLATFORM_ANDROID)
#include "Misc/AutomationTest.h"
#endif

#if PLATFORM_ANDROID
#include "Android/AndroidApplication.h"
#include "Android/AndroidJNI.h"
#endif

#if PLATFORM_WINDOWS || PLATFORM_ANDROID
THIRD_PARTY_INCLUDES_START
#pragma push_macro("UI")
#undef UI
#define UI WS2OpenSSLUI
#include <openssl/evp.h>
#pragma pop_macro("UI")
THIRD_PARTY_INCLUDES_END
#endif

namespace
{
	FString SanitizeReleaseNotes(FString Text)
	{
		Text.ReplaceInline(TEXT("\u2192"), TEXT("->"));
		return Text;
	}

	bool IsAndroidPlatform()
	{
#if PLATFORM_ANDROID
		return true;
#else
		return false;
#endif
	}

#if PLATFORM_WINDOWS || PLATFORM_ANDROID
	bool MatchesUpdateDigest(EVP_MD_CTX* Context, const FString& Expected)
	{
		uint8 Bytes[32];
		uint32 Length = 0;
		return Context && EVP_DigestFinal_ex(Context, Bytes, &Length) == 1 && Length == UE_ARRAY_COUNT(Bytes)
			&& BytesToHex(Bytes, Length).Equals(Expected, ESearchCase::IgnoreCase);
	}
#endif

	bool VerifySavedPackage(const FString& Path, const WS2Update::FPackage& Package)
	{
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
		TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*Path));
		if (!File || File->TotalSize() != Package.Size)
		{
			return false;
		}
		EVP_MD_CTX* Context = EVP_MD_CTX_new();
		ON_SCOPE_EXIT { EVP_MD_CTX_free(Context); };
		if (!Context || EVP_DigestInit_ex(Context, EVP_sha256(), nullptr) != 1)
		{
			return false;
		}
		TArray<uint8> Buffer;
		Buffer.SetNumUninitialized(256 * 1024);
		for (int64 Left = Package.Size; Left > 0;)
		{
			const int64 Length = FMath::Min(Left, static_cast<int64>(Buffer.Num()));
			File->Serialize(Buffer.GetData(), Length);
			if (File->IsError() || EVP_DigestUpdate(Context, Buffer.GetData(), static_cast<size_t>(Length)) != 1)
			{
				return false;
			}
			Left -= Length;
		}
		return MatchesUpdateDigest(Context, Package.Sha256);
#else
		return false;
#endif
	}
}

// Streams one response body into the stable partial file.  The partial file is
// kept on failures so the next attempt can continue with a Range request; the
// caller verifies the complete file asynchronously before moving it into place.
class FWS2UpdateArchive final : public FArchive
{
public:
	FWS2UpdateArchive(const FString& InPath, int64 InSize, int64 InResumeFrom)
		: Path(InPath), ExpectedSize(InSize), Received(InResumeFrom)
	{
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
		SetIsSaving(true);
		if (Received > 0 && IFileManager::Get().FileSize(*Path) != Received)
		{
			return;
		}
		Writer.Reset(IFileManager::Get().CreateFileWriter(*Path,
			Received > 0 ? EFileWrite::FILEWRITE_Append : EFileWrite::FILEWRITE_None));
#endif
	}

	~FWS2UpdateArchive() override
	{
		// Closing keeps a partial file for a later Range resume.
		CloseWriter();
	}

	bool IsReady() const { return Writer.IsValid() && Received <= ExpectedSize; }

	virtual void Serialize(void* Data, int64 Size) override
	{
		FScopeLock Guard(&Lock);
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
		if (Writer && !IsError() && Size >= 0 && Size <= ExpectedSize - Received)
		{
			Writer->Serialize(Data, Size);
			if (!Writer->IsError())
			{
				Received += Size;
				return;
			}
		}
#endif
		SetError();
	}

	// Closes the writer without deleting the partial file.  Safe to call twice.
	void CloseWriter()
	{
		FScopeLock Guard(&Lock);
		if (Writer)
		{
			Writer->Close();
			Writer.Reset();
		}
	}

	// True only after every expected byte arrived without a stream error.
	bool Finish()
	{
		FScopeLock Guard(&Lock);
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
		const bool bComplete = Writer && !IsError() && Received == ExpectedSize;
		const bool bClosed = Writer && Writer->Close();
		Writer.Reset();
		return bComplete && bClosed;
#else
		return false;
#endif
	}

	bool MoveTo(const FString& Destination)
	{
		return IFileManager::Get().Move(*Destination, *Path, true, false, false, true);
	}

	void Discard()
	{
		CloseWriter();
		IFileManager::Get().Delete(*Path, false, true, true);
	}

private:
	FString Path;
	int64 ExpectedSize = 0;
	int64 Received = 0;
	FCriticalSection Lock;
	TUniquePtr<FArchive> Writer;
};

namespace
{
	// The public release feed of the project. No credentials, no user data.
	const TCHAR* const DefaultEndpoint =
		TEXT("https://api.github.com/repos/chaotiKKK/Wiesbaden-Survivors-2/releases?per_page=20");
	constexpr int32 MaxResponseBytes = 2000000;
	constexpr float RequestTimeoutSeconds = 10.f;
}

void UWS2UpdateService::EnsureStarted(const FString& InLocalVersion)
{
	if (bStarted)
	{
		return;
	}
	bStarted = true;
	LocalVersion = InLocalVersion;
	if (GConfig)
	{
		WS2Update::FRelease Cached;
		GConfig->GetString(TEXT("WS2.ReleaseNotes"), TEXT("Tag"), Cached.Tag, GGameUserSettingsIni);
		GConfig->GetString(TEXT("WS2.ReleaseNotes"), TEXT("Notes"), Cached.Notes, GGameUserSettingsIni);
		Cached.Notes = Cached.Notes.Replace(TEXT("\\n"), TEXT("\n")).Left(6000);
		WS2Update::FRelease Bundled;
		GConfig->GetString(TEXT("WS2.ReleaseNotes"), TEXT("Tag"), Bundled.Tag, GGameIni);
		GConfig->GetString(TEXT("WS2.ReleaseNotes"), TEXT("Notes"), Bundled.Notes, GGameIni);
		// Prefer the most recent matching product line. On a tie keep the cache,
		// which may contain the full online notes instead of the bundled summary.
		TArray<WS2Update::FRelease> OfflineCandidates;
		OfflineCandidates.Add(MoveTemp(Cached));
		OfflineCandidates.Add(MoveTemp(Bundled));
		WS2Update::SelectLatestPublished(OfflineCandidates, InLocalVersion, LatestPublished);
	}
	// Rehearsal hook: lets the update test make one installation play the older
	// side of an update without a second cook. Only a test run passes this.
	FString LocalOverride;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2localversion="), LocalOverride)
		&& !LocalOverride.IsEmpty())
	{
		LocalVersion = LocalOverride;
	}
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
	GConfig->GetBool(TEXT("WS2.Update"), TEXT("bDownloadPairedUpdates"), bDownloadPairedUpdates, GGameIni);
	PartReserveBytes = WS2UpdateStorage::DefaultPartReserveBytes;
	GConfig->GetInt64(TEXT("WS2.Update"), TEXT("PartReserveBytes"), PartReserveBytes, GGameIni);
	PartReserveBytes = FMath::Max<int64>(0, PartReserveBytes);
#endif
	if (DisabledByCommandLine())
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE check skipped reason=ws2noupdate"));
		return;
	}
	if (!WS2Update::ParseVersion(LocalVersion).bValid)
	{
		// Without a comparable local version no remote release could ever win.
		UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE check skipped reason=invalid-local-version local=%s"), *LocalVersion);
		return;
	}
	if (!RetryTicker.IsValid())
	{
		RetryTicker = FTSTicker::GetCoreTicker().AddTicker(
			FTickerDelegate::CreateUObject(this, &UWS2UpdateService::TickBackgroundUpdate), 1.0f);
	}
	CheckNow();
}

void UWS2UpdateService::CheckNow(bool bManual)
{
	bShowCheckStatus |= bManual;
	if (bInFlight)
	{
		return;
	}
	bCheckSucceeded = false;
	if (DisabledByCommandLine() || !WS2Update::ParseVersion(LocalVersion).bValid)
	{
		// The exec handler must not bypass the documented opt-out.
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE check skipped reason=disabled-or-no-version"));
		return;
	}
	if (!FHttpModule::Get().IsHttpEnabled())
	{
		UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE check skipped reason=http-disabled"));
		return;
	}

	HttpRequest = FHttpModule::Get().CreateRequest();
	HttpRequest->SetURL(BuildEndpoint());
	HttpRequest->SetVerb(TEXT("GET"));
	HttpRequest->SetTimeout(RequestTimeoutSeconds);
	HttpRequest->SetHeader(TEXT("Accept"), TEXT("application/vnd.github+json"));
	HttpRequest->SetHeader(TEXT("X-GitHub-Api-Version"), TEXT("2022-11-28"));
	HttpRequest->SetHeader(TEXT("User-Agent"), FString::Printf(TEXT("WiesbadenSurvivors2/%s"), *LocalVersion));
	HttpRequest->OnProcessRequestComplete().BindUObject(this, &UWS2UpdateService::HandleResponse);

	bInFlight = true;
	UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE check local=%s endpoint=%s"), *LocalVersion, *HttpRequest->GetURL());
	if (!HttpRequest->ProcessRequest())
	{
		bInFlight = false;
		UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE check failed reason=request-not-started"));
	}
}

void UWS2UpdateService::HandleResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnected)
{
	bInFlight = false;
	if (!bConnected || !Response.IsValid())
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE check local=%s status=offline"), *LocalVersion);
		return;
	}
	const int32 Code = Response->GetResponseCode();
	if (Code != 200)
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE check local=%s status=http code=%d"), *LocalVersion, Code);
		return;
	}
	if (Response->GetContent().Num() > MaxResponseBytes)
	{
		// Checked before decoding so an oversized answer is never turned into a string.
		UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE check rejected bytes=%d reason=too-large"), Response->GetContent().Num());
		return;
	}

	// Rehearsal hook: the update test serves the real package from loopback so the
	// shipped download, digest and staging code runs against a controlled feed.
	FString AssetRoot;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2updatedlbase="), AssetRoot) && !AssetRoot.IsEmpty())
	{
		if (!AssetRoot.EndsWith(TEXT("/")))
		{
			AssetRoot += TEXT("/");
		}
		if (!WS2Update::IsAllowedEndpoint(AssetRoot))
		{
			UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE download base rejected reason=insecure url=%s"), *AssetRoot);
			AssetRoot.Reset();
		}
	}

	TArray<WS2Update::FRelease> Releases;
	FString Error;
	if (!WS2Update::ParseReleases(Response->GetContentAsString(), Releases, Error, AssetRoot))
	{
		UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE check rejected reason=%s"), *Error);
		return;
	}

	// Enough detail to explain a "current" answer without a debugger.
	{
		int32 WindowsCount = 0;
		int32 AndroidCount = 0;
		for (const WS2Update::FRelease& Entry : Releases)
		{
			WindowsCount += Entry.Windows.IsValid() ? 1 : 0;
			AndroidCount += Entry.Android.IsValid() ? 1 : 0;
		}
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE feed releases=%d windows=%d android=%d override=%s"),
			Releases.Num(), WindowsCount, AndroidCount,
			AssetRoot.IsEmpty() ? TEXT("none") : *AssetRoot);
	}

	// A valid answer is authoritative: a feed that is empty or no longer newer
	// must not keep the banner alive after a manual re-check.
	WS2Update::FRelease Latest;
	if (WS2Update::SelectLatestPublished(Releases, LocalVersion, Latest))
	{
		// News describes the latest public release, independently of whether
		// both download packages are ready. Keep a newer cached/bundled version
		// if the current feed is unexpectedly older; refresh equal tags online.
		TArray<WS2Update::FRelease> NewsCandidates;
		NewsCandidates.Add(MoveTemp(Latest));
		NewsCandidates.Add(LatestPublished);
		WS2Update::SelectLatestPublished(NewsCandidates, LocalVersion, LatestPublished);
		if (GConfig)
		{
			GConfig->SetString(TEXT("WS2.ReleaseNotes"), TEXT("Tag"), *LatestPublished.Tag, GGameUserSettingsIni);
			const FString SingleLine = LatestPublished.Notes.Replace(TEXT("\n"), TEXT("\\n"));
			GConfig->SetString(TEXT("WS2.ReleaseNotes"), TEXT("Notes"), *SingleLine, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}
	WS2Update::ApplyCheckResult(Releases, LocalVersion, Notice, bDownloadPairedUpdates);
	bCheckSucceeded = true;
	if (Notice.bUpdateAvailable && !HasDownloadConsent() && !DownloadRequest.IsValid() && !bVerifyingSavedPackage)
	{
		// Android waits for an explicit tap; a new release must not inherit an
		// old failure or package from a previous tag.
		bDownloadFailed = false;
		bStorageBlocked = false;
		StorageRequiredBytes = 0;
		StorageFreeBytes = 0;
		DownloadRetryAt = 0.0;
		const WS2Update::FPackage Pending = SelectedPackage();
		if (!DownloadedPath.IsEmpty() && FPaths::GetCleanFilename(DownloadedPath) != Pending.Name)
		{
			DownloadedPath.Reset();
			DownloadDigest.Reset();
		}
	}
	if (bDownloadPairedUpdates && Notice.bUpdateAvailable
		&& WS2UpdateConsent::CanAutoStart(bDownloadPairedUpdates, IsAndroidPlatform(), HasDownloadConsent()))
	{
		StartDownload();
	}
	else if (bDownloadPairedUpdates && Notice.bUpdateAvailable)
	{
		const WS2Update::FPackage Pending = SelectedPackage();
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE download waiting reason=consent target=%s size=%lld"),
			*Pending.Name, Pending.Size);
	}
	UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE check local=%s status=%s tag=%s url=%s"),
		*LocalVersion, Notice.bUpdateAvailable ? TEXT("update") : TEXT("current"), *Notice.Release.Tag, *Notice.Release.Url);
}

WS2Update::FPackage UWS2UpdateService::SelectedPackage() const
{
	if (!Notice.bUpdateAvailable)
	{
		return WS2Update::FPackage();
	}
#if PLATFORM_ANDROID
	// The system installer needs the full signed APK; deltas are Windows-only.
	return Notice.Release.Android;
#else
	if (const WS2Update::FPackage* Delta = WS2Update::SelectWindowsDelta(Notice.Release, LocalVersion))
	{
		return *Delta;
	}
	return Notice.Release.Windows;
#endif
}

bool UWS2UpdateService::IsPackageCurrent(const WS2Update::FPackage& Package) const
{
	if (!Notice.bUpdateAvailable)
	{
		return false;
	}
	const WS2Update::FPackage Current = SelectedPackage();
	return Current.IsValid() && Current.Name == Package.Name && Current.Sha256 == Package.Sha256
		&& Current.Url == Package.Url;
}

bool UWS2UpdateService::IsDeltaPackage(const WS2Update::FPackage& Package) const
{
#if PLATFORM_ANDROID
	return false;
#else
	const WS2Update::FPackage* Delta = WS2Update::SelectWindowsDelta(Notice.Release, LocalVersion);
	return Delta && Delta->Name == Package.Name && Delta->Sha256 == Package.Sha256;
#endif
}

void UWS2UpdateService::StartDownload(bool bManual)
{
	if (DownloadRequest || bVerifyingSavedPackage || !Notice.bUpdateAvailable)
	{
		return;
	}
	if (IsAndroidPlatform())
	{
		if (bManual)
		{
			DownloadApprovedTag = Notice.Release.Tag;
		}
		else if (!HasDownloadConsent())
		{
			UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE download blocked reason=consent target=%s"),
				*Notice.Release.Tag);
			return;
		}
	}
	const WS2Update::FPackage Package = SelectedPackage();
	if (!Package.IsValid() || (DownloadDigest == Package.Sha256 && !DownloadedPath.IsEmpty() &&
		IFileManager::Get().FileExists(*DownloadedPath)))
	{
		return;
	}
	const bool bNewTarget = DownloadDigest != Package.Sha256;
	if (bNewTarget || bManual)
	{
		DownloadRetryAttempt = 0;
	}
	bDownloadFailed = false;
	DownloadRetryAt = 0.0;
	DownloadDigest = Package.Sha256;
	DownloadedPath.Reset();
	bDownloadedDelta = false;
	DownloadReceivedBytes = 0;
	DownloadTotalBytes = Package.Size;
	DownloadResumeFrom = 0;
	ActivePackage = Package;
	ActiveFolder = FPaths::ProjectPersistentDownloadDir() / TEXT("Updates");
	ActiveSavedPath = ActiveFolder / Package.Name;
	bStorageBlocked = false;
	StorageRequiredBytes = 0;
	StorageFreeBytes = 0;
	IFileManager::Get().MakeDirectory(*ActiveFolder, true);
	const int32 StalePartials = WS2UpdateStorage::CleanupStalePartials(ActiveFolder, Package.Name);
	if (StalePartials > 0)
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE storage cleanup=partials removed=%d target=%s"),
			StalePartials, *Package.Name);
	}
	if (IFileManager::Get().FileSize(*ActiveSavedPath) == Package.Size)
	{
		StartVerifySaved(Package, ActiveFolder, ActiveSavedPath);
		return;
	}
	// Check the free space before the transfer starts: the package size comes
	// from the release feed, a resumable ".part" file already on disk counts
	// toward it, and PartReserveBytes covers the growing ".part" and file
	// system slack.
	const int64 ExistingPartialBytes = IFileManager::Get().FileSize(*WS2UpdateResume::PartialPath(ActiveFolder, Package.Name));
	uint64 TotalBytes = 0;
	uint64 FreeBytes = 0;
	const bool bSpaceKnown = FPlatformMisc::GetDiskTotalAndFreeSpace(ActiveFolder, TotalBytes, FreeBytes);
	const WS2UpdateStorage::FDownloadSpaceDecision Space = WS2UpdateStorage::EvaluateDownload(
		Package.Size, ExistingPartialBytes, bSpaceKnown, FreeBytes, PartReserveBytes);
	if (Space.bBlocked)
	{
		bDownloadFailed = true;
		bStorageBlocked = true;
		StorageRequiredBytes = Space.RequiredBytes;
		StorageFreeBytes = Space.FreeBytes;
		DownloadRetryAt = 0.0;
		DownloadedPath.Reset();
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE download blocked reason=storage target=%s required=%lld free=%lld"),
			*Package.Name, Space.RequiredBytes, static_cast<int64>(Space.FreeBytes));
		return;
	}
	if (!bSpaceKnown)
	{
		UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE storage check unavailable target=%s"), *Package.Name);
	}
	BeginDownload(Package, ActiveFolder);
}

void UWS2UpdateService::StartVerifySaved(const WS2Update::FPackage& Package, const FString& Folder, const FString& SavedPath)
{
	bVerifyingSavedPackage = true;
	bVerifyingDownloadPackage = false;
	bVerifyFromResume = false;
	const TWeakObjectPtr<UWS2UpdateService> WeakThis(this);
	Async(EAsyncExecution::ThreadPool, [WeakThis, Package, Folder, SavedPath]
	{
		const bool bVerified = VerifySavedPackage(SavedPath, Package);
		AsyncTask(ENamedThreads::GameThread, [WeakThis, Package, Folder, SavedPath, bVerified]
		{
			UWS2UpdateService* Self = WeakThis.Get();
			if (!Self || !Self->bStarted)
			{
				return;
			}
			Self->bVerifyingSavedPackage = false;
			if (!Self->IsPackageCurrent(Package))
			{
				Self->StartDownload();
			}
			else if (bVerified)
			{
				Self->DownloadedPath = SavedPath;
				Self->bDownloadedDelta = Self->IsDeltaPackage(Package);
				Self->DownloadRetryAttempt = 0;
				Self->bDownloadFailed = false;
				if (Self->bDownloadedDelta)
				{
					Self->WriteDeltaHelpers(Folder, Package.Name);
				}
				UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE package result=reused target=%s source=%s"),
					*Package.Name, Self->bDownloadedDelta ? TEXT("delta") : TEXT("full"));
			}
			else
			{
				Self->BeginDownload(Package, Folder);
			}
		});
	});
}

void UWS2UpdateService::BeginDownload(const WS2Update::FPackage& Package, const FString& Folder)
{
	IFileManager::Get().MakeDirectory(*Folder, true);
	ActivePackage = Package;
	ActiveFolder = Folder;
	ActiveSavedPath = Folder / Package.Name;
	ActivePartialPath = WS2UpdateResume::PartialPath(Folder, Package.Name);
	int64 PartialSize = IFileManager::Get().FileSize(*ActivePartialPath);
	if (PartialSize < 0)
	{
		PartialSize = 0;
	}
	if (PartialSize > Package.Size)
	{
		IFileManager::Get().Delete(*ActivePartialPath, false, true, true);
		PartialSize = 0;
	}
	if (PartialSize == Package.Size && Package.Size > 0)
	{
		// A complete partial file from an earlier session only needs verification.
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE download resume=verify target=%s bytes=%lld"),
			*Package.Name, PartialSize);
		DownloadResumeFrom = 0;
		DownloadReceivedBytes = static_cast<uint64>(PartialSize);
		StartVerifyDownloaded(Package, Folder, ActivePartialPath, false);
		return;
	}
	DownloadResumeFrom = WS2UpdateResume::ResumeOffset(PartialSize, Package.Size);
	const bool bResumed = DownloadResumeFrom > 0;
	DownloadReceivedBytes = static_cast<uint64>(DownloadResumeFrom);
	DownloadTotalBytes = Package.Size;
	DownloadStream = MakeShared<FWS2UpdateArchive>(ActivePartialPath, Package.Size, DownloadResumeFrom);
	if (!DownloadStream->IsReady())
	{
		DownloadStream.Reset();
		bDownloadFailed = true;
		ScheduleRetry(ActivePartialPath);
		return;
	}
	DownloadRequest = FHttpModule::Get().CreateRequest();
	DownloadRequest->SetURL(Package.Url);
	DownloadRequest->SetVerb(TEXT("GET"));
	DownloadRequest->SetActivityTimeout(45.f);
	DownloadRequest->SetTimeout(3600.f);
	DownloadRequest->SetHeader(TEXT("User-Agent"), TEXT("WiesbadenSurvivors2"));
	if (bResumed)
	{
		DownloadRequest->SetHeader(TEXT("Range"), WS2UpdateResume::RangeHeader(DownloadResumeFrom));
	}
	// Slate reads these fields on the game thread; the HTTP implementation may
	// otherwise choose its own delegate thread.
	DownloadRequest->SetDelegateThreadPolicy(EHttpRequestDelegateThreadPolicy::CompleteOnGameThread);
	DownloadRequest->OnRequestProgress64().BindWeakLambda(this,
		[this, ResumeFrom = DownloadResumeFrom, Expected = Package.Size](FHttpRequestPtr Request, uint64, uint64 Received)
	{
		if (Request == DownloadRequest)
		{
			const uint64 Remaining = static_cast<uint64>(FMath::Max<int64>(0, Expected - ResumeFrom));
			DownloadReceivedBytes = static_cast<uint64>(ResumeFrom) + FMath::Min(Received, Remaining);
		}
	});
	DownloadRequest->OnProcessRequestComplete().BindUObject(this, &UWS2UpdateService::FinishDownload);
	if (!DownloadRequest->SetResponseBodyReceiveStream(StaticCastSharedRef<FArchive>(DownloadStream.ToSharedRef())) ||
		!DownloadRequest->ProcessRequest())
	{
		if (DownloadStream) DownloadStream->CloseWriter();
		DownloadRequest.Reset();
		DownloadStream.Reset();
		bDownloadFailed = true;
		ScheduleRetry(ActivePartialPath);
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE download start target=%s size=%lld resume=%lld delta=%d attempt=%d"),
		*Package.Name, Package.Size, DownloadResumeFrom, IsDeltaPackage(Package) ? 1 : 0, DownloadRetryAttempt);
}

void UWS2UpdateService::ScheduleRetry(const FString& PartialPath)
{
	bDownloadFailed = true;
	const int64 Offset = FMath::Max<int64>(0, IFileManager::Get().FileSize(*PartialPath));
	if (WS2UpdateResume::ShouldAutoRetry(DownloadRetryAttempt))
	{
		++DownloadRetryAttempt;
		const int32 Delay = WS2UpdateResume::RetryDelaySeconds(DownloadRetryAttempt);
		DownloadRetryAt = FPlatformTime::Seconds() + Delay;
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE download interrupted target=%s offset=%lld retry_attempt=%d retry_in=%ds"),
			*ActivePackage.Name, Offset, DownloadRetryAttempt, Delay);
	}
	else
	{
		DownloadRetryAt = 0.0;
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE download failed target=%s offset=%lld reason=retries-exhausted"),
			*ActivePackage.Name, Offset);
	}
}

void UWS2UpdateService::FinishDownload(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnected)
{
	if (Request != DownloadRequest)
	{
		return;
	}
	const WS2Update::FPackage Package = ActivePackage;
	const FString Folder = ActiveFolder;
	const FString SavedPath = ActiveSavedPath;
	const FString PartialPath = ActivePartialPath;
	const int64 ResumeFrom = DownloadResumeFrom;
	const bool bResumedRequest = ResumeFrom > 0;
	const bool bCurrent = IsPackageCurrent(Package);
	const int32 Code = Response.IsValid() ? Response->GetResponseCode() : 0;

	int64 RangeStart = -1;
	int64 RangeEnd = -1;
	int64 RangeTotal = -1;
	const FString ContentRange = Response.IsValid() ? Response->GetHeader(TEXT("Content-Range")) : FString();
	const bool bHasContentRange = !ContentRange.IsEmpty();
	const bool bRangeHeaderOk = !bHasContentRange
		|| (WS2UpdateResume::ParseContentRange(ContentRange, RangeStart, RangeEnd, RangeTotal)
			&& RangeStart == ResumeFrom
			&& (RangeTotal < 0 || RangeTotal == Package.Size)
			&& RangeEnd <= Package.Size - 1);

	// A server that ignores Range answers 200 (or 416): drop the partial file
	// and restart once without a Range header.  The overflow guard in the
	// streaming archive may already mark the transfer as disconnected, so the
	// status code alone decides this fallback.
	const bool bRangeIgnored = bResumedRequest && Response.IsValid()
		&& (Code == 200 || Code == 416);
	const bool bBadRange = bResumedRequest && Response.IsValid() && Code == 206
		&& bHasContentRange && !bRangeHeaderOk;
	if (bCurrent && (bRangeIgnored || bBadRange))
	{
		if (DownloadStream) DownloadStream->Discard();
		DownloadStream.Reset();
		DownloadRequest.Reset();
		DownloadResumeFrom = 0;
		bDownloadFailed = false;
		DownloadRetryAt = 0.0;
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE resume fallback=fresh target=%s code=%d reason=%s"),
			*Package.Name, Code, bBadRange ? TEXT("range") : TEXT("ignored"));
		BeginDownload(Package, Folder);
		return;
	}

	const bool bStatusOk = Response.IsValid()
		&& ((bResumedRequest && Code == 206) || (!bResumedRequest && Code == 200));
	bool bComplete = false;
	if (DownloadStream)
	{
		bComplete = bCurrent && bConnected && bStatusOk && DownloadStream->Finish();
		if (!bComplete) DownloadStream->CloseWriter();
	}
	DownloadStream.Reset();
	DownloadRequest.Reset();

	if (!bCurrent)
	{
		IFileManager::Get().Delete(*PartialPath, false, true, true);
		if (Notice.bUpdateAvailable)
		{
			StartDownload();
		}
		return;
	}
	if (!bComplete)
	{
		const int64 Offset = FMath::Max<int64>(0, IFileManager::Get().FileSize(*PartialPath));
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE download incomplete target=%s offset=%lld connected=%d code=%d"),
			*Package.Name, Offset, bConnected ? 1 : 0, Code);
		ScheduleRetry(PartialPath);
		return;
	}

	DownloadReceivedBytes = static_cast<uint64>(Package.Size);
	UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE download complete target=%s bytes=%lld resume=%lld delta=%d"),
		*Package.Name, Package.Size, ResumeFrom, IsDeltaPackage(Package) ? 1 : 0);
	StartVerifyDownloaded(Package, Folder, PartialPath, bResumedRequest);
}

void UWS2UpdateService::StartVerifyDownloaded(const WS2Update::FPackage& Package, const FString& Folder,
	const FString& PartialPath, bool bResumed)
{
	bVerifyingSavedPackage = true;
	bVerifyingDownloadPackage = true;
	bVerifyFromResume = bResumed;
	const TWeakObjectPtr<UWS2UpdateService> WeakThis(this);
	Async(EAsyncExecution::ThreadPool, [WeakThis, Package, Folder, PartialPath, bResumed]
	{
		const bool bVerified = VerifySavedPackage(PartialPath, Package);
		AsyncTask(ENamedThreads::GameThread, [WeakThis, Package, Folder, PartialPath, bVerified, bResumed]
		{
			UWS2UpdateService* Self = WeakThis.Get();
			if (!Self || !Self->bStarted)
			{
				return;
			}
			Self->bVerifyingSavedPackage = false;
			Self->bVerifyingDownloadPackage = false;
			if (!Self->IsPackageCurrent(Package))
			{
				IFileManager::Get().Delete(*PartialPath, false, true, true);
				Self->StartDownload();
				return;
			}
			const FString SavedPath = Folder / Package.Name;
			if (bVerified)
			{
				if (!IFileManager::Get().Move(*SavedPath, *PartialPath, true, false, false, true))
				{
					Self->bDownloadFailed = true;
					Self->DownloadRetryAt = 0.0;
					UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE package result=unavailable target=%s reason=move"), *Package.Name);
					return;
				}
				Self->DownloadedPath = SavedPath;
				Self->bDownloadedDelta = Self->IsDeltaPackage(Package);
				Self->DownloadRetryAttempt = 0;
				Self->bDownloadFailed = false;
				Self->DownloadRetryAt = 0.0;
				if (Self->bDownloadedDelta)
				{
					Self->WriteDeltaHelpers(Folder, Package.Name);
				}
				UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE package result=verified target=%s source=%s resumed=%d"),
					*Package.Name, Self->bDownloadedDelta ? TEXT("delta") : TEXT("full"), bResumed ? 1 : 0);
				return;
			}
			IFileManager::Get().Delete(*PartialPath, false, true, true);
			if (bResumed)
			{
				UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE verify failed target=%s reason=resumed-partial retry=fresh"), *Package.Name);
				Self->bDownloadFailed = false;
				Self->DownloadRetryAt = 0.0;
				Self->BeginDownload(Package, Folder);
				return;
			}
			Self->bDownloadFailed = true;
			Self->DownloadRetryAt = 0.0;
			UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE package result=unavailable target=%s reason=digest"), *Package.Name);
		});
	});
}

void UWS2UpdateService::WriteDeltaHelpers(const FString& Folder, const FString& PackageName)
{
#if PLATFORM_WINDOWS
	IFileManager::Get().MakeDirectory(*Folder, true);
	const FString ScriptPath = Folder / TEXT("Apply-WS2Update.ps1");
	FFileHelper::SaveStringToFile(WS2UpdateApply::Script(), *ScriptPath,
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	const FString InstallRoot = WS2UpdateResume::ReleaseRootFromProjectDir(FPaths::ProjectDir());
	if (!InstallRoot.IsEmpty())
	{
		const FString CommandPath = Folder / TEXT("Apply-WS2Update.cmd");
		const FString Command = FString::Printf(
			TEXT("@echo off\r\nsetlocal\r\npowershell.exe -NoProfile -ExecutionPolicy Bypass -File \"%%~dp0Apply-WS2Update.ps1\" -DeltaZip \"%%~dp0%s\" -InstallDir \"%s\" %%*\r\nif errorlevel 1 pause\r\n"),
			*PackageName, *InstallRoot);
		FFileHelper::SaveStringToFile(Command, *CommandPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
	UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE delta helper=Apply-WS2Update.ps1 install_root=%s"),
		InstallRoot.IsEmpty() ? TEXT("none") : *InstallRoot);
#endif
}

bool UWS2UpdateService::TickBackgroundUpdate(float DeltaSeconds)
{
	if (!bStarted)
	{
		return false;
	}
	if (bDownloadPairedUpdates && Notice.bUpdateAvailable && HasDownloadConsent()
		&& !DownloadRequest && !bVerifyingSavedPackage
		&& (DownloadedPath.IsEmpty() || !IFileManager::Get().FileExists(*DownloadedPath))
		&& bDownloadFailed && DownloadRetryAt > 0.0 && FPlatformTime::Seconds() >= DownloadRetryAt)
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE retry target=%s attempt=%d"),
			*SelectedPackage().Name, DownloadRetryAttempt);
		StartDownload();
	}
	return true;
}

FText UWS2UpdateService::GetReleaseNotesText() const
{
	if (LatestPublished.Tag.IsEmpty()) return NSLOCTEXT("WS2.Update", "NoReleaseNotes", "Versionshinweise sind derzeit nicht verfügbar.");
	const FString Notes = SanitizeReleaseNotes(LatestPublished.Notes.IsEmpty()
		? FString(TEXT("Für diese Version wurden keine Änderungen veröffentlicht.")) : LatestPublished.Notes);
	return FText::FromString(FString::Printf(TEXT("Version %s\n\n%s"), *WS2Update::DisplayVersion(LatestPublished.Tag), *Notes));
}

FText UWS2UpdateService::GetReleaseTickerText() const
{
	if (LatestPublished.Tag.IsEmpty()) return NSLOCTEXT("WS2.Update", "NoTickerNotes", "Versionshinweise derzeit nicht verfügbar");
	FString Summary = SanitizeReleaseNotes(LatestPublished.Notes);
	const int32 Changes = Summary.Find(TEXT("Änderungen"), ESearchCase::IgnoreCase);
	if (Changes != INDEX_NONE) Summary = Summary.Mid(Changes + 10);
	TArray<FString> Lines;
	Summary.ParseIntoArrayLines(Lines, true);
	Summary.Reset();
	for (FString Line : Lines)
	{
		Line = Line.TrimStartAndEnd();
		if (Line.StartsWith(TEXT("- "))) Line.RightChopInline(2);
		if (!Line.IsEmpty() && !Line.StartsWith(TEXT("http"))) { Summary = MoveTemp(Line); break; }
	}
	if (Summary.IsEmpty()) Summary = TEXT("Details unter Was ist neu");
	if (Summary.Len() > 200) Summary = Summary.Left(197) + TEXT("…");
	return FText::FromString(FString::Printf(TEXT("Version %s: %s"), *WS2Update::DisplayVersion(LatestPublished.Tag), *Summary));
}

FText UWS2UpdateService::GetCheckStatusText() const
{
	if (!bShowCheckStatus)
	{
		return FText::GetEmpty();
	}
	if (bInFlight)
	{
		return NSLOCTEXT("WS2.Update", "Checking", "Suche nach Updates …");
	}
	if (!bCheckSucceeded)
	{
		return NSLOCTEXT("WS2.Update", "Unavailable", "Updatesuche fehlgeschlagen. Erneut versuchen.");
	}
	return Notice.bUpdateAvailable
		? NSLOCTEXT("WS2.Update", "Found", "Neue Version gefunden.")
		: NSLOCTEXT("WS2.Update", "Current", "Deine Version ist aktuell.");
}

FText UWS2UpdateService::GetActionLabel() const
{
	const bool bActive = bVerifyingSavedPackage || DownloadRequest.IsValid()
		|| (bDownloadFailed && DownloadRetryAt > 0.0);
	switch (WS2UpdateConsent::SelectAction(bDownloadPairedUpdates, Notice.bUpdateAvailable,
		IsAndroidPlatform(), HasDownloadConsent(), bActive, bDownloadFailed, !DownloadedPath.IsEmpty()))
	{
	case WS2UpdateConsent::EAction::Loading:
		return NSLOCTEXT("WS2.Update", "ActionLoading", "WIRD GELADEN …");
	case WS2UpdateConsent::EAction::Download:
		return NSLOCTEXT("WS2.Update", "ActionDownload", "HERUNTERLADEN");
	case WS2UpdateConsent::EAction::Retry:
		return NSLOCTEXT("WS2.Update", "ActionRetry", "ERNEUT VERSUCHEN");
	case WS2UpdateConsent::EAction::Install:
		return NSLOCTEXT("WS2.Update", "ActionInstall", "UPDATE INSTALLIEREN");
	case WS2UpdateConsent::EAction::Open:
		return NSLOCTEXT("WS2.Update", "ActionOpen", "UPDATE ÖFFNEN");
	case WS2UpdateConsent::EAction::Hidden:
	default:
		return FText::GetEmpty();
	}
}

bool UWS2UpdateService::IsDownloadActive() const
{
	return bDownloadPairedUpdates && Notice.bUpdateAvailable
		&& (bVerifyingSavedPackage || DownloadRequest.IsValid() || (bDownloadFailed && DownloadRetryAt > 0.0));
}

TOptional<float> UWS2UpdateService::GetDownloadFraction() const
{
	return DownloadRequest.IsValid() && !bVerifyingSavedPackage
		? WS2UpdateProgress::Fraction(DownloadReceivedBytes, DownloadTotalBytes) : TOptional<float>();
}

FText UWS2UpdateService::GetDownloadLabel() const
{
	if (!bDownloadPairedUpdates || !Notice.bUpdateAvailable)
	{
		return FText::GetEmpty();
	}
	const FString Tag = WS2Update::DisplayVersion(Notice.Release.Tag);
	if (bVerifyingSavedPackage)
	{
		return FText::FromString(FString::Printf(TEXT("Gespeichertes Paket %s wird geprüft"), *Tag));
	}
	if (bStorageBlocked)
	{
		return FText::FromString(WS2UpdateStorage::InsufficientSpaceLabel(Tag, StorageRequiredBytes, StorageFreeBytes));
	}
	if (bDownloadFailed && DownloadRetryAt > 0.0)
	{
		return FText::FromString(FString::Printf(
			TEXT("Version %s: Verbindung unterbrochen, wird automatisch fortgesetzt."), *Tag));
	}
	if (DownloadRequest)
	{
		const double ReceivedMiB = static_cast<double>(DownloadReceivedBytes) / (1024.0 * 1024.0);
		const TOptional<float> Fraction = GetDownloadFraction();
		if (!Fraction.IsSet())
		{
			return FText::FromString(FString::Printf(TEXT("Version %s wird geladen · %.1f MiB"), *Tag, ReceivedMiB));
		}
		const int32 Percent = FMath::FloorToInt(Fraction.GetValue() * 100.f);
		const double TotalMiB = static_cast<double>(DownloadTotalBytes) / (1024.0 * 1024.0);
		return FText::FromString(FString::Printf(TEXT("Version %s wird geladen · %d %% · %.1f / %.1f MiB"),
			*Tag, Percent, ReceivedMiB, TotalMiB));
	}
	if (bDownloadFailed)
	{
		return FText::FromString(FString::Printf(TEXT("Version %s konnte nicht geladen werden."), *Tag));
	}
	if (IsAndroidPlatform() && !HasDownloadConsent() && DownloadedPath.IsEmpty())
	{
		const WS2Update::FPackage Pending = SelectedPackage();
		return FText::FromString(WS2UpdateConsent::PendingLabel(Tag, Pending.Size));
	}
	if (DownloadedPath.IsEmpty())
	{
		return FText::GetEmpty();
	}
#if PLATFORM_ANDROID
	return FText::FromString(FString::Printf(TEXT("Version %s geprüft. APK installieren."), *Tag));
#else
	if (bDownloadedDelta)
	{
		return FText::FromString(FString::Printf(
			TEXT("Version %s Delta-Update geprüft. Downloadordner öffnen und Apply-WS2Update.cmd starten."), *Tag));
	}
	return FText::FromString(FString::Printf(TEXT("Version %s geprüft. Downloadordner öffnen."), *Tag));
#endif
}

bool UWS2UpdateService::HandleDownloadAction()
{
	if (!bDownloadPairedUpdates)
	{
		return false;
	}
	if (DownloadedPath.IsEmpty() || !IFileManager::Get().FileExists(*DownloadedPath))
	{
		DownloadRetryAttempt = 0;
		DownloadRetryAt = 0.0;
		bDownloadFailed = false;
		bStorageBlocked = false;
		StorageRequiredBytes = 0;
		StorageFreeBytes = 0;
		StartDownload(true);
		return true;
	}
	const FString LocalPath = IFileManager::Get().ConvertToAbsolutePathForExternalAppForRead(*DownloadedPath);
#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		// 0 = installer or permission screen started, 3 = file vanished,
		// 4 = invalid request. Identity, version code and signing key are
		// checked on the Java side before the system installer is opened.
		const jmethodID Install = FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID,
			"AndroidThunkJava_WS2InstallUpdate", "(Ljava/lang/String;Ljava/lang/String;)I", false);
		const FString FileName = FPaths::GetCleanFilename(LocalPath);
		jstring Source = Env->NewStringUTF(TCHAR_TO_UTF8(*LocalPath));
		jstring Name = Env->NewStringUTF(TCHAR_TO_UTF8(*FileName));
		const int32 Result = Install
			? FJavaWrapper::CallIntMethod(Env, FJavaWrapper::GameActivityThis, Install, Source, Name)
			: -1;
		Env->DeleteLocalRef(Source);
		Env->DeleteLocalRef(Name);
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE install result=%d path=%s"), Result, *LocalPath);
		if (Result == 3)
		{
			// The verified file disappeared between the SHA-256 check and the
			// handoff; download it again instead of offering a dead path.
			DownloadedPath.Reset();
			bDownloadFailed = false;
			StartDownload();
		}
	}
#elif PLATFORM_WINDOWS
	FPlatformProcess::ExploreFolder(*FPaths::GetPath(LocalPath));
#endif
	return true;
}

FString UWS2UpdateService::BuildEndpoint() const
{
	FString Override;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2updateapi="), Override) && !Override.IsEmpty())
	{
		// HTTPS anywhere; plain HTTP only for a local mock used by the tests.
		if (WS2Update::IsAllowedEndpoint(Override))
		{
			return Override;
		}
		UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE api override rejected reason=insecure url=%s"), *Override);
	}
	return DefaultEndpoint;
}

bool UWS2UpdateService::DisabledByCommandLine()
{
	return FParse::Param(FCommandLine::Get(), TEXT("ws2noupdate"));
}

bool UWS2UpdateService::HasDownloadConsent() const
{
	return !IsAndroidPlatform()
		|| WS2UpdateConsent::IsApproved(DownloadApprovedTag, Notice.Release.Tag);
}

void UWS2UpdateService::Deinitialize()
{
	bStarted = false;
	if (RetryTicker.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(RetryTicker);
		RetryTicker.Reset();
	}
	if (HttpRequest.IsValid())
	{
		HttpRequest->OnProcessRequestComplete().Unbind();
		HttpRequest->CancelRequest();
		HttpRequest.Reset();
	}
	if (DownloadRequest)
	{
		DownloadRequest->OnProcessRequestComplete().Unbind();
		DownloadRequest->OnRequestProgress64().Unbind();
		DownloadRequest->CancelRequest();
		DownloadRequest.Reset();
	}
	if (DownloadStream)
	{
		// Keep the partial file for a Range resume in the next session.
		DownloadStream->CloseWriter();
	}
	DownloadStream.Reset();
	Super::Deinitialize();
}

#if WITH_DEV_AUTOMATION_TESTS && (PLATFORM_WINDOWS || PLATFORM_ANDROID)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpdateArchiveTest, "WS2.Update.VerifiedArchive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpdateArchiveTest::RunTest(const FString& Parameters)
{
	const FString Path = FPaths::ProjectSavedDir() / (TEXT("WS2Update-") + FGuid::NewGuid().ToString());
	const FString Temporary = Path + TEXT(".part");
	const FString Verified = Path + TEXT(".zip");
	const FString Resumed = Path + TEXT(".resumed");
	const FString Digest = TEXT("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
	uint8 Bytes[] = {'a', 'b', 'c'};
	WS2Update::FPackage Cached;
	Cached.Size = UE_ARRAY_COUNT(Bytes);
	Cached.Sha256 = Digest;
	{
		FWS2UpdateArchive Archive(Temporary, UE_ARRAY_COUNT(Bytes), 0);
		if (!TestTrue(TEXT("an archive can be staged"), Archive.IsReady()))
		{
			return false;
		}
		Archive.Serialize(Bytes, 1);
		Archive.Serialize(Bytes + 1, 2);
		TestTrue(TEXT("all bytes finish the partial file"), Archive.Finish());
		TestTrue(TEXT("a verified existing download can be reused"), VerifySavedPackage(Temporary, Cached));
		TestTrue(TEXT("verified partial moves to its final path"), Archive.MoveTo(Verified));
		FString Data;
		TestTrue(TEXT("move preserves content and removes the partial path"),
			FFileHelper::LoadFileToString(Data, *Verified) && Data == TEXT("abc") && !IFileManager::Get().FileExists(*Temporary));
	}
	{
		// A connection dropped after two bytes: the partial file survives and
		// the next attempt appends the missing byte from a Range response.
		FWS2UpdateArchive First(Temporary, UE_ARRAY_COUNT(Bytes), 0);
		First.Serialize(Bytes, 2);
		TestFalse(TEXT("truncated response does not finish"), First.Finish());
		FString Partial;
		TestTrue(TEXT("truncated response keeps its partial bytes"),
			FFileHelper::LoadFileToString(Partial, *Temporary) && Partial == TEXT("ab"));
		TestFalse(TEXT("a partial size mismatch refuses to append"),
			FWS2UpdateArchive(Temporary, UE_ARRAY_COUNT(Bytes), 1).IsReady());
		FWS2UpdateArchive Second(Temporary, UE_ARRAY_COUNT(Bytes), 2);
		if (!TestTrue(TEXT("a partial file can resume"), Second.IsReady())) return false;
		Second.Serialize(Bytes + 2, 1);
		TestTrue(TEXT("resume finishes the file"), Second.Finish());
		TestTrue(TEXT("resumed content has the expected digest"), VerifySavedPackage(Temporary, Cached));
		TestTrue(TEXT("resumed file moves into place"), Second.MoveTo(Resumed));
		FString Data;
		TestTrue(TEXT("resumed content is complete"),
			FFileHelper::LoadFileToString(Data, *Resumed) && Data == TEXT("abc"));
		IFileManager::Get().Delete(*Resumed, false, false, true);
	}
	{
		FWS2UpdateArchive Archive(Temporary, UE_ARRAY_COUNT(Bytes), 0);
		Archive.Serialize(Bytes, 2);
		TestFalse(TEXT("too few bytes do not finish"), Archive.Finish());
		Archive.Discard();
		TestFalse(TEXT("discard leaves no partial file"), IFileManager::Get().FileExists(*Temporary));
	}
	{
		FWS2UpdateArchive Archive(Temporary, UE_ARRAY_COUNT(Bytes), 0);
		Bytes[0] = 'x';
		Archive.Serialize(Bytes, UE_ARRAY_COUNT(Bytes));
		TestTrue(TEXT("wrong content still finishes the size check"), Archive.Finish());
		TestFalse(TEXT("wrong digest is rejected before moving"), VerifySavedPackage(Temporary, Cached));
		Archive.Discard();
		TestFalse(TEXT("a rejected partial file is removed"), IFileManager::Get().FileExists(*Temporary));
	}
	FString Preserved;
	TestTrue(TEXT("invalid retries leave the verified download intact"),
		FFileHelper::LoadFileToString(Preserved, *Verified) && Preserved == TEXT("abc"));
	IFileManager::Get().Delete(*Verified, false, false, true);
	return true;
}
#endif
