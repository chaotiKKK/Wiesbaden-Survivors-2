#include "WS2Crowd.h"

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

namespace
{
	constexpr int32 HordeSize = 300;

	struct FHealProofTarget
	{
		FVector2D Offset;
		float MissingHp;
	};

	const FHealProofTarget HealProofTargets[] = {
		{FVector2D(-142, -88), 20.f}, // Boss
		{FVector2D(88, 13), 5.f},    // Partial heal
		{FVector2D(30, 95), 14.f},
		{FVector2D(132, 81), 14.f},
		{FVector2D(-52, 104), 14.f},
		{FVector2D(100, -127), 14.f},
		{FVector2D(-74, -105), 14.f},
		{FVector2D(158, -20), 14.f},
		{FVector2D(194, 61), 0.f},   // Full health
		{FVector2D(325, -30), 8.f}   // Outside the heal radius
	};

	bool IsOpenHealProofPosition(const AWS2Arena& Arena, const FVector2D& Position, float Radius)
	{
		FVector2D Resolved = Position;
		return !Arena.ResolveCircle(Resolved, Radius) && Arena.GetPoisonDpsAt(Position) <= 0.f;
	}
}

bool AWS2Crowd::StepHealProof()
{
	static const bool bEnabled = []
	{
		int32 Enabled = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2healproof="), Enabled) && Enabled > 0;
	}();
	if (!bEnabled || !GameMode || !GameMode->IsRunStarted())
	{
		return false;
	}
	if (bHealProofStarted)
	{
		return true;
	}

	const bool bHost = GetNetMode() == NM_ListenServer;
	const TCHAR* RoleName = bHost ? TEXT("host") : TEXT("solo");
	TArray<AWS2PlayerPawn*, TInlineAllocator<2>> ProofPlayers;
	for (AWS2PlayerPawn* Pawn : Players)
	{
		if (IsValid(Pawn) && !Pawn->bDown)
		{
			ProofPlayers.Add(Pawn);
		}
	}
	if (ProofPlayers.Num() != (bHost ? 2 : 1))
	{
		return false;
	}

	bHealProofStarted = true;
	const auto Fail = [RoleName](const TCHAR* Reason)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("HEAL PROOF RESULT result=FAIL role=%s reason=%s"), RoleName, Reason));
		return true;
	};
	UWS2WaveDirector* Director = GameMode->GetDirector();
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Medic = Db.FindEnemy(TEXT("healer"));
	const WS2::FEnemyDef* Walker = Db.FindEnemy(TEXT("walker"));
	const WS2::FBossDef* Boss = Db.FindBoss(TEXT("kurhaus"));
	if (!Director || !Medic || !Walker || !Boss)
	{
		return Fail(TEXT("missing-definitions"));
	}

	// Fit the targets to the available gaps around the medic instead of requiring a fixed plaza layout.
	TArray<FVector2D> Candidates;
	TArray<FVector2D> LocalOffsets;
	for (int32 Y = -475; Y <= 475; Y += 25)
	{
		for (int32 X = -475; X <= 475; X += 25)
		{
			LocalOffsets.Emplace(X, Y);
		}
	}
	const FVector2D Center = Arena->GetCenter();
	for (int32 Y = -800; Y <= 800; Y += 80)
	{
		for (int32 X = -800; X <= 800; X += 80)
		{
			Candidates.Add(Center + FVector2D(X, Y));
		}
	}
	Candidates.StableSort([Center](const FVector2D& A, const FVector2D& B)
	{
		return FVector2D::DistSquared(A, Center) < FVector2D::DistSquared(B, Center);
	});
	TArray<FVector2D, TInlineAllocator<UE_ARRAY_COUNT(HealProofTargets)>> TargetPositions;
	const FVector2D* Origin = Candidates.FindByPredicate([&](const FVector2D& Position)
	{
		if (!IsOpenHealProofPosition(*Arena, Position, Medic->Radius + 10.f))
		{
			return false;
		}
		TargetPositions.Reset();
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(HealProofTargets); ++Index)
		{
			const float Radius = Index == 0 ? Boss->Radius : Walker->Radius;
			const bool bDistant = Index == UE_ARRAY_COUNT(HealProofTargets) - 1;
			const double MinRadius = Index == 0 ? 125.0 : bDistant ? 315.0 : 78.0;
			const double MaxRadius = bDistant ? 450.0 : 248.0;
			FVector2D BestPosition;
			double BestErrorSquared = TNumericLimits<double>::Max();
			for (const FVector2D& Offset : LocalOffsets)
			{
				const double DistanceSquared = Offset.SizeSquared();
				const double ErrorSquared = FVector2D::DistSquared(Offset, HealProofTargets[Index].Offset);
				if (DistanceSquared < FMath::Square(MinRadius) || DistanceSquared > FMath::Square(MaxRadius)
					|| ErrorSquared >= BestErrorSquared)
				{
					continue;
				}
				const FVector2D Candidate = Position + Offset;
				if (!IsOpenHealProofPosition(*Arena, Candidate, Radius))
				{
					continue;
				}
				bool bOverlaps = false;
				for (int32 Placed = 0; Placed < TargetPositions.Num(); ++Placed)
				{
					const float OtherRadius = Placed == 0 ? Boss->Radius : Walker->Radius;
					bOverlaps |= FVector2D::DistSquared(Candidate, TargetPositions[Placed]) < FMath::Square(Radius + OtherRadius + 13.f);
				}
				if (!bOverlaps)
				{
					BestPosition = Candidate;
					BestErrorSquared = ErrorSquared;
				}
			}
			if (BestErrorSquared == TNumericLimits<double>::Max())
			{
				return false;
			}
			TargetPositions.Add(BestPosition);
		}
		return true;
	});
	if (!Origin)
	{
		return Fail(TEXT("no-clear-positions"));
	}

	Director->SetComponentTickEnabled(false);
	ClearAll();
	for (int32 Index = 0; Index < ProofPlayers.Num(); ++Index)
	{
		AWS2PlayerPawn& Pawn = *ProofPlayers[Index];
		FVector2D Position = *Origin + FVector2D(145, Index == 0 ? 205 : -205);
		Arena->ResolveCircle(Position, Pawn.GetRadius());
		const FVector2D World = Arena->ArenaToWorld(Position);
		Pawn.SetActorLocation(FVector(World, Pawn.GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		Pawn.ForceNetUpdate();
		if (UWS2WeaponComponent* Weapon = Pawn.GetWeapon())
		{
			Weapon->SetComponentTickEnabled(false);
		}
	}

	const int32 SourceIndex = SpawnEnemy(*Medic, *Origin, false, true);
	if (SourceIndex == INDEX_NONE)
	{
		return Fail(TEXT("missing-medic"));
	}
	int32 Slots[UE_ARRAY_COUNT(HealProofTargets)];
	float HpBefore[UE_ARRAY_COUNT(HealProofTargets)];
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(HealProofTargets); ++Index)
	{
		const FVector2D Position = TargetPositions[Index];
		Slots[Index] = Index == 0 ? SpawnBoss(*Boss, Position, 1.f, true) : SpawnEnemy(*Walker, Position, false, true);
		if (Slots[Index] == INDEX_NONE)
		{
			return Fail(TEXT("missing-target"));
		}
		FEnemy& Enemy = Enemies[Slots[Index]];
		Enemy.Hp = Enemy.MaxHp - HealProofTargets[Index].MissingHp;
		HpBefore[Index] = Enemy.Hp;
	}

	TArray<FVector2D> Fillers;
	for (int32 Y = -864; Y <= 864; Y += 36)
	{
		for (int32 X = -864; X <= 864; X += 36)
		{
			const FVector2D Position = *Origin + FVector2D(X, Y);
			if (IsOpenHealProofPosition(*Arena, Position, Walker->Radius))
			{
				Fillers.Add(Position);
			}
		}
	}
	Fillers.StableSort([Origin](const FVector2D& A, const FVector2D& B)
	{
		return FVector2D::DistSquared(A, *Origin) < FVector2D::DistSquared(B, *Origin);
	});
	for (const FVector2D& Position : Fillers)
	{
		const bool bOverlaps = Enemies.ContainsByPredicate([&](const FEnemy& Enemy)
		{
			return FVector2D::DistSquared(Enemy.Pos, Position) < FMath::Square(Enemy.Radius + Walker->Radius + 4.f);
		});
		if (!bOverlaps)
		{
			SpawnEnemy(*Walker, Position, false, true);
		}
		if (AliveCount >= HordeSize)
		{
			break;
		}
	}
	if (AliveCount != HordeSize)
	{
		return Fail(TEXT("incomplete-horde"));
	}

	FEnemy& Dead = Enemies.AddDefaulted_GetRef();
	Dead.Pos = *Origin + FVector2D(-30, -163);
	Dead.Radius = Walker->Radius;
	Dead.MaxHp = Walker->Hp;
	Dead.Hp = 3.f;
	Dead.bAlive = false;

	// Exercise the live AI branch, then repeat with no eligible hit-point gain.
	FEnemy& Source = Enemies[SourceIndex];
	const FVector2D PlayerPosition = ProofPlayers[0]->GetArenaPos();
	const float Distance = FVector2D::Distance(*Origin, PlayerPosition);
	Source.AbilityTimer = 0.f;
	UpdateEnemyProfile(Source, 0.f, PlayerPosition, Distance);
	const int32 Links = HealCues.Num() == 1 ? HealCues[0].Recipients.Num() : INDEX_NONE;
	const int32 Serial = NextHealCueSerial;
	int32 Healed = 0;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(HealProofTargets); ++Index)
	{
		Healed += Enemies[Slots[Index]].Hp > HpBefore[Index] ? 1 : 0;
	}
	const float BossGain = Enemies[Slots[0]].Hp - HpBefore[0];
	const float PartialGain = Enemies[Slots[1]].Hp - HpBefore[1];
	const float FullGain = Enemies[Slots[8]].Hp - HpBefore[8];
	const float DistantGain = Enemies[Slots[9]].Hp - HpBefore[9];
	const float DeadGain = Dead.Hp - 3.f;
	const bool bCooldown = FMath::IsNearlyEqual(Source.AbilityTimer, WS2EnemyHeal::Cooldown);
	for (FEnemy& Enemy : Enemies)
	{
		if (Enemy.bAlive)
		{
			Enemy.Hp = Enemy.MaxHp;
		}
	}
	Source.AbilityTimer = 0.f;
	UpdateEnemyProfile(Source, 0.f, PlayerPosition, Distance);
	const int32 EmptyCue = NextHealCueSerial - Serial;
	const bool bPassed = Healed == 8 && Links == 4 && BossGain == 12.f && PartialGain == 5.f && FullGain == 0.f
		&& DeadGain == 0.f && DistantGain == 0.f && EmptyCue == 0 && bCooldown;
	WS2PackageTrace::Write(FString::Printf(
		TEXT("HEAL PROOF RESULT result=%s role=%s players=%d alive=%d healed=%d links=%d cap=%d bossGain=%.3f partialGain=%.3f fullGain=%.3f deadGain=%.3f distantGain=%.3f emptyCue=%d"),
		bPassed ? TEXT("PASS") : TEXT("FAIL"), RoleName, ProofPlayers.Num(), AliveCount, Healed, Links,
		WS2EnemyHeal::MaxRecipients, BossGain, PartialGain, FullGain, DeadGain, DistantGain, EmptyCue));
	return true;
}
