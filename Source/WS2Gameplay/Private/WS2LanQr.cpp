#include "WS2LanQr.h"
#include "Containers/StringConv.h"

namespace
{
	constexpr int32 QrSize = WS2LanQr::Size;
	constexpr int32 DataCodewords = 19;
	constexpr int32 EccCodewords = 7;
	constexpr int32 TotalCodewords = DataCodewords + EccCodewords;

	uint8 GfMultiply(uint8 X, uint8 Y)
	{
		uint8 Result = 0;
		for (int32 Bit = 7; Bit >= 0; --Bit)
		{
			Result = static_cast<uint8>((Result << 1) ^ ((Result & 0x80) ? 0x1D : 0));
			if ((Y >> Bit) & 1)
			{
				Result ^= X;
			}
		}
		return Result;
	}

	void ComputeEcc(const uint8* Data, int32 DataLength, uint8* OutEcc)
	{
		uint8 Divisor[EccCodewords] = {};
		Divisor[EccCodewords - 1] = 1;
		uint8 Root = 1;
		for (int32 Index = 0; Index < EccCodewords; ++Index)
		{
			for (int32 Slot = 0; Slot < EccCodewords; ++Slot)
			{
				Divisor[Slot] = GfMultiply(Divisor[Slot], Root);
				if (Slot + 1 < EccCodewords)
				{
					Divisor[Slot] ^= Divisor[Slot + 1];
				}
			}
			Root = GfMultiply(Root, 0x02);
		}
		FMemory::Memzero(OutEcc, EccCodewords);
		for (int32 Index = 0; Index < DataLength; ++Index)
		{
			const uint8 Factor = Data[Index] ^ OutEcc[0];
			for (int32 Slot = 0; Slot < EccCodewords - 1; ++Slot)
			{
				OutEcc[Slot] = OutEcc[Slot + 1];
			}
			OutEcc[EccCodewords - 1] = 0;
			for (int32 Slot = 0; Slot < EccCodewords; ++Slot)
			{
				OutEcc[Slot] ^= GfMultiply(Divisor[Slot], Factor);
			}
		}
	}
}

namespace WS2LanQr
{
	bool Build(const FString& Text, uint8 OutModules[Size][Size])
	{
		FTCHARToUTF8 Converter(*Text);
		const int32 Length = Converter.Length();
		if (Length <= 0 || Length > MaxBytes)
		{
			FMemory::Memzero(OutModules, Size * Size);
			return false;
		}

		uint8 Codewords[TotalCodewords] = {};
		int32 BitCount = 0;
		const auto PushBits = [&Codewords, &BitCount](uint32 Value, int32 Count)
		{
			for (int32 Bit = Count - 1; Bit >= 0; --Bit)
			{
				if ((Value >> Bit) & 1)
				{
					Codewords[BitCount >> 3] |= static_cast<uint8>(1 << (7 - (BitCount & 7)));
				}
				++BitCount;
			}
		};
		PushBits(0x4, 4); // byte mode
		PushBits(static_cast<uint32>(Length), 8);
		const uint8* Bytes = reinterpret_cast<const uint8*>(Converter.Get());
		for (int32 Index = 0; Index < Length; ++Index)
		{
			PushBits(Bytes[Index], 8);
		}
		// Terminator, byte alignment and alternating pad codewords.
		BitCount = FMath::Min(BitCount + 4, DataCodewords * 8);
		while ((BitCount & 7) != 0)
		{
			++BitCount;
		}
		int32 PadIndex = 0;
		while (BitCount < DataCodewords * 8)
		{
			PushBits((PadIndex++ % 2 == 0) ? 0xEC : 0x11, 8);
		}
		ComputeEcc(Codewords, DataCodewords, Codewords + DataCodewords);

		int8 Modules[Size][Size];
		bool Function[Size][Size];
		for (int32 Y = 0; Y < Size; ++Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				Modules[Y][X] = -1;
				Function[Y][X] = false;
			}
		}
		const auto SetFunction = [&Modules, &Function](int32 X, int32 Y, bool bDark)
		{
			Modules[Y][X] = bDark ? 1 : 0;
			Function[Y][X] = true;
		};
		// Finder patterns plus light separators.
		for (int32 Finder = 0; Finder < 3; ++Finder)
		{
			const int32 OriginX = Finder == 1 ? Size - 8 : 0;
			const int32 OriginY = Finder == 2 ? Size - 8 : 0;
			for (int32 Y = 0; Y < 8; ++Y)
			{
				for (int32 X = 0; X < 8; ++X)
				{
					SetFunction(OriginX + X, OriginY + Y, false);
				}
			}
			const int32 PatternX = Finder == 1 ? Size - 7 : 0;
			const int32 PatternY = Finder == 2 ? Size - 7 : 0;
			for (int32 Y = 0; Y < 7; ++Y)
			{
				for (int32 X = 0; X < 7; ++X)
				{
					const bool bDark = X == 0 || X == 6 || Y == 0 || Y == 6
						|| (X >= 2 && X <= 4 && Y >= 2 && Y <= 4);
					SetFunction(PatternX + X, PatternY + Y, bDark);
				}
			}
		}
		// Timing patterns.
		for (int32 Index = 8; Index <= 12; ++Index)
		{
			SetFunction(Index, 6, Index % 2 == 0);
			SetFunction(6, Index, Index % 2 == 0);
		}
		// Reserve format information areas and the fixed dark module.
		for (int32 Index = 0; Index <= 5; ++Index)
		{
			SetFunction(8, Index, false);
			SetFunction(Index, 8, false);
		}
		SetFunction(8, 7, false);
		SetFunction(8, 8, false);
		SetFunction(7, 8, false);
		for (int32 Index = 13; Index <= 20; ++Index)
		{
			SetFunction(Index, 8, false);
			SetFunction(8, Index, false);
		}
		SetFunction(8, 13, true);

		// Zigzag data placement, skipping timing column 6.
		int32 Placed = 0;
		for (int32 Right = Size - 1; Right >= 1; Right -= 2)
		{
			if (Right == 6)
			{
				Right = 5;
			}
			const bool bUpward = ((Right + 1) & 2) == 0;
			for (int32 Vertical = 0; Vertical < Size; ++Vertical)
			{
				const int32 Y = bUpward ? Size - 1 - Vertical : Vertical;
				for (int32 Column = 0; Column < 2; ++Column)
				{
					const int32 X = Right - Column;
					if (Function[Y][X])
					{
						continue;
					}
					bool bDark = false;
					if (Placed < TotalCodewords * 8)
					{
						bDark = ((Codewords[Placed >> 3] >> (7 - (Placed & 7))) & 1) != 0;
						++Placed;
					}
					if (((X + Y) % 2) == 0)
					{
						bDark = !bDark;
					}
					Modules[Y][X] = bDark ? 1 : 0;
				}
			}
		}
		// Format information: error correction L (01), mask 0 (000).
		const int32 FormatData = 1 << 3;
		int32 Remainder = FormatData;
		for (int32 Bit = 0; Bit < 10; ++Bit)
		{
			Remainder = (Remainder << 1) ^ ((Remainder >> 9) * 0x537);
		}
		const int32 FormatBits = ((FormatData << 10) | Remainder) ^ 0x5412;
		const auto FormatBit = [FormatBits](int32 Index) { return ((FormatBits >> Index) & 1) != 0; };
		for (int32 Index = 0; Index <= 5; ++Index)
		{
			SetFunction(8, Index, FormatBit(Index));
			SetFunction(Index, 8, FormatBit(Index));
		}
		SetFunction(8, 7, FormatBit(6));
		SetFunction(8, 8, FormatBit(7));
		SetFunction(7, 8, FormatBit(8));
		for (int32 Index = 9; Index < 15; ++Index)
		{
			SetFunction(14 - Index, 8, FormatBit(Index));
		}
		for (int32 Index = 0; Index < 8; ++Index)
		{
			SetFunction(Size - 1 - Index, 8, FormatBit(Index));
		}
		for (int32 Index = 8; Index < 15; ++Index)
		{
			SetFunction(8, Size - 15 + Index, FormatBit(Index));
		}
		SetFunction(8, Size - 8, true);

		for (int32 Y = 0; Y < Size; ++Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				OutModules[Y][X] = Modules[Y][X] > 0 ? 1 : 0;
			}
		}
		return true;
	}
}
