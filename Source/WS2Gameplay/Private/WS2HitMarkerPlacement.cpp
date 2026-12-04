#include "WS2HitMarkerPlacement.h"

WS2HitMarkerPlacement::FBarPlacement WS2HitMarkerPlacement::Place(const FVector& Reference,
	const FVector& Camera, double TopZ, double Depth)
{
	if (!FMath::IsFinite(Reference.X) || !FMath::IsFinite(Reference.Y) || !FMath::IsFinite(Reference.Z))
	{
		return {FVector::ZeroVector, 0.0};
	}

	const double HalfDepth = FMath::IsFinite(Depth) && Depth > 0.0 ? Depth * 0.5 : 0.0;
	const auto CenterZ = [HalfDepth](double PlaneZ)
	{
		const double Center = PlaneZ - HalfDepth;
		return FMath::IsFinite(Center) ? Center : PlaneZ;
	};
	const FBarPlacement AtReference{FVector(Reference.X, Reference.Y, CenterZ(Reference.Z)), 1.0};
	if (!FMath::IsFinite(TopZ))
	{
		return AtReference;
	}
	if (Camera == FVector::ZeroVector)
	{
		return {FVector(Reference.X, Reference.Y, CenterZ(TopZ)), 1.0};
	}

	constexpr double CameraClearance = 24.0;
	const double ReferenceDistance = Camera.Z - Reference.Z;
	const double TargetDistance = Camera.Z - TopZ;
	if (!FMath::IsFinite(Camera.X) || !FMath::IsFinite(Camera.Y) ||
		!FMath::IsFinite(ReferenceDistance) || ReferenceDistance < CameraClearance ||
		!FMath::IsFinite(TargetDistance) || TargetDistance < CameraClearance)
	{
		return AtReference;
	}

	const double Scale = TargetDistance / ReferenceDistance;
	const double X = Camera.X + (Reference.X - Camera.X) * Scale;
	const double Y = Camera.Y + (Reference.Y - Camera.Y) * Scale;
	if (!FMath::IsFinite(Scale) || !FMath::IsFinite(X) || !FMath::IsFinite(Y))
	{
		return AtReference;
	}
	return {FVector(X, Y, CenterZ(TopZ)), Scale};
}
