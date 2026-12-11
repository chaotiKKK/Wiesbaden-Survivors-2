#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "WS2PlayerState.generated.h"

/** Per-player identity for LAN co-op. The run itself lives in AWS2GameState. */
UCLASS()
class WS2GAMEPLAY_API AWS2PlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AWS2PlayerState();

	UPROPERTY(Replicated)
	int32 Slot = 0;

	UPROPERTY(Replicated)
	FString HeroId;

	UPROPERTY(Replicated)
	FString HeroName;

	/** The owning player changes this through the server controller only. */
	UPROPERTY(Replicated)
	bool bLobbyReady = false;

	FString JoinHeroId;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
