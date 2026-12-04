#include "WS2EnemyNavigation.h"

namespace
{
	constexpr double ArenaMargin = 70.0;
	constexpr double TouchTolerance = 0.01;
	constexpr double PreferredCellSize = 20.0;
	constexpr int32 MaxGridAxis = 112;
	constexpr double PreferredBossCellSize = 10.0;
	constexpr int32 MaxBossGridAxis = 180;
	static_assert(MaxBossGridAxis * MaxBossGridAxis <= MAX_int16, "Boss routes store distances as int16.");
	constexpr float RebuildInterval = 0.15f;
	constexpr double ClearanceRadii[] = {15.0, 24.0};
	constexpr int16 Unreachable = -1;
	constexpr int32 SearchCells = 2;
	constexpr double BossApproachRange = 340.0;

	bool ClipAxis(double Origin, double Delta, double Min, double Max, double& Enter, double& Leave)
	{
		if (FMath::Abs(Delta) < UE_SMALL_NUMBER)
		{
			return Origin >= Min && Origin <= Max;
		}
		const double First = (Min - Origin) / Delta;
		const double Second = (Max - Origin) / Delta;
		Enter = FMath::Max(Enter, FMath::Min(First, Second));
		Leave = FMath::Min(Leave, FMath::Max(First, Second));
		return Enter <= Leave;
	}
}

void FWS2EnemyNavigation::Reset()
{
	ArenaExtent = FVector2D::ZeroVector;
	RebuildIn = 0.f;
	Blockers.Reset();
	TargetPositions.Reset();
	for (FClearanceGrid& Grid : Grids)
	{
		Grid.Open.Reset();
		Grid.Links.Reset();
		Grid.Distances.Reset();
	}
	BossGrid = {};
	RoutedBossRadius = 0.f;
	Frontier.Reset();
}

void FWS2EnemyNavigation::Update(const FVector2D& Extent, TConstArrayView<FBox2D> LiveBlockers,
	TConstArrayView<FVector2D> Targets, float DeltaSeconds, float BossRadius)
{
	if (Extent.X <= 0.0 || Extent.Y <= 0.0)
	{
		Reset();
		return;
	}
	const bool bLayoutChanged = ArenaExtent != Extent;
	const int32 RoutedTargetCount = FMath::Min(Targets.Num(), MaxTargets);
	const bool bTargetCountChanged = FMath::Min(TargetPositions.Num(), MaxTargets) != RoutedTargetCount;
	const bool bBossClearanceChanged = RoutedBossRadius != BossRadius;
	RoutedBossRadius = BossRadius;
	if (bLayoutChanged)
	{
		ArenaExtent = Extent;
	}

	// Segment checks always use the wall positions from the current simulation tick.
	Blockers.Reset(LiveBlockers.Num());
	Blockers.Append(LiveBlockers.GetData(), LiveBlockers.Num());
	TargetPositions.Reset(Targets.Num());
	TargetPositions.Append(Targets.GetData(), Targets.Num());
	RebuildIn -= FMath::Max(0.f, DeltaSeconds);
	if (!bLayoutChanged && !bTargetCountChanged && !bBossClearanceChanged && RebuildIn > 0.f)
	{
		return;
	}
	for (int32 Index = 0; Index < ClearanceCount; ++Index)
	{
		BuildGrid(Grids[Index], ClearanceRadii[Index]);
	}
	if (RoutedBossRadius > ClearanceRadii[1])
	{
		BuildGrid(BossGrid, RoutedBossRadius, true);
	}
	RebuildIn = RebuildInterval;
}

bool FWS2EnemyNavigation::IsSegmentClear(const FVector2D& Start, const FVector2D& End, double Radius) const
{
	const double Margin = ArenaMargin + Radius;
	const FVector2D SegmentMin(FMath::Min(Start.X, End.X), FMath::Min(Start.Y, End.Y));
	const FVector2D SegmentMax(FMath::Max(Start.X, End.X), FMath::Max(Start.Y, End.Y));
	// Allow a body already resting exactly against a collision surface to slide along it.
	if (SegmentMin.X < Margin - TouchTolerance || SegmentMin.Y < Margin - TouchTolerance ||
		SegmentMax.X > ArenaExtent.X - Margin + TouchTolerance || SegmentMax.Y > ArenaExtent.Y - Margin + TouchTolerance)
	{
		return false;
	}

	const FVector2D Delta = End - Start;
	for (const FBox2D& Block : Blockers)
	{
		const double Left = Block.Min.X - Radius + TouchTolerance;
		const double Right = Block.Max.X + Radius - TouchTolerance;
		const double Bottom = Block.Min.Y - Radius + TouchTolerance;
		const double Top = Block.Max.Y + Radius - TouchTolerance;
		if (SegmentMax.X < Left || SegmentMin.X > Right || SegmentMax.Y < Bottom || SegmentMin.Y > Top)
		{
			continue;
		}
		double Enter = 0.0;
		double Leave = 1.0;
		if (ClipAxis(Start.X, Delta.X, Left, Right, Enter, Leave) &&
			ClipAxis(Start.Y, Delta.Y, Bottom, Top, Enter, Leave))
		{
			return false;
		}
	}
	return true;
}

FIntPoint FWS2EnemyNavigation::GetCell(const FVector2D& Position, const FClearanceGrid& Grid)
{
	return FIntPoint(
		FMath::Clamp(FMath::FloorToInt(Position.X / Grid.CellSize), 0, Grid.Width - 1),
		FMath::Clamp(FMath::FloorToInt(Position.Y / Grid.CellSize), 0, Grid.Height - 1));
}

FVector2D FWS2EnemyNavigation::GetCenter(int32 Cell, const FClearanceGrid& Grid)
{
	return FVector2D((Cell % Grid.Width + 0.5) * Grid.CellSize, (Cell / Grid.Width + 0.5) * Grid.CellSize);
}

int32 FWS2EnemyNavigation::FindTargetAnchor(const FVector2D& Target, const FClearanceGrid& Grid, double Radius) const
{
	const FIntPoint Cell = GetCell(Target, Grid);
	int32 Nearest = INDEX_NONE;
	double NearestSq = TNumericLimits<double>::Max();
	for (int32 Y = FMath::Max(0, Cell.Y - Grid.SearchCells); Y <= FMath::Min(Grid.Height - 1, Cell.Y + Grid.SearchCells); ++Y)
	{
		for (int32 X = FMath::Max(0, Cell.X - Grid.SearchCells); X <= FMath::Min(Grid.Width - 1, Cell.X + Grid.SearchCells); ++X)
		{
			const int32 Index = Y * Grid.Width + X;
			if (Grid.Open[Index] == 0)
			{
				continue;
			}
			const FVector2D Center = GetCenter(Index, Grid);
			const double DistSq = FVector2D::DistSquared(Center, Target);
			if (DistSq < NearestSq && IsSegmentClear(Center, Target, Radius))
			{
				NearestSq = DistSq;
				Nearest = Index;
			}
		}
	}
	return Nearest;
}

void FWS2EnemyNavigation::FindBossApproachAnchors(const FVector2D& Target, const FClearanceGrid& Grid)
{
	// A pawn can fit against a wall or inside a lane that cannot admit the boss.
	// Search for the nearest sight lines from ground the boss can actually occupy.
	const FIntPoint Min = GetCell(Target - FVector2D(BossApproachRange, BossApproachRange), Grid);
	const FIntPoint Max = GetCell(Target + FVector2D(BossApproachRange, BossApproachRange), Grid);
	const double NoAnchor = TNumericLimits<double>::Max();
	double NearestSq[] = { NoAnchor, NoAnchor, NoAnchor, NoAnchor };
	int32 Anchors[] = { INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE };
	for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
	{
		for (int32 X = Min.X; X <= Max.X; ++X)
		{
			const int32 Cell = Y * Grid.Width + X;
			const FVector2D Point = GetCenter(Cell, Grid);
			const FVector2D Approach = Point - Target;
			const int32 Side = FMath::Abs(Approach.X) > FMath::Abs(Approach.Y)
				? (Approach.X < 0.0 ? 0 : 1) : (Approach.Y < 0.0 ? 2 : 3);
			const double DistanceSq = Approach.SizeSquared();
			if (Grid.Open[Cell] && DistanceSq <= FMath::Square(BossApproachRange) && DistanceSq < NearestSq[Side]
				&& IsSegmentClear(Point, Target, 0.0))
			{
				Anchors[Side] = Cell;
				NearestSq[Side] = DistanceSq;
			}
		}
	}

	// Keep open approaches on both sides so the routable distance can decide which mouth to use.
	for (const int32 Cell : Anchors)
	{
		if (Cell != INDEX_NONE)
		{
			Frontier.Add(Cell);
		}
	}
}

void FWS2EnemyNavigation::BuildGrid(FClearanceGrid& Grid, double Radius, bool bBossGrid)
{
	const int32 MaxAxis = bBossGrid ? MaxBossGridAxis : MaxGridAxis;
	Grid.CellSize = FMath::Max(bBossGrid ? PreferredBossCellSize : PreferredCellSize,
		FMath::Max(ArenaExtent.X, ArenaExtent.Y) / MaxAxis);
	Grid.Width = FMath::Clamp(FMath::CeilToInt(ArenaExtent.X / Grid.CellSize), 1, MaxAxis);
	Grid.Height = FMath::Clamp(FMath::CeilToInt(ArenaExtent.Y / Grid.CellSize), 1, MaxAxis);
	// Retain the local search distance when using the finer boss lattice.
	Grid.SearchCells = bBossGrid ? FMath::Max(SearchCells, FMath::CeilToInt(SearchCells * PreferredCellSize / Grid.CellSize))
		: SearchCells;
	const int32 CellCount = Grid.Width * Grid.Height;
	const int32 TargetCount = FMath::Min(TargetPositions.Num(), MaxTargets);
	Grid.Distances.SetNum(TargetCount);
	if (TargetCount == 0)
	{
		return;
	}
	Grid.Open.SetNumUninitialized(CellCount);
	Grid.Links.Init(0, CellCount);
	for (int32 Cell = 0; Cell < CellCount; ++Cell)
	{
		const FVector2D Center = GetCenter(Cell, Grid);
		Grid.Open[Cell] = IsSegmentClear(Center, Center, Radius);
	}

	// A blocker can lie between two open cardinal neighbors only if its expanded width fits between them.
	const bool bCheckLinkSegments = Grid.CellSize >= 2.0 * (Radius - TouchTolerance);
	for (int32 Cell = 0; Cell < CellCount; ++Cell)
	{
		if (!Grid.Open[Cell])
		{
			continue;
		}
		if (Cell % Grid.Width + 1 < Grid.Width && Grid.Open[Cell + 1]
			&& (!bCheckLinkSegments || IsSegmentClear(GetCenter(Cell, Grid), GetCenter(Cell + 1, Grid), Radius)))
		{
			Grid.Links[Cell] |= 1 << 0;
			Grid.Links[Cell + 1] |= 1 << 1;
		}
		if (Cell + Grid.Width < CellCount && Grid.Open[Cell + Grid.Width]
			&& (!bCheckLinkSegments || IsSegmentClear(GetCenter(Cell, Grid), GetCenter(Cell + Grid.Width, Grid), Radius)))
		{
			Grid.Links[Cell] |= 1 << 2;
			Grid.Links[Cell + Grid.Width] |= 1 << 3;
		}
	}

	const int32 Offsets[] = {1, -1, Grid.Width, -Grid.Width};
	for (int32 TargetIndex = 0; TargetIndex < TargetCount; ++TargetIndex)
	{
		TArray<int16>& Distances = Grid.Distances[TargetIndex];
		Distances.Init(Unreachable, CellCount);
		Frontier.Reset(CellCount);
		const int32 TargetCell = FindTargetAnchor(TargetPositions[TargetIndex], Grid, Radius);
		if (TargetCell != INDEX_NONE)
		{
			Frontier.Add(TargetCell);
		}
		else if (bBossGrid)
		{
			FindBossApproachAnchors(TargetPositions[TargetIndex], Grid);
		}
		for (const int32 Cell : Frontier)
		{
			Distances[Cell] = 0;
		}
		for (int32 Head = 0; Head < Frontier.Num(); ++Head)
		{
			const int32 Cell = Frontier[Head];
			for (int32 Direction = 0; Direction < UE_ARRAY_COUNT(Offsets); ++Direction)
			{
				if ((Grid.Links[Cell] & (1 << Direction)) == 0)
				{
					continue;
				}
				const int32 Next = Cell + Offsets[Direction];
				if (Distances[Next] == Unreachable)
				{
					Distances[Next] = Distances[Cell] + 1;
					Frontier.Add(Next);
				}
			}
		}
	}
}

FVector2D FWS2EnemyNavigation::Step(const FVector2D& From, int32 TargetIndex, float Radius, double StepLength,
	bool* bOutDirect) const
{
	if (bOutDirect)
	{
		*bOutDirect = false;
	}
	if (StepLength <= 0.0 || !TargetPositions.IsValidIndex(TargetIndex))
	{
		return FVector2D::ZeroVector;
	}
	const FVector2D Target = TargetPositions[TargetIndex];
	if (IsSegmentClear(From, Target, Radius))
	{
		if (bOutDirect)
		{
			*bOutDirect = true;
		}
		return (Target - From).GetSafeNormal() * FMath::Min(StepLength, FVector2D::Distance(From, Target));
	}
	const bool bBossClearance = Radius > ClearanceRadii[1];
	const FClearanceGrid& Grid = bBossClearance ? BossGrid : Grids[Radius <= ClearanceRadii[0] ? 0 : 1];
	if ((bBossClearance && Radius > RoutedBossRadius) || !Grid.Distances.IsValidIndex(TargetIndex))
	{
		return FVector2D::ZeroVector;
	}

	const FIntPoint Cell = GetCell(From, Grid);
	const TArray<int16>& Distances = Grid.Distances[TargetIndex];
	int32 BestSteps = TNumericLimits<int32>::Max();
	double BestCost = TNumericLimits<double>::Max();
	FVector2D Nudge = FVector2D::ZeroVector;
	for (int32 Y = FMath::Max(0, Cell.Y - Grid.SearchCells); Y <= FMath::Min(Grid.Height - 1, Cell.Y + Grid.SearchCells); ++Y)
	{
		for (int32 X = FMath::Max(0, Cell.X - Grid.SearchCells); X <= FMath::Min(Grid.Width - 1, Cell.X + Grid.SearchCells); ++X)
		{
			const int32 Index = Y * Grid.Width + X;
			const int16 Steps = Distances[Index];
			if (Steps == Unreachable)
			{
				continue;
			}
			const FVector2D Waypoint = GetCenter(Index, Grid);
			const double Gap = FVector2D::Distance(From, Waypoint);
			const double Cost = Gap + Steps * Grid.CellSize;
			if ((Gap > 0.01 || (bBossClearance && Steps == 0)) &&
				(Cost < BestCost || (FMath::IsNearlyEqual(Cost, BestCost) && Steps < BestSteps)) &&
				IsSegmentClear(From, Waypoint, Radius))
			{
				BestCost = Cost;
				BestSteps = Steps;
				Nudge = Gap > 0.01 ? (Waypoint - From) * (FMath::Min(Gap, StepLength) / Gap) : FVector2D::ZeroVector;
			}
		}
	}
	return Nudge;
}
