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
	/** Two shooters are required on a LAN host so the shared dove budget is proven. */
	constexpr int32 DoveProofLanShooters = 2;
	/** The dummy stands inside the weapon reach, so auto-fire keeps producing volleys. */
	constexpr float DoveDummyDistance = 430.f;
	/** User case: a 470 unit weapon must not fire at an enemy 480 units away. */
	constexpr float FarTargetDistance = 480.f;
	constexpr float NearTargetDistance = 460.f;
	constexpr float DoveWindowSeconds = 6.f;
	constexpr float FarWindowSeconds = 2.5f;
	constexpr float NearWindowSeconds = 1.5f;
	constexpr float DummyHealthScale = 1000.f;

	bool DoveProofRequested()
	{
		static const bool bRequested = FParse::Param(FCommandLine::Get(), TEXT("ws2doveproof"));
		return bRequested;
	}

	void PlacePawn(const AWS2Arena& Arena, AWS2PlayerPawn& Pawn, const FVector2D& ArenaPosition)
	{
		const FVector2D World = Arena.ArenaToWorld(ArenaPosition);
		Pawn.SetActorLocation(FVector(World, Pawn.GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void AWS2Crowd::StepDoveProof(float DeltaSeconds)
{
	if (!DoveProofRequested() || !Arena || !GameMode)
	{
		return;
	}
	// Only the authority spawns projectiles and therefore only it can count doves.
	if (GetNetMode() == NM_Client || GameMode->HasFinishedRun())
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();

	if (DoveProofStage == 0)
	{
		// Wait for every shooter that this run expects; a LAN host waits for its guest.
		const bool bLanHost = GetNetMode() == NM_ListenServer;
		int32 Armed = 0;
		for (AWS2PlayerPawn* Pawn : Players)
		{
			if (IsValid(Pawn) && !Pawn->bDown && Pawn->GetWeapon())
			{
				++Armed;
			}
		}
		if (Armed < (bLanHost ? DoveProofLanShooters : 1))
		{
			return;
		}

		if (UWS2WaveDirector* Director = GameMode->GetDirector())
		{
			Director->SetComponentTickEnabled(false);
		}
		Arena->SetActorTickEnabled(false);
		ClearAll();

		const WS2::FEnemyDef* DummyDef = WS2::FDatabase::Get().FindEnemy(TEXT("tank"));
		if (!DummyDef)
		{
			WS2PackageTrace::Write(TEXT("DOVE PROOF RESULT FAIL reason=missing_enemy_def"));
			DoveProofStage = 5;
			return;
		}

		int32 Index = 0;
		for (AWS2PlayerPawn* Pawn : Players)
		{
			if (Index >= 2)
			{
				break;
			}
			if (!IsValid(Pawn) || Pawn->bDown || !Pawn->GetWeapon())
			{
				continue;
			}
			Pawn->bInvulnerable = true;
			Pawn->Hp = FMath::Max(Pawn->Hp, 100.f);
			DoveProofShooterPos[Index] = Arena->GetCenter() + FVector2D(Index == 0 ? -200.0 : 200.0, 0.0);
			PlacePawn(*Arena, *Pawn, DoveProofShooterPos[Index]);
			Pawn->GetWeapon()->SetWeapon(TEXT("taubenschwarm"), 3);
			DoveProofDummies[Index] = SpawnEnemy(*DummyDef, DoveProofShooterPos[Index] + FVector2D(DoveDummyDistance, 0.0),
				false, true, DummyHealthScale);
			++Index;
		}
		DoveProofShooters = Index;
		bDoveProofRunning = true;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("DOVE PROOF ARM players=%d mode=%s doveDistance=%.1f netMode=%d"), DoveProofShooters,
			bLanHost ? TEXT("lan_host") : TEXT("standalone"), DoveDummyDistance, static_cast<int32>(GetNetMode())));
		DoveProofStage = 1;
		DoveProofStageAt = Now;
		return;
	}

	if (DoveProofStage == 1)
	{
		// Hold both shooters and their dummies in place, so every volley shares one budget.
		int32 Index = 0;
		for (AWS2PlayerPawn* Pawn : Players)
		{
			if (Index >= DoveProofShooters)
			{
				break;
			}
			if (!IsValid(Pawn))
			{
				continue;
			}
			PlacePawn(*Arena, *Pawn, DoveProofShooterPos[Index]);
			const int32 Slot = DoveProofDummies[Index];
			if (Enemies.IsValidIndex(Slot) && Enemies[Slot].bAlive)
			{
				Enemies[Slot].Pos = DoveProofShooterPos[Index] + FVector2D(DoveDummyDistance, 0.0);
				Enemies[Slot].Speed = 0.f;
				Enemies[Slot].Hp = Enemies[Slot].MaxHp;
			}
			++Index;
		}
		const int32 Live = LiveDoveCount();
		if (Live > DoveProofMaxLive)
		{
			DoveProofMaxLive = Live;
			WS2PackageTrace::Write(FString::Printf(
				TEXT("DOVE PROOF SAMPLE live=%d max=%d volleys=%d spawned=%d capped=%d"),
				Live, DoveProofMaxLive, DoveProofVolleys, DoveProofSpawned, DoveProofCapped));
		}
		if (Now - DoveProofStageAt < DoveWindowSeconds)
		{
			return;
		}
		const bool bCapHeld = DoveProofMaxLive <= MaxVisibleDoves && DoveProofMaxLive == MaxVisibleDoves
			&& DoveProofCapped > 0;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("DOVE PROOF DOVES players=%d volleys=%d spawned=%d capped=%d max=%d limit=%d pass=%d"),
			DoveProofShooters, DoveProofVolleys, DoveProofSpawned, DoveProofCapped, DoveProofMaxLive,
			MaxVisibleDoves, bCapHeld ? 1 : 0));
		if (!bCapHeld)
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("DOVE PROOF RESULT FAIL reason=dove_cap max=%d capped=%d volleys=%d"),
				DoveProofMaxLive, DoveProofCapped, DoveProofVolleys));
			DoveProofStage = 5;
			bDoveProofRunning = false;
			return;
		}

		ClearAll();
		if (DoveProofShooters <= 0)
		{
			WS2PackageTrace::Write(TEXT("DOVE PROOF RESULT FAIL reason=no_shooter"));
			DoveProofStage = 5;
			bDoveProofRunning = false;
			return;
		}
		AWS2PlayerPawn* Probe = nullptr;
		int32 Seen = 0;
		for (AWS2PlayerPawn* Pawn : Players)
		{
			if (!IsValid(Pawn))
			{
				continue;
			}
			if (Seen == 0)
			{
				Probe = Pawn;
			}
			++Seen;
		}
		if (!Probe || !Probe->GetWeapon())
		{
			WS2PackageTrace::Write(TEXT("DOVE PROOF RESULT FAIL reason=no_probe_pawn"));
			DoveProofStage = 5;
			bDoveProofRunning = false;
			return;
		}
		const WS2::FEnemyDef* TargetDef = WS2::FDatabase::Get().FindEnemy(TEXT("tank"));
		if (!TargetDef)
		{
			WS2PackageTrace::Write(TEXT("DOVE PROOF RESULT FAIL reason=missing_enemy_def"));
			DoveProofStage = 5;
			bDoveProofRunning = false;
			return;
		}
		// A plain projectile weapon: 470 units reach, no dove cap in the way.
		Probe->GetWeapon()->SetWeapon(TEXT("pistol"), 0);
		DoveProofRange = Probe->GetWeapon()->GetRange();
		const FVector2D ProbePos = Arena->GetCenter();
		PlacePawn(*Arena, *Probe, ProbePos);
		DoveProofShooterPos[0] = ProbePos;
		DoveProofTargetSlot = SpawnEnemy(*TargetDef, ProbePos + FVector2D(FarTargetDistance, 0.0), false, true, DummyHealthScale);
		if (!Enemies.IsValidIndex(DoveProofTargetSlot))
		{
			WS2PackageTrace::Write(TEXT("DOVE PROOF RESULT FAIL reason=target_spawn_failed"));
			DoveProofStage = 5;
			bDoveProofRunning = false;
			return;
		}
		DoveProofSpawned = 0;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("DOVE PROOF RANGE SETUP weapon=pistol range=%.3f far=%.3f near=%.3f target=%.3f"),
			DoveProofRange, FarTargetDistance, NearTargetDistance, FarTargetDistance));
		DoveProofStage = 2;
		DoveProofStageAt = Now;
		return;
	}

	if (DoveProofStage == 2 || DoveProofStage == 3)
	{
		// Keep the probe pawn and its single target at an exact center distance.
		AWS2PlayerPawn* Probe = nullptr;
		for (AWS2PlayerPawn* Pawn : Players)
		{
			if (IsValid(Pawn))
			{
				Probe = Pawn;
				break;
			}
		}
		if (!Probe || !Enemies.IsValidIndex(DoveProofTargetSlot))
		{
			WS2PackageTrace::Write(TEXT("DOVE PROOF RESULT FAIL reason=probe_lost"));
			DoveProofStage = 5;
			bDoveProofRunning = false;
			return;
		}
		PlacePawn(*Arena, *Probe, DoveProofShooterPos[0]);
		const float Distance = DoveProofStage == 2 ? FarTargetDistance : NearTargetDistance;
		FEnemy& Target = Enemies[DoveProofTargetSlot];
		Target.Pos = DoveProofShooterPos[0] + FVector2D(Distance, 0.0);
		Target.Speed = 0.f;
		Target.Hp = Target.MaxHp;
		Target.bAlive = true;

		const float Window = DoveProofStage == 2 ? FarWindowSeconds : NearWindowSeconds;
		if (Now - DoveProofStageAt < Window)
		{
			return;
		}
		const int32 Shots = DoveProofSpawned;
		if (DoveProofStage == 2)
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("DOVE PROOF RANGE distance=%.3f range=%.3f shots=%d expect=0"),
				FarTargetDistance, DoveProofRange, Shots));
			if (Shots != 0)
			{
				WS2PackageTrace::Write(FString::Printf(
					TEXT("DOVE PROOF RESULT FAIL reason=far_shot distance=%.3f range=%.3f shots=%d"),
					FarTargetDistance, DoveProofRange, Shots));
				DoveProofStage = 5;
				bDoveProofRunning = false;
				return;
			}
			DoveProofSpawned = 0;
			DoveProofStage = 3;
			DoveProofStageAt = Now;
			return;
		}
		WS2PackageTrace::Write(FString::Printf(
			TEXT("DOVE PROOF RANGE distance=%.3f range=%.3f shots=%d expect_min=1"),
			NearTargetDistance, DoveProofRange, Shots));
		const bool bNearFired = Shots > 0;
		if (!bNearFired)
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("DOVE PROOF RESULT FAIL reason=near_silent distance=%.3f range=%.3f shots=%d"),
				NearTargetDistance, DoveProofRange, Shots));
		}
		else
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("DOVE PROOF RESULT PASS maxDoves=%d limit=%d far=%.0f range=%.0f farShots=0 near=%.0f nearShots=%d"),
				DoveProofMaxLive, MaxVisibleDoves, FarTargetDistance, DoveProofRange, NearTargetDistance, Shots));
		}
		DoveProofStage = 5;
		bDoveProofRunning = false;
	}
}
