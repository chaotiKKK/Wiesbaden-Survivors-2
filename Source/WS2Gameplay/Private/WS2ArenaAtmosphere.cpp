#include "WS2Arena.h"
#include "WS2ArenaAtmosphere.h"

#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2PackageTrace.h"

namespace
{
	constexpr int32 SprayPerFountain = 36;
	constexpr int32 RingsPerFountain = 3;
	constexpr int32 CloudCount = 3;
	constexpr float CloudShadowDensity = 0.12f;
	constexpr double AtmosphereStep = 1.0 / 30.0;

	UMaterialInterface* AtmosphereMaterial(const TCHAR* Name)
	{
		return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Art/Invasion/%s.%s"), Name, Name));
	}

	FTransform RimCloudBand(const FVector2D& Extent, int32 Index, double Seconds)
	{
		// The camera looks towards +X. Use its far edge and both side edges,
		// with only the soft fringe coming over the outer walking lane.
		const bool bFarEdge = Index == 0;
		const double AlongExtent = bFarEdge ? Extent.Y : Extent.X;
		const double AcrossExtent = bFarEdge ? Extent.X : Extent.Y;
		const double Length = AlongExtent * (0.46 + 0.055 * Index);
		const double Depth = FMath::Clamp(AcrossExtent * 0.11, 104.0, 186.0);
		const double Loop = AlongExtent + Length + 80.0;
		constexpr double Offset[CloudCount] = {0.52, 0.27, 0.65};
		const double Along = FMath::Fmod(Seconds * (21.0 + 5.0 * Index) + Offset[Index] * Loop, Loop) - Loop * 0.5;
		const double Breeze = 9.0 * FMath::Sin(Seconds * 0.29 + Index * 1.41);
		const double Edge = AcrossExtent * 0.5 + Depth * 0.5 - FMath::Min(48.0, AcrossExtent * 0.031) + Breeze;
		const FVector Location = bFarEdge ? FVector(Edge, -Along, 86.0)
			: FVector(Along, Index == 1 ? Edge : -Edge, 82.0 + Index * 7.0);
		return FTransform(FRotator(0.0, bFarEdge ? 90.0 : 0.0, 0.0), Location,
			FVector(Length * 0.01, Depth * 0.01, 1.0));
	}
}

void AWS2Arena::RegisterLivingDressing(UStaticMeshComponent& Component, const FString& Piece, bool bPaintedTree)
{
	if (bLegacyArenaLayout || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const FBox WorldBounds = Component.CalcBounds(Component.GetComponentTransform()).GetBox();
	if (Piece == TEXT("Fountain") && Fountains.Num() < 4)
	{
		FFountain& Fountain = Fountains.AddDefaulted_GetRef();
		Fountain.BasinCenter = Component.GetRelativeLocation();
		Fountain.BasinCenter.Z = FMath::Lerp(WorldBounds.Min.Z, WorldBounds.Max.Z, 0.26) + 1.0;
		Fountain.BasinRadius = FMath::Min(WorldBounds.GetExtent().X, WorldBounds.GetExtent().Y) * 0.73;
		Fountain.Nozzle = WorldBounds.Max.Z + 1.0;
		return;
	}

	const bool bCrown = Piece == TEXT("Tree") || Piece == TEXT("Palm") || Piece == TEXT("Pine");
	const FVector Relative = Component.GetRelativeLocation();
	const int32 Selection = FMath::RoundToInt(FMath::Abs(Relative.X * .037 + Relative.Y * .041));
	if (!bCrown || Selection % 3 == 2 || WorldBounds.Max.Z < 49.0 || SwayingTrees >= 12)
	{
		return;
	}

	if (UMaterialInterface* Base = AtmosphereMaterial(TEXT("M_InvasionWind")))
	{
		UMaterialInstanceDynamic* Wind = UMaterialInstanceDynamic::Create(Base, &Component);
		Wind->SetVectorParameterValue(TEXT("Color"), bPaintedTree ? FLinearColor::White : PieceTint(Piece));
		// Let more of the selected Kurpark crowns sway while the lower trunk
		// remains below the material's displacement ramp.
		const float WindHeight = static_cast<float>(WorldBounds.Max.Z * (Def.Id == TEXT("kurpark") ? 0.88 : 1.0));
		Wind->SetScalarParameterValue(TEXT("TreeHeight"), WindHeight);
		Wind->SetScalarParameterValue(TEXT("WindPhase"), Relative.X * .009 + Relative.Y * .019);
		for (int32 Slot = 0; Slot < Component.GetNumMaterials(); ++Slot)
		{
			Component.SetMaterial(Slot, Wind);
		}
		++SwayingTrees;
	}
}

UInstancedStaticMeshComponent* AWS2Arena::AddAmbientLayer(FName Name, UStaticMesh* Mesh, UMaterialInterface* Material,
	int32 SortPriority)
{
	if (!Mesh || !Material)
	{
		return nullptr;
	}
	UInstancedStaticMeshComponent* Layer = NewObject<UInstancedStaticMeshComponent>(this, Name);
	Layer->SetMobility(EComponentMobility::Movable);
	Layer->SetupAttachment(Root);
	Layer->SetStaticMesh(Mesh);
	Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Layer->SetCanEverAffectNavigation(false);
	Layer->SetCastShadow(false);
	Layer->SetTranslucentSortPriority(SortPriority);
	Layer->SetMaterial(0, Material);
	AddInstanceComponent(Layer);
	Layer->RegisterComponent();
	return Layer;
}

void AWS2Arena::BuildAtmosphere()
{
	if (bLegacyArenaLayout || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// Plain arena: no haze bands, no fountains, no moving layers.
	if (Def.Theme == TEXT("schlicht"))
	{
		return;
	}

	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	const WS2ArenaAtmosphere::FMood& Mood = WS2ArenaAtmosphere::FindOrFallback(Def.Id);

	// Mood haze: a subtle height fog deepens the far edge of the arena in the
	// arena's own mood colour. The plain arena returned above stays clear.
	if (!AtmosphereFog)
	{
		FActorSpawnParameters FogSpawn;
		FogSpawn.Owner = this;
		FogSpawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AExponentialHeightFog* Fog = GetWorld()->SpawnActor<AExponentialHeightFog>(
			AExponentialHeightFog::StaticClass(), FVector(0.0, 0.0, 0.0), FRotator::ZeroRotator, FogSpawn))
		{
			if (UExponentialHeightFogComponent* FogComponent = Fog->GetComponent())
			{
				FogComponent->SetFogDensity(0.10f + 0.20f * Mood.HazeDensity);
				FogComponent->SetFogHeightFalloff(0.12f);
				FogComponent->SetFogInscatteringColor(Mood.HazeColor);
				FogComponent->SetStartDistance(1000.f);
				FogComponent->SetFogMaxOpacity(0.35f);
				FogComponent->SetFogCutoffDistance(0.f);
			}
			AtmosphereFog = Fog;
		}
	}

	if (Def.Id != TEXT("labor"))
	{
		if (UMaterialInterface* Base = AtmosphereMaterial(TEXT("M_InvasionCloud")))
		{
			UMaterialInstanceDynamic* Shadow = UMaterialInstanceDynamic::Create(Base, this);
			Shadow->SetVectorParameterValue(TEXT("CloudTint"), Mood.ShadowColor);
			// Softer floor shadows keep figures and projectiles readable while moving clouds still animate.
			Shadow->SetScalarParameterValue(TEXT("Density"), CloudShadowDensity);
			UMaterialInstanceDynamic* Haze = UMaterialInstanceDynamic::Create(Base, this);
			Haze->SetVectorParameterValue(TEXT("CloudTint"), Mood.HazeColor);
			Haze->SetScalarParameterValue(TEXT("Density"), Mood.HazeDensity);
			RimClouds = AddAmbientLayer(TEXT("RimClouds"), Plane, Haze, 0);
			CloudShadows = AddAmbientLayer(TEXT("CloudShadows"), Plane, Shadow, -4);
			if (RimClouds && CloudShadows)
			{
				for (int32 Index = 0; Index < CloudCount; ++Index)
				{
					RimClouds->AddInstance(FTransform::Identity);
					CloudShadows->AddInstance(FTransform::Identity);
				}
			}
		}
	}

	if (!Fountains.IsEmpty())
	{
		UStaticMesh* Drop = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color")))
		{
			UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Base, this);
			Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor(.56f, .93f, 1.f));
			WaterDrops = AddAmbientLayer(TEXT("FountainDrops"), Drop, Paint, 0);
		}
		WaterRipples = AddAmbientLayer(TEXT("FountainRipples"), Plane, AtmosphereMaterial(TEXT("M_InvasionRipple")), 0);
		if (WaterDrops)
		{
			SprayTransforms.Init(FTransform::Identity, Fountains.Num() * SprayPerFountain);
			WaterDrops->AddInstances(SprayTransforms, false);
		}
		if (WaterRipples)
		{
			RippleTransforms.Init(FTransform::Identity, Fountains.Num() * RingsPerFountain);
			WaterRipples->AddInstances(RippleTransforms, false);
		}
	}
	AnimateAtmosphere(GetWorld()->GetTimeSeconds());
	WS2PackageTrace::Write(FString::Printf(TEXT("ARENA AMBIENCE arena=%s wind=%d fountains=%d spray=%d ripples=%d clouds=%d fog=%d"),
		*Def.Id, SwayingTrees, Fountains.Num(), SprayTransforms.Num(), RippleTransforms.Num(),
		RimClouds ? RimClouds->GetInstanceCount() : 0, AtmosphereFog ? 1 : 0));
}

void AWS2Arena::AnimateAtmosphere(double Seconds)
{
	if (Seconds < NextAtmosphereUpdate)
	{
		return;
	}
	static const bool bTraceMotion = FParse::Param(FCommandLine::Get(), TEXT("ws2ambiencemotiontrace"));
	const bool bTraceSample = bTraceMotion && Seconds < 90.0 &&
		FMath::FloorToInt(Seconds * 2.0) != FMath::FloorToInt((NextAtmosphereUpdate - AtmosphereStep) * 2.0);
	NextAtmosphereUpdate = Seconds + AtmosphereStep;
	FVector FarCloud = FVector::ZeroVector;
	if (RimClouds && CloudShadows)
	{
		const FVector2D Extent = GetExtent();
		for (int32 Index = 0; Index < CloudCount; ++Index)
		{
			const FTransform Rim = RimCloudBand(Extent, Index, Seconds);
			RimClouds->UpdateInstanceTransform(Index, Rim, false, Index == CloudCount - 1);
			if (bTraceSample && Index == 0)
			{
				FarCloud = Rim.GetLocation();
			}
			const double Width = Def.W * (.34 + .07 * Index);
			const double Drift = FMath::Fmod(Seconds * (18.0 + 5.0 * Index) + (Index + .32) * Def.W / 3.0,
				Def.W + Width * 2.0) - Def.W * .5 - Width;
			const FRotator Facing(0.0, -9.0 + 13.0 * Index, 0.0);
			const FVector Scale(Width * .01, Width * .0054, 1.0);
			CloudShadows->UpdateInstanceTransform(Index, FTransform(Facing,
				FVector(Drift, (Index - 1) * Def.H * .24, -2.0), Scale * 1.35),
				false, Index == CloudCount - 1);
		}
	}

	for (int32 Site = 0; Site < Fountains.Num(); ++Site)
	{
		const FFountain& Basin = Fountains[Site];
		if (WaterDrops)
		{
			for (int32 Drop = 0; Drop < SprayPerFountain; ++Drop)
			{
				const int32 Jet = Drop % 6;
				const double Angle = (Jet / 6.0 + .07 * Site) * 2.0 * UE_PI;
				const FVector2D Direction(FMath::Cos(Angle), FMath::Sin(Angle));
				const double T = FMath::Fmod(Seconds * (0.73 + 0.06 * (Jet % 3)) + Drop / 36.0 + .38 * Site, 1.0);
				const double Reach = Basin.BasinRadius * (.54 + .10 * (Jet % 3));
				const double Rise = 47.0 + 9.0 * (Jet % 3);
				const double Z = FMath::Lerp(Basin.Nozzle, Basin.BasinCenter.Z + 1.0, T) + 4.0 * Rise * (T * (1.0 - T));
				const FVector2D XY = FVector2D(Basin.BasinCenter) + Direction * (Reach * T);
				const double DeltaZ = Basin.BasinCenter.Z - Basin.Nozzle + 4.0 * Rise * (1.0 - 2.0 * T);
				const FRotator Heading = FVector(Direction * Reach, DeltaZ).Rotation();
				// The same droplets overlap briefly near the outlet, then separate
				// into a finer spray as each stream nears the basin.
				const double Width = FMath::Lerp(.061, .026, T);
				const double Length = FMath::Lerp(.19, .092, T);
				SprayTransforms[Site * SprayPerFountain + Drop] =
					FTransform(Heading, FVector(XY, Z), FVector(Length, Width, Width));
			}
		}
		if (WaterRipples)
		{
			for (int32 Ring = 0; Ring < RingsPerFountain; ++Ring)
			{
				const int32 Index = Site * RingsPerFountain + Ring;
				const double T = FMath::Fmod(Seconds * .83 + Ring / 3.0 + .37 * Site, 1.0);
				const double Width = Basin.BasinRadius * 2.0 * FMath::Lerp(.17, 1.0, T) * .01;
				RippleTransforms[Index] = FTransform(FQuat::Identity, Basin.BasinCenter + FVector(0.0, 0.0, Ring * .07),
					FVector(Width, Width, 1.0));
			}
		}
	}
	if (WaterDrops)
	{
		WaterDrops->BatchUpdateInstancesTransforms(0, SprayTransforms, false, true);
	}
	if (WaterRipples)
	{
		WaterRipples->BatchUpdateInstancesTransforms(0, RippleTransforms, false, true);
	}
	if (bTraceSample && (RimClouds || WaterDrops))
	{
		const FVector Spray = SprayTransforms.IsEmpty() ? FVector::ZeroVector : SprayTransforms[0].GetLocation();
		const double RippleWidth = RippleTransforms.IsEmpty() ? 0.0 : RippleTransforms[0].GetScale3D().X * 100.0;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("ARENA AMBIENCE MOTION arena=%s time=%.3f rimCloud=(%.1f,%.1f,%.1f) spray=(%.1f,%.1f,%.1f) rippleWidth=%.1f crowns=%d"),
			*Def.Id, Seconds, FarCloud.X, FarCloud.Y, FarCloud.Z, Spray.X, Spray.Y, Spray.Z, RippleWidth, SwayingTrees));
	}
}
