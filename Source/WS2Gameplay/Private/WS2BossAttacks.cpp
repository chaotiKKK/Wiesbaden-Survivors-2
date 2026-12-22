#include "WS2Crowd.h"

#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2BossAbilities.h"
#include "WS2BossSignatures.h"
#include "WS2BossPattern.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Boss, Log, All);

namespace
{
	constexpr float ChargeDuration = 0.9f;

	void TraceBossAttack(const FString& Marker)
	{
		UE_LOG(LogWS2Boss, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
	}

	FVector AsWorldPoint(const AWS2Arena& Arena, const FVector2D& Position)
	{
		const FVector2D World = Arena.ArenaToWorld(Position);
		return FVector(World.X, World.Y, 12.f);
	}

	FVector2D ShotEndpoint(const FVector2D& Origin, const FVector2D& Direction, const FVector2D& Extent, float Range)
	{
		double Length = Range;
		if (FMath::Abs(Direction.X) > UE_SMALL_NUMBER)
		{
			const double Edge = Direction.X > 0.0 ? Extent.X : 0.0;
			Length = FMath::Min(Length, (Edge - Origin.X) / Direction.X);
		}
		if (FMath::Abs(Direction.Y) > UE_SMALL_NUMBER)
		{
			const double Edge = Direction.Y > 0.0 ? Extent.Y : 0.0;
			Length = FMath::Min(Length, (Edge - Origin.Y) / Direction.Y);
		}
		return Origin + Direction * FMath::Max(0.0, Length);
	}

	FVector2D TraceChargePath(const AWS2Arena& Arena, const FVector2D& From, const FVector2D& To, float BodyRadius)
	{
		const FVector2D Move = To - From;
		const int32 Segments = FMath::Max(1, FMath::CeilToInt(Move.Size() / 12.0));
		FVector2D Clear = From;
		for (int32 Segment = 1; Segment <= Segments; ++Segment)
		{
			const FVector2D Intended = From + Move * (static_cast<double>(Segment) / Segments);
			FVector2D Resolved = Intended;
			Arena.ResolveCircle(Resolved, BodyRadius);
			if (!Resolved.Equals(Intended, 0.1))
			{
				break;
			}
			Clear = Intended;
		}
		return Clear;
	}

	double DistanceToChargeSquared(const FVector2D& Point, const FVector2D& From, const FVector2D& To)
	{
		const FVector2D Segment = To - From;
		const double LengthSquared = Segment.SizeSquared();
		const double Along = LengthSquared > UE_SMALL_NUMBER
			? FMath::Clamp(FVector2D::DotProduct(Point - From, Segment) / LengthSquared, 0.0, 1.0) : 0.0;
		return FVector2D::DistSquared(Point, From + Segment * Along);
	}
}

void AWS2Crowd::UpdateBoss(FEnemy& Enemy, int32 EnemySlot, float Dt, const FVector2D& PlayerPos)
{
	const auto& Bosses = WS2::FDatabase::Get().Bosses;
	if (!Bosses.IsValidIndex(Enemy.BossIndex) || !Arena)
	{
		return;
	}
	const WS2::FBossDef& Def = Bosses[Enemy.BossIndex];
	if (Enemy.Phase + 1 < Def.Phases.Num()
		&& Enemy.Hp <= Enemy.MaxHp * Def.Phases[Enemy.Phase + 1].At + UE_KINDA_SMALL_NUMBER)
	{
		CancelBossWarning(Enemy, TEXT("phase"));
		Enemy.ActiveBossCharge.Reset();
		++Enemy.Phase;
		const WS2::FBossPhase& NewPhase = Def.Phases[Enemy.Phase];
		if (FBossRuntime* Runtime = BossRuntimes.FindByPredicate([EnemySlot](const FBossRuntime& Entry)
			{ return Entry.EnemySlot == EnemySlot && !Entry.bDefeated; }))
		{
			Runtime->Phase = Enemy.Phase;
			Runtime->PhaseReached.AddUnique(Enemy.Phase);
			Runtime->PhasePatterns.Add(NewPhase.Pattern);
			Runtime->PhaseAbilities.Add(WS2BossAbilities::Parse(NewPhase.Ability));
			Runtime->Hp = Enemy.Hp;
		}
		Enemy.FireTimer = 0.30f;
		BeginBossPhaseAbility(Enemy, Def, Enemy.Phase);
		if (const WS2BossSignatures::FSignature* Signature = WS2BossSignatures::ForBossIndex(Enemy.BossIndex))
		{
			EmitBossSignatureCue(Enemy.BossIndex, 1, Enemy.Phase, Enemy.Pos, Signature->PhaseSeconds);
			PlayBossSignatureSfx(Enemy.BossIndex, Enemy.Pos);
		}
		const FString PhaseLine = FString::Printf(
			TEXT("BOSS PHASE id=%s name=%s phase=%d at=%.0f%% pattern=%s arenaState=%s arenaName=%s addAI=%s ability=%s time=%.3f hp=%.1f maxhp=%.1f"),
			*Def.Id, *Def.Name, Enemy.Phase + 1, NewPhase.At * 100.f,
			*NewPhase.Pattern, *NewPhase.ArenaState, *NewPhase.ArenaName, *NewPhase.AddAI,
			WS2BossAbilities::Key(WS2BossAbilities::Parse(NewPhase.Ability)),
			GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0, Enemy.Hp, Enemy.MaxHp);
		UE_LOG(LogWS2Boss, Display, TEXT("%s"), *PhaseLine);
		WS2PackageTrace::Write(PhaseLine);
	}

	// Keep the phase-ability clock real-time during warnings and charges; it
	// freezes while the boss is stunned (UpdateBoss is not called then).
	if (Enemy.BossAbilityTimer > 0.f)
	{
		Enemy.BossAbilityTimer = FMath::Max(0.f, Enemy.BossAbilityTimer - Dt);
	}

	if (Enemy.ActiveBossCharge.IsValid())
	{
		StepBossCharge(Enemy, Dt);
		Enemy.FireTimer = FMath::Max(0.f, Enemy.FireTimer - Dt);
		return;
	}
	if (Enemy.BossAttack.IsValid())
	{
		const float Now = GetWorld()->GetTimeSeconds();
		if (Now >= Enemy.BossAttack->Warning.ImpactTime)
		{
			ResolveBossWarning(Enemy, EnemySlot, Def, Now);
		}
		return;
	}

	// Abilities cast only in the idle window between telegraphed attacks.
	TryBossAbility(Enemy, EnemySlot, Def, PlayerPos);

	Enemy.FireTimer -= Dt;
	if (Enemy.FireTimer <= 0.f && Def.Phases.IsValidIndex(Enemy.Phase))
	{
		BeginBossWarning(Enemy, Def, PlayerPos);
	}
}

void AWS2Crowd::BeginBossPhaseAbility(FEnemy& Enemy, const WS2::FBossDef& Def, int32 PhaseIndex)
{
	const WS2::FBossPhase* Phase = Def.Phases.IsValidIndex(PhaseIndex) ? &Def.Phases[PhaseIndex] : nullptr;
	const WS2BossAbilities::EAbility Ability = Phase
		? WS2BossAbilities::Parse(Phase->Ability) : WS2BossAbilities::EAbility::None;
	const int32 ClampedPhase = FMath::Clamp(PhaseIndex, 0, 2);
	if (Enemy.Shield > 0.f)
	{
		++Enemy.ShieldBreakSerial;
	}
	Enemy.Shield = 0.f;
	Enemy.MaxShield = 0.f;
	Enemy.BossAbilityTimer = 0.f;
	Enemy.bBossAbilityAnnounced = false;
	if (Ability == WS2BossAbilities::EAbility::Bulwark)
	{
		Enemy.MaxShield = Enemy.MaxHp * WS2BossAbilities::BulwarkMaxFraction(ClampedPhase);
		Enemy.Shield = FMath::Min(Enemy.MaxShield, Enemy.MaxHp * WS2BossAbilities::BulwarkFraction(ClampedPhase));
	}
	if (Ability != WS2BossAbilities::EAbility::None)
	{
		Enemy.BossAbilityTimer = WS2BossAbilities::InitialDelay(Ability, ClampedPhase);
		FBossAbilityAnnouncement Announcement;
		Announcement.Ability = Ability;
		Announcement.PhaseIndex = Enemy.Phase;
		Announcement.bPhaseStart = true;
		PendingBossAbilityAnnouncements.Add(Announcement);
	}
}

bool AWS2Crowd::TryBossAbility(FEnemy& Enemy, int32 EnemySlot, const WS2::FBossDef& Def, const FVector2D& PlayerPos)
{
	if (!Enemy.bAlive || Enemy.BossAbilityTimer > 0.f || !Def.Phases.IsValidIndex(Enemy.Phase) || !Arena)
	{
		return false;
	}
	const WS2::FBossPhase& Phase = Def.Phases[Enemy.Phase];
	const WS2BossAbilities::EAbility Ability = WS2BossAbilities::Parse(Phase.Ability);
	if (Ability == WS2BossAbilities::EAbility::None)
	{
		return false;
	}
	const int32 PhaseIndex = FMath::Clamp(Enemy.Phase, 0, 2);
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	const FVector2D AbilityOrigin = Enemy.Pos;
	if (!Enemy.bBossAbilityAnnounced)
	{
		Enemy.bBossAbilityAnnounced = true;
		PlayDangerSfx(WS2Danger::ForBossAbility(Ability), AsWorldPoint(*Arena, Enemy.Pos));
	}
	FString Detail;
	switch (Ability)
	{
	case WS2BossAbilities::EAbility::Bulwark:
	{
		const float Before = Enemy.Shield;
		Enemy.MaxShield = FMath::Max(Enemy.MaxShield, Enemy.MaxHp * WS2BossAbilities::BulwarkMaxFraction(PhaseIndex));
		Enemy.Shield = FMath::Min(Enemy.MaxShield, Enemy.Shield + Enemy.MaxHp * WS2BossAbilities::BulwarkPulseFraction);
		++Enemy.ShieldPulseSerial;
		Detail = FString::Printf(TEXT("shield=%.1f gained=%.1f maxShield=%.1f"), Enemy.Shield, Enemy.Shield - Before, Enemy.MaxShield);
		break;
	}
	case WS2BossAbilities::EAbility::Mend:
	{
		const float Amount = WS2BossAbilities::MendAmount(Enemy.MaxHp, PhaseIndex);
		const float HpBefore = Enemy.Hp;
		const int32 CuesBefore = HealCues.Num();
		HealEnemiesNear(Enemy.Pos, WS2BossAbilities::MendRadius, Amount);
		Enemy.HealPoseUntil = Now + 1.1;
		Detail = FString::Printf(TEXT("amount=%.1f radius=%.0f bossGain=%.1f cue=%d"),
			Amount, WS2BossAbilities::MendRadius, Enemy.Hp - HpBefore, HealCues.Num() > CuesBefore ? 1 : 0);
		break;
	}
	case WS2BossAbilities::EAbility::Blink:
	{
		const float Distance = WS2BossAbilities::BlinkDistance(PhaseIndex);
		const FVector2D OldPos = Enemy.Pos;
		const int32 Side = (EnemySlot & 1) ? -1 : 1;
		FVector2D Target = OldPos;
		bool bLanded = false;
		for (int32 CandidateIndex = 0; CandidateIndex < WS2BossAbilities::BlinkCandidateCount; ++CandidateIndex)
		{
			FVector2D Candidate = WS2BossAbilities::BlinkTarget(PlayerPos, OldPos, Distance, Side, CandidateIndex);
			Arena->ResolveCircle(Candidate, Enemy.Radius);
			if (WS2BossAbilities::IsSafeBlinkLanding(Candidate, PlayerPos, Distance) &&
				FVector2D::DistSquared(Candidate, OldPos) >= FMath::Square(4.f))
			{
				Target = Candidate;
				bLanded = true;
				break;
			}
		}
		if (!bLanded)
		{
			// Never clamp the jump onto the player: wait and try a safer angle later.
			Enemy.BossAbilityTimer = WS2BossAbilities::BlinkRetryDelay;
			Enemy.bBossAbilityAnnounced = false;
			const FString SkipLine = FString::Printf(
				TEXT("BOSS ABILITY boss=%s phase=%d ability=blink name=%s slot=%d time=%.3f skipped=no_safe_landing from=(%.1f,%.1f) player=(%.1f,%.1f)"),
				*Def.Id, Enemy.Phase + 1, WS2BossAbilities::DisplayName(Ability), EnemySlot, Now,
				OldPos.X, OldPos.Y, PlayerPos.X, PlayerPos.Y);
			UE_LOG(LogWS2Boss, Display, TEXT("%s"), *SkipLine);
			WS2PackageTrace::Write(SkipLine);
			return false;
		}
		Enemy.Pos = Target;
		Enemy.Vel = FVector2D::ZeroVector;
		Enemy.FireTimer = FMath::Max(Enemy.FireTimer, WS2BossAbilities::BlinkFireDelay);
		FaceCityBoss(Enemy, PlayerPos - Enemy.Pos, 360.f);
		Detail = FString::Printf(TEXT("from=(%.1f,%.1f) to=(%.1f,%.1f) moved=%.1f landingDistance=%.1f minLanding=%.1f"),
			OldPos.X, OldPos.Y, Target.X, Target.Y, FVector2D::Distance(OldPos, Target),
			FVector2D::Distance(Target, PlayerPos), WS2BossAbilities::BlinkMinLandingDistance(Distance));
		break;
	}
	case WS2BossAbilities::EAbility::Rally:
	{
		const float Duration = WS2BossAbilities::RallyDuration(PhaseIndex);
		const float Multiplier = WS2BossAbilities::RallyHasteMultiplier(PhaseIndex);
		int32 Affected = 0;
		for (FEnemy& Other : Enemies)
		{
			if (!Other.bAlive || Other.bBoss || Other.Life == Enemy.Life)
			{
				continue;
			}
			if (FVector2D::DistSquared(Other.Pos, Enemy.Pos) > FMath::Square(WS2BossAbilities::RallyRadius + Other.Radius))
			{
				continue;
			}
			++Affected;
			if (Other.HasteTime <= 0.f || Other.HasteMul < Multiplier)
			{
				Other.HasteMul = Multiplier;
			}
			Other.HasteTime = FMath::Max(Other.HasteTime, Duration);
		}
		Detail = FString::Printf(TEXT("radius=%.0f duration=%.2f mult=%.2f affected=%d"),
			WS2BossAbilities::RallyRadius, Duration, Multiplier, Affected);
		break;
	}
	default:
		return false;
	}
	Enemy.BossAbilityTimer = WS2BossAbilities::Cooldown(Ability, PhaseIndex);
	Enemy.bBossAbilityAnnounced = false;
	{
		using namespace WS2Danger;
		const EKind DangerKind = ForBossAbility(Ability);
		FVector2D DangerTarget = AbilityOrigin;
		float DangerRadius = Enemy.Radius + 54.f;
		switch (Ability)
		{
		case WS2BossAbilities::EAbility::Bulwark: DangerRadius = Enemy.Radius + 54.f; break;
		case WS2BossAbilities::EAbility::Mend: DangerRadius = WS2BossAbilities::MendRadius; break;
		case WS2BossAbilities::EAbility::Blink: DangerTarget = Enemy.Pos; DangerRadius = 56.f; break;
		case WS2BossAbilities::EAbility::Rally: DangerRadius = WS2BossAbilities::RallyRadius; break;
		default: break;
		}
		EmitDangerCue(DangerKind, AbilityOrigin, DangerTarget, DangerRadius, 0.95f);
	}
	if (FBossRuntime* Runtime = BossRuntimes.FindByPredicate([EnemySlot](const FBossRuntime& Entry)
		{ return Entry.EnemySlot == EnemySlot && !Entry.bDefeated; }))
	{
		++Runtime->AbilityCasts;
		Runtime->Hp = Enemy.Hp;
	}
	{
		FBossAbilityAnnouncement Announcement;
		Announcement.Ability = Ability;
		Announcement.PhaseIndex = Enemy.Phase;
		Announcement.bPhaseStart = false;
		PendingBossAbilityAnnouncements.Add(Announcement);
	}
	const FString AbilityLine = FString::Printf(
		TEXT("BOSS ABILITY boss=%s phase=%d ability=%s name=%s slot=%d time=%.3f hp=%.1f shield=%.1f maxShield=%.1f %s"),
		*Def.Id, Enemy.Phase + 1, WS2BossAbilities::Key(Ability), WS2BossAbilities::DisplayName(Ability),
		EnemySlot, Now, Enemy.Hp, Enemy.Shield, Enemy.MaxShield, *Detail);
	UE_LOG(LogWS2Boss, Display, TEXT("%s"), *AbilityLine);
	WS2PackageTrace::Write(AbilityLine);
	return true;
}

void AWS2Crowd::BeginBossWarning(FEnemy& Enemy, const WS2::FBossDef& Def, const FVector2D& PlayerPos)
{
	const WS2::FBossPhase& Phase = Def.Phases[Enemy.Phase];
	const FVector2D Delta = PlayerPos - Enemy.Pos;
	FVector2D Aim = Delta.IsNearlyZero() ? FVector2D(1.f, 0.f) : Delta.GetSafeNormal();
	// A side charge leaves the straight line open for a readable sidestep.
	if (Phase.Rule == TEXT("chargeSide")) Aim = Aim.GetRotated(25.f);
	FaceCityBoss(Enemy, Aim, 360.f);
	TArray<FVector2D, TInlineAllocator<40>> Scatter;
	if (Phase.Pattern == TEXT("stoneRain"))
	{
		for (int32 Index = 0; Index < FMath::Clamp(Phase.Count, 1, 40); ++Index)
		{
			const float X = Rng.Range(-260.f, 260.f);
			const float Y = Rng.Range(-260.f, 260.f);
			Scatter.Add(Delta + FVector2D(X, Y));
		}
	}
	const WS2::FBossAttackPattern Pattern = WS2::BuildBossAttackPattern(Phase, Aim, ElapsedTime, Scatter);
	const float AttackDamageScale = FMath::Max(0.001f, Enemy.DamageScale);
	Enemy.BossAttack = MakeShared<FBossAttackPlan>();
	FBossAttackPlan& Plan = *Enemy.BossAttack;
	Plan.Origin = Enemy.Pos;
	FWS2BossWarning& Warning = Plan.Warning;
	Warning.Serial = ++NextBossWarningSerial;
	Warning.Phase = Enemy.Phase + 1;
	Warning.Style = Pattern.Style;
	Warning.Pattern = FName(*Phase.Pattern);
	Warning.Task = Phase.Task;
	Warning.Counter = Phase.Counter;
	Warning.Origin = AsWorldPoint(*Arena, Plan.Origin);
	Warning.StartTime = GetWorld()->GetTimeSeconds();
	Warning.ImpactTime = Warning.StartTime + Pattern.WarningSeconds;
	if (Pattern.bCharge)
	{
		Plan.ChargeSpeed = Enemy.Speed * 4.65f;
		Plan.ChargeDamage = FMath::Max(16.f * AttackDamageScale, Enemy.Damage);
		const FVector2D Desired = Plan.Origin + Aim * (Plan.ChargeSpeed * ChargeDuration);
		Plan.ChargeEnd = TraceChargePath(*Arena, Plan.Origin, Desired, Enemy.Radius);
		Warning.Ends.Add(AsWorldPoint(*Arena, Plan.ChargeEnd));
		Warning.HalfWidth = Enemy.Radius + 34.f;
	}
	else
	{
		Warning.Ends.Reserve(Pattern.Shots.Num());
		Plan.Shots.Reserve(Pattern.Shots.Num());
		const FVector2D Extent = Arena->GetExtent();
		for (const WS2::FBossAttackShot& Shot : Pattern.Shots)
		{
			Plan.Shots.Add({ Shot.Direction, Shot.Speed, Shot.Damage * AttackDamageScale, Shot.Radius });
			const FVector2D End = ShotEndpoint(Plan.Origin, Shot.Direction, Extent, Shot.Speed * EnemyProjectileLifetime);
			Warning.Ends.Add(AsWorldPoint(*Arena, End));
			Warning.HalfWidth = FMath::Max(Warning.HalfWidth, Shot.Radius);
		}
	}
	const float FirstShotDamage = Pattern.Shots.IsEmpty() ? 0.f : Pattern.Shots[0].Damage * AttackDamageScale;
	TraceBossAttack(FString::Printf(
		TEXT("BOSS DAMAGE boss=%s phase=%d playersNow=%d scale=%.3f shot=%.2f charge=%.2f"),
		*Def.Id, Warning.Phase, FMath::Clamp(Players.Num(), 1, 4), AttackDamageScale,
		FirstShotDamage, Plan.ChargeDamage));
	if (AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>())
	{
		State->BossWarnings.Add(Warning);
		State->ForceNetUpdate();
	}
	PlayDangerSfx(WS2Danger::ForBossWarning(Warning.Style), Warning.Origin);
	TraceBossAttack(FString::Printf(TEXT("BOSS WARN START serial=%d boss=%s phase=%d pattern=%s style=%d lead=%.3f shots=%d"),
		Warning.Serial, *Def.Id, Warning.Phase, *Phase.Pattern, static_cast<int32>(Warning.Style), Pattern.WarningSeconds, Plan.Shots.Num()));
}

void AWS2Crowd::ResolveBossWarning(FEnemy& Enemy, int32 EnemySlot, const WS2::FBossDef& Def, float Now)
{
	const TSharedPtr<FBossAttackPlan> Plan = MoveTemp(Enemy.BossAttack);
	const FWS2BossWarning& Warning = Plan->Warning;
	const WS2::FBossPhase& Phase = Def.Phases[Enemy.Phase];
	const FColor Color = FColor::FromHex(Def.Color);
	const FLinearColor ShotColor(Color.R / 255.f, Color.G / 255.f, Color.B / 255.f);
	int32 Emitted = 0;
	double AimError = 0.0;
	double OriginError = FVector2D::Distance(Enemy.Pos, Plan->Origin);
	for (const FBossLockedShot& Shot : Plan->Shots)
	{
		const int32 Before = EnemyProjectiles.Num();
		FString ArenaState, ArenaName, AddAI;
		GetActiveBossArenaInfo(ArenaState, ArenaName, AddAI);
		const bool bOverdrive = ArenaState == TEXT("overdrive");
		FireEnemyShot(Plan->Origin, Shot.Direction, Shot.Speed * (bOverdrive ? 1.14f : 1.f),
			Shot.Damage * (bOverdrive ? 1.10f : 1.f), ShotColor, Shot.Radius, false, true);
		if (EnemyProjectiles.Num() > Before)
		{
			++Emitted;
			const FEnemyShot& Fired = EnemyProjectiles.Last();
			AimError = FMath::Max(AimError, FVector2D::Distance(Fired.Vel.GetSafeNormal(), Shot.Direction));
			OriginError = FMath::Max(OriginError, FVector2D::Distance(Fired.Pos, Plan->Origin));
		}
	}
	if (Warning.Style == EWS2BossWarningStyle::Charge && !Plan->ChargeEnd.Equals(Plan->Origin, 0.1))
	{
		Enemy.ActiveBossCharge = Plan;
	}
	if (!Phase.Summon.IsEmpty())
	{
		BossSummons.Add({ Plan->Origin, Phase.Summon, Enemy.DamageScale, Phase.AddAI });
	}
	if (FBossRuntime* Runtime = BossRuntimes.FindByPredicate([EnemySlot](const FBossRuntime& Entry)
		{ return Entry.EnemySlot == EnemySlot && !Entry.bDefeated; }))
	{
		++Runtime->Attacks;
		Runtime->Hp = Enemy.Hp;
	}
	FString ArenaState, ArenaName, AddAI;
	GetActiveBossArenaInfo(ArenaState, ArenaName, AddAI);
	const float CadenceScale = ArenaState == TEXT("overdrive") ? 0.78f : 1.f;
	Enemy.FireTimer = FMath::Max(0.22f, Phase.Cooldown * CadenceScale - (Warning.ImpactTime - Warning.StartTime));
	RemoveBossWarning(Warning.Serial);
	TraceBossAttack(FString::Printf(TEXT("BOSS WARN RESOLVE serial=%d boss=%s phase=%d pattern=%s elapsed=%.3f shots=%d aimDelta=%.6f originDelta=%.3f"),
		Warning.Serial, *Def.Id, Warning.Phase, *Phase.Pattern, Now - Warning.StartTime, Emitted, AimError, OriginError));
}

void AWS2Crowd::StepBossCharge(FEnemy& Enemy, float Dt)
{
	const TSharedPtr<FBossAttackPlan> Plan = Enemy.ActiveBossCharge;
	const FVector2D Before = Enemy.Pos;
	const FVector2D Delta = Plan->ChargeEnd - Before;
	const double Distance = Delta.Size();
	if (Distance <= UE_SMALL_NUMBER)
	{
		Enemy.ActiveBossCharge.Reset();
		return;
	}
	const FVector2D Intended = Before + Delta * FMath::Min(1.0, static_cast<double>(Plan->ChargeSpeed * Dt) / Distance);
	Enemy.Pos = TraceChargePath(*Arena, Before, Intended, Enemy.Radius);
	if (!Enemy.Pos.Equals(Intended, 0.1) || Enemy.Pos.Equals(Plan->ChargeEnd, 0.1))
	{
		Enemy.ActiveBossCharge.Reset();
	}
	for (AWS2PlayerPawn* Pawn : Players)
	{
		if (!Enemy.bAlive || !IsValid(Pawn) || Pawn->bDown)
		{
			continue;
		}
		const TWeakObjectPtr<AWS2PlayerPawn> Victim(Pawn);
		const double Reach = Enemy.Radius + Pawn->GetRadius();
		if (Plan->ChargeVictims.Contains(Victim) ||
			DistanceToChargeSquared(Pawn->GetArenaPos(), Before, Enemy.Pos) > FMath::Square(Reach))
		{
			continue;
		}
		Plan->ChargeVictims.Add(Victim);
		const float HpBefore = Pawn->Hp;
		Pawn->ApplyContactDamage(Plan->ChargeDamage, EWS2IncomingDamage::BossCharge, -Delta, TEXT("Boss"), TEXT("Vorstoß"));
		TraceBossAttack(FString::Printf(TEXT("BOSS CHARGE CONTACT serial=%d damage=%.2f pawn=%s"),
			Plan->Warning.Serial, FMath::Max(0.f, HpBefore - Pawn->Hp), *Pawn->GetName()));
	}
}

void AWS2Crowd::CancelBossWarning(FEnemy& Enemy, const TCHAR* Reason)
{
	if (!Enemy.BossAttack.IsValid())
	{
		return;
	}
	const int32 Serial = Enemy.BossAttack->Warning.Serial;
	Enemy.BossAttack.Reset();
	RemoveBossWarning(Serial);
	TraceBossAttack(FString::Printf(TEXT("BOSS WARN CANCEL serial=%d reason=%s"), Serial, Reason));
}

void AWS2Crowd::RemoveBossWarning(int32 Serial)
{
	if (AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>())
	{
		State->BossWarnings.RemoveAll([Serial](const FWS2BossWarning& Warning) { return Warning.Serial == Serial; });
		State->ForceNetUpdate();
	}
}
