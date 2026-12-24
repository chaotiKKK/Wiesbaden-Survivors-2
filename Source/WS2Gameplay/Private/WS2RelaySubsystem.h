#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WS2RelayTransport.h"
#include "WS2RelaySubsystem.generated.h"

/**
 * Keeps the internet relay proxies alive across level travel (host proxy) and
 * while a guest connects through the relay (client proxy). All state is local;
 * nothing here is replicated or saved.
 */
UCLASS()
class UWS2RelaySubsystem final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/**
	 * Starts a host proxy and registers the code with the relay. RelayServer is
	 * the endpoint this process connects to (e.g. a local tunnel upstream);
	 * PublicRelayServer is the externally reachable address shown in status and
	 * invite links. Empty PublicRelayServer falls back to RelayServer.
	 */
	bool StartHost(const FString& RelayServer, const FString& PublicRelayServer, const FString& Code, int32 ProxyPort, int32 GamePort, FString& OutError, bool bInStandardRelay = false);
	/** Starts a guest proxy with the first free loopback port in [FirstLocalPort, FirstLocalPort+8]. */
	bool StartJoin(const FString& RelayServer, const FString& Code, int32 FirstLocalPort, FString& OutError, bool bInStandardRelay = false);
	void Tick(float DeltaSeconds);
	void StopHost();
	void StopJoin();

	bool IsHostActive() const { return HostProxy.IsValid(); }
	bool IsHostRegistered() const { return HostProxy.IsValid() && HostProxy->IsRegistered(); }
	bool HasHostFailed() const { return HostProxy.IsValid() && HostProxy->HasFailed(); }
	bool IsHostRelayLost() const { return HostProxy.IsValid() && HostProxy->IsRelayLost(); }
	FString GetHostError() const { return HostProxy.IsValid() ? HostProxy->GetError() : FString(); }
	FString GetHostCode() const { return HostProxy.IsValid() ? HostProxy->GetCode() : FString(); }
	int32 GetHostProxyPort() const { return HostProxy.IsValid() ? HostProxy->GetProxyPort() : 0; }
	FString GetHostLink() const;

	bool IsJoinActive() const { return JoinProxy.IsValid(); }
	bool IsJoinConnected() const { return JoinProxy.IsValid() && JoinProxy->IsConnected(); }
	bool HasJoinFailed() const { return JoinProxy.IsValid() && JoinProxy->HasFailed(); }
	bool IsJoinLinkLost() const { return JoinProxy.IsValid() && JoinProxy->IsLinkLost(); }
	FString GetJoinError() const { return JoinProxy.IsValid() ? JoinProxy->GetError() : FString(); }
	int32 GetJoinLocalPort() const { return JoinProxy.IsValid() ? JoinProxy->GetLocalPort() : 0; }
	FString GetJoinCode() const { return JoinProxy.IsValid() ? JoinProxy->GetCode() : FString(); }
	bool IsHostStandard() const { return bHostStandard; }
	bool IsJoinStandard() const { return bJoinStandard; }

	/** Short status line for the lobby/options; reflects active state or fallback. */
	FString GetStatusText(bool bConfigured, const FString& RelayServer, const FString& PublicRelayServer = FString(), bool bStandard = false) const;
	/** Notice to surface once (connection lost, relay errors); empty when nothing new. */
	const FString& GetNotice() const { return Notice; }
	void ClearNotice() { Notice.Reset(); }

	/** Normalized endpoint this process connects to. */
	const FString& GetLastRelayServer() const { return LastRelayServer; }
	/** Normalized endpoint advertised to guests (public if configured, else connection endpoint). */
	const FString& GetLastPublicRelayServer() const { return LastPublicRelayServer; }

private:
	bool TickCore(float DeltaTime);
	FTSTicker::FDelegateHandle CoreTickHandle;
	TUniquePtr<FWS2RelayHostProxy> HostProxy;
	TUniquePtr<FWS2RelayClientProxy> JoinProxy;
	FString LastRelayServer;
	FString LastPublicRelayServer;
	FString Notice;
	FString LastHostLinkLogged;
	bool bHostStandard = false;
	bool bJoinStandard = false;
};
