#pragma once

#include "CoreMinimal.h"
#include "WS2ShooterTypes.generated.h"

/** Locked bolt lane or burst direction in arena coordinates, timed on the server world clock. */
USTRUCT()
struct FWS2ShooterCue
{
	GENERATED_BODY()

	UPROPERTY() int32 Serial = 0;
	UPROPERTY() FVector2D Start = FVector2D::ZeroVector;
	UPROPERTY() FVector2D End = FVector2D::ZeroVector;
	UPROPERTY() float StartedAt = 0.f;
	UPROPERTY() float FireAt = 0.f;
	UPROPERTY() bool bSpitter = false;
	UPROPERTY() uint8 BurstCount = 0;
};

/** The locked ground target and timing also drive the shell's local flight animation. */
USTRUCT()
struct FWS2MortarCue
{
	GENERATED_BODY()

	UPROPERTY() int32 Serial = 0;
	UPROPERTY() FVector2D Start = FVector2D::ZeroVector;
	UPROPERTY() FVector2D Target = FVector2D::ZeroVector;
	UPROPERTY() double StartedAt = 0.0;
	UPROPERTY() double LaunchAt = 0.0;
	UPROPERTY() double ImpactAt = 0.0;
	UPROPERTY() float Radius = 0.f;
	UPROPERTY() bool bLaunched = false;
	UPROPERTY() bool bImpacted = false;
};
