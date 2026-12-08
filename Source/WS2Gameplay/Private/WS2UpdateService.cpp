#include "WS2UpdateService.h"

#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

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

void UWS2UpdateService::CheckNow()
{
	if (bInFlight)
	{
		return;
	}
	if (DisabledByCommandLine())
	{
		// The exec handler must not bypass the documented opt-out.
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE check skipped reason=ws2noupdate"));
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

	TArray<WS2Update::FRelease> Releases;
	FString Error;
	if (!WS2Update::ParseReleases(Response->GetContentAsString(), Releases, Error))
	{
		UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE check rejected reason=%s"), *Error);
		return;
	}

	// A valid answer is authoritative: a feed that is empty or no longer newer
	// must not keep the banner alive after a manual re-check.
	WS2Update::ApplyCheckResult(Releases, LocalVersion, Notice);
	UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE check local=%s status=%s tag=%s url=%s"),
		*LocalVersion, Notice.bUpdateAvailable ? TEXT("update") : TEXT("current"), *Notice.Release.Tag, *Notice.Release.Url);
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
	if (HttpRequest.IsValid())
	{
		HttpRequest->CancelRequest();
		HttpRequest.Reset();
	}
	Super::Deinitialize();
}
