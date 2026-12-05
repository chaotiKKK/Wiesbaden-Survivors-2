#include "WS2Crowd.h"

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2EnemyMelee.h"
#include "WS2EvadePath.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2ProjectileCover.h"

namespace
{
	constexpr float Windup = 0.44f;
	constexpr float SpitterWindup = 0.38f;
	constexpr float Cadence = 1.9f;
	constexpr float ShooterStartGap = 0.16f;
	constexpr float BoltSpeed = 300.f;
	constexpr float BoltDamage = 6.f;
	constexpr float BoltRadius = 9.f;
	constexpr double ShooterMaxAnchorDrift = 24.0;
	constexpr int32 MaxLanes = 6;
	constexpr int32 MaxLanesPerPlayer = 2;

	bool IsStandingShooterTarget(const AWS2PlayerPawn* Pawn)
	{
		return IsValid(Pawn) && !Pawn->bDown;
	}

	bool TraceShooter()
	{
		static const bool bTrace = []
		{
			int32 Value = 0;
			return FParse::Value(FCommandLine::Get(), TEXT("ws2shootertrace="), Value) && Value > 0;
		}();
		return bTrace;
	}

	bool TraceLane(bool bSpitter)
	{
		static const bool bTraceSpitter = [] {
			int32 Value = 0;
			return FParse::Value(FCommandLine::Get(), TEXT("ws2spittertrace="), Value) && Value > 0;
		}();
		return bSpitter ? bTraceSpitter || TraceShooter() : TraceShooter();
	}
}

void AWS2Crowd::ClearShooterCue(FEnemy& Enemy)
{
	if (FMeleeCadence* Target = ShooterCadences.Find(Enemy.ShooterTarget))
	{
		Target->Pending = FMath::Max(0, Target->Pending - 1);
	}
	ShooterCues.RemoveAll([Serial = Enemy.ShooterSerial](const FWS2ShooterCue& Cue) { return Cue.Serial == Serial; });
	Enemy.ShooterTarget.Reset();
	Enemy.ShooterSerial = 0;
	ForceNetUpdate();
}

void AWS2Crowd::CancelEnemyShooter(FEnemy& Enemy, const TCHAR* Reason)
{
	if (Enemy.ShooterSerial == 0)
	{
		return;
	}
	if (TraceLane(Enemy.bSpitter))
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("%s CANCEL serial=%d reason=%s"),
			Enemy.bSpitter ? TEXT("SPITTER") : TEXT("SHOOTER"), Enemy.ShooterSerial, Reason));
	}
	ClearShooterCue(Enemy);
}

bool AWS2Crowd::UpdateEnemyShooter(FEnemy& Enemy, AWS2PlayerPawn* Target, float Now, bool bInterrupted)
{
	if (Enemy.ShooterSerial != 0)
	{
		const FWS2ShooterCue* Active = ShooterCues.FindByPredicate(
			[Serial = Enemy.ShooterSerial](const FWS2ShooterCue& Row) { return Row.Serial == Serial; });
		if (!Active)
		{
			ClearShooterCue(Enemy);
			return false;
		}
		if (bInterrupted || !IsStandingShooterTarget(Enemy.ShooterTarget.Get()) ||
			FVector2D::DistSquared(Enemy.Pos, Active->Start) > FMath::Square(ShooterMaxAnchorDrift))
		{
			const TCHAR* Reason = bInterrupted ? TEXT("stun") :
				!IsStandingShooterTarget(Enemy.ShooterTarget.Get()) ? TEXT("target") : TEXT("displaced");
			CancelEnemyShooter(Enemy, Reason);
			return false;
		}
		if (Now < Active->FireAt)
		{
			return true;
		}

		const FWS2ShooterCue Cue = *Active;
		const FVector2D Travel = Cue.End - Cue.Start;
		FEnemyShot& Shot = EnemyProjectiles.AddDefaulted_GetRef();
		Shot.Pos = Cue.Start;
		Shot.Vel = Travel.GetSafeNormal() * BoltSpeed;
		Shot.Life = EnemyProjectileLifetime;
		Shot.Radius = BoltRadius;
		Shot.Damage = BoltDamage;
		Shot.DistanceLeft = Travel.Size();
		Shot.ShooterSerial = Cue.Serial;
		Shot.bBlockedByCover = Cue.bSpitter;
		Shot.bSaucerLaser = Enemy.DefIndex == SaucerMeshDefIndex;
		if (Cue.bSpitter || Shot.bSaucerLaser)
		{
			Enemy.RangedRecoilUntil = Now + RangedRecoilDuration;
		}
		ClearShooterCue(Enemy);
		if (TraceLane(Cue.bSpitter))
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("%s RELEASE serial=%d from=%.2f,%.2f end=%.2f,%.2f time=%.3f"),
				Cue.bSpitter ? TEXT("SPITTER") : TEXT("SHOOTER"),
				Cue.Serial, Cue.Start.X, Cue.Start.Y, Cue.End.X, Cue.End.Y, Now));
		}
		return true;
	}

	if (bInterrupted || Enemy.FireTimer > 0.f || !IsStandingShooterTarget(Target) || ShooterCues.Num() >= MaxLanes)
	{
		return false;
	}
	const TWeakObjectPtr<AWS2PlayerPawn> TargetKey(Target);
	const FMeleeCadence* Existing = ShooterCadences.Find(TargetKey);
	if (Existing && (Existing->Pending >= MaxLanesPerPlayer || Now < Existing->NextStartAt))
	{
		return false;
	}
	const FVector2D Offset = Target->GetArenaPos() - Enemy.Pos;
	const double MaxDistance = BoltSpeed * EnemyProjectileLifetime;
	const double Distance = Offset.Size();
	if (Distance < BoltRadius || Distance > MaxDistance)
	{
		return false;
	}
	const FVector2D Aim = Offset / Distance;
	double Clear = MaxDistance;
	if (Enemy.bSpitter)
	{
		WS2ProjectileCover::FHit Cover;
		if (WS2ProjectileCover::FirstContact(Enemy.Pos, Enemy.Pos + Aim * MaxDistance, BoltRadius, Arena->Blocks, Cover))
		{
			Clear *= Cover.Time;
		}
	}
	else
	{
		Clear = WS2EvadePath::ClearDistance(*Arena, Enemy.Pos, Aim, MaxDistance, BoltRadius);
	}
	if (Clear + 0.01 < Distance)
	{
		return false;
	}

	FWS2ShooterCue& Cue = ShooterCues.AddDefaulted_GetRef();
	Cue.Serial = ++NextShooterSerial;
	Cue.Start = Enemy.Pos;
	Cue.End = Cue.Start + Aim * Clear;
	Cue.StartedAt = Now;
	Cue.FireAt = Now + (Enemy.bSpitter ? SpitterWindup : Windup);
	Cue.bSpitter = Enemy.bSpitter;
	Enemy.ShooterSerial = Cue.Serial;
	Enemy.ShooterTarget = TargetKey;
	Enemy.FireTimer = Cadence;
	Enemy.VisualYaw = FMath::RadiansToDegrees(FMath::Atan2(Aim.Y, Aim.X));
	FMeleeCadence& TargetCadence = ShooterCadences.FindOrAdd(TargetKey);
	++TargetCadence.Pending;
	TargetCadence.NextStartAt = Now + ShooterStartGap;
	ForceNetUpdate();
	if (TraceLane(Cue.bSpitter))
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("%s START serial=%d start=%.2f,%.2f end=%.2f,%.2f begun=%.3f fire=%.3f active=%d targetActive=%d alive=%d"),
			Cue.bSpitter ? TEXT("SPITTER") : TEXT("SHOOTER"), Cue.Serial,
			Cue.Start.X, Cue.Start.Y, Cue.End.X, Cue.End.Y, Cue.StartedAt, Cue.FireAt,
			ShooterCues.Num(), TargetCadence.Pending, AliveCount));
	}
	return true;
}

bool AWS2Crowd::AdvanceShooterBolt(FEnemyShot& Shot, float DeltaSeconds)
{
	const FVector2D Aim = Shot.Vel.GetSafeNormal();
	const double Requested = FMath::Min(Shot.DistanceLeft, BoltSpeed * static_cast<double>(FMath::Min(Shot.Life, DeltaSeconds)));
	const double Clear = WS2EvadePath::ClearDistance(*Arena, Shot.Pos, Aim, Requested, Shot.Radius);
	double ImpactAt = Clear;
	AWS2PlayerPawn* Victim = nullptr;
	for (AWS2PlayerPawn* Target : Players)
	{
		if (!IsStandingShooterTarget(Target))
		{
			continue;
		}
		const FVector2D Center = Target->GetArenaPos();
		const FVector2D FromStart = Center - Shot.Pos;
		const double Along = FVector2D::DotProduct(FromStart, Aim);
		const double PerpendicularSquared = FMath::Max(0.0, FromStart.SizeSquared() - Along * Along);
		const double ChordSquared = FMath::Square(static_cast<double>(Shot.Radius + Target->GetRadius())) - PerpendicularSquared;
		if (ChordSquared <= 0.0)
		{
			continue;
		}
		const double Chord = FMath::Sqrt(ChordSquared);
		const double Entry = FMath::Max(0.0, Along - Chord);
		if (Along + Chord >= 0.0 && Entry < ImpactAt &&
			WS2EnemyMelee::IsClear(*Arena, Shot.Pos + Aim * Entry, Center))
		{
			ImpactAt = Entry;
			Victim = Target;
		}
	}

	Shot.Pos += Aim * ImpactAt;
	Shot.DistanceLeft -= ImpactAt;
	Shot.Life -= DeltaSeconds;
	const bool bCover = Clear + 0.00001 < Requested;
	if (Victim)
	{
		Victim->ApplyContactDamage(Shot.Damage, EWS2IncomingDamage::Projectile, -Aim);
	}
	if (Victim || bCover || Shot.Life <= 0.f || Shot.DistanceLeft <= 0.00001)
	{
		if (TraceShooter())
		{
			const TCHAR* Result = Victim ? TEXT("hit") : bCover ? TEXT("cover") : TEXT("range");
			WS2PackageTrace::Write(FString::Printf(TEXT("SHOOTER BOLT serial=%d result=%s x=%.2f y=%.2f"),
				Shot.ShooterSerial, Result, Shot.Pos.X, Shot.Pos.Y));
		}
		return true;
	}
	return false;
}
