#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2PlayMode.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2PlayModeTest, "WS2.UI.PlayMode.DirectChoice",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2PlayModeTest::RunTest(const FString& Parameters)
{
	using WS2PlayMode::EMode;

	TestTrue(TEXT("singleplayer shows the solo action"), WS2PlayMode::ShowsSoloControls(EMode::Solo));
	TestFalse(TEXT("singleplayer hides the LAN actions"), WS2PlayMode::ShowsLanControls(EMode::Solo));
	TestTrue(TEXT("multiplayer shows the LAN actions"), WS2PlayMode::ShowsLanControls(EMode::Multiplayer));
	TestFalse(TEXT("multiplayer hides the solo action"), WS2PlayMode::ShowsSoloControls(EMode::Multiplayer));

	TestEqual(TEXT("solo heading"), FString(WS2PlayMode::Heading(EMode::Solo)), FString(TEXT("EINZELSPIELER")));
	TestEqual(TEXT("multiplayer heading"), FString(WS2PlayMode::Heading(EMode::Multiplayer)), FString(TEXT("MEHRSPIELER · ONLINE / LAN")));
	TestTrue(TEXT("solo start label is explicit"),
		FString(WS2PlayMode::StartLabel(EMode::Solo)).Contains(TEXT("EINZELSPIELER")));
	TestTrue(TEXT("online start label names the online run"),
		FString(WS2PlayMode::StartLabel(EMode::Multiplayer)).Contains(TEXT("ONLINE")));
	TestTrue(TEXT("multiplayer hint names host and join"),
		FString(WS2PlayMode::Hint(EMode::Multiplayer)).Contains(TEXT("Gastgeber")));
	TestTrue(TEXT("multiplayer hint names the public IP"),
		FString(WS2PlayMode::Hint(EMode::Multiplayer)).Contains(TEXT("öffentliche IP")));

	TestTrue(TEXT("toggle reaches multiplayer"), WS2PlayMode::Toggle(EMode::Solo) == EMode::Multiplayer);
	TestTrue(TEXT("toggle reaches solo"), WS2PlayMode::Toggle(EMode::Multiplayer) == EMode::Solo);
	return true;
}
#endif
