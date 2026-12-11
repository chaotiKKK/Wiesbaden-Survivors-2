#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2LanLinkHealth.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LanLinkHealthTest, "WS2.LAN.LinkHealth.DriverClock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LanLinkHealthTest::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("a new connection without a receive timestamp stays eligible"), WS2LanLinkHealth::IsReceiveStale(2.0, 0.0));
	TestFalse(TEXT("recent packets remain connected"), WS2LanLinkHealth::IsReceiveStale(14.0, 10.0));
	TestFalse(TEXT("the timeout boundary remains connected"), WS2LanLinkHealth::IsReceiveStale(22.0, 10.0));
	TestTrue(TEXT("no packets beyond the timeout marks the link stale"), WS2LanLinkHealth::IsReceiveStale(22.01, 10.0));
	TestFalse(TEXT("matching driver clock origins remain connected after long uptime"), WS2LanLinkHealth::IsReceiveStale(10004.0, 10000.0));
	return true;
}
#endif
