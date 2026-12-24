#pragma once

#include "CoreMinimal.h"

/**
 * Readable floor sign for the special enemy roles. Each role has its own shape
 * and colour so the marker still works for players who cannot tell the colours
 * apart. The marker sits outside the rendered body and the status ring so both
 * stay readable next to each other.
 */
enum class EWS2EnemyRoleMarker : uint8
{
	None = 0,
	Shooter,
	Spitter,
	Mortar,
	Healer,
	Summoner,
	Count
};

namespace WS2EnemyRoleMarker
{
	/** Shape of one flat ground bar relative to the enemy centre. */
	struct FBar
	{
		/** Centre offset from the enemy world position in centimetres. */
		FVector2D Offset = FVector2D::ZeroVector;
		/** Yaw of the bar's long axis in degrees. */
		double Yaw = 0.0;
		/** Length of the long axis in centimetres. */
		double Length = 0.0;
		/** Width of the short axis in centimetres. */
		double Width = 0.0;
	};

	WS2GAMEPLAY_API EWS2EnemyRoleMarker ForId(const FString& EnemyId);
	/** Role from a replicated definition index. Cached per database size. */
	WS2GAMEPLAY_API EWS2EnemyRoleMarker ForDefIndex(int32 DefIndex);
	WS2GAMEPLAY_API FLinearColor Color(EWS2EnemyRoleMarker Role);
	WS2GAMEPLAY_API const TCHAR* Label(EWS2EnemyRoleMarker Role);
	/** Higher value draws the off-screen arrow earlier. 0 for no role. */
	WS2GAMEPLAY_API int32 Priority(EWS2EnemyRoleMarker Role);
	/** Builds the full floor shape; Spin rotates the complete sign. */
	/** Builds the floor sign around the body. MinClearRadius is an optional outer
	 *  clearance (for example an elite aura) that the sign must stay outside of. */
	WS2GAMEPLAY_API void BuildBars(EWS2EnemyRoleMarker Role, float Radius, double Spin, TArray<FBar>& OutBars,
		float MinClearRadius = 0.f);
}
