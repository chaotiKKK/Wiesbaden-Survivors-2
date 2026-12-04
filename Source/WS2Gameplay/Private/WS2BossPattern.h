#pragma once

#include "CoreMinimal.h"
#include "WS2RunState.h"

namespace WS2
{
	struct FBossPhase;

	struct FBossAttackShot
	{
		FVector2D Direction = FVector2D::ZeroVector;
		float Speed = 0.f;
		float Damage = 0.f;
		float Radius = 0.f;
	};

	struct FBossAttackPattern
	{
		EWS2BossWarningStyle Style = EWS2BossWarningStyle::Fan;
		TArray<FBossAttackShot, TInlineAllocator<40>> Shots;
		float WarningSeconds = 0.f;
		bool bCharge = false;
	};

	/** Builds the warning and release geometry from the same committed attack. Scatter points are offsets from the boss. */
	FBossAttackPattern BuildBossAttackPattern(const FBossPhase& Phase, const FVector2D& Aim, float Rotation,
		TConstArrayView<FVector2D> Scatter);
}
