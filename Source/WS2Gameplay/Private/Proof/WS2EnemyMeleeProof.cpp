#include "WS2Crowd.h"

#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2EnemyMelee.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2EnemyMeleeProof, Log, All);

namespace
{
	enum class EProofMove : uint8 { Hold, Evade, Stun };

	struct FProofCase
	{
		const TCHAR* Name;
		const TCHAR* EnemyId;
		EWS2MeleeKind Kind;
		EProofMove Move;
		float Windup;
		float HalfWidth;
		float Length;
	};

	constexpr FProofCase RunnerHold = {TEXT("runner_hold"), TEXT("runner"), EWS2MeleeKind::Runner, EProofMove::Hold, 0.29f, 12.f, 55.f};
	constexpr FProofCase WalkerHold = {TEXT("walker_hold"), TEXT("walker"), EWS2MeleeKind::Walker, EProofMove::Hold, 0.52f, 23.f, 24.f};
	constexpr FProofCase MeleeCases[] =
	{
		RunnerHold,
		{TEXT("runner_evade"), TEXT("runner"), EWS2MeleeKind::Runner, EProofMove::Evade, 0.29f, 12.f, 55.f},
		WalkerHold,
		{TEXT("walker_stun"), TEXT("walker"), EWS2MeleeKind::Walker, EProofMove::Stun, 0.52f, 23.f, 24.f},
	};
	constexpr FProofCase LegacyCases[] = {RunnerHold, WalkerHold};
	constexpr float StartingHealth = 80.f;
	constexpr float ObservationAfterImpact = 0.22f;
	constexpr float TimingTolerance = 0.075f;
	constexpr float EvasionDistance = 145.f;
	constexpr double FacingNudge = 3.0;

	struct FProofFacingNudge
	{
		AWS2Arena::FBlock Block;
		FVector2D Before = FVector2D::ZeroVector;
		FVector2D Side = FVector2D::ZeroVector;
		int32 Index = INDEX_NONE;
	};

	struct FProofProgress
	{
		TWeakObjectPtr<AWS2Crowd> Owner;
		TWeakObjectPtr<AWS2PlayerPawn> Pawn;
		int32 CaseIndex = 0;
		int32 EnemySlot = INDEX_NONE;
		int32 DamageEvents = 0;
		float WarmUntil = -1.f;
		float StartAt = 0.f;
		float LastHp = StartingHealth;
		float Damage = 0.f;
		float FirstHitAt = -1.f;
		float CueSeenAt = -1.f;
		float CueGoneAt = -1.f;
		FVector2D PawnAt = FVector2D::ZeroVector;
		FWS2MeleeCue SeenCue;
		FProofFacingNudge Facing;
		bool bMoveApplied = false;
		bool bShot = false;
		bool bFinished = false;
	};

	void WriteMeleeProof(const FString& Line)
	{
		UE_LOG(LogWS2EnemyMeleeProof, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	}

	bool IsProofOpen(const AWS2Arena& Arena, const FVector2D& Position, float Radius)
	{
		FVector2D Resolved = Position;
		return !Arena.ResolveCircle(Resolved, Radius) && Arena.GetPoisonDpsAt(Position) <= 0.f;
	}

	bool FindProofLane(const AWS2Arena& Arena, float PlayerRadius, float EnemyRadius, FVector2D& Player, FVector2D& Enemy)
	{
		const FVector2D Extent = Arena.GetExtent();
		const FVector2D Directions[] = {FVector2D(1.0, 0.0), FVector2D(0.0, 1.0), FVector2D(-1.0, 0.0), FVector2D(0.0, -1.0)};
		const float StartGap = PlayerRadius + EnemyRadius - 4.f;
		for (const double Y : {0.50, 0.34, 0.66, 0.22, 0.78})
		{
			for (const double X : {0.50, 0.66, 0.34, 0.79, 0.21})
			{
				const FVector2D PlayerPoint(Extent.X * X, Extent.Y * Y);
				if (!IsProofOpen(Arena, PlayerPoint, PlayerRadius))
				{
					continue;
				}
				for (const FVector2D& Direction : Directions)
				{
					const FVector2D EnemyPoint = PlayerPoint - Direction * StartGap;
					const FVector2D Lateral(-Direction.Y, Direction.X);
					if (IsProofOpen(Arena, EnemyPoint, EnemyRadius)
						&& IsProofOpen(Arena, EnemyPoint - Direction * 9.f, EnemyRadius)
						&& (IsProofOpen(Arena, PlayerPoint + Lateral * EvasionDistance, PlayerRadius)
							|| IsProofOpen(Arena, PlayerPoint - Lateral * EvasionDistance, PlayerRadius)))
					{
						Player = PlayerPoint;
						Enemy = EnemyPoint;
						return true;
					}
				}
			}
		}
		return false;
	}

	double ProofDistanceToCue(const FWS2MeleeCue& Cue, const FVector2D& Position)
	{
		const FVector2D Along = Cue.End - Cue.Start;
		const double SizeSquared = Along.SizeSquared();
		const double Ratio = SizeSquared > 0.0
			? FMath::Clamp(FVector2D::DotProduct(Position - Cue.Start, Along) / SizeSquared, 0.0, 1.0) : 0.0;
		return FVector2D::Distance(Position, Cue.Start + Along * Ratio);
	}

	bool FindEvadePoint(const AWS2Arena& Arena, const FWS2MeleeCue& Cue,
		const FVector2D& From, float PlayerRadius, FVector2D& To)
	{
		const FVector2D Direction = (Cue.End - Cue.Start).GetSafeNormal();
		const FVector2D Side(-Direction.Y, Direction.X);
		for (const double Sign : {1.0, -1.0})
		{
			const FVector2D Candidate = From + Side * (Sign * EvasionDistance);
			if (IsProofOpen(Arena, Candidate, PlayerRadius)
				&& ProofDistanceToCue(Cue, Candidate) > Cue.HalfWidth + PlayerRadius + 16.f)
			{
				To = Candidate;
				return true;
			}
		}
		return false;
	}

	void MoveMeleeProofPawn(const AWS2Arena& Arena, AWS2PlayerPawn& Pawn, const FVector2D& Position)
	{
		const FVector2D World = Arena.ArenaToWorld(Position);
		Pawn.SetActorLocation(FVector(World, Pawn.GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	}

	bool SameCue(const FWS2MeleeCue& A, const FWS2MeleeCue& B)
	{
		return A.Kind == B.Kind && A.Serial == B.Serial && A.Start.Equals(B.Start, 0.01)
			&& A.End.Equals(B.End, 0.01) && FMath::IsNearlyEqual(A.HalfWidth, B.HalfWidth, 0.01f)
			&& FMath::IsNearlyEqual(A.ResolveAt, B.ResolveAt, 0.001f)
			&& FMath::IsNearlyEqual(A.StartedAt, B.StartedAt, 0.001f);
	}

	bool RemoveFacingBlock(AWS2Arena& Arena, FProofFacingNudge& Nudge)
	{
		if (!Arena.Blocks.IsValidIndex(Nudge.Index) || Nudge.Index != Arena.Blocks.Num() - 1)
		{
			return false;
		}
		const AWS2Arena::FBlock& Block = Arena.Blocks[Nudge.Index];
		if (Block.Min != Nudge.Block.Min || Block.Max != Nudge.Block.Max
			|| Block.Visual || Block.MovingWall != INDEX_NONE || Block.bCover)
		{
			return false;
		}
		Arena.Blocks.RemoveAt(Nudge.Index, 1, EAllowShrinking::No);
		Nudge.Index = INDEX_NONE;
		return true;
	}

	bool AddFacingBlock(AWS2Arena& Arena, const FWS2MeleeCue& Cue, const FVector2D& EnemyPos,
		float EnemyRadius, const AWS2PlayerPawn& Target, FProofFacingNudge& Nudge)
	{
		const FVector2D Along = (Cue.End - Cue.Start).GetSafeNormal();
		Nudge.Before = EnemyPos;
		Nudge.Side = FVector2D(-Along.Y, Along.X);
		const FVector2D Near = EnemyPos - Nudge.Side * (EnemyRadius - FacingNudge);
		const FVector2D A = Near + Along * 4.0;
		const FVector2D B = Near - Along * 4.0 - Nudge.Side * 15.0;
		Nudge.Block.Min = FVector2D(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y));
		Nudge.Block.Max = FVector2D(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y));
		Nudge.Index = Arena.Blocks.Add(Nudge.Block);

		FVector2D NextPosition = EnemyPos;
		Arena.ResolveCircle(NextPosition, EnemyRadius);
		const FVector2D TargetPos = Target.GetArenaPos();
		const bool bReady = NextPosition.Equals(EnemyPos + Nudge.Side * FacingNudge, 0.05)
			&& IsProofOpen(Arena, TargetPos, Target.GetRadius())
			&& WS2EnemyMelee::IsClear(Arena, Cue.Start, Cue.End)
			&& WS2EnemyMelee::IsClear(Arena, EnemyPos, TargetPos);
		if (!bReady)
		{
			RemoveFacingBlock(Arena, Nudge);
		}
		return bReady;
	}
}

void AWS2Crowd::StepEnemyMeleeProof(float Dt)
{
	static const bool bEnabled = []
	{
		int32 Request = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2meleeproof="), Request) && Request == 1;
	}();
	if (!bEnabled || GetNetMode() != NM_Standalone || !Arena || !GameMode || !GameMode->IsRunStarted())
	{
		return;
	}

	static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacymelee"));
	static const bool bFacingProof = []
	{
		int32 Request = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2meleefacingproof="), Request) && Request == 1;
	}();
	static const FString ShotStem = []
	{
		FString Path;
		FParse::Value(FCommandLine::Get(), TEXT("ws2meleeproofshot="), Path);
		return Path;
	}();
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

	const TCHAR* Mode = bLegacy ? TEXT("legacy") : TEXT("candidate");
	const int32 CaseCount = bLegacy ? UE_ARRAY_COUNT(LegacyCases) : UE_ARRAY_COUNT(MeleeCases);
	const FProofCase& Case = (bLegacy ? LegacyCases : MeleeCases)[Fixture.CaseIndex];
	const float Now = GetWorld()->GetTimeSeconds();
	AWS2PlayerPawn* Target = Fixture.Pawn.Get();
	auto FinishCase = [&](bool bPass, const TCHAR* Reason)
	{
		if (Fixture.Facing.Index != INDEX_NONE)
		{
			RemoveFacingBlock(*Arena, Fixture.Facing);
		}
		const float FirstHit = Fixture.FirstHitAt < 0.f ? -1.f : Fixture.FirstHitAt - Fixture.StartAt;
		const float Lead = Fixture.CueSeenAt < 0.f ? -1.f : Fixture.SeenCue.ResolveAt - Fixture.CueSeenAt;
		WriteMeleeProof(FString::Printf(
			TEXT("MELEE PROOF RESULT mode=%s case=%s kind=%s result=%s hpBefore=%.3f hpAfter=%.3f damageEvents=%d firstHit=%.4f lead=%.4f expectedDamage=%.3f serial=%d shot=%d reason=%s"),
			Mode, Case.Name, Case.EnemyId, bPass ? TEXT("PASS") : TEXT("FAIL"), StartingHealth, Target ? Target->Hp : -1.f,
			Fixture.DamageEvents, FirstHit, Lead, Fixture.Damage, Fixture.SeenCue.Serial, Fixture.bShot ? 1 : 0, Reason));
		ClearAll();
		if (bPass)
		{
			++Fixture.CaseIndex;
		}
		if (!bPass || Fixture.CaseIndex == CaseCount)
		{
			WriteMeleeProof(FString::Printf(TEXT("MELEE PROOF SUMMARY mode=%s cases=%d result=%s"),
				Mode, Fixture.CaseIndex, bPass ? TEXT("PASS") : TEXT("FAIL")));
			Fixture.bFinished = true;
			return;
		}
		Fixture.EnemySlot = INDEX_NONE;
		Fixture.DamageEvents = 0;
		Fixture.LastHp = StartingHealth;
		Fixture.FirstHitAt = -1.f;
		Fixture.CueSeenAt = -1.f;
		Fixture.CueGoneAt = -1.f;
		Fixture.SeenCue = FWS2MeleeCue{};
		Fixture.bMoveApplied = false;
		Fixture.bShot = false;
	};

	if (!Target)
	{
		UWS2WaveDirector* Director = GameMode->GetDirector();
		Target = NearestPlayer(Arena->GetCenter());
		if (!Director || !Director->IsWaveActive() || !Target)
		{
			return;
		}
		if (Target->bDown || Target->bInvulnerable || Target->MaxHp < StartingHealth
			|| Target->DodgePct != 0.f || Target->HpRegen != 0.f || Target->Armor != 0.f)
		{
			FinishCase(false, TEXT("requires_vulnerable_pawn_without_dodge_regen_armor"));
			return;
		}
		Director->SetComponentTickEnabled(false);
		ClearAll();
		TInlineComponentArray<UWS2WeaponComponent*> Weapons(Target);
		for (UWS2WeaponComponent* Weapon : Weapons)
		{
			Weapon->SetComponentTickEnabled(false);
		}
		Target->SetActorTickEnabled(false);
		Fixture.Pawn = Target;
		Fixture.WarmUntil = Now + 0.55f;
	}
	if (Now < Fixture.WarmUntil)
	{
		return;
	}

	if (Fixture.EnemySlot == INDEX_NONE)
	{
		const WS2::FEnemyDef* Def = WS2::FDatabase::Get().FindEnemy(Case.EnemyId);
		FVector2D EnemyAt;
		if (!Def || !FindProofLane(*Arena, Target->GetRadius(), Def->Radius, Fixture.PawnAt, EnemyAt))
		{
			FinishCase(false, TEXT("no_clear_lane"));
			return;
		}
		Target->Hp = StartingHealth;
		MoveMeleeProofPawn(*Arena, *Target, Fixture.PawnAt);
		Fixture.EnemySlot = SpawnEnemy(*Def, EnemyAt, false, true);
		if (!Enemies.IsValidIndex(Fixture.EnemySlot))
		{
			FinishCase(false, TEXT("spawn_failed"));
			return;
		}
		Fixture.Damage = Enemies[Fixture.EnemySlot].Damage;
		Fixture.StartAt = Now;
		WriteMeleeProof(FString::Printf(
			TEXT("MELEE PROOF START mode=%s case=%s kind=%s hp=%.3f gap=%.3f at=%.4f px=%.3f py=%.3f ex=%.3f ey=%.3f"),
			Mode, Case.Name, Case.EnemyId, Target->Hp, FVector2D::Distance(EnemyAt, Fixture.PawnAt), Now,
			Fixture.PawnAt.X, Fixture.PawnAt.Y, EnemyAt.X, EnemyAt.Y));
		return;
	}

	if (!Enemies.IsValidIndex(Fixture.EnemySlot) || !Enemies[Fixture.EnemySlot].bAlive || AliveCount != 1
		|| Target->bDown || Target->bInvulnerable || !Target->GetArenaPos().Equals(Fixture.PawnAt, 0.05))
	{
		FinishCase(false, TEXT("fixture_changed"));
		return;
	}
	if (Target->Hp < Fixture.LastHp - KINDA_SMALL_NUMBER)
	{
		++Fixture.DamageEvents;
		if (Fixture.FirstHitAt < 0.f)
		{
			Fixture.FirstHitAt = Now;
		}
	}
	Fixture.LastHp = Target->Hp;

	if (Fixture.Facing.Index != INDEX_NONE)
	{
		const FEnemy& Enemy = Enemies[Fixture.EnemySlot];
		const FVector2D Along = (Fixture.SeenCue.End - Fixture.SeenCue.Start).GetSafeNormal();
		const float LockedYaw = FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X));
		const double Drift = FVector2D::DotProduct(Enemy.Pos - Fixture.Facing.Before, Fixture.Facing.Side);
		const float YawError = FMath::Abs(FMath::FindDeltaAngleDegrees(LockedYaw, Enemy.VisualYaw));
		const bool bRemoved = RemoveFacingBlock(*Arena, Fixture.Facing);
		const bool bPass = bRemoved && Drift > 1.0 && Drift < 5.0 && YawError < 0.05f
			&& MeleeCues.Num() == 1 && SameCue(MeleeCues[0], Fixture.SeenCue);
		WriteMeleeProof(FString::Printf(TEXT("MELEE FACING result=%s drift=%.3f yawError=%.3f serial=%d"),
			bPass ? TEXT("PASS") : TEXT("FAIL"), Drift, YawError, Fixture.SeenCue.Serial));
		if (!bPass)
		{
			FinishCase(false, TEXT("facing_changed_while_nudged"));
			return;
		}
	}

	if (bLegacy)
	{
		const bool bImmediate = MeleeCues.IsEmpty() && Fixture.DamageEvents == 1
			&& Now - Fixture.StartAt <= Dt + TimingTolerance
			&& FMath::IsNearlyEqual(StartingHealth - Target->Hp, Fixture.Damage * Dt * 1.8f, 0.025f);
		FinishCase(bImmediate, bImmediate ? TEXT("overlap_damage_first_tick") : TEXT("legacy_overlap_did_not_damage"));
		return;
	}

	if (MeleeCues.Num() > 1 || Now > Fixture.StartAt + 2.5f)
	{
		FinishCase(false, TEXT("cue_count_or_timeout"));
		return;
	}
	if (Fixture.CueSeenAt < 0.f)
	{
		if (Fixture.DamageEvents != 0)
		{
			FinishCase(false, TEXT("damage_before_warning"));
			return;
		}
		if (MeleeCues.IsEmpty())
		{
			return;
		}
		const FWS2MeleeCue& Cue = MeleeCues[0];
		const double Length = FVector2D::Distance(Cue.Start, Cue.End);
		const float Lead = Cue.ResolveAt - Now;
		const double Distance = ProofDistanceToCue(Cue, Target->GetArenaPos());
		if (Cue.Serial <= 0 || Cue.Kind != Case.Kind || Lead <= 0.16f || Cue.StartedAt > Now
			|| !FMath::IsNearlyEqual(Cue.ResolveAt - Cue.StartedAt, Case.Windup, 0.015f)
			|| !FMath::IsNearlyEqual(Cue.HalfWidth, Case.HalfWidth, 0.05f)
			|| !FMath::IsNearlyEqual(Length, static_cast<double>(Case.Length), 0.15)
			|| Distance > Cue.HalfWidth + Target->GetRadius())
		{
			FinishCase(false, TEXT("invalid_warning_geometry_or_timing"));
			return;
		}
		Fixture.CueSeenAt = Now;
		Fixture.SeenCue = Cue;
		WriteMeleeProof(FString::Printf(
			TEXT("MELEE PROOF CUE mode=%s case=%s kind=%s serial=%d lead=%.4f due=%.4f begun=%.4f halfWidth=%.2f length=%.2f"),
			Mode, Case.Name, Case.EnemyId, Cue.Serial, Lead, Cue.ResolveAt, Cue.StartedAt, Cue.HalfWidth, Length));
		if (bFacingProof && Fixture.CaseIndex == 0)
		{
			const FEnemy& Enemy = Enemies[Fixture.EnemySlot];
			if (!AddFacingBlock(*Arena, Cue, Enemy.Pos, Enemy.Radius, *Target, Fixture.Facing))
			{
				WriteMeleeProof(TEXT("MELEE FACING result=FAIL drift=0.000 yawError=-1.000 reason=fixture_geometry"));
				FinishCase(false, TEXT("invalid_facing_nudge_geometry"));
				return;
			}
		}
	}

	const FWS2MeleeCue& Cue = Fixture.SeenCue;
	if (MeleeCues.IsEmpty())
	{
		if (Fixture.CueGoneAt < 0.f)
		{
			Fixture.CueGoneAt = Now;
		}
	}
	else if (!SameCue(Cue, MeleeCues[0]))
	{
		FinishCase(false, TEXT("warning_retargeted_or_replaced"));
		return;
	}

	if (Case.Move != EProofMove::Hold && !Fixture.bMoveApplied && Now >= Fixture.CueSeenAt + 0.045f)
	{
		if (Fixture.CueGoneAt >= 0.f || Cue.ResolveAt - Now < 0.075f)
		{
			FinishCase(false, TEXT("intervention_window_missing"));
			return;
		}
		if (Case.Move == EProofMove::Evade)
		{
			FVector2D Escape;
			if (!FindEvadePoint(*Arena, Cue, Fixture.PawnAt, Target->GetRadius(), Escape))
			{
				FinishCase(false, TEXT("no_clear_evade_position"));
				return;
			}
			MoveMeleeProofPawn(*Arena, *Target, Escape);
			Fixture.PawnAt = Escape;
		}
		else
		{
			Enemies[Fixture.EnemySlot].AbilityStunTime = 1.2f;
		}
		Fixture.bMoveApplied = true;
		WriteMeleeProof(FString::Printf(TEXT("MELEE PROOF REACTION mode=%s case=%s serial=%d action=%s lead=%.4f clearance=%.2f"),
			Mode, Case.Name, Cue.Serial, Case.Move == EProofMove::Evade ? TEXT("evade") : TEXT("stun"),
			Cue.ResolveAt - Now, ProofDistanceToCue(Cue, Target->GetArenaPos()) - Cue.HalfWidth - Target->GetRadius()));
	}

	if (!ShotStem.IsEmpty() && Case.Move == EProofMove::Hold && !Fixture.bShot
		&& Fixture.CueGoneAt < 0.f && Now >= Fixture.CueSeenAt + 0.055f && !FScreenshotRequest::IsScreenshotRequested())
	{
		const FString File = FString::Printf(TEXT("%s_%s.png"), *ShotStem, Case.Name);
		FScreenshotRequest::RequestScreenshot(File, true, false);
		Fixture.bShot = true;
		WriteMeleeProof(FString::Printf(TEXT("MELEE PROOF SHOT mode=%s case=%s serial=%d lead=%.4f"), Mode, Case.Name,
			Cue.Serial, Cue.ResolveAt - Now));
	}

	if (Fixture.FirstHitAt >= 0.f && Fixture.FirstHitAt < Cue.ResolveAt)
	{
		FinishCase(false, TEXT("damage_before_resolve_time"));
		return;
	}
	if (Now < Cue.ResolveAt + ObservationAfterImpact)
	{
		return;
	}

	const bool bStun = Case.Move == EProofMove::Stun;
	const bool bHold = Case.Move == EProofMove::Hold;
	const bool bVanishedOnTime = Fixture.CueGoneAt >= 0.f
		&& (bStun ? Fixture.CueGoneAt + TimingTolerance < Cue.ResolveAt
			: FMath::IsNearlyEqual(Fixture.CueGoneAt, Cue.ResolveAt, TimingTolerance));
	const bool bHealthCorrect = bHold
		? Fixture.DamageEvents == 1 && FMath::IsNearlyEqual(StartingHealth - Target->Hp, Fixture.Damage, 0.025f)
			&& FMath::IsNearlyEqual(Fixture.FirstHitAt, Cue.ResolveAt, TimingTolerance)
		: Fixture.bMoveApplied && Fixture.DamageEvents == 0 && FMath::IsNearlyEqual(Target->Hp, StartingHealth, 0.005f);
	const bool bPass = bVanishedOnTime && bHealthCorrect;
	FinishCase(bPass, !bVanishedOnTime ? TEXT("warning_lifetime_mismatch") : !bHealthCorrect
		? TEXT("actual_health_mismatch") : bHold ? TEXT("single_timed_hit") : bStun ? TEXT("stun_cancel") : TEXT("evade_miss"));
}
