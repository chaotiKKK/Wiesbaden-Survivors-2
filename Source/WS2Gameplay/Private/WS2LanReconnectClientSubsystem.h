#pragma once

#include "CoreMinimal.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WS2LanReconnectClientSubsystem.generated.h"

class UNetConnection;
class UWS2SoloCheckpoint;

// Holds only the local player's most recent LAN ticket. Never a saved or reflected field.
UCLASS()
class UWS2LanReconnectClientSubsystem final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	FString GetAddress() const;
	bool BeginAttempt(const FString& Address);
	const FString* GetClaimToken(UNetConnection* Connection, const FGuid& RunId) const;
	void Remember(UNetConnection* Connection, const FGuid& RunId, const FString& Token);
	bool CompleteAttempt(bool bRestored);
	void Clear();
	void HoldLanContinuation(UWS2SoloCheckpoint* Save);
	UWS2SoloCheckpoint* TakeLanContinuation();

private:
	struct FTicket
	{
		FIPv4Endpoint Endpoint;
		FGuid RunId;
		FString Token;
	};

	UPROPERTY(Transient)
	TObjectPtr<UWS2SoloCheckpoint> PendingLanContinuation;

	TOptional<FTicket> Ticket;
	bool bAttemptPending = false;
};
