#include "WS2WaveDirector.h"

#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2EnemyMelee.h"
#include "WS2EvadePath.h"
#include "WS2GameMode.h"
#include "WS2PlayerPawn.h"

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

bool UWS2WaveDirector::TryChooseSpawnPosition(AWS2Arena& Arena, float Radius, FVector2D& OutPosition,
	float& OutNearest, int32& OutStanding)
{
	constexpr int32 MaxAttempts = 12;
	constexpr double SpawnClearance = 620.0;
	constexpr double PreferredMaxDistance = 1450.0;

	OutNearest = 0.f;
	OutStanding = 0;
	AWS2Crowd* Crowd = GameMode ? GameMode->GetCrowd() : nullptr;
	if (!Crowd)
	{
		return false;
	}

	TArray<FVector2D, TInlineAllocator<4>> StandingPositions;
	for (const AWS2PlayerPawn* Pawn : GameMode->GetPlayerPawns())
	{
		if (IsValid(Pawn) && !Pawn->bDown)
		{
			StandingPositions.Add(Pawn->GetArenaPos());
		}
	}
	OutStanding = StandingPositions.Num();
	if (StandingPositions.IsEmpty())
	{
		return false;
	}

	double BestDistanceSq = TNumericLimits<double>::Max();
	for (int32 Attempt = 0; Attempt < MaxAttempts; ++Attempt)
	{
		FVector2D Candidate = Arena.GetRandomOpenPoint(PlacementRng, Radius);
		// The sampler can return the arena center without verifying it.
		if (Arena.ResolveCircle(Candidate, Radius))
		{
			continue;
		}
		Candidate = Crowd->ResolveWaveSpawnPosition(Candidate, Radius, PlacementRng);
		if (Arena.ResolveCircle(Candidate, Radius))
		{
			continue;
		}

		double NearestSq = TNumericLimits<double>::Max();
		for (const FVector2D& PlayerPosition : StandingPositions)
		{
			NearestSq = FMath::Min(NearestSq, FVector2D::DistSquared(Candidate, PlayerPosition));
		}
		if (NearestSq <= FMath::Square(SpawnClearance) || NearestSq >= BestDistanceSq)
		{
			continue;
		}
		BestDistanceSq = NearestSq;
		OutPosition = Candidate;
		if (NearestSq <= FMath::Square(PreferredMaxDistance))
		{
			break;
		}
	}

	if (BestDistanceSq == TNumericLimits<double>::Max())
	{
		return false;
	}
	OutNearest = static_cast<float>(FMath::Sqrt(BestDistanceSq));
	return true;
}
