#include "WS2GroundBars.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

UInstancedStaticMeshComponent* WS2GroundBars::CreateMesh(AActor& Owner, USceneComponent* Root, UStaticMesh* Cube,
	UMaterialInterface* Material, const TCHAR* Name, const FLinearColor& Color)
{
	UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(&Owner, Name);
	Mesh->SetupAttachment(Root);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetStaticMesh(Cube);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);
	if (UMaterialInstanceDynamic* Tint = UMaterialInstanceDynamic::Create(Material, Mesh))
	{
		Tint->SetVectorParameterValue(TEXT("Color"), Color);
		Mesh->SetMaterial(0, Tint);
	}
	Owner.AddInstanceComponent(Mesh);
	Mesh->RegisterComponent();
	return Mesh;
}

void WS2GroundBars::FlushMesh(UInstancedStaticMeshComponent* Mesh, const TArray<FTransform>& Transforms)
{
	if (!Mesh)
	{
		return;
	}
	const int32 Existing = Mesh->GetInstanceCount();
	if (Existing != Transforms.Num())
	{
		if (Existing > 0)
		{
			Mesh->ClearInstances();
		}
		if (!Transforms.IsEmpty())
		{
			Mesh->AddInstances(Transforms, false, false, false);
		}
	}
	else if (Existing > 0)
	{
		Mesh->BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
	}
}

FVector2D WS2GroundBars::Polar(const FVector2D& Center, double Radius, double Angle)
{
	return Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
}

FTransform WS2GroundBars::Segment(const FVector2D& From, const FVector2D& To, double Width, double Z, double Height)
{
	const FVector2D Delta = To - From;
	const double Length = FMath::Max(Delta.Size(), 1.0);
	const double Angle = FMath::Atan2(Delta.Y, Delta.X);
	const FVector2D Mid = (From + To) * 0.5;
	const double SafeHeight = FMath::Max(Height, 0.02);
	return FTransform(FRotator(0.0, FMath::RadiansToDegrees(Angle), 0.0),
		FVector(Mid.X, Mid.Y, Z + SafeHeight * 50.0),
		FVector(Length / 100.0, Width / 100.0, SafeHeight));
}

void WS2GroundBars::AddBar(FBarSink& Sink, const FVector2D& From, const FVector2D& To, double Width, double Z, double Height)
{
	Sink.Outline.Add(Segment(From, To, Width + Sink.OutlineExtraWidth, Z - Sink.OutlineZOffset, Height));
	Sink.Accent.Add(Segment(From, To, Width, Z, Height));
}

void WS2GroundBars::AddArc(FBarSink& Sink, const FVector2D& Center, double Radius, double StartAngle, double EndAngle,
	double Width, double Z, double Height, int32 Segments)
{
	if (Segments < 2 || EndAngle <= StartAngle)
	{
		return;
	}
	const double Step = (EndAngle - StartAngle) / Segments;
	const double Overlap = Step * Sink.SegmentOverlap;
	for (int32 Index = 0; Index < Segments; ++Index)
	{
		const double A0 = StartAngle + Step * Index - (Index > 0 ? Overlap : 0.0);
		const double A1 = StartAngle + Step * (Index + 1) + (Index + 1 < Segments ? Overlap : 0.0);
		AddBar(Sink, Polar(Center, Radius, A0), Polar(Center, Radius, A1), Width, Z, Height);
	}
}
