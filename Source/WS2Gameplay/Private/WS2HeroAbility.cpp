#include "WS2PlayerPawn.h"
#include "WS2ProofCompat.h"
#include "WS2AbilityTuning.h"
#include "WS2EvadeFeel.h"
#include "WS2StageOneFeel.h"
#include "WS2WeaponComponent.h"

#include "GameFramework/GameStateBase.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2Crowd.h"
#include "WS2Dart.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerController.h"
#include "WS2Haptics.h"
#include "WS2PlayerState.h"
#include "WS2WaveDirector.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Ability, Log, All);

namespace
{
	const FString WaterHoseId = TEXT("loeschwasser");
	constexpr float WaterAbilityRange = 350.f;
	constexpr float WaterAbilityRadius = 30.f;
	constexpr float WaterAbilityInterval = 0.15f;
	constexpr int32 WaterAbilityTickCount = 3;
	constexpr float WaterAbilityPoseSeconds = 0.54f;

	enum class EHeroPower : uint8
	{
		None, Water, Heal, Dash, Mark, Rave, Overdrive, Fortune, Turret,
		Emergency, Chord, Pull, Kiosk, Walla, Blast, Hook, Arrest, Bullseye, CrateVolley, Speech, Wisdom
	};

	EHeroPower GetPower(const FString& Id)
	{
		static const TMap<FString, EHeroPower> Powers = {
			{TEXT("loeschstrahl"), EHeroPower::Water}, {TEXT("heilaura"), EHeroPower::Heal},
			{TEXT("phasendash"), EHeroPower::Dash}, {TEXT("markierung"), EHeroPower::Mark},
			{TEXT("raveaura"), EHeroPower::Rave}, {TEXT("overdrive"), EHeroPower::Overdrive},
			{TEXT("fuellhorn"), EHeroPower::Fortune}, {TEXT("turret"), EHeroPower::Turret},
			{TEXT("notstrom"), EHeroPower::Emergency}, {TEXT("powerchord"), EHeroPower::Chord},
			{TEXT("schiedsgericht"), EHeroPower::Pull}, {TEXT("kiosk"), EHeroPower::Kiosk},
			{TEXT("walla"), EHeroPower::Walla}, {TEXT("sprengsatz"), EHeroPower::Blast},
			{TEXT("kralle"), EHeroPower::Hook}, {TEXT("festnahme"), EHeroPower::Arrest},
			{TEXT("bullseye"), EHeroPower::Bullseye}, {TEXT("kistenstaffel"), EHeroPower::CrateVolley},
			{TEXT("schimpftirade"), EHeroPower::Speech}, {TEXT("weisheit"), EHeroPower::Wisdom}
		};
		const EHeroPower* Power = Powers.Find(Id);
		return Power ? *Power : EHeroPower::None;
	}

	const WS2::FHeroAbilityDef* FindAbility(const FString& HeroId)
	{
		const WS2::FHeroDef* Hero = WS2::FDatabase::Get().FindHero(HeroId);
		return Hero && Hero->Ability.Cooldown > 0.f && GetPower(Hero->Ability.Id) != EHeroPower::None
			? &Hero->Ability : nullptr;
	}

	FVector CueWorld(const AWS2Arena& Arena, const FVector2D& Point)
	{
		const FVector2D World = Arena.ArenaToWorld(Point);
		return FVector(World.X, World.Y, 12.f);
	}

	void GrantBonus(float Now, float Bonus, float Seconds, float& Value, float& Until)
	{
		if (Until <= Now || Bonus >= Value)
		{
			Until = Bonus == Value ? FMath::Max(Until, Now + Seconds) : Now + Seconds;
			Value = Bonus;
		}
	}
}

float AWS2PlayerPawn::HeroAbilityNow() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? static_cast<float>(State->GetServerWorldTimeSeconds()) : (World ? World->GetTimeSeconds() : 0.f);
}

bool AWS2PlayerPawn::HasWaterAbilityPressure() const
{
	return HeroAbilityCue.Shape == EWS2AbilityCueShape::WaterJet && HeroAbilityNow() < HeroAbilityCue.EndTime;
}

float AWS2PlayerPawn::HeroAbilityBaseCooldown(const WS2::FHeroAbilityDef& Ability) const
{
	return FMath::Max(1.5f, Ability.Cooldown * WS2AbilityTuning::CooldownFactor(AbilityCooldownPoints));
}

FWS2AbilityHudState AWS2PlayerPawn::GetHeroAbilityHud() const
{
	FWS2AbilityHudState Status;
	if (const WS2::FHeroAbilityDef* Ability = FindAbility(HeroId))
	{
		Status.bAvailable = true;
		Status.bPassive = GetPower(Ability->Id) == EHeroPower::Emergency;
		Status.Name = Ability->Name;
		Status.Description = Ability->Description;
		Status.Rank = 1 + FMath::Max(0, FMath::RoundToInt(AbilityRankBonus));
		Status.CooldownLeft = FMath::Max(0.f, HeroAbilityReadyAt - HeroAbilityNow());
		Status.CooldownTotal = Status.CooldownLeft > 0.f ? HeroAbilityCooldownLength : HeroAbilityBaseCooldown(*Ability);
		if (!HeroAbilityCue.Text.IsEmpty() && HeroAbilityNow() < HeroAbilityCue.EndTime)
		{
			Status.SpeechText = HeroAbilityCue.Text;
		}
		if (Status.bPassive)
		{
			const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
			Status.bSpentThisWave = NetState && HeroAbilityLastEmergencyWave == NetState->Wave;
		}
	}
	return Status;
}

FWS2BuildBarHud AWS2PlayerPawn::GetBuildBarHud() const
{
	FWS2BuildBarHud Hud;
	const WS2::FHeroDef* Hero = WS2::FDatabase::Get().FindHero(HeroId);
	if (Hero && Hero->Synergy.IsConfigured())
	{
		const FString ClassLabel = WS2StageOne::WeaponClassLabel(Hero->Synergy.WeaponClass);
		const int32 Count = WeaponSynergyCount;
		const int32 Required = FMath::Max(1, Hero->Synergy.RequiredCount);
		const bool bActive = Count >= Required;
		Hud.SynergyTitle = TEXT("SYNERGIE");
		Hud.SynergyCount = Count;
		Hud.SynergyRequired = Required;
		Hud.bSynergyActive = bActive;
		Hud.SynergyProgress = FMath::Clamp(static_cast<float>(Count) / static_cast<float>(Required), 0.f, 1.f);
		Hud.SynergyState = WS2StageOne::SynergyStateLabel(ClassLabel, Count, Required, bActive);
		Hud.SynergyHint = Hero->Synergy.Description;
	}
	const float Now = HeroAbilityNow();
	const UWorld* World = GetWorld();
	const float WorldNow = World ? World->GetTimeSeconds() : Now;
	const auto AddBuff = [&Hud, Now](const TCHAR* Label, float Until)
	{
		const float Left = Until - Now;
		if (Left > 0.05f)
		{
			FWS2BuildBuffHud& Buff = Hud.Buffs.AddDefaulted_GetRef();
			Buff.Label = Label;
			Buff.SecondsLeft = Left;
		}
	};
	AddBuff(TEXT("ADRENALIN"), AdrenalineUntil);
	AddBuff(TEXT("ANGRIFF"), AbilityAttackUntil);
	AddBuff(TEXT("TEMPO"), AbilityMoveUntil);
	AddBuff(TEXT("KRIT"), AbilityCritUntil);
	AddBuff(TEXT("RÜSTUNG"), AbilityArmorUntil);
	AddBuff(TEXT("SCHUTZ"), AbilityProtectionUntil);
	AddBuff(TEXT("GIFTSCHUTZ"), AbilityPoisonUntil);
	const float ReviveLeft = ReviveProtectionUntil - WorldNow;
	if (ReviveLeft > 0.05f)
	{
		FWS2BuildBuffHud& Buff = Hud.Buffs.AddDefaulted_GetRef();
		Buff.Label = TEXT("REANIMATION");
		Buff.SecondsLeft = ReviveLeft;
	}
	Hud.Buffs.Sort([](const FWS2BuildBuffHud& A, const FWS2BuildBuffHud& B)
	{
		return A.SecondsLeft > B.SecondsLeft;
	});
	return Hud;
}

void AWS2PlayerPawn::ResetHeroAbility()
{
	HeroAbilityCue = FWS2AbilityCue();
	HeroAbilityReadyAt = 0.f;
	HeroAbilityCooldownLength = 0.f;
	HeroAbilityLastEmergencyWave = INDEX_NONE;
	AbilityMoveUntil = AbilityAttackUntil = AbilityCritUntil = AbilityArmorUntil = 0.f;
	AbilityProtectionUntil = AbilityPoisonUntil = 0.f;
	AdrenalineUntil = 0.f;
	EvadeStartedAt = 0.f;
	bEvadeRewarded = false;
	AbilityEmitter = EAbilityEmitter::None;
	WaterAbilityTicksLeft = 0;
	BullseyeTargetSlot = INDEX_NONE;
	BullseyeTargetLife = 0;
	HeroAbilitySequence = HeroAbilityLastEffect = 0;
}

float AWS2PlayerPawn::GetAttackSpeedPct() const
{
	const float Surge = HasAdrenaline() ? WS2EvadeFeel::AdrenalineAttackSpeedPct() : 0.f;
	return AttackSpeedPct + Surge + (AbilityAttackUntil > 0.f && HeroAbilityNow() < AbilityAttackUntil ? AbilityAttackBonus : 0.f);
}

float AWS2PlayerPawn::GetCritPct() const
{
	return CritPct + (AbilityCritUntil > 0.f && HeroAbilityNow() < AbilityCritUntil ? AbilityCritBonus : 0.f);
}

bool AWS2PlayerPawn::IsProtectedFromPoison() const
{
	return AbilityPoisonUntil > 0.f && HeroAbilityNow() < AbilityPoisonUntil;
}

void AWS2PlayerPawn::RequestHeroAbility()
{
	if (IsLocallyControlled())
	{
		ServerUseHeroAbility();
	}
}

void AWS2PlayerPawn::ServerUseHeroAbility_Implementation()
{
	bool bAccepted = false;
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		bAccepted = TryHeroAbility(*GameMode, false);
	}
	if (!IsLocallyControlled())
	{
		const FString Marker = FString::Printf(TEXT("REMOTE ACTION ability pawn=%s accepted=%d"), *GetName(), bAccepted ? 1 : 0);
		if (!bRemoteAbilityLogged)
		{
			bRemoteAbilityLogged = true;
			UE_LOG(LogWS2Ability, Display, TEXT("%s"), *Marker);
		}
		WS2PackageTrace::Write(Marker);
	}
}

bool AWS2PlayerPawn::TryEmergencyPower()
{
	AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
	return GameMode && TryHeroAbility(*GameMode, true);
}

void AWS2PlayerPawn::SetHeroAbilityCue(EWS2AbilityCueShape Shape, const FVector2D& Origin,
	const FVector2D& Target, float Size, FColor Tint, float Length, const AWS2Arena& Arena)
{
	HeroAbilityCue.Text.Reset();
	HeroAbilityCue.Shape = Shape;
	HeroAbilityCue.Origin = CueWorld(Arena, Origin);
	HeroAbilityCue.Target = CueWorld(Arena, Target);
	HeroAbilityCue.Tint = Tint;
	HeroAbilityCue.Radius = Size;
	HeroAbilityCue.StartTime = HeroAbilityNow();
	HeroAbilityCue.EndTime = HeroAbilityCue.StartTime + Length;
	ForceNetUpdate();
}

FVector2D AWS2PlayerPawn::MoveForAbility(const FVector2D& From, const FVector2D& Heading, float Distance, AWS2Arena& Arena)
{
	FinishEvade(TEXT("ability"));
	const int32 Steps = FMath::Max(1, FMath::CeilToInt(Distance / 14.f));
	const FVector2D Step = Heading * (Distance / Steps);
	FVector2D Position = From;
	for (int32 Index = 0; Index < Steps; ++Index)
	{
		const FVector2D Desired = Position + Step;
		FVector2D Resolved = Desired;
		Arena.ResolveCircle(Resolved, Radius);
		if (!Resolved.Equals(Desired, 0.1f))
		{
			break;
		}
		Position = Resolved;
	}
	const FVector2D World = Arena.ArenaToWorld(Position);
	SetActorLocation(FVector(World.X, World.Y, GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	ForceNetUpdate();
	return Position;
}

bool AWS2PlayerPawn::TryHeroAbility(AWS2GameMode& GameMode, bool bPassive)
{
	const UWS2WaveDirector* Director = GameMode.GetDirector();
	if (!HasAuthority() || bDown || !GameMode.IsRunStarted() || !Director || !Director->IsWaveActive() ||
		GameMode.IsShopOpen() || GetWorld()->IsPaused())
	{
		return false;
	}

	const WS2::FHeroAbilityDef* Ability = FindAbility(HeroId);
	AWS2Arena* Arena = GameMode.GetArena();
	AWS2Crowd* Crowd = GameMode.GetCrowd();
	const float Now = HeroAbilityNow();
	if (!Ability || !Arena || !Crowd)
	{
		return false;
	}
	const EHeroPower Power = GetPower(Ability->Id);
	const bool bEmergency = Power == EHeroPower::Emergency;
	const bool bZugabe = FlowStage >= WS2StageOne::MaxFlowStage;
	if (bEmergency != bPassive)
	{
		return false;
	}
	const bool bPassiveSpent = bEmergency && HeroAbilityLastEmergencyWave == Director->GetWave();
	if (!bZugabe && (Now < HeroAbilityReadyAt || bPassiveSpent))
	{
		return false;
	}

	const FVector2D At = GetArenaPos();
	const FVector2D Aim = AimDir.IsNearlyZero() ? FVector2D(1.f, 0.f) : AimDir.GetSafeNormal();
	const float Scale = 1.f + 0.18f * FMath::Max(0.f, AbilityRankBonus);
	const FColor Blue(94, 218, 255);
	const FColor Mint(123, 245, 184);
	const FColor Gold(255, 193, 93);
	const FColor Magenta(244, 129, 215);
	int32 Effect = 0;

	const auto Impact = [&](const FVector2D& Center, float Size, float Damage, float Slow, float Stun, float Push = 0.f)
	{
		return Crowd->ApplyAbilityImpact(Center, Aim, Size, 360.f, Damage, Slow, Stun, Push, 0.f, 0.f, false, this);
	};
	const auto Ring = [&](EWS2AbilityCueShape Shape, const FVector2D& Center, float Size, FColor Tint, float Length)
	{
		SetHeroAbilityCue(Shape, Center, Center, Size, Tint, Length, *Arena);
	};
	const auto Line = [&](const FVector2D& From, const FVector2D& To, float Width, FColor Tint)
	{
		SetHeroAbilityCue(EWS2AbilityCueShape::Line, From, To, Width, Tint, 0.55f, *Arena);
	};
	const auto Team = [&](const FVector2D& Center, float Size, const auto& Action)
	{
		int32 PlayersAffected = 0;
		for (AWS2PlayerPawn* Ally : GameMode.GetPlayerPawns())
		{
			if (IsValid(Ally) && !Ally->bDown && FVector2D::DistSquared(Ally->GetArenaPos(), Center) <= FMath::Square(Size))
			{
				Action(*Ally);
				++PlayersAffected;
			}
		}
		return PlayersAffected;
	};
	const auto Drop = [&](const FVector2D& Center, int32 Count, int32 Amount)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float Angle = 2.f * UE_PI * Index / Count;
			Crowd->SpawnPickupAt(Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * (54.f + Index * 8.f), Amount);
		}
		return Count * Amount;
	};
	const auto Emit = [&](EAbilityEmitter Kind, const FVector2D& Origin, float StartDelay, float Life, float Strength, float Size)
	{
		AbilityEmitter = Kind;
		AbilityEmitterOrigin = Origin;
		AbilityEmitterNext = Now + StartDelay;
		AbilityEmitterEnd = Now + Life;
		AbilityEmitterPower = Strength;
		AbilityEmitterRadius = Size;
	};

	switch (Power)
	{
	case EHeroPower::Water:
	{
		SetHeroAbilityCue(EWS2AbilityCueShape::WaterJet, At, At + Aim * WaterAbilityRange,
			WaterAbilityRadius, Blue, WaterAbilityPoseSeconds, *Arena);
		PlayWeaponAttack(WaterHoseId, Aim, EWS2WeaponStyle::Water);
		Emit(EAbilityEmitter::Water, At, 0.f, WaterAbilityPoseSeconds, Scale, WaterAbilityRange);
		WaterAbilityTicksLeft = WaterAbilityTickCount;
		Effect = ApplyWaterAbilityPressure(*Crowd, *Arena);
		break;
	}
	case EHeroPower::Heal:
		Effect = Team(At, 460.f, [&](AWS2PlayerPawn& Ally)
		{
			Ally.Heal(30.f * Scale);
			GrantBonus(Now, 4.f * Scale, 4.f, Ally.AbilityArmorBonus, Ally.AbilityArmorUntil);
			Ally.AbilityPoisonUntil = FMath::Max(Ally.AbilityPoisonUntil, Now + 3.f);
		});
		Ring(EWS2AbilityCueShape::Field, At, 460.f, Mint, 0.87f);
		break;
	case EHeroPower::Bullseye:
	{
		constexpr float Range = 720.f;
		FVector2D Target;
		if (!Crowd->FindBullseyeTarget(At, Range, BullseyeTargetSlot, BullseyeTargetLife, Target))
		{
			return false;
		}
		Emit(EAbilityEmitter::Bullseye, At, WS2Dart::VolleyFlightSeconds,
			WS2Dart::VolleyFlightSeconds + 0.6f, WS2Dart::MagazineSize * 8.f * Scale, Range);
		SetHeroAbilityCue(EWS2AbilityCueShape::DartVolley, At, Target, 42.f, Gold,
			WS2Dart::VolleyFlightSeconds, *Arena);
		const FVector2D Direction = (Target - At).GetSafeNormal();
		HeroAbilityCue.Origin = GetWeaponEmitterWorld(TEXT("dart"), Direction, EWS2WeaponStyle::Brass);
		PlayWeaponAttack(TEXT("dart"), Direction, EWS2WeaponStyle::Brass);
		Crowd->RegisterShot(WS2Dart::MagazineSize);
		Effect = WS2Dart::MagazineSize;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("DART VOLLEY CAST serial=%d count=%d target=%d time=%.3f x=%.1f y=%.1f"),
			HeroAbilitySequence + 1, Effect, BullseyeTargetSlot, Now, Target.X, Target.Y));
		break;
	}
	case EHeroPower::CrateVolley:
	{
		constexpr auto Style = EWS2WeaponStyle::Ember;
		FVector2D Target = At + Aim * 240.f;
		Crowd->FindNearestEnemy(At, 310.f, Target);
		const FVector2D Offset = Target - At;
		const FVector2D Direction = Offset.IsNearlyZero() ? Aim : Offset.GetSafeNormal();
		const FVector Emitter = GetWeaponEmitterWorld(TEXT("getraenkekisten"), Direction, Style);
		for (const double Side : {-74.0, 0.0, 74.0})
		{
			const FVector2D Landing = At + Direction * FMath::Max(100.0, Offset.Size())
				+ FVector2D(-Direction.Y, Direction.X) * Side;
			Crowd->SpawnProjectileEx(At, (Landing - At).GetSafeNormal(), 17.f * Scale, 456.f,
				1, 0.f, 0.f, false, 32.f, 67.f, TEXT("boom"), 0.f, 0.f, 0.f, 0.f, 150.f, 0.f, 0.f,
				this, GetExplosionSizeMultiplier(), Style, &Emitter, EWS2ProjectileSilhouette::Crate, &Landing, TEXT("ability"));
			++Effect;
		}
		PlayWeaponAttack(TEXT("getraenkekisten"), Direction, Style);
		break;
	}
	case EHeroPower::Dash:
	{
		const FVector2D Heading = LastAbilityMove.IsNearlyZero() ? Aim : LastAbilityMove;
		const FVector2D End = MoveForAbility(At, Heading, 310.f, *Arena);
		AbilityProtectionUntil = Now + 0.42f;
		const WS2::FHeroDef* Hero = WS2::FDatabase::Get().FindHero(HeroId);
		const float BaseEngineering = Hero ? Hero->Stat(TEXT("eng")) : 0.f;
		const float Stun = 1.1f + FMath::Clamp((Engineering - BaseEngineering) * 0.025f, 0.f, 0.5f);
		Effect = FMath::RoundToInt(FVector2D::Distance(At, End))
			+ Impact(End, 178.f, 27.f * Scale, 0.f, Stun);
		Line(At, End, 30.f, Blue);
		break;
	}
	case EHeroPower::Mark:
		Effect = Crowd->ApplyAbilityImpact(At, Aim, 760.f, 112.f, 0.f, 0.f, 0.f, 0.f, 5.f, 0.35f * Scale, false, this);
		SetHeroAbilityCue(EWS2AbilityCueShape::Cone, At, At + Aim * 760.f, 56.f, Mint, 0.64f, *Arena);
		break;
	case EHeroPower::Rave:
	{
		Effect = Team(At, 360.f, [&](AWS2PlayerPawn& Ally)
		{
			GrantBonus(Now, 60.f * Scale, 5.f, Ally.AbilityAttackBonus, Ally.AbilityAttackUntil);
			GrantBonus(Now, 25.f * Scale, 5.f, Ally.AbilityMoveBonus, Ally.AbilityMoveUntil);
		});
		Effect += Impact(At, 360.f, 0.f, 3.f, 0.f);
		Ring(EWS2AbilityCueShape::Field, At, 360.f, Magenta, 2.1f);
		// GROXS curses in Russian while the beat buffs the team. The cue text
		// becomes the comic bubble drawn by the HUD near him.
		static const TCHAR* const Curses[] = {
			TEXT("Бляха-муха!"), TEXT("Твою мать!"), TEXT("Чёрт побери!"), TEXT("Да ёлки-палки!") };
		HeroAbilityCue.Text = Curses[HeroAbilitySequence % UE_ARRAY_COUNT(Curses)];
		break;
	}
	case EHeroPower::Overdrive:
		GrantBonus(Now, 80.f * Scale, 4.f, AbilityAttackBonus, AbilityAttackUntil);
		GrantBonus(Now, 30.f * Scale, 4.f, AbilityCritBonus, AbilityCritUntil);
		Effect = FMath::RoundToInt(AbilityAttackBonus);
		Ring(EWS2AbilityCueShape::Burst, At, 120.f, Magenta, 0.75f);
		break;
	case EHeroPower::Fortune:
	{
		Effect = Drop(At, 5, FMath::Max(1, FMath::RoundToInt(2.f * Scale)));
		FRandomStream Draw(GetUniqueID() + 1979 * HeroAbilitySequence);
		switch (Draw.RandRange(0, 2))
		{
		case 0: Heal(20.f * Scale); break;
		case 1: GrantBonus(Now, 24.f * Scale, 4.f, AbilityMoveBonus, AbilityMoveUntil); break;
		default: GrantBonus(Now, 38.f * Scale, 4.f, AbilityAttackBonus, AbilityAttackUntil); break;
		}
		Ring(EWS2AbilityCueShape::Burst, At, 180.f, Mint, 0.9f);
		break;
	}
	case EHeroPower::Turret:
	{
		FVector2D Anchor = At + Aim * 105.f;
		Arena->ResolveCircle(Anchor, 28.f);
		const float Damage = (18.f + FMath::Max(0.f, Engineering) * 0.55f) * Scale;
		Emit(EAbilityEmitter::Turret, Anchor, 0.20f, 6.f, Damage, 440.f);
		Ring(EWS2AbilityCueShape::Field, Anchor, 130.f, Gold, 6.f);
		Effect = FMath::RoundToInt(Damage);
		break;
	}
	case EHeroPower::Emergency:
		HeroAbilityLastEmergencyWave = Director->GetWave();
		Hp = MaxHp * FMath::Min(0.72f, 0.30f * Scale);
		AbilityProtectionUntil = Now + 0.8f;
		Effect = FMath::RoundToInt(Hp) + Impact(At, 260.f, 32.f * Scale, 0.f, 1.4f, 84.f);
		Ring(EWS2AbilityCueShape::Burst, At, 260.f, Blue, 0.68f);
		break;
	case EHeroPower::Chord:
		GrantBonus(Now, 20.f * Scale, 4.f, AbilityMoveBonus, AbilityMoveUntil);
		Effect = 1 + Impact(At, 290.f, 46.f * Scale, 0.f, 0.f, 105.f * Scale);
		Ring(EWS2AbilityCueShape::Ring, At, 290.f, Gold, 0.57f);
		break;
	case EHeroPower::Pull:
		Effect = Impact(At, 300.f, 21.f * Scale, 3.4f, 0.f, -73.f);
		Emit(EAbilityEmitter::Pull, At, 0.6f, 1.9f, 11.f * Scale, 300.f);
		Ring(EWS2AbilityCueShape::Field, At, 300.f, Magenta, 1.9f);
		break;
	case EHeroPower::Kiosk:
	{
		FVector2D Anchor = At + Aim * 205.f;
		Arena->ResolveCircle(Anchor, 28.f);
		Effect = Drop(Anchor, 4, FMath::Max(1, FMath::RoundToInt(2.f * Scale)));
		Effect += Team(Anchor, 315.f, [&](AWS2PlayerPawn& Ally)
		{
			Ally.Heal(21.f * Scale);
			GrantBonus(Now, 21.f * Scale, 3.5f, Ally.AbilityAttackBonus, Ally.AbilityAttackUntil);
		});
		Ring(EWS2AbilityCueShape::Field, Anchor, 315.f, Gold, 1.18f);
		break;
	}
	case EHeroPower::Walla:
		Effect = Impact(At, 415.f, 29.f * Scale, 3.2f, 1.35f);
		Effect += Team(At, 520.f, [&](AWS2PlayerPawn& Ally)
		{
			GrantBonus(Now, 30.f * Scale, 3.5f, Ally.AbilityAttackBonus, Ally.AbilityAttackUntil);
		});
		Ring(EWS2AbilityCueShape::Ring, At, 415.f, Magenta, 0.76f);
		break;
	case EHeroPower::Blast:
	{
		FVector2D Anchor = At + Aim * 295.f;
		Crowd->FindNearestEnemy(At, 590.f, Anchor);
		Arena->ResolveCircle(Anchor, 16.f);
		const float BlastRadius = 260.f * FMath::Max(0.4f, GetExplosionSizeMultiplier());
		Emit(EAbilityEmitter::DelayedBlast, Anchor, 0.82f, 1.45f, 68.f * Scale, BlastRadius);
		Ring(EWS2AbilityCueShape::Field, Anchor, BlastRadius, Gold, 0.82f);
		Effect = FMath::RoundToInt(BlastRadius);
		break;
	}
	case EHeroPower::Hook:
	{
		FVector2D Target;
		FVector2D Landing;
		if (!Crowd->FindNearestEnemy(At, 580.f, Target) ||
			!Crowd->ApplyAbilityHook(At, Target, 52.f * Scale, 2.1f, 250.f, Landing, this))
		{
			return false;
		}
		Effect = 1 + Impact(Landing, 145.f, 15.f * Scale, 0.8f, 0.f, 54.f);
		Line(At, Target, 19.f, Gold);
		break;
	}
	case EHeroPower::Arrest:
	{
		FVector2D Target;
		if (!Crowd->FindNearestEnemy(At, 550.f, Target))
		{
			return false;
		}
		const FVector2D ToTarget = Target - At;
		const FVector2D End = MoveForAbility(At, ToTarget.GetSafeNormal(), FMath::Max(0.f, ToTarget.Size() - 64.f), *Arena);
		Effect = Crowd->ApplyAbilityImpact(End, Aim, 210.f, 360.f, 43.f * Scale, 0.f, 1.8f, 0.f, 3.f, 0.22f * Scale, false, this);
		Line(At, End, 34.f, Blue);
		break;
	}
	case EHeroPower::Speech:
	{
		// Jasmin argues in a short, readable burst. The cue text becomes the
		// comic bubble drawn by the HUD near her; the damage stays server-side.
		constexpr float Range = 330.f;
		Effect = Impact(At, Range, 36.f * Scale, 2.6f, 0.65f, 72.f * Scale);
		Effect += Team(At, Range, [&](AWS2PlayerPawn& Ally)
		{
			GrantBonus(Now, 12.f * Scale, 3.f, Ally.AbilityAttackBonus, Ally.AbilityAttackUntil);
		});
		PlayWeaponAttack(TEXT("ratschlaege"), Aim, EWS2WeaponStyle::Directive);
		Crowd->EmitWeaponFx(EWS2WeaponFxKind::Muzzle, EWS2WeaponStyle::Directive, At,
			At + Aim * Range, Range * 0.5f);
		Ring(EWS2AbilityCueShape::Burst, At, Range, Magenta, 2.2f);
		static const TCHAR* const Phrases[] = {
			TEXT("Nervt!"), TEXT("Halt die Klappe!"), TEXT("Diskussion beendet!") };
		HeroAbilityCue.Text = Phrases[HeroAbilitySequence % UE_ARRAY_COUNT(Phrases)];
		break;
	}
	case EHeroPower::Wisdom:
	{
		// Ulrike's wisdom pulse supports the team and gently slows the crowd.
		constexpr float Range = 430.f;
		Effect = Impact(At, Range, 14.f * Scale, 3.5f, 0.f);
		Effect += Team(At, Range, [&](AWS2PlayerPawn& Ally)
		{
			Ally.Heal(22.f * Scale);
			GrantBonus(Now, 18.f * Scale, 5.f, Ally.AbilityArmorBonus, Ally.AbilityArmorUntil);
			GrantBonus(Now, 26.f * Scale, 5.f, Ally.AbilityAttackBonus, Ally.AbilityAttackUntil);
		});
		Ring(EWS2AbilityCueShape::Field, At, Range, Mint, 2.f);
		break;
	}
	default:
		return false;
	}

	++HeroAbilitySequence;
	HeroAbilityLastEffect = Effect;
	const bool bUsedZugabe = bZugabe && ConsumeFlowZugabe();
	if (bUsedZugabe)
	{
		HeroAbilityCooldownLength = 0.f;
		HeroAbilityReadyAt = Now;
	}
	else
	{
		HeroAbilityCooldownLength = HeroAbilityBaseCooldown(*Ability);
		HeroAbilityReadyAt = Now + HeroAbilityCooldownLength;
	}
	ForceNetUpdate();
	if (Power != EHeroPower::Water)
	{
		MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::Ability), HeroAbilityCue.Origin);
	}
	GameMode.ShowCoopSignal(bUsedZugabe ? WS2CoopSignals::EKind::Zugabe : WS2CoopSignals::EKind::Ability,
		this, Ability->Name);
	const AWS2PlayerState* OwnerState = GetPlayerState<AWS2PlayerState>();
	const FString Marker = FString::Printf(TEXT("ABILITY CAST id=%s hero=%s playerId=%d slot=%d passive=%d zugabe=%d cooldown=%.3f effect=%d"),
		*Ability->Id, *HeroId, OwnerState ? OwnerState->GetPlayerId() : INDEX_NONE, OwnerState ? OwnerState->Slot : INDEX_NONE,
		bPassive ? 1 : 0, bUsedZugabe ? 1 : 0, HeroAbilityCooldownLength, Effect);
	UE_LOG(LogWS2Ability, Display, TEXT("%s"), *Marker);
	WS2PackageTrace::Write(Marker);
	if (AWS2PlayerController* PC = Cast<AWS2PlayerController>(GetController()))
	{
		// One pulse per cast: spending the Zugabe replaces the regular ability pulse
		// instead of being dropped by the 120 ms shared haptic gap.
		PC->ClientHaptic(static_cast<uint8>(bUsedZugabe ? WS2Haptics::EEvent::ZugabeSpent : WS2Haptics::EEvent::Ability));
	}
	return true;
}

int32 AWS2PlayerPawn::ApplyWaterAbilityPressure(AWS2Crowd& Crowd, const AWS2Arena& Arena)
{
	const FVector2D Aim = WeaponFireView.Direction;
	const FVector Nozzle = GetWeaponEmitterWorld(WaterHoseId, Aim, EWS2WeaponStyle::Water);
	const FVector2D Start = Arena.WorldToArena(FVector2D(Nozzle));
	const FVector2D Target = Start + Aim * AbilityEmitterRadius;
	const FVector2D End = Crowd.SustainWaterHose(*this, Nozzle, Target, WaterAbilityInterval, WaterAbilityRadius,
		INDEX_NONE, FName(*WaterHoseId));
	const float Reach = FVector2D::Distance(Start, End);
	const float Damage = 36.f * AbilityEmitterPower / WaterAbilityTickCount;
	const float Push = 78.f * AbilityEmitterPower / WaterAbilityTickCount;
	const int32 Hits = Reach > 1.f ? Crowd.DamageLine(Start, Aim, Reach, Damage, false, FString(),
		2.8f, 0.f, 0.f, 0.f, nullptr, EWS2WeaponStyle::Water, 0.f, WaterAbilityRadius * 0.68f,
		/*bRespectCover=*/true, Push, this, TEXT("ability")) : 0;
	if (WaterAbilityTicksLeft == WaterAbilityTickCount - 1)
	{
		MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::WeaponWater), GetActorLocation());
	}
	AbilityEmitterNext = HeroAbilityNow() + WaterAbilityInterval;
	const int32 PressureTick = WaterAbilityTickCount - --WaterAbilityTicksLeft;
	if (WaterAbilityTicksLeft == 0)
	{
		AbilityEmitter = EAbilityEmitter::None;
	}
	static const bool bTraceHose = FParse::Param(FCommandLine::Get(), TEXT("ws2hosetrace"));
	if (bTraceHose)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("WATER ABILITY pressure=%d time=%.4f reach=%.1f cover=%d hits=%d projectile=0"),
			PressureTick, HeroAbilityNow(), Reach, !End.Equals(Target, 0.1) ? 1 : 0, Hits));
	}
	return Hits;
}

void AWS2PlayerPawn::TickHeroAbility(AWS2GameMode& GameMode)
{
	if (AbilityEmitter == EAbilityEmitter::None)
	{
		return;
	}
	const float Now = HeroAbilityNow();
	AWS2Crowd* Crowd = GameMode.GetCrowd();
	AWS2Arena* Arena = GameMode.GetArena();
	if (!Crowd || !Arena || bDown || Now >= AbilityEmitterEnd)
	{
		AbilityEmitter = EAbilityEmitter::None;
		return;
	}
	if (!GameMode.GetDirector() || !GameMode.GetDirector()->IsWaveActive() || GameMode.IsShopOpen())
	{
		return;
	}

	const FVector2D At = AbilityEmitterOrigin;
	if (AbilityEmitter == EAbilityEmitter::Bullseye)
	{
		FVector2D Target;
		bool bHasTarget = Crowd->GetBullseyeTarget(BullseyeTargetSlot, BullseyeTargetLife, Target);
		if (!bHasTarget)
		{
			// A co-op partner can finish the original target during the flight.
			bHasTarget = Crowd->FindBullseyeTarget(At, AbilityEmitterRadius, BullseyeTargetSlot, BullseyeTargetLife, Target);
		}

		if (Now < AbilityEmitterNext)
		{
			if (bHasTarget)
			{
				const FVector UpdatedTarget = CueWorld(*Arena, Target);
				if (FVector::DistSquared(UpdatedTarget, HeroAbilityCue.Target) > FMath::Square(8.0))
				{
					HeroAbilityCue.Target = UpdatedTarget;
					ForceNetUpdate();
				}
			}
			return;
		}

		AbilityEmitter = EAbilityEmitter::None;
		float DamageDealt = 0.f;
		if (!bHasTarget || !Crowd->HitBullseyeTarget(BullseyeTargetSlot, BullseyeTargetLife, At, AbilityEmitterPower,
			Target, DamageDealt, this, TEXT("ability")))
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("DART VOLLEY CANCEL serial=%d reason=no_target"), HeroAbilitySequence));
			return;
		}

		SetHeroAbilityCue(EWS2AbilityCueShape::Bullseye, Target, Target, 39.f, FColor(255, 95, 92),
			WS2Dart::BullseyeSeconds, *Arena);
		ForceNetUpdate();
		MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::AbilityImpact), HeroAbilityCue.Origin);
		GameMode.QueueCameraImpact(Target, EWS2CameraImpactKind::Ability);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("DART VOLLEY IMPACT serial=%d darts=%d target=%d time=%.3f damage=%.2f x=%.1f y=%.1f"),
			HeroAbilitySequence, WS2Dart::MagazineSize, BullseyeTargetSlot, Now, DamageDealt, Target.X, Target.Y));
		return;
	}
	if (Now < AbilityEmitterNext)
	{
		return;
	}

	if (AbilityEmitter == EAbilityEmitter::Water)
	{
		HeroAbilityLastEffect += ApplyWaterAbilityPressure(*Crowd, *Arena);
		return;
	}

	const FVector2D DefaultDirection(1.f, 0.f);
	if (AbilityEmitter == EAbilityEmitter::Turret)
	{
		FVector2D Target;
		if (Crowd->FindNearestEnemy(At, AbilityEmitterRadius, Target))
		{
			const FVector2D Direction = (Target - At).GetSafeNormal();
			if (Direction.IsNearlyZero())
			{
				Crowd->ApplyAbilityImpact(At, DefaultDirection, 36.f, 360.f, AbilityEmitterPower, 0.f, 0.f, 0.f, 0.f, 0.f, false, this);
			}
			else
			{
				Crowd->SpawnProjectile(At, Direction, AbilityEmitterPower, 780.f, 1, 0.f, 0.f, false, 19.f, this, TEXT("ability"));
			}
		}
		AbilityEmitterNext = Now + 0.58f;
	}
	else if (AbilityEmitter == EAbilityEmitter::DelayedBlast)
	{
		const int32 Hits = Crowd->ApplyAbilityImpact(At, DefaultDirection, AbilityEmitterRadius, 360.f,
			AbilityEmitterPower, 1.3f, 0.f, 124.f, 0.f, 0.f, false, this);
		SetHeroAbilityCue(EWS2AbilityCueShape::Burst, At, At, AbilityEmitterRadius, FColor(255, 167, 91), 0.5f, *Arena);
		MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::AbilityImpact), HeroAbilityCue.Origin);
		GameMode.QueueCameraImpact(At, EWS2CameraImpactKind::Ability);
		const FString Marker = FString::Printf(TEXT("ABILITY DETONATION hero=%s hits=%d radius=%.1f"), *HeroId, Hits, AbilityEmitterRadius);
		UE_LOG(LogWS2Ability, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
		AbilityEmitter = EAbilityEmitter::None;
	}
	else if (AbilityEmitter == EAbilityEmitter::Pull)
	{
		Crowd->ApplyAbilityImpact(At, DefaultDirection, AbilityEmitterRadius, 360.f, AbilityEmitterPower, 1.6f, 0.f, -54.f, 0.f, 0.f, false, this);
		AbilityEmitterNext = Now + 0.6f;
	}
}

void AWS2PlayerPawn::RunHeroAbilityProof(AWS2GameMode& GameMode)
{
	AWS2Arena* Arena = GameMode.GetArena();
	AWS2Crowd* Crowd = GameMode.GetCrowd();
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!Arena || !Crowd || Db.Enemies.IsEmpty() || !HasAuthority())
	{
		return;
	}
	const FString OriginalHero = HeroId;
	const FVector OriginalLocation = GetActorLocation();
	const FVector2D OriginalAim = AimDir;
	const bool bSavedInvulnerability = bInvulnerable;
	const FRotator OriginalRotation = GetActorRotation();
	const auto Report = [](const FString& Marker)
	{
		UE_LOG(LogWS2Ability, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
	};

	FVector2D Start(340.f, 360.f);
	Arena->ResolveCircle(Start, Radius);
	const FVector2D StartWorld = Arena->ArenaToWorld(Start);
	const FVector2D Forward(1.f, 0.f);
	WS2::FEnemyDef TargetDef = Db.Enemies[0];
	TargetDef.Hp = 360.f;
	TargetDef.Armor = 0.f;
	TargetDef.Dmg = 0.f;
	TargetDef.AI = TEXT("chase");

	for (const WS2::FHeroDef& Hero : Db.Heroes)
	{
		Crowd->ClearAll();
		ApplyHeroStats(Hero.Id);
		BuildVisual();
		SetActorLocation(FVector(StartWorld.X, StartWorld.Y, OriginalLocation.Z));
		AimDir = Forward;
		LastAbilityMove = FVector2D::ZeroVector;
		const int32 Front = Crowd->SpawnEnemy(TargetDef, Start + FVector2D(222.f, 0.f));
		const int32 Back = Crowd->SpawnEnemy(TargetDef, Start + FVector2D(-170.f, 0.f));
		ensure(Front != INDEX_NONE && Back != INDEX_NONE);
		Hp = MaxHp * 0.45f;
		bInvulnerable = false;
		DodgePct = 0.f;

		const EHeroPower Power = GetPower(Hero.Ability.Id);
		const bool bPassive = Power == EHeroPower::Emergency;
		const int32 ShotsBeforeAbility = Crowd->GetProjectileFires();
		bool bAccepted = false;
		if (bPassive)
		{
			const bool bManual = TryHeroAbility(GameMode, false);
			ApplyContactDamage(50000.f);
			bAccepted = !bManual && HeroAbilitySequence == 1 && !bDown && Hp > 0.f && FMath::IsNearlyEqual(Hp, MaxHp * 0.3f, 0.02f);
		}
		else
		{
			bAccepted = TryHeroAbility(GameMode, false);
		}
		const bool bRepeat = TryHeroAbility(GameMode, bPassive);
		Report(FString::Printf(TEXT("ABILITY MATRIX hero=%s id=%s accepted=%d effect=%d cooldown=%.3f repeat=%d passive=%d"),
			*Hero.Id, *Hero.Ability.Id, bAccepted ? 1 : 0, HeroAbilityLastEffect, HeroAbilityCooldownLength,
			bRepeat ? 1 : 0, bPassive ? 1 : 0));

		const auto EnemyHp = [&](int32 Index)
		{
			return Crowd->GetEnemies().IsValidIndex(Index) ? Crowd->GetEnemies()[Index].Hp : 0.f;
		};
		if (Power == EHeroPower::Water)
		{
			const float AfterFirst = EnemyHp(Front);
			TickHeroAbility(GameMode);
			const bool bWaitsForPressure = FMath::IsNearlyEqual(EnemyHp(Front), AfterFirst);
			AbilityEmitterNext = HeroAbilityNow();
			TickHeroAbility(GameMode);
			const float AfterSecond = EnemyHp(Front);
			AbilityEmitterNext = HeroAbilityNow();
			TickHeroAbility(GameMode);
			const float AfterThird = EnemyHp(Front);
			AbilityEmitterNext = HeroAbilityNow();
			TickHeroAbility(GameMode);
			const bool bThreePressureTicks = bWaitsForPressure && AfterFirst < TargetDef.Hp
				&& AfterSecond < AfterFirst && AfterThird < AfterSecond && FMath::IsNearlyEqual(EnemyHp(Front), AfterThird);
			Report(FString::Printf(WS2_PROOF_TEXT(TEXT("ABILITY WATER PROOF frontLoss=%.2f rearLoss=%.2f firstLoss=%.2f secondLoss=%.2f thirdLoss=%.2f timedPressure=%d projectiles=%d"), TEXT("%.2f%.2f%.2f%.2f%.2f%d%d")),
				TargetDef.Hp - EnemyHp(Front), TargetDef.Hp - EnemyHp(Back), TargetDef.Hp - AfterFirst,
				AfterFirst - AfterSecond, AfterSecond - AfterThird, bThreePressureTicks ? 1 : 0,
				Crowd->GetProjectileFires() - ShotsBeforeAbility));
		}
		else if (Power == EHeroPower::Mark)
		{
			const float FrontBefore = EnemyHp(Front);
			const float BackBefore = EnemyHp(Back);
			Crowd->DamageArea(Start, 300.f, 20.f, false, FString(), 0.f, 0.f, 0.f, 0.f);
			Report(FString::Printf(WS2_PROOF_TEXT(TEXT("ABILITY MARK PROOF frontLoss=%.2f rearLoss=%.2f"), TEXT("%.2f%.2f")),
				FrontBefore - EnemyHp(Front), BackBefore - EnemyHp(Back)));
		}
		else if (Power == EHeroPower::Dash)
		{
			const float HpBefore = Hp;
			ApplyContactDamage(18.f);
			const float ProtectedLoss = HpBefore - Hp;
			AbilityProtectionUntil = 0.f;
			ApplyContactDamage(18.f);
			Report(FString::Printf(WS2_PROOF_TEXT(TEXT("ABILITY DASH PROOF moved=%.1f protectedLoss=%.2f normalLoss=%.2f"), TEXT("%.1f%.2f%.2f")),
				FVector2D::Distance(Start, GetArenaPos()), ProtectedLoss, HpBefore - Hp));
		}
		else if (Power == EHeroPower::Heal)
		{
			Report(FString::Printf(WS2_PROOF_TEXT(TEXT("ABILITY HEAL PROOF gain=%.2f armor=%.2f poisonProtected=%d"), TEXT("%.2f%.2f%d")),
				Hp - MaxHp * 0.45f, AbilityArmorBonus, IsProtectedFromPoison() ? 1 : 0));
		}
		else if (Power == EHeroPower::Speech)
		{
			Report(FString::Printf(WS2_PROOF_TEXT(TEXT("ABILITY SPEECH PROOF frontLoss=%.2f rearLoss=%.2f text=%s cueSeconds=%.2f"), TEXT("%.2f%.2f%s%.2f")),
				TargetDef.Hp - EnemyHp(Front), TargetDef.Hp - EnemyHp(Back), *HeroAbilityCue.Text,
				HeroAbilityCue.EndTime - HeroAbilityCue.StartTime));
		}
		else if (Power == EHeroPower::Wisdom)
		{
			Report(FString::Printf(WS2_PROOF_TEXT(TEXT("ABILITY WISDOM PROOF heal=%.2f armor=%.2f attack=%.2f frontLoss=%.2f"), TEXT("%.2f%.2f%.2f%.2f")),
				Hp - MaxHp * 0.45f, AbilityArmorBonus, AbilityAttackBonus, TargetDef.Hp - EnemyHp(Front)));
		}
		else if (Power == EHeroPower::Bullseye)
		{
			const int32 HitsBefore = Crowd->GetProjectileHits();
			const float FrontBefore = EnemyHp(Front);
			const float BackBefore = EnemyHp(Back);
			TickHeroAbility(GameMode);
			const float EarlyLoss = FrontBefore - EnemyHp(Front) + BackBefore - EnemyHp(Back);
			AbilityEmitterNext = HeroAbilityNow();
			TickHeroAbility(GameMode);
			Report(FString::Printf(WS2_PROOF_TEXT(TEXT("ABILITY BULLSEYE PROOF darts=%d earlyLoss=%.2f frontLoss=%.2f rearLoss=%.2f"), TEXT("%d%.2f%.2f%.2f")),
				Crowd->GetProjectileHits() - HitsBefore, EarlyLoss, FrontBefore - EnemyHp(Front), BackBefore - EnemyHp(Back)));
		}
		else if (Power == EHeroPower::Emergency)
		{
			HeroAbilityReadyAt = 0.f;
			const bool bAfterCooldownSameWave = TryHeroAbility(GameMode, true);
			Report(FString::Printf(WS2_PROOF_TEXT(TEXT("ABILITY EMERGENCY PROOF hpFraction=%.3f secondSameWave=%d"), TEXT("%.3f%d")),
				Hp / MaxHp, bAfterCooldownSameWave ? 1 : 0));
		}
		else if (Power == EHeroPower::Fortune || Power == EHeroPower::Kiosk)
		{
			Report(FString::Printf(WS2_PROOF_TEXT(TEXT("ABILITY DROP PROOF id=%s pickups=%d"), TEXT("%s%d")), *Hero.Ability.Id, Crowd->GetPickupCount()));
		}
		else if (Power == EHeroPower::Turret || Power == EHeroPower::Blast)
		{
			const int32 ShotsBefore = Crowd->GetProjectileFires();
			const float FrontBefore = EnemyHp(Front);
			const float BackBefore = EnemyHp(Back);
			TickHeroAbility(GameMode);
			const float EarlyLoss = FrontBefore - EnemyHp(Front) + BackBefore - EnemyHp(Back);
			AbilityEmitterNext = HeroAbilityNow();
			TickHeroAbility(GameMode);
			Report(FString::Printf(WS2_PROOF_TEXT(TEXT("ABILITY EMITTER PROOF id=%s shots=%d earlyLoss=%.2f frontLoss=%.2f rearLoss=%.2f"), TEXT("%s%d%.2f%.2f%.2f")),
				*Hero.Ability.Id, Crowd->GetProjectileFires() - ShotsBefore, EarlyLoss,
				FrontBefore - EnemyHp(Front), BackBefore - EnemyHp(Back)));
		}
		bDown = false;
	}

	ApplyHeroStats(TEXT("nova"));
	const WS2::FHeroAbilityDef* Nova = FindAbility(HeroId);
	if (Nova)
	{
		TryHeroAbility(GameMode, false);
		const float BaseBonus = GetAttackSpeedPct() - AttackSpeedPct;
		const float BeforeCd = HeroAbilityCooldownLength;
		ResetHeroAbility();
		ApplyStat(TEXT("abilityRank"), 1.f);
		ApplyStat(TEXT("abilityCdMod"), 12.f);
		TryHeroAbility(GameMode, false);
		Report(FString::Printf(WS2_PROOF_TEXT(TEXT("ABILITY UPGRADE PROOF rank=%d base=%.2f boosted=%.2f cdBefore=%.3f cdAfter=%.3f"), TEXT("%d%.2f%.2f%.3f%.3f")),
			GetHeroAbilityHud().Rank, BaseBonus, GetAttackSpeedPct() - AttackSpeedPct, BeforeCd, HeroAbilityCooldownLength));
	}

	Crowd->ClearAll();
	ApplyHeroStats(OriginalHero);
	BuildVisual();
	SetActorLocationAndRotation(OriginalLocation, OriginalRotation);
	AimDir = OriginalAim;
	bInvulnerable = bSavedInvulnerability;
}
