#include "WS2Crowd.h"

#include "Algo/Count.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ScopeExit.h"
#include "WS2Arena.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2ProjectileCover.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

namespace
{
	constexpr int32 CoverHordeSize = 300;
	constexpr int32 ProofComplete = MAX_int32;
	constexpr float ShotRadius = WS2ProjectileCover::FriendlyRadius(0.f);
	constexpr float ProofDamage = 8.f;
	constexpr float TargetHp = 50.f;
	constexpr float ShotStep = 0.045f;
	constexpr double SetupSeconds = 1.4;
	constexpr double CaseSeconds = 0.7;
	constexpr double ShotFromFace = 178.0;
	constexpr double FirstFromFace = 104.0;
	constexpr double SecondFromFace = 48.0;
	constexpr double BehindWall = 48.0;
	constexpr double OpenTravel = 126.0;

	struct FCoverProofSite
	{
		int32 BlockIndex = INDEX_NONE;
		FVector2D Face = FVector2D::ZeroVector;
		FVector2D Normal = FVector2D::ZeroVector;
		FVector2D OpenStart = FVector2D::ZeroVector;
	};

	const TCHAR* CoverCaseNames[] = { TEXT("blocked"), TEXT("clear"), TEXT("before"), TEXT("pierce"), TEXT("water") };

	bool OpenPosition(const AWS2Arena& Arena, const FVector2D& Position, float Radius)
	{
		FVector2D Resolved = Position;
		return !Arena.ResolveCircle(Resolved, Radius);
	}

	bool OpenLane(const AWS2Arena& Arena, const FVector2D& Start, const FVector2D& End, float Radius)
	{
		const int32 Steps = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(Start, End) / 5.0));
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			if (!OpenPosition(Arena, FMath::Lerp(Start, End, static_cast<double>(Step) / Steps), Radius))
			{
				return false;
			}
		}
		return true;
	}

	FVector2D TangentTo(const FVector2D& Normal)
	{
		return FVector2D(-Normal.Y, Normal.X);
	}

	double ThicknessAlong(const AWS2Arena::FBlock& Block, const FVector2D& Normal)
	{
		return FMath::Abs(FVector2D::DotProduct(Block.Max - Block.Min, Normal));
	}

	double DistanceToLaneSquared(const FVector2D& Position, const FVector2D& Start, const FVector2D& End)
	{
		const FVector2D Direction = End - Start;
		const double Alpha = FMath::Clamp(FVector2D::DotProduct(Position - Start, Direction) / Direction.SizeSquared(), 0.0, 1.0);
		return FVector2D::DistSquared(Position, Start + Direction * Alpha);
	}

	FCoverProofSite FindCoverSite(const AWS2Arena& Arena, float BodyRadius)
	{
		FCoverProofSite Best;
		double BestScore = TNumericLimits<double>::Max();
		const FVector2D Directions[] = { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) };
		for (int32 BlockIndex = 0; BlockIndex < Arena.Blocks.Num(); ++BlockIndex)
		{
			const AWS2Arena::FBlock& Block = Arena.Blocks[BlockIndex];
			if (!Block.Visual || Block.MovingWall != INDEX_NONE)
			{
				continue;
			}
			const FVector2D Mid = (Block.Min + Block.Max) * 0.5;
			for (const FVector2D& Normal : Directions)
			{
				const double Thickness = ThicknessAlong(Block, Normal);
				if (Thickness < 20.0 || Thickness > 300.0)
				{
					continue;
				}
				const FVector2D Face = Mid + Normal * (Thickness * 0.5);
				const FVector2D Tangent = TangentTo(Normal);
				const double Score = FVector2D::Distance(Face, Arena.GetCenter()) + (Block.bCover ? 0.0 : 320.0);
				if (Score >= BestScore || !OpenLane(Arena, Face + Normal * 11.0, Face + Normal * ShotFromFace, ShotRadius)
					|| !OpenPosition(Arena, Face + Normal * FirstFromFace, BodyRadius)
					|| !OpenPosition(Arena, Face + Normal * SecondFromFace, BodyRadius)
					|| !OpenPosition(Arena, Face - Normal * (Thickness + BehindWall), BodyRadius))
				{
					continue;
				}
				WS2ProjectileCover::FHit Hit;
				if (!WS2ProjectileCover::FirstContact(Face + Normal * ShotFromFace, Face - Normal * (Thickness + BehindWall),
					ShotRadius, Arena.Blocks, Hit) || Hit.BlockIndex != BlockIndex || !Hit.Point.Equals(Face, 0.01))
				{
					continue;
				}
				for (const double Offset : { 22.0, -148.0, 55.0, -181.0 })
				{
					const FVector2D ClearStart = Face + Normal * 135.0 + Tangent * Offset;
					const FVector2D ClearEnd = ClearStart + Tangent * OpenTravel;
					if (OpenLane(Arena, ClearStart, ClearEnd, ShotRadius) && OpenPosition(Arena, ClearEnd, BodyRadius))
					{
						Best = { BlockIndex, Face, Normal, ClearStart };
						BestScore = Score;
						break;
					}
				}
			}
		}
		return Best;
	}
}

bool AWS2Crowd::StepProjectileCoverProof()
{
	static const bool bEnabled = []
	{
		int32 Requested = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2coverproof="), Requested) && Requested > 0;
	}();
	if (!bEnabled || !GameMode || !GameMode->IsRunStarted() || !Arena)
	{
		return false;
	}
	if (CoverProofCaseIndex == ProofComplete)
	{
		return true;
	}

	const bool bHost = GetNetMode() == NM_ListenServer;
	const TCHAR* RoleName = bHost ? TEXT("host") : TEXT("solo");
	const int32 ExpectedPlayers = bHost ? 2 : 1;
	const double Now = GetWorld()->GetTimeSeconds();
	const auto Finish = [&](bool bPassed, const TCHAR* Reason)
	{
		CoverProofCaseIndex = ProofComplete;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("COVER PROOF RESULT result=%s role=%s players=%d alive=%d reason=%s"),
			bPassed ? TEXT("PASS") : TEXT("FAIL"), RoleName, Players.Num(), AliveCount, Reason));
		return true;
	};

	if (CoverProofCaseIndex == INDEX_NONE)
	{
		if (Players.Num() != ExpectedPlayers)
		{
			return false;
		}
		for (const AWS2PlayerPawn* Pawn : Players)
		{
			if (!IsValid(Pawn) || Pawn->bDown)
			{
				return false;
			}
		}
		UWS2WaveDirector* Director = GameMode->GetDirector();
		const WS2::FEnemyDef* Walker = WS2::FDatabase::Get().FindEnemy(TEXT("walker"));
		if (!Director || !Walker)
		{
			return Finish(false, TEXT("fixture_dependencies"));
		}
		const FCoverProofSite Site = FindCoverSite(*Arena, Walker->Radius);
		if (Site.BlockIndex == INDEX_NONE)
		{
			return Finish(false, TEXT("fixture_missing_visible_wall"));
		}
		CoverProofCaseIndex = 0;
		CoverProofBlockIndex = Site.BlockIndex;
		CoverProofPoint = Site.Face;
		CoverProofNormal = Site.Normal;
		CoverProofOpen = Site.OpenStart;
		Director->SetComponentTickEnabled(false);
		// Compare the same lane across the timed shots. The live wall phase may
		// otherwise put moving cover in front of the selected fixed block.
		Arena->SetActorTickEnabled(false);
		ClearAll();

		const FVector2D Tangent = TangentTo(Site.Normal);
		for (int32 PlayerIndex = 0; PlayerIndex < Players.Num(); ++PlayerIndex)
		{
			AWS2PlayerPawn* Pawn = Players[PlayerIndex];
			FVector2D Position = Site.Face + Site.Normal * 156.0 + Tangent * (PlayerIndex == 0 ? 108.0 : -106.0);
			Arena->ResolveCircle(Position, Pawn->GetRadius());
			Pawn->SetActorLocation(FVector(Arena->ArenaToWorld(Position), Pawn->GetActorLocation().Z),
				false, nullptr, ETeleportType::TeleportPhysics);
			Pawn->ForceNetUpdate();
			if (UWS2WeaponComponent* Weapon = Pawn->GetWeapon())
			{
				Weapon->SetComponentTickEnabled(false);
			}
		}

		const FVector2D Front = Site.Face + Site.Normal * FirstFromFace;
		const FVector2D Second = Site.Face + Site.Normal * SecondFromFace;
		const FVector2D Back = Site.Face - Site.Normal * (ThicknessAlong(Arena->Blocks[Site.BlockIndex], Site.Normal) + BehindWall);
		const FVector2D From = Site.Face + Site.Normal * ShotFromFace;
		const FVector2D OpenEnd = Site.OpenStart + Tangent * OpenTravel;
		const FVector2D InitialTargets[] = { Front, Second, Back };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(InitialTargets); ++Index)
		{
			if (SpawnEnemy(*Walker, InitialTargets[Index], false, true) != Index)
			{
				return Finish(false, TEXT("fixture_target_slots"));
			}
		}

		TArray<FVector2D> Positions;
		const double Clearance = Walker->Radius + ShotRadius + 6.f;
		for (int32 Y = -1100; Y <= 1100; Y += 35)
		{
			for (int32 X = -1100; X <= 1100; X += 35)
			{
				const FVector2D Candidate = Site.Face + FVector2D(X, Y);
				if (DistanceToLaneSquared(Candidate, From, Back) > FMath::Square(Clearance)
					&& DistanceToLaneSquared(Candidate, Site.OpenStart, OpenEnd) > FMath::Square(Clearance)
					&& OpenPosition(*Arena, Candidate, Walker->Radius))
				{
					Positions.Add(Candidate);
				}
			}
		}
		Positions.StableSort([Center = Site.Face](const FVector2D& A, const FVector2D& B)
		{
			return FVector2D::DistSquared(A, Center) < FVector2D::DistSquared(B, Center);
		});
		for (const FVector2D& Position : Positions)
		{
			SpawnEnemy(*Walker, Position, false, true);
			if (AliveCount == CoverHordeSize)
			{
				break;
			}
		}
		if (AliveCount != CoverHordeSize)
		{
			return Finish(false, TEXT("fixture_incomplete_horde"));
		}
		NextCoverProofAt = Now + SetupSeconds;
		return true;
	}

	if (Now < NextCoverProofAt)
	{
		return true;
	}
	if (CoverProofCaseIndex == UE_ARRAY_COUNT(CoverCaseNames))
	{
		return Finish(true, TEXT("complete"));
	}
	if (!Arena->Blocks.IsValidIndex(CoverProofBlockIndex) || Enemies.Num() < 3)
	{
		return Finish(false, TEXT("fixture_lost_targets"));
	}

	const int32 Case = CoverProofCaseIndex;
	const bool bClear = Case == 1;
	const bool bBefore = Case == 2;
	const bool bPierce = Case == 3;
	const bool bWater = Case == 4;
	const bool bFrontTargets = bBefore || bPierce;
	const FVector2D Normal = CoverProofNormal;
	const FVector2D Tangent = TangentTo(Normal);
	const double Thickness = ThicknessAlong(Arena->Blocks[CoverProofBlockIndex], Normal);
	const FVector2D From = bClear ? CoverProofOpen : CoverProofPoint + Normal * ShotFromFace;
	const FVector2D Back = CoverProofPoint - Normal * (Thickness + BehindWall);
	const FVector2D To = bClear ? From + Tangent * OpenTravel : Back;

	Enemies[0].Pos = bClear ? To : CoverProofPoint + Normal * FirstFromFace;
	Enemies[1].Pos = CoverProofPoint + Normal * SecondFromFace;
	Enemies[2].Pos = Back;
	if (!bFrontTargets && !bClear)
	{
		Enemies[0].Pos = From + Tangent * 74.f;
	}
	if (!bPierce)
	{
		Enemies[1].Pos = From - Tangent * 74.f;
	}
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Enemies[Index].MaxHp = TargetHp;
		Enemies[Index].Hp = TargetHp;
		Enemies[Index].Armor = 0.f;
	}
	RebuildGrid();

	const auto IsCoverEffect = [](const FWS2WeaponFx& Effect)
	{
		return Effect.Kind == EWS2WeaponFxKind::CoverSpark || Effect.Kind == EWS2WeaponFxKind::CoverSplash;
	};
	const int32 OldCoverEffects = Algo::CountIf(ActiveWeaponFx, IsCoverEffect);
	const FVector2D Delta = To - From;
	const EWS2WeaponStyle Style = bWater ? EWS2WeaponStyle::Water : EWS2WeaponStyle::Brass;
	SpawnProjectileEx(From, Delta.GetSafeNormal(), ProofDamage, Delta.Size() / ShotStep, 1, 0.f, bPierce ? 3.f : 0.f,
		false, 0.f, 0.f, FString(), 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, nullptr, 1.f, Style, nullptr, EWS2ProjectileSilhouette::Family, nullptr, FString());
	UpdateProjectiles(ShotStep);

	const int32 LastCoverIndex = ActiveWeaponFx.FindLastByPredicate(IsCoverEffect);
	const FWS2WeaponFx* LastCover = ActiveWeaponFx.IsValidIndex(LastCoverIndex) ? &ActiveWeaponFx[LastCoverIndex] : nullptr;
	const int32 NewCoverEffects = Algo::CountIf(ActiveWeaponFx, IsCoverEffect) - OldCoverEffects;
	const bool bExpectedCover = !bClear && !bBefore;
	const TCHAR* KindName = NewCoverEffects == 1 && LastCover
		? (LastCover->Kind == EWS2WeaponFxKind::CoverSplash ? TEXT("coversplash") : TEXT("coverspark")) : TEXT("none");
	const float FrontGain = TargetHp - Enemies[0].Hp;
	const float SecondGain = TargetHp - Enemies[1].Hp;
	const float BackGain = TargetHp - Enemies[2].Hp;
	const int32 Remaining = Projectiles.Num();
	const bool bPassed = AliveCount == CoverHordeSize && Remaining == 0
		&& FMath::IsNearlyEqual(FrontGain, bFrontTargets || bClear ? ProofDamage : 0.f)
		&& FMath::IsNearlyEqual(SecondGain, bPierce ? ProofDamage : 0.f)
		&& FMath::IsNearlyZero(BackGain) && NewCoverEffects == (bExpectedCover ? 1 : 0)
		&& (!bExpectedCover || (LastCover && LastCover->Kind == (bWater ? EWS2WeaponFxKind::CoverSplash : EWS2WeaponFxKind::CoverSpark)
			&& LastCover->Start.Equals(Arena->ArenaToWorld(CoverProofPoint), 0.1)));
	WS2PackageTrace::Write(FString::Printf(
		TEXT("COVER PROOF CASE name=%s result=%s alive=%d preGain=%.3f postGain=%.3f secondGain=%.3f impacts=%d kind=%s remaining=%d travel=%.3f thickness=%.3f"),
		CoverCaseNames[Case], bPassed ? TEXT("PASS") : TEXT("FAIL"), AliveCount, FrontGain, BackGain, SecondGain,
		NewCoverEffects, KindName, Remaining, Delta.Size(), Thickness));
	Projectiles.Reset();
	if (!bPassed)
	{
		return Finish(false, CoverCaseNames[Case]);
	}
	++CoverProofCaseIndex;
	NextCoverProofAt = Now + CaseSeconds;
	return true;
}

bool AWS2Crowd::StepEnemyProjectileCoverProof()
{
	static const bool bEnabled = FParse::Param(FCommandLine::Get(), TEXT("ws2enemycoverproof"));
	if (!bEnabled || !GameMode || !GameMode->IsRunStarted() || !Arena ||
		GetNetMode() != NM_Standalone || Players.Num() != 1 || !IsValid(Players[0]))
	{
		return false;
	}
	if (bEnemyProjectileCoverProofComplete)
	{
		return true;
	}

	AWS2PlayerPawn& Pawn = *Players[0];
	const FCoverProofSite Site = FindCoverSite(*Arena, Pawn.GetRadius());
	UWS2WaveDirector* Director = GameMode->GetDirector();
	const WS2::FDatabase& Database = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Spitter = Database.FindEnemy(TEXT("spitter"));
	const WS2::FEnemyDef* Mortar = Database.FindEnemy(TEXT("mortar"));
	bEnemyProjectileCoverProofComplete = true;
	if (Site.BlockIndex == INDEX_NONE || !Director || !Spitter || !Mortar || Pawn.bDown)
	{
		WS2PackageTrace::Write(TEXT("ENEMY COVER PROOF RESULT result=FAIL reason=fixture_dependencies"));
		return true;
	}

	Director->SetComponentTickEnabled(false);
	Arena->SetActorTickEnabled(false);
	if (UWS2WeaponComponent* Weapon = Pawn.GetWeapon())
	{
		Weapon->SetComponentTickEnabled(false);
	}
	Pawn.bInvulnerable = false;
	Pawn.Armor = 0.f;
	Pawn.DodgePct = 0.f;

	const auto IsCoverSpark = [](const FWS2WeaponFx& Effect)
	{
		return Effect.Kind == EWS2WeaponFxKind::CoverSpark;
	};
	const auto MovePawn = [this, &Pawn](const FVector2D& Position)
	{
		const FVector2D WorldTarget = Arena->ArenaToWorld(Position);
		Pawn.SetActorLocation(FVector(WorldTarget, Pawn.GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	};
	const auto Prepare = [this, &Pawn, &MovePawn](const WS2::FEnemyDef& EnemyDef, const FVector2D& From, const FVector2D& To)
	{
		ClearAll();
		Pawn.Hp = Pawn.MaxHp;
		MovePawn(To);
		const int32 Index = SpawnEnemy(EnemyDef, From, false, true);
		if (Enemies.IsValidIndex(Index))
		{
			Enemies[Index].FireTimer = 0.f;
		}
		return Index;
	};

	const auto RunGroundCase = [this, &Pawn, &Site, &IsCoverSpark, &Prepare, Spitter](const TCHAR* Name,
		const FVector2D& From, const FVector2D& To, bool bShouldStop)
	{
		const int32 EnemyIndex = Prepare(*Spitter, From, To);
		if (!Enemies.IsValidIndex(EnemyIndex))
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("ENEMY COVER PROOF CASE name=%s result=FAIL reason=no_enemy"), Name));
			return false;
		}
		FEnemy& Enemy = Enemies[EnemyIndex];
		Enemy.bTelegraphedShooter = false;
		const FVector2D Delta = To - From;
		UpdateEnemyProfile(Enemy, 0.01f, To, Delta.Size());
		if (EnemyProjectiles.Num() != 1)
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("ENEMY COVER PROOF CASE name=%s result=FAIL reason=no_projectile"), Name));
			return false;
		}

		const float Damage = EnemyProjectiles[0].Damage;
		const double Flight = Delta.Size() / EnemyProjectiles[0].Vel.Size();
		const int32 BeforeSparks = Algo::CountIf(ActiveWeaponFx, IsCoverSpark);
		UpdateEnemyProjectiles(static_cast<float>(Flight));
		const float HpLost = Pawn.MaxHp - Pawn.Hp;
		const int32 Sparks = Algo::CountIf(ActiveWeaponFx, IsCoverSpark) - BeforeSparks;
		const int32 SparkIndex = ActiveWeaponFx.FindLastByPredicate(IsCoverSpark);
		const bool bPlacedAtCover = ActiveWeaponFx.IsValidIndex(SparkIndex)
			&& ActiveWeaponFx[SparkIndex].Start.Equals(Arena->ArenaToWorld(Site.Face), 0.1);
		const bool bPassed = EnemyProjectiles.IsEmpty()
			&& FMath::IsNearlyEqual(HpLost, bShouldStop ? 0.f : Damage * 1.5f)
			&& Sparks == (bShouldStop ? 1 : 0) && (!bShouldStop || bPlacedAtCover);
		WS2PackageTrace::Write(FString::Printf(TEXT("ENEMY COVER PROOF CASE name=%s result=%s id=%s hpLost=%.3f damage=%.3f sparks=%d remaining=%d flight=%.3f"),
			Name, bPassed ? TEXT("PASS") : TEXT("FAIL"), *Spitter->Id, HpLost, Damage, Sparks, EnemyProjectiles.Num(), Flight));
		return bPassed;
	};

	const double Thickness = ThicknessAlong(Arena->Blocks[Site.BlockIndex], Site.Normal);
	const FVector2D AcrossFrom = Site.Face + Site.Normal * ShotFromFace;
	const FVector2D AcrossTo = Site.Face - Site.Normal * (Thickness + BehindWall);
	const FVector2D OpenTo = Site.OpenStart + TangentTo(Site.Normal) * OpenTravel;
	const auto FindExit = [this, &Pawn, &Site](const FVector2D& From, float Distance, bool bAcrossLaneOnly, FVector2D& Exit)
	{
		const FVector2D Tangent = TangentTo(Site.Normal);
		const FVector2D Directions[] = { Site.Normal, -Site.Normal, Tangent, -Tangent,
			(Site.Normal + Tangent).GetSafeNormal(), (-Site.Normal + Tangent).GetSafeNormal(),
			(Site.Normal - Tangent).GetSafeNormal(), (-Site.Normal - Tangent).GetSafeNormal() };
		const int32 Count = bAcrossLaneOnly ? 2 : static_cast<int32>(UE_ARRAY_COUNT(Directions));
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FVector2D Candidate = From + Directions[Index] * Distance;
			if (OpenLane(*Arena, From, Candidate, Pawn.GetRadius()))
			{
				Exit = Candidate;
				return true;
			}
		}
		return false;
	};

	enum class ESpitterProofCase : uint8 { Hold, Exit, Cover, Range, Endpoint };
	const auto RunSpitterWarning = [&](ESpitterProofCase Case)
	{
		const TCHAR* Names[] = { TEXT("spitter_hold"), TEXT("spitter_exit"), TEXT("spitter_cover"),
			TEXT("spitter_range"), TEXT("spitter_endpoint") };
		const TCHAR* Name = Names[static_cast<int32>(Case)];
		const auto Fail = [Name](const TCHAR* Reason)
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("ENEMY AIM PROOF CASE name=%s result=FAIL reason=%s"), Name, Reason));
			return false;
		};
		const bool bExit = Case == ESpitterProofCase::Exit;
		const bool bCover = Case == ESpitterProofCase::Cover;
		const bool bRange = Case == ESpitterProofCase::Range || Case == ESpitterProofCase::Endpoint;
		FVector2D From = Site.OpenStart;
		FVector2D To = OpenTo;
		if (bRange)
		{
			const FVector2D Extent = Arena->GetExtent();
			const FVector2D Directions[] = { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) };
			bool bFound = false;
			for (const double Y : { 0.24, 0.76, 0.30, 0.70, 0.50 })
			{
				for (const double X : { 0.24, 0.76, 0.30, 0.70, 0.50 })
				{
					const FVector2D Origin(Extent.X * X, Extent.Y * Y);
					for (const FVector2D& Direction : Directions)
					{
						if (OpenLane(*Arena, Origin, Origin + Direction * (260.0 + Pawn.GetRadius()), Pawn.GetRadius()))
						{
							From = Origin;
							To = From + Direction * OpenTravel;
							bFound = true;
							break;
						}
					}
					if (bFound)
					{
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
				return Fail(TEXT("range_test_lane_blocked"));
			}
		}
		const int32 EnemyIndex = Prepare(*Spitter, From, To);
		if (!Enemies.IsValidIndex(EnemyIndex) || !Enemies[EnemyIndex].bTelegraphedShooter)
		{
			return Fail(TEXT("spitter_profile"));
		}
		const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
		FEnemy& Enemy = Enemies[EnemyIndex];
		const FVector2D Aim = (To - From).GetSafeNormal();
		int32 FixtureBlockIndex = INDEX_NONE;
		const auto AddFixtureBlock = [this, &From, &Aim, &FixtureBlockIndex](double Distance)
		{
			const FVector2D Across(-Aim.Y, Aim.X);
			const FVector2D Front = From + Aim * Distance;
			const FVector2D A = Front - Across * 58.0;
			const FVector2D B = Front + Across * 58.0 + Aim * 2.0;
			AWS2Arena::FBlock Block;
			Block.Min = FVector2D(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y));
			Block.Max = FVector2D(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y));
			FixtureBlockIndex = Arena->Blocks.Add(Block);
			return Front;
		};
		const auto RemoveFixtureBlock = [this, &FixtureBlockIndex]()
		{
			if (FixtureBlockIndex != INDEX_NONE)
			{
				Arena->Blocks.RemoveAt(FixtureBlockIndex, 1, EAllowShrinking::No);
				FixtureBlockIndex = INDEX_NONE;
			}
		};
		ON_SCOPE_EXIT
		{
			RemoveFixtureBlock();
		};
		if (bRange)
		{
			AddFixtureBlock(198.0);
		}
		if (!UpdateEnemyShooter(Enemy, &Pawn, Now, false) || ShooterCues.Num() != 1 || !EnemyProjectiles.IsEmpty())
		{
			return Fail(TEXT("lane_missing_or_spawned_early"));
		}
		const FWS2ShooterCue Cue = ShooterCues[0];
		if (Cue.Serial <= 0 || !Cue.bSpitter || Enemy.ShooterSerial != Cue.Serial ||
			!FMath::IsNearlyEqual(Cue.StartedAt, Now, 0.001f) || !FMath::IsNearlyEqual(Cue.FireAt - Cue.StartedAt, 0.50f, 0.001f) ||
			!Cue.Start.Equals(From, 0.01) || !(Cue.End - Cue.Start).GetSafeNormal().Equals(Aim, 0.001))
		{
			return Fail(TEXT("lane_geometry_or_windup_wrong"));
		}
		if (bExit)
		{
			FVector2D Exit;
			if (!FindExit(To, Pawn.GetRadius() + 30.f, true, Exit))
			{
				return Fail(TEXT("lane_exit_blocked"));
			}
			MovePawn(Exit);
		}
		UpdateEnemyShooter(Enemy, &Pawn, Cue.FireAt - 0.01f, false);
		if (ShooterCues.Num() != 1 || !EnemyProjectiles.IsEmpty() || ShooterCues[0].Serial != Cue.Serial ||
			!ShooterCues[0].End.Equals(Cue.End, 0.001) || !FMath::IsNearlyEqual(Pawn.Hp, Pawn.MaxHp))
		{
			return Fail(TEXT("lane_retargeted_or_damage_before_due"));
		}
		UpdateEnemyShooter(Enemy, &Pawn, Cue.FireAt + 0.01f, false);
		if (!ShooterCues.IsEmpty() || EnemyProjectiles.Num() != 1)
		{
			return Fail(TEXT("release_missing"));
		}
		FEnemyShot& Shot = EnemyProjectiles[0];
		if (Shot.ShooterSerial != Cue.Serial || !Shot.Pos.Equals(Cue.Start, 0.01) ||
			!Shot.Vel.GetSafeNormal().Equals(Aim, 0.001) || !FMath::IsNearlyEqual(Shot.Damage, 6.f) ||
			!FMath::IsNearlyEqual(Shot.DistanceLeft, FVector2D::Distance(Cue.Start, Cue.End), 0.01))
		{
			return Fail(TEXT("released_bolt_differed_from_lane"));
		}
		WS2ProjectileCover::FHit LaneEndCover;
		const bool bExitEndsAtCover = bExit &&
			WS2ProjectileCover::FirstContact(From, Cue.End + Aim * 0.05, Shot.Radius, Arena->Blocks, LaneEndCover);
		const bool bExpectSpark = bCover || bExitEndsAtCover;
		FVector2D ExpectedCoverFace = bExitEndsAtCover ? LaneEndCover.Point : FVector2D::ZeroVector;
		if (bCover)
		{
			ExpectedCoverFace = AddFixtureBlock(64.0);
		}
		if (bRange)
		{
			if (!FMath::IsNearlyEqual(Shot.DistanceLeft, 198.0 - Shot.Radius, 0.01))
			{
				return Fail(TEXT("warning_did_not_stop_at_test_block"));
			}
			RemoveFixtureBlock();
			const double CombinedRadius = Pawn.GetRadius() + Shot.Radius;
			if (Case == ESpitterProofCase::Endpoint)
			{
				Shot.DistanceLeft = UE_KINDA_SMALL_NUMBER * 0.5;
				Shot.Pos = Cue.End - Aim * Shot.DistanceLeft;
				MovePawn(Cue.End + Aim * (CombinedRadius - 2.0));
			}
			else
			{
				MovePawn(Cue.End + Aim * (CombinedRadius + 10.0));
			}
		}
		const int32 SparksBefore = Algo::CountIf(ActiveWeaponFx, IsCoverSpark);
		UpdateEnemyProjectiles(6.f);
		const int32 Sparks = Algo::CountIf(ActiveWeaponFx, IsCoverSpark) - SparksBefore;
		const int32 SparkIndex = ActiveWeaponFx.FindLastByPredicate(IsCoverSpark);
		const bool bSparkAtFace = ActiveWeaponFx.IsValidIndex(SparkIndex)
			&& ActiveWeaponFx[SparkIndex].Start.Equals(Arena->ArenaToWorld(ExpectedCoverFace), 0.1);
		const float HpLost = Pawn.MaxHp - Pawn.Hp;
		const bool bPassed = EnemyProjectiles.IsEmpty() && FMath::IsNearlyEqual(HpLost, Case == ESpitterProofCase::Hold ? 9.f : 0.f)
			&& Sparks == (bExpectSpark ? 1 : 0) && (!bExpectSpark || bSparkAtFace);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("ENEMY AIM PROOF CASE name=%s result=%s serial=%d hpLost=%.3f warning=%.3f remaining=%d sparks=%d"),
			Name, bPassed ? TEXT("PASS") : TEXT("FAIL"), Cue.Serial, HpLost, Cue.FireAt - Cue.StartedAt, EnemyProjectiles.Num(), Sparks));
		return bPassed;
	};

	const auto RunMortarWarning = [&](bool bExit)
	{
		const TCHAR* Name = bExit ? TEXT("mortar_exit") : TEXT("special");
		const auto Fail = [Name, bExit](const TCHAR* Reason)
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("ENEMY %s PROOF CASE name=%s result=FAIL reason=%s"),
				bExit ? TEXT("AIM") : TEXT("COVER"), Name, Reason));
			return false;
		};
		const int32 EnemyIndex = Prepare(*Mortar, AcrossFrom, AcrossTo);
		if (!Enemies.IsValidIndex(EnemyIndex) || !Enemies[EnemyIndex].bMortar)
		{
			return Fail(TEXT("mortar_profile"));
		}
		WS2ProjectileCover::FHit Wall;
		if (!WS2ProjectileCover::FirstContact(AcrossFrom, AcrossTo, 0.0, Arena->Blocks, Wall) ||
			Wall.BlockIndex != Site.BlockIndex)
		{
			return Fail(TEXT("mortar_cover_missing"));
		}
		FEnemy& Enemy = Enemies[EnemyIndex];
		const double Now = GetWorld()->GetTimeSeconds();
		if (!UpdateEnemyMortar(Enemy, &Pawn, Now, false) || MortarCues.Num() != 1 || !EnemyProjectiles.IsEmpty())
		{
			return Fail(TEXT("target_missing_or_used_legacy_bolt"));
		}
		const FWS2MortarCue Cue = MortarCues[0];
		if (Cue.Serial <= 0 || Enemy.MortarSerial != Cue.Serial || Cue.bLaunched || Cue.bImpacted ||
			!FMath::IsNearlyEqual(Cue.StartedAt, Now, 0.001) || Cue.LaunchAt <= Cue.StartedAt ||
			!FMath::IsNearlyEqual(Cue.ImpactAt - Cue.LaunchAt, 1.35, 0.001) || !FMath::IsNearlyEqual(Cue.Radius, 74.f) ||
			!Cue.Start.Equals(AcrossFrom, 0.01) || !Cue.Target.Equals(AcrossTo, 0.01))
		{
			return Fail(TEXT("mortar_geometry_or_windup_wrong"));
		}
		if (bExit)
		{
			FVector2D Exit;
			if (!FindExit(AcrossTo, Cue.Radius + Pawn.GetRadius() + 10.f, false, Exit))
			{
				return Fail(TEXT("target_exit_blocked"));
			}
			MovePawn(Exit);
		}
		UpdateEnemyMortar(Enemy, &Pawn, Cue.LaunchAt - 0.01, false);
		if (MortarCues.Num() != 1 || !MortarCues[0].Target.Equals(Cue.Target, 0.001) ||
			MortarCues[0].bLaunched || !FMath::IsNearlyEqual(Pawn.Hp, Pawn.MaxHp))
		{
			return Fail(TEXT("target_retargeted_or_launched_early"));
		}
		UpdateEnemyMortar(Enemy, &Pawn, Cue.LaunchAt + 0.01, false);
		AdvanceMortarCues(Cue.LaunchAt + 0.01);
		if (MortarCues.Num() != 1 || !MortarCues[0].bLaunched || MortarCues[0].bImpacted ||
			!MortarCues[0].Target.Equals(Cue.Target, 0.001) || !EnemyProjectiles.IsEmpty())
		{
			return Fail(TEXT("shell_launch_wrong"));
		}
		AdvanceMortarCues(Cue.ImpactAt - 0.01);
		if (MortarCues.Num() != 1 || MortarCues[0].bImpacted || !FMath::IsNearlyEqual(Pawn.Hp, Pawn.MaxHp))
		{
			return Fail(TEXT("premature_impact"));
		}
		const int32 SparksBefore = Algo::CountIf(ActiveWeaponFx, IsCoverSpark);
		AdvanceMortarCues(Cue.ImpactAt + 0.01);
		const float HpLost = Pawn.MaxHp - Pawn.Hp;
		if (MortarCues.Num() != 1 || !MortarCues[0].bImpacted)
		{
			return Fail(TEXT("impact_did_not_resolve"));
		}
		AdvanceMortarCues(Cue.ImpactAt + 0.02);
		const bool bNoRepeat = FMath::IsNearlyEqual(Pawn.MaxHp - Pawn.Hp, HpLost);
		AdvanceMortarCues(Cue.ImpactAt + 1.0);
		const int32 Sparks = Algo::CountIf(ActiveWeaponFx, IsCoverSpark) - SparksBefore;
		const bool bPassed = MortarCues.IsEmpty() && EnemyProjectiles.IsEmpty() && Sparks == 0 && bNoRepeat &&
			FMath::IsNearlyEqual(HpLost, bExit ? 0.f : 15.f) && FMath::IsNearlyEqual(Pawn.MaxHp - Pawn.Hp, HpLost);
		if (bExit)
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("ENEMY AIM PROOF CASE name=%s result=%s serial=%d hpLost=%.3f warning=%.3f flight=%.3f remaining=%d"),
				Name, bPassed ? TEXT("PASS") : TEXT("FAIL"), Cue.Serial, HpLost, Cue.LaunchAt - Cue.StartedAt,
				Cue.ImpactAt - Cue.LaunchAt, MortarCues.Num()));
		}
		else
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("ENEMY COVER PROOF CASE name=special result=%s id=mortar hpLost=%.3f damage=10.000 sparks=%d remaining=%d flight=%.3f"),
				bPassed ? TEXT("PASS") : TEXT("FAIL"), HpLost, Sparks, MortarCues.Num(), Cue.ImpactAt - Cue.LaunchAt));
		}
		return bPassed;
	};

	const bool bBlocked = RunGroundCase(TEXT("blocked"), AcrossFrom, AcrossTo, true);
	const bool bClear = RunGroundCase(TEXT("clear"), Site.OpenStart, OpenTo, false);
	const bool bOverCover = RunMortarWarning(false);
	const bool bSpitterHold = RunSpitterWarning(ESpitterProofCase::Hold);
	const bool bSpitterExit = RunSpitterWarning(ESpitterProofCase::Exit);
	const bool bSpitterCover = RunSpitterWarning(ESpitterProofCase::Cover);
	const bool bSpitterRange = RunSpitterWarning(ESpitterProofCase::Range);
	const bool bSpitterEndpoint = RunSpitterWarning(ESpitterProofCase::Endpoint);
	const bool bMortarExit = RunMortarWarning(true);
	const bool bAimPassed = bSpitterHold && bSpitterExit && bSpitterCover && bSpitterRange && bSpitterEndpoint && bMortarExit;
	WS2PackageTrace::Write(FString::Printf(TEXT("ENEMY AIM PROOF RESULT result=%s"),
		bAimPassed ? TEXT("PASS") : TEXT("FAIL")));
	WS2PackageTrace::Write(FString::Printf(TEXT("ENEMY COVER PROOF RESULT result=%s"),
		bBlocked && bClear && bOverCover && bAimPassed ? TEXT("PASS") : TEXT("FAIL")));
	return true;
}
