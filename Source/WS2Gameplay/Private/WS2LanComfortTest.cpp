#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2LanLobbyRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LanComfortTest, "WS2.Network.LanComfort",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LanComfortTest::RunTest(const FString& Parameters)
{
	using namespace WS2LanLobbyRules;
	TestEqual(TEXT("Low ping is good"), FString(ConnectionQualityLabel(25)), FString(TEXT("gut")));
	TestEqual(TEXT("Medium ping is medium"), FString(ConnectionQualityLabel(90)), FString(TEXT("mittel")));
	TestEqual(TEXT("High ping is bad"), FString(ConnectionQualityLabel(220)), FString(TEXT("schlecht")));
	TestEqual(TEXT("Missing ping is unknown"), FString(ConnectionQualityLabel(0)), FString(TEXT("unbekannt")));
	TestEqual(TEXT("Ready summary counts both sides"), FormatReadySummary(2, 4), FString(TEXT("2/4 bereit")));

	const FString Settings = FormatLobbySettings(TEXT("Kurpark"), true, 3, 4, false);
	TestTrue(TEXT("Settings summary names the arena"), Settings.Contains(TEXT("Arena Kurpark")));
	TestTrue(TEXT("Settings summary names fusion state"), Settings.Contains(TEXT("Waffenfusion AN")));
	TestTrue(TEXT("Settings summary names player count"), Settings.Contains(TEXT("3/4 Spieler")));
	TestTrue(TEXT("Unconfirmed settings say so"), Settings.Contains(TEXT("noch nicht bestätigt")));
	TestTrue(TEXT("Confirmed settings say so"), FormatLobbySettings(TEXT("Kurpark"), false, 2, 4, true).Contains(TEXT("bestätigt")));

	const FString HostRow = FormatRosterLine(TEXT("Anna"), TEXT("Leonidas"), true, true, 0);
	TestTrue(TEXT("Host line marks ready and host"), HostRow.Contains(TEXT("BEREIT")) && HostRow.Contains(TEXT("Host")));
	const FString ClientRow = FormatRosterLine(TEXT("Ben"), TEXT("David"), false, false, 42);
	TestTrue(TEXT("Client line marks not ready and connection quality"),
		ClientRow.Contains(TEXT("NICHT BEREIT")) && ClientRow.Contains(TEXT("Verbindung gut (42 ms)")));
	return true;
}
#endif
