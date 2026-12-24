#include "WS2RelayTransport.h"

#include "Common/UdpSocketBuilder.h"
#include "Engine/Engine.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

namespace
{
	ISocketSubsystem* RelaySocketSubsystem()
	{
		return ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	}

	TSharedPtr<FInternetAddr> MakeEndpoint(uint32 Ip, int32 Port)
	{
		ISocketSubsystem* SocketSubsystem = RelaySocketSubsystem();
		if (!SocketSubsystem)
		{
			return nullptr;
		}
		TSharedPtr<FInternetAddr> Addr = SocketSubsystem->CreateInternetAddr();
		Addr->SetIp(Ip);
		Addr->SetPort(Port);
		return Addr;
	}

	TSharedPtr<FInternetAddr> CloneEndpoint(const FInternetAddr& Source)
	{
		uint32 Ip = 0;
		Source.GetIp(Ip);
		return MakeEndpoint(Ip, Source.GetPort());
	}

	bool SameEndpoint(const FInternetAddr& Left, const FInternetAddr& Right)
	{
		uint32 LeftIp = 0, RightIp = 0;
		Left.GetIp(LeftIp);
		Right.GetIp(RightIp);
		return LeftIp == RightIp && Left.GetPort() == Right.GetPort();
	}

	TSharedPtr<FInternetAddr> ResolveRelay(const FString& Host, int32 Port, FString& OutError)
	{
		ISocketSubsystem* SocketSubsystem = RelaySocketSubsystem();
		if (!SocketSubsystem)
		{
			OutError = TEXT("Socket-Subsystem nicht verfügbar. LAN/Offline bleibt verfügbar.");
			return nullptr;
		}
		TSharedPtr<FInternetAddr> Addr = SocketSubsystem->CreateInternetAddr();
		if (Host.Equals(TEXT("localhost"), ESearchCase::IgnoreCase))
		{
			Addr->SetIp(0x7F000001u);
		}
		else
		{
			bool bValid = false;
			Addr->SetIp(*Host, bValid);
			if (!bValid)
			{
				// Numeric parsing failed: let the socket subsystem resolve a hostname.
				const ESocketErrors ResolveResult = SocketSubsystem->GetHostByName(TCHAR_TO_ANSI(*Host), *Addr);
				if (ResolveResult != SE_NO_ERROR)
				{
					OutError = TEXT("Relay-Adresse nicht auflösbar. Format: host:port. LAN/Offline bleibt verfügbar.");
					return nullptr;
				}
			}
		}
		Addr->SetPort(Port);
		return Addr;
	}

	FSocket* BindRelaySocket(const TCHAR* Name, const FIPv4Address& Address, int32 Port)
	{
		return FUdpSocketBuilder(Name)
			.AsNonBlocking()
			.BoundToAddress(Address)
			.BoundToPort(Port)
			.WithReceiveBufferSize(256 * 1024)
			.WithSendBufferSize(256 * 1024)
			.Build();
	}

	void DestroySocket(FSocket*& Socket)
	{
		if (!Socket)
		{
			return;
		}
		Socket->Close();
		if (ISocketSubsystem* SocketSubsystem = RelaySocketSubsystem())
		{
			SocketSubsystem->DestroySocket(Socket);
		}
		Socket = nullptr;
	}

	bool SendBytes(FSocket* Socket, const uint8* Data, int32 Length, const FInternetAddr& To)
	{
		if (!Socket || Length <= 0)
		{
			return false;
		}
		int32 Sent = 0;
		return Socket->SendTo(Data, Length, Sent, To) && Sent > 0;
	}

	FString ControlText(const uint8* Data, int32 Length)
	{
		if (Length <= 0 || Length >= 96)
		{
			return FString();
		}
		FString Text;
		Text.Reserve(Length);
		for (int32 i = 0; i < Length; ++i)
		{
			const uint8 Ch = Data[i];
			if (Ch < 32 || Ch > 126)
			{
				return FString();
			}
			Text.AppendChar(static_cast<TCHAR>(Ch));
		}
		return Text;
	}
}

bool FWS2RelayHostProxy::Start(const FString& RelayHost, int32 RelayPort, const FString& InCode, int32 InGamePort, int32 ProxyPort, FString& OutError)
{
	Stop();
	Code = WS2NetRelay::NormalizeCode(InCode);
	if (!WS2NetRelay::IsValidCode(Code))
	{
		OutError = TEXT("Ungültiger Relay-Code. LAN/Offline bleibt verfügbar.");
		bFailed = true;
		Error = OutError;
		return false;
	}
	if (InGamePort <= 0 || InGamePort > 65535 || ProxyPort < 0 || ProxyPort > 65535)
	{
		OutError = TEXT("Ungültiger Relay-Port. LAN/Offline bleibt verfügbar.");
		bFailed = true;
		Error = OutError;
		return false;
	}
	RelayAddr = ResolveRelay(RelayHost, RelayPort, OutError);
	if (!RelayAddr.IsValid())
	{
		bFailed = true;
		Error = OutError;
		return false;
	}
	MainSocket = BindRelaySocket(TEXT("WS2RelayHostProxy"), FIPv4Address(0, 0, 0, 0), ProxyPort);
	if (!MainSocket)
	{
		OutError = FString::Printf(TEXT("Relay-Proxy-Port %d ist belegt. LAN/Offline bleibt verfügbar."), ProxyPort);
		bFailed = true;
		Error = OutError;
		return false;
	}
	BoundPort = MainSocket->GetPortNo();
	GameAddr = MakeEndpoint(0x7F000001u, InGamePort);
	StartedAt = FPlatformTime::Seconds();
	NextRefresh = StartedAt;
	bRegistered = false;
	bRelayLost = false;
	bFailed = false;
	Error.Reset();
	SendRegister();
	return true;
}

void FWS2RelayHostProxy::SendRegister()
{
	if (!MainSocket || !RelayAddr.IsValid() || bFailed)
	{
		return;
	}
	const FString Message = WS2NetRelay::BuildRegisterMessage(Code);
	FTCHARToUTF8 Converter(*Message);
	SendBytes(MainSocket, reinterpret_cast<const uint8*>(Converter.Get()), Converter.Length(), *RelayAddr);
	NextRefresh = FPlatformTime::Seconds() + RefreshInterval;
}

void FWS2RelayHostProxy::Tick()
{
	if (!MainSocket || bFailed)
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	if (Now >= NextRefresh)
	{
		SendRegister();
	}

	ISocketSubsystem* SocketSubsystem = RelaySocketSubsystem();
	if (!SocketSubsystem)
	{
		return;
	}
	uint8 Buffer[16384];
	TSharedPtr<FInternetAddr> Sender = SocketSubsystem->CreateInternetAddr();
	for (;;)
	{
		int32 Read = 0;
		if (!MainSocket->RecvFrom(Buffer, sizeof(Buffer), Read, *Sender))
		{
			break;
		}
		if (Read <= 0)
		{
			continue;
		}
		if (SameEndpoint(*Sender, *RelayAddr))
		{
			const FString Text = ControlText(Buffer, Read);
			if (WS2NetRelay::LooksLikeControlReply(Text))
			{
				FString ReplyCode;
				const WS2NetRelay::EReplyKind Kind = WS2NetRelay::ParseReply(Text, ReplyCode);
				if (Kind == WS2NetRelay::EReplyKind::RegisterOk)
				{
					bRegistered = true;
					bRelayLost = false;
					LastAck = Now;
					Error.Reset();
				}
				else if (Kind == WS2NetRelay::EReplyKind::ErrorCode || Kind == WS2NetRelay::EReplyKind::ErrorUnknown
					|| Kind == WS2NetRelay::EReplyKind::ErrorHost || Kind == WS2NetRelay::EReplyKind::ErrorBusy
					|| Kind == WS2NetRelay::EReplyKind::ErrorMalformed)
				{
					bFailed = true;
					Error = WS2NetRelay::ReplyErrorText(Kind);
					return;
				}
				continue;
			}
		}
		// Guest packet from a relay upstream socket: forward to the game via a
		// dedicated local socket so game replies come back to this source.
		FPeer* Peer = Peers.FindByPredicate([&Sender](const FPeer& Entry)
		{
			return Entry.Target.IsValid() && SameEndpoint(*Entry.Target, *Sender);
		});
		if (!Peer)
		{
			FSocket* PeerSocket = CreatePeerSocket();
			if (!PeerSocket)
			{
				continue;
			}
			FPeer& Added = Peers.AddDefaulted_GetRef();
			Added.Socket = PeerSocket;
			Added.Target = CloneEndpoint(*Sender);
			Added.LastSeen = Now;
			Peer = &Added;
		}
		Peer->LastSeen = Now;
		if (GameAddr.IsValid())
		{
			SendBytes(Peer->Socket, Buffer, Read, *GameAddr);
		}
	}

	// Game replies go back through the relay to the matching guest endpoint.
	for (int32 Index = Peers.Num() - 1; Index >= 0; --Index)
	{
		FPeer& Peer = Peers[Index];
		if (!Peer.Socket)
		{
			Peers.RemoveAtSwap(Index);
			continue;
		}
		for (;;)
		{
			int32 Read = 0;
			if (!Peer.Socket->RecvFrom(Buffer, sizeof(Buffer), Read, *Sender))
			{
				break;
			}
			if (Read > 0 && Peer.Target.IsValid())
			{
				Peer.LastSeen = Now;
				SendBytes(MainSocket, Buffer, Read, *Peer.Target);
			}
		}
		if (Now - Peer.LastSeen > 120.0)
		{
			DestroySocket(Peer.Socket);
			Peers.RemoveAtSwap(Index);
		}
	}

	// Drain queued control replies before judging a timeout: a loading hitch
	// can delay Tick longer than RegisterTimeout while the reply is already waiting.
	if (!bRegistered && Now - StartedAt > RegisterTimeout)
	{
		bFailed = true;
		Error = TEXT("Relay antwortet nicht. Prüfe Internetverbindung oder eigenen Relay. LAN/Offline und eigener Relay bleiben verfügbar.");
		return;
	}
	if (bRegistered && Now - LastAck > LinkTimeout && !bRelayLost)
	{
		bRelayLost = true;
		Error = TEXT("Relay-Verbindung verloren – laufende Verbindungen bleiben lokal aktiv.");
	}
}

FSocket* FWS2RelayHostProxy::CreatePeerSocket()
{
	return BindRelaySocket(TEXT("WS2RelayHostPeer"), FIPv4Address(127, 0, 0, 1), 0);
}

void FWS2RelayHostProxy::CloseSocket(FSocket*& Socket)
{
	DestroySocket(Socket);
}

void FWS2RelayHostProxy::Stop()
{
	for (FPeer& Peer : Peers)
	{
		DestroySocket(Peer.Socket);
	}
	Peers.Reset();
	DestroySocket(MainSocket);
	RelayAddr.Reset();
	GameAddr.Reset();
}

bool FWS2RelayClientProxy::Start(const FString& RelayHost, int32 RelayPort, const FString& InCode, int32 LocalPort, FString& OutError)
{
	Stop();
	Code = WS2NetRelay::NormalizeCode(InCode);
	if (!WS2NetRelay::IsValidCode(Code))
	{
		OutError = TEXT("Ungültiger Relay-Code. LAN/Offline bleibt verfügbar.");
		State = EState::Failed;
		Error = OutError;
		return false;
	}
	if (LocalPort < 0 || LocalPort > 65535)
	{
		OutError = TEXT("Ungültiger lokaler Relay-Port. LAN/Offline bleibt verfügbar.");
		State = EState::Failed;
		Error = OutError;
		return false;
	}
	RelayAddr = ResolveRelay(RelayHost, RelayPort, OutError);
	if (!RelayAddr.IsValid())
	{
		State = EState::Failed;
		Error = OutError;
		return false;
	}
	NetSocket = BindRelaySocket(TEXT("WS2RelayClient"), FIPv4Address(0, 0, 0, 0), 0);
	if (!NetSocket)
	{
		OutError = TEXT("Relay-Client konnte keinen UDP-Socket öffnen. LAN/Offline bleibt verfügbar.");
		State = EState::Failed;
		Error = OutError;
		return false;
	}
	LocalSocket = BindRelaySocket(TEXT("WS2RelayClientLocal"), FIPv4Address(127, 0, 0, 1), LocalPort);
	if (!LocalSocket)
	{
		DestroySocket(NetSocket);
		OutError = FString::Printf(TEXT("Lokaler Relay-Port %d ist belegt. LAN/Offline bleibt verfügbar."), LocalPort);
		State = EState::Failed;
		Error = OutError;
		return false;
	}
	BoundPort = LocalSocket->GetPortNo();
	StartedAt = FPlatformTime::Seconds();
	NextJoin = StartedAt;
	GameAddr.Reset();
	bHaveGameAddr = false;
	State = EState::Joining;
	Error.Reset();
	SendJoin();
	return true;
}

void FWS2RelayClientProxy::SendJoin()
{
	if (!NetSocket || !RelayAddr.IsValid() || State == EState::Failed)
	{
		return;
	}
	const FString Message = WS2NetRelay::BuildJoinMessage(Code);
	FTCHARToUTF8 Converter(*Message);
	SendBytes(NetSocket, reinterpret_cast<const uint8*>(Converter.Get()), Converter.Length(), *RelayAddr);
	NextJoin = FPlatformTime::Seconds()
		+ (State == EState::Joining ? 1.0 : RefreshInterval);
}

void FWS2RelayClientProxy::HandleRelayData(const uint8* Data, int32 Length)
{
	const FString Text = ControlText(Data, Length);
	if (WS2NetRelay::LooksLikeControlReply(Text))
	{
		FString ReplyCode;
		const WS2NetRelay::EReplyKind Kind = WS2NetRelay::ParseReply(Text, ReplyCode);
		if (Kind == WS2NetRelay::EReplyKind::JoinOk)
		{
			State = EState::Connected;
			LastAck = FPlatformTime::Seconds();
			Error.Reset();
		}
		else if (Kind == WS2NetRelay::EReplyKind::ErrorCode || Kind == WS2NetRelay::EReplyKind::ErrorUnknown
			|| Kind == WS2NetRelay::EReplyKind::ErrorHost || Kind == WS2NetRelay::EReplyKind::ErrorBusy
			|| Kind == WS2NetRelay::EReplyKind::ErrorMalformed)
		{
			if (State == EState::Joining)
			{
				State = EState::Failed;
			}
			Error = WS2NetRelay::ReplyErrorText(Kind);
		}
		return;
	}
	if (State == EState::Connected && bHaveGameAddr && GameAddr.IsValid() && LocalSocket)
	{
		SendBytes(LocalSocket, Data, Length, *GameAddr);
	}
}

void FWS2RelayClientProxy::Tick()
{
	if (!NetSocket || !LocalSocket || State == EState::Failed)
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	if (Now >= NextJoin)
	{
		SendJoin();
	}

	ISocketSubsystem* SocketSubsystem = RelaySocketSubsystem();
	if (!SocketSubsystem)
	{
		return;
	}
	uint8 Buffer[16384];
	TSharedPtr<FInternetAddr> Sender = SocketSubsystem->CreateInternetAddr();
	for (;;)
	{
		int32 Read = 0;
		if (!NetSocket->RecvFrom(Buffer, sizeof(Buffer), Read, *Sender))
		{
			break;
		}
		if (Read > 0 && SameEndpoint(*Sender, *RelayAddr))
		{
			HandleRelayData(Buffer, Read);
			if (State == EState::Connected)
			{
				LastAck = Now;
			}
		}
	}
	for (;;)
	{
		int32 Read = 0;
		if (!LocalSocket->RecvFrom(Buffer, sizeof(Buffer), Read, *Sender))
		{
			break;
		}
		if (Read <= 0)
		{
			continue;
		}
		GameAddr = CloneEndpoint(*Sender);
		bHaveGameAddr = GameAddr.IsValid();
		if (State == EState::Connected || State == EState::Lost)
		{
			SendBytes(NetSocket, Buffer, Read, *RelayAddr);
		}
	}
	// Check timeouts only after draining replies so a loading hitch does not
	// discard a WS2JOIN-OK that already arrived.
	if (State == EState::Joining && Now - StartedAt > JoinTimeout)
	{
		State = EState::Failed;
		Error = TEXT("Relay antwortet nicht. Prüfe Internetverbindung oder eigenen Relay. LAN/Offline und eigener Relay bleiben verfügbar.");
		return;
	}
	if (State == EState::Connected && Now - LastAck > LinkTimeout)
	{
		State = EState::Lost;
		Error = TEXT("Relay-Verbindung verloren. Neuer Versuch läuft; LAN/Offline oder eigener Relay bleibt verfügbar.");
	}
}

void FWS2RelayClientProxy::CloseSocket(FSocket*& Socket)
{
	DestroySocket(Socket);
}

void FWS2RelayClientProxy::Stop()
{
	DestroySocket(NetSocket);
	DestroySocket(LocalSocket);
	RelayAddr.Reset();
	GameAddr.Reset();
	bHaveGameAddr = false;
}
