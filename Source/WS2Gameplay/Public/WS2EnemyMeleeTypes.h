#pragma once

#include "CoreMinimal.h"
#include "WS2EnemyMeleeTypes.generated.h"

UENUM()
enum class EWS2MeleeKind : uint8
{
	None,
	Runner,
	Walker
};

/** A locked capsule in arena coordinates, timed on the authority's world clock. */
USTRUCT()
struct FWS2MeleeCue
{
	GENERATED_BODY()

	UPROPERTY() int32 Serial = 0;
	UPROPERTY() EWS2MeleeKind Kind = EWS2MeleeKind::None;
	UPROPERTY() FVector2D Start = FVector2D::ZeroVector;
	UPROPERTY() FVector2D End = FVector2D::ZeroVector;
	UPROPERTY() float HalfWidth = 0.f;
	UPROPERTY() float StartedAt = 0.f;
	UPROPERTY() float ResolveAt = 0.f;
};
