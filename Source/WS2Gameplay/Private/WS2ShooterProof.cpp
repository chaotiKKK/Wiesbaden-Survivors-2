#include "WS2Crowd.h"

#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2EvadePath.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2ShooterProof, Log, All);

namespace
{
	enum class EProofCase : uint8 { Hold, Sidestep, Intercept, Stun, Covered };
	constexpr const TCHAR* CaseNames[] = {TEXT("hold"), TEXT("sidestep"), TEXT("intercept"), TEXT("stun"), TEXT("covered")};
	constexpr float StartingHealth = 80.f;
	constexpr float ExpectedDamage = 9.f;
	constexpr float ExpectedWindup = 0.56f;
	constexpr double ShooterGap = 210.0;
	constexpr double ShooterProofShotRadius = 9.0;
	constexpr double ShotSpeed = 300.0;
	constexpr double FullTravel = 720.0;
	constexpr double BlockAt = 110.0;
	constexpr double BlockThickness = 2.0;
	constexpr double SidestepDistance = 100.0;

	struct FProofLane
	{
		FVector2D Enemy = FVector2D::ZeroVector;
		FVector2D Player = FVector2D::ZeroVector;
		FVector2D Sidestep = FVector2D::ZeroVector;
		FVector2D Direction = FVector2D::ZeroVector;
	};

	struct FProofProgress
	{
		TWeakObjectPtr<AWS2Crowd> Owner;
		TWeakObjectPtr<AWS2PlayerPawn> Pawn;
		FProofLane Lane;
		FWS2ShooterCue Cue;
		AWS2Arena::FBlock Block;
		FVector2D ExpectedPawn = FVector2D::ZeroVector;
		int32 CaseIndex = 0;
		int32 EnemySlot = INDEX_NONE;
		int32 BlockIndex = INDEX_NONE;
		int32 DamageEvents = 0;
		float StartAt = 0.f;
		float WarmUntil = 0.f;
		float CueSeenAt = -1.f;
		float CueGoneAt = -1.f;
		float FirstHitAt = -1.f;
		float BoltSeenAt = -1.f;
		float BoltGoneAt = -1.f;
		float LastHp = StartingHealth;
		double BoltTravel = 0.0;
		double BoltSpeed = 0.0;
		double BoltRadius = 0.0;
		bool bReacted = false;
		bool bFinished = false;
	};

	void WriteShooterProof(const FString& Line)
	{
		UE_LOG(LogWS2ShooterProof, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	}

	bool IsOpen(const AWS2Arena& Arena, const FVector2D& Point, float Radius)
	{
		FVector2D Resolved = Point;
		return !Arena.ResolveCircle(Resolved, Radius) && Arena.GetPoisonDpsAt(Point) <= 0.f;
	}

	bool FindLane(const AWS2Arena& Arena, float PlayerRadius, float EnemyRadius, FProofLane& Lane)
	{
		const FVector2D Extent = Arena.GetExtent();
		const FVector2D Directions[] = {FVector2D(1.0, 0.0), FVector2D(-1.0, 0.0), FVector2D(0.0, 1.0), FVector2D(0.0, -1.0)};
		for (const double Y : {0.24, 0.76, 0.30, 0.70, 0.50, 0.37, 0.63, 0.18, 0.82})
		{
			for (const double X : {0.24, 0.76, 0.30, 0.70, 0.50, 0.37, 0.63, 0.18, 0.82})
			{
				const FVector2D Origin(Extent.X * X, Extent.Y * Y);
				if (!IsOpen(Arena, Origin, EnemyRadius))
				{
					continue;
				}
				for (const FVector2D& Direction : Directions)
				{
					const FVector2D Target = Origin + Direction * ShooterGap;
					if (!IsOpen(Arena, Target, PlayerRadius) ||
						WS2EvadePath::ClearDistance(Arena, Origin, Direction, FullTravel, ShooterProofShotRadius) < FullTravel - 0.02)
					{
						continue;
					}
					const FVector2D Side(-Direction.Y, Direction.X);
					for (const double Sign : {1.0, -1.0})
					{
						const FVector2D Escape = Target + Side * (Sign * SidestepDistance);
						if (IsOpen(Arena, Escape, PlayerRadius) &&
							WS2EvadePath::ClearDistance(Arena, Target, Side * Sign, SidestepDistance, PlayerRadius) >= SidestepDistance - 0.02)
						{
							Lane = {Origin, Target, Escape, Direction};
							return true;
						}
					}
				}
			}
		}
		return false;
	}

	void MovePawn(const AWS2Arena& Arena, AWS2PlayerPawn& Pawn, const FVector2D& Position)
	{
		const FVector2D World = Arena.ArenaToWorld(Position);
		Pawn.SetActorLocation(FVector(World, Pawn.GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	}

	void AddBlock(AWS2Arena& Arena, FProofProgress& Fixture)
	{
		const FVector2D Direction = Fixture.Lane.Direction;
		const FVector2D Across(-Direction.Y, Direction.X);
		const FVector2D Front = Fixture.Lane.Enemy + Direction * BlockAt;
		const FVector2D A = Front - Across * 58.0;
		const FVector2D B = Front + Across * 58.0 + Direction * BlockThickness;
		Fixture.Block.Min = FVector2D(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y));
		Fixture.Block.Max = FVector2D(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y));
		Fixture.BlockIndex = Arena.Blocks.Add(Fixture.Block);
	}

	bool RemoveBlock(AWS2Arena& Arena, FProofProgress& Fixture)
	{
		if (Fixture.BlockIndex == INDEX_NONE)
		{
			return true;
		}
		if (!Arena.Blocks.IsValidIndex(Fixture.BlockIndex) ||
			Arena.Blocks[Fixture.BlockIndex].Min != Fixture.Block.Min ||
			Arena.Blocks[Fixture.BlockIndex].Max != Fixture.Block.Max ||
			Arena.Blocks[Fixture.BlockIndex].Visual)
		{
			return false;
		}
		Arena.Blocks.RemoveAt(Fixture.BlockIndex, 1, EAllowShrinking::No);
		Fixture.BlockIndex = INDEX_NONE;
		return true;
	}

	bool SameCue(const FWS2ShooterCue& A, const FWS2ShooterCue& B)
	{
		return A.Serial == B.Serial && A.Start.Equals(B.Start, 0.01) && A.End.Equals(B.End, 0.01) &&
			FMath::IsNearlyEqual(A.StartedAt, B.StartedAt, 0.001f) && FMath::IsNearlyEqual(A.FireAt, B.FireAt, 0.001f);
	}
}

void AWS2Crowd::StepShooterProof(float Dt)
{
	static const bool bEnabled = []
	{
		int32 Flag = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2shooterproof="), Flag) && Flag == 1;
	}();
	if (!bEnabled || !HasAuthority() || GetNetMode() != NM_Standalone || !Arena || !GameMode || !GameMode->IsRunStarted())
	{
		return;
	}

	static FProofProgress Fixture;
	if (Fixture.Owner.Get() != this)
	{
		Fixture = FProofProgress{};
		Fixture.Owner = this;
	}
	if (Fixture.bFinished)
	{
		return;
	}

	const EProofCase Case = static_cast<EProofCase>(Fixture.CaseIndex);
	const TCHAR* Name = CaseNames[Fixture.CaseIndex];
	const float Now = GetWorld()->GetTimeSeconds();
	AWS2PlayerPawn* Pawn = Fixture.Pawn.Get();
	auto FinishCase = [&](bool bPass, const TCHAR* Reason)
	{
		if (!RemoveBlock(*Arena, Fixture))
		{
			bPass = false;
			Reason = TEXT("fixture_block_changed");
		}
		WriteShooterProof(FString::Printf(
			TEXT("SHOOTER PROOF RESULT case=%s result=%s reason=%s serial=%d hp=%.3f hits=%d cueGone=%.4f firstHit=%.4f boltSeen=%d speed=%.3f radius=%.3f boltTravel=%.3f"),
			Name, bPass ? TEXT("PASS") : TEXT("FAIL"), Reason, Fixture.Cue.Serial, Pawn ? Pawn->Hp : -1.f,
			Fixture.DamageEvents, Fixture.CueGoneAt, Fixture.FirstHitAt, Fixture.BoltSeenAt >= 0.f ? 1 : 0,
			Fixture.BoltSpeed, Fixture.BoltRadius, Fixture.BoltTravel));
		ClearAll();
		if (!bPass)
		{
			Fixture.bFinished = true;
		}
		else if (++Fixture.CaseIndex == UE_ARRAY_COUNT(CaseNames))
		{
			Fixture.bFinished = true;
		}
		if (Fixture.bFinished)
		{
			WriteShooterProof(FString::Printf(TEXT("SHOOTER PROOF SUMMARY cases=%d result=%s"),
				Fixture.CaseIndex, bPass ? TEXT("PASS") : TEXT("FAIL")));
			return;
		}
		const FProofLane SavedLane = Fixture.Lane;
		const int32 NextCase = Fixture.CaseIndex;
		Fixture = FProofProgress{};
		Fixture.Owner = this;
		Fixture.Pawn = Pawn;
		Fixture.Lane = SavedLane;
		Fixture.CaseIndex = NextCase;
		Fixture.WarmUntil = Now + 0.15f;
	};

	const WS2::FEnemyDef* Def = WS2::FDatabase::Get().FindEnemy(TEXT("shooter"));
	if (!Pawn)
	{
		UWS2WaveDirector* Director = GameMode->GetDirector();
		Pawn = NearestPlayer(Arena->GetCenter());
		if (!Director || !Director->IsWaveActive() || !Pawn)
		{
			return;
		}
		if (Arena->GetDef().Id != TEXT("warmerdamm") || !Def || Pawn->bDown || Pawn->bInvulnerable ||
			Pawn->MaxHp < StartingHealth || Pawn->Armor != 0.f || Pawn->DodgePct != 0.f || Pawn->HpRegen != 0.f ||
			!FindLane(*Arena, Pawn->GetRadius(), Def->Radius, Fixture.Lane))
		{
			FinishCase(false, TEXT("requires_vulnerable_pawn_and_open_warmerdamm_lane"));
			return;
		}
		Director->SetComponentTickEnabled(false);
		Arena->SetActorTickEnabled(false);
		TInlineComponentArray<UWS2WeaponComponent*> Weapons(Pawn);
		for (UWS2WeaponComponent* Weapon : Weapons)
		{
			Weapon->SetComponentTickEnabled(false);
		}
		Pawn->SetActorTickEnabled(false);
		ClearAll();
		Fixture.Pawn = Pawn;
		Fixture.WarmUntil = Now + 0.55f;
	}
	if (Now < Fixture.WarmUntil)
	{
		return;
	}

	if (Fixture.EnemySlot == INDEX_NONE)
	{
		Pawn->Hp = StartingHealth;
		Fixture.ExpectedPawn = Fixture.Lane.Player;
		MovePawn(*Arena, *Pawn, Fixture.ExpectedPawn);
		Fixture.EnemySlot = Def ? SpawnEnemy(*Def, Fixture.Lane.Enemy, false, true) : INDEX_NONE;
		if (!Enemies.IsValidIndex(Fixture.EnemySlot))
		{
			FinishCase(false, TEXT("spawn_failed"));
			return;
		}
		Enemies[Fixture.EnemySlot].FireTimer = 0.f;
		if (Case == EProofCase::Covered)
		{
			AddBlock(*Arena, Fixture);
		}
		Fixture.StartAt = Now;
		const FVector2D ActualEnemy = Enemies[Fixture.EnemySlot].Pos;
		WriteShooterProof(FString::Printf(
			TEXT("SHOOTER PROOF START case=%s kind=shooter at=%.4f hp=%.3f player=%.2f,%.2f enemy=%.2f,%.2f gap=%.3f targetRadius=%.3f blockThickness=%.2f"),
			Name, Now, Pawn->Hp, Fixture.ExpectedPawn.X, Fixture.ExpectedPawn.Y, ActualEnemy.X, ActualEnemy.Y,
			FVector2D::Distance(Fixture.ExpectedPawn, ActualEnemy), Pawn->GetRadius(),
			Case == EProofCase::Covered ? BlockThickness : 0.0));
		return;
	}

	if (!Enemies.IsValidIndex(Fixture.EnemySlot) || !Enemies[Fixture.EnemySlot].bAlive || AliveCount != 1 ||
		Pawn->bDown || Pawn->bInvulnerable || !Pawn->GetArenaPos().Equals(Fixture.ExpectedPawn, 0.05) ||
		ShooterCues.Num() > 1 || EnemyProjectiles.Num() > 1 || Now > Fixture.StartAt + 3.35f)
	{
		FinishCase(false, TEXT("fixture_changed_or_timed_out"));
		return;
	}
	FEnemy& Enemy = Enemies[Fixture.EnemySlot];
	if (Pawn->Hp < Fixture.LastHp - KINDA_SMALL_NUMBER)
	{
		++Fixture.DamageEvents;
		if (Fixture.FirstHitAt < 0.f)
		{
			Fixture.FirstHitAt = Now;
		}
	}
	Fixture.LastHp = Pawn->Hp;
	if (Case == EProofCase::Covered)
	{
		const FVector2D ToTarget = Fixture.Lane.Player - Enemy.Pos;
		if (!ShooterCues.IsEmpty() || !EnemyProjectiles.IsEmpty() || Fixture.DamageEvents != 0 ||
			WS2EvadePath::ClearDistance(*Arena, Enemy.Pos, ToTarget.GetSafeNormal(), ToTarget.Size(), ShooterProofShotRadius) >= ToTarget.Size() - 1.0)
		{
			FinishCase(false, TEXT("covered_enemy_fired_or_left_cover"));
		}
		else if (Now >= Fixture.StartAt + 1.05f)
		{
			FinishCase(true, TEXT("cover_prevented_aim"));
		}
		return;
	}

	const FEnemyShot* Bolt = EnemyProjectiles.IsEmpty() ? nullptr : &EnemyProjectiles[0];
	if (Fixture.CueSeenAt < 0.f)
	{
		if (Bolt || Fixture.DamageEvents != 0 || Now > Fixture.StartAt + 0.2f)
		{
			FinishCase(false, TEXT("warning_missing_or_preceded_by_bolt"));
			return;
		}
		if (ShooterCues.IsEmpty())
		{
			return;
		}
		const FWS2ShooterCue& Cue = ShooterCues[0];
		const FVector2D Segment = Cue.End - Cue.Start;
		if (Cue.Serial <= 0 || Enemy.ShooterSerial != Cue.Serial || Cue.FireAt - Now < 0.33f ||
			!FMath::IsNearlyEqual(Cue.FireAt - Cue.StartedAt, ExpectedWindup, 0.01f) ||
			!Cue.Start.Equals(Fixture.Lane.Enemy, 0.05) ||
			!Segment.GetSafeNormal().Equals(Fixture.Lane.Direction, 0.001) ||
			!FMath::IsNearlyEqual(Segment.Size(), FullTravel, 0.03))
		{
			FinishCase(false, TEXT("warning_geometry_or_windup_wrong"));
			return;
		}
		Fixture.Cue = Cue;
		Fixture.CueSeenAt = Now;
		WriteShooterProof(FString::Printf(
			TEXT("SHOOTER PROOF CUE case=%s serial=%d seen=%.4f begun=%.4f due=%.4f windup=%.4f lead=%.4f start=%.2f,%.2f end=%.2f,%.2f length=%.3f"),
			Name, Cue.Serial, Now, Cue.StartedAt, Cue.FireAt, Cue.FireAt - Cue.StartedAt, Cue.FireAt - Now,
			Cue.Start.X, Cue.Start.Y, Cue.End.X, Cue.End.Y, Segment.Size()));
	}

	const FWS2ShooterCue& Cue = Fixture.Cue;
	if (ShooterCues.IsEmpty())
	{
		if (Fixture.CueGoneAt < 0.f)
		{
			Fixture.CueGoneAt = Now;
		}
	}
	else if (!SameCue(Cue, ShooterCues[0]) || Enemy.ShooterSerial != Cue.Serial)
	{
		FinishCase(false, TEXT("warning_was_retargeted"));
		return;
	}
	if (Now + 0.001f < Cue.FireAt && (Bolt || Fixture.DamageEvents != 0))
	{
		FinishCase(false, TEXT("bolt_or_damage_before_due"));
		return;
	}
	if ((Case == EProofCase::Sidestep || Case == EProofCase::Stun) && !Fixture.bReacted && Now >= Fixture.CueSeenAt + 0.045f)
	{
		if (Fixture.CueGoneAt >= 0.f || Now >= Cue.FireAt)
		{
			FinishCase(false, TEXT("reaction_window_missing"));
			return;
		}
		double Clearance = 0.0;
		if (Case == EProofCase::Sidestep)
		{
			Fixture.ExpectedPawn = Fixture.Lane.Sidestep;
			MovePawn(*Arena, *Pawn, Fixture.ExpectedPawn);
			Clearance = SidestepDistance - ShooterProofShotRadius - Pawn->GetRadius();
		}
		else
		{
			Enemy.AbilityStunTime = 1.25f;
		}
		Fixture.bReacted = true;
		WriteShooterProof(FString::Printf(TEXT("SHOOTER PROOF REACTION case=%s action=%s serial=%d at=%.4f clearance=%.3f"),
			Name, Name, Cue.Serial, Now, Clearance));
	}

	if (Bolt)
	{
		const FVector2D Offset = Bolt->Pos - Cue.Start;
		const double Travel = FVector2D::DotProduct(Offset, Fixture.Lane.Direction);
		Fixture.BoltSpeed = Bolt->Vel.Size();
		Fixture.BoltRadius = Bolt->Radius;
		if (Case == EProofCase::Stun || Fixture.CueGoneAt < 0.f || Bolt->ShooterSerial != Cue.Serial ||
			!Bolt->Vel.GetSafeNormal().Equals(Fixture.Lane.Direction, 0.001) ||
			!(Offset - Fixture.Lane.Direction * Travel).IsNearlyZero(0.05) ||
			!FMath::IsNearlyEqual(Fixture.BoltSpeed, ShotSpeed, 0.02) ||
			!FMath::IsNearlyEqual(Fixture.BoltRadius, ShooterProofShotRadius, 0.02) ||
			Travel < Fixture.BoltTravel || Travel > FullTravel + 0.03)
		{
			FinishCase(false, TEXT("bolt_did_not_match_warning_axis"));
			return;
		}
		Fixture.BoltTravel = Travel;
		if (Fixture.BoltSeenAt < 0.f)
		{
			Fixture.BoltSeenAt = Now;
			// Allow the already-fired miss to expire without a second warning.
			if (Case == EProofCase::Sidestep)
			{
				Enemy.FireTimer = 4.f;
			}
		}
		if (Case == EProofCase::Intercept && !Fixture.bReacted && Travel > 0.0 && Travel < 65.0)
		{
			AddBlock(*Arena, Fixture);
			Fixture.bReacted = true;
			WriteShooterProof(FString::Printf(
				TEXT("SHOOTER PROOF REACTION case=%s action=%s serial=%d at=%.4f blockThickness=%.2f boltTravel=%.3f"),
				Name, Name, Cue.Serial, Now, BlockThickness, Travel));
		}
	}
	else if (Fixture.BoltSeenAt >= 0.f && Fixture.BoltGoneAt < 0.f)
	{
		Fixture.BoltGoneAt = Now;
	}

	if (Case == EProofCase::Stun)
	{
		if (Now >= Cue.FireAt + 0.18f)
		{
			const bool bPass = Fixture.bReacted && Fixture.CueGoneAt >= 0.f && Fixture.CueGoneAt < Cue.FireAt &&
				Fixture.DamageEvents == 0 && Fixture.BoltSeenAt < 0.f;
			FinishCase(bPass, bPass ? TEXT("stun_canceled_warning") : TEXT("stun_did_not_cancel_warning"));
		}
		return;
	}
	if (Fixture.BoltGoneAt < 0.f)
	{
		return;
	}

	const bool bHold = Case == EProofCase::Hold;
	const bool bHealth = bHold ? Fixture.DamageEvents == 1 &&
		FMath::IsNearlyEqual(StartingHealth - Pawn->Hp, ExpectedDamage, 0.025f) &&
		Fixture.FirstHitAt - Cue.FireAt >= 0.4f && Fixture.FirstHitAt - Cue.FireAt <= 0.7f
		: Fixture.DamageEvents == 0 && FMath::IsNearlyEqual(Pawn->Hp, StartingHealth, 0.025f);
	const bool bRelease = Fixture.CueGoneAt >= Cue.FireAt &&
		Fixture.BoltSeenAt - Cue.FireAt >= 0.f && Fixture.BoltSeenAt - Cue.FireAt < 0.14f;
	const bool bStop = Case != EProofCase::Intercept || (Fixture.bReacted &&
		Fixture.BoltTravel <= BlockAt - ShooterProofShotRadius + 0.03 &&
		BlockAt - ShooterProofShotRadius - Fixture.BoltTravel <= ShotSpeed * FMath::Max(Dt, 0.05f) + 0.1);
	const bool bPass = bHealth && bRelease && bStop && (bHold || Fixture.bReacted);
	FinishCase(bPass, bPass ? TEXT("expected_bolt_and_health") : TEXT("wrong_bolt_lifetime_or_health"));
}
