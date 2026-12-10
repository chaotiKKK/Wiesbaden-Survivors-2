#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2LobbyMiniGameRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LobbyMiniGameTest, "WS2.UI.LobbyMiniGame.MemoryRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LobbyMiniGameTest::RunTest(const FString& Parameters)
{
	using namespace WS2LobbyMiniGame;

	const TArray<uint8> Deck = { 0, 1, 2, 0, 1, 2 };
	TArray<uint8> Shuffled = ShuffledDeck(7);
	TestTrue(TEXT("shuffled deck holds three pairs"), ValidDeck(Shuffled));
	TestTrue(TEXT("wrong size is rejected"), !ValidDeck({ 0, 0, 1, 1, 2 }));
	TestTrue(TEXT("triple is rejected"), !ValidDeck({ 0, 0, 0, 1, 2, 2 }));
	TestTrue(TEXT("unknown symbol is rejected"), !ValidDeck({ 0, 0, 1, 1, 2, 3 }));

	FBoard Board;
	Board.Reset(Deck);
	TestTrue(TEXT("new board is open"), !Board.IsSolved());

	TestTrue(TEXT("first card opens"), Board.Flip(0));
	TestFalse(TEXT("same card again is ignored"), Board.Flip(0));
	TestEqual(TEXT("one open card is not a move"), Board.Moves, 0);

	TestTrue(TEXT("second card opens"), Board.Flip(1));
	TestEqual(TEXT("wrong pair counts as a move"), Board.Moves, 1);
	TestTrue(TEXT("wrong pair stays visible"), Board.IsFaceUp(0) && Board.IsFaceUp(1));
	TestEqual(TEXT("wrong pair matches nothing"), Board.MatchedPairs, 0);

	TestTrue(TEXT("next tap clears the wrong pair"), Board.Flip(3));
	TestFalse(TEXT("cleared card is face down"), Board.IsFaceUp(0) || Board.IsFaceUp(1));
	TestTrue(TEXT("new first card is up"), Board.IsFaceUp(3));

	TestTrue(TEXT("matching partner opens"), Board.Flip(0));
	TestEqual(TEXT("match counts one pair"), Board.MatchedPairs, 1);
	TestTrue(TEXT("matched cards stay up"), Board.IsFaceUp(3) && Board.IsFaceUp(0));
	TestFalse(TEXT("matched card cannot be flipped again"), Board.Flip(3));
	TestEqual(TEXT("ignored tap does not count"), Board.Moves, 2);

	Board.Flip(1);
	Board.Flip(4);
	Board.Flip(2);
	Board.Flip(5);
	TestEqual(TEXT("all three pairs found"), Board.MatchedPairs, PairCount);
	TestTrue(TEXT("board reports solved"), Board.IsSolved());
	TestFalse(TEXT("solved board ignores taps"), Board.Flip(0));

	FBoard Second;
	Second.Reset(Deck);
	Second.Flip(1);
	Second.Flip(4);
	Second.Flip(0);
	Second.Flip(3);
	Second.Flip(2);
	Second.Flip(5);
	TestTrue(TEXT("pair order does not matter"), Second.IsSolved());
	TestEqual(TEXT("fewest moves for a clean board"), Second.Moves, 3);
	return true;
}
#endif
