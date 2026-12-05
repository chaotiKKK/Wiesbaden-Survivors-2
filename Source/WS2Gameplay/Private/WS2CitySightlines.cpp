#include "WS2Arena.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2CameraImpact.h"
#include "WS2PackageTrace.h"

namespace
{
	constexpr float OpenSeconds = 0.08f;
	constexpr float RestoreSeconds = 0.22f;
	constexpr double HoldSeconds = 0.16;
	constexpr double CutawayHeight = 18.0;
	constexpr float LoweredThreshold = 0.65f;

	bool UseLegacySightlines()
	{
		static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacycitysightlines"));
		return bLegacy;
	}

	bool TraceSightlines()
	{
		static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2citysightlinetrace"));
		return bTrace;
	}

	bool ObscuresSubject(const FBox& Roof, const FVector& View, const FBox& Subject)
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

	double VisibleHeight(const UStaticMeshComponent& Mesh, const FBox& FullBounds, const FVector& FullScale)
	{
		return FullBounds.GetSize().Z * Mesh.GetRelativeScale3D().Z / FullScale.Z;
	}

	bool StillBlocksCenter(const AWS2Arena& Arena, const AWS2Arena::FBlock& Block)
	{
		FVector2D Center = (Block.Min + Block.Max) * 0.5;
		return Arena.ResolveCircle(Center, 1.f);
	}

	void TraceRoof(const AWS2Arena& Arena, const TCHAR* State, int32 SubjectIndex, int32 RoofIndex,
		const FBox& FullBounds, double Height)
	{
		const AWS2Arena::FBlock& Block = Arena.Blocks[RoofIndex];
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CITY SIGHTLINE role=%s state=%s subject=%d roof=%d height=%.1f full=%.1f collision=%d footprint=(%.1f,%.1f,%.1f,%.1f)"),
			WS2CameraImpact::Role(*Arena.GetWorld()), State, SubjectIndex, RoofIndex, Height,
			FullBounds.GetSize().Z, StillBlocksCenter(Arena, Block) ? 1 : 0,
			Block.Min.X, Block.Min.Y, Block.Max.X, Block.Max.Y));
	}
}

void AWS2Arena::RememberCityRoof(UStaticMeshComponent& Mesh, int32 BlockIndex)
{
	if (GetNetMode() == NM_DedicatedServer || !Blocks.IsValidIndex(BlockIndex) || !Mesh.GetStaticMesh())
	{
		return;
	}

	const FBox FullBounds = Mesh.GetStaticMesh()->GetBoundingBox().TransformBy(Mesh.GetComponentTransform());
	const FVector FullScale = Mesh.GetRelativeScale3D();
	if (FullBounds.IsValid && FullBounds.GetSize().Z > CutawayHeight && FullScale.Z > UE_SMALL_NUMBER)
	{
		FCityRoofSightline& Roof = CityRoofSightlines.AddDefaulted_GetRef();
		Roof.Mesh = &Mesh;
		Roof.FullBounds = FullBounds;
		Roof.FullScale = FullScale;
		Roof.BlockIndex = BlockIndex;
	}
}

void AWS2Arena::UpdateCitySightlines(const FVector& View, TConstArrayView<FBox> Subjects, float DeltaSeconds)
{
	if (CityRoofSightlines.IsEmpty())
	{
		return;
	}

	const double Now = FPlatformTime::Seconds();
	const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.10f);
	const bool bValidView = !View.ContainsNaN() && !View.IsNearlyZero();
	const bool bLegacy = UseLegacySightlines();
	const bool bTrace = TraceSightlines();

	for (FCityRoofSightline& Roof : CityRoofSightlines)
	{
		UStaticMeshComponent* Mesh = Roof.Mesh.Get();
		if (!Mesh)
		{
			continue;
		}

		int32 SubjectIndex = INDEX_NONE;
		if (bValidView)
		{
			for (int32 Index = 0; Index < Subjects.Num(); ++Index)
			{
				if (ObscuresSubject(Roof.FullBounds, View, Subjects[Index]))
				{
					SubjectIndex = Index;
					break;
				}
			}
		}
		if (SubjectIndex != INDEX_NONE)
		{
			if (bTrace && Roof.OpenUntil <= Now)
			{
				TraceRoof(*this, TEXT("selected"), SubjectIndex, Roof.BlockIndex, Roof.FullBounds,
					VisibleHeight(*Mesh, Roof.FullBounds, Roof.FullScale));
			}
			Roof.OpenUntil = Now + HoldSeconds;
		}

		const bool bShouldOpen = Roof.OpenUntil > Now && !bLegacy;
		const float Previous = Roof.Open;
		Roof.Open = bShouldOpen ? FMath::Min(1.f, Previous + Dt / OpenSeconds)
			: FMath::Max(0.f, Previous - Dt / RestoreSeconds);
		if (Roof.Open == Previous)
		{
			continue;
		}

		const double OpenFraction = FMath::SmoothStep(0.0, 1.0, static_cast<double>(Roof.Open));
		const double FullHeight = Roof.FullBounds.GetSize().Z;
		const double Height = FMath::Lerp(FullHeight, CutawayHeight, OpenFraction);
		FVector Scale = Roof.FullScale;
		Scale.Z *= Height / FullHeight;
		Mesh->SetRelativeScale3D(Scale);

		if (bTrace && (Roof.Open == 1.f || Roof.Open == 0.f))
		{
			TraceRoof(*this, Roof.Open == 1.f ? TEXT("lowered") : TEXT("restored"), SubjectIndex,
				Roof.BlockIndex, Roof.FullBounds, Height);
		}
	}
}

void AWS2Arena::TraceCitySightlineShot(const FVector& View, const FBox& Subject, uint32 Serial, const FString& Boss) const
{
	if (!TraceSightlines() || CityRoofSightlines.IsEmpty())
	{
		return;
	}

	int32 Occluders = 0;
	int32 Lowered = 0;
	const FCityRoofSightline* First = nullptr;
	for (const FCityRoofSightline& Roof : CityRoofSightlines)
	{
		if (!Roof.Mesh.IsValid() || !ObscuresSubject(Roof.FullBounds, View, Subject))
		{
			continue;
		}
		++Occluders;
		Lowered += Roof.Open >= LoweredThreshold ? 1 : 0;
		if (!First)
		{
			First = &Roof;
		}
	}

	const FBlock* Block = First ? &Blocks[First->BlockIndex] : nullptr;
	const double Full = First ? First->FullBounds.GetSize().Z : 0.0;
	const double Height = First ? VisibleHeight(*First->Mesh.Get(), First->FullBounds, First->FullScale) : 0.0;
	const FVector2D Min = Block ? Block->Min : FVector2D::ZeroVector;
	const FVector2D Max = Block ? Block->Max : FVector2D::ZeroVector;
	WS2PackageTrace::Write(FString::Printf(
		TEXT("CITY SIGHTLINE SHOT role=%s serial=%u boss=%s occluders=%d lowered=%d roof=%d height=%.1f full=%.1f collision=%d footprint=(%.1f,%.1f,%.1f,%.1f)"),
		WS2CameraImpact::Role(*GetWorld()), Serial, *Boss, Occluders, Lowered,
		First ? First->BlockIndex : INDEX_NONE, Height, Full, Block && StillBlocksCenter(*this, *Block) ? 1 : 0,
		Min.X, Min.Y, Max.X, Max.Y));
}
