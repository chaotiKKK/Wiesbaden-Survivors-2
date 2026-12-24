#pragma once

#include "CoreMinimal.h"

namespace WS2Sightlines
{
	/** True when the roof box lies between the camera and any probe of the subject. */
	inline bool ObscuresSubject(const FBox& Roof, const FVector& View, const FBox& Subject)
	{
		if (!Subject.IsValid || View.Z <= Roof.Max.Z || Subject.Min.Z >= Roof.Max.Z)
		{
			return false;
		}

		// Inset the probes from the bounding-box corners so an empty corner
		// of a turned boss doesn't unnecessarily collapse a nearby roof.
		const FVector Center = Subject.GetCenter();
		const FVector Extent = Subject.GetExtent();
		const FVector Probes[] = {
			Center,
			Center + FVector(Extent.X * 0.72, 0.0, -Extent.Z * 0.16),
			Center + FVector(-Extent.X * 0.72, 0.0, -Extent.Z * 0.16),
			Center + FVector(0.0, Extent.Y * 0.72, -Extent.Z * 0.16),
			Center + FVector(0.0, -Extent.Y * 0.72, -Extent.Z * 0.16),
		};
		for (const FVector& Probe : Probes)
		{
			if (FMath::LineBoxIntersection(Roof, View, Probe, Probe - View))
			{
				return true;
			}
		}
		return false;
	}

	/** Current cutaway visibility: 0 = full height, 1 = fully lowered. */
	inline float AdvanceOpen(float Previous, bool bShouldOpen, float DeltaSeconds, float OpenSeconds, float RestoreSeconds)
	{
		return bShouldOpen
			? FMath::Min(1.f, Previous + DeltaSeconds / OpenSeconds)
			: FMath::Max(0.f, Previous - DeltaSeconds / RestoreSeconds);
	}

	/** Softly lowered world height for the shared occluder cutaway. */
	inline double LoweredHeight(double FullHeight, double Open, double CutawayHeight)
	{
		const double Fraction = FMath::SmoothStep(0.0, 1.0, FMath::Clamp(Open, 0.0, 1.0));
		return FMath::Lerp(FullHeight, CutawayHeight, Fraction);
	}
}
