#include "WS2WaveDirector.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2EnemyMelee.h"
#include "WS2EvadePath.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveCadence.h"
#include "WS2WaveSpawnPlacementPolicy.h"
#include "WS2CombatCameraFraming.h"

namespace
{
	constexpr double StandingSpawnClearance = 268.0;
}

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
	if (!bAvoidDownedPawn || NearestSq <= FMath::Square(StandingSpawnClearance + ExtraClearance))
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

bool UWS2WaveDirector::MeasureSpawnCamera(const FVector2D& ArenaPosition, bool& bOutBehind,
	bool& bOutOnScreen, FVector2D& OutScreen, double MarginPixels) const
{
	bOutBehind = false;
	bOutOnScreen = false;
	OutScreen = FVector2D::ZeroVector;
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const AWS2Arena* Arena = GameMode ? GameMode->GetArena() : nullptr;
	if (!PC || !PC->IsLocalController() || !Arena)
	{
		return false;
	}
	int32 SizeX = 0;
	int32 SizeY = 0;
	PC->GetViewportSize(SizeX, SizeY);
	if (SizeX <= 0 || SizeY <= 0)
	{
		return false;
	}
	const FVector2D World2D = Arena->ArenaToWorld(ArenaPosition);
	const FVector WorldPos(World2D.X, World2D.Y, 8.0);
	FVector CameraLocation;
	FRotator CameraRotation;
	PC->GetPlayerViewPoint(CameraLocation, CameraRotation);
	bOutBehind = FVector::DotProduct(CameraRotation.Vector(), WorldPos - CameraLocation) <= 0.0;
	FVector2D Screen;
	if (!PC->ProjectWorldLocationToScreen(WorldPos, Screen, false))
	{
		// Behind the camera or outside the near plane; the dot test above decides.
		return true;
	}
	OutScreen = Screen;
	// A planning margin keeps the spawn clearly outside the frame; the release
	// check uses margin 0 so the proof measures the actual frame edge.
	const double Margin = FMath::Max(0.0, MarginPixels);
	bOutOnScreen = Screen.X >= -Margin && Screen.Y >= -Margin &&
		Screen.X <= static_cast<double>(SizeX) + Margin && Screen.Y <= static_cast<double>(SizeY) + Margin;
	return true;
}

bool UWS2WaveDirector::TryPlanSpawnBeat(AWS2Arena& Arena, const AWS2Crowd& Crowd, int32 Count, float SecondsAfterWarning)
{
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const TArray<AWS2PlayerPawn*>& Players = GameMode->GetPlayerPawns();
	constexpr float PlanningClearance = 98.f;
	// The tighter combat framing lets attackers enter sooner, but all spawn
	// candidates still obey the off-screen and player-clearance checks below.
	constexpr double PreferredDistance = 480.0;
	constexpr int32 NearSamplesPerFlank = 7;
	constexpr int32 SamplesPerFlank = NearSamplesPerFlank + 3;

	TArray<FVector2D, TInlineAllocator<4>> StandingPositions;
	TArray<FVector2D, TInlineAllocator<4>> ViewingPositions;
	for (const AWS2PlayerPawn* Pawn : Players)
	{
		if (IsValid(Pawn))
		{
			ViewingPositions.Add(Pawn->GetArenaPos());
			if (!Pawn->bDown) StandingPositions.Add(Pawn->GetArenaPos());
		}
	}
	if (StandingPositions.IsEmpty())
	{
		return false;
	}
	// Client cameras are local-only. Plan for a wide viewport and some growth
	// during the warning. Small arenas or separated players can cover every spawn.
	const bool bBoss = Crowd.HasBossAlive();
	const int32 ForecastAlive = Crowd.GetAliveCount() + Count + 8;
	const FVector2D ConservativeHalfView = WS2::CombatFraming::EstimatedHalfView(Arena.GetExtent(), ForecastAlive, bBoss);
	const double CameraLeadMargin = bBoss ? 180.0 : 100.0;

	const bool bOpeningChamber = GameMode->IsBrandmauerMatch() && Wave <= 2 && SpawnBeatIndex < 3;
	// In the first chapter the machines favour the front. During the breach
	// they approach from opposing flanks. Every placement keeps the normal
	// visibility, distance and safety scoring across all four sides.
	const int32 FirstFlank = bOpeningChamber
		? (Wave == 1 ? 0 : 1 + 2 * (SpawnBeatIndex % 2))
		: (Wave + 3 * SpawnBeatIndex + SpawnBeatAttempt) % 4;
	const int32 FlankStride = bOpeningChamber ? (Wave == 1 ? 0 : 2) : 3;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FSpawnEntry Entry;
		Entry.DefIndex = Queue[Index];
		const WS2::FEnemyDef& Enemy = Db.EnemyByIndex(Entry.DefIndex);
		Entry.Radius = Enemy.Radius;
		const bool bGroundContact = !Enemy.bFly && (Enemy.AI == TEXT("chase") || Enemy.AI == TEXT("tank"));
		const WS2::SpawnPlacement::FLateContactWindow ContactWindow = WS2::SpawnPlacement::LateContactWindow(
			bGroundContact, Queue.Num(), Enemy.Speed, Entry.Radius, SecondsAfterWarning);
		const double NearMinimum = ContactWindow.IsActive() ? StandingSpawnClearance + PlanningClearance + 2.0 : 386.0;
		const double NearMaximum = ContactWindow.NearSampleLimit(NearMinimum, 640.0);
		const FVector2D Focus = StandingPositions[(SpawnBeatIndex + Index) % StandingPositions.Num()];
		const int32 PreferredFlank = (FirstFlank + Index * FlankStride) % 4;
		const auto AdjacentToPending = [this, &Entry]
		{
			return PendingSpawns.ContainsByPredicate([&Entry](const FSpawnEntry& Other)
			{
				return FVector2D::DistSquared(Other.Position, Entry.Position) <
					FMath::Square(Other.Radius + Entry.Radius + 64.0);
			});
		};
		double BestScore = TNumericLimits<double>::Max();
		double BestShortfall = TNumericLimits<double>::Max();
		FSpawnEntry Best;
		for (int32 FlankIndex = 0; FlankIndex < 4; ++FlankIndex)
		{
			Entry.Side = (PreferredFlank + FlankIndex) % 4;
			for (int32 Sample = 0; Sample < SamplesPerFlank; ++Sample)
			{
				const double Angle = (Entry.Side * 90.0 + PlacementRng.Range(-41.f, 41.f)) * UE_PI / 180.0;
				const double Distance = Sample < NearSamplesPerFlank
					? PlacementRng.Range(static_cast<float>(NearMinimum), static_cast<float>(NearMaximum))
					: PlacementRng.Range(640.f, 1040.f);
				Entry.Position = Focus + FVector2D(FMath::Sin(Angle), -FMath::Cos(Angle)) * Distance;
				if (AdjacentToPending())
				{
					continue;
				}

				float Nearest;
				int32 Standing;
				if (!CanPlaceSpawn(Arena, Crowd, Entry, PlanningClearance, Nearest, Standing))
				{
					continue;
				}
				const bool bOpenApproach = WS2EnemyMelee::IsClear(Arena, Entry.Position, Focus);
				bool bCameraBehind = false;
				bool bCameraOnScreen = false;
				FVector2D CameraScreen;
				const bool bCamera = MeasureSpawnCamera(Entry.Position, bCameraBehind, bCameraOnScreen, CameraScreen);
				if (bCamera && (bCameraBehind || bCameraOnScreen))
				{
					++WaveCameraBlockedSides[Entry.Side];
					continue;
				}
				int32 EstimatedViews = 0;
				if (!bCamera)
				{
					// No local view (dedicated/LAN): keep the documented estimate.
					for (const FVector2D& Viewer : ViewingPositions)
					{
						if (!WS2::SpawnPlacement::OutsideEstimatedView(Entry.Position, Viewer,
							ConservativeHalfView, CameraLeadMargin + Entry.Radius)) ++EstimatedViews;
					}
				}
				const double ViewPenalty = bCamera ? 0.0 : WS2::SpawnPlacement::VisibilityPenalty(EstimatedViews);
				// Placement-only balance: the least-used released lane is cheaper.
				// This keeps both off-screen flanks within one spawn of each other.
				const double BalancePenalty = WaveSpawnSides[Entry.Side] * 30.0;
				const double Score = ViewPenalty + BalancePenalty + FMath::Abs(Distance - PreferredDistance)
					+ FlankIndex * 56.0 + (bOpenApproach ? 0.0 : 135.0);
				// Among comparably reachable positions keep the existing visibility and flank preference.
				const double Shortfall = ContactWindow.Shortfall(Distance, bOpenApproach);
				if (Shortfall < BestShortfall || (Shortfall == BestShortfall && Score < BestScore))
				{
					BestShortfall = Shortfall;
					BestScore = Score;
					Best = Entry;
				}
			}
		}

		if (Best.DefIndex == INDEX_NONE)
		{
			Entry.Side = INDEX_NONE;
			for (int32 Attempt = 0; Attempt < 16; ++Attempt)
			{
				Entry.Position = Arena.GetRandomOpenPoint(PlacementRng, Entry.Radius);
				bool bFallbackBehind = false;
				bool bFallbackOnScreen = false;
				FVector2D FallbackScreen;
				if (MeasureSpawnCamera(Entry.Position, bFallbackBehind, bFallbackOnScreen, FallbackScreen)
					&& (bFallbackBehind || bFallbackOnScreen))
				{
					continue;
				}
				float Nearest;
				int32 Standing;
				if (AdjacentToPending())
				{
					continue;
				}
				if (CanPlaceSpawn(Arena, Crowd, Entry, PlanningClearance, Nearest, Standing))
				{
					Best = Entry;
					break;
				}
			}
		}
		if (Best.DefIndex == INDEX_NONE)
		{
			break;
		}
		const double Distance = FVector2D::Distance(Focus, Best.Position);
		const bool bOpen = WS2EnemyMelee::IsClear(Arena, Best.Position, Focus);
		const double Shortfall = ContactWindow.Shortfall(Distance, bOpen);
		if (bTraceWaveApproach && ContactWindow.IsActive())
		{
			Best.ApproachLimit = ContactWindow.DistanceLimit;
			Best.PlannedDistance = Distance;
			Best.PlannedShortfall = Shortfall;
			Best.PlannedRemaining = SecondsAfterWarning;
			Best.bPlannedOpen = bOpen;
		}
		PendingSpawns.Add(Best);
	}
	return !PendingSpawns.IsEmpty();
}
