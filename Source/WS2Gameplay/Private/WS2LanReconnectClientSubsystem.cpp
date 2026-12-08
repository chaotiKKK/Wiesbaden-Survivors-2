#include "WS2LanReconnectClientSubsystem.h"
#include "WS2SaveGame.h"

#include "Engine/NetConnection.h"
#include "IPAddress.h"

namespace
{
	TOptional<FIPv4Endpoint> GetPeerEndpoint(UNetConnection* Connection)
	{
		const TSharedPtr<const FInternetAddr> Address = Connection ? Connection->GetRemoteAddr() : nullptr;
		if (!Address || !Address->IsValid() || Address->GetPort() <= 0 || Address->GetPort() > MAX_uint16)
		{
			return {};
		}
		const TArray<uint8> Bytes = Address->GetRawIp();
		constexpr uint8 MappedPrefix[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 255 };
		const bool bMappedIPv4 = Bytes.Num() == 16 && FMemory::Memcmp(Bytes.GetData(), MappedPrefix, sizeof(MappedPrefix)) == 0;
		if (Bytes.Num() != 4 && !bMappedIPv4)
		{
			return {};
		}
		const int32 Offset = bMappedIPv4 ? 12 : 0;
		return FIPv4Endpoint(FIPv4Address(Bytes[Offset], Bytes[Offset + 1], Bytes[Offset + 2], Bytes[Offset + 3]),
			static_cast<uint16>(Address->GetPort()));
	}
}

FString UWS2LanReconnectClientSubsystem::GetAddress() const
{
	return Ticket.IsSet() ? Ticket->Endpoint.ToString() : FString();
}

bool UWS2LanReconnectClientSubsystem::BeginAttempt(const FString& Address)
{
	bAttemptPending = Ticket.IsSet() && Ticket->Endpoint.ToString() == Address;
	if (!bAttemptPending)
	{
		Ticket.Reset();
	}
	return bAttemptPending;
}

const FString* UWS2LanReconnectClientSubsystem::GetClaimToken(UNetConnection* Connection, const FGuid& RunId) const
{
	const TOptional<FIPv4Endpoint> Endpoint = GetPeerEndpoint(Connection);
	return bAttemptPending && Ticket.IsSet() && Endpoint.IsSet()
		&& Endpoint.GetValue() == Ticket->Endpoint && RunId == Ticket->RunId ? &Ticket->Token : nullptr;
}

void UWS2LanReconnectClientSubsystem::Remember(UNetConnection* Connection, const FGuid& RunId, const FString& Token)
{
	const TOptional<FIPv4Endpoint> Endpoint = GetPeerEndpoint(Connection);
	if (!Endpoint.IsSet() || !RunId.IsValid() || Token.Len() != 32)
	{
		return;
	}
	for (const TCHAR Char : Token)
	{
		if ((Char < TEXT('0') || Char > TEXT('9')) && (Char < TEXT('A') || Char > TEXT('F')))
		{
			return;
		}
	}
	Ticket = FTicket{Endpoint.GetValue(), RunId, Token};
}

bool UWS2LanReconnectClientSubsystem::CompleteAttempt(bool bRestored)
{
	if (!bAttemptPending)
	{
		return false;
	}
	bAttemptPending = false;
	if (!bRestored)
	{
		Ticket.Reset();
	}
	return true;
}

void UWS2LanReconnectClientSubsystem::HoldLanContinuation(UWS2SoloCheckpoint* Save)
{
	PendingLanContinuation = Save;
}

UWS2SoloCheckpoint* UWS2LanReconnectClientSubsystem::TakeLanContinuation()
{
	UWS2SoloCheckpoint* Save = PendingLanContinuation;
	PendingLanContinuation = nullptr;
	return Save;
}

void UWS2LanReconnectClientSubsystem::Clear()
{
	Ticket.Reset();
	bAttemptPending = false;
}
