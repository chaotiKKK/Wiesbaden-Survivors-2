#include "WS2PlayerPawn.h"

#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2Crowd.h"
#include "WS2EnemyMelee.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2EvadeProof, Log, All);

namespace
{
	enum class ECase : uint8 { Open, WallClip, Blocked, Cooldown, RunnerHold, RunnerEscape };
	enum class EStage : uint8 { Setup, Traverse, RepeatPress, Recharge, Rearmed, RunnerCue, RunnerImpact };

	constexpr ECase EvadeProofCases[] = {ECase::Open, ECase::WallClip, ECase::Blocked,
		ECase::Cooldown, ECase::RunnerHold, ECase::RunnerEscape};
	const TCHAR* const CaseNames[] = {TEXT("open"), TEXT("wall_clip"), TEXT("blocked"),
		TEXT("cooldown"), TEXT("runner_hold"), TEXT("runner_escape")};
	constexpr float EvadeProofStartingHealth = 80.f;
	constexpr float FullDistance = 125.f;
	constexpr float ClipDistance = 62.f;
	constexpr float BlockedDistance = 8.f;
	constexpr float Exposure = 7.f;
	constexpr float DistanceTolerance = 0.8f;

	struct FTravel
	{
		FVector2D Start = FVector2D::ZeroVector;
		double Distance = 0.0;
		double Lateral = 0.0;
		float PressedAt = 0.f;
		float InitialCooldown = 0.f;
		float Duration = 0.f;
		bool bSawActive = false;
	};

	struct FProgress
	{
		TWeakObjectPtr<AWS2PlayerPawn> Owner;
		EStage Stage = EStage::Setup;
		int32 CaseIndex = 0;
		int32 WallIndex = INDEX_NONE;
		AWS2Arena::FBlock Wall;
		FVector2D Side = FVector2D::ZeroVector;
		FVector2D RunnerAt = FVector2D::ZeroVector;
		FVector2D RunnerPlayerAt = FVector2D::ZeroVector;
		FWS2MeleeCue Cue;
		FTravel First;
		FTravel Rearmed;
		FVector2D RepeatAt = FVector2D::ZeroVector;
		float RepeatCooldown = 0.f;
		float ReadyAt = 0.f;
		float StartedAt = 0.f;
		bool bInitialized = false;
		bool bExposed = false;
		bool bRecovered = false;
		bool bFinished = false;
	};

	void EvadeProofTrace(const FString& Line)
	{
		UE_LOG(LogWS2EvadeProof, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	}

	bool IsOpenPoint(const AWS2Arena& Arena, const FVector2D& Point, float Radius)
	{
		FVector2D Resolved = Point;
		return !Arena.ResolveCircle(Resolved, Radius) && Arena.GetPoisonDpsAt(Point) <= 0.f
			&& Arena.GetSpeedMultiplierAt(Point) <= 1.f;
	}

	bool IsOpenLane(const AWS2Arena& Arena, const FVector2D& Start, const FVector2D& Direction,
		float Radius, int32 Samples)
	{
		for (int32 Index = 0; Index <= Samples; ++Index)
		{
			if (!IsOpenPoint(Arena, Start + Direction * (Index * 8.0), Radius))
			{
				return false;
			}
		}
		return true;
	}

	bool FindLane(const AWS2Arena& Arena, float PlayerRadius, float RunnerRadius,
		FVector2D& Start, FVector2D& Direction, FVector2D& RunnerAt)
	{
		const FVector2D Extent = Arena.GetExtent();
		const FVector2D Axes[] = {FVector2D(0.0, 1.0), FVector2D(0.0, -1.0),
			FVector2D(1.0, 0.0), FVector2D(-1.0, 0.0)};
		for (const double Y : {0.50, 0.34, 0.66, 0.22, 0.78})
		{
			for (const double X : {0.50, 0.66, 0.34, 0.79, 0.21})
			{
				const FVector2D Candidate(X * Extent.X, Y * Extent.Y);
				for (const FVector2D& Axis : Axes)
				{
					const FVector2D TowardPlayer(Axis.Y, -Axis.X);
					const FVector2D Enemy = Candidate - TowardPlayer * (PlayerRadius + RunnerRadius + 6.0);
					if (IsOpenLane(Arena, Candidate, Axis, PlayerRadius + 8.f, RunnerRadius > 0.f ? 20 : 36)
						&& (RunnerRadius <= 0.f
							|| IsOpenLane(Arena, Enemy, TowardPlayer, RunnerRadius + 6.f, 10)))
					{
						Start = Candidate;
						Direction = Axis;
						RunnerAt = Enemy;
						return true;
					}
				}
			}
		}
		return false;
	}

	bool AddWall(AWS2Arena& Arena, FProgress& Proof, float Radius, float KeepClear)
	{
		const FVector2D Across(-Proof.Side.Y, Proof.Side.X);
		const FVector2D Near = Proof.First.Start + Proof.Side * (Radius + KeepClear);
		const FVector2D A = Near + Across * 80.0;
		const FVector2D B = Near - Across * 80.0 + Proof.Side * 2.0;
		Proof.Wall.Min = FVector2D(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y));
		Proof.Wall.Max = FVector2D(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y));
		Proof.WallIndex = Arena.Blocks.Add(Proof.Wall);
		FVector2D Probe = Proof.First.Start + Proof.Side * (KeepClear + 1.0);
		return Arena.ResolveCircle(Probe, Radius)
			&& Probe.Equals(Proof.First.Start + Proof.Side * KeepClear, 0.025);
	}

	bool RemoveWall(AWS2Arena& Arena, FProgress& Proof)
	{
		if (Proof.WallIndex == INDEX_NONE)
		{
			return true;
		}
		if (!Arena.Blocks.IsValidIndex(Proof.WallIndex))
		{
			return false;
		}
		const AWS2Arena::FBlock& Wall = Arena.Blocks[Proof.WallIndex];
		if (Wall.Min != Proof.Wall.Min || Wall.Max != Proof.Wall.Max
			|| Wall.Visual || Wall.MovingWall != INDEX_NONE || Wall.bCover)
		{
			return false;
		}
		Arena.Blocks.RemoveAt(Proof.WallIndex, 1, EAllowShrinking::No);
		Proof.WallIndex = INDEX_NONE;
		return true;
	}

	double CueMargin(const FWS2MeleeCue& Cue, const FVector2D& At, float Radius)
	{
		const FVector2D Along = Cue.End - Cue.Start;
		if (Along.IsNearlyZero())
		{
			return 0.0;
		}
		const double T = FMath::Clamp(FVector2D::DotProduct(At - Cue.Start, Along) / Along.SizeSquared(), 0.0, 1.0);
		return FVector2D::Distance(At, Cue.Start + Along * T) - Cue.HalfWidth - Radius;
	}

	void ObserveTravel(FTravel& Travel, const FVector2D& At, const FVector2D& Along,
		bool bActive, float Cooldown, float Now)
	{
		const FVector2D Offset = At - Travel.Start;
		Travel.Distance = FVector2D::DotProduct(Offset, Along);
		Travel.Lateral = FMath::Max(Travel.Lateral,
			(Offset - Along * Travel.Distance).Size());
		Travel.InitialCooldown = FMath::Max(Travel.InitialCooldown, Cooldown);
		Travel.bSawActive |= bActive;
		if (bActive)
		{
			Travel.Duration = Now - Travel.PressedAt;
		}
	}
}

void AWS2PlayerPawn::StepEvadeProof(float Dt)
{
	static const bool bEnabled = []
	{
		int32 Request = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2evadeproof="), Request) && Request == 1;
	}();
	if (!bEnabled || !HasAuthority() || GetNetMode() != NM_Standalone || !IsLocallyControlled())
	{
		return;
	}

	AWS2GameMode* Mode = GetWorld()->GetAuthGameMode<AWS2GameMode>();
	AWS2Arena* Arena = Mode ? Mode->GetArena() : nullptr;
	AWS2Crowd* Crowd = Mode ? Mode->GetCrowd() : nullptr;
	UWS2WaveDirector* Director = Mode ? Mode->GetDirector() : nullptr;
	if (!Arena || !Crowd || !Director || !Mode->IsRunStarted() || !Director->IsWaveActive())
	{
		return;
	}

	static FProgress Proof;
	if (Proof.Owner.Get() != this)
	{
		Proof = FProgress{};
		Proof.Owner = this;
	}
	InputVector = FVector2D::ZeroVector;
	if (Proof.bFinished)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	const ECase Case = EvadeProofCases[Proof.CaseIndex];
	const TCHAR* Name = CaseNames[Proof.CaseIndex];
	const bool bRunner = Case == ECase::RunnerHold || Case == ECase::RunnerEscape;
	const bool bActive = IsEvading();
	const float Cooldown = GetEvadeCooldownLeft();
	const FVector2D At = GetArenaPos();
	auto Finish = [&](bool bPass, const TCHAR* Reason)
	{
		const bool bClearedWall = RemoveWall(*Arena, Proof);
		bPass &= bClearedWall;
		if (bRunner)
		{
			Crowd->ClearAll();
		}
		EvadeProofTrace(FString::Printf(TEXT("EVADE PROOF RESULT case=%s result=%s reason=%s distance=%.3f lateral=%.3f ")
			TEXT("active=%d duration=%.4f initialCooldown=%.4f repeatCooldown=%.4f recovered=%d recoveredDistance=%.3f ")
			TEXT("serial=%d finalMargin=%.3f hp=%.3f exposure=%d"),
			Name, bPass ? TEXT("PASS") : TEXT("FAIL"), bClearedWall ? Reason : TEXT("wall_changed"),
			Proof.First.Distance, Proof.First.Lateral, Proof.First.bSawActive ? 1 : 0, Proof.First.Duration,
			Proof.First.InitialCooldown, Proof.RepeatCooldown, Proof.bRecovered ? 1 : 0, Proof.Rearmed.Distance,
			Proof.Cue.Serial, CueMargin(Proof.Cue, At, GetRadius()), Hp, Proof.bExposed ? 1 : 0));
		if (!bPass || ++Proof.CaseIndex == UE_ARRAY_COUNT(EvadeProofCases))
		{
			EvadeProofTrace(FString::Printf(TEXT("EVADE PROOF SUMMARY cases=%d result=%s"),
				Proof.CaseIndex, bPass ? TEXT("PASS") : TEXT("FAIL")));
			Proof.bFinished = true;
			return;
		}
		Proof.First = FTravel{};
		Proof.Rearmed = FTravel{};
		Proof.Cue = FWS2MeleeCue{};
		Proof.RepeatCooldown = 0.f;
		Proof.bExposed = false;
		Proof.bRecovered = false;
		Proof.ReadyAt = Now + 0.08f;
		Proof.Stage = EStage::Setup;
	};
	auto PressEvadeAlongLane = [&]
	{
		const FVector2D Axes = AWS2ArenaCamera::WorldToScreenMovement(Proof.Side);
		MoveRight(static_cast<float>(Axes.X));
		MoveForward(static_cast<float>(Axes.Y));
		RequestEvade();
	};
	auto Press = [&](FTravel& Travel)
	{
		Travel.PressedAt = Now;
		PressEvadeAlongLane();
	};
	if (!Proof.bInitialized)
	{
		if (bDown || bInvulnerable || MaxHp < EvadeProofStartingHealth || DodgePct != 0.f || HpRegen != 0.f || Armor != 0.f)
		{
			Finish(false, TEXT("requires_vulnerable_player"));
			return;
		}
		Director->SetComponentTickEnabled(false);
		Crowd->ClearAll();
		TInlineComponentArray<UWS2WeaponComponent*> FixtureWeapons(this);
		for (UWS2WeaponComponent* WeaponComponent : FixtureWeapons)
		{
			WeaponComponent->SetComponentTickEnabled(false);
		}
		Proof.bInitialized = true;
		Proof.ReadyAt = Now + 0.25f;
	}

	if (Proof.Stage == EStage::Setup)
	{
		if (Now < Proof.ReadyAt || bActive || Cooldown > KINDA_SMALL_NUMBER)
		{
			return;
		}
		const WS2::FEnemyDef* Runner = bRunner ? WS2::FDatabase::Get().FindEnemy(TEXT("runner")) : nullptr;
		if (bRunner && !Runner)
		{
			Finish(false, TEXT("missing_runner"));
			return;
		}
		if (Case == ECase::RunnerEscape)
		{
			Proof.First.Start = Proof.RunnerPlayerAt;
			if (!IsOpenLane(*Arena, Proof.First.Start, Proof.Side, GetRadius(), 20)
				|| !IsOpenPoint(*Arena, Proof.RunnerAt, Runner->Radius))
			{
				Finish(false, TEXT("runner_pair_lane_changed"));
				return;
			}
		}
		else if (!FindLane(*Arena, GetRadius(), Runner ? Runner->Radius : 0.f,
			Proof.First.Start, Proof.Side, Proof.RunnerAt))
		{
			Finish(false, TEXT("no_clear_lane"));
			return;
		}
		const FVector2D World = Arena->ArenaToWorld(Proof.First.Start);
		SetActorLocation(FVector(World, GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		Hp = EvadeProofStartingHealth;
		Proof.StartedAt = Now;
		const FVector2D RunnerAt = bRunner ? Proof.RunnerAt : FVector2D::ZeroVector;
		EvadeProofTrace(FString::Printf(TEXT("EVADE PROOF START case=%s at=%.4f px=%.3f py=%.3f ex=%.3f ey=%.3f"),
			Name, Now, Proof.First.Start.X, Proof.First.Start.Y, RunnerAt.X, RunnerAt.Y));
		if (bRunner)
		{
			Proof.RunnerPlayerAt = Proof.First.Start;
			if (Crowd->SpawnEnemy(*Runner, RunnerAt, false, true) == INDEX_NONE || Crowd->GetAliveCount() != 1)
			{
				Finish(false, TEXT("runner_spawn_failed"));
				return;
			}
			Proof.Stage = EStage::RunnerCue;
			return;
		}
		if ((Case == ECase::WallClip || Case == ECase::Blocked)
			&& !AddWall(*Arena, Proof, GetRadius(), Case == ECase::WallClip ? ClipDistance : BlockedDistance))
		{
			Finish(false, TEXT("wall_fixture_changed"));
			return;
		}
		Press(Proof.First);
		Proof.Stage = EStage::Traverse;
		return;
	}

	if (Now - Proof.StartedAt > 3.f || bDown || bInvulnerable || Mode->IsShopOpen())
	{
		Finish(false, TEXT("timeout_or_state_changed"));
		return;
	}

	if (Proof.Stage == EStage::RunnerCue)
	{
		for (const FWS2MeleeCue& Cue : Crowd->GetMeleeCues())
		{
			if (Cue.Kind != EWS2MeleeKind::Runner)
			{
				continue;
			}
			Proof.Cue = Cue;
			const double InitialMargin = CueMargin(Cue, At, GetRadius());
			const float Lead = Cue.ResolveAt - Now;
			const double FinalMargin = CueMargin(Cue, At + Proof.Side * FullDistance, GetRadius());
			EvadeProofTrace(FString::Printf(TEXT("EVADE PROOF CUE case=%s serial=%d lead=%.4f due=%.4f ")
				TEXT("width=%.3f initialMargin=%.3f"), Name, Cue.Serial, Lead, Cue.ResolveAt, Cue.HalfWidth, InitialMargin));
			if (InitialMargin > 0.0 || FinalMargin <= 16.0 || Lead < 0.20f || Hp != EvadeProofStartingHealth)
			{
				Finish(false, TEXT("unsafe_runner_comparison"));
				return;
			}
			if (Case == ECase::RunnerEscape)
			{
				Press(Proof.First);
			}
			Proof.Stage = EStage::RunnerImpact;
			break;
		}
		return;
	}

	if (Proof.Stage == EStage::RunnerImpact)
	{
		ObserveTravel(Proof.First, At, Proof.Side, bActive, Cooldown, Now);
		if (Now >= Proof.Cue.ResolveAt + 0.10f)
		{
			const bool bEscape = Case == ECase::RunnerEscape;
			const bool bPass = Crowd->GetAliveCount() == 1 && !bActive && Proof.First.Lateral <= 0.5
				&& Proof.First.bSawActive == bEscape
				&& FMath::IsNearlyEqual(Proof.First.Distance, bEscape ? double(FullDistance) : 0.0, double(DistanceTolerance))
				&& FMath::IsNearlyEqual(Hp, bEscape ? EvadeProofStartingHealth : EvadeProofStartingHealth - 6.f, 0.025f)
				&& (bEscape ? CueMargin(Proof.Cue, At, GetRadius()) > 16.0 : CueMargin(Proof.Cue, At, GetRadius()) <= 0.0);
			Finish(bPass, bEscape ? TEXT("escaped_runner_capsule") : TEXT("held_in_runner_capsule"));
		}
		return;
	}

	if (Proof.Stage == EStage::RepeatPress)
	{
		const bool bReady = !bActive && Cooldown > 1.f && Cooldown < Proof.RepeatCooldown
			&& (At - Proof.RepeatAt).Size() <= 430.0 * (1.0 + SpeedPct / 100.0) * Dt + 0.5;
		if (!bReady)
		{
			Finish(false, TEXT("repeat_bypassed_cooldown"));
			return;
		}
		Proof.Stage = EStage::Recharge;
		return;
	}

	if (Proof.Stage == EStage::Recharge)
	{
		if (Cooldown <= KINDA_SMALL_NUMBER)
		{
			Proof.Rearmed.Start = At;
			Press(Proof.Rearmed);
			Proof.Stage = EStage::Rearmed;
		}
		return;
	}

	const bool bRearmed = Proof.Stage == EStage::Rearmed;
	FTravel& Travel = bRearmed ? Proof.Rearmed : Proof.First;
	ObserveTravel(Travel, At, Proof.Side, bActive, Cooldown, Now);
	const double ExpectedDistance = Case == ECase::WallClip ? ClipDistance
		: Case == ECase::Blocked ? BlockedDistance : FullDistance;
	if (Travel.Distance > ExpectedDistance + (Case == ECase::Blocked ? 0.1 : DistanceTolerance)
		|| Travel.Distance < -0.05 || Travel.Lateral > 0.5)
	{
		Finish(false, TEXT("movement_passed_sweep"));
		return;
	}
	if (Case == ECase::Open && bActive && !Proof.bExposed)
	{
		ApplyContactDamage(Exposure);
		Proof.bExposed = FMath::IsNearlyEqual(Hp, EvadeProofStartingHealth - Exposure, 0.025f);
		if (!Proof.bExposed)
		{
			Finish(false, TEXT("damage_rejected_during_evade"));
		}
	}
	if (bActive || Proof.bFinished || Now - Travel.PressedAt < 0.24f)
	{
		return;
	}
	if (Case == ECase::Blocked)
	{
		Finish(!Travel.bSawActive && Travel.InitialCooldown <= KINDA_SMALL_NUMBER && Hp == EvadeProofStartingHealth,
			TEXT("insufficient_clearance"));
		return;
	}
	if (!Travel.bSawActive || !FMath::IsNearlyEqual(Travel.Distance, ExpectedDistance, double(DistanceTolerance)))
	{
		Finish(false, TEXT("wrong_traverse"));
		return;
	}
	if (bRearmed)
	{
		Proof.bRecovered = true;
		Finish(Hp == EvadeProofStartingHealth, TEXT("repeat_rejected_then_rearmed"));
		return;
	}
	if (Case == ECase::Cooldown)
	{
		Proof.RepeatAt = At;
		Proof.RepeatCooldown = Cooldown;
		PressEvadeAlongLane();
		Proof.Stage = EStage::RepeatPress;
		return;
	}
	const bool bPass = Case == ECase::Open
		? Proof.bExposed && Travel.Duration >= 0.13f && Travel.Duration <= 0.23f
			&& Travel.InitialCooldown >= 1.53f && Travel.InitialCooldown <= 1.61f
		: Hp == EvadeProofStartingHealth;
	Finish(bPass, Case == ECase::Open ? TEXT("full_step_takes_damage") : TEXT("thin_wall_stopped_step"));
}
