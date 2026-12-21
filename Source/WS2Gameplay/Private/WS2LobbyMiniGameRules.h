#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

/**
 * Rules of the optional waiting mini-game in the LAN lobby.
 *
 * It is a local memory game with three pairs. It touches no run state, sends
 * nothing over the network and grants no reward, so it cannot block start,
 * ready or chat, and it cannot give an economy advantage.
 */
namespace WS2LobbyMiniGame
{
	inline constexpr int32 CardCount = 6;
	inline constexpr int32 PairCount = CardCount / 2;

	enum class ESymbol : uint8
	{
		Rathaus = 0,
		Brunnen = 1,
		Rad = 2
	};

	/** Plain words avoid missing geometric-shape glyphs on Android fonts. */
	inline const TCHAR* SymbolLabel(uint8 Symbol)
	{
		switch (static_cast<ESymbol>(Symbol))
		{
		case ESymbol::Rathaus: return TEXT("RATHAUS");
		case ESymbol::Brunnen: return TEXT("BRUNNEN");
		case ESymbol::Rad: return TEXT("RAD");
		default: return TEXT("?");
		}
	}

	inline bool ValidDeck(const TArray<uint8>& Deck)
	{
		if (Deck.Num() != CardCount)
		{
			return false;
		}
		int32 Counts[PairCount] = { 0, 0, 0 };
		for (const uint8 Card : Deck)
		{
			if (Card >= PairCount)
			{
				return false;
			}
			++Counts[Card];
		}
		for (const int32 Count : Counts)
		{
			if (Count != 2)
			{
				return false;
			}
		}
		return true;
	}

	inline TArray<uint8> ShuffledDeck(uint32 Seed)
	{
		TArray<uint8> Deck;
		Deck.Reserve(CardCount);
		for (int32 Pair = 0; Pair < PairCount; ++Pair)
		{
			Deck.Add(static_cast<uint8>(Pair));
			Deck.Add(static_cast<uint8>(Pair));
		}
		FRandomStream Stream(static_cast<int32>(Seed));
		for (int32 Index = Deck.Num() - 1; Index > 0; --Index)
		{
			Deck.Swap(Index, Stream.RandRange(0, Index));
		}
		return Deck;
	}

	struct FBoard
	{
		TArray<uint8> Cards;
		TArray<bool> Revealed;
		TArray<bool> Matched;
		int32 First = INDEX_NONE;
		int32 Second = INDEX_NONE;
		int32 MatchedPairs = 0;
		int32 Moves = 0;

		void Reset(const TArray<uint8>& Deck)
		{
			Cards = Deck;
			Revealed.Init(false, Cards.Num());
			Matched.Init(false, Cards.Num());
			First = INDEX_NONE;
			Second = INDEX_NONE;
			MatchedPairs = 0;
			Moves = 0;
		}

		bool IsSolved() const
		{
			return MatchedPairs == PairCount;
		}

		bool IsFaceUp(int32 Index) const
		{
			return Matched.IsValidIndex(Index) && (Matched[Index] || Revealed[Index]);
		}

		/** Reveals one card. Returns false when the tap changes nothing. */
		bool Flip(int32 Index)
		{
			if (!Cards.IsValidIndex(Index) || Matched[Index] || Revealed[Index] || IsSolved())
			{
				return false;
			}

			// A wrong pair stays visible until the next tap; that tap puts both
			// cards face down again before it reveals the new one.
			if (First != INDEX_NONE && Second != INDEX_NONE)
			{
				Revealed[First] = false;
				Revealed[Second] = false;
				First = INDEX_NONE;
				Second = INDEX_NONE;
			}

			Revealed[Index] = true;
			if (First == INDEX_NONE)
			{
				First = Index;
				return true;
			}

			Second = Index;
			++Moves;
			if (Cards[First] == Cards[Second])
			{
				Matched[First] = true;
				Matched[Second] = true;
				++MatchedPairs;
				First = INDEX_NONE;
				Second = INDEX_NONE;
			}
			return true;
		}
	};
}
