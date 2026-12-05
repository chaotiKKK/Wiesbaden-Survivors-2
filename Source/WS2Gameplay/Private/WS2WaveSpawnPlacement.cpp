#include "WS2WaveDirector.h"

#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2EnemyMelee.h"
#include "WS2EvadePath.h"
#include "WS2GameMode.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveCadence.h"

bool UWS2WaveDirector::TryChooseInnenstadtBossEntry(const AWS2Arena& Arena, const AWS2Crowd& Crowd,
	float Radius, FBossEntry& OutEntry) const
{
	constexpr double MinimumDistance = 320.0;
	constexpr double PreferredDistance = 440.0;
	constexpr double MaximumDistance = 740.0;
	constexpr double SharedEngagementDistance = 720.0;
	constexpr double PreferredApproach = 180.0;
	const double Clearance = Radius + 24.0;
	const FVector2D Center = Arena.GetCenter();
	double BestScore = TNumericLimits<double>::Max();
	const TArray<AWS2PlayerPawn*>& Players = GameMode->GetPlayerPawns();
	// Shared approaches can be much narrower than the solo search spacing.
	const int32 Step = Players.Num() > 1 ? 20 : 60;
	const FVector2D Extent = Arena.GetExtent();
	for (double Y = Step; Y < Extent.Y; Y += Step)
	{
		for (double X = Step; X < Extent.X; X += Step)
		{
			const FVector2D Position(X, Y);
			FVector2D Probe = Position;
			if (Arena.ResolveCircle(Probe, Clearance) || !Arena.IsClearOfMovingWallTracks(Position, Clearance)
				|| Arena.GetPoisonDpsAt(Position) > 0.f)
			{
				continue;
			}

			const AWS2PlayerPawn* Closest = nullptr;
			double ClosestDistance = TNumericLimits<double>::Max();
			double FarthestDistance = 0.0;
			int32 Standing = 0;
			bool bClearOfPlayers = true;
			for (const AWS2PlayerPawn* Player : Players)
			{
				if (!IsValid(Player))
				{
					continue;
				}
				const double Distance = FVector2D::Distance(Position, Player->GetArenaPos());
				if (Distance < (Player->bDown ? Clearance + Player->GetRadius() + 40.0 : MinimumDistance))
				{
					bClearOfPlayers = false;
					break;
				}
				if (Player->bDown)
				{
					continue;
				}
				++Standing;
				FarthestDistance = FMath::Max(FarthestDistance, Distance);
				if (Distance < ClosestDistance)
				{
					Closest = Player;
					ClosestDistance = Distance;
				}
			}
			if (!bClearOfPlayers || !Closest || ClosestDistance > MaximumDistance)
			{
				continue;
			}

			// A boss near one flank can leave a separated teammate outside the first exchange.
			const double SharedDistancePenalty = Standing > 1 && FarthestDistance > SharedEngagementDistance
				? 180.0 + 2.5 * (FarthestDistance - SharedEngagementDistance) : 0.0;
			const double DistanceScore = FMath::Abs(ClosestDistance - PreferredDistance) + SharedDistancePenalty
				+ 0.18 * FVector2D::Distance(Position, Center);
			if (DistanceScore >= BestScore)
			{
				continue;
			}
			const FVector2D Direction = (Closest->GetArenaPos() - Position) / ClosestDistance;
			const double ApproachNeeded = Standing > 1
				? ClosestDistance - Radius - Closest->GetRadius() - 16.0 : PreferredApproach;
			const double ClearDistance = WS2EvadePath::ClearDistance(Arena, Position, Direction, ApproachNeeded, Radius);
			const double Approach = FMath::Min(PreferredApproach, ClearDistance);
			const bool bVisible = WS2EnemyMelee::IsClear(Arena, Position, Closest->GetArenaPos());
			// A player sheltered in a narrow lane still needs a safe encounter entry.
			// Prefer a sight line and room to advance, then let ground routing find the way in.
			const double Score = DistanceScore + 1.5 * (PreferredApproach - Approach)
				+ 0.8 * (ApproachNeeded - ClearDistance) + (bVisible ? 0.0 : 360.0);
			FVector2D Neighbor;
			if (Score >= BestScore || Crowd.FindNearestEnemy(Position, Clearance + 40.0, Neighbor))
			{
				continue;
			}

			BestScore = Score;
			OutEntry = {Position, ClosestDistance, Approach, FarthestDistance, Standing, Step, bVisible};
		}
	}
	return BestScore < TNumericLimits<double>::Max();
}

bool UWS2WaveDirector::CanPlaceSpawn(const AWS2Arena& Arena, const AWS2Crowd& Crowd, const FSpawnEntry& Entry,
	float ExtraClearance, float& OutNearest, int32& OutStanding) const
{
	OutNearest = 0.f;
	OutStanding = 0;

	constexpr double StandingClearance = 620.0;
	double NearestSq = TNumericLimits<double>::Max();
	bool bAvoidDownedPawn = true;
	for (const AWS2PlayerPawn* Pawn : GameMode->GetPlayerPawns())
	{
		if (!IsValid(Pawn))
		{
			continue;
		}
		const double DistanceSq = FVector2D::DistSquared(Entry.Position, Pawn->GetArenaPos());
		if (Pawn->bDown)
		{
			bAvoidDownedPawn &= DistanceSq > FMath::Square(Entry.Radius + Pawn->GetRadius() + 40.0);
			continue;
		}
		++OutStanding;
		NearestSq = FMath::Min(NearestSq, DistanceSq);
	}
	if (OutStanding == 0)
	{
		return false;
	}
	OutNearest = static_cast<float>(FMath::Sqrt(NearestSq));
	if (!bAvoidDownedPawn || NearestSq <= FMath::Square(StandingClearance + ExtraClearance))
	{
		return false;
	}

	FVector2D Probe = Entry.Position;
	if (Arena.ResolveCircle(Probe, Entry.Radius) || !Arena.IsClearOfMovingWallTracks(Entry.Position, Entry.Radius)
		|| Arena.GetPoisonDpsAt(Entry.Position) > 0.f)
	{
		return false;
	}

	FVector2D Neighbor;
	return !Crowd.FindNearestEnemy(Entry.Position, Entry.Radius + 12.f, Neighbor, -1.f, true);
}

bool UWS2WaveDirector::TryPlanSpawnBeat(AWS2Arena& Arena, const AWS2Crowd& Crowd, int32 Count)
{
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const FVector2D Extent = Arena.GetExtent();
	const int32 FirstSide = (Wave + 3 * SpawnBeatIndex + SpawnBeatAttempt) % 4;
	const double GateDrift = PlacementRng.Range(-22.f, 22.f);
	const int32 FirstOffset = PlacementRng.RangeI(0, 4);
	constexpr double Depths[] = {96.0, 155.0, 220.0, 280.0};
	constexpr double Offsets[] = {0.0, -55.0, 55.0, -110.0, 110.0};
	constexpr float PlanningClearance = 36.f;
	for (int32 Lane = 0; Lane < 4; ++Lane)
	{
		const int32 Side = (FirstSide + Lane) % 4;
		TArray<FSpawnEntry, TInlineAllocator<5>> Group;
		for (int32 Offset = 0; Offset < Count; ++Offset)
		{
			const int32 DefIndex = Queue[Offset];
			const float Radius = Db.EnemyByIndex(DefIndex).Radius;
			FSpawnEntry Entry;
			Entry.DefIndex = DefIndex;
			Entry.Radius = Radius;
			bool bFound = false;
			for (const double Depth : Depths)
			{
				for (int32 Slot = 0; Slot < UE_ARRAY_COUNT(Offsets); ++Slot)
				{
					const double Lateral = GateDrift + Offsets[(FirstOffset + Slot) % UE_ARRAY_COUNT(Offsets)];
					Entry.Position = WS2::WaveCadence::EntrancePoint(Extent, Side, FMath::Max(Depth, Radius + 74.0), Lateral);
					if (Group.ContainsByPredicate([&Entry](const FSpawnEntry& Other)
						{ return FVector2D::DistSquared(Other.Position, Entry.Position) < FMath::Square(Other.Radius + Entry.Radius + 26.0); }))
					{
						continue;
					}
					float Nearest;
					int32 Standing;
					if (CanPlaceSpawn(Arena, Crowd, Entry, PlanningClearance, Nearest, Standing))
					{
						bFound = true;
						break;
					}
				}
				if (bFound)
				{
					break;
				}
			}
			if (!bFound)
			{
				break;
			}
			Group.Add(Entry);
		}
		if (Group.Num() > PendingSpawns.Num())
		{
			PendingSpawns = MoveTemp(Group);
			PendingSpawnSide = Side;
		}
		if (PendingSpawns.Num() == Count)
		{
			return true;
		}
	}
	if (!PendingSpawns.IsEmpty())
	{
		return true;
	}

	// If players close all gates, warn a safe opening elsewhere and keep the remaining queue ordered.
	FSpawnEntry Entry;
	Entry.DefIndex = Queue[0];
	Entry.Radius = Db.EnemyByIndex(Entry.DefIndex).Radius;
	for (int32 Attempt = 0; Attempt < 16; ++Attempt)
	{
		Entry.Position = Arena.GetRandomOpenPoint(PlacementRng, Entry.Radius);
		float Nearest;
		int32 Standing;
		if (CanPlaceSpawn(Arena, Crowd, Entry, PlanningClearance, Nearest, Standing))
		{
			PendingSpawns.Add(Entry);
			return true;
		}
	}
	return false;
}
