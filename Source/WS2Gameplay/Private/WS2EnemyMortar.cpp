#include "WS2Crowd.h"

#include "WS2Arena.h"
#include "WS2DangerLanguage.h"

#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"

namespace
{
	constexpr double MortarWindup = 0.34;
	constexpr double MortarFlight = 1.35;
	constexpr double MortarAftermath = 0.24;
	constexpr double MortarRange = 620.0;
	constexpr double MortarMaxAnchorDrift = 24.0;
	constexpr float MortarRadius = 74.f;
	constexpr float MortarDamage = 10.f;
	constexpr float MortarCadence = 3.2f;
	constexpr int32 MaxMortarCues = 4;

	bool TraceMortar()
	{
		static const bool bTrace = [] {
			int32 Value = 0;
			return FParse::Value(FCommandLine::Get(), TEXT("ws2mortartrace="), Value) && Value > 0;
		}();
		return bTrace;
	}

	bool IsMortarTargetStanding(const AWS2PlayerPawn* Pawn)
	{
		return IsValid(Pawn) && !Pawn->bDown;
	}
}

void AWS2Crowd::CancelEnemyMortar(FEnemy& Enemy, const TCHAR* Reason)
{
	if (Enemy.MortarSerial == 0)
	{
		return;
	}
	const int32 Serial = Enemy.MortarSerial;
	Enemy.MortarSerial = 0;
	const int32 Index = MortarCues.IndexOfByPredicate([Serial](const FWS2MortarCue& Cue) {
		return Cue.Serial == Serial && !Cue.bLaunched;
	});
	if (Index == INDEX_NONE)
	{
		return;
	}
	const FWS2MortarCue Cue = MortarCues[Index];
	MortarCues.RemoveAt(Index);
	ForceNetUpdate();
	if (TraceMortar())
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("MORTAR CANCEL serial=%d x=%.2f y=%.2f radius=%.2f at=%.3f reason=%s time=%.3f"),
			Cue.Serial, Cue.Target.X, Cue.Target.Y, Cue.Radius, Cue.ImpactAt, Reason, GetWorld()->GetTimeSeconds()));
	}
}

bool AWS2Crowd::UpdateEnemyMortar(FEnemy& Enemy, AWS2PlayerPawn* Target, double Now, bool bInterrupted)
{
	if (Enemy.MortarSerial != 0)
	{
		FWS2MortarCue* Cue = MortarCues.FindByPredicate([Serial = Enemy.MortarSerial](const FWS2MortarCue& Entry) {
			return Entry.Serial == Serial;
		});
		if (!Cue)
		{
			Enemy.MortarSerial = 0;
			return false;
		}
		if (!Enemy.bAlive || bInterrupted || FVector2D::DistSquared(Enemy.Pos, Cue->Start) > FMath::Square(MortarMaxAnchorDrift))
		{
			const TCHAR* Reason = !Enemy.bAlive ? TEXT("death") : bInterrupted ? TEXT("stun") : TEXT("displaced");
			CancelEnemyMortar(Enemy, Reason);
			return false;
		}
		if (Now >= Cue->LaunchAt)
		{
			// A launched shell owns its remaining flight, even if its source dies.
			Cue->bLaunched = true;
			Enemy.RangedRecoilUntil = Now + RangedRecoilDuration;
			Enemy.MortarSerial = 0;
			ForceNetUpdate();
			if (TraceMortar())
			{
				WS2PackageTrace::Write(FString::Printf(
					TEXT("MORTAR LAUNCH serial=%d start=%.2f,%.2f x=%.2f y=%.2f radius=%.2f at=%.3f time=%.3f"),
					Cue->Serial, Cue->Start.X, Cue->Start.Y, Cue->Target.X, Cue->Target.Y, Cue->Radius, Cue->ImpactAt, Now));
			}
		}
		return true;
	}
	if (!Enemy.bAlive || bInterrupted || Enemy.FireTimer > 0.f ||
		!IsMortarTargetStanding(Target) || MortarCues.Num() >= MaxMortarCues)
	{
		return false;
	}
	const FVector2D TargetPosition = Target->GetArenaPos();
	const FVector2D Offset = TargetPosition - Enemy.Pos;
	if (Offset.SizeSquared() > FMath::Square(MortarRange))
	{
		return false;
	}

	FWS2MortarCue& Cue = MortarCues.AddDefaulted_GetRef();
	Cue.Serial = ++NextMortarSerial;
	Cue.Start = Enemy.Pos;
	Cue.Target = TargetPosition;
	Cue.StartedAt = Now;
	Cue.LaunchAt = Now + MortarWindup;
	Cue.ImpactAt = Cue.LaunchAt + MortarFlight;
	Cue.Radius = MortarRadius;
	Enemy.MortarSerial = Cue.Serial;
	Enemy.FireTimer = MortarCadence;
	if (Arena)
	{
		const FVector2D World = Arena->ArenaToWorld(Cue.Target);
		PlayDangerSfx(WS2Danger::EKind::Mortar, FVector(World.X, World.Y, 0.0));
	}
	if (!Offset.IsNearlyZero())
	{
		Enemy.VisualYaw = FMath::RadiansToDegrees(FMath::Atan2(Offset.Y, Offset.X));
	}
	ForceNetUpdate();
	if (TraceMortar())
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("MORTAR START serial=%d start=%.2f,%.2f x=%.2f y=%.2f radius=%.2f launch=%.3f at=%.3f time=%.3f active=%d"),
			Cue.Serial, Cue.Start.X, Cue.Start.Y, Cue.Target.X, Cue.Target.Y, Cue.Radius,
			Cue.LaunchAt, Cue.ImpactAt, Now, MortarCues.Num()));
	}
	return true;
}

void AWS2Crowd::AdvanceMortarCues(double Now)
{
	bool bChanged = MortarCues.RemoveAll([Now](const FWS2MortarCue& Cue) {
		return Cue.bImpacted && Now >= Cue.ImpactAt + MortarAftermath;
	}) > 0;
	for (FWS2MortarCue& Cue : MortarCues)
	{
		if (!Cue.bLaunched || Cue.bImpacted || Now < Cue.ImpactAt)
		{
			continue;
		}
		Cue.bImpacted = true;
		bChanged = true;
		int32 Hits = 0;
		int32 Damaged = 0;
		for (AWS2PlayerPawn* Pawn : Players)
		{
			if (!IsMortarTargetStanding(Pawn))
			{
				continue;
			}
			const FVector2D TowardImpact = Cue.Target - Pawn->GetArenaPos();
			const double Reach = static_cast<double>(Cue.Radius) + Pawn->GetRadius();
			if (TowardImpact.SizeSquared() <= FMath::Square(Reach))
			{
				// The shell descends from above and the published landing area defines the splash.
				const float Before = Pawn->Hp;
				Pawn->ApplyContactDamage(MortarDamage, EWS2IncomingDamage::Projectile, TowardImpact, TEXT("Mörser"), TEXT("Mörserbeschuss"));
				++Hits;
				Damaged += Pawn->Hp < Before ? 1 : 0;
			}
		}
		if (TraceMortar())
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("MORTAR IMPACT serial=%d x=%.2f y=%.2f radius=%.2f at=%.3f hits=%d damaged=%d damage=%.2f time=%.3f"),
				Cue.Serial, Cue.Target.X, Cue.Target.Y, Cue.Radius, Cue.ImpactAt, Hits, Damaged, MortarDamage, Now));
		}
	}
	if (bChanged)
	{
		ForceNetUpdate();
	}
}
