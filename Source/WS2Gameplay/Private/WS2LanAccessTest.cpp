#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WS2LanInviteCode.h"
#include "WS2LanLobbyRules.h"
#include "WS2LanQr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LanAccessTest, "WS2.Network.LanAccess.InviteCode",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LanAccessTest::RunTest(const FString& Parameters)
{
	using namespace WS2LanInviteCode;
	TestEqual(TEXT("encode LAN host"), Encode(TEXT("192.168.1.42"), 7777), FString(TEXT("3G58-04N1-WREW")));
	TestEqual(TEXT("encode loopback proof port"), Encode(TEXT("127.0.0.1"), 27833), FString(TEXT("2ZR0-000P-SEER")));

	FString HostIp;
	int32 Port = 0;
	TestTrue(TEXT("decode standard code"), Decode(TEXT("3G58-04N1-WREW"), HostIp, Port));
	TestEqual(TEXT("decoded host"), HostIp, FString(TEXT("192.168.1.42")));
	TestEqual(TEXT("decoded port"), Port, 7777);

	HostIp.Reset();
	Port = 0;
	TestTrue(TEXT("decode lowercase without dashes"), Decode(TEXT(" 3g58 04n1 wrew "), HostIp, Port));
	TestEqual(TEXT("decoded lowercase host"), HostIp, FString(TEXT("192.168.1.42")));
	TestEqual(TEXT("decoded lowercase port"), Port, 7777);

	TestTrue(TEXT("decode optional WS2 prefix"), Decode(TEXT("WS2-3G58-04N1-WREW"), HostIp, Port));
	TestEqual(TEXT("decoded prefixed host"), HostIp, FString(TEXT("192.168.1.42")));

	TestTrue(TEXT("decode ambiguous O as zero"), Decode(TEXT("2ZRO-OOOP-SEER"), HostIp, Port));
	TestEqual(TEXT("ambig host"), HostIp, FString(TEXT("127.0.0.1")));
	TestEqual(TEXT("ambig port"), Port, 27833);

	// A single changed symbol must fail the checksum.
	TestFalse(TEXT("reject wrong checksum"), Decode(TEXT("3G58-04N1-WREX"), HostIp, Port));
	TestFalse(TEXT("reject empty"), Decode(TEXT(""), HostIp, Port));
	TestFalse(TEXT("reject malformed characters"), Decode(TEXT("3G58-04N1-WRE!"), HostIp, Port));
	TestEqual(TEXT("reject invalid encode IP"), Encode(TEXT("not-an-ip"), 7777), FString());
	TestEqual(TEXT("reject zero port"), Encode(TEXT("192.168.1.42"), 0), FString());
	TestFalse(TEXT("reject address that is not a code"), LooksLikeCode(TEXT("192.168.1.42:7777")));
	TestTrue(TEXT("detect dashed invalid code"), LooksLikeCode(TEXT("3G58-04N1-WREX")));
	TestTrue(TEXT("detect prefixed invalid code"), LooksLikeCode(TEXT("WS2-BAD")));
	TestFalse(TEXT("keep short hostname usable"), LooksLikeCode(TEXT("mein-pc")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LanServerListTest, "WS2.Network.LanAccess.ServerListAndQr",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LanServerListTest::RunTest(const FString& Parameters)
{
	using namespace WS2LanLobbyRules;
	FString HostIp, Arena;
	int32 Port = 0;
	TestTrue(TEXT("parse valid discovery reply"),
		ParseDiscoveryReply(TEXT("WS2_HOST_V1 192.168.1.42 7777 kurpark"), HostIp, Port, Arena));
	TestEqual(TEXT("parsed host"), HostIp, FString(TEXT("192.168.1.42")));
	TestEqual(TEXT("parsed port"), Port, 7777);
	TestEqual(TEXT("parsed arena"), Arena, FString(TEXT("kurpark")));
	TestFalse(TEXT("reject loopback reply"),
		ParseDiscoveryReply(TEXT("WS2_HOST_V1 127.0.0.1 7777 kurpark"), HostIp, Port, Arena));
	TestFalse(TEXT("reject wrong prefix"),
		ParseDiscoveryReply(TEXT("OTHER 192.168.1.42 7777 kurpark"), HostIp, Port, Arena));
	TestFalse(TEXT("reject bad port"),
		ParseDiscoveryReply(TEXT("WS2_HOST_V1 192.168.1.42 70000 kurpark"), HostIp, Port, Arena));
	TestFalse(TEXT("reject bad ip"),
		ParseDiscoveryReply(TEXT("WS2_HOST_V1 192.168.1 7777 kurpark"), HostIp, Port, Arena));

	TArray<FLanHost> Hosts;
	TestTrue(TEXT("add first host"), AddDiscoveredHost(Hosts, TEXT("192.168.1.50"), 7777, TEXT("kurpark")));
	TestTrue(TEXT("add second host"), AddDiscoveredHost(Hosts, TEXT("192.168.1.20"), 7777, TEXT("warmerdamm")));
	TestFalse(TEXT("duplicate host ignored"), AddDiscoveredHost(Hosts, TEXT("192.168.1.50"), 7777, TEXT("kurpark")));
	TestEqual(TEXT("two hosts listed"), Hosts.Num(), 2);
	TestEqual(TEXT("hosts sorted by address"), Hosts[0].Address, FString(TEXT("192.168.1.20:7777")));
	TestEqual(TEXT("second host label"), Hosts[1].Arena, FString(TEXT("kurpark")));
	for (int32 Index = 0; Index < 5; ++Index)
	{
		AddDiscoveredHost(Hosts, FString::Printf(TEXT("192.168.2.%d"), Index + 1), 7777, TEXT("kurpark"));
	}
	TestEqual(TEXT("host list capped"), Hosts.Num(), MaxLanHosts);
	TestFalse(TEXT("overflow host ignored"), AddDiscoveredHost(Hosts, TEXT("10.0.0.2"), 7777, TEXT("kurpark")));

	// Reference matrix for "3G58-04N1-WREW": byte mode, version 1-L, mask 0.
	const TCHAR* Expected[] = {
		TEXT("111111100010101111111"),
		TEXT("100000100000101000001"),
		TEXT("101110101010001011101"),
		TEXT("101110100000101011101"),
		TEXT("101110100100101011101"),
		TEXT("100000100111001000001"),
		TEXT("111111101010101111111"),
		TEXT("000000001010100000000"),
		TEXT("111011111011111000100"),
		TEXT("100001010110001100010"),
		TEXT("011110111101100111011"),
		TEXT("010110011010010101001"),
		TEXT("111001100011110111001"),
		TEXT("000000001111010010001"),
		TEXT("111111101001111011101"),
		TEXT("100000101101110101011"),
		TEXT("101110101110100011010"),
		TEXT("101110100110001011110"),
		TEXT("101110101001111010101"),
		TEXT("100000101010100001010"),
		TEXT("111111101001111100011"),
	};
	uint8 Modules[WS2LanQr::Size][WS2LanQr::Size] = {};
	TestTrue(TEXT("build invite QR"), WS2LanQr::Build(TEXT("3G58-04N1-WREW"), Modules));
	for (int32 Row = 0; Row < WS2LanQr::Size; ++Row)
	{
		FString Actual;
		for (int32 Column = 0; Column < WS2LanQr::Size; ++Column)
		{
			Actual.AppendChar(Modules[Row][Column] ? TEXT('1') : TEXT('0'));
		}
		TestEqual(FString::Printf(TEXT("QR row %d"), Row), Actual, FString(Expected[Row]));
	}
	uint8 TooLong[WS2LanQr::Size][WS2LanQr::Size] = {};
	TestFalse(TEXT("reject QR payload over version 1-L capacity"),
		WS2LanQr::Build(TEXT("123456789012345678"), TooLong));
	TestFalse(TEXT("reject empty QR payload"), WS2LanQr::Build(TEXT(""), TooLong));
	return true;
}
#endif
