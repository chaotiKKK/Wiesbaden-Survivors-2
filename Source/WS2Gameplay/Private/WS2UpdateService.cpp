#include "WS2UpdateService.h"
#include "WS2UpdateProgress.h"

#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HttpModule.h"
#include "Internationalization/Text.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Misc/ScopeLock.h"
#include "Serialization/Archive.h"

#if WITH_DEV_AUTOMATION_TESTS && (PLATFORM_WINDOWS || PLATFORM_ANDROID)
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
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

class FWS2UpdateArchive final : public FArchive
{
public:
	FWS2UpdateArchive(const FString& InPath, int64 InSize)
		: Path(InPath), ExpectedSize(InSize)
	{
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
		SetIsSaving(true);
		Digest = EVP_MD_CTX_new();
		if (Digest && EVP_DigestInit_ex(Digest, EVP_sha256(), nullptr) == 1)
		{
			Writer.Reset(IFileManager::Get().CreateFileWriter(*Path));
		}
#endif
	}

	~FWS2UpdateArchive() override
	{
		Writer.Reset();
		IFileManager::Get().Delete(*Path, false, false, true);
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
		EVP_MD_CTX_free(Digest);
#endif
	}

	bool IsReady() const { return Writer.IsValid(); }

	virtual void Serialize(void* Data, int64 Size) override
	{
		FScopeLock Guard(&Lock);
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
		if (Writer && Size >= 0 && Size <= ExpectedSize - Received &&
			EVP_DigestUpdate(Digest, Data, static_cast<size_t>(Size)) == 1)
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

	bool Commit(const FString& ExpectedDigest, const FString& Destination)
	{
		FScopeLock Guard(&Lock);
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
		const bool bVerified = Writer && !IsError() && Received == ExpectedSize &&
			MatchesUpdateDigest(Digest, ExpectedDigest);
		const bool bClosed = Writer && Writer->Close();
		Writer.Reset();
		return bVerified && bClosed && IFileManager::Get().Move(*Destination, *Path, true, false, false, true);
#else
		return false;
#endif
	}

private:
	FString Path;
	int64 ExpectedSize = 0;
	int64 Received = 0;
	FCriticalSection Lock;
	TUniquePtr<FArchive> Writer;
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
	EVP_MD_CTX* Digest = nullptr;
#endif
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
	if (bDownloadPairedUpdates && Notice.bUpdateAvailable)
	{
		StartDownload();
	}
	UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE check local=%s status=%s tag=%s url=%s"),
		*LocalVersion, Notice.bUpdateAvailable ? TEXT("update") : TEXT("current"), *Notice.Release.Tag, *Notice.Release.Url);
}

namespace
{
	const WS2Update::FPackage& PackageForPlatform(const WS2Update::FRelease& Release)
	{
#if PLATFORM_ANDROID
		return Release.Android;
#else
		return Release.Windows;
#endif
	}
}

void UWS2UpdateService::StartDownload()
{
	if (DownloadRequest || bVerifyingSavedPackage || !Notice.bUpdateAvailable)
	{
		return;
	}
	const WS2Update::FPackage& Package = PackageForPlatform(Notice.Release);
	if (!Package.IsValid() || (DownloadDigest == Package.Sha256 && !DownloadedPath.IsEmpty() &&
		IFileManager::Get().FileExists(*DownloadedPath)))
	{
		return;
	}
	bDownloadFailed = false;
	DownloadDigest = Package.Sha256;
	DownloadedPath.Reset();
	DownloadReceivedBytes = 0;
	DownloadTotalBytes = Package.Size;
	const FString Folder = FPaths::ProjectPersistentDownloadDir() / TEXT("Updates");
	const FString SavedPath = Folder / Package.Name;
	if (IFileManager::Get().FileSize(*SavedPath) == Package.Size)
	{
		bVerifyingSavedPackage = true;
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
				const WS2Update::FPackage& Current = PackageForPlatform(Self->Notice.Release);
				if (!Self->Notice.bUpdateAvailable || Current.Sha256 != Package.Sha256 || Current.Url != Package.Url)
				{
					Self->StartDownload();
				}
				else if (bVerified)
				{
					Self->DownloadedPath = SavedPath;
					UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE package result=reused"));
				}
				else
				{
					Self->BeginDownload(Package, Folder);
				}
			});
		});
		return;
	}
	BeginDownload(Package, Folder);
}

void UWS2UpdateService::BeginDownload(const WS2Update::FPackage& Package, const FString& Folder)
{
	IFileManager::Get().MakeDirectory(*Folder, true);
	const FString TemporaryName = Package.Name + TEXT(".") + FGuid::NewGuid().ToString(EGuidFormats::Digits) + TEXT(".part");
	DownloadStream = MakeShared<FWS2UpdateArchive>(Folder / TemporaryName, Package.Size);
	DownloadRequest = FHttpModule::Get().CreateRequest();
	DownloadRequest->SetURL(Package.Url);
	DownloadRequest->SetVerb(TEXT("GET"));
	DownloadRequest->SetActivityTimeout(45.f);
	DownloadRequest->SetTimeout(3600.f);
	DownloadRequest->SetHeader(TEXT("User-Agent"), TEXT("WiesbadenSurvivors2"));
	// Slate reads these fields on the game thread; the HTTP implementation may
	// otherwise choose its own delegate thread.
	DownloadRequest->SetDelegateThreadPolicy(EHttpRequestDelegateThreadPolicy::CompleteOnGameThread);
	DownloadRequest->OnRequestProgress64().BindWeakLambda(this, [this](FHttpRequestPtr Request, uint64, uint64 Received)
	{
		if (Request == DownloadRequest) DownloadReceivedBytes = Received;
	});
	DownloadRequest->OnProcessRequestComplete().BindUObject(this, &UWS2UpdateService::FinishDownload);
	if (!DownloadStream->IsReady() ||
		!DownloadRequest->SetResponseBodyReceiveStream(StaticCastSharedRef<FArchive>(DownloadStream.ToSharedRef())) ||
		!DownloadRequest->ProcessRequest())
	{
		DownloadRequest.Reset();
		DownloadStream.Reset();
		bDownloadFailed = true;
	}
}

void UWS2UpdateService::FinishDownload(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnected)
{
	const WS2Update::FPackage& Package = PackageForPlatform(Notice.Release);
	const bool bCurrent = Notice.bUpdateAvailable && DownloadDigest == Package.Sha256 &&
		Request->GetURL() == Package.Url;
	const FString Destination = FPaths::ProjectPersistentDownloadDir() / TEXT("Updates") / Package.Name;
	const bool bVerified = bCurrent && bConnected && Response && Response->GetResponseCode() == 200 &&
		DownloadStream && DownloadStream->Commit(Package.Sha256, Destination);
	DownloadStream.Reset();
	DownloadRequest.Reset();
	DownloadedPath = bVerified ? Destination : FString();
	bDownloadFailed = bCurrent && !bVerified;
	UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE package result=%s"), bVerified ? TEXT("verified") : TEXT("unavailable"));
	if (!bCurrent && Notice.bUpdateAvailable)
	{
		StartDownload();
	}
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
	if (!bDownloadPairedUpdates || !Notice.bUpdateAvailable)
	{
		return FText::GetEmpty();
	}
	if (bVerifyingSavedPackage || DownloadRequest.IsValid())
	{
		return NSLOCTEXT("WS2.Update", "ActionLoading", "WIRD GELADEN …");
	}
	if (bDownloadFailed || DownloadedPath.IsEmpty())
	{
		return NSLOCTEXT("WS2.Update", "ActionRetry", "ERNEUT VERSUCHEN");
	}
#if PLATFORM_ANDROID
	return NSLOCTEXT("WS2.Update", "ActionInstall", "UPDATE INSTALLIEREN");
#else
	return NSLOCTEXT("WS2.Update", "ActionOpen", "UPDATE ÖFFNEN");
#endif
}

bool UWS2UpdateService::IsDownloadActive() const
{
	return bDownloadPairedUpdates && Notice.bUpdateAvailable && (bVerifyingSavedPackage || DownloadRequest.IsValid());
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
	if (DownloadedPath.IsEmpty())
	{
		return FText::GetEmpty();
	}
#if PLATFORM_ANDROID
	return FText::FromString(FString::Printf(TEXT("Version %s geprüft. APK installieren."), *Tag));
#else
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
		StartDownload();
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

void UWS2UpdateService::Deinitialize()
{
	bStarted = false;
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
	const FString Digest = TEXT("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
	uint8 Bytes[] = {'a', 'b', 'c'};
	{
		FWS2UpdateArchive Archive(Temporary, UE_ARRAY_COUNT(Bytes));
		if (!TestTrue(TEXT("an archive can be staged"), Archive.IsReady()))
		{
			return false;
		}
		Archive.Serialize(Bytes, 1);
		Archive.Serialize(Bytes + 1, 2);
		TestTrue(TEXT("matched SHA-256 commits the file"), Archive.Commit(Digest, Verified));
		WS2Update::FPackage Cached;
		Cached.Size = UE_ARRAY_COUNT(Bytes);
		Cached.Sha256 = Digest;
		TestTrue(TEXT("a verified existing download can be reused"), VerifySavedPackage(Verified, Cached));
		FString Data;
		TestTrue(TEXT("commit preserves content and removes the partial path"),
			FFileHelper::LoadFileToString(Data, *Verified) && Data == TEXT("abc") && !IFileManager::Get().FileExists(*Temporary));
	}
	{
		FWS2UpdateArchive Archive(Temporary, UE_ARRAY_COUNT(Bytes));
		Archive.Serialize(Bytes, 2);
		TestFalse(TEXT("truncated response cannot replace the verified file"), Archive.Commit(Digest, Verified));
	}
	{
		FWS2UpdateArchive Archive(Temporary, UE_ARRAY_COUNT(Bytes));
		Bytes[0] = 'x';
		Archive.Serialize(Bytes, UE_ARRAY_COUNT(Bytes));
		TestFalse(TEXT("wrong digest cannot replace the verified file"), Archive.Commit(Digest, Verified));
	}
	FString Preserved;
	TestTrue(TEXT("invalid retries leave the verified download intact"),
		FFileHelper::LoadFileToString(Preserved, *Verified) && Preserved == TEXT("abc"));
	IFileManager::Get().Delete(*Verified, false, false, true);
	return true;
}
#endif
