#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2RelayTransport.h"
#include "WS2NetRelay.h"
#include "Common/UdpSocketBuilder.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

namespace
{
	struct FRelayTestEndpoint
	{
		uint32 Ip = 0;
		int32 Port = 0;
	};

	uint64 EndpointKey(uint32 Ip, int32 Port)
	{
		return (static_cast<uint64>(Ip) << 32) | static_cast<uint32>(Port);
	}

	FRelayTestEndpoint MakeEndpointFrom(const FInternetAddr& Addr)
	{
		FRelayTestEndpoint Out;
		Addr.GetIp(Out.Ip);
		Out.Port = Addr.GetPort();
		return Out;
	}

	TSharedPtr<FInternetAddr> MakeInternetAddr(uint32 Ip, int32 Port)
	{
		ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
		if (!SocketSubsystem)
		{
			return nullptr;
		}
		TSharedPtr<FInternetAddr> Addr = SocketSubsystem->CreateInternetAddr();
		Addr->SetIp(Ip);
		Addr->SetPort(Port);
		return Addr;
	}

	FSocket* MakeTestSocket(const TCHAR* Name, const FIPv4Address& Address)
	{
		return FUdpSocketBuilder(Name).AsNonBlocking().BoundToAddress(Address).BoundToPort(0)
			.WithReceiveBufferSize(128 * 1024).WithSendBufferSize(128 * 1024).Build();
	}

	void CloseTestSocket(FSocket*& Socket)
	{
		if (!Socket)
		{
			return;
		}
		Socket->Close();
		if (ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
		{
			SocketSubsystem->DestroySocket(Socket);
		}
		Socket = nullptr;
	}

	bool SendText(FSocket* Socket, const FString& Text, uint32 Ip, int32 Port)
	{
		TSharedPtr<FInternetAddr> To = MakeInternetAddr(Ip, Port);
		if (!Socket || !To.IsValid())
		{
			return false;
		}
		FTCHARToUTF8 Converter(*Text);
		int32 Sent = 0;
		return Socket->SendTo(reinterpret_cast<const uint8*>(Converter.Get()), Converter.Length(), Sent, *To) && Sent > 0;
	}

	FString TestControlText(const uint8* Data, int32 Length)
	{
		if (Length <= 0 || Length >= 96)
		{
			return FString();
		}
		FString Text;
		for (int32 i = 0; i < Length; ++i)
		{
			if (Data[i] < 32 || Data[i] > 126)
			{
				return FString();
			}
			Text.AppendChar(static_cast<TCHAR>(Data[i]));
		}
		return Text;
	}

	/** Minimal in-process relay with the same protocol as Tools/ws2_relay.py. */
	class FRelayTestServer
	{
	public:
		~FRelayTestServer() { Stop(); }

		bool Start()
		{
			Socket = MakeTestSocket(TEXT("WS2RelayTestServer"), FIPv4Address(127, 0, 0, 1));
			if (!Socket)
			{
				return false;
			}
			Port = Socket->GetPortNo();
			return Port > 0;
		}

		void Stop()
		{
			for (TPair<uint64, FGuest>& Entry : Guests)
			{
				CloseTestSocket(Entry.Value.Upstream);
			}
			Guests.Reset();
			CloseTestSocket(Socket);
		}

		void Tick()
		{
			if (!Socket)
			{
				return;
			}
			ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
			if (!SocketSubsystem)
			{
				return;
			}
			uint8 Buffer[16384];
			TSharedPtr<FInternetAddr> Sender = SocketSubsystem->CreateInternetAddr();
			for (;;)
			{
				int32 Read = 0;
				if (!Socket->RecvFrom(Buffer, sizeof(Buffer), Read, *Sender))
				{
					break;
				}
				if (Read <= 0)
				{
					continue;
				}
				const FRelayTestEndpoint From = MakeEndpointFrom(*Sender);
				const uint64 FromKey = EndpointKey(From.Ip, From.Port);
				const FString Text = TestControlText(Buffer, Read);
				TArray<FString> Parts;
				Text.ParseIntoArrayWS(Parts);
				if (Parts.Num() == 2 && Parts[0] == TEXT("WS2REG"))
				{
					const FString Code = WS2NetRelay::NormalizeCode(Parts[1]);
					if (WS2NetRelay::IsValidCode(Code))
					{
						Hosts.Add(Code, From);
						SendText(Socket, FString::Printf(TEXT("WS2REG-OK %s"), *Code), From.Ip, From.Port);
					}
					else
					{
						SendText(Socket, TEXT("WS2ERR code"), From.Ip, From.Port);
					}
					continue;
				}
				if (Parts.Num() == 2 && Parts[0] == TEXT("WS2JOIN"))
				{
					const FString Code = WS2NetRelay::NormalizeCode(Parts[1]);
					const FRelayTestEndpoint* Host = Hosts.Find(Code);
					if (!Host || !WS2NetRelay::IsValidCode(Code))
					{
						SendText(Socket, TEXT("WS2ERR unknown"), From.Ip, From.Port);
						continue;
					}
					if (!Guests.Contains(FromKey))
					{
						FSocket* Upstream = MakeTestSocket(TEXT("WS2RelayTestUpstream"), FIPv4Address(127, 0, 0, 1));
						if (!Upstream)
						{
							SendText(Socket, TEXT("WS2ERR host"), From.Ip, From.Port);
							continue;
						}
						FGuest& Guest = Guests.Add(FromKey);
						Guest.Upstream = Upstream;
						Guest.Host = *Host;
						UpstreamOwner.Add(Upstream, FromKey);
					}
					else
					{
						Guests.FindChecked(FromKey).Host = *Host;
					}
					SendText(Socket, FString::Printf(TEXT("WS2JOIN-OK %s"), *Code), From.Ip, From.Port);
					continue;
				}
				FGuest* Guest = Guests.Find(FromKey);
				if (Guest && Guest->Upstream)
				{
					TSharedPtr<FInternetAddr> HostAddr = MakeInternetAddr(Guest->Host.Ip, Guest->Host.Port);
					int32 Sent = 0;
					if (HostAddr.IsValid())
					{
						Guest->Upstream->SendTo(Buffer, Read, Sent, *HostAddr);
					}
				}
			}
			// Host replies arrive on the per-guest upstream sockets.
			for (TPair<FSocket*, uint64>& Entry : UpstreamOwner)
			{
				FGuest* Guest = Guests.Find(Entry.Value);
				if (!Guest || !Entry.Key)
				{
					continue;
				}
				for (;;)
				{
					int32 Read = 0;
					if (!Entry.Key->RecvFrom(Buffer, sizeof(Buffer), Read, *Sender))
					{
						break;
					}
					if (Read > 0 && Socket)
					{
						const uint64 Key = Entry.Value;
						const uint32 ClientIp = static_cast<uint32>(Key >> 32);
						const int32 ClientPort = static_cast<int32>(Key & 0xFFFFFFFFu);
						TSharedPtr<FInternetAddr> ClientAddr = MakeInternetAddr(ClientIp, ClientPort);
						int32 Sent = 0;
						if (ClientAddr.IsValid())
						{
							Socket->SendTo(Buffer, Read, Sent, *ClientAddr);
						}
					}
				}
			}
		}

		int32 Port = 0;

	private:
		struct FGuest
		{
			FSocket* Upstream = nullptr;
			FRelayTestEndpoint Host;
		};
		FSocket* Socket = nullptr;
		TMap<FString, FRelayTestEndpoint> Hosts;
		TMap<uint64, FGuest> Guests;
		TMap<FSocket*, uint64> UpstreamOwner;
	};

	void PumpRelay(FRelayTestServer& Server, FWS2RelayHostProxy* Host, FWS2RelayClientProxy* Client, int32 Iterations, float SleepSeconds = 0.004f)
	{
		for (int32 i = 0; i < Iterations; ++i)
		{
			Server.Tick();
			if (Host) Host->Tick();
			if (Client) Client->Tick();
			FPlatformProcess::Sleep(SleepSeconds);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2RelayLoopbackTest, "WS2.Network.RelayLoopback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2RelayLoopbackTest::RunTest(const FString& Parameters)
{
	using namespace WS2NetRelay;
	FRelayTestServer Server;
	if (!TestTrue(TEXT("Test relay binds"), Server.Start()))
	{
		return false;
	}
	TestTrue(TEXT("Test relay has a port"), Server.Port > 0);

	// Simulated UE server socket; the host proxy forwards guests to this port.
	FSocket* HostGame = MakeTestSocket(TEXT("WS2RelayTestHostGame"), FIPv4Address(127, 0, 0, 1));
	if (!TestTrue(TEXT("Host game socket binds"), HostGame != nullptr))
	{
		Server.Stop();
		return false;
	}
	const int32 HostGamePort = HostGame->GetPortNo();
	const FString Code = TEXT("ABC234");

	FWS2RelayHostProxy Host;
	Host.RegisterTimeout = 1.5;
	Host.RefreshInterval = 0.2;
	Host.LinkTimeout = 0.5;
	FString Error;
	if (!TestTrue(TEXT("Host proxy starts"), Host.Start(TEXT("127.0.0.1"), Server.Port, Code, HostGamePort, 0, Error)))
	{
		TestTrue(TEXT("Host start error is reported"), !Error.IsEmpty());
		CloseTestSocket(HostGame);
		return false;
	}
	TestTrue(TEXT("Host proxy gets an ephemeral port"), Host.GetProxyPort() > 0);
	for (int32 i = 0; i < 120 && !Host.IsRegistered(); ++i)
	{
		Server.Tick();
		Host.Tick();
		FPlatformProcess::Sleep(0.004f);
	}
	if (!TestTrue(TEXT("Host registers with the relay"), Host.IsRegistered()))
	{
		AddError(FString::Printf(TEXT("Host error: %s"), *Host.GetError()));
		CloseTestSocket(HostGame);
		return false;
	}

	// 1) Invalid code / server errors on the pure helpers and the proxy.
	{
		FWS2RelayClientProxy Unknown;
		Unknown.JoinTimeout = 1.0;
		TestTrue(TEXT("Unknown-code client binds"), Unknown.Start(TEXT("127.0.0.1"), Server.Port, TEXT("ZZZZZZ"), 0, Error));
		for (int32 i = 0; i < 120 && !Unknown.HasFailed(); ++i)
		{
			Server.Tick();
			Unknown.Tick();
			FPlatformProcess::Sleep(0.004f);
		}
		TestTrue(TEXT("Unknown code fails at the relay"), Unknown.HasFailed());
		TestTrue(TEXT("Unknown-code error text names the missing host"), Unknown.GetError().Contains(TEXT("Kein Host")));
		Unknown.Stop();
	}
	{
		FWS2RelayClientProxy BadAddress;
		FString StartError;
		TestTrue(TEXT("Invalid relay address is rejected"), !BadAddress.Start(TEXT("bad host!"), 7780, Code, 0, StartError));
		TestTrue(TEXT("Invalid relay address gives a fallback error"), StartError.Contains(TEXT("LAN/Offline")));
	}
	{
		// Relay address where nothing listens: join times out with fallback text.
		FSocket* Temp = MakeTestSocket(TEXT("WS2RelayTestDeadPort"), FIPv4Address(127, 0, 0, 1));
		const int32 DeadPort = Temp ? Temp->GetPortNo() : 0;
		CloseTestSocket(Temp);
		FWS2RelayClientProxy Unreachable;
		Unreachable.JoinTimeout = 0.25;
		FString StartError;
		TestTrue(TEXT("Unreachable relay client binds"), Unreachable.Start(TEXT("127.0.0.1"), DeadPort, Code, 0, StartError));
		for (int32 i = 0; i < 100 && !Unreachable.HasFailed(); ++i)
		{
			Unreachable.Tick();
			FPlatformProcess::Sleep(0.004f);
		}
		TestTrue(TEXT("Unreachable relay times out"), Unreachable.HasFailed());
		TestTrue(TEXT("Timeout error offers the local fallback"), Unreachable.GetError().Contains(TEXT("LAN/Offline")));
		Unreachable.Stop();
	}

	// 2) Host + join through the relay and a full packet round trip.
	FSocket* ClientGame = MakeTestSocket(TEXT("WS2RelayTestClientGame"), FIPv4Address(127, 0, 0, 1));
	if (!TestTrue(TEXT("Client game socket binds"), ClientGame != nullptr))
	{
		Host.Stop();
		CloseTestSocket(HostGame);
		Server.Stop();
		return false;
	}
	FWS2RelayClientProxy Client;
	Client.JoinTimeout = 1.5;
	Client.RefreshInterval = 0.2;
	Client.LinkTimeout = 0.5;
	if (!TestTrue(TEXT("Guest proxy starts"), Client.Start(TEXT("127.0.0.1"), Server.Port, Code, 0, Error)))
	{
		AddError(FString::Printf(TEXT("Client start error: %s"), *Error));
		CloseTestSocket(ClientGame);
		Host.Stop();
		CloseTestSocket(HostGame);
		Server.Stop();
		return false;
	}
	for (int32 i = 0; i < 150 && !Client.IsConnected(); ++i)
	{
		Server.Tick();
		Host.Tick();
		Client.Tick();
		FPlatformProcess::Sleep(0.004f);
	}
	if (!TestTrue(TEXT("Guest joins through the relay"), Client.IsConnected()))
	{
		AddError(FString::Printf(TEXT("Client error: %s"), *Client.GetError()));
		Client.Stop();
		CloseTestSocket(ClientGame);
		Host.Stop();
		CloseTestSocket(HostGame);
		Server.Stop();
		return false;
	}
	TestTrue(TEXT("Guest proxy has a loopback port"), Client.GetLocalPort() > 0);

	// Guest game -> loopback proxy -> relay -> host proxy -> host game.
	TSharedPtr<FInternetAddr> ProxyAddr = MakeInternetAddr(0x7F000001u, Client.GetLocalPort());
	SendText(ClientGame, TEXT("hello-relay"), 0x7F000001u, Client.GetLocalPort());
	FString HostReceived;
	FRelayTestEndpoint HostReplyTo;
	ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	TSharedPtr<FInternetAddr> Sender = SocketSubsystem->CreateInternetAddr();
	uint8 Buffer[2048];
	for (int32 i = 0; i < 200 && HostReceived.IsEmpty(); ++i)
	{
		Server.Tick();
		Host.Tick();
		Client.Tick();
		int32 Read = 0;
		while (HostGame->RecvFrom(Buffer, sizeof(Buffer), Read, *Sender))
		{
			if (Read > 0)
			{
				HostReceived = FString::ConstructFromPtrSize(reinterpret_cast<const ANSICHAR*>(Buffer), Read);
				HostReplyTo = MakeEndpointFrom(*Sender);
			}
		}
		FPlatformProcess::Sleep(0.003f);
	}
	TestEqual(TEXT("Host game receives the guest datagram through the relay"), HostReceived, FString(TEXT("hello-relay")));

	// Host game -> host proxy -> relay -> guest proxy -> guest game.
	TSharedPtr<FInternetAddr> ReplyAddr = MakeInternetAddr(HostReplyTo.Ip, HostReplyTo.Port);
	if (ReplyAddr.IsValid())
	{
		FTCHARToUTF8 Converter(TEXT("welcome-guest"));
		int32 Sent = 0;
		HostGame->SendTo(reinterpret_cast<const uint8*>(Converter.Get()), Converter.Length(), Sent, *ReplyAddr);
	}
	FString ClientReceived;
	for (int32 i = 0; i < 200 && ClientReceived.IsEmpty(); ++i)
	{
		Server.Tick();
		Host.Tick();
		Client.Tick();
		int32 Read = 0;
		while (ClientGame->RecvFrom(Buffer, sizeof(Buffer), Read, *Sender))
		{
			if (Read > 0)
			{
				ClientReceived = FString::ConstructFromPtrSize(reinterpret_cast<const ANSICHAR*>(Buffer), Read);
			}
		}
		FPlatformProcess::Sleep(0.003f);
	}
	TestEqual(TEXT("Guest game receives the host reply through the relay"), ClientReceived, FString(TEXT("welcome-guest")));

	// 3) Relay loss after connecting: both sides report the disconnect and name the local fallback.
	Server.Stop();
	for (int32 i = 0; i < 400 && (!Host.IsRelayLost() || !Client.IsLinkLost()); ++i)
	{
		Host.Tick();
		Client.Tick();
		FPlatformProcess::Sleep(0.004f);
	}
	TestTrue(TEXT("Host notices the relay loss"), Host.IsRelayLost());
	TestTrue(TEXT("Host loss message names the local fallback"), Host.GetError().Contains(TEXT("lokal")));
	TestTrue(TEXT("Guest notices the relay loss"), Client.IsLinkLost());
	TestTrue(TEXT("Guest loss message names the local fallback"), Client.GetError().Contains(TEXT("LAN/Offline")));

	Client.Stop();
	CloseTestSocket(ClientGame);
	Host.Stop();
	CloseTestSocket(HostGame);

	// 4) Valid link parsing used by the lobby join field.
	FString LinkHost;
	FString LinkCode;
	int32 LinkPort = 0;
	const FString Link = BuildInviteLink(TEXT("relay.example.org"), 7780, Code);
	TestTrue(TEXT("Lobby accepts the invite link format"), ParseInviteLink(Link, LinkHost, LinkPort, LinkCode));
	TestEqual(TEXT("Parsed invite link keeps the code"), LinkCode, Code);
	TestTrue(TEXT("Status line names the local fallback when no server is set"), FormatStatusLine(FString(), FString()).Contains(TEXT("lokal/LAN")));

	// 5) Standard relay path: empty lobby fields resolve to the standard
	// endpoint (overridden to the local test server here) and carry real traffic.
	{
		FRelayTestServer StdServer;
		if (TestTrue(TEXT("Standard-path test relay binds"), StdServer.Start()))
		{
			const FRelaySettings Settings = ResolveRelaySettings(
				FString(), FString(), FString::Printf(TEXT("127.0.0.1:%d"), StdServer.Port));
			TestTrue(TEXT("Standard-path settings are standard and valid"), Settings.bStandard && Settings.bValid);
			FSocket* StdHostGame = MakeTestSocket(TEXT("WS2StdRelayHostGame"), FIPv4Address(127, 0, 0, 1));
			if (TestTrue(TEXT("Standard-path host game socket binds"), StdHostGame != nullptr))
			{
				FString StdRelayHost;
				int32 StdRelayPort = 0;
				TestTrue(TEXT("Standard-path endpoint parses"), ParseRelayEndpoint(Settings.ConnectionServer, StdRelayHost, StdRelayPort));
				FWS2RelayHostProxy StdHost;
				StdHost.RegisterTimeout = 1.5;
				StdHost.RefreshInterval = 0.2;
				StdHost.LinkTimeout = 0.5;
				FString StdError;
				if (TestTrue(TEXT("Standard-path host starts"), StdHost.Start(StdRelayHost, StdRelayPort, Code, StdHostGame->GetPortNo(), 0, StdError)))
				{
					for (int32 i = 0; i < 150 && !StdHost.IsRegistered(); ++i)
					{
						StdServer.Tick();
						StdHost.Tick();
						FPlatformProcess::Sleep(0.004f);
					}
					TestTrue(TEXT("Standard-path host registers"), StdHost.IsRegistered());
					FSocket* StdClientGame = MakeTestSocket(TEXT("WS2StdRelayClientGame"), FIPv4Address(127, 0, 0, 1));
					if (StdClientGame)
					{
						FWS2RelayClientProxy StdClient;
						StdClient.JoinTimeout = 1.5;
						StdClient.RefreshInterval = 0.2;
						StdClient.LinkTimeout = 0.5;
						if (TestTrue(TEXT("Standard-path guest starts"), StdClient.Start(StdRelayHost, StdRelayPort, Code, 0, StdError)))
						{
							for (int32 i = 0; i < 150 && !StdClient.IsConnected(); ++i)
							{
								StdServer.Tick();
								StdHost.Tick();
								StdClient.Tick();
								FPlatformProcess::Sleep(0.004f);
							}
							TestTrue(TEXT("Standard-path guest connects"), StdClient.IsConnected());
							SendText(StdClientGame, TEXT("standard-path"), 0x7F000001u, StdClient.GetLocalPort());
							TSharedPtr<FInternetAddr> StdSender = SocketSubsystem->CreateInternetAddr();
							FString StdReceived;
							FRelayTestEndpoint StdReplyTo;
							for (int32 i = 0; i < 250 && StdReceived.IsEmpty(); ++i)
							{
								StdServer.Tick();
								StdHost.Tick();
								StdClient.Tick();
								int32 Read = 0;
								while (StdHostGame->RecvFrom(Buffer, sizeof(Buffer), Read, *StdSender))
								{
									if (Read > 0)
									{
										StdReceived = FString::ConstructFromPtrSize(reinterpret_cast<const ANSICHAR*>(Buffer), Read);
										StdReplyTo = MakeEndpointFrom(*StdSender);
									}
								}
								FPlatformProcess::Sleep(0.003f);
							}
							TestEqual(TEXT("Standard-path host receives guest datagram"), StdReceived, FString(TEXT("standard-path")));
							TSharedPtr<FInternetAddr> StdReplyAddr = MakeInternetAddr(StdReplyTo.Ip, StdReplyTo.Port);
							if (StdReplyAddr.IsValid())
							{
								FTCHARToUTF8 Converter(TEXT("standard-reply"));
								int32 Sent = 0;
								StdHostGame->SendTo(reinterpret_cast<const uint8*>(Converter.Get()), Converter.Length(), Sent, *StdReplyAddr);
							}
							FString StdClientReceived;
							for (int32 i = 0; i < 250 && StdClientReceived.IsEmpty(); ++i)
							{
								StdServer.Tick();
								StdHost.Tick();
								StdClient.Tick();
								int32 Read = 0;
								while (StdClientGame->RecvFrom(Buffer, sizeof(Buffer), Read, *StdSender))
								{
									if (Read > 0)
									{
										StdClientReceived = FString::ConstructFromPtrSize(reinterpret_cast<const ANSICHAR*>(Buffer), Read);
									}
								}
								FPlatformProcess::Sleep(0.003f);
							}
							TestEqual(TEXT("Standard-path guest receives host reply"), StdClientReceived, FString(TEXT("standard-reply")));
							StdClient.Stop();
						}
						CloseTestSocket(StdClientGame);
					}
					StdHost.Stop();
				}
				CloseTestSocket(StdHostGame);
			}
			StdServer.Stop();
		}
	}
	return true;
}
#endif
