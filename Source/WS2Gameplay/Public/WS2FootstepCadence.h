#pragma once

#include "CoreMinimal.h"
#include "WS2CharacterMotion.h"

/** A local-player cadence measured from accepted movement, in centimetres. */
struct FWS2FootstepCadence
{
	static constexpr float StepDistance = WS2CharacterMotion::StepDistance;
	float DistanceSinceStep = 0.f;
	double LastMovementTime = 0.0;

	void Reset()
	{
		DistanceSinceStep = 0.f;
		LastMovementTime = 0.0;
	}

	bool Advance(float Distance, double Now, float DeltaSeconds, bool bCanStep)
	{
		if (!bCanStep || DeltaSeconds <= 0.f || DeltaSeconds > 0.25f || Distance <= 0.01f)
		{
			Reset();
			return false;
		}
		if (LastMovementTime > 0.0 && Now - LastMovementTime > 0.30)
		{
			Reset();
		}
		LastMovementTime = Now;
		DistanceSinceStep += Distance;
		if (DistanceSinceStep < StepDistance)
		{
			return false;
		}
		DistanceSinceStep = FMath::Fmod(DistanceSinceStep, StepDistance);
		return true;
	}
};
