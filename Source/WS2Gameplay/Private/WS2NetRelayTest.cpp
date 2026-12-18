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
	return true;
}
#endif
