#pragma once

#include "CoreMinimal.h"
#include "WS2NetRelay.h"

class FSocket;
class FInternetAddr;

/**
 * In-process UDP relay transport for internet co-op.
 *
 * Host: binds a public proxy socket, registers the invite code with the relay
 * and forwards guest packets to the local game port through one local socket
 * per guest (so the game sees one source endpoint per guest).
 *
 * Guest: binds a local loopback socket for the game client and forwards its
 * packets through the relay to the host.
 *
 * Both proxies are tick-driven (non-blocking) and use the protocol of
 * Tools/ws2_relay.py: "WS2REG <CODE>", "WS2JOIN <CODE>", "WS2REG-OK",
 * "WS2JOIN-OK", "WS2ERR <reason>".
 */

class FWS2RelayHostProxy
{
public:
	~FWS2RelayHostProxy() { Stop(); }

	bool Start(const FString& RelayHost, int32 RelayPort, const FString& InCode, int32 InGamePort, int32 ProxyPort, FString& OutError);
	void Tick();
	void Stop();

	bool IsRegistered() const { return bRegistered; }
	bool IsRelayLost() const { return bRelayLost; }
	bool HasFailed() const { return bFailed; }
	const FString& GetError() const { return Error; }
	const FString& GetCode() const { return Code; }
	int32 GetProxyPort() const { return BoundPort; }

	/** Tunables; shorter values keep the automated loopback test fast. */
	double RegisterTimeout = 4.0;
	double RefreshInterval = 4.0;
	double LinkTimeout = 12.0;

private:
	struct FPeer
	{
		FSocket* Socket = nullptr;
		TSharedPtr<FInternetAddr> Target;
		double LastSeen = 0.0;
	};

	void SendRegister();
	void CloseSocket(FSocket*& Socket);
	FSocket* CreatePeerSocket();

	FSocket* MainSocket = nullptr;
	TSharedPtr<FInternetAddr> RelayAddr;
	TSharedPtr<FInternetAddr> GameAddr;
	TArray<FPeer> Peers;
	FString Code;
	int32 BoundPort = 0;
	double StartedAt = 0.0;
	double LastAck = 0.0;
	double NextRefresh = 0.0;
	bool bRegistered = false;
	bool bRelayLost = false;
	bool bFailed = false;
	FString Error;
};

class FWS2RelayClientProxy
{
public:
	enum class EState : uint8
	{
		Joining,
		Connected,
		Failed,
		Lost
	};

	~FWS2RelayClientProxy() { Stop(); }

	bool Start(const FString& RelayHost, int32 RelayPort, const FString& InCode, int32 LocalPort, FString& OutError);
	void Tick();
	void Stop();

	EState GetState() const { return State; }
	bool IsConnected() const { return State == EState::Connected; }
	bool HasFailed() const { return State == EState::Failed; }
	bool IsLinkLost() const { return State == EState::Lost; }
	const FString& GetError() const { return Error; }
	const FString& GetCode() const { return Code; }
	int32 GetLocalPort() const { return BoundPort; }

	double JoinTimeout = 5.0;
	double RefreshInterval = 4.0;
	double LinkTimeout = 12.0;

private:
	void SendJoin();
	void CloseSocket(FSocket*& Socket);
	void HandleRelayData(const uint8* Data, int32 Length);

	FSocket* NetSocket = nullptr;
	FSocket* LocalSocket = nullptr;
	TSharedPtr<FInternetAddr> RelayAddr;
	TSharedPtr<FInternetAddr> GameAddr;
	bool bHaveGameAddr = false;
	FString Code;
	int32 BoundPort = 0;
	double StartedAt = 0.0;
	double LastAck = 0.0;
	double NextJoin = 0.0;
	EState State = EState::Joining;
	FString Error;
};
