#pragma once

#include "CoreMinimal.h"
#include "Containers/ArrayView.h"

/** Shared ground routes to the current roster of standing players. */
class FWS2EnemyNavigation
{
public:
	void Reset();
	void Update(const FVector2D& Extent, TConstArrayView<FBox2D> LiveBlockers,
		TConstArrayView<FVector2D> Targets, float DeltaSeconds, float BossRadius = 0.f);

	/** Returns this tick's safe displacement towards the target or its next waypoint. */
	FVector2D Step(const FVector2D& From, int32 TargetIndex, float Radius, double StepLength, bool* bOutDirect = nullptr) const;

private:
	static constexpr int32 ClearanceCount = 2;
	static constexpr int32 MaxTargets = 8;

	struct FClearanceGrid
	{
		double CellSize = 0.0;
		int32 Width = 0;
		int32 Height = 0;
		int32 SearchCells = 0;
		TArray<uint8> Open;
		TArray<uint8> Links;
		TArray<TArray<int16>> Distances;
	};

	bool IsSegmentClear(const FVector2D& Start, const FVector2D& End, double Radius) const;
	static FIntPoint GetCell(const FVector2D& Position, const FClearanceGrid& Grid);
	static FVector2D GetCenter(int32 Cell, const FClearanceGrid& Grid);
	int32 FindTargetAnchor(const FVector2D& Target, const FClearanceGrid& Grid, double Radius) const;
	void FindBossApproachAnchors(const FVector2D& Target, const FClearanceGrid& Grid);
	void BuildGrid(FClearanceGrid& Grid, double Radius, bool bBossGrid = false);

	FVector2D ArenaExtent = FVector2D::ZeroVector;
	float RebuildIn = 0.0f;
	TArray<FBox2D> Blockers;
	TArray<FVector2D> TargetPositions;
	FClearanceGrid Grids[ClearanceCount];
	FClearanceGrid BossGrid;
	float RoutedBossRadius = 0.f;
	TArray<int32> Frontier;
};
