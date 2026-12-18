#pragma once

#include "CoreMinimal.h"

/**
 * Invite codes and links for internet co-op through a WS2 relay
 * (see Tools/ws2_relay.py). Pure helpers so UI, tests and tools agree on the
 * format; the relay transport itself lives outside the game build.
 */
namespace WS2NetRelay
{
	inline constexpr int32 CodeLength = 6;
	// Unambiguous alphabet: no 0/O, 1/I/L.
	inline const TCHAR* CodeAlphabet() { return TEXT("ABCDEFGHJKMNPQRSTUVWXYZ23456789"); }

	inline FString NormalizeCode(const FString& Input)
	{
		FString Out;
		const FString Alphabet = CodeAlphabet();
		for (const TCHAR Ch : Input)
		{
			const TCHAR Upper = FChar::ToUpper(Ch);
			if (Alphabet.Contains(FString(1, &Upper)))
			{
				Out.AppendChar(Upper);
			}
			if (Out.Len() >= CodeLength)
			{
				break;
			}
		}
		return Out;
	}

	inline bool IsValidCode(const FString& Code)
	{
		return Code.Len() == CodeLength && NormalizeCode(Code).Equals(Code, ESearchCase::CaseSensitive);
	}

	/** Deterministic six-character code, e.g. derived from a run seed. */
	inline FString GenerateCode(uint32 Seed)
	{
		const FString Alphabet = CodeAlphabet();
		const int32 Base = Alphabet.Len();
		FString Out;
		uint32 State = Seed == 0 ? 0xA5A5F00Du : Seed;
		for (int32 i = 0; i < CodeLength; ++i)
		{
			State = State * 1664525u + 1013904223u;
			Out.AppendChar(Alphabet[(State >> 16) % Base]);
		}
		return Out;
	}

	inline FString BuildInviteLink(const FString& RelayHost, int32 RelayPort, const FString& Code)
	{
		const FString Normalized = NormalizeCode(Code);
		if (RelayHost.IsEmpty() || RelayPort <= 0 || !IsValidCode(Normalized))
		{
			return FString();
		}
		return FString::Printf(TEXT("ws2-relay://%s@%s:%d"), *Normalized, *RelayHost, RelayPort);
	}

	inline bool ParseInviteLink(const FString& Link, FString& OutHost, int32& OutPort, FString& OutCode)
	{
		OutHost.Reset();
		OutPort = 0;
		OutCode.Reset();
		if (!Link.StartsWith(TEXT("ws2-relay://"), ESearchCase::IgnoreCase))
		{
			return false;
		}
		const FString Rest = Link.Mid(12);
		FString CodePart;
		FString AddressPart;
		if (!Rest.Split(TEXT("@"), &CodePart, &AddressPart))
		{
			return false;
		}
		FString HostPart;
		FString PortPart;
		if (!AddressPart.Split(TEXT(":"), &HostPart, &PortPart) || HostPart.IsEmpty() || PortPart.IsEmpty() || !PortPart.IsNumeric())
		{
			return false;
		}
		const int32 Port = FCString::Atoi(*PortPart);
		const FString Normalized = NormalizeCode(CodePart);
		if (Port <= 0 || Port > 65535 || !IsValidCode(Normalized))
		{
			return false;
		}
		OutHost = HostPart;
		OutPort = Port;
		OutCode = Normalized;
		return true;
	}
}
