#pragma once

#include "CoreMinimal.h"

/**
 * Invite codes and links for internet co-op through a WS2 relay
 * (see Tools/ws2_relay.py). Pure helpers so UI, tests and tools agree on the
 * format; the in-game transport proxies live in WS2RelayTransport.
 */
namespace WS2NetRelay
{
	inline constexpr int32 CodeLength = 6;
	// Built-in default relay for internet co-op. The relay server in
	// Tools/ws2_relay_server.py runs with this endpoint; tests and operators
	// can override it with -ws2standardrelay=host:port.
	inline constexpr int32 StandardRelayPort = 26950;
	inline const TCHAR* StandardRelayEndpoint() { return TEXT("relay.wiesbaden-survivors2.de:26950"); }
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

	inline bool IsValidRelayHost(const FString& HostPart)
	{
		if (HostPart.IsEmpty() || HostPart.Len() > 253)
		{
			return false;
		}
		for (const TCHAR Ch : HostPart)
		{
			const bool bAllowed = FChar::IsAlnum(Ch) || Ch == TEXT('.') || Ch == TEXT('-') || Ch == TEXT('_');
			if (!bAllowed)
			{
				return false;
			}
		}
		return true;
	}

	inline FString FormatRelayEndpoint(const FString& Host, int32 Port)
	{
		return Host.IsEmpty() || Port <= 0 || Port > 65535 ? FString() : FString::Printf(TEXT("%s:%d"), *Host, Port);
	}

	inline bool IsLoopbackRelayHost(const FString& Host)
	{
		const FString Clean = Host.TrimStartAndEnd().ToLower();
		return Clean == TEXT("localhost") || Clean == TEXT("::1") || Clean.StartsWith(TEXT("127."));
	}

	inline FString BuildInviteLink(const FString& RelayHost, int32 RelayPort, const FString& Code)
	{
		const FString Normalized = NormalizeCode(Code);
		if (!IsValidRelayHost(RelayHost) || RelayPort <= 0 || RelayPort > 65535 || !IsValidCode(Normalized))
		{
			return FString();
		}
		return FString::Printf(TEXT("ws2-relay://%s@%s:%d"), *Normalized, *RelayHost, RelayPort);
	}

	enum class EReplyKind : uint8
	{
		None = 0,
		RegisterOk,
		JoinOk,
		ErrorCode,
		ErrorUnknown,
		ErrorHost,
		ErrorBusy,
		ErrorMalformed
	};

	/** Parses "host:port" (port defaults to 7780) or "host". */
	inline bool ParseRelayEndpoint(const FString& Input, FString& OutHost, int32& OutPort)
	{
		OutHost.Reset();
		OutPort = 0;
		FString Text = Input.TrimStartAndEnd();
		if (Text.StartsWith(TEXT("udp://"), ESearchCase::IgnoreCase))
		{
			Text = Text.Mid(6);
		}
		if (Text.IsEmpty())
		{
			return false;
		}
		FString HostPart;
		FString PortPart = TEXT("7780");
		int32 Colon = INDEX_NONE;
		if (Text.FindLastChar(TEXT(':'), Colon))
		{
			HostPart = Text.Left(Colon);
			PortPart = Text.Mid(Colon + 1);
		}
		else
		{
			HostPart = Text;
		}
		if (!IsValidRelayHost(HostPart) || !PortPart.IsNumeric())
		{
			return false;
		}
		const int32 Port = FCString::Atoi(*PortPart);
		if (Port <= 0 || Port > 65535)
		{
			return false;
		}
		OutHost = HostPart;
		OutPort = Port;
		return true;
	}

	/**
	 * Host endpoint that is advertised to guests: the configured public relay
	 * address if set, otherwise the connection endpoint. Accepts host, host:port
	 * (default 7780) and udp://host:port; the scheme is stripped from the result.
	 */
	inline bool ResolveAdvertisedRelayEndpoint(const FString& LocalServer, const FString& PublicServer, FString& OutHost, int32& OutPort)
	{
		OutHost.Reset();
		OutPort = 0;
		const FString PublicClean = PublicServer.TrimStartAndEnd();
		if (!PublicClean.IsEmpty())
		{
			return ParseRelayEndpoint(PublicClean, OutHost, OutPort);
		}
		return ParseRelayEndpoint(LocalServer, OutHost, OutPort);
	}

	inline FString CanonicalRelayEndpoint(const FString& Input)
	{
		FString Host;
		int32 Port = 0;
		return ParseRelayEndpoint(Input, Host, Port) ? FormatRelayEndpoint(Host, Port) : Input.TrimStartAndEnd();
	}

	inline bool IsSameRelayEndpoint(const FString& A, const FString& B)
	{
		FString HostA;
		int32 PortA = 0;
		FString HostB;
		int32 PortB = 0;
		return ParseRelayEndpoint(A, HostA, PortA) && ParseRelayEndpoint(B, HostB, PortB)
			&& PortA == PortB && HostA.Equals(HostB, ESearchCase::IgnoreCase);
	}

	struct FRelaySettings
	{
		FString ConnectionServer;
		FString PublicServer;
		bool bStandard = false;
		bool bValid = false;
	};

	/**
	 * Resolves the effective relay settings. Empty RELAY-SERVER and
	 * RELAY ÖFFENTLICH select the built-in standard relay. An explicit relay
	 * (server and/or public address) always wins over the standard relay.
	 */
	inline FRelaySettings ResolveRelaySettings(const FString& ConfiguredRelayServer, const FString& ConfiguredPublicServer,
		const FString& StandardServer = StandardRelayEndpoint())
	{
		FRelaySettings Out;
		const FString Server = ConfiguredRelayServer.TrimStartAndEnd();
		const FString Public = ConfiguredPublicServer.TrimStartAndEnd();
		if (Server.IsEmpty() && Public.IsEmpty())
		{
			FString Host;
			int32 Port = 0;
			if (ParseRelayEndpoint(StandardServer, Host, Port))
			{
				Out.ConnectionServer = FormatRelayEndpoint(Host, Port);
				Out.PublicServer = Out.ConnectionServer;
				Out.bStandard = true;
				Out.bValid = true;
			}
			return Out;
		}
		if (!Server.IsEmpty())
		{
			FString Host;
			int32 Port = 0;
			if (ParseRelayEndpoint(Server, Host, Port))
			{
				Out.ConnectionServer = FormatRelayEndpoint(Host, Port);
				if (!Public.IsEmpty())
				{
					FString PublicHost;
					int32 PublicPort = 0;
					if (!ParseRelayEndpoint(Public, PublicHost, PublicPort))
					{
						return Out;
					}
					Out.PublicServer = FormatRelayEndpoint(PublicHost, PublicPort);
				}
				else
				{
					Out.PublicServer = Out.ConnectionServer;
				}
				Out.bValid = true;
				return Out;
			}
			if (Public.IsEmpty())
			{
				return Out;
			}
		}
		FString PublicHost;
		int32 PublicPort = 0;
		if (ParseRelayEndpoint(Public, PublicHost, PublicPort))
		{
			Out.ConnectionServer = FormatRelayEndpoint(PublicHost, PublicPort);
			Out.PublicServer = Out.ConnectionServer;
			Out.bValid = true;
		}
		return Out;
	}

	inline FString BuildRegisterMessage(const FString& Code)
	{
		return FString::Printf(TEXT("WS2REG %s"), *NormalizeCode(Code));
	}

	inline FString BuildJoinMessage(const FString& Code)
	{
		return FString::Printf(TEXT("WS2JOIN %s"), *NormalizeCode(Code));
	}

	inline bool LooksLikeControlReply(const FString& Text)
	{
		return Text.StartsWith(TEXT("WS2REG-")) || Text.StartsWith(TEXT("WS2JOIN-")) || Text.StartsWith(TEXT("WS2ERR "));
	}

	inline EReplyKind ParseReply(const FString& InReply, FString& OutCode)
	{
		OutCode.Reset();
		const FString Reply = InReply.TrimStartAndEnd();
		TArray<FString> Parts;
		Reply.ParseIntoArrayWS(Parts);
		if (Parts.Num() == 0)
		{
			return EReplyKind::None;
		}
		if (Parts[0] == TEXT("WS2REG-OK") || Parts[0] == TEXT("WS2JOIN-OK"))
		{
			if (Parts.Num() < 2)
			{
				return EReplyKind::ErrorMalformed;
			}
			const FString Normalized = NormalizeCode(Parts[1]);
			if (!IsValidCode(Normalized))
			{
				return EReplyKind::ErrorMalformed;
			}
			OutCode = Normalized;
			return Parts[0] == TEXT("WS2REG-OK") ? EReplyKind::RegisterOk : EReplyKind::JoinOk;
		}
		if (Parts[0] == TEXT("WS2ERR"))
		{
			if (Parts.Num() >= 2 && Parts[1] == TEXT("code")) return EReplyKind::ErrorCode;
			if (Parts.Num() >= 2 && Parts[1] == TEXT("unknown")) return EReplyKind::ErrorUnknown;
			if (Parts.Num() >= 2 && Parts[1] == TEXT("host")) return EReplyKind::ErrorHost;
			if (Parts.Num() >= 2 && Parts[1] == TEXT("busy")) return EReplyKind::ErrorBusy;
			return EReplyKind::ErrorMalformed;
		}
		return EReplyKind::None;
	}

	inline FString ReplyErrorText(EReplyKind Kind)
	{
		switch (Kind)
		{
		case EReplyKind::ErrorCode: return TEXT("Relay lehnt den Code ab. Bitte erneut versuchen.");
		case EReplyKind::ErrorUnknown: return TEXT("Kein Host mit diesem Code im Relay gefunden.");
		case EReplyKind::ErrorHost: return TEXT("Der Host ist im Relay nicht mehr erreichbar.");
		case EReplyKind::ErrorBusy: return TEXT("Das Relay ist ausgelastet. Bitte später erneut versuchen oder LAN/eigenen Relay verwenden.");
		case EReplyKind::ErrorMalformed: return TEXT("Relay hat unerwartet geantwortet.");
		default: return FString();
		}
	}

	inline FString FormatStatusLine(const FString& Server, const FString& StateText)
	{
		return FString::Printf(TEXT("Relay: %s · %s"),
			Server.IsEmpty() ? TEXT("nicht eingerichtet (lokal/LAN moeglich)") : *CanonicalRelayEndpoint(Server),
			StateText.IsEmpty() ? TEXT("lokal/LAN aktiv") : *StateText);
	}

	inline FString FormatStandardStatusLine(const FString& Endpoint, const FString& StateText)
	{
		return FString::Printf(TEXT("Relay: Standard (%s) · %s"), *CanonicalRelayEndpoint(Endpoint),
			StateText.IsEmpty() ? TEXT("voreingestellt") : *StateText);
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
		if (!AddressPart.Split(TEXT(":"), &HostPart, &PortPart) || !IsValidRelayHost(HostPart) || PortPart.IsEmpty() || !PortPart.IsNumeric())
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
