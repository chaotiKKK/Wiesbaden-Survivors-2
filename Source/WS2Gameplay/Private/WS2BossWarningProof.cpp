#include "WS2Crowd.h"

#include "Algo/Count.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2BossProof, Log, All);

namespace
{
	struct FBossProofOptions
	{
		bool bMatrix = false;
		bool bCharge = false;
		FString Demo;
		float DemoDelay = -1.f;
		float DemoOffsetX = 315.f;

		FBossProofOptions()
		{
			int32 MatrixValue = 0;
			bMatrix = FParse::Value(FCommandLine::Get(), TEXT("ws2bosswarningmatrix="), MatrixValue) && MatrixValue > 0;
			int32 ChargeValue = 0;
			bCharge = FParse::Value(FCommandLine::Get(), TEXT("ws2bosswarningchargeproof="), ChargeValue) && ChargeValue > 0;
			FParse::Value(FCommandLine::Get(), TEXT("ws2bosswarningdemo="), Demo);
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2bosswarningdemodelay="), DemoDelay) && !FMath::IsFinite(DemoDelay))
			{
				DemoDelay = -1.f;
			}
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2bosswarningdemooffsetx="), DemoOffsetX)
				&& !FMath::IsFinite(DemoOffsetX))
			{
				DemoOffsetX = 315.f;
			}
		}
	};

	constexpr float CaseTimeout = 4.f;
	constexpr float AbortObservation = 0.12f;

	void WriteBossProof(const FString& Marker)
	{
		UE_LOG(LogWS2BossProof, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
	}

	bool FindChargeProofLane(const AWS2Arena& Arena, float Radius, FVector2D& OutOrigin, FVector2D& OutTarget)
	{
		const FVector2D Extent = Arena.GetExtent();
		const FVector2D Directions[] = {FVector2D(1., 0.), FVector2D(-1., 0.), FVector2D(0., 1.), FVector2D(0., -1.)};
		// Prefer central lanes and verify the full run-up at the same step size
		// as the production boss sweep.
		for (const double Y : {0.50, 0.30, 0.70})
		{
			for (const double X : {0.50, 0.30, 0.70})
			{
				const FVector2D Origin(Extent.X * X, Extent.Y * Y);
				for (const FVector2D& Dir : Directions)
				{
					bool bClear = true;
					for (int32 Offset = 0; Offset <= 360; Offset += 12)
					{
						const FVector2D Point = Origin + Dir * Offset;
						FVector2D Resolved = Point;
						if (Arena.ResolveCircle(Resolved, Radius) || Arena.GetPoisonDpsAt(Point) > 0.f)
						{
							bClear = false;
							break;
						}
					}
					if (bClear)
					{
						OutOrigin = Origin;
						OutTarget = Origin + Dir * 360.0;
						return true;
					}
				}
			}
		}
		return false;
	}

	void MoveProofPawn(const AWS2Arena& Arena, AWS2PlayerPawn& Pawn, const FVector2D& Position)
	{
		const FVector2D World = Arena.ArenaToWorld(Position);
		Pawn.SetActorLocation(FVector(World.X, World.Y, Pawn.GetActorLocation().Z));
	}
}

void AWS2Crowd::StepBossWarningProof()
{
	static const FBossProofOptions Options;
	const bool bSolo = GetNetMode() == NM_Standalone;
	const bool bMatrix = Options.bMatrix && bSolo;
	const bool bCharge = Options.bCharge && bSolo && !bMatrix;
	if (bBossProofComplete || (!bMatrix && !bCharge && Options.Demo.IsEmpty()) || !Arena || !GameMode || !GameMode->IsRunStarted())
	{
		return;
	}

	if (bBossProofAwaitingClockReturn)
	{
		const AWS2GameState* Replicated = GameMode->GetNetState();
		const float WaitNow = GetWorld()->GetTimeSeconds();
		if (Replicated && Replicated->WaveClock.Mode == EWS2WaveClockMode::Timed)
		{
			WriteBossProof(FString::Printf(
				TEXT("BOSS WARNING MATRIX RESULT result=PASS phases=%d aborts=%d reason=complete clockBossTicks=%d clockReturn=1"),
				BossProofReportedPhases, BossProofReportedAborts, BossProofClockBossTicks));
			bBossProofAwaitingClockReturn = false;
			bBossProofComplete = true;
			if (UWS2WaveDirector* Director = GameMode->GetDirector()) Director->SetComponentTickEnabled(true);
			return;
		}
		if (WaitNow > BossProofClockReturnDeadline)
		{
			WriteBossProof(FString::Printf(
				TEXT("BOSS WARNING MATRIX RESULT result=FAIL phases=%d aborts=%d reason=clock_did_not_return_to_timed clockBossTicks=%d clockReturn=0"),
				BossProofReportedPhases, BossProofReportedAborts, BossProofClockBossTicks));
			bBossProofAwaitingClockReturn = false;
			bBossProofComplete = true;
			if (UWS2WaveDirector* Director = GameMode->GetDirector()) Director->SetComponentTickEnabled(true);
			return;
		}
		return;
	}

	UWS2WaveDirector* Director = GameMode->GetDirector();
	if (!Director || !Director->IsWaveActive())
	{
		return;
	}

	AWS2PlayerPawn* Target = NearestPlayer(Arena->GetCenter());
	if (!IsValid(Target))
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Enemies.IsValidIndex(BossProofSlot) && Enemies[BossProofSlot].bAlive)
	{
		const AWS2GameState* Replicated = GameMode->GetNetState();
		if (Replicated && Replicated->WaveClock.Mode == EWS2WaveClockMode::Boss)
		{
			++BossProofClockBossTicks;
		}
	}
	const TArray<WS2::FBossDef>& Bosses = WS2::FDatabase::Get().Bosses;

	// A real spawned boss enters its selected phase via UpdateBoss's HP thresholds.
	auto SpawnFixture = [&](const WS2::FBossDef& Boss, int32 PhaseIndex)
	{
		const float OffsetX = bMatrix ? 315.f : FMath::Clamp(Options.DemoOffsetX, -850.f, 850.f);
		const FVector2D At = Target->GetArenaPos() + FVector2D(OffsetX, -135.f);
		BossProofSlot = SpawnBoss(Boss, At, 1.f);
		if (!Enemies.IsValidIndex(BossProofSlot))
		{
			return false;
		}
		FEnemy& Enemy = Enemies[BossProofSlot];
		if (PhaseIndex > 0)
		{
			const float Upper = Boss.Phases[PhaseIndex].At;
			const float Lower = Boss.Phases.IsValidIndex(PhaseIndex + 1) ? Boss.Phases[PhaseIndex + 1].At : 0.f;
			Enemy.Hp = Enemy.MaxHp * (Upper + Lower) * 0.5f;
		}
		Enemy.FireTimer = 0.15f;
		return true;
	};

	if (bCharge)
	{
		auto FinishCharge = [&](bool bPassed, const TCHAR* Reason)
		{
			WriteBossProof(FString::Printf(
				TEXT("BOSS WARNING CHARGE PROOF result=%s serial=%d victims=%d hpBefore=%d hpAfter=%.3f reason=%s"),
				bPassed ? TEXT("PASS") : TEXT("FAIL"), BossProofObservedSerial, BossProofCase, BossProofAttackBaseline,
				Target->Hp, Reason));
			ClearAll();
			BossRuntimes.Reset();
			Director->SetComponentTickEnabled(true);
			bBossProofComplete = true;
		};

		if (BossProofSlot == INDEX_NONE)
		{
			if (Target->bInvulnerable || Target->DodgePct != 0.f || Target->HpRegen != 0.f)
			{
				FinishCharge(false, TEXT("requires_vulnerable_pawn_without_dodge_or_regen"));
				return;
			}

			const WS2::FBossDef* Boss = Bosses.FindByPredicate([](const WS2::FBossDef& Row) { return Row.Id == TEXT("kurhaus"); });
			FVector2D Origin;
			FVector2D FarTarget;
			if (!Boss || Boss->Phases.Num() < 3 || !FindChargeProofLane(*Arena, FMath::Max(Boss->Radius, Target->GetRadius()), Origin, FarTarget))
			{
				FinishCharge(false, TEXT("no_open_charge_lane"));
				return;
			}
			Director->SetComponentTickEnabled(false);
			ClearAll();
			BossRuntimes.Reset();
			MoveProofPawn(*Arena, *Target, FarTarget);
			BossProofSlot = SpawnBoss(*Boss, Origin, 1.f);
			if (!Enemies.IsValidIndex(BossProofSlot))
			{
				FinishCharge(false, TEXT("spawn_failed"));
				return;
			}
			FEnemy& Enemy = Enemies[BossProofSlot];
			Enemy.Hp = Enemy.MaxHp * (Boss->Phases[1].At + Boss->Phases[2].At) * 0.5f;
			BossProofStageAt = Now + CaseTimeout;
			return;
		}

		if (!Enemies.IsValidIndex(BossProofSlot) || !Enemies[BossProofSlot].bAlive || Now > BossProofStageAt)
		{
			FinishCharge(false, TEXT("charge_timeout"));
			return;
		}
		FEnemy& Enemy = Enemies[BossProofSlot];
		if (BossProofObservedSerial == 0 && Enemy.BossAttack.IsValid())
		{
			const FBossAttackPlan& Plan = *Enemy.BossAttack;
			const FVector2D Delta = Plan.ChargeEnd - Plan.Origin;
			if (Plan.Warning.Pattern != FName(TEXT("charge")) || Plan.Warning.ImpactTime <= Now || Delta.Size() < 210.0)
			{
				FinishCharge(false, TEXT("invalid_locked_lane"));
				return;
			}
			const FVector2D Contact = Plan.Origin + Delta.GetSafeNormal() * 115.0;
			FVector2D Resolved = Contact;
			if (Arena->ResolveCircle(Resolved, Target->GetRadius()))
			{
				FinishCharge(false, TEXT("blocked_contact"));
				return;
			}
			BossProofObservedSerial = Plan.Warning.Serial;
			BossProofAttackBaseline = FMath::FloorToInt(FMath::Min(Target->MaxHp, 80.f));
			Target->Hp = static_cast<float>(BossProofAttackBaseline);
			MoveProofPawn(*Arena, *Target, Contact);
			return;
		}

		if (Enemy.ActiveBossCharge.IsValid() && Enemy.ActiveBossCharge->Warning.Serial == BossProofObservedSerial)
		{
			const auto& Victims = Enemy.ActiveBossCharge->ChargeVictims;
			if (Victims.Num() == 1 && Victims.Contains(TWeakObjectPtr<AWS2PlayerPawn>(Target)))
			{
				BossProofCase = 1;
			}
		}
		else if (BossProofCase == 1)
		{
			const bool bDamage = Target->Hp < BossProofAttackBaseline - KINDA_SMALL_NUMBER && !Target->bDown;
			FinishCharge(bDamage, bDamage ? TEXT("complete") : TEXT("no_pawn_damage"));
		}
		return;
	}

	if (!bMatrix)
	{
		const int32 LivingPlayers = static_cast<int32>(Algo::CountIf(GameMode->GetPlayerPawns(),
			[](const AWS2PlayerPawn* Pawn) { return IsValid(Pawn) && !Pawn->bDown; }));
		if (LivingPlayers < (bSolo ? 1 : 2))
		{
			BossProofStageAt = 0.f;
			return;
		}

		if (BossProofStageAt == 0.f)
		{
			const float Delay = Options.DemoDelay >= 0.f ? Options.DemoDelay : (bSolo ? 1.f : 8.f);
			BossProofStageAt = Now + FMath::Clamp(Delay, 0.01f, 120.f);
		}
		if (Now < BossProofStageAt)
		{
			return;
		}

		bBossProofComplete = true;
		FString BossId;
		FString PhaseText;
		Options.Demo.Split(TEXT(":"), &BossId, &PhaseText);
		const int32 Phase = FCString::Atoi(*PhaseText);
		const WS2::FBossDef* Boss = Bosses.FindByPredicate(
			[&](const WS2::FBossDef& Row) { return Row.Id.Equals(BossId, ESearchCase::CaseSensitive); });
		if (!Boss || Phase < 1 || PhaseText != FString::FromInt(Phase) || !Boss->Phases.IsValidIndex(Phase - 1))
		{
			WriteBossProof(FString::Printf(TEXT("BOSS WARNING DEMO result=FAIL reason=bad_selection value=%s"), *Options.Demo));
			return;
		}

		const bool bSpawned = SpawnFixture(*Boss, Phase - 1);
		WriteBossProof(FString::Printf(TEXT("BOSS WARNING DEMO result=%s boss=%s phase=%d players=%d"),
			bSpawned ? TEXT("PASS") : TEXT("FAIL"), *Boss->Id, Phase, LivingPlayers));
		return;
	}

	// Keep the live wave active while the isolated matrix runs. Regular wave
	// expiry would clear the current fixture and its warning midway through.
	if (BossProofCase == 0 && BossProofSlot == INDEX_NONE)
	{
		Director->SetComponentTickEnabled(false);
	}

	int32 PhaseCount = 0;
	const WS2::FBossDef* Boss = nullptr;
	int32 PhaseIndex = INDEX_NONE;
	for (const WS2::FBossDef& Row : Bosses)
	{
		const int32 Index = BossProofCase - PhaseCount;
		if (Row.Phases.IsValidIndex(Index))
		{
			Boss = &Row;
			PhaseIndex = Index;
		}
		PhaseCount += Row.Phases.Num();
	}

	static const TCHAR* AbortReasons[] = {TEXT("phase"), TEXT("stun"), TEXT("death")};
	const int32 AbortIndex = BossProofCase - PhaseCount;
	constexpr int32 AbortCount = UE_ARRAY_COUNT(AbortReasons);

	auto Finish = [&](const TCHAR* Result, const TCHAR* Reason)
	{
		// A single Boss tick would also satisfy "seen once"; require a sustained
		// boss-phase clock before proving the return to Timed.
		const bool bClockPass = BossProofClockBossTicks >= 100;
		const bool bOriginalPass = FCString::Strcmp(Result, TEXT("PASS")) == 0;
		if (bMatrix && bOriginalPass && bClockPass)
		{
			// The last fixture is gone; prove the replicated clock leaves Boss on
			// the next update instead of only having seen Boss once.
			BossProofReportedPhases = FMath::Min(BossProofCase, PhaseCount);
			BossProofReportedAborts = FMath::Max(0, AbortIndex);
			BossProofClockReturnDeadline = Now + 2.f;
			bBossProofAwaitingClockReturn = true;
			ClearAll();
			BossRuntimes.Reset();
			// Keep the director frozen so the wave cannot expire before Timed shows.
			return;
		}
		WriteBossProof(FString::Printf(TEXT("BOSS WARNING MATRIX RESULT result=%s phases=%d aborts=%d reason=%s clockBossTicks=%d clockReturn=0"),
			(bOriginalPass && bClockPass) ? TEXT("PASS") : TEXT("FAIL"), FMath::Min(BossProofCase, PhaseCount), FMath::Max(0, AbortIndex),
			(bOriginalPass && !bClockPass) ? TEXT("clock_not_boss") : Reason, BossProofClockBossTicks));
		ClearAll();
		BossRuntimes.Reset();
		Director->SetComponentTickEnabled(true);
		bBossProofComplete = true;
	};

	if (PhaseCount == 0)
	{
		Finish(TEXT("FAIL"), TEXT("empty_catalog"));
		return;
	}
	if (AbortIndex >= AbortCount)
	{
		Finish(TEXT("PASS"), TEXT("complete"));
		return;
	}
	const bool bAbortCase = AbortIndex >= 0;
	if (bAbortCase)
	{
		Boss = Bosses.FindByPredicate([](const WS2::FBossDef& Row) { return Row.Id == TEXT("kurhaus"); });
		PhaseIndex = 0;
	}
	if (!Boss || !Boss->Phases.IsValidIndex(PhaseIndex) || (bAbortCase && Boss->Phases.Num() < 2))
	{
		Finish(TEXT("FAIL"), TEXT("invalid_case"));
		return;
	}

	if (BossProofSlot == INDEX_NONE)
	{
		ClearAll();
		BossRuntimes.Reset();
		if (!SpawnFixture(*Boss, PhaseIndex) || BossRuntimes.IsEmpty())
		{
			Finish(TEXT("FAIL"), TEXT("spawn_failed"));
			return;
		}
		BossProofAttackBaseline = BossRuntimes.Last().Attacks;
		BossProofObservedSerial = 0;
		BossProofStageAt = Now + CaseTimeout;
		return;
	}

	if (!Enemies.IsValidIndex(BossProofSlot) || BossRuntimes.IsEmpty())
	{
		Finish(TEXT("FAIL"), TEXT("missing_boss"));
		return;
	}
	FEnemy& Enemy = Enemies[BossProofSlot];
	const int32 Attacks = BossRuntimes.Last().Attacks;
	const bool bWarned = Enemy.BossAttack.IsValid();

	if (BossProofObservedSerial == 0)
	{
		if (!bWarned)
		{
			if (!Enemy.bAlive || Attacks != BossProofAttackBaseline || Now > BossProofStageAt)
			{
				Finish(TEXT("FAIL"), TEXT("missing_warning"));
			}
			return;
		}

		const FWS2BossWarning& Warning = Enemy.BossAttack->Warning;
		if (Enemy.Phase != PhaseIndex || Warning.Pattern != FName(*Boss->Phases[PhaseIndex].Pattern)
			|| Attacks != BossProofAttackBaseline || Warning.ImpactTime <= Now)
		{
			Finish(TEXT("FAIL"), TEXT("wrong_warning"));
			return;
		}

		BossProofObservedSerial = Warning.Serial;
		if (!bAbortCase)
		{
			return;
		}

		BossProofStageAt = Warning.ImpactTime + AbortObservation;
		switch (AbortIndex)
		{
		case 0:
			Enemy.Hp = Enemy.MaxHp * Boss->Phases[1].At * 0.99f;
			break;
		case 1:
			Enemy.AbilityStunTime = 2.f;
			break;
		case 2:
			KillEnemy(BossProofSlot);
			break;
		}
		return;
	}

	if (bAbortCase)
	{
		// Inhibit subsequent attacks through the old release deadline, so a
		// changed attack counter identifies an erroneous fire of the canceled one.
		Enemy.FireTimer = 2.f;
		if (Now < BossProofStageAt)
		{
			return;
		}
		if ((bWarned && Enemy.BossAttack->Warning.Serial == BossProofObservedSerial) || Attacks != BossProofAttackBaseline)
		{
			Finish(TEXT("FAIL"), AbortReasons[AbortIndex]);
			return;
		}

		WriteBossProof(FString::Printf(TEXT("BOSS WARNING MATRIX ABORT case=%s serial=%d before=%d after=%d result=PASS"),
			AbortReasons[AbortIndex], BossProofObservedSerial, BossProofAttackBaseline, Attacks));
	}
	else
	{
		if (Attacks == BossProofAttackBaseline && Now <= BossProofStageAt)
		{
			return;
		}
		if (Attacks != BossProofAttackBaseline + 1 || Enemy.Phase != PhaseIndex)
		{
			Finish(TEXT("FAIL"), TEXT("missing_resolution"));
			return;
		}

		WriteBossProof(FString::Printf(
			TEXT("BOSS WARNING MATRIX CASE index=%d boss=%s phase=%d pattern=%s serial=%d before=%d after=%d result=PASS"),
			BossProofCase + 1, *Boss->Id, PhaseIndex + 1, *Boss->Phases[PhaseIndex].Pattern, BossProofObservedSerial,
			BossProofAttackBaseline, Attacks));
	}

	++BossProofCase;
	BossProofSlot = INDEX_NONE;
}
