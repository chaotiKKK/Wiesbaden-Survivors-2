#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2LanLobbyRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LanLobbyTest, "WS2.Network.Lobby.StartEligibility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LanLobbyTest::RunTest(const FString& Parameters)
{
	using WS2LanLobbyRules::CanStart;
	TestFalse(TEXT("host waits for a second player"), CanStart(true, NM_ListenServer, false, 1, true));
	TestTrue(TEXT("host can start with two ready players"), CanStart(true, NM_ListenServer, false, 2, true));
	TestTrue(TEXT("host can start with four ready players"), CanStart(true, NM_ListenServer, false, 4, true));
	TestFalse(TEXT("remote player cannot start"), CanStart(false, NM_ListenServer, false, 2, true));
	TestFalse(TEXT("client cannot start"), CanStart(true, NM_Client, false, 2, true));
	TestFalse(TEXT("solo is a separate path"), CanStart(true, NM_Standalone, false, 2, true));
	TestFalse(TEXT("started run cannot start again"), CanStart(true, NM_ListenServer, true, 2, true));
	TestFalse(TEXT("host cannot start if guest leaves"), CanStart(true, NM_ListenServer, false, 1, true));
	// Ready gating: host may not start when any player is not ready.
	TestFalse(TEXT("host cannot start with two pawns but no readiness"), CanStart(true, NM_ListenServer, false, 2, false));

	using WS2LanLobbyRules::CanChooseBrandmauerHero;
	TestTrue(TEXT("mod waiting lobby accepts AfD defender"), CanChooseBrandmauerHero(true, true, false, false, true, TEXT("brandmauer_afd")));
	TestTrue(TEXT("mod waiting lobby accepts CDU defector"), CanChooseBrandmauerHero(true, true, false, false, true, TEXT("brandmauer_cdu")));
	TestFalse(TEXT("normal hero rejected in mod"), CanChooseBrandmauerHero(true, true, false, false, true, TEXT("sylvia")));
	TestFalse(TEXT("mod hero rejected outside mod"), CanChooseBrandmauerHero(true, false, false, false, true, TEXT("brandmauer_afd")));
	TestFalse(TEXT("started run cannot change hero"), CanChooseBrandmauerHero(true, true, true, false, true, TEXT("brandmauer_afd")));
	TestFalse(TEXT("client has no authority to change hero"), CanChooseBrandmauerHero(false, true, false, false, true, TEXT("brandmauer_afd")));
	TestFalse(TEXT("unfinished world cannot change hero"), CanChooseBrandmauerHero(true, true, false, false, false, TEXT("brandmauer_afd")));
	TestFalse(TEXT("finished run cannot change hero"), CanChooseBrandmauerHero(true, true, false, true, true, TEXT("brandmauer_afd")));

	using WS2LanLobbyRules::AllPlayersReady;
	using WS2LanLobbyRules::CountReady;
	TArray<bool> None;
	TestFalse(TEXT("empty ready list is not ready"), AllPlayersReady(None));
	TArray<bool> OneReady = { true };
	TestTrue(TEXT("single ready player counts as ready"), AllPlayersReady(OneReady));
	TestEqual(TEXT("one ready counted"), CountReady(OneReady), 1);
	TArray<bool> Mixed = { true, false };
	TestFalse(TEXT("mixed ready states block start"), AllPlayersReady(Mixed));
	TestEqual(TEXT("mixed ready count"), CountReady(Mixed), 1);
	TArray<bool> All = { true, true, true, true };
	TestTrue(TEXT("all ready players allow start"), AllPlayersReady(All));
	TestEqual(TEXT("all ready count"), CountReady(All), 4);
	return true;
}
#endif
