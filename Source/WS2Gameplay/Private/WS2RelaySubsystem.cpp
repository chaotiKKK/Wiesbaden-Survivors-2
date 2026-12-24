#include "WS2RelaySubsystem.h"

#include "WS2NetRelay.h"

void UWS2RelaySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Proxy sockets must keep draining while no PlayerController exists: during
	// client map travel after Welcome the pending NMT_Join waits in the local
	// proxy socket until the server spawns the controller, so a controller-driven
	// tick would deadlock the join until the connection timeout.
	CoreTickHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UWS2RelaySubsystem::TickCore), 0.0f);
}

void UWS2RelaySubsystem::Deinitialize()
{
	if (CoreTickHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(CoreTickHandle);
		CoreTickHandle.Reset();
	}
	StopHost();
	StopJoin();
	Super::Deinitialize();
}

bool UWS2RelaySubsystem::TickCore(float DeltaTime)
{
	Tick(DeltaTime);
	return true;
}

bool UWS2RelaySubsystem::StartHost(const FString& RelayServer, const FString& PublicRelayServer, const FString& Code, int32 ProxyPort, int32 GamePort, FString& OutError, bool bInStandardRelay)
{
	StopHost();
	FString Host;
	int32 Port = 0;
	if (!WS2NetRelay::ParseRelayEndpoint(RelayServer, Host, Port))
	{
		OutError = TEXT("Relay-Server fehlt oder ist ungültig (Format host:port). Standard-Relay (Felder leeren), eigener Relay oder LAN/Offline bleibt verfügbar.");
		return false;
	}
	FString PublicHost;
	int32 PublicPort = 0;
	if (!WS2NetRelay::ResolveAdvertisedRelayEndpoint(RelayServer, PublicRelayServer, PublicHost, PublicPort))
	{
		OutError = TEXT("Öffentliche Relay-Adresse ist ungültig (Format host:port oder udp://host:port, z.B. 203.0.113.5:26950). LAN/Offline bleibt verfügbar.");
		return false;
	}
	TUniquePtr<FWS2RelayHostProxy> NewProxy = MakeUnique<FWS2RelayHostProxy>();
	if (!NewProxy->Start(Host, Port, Code, GamePort, ProxyPort, OutError))
	{
		return false;
	}
	HostProxy = MoveTemp(NewProxy);
	bHostStandard = bInStandardRelay;
	LastRelayServer = WS2NetRelay::FormatRelayEndpoint(Host, Port);
	LastPublicRelayServer = WS2NetRelay::FormatRelayEndpoint(PublicHost, PublicPort);
	Notice.Reset();
	LastHostLinkLogged.Reset();
	return true;
}

bool UWS2RelaySubsystem::StartJoin(const FString& RelayServer, const FString& Code, int32 FirstLocalPort, FString& OutError, bool bInStandardRelay)
{
	StopJoin();
	FString Host;
	int32 Port = 0;
	if (!WS2NetRelay::ParseRelayEndpoint(RelayServer, Host, Port))
	{
		OutError = TEXT("Relay-Server fehlt oder ist ungültig (Format host:port). Standard-Relay (Felder leeren), eigener Relay oder LAN/Offline bleibt verfügbar.");
		return false;
	}
	for (int32 Offset = 0; Offset <= 8; ++Offset)
	{
		const int32 CandidatePort = FirstLocalPort > 0 ? FirstLocalPort + Offset : 0;
		if (FirstLocalPort > 0 && CandidatePort > 65535)
		{
			break;
		}
		TUniquePtr<FWS2RelayClientProxy> NewProxy = MakeUnique<FWS2RelayClientProxy>();
		FString LocalError;
		if (NewProxy->Start(Host, Port, Code, CandidatePort, LocalError))
		{
			JoinProxy = MoveTemp(NewProxy);
			bJoinStandard = bInStandardRelay;
			LastRelayServer = WS2NetRelay::FormatRelayEndpoint(Host, Port);
			LastPublicRelayServer.Reset();
			Notice.Reset();
			return true;
		}
		if (FirstLocalPort == 0)
		{
			OutError = LocalError;
			return false;
		}
		if (Offset == 8)
		{
			OutError = LocalError;
		}
	}
	if (OutError.IsEmpty())
	{
		OutError = TEXT("Kein freier lokaler Relay-Port. LAN/Offline bleibt verfügbar.");
	}
	return false;
}

void UWS2RelaySubsystem::StopHost()
{
	if (HostProxy.IsValid())
	{
		// Closing the proxy ends only the relay path; the game keeps running.
		HostProxy->Stop();
		HostProxy.Reset();
	}
	LastHostLinkLogged.Reset();
	bHostStandard = false;
}

void UWS2RelaySubsystem::StopJoin()
{
	if (JoinProxy.IsValid())
	{
		JoinProxy->Stop();
		JoinProxy.Reset();
	}
	bJoinStandard = false;
}

void UWS2RelaySubsystem::Tick(float DeltaSeconds)
{
	if (HostProxy.IsValid())
	{
		const bool bWasLost = HostProxy->IsRelayLost();
		HostProxy->Tick();
		if (HostProxy->HasFailed())
		{
			Notice = FString::Printf(TEXT("Relay: %s"), *HostProxy->GetError());
		}
		else if (HostProxy->IsRelayLost() && !bWasLost)
		{
			Notice = HostProxy->GetError();
		}
		else if (HostProxy->IsRegistered() && !HostProxy->IsRelayLost() && HostProxy->GetCode() != LastHostLinkLogged)
		{
			LastHostLinkLogged = HostProxy->GetCode();
		}
	}
	if (JoinProxy.IsValid())
	{
		const bool bWasLost = JoinProxy->IsLinkLost();
		JoinProxy->Tick();
		if (JoinProxy->HasFailed())
		{
			Notice = FString::Printf(TEXT("Relay: %s"), *JoinProxy->GetError());
		}
		else if (JoinProxy->IsLinkLost() && !bWasLost)
		{
			Notice = JoinProxy->GetError();
		}
		else if (JoinProxy->IsConnected() && bWasLost)
		{
			Notice = TEXT("Relay-Verbindung wiederhergestellt.");
		}
	}
}

FString UWS2RelaySubsystem::GetHostLink() const
{
	if (!HostProxy.IsValid() || !HostProxy->IsRegistered())
	{
		return FString();
	}
	FString Host;
	int32 Port = 0;
	if (!WS2NetRelay::ResolveAdvertisedRelayEndpoint(LastRelayServer, LastPublicRelayServer, Host, Port))
	{
		return FString();
	}
	return WS2NetRelay::BuildInviteLink(Host, Port, HostProxy->GetCode());
}

FString UWS2RelaySubsystem::GetStatusText(bool bConfigured, const FString& RelayServer, const FString& PublicRelayServer, bool bStandard) const
{
	FString State;
	FString DisplayServer = WS2NetRelay::CanonicalRelayEndpoint(RelayServer);
	const FString CanonicalPublic = WS2NetRelay::CanonicalRelayEndpoint(PublicRelayServer);
	if (!CanonicalPublic.IsEmpty() || !PublicRelayServer.TrimStartAndEnd().IsEmpty())
	{
		DisplayServer = WS2NetRelay::CanonicalRelayEndpoint(PublicRelayServer);
	}
	const bool bHostIsStandard = HostProxy.IsValid() && bHostStandard;
	const bool bJoinIsStandard = JoinProxy.IsValid() && bJoinStandard;
	const bool bStandardMode = bHostIsStandard || bJoinIsStandard || (!HostProxy.IsValid() && !JoinProxy.IsValid() && bStandard);
	const FString RelayLabel = bStandardMode ? TEXT("Standard-Relay") : TEXT("Relay");
	FString AdvertisedHost;
	int32 AdvertisedPort = 0;
	const bool bLoopbackLink = HostProxy.IsValid() && HostProxy->IsRegistered()
		&& WS2NetRelay::ResolveAdvertisedRelayEndpoint(LastRelayServer, LastPublicRelayServer, AdvertisedHost, AdvertisedPort)
		&& WS2NetRelay::IsLoopbackRelayHost(AdvertisedHost);
	if (HostProxy.IsValid())
	{
		DisplayServer = WS2NetRelay::CanonicalRelayEndpoint(LastPublicRelayServer);
		const FString LocalServer = WS2NetRelay::CanonicalRelayEndpoint(LastRelayServer);
		if (HostProxy->HasFailed())
		{
			State = HostProxy->GetError();
		}
		else if (HostProxy->IsRelayLost())
		{
			State = FString::Printf(TEXT("Host über %s verbunden (lokal: %s) · Relay getrennt, laufende Verbindungen bleiben"),
				*RelayLabel, *LocalServer);
		}
		else if (HostProxy->IsRegistered())
		{
			const FString LocalNote = LocalServer != DisplayServer
				? FString::Printf(TEXT(" (lokal verbunden: %s)"), *LocalServer) : FString();
			const FString Label = bHostIsStandard ? FString::Printf(TEXT(" über %s"), *RelayLabel) : FString();
			State = FString::Printf(TEXT("Host bereit%s%s · Code %s · Link %s"), *Label, *LocalNote,
				*HostProxy->GetCode(), *GetHostLink());
			if (bLoopbackLink && !bHostIsStandard)
			{
				State += TEXT(" · Link zeigt auf lokale Adresse: RELAY ÖFFENTLICH setzen");
			}
		}
		else
		{
			const FString LocalNote = LocalServer != DisplayServer
				? FString::Printf(TEXT(" (Verbindung: %s)"), *LocalServer) : FString();
			State = FString::Printf(TEXT("Host wird über %s registriert%s … (lokal/LAN bleibt verfügbar)"),
				*RelayLabel, *LocalNote);
		}
	}
	else if (JoinProxy.IsValid())
	{
		DisplayServer = WS2NetRelay::CanonicalRelayEndpoint(LastRelayServer);
		if (JoinProxy->HasFailed())
		{
			State = JoinProxy->GetError();
		}
		else if (JoinProxy->IsLinkLost())
		{
			State = JoinProxy->GetError();
		}
		else if (JoinProxy->IsConnected())
		{
			State = bJoinIsStandard
				? FString::Printf(TEXT("Gast verbunden über %s · Code %s · Lokalport %d (Fallback: IP/LAN)"),
					*RelayLabel, *JoinProxy->GetCode(), JoinProxy->GetLocalPort())
				: FString::Printf(TEXT("Gast verbunden · Code %s · Lokalport %d (Fallback: IP/LAN)"),
					*JoinProxy->GetCode(), JoinProxy->GetLocalPort());
		}
		else
		{
			State = FString::Printf(TEXT("Verbinde über %s mit Code %s …"), *RelayLabel, *JoinProxy->GetCode());
		}
	}
	else if (!Notice.IsEmpty())
	{
		State = Notice;
	}
	else if (bStandard)
	{
		State = TEXT("Standard-Relay voreingestellt · LAN/eigener Relay als Rückfall");
	}
	else if (bConfigured && !DisplayServer.IsEmpty() && DisplayServer != WS2NetRelay::CanonicalRelayEndpoint(RelayServer))
	{
		State = FString::Printf(TEXT("Host verbindet über %s · lokal/LAN aktiv"), *WS2NetRelay::CanonicalRelayEndpoint(RelayServer));
	}
	if (bStandardMode && bConfigured)
	{
		return WS2NetRelay::FormatStandardStatusLine(DisplayServer, State);
	}
	return WS2NetRelay::FormatStatusLine(bConfigured ? DisplayServer : FString(), State);
}
