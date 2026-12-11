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

	// The lobby history keeps sender, order and a readable prefix.
	TArray<FLine> History;
	Append(History, TEXT("Anna"), TEXT("Hallo"), TEXT("12:01"));
	Append(History, TEXT("Ben"), TEXT("Bin bereit"), TEXT("12:02"));
	TestEqual(TEXT("two lines stored"), History.Num(), 2);
	TestEqual(TEXT("first sender kept"), History[0].Sender, FString(TEXT("Anna")));
	TestEqual(TEXT("order kept"), History[1].Text, FString(TEXT("Bin bereit")));
	TestEqual(TEXT("line shows time, sender and text"), FormatLine(History[1]),
		FString(TEXT("[12:02] Ben: Bin bereit")));
	Append(History, TEXT(""), TEXT("Ohne Namen"), FString());
	TestEqual(TEXT("missing sender gets a fallback"), History[2].Sender, FString(TEXT("Spieler")));
	TestEqual(TEXT("line without time stays readable"), FormatLine(History[2]),
		FString(TEXT("Spieler: Ohne Namen")));
	TestTrue(TEXT("history text joins in order"), FormatHistory(History).Find(TEXT("Anna: Hallo")) <
		FormatHistory(History).Find(TEXT("Ben: Bin bereit")));

	TArray<FLine> Bounded;
	for (int32 Index = 0; Index < HistoryLimit + 6; ++Index)
	{
		Append(Bounded, TEXT("Anna"), FString::Printf(TEXT("Zeile %d"), Index), FString());
	}
	TestEqual(TEXT("history is capped"), Bounded.Num(), HistoryLimit);
	TestEqual(TEXT("oldest lines are dropped"), Bounded[0].Text, FString(TEXT("Zeile 6")));
	TestEqual(TEXT("newest line stays"), Bounded.Last().Text,
		FString::Printf(TEXT("Zeile %d"), HistoryLimit + 5));
	Append(Bounded, TEXT("Anna"), TEXT(""), FString());
	TestEqual(TEXT("empty text is not stored"), Bounded.Num(), HistoryLimit);

	// Late-join / reconnect sync helpers (in-memory only, no persistence beyond session).
	TestTrue(TEXT("client with fewer lines needs sync"), NeedsHistorySync(2, 5));
	TestFalse(TEXT("client already in sync needs no sync"), NeedsHistorySync(5, 5));
	TestFalse(TEXT("client ahead of authority needs no sync"), NeedsHistorySync(7, 5));
	TestEqual(TEXT("late-join snapshot capped to limit"), LateJoinHistoryLimit(HistoryLimit + 10), HistoryLimit);
	TestEqual(TEXT("late-join snapshot keeps small history"), LateJoinHistoryLimit(3), 3);
	return true;
}
#endif
