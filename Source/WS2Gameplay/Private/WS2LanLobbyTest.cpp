#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2LanLobbyRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LanLobbyTest, "WS2.Network.Lobby.StartEligibility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LanLobbyTest::RunTest(const FString& Parameters)
{
	using WS2LanLobbyRules::CanStart;
	TestFalse(TEXT("host waits for a second player"), CanStart(true, NM_ListenServer, false, 1));
	TestTrue(TEXT("host can start with two players"), CanStart(true, NM_ListenServer, false, 2));
	TestTrue(TEXT("host can start with four players"), CanStart(true, NM_ListenServer, false, 4));
	TestFalse(TEXT("remote player cannot start"), CanStart(false, NM_ListenServer, false, 2));
	TestFalse(TEXT("client cannot start"), CanStart(true, NM_Client, false, 2));
	TestFalse(TEXT("solo is a separate path"), CanStart(true, NM_Standalone, false, 2));
	TestFalse(TEXT("started run cannot start again"), CanStart(true, NM_ListenServer, true, 2));
	TestFalse(TEXT("host cannot start if guest leaves"), CanStart(true, NM_ListenServer, false, 1));
	return true;
}
#endif
