#pragma once

#include "WS2CameraImpactTypes.h"

class UWorld;

namespace WS2CameraImpact
{
	struct FProfile
	{
		const TCHAR* Name;
		float Shake;
		float Punch;
		float Duration;
		float Range;
	};

	bool TraceEnabled();
	const TCHAR* Role(const UWorld& World);
	const FProfile& Profile(EWS2CameraImpactKind Kind);
	float DistanceScale(float Distance, const FProfile& Impact);
}
