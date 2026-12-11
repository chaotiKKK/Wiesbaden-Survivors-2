#include "WS2PlayerPawn.h"

#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2EvadeFeel.h"
#include "WS2EvadePath.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2WaveDirector.h"

namespace
{
	constexpr float EvadeDuration = 0.18f;
	constexpr double EvadeDistance = 125.0;
	constexpr double MinimumEvadeDistance = 18.0;

	bool TraceEvade()
	{
		static const bool bTrace = [] {
			int32 Requested = 0;
			return FParse::Value(FCommandLine::Get(), TEXT("ws2evadetrace="), Requested) && Requested > 0;
		}();
		return bTrace;
	}
}

void AWS2PlayerPawn::RequestEvade()
{
	if (IsLocallyControlled() && !bDown)
	{
		bEvadeRequested = true;
	}
}

float AWS2PlayerPawn::GetEvadeCooldownLeft() const
{
	return FMath::Clamp(EvadeReadyAt - HeroAbilityNow(), 0.f, EvadeCooldown);
}

bool AWS2PlayerPawn::IsEvading() const
{
	return HasAuthority() ? EvadeGoalDistance > 0.0 : EvadeMotionEndAt > HeroAbilityNow();
}

float AWS2PlayerPawn::GetAdrenalineSecondsLeft() const
{
	return HasAdrenaline() ? WS2EvadeFeel::RemainingSeconds(AdrenalineUntil, HeroAbilityNow()) : 0.f;
}

bool AWS2PlayerPawn::HasAdrenaline() const
{
	return WS2EvadeFeel::HasAdrenaline(AdrenalineUntil, HeroAbilityNow());
}

bool AWS2PlayerPawn::TryPerfectEvade(EWS2IncomingDamage Kind)
{
	if (Kind == EWS2IncomingDamage::Poison)
	{
		return false;
	}
	const double Now = HeroAbilityNow();
	if (!IsEvading() || !WS2EvadeFeel::IsInvulnerable(EvadeStartedAt, Now))
	{
		return false;
	}
	if (!bEvadeRewarded)
	{
		bEvadeRewarded = true;
		AdrenalineUntil = FMath::Max(AdrenalineUntil, static_cast<float>(Now) + WS2EvadeFeel::AdrenalineSeconds());
		// The dash line turns gold only when the dodge actually absorbed a hit;
		// the HUD card then carries the remaining surge time.
		EvadeCue.Tint = FColor(255, 211, 106, 220);
		EvadeCue.Radius = 13.f;
		ForceNetUpdate();
		// A dedicated rising cue separates the perfect dodge from a normal
		// critical hit; the HUD banner confirms it at the same moment.
		MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::PerfectEvade), GetActorLocation());
	}
	return true;
}

void AWS2PlayerPawn::ConsumeEvadeInput(const FVector2D& Direction)
{
	if (!Direction.ContainsNaN() && Direction.SizeSquared() > 0.01)
	{
		LastEvadeHeading = Direction.GetSafeNormal();
	}
	if (!bEvadeRequested)
	{
		return;
	}
	bEvadeRequested = false;
	if (HasAuthority())
	{
		BeginEvade(LastEvadeHeading);
	}
	else if (!bDown && !IsEvading() && GetEvadeCooldownLeft() <= 0.f)
	{
		ServerRequestEvade(LastEvadeHeading);
	}
}

void AWS2PlayerPawn::ServerRequestEvade_Implementation(FVector2D Direction)
{
	BeginEvade(Direction);
}

void AWS2PlayerPawn::BeginEvade(const FVector2D& Direction)
{
	UWorld* World = GetWorld();
	const AWS2GameMode* GameMode = World ? World->GetAuthGameMode<AWS2GameMode>() : nullptr;
	const UWS2WaveDirector* Director = GameMode ? GameMode->GetDirector() : nullptr;
	const AWS2Arena* Arena = GameMode ? GameMode->GetArena() : nullptr;
	if (!HasAuthority() || bDown || !GameMode || !Arena || !Director || !GameMode->IsRunStarted() ||
		GameMode->HasFinishedRun() || GameMode->IsShopOpen() || World->IsPaused() || !Director->IsWaveActive())
	{
		return;
	}
	const float Now = HeroAbilityNow();
	// The HUD clamps a tiny negative remainder to zero. Use the same tolerance
	// here so a dash shown as ready cannot be rejected on a float boundary.
	if (Now + KINDA_SMALL_NUMBER < EvadeReadyAt || IsEvading() || Direction.ContainsNaN() ||
		Direction.SizeSquared() < 0.01 || Direction.SizeSquared() > 1.01)
	{
		return;
	}

	const FVector2D Position = GetArenaPos();
	const FVector2D Heading = Direction.GetSafeNormal();
	const double Distance = WS2EvadePath::ClearDistance(*Arena, Position, Heading, EvadeDistance, Radius);
	if (Distance < MinimumEvadeDistance)
	{
		if (TraceEvade())
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("EVADE REJECT role=AUTH pawn=%s reason=blocked planned=%.2f"),
				*GetName(), Distance));
		}
		return;
	}

	EvadeHeading = Heading;
	EvadeGoalDistance = Distance;
	EvadeTravelled = 0.0;
	EvadeElapsed = 0.f;
	EvadeStartedAt = Now;
	bEvadeRewarded = false;
	EvadeReadyAt = Now + EvadeCooldown;
	EvadeMotionEndAt = Now + EvadeDuration;
	const FVector2D WorldStart = Arena->ArenaToWorld(Position);
	const FVector2D WorldEnd = Arena->ArenaToWorld(Position + Heading * Distance);
	EvadeCue.Shape = EWS2AbilityCueShape::Line;
	EvadeCue.Origin = FVector(WorldStart.X, WorldStart.Y, 12.0);
	EvadeCue.Target = FVector(WorldEnd.X, WorldEnd.Y, 12.0);
	EvadeCue.Tint = FColor(100, 210, 238, 145);
	EvadeCue.Radius = 8.f;
	EvadeCue.StartTime = Now;
	EvadeCue.EndTime = Now + 0.28f;
	ForceNetUpdate();
	if (TraceEvade())
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("EVADE START role=AUTH pawn=%s owner=%s planned=%.2f headingX=%.3f headingY=%.3f"),
			*GetName(), IsLocallyControlled() ? TEXT("local") : TEXT("remote"), Distance, Heading.X, Heading.Y));
	}
}

void AWS2PlayerPawn::AdvanceEvade(float DeltaSeconds, const AWS2Arena& Arena)
{
	EvadeElapsed = FMath::Min(EvadeDuration, EvadeElapsed + DeltaSeconds);
	const double Fraction = EvadeElapsed / EvadeDuration;
	const double Desired = EvadeGoalDistance * Fraction * (2.0 - Fraction);
	const double Step = FMath::Max(0.0, Desired - EvadeTravelled);
	const FVector2D Position = GetArenaPos();
	const double Distance = WS2EvadePath::ClearDistance(Arena, Position, EvadeHeading, Step, Radius);
	if (Distance > 0.0)
	{
		const FVector2D BeforeMove = GetPos2D();
		const FVector2D World = Arena.ArenaToWorld(Position + EvadeHeading * Distance);
		SetActorLocation(FVector(World.X, World.Y, GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		RememberBodyMovement(GetPos2D() - BeforeMove);
		EvadeTravelled += Distance;
	}
	if (Distance + 0.01 < Step)
	{
		FinishEvade(TEXT("blocked"));
	}
	else if (EvadeElapsed >= EvadeDuration)
	{
		FinishEvade(TEXT("complete"));
	}
}

void AWS2PlayerPawn::FinishEvade(const TCHAR* Reason)
{
	if (EvadeGoalDistance <= 0.0)
	{
		return;
	}
	EvadeGoalDistance = 0.0;
	EvadeMotionEndAt = 0.f;
	const FVector Location = GetActorLocation();
	EvadeCue.Target = FVector(Location.X, Location.Y, EvadeCue.Origin.Z);
	ForceNetUpdate();
	if (TraceEvade())
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("EVADE END role=AUTH pawn=%s owner=%s distance=%.2f reason=%s"),
			*GetName(), IsLocallyControlled() ? TEXT("local") : TEXT("remote"), EvadeTravelled, Reason));
	}
}

void AWS2PlayerPawn::OnRep_EvadeCue()
{
	if (IsLocallyControlled() && EvadeCue.EndTime > HeroAbilityNow())
	{
		// The owning client does not predict dash movement, so use the accepted
		// server dash cue to update its local visual movement direction.
		RememberBodyMovement(FVector2D(EvadeCue.Target - EvadeCue.Origin));
	}
	if (TraceEvade() && IsLocallyControlled() && EvadeCue.EndTime > 0.f)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("EVADE SNAP role=CLIENT pawn=%s distance=%.2f cooldown=%.2f"),
			*GetName(), FVector::Dist2D(EvadeCue.Origin, EvadeCue.Target), GetEvadeCooldownLeft()));
	}
}
