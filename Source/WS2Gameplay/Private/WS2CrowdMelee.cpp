#include "WS2Crowd.h"

#include "WS2Arena.h"
#include "WS2DangerLanguage.h"

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2EnemyMelee.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"

namespace
{
	constexpr int32 MaxMeleeCues = 8;
	constexpr int32 MaxPendingPerPlayer = 2;
	constexpr float MeleeCadenceStartGap = 0.18f;
	constexpr double MaxAnchorDrift = 26.0;

	const TCHAR* KindName(EWS2MeleeKind Kind)
	{
		return Kind == EWS2MeleeKind::Runner ? TEXT("runner") : TEXT("walker");
	}

	bool TraceMelee()
	{
		static const bool bEnabled = []
		{
			int32 Value = 0;
			return FParse::Param(FCommandLine::Get(), TEXT("ws2meleetrace")) ||
				(FParse::Value(FCommandLine::Get(), TEXT("ws2meleetrace="), Value) && Value > 0);
		}();
		return bEnabled;
	}

	bool IsStanding(const AWS2PlayerPawn* Pawn)
	{
		return IsValid(Pawn) && !Pawn->bDown;
	}

	FVector2D LockMeleeEndpoint(const AWS2Arena& Arena, const FVector2D& Start, const FVector2D& Aim, double Reach)
	{
		const FVector2D End = Start + Aim * Reach;
		if (WS2EnemyMelee::IsClear(Arena, Start, End))
		{
			return End;
		}

		double Near = 0.0;
		double Far = Reach;
		for (int32 Iteration = 0; Iteration < 7; ++Iteration)
		{
			const double Mid = (Near + Far) * 0.5;
			if (WS2EnemyMelee::IsClear(Arena, Start, Start + Aim * Mid))
			{
				Near = Mid;
			}
			else
			{
				Far = Mid;
			}
		}
		return Start + Aim * Near;
	}
}

void AWS2Crowd::ReleaseEnemyMelee(FEnemy& Enemy)
{
	if (FMeleeCadence* Cadence = MeleeCadences.Find(Enemy.MeleeTarget))
	{
		Cadence->Pending = FMath::Max(0, Cadence->Pending - 1);
	}
	MeleeCues.RemoveAll([Serial = Enemy.MeleeSerial](const FWS2MeleeCue& Cue) { return Cue.Serial == Serial; });
	Enemy.MeleeSerial = 0;
	Enemy.MeleeTarget.Reset();
	ForceNetUpdate();
}

void AWS2Crowd::CancelEnemyMelee(FEnemy& Enemy, const TCHAR* Reason)
{
	if (Enemy.MeleeSerial == 0)
	{
		return;
	}
	if (TraceMelee())
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("MELEE CANCEL serial=%d kind=%s reason=%s"),
			Enemy.MeleeSerial, KindName(Enemy.MeleeKind), Reason));
	}
	ReleaseEnemyMelee(Enemy);
}

bool AWS2Crowd::UpdateEnemyMelee(FEnemy& Enemy, AWS2PlayerPawn* Target, float Now, bool bInterrupted)
{
	const WS2EnemyMelee::FProfile& Profile = WS2EnemyMelee::Profile(Enemy.MeleeKind);
	if (Enemy.MeleeSerial != 0)
	{
		if (bInterrupted || !IsStanding(Enemy.MeleeTarget.Get()) ||
			FVector2D::DistSquared(Enemy.Pos, Enemy.MeleeOrigin) > FMath::Square(MaxAnchorDrift))
		{
			const TCHAR* Reason = bInterrupted ? TEXT("stun") :
				!IsStanding(Enemy.MeleeTarget.Get()) ? TEXT("target") : TEXT("displaced");
			CancelEnemyMelee(Enemy, Reason);
			return false;
		}
		const FWS2MeleeCue* Active = MeleeCues.FindByPredicate(
			[Serial = Enemy.MeleeSerial](const FWS2MeleeCue& Cue) { return Cue.Serial == Serial; });
		if (!Active)
		{
			ReleaseEnemyMelee(Enemy);
			return false;
		}
		if (Now < Active->ResolveAt)
		{
			return true;
		}

		const FWS2MeleeCue Cue = *Active;
		const FVector2D Origin = Enemy.MeleeOrigin;
		const float Damage = Enemy.Damage;
		const FString AttackerName = WS2::FDatabase::Get().Enemies.IsValidIndex(Enemy.DefIndex)
			? WS2::FDatabase::Get().EnemyByIndex(Enemy.DefIndex).Name : FString(TEXT("Gegner"));
		Enemy.MeleeReadyAt = Now + Profile.Recovery;
		ReleaseEnemyMelee(Enemy);
		int32 Hits = 0;
		int32 Damaged = 0;
		for (AWS2PlayerPawn* Victim : Players)
		{
			if (!IsStanding(Victim))
			{
				continue;
			}
			const FVector2D VictimPos = Victim->GetArenaPos();
			if (WS2EnemyMelee::Contains(Cue.Start, Cue.End, Cue.HalfWidth, VictimPos, Victim->GetRadius())
				&& WS2EnemyMelee::IsClear(*Arena, Origin, VictimPos))
			{
				const float Before = Victim->Hp;
				Victim->ApplyContactDamage(Damage, EWS2IncomingDamage::EnemyMelee, Origin - VictimPos, AttackerName, TEXT("Nahkampf"));
				++Hits;
				Damaged += Victim->Hp < Before ? 1 : 0;
			}
		}
		if (TraceMelee())
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("MELEE RESOLVE serial=%d kind=%s hits=%d damaged=%d time=%.3f"),
				Cue.Serial, KindName(Cue.Kind), Hits, Damaged, Now));
		}
		return true;
	}

	if (bInterrupted || Now < Enemy.MeleeReadyAt || !IsStanding(Target) || MeleeCues.Num() >= MaxMeleeCues)
	{
		return false;
	}
	const FVector2D TargetPos = Target->GetArenaPos();
	const FVector2D Direction = TargetPos - Enemy.Pos;
	if (Direction.SizeSquared() > FMath::Square(static_cast<double>(Profile.StartRange + Target->GetRadius())))
	{
		return false;
	}
	const TWeakObjectPtr<AWS2PlayerPawn> TargetKey(Target);
	const FMeleeCadence* Existing = MeleeCadences.Find(TargetKey);
	if ((Existing && (Existing->Pending >= MaxPendingPerPlayer || Now < Existing->NextStartAt))
		|| !WS2EnemyMelee::IsClear(*Arena, Enemy.Pos, TargetPos))
	{
		return false;
	}
	const FVector2D Aim = Direction.IsNearlyZero() ? FVector2D(1.0, 0.0) : Direction.GetSafeNormal();
	const FVector2D Start = Enemy.Pos + Aim * Profile.HalfWidth;
	if (!WS2EnemyMelee::IsClear(*Arena, Enemy.Pos, Start))
	{
		return false;
	}
	const FVector2D End = LockMeleeEndpoint(*Arena, Start, Aim, Profile.Reach);
	if (Start.Equals(End, 0.5) || !WS2EnemyMelee::Contains(Start, End, Profile.HalfWidth, TargetPos, Target->GetRadius()))
	{
		return false;
	}

	FWS2MeleeCue& Cue = MeleeCues.AddDefaulted_GetRef();
	Cue.Serial = ++NextMeleeSerial;
	Cue.Kind = Enemy.MeleeKind;
	Cue.Start = Start;
	Cue.End = End;
	Cue.HalfWidth = Profile.HalfWidth;
	Cue.StartedAt = Now;
	Cue.ResolveAt = Now + Profile.Windup;
	Enemy.MeleeSerial = Cue.Serial;
	Enemy.MeleeTarget = TargetKey;
	if (Arena)
	{
		const FVector2D World = Arena->ArenaToWorld(Cue.Start);
		PlayDangerSfx(WS2Danger::ForMelee(Enemy.MeleeKind == EWS2MeleeKind::Runner), FVector(World.X, World.Y, 0.0));
	}
	Enemy.MeleeOrigin = Enemy.Pos;
	Enemy.MeleeReadyAt = Cue.ResolveAt + Profile.Recovery;
	Enemy.VisualYaw = FMath::RadiansToDegrees(FMath::Atan2(Aim.Y, Aim.X));
	FMeleeCadence& Cadence = MeleeCadences.FindOrAdd(TargetKey);
	++Cadence.Pending;
	Cadence.NextStartAt = Now + MeleeCadenceStartGap;
	ForceNetUpdate();
	if (TraceMelee())
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("MELEE START serial=%d kind=%s start=%.2f,%.2f end=%.2f,%.2f width=%.2f begun=%.3f ready=%.3f active=%d targetActive=%d alive=%d"),
			Cue.Serial, KindName(Cue.Kind), Start.X, Start.Y, End.X, End.Y, Cue.HalfWidth,
			Cue.StartedAt, Cue.ResolveAt, MeleeCues.Num(), Cadence.Pending, AliveCount));
	}
	return true;
}
