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

void WS2GroundBars::FlushMesh(UInstancedStaticMeshComponent* Mesh, const TArray<FTransform>& Transforms, bool bWorldSpace)
{
	if (!Mesh)
	{
		return;
	}
	const int32 Existing = Mesh->GetInstanceCount();
	const int32 Count = Transforms.Num();
	if (Count == 0)
	{
		if (Existing > 0)
		{
			Mesh->ClearInstances();
		}
		return;
	}
	if (Existing == 0)
	{
		// Tail removals keep the ISM capacity during repeated bursts.
		Mesh->SetRemoveSwap();
		Mesh->AddInstances(Transforms, false, bWorldSpace, false);
		return;
	}
	// Keep the existing prefix and update it in place. Only the tail is added
	// or removed, so instance count and order match a full rebuild without
	// dropping and recreating every instance each frame.
	if (Existing > Count)
	{
		Mesh->SetRemoveSwap();
		for (int32 Index = Existing - 1; Index >= Count; --Index)
		{
			Mesh->RemoveInstance(Index);
		}
	}
	const TConstArrayView<FTransform> Prefix(Transforms.GetData(), FMath::Min(Existing, Count));
	Mesh->BatchUpdateInstancesTransforms(0, Prefix, bWorldSpace, true, true);
	for (int32 Index = Existing; Index < Count; ++Index)
	{
		Mesh->AddInstance(Transforms[Index], bWorldSpace);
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
