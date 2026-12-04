#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "WS2EnemyHealTypes.generated.h"

/** A short cast at the actual world positions of a healer and the selected recipients. */
USTRUCT()
struct FWS2EnemyHealCue
{
	GENERATED_BODY()

	UPROPERTY() int32 Serial = 0;
	UPROPERTY() FVector_NetQuantize10 Source = FVector::ZeroVector;
	UPROPERTY() float StartedAt = 0.f;
	UPROPERTY() TArray<FVector_NetQuantize10> Recipients;
};

namespace WS2EnemyHeal
{
	inline constexpr int32 MaxCues = 6;
	inline constexpr int32 MaxRecipients = 4;
	inline constexpr float Life = 0.46f;
	inline constexpr float Amount = 12.f;
	inline constexpr float Radius = 260.f;
	inline constexpr float Cooldown = 2.8f;
}
