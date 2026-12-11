#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "WS2CameraImpactTypes.generated.h"

// Ascending presentation priority, used when several impacts land in one frame.
UENUM()
enum class EWS2CameraImpactKind : uint8
{
	None,
	Kill,
	EliteHit,
	Critical,
	Ability,
	EliteDown,
	BossDown
};

struct FWS2PendingCameraImpact
{
	FVector2D ArenaPosition = FVector2D::ZeroVector;
	EWS2CameraImpactKind Kind = EWS2CameraImpactKind::None;
	// -1 means the impact is shared with every client (no specific shooter).
	int32 ShooterPlayerId = -1;

	void Offer(EWS2CameraImpactKind Candidate, const FVector2D& Position, int32 InShooterPlayerId = -1)
	{
		if (Candidate > Kind)
		{
			Kind = Candidate;
			ArenaPosition = Position;
			ShooterPlayerId = InShooterPlayerId;
		}
	}
};

USTRUCT()
struct FWS2CameraImpact
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize10 WorldOrigin = FVector::ZeroVector;
	UPROPERTY() int32 Sequence = 0;
	UPROPERTY() int32 RunSerial = 0;
	UPROPERTY() float ServerTime = 0.f;
	UPROPERTY() EWS2CameraImpactKind Kind = EWS2CameraImpactKind::None;
	// -1 means the impact is shared with every client (no specific shooter).
	UPROPERTY() int32 ShooterPlayerId = -1;
};
