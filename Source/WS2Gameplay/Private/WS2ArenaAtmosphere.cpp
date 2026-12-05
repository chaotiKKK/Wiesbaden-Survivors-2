#include "WS2Arena.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "WS2PackageTrace.h"

namespace
{
	constexpr int32 SprayPerFountain = 36;
	constexpr int32 RingsPerFountain = 3;
	constexpr int32 CloudCount = 3;

	UMaterialInterface* AtmosphereMaterial(const TCHAR* Name)
	{
		return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Art/Invasion/%s.%s"), Name, Name));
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
		Wind->SetScalarParameterValue(TEXT("TreeHeight"), WorldBounds.Max.Z);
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

	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (Def.Id != TEXT("labor"))
	{
		if (UMaterialInterface* Base = AtmosphereMaterial(TEXT("M_InvasionCloud")))
		{
			UMaterialInstanceDynamic* Shadow = UMaterialInstanceDynamic::Create(Base, this);
			Shadow->SetVectorParameterValue(TEXT("CloudTint"), FLinearColor(.025f, .046f, .082f));
			Shadow->SetScalarParameterValue(TEXT("Density"), 0.20f);
			UMaterialInstanceDynamic* Haze = UMaterialInstanceDynamic::Create(Base, this);
			Haze->SetVectorParameterValue(TEXT("CloudTint"), FLinearColor(.19f, .26f, .38f));
			Haze->SetScalarParameterValue(TEXT("Density"), 0.43f);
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
			Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor(.51f, .87f, .94f));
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
	WS2PackageTrace::Write(FString::Printf(TEXT("ARENA AMBIENCE arena=%s wind=%d fountains=%d spray=%d ripples=%d clouds=%d"),
		*Def.Id, SwayingTrees, Fountains.Num(), SprayTransforms.Num(), RippleTransforms.Num(),
		RimClouds ? RimClouds->GetInstanceCount() : 0));
}

void AWS2Arena::AnimateAtmosphere(double Seconds)
{
	if (Seconds < NextAtmosphereUpdate)
	{
		return;
	}
	NextAtmosphereUpdate = Seconds + 1.0 / 30.0;
	if (RimClouds && CloudShadows)
	{
		for (int32 Index = 0; Index < CloudCount; ++Index)
		{
			const double Width = Def.W * (.34 + .07 * Index);
			const double Drift = FMath::Fmod(Seconds * (18.0 + 5.0 * Index) + (Index + .32) * Def.W / 3.0,
				Def.W + Width * 2.0) - Def.W * .5 - Width;
			const FRotator Facing(0.0, -9.0 + 13.0 * Index, 0.0);
			const FVector Scale(Width * .01, Width * .0054, 1.0);
			const double Rim = (Index % 2 == 0 ? 1.0 : -1.0) * (Def.H * .52 + 133.0);
			RimClouds->UpdateInstanceTransform(Index, FTransform(Facing, FVector(Drift, Rim, 158.0), Scale),
				false, Index == CloudCount - 1);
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
				const double Width = FMath::Lerp(.041, .016, T);
				const double Length = FMath::Lerp(.14, .062, T);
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
}
