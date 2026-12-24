#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2NetRelay.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2NetRelayTest, "WS2.Network.RelayCode",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2NetRelayTest::RunTest(const FString& Parameters)
{
	using namespace WS2NetRelay;
	const FString Code = GenerateCode(42);
	TestEqual(TEXT("Generator makes six characters"), Code.Len(), CodeLength);
	TestTrue(TEXT("Generated code is valid"), IsValidCode(Code));
	TestEqual(TEXT("Generator is deterministic"), GenerateCode(42), Code);
	TestTrue(TEXT("Different seeds give different codes"), GenerateCode(43) != Code);
	TestTrue(TEXT("Code avoids ambiguous characters"), !Code.Contains(TEXT("O")) && !Code.Contains(TEXT("I")) && !Code.Contains(TEXT("0")));

	TestEqual(TEXT("Normalize uppercases and drops invalid chars"), NormalizeCode(TEXT("ab-c 23xyz")), FString(TEXT("ABC23X")));
	TestTrue(TEXT("Short code is invalid"), !IsValidCode(TEXT("ABC")));
	TestTrue(TEXT("Lowercase code is invalid before normalize"), !IsValidCode(TEXT("abc234")));

	const FString Link = BuildInviteLink(TEXT("relay.example.org"), 7780, Code);
	TestEqual(TEXT("Invite link format"), Link, FString::Printf(TEXT("ws2-relay://%s@relay.example.org:7780"), *Code));
	FString Host;
	int32 Port = 0;
	FString Parsed;
	TestTrue(TEXT("Invite link parses"), ParseInviteLink(Link, Host, Port, Parsed));
	TestEqual(TEXT("Parsed host"), Host, FString(TEXT("relay.example.org")));
	TestEqual(TEXT("Parsed port"), Port, 7780);
	TestEqual(TEXT("Parsed code"), Parsed, Code);
	TestTrue(TEXT("Bad link rejected"), !ParseInviteLink(TEXT("ws2-relay://bad"), Host, Port, Parsed));
	TestTrue(TEXT("Port zero rejected"), !ParseInviteLink(FString::Printf(TEXT("ws2-relay://%s@host:0"), *Code), Host, Port, Parsed));
	TestTrue(TEXT("Empty host gives no link"), BuildInviteLink(TEXT(""), 7780, Code).IsEmpty());
	TestTrue(TEXT("Host with scheme gives no link"), BuildInviteLink(TEXT("udp://relay.example.org"), 7780, Code).IsEmpty());
	TestTrue(TEXT("Port zero gives no link"), BuildInviteLink(TEXT("relay.example.org"), 0, Code).IsEmpty());
	TestTrue(TEXT("Port above 65535 gives no link"), BuildInviteLink(TEXT("relay.example.org"), 65536, Code).IsEmpty());
	TestTrue(TEXT("Link with bad host rejected"), !ParseInviteLink(FString::Printf(TEXT("ws2-relay://%s@bad host:7780"), *Code), Host, Port, Parsed));
	TestTrue(TEXT("Link with scheme in host rejected"), !ParseInviteLink(FString::Printf(TEXT("ws2-relay://%s@udp://host:7780"), *Code), Host, Port, Parsed));
	TestTrue(TEXT("Link with port above 65535 rejected"), !ParseInviteLink(FString::Printf(TEXT("ws2-relay://%s@host:65536"), *Code), Host, Port, Parsed));

	FString EndpointHost;
	int32 EndpointPort = 0;
	TestTrue(TEXT("Endpoint host:port parses"), ParseRelayEndpoint(TEXT(" relay.example.org:7790 "), EndpointHost, EndpointPort));
	TestEqual(TEXT("Endpoint host"), EndpointHost, FString(TEXT("relay.example.org")));
	TestEqual(TEXT("Endpoint port"), EndpointPort, 7790);
	TestTrue(TEXT("Endpoint without port defaults to 7780"), ParseRelayEndpoint(TEXT("relay.example.org"), EndpointHost, EndpointPort));
	TestEqual(TEXT("Default relay port"), EndpointPort, 7780);
	TestTrue(TEXT("udp:// scheme is accepted"), ParseRelayEndpoint(TEXT("udp://127.0.0.1:7781"), EndpointHost, EndpointPort));
	TestEqual(TEXT("UDP endpoint host"), EndpointHost, FString(TEXT("127.0.0.1")));
	TestEqual(TEXT("UDP endpoint port"), EndpointPort, 7781);
	TestTrue(TEXT("Uppercase UDP scheme is accepted"), ParseRelayEndpoint(TEXT("UDP://relay.example.org:7790"), EndpointHost, EndpointPort));
	TestEqual(TEXT("Uppercase UDP endpoint port"), EndpointPort, 7790);
	TestTrue(TEXT("UDP endpoint without port defaults to 7780"), ParseRelayEndpoint(TEXT("udp://relay.example.org"), EndpointHost, EndpointPort));
	TestEqual(TEXT("UDP default endpoint port"), EndpointPort, 7780);
	TestTrue(TEXT("TCP scheme is rejected"), !ParseRelayEndpoint(TEXT("tcp://relay.example.org:7790"), EndpointHost, EndpointPort));
	TestEqual(TEXT("Canonical endpoint strips scheme"), CanonicalRelayEndpoint(TEXT("udp://relay.example.org:7790")), FString(TEXT("relay.example.org:7790")));
	TestTrue(TEXT("Endpoint with space is rejected"), !ParseRelayEndpoint(TEXT("bad host"), EndpointHost, EndpointPort));
	TestTrue(TEXT("Endpoint with port zero is rejected"), !ParseRelayEndpoint(TEXT("host:0"), EndpointHost, EndpointPort));
	TestTrue(TEXT("Endpoint with bad port is rejected"), !ParseRelayEndpoint(TEXT("host:abc"), EndpointHost, EndpointPort));
	TestTrue(TEXT("Empty endpoint is rejected"), !ParseRelayEndpoint(FString(), EndpointHost, EndpointPort));

	TestEqual(TEXT("Register message"), BuildRegisterMessage(TEXT("ab-c234")), FString(TEXT("WS2REG ABC234")));
	TestEqual(TEXT("Join message"), BuildJoinMessage(TEXT("ab-c234")), FString(TEXT("WS2JOIN ABC234")));
	TestTrue(TEXT("Join reply looks like control"), LooksLikeControlReply(TEXT("WS2JOIN-OK ABC234")));
	TestTrue(TEXT("Error reply looks like control"), LooksLikeControlReply(TEXT("WS2ERR unknown")));
	TestFalse(TEXT("Game payload is not control"), LooksLikeControlReply(TEXT("hello-relay")));
	FString ReplyCode;
	TestTrue(TEXT("WS2REG-OK parses"), ParseReply(TEXT("WS2REG-OK ABC234"), ReplyCode) == EReplyKind::RegisterOk);
	TestEqual(TEXT("WS2REG-OK carries the code"), ReplyCode, FString(TEXT("ABC234")));
	TestTrue(TEXT("WS2JOIN-OK parses"), ParseReply(TEXT("WS2JOIN-OK ABC234"), ReplyCode) == EReplyKind::JoinOk);
	TestTrue(TEXT("WS2ERR unknown parses"), ParseReply(TEXT("WS2ERR unknown"), ReplyCode) == EReplyKind::ErrorUnknown);
	TestTrue(TEXT("WS2ERR code parses"), ParseReply(TEXT("WS2ERR code"), ReplyCode) == EReplyKind::ErrorCode);
	TestTrue(TEXT("WS2ERR host parses"), ParseReply(TEXT("WS2ERR host"), ReplyCode) == EReplyKind::ErrorHost);
	TestTrue(TEXT("WS2ERR busy parses"), ParseReply(TEXT("WS2ERR busy"), ReplyCode) == EReplyKind::ErrorBusy);
	TestTrue(TEXT("Busy error mentions later retry and fallbacks"), ReplyErrorText(EReplyKind::ErrorBusy).Contains(TEXT("ausgelastet")) && ReplyErrorText(EReplyKind::ErrorBusy).Contains(TEXT("LAN")));
	TestTrue(TEXT("Malformed OK reply fails"), ParseReply(TEXT("WS2JOIN-OK"), ReplyCode) == EReplyKind::ErrorMalformed);
	TestTrue(TEXT("Malformed error reply fails"), ParseReply(TEXT("WS2ERR other"), ReplyCode) == EReplyKind::ErrorMalformed);
	TestTrue(TEXT("Plain payload parses as none"), ParseReply(TEXT("game payload"), ReplyCode) == EReplyKind::None);
	TestTrue(TEXT("Unknown-code error mentions missing host"), ReplyErrorText(EReplyKind::ErrorUnknown).Contains(TEXT("Kein Host")));
	TestTrue(TEXT("Malformed error is explicit"), ReplyErrorText(EReplyKind::ErrorMalformed).Contains(TEXT("unerwartet")));
	TestTrue(TEXT("Status without server names local/LAN"), FormatStatusLine(FString(), FString()).Contains(TEXT("lokal/LAN")));
	TestTrue(TEXT("Status with server shows address and state"), FormatStatusLine(TEXT("relay.example.org:7780"), TEXT("verbunden")).Contains(TEXT("relay.example.org:7780 · verbunden")));
	TestTrue(TEXT("Status strips the udp scheme"), FormatStatusLine(TEXT("udp://relay.example.org:7780"), TEXT("verbunden")).Contains(TEXT("Relay: relay.example.org:7780 · verbunden")));

	// Public relay address is separate from the local connection address.
	FString PublicHost;
	int32 PublicPort = 0;
	TestTrue(TEXT("Public address resolves when local is loopback"), ResolveAdvertisedRelayEndpoint(TEXT("127.0.0.1:7780"), TEXT("172.104.241.168:26950"), PublicHost, PublicPort));
	TestEqual(TEXT("Public host is used for the link"), PublicHost, FString(TEXT("172.104.241.168")));
	TestEqual(TEXT("Public port is kept for the link"), PublicPort, 26950);
	const FString PublicLink = BuildInviteLink(PublicHost, PublicPort, Code);
	TestEqual(TEXT("Invite link carries the public relay"), PublicLink, FString::Printf(TEXT("ws2-relay://%s@172.104.241.168:26950"), *Code));
	TestFalse(TEXT("Public invite link does not name loopback"), PublicLink.Contains(TEXT("127.0.0.1")));
	TestTrue(TEXT("Public invite link parses"), ParseInviteLink(PublicLink, Host, Port, Parsed));
	TestEqual(TEXT("Public link parses host"), Host, FString(TEXT("172.104.241.168")));
	TestEqual(TEXT("Public link parses port"), Port, 26950);
	TestTrue(TEXT("Public udp:// endpoint resolves"), ResolveAdvertisedRelayEndpoint(TEXT("127.0.0.1:7780"), TEXT("udp://relay.example.org:26950"), PublicHost, PublicPort));
	TestEqual(TEXT("Public udp:// host"), PublicHost, FString(TEXT("relay.example.org")));
	TestEqual(TEXT("Public udp:// port"), PublicPort, 26950);
	TestEqual(TEXT("Public udp:// endpoint builds a clean link"), BuildInviteLink(PublicHost, PublicPort, Code), FString::Printf(TEXT("ws2-relay://%s@relay.example.org:26950"), *Code));
	TestTrue(TEXT("Public endpoint without port defaults to 7780"), ResolveAdvertisedRelayEndpoint(TEXT("127.0.0.1:7780"), TEXT("relay.example.org"), PublicHost, PublicPort));
	TestEqual(TEXT("Public default port"), PublicPort, 7780);
	TestTrue(TEXT("Empty public falls back to local endpoint"), ResolveAdvertisedRelayEndpoint(TEXT("relay.example.org:7790"), FString(), PublicHost, PublicPort));
	TestEqual(TEXT("Fallback host"), PublicHost, FString(TEXT("relay.example.org")));
	TestEqual(TEXT("Fallback port"), PublicPort, 7790);
	TestTrue(TEXT("Invalid public endpoint is rejected"), !ResolveAdvertisedRelayEndpoint(TEXT("127.0.0.1:7780"), TEXT("bad host"), PublicHost, PublicPort));
	TestTrue(TEXT("Public endpoint with TCP scheme is rejected"), !ResolveAdvertisedRelayEndpoint(TEXT("127.0.0.1:7780"), TEXT("tcp://relay.example.org:7780"), PublicHost, PublicPort));
	TestTrue(TEXT("Loopback 127.0.0.1 is detected"), IsLoopbackRelayHost(TEXT("127.0.0.1")));
	TestTrue(TEXT("Loopback localhost is detected"), IsLoopbackRelayHost(TEXT("localhost")));
	TestFalse(TEXT("Public IP is not loopback"), IsLoopbackRelayHost(TEXT("172.104.241.168")));
	TestFalse(TEXT("LAN IP is not loopback"), IsLoopbackRelayHost(TEXT("192.168.1.100")));

	// Standard relay selection: empty fields pick the built-in endpoint.
	TestTrue(TEXT("Standard endpoint uses the standard port"), FString(StandardRelayEndpoint()).Contains(FString::Printf(TEXT(":%d"), StandardRelayPort)));
	{
		const FRelaySettings Empty = ResolveRelaySettings(FString(), FString());
		TestTrue(TEXT("Empty relay fields select the standard relay"), Empty.bStandard);
		TestTrue(TEXT("Standard relay settings are valid"), Empty.bValid);
		TestEqual(TEXT("Standard relay connection endpoint"), Empty.ConnectionServer, CanonicalRelayEndpoint(StandardRelayEndpoint()));
		TestEqual(TEXT("Standard relay public endpoint"), Empty.PublicServer, Empty.ConnectionServer);
		FString StdHost;
		int32 StdPort = 0;
		TestTrue(TEXT("Standard endpoint parses"), ParseRelayEndpoint(Empty.ConnectionServer, StdHost, StdPort));
		TestEqual(TEXT("Standard endpoint port"), StdPort, StandardRelayPort);

		const FRelaySettings Override = ResolveRelaySettings(TEXT("  "), TEXT(" "), TEXT("127.0.0.1:26951"));
		TestTrue(TEXT("Empty fields with override still select standard"), Override.bStandard && Override.bValid);
		TestEqual(TEXT("Override is used verbatim as connection"), Override.ConnectionServer, FString(TEXT("127.0.0.1:26951")));

		const FRelaySettings Own = ResolveRelaySettings(TEXT("relay.example.org:7780"), FString());
		TestTrue(TEXT("Explicit own relay is valid"), Own.bValid);
		TestFalse(TEXT("Explicit own relay is not standard"), Own.bStandard);
		TestEqual(TEXT("Own relay connection"), Own.ConnectionServer, FString(TEXT("relay.example.org:7780")));
		TestEqual(TEXT("Own relay public falls back to connection"), Own.PublicServer, Own.ConnectionServer);

		const FRelaySettings OwnPublic = ResolveRelaySettings(TEXT("127.0.0.1:7780"), TEXT("udp://203.0.113.5:26950"));
		TestTrue(TEXT("Own relay with public address is valid"), OwnPublic.bValid && !OwnPublic.bStandard);
		TestEqual(TEXT("Own relay keeps local connection"), OwnPublic.ConnectionServer, FString(TEXT("127.0.0.1:7780")));
		TestEqual(TEXT("Own relay public address is canonical"), OwnPublic.PublicServer, FString(TEXT("203.0.113.5:26950")));

		const FRelaySettings PublicOnly = ResolveRelaySettings(FString(), TEXT("relay.example.org:7780"));
		TestTrue(TEXT("Public-only own relay is valid"), PublicOnly.bValid && !PublicOnly.bStandard);
		TestEqual(TEXT("Public-only relay connects to public address"), PublicOnly.ConnectionServer, FString(TEXT("relay.example.org:7780")));

		const FRelaySettings InvalidOwn = ResolveRelaySettings(TEXT("bad host"), FString());
		TestTrue(TEXT("Invalid own relay does not fall back to standard"), !InvalidOwn.bValid && !InvalidOwn.bStandard);
		TestTrue(TEXT("Invalid standard override does not silently work"), !ResolveRelaySettings(FString(), FString(), TEXT("bad host")).bValid);
		TestTrue(TEXT("Standard status names standard and endpoint"), FormatStandardStatusLine(Empty.PublicServer, TEXT("voreingestellt")).Contains(TEXT("Standard")) && FormatStandardStatusLine(Empty.PublicServer, TEXT("voreingestellt")).Contains(Empty.PublicServer));
		TestTrue(TEXT("Same endpoint comparison ignores case and scheme"), IsSameRelayEndpoint(TEXT("udp://Relay.Example.Org:26950"), TEXT("relay.example.org:26950")));
		TestFalse(TEXT("Different endpoints are not equal"), IsSameRelayEndpoint(TEXT("relay.example.org:26950"), TEXT("relay.example.org:26951")));
	}
	return true;
}
#endif
