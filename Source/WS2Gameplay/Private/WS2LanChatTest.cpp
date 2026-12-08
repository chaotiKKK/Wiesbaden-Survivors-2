#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2LanChatRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LanChatTest, "WS2.Network.Chat.MessageRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LanChatTest::RunTest(const FString& Parameters)
{
	using namespace WS2LanChat;
	TestEqual(TEXT("German text and emoji are preserved"), CleanText(TEXT("  Grüße aus Wiesbaden \U0001F44B  ")),
		FString(TEXT("Grüße aus Wiesbaden \U0001F44B")));
	TestEqual(TEXT("Pasted line breaks cannot create another chat line"),
		CleanText(TEXT("oben\r\nunten\tweiter")), FString(TEXT("oben unten weiter")));
	TestEqual(TEXT("BiDi overrides and zero-width formatting are stripped"),
		CleanText(TEXT("a\u202Eb\u2066c\u200Bd")), FString(TEXT("abcd")));
	TestTrue(TEXT("Blank input produces no message"), CleanText(TEXT(" \r\n\t ")).IsEmpty());
	TestEqual(TEXT("Long paste is bounded"), CleanText(FString::ChrN(500, TEXT('x'))).Len(), MaxTextLength);
	const FString AtBoundary = FString::ChrN(MaxTextLength - 1, TEXT('x')) + TEXT("\U0001F44B");
	TestEqual(TEXT("An emoji is truncated only at a character boundary"), CleanText(AtBoundary),
		FString::ChrN(MaxTextLength - 1, TEXT('x')));
	TestTrue(TEXT("First line can be sent immediately"), MaySend(0.0, -1.0));
	TestFalse(TEXT("Rapid repeat is blocked"), MaySend(5.1, 5.0));
	TestTrue(TEXT("Sending resumes after the interval"), MaySend(5.0 + SendInterval, 5.0));
	return true;
}
#endif
