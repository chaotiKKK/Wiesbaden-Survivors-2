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

bool UWS2RelaySubsystem::StartHost(const FString& RelayServer, const FString& Code, int32 ProxyPort, int32 GamePort, FString& OutError)
{
	StopHost();
	FString Host;
	int32 Port = 0;
	if (!WS2NetRelay::ParseRelayEndpoint(RelayServer, Host, Port))
	{
		OutError = TEXT("Relay-Server fehlt oder ist ungültig (Format host:port). LAN/Offline bleibt verfügbar.");
		return false;
	}
	TUniquePtr<FWS2RelayHostProxy> NewProxy = MakeUnique<FWS2RelayHostProxy>();
	if (!NewProxy->Start(Host, Port, Code, GamePort, ProxyPort, OutError))
	{
		return false;
	}
	HostProxy = MoveTemp(NewProxy);
	LastRelayServer = RelayServer.TrimStartAndEnd();
	Notice.Reset();
	LastHostLinkLogged.Reset();
	return true;
}

bool UWS2RelaySubsystem::StartJoin(const FString& RelayServer, const FString& Code, int32 FirstLocalPort, FString& OutError)
{
	StopJoin();
	FString Host;
	int32 Port = 0;
	if (!WS2NetRelay::ParseRelayEndpoint(RelayServer, Host, Port))
	{
		OutError = TEXT("Relay-Server fehlt oder ist ungültig (Format host:port). LAN/Offline bleibt verfügbar.");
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
			LastRelayServer = RelayServer.TrimStartAndEnd();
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
}

void UWS2RelaySubsystem::StopJoin()
{
	if (JoinProxy.IsValid())
	{
		JoinProxy->Stop();
		JoinProxy.Reset();
	}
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
	if (!WS2NetRelay::ParseRelayEndpoint(LastRelayServer, Host, Port))
	{
		return FString();
	}
	return WS2NetRelay::BuildInviteLink(Host, Port, HostProxy->GetCode());
}

FString UWS2RelaySubsystem::GetStatusText(bool bConfigured, const FString& RelayServer) const
{
	FString State;
	if (HostProxy.IsValid())
	{
		if (HostProxy->HasFailed())
		{
			State = HostProxy->GetError();
		}
		else if (HostProxy->IsRelayLost())
		{
			State = TEXT("Host verbunden (lokal) · Relay getrennt, laufende Verbindungen bleiben");
		}
		else if (HostProxy->IsRegistered())
		{
			State = FString::Printf(TEXT("Host bereit · Code %s · Link %s"),
				*HostProxy->GetCode(), *GetHostLink());
		}
		else
		{
			State = TEXT("Host wird registriert … (lokal/LAN bleibt verfügbar)");
		}
	}
	else if (JoinProxy.IsValid())
	{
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
			State = FString::Printf(TEXT("Gast verbunden · Code %s · Lokalport %d (Fallback: IP/LAN)"),
				*JoinProxy->GetCode(), JoinProxy->GetLocalPort());
		}
		else
		{
			State = FString::Printf(TEXT("Verbinde über Relay mit Code %s …"), *JoinProxy->GetCode());
		}
	}
	else if (!Notice.IsEmpty())
	{
		State = Notice;
	}
	return WS2NetRelay::FormatStatusLine(bConfigured ? RelayServer.TrimStartAndEnd() : FString(), State);
}
