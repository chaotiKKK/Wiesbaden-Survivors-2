#include "WS2Crowd.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2EnemyNavigationProof, Log, All);

namespace
{
	constexpr int32 NavigationProofRows = 8;
	constexpr int32 Columns = 4;
	constexpr int32 EnemyCount = NavigationProofRows * Columns;
	constexpr float ObservationSeconds = 10.f;
	constexpr double NearDistance = 105.0;
	constexpr float CollisionTolerance = 0.5f;

	struct FEnemyNavProbe
	{
		int32 Slot = INDEX_NONE;
		FVector2D Start = FVector2D::ZeroVector;
		FVector2D Previous = FVector2D::ZeroVector;
		double Travel = 0.0;
		double Closest = TNumericLimits<double>::Max();
		bool bRouted = false;
		bool bReached = false;
		bool bClipped = false;
	};

	struct FEnemyNavFixture
	{
		TWeakObjectPtr<AWS2Crowd> Owner;
		TWeakObjectPtr<AWS2PlayerPawn> Target;
		TArray<FEnemyNavProbe, TInlineAllocator<EnemyCount>> Probes;
		AWS2Arena::FBlock InitialBlock;
		AWS2Arena::FBlock PreviousBlock;
		FVector2D Anchor = FVector2D::ZeroVector;
		FVector2D Forward = FVector2D::ZeroVector;
		int32 BlockIndex = INDEX_NONE;
		int32 DirectBlocked = 0;
		int32 PenetrationSamples = 0;
		double MaxPenetration = 0.0;
		double MaxWallMotion = 0.0;
		float Elapsed = 0.f;
		float FirstReach = -1.f;
		bool bFinished = false;
	};

	void WriteEnemyNavProof(const FString& Marker)
	{
		UE_LOG(LogWS2EnemyNavigationProof, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
	}

	bool IsProofPositionOpen(const AWS2Arena& Arena, const FVector2D& Point, float Radius)
	{
		FVector2D Resolved = Point;
		return !Arena.ResolveCircle(Resolved, Radius);
	}

	FVector2D BlockCenter(const AWS2Arena::FBlock& Block)
	{
		return (Block.Min + Block.Max) * 0.5;
	}

	FVector2D Transverse(const FVector2D& Forward)
	{
		return FVector2D(-Forward.Y, Forward.X);
	}

	double BlockHalfSpan(const AWS2Arena::FBlock& Block, const FVector2D& Axis)
	{
		return FMath::Abs(FVector2D::DotProduct((Block.Max - Block.Min) * 0.5, Axis));
	}

	bool CrossesBlockInterior(const AWS2Arena::FBlock& Block, const FVector2D& Forward,
		const FVector2D& Start, const FVector2D& End, double Radius)
	{
		const FVector2D Center = BlockCenter(Block);
		const double StartSide = FVector2D::DotProduct(Start - Center, Forward);
		const double EndSide = FVector2D::DotProduct(End - Center, Forward);
		if (StartSide >= 0.0 || EndSide < 0.0)
		{
			return false;
		}
		const FVector2D Crossing = FMath::Lerp(Start, End, -StartSide / (EndSide - StartSide));
		const FVector2D Across = Transverse(Forward);
		return FMath::Abs(FVector2D::DotProduct(Crossing - Center, Across)) < BlockHalfSpan(Block, Across) + Radius;
	}

	bool FindEnemyNavFixture(const AWS2Arena& Arena, float EnemyRadius, float PlayerRadius, bool bMoving,
		FEnemyNavFixture& OutFixture, TArray<FVector2D, TInlineAllocator<EnemyCount>>& OutStarts)
	{
		for (int32 BlockIndex = 0; BlockIndex < Arena.Blocks.Num(); ++BlockIndex)
		{
			const AWS2Arena::FBlock& Block = Arena.Blocks[BlockIndex];
			const UStaticMesh* Mesh = Block.Visual ? Block.Visual->GetStaticMesh() : nullptr;
			const bool bPavilion = Mesh && Mesh->GetFName() == FName(TEXT("SM_Warmerdamm_MusicPavilion"));
			// Wall 0 slides along its long X edge, so a Y approach crosses a fixed longitudinal plane.
			if (bMoving ? Block.MovingWall != 0 : !bPavilion)
			{
				continue;
			}

			const FVector2D Center = BlockCenter(Block);
			const FVector2D Directions[] = {
				FVector2D(1.0, 0.0), FVector2D(-1.0, 0.0), FVector2D(0.0, 1.0), FVector2D(0.0, -1.0)
			};
			for (int32 Direction = bMoving ? 2 : 0; Direction < UE_ARRAY_COUNT(Directions); ++Direction)
			{
				const FVector2D& Forward = Directions[Direction];
				const FVector2D Across = Transverse(Forward);
				const double HalfDepth = BlockHalfSpan(Block, Forward);
				const double AnchorDepth = bMoving ? 160.0 : 125.0;
				// The second hedge sweeps on Y; keep the fixed player off that hedge's X extent.
				const FVector2D Anchor = Center + Forward * (HalfDepth + AnchorDepth)
					+ Across * (bMoving ? -160.0 : 0.0);
				if (!IsProofPositionOpen(Arena, Anchor, PlayerRadius) || Arena.GetPoisonDpsAt(Anchor) > 0.f)
				{
					continue;
				}

				OutStarts.Reset();
				const double Pitch = 2.0 * EnemyRadius + 5.0;
				for (int32 Row = 0; Row < NavigationProofRows; ++Row)
				{
					for (int32 Column = 0; Column < Columns; ++Column)
					{
						const FVector2D Point = Center
							- Forward * (HalfDepth + EnemyRadius + 28.0 + Row * Pitch)
							+ Across * ((Column - (Columns - 1) * 0.5) * Pitch);
						if (IsProofPositionOpen(Arena, Point, EnemyRadius)
							&& CrossesBlockInterior(Block, Forward, Point, Anchor, -EnemyRadius))
						{
							OutStarts.Add(Point);
						}
					}
				}
				if (OutStarts.Num() == EnemyCount)
				{
					OutFixture.InitialBlock = Block;
					OutFixture.PreviousBlock = Block;
					OutFixture.Anchor = Anchor;
					OutFixture.Forward = Forward;
					OutFixture.BlockIndex = BlockIndex;
					OutFixture.DirectBlocked = OutStarts.Num();
					return true;
				}
			}
		}
		return false;
	}
}

void AWS2Crowd::StepEnemyNavigationProof(float Dt)
{
	static const FString Scenario = []
	{
		FString Request;
		FParse::Value(FCommandLine::Get(), TEXT("ws2enemynavproof="), Request);
		return Request;
	}();
	static const bool bMoving = Scenario == TEXT("moving");
	if ((Scenario != TEXT("1") && !bMoving) || GetNetMode() != NM_Standalone
		|| !Arena || !GameMode || !GameMode->IsRunStarted())
	{
		return;
	}

	static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyenemynav"));
	const TCHAR* Mode = bLegacy ? TEXT("legacy") : TEXT("candidate");
	const TCHAR* Case = bMoving ? TEXT("moving_hedge") : TEXT("pavilion");
	static FEnemyNavFixture Fixture;
	if (Fixture.Owner.Get() != this)
	{
		Fixture = FEnemyNavFixture{};
		Fixture.Owner = this;
	}
	if (Fixture.bFinished)
	{
		return;
	}

	auto Fail = [&](const TCHAR* Reason)
	{
		Fixture.bFinished = true;
		WriteEnemyNavProof(FString::Printf(TEXT("ENEMY NAV RESULT mode=%s case=%s result=FAIL reason=%s"), Mode, Case, Reason));
	};

	if (Arena->GetDef().Id != TEXT("warmerdamm"))
	{
		Fail(TEXT("requires_warmerdamm"));
		return;
	}

	if (Fixture.BlockIndex == INDEX_NONE)
	{
		AWS2PlayerPawn* Target = NearestPlayer(Arena->GetCenter());
		UWS2WaveDirector* Director = GameMode->GetDirector();
		if (!Target || !Director || !Director->IsWaveActive() || !Target->bInvulnerable)
		{
			return;
		}

		const WS2::FEnemyDef* Runner = WS2::FDatabase::Get().FindEnemy(TEXT("runner"));
		TArray<FVector2D, TInlineAllocator<EnemyCount>> Starts;
		if (!Runner || Runner->bFly || Runner->AI != TEXT("chase")
			|| !FindEnemyNavFixture(*Arena, Runner->Radius, Target->GetRadius(), bMoving, Fixture, Starts))
		{
			Fail(TEXT("no_clear_obstruction_fixture"));
			return;
		}

		Director->StopRun(false);
		ClearAll();
		Fixture.Target = Target;
		TInlineComponentArray<UWS2WeaponComponent*> Weapons(Target);
		for (UWS2WeaponComponent* Weapon : Weapons)
		{
			Weapon->SetComponentTickEnabled(false);
		}
		Target->SetActorTickEnabled(false);
		const FVector2D TargetWorld = Arena->ArenaToWorld(Fixture.Anchor);
		Target->SetActorLocation(FVector(TargetWorld.X, TargetWorld.Y, Target->GetActorLocation().Z));

		for (const FVector2D& Position : Starts)
		{
			const int32 Slot = SpawnEnemy(*Runner, Position, false, true);
			if (!Enemies.IsValidIndex(Slot))
			{
				Fail(TEXT("spawn_failed"));
				return;
			}
			FEnemyNavProbe& Probe = Fixture.Probes.AddDefaulted_GetRef();
			Probe.Slot = Slot;
			Probe.Start = Position;
			Probe.Previous = Position;
			Probe.Closest = FVector2D::Distance(Position, Fixture.Anchor);
		}

		const AWS2Arena::FBlock& Block = Fixture.InitialBlock;
		WriteEnemyNavProof(FString::Printf(
			TEXT("ENEMY NAV START mode=%s case=%s arena=warmerdamm spawned=%d direct_blocked=%d block=%d wall=%.2f,%.2f,%.2f,%.2f anchor=%.2f,%.2f axis=%.0f,%.0f first=%.2f,%.2f last=%.2f,%.2f enemy=runner radius=%.1f speed=%.1f"),
			Mode, Case, Fixture.Probes.Num(), Fixture.DirectBlocked, Fixture.BlockIndex, Block.Min.X, Block.Min.Y, Block.Max.X, Block.Max.Y,
			Fixture.Anchor.X, Fixture.Anchor.Y, Fixture.Forward.X, Fixture.Forward.Y, Starts[0].X, Starts[0].Y,
			Starts.Last().X, Starts.Last().Y, Runner->Radius, Runner->Speed));
		return;
	}

	const AWS2PlayerPawn* Target = Fixture.Target.Get();
	if (!Target || !Target->GetArenaPos().Equals(Fixture.Anchor, 0.1) || !Target->bInvulnerable
		|| !IsProofPositionOpen(*Arena, Fixture.Anchor, Target->GetRadius()) || !Arena->Blocks.IsValidIndex(Fixture.BlockIndex))
	{
		Fail(TEXT("target_or_geometry_changed"));
		return;
	}

	Fixture.Elapsed += Dt;
	const AWS2Arena::FBlock& Block = Arena->Blocks[Fixture.BlockIndex];
	Fixture.MaxWallMotion = FMath::Max(Fixture.MaxWallMotion, FVector2D::Distance(Block.Min, Fixture.InitialBlock.Min));
	int32 Routed = 0;
	int32 Reached = 0;
	int32 Clipped = 0;
	int32 StillBehind = 0;
	double TotalTravel = 0.0;
	double TotalDisplacement = 0.0;
	double BestNear = TNumericLimits<double>::Max();
	const FVector2D Center = BlockCenter(Block);
	for (FEnemyNavProbe& Probe : Fixture.Probes)
	{
		if (!Enemies.IsValidIndex(Probe.Slot) || !Enemies[Probe.Slot].bAlive || AliveCount != EnemyCount)
		{
			Fail(TEXT("cohort_changed"));
			return;
		}

		const FEnemy& Enemy = Enemies[Probe.Slot];
		const double PreviousSide = FVector2D::DotProduct(Probe.Previous - BlockCenter(Fixture.PreviousBlock), Fixture.Forward);
		const double Side = FVector2D::DotProduct(Enemy.Pos - Center, Fixture.Forward);
		if (PreviousSide < 0.0 && Side >= 0.0)
		{
			// Use the wall at the crossing instant in the moving-hedge case.
			const double Fraction = -PreviousSide / (Side - PreviousSide);
			AWS2Arena::FBlock Interpolated = Block;
			Interpolated.Min = FMath::Lerp(Fixture.PreviousBlock.Min, Block.Min, Fraction);
			Interpolated.Max = FMath::Lerp(Fixture.PreviousBlock.Max, Block.Max, Fraction);
			const double Radius = Enemy.Radius - CollisionTolerance;
			if (CrossesBlockInterior(Interpolated, Fixture.Forward, Probe.Previous, Enemy.Pos, Radius))
			{
				Probe.bClipped = true;
			}
			else
			{
				Probe.bRouted = true;
			}
		}

		Probe.Travel += FVector2D::Distance(Probe.Previous, Enemy.Pos);
		Probe.Previous = Enemy.Pos;
		const double Distance = FVector2D::Distance(Enemy.Pos, Fixture.Anchor);
		Probe.Closest = FMath::Min(Probe.Closest, Distance);
		if (Probe.bRouted && Distance <= NearDistance)
		{
			Probe.bReached = true;
			if (Fixture.FirstReach < 0.f)
			{
				Fixture.FirstReach = Fixture.Elapsed;
			}
		}

		FVector2D Resolved = Enemy.Pos;
		if (Arena->ResolveCircle(Resolved, Enemy.Radius - CollisionTolerance))
		{
			++Fixture.PenetrationSamples;
			Fixture.MaxPenetration = FMath::Max(Fixture.MaxPenetration, FVector2D::Distance(Enemy.Pos, Resolved));
		}
		Routed += Probe.bRouted ? 1 : 0;
		Reached += Probe.bReached ? 1 : 0;
		Clipped += Probe.bClipped ? 1 : 0;
		StillBehind += Side < 0.0 ? 1 : 0;
		TotalTravel += Probe.Travel;
		TotalDisplacement += FVector2D::Distance(Probe.Start, Enemy.Pos);
		BestNear = FMath::Min(BestNear, Probe.Closest);
	}
	Fixture.PreviousBlock = Block;

	if (Fixture.Elapsed >= ObservationSeconds)
	{
		Fixture.bFinished = true;
		const TCHAR* Reason = Clipped > 0 || Fixture.PenetrationSamples > 0 ? TEXT("blocking_geometry_penetrated")
			: bMoving && Fixture.MaxWallMotion < 25.0 ? TEXT("wall_did_not_move")
			: !bLegacy && Reached < EnemyCount * 3 / 4 ? TEXT("too_few_reached")
			: TEXT("ok");
		const bool bPassed = FCString::Strcmp(Reason, TEXT("ok")) == 0;
		WriteEnemyNavProof(FString::Printf(
			TEXT("ENEMY NAV RESULT mode=%s case=%s result=%s reason=%s spawned=%d direct_blocked=%d routed=%d reached=%d still_behind=%d clipped=%d penetration_samples=%d max_penetration=%.2f best_near=%.2f first_reach=%.2f mean_travel=%.2f mean_displacement=%.2f seconds=%.3f wall_motion=%.2f final_wall=%.2f,%.2f,%.2f,%.2f"),
			Mode, Case, bPassed ? TEXT("PASS") : TEXT("FAIL"), Reason, Fixture.Probes.Num(), Fixture.DirectBlocked,
			Routed, Reached, StillBehind, Clipped, Fixture.PenetrationSamples, Fixture.MaxPenetration, BestNear, Fixture.FirstReach,
			TotalTravel / EnemyCount, TotalDisplacement / EnemyCount, Fixture.Elapsed, Fixture.MaxWallMotion,
			Block.Min.X, Block.Min.Y, Block.Max.X, Block.Max.Y));
	}
}
