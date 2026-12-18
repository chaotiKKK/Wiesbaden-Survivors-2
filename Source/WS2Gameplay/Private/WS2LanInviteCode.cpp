#include "WS2LanInviteCode.h"

#include "Interfaces/IPv4/IPv4Address.h"

namespace
{
	constexpr const TCHAR* InviteAlphabet = TEXT("0123456789ABCDEFGHJKMNPQRSTVWXYZ");
	constexpr uint8 InviteVersion = 1;

	uint8 Crc8(const uint8* Data, int32 Length)
	{
		uint8 Crc = 0;
		for (int32 Index = 0; Index < Length; ++Index)
		{
			Crc ^= Data[Index];
			for (int32 Bit = 0; Bit < 8; ++Bit)
			{
				Crc = (Crc & 0x80) ? static_cast<uint8>((Crc << 1) ^ 0x07) : static_cast<uint8>(Crc << 1);
			}
		}
		return Crc;
	}

	int32 SymbolValue(TCHAR Char)
	{
		if (Char == TEXT('O'))
		{
			Char = TEXT('0');
		}
		else if (Char == TEXT('I') || Char == TEXT('L'))
		{
			Char = TEXT('1');
		}
		for (int32 Index = 0; Index < 32; ++Index)
		{
			if (InviteAlphabet[Index] == Char)
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}
}

namespace WS2LanInviteCode
{
	FString Encode(const FString& HostIp, int32 Port)
	{
		FIPv4Address Parsed;
		if (Port <= 0 || Port > 65535 || !FIPv4Address::Parse(HostIp, Parsed) || Parsed.Value == 0)
		{
			return FString();
		}
		const uint8 Payload[7] = {
			InviteVersion,
			static_cast<uint8>(Parsed.A), static_cast<uint8>(Parsed.B),
			static_cast<uint8>(Parsed.C), static_cast<uint8>(Parsed.D),
			static_cast<uint8>((Port >> 8) & 0xFF), static_cast<uint8>(Port & 0xFF)
		};
		uint64 Value = (static_cast<uint64>(InviteVersion) << 56)
			| (static_cast<uint64>(Parsed.Value) << 24)
			| (static_cast<uint64>(Port) << 8)
			| static_cast<uint64>(Crc8(Payload, 7));
		TCHAR Chars[12];
		for (int32 Index = 11; Index >= 0; --Index)
		{
			Chars[Index] = InviteAlphabet[Value & 31];
			Value >>= 5;
		}
		FString Code;
		for (int32 Index = 0; Index < 12; ++Index)
		{
			if (Index == 4 || Index == 8)
			{
				Code.AppendChar(TEXT('-'));
			}
			Code.AppendChar(Chars[Index]);
		}
		return Code;
	}

	bool Decode(const FString& Code, FString& OutHostIp, int32& OutPort)
	{
		FString Compact = Code.TrimStartAndEnd();
		FString Upper;
		for (const TCHAR Char : Compact)
		{
			if (Char == TEXT('-') || Char == TEXT(' ') || Char == TEXT('\t') || Char == TEXT('_'))
			{
				continue;
			}
			Upper.AppendChar(FChar::ToUpper(Char));
		}
		if (Upper.StartsWith(TEXT("WS2")))
		{
			Upper.RightChopInline(3);
		}
		if (Upper.Len() != 12)
		{
			return false;
		}
		uint64 Value = 0;
		for (const TCHAR Char : Upper)
		{
			const int32 Symbol = SymbolValue(Char);
			if (Symbol == INDEX_NONE)
			{
				return false;
			}
			Value = (Value << 5) | static_cast<uint64>(Symbol);
		}
		const uint32 Version = static_cast<uint32>((Value >> 56) & 0xF);
		const uint32 Address = static_cast<uint32>((Value >> 24) & 0xFFFFFFFF);
		const int32 Port = static_cast<int32>((Value >> 8) & 0xFFFF);
		const uint8 Crc = static_cast<uint8>(Value & 0xFF);
		if (Version != InviteVersion || Port <= 0 || Address == 0)
		{
			return false;
		}
		const uint8 Payload[7] = {
			static_cast<uint8>(Version),
			static_cast<uint8>((Address >> 24) & 0xFF), static_cast<uint8>((Address >> 16) & 0xFF),
			static_cast<uint8>((Address >> 8) & 0xFF), static_cast<uint8>(Address & 0xFF),
			static_cast<uint8>((Port >> 8) & 0xFF), static_cast<uint8>(Port & 0xFF)
		};
		if (Crc8(Payload, 7) != Crc)
		{
			return false;
		}
		OutHostIp = FString::Printf(TEXT("%u.%u.%u.%u"),
			(Address >> 24) & 0xFF, (Address >> 16) & 0xFF, (Address >> 8) & 0xFF, Address & 0xFF);
		OutPort = Port;
		return true;
	}

	bool LooksLikeCode(const FString& Text)
	{
		const FString Trimmed = Text.TrimStartAndEnd();
		if (Trimmed.IsEmpty())
		{
			return false;
		}
		FString Upper;
		for (const TCHAR Char : Trimmed)
		{
			if (Char == TEXT('-') || Char == TEXT(' ') || Char == TEXT('\t') || Char == TEXT('_'))
			{
				continue;
			}
			Upper.AppendChar(FChar::ToUpper(Char));
		}
		if (Upper.StartsWith(TEXT("WS2")))
		{
			return true;
		}
		if (Upper.Contains(TEXT(".")) || Upper.Contains(TEXT(":")))
		{
			return false;
		}
		// Thirteen symbols would exceed the compact code, which is twelve
		// symbols after removing the optional prefix, dashes and spaces.
		return Upper.Len() == 12;
	}
}
