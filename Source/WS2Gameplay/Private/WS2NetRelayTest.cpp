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

	FString EndpointHost;
	int32 EndpointPort = 0;
	TestTrue(TEXT("Endpoint host:port parses"), ParseRelayEndpoint(TEXT(" relay.example.org:7790 "), EndpointHost, EndpointPort));
	TestEqual(TEXT("Endpoint host"), EndpointHost, FString(TEXT("relay.example.org")));
	TestEqual(TEXT("Endpoint port"), EndpointPort, 7790);
	TestTrue(TEXT("Endpoint without port defaults to 7780"), ParseRelayEndpoint(TEXT("relay.example.org"), EndpointHost, EndpointPort));
	TestEqual(TEXT("Default relay port"), EndpointPort, 7780);
	TestTrue(TEXT("udp:// scheme is accepted"), ParseRelayEndpoint(TEXT("udp://127.0.0.1:7781"), EndpointHost, EndpointPort));
	TestEqual(TEXT("UDP endpoint host"), EndpointHost, FString(TEXT("127.0.0.1")));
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
	TestTrue(TEXT("Malformed OK reply fails"), ParseReply(TEXT("WS2JOIN-OK"), ReplyCode) == EReplyKind::ErrorMalformed);
	TestTrue(TEXT("Malformed error reply fails"), ParseReply(TEXT("WS2ERR other"), ReplyCode) == EReplyKind::ErrorMalformed);
	TestTrue(TEXT("Plain payload parses as none"), ParseReply(TEXT("game payload"), ReplyCode) == EReplyKind::None);
	TestTrue(TEXT("Unknown-code error mentions missing host"), ReplyErrorText(EReplyKind::ErrorUnknown).Contains(TEXT("Kein Host")));
	TestTrue(TEXT("Malformed error is explicit"), ReplyErrorText(EReplyKind::ErrorMalformed).Contains(TEXT("unerwartet")));
	TestTrue(TEXT("Status without server names local/LAN"), FormatStatusLine(FString(), FString()).Contains(TEXT("lokal/LAN")));
	TestTrue(TEXT("Status with server shows address and state"), FormatStatusLine(TEXT("relay.example.org:7780"), TEXT("verbunden")).Contains(TEXT("relay.example.org:7780 · verbunden")));
	return true;
}
#endif
