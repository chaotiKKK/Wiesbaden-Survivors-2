#include "WS2Crowd.h"

#include "Engine/World.h"
#include "WS2Arena.h"
#include "WS2EnemyMelee.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveSpawnPlacementPolicy.h"

bool AWS2Crowd::ReadWaveApproachSample(FWaveApproachObservation& Observation, FWaveApproachSample& Sample) const
{
	const AWS2PlayerPawn* Pawn = GameMode ? GameMode->GetPlayerPawn() : nullptr;
	if (!Arena || !IsValid(Pawn) || Pawn->bDown || !Enemies.IsValidIndex(Observation.EnemySlot))
	{
		return false;
	}
	const FEnemy& Enemy = Enemies[Observation.EnemySlot];
	if (!Enemy.bAlive || Enemy.Life != Observation.Life)
	{
		return false;
	}
	const FVector2D PlayerPosition = Pawn->GetArenaPos();
	Sample.EnemyWorld = Arena->ArenaToWorld(Enemy.Pos);
	Sample.PlayerWorld = Arena->ArenaToWorld(PlayerPosition);
	Sample.Distance = FVector2D::Distance(Enemy.Pos, PlayerPosition);
	Sample.bClearInRange = Sample.Distance <= Observation.Reach &&
		WS2EnemyMelee::IsClear(*Arena, Enemy.Pos, PlayerPosition);
	Observation.Closest = FMath::Min(Observation.Closest, Sample.Distance);
	return true;
}

void AWS2Crowd::WriteWaveApproachOutcome(const FWaveApproachObservation& Observation, double Time, const TCHAR* Status,
	const FWaveApproachSample* Sample) const
{
	const FString Geometry = Sample ? FString::Printf(
		TEXT(" sample=1 ex=%.3f ey=%.3f px=%.3f py=%.3f distance=%.3f reach=%.3f closest=%.3f clear=%d"),
		Sample->EnemyWorld.X, Sample->EnemyWorld.Y, Sample->PlayerWorld.X, Sample->PlayerWorld.Y, Sample->Distance,
		Observation.Reach, Observation.Closest, Sample->bClearInRange ? 1 : 0) : TEXT(" sample=0");
	WS2PackageTrace::Write(FString::Printf(
		TEXT("WAVE APPROACH OUTCOME wave=%d beat=%d serial=%u life=%llu slot=%d status=%s time=%.6f%s"),
		Observation.Wave, Observation.Beat, Observation.WarningSerial, Observation.Life, Observation.EnemySlot,
		Status, Time, *Geometry));
}

void AWS2Crowd::TrackWaveApproachRelease(int32 Wave, int32 Beat, uint32 WarningSerial, int32 EnemySlot, const FString& EnemyId)
{
	const FEnemy& Enemy = Enemies[EnemySlot];
	FWaveApproachObservation Observation;
	Observation.Wave = Wave;
	Observation.Beat = Beat;
	Observation.WarningSerial = WarningSerial;
	Observation.EnemySlot = EnemySlot;
	Observation.Life = Enemy.Life;
	Observation.Reach = WS2::SpawnPlacement::LateContactReach(Enemy.Radius);
	const double Now = GetWorld()->GetTimeSeconds();
	FWaveApproachSample Sample;
	if (!ReadWaveApproachSample(Observation, Sample))
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("WAVE APPROACH RELEASE wave=%d beat=%d serial=%u life=%llu slot=%d id=%s time=%.6f sample=0"),
			Wave, Beat, WarningSerial, Enemy.Life, EnemySlot, *EnemyId, Now));
		WriteWaveApproachOutcome(Observation, Now, TEXT("identity_lost"), nullptr);
		return;
	}
	WS2PackageTrace::Write(FString::Printf(
		TEXT("WAVE APPROACH RELEASE wave=%d beat=%d serial=%u life=%llu slot=%d id=%s time=%.6f sample=1 ex=%.3f ey=%.3f px=%.3f py=%.3f distance=%.3f reach=%.3f"),
		Wave, Beat, WarningSerial, Enemy.Life, EnemySlot, *EnemyId, Now, Sample.EnemyWorld.X, Sample.EnemyWorld.Y,
		Sample.PlayerWorld.X, Sample.PlayerWorld.Y, Sample.Distance, Observation.Reach));
	if (Sample.bClearInRange)
	{
		WriteWaveApproachOutcome(Observation, Now, TEXT("at_release"), &Sample);
	}
	else
	{
		WaveApproachObservations.Add(Observation);
	}
}

void AWS2Crowd::SampleWaveApproaches()
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 Index = WaveApproachObservations.Num() - 1; Index >= 0; --Index)
	{
		FWaveApproachObservation& Observation = WaveApproachObservations[Index];
		FWaveApproachSample Sample;
		if (ReadWaveApproachSample(Observation, Sample) && Sample.bClearInRange)
		{
			WriteWaveApproachOutcome(Observation, Now, TEXT("entered"), &Sample);
			WaveApproachObservations.RemoveAtSwap(Index, 1, EAllowShrinking::No);
		}
	}
}

void AWS2Crowd::FinishWaveApproachOnDeath(int32 EnemySlot, uint64 Life)
{
	const int32 Index = WaveApproachObservations.IndexOfByPredicate([EnemySlot, Life](const FWaveApproachObservation& Entry)
	{
		return Entry.EnemySlot == EnemySlot && Entry.Life == Life;
	});
	if (Index == INDEX_NONE)
	{
		return;
	}
	FWaveApproachObservation& Observation = WaveApproachObservations[Index];
	const double Now = GetWorld()->GetTimeSeconds();
	FWaveApproachSample Sample;
	if (ReadWaveApproachSample(Observation, Sample))
	{
		WriteWaveApproachOutcome(Observation, Now, Sample.bClearInRange ? TEXT("entered") : TEXT("killed_before_range"), &Sample);
	}
	else
	{
		WriteWaveApproachOutcome(Observation, Now, TEXT("identity_lost"), nullptr);
	}
	WaveApproachObservations.RemoveAtSwap(Index, 1, EAllowShrinking::No);
}

void AWS2Crowd::FinishWaveApproachAtHorn(int32 Wave)
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (FWaveApproachObservation& Observation : WaveApproachObservations)
	{
		FWaveApproachSample Sample;
		if (Observation.Wave == Wave && ReadWaveApproachSample(Observation, Sample))
		{
			WriteWaveApproachOutcome(Observation, Now, Sample.bClearInRange ? TEXT("entered") : TEXT("horn_before_range"), &Sample);
		}
		else
		{
			WriteWaveApproachOutcome(Observation, Now, TEXT("identity_lost"), nullptr);
		}
	}
	WaveApproachObservations.Reset();
	WS2PackageTrace::Write(FString::Printf(TEXT("WAVE APPROACH HORN wave=%d time=%.6f actionTime=%.3f"),
		Wave, Now, WS2::SpawnPlacement::LateContactActionTime));
}

void AWS2Crowd::AbortWaveApproaches()
{
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	for (const FWaveApproachObservation& Observation : WaveApproachObservations)
	{
		WriteWaveApproachOutcome(Observation, Now, TEXT("aborted"), nullptr);
	}
	WaveApproachObservations.Reset();
}
