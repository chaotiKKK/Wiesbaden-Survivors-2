#pragma once

#include "CoreMinimal.h"

class AActor;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;

/**
 * Shared builder for flat ground bars drawn with instanced cubes (Flow aura,
 * co-op signals). One geometry path keeps bar orientation, outline, arc
 * overlap and mesh flushing identical for every ground overlay.
 */
namespace WS2GroundBars
{
	/**
	 * Bar targets plus the outline/overlap metrics. The defaults match the
	 * co-op signal layer; the Flow aura passes its own values from the core
	 * table in WS2FlowFeel.
	 */
	struct FBarSink
	{
		TArray<FTransform>& Outline;
		TArray<FTransform>& Accent;
		double OutlineExtraWidth = 2.6;
		double OutlineZOffset = 0.05;
		double SegmentOverlap = 0.08;
	};

	WS2GAMEPLAY_API UInstancedStaticMeshComponent* CreateMesh(AActor& Owner, USceneComponent* Root,
		UStaticMesh* Cube, UMaterialInterface* Material, const TCHAR* Name, const FLinearColor& Color);
	/**
	 * Writes Transforms into Mesh without clearing it: the existing prefix is
	 * updated in place, only trailing instances are added or removed. The
	 * result equals a full clear and refill with the same count and order.
	 */
	WS2GAMEPLAY_API void FlushMesh(UInstancedStaticMeshComponent* Mesh, const TArray<FTransform>& Transforms,
		bool bWorldSpace = false);
	WS2GAMEPLAY_API FVector2D Polar(const FVector2D& Center, double Radius, double Angle);
	WS2GAMEPLAY_API FTransform Segment(const FVector2D& From, const FVector2D& To, double Width, double Z, double Height);
	/** Adds one accent bar and its wider, slightly lower dark outline. */
	WS2GAMEPLAY_API void AddBar(FBarSink& Sink, const FVector2D& From, const FVector2D& To, double Width, double Z, double Height);
	/** Adds an arc as Segments overlapping bars around Center. */
	WS2GAMEPLAY_API void AddArc(FBarSink& Sink, const FVector2D& Center, double Radius, double StartAngle, double EndAngle,
		double Width, double Z, double Height, int32 Segments);
}
