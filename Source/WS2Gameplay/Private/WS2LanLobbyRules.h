#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Interfaces/IPv4/IPv4Address.h"

namespace WS2LanLobbyRules
{
	constexpr int32 MaxLanHosts = 6;

	struct FLanHost
	{
		FString Address;
		FString Arena;
	};

	// Discovery replies are untrusted LAN input; accept only a complete, routable
	// IPv4 endpoint and ignore malformed or loopback advertisements.
	inline bool ParseDiscoveryReply(const FString& Reply, FString& OutHostIp, int32& OutPort, FString& OutArena)
	{
		const FString Prefix(TEXT("WS2_HOST_V1"));
		if (!Reply.StartsWith(Prefix))
		{
			return false;
		}
		TArray<FString> Parts;
		Reply.Mid(Prefix.Len()).TrimStartAndEnd().ParseIntoArrayWS(Parts);
		if (Parts.Num() < 2 || Parts[1].IsEmpty())
		{
			return false;
		}
		for (const TCHAR Char : Parts[1])
		{
			if (Char < TEXT('0') || Char > TEXT('9'))
			{
				return false;
			}
		}
		FIPv4Address Parsed;
		const int32 Port = FCString::Atoi(*Parts[1]);
		if (Port <= 0 || Port > 65535 || !FIPv4Address::Parse(Parts[0], Parsed)
			|| Parsed.A == 0 || Parsed.A == 127 || Parsed.A >= 224)
		{
			return false;
		}
		OutHostIp = Parts[0];
		OutPort = Port;
		OutArena = Parts.Num() > 2 ? Parts[2] : FString();
		return true;
	}

	inline FString TrimJoinInput(const FString& Raw)
	{
		return Raw.TrimStartAndEnd();
	}

	inline FString FormatLanHostLabel(const FString& Address, const FString& ArenaName)
	{
		const FString CleanAddress = Address.TrimStartAndEnd();
		const FString CleanArena = ArenaName.TrimStartAndEnd();
		const FString DisplayArena = CleanArena.IsEmpty() ? FString(TEXT("Wiesbaden")) : CleanArena;
		return FString::Printf(TEXT("BEITRETEN  %s  ·  %s"), *CleanAddress, *DisplayArena);
	}

	inline FString FormatLanHostAccessibleLabel(const FString& Address, const FString& ArenaName)
	{
		const FString CleanAddress = Address.TrimStartAndEnd();
		const FString CleanArena = ArenaName.TrimStartAndEnd();
		const FString DisplayArena = CleanArena.IsEmpty() ? FString(TEXT("Wiesbaden")) : CleanArena;
		return FString::Printf(TEXT("LAN-Runde %s beitreten, Arena %s"), *CleanAddress, *DisplayArena);
	}

	inline FString FormatLanHostHeading(int32 HostCount)
	{
		return FString::Printf(TEXT("LAN-RUNDEN IN DER NÄHE  ·  %d"), FMath::Max(0, HostCount));
	}

	inline const TCHAR* LanSearchButtonLabel(bool bSearching)
	{
		return bSearching ? TEXT("SUCHE LÄUFT …") : TEXT("LAN SUCHEN");
	}

	inline FString FormatLocalLanHint(const FString& InviteCode, const FString& Address)
	{
		const FString Code = InviteCode.TrimStartAndEnd();
		const FString CleanAddress = Address.TrimStartAndEnd();
		if (Code.IsEmpty() && CleanAddress.IsEmpty())
		{
			return TEXT("DEIN LAN-ZUGANG  ·  Code und Adresse erscheinen nach dem Start des Hosts.");
		}
		if (Code.IsEmpty())
		{
			return FString::Printf(TEXT("DEIN LAN-ZUGANG  ·  %s"), *CleanAddress);
		}
		if (CleanAddress.IsEmpty())
		{
			return FString::Printf(TEXT("DEIN LAN-ZUGANG  ·  Code %s"), *Code);
		}
		return FString::Printf(TEXT("DEIN LAN-ZUGANG  ·  Code %s  ·  %s"), *Code, *CleanAddress);
	}

	// Adds a discovered host once, keeps the list sorted and bounded.
	inline bool AddDiscoveredHost(TArray<FLanHost>& Hosts, const FString& HostIp, int32 Port, const FString& Arena)
	{
		if (HostIp.IsEmpty() || Port <= 0 || Port > 65535)
		{
			return false;
		}
		const FString Address = FString::Printf(TEXT("%s:%d"), *HostIp, Port);
		for (const FLanHost& Host : Hosts)
		{
			if (Host.Address == Address)
			{
				return false;
			}
		}
		if (Hosts.Num() >= MaxLanHosts)
		{
			return false;
		}
		FLanHost& Added = Hosts.AddDefaulted_GetRef();
		Added.Address = Address;
		Added.Arena = Arena.TrimStartAndEnd();
		Hosts.Sort([](const FLanHost& Left, const FLanHost& Right)
		{
			return Left.Address < Right.Address;
		});
		return true;
	}

	// This decision runs on the authoritative controller, never on a client.
	// bAllReady must be true when every connected player has marked ready.
	inline bool CanStart(bool bIsLocalController, ENetMode NetMode, bool bRunStarted, int32 Players, bool bAllReady)
	{
		return bIsLocalController && NetMode == NM_ListenServer && !bRunStarted && Players >= 2 && bAllReady;
	}

	// A choice cannot bypass the actual match mode or mutate an active run.
	inline bool CanChooseBrandmauerHero(bool bAuthority, bool bMod, bool bStarted, bool bFinished,
		bool bWorldReady, const FString& HeroId)
	{
		return bAuthority && bMod && !bStarted && !bFinished && bWorldReady &&
			(HeroId == TEXT("brandmauer_afd") || HeroId == TEXT("brandmauer_cdu"));
	}

	// Server-authoritative: true only when at least one player and all of them are ready.
	inline bool AllPlayersReady(const TArray<bool>& ReadyStates)
	{
		if (ReadyStates.Num() == 0)
		{
			return false;
		}
		for (bool bReady : ReadyStates)
		{
			if (!bReady)
			{
				return false;
			}
		}
		return true;
	}

	// Number of ready players; used for UI counters and host gating.
	inline int32 CountReady(const TArray<bool>& ReadyStates)
	{
		int32 Count = 0;
		for (bool bReady : ReadyStates)
		{
			if (bReady) { ++Count; }
		}
		return Count;
	}

	inline const TCHAR* ConnectionQualityLabel(int32 PingMs)
	{
		if (PingMs <= 0) { return TEXT("unbekannt"); }
		if (PingMs <= 60) { return TEXT("gut"); }
		if (PingMs <= 140) { return TEXT("mittel"); }
		return TEXT("schlecht");
	}

	inline FString FormatReadySummary(int32 Ready, int32 Total)
	{
		return FString::Printf(TEXT("%d/%d bereit"), FMath::Max(0, Ready), FMath::Max(1, Total));
	}

	inline FString FormatLobbySettings(const FString& Arena, bool bFusion, int32 Players, int32 MaxPlayers, bool bConfirmed)
	{
		return FString::Printf(TEXT("Arena %s · Waffenfusion %s · %d/%d Spieler · Einstellungen %s"),
			Arena.IsEmpty() ? TEXT("-") : *Arena, bFusion ? TEXT("AN") : TEXT("AUS"),
			FMath::Max(0, Players), FMath::Max(1, MaxPlayers), bConfirmed ? TEXT("bestätigt") : TEXT("noch nicht bestätigt"));
	}

	inline FString FormatRosterLine(const FString& Name, const FString& Hero, bool bReady, bool bHost, int32 PingMs)
	{
		const FString Connection = bHost ? FString(TEXT("Host"))
			: FString::Printf(TEXT("Verbindung %s (%d ms)"), ConnectionQualityLabel(PingMs), FMath::Max(0, PingMs));
		return FString::Printf(TEXT("%s · %s · %s · %s"),
			Name.IsEmpty() ? TEXT("-") : *Name, Hero.IsEmpty() ? TEXT("-") : *Hero,
			bReady ? TEXT("BEREIT") : TEXT("NICHT BEREIT"), *Connection);
	}
}
