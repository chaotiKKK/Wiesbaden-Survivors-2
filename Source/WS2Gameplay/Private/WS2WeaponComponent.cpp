#include "WS2WeaponComponent.h"

#include "WS2HeroHandPose.h"

#include "WS2Audio.h"
#include "WS2Crowd.h"
#include "WS2Dart.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2ProjectileCover.h"
#include "WS2WeaponCadence.h"
#include "WS2WeaponVisualProfile.h"
#include "WS2WeaponFusion.h"
#include "WS2PlayerPawn.h"
#include "GameFramework/PlayerState.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Weapon, Log, All);

namespace
{
	constexpr float BloomPerShotScale = 0.22f;
	constexpr float BloomPerShotMin = 0.012f;
	constexpr float BloomPerShotMax = 0.05f;
	constexpr float BloomMaxScale = 1.8f;
	constexpr float BloomMaxMin = 0.09f;
	constexpr float BloomMaxCap = 0.16f;
	constexpr float BloomRecoveryDelay = 0.18f;
	constexpr float BloomRecoverySeconds = 0.55f;
	float AuraRadius(float WeaponRange)
	{
		return 220.f + WeaponRange * 0.25f;
	}

	float ChainRange(const WS2::FWeaponTier& Tier)
	{
		return Tier.ChainRange > 0.f ? Tier.ChainRange : 170.f;
	}

	bool TraceDarts()
	{
		static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2darttrace"));
		return bTrace;
	}

	// Auto-aim fires at the target's current position. Slow projectiles need the
	// predicted position instead, or a walking enemy is missed by a full body
	// width at range. -ws2nolead restores the old point-blank aim for A/B runs.
	bool LeadMovingTargets()
	{
		static const bool bLead = !FParse::Param(FCommandLine::Get(), TEXT("ws2nolead"));
		return bLead;
	}

	// Gute Ratschläge and the other pierce weapons advertise follow-through
	// hits. -ws2nopierceaim restores nearest-body targeting for A/B runs.
	bool AimThroughPierceLines()
	{
		static const bool bLineAim = !FParse::Param(FCommandLine::Get(), TEXT("ws2nopierceaim"));
		return bLineAim;
	}

	void TraceDartReload(const AWS2PlayerPawn& Pawn, const TCHAR* Phase, int32 Rounds)
	{
		if (TraceDarts())
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("DART RELOAD pawn=%s phase=%s remaining=%d duration=%.3f at=%.6f"),
				*Pawn.GetName(), Phase, Rounds, WS2Dart::ReloadSeconds, Pawn.GetWorld()->GetTimeSeconds()));
		}
	}
}

UWS2WeaponComponent::UWS2WeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	Rng = FWS2Rng(0xC0FFEEull);
}

void UWS2WeaponComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerPawn = Cast<AWS2PlayerPawn>(GetOwner());
	GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;

	if (WeaponId.IsEmpty() && bAutoEquipDefault)
	{
		SetWeapon(TEXT("pistol"));
	}
}

void UWS2WeaponComponent::ResetProofRandomStream()
{
	Rng = FWS2Rng(0xC0FFEEull);
}

void UWS2WeaponComponent::ClearWeapon()
{
	CancelDartThrow();
	AutoAim.Reset();
	WeaponId.Reset();
	FusionDonors.Reset();
	Def = nullptr;
	Tier = 0;
	Cooldown = 0.f;
	SpreadBloom = 0.f;
	LastShotSpread = 0.f;
	LastShotBloom = 0.f;
	LastShotAt = 0.f;
	bAutoFireEnabled = true;
	DartRoundsRemaining = INDEX_NONE;
	LastBehavior.Reset();
	RefreshDartMagazineView();
}

void UWS2WeaponComponent::SetWeapon(const FString& InWeaponId, int32 InTier)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	const bool bHadDarts = DartRoundsRemaining != INDEX_NONE;
	const FString PreviousId = WeaponId;
	if (InWeaponId != PreviousId) FusionDonors.Reset();

	Def = Db.FindWeapon(InWeaponId);
	WeaponId = InWeaponId;
	Tier = FMath::Max(0, InTier);

	if (!Def)
	{
		for (const WS2::FWeaponDef& Candidate : Db.Weapons)
		{
			if (Candidate.Tiers.Num() > 0)
			{
				Def = &Candidate;
				WeaponId = Candidate.Id;
				break;
			}
		}
	}

	if (WeaponId != PreviousId || !bHadDarts)
	{
		CancelDartThrow();
		Cooldown = 0.f;
		SpreadBloom = 0.f;
		LastShotSpread = 0.f;
		LastShotBloom = 0.f;
		LastShotAt = 0.f;
		bAutoFireEnabled = true;
		DartRoundsRemaining = Def && WeaponId == TEXT("dart") ? WS2Dart::MagazineSize : INDEX_NONE;
		AutoAim.Reset();
		RefreshDartMagazineView();
	}

	const WS2::FWeaponTier* TierData = Def && Def->Tiers.Num() > 0 ? &Def->GetTier(Tier) : nullptr;
	if (TierData && OwnerPawn && OwnerPawn->HasAuthority())
	{
		const EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(Def->Id, Def->Kind, TierData->Element);
		WS2Audio::PrimeCue(GetWorld(), WS2WeaponVisual::SoundFor(Def->Id, Style));
	}
	UE_LOG(LogWS2Weapon, Display, TEXT("Weapon set: %s (tier %d/%d, kind=%s, element=%s)"),
		Def ? *Def->Name : TEXT("none"), Tier + 1, Def ? Def->Tiers.Num() : 0,
		Def ? *Def->Kind : TEXT("-"), TierData && !TierData->Element.IsEmpty() ? *TierData->Element : TEXT("none"));
}

WS2::FWeaponTier UWS2WeaponComponent::GetEffectiveTier() const
{
	if (!Def || Def->Tiers.IsEmpty()) return WS2::FWeaponTier{};
	const WS2::FWeaponTier& Base = Def->GetTier(Tier);
	if (FusionDonors.IsEmpty()) return Base;
	TArray<WS2::FWeaponTier, TInlineAllocator<WS2WeaponFusion::MaxIngredients - 1>> Donors;
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	for (const FWS2FusionIngredient& Part : FusionDonors)
	{
		const WS2::FWeaponDef* Donor = Db.FindWeapon(Part.Id);
		if (Donor && Donor->Tiers.IsValidIndex(Part.Tier)) Donors.Add(Donor->Tiers[Part.Tier]);
	}
	return WS2WeaponFusion::BuildTier(Base, Donors, WS2WeaponFusion::MatchRecipe(WeaponId, FusionDonors));
}

FString UWS2WeaponComponent::GetDisplayName() const
{
	FString Name = Def ? Def->Name : FString(TEXT("-"));
	if (FusionDonors.IsEmpty()) return Name;
	const WS2WeaponFusion::FRecipe* Recipe = WS2WeaponFusion::MatchRecipe(WeaponId, FusionDonors);
	const FString Prefix = Recipe ? Recipe->Name : FString(TEXT("Experiment"));
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	for (const FWS2FusionIngredient& Part : FusionDonors)
	{
		const WS2::FWeaponDef* Donor = Db.FindWeapon(Part.Id);
		Name += TEXT(" + ") + (Donor ? Donor->Name : Part.Id);
	}
	return Prefix + TEXT(" [") + Name + TEXT("]");
}

void UWS2WeaponComponent::RestoreCheckpointTiming(float InCooldown, uint64 InRandomState, int32 InDartRounds)
{
	CancelDartThrow();
	AutoAim.Reset();
	Cooldown = InCooldown;
	SpreadBloom = 0.f;
	LastShotSpread = 0.f;
	LastShotBloom = 0.f;
	bAutoFireEnabled = true;
	Rng.State = InRandomState;
	if (DartRoundsRemaining != INDEX_NONE)
	{
		DartRoundsRemaining = InDartRounds == INDEX_NONE ? WS2Dart::MagazineSize : InDartRounds;
	}
	RefreshDartMagazineView();
}

void UWS2WeaponComponent::RefreshDartMagazineView() const
{
	if (AWS2PlayerPawn* Pawn = Cast<AWS2PlayerPawn>(GetOwner()))
	{
		Pawn->RefreshDartMagazineView();
	}
}

void UWS2WeaponComponent::StartDartThrow(const FVector2D& From, const FVector2D& Target, bool bFromInput)
{
	if (OwnerPawn->HasWaterAbilityPressure())
	{
		return;
	}
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	AutoAim.LockForSalvo(Now, WS2WeaponVisual::DartWindupSeconds);
	const FVector2D Offset = Target - From;
	PendingDartOffset = Offset.IsNearlyZero() ? OwnerPawn->GetAimDir() * GetRange() : Offset;
	bManualDartThrow = bFromInput;
	Cooldown = WS2WeaponCadence::Windup(Cooldown, WS2WeaponVisual::DartWindupSeconds);
	OwnerPawn->PrepareDartThrow(PendingDartOffset.GetValue().GetSafeNormal(), Cooldown, OwnerPawn->GetWeaponSlot(this));
}

void UWS2WeaponComponent::CancelDartThrow()
{
	if (PendingDartOffset.IsSet())
	{
		PendingDartOffset.Reset();
		if (OwnerPawn)
		{
			OwnerPawn->CancelDartThrow();
		}
	}
}

FVector2D UWS2WeaponComponent::ConsumePendingDartTarget(const FVector2D& From)
{
	const FVector2D Offset = PendingDartOffset.GetValue();
	PendingDartOffset.Reset();
	return From + Offset;
}

float UWS2WeaponComponent::GetAutoAimClearance(const WS2::FWeaponTier& TierData) const
{
	if (!Def)
	{
		return 2.f;
	}
	const FString& Kind = Def->Kind;
	if (Kind == TEXT("melee") || Kind == TEXT("aura"))
	{
		return -1.f;
	}
	const bool bGiftblick = Def->Id == TEXT("giftblick");
	const bool bHose = Kind == TEXT("stream");
	const bool bChain = Kind == TEXT("chain");
	const bool bProjectile = !bChain && !bHose && Kind != TEXT("hitscan");
	if (bGiftblick || bHose || bChain || Kind == TEXT("hitscan"))
	{
		return 2.f;
	}
	return bProjectile ? WS2ProjectileCover::FriendlyRadius(TierData.BlastRadius) : 2.f;
}

bool UWS2WeaponComponent::SelectAutoAimTarget(const FVector2D& From, float TargetRange, float Clearance,
	bool bMeasureToEnemyEdge, FVector2D& OutTarget, FVector2D* OutVelocity, int32 MaxPierceFollowThrough)
{
	AWS2Crowd* Crowd = GameMode ? GameMode->GetCrowd() : nullptr;
	if (!Crowd || !OwnerPawn)
	{
		return false;
	}
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	return Crowd->FindAutoAimTarget(From, TargetRange, Clearance, bMeasureToEnemyEdge, AutoAim, OutTarget, OutVelocity,
		Now, MaxPierceFollowThrough);
}

float UWS2WeaponComponent::GetRange() const
{
	const float Multiplier = OwnerPawn ? OwnerPawn->GetRangeMultiplier() : 1.f;
	if (Def && Def->Kind == TEXT("melee"))
	{
		// Keep movement and positioning meaningful even after many range pickups.
		const float Base = Def->MeleeRange > 0.f ? FMath::Clamp(Def->MeleeRange, 60.f, 180.f) : 145.f;
		return Base * FMath::Clamp(Multiplier, .5f, 1.5f);
	}
	return 470.f * Multiplier;
}

float UWS2WeaponComponent::GetAttackInterval() const
{
	if (!Def || Def->Tiers.IsEmpty())
	{
		return 0.f;
	}
	const float AttackSpeed = 1.f + (OwnerPawn ? OwnerPawn->GetAttackSpeedPct() / 100.f : 0.f);
	return FMath::Max(0.04f, Def->GetTier(Tier).Cooldown / AttackSpeed);
}

bool UWS2WeaponComponent::IsSpreadBloomEnabled()
{
	static const bool bEnabled = !FParse::Param(FCommandLine::Get(), TEXT("ws2norecoilbloom"));
	return bEnabled;
}

float UWS2WeaponComponent::GetBaseSpread() const
{
	if (!Def || Def->Tiers.IsEmpty() || DartRoundsRemaining != INDEX_NONE)
	{
		return 0.f;
	}
	const WS2::FWeaponTier& TierData = Def->GetTier(FMath::Clamp(Tier, 0, Def->Tiers.Num() - 1));
	if (Def->Kind == TEXT("cone"))
	{
		return TierData.ConeRadians > 0.f ? TierData.ConeRadians * 0.5f : FMath::Max(0.35f, TierData.Spread);
	}
	return TierData.Spread;
}

float UWS2WeaponComponent::GetEffectiveSpread() const
{
	return GetBaseSpread() + SpreadBloom;
}

float UWS2WeaponComponent::GetBloomPerShot() const
{
	return FMath::Clamp(GetBaseSpread() * BloomPerShotScale, BloomPerShotMin, BloomPerShotMax);
}

float UWS2WeaponComponent::GetBloomMax() const
{
	return FMath::Clamp(GetBaseSpread() * BloomMaxScale, BloomMaxMin, BloomMaxCap);
}

void UWS2WeaponComponent::UpdateSpreadBloom(float DeltaTime)
{
	if (SpreadBloom <= 0.f)
	{
		return;
	}
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const float Now = World->GetTimeSeconds();
	if (Now - LastShotAt <= BloomRecoveryDelay)
	{
		return;
	}
	SpreadBloom = FMath::Max(0.f, SpreadBloom - (GetBloomMax() / BloomRecoverySeconds) * DeltaTime);
}

void UWS2WeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!OwnerPawn)
	{
		OwnerPawn = Cast<AWS2PlayerPawn>(GetOwner());
	}
	if (!OwnerPawn || !OwnerPawn->HasAuthority())
	{
		// Auto-fire is server-authoritative; remote clients see the replicated
		// projectiles and hit flashes instead of running a second simulation.
		return;
	}
	if (!GameMode)
	{
		GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
	}
	if (!Def || !GameMode || GameMode->HasFinishedRun() || GameMode->IsWeaponAudioProofActive() || Def->Tiers.IsEmpty())
	{
		CancelDartThrow();
		return;
	}

	// Bloom recovers on the game clock even while auto-fire is paused for
	// the proof's recovery measurement.
	UpdateSpreadBloom(DeltaTime);
	if (!bAutoFireEnabled)
	{
		return;
	}

	const bool bDart = DartRoundsRemaining != INDEX_NONE;
	Cooldown = WS2WeaponCadence::Advance(Cooldown, DeltaTime);
	if (DartRoundsRemaining == 0 && Cooldown <= 0.f)
	{
		Cooldown = 0.f;
		DartRoundsRemaining = WS2Dart::MagazineSize;
		RefreshDartMagazineView();
		TraceDartReload(*OwnerPawn, TEXT("ready"), DartRoundsRemaining);
	}
	if (OwnerPawn->bDown || GameMode->IsShopOpen() || OwnerPawn->HasWaterAbilityPressure())
	{
		CancelDartThrow();
		return;
	}
	if (PendingDartOffset.IsSet())
	{
		if (Cooldown <= 0.f)
		{
			const FVector2D From = OwnerPawn->GetArenaPos();
			FireAt(From, ConsumePendingDartTarget(From), bManualDartThrow);
		}
		return;
	}
	if (DartRoundsRemaining == 0 || Cooldown > (bDart ? WS2WeaponVisual::DartWindupSeconds : 0.f))
	{
		return;
	}

	AWS2Crowd* Crowd = GameMode->GetCrowd();
	if (!Crowd)
	{
		return;
	}

	const FVector2D From = OwnerPawn->GetArenaPos();
	if (const TOptional<FVector2D>& GripDir = WS2HeroHandPose::ProofDirection();
		GripDir.IsSet() && GetWorld()->GetNetMode() == NM_Standalone)
	{
		const FVector2D Target = From + GripDir.GetValue() * 320.0;
		if (bDart)
		{
			StartDartThrow(From, Target, true);
		}
		else
		{
			FireAt(From, Target, true);
		}
		return;
	}
	FVector2D Target;
	const FString& Kind = Def->Kind;
	const WS2::FWeaponTier TierData = GetEffectiveTier();
	const bool bMelee = Kind == TEXT("melee");
	const bool bAura = Kind == TEXT("aura");
	const bool bChain = Kind == TEXT("chain");
	const bool bGiftblick = Def->Id == TEXT("giftblick");
	const bool bHose = Kind == TEXT("stream");
	const bool bProjectile = !bMelee && !bAura && !bChain && !bHose && Kind != TEXT("hitscan");
	const float Clearance = GetAutoAimClearance(TierData);
	const float Range = GetRange();
	// Automatic aiming stops at the weapon's own reach. Only the maintained stream
	// keeps its longer solid reach, because its damage line ends where it is drawn.
	float TargetRange = bHose ? Range * 1.4f : Range;
	if (bAura)
	{
		TargetRange = AuraRadius(Range);
	}
	else if (bChain)
	{
		TargetRange = ChainRange(TierData);
	}
	FVector2D TargetVelocity = FVector2D::ZeroVector;
	// Campaign-proof harness only: a living boss gets weapon attacks while in
	// reach. Normal players keep the standard priority auto-aim.
	const bool bProofBossTarget = OwnerPawn->IsProofBossFocus()
		&& (OwnerPawn->IsProofClearCloseAdds()
			? Crowd->FindProofFocusTarget(From, TargetRange, OwnerPawn->GetProofAddThreatRange(), Target, Clearance)
			: Crowd->FindAliveBossInReach(From, TargetRange, Target, Clearance));
	const int32 PierceTargets = bMelee || bAura || bChain || bHose || bGiftblick || bDart
		|| Def->Id == TEXT("getraenkekisten") ? 0
		: FMath::Max(0.f, FMath::FloorToInt(TierData.Pierce + OwnerPawn->GetPierceBonus()));
	const int32 PierceFollowThrough = !bProofBossTarget && bProjectile && PierceTargets >= 1 && AimThroughPierceLines()
		? PierceTargets : 0;
	// No line of sight means no shot: the selector only returns visible targets.
	if (!bProofBossTarget && !SelectAutoAimTarget(From, TargetRange, Clearance, bMelee || bAura, Target, &TargetVelocity,
		PierceFollowThrough))
	{
		return;
	}

	if (bProjectile && !bGiftblick && Def->Id != TEXT("getraenkekisten") && LeadMovingTargets()
		&& TargetVelocity.SizeSquared() > 1.0)
	{
		const EWS2WeaponStyle PredictStyle = WS2WeaponVisual::StyleFor(Def->Id, Kind, TierData.Element);
		const bool bCharge = Kind == TEXT("charge");
		const bool bFastRound = !bDart && (PredictStyle == EWS2WeaponStyle::Brass || PredictStyle == EWS2WeaponStyle::Slug
			|| PredictStyle == EWS2WeaponStyle::Scatter || PredictStyle == EWS2WeaponStyle::Rail);
		const float ProjectileSpeed = TierData.Speed * (bFastRound ? 1.75f : bCharge ? 1.15f : 1.f);
		if (ProjectileSpeed > 1.f)
		{
			const FVector2D ToTarget = Target - From;
			const FVector2D AimDirection = ToTarget.GetSafeNormal();
			const float FlightSeconds = FMath::Clamp(static_cast<float>(ToTarget.Size() / ProjectileSpeed)
				+ (bDart ? WS2WeaponCadence::Windup(Cooldown, WS2WeaponVisual::DartWindupSeconds) : 0.f),
				0.f, bDart ? 1.25f : 1.f);
			FVector2D Lead = TargetVelocity * FlightSeconds;
			if (PierceFollowThrough > 0)
			{
				// Shift only along the firing line so the chosen pierce lane is kept.
				Lead = AimDirection * FVector2D::DotProduct(Lead, AimDirection);
			}
			const FVector2D LeadTarget = Target + Lead.GetClampedToMaxSize(180.0);
			FVector2D Probe = LeadTarget;
			const AWS2Arena* Arena = GameMode->GetArena();
			WS2ProjectileCover::FHit Wall;
			const bool bLeadForward = FVector2D::DotProduct(LeadTarget - From, ToTarget) > 0.0;
			const bool bLeadBlocked = !bLeadForward || (Arena && (Arena->ResolveCircle(Probe, Clearance)
				|| WS2ProjectileCover::FirstContact(From, LeadTarget, Clearance, Arena->Blocks, Wall)));
			if (!bLeadBlocked)
			{
				Target = LeadTarget;
			}
		}
	}

	if (bDart)
	{
		StartDartThrow(From, Target, false);
	}
	else
	{
		FireAt(From, Target);
	}
}

void UWS2WeaponComponent::FireFromInput()
{
	const bool bDart = DartRoundsRemaining != INDEX_NONE;
	if (DartRoundsRemaining == 0 || Cooldown > (bDart ? WS2WeaponVisual::DartWindupSeconds : 0.f) || PendingDartOffset.IsSet()
		|| !OwnerPawn || !OwnerPawn->HasAuthority() || OwnerPawn->bDown || !GameMode || GameMode->HasFinishedRun()
		|| !Def || Def->Tiers.IsEmpty() || OwnerPawn->HasWaterAbilityPressure()
		|| GameMode->IsShopOpen() || !GetWorld() || GetWorld()->IsPaused())
	{
		return;
	}
	if (AWS2Crowd* Crowd = GameMode->GetCrowd())
	{
		const FVector2D From = OwnerPawn->GetArenaPos();
		const WS2::FWeaponTier TierData = GetEffectiveTier();
		const FString& Kind = Def->Kind;
		const bool bMelee = Kind == TEXT("melee");
		const bool bAura = Kind == TEXT("aura");
		const float Range = GetRange();
		float TargetRange = Kind == TEXT("stream") ? Range * 1.4f : Range;
		if (bAura)
		{
			TargetRange = AuraRadius(Range);
		}
		else if (Kind == TEXT("chain"))
		{
			TargetRange = ChainRange(TierData);
		}
		FVector2D Target;
		if (!SelectAutoAimTarget(From, TargetRange, GetAutoAimClearance(TierData), bMelee || bAura, Target, nullptr, 0))
		{
			return;
		}
		if (bDart)
		{
			StartDartThrow(From, Target, true);
		}
		else
		{
			FireAt(From, Target, true);
		}
	}
}

bool UWS2WeaponComponent::FireProofOnce()
{
	if (!OwnerPawn || OwnerPawn->bDown || !Def || Def->Tiers.IsEmpty() || !GameMode || GameMode->HasFinishedRun()
		|| DartRoundsRemaining == 0 || OwnerPawn->HasWaterAbilityPressure())
	{
		return false;
	}
	AWS2Crowd* Crowd = GameMode ? GameMode->GetCrowd() : nullptr;
	if (!Crowd)
	{
		return false;
	}

	const FVector2D From = OwnerPawn->GetArenaPos();
	const WS2::FWeaponTier TierData = GetEffectiveTier();
	const FString& Kind = Def->Kind;
	const bool bMelee = Kind == TEXT("melee");
	const bool bAura = Kind == TEXT("aura");
	FVector2D Target;
	if (!SelectAutoAimTarget(From, 2500.f, GetAutoAimClearance(TierData), bMelee || bAura, Target, nullptr, 0))
	{
		return false;
	}
	CancelDartThrow();
	Cooldown = 0.f;
	FireAt(From, Target, true);
	return true;
}

void UWS2WeaponComponent::FireAt(const FVector2D& From, const FVector2D& Target, bool bFromInput)
{
	AWS2Crowd* Crowd = GameMode ? GameMode->GetCrowd() : nullptr;
	if (!Crowd || !Def || Def->Tiers.IsEmpty() || !OwnerPawn || OwnerPawn->bDown || GameMode->HasFinishedRun()
		|| OwnerPawn->HasWaterAbilityPressure())
	{
		return;
	}

	Crowd->BeginWeaponProofShot();
	const WS2::FWeaponTier TierData = GetEffectiveTier();
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FElementDef* Element = TierData.Element.IsEmpty() ? nullptr
		: Db.FindElement(TierData.Element == TEXT("fire_ice") ? FString(TEXT("fire")) : TierData.Element);
	const FVector2D Delta = Target - From;
	const FVector2D Direction = Delta.IsNearlyZero() ? OwnerPawn->GetAimDir() : Delta.GetSafeNormal();
	const bool bMelee = Def->Kind == TEXT("melee") || Def->Kind == TEXT("aura");
	const float ClassPct = bMelee ? OwnerPawn->GetMeleePct() : OwnerPawn->GetRangedPct();
	const float ElementBonus = Element ? OwnerPawn->GetElementPct() * 0.3f : 0.f;
	const float DamageScale = 1.f + (OwnerPawn->GetDamagePct() + ClassPct + ElementBonus) / 100.f;
	const bool bCrit = Rng.Chance(FMath::Clamp(TierData.Crit + OwnerPawn->GetCritPct() / 100.f, 0.f, 0.95f));
	const float CritMultiplier = TierData.CritDmg * (1.f + OwnerPawn->GetCritDmgPct() / 100.f);
	const float Damage = TierData.Damage * DamageScale * (bCrit ? CritMultiplier : 1.f);
	const float Knockback = TierData.Knockback * (1.f + OwnerPawn->GetKnockbackPct() / 100.f);

	const float Lifesteal = FMath::Max(0.f, TierData.Lifesteal + OwnerPawn->GetLifestealPct());
	const FString& Kind = Def->Kind;
	const bool bDart = DartRoundsRemaining != INDEX_NONE;
	const bool bCrate = Def->Id == TEXT("getraenkekisten");
	const float AttackInterval = GetAttackInterval();
	// Spread bloom applies to projectile shots only; the telemetry below is
	// read by the fire-rate proof after every chaingun shot.
	bool bApplyBloom = false;
	float ShotSpread = TierData.Spread;
	float ShotBloom = 0.f;
	const bool bGiftblick = Def->Id == TEXT("giftblick");
	const EWS2WeaponStyle BaseStyle = WS2WeaponVisual::StyleFor(Def->Id, Kind, Def->GetTier(Tier).Element);
	EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(Def->Id, Kind, TierData.Element);
	const WS2WeaponFusion::FRecipe* Recipe = FusionDonors.IsEmpty() ? nullptr : WS2WeaponFusion::MatchRecipe(WeaponId, FusionDonors);
	const FName FusionId = Recipe ? FName(*Recipe->Id) : NAME_None;
	if (Recipe)
	{
		Style = WS2WeaponVisual::FusionStyleFor(Recipe->Id, Style);
	}
	const int32 WeaponSlot = OwnerPawn->GetWeaponSlot(this);
	// Turn the weapon to the shot direction before any effect is placed. The
	// muzzle flash, projectile and stream must leave the barrel the player is
	// about to see, not the previous frame's pose.
	if (bGiftblick)
	{
		// The eye beam does not aim the held model, but the model must still be
		// the giftblick and not the weapon that fired before it.
		OwnerPawn->PresentWeaponId(Def->Id, WeaponSlot);
		OwnerPawn->UpdateWeaponPresentation();
	}
	else
	{
		OwnerPawn->PlayWeaponAttack(Def->Id, Direction, Style, WeaponSlot);
		OwnerPawn->UpdateWeaponPresentation();
	}
	LastBehavior = Kind;
	int32 Hits = 0;
	float RemovedHp = 0.f;
	float* DamageDealt = Lifesteal > 0.f ? &RemovedHp : nullptr;

	if (Kind == TEXT("melee"))
	{
		const float Arc = TierData.Arc > 0.f ? TierData.Arc : 140.f;
		const float Range = GetRange();
		Crowd->RegisterShot();
		Crowd->EmitWeaponFx(EWS2WeaponFxKind::Sweep, Style, From, From + Direction * Range, Range, Arc,
			nullptr, WeaponSlot, FName(*Def->Id), FusionId);
		Hits = Crowd->DamageArc(From, Direction, Range, Arc, Damage, bCrit, TierData.Element,
			TierData.SlowTime, TierData.Burn, TierData.Stun, TierData.ArmorPierce, Knockback, DamageDealt, Style, OwnerPawn, Def->Id,
			TierData.Slow);
		LastBehavior = FString::Printf(TEXT("melee arc=%.0f range=%.0f hits=%d"), Arc, Range, Hits);
	}
	else if (bGiftblick)
	{
		const AWS2Arena* Arena = GameMode->GetArena();
		if (!Arena)
		{
			return;
		}
		const FVector VisualOrigin = OwnerPawn->GetEyeBeamOrigin(Direction);
		const FVector2D Eye = Arena->WorldToArena(FVector2D(VisualOrigin));
		const FVector2D ToTarget = Target - Eye;
		const FVector2D Gaze = ToTarget.IsNearlyZero() ? Direction : ToTarget.GetSafeNormal();
		float Range = GetRange();
		WS2ProjectileCover::FHit Block;
		if (WS2ProjectileCover::FirstContact(Eye, Eye + Gaze * Range, 2.0, Arena->Blocks, Block))
		{
			Range *= static_cast<float>(Block.Time);
		}
		Crowd->RegisterShot();
		if (Range > 1.f)
		{
			Crowd->EmitWeaponFx(EWS2WeaponFxKind::Beam, Style, Eye, Eye + Gaze * Range, 0.f, 0.f, &VisualOrigin, WeaponSlot, FName(*Def->Id), FusionId);
			Hits = Crowd->DamageLine(Eye, Gaze, Range, Damage, bCrit, TierData.Element,
				TierData.SlowTime, TierData.Burn, TierData.Stun, TierData.ArmorPierce, DamageDealt, Style, 0.f, 28.f, false, 0.f, OwnerPawn, Def->Id,
				TierData.Slow);
		}
		LastBehavior = FString::Printf(TEXT("giftblick range=%.1f hits=%d"), Range, Hits);
		static const bool bTraceGaze = FParse::Param(FCommandLine::Get(), TEXT("ws2giftblicktrace"));
		if (bTraceGaze)
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("GIFTBLICK hero=%s eyesZ=%.1f range=%.1f hits=%d"),
				*OwnerPawn->HeroId, VisualOrigin.Z, Range, Hits));
		}
	}
	else if (Kind == TEXT("stream"))
	{
		const AWS2Arena* Arena = GameMode->GetArena();
		if (!Arena)
		{
			return;
		}
		const FVector Nozzle = OwnerPawn->GetWeaponEmitterWorld(Def->Id, Direction, Style, WeaponSlot);
		const FVector2D Start = Arena->WorldToArena(FVector2D(Nozzle));
		const FVector2D ToTarget = Target - Start;
		const FVector2D Aim = FVector2D::DotProduct(ToTarget, Direction) > 0.0 ? ToTarget.GetSafeNormal() : Direction;
		const float Width = 18.f + Tier * 2.f;
		const FVector2D End = Crowd->SustainWaterHose(*OwnerPawn, Nozzle, Start + Aim * (GetRange() * 1.4f),
			AttackInterval, Width, WeaponSlot, FName(*Def->Id), Style, FusionId);
		Crowd->RegisterShot();
		const float Reach = FVector2D::Distance(Start, End);
		if (Reach > 1.f)
		{
			Hits = Crowd->DamageLine(Start, Aim, Reach, Damage, bCrit, TierData.Element,
				FMath::Max(TierData.SlowTime, 0.45f), TierData.Burn, TierData.Stun, TierData.ArmorPierce,
				DamageDealt, Style, Knockback, Width * 0.68f, /*bRespectCover=*/true, 0.f, OwnerPawn, Def->Id, TierData.Slow);
			Crowd->RegisterHit(Hits);
		}
		LastBehavior = FString::Printf(TEXT("stream range=%.1f hits=%d"), Reach, Hits);
		static const bool bTraceHose = FParse::Param(FCommandLine::Get(), TEXT("ws2hosetrace"));
		if (bTraceHose)
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("WATER HOSE pressure=%.3f reach=%.1f hits=%d projectile=0"),
				AttackInterval, Reach, Hits));
		}
	}
	else if (Kind == TEXT("hitscan"))
	{
		const float Range = FMath::Max(900.f, GetRange() * 2.f);
		const FVector Emitter = OwnerPawn->GetWeaponEmitterWorld(Def->Id, Direction, Style, WeaponSlot);
		FVector2D BeamStart = From;
		FVector2D BeamDirection = Direction;
		if (const AWS2Arena* Arena = GameMode->GetArena())
		{
			const FVector2D Muzzle = Arena->WorldToArena(FVector2D(Emitter));
			const FVector2D ToTarget = Target - Muzzle;
			WS2ProjectileCover::FHit Between;
			// Do not let an orbiting muzzle fire through nearby cover or past a close target.
			if (FVector2D::DotProduct(ToTarget, Direction) > 2.0
				&& !WS2ProjectileCover::FirstContact(From, Muzzle, 2.0, Arena->Blocks, Between))
			{
				BeamStart = Muzzle;
				BeamDirection = ToTarget.GetSafeNormal();
			}
		}
		Crowd->RegisterShot();
		// Hitscan weapons (railgun) also need a visible flash at the barrel mouth;
		// the beam alone reads as a missing muzzle effect.
		const FVector2D MuzzleFx = From + FVector2D(Emitter - OwnerPawn->GetActorLocation());
		const float MuzzleMoveScale = OwnerPawn->MovedDuringLastStep() ? 1.12f : 1.0f;
		Crowd->EmitWeaponFx(EWS2WeaponFxKind::Muzzle, Style, MuzzleFx, MuzzleFx + Direction * 30.f,
			MuzzleMoveScale, 0.f, &Emitter, WeaponSlot, FName(*Def->Id), FusionId);
		Crowd->EmitWeaponFx(EWS2WeaponFxKind::Beam, Style, BeamStart, BeamStart + BeamDirection * Range, 0.f, 0.f, &Emitter, WeaponSlot, FName(*Def->Id), FusionId);
		Hits = Crowd->DamageLine(BeamStart, BeamDirection, Range, Damage, bCrit,
			TierData.Element, TierData.SlowTime, TierData.Burn, TierData.Stun, TierData.ArmorPierce, DamageDealt, Style, 0.f, 28.f, false, 0.f, OwnerPawn, Def->Id,
			TierData.Slow);
		LastBehavior = FString::Printf(TEXT("hitscan pierce=all hits=%d"), Hits);
	}
	else if (Kind == TEXT("aura"))
	{
		const float Radius = AuraRadius(GetRange());
		Crowd->RegisterShot();
		const bool bLaserOrbit = Def->Id == TEXT("laserzirkel");
		if (bLaserOrbit)
		{
			// Server-authoritative sustained orbit: only the two visible rotating
			// arcs (shared geometry in WS2WeaponVisualProfile.h) deal damage. Each
			// check deals Damage * CheckInterval / AttackInterval, so on-arc DPS
			// equals the old full-disc DPS exactly and never exceeds it, even if
			// the owner moves to hold a target on an arc. A stationary target is
			// on an arc only about a quarter to a third of the time, so its
			// average DPS drops fairly. The server sweeps the arcs over the
			// elapsed window, so timing stays framerate-independent; later
			// slices carry Lifesteal (the immediate slice heals below).
			const float CheckInterval = FMath::Max(0.04f, AttackInterval / 16.f);
			const float Slice = Damage * CheckInterval / FMath::Max(0.04f, AttackInterval);
			Hits = Crowd->SustainLaserOrbit(*OwnerPawn, Radius, Slice, bCrit, TierData.Element, TierData.SlowTime,
				TierData.Burn, TierData.Stun, TierData.ArmorPierce, CheckInterval, AttackInterval, DamageDealt, OwnerPawn,
				-1.0, Lifesteal, Def->Id);
			LastBehavior = FString::Printf(TEXT("laserorbit arcs=2 radius=%.0f hits=%d check=%.3fs slice=%.2f"),
				Radius, Hits, CheckInterval, Slice);
		}
		else
		{
			Crowd->EmitWeaponFx(EWS2WeaponFxKind::Ring, Style, From, From, Radius, 0.f, nullptr, WeaponSlot, FName(*Def->Id), FusionId);
			Hits = Crowd->DamageArea(From, Radius, Damage, bCrit, TierData.Element, TierData.SlowTime,
				TierData.Burn, TierData.Stun, TierData.ArmorPierce, DamageDealt, Style, false, 0.f, OwnerPawn, 0, Def->Id,
				TierData.Slow);
			LastBehavior = FString::Printf(TEXT("aura radius=%.0f hits=%d"), Radius, Hits);
		}
	}
	else if (Kind == TEXT("chain"))
	{
		const int32 Links = FMath::Max(1, FMath::RoundToInt(TierData.Chain > 0.f ? TierData.Chain : 3.f));
		const float LinkRange = ChainRange(TierData);
		const FVector Emitter = OwnerPawn->GetWeaponEmitterWorld(Def->Id, Direction, Style, WeaponSlot);
		Crowd->RegisterShot();
		// The chain spark now leaves from the barrel mouth as a real muzzle cue,
		// so the first link is not the only visible sign of the shot.
		const FVector2D ChainMuzzle = From + FVector2D(Emitter - OwnerPawn->GetActorLocation());
		const float ChainMuzzleScale = OwnerPawn->MovedDuringLastStep() ? 1.12f : 1.0f;
		Crowd->EmitWeaponFx(EWS2WeaponFxKind::Muzzle, Style, ChainMuzzle, ChainMuzzle + Direction * 30.f,
			ChainMuzzleScale, 0.f, &Emitter, WeaponSlot, FName(*Def->Id), FusionId);
		Hits = Crowd->DamageChain(From, Damage, Links, LinkRange, bCrit, TierData.Element,
			FMath::Max(0.35f, TierData.Stun), TierData.ArmorPierce, DamageDealt, Style, &Emitter, OwnerPawn, Def->Id);
		LastBehavior = FString::Printf(TEXT("chain links=%d range=%.0f hits=%d"), Links, LinkRange, Hits);
	}
	else
	{
		const bool bCone = Kind == TEXT("cone");
		const bool bCharge = Kind == TEXT("charge");
		const int32 Pellets = bDart ? 1 : bCone ? FMath::Max(3, TierData.Pellets) : TierData.Pellets;
		const float Spread = GetBaseSpread();
		bApplyBloom = !bDart && !bCrate && IsSpreadBloomEnabled();
		ShotBloom = bApplyBloom ? SpreadBloom : 0.f;
		const float EffectiveSpread = Spread + ShotBloom;
		ShotSpread = EffectiveSpread;
		// The measured delay remains visible, but fast rounds read as rounds rather than slow streaks.
		const bool bFastRound = !bDart && (BaseStyle == EWS2WeaponStyle::Brass || BaseStyle == EWS2WeaponStyle::Slug
			|| BaseStyle == EWS2WeaponStyle::Scatter || BaseStyle == EWS2WeaponStyle::Rail);
		const float Speed = TierData.Speed * (bFastRound ? 1.75f : bCharge ? 1.15f : 1.f);
		const float Pierce = bCharge ? FMath::Max(99.f, TierData.Pierce)
			: FMath::Max(0.f, TierData.Pierce + OwnerPawn->GetPierceBonus());
		const float ExplosionRadiusScale = TierData.BlastRadius > 0.f
			? FMath::Max(0.f, OwnerPawn->GetExplosionSizeMultiplier()) : 1.f;
		EWS2ProjectileSilhouette Silhouette = EWS2ProjectileSilhouette::Family;
		if (Def->Id == TEXT("smg"))
		{
			Silhouette = EWS2ProjectileSilhouette::Smg;
		}
		else if (Def->Id == TEXT("chaingun"))
		{
			Silhouette = EWS2ProjectileSilhouette::Chaingun;
		}
		else if (bDart)
		{
			Silhouette = EWS2ProjectileSilhouette::Dart;
		}
		else if (Def->Id == TEXT("taubenschwarm"))
		{
			Silhouette = EWS2ProjectileSilhouette::Dove;
		}
		if (bCrate)
		{
			Silhouette = EWS2ProjectileSilhouette::Crate;
		}
		const FVector Emitter = OwnerPawn->GetWeaponEmitterWorld(Def->Id, Direction, Style, WeaponSlot);
		if (!bDart && !bCrate)
		{
			const FVector2D Muzzle = From + FVector2D(Emitter - OwnerPawn->GetActorLocation());
			// Movement-dependent muzzle flash: a moving shooter gets a slightly
			// longer, brighter flash; a stationary one stays subtle and readable.
			const bool bMoving = OwnerPawn->MovedDuringLastStep();
			const float MuzzleMoveScale = bMoving ? 1.12f : 1.0f;
			Crowd->EmitWeaponFx(EWS2WeaponFxKind::Muzzle, Style, Muzzle, Muzzle + Direction * 30.f, MuzzleMoveScale, 0.f, &Emitter,
				WeaponSlot, FName(*Def->Id), FusionId);
			static const bool bTraceVfx = FParse::Param(FCommandLine::Get(), TEXT("ws2projectilevfxtrace"));
			if (bTraceVfx)
			{
				WS2PackageTrace::Write(FString::Printf(
					TEXT("PROJECTILE VFX MUZZLE style=%d moving=%d scale=%.2f"),
					static_cast<int32>(Style), bMoving ? 1 : 0, MuzzleMoveScale));
			}
		}
		const int32 Spawned = Crowd->SpawnProjectileEx(From, Direction, Damage, Speed, Pellets, EffectiveSpread, Pierce, bCrit, Knockback,
			TierData.BlastRadius, TierData.Element, TierData.SlowTime, TierData.Burn, TierData.Stun,
			TierData.Chain, TierData.ChainRange, Lifesteal, TierData.ArmorPierce, OwnerPawn, ExplosionRadiusScale, Style,
			&Emitter, Silhouette, &Target, Def->Id, TierData.Slow, FMath::Max(0, FMath::RoundToInt(TierData.Bounce)), FusionId);
		// The crowd may cap the request (for example the three-dove limit), so
		// the reported hits and behaviour string use the doves that actually flew.
		Hits = Spawned;
		LastBehavior = FString::Printf(TEXT("%s pellets=%d spawned=%d spread=%.2f blast=%.0f element=%s"),
			*Kind, Pellets, Hits, EffectiveSpread, TierData.BlastRadius * ExplosionRadiusScale,
			TierData.Element.IsEmpty() ? TEXT("none") : *TierData.Element);
	}

	if (DamageDealt && RemovedHp > 0.f && !OwnerPawn->bDown)
	{
		OwnerPawn->Heal(RemovedHp * Lifesteal * 0.01f);
	}
	if (TierData.Heal > 0.f && Hits > 0)
	{
		OwnerPawn->Heal(TierData.Heal * Hits);
	}

	if (bGiftblick)
	{
		OwnerPawn->MulticastPlaySfx(static_cast<uint8>(WS2WeaponVisual::SoundFor(Def->Id, Style)), OwnerPawn->GetActorLocation());
	}
	if (Def->Id == TEXT("chaingun"))
	{
		// The shared fire view can be overwritten by a hero ability or crate in
		// the same frame; a dedicated serial keeps every chaingun shot countable.
		++ShotSerial;
	}
	LastShotAt = OwnerPawn->GetWeaponFireView().FiredAt;
	LastShotSpread = ShotSpread;
	LastShotBloom = ShotBloom;
	if (bApplyBloom)
	{
		SpreadBloom = FMath::Min(GetBloomMax(), SpreadBloom + GetBloomPerShot());
	}
	if (bFromInput && OwnerPawn && !OwnerPawn->IsLocallyControlled() && !bRemoteFireTraceLogged)
	{
		bRemoteFireTraceLogged = true;
		const FString Marker = FString::Printf(TEXT("REMOTE WEAPON FIRE pawn=%s weapon=%s kind=%s hits=%d"),
			*OwnerPawn->GetName(), *Def->Id, *Kind, Hits);
		UE_LOG(LogWS2Weapon, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
	}
	if (GameMode && GameMode->IsNetVerifyActive())
	{
		const AController* Controller = OwnerPawn->GetController();
		const FString OwnerName = Controller && Controller->PlayerState
			? Controller->PlayerState->GetPlayerName() : OwnerPawn->GetName();
		UE_LOG(LogWS2Weapon, Display, TEXT("NETVERIFY SERVER FIRE owner=%s pawn=%s manual=%d kind=%s hits=%d from=%.0f,%.0f target=%.0f,%.0f"),
			*OwnerName, *OwnerPawn->GetName(), bFromInput ? 1 : 0, *Kind, Hits,
			From.X, From.Y, Target.X, Target.Y);
		WS2PackageTrace::Write(FString::Printf(TEXT("NETVERIFY SERVER FIRE owner=%s pawn=%s manual=%d kind=%s hits=%d from=%.0f,%.0f target=%.0f,%.0f"),
			*OwnerName, *OwnerPawn->GetName(), bFromInput ? 1 : 0, *Kind, Hits,
			From.X, From.Y, Target.X, Target.Y));
	}

	Cooldown = WS2WeaponCadence::AfterShot(Cooldown, AttackInterval);
	if (bDart)
	{
		--DartRoundsRemaining;
		if (TraceDarts())
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("DART THROW pawn=%s weapon=dart ordinal=%d remaining=%d pellets=%d at=%.6f"),
				*OwnerPawn->GetName(), WS2Dart::MagazineSize - DartRoundsRemaining, DartRoundsRemaining,
				Hits, GetWorld()->GetTimeSeconds()));
		}
		if (DartRoundsRemaining == 0)
		{
			Cooldown = WS2Dart::ReloadSeconds;
			TraceDartReload(*OwnerPawn, TEXT("start"), DartRoundsRemaining);
		}
		RefreshDartMagazineView();
	}
}
