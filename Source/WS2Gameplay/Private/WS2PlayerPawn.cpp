#include "WS2PlayerPawn.h"
#include "WS2ProofCompat.h"
#include "WS2WeaponFusion.h"

#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "WS2HeroHandPose.h"
#include "WS2WeaponComponent.h"
#include "WS2CharacterMotion.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2Audio.h"
#include "WS2AudioMix.h"
#include "WS2Settings.h"
#include "WS2Crowd.h"
#include "WS2GameMode.h"
#include "WS2EvadeFeel.h"
#include "WS2FlowFeel.h"
#include "WS2GroundBars.h"
#include "WS2InterfaceStyle.h"
#include "WS2StageOneFeel.h"
#include "WS2Haptics.h"
#include "WS2PlayerController.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerState.h"
#include "WS2MerchantDraw.h"
#include "WS2Progression.h"
#include "WS2SaveGame.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Player, Log, All);

namespace
{
	using FStatMember = float AWS2PlayerPawn::*;

	const TMap<FString, FStatMember>& PlayerStatMembers()
	{
		static const TMap<FString, FStatMember> Members = {
			{TEXT("maxHp"), &AWS2PlayerPawn::MaxHp},
			{TEXT("hpRegen"), &AWS2PlayerPawn::HpRegen},
			{TEXT("lifesteal"), &AWS2PlayerPawn::LifestealPct},
			{TEXT("dmgP"), &AWS2PlayerPawn::DamagePct},
			{TEXT("melee"), &AWS2PlayerPawn::MeleePct},
			{TEXT("ranged"), &AWS2PlayerPawn::RangedPct},
			{TEXT("elem"), &AWS2PlayerPawn::ElementPct},
			{TEXT("atkSpd"), &AWS2PlayerPawn::AttackSpeedPct},
			{TEXT("crit"), &AWS2PlayerPawn::CritPct},
			{TEXT("critDmg"), &AWS2PlayerPawn::CritDmgPct},
			{TEXT("eng"), &AWS2PlayerPawn::Engineering},
			{TEXT("range"), &AWS2PlayerPawn::RangePct},
			{TEXT("armor"), &AWS2PlayerPawn::Armor},
			{TEXT("dodge"), &AWS2PlayerPawn::DodgePct},
			{TEXT("speed"), &AWS2PlayerPawn::SpeedPct},
			{TEXT("luck"), &AWS2PlayerPawn::Luck},
			{TEXT("harvest"), &AWS2PlayerPawn::Harvest},
			{TEXT("xpGain"), &AWS2PlayerPawn::XpGainPct},
			{TEXT("expSize"), &AWS2PlayerPawn::ExplosionSizePct},
			{TEXT("pierce"), &AWS2PlayerPawn::PierceBonus},
			{TEXT("bounce"), &AWS2PlayerPawn::BounceBonus},
			{TEXT("knock"), &AWS2PlayerPawn::KnockbackPct},
			{TEXT("abilityRank"), &AWS2PlayerPawn::AbilityRankBonus},
			{TEXT("abilityCdMod"), &AWS2PlayerPawn::AbilityCooldownPoints}
		};
		return Members;
	}

	FStatMember FindStatMember(const FString& Id)
	{
		const FStatMember* Found = PlayerStatMembers().Find(Id);
		return Found ? *Found : nullptr;
	}

	FLinearColor PlayerHex(const FString& Hex, const FLinearColor& Fallback)
	{
		FString Value = Hex.TrimStartAndEnd();
		if (Value.StartsWith(TEXT("#")))
		{
			Value = Value.RightChop(1);
		}
		if (Value.Len() >= 6)
		{
			return FLinearColor(
				FParse::HexNumber(*Value.Mid(0, 2)) / 255.f,
				FParse::HexNumber(*Value.Mid(2, 2)) / 255.f,
				FParse::HexNumber(*Value.Mid(4, 2)) / 255.f);
		}
		return Fallback;
	}
}

AWS2PlayerPawn::AWS2PlayerPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	SetNetUpdateFrequency(60.f);
	SetMinNetUpdateFrequency(20.f);

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(Radius);
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetRootComponent(Collision);

	VisualAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("VisualAnchor"));
	VisualAnchor->SetupAttachment(Collision);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(VisualAnchor);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCastShadow(false);

	FlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FlowLight"));
	FlowLight->SetupAttachment(VisualAnchor);
	FlowLight->SetMobility(EComponentMobility::Movable);
	FlowLight->SetRelativeLocation(FVector(0.f, 0.f, 105.f));
	FlowLight->SetIntensity(0.f);
	FlowLight->SetAttenuationRadius(520.f);
	FlowLight->SetLightColor(FLinearColor(1.f, 0.78f, 0.32f));
	FlowLight->SetCastShadows(false);

	HeroRig = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HeroRig"));
	HeroRig->SetupAttachment(VisualAnchor);
	HeroRig->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeroRig->SetCanEverAffectNavigation(false);
	HeroRig->SetCastShadow(false);
	HeroRig->SetVisibility(false);
	HeroRig->bEnableUpdateRateOptimizations = false;
	HeroRig->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	HeroRig->PrimaryComponentTick.bStartWithTickEnabled = false;

	HeldWeapon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeldWeapon"));
	HeldWeapon->SetupAttachment(VisualAnchor);
	HeldWeapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeldWeapon->SetCanEverAffectNavigation(false);
	HeldWeapon->SetCastShadow(false);
	HeldWeapon->SetHiddenInGame(true);

	BladeForeground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BladeForeground"));
	BladeForeground->SetupAttachment(VisualAnchor);
	BladeForeground->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BladeForeground->SetCanEverAffectNavigation(false);
	BladeForeground->SetCastShadow(false);
	BladeForeground->SetHiddenInGame(true);

	for (int32 Slot = 0; Slot < FWS2ShopWeaponSlot::Count; ++Slot)
	{
		const FName ComponentName(*FString::Printf(TEXT("Weapon%d"), Slot));
		UWS2WeaponComponent* NewWeapon = CreateDefaultSubobject<UWS2WeaponComponent>(ComponentName);
		NewWeapon->SetAutoEquipDefault(Slot == 0);
		Weapons.Add(NewWeapon);

		const FName CarryName(*FString::Printf(TEXT("CarriedWeapon%d"), Slot));
		UStaticMeshComponent* Carry = CreateDefaultSubobject<UStaticMeshComponent>(CarryName);
		Carry->SetupAttachment(VisualAnchor);
		Carry->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Carry->SetCanEverAffectNavigation(false);
		Carry->SetCastShadow(false);
		Carry->SetHiddenInGame(true);
		CarriedWeapons.Add(Carry);
	}
	LoadedCarriedWeaponIds.SetNum(CarriedWeapons.Num());
	CarriedWeaponFacings.SetNum(CarriedWeapons.Num());
	LoadedCarriedFusionRecipeIds.SetNum(CarriedWeapons.Num());
	Weapon = Weapons.Num() > 0 ? Weapons[0] : nullptr;
}

void AWS2PlayerPawn::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWS2PlayerPawn, HeroId);
	DOREPLIFETIME(AWS2PlayerPawn, Hp);
	DOREPLIFETIME(AWS2PlayerPawn, MaxHp);
	DOREPLIFETIME(AWS2PlayerPawn, SpeedPct);
	DOREPLIFETIME(AWS2PlayerPawn, AbilityRankBonus);
	DOREPLIFETIME(AWS2PlayerPawn, AbilityCooldownPoints);
	DOREPLIFETIME(AWS2PlayerPawn, HeroAbilityCue);
	DOREPLIFETIME(AWS2PlayerPawn, EvadeReadyAt);
	DOREPLIFETIME(AWS2PlayerPawn, EvadeMotionEndAt);
	DOREPLIFETIME(AWS2PlayerPawn, EvadeCue);
	DOREPLIFETIME(AWS2PlayerPawn, AdrenalineUntil);
	DOREPLIFETIME(AWS2PlayerPawn, HeroAbilityReadyAt);
	DOREPLIFETIME(AWS2PlayerPawn, HeroAbilityCooldownLength);
	DOREPLIFETIME(AWS2PlayerPawn, HeroAbilityLastEmergencyWave);
	DOREPLIFETIME(AWS2PlayerPawn, AbilityMoveBonus);
	DOREPLIFETIME(AWS2PlayerPawn, AbilityMoveUntil);
	DOREPLIFETIME(AWS2PlayerPawn, AimDir);
	DOREPLIFETIME_CONDITION(AWS2PlayerPawn, ReplicatedBodyMoveDirection, COND_SkipOwner);
	DOREPLIFETIME(AWS2PlayerPawn, bDown);
	DOREPLIFETIME(AWS2PlayerPawn, FlowStage);
	DOREPLIFETIME(AWS2PlayerPawn, FlowProgress);
	DOREPLIFETIME(AWS2PlayerPawn, FlowChainKills);
	DOREPLIFETIME(AWS2PlayerPawn, DeathSourceName);
	DOREPLIFETIME(AWS2PlayerPawn, DeathAttackName);
	DOREPLIFETIME(AWS2PlayerPawn, DeathDamage);
	DOREPLIFETIME(AWS2PlayerPawn, DeathDamageKind);
	DOREPLIFETIME(AWS2PlayerPawn, WeaponFireView);
	DOREPLIFETIME(AWS2PlayerPawn, CarriedWeaponIds);
	DOREPLIFETIME(AWS2PlayerPawn, CarriedWeaponFacings);
	DOREPLIFETIME(AWS2PlayerPawn, CarriedFusionRecipeIds);
	DOREPLIFETIME_CONDITION(AWS2PlayerPawn, DartRoundsRemaining, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AWS2PlayerPawn, DartReloadReadyAt, COND_OwnerOnly);
}

void AWS2PlayerPawn::BeginPlay()
{
	Super::BeginPlay();
	// Auto-fire reads the result of this frame's collision-resolved movement.
	for (UWS2WeaponComponent* EquippedWeapon : Weapons)
	{
		if (EquippedWeapon) { EquippedWeapon->AddTickPrerequisiteActor(this); }
	}

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();

	// Initial replicated hero can arrive before BeginPlay on a remote pawn.
	const FString InitialHero = HasAuthority() ? SelectedHeroId : HeroId;
	ApplyHeroStats(InitialHero.IsEmpty() ? TEXT("leonidas") : InitialHero);
	BuildVisual();
	LastBodyPoseLocation = GetActorLocation();
	IdlePhaseOffset = FMath::Frac(static_cast<float>(GetUniqueID()) * 0.6180339f);
	UpdateWeaponPresentation();
	NetVerifyStartLocation = GetActorLocation();

	UE_LOG(LogWS2Player, Display, TEXT("Player ready: hero=%s hp=%.0f weapon=%s vat=%s clips=%d authority=%d"),
		*HeroId, MaxHp, Weapon ? *Weapon->GetWeaponId() : TEXT("none"),
		HeroVat ? TEXT("ok") : TEXT("missing"), HeroVat ? HeroVat->Clips.Num() : 0,
		HasAuthority() ? 1 : 0);
}

void AWS2PlayerPawn::ApplyHeroStats(const FString& InHeroId, bool bResetHealth)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();

	const WS2::FHeroDef* Hero = Db.FindHero(InHeroId);
	if (!Hero)
	{
		Hero = Db.FindHero(TEXT("leonidas"));
	}
	HeroId = Hero ? Hero->Id : TEXT("leonidas");
	SelectedHeroId = HeroId;
	AimAutoAim.Reset();

	AppliedWeaponSynergy.Reset();
	StatPickCounts.Reset();
	const float AuthoredHp = Hero ? Hero->Stat(TEXT("maxHp")) : 0.f;
	MaxHp = FMath::Max(1.f, 100.f + AuthoredHp);
	Hp = bResetHealth ? MaxHp : FMath::Min(Hp, MaxHp);
	HpRegen = Hero ? Hero->Stat(TEXT("hpRegen")) * 0.4f : 0.f;
	AttackSpeedPct = Hero ? Hero->Stat(TEXT("atkSpd")) : 0.f;
	DamagePct = Hero ? Hero->Stat(TEXT("dmgP")) : 0.f;
	RangedPct = Hero ? Hero->Stat(TEXT("ranged")) : 0.f;
	CritPct = Hero ? Hero->Stat(TEXT("crit")) : 0.f;
	RangePct = Hero ? Hero->Stat(TEXT("range")) : 0.f;
	Armor = Hero ? Hero->Stat(TEXT("armor")) : 0.f;
	if (HasAuthority())
	{
		SpeedPct = Hero ? Hero->Stat(TEXT("speed")) : 0.f;
		if (bResetHealth) CarriedWeaponFacings.Init(FWS2WeaponSlotFacing{}, Weapons.Num());
		ResetHeroAbility();
		ResetFlowState();
		ResetDeathCause();
		AbilityRankBonus = Hero ? Hero->Stat(TEXT("abilityRank")) : 0.f;
		AbilityCooldownPoints = Hero ? Hero->Stat(TEXT("abilityCdMod")) : 0.f;
	}
	CritDmgPct = Hero ? Hero->Stat(TEXT("critDmg")) : 0.f;
	MeleePct = Hero ? Hero->Stat(TEXT("melee")) : 0.f;
	ElementPct = Hero ? Hero->Stat(TEXT("elem")) : 0.f;
	KnockbackPct = Hero ? Hero->Stat(TEXT("knock")) : 0.f;
	LifestealPct = Hero ? Hero->Stat(TEXT("lifesteal")) : 0.f;
	DodgePct = Hero ? Hero->Stat(TEXT("dodge")) : 0.f;
	Luck = Hero ? Hero->Stat(TEXT("luck")) : 0.f;
	Harvest = Hero ? Hero->Stat(TEXT("harvest")) : 0.f;
	XpGainPct = Hero ? Hero->Stat(TEXT("xpGain")) : 0.f;
	ExplosionSizePct = Hero ? Hero->Stat(TEXT("expSize")) : 0.f;
	PierceBonus = Hero ? Hero->Stat(TEXT("pierce")) : 0.f;
	BounceBonus = Hero ? Hero->Stat(TEXT("bounce")) : 0.f;
	Engineering = Hero ? Hero->Stat(TEXT("eng")) : 0.f;

	for (int32 Slot = 1; Slot < Weapons.Num(); ++Slot)
	{
		if (Weapons[Slot])
		{
			Weapons[Slot]->ClearWeapon();
		}
	}
	if (Weapon)
	{
		const FString StartWeapon = Hero && !Hero->StartWeapon.IsEmpty() ? Hero->StartWeapon : TEXT("pistol");
		if (bResetHealth && StartWeapon == TEXT("dart") && Weapon->GetWeaponId() == StartWeapon)
		{
			Weapon->ClearWeapon();
		}
		Weapon->SetWeapon(StartWeapon);
		if (HasAuthority())
		{
			WeaponFireView.WeaponId = FName(*StartWeapon);
			WeaponFireView.FiredAt = -1.f;
			WeaponFireView.bDartWindup = false;
		}
	}
	RefreshWeaponLoadout();
}

void AWS2PlayerPawn::ApplyLobbyHero(const FString& NewHeroId)
{
	if (!HasAuthority()) return;
	ApplyHeroStats(NewHeroId, true);
	BuildVisual();
	ForceNetUpdate();
}

bool AWS2PlayerPawn::HasFreeWeaponSlot() const
{
	return Weapons.ContainsByPredicate([](const UWS2WeaponComponent* Slot)
	{
		return Slot && Slot->GetWeaponId().IsEmpty();
	});
}

EWS2WeaponPurchaseBlock AWS2PlayerPawn::GetWeaponPurchaseBlock(const FString& WeaponId, int32 Tier) const
{
	const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(WeaponId);
	if (WeaponId.IsEmpty() || Tier < 0 || (Def && !Def->RequiredHero.IsEmpty() && Def->RequiredHero != HeroId))
	{
		return EWS2WeaponPurchaseBlock::InvalidOffer;
	}
	// An ingredient is already owned inside its fusion; buying or upgrading
	// it as an independent slot would duplicate it.
	for (const UWS2WeaponComponent* Slot : Weapons)
	{
		if (Slot && Slot->GetFusionDonors().ContainsByPredicate([&WeaponId](const FWS2FusionIngredient& Part) { return Part.Id == WeaponId; }))
			return EWS2WeaponPurchaseBlock::AlreadyEquipped;
	}
	// A base of a fusion is consumed by that fusion once its slot carries
	// donors; buying or upgrading the base again would duplicate it.
	for (const UWS2WeaponComponent* Slot : Weapons)
	{
		if (Slot && Slot->GetWeaponId() == WeaponId && !Slot->GetFusionDonors().IsEmpty())
			return EWS2WeaponPurchaseBlock::AlreadyEquipped;
	}
	const int32 OwnedTier = GetOwnedWeaponTier(WeaponId);
	if (OwnedTier != INDEX_NONE)
	{
		return Tier > OwnedTier ? EWS2WeaponPurchaseBlock::None : EWS2WeaponPurchaseBlock::AlreadyEquipped;
	}
	return HasFreeWeaponSlot() ? EWS2WeaponPurchaseBlock::None : EWS2WeaponPurchaseBlock::SlotsFull;
}

int32 AWS2PlayerPawn::GetOwnedWeaponTier(const FString& WeaponId) const
{
	if (WeaponId.IsEmpty()) return INDEX_NONE;
	for (const UWS2WeaponComponent* Candidate : Weapons)
	{
		if (Candidate && Candidate->GetWeaponId() == WeaponId) return Candidate->GetTier();
		if (Candidate)
		{
			if (const FWS2FusionIngredient* Part = Candidate->GetFusionDonors().FindByPredicate(
				[&WeaponId](const FWS2FusionIngredient& Entry) { return Entry.Id == WeaponId; })) return Part->Tier;
		}
	}
	return INDEX_NONE;
}

void AWS2PlayerPawn::RefreshWeaponLoadout()
{
	if (!HasAuthority()) return;

	TArray<FName> NewWeaponIds;
	NewWeaponIds.Reserve(Weapons.Num());
	TArray<FName> NewRecipeIds;
	NewRecipeIds.Reserve(Weapons.Num());
	const WS2::FHeroDef* Hero = WS2::FDatabase::Get().FindHero(HeroId);
	const bool bConfigured = Hero && Hero->Synergy.IsConfigured();
	WeaponSynergyCount = 0;
	for (const UWS2WeaponComponent* Slot : Weapons)
	{
		const WS2::FWeaponDef* Def = Slot ? Slot->GetDef() : nullptr;
		NewWeaponIds.Add(Def ? FName(*Def->Id) : NAME_None);
		// Replicate the fusion recipe id per slot for client visuals.
		FName RecipeId = NAME_None;
		if (Slot && !Slot->GetFusionDonors().IsEmpty())
		{
			if (const WS2WeaponFusion::FRecipe* Recipe = WS2WeaponFusion::MatchRecipe(Slot->GetWeaponId(), Slot->GetFusionDonors()))
			{
				RecipeId = FName(*Recipe->Id);
			}
		}
		NewRecipeIds.Add(RecipeId);
		if (bConfigured && Def && Def->Classes.Contains(Hero->Synergy.WeaponClass)) ++WeaponSynergyCount;
	}
	bool bChanged = false;
	if (CarriedWeaponIds != NewWeaponIds)
	{
		CarriedWeaponFacings.SetNum(NewWeaponIds.Num());
		for (int32 Slot = 0; Slot < NewWeaponIds.Num(); ++Slot)
		{
			if (!CarriedWeaponIds.IsValidIndex(Slot) || CarriedWeaponIds[Slot] != NewWeaponIds[Slot])
			{
				CarriedWeaponFacings[Slot] = FWS2WeaponSlotFacing{};
			}
		}
		CarriedWeaponIds = MoveTemp(NewWeaponIds);
		bChanged = true;
	}
	if (CarriedFusionRecipeIds != NewRecipeIds)
	{
		CarriedFusionRecipeIds = MoveTemp(NewRecipeIds);
		bChanged = true;
	}
	if (bChanged)
	{
		ForceNetUpdate();
	}

	if (bConfigured && WeaponSynergyCount >= Hero->Synergy.RequiredCount)
	{
		if (AppliedWeaponSynergy.IsEmpty())
		{
			for (const auto& Bonus : Hero->Synergy.Stats)
			{
				// Keep only the part that passed the ceiling: removing the synergy
				// later must take back exactly what it gave, never more.
				const float Before = GetStatValue(Bonus.Key);
				if (ApplyStat(Bonus.Key, Bonus.Value))
				{
					AppliedWeaponSynergy.Add(Bonus.Key, GetStatValue(Bonus.Key) - Before);
				}
			}
		}
	}
	else
	{
		for (const auto& Bonus : AppliedWeaponSynergy) ApplyStat(Bonus.Key, -Bonus.Value);
		AppliedWeaponSynergy.Reset();
	}

	WeaponSynergyHint.Reset();
	if (bConfigured)
	{
		WeaponSynergyHint = AppliedWeaponSynergy.IsEmpty()
			? FString::Printf(TEXT("Heldenbonus %d/%d · %s"), WeaponSynergyCount, Hero->Synergy.RequiredCount,
				*Hero->Synergy.Description)
			: FString::Printf(TEXT("Heldenbonus aktiv · %s"), *Hero->Synergy.Description);
	}
}

FString AWS2PlayerPawn::GetFusionRecipeIdForSlot(int32 Slot) const
{
	const UWS2WeaponComponent* Equipped = Weapons.IsValidIndex(Slot) ? Weapons[Slot] : nullptr;
	if (!Equipped || Equipped->GetWeaponId().IsEmpty())
	{
		return FString();
	}
	if (const WS2WeaponFusion::FRecipe* Recipe = WS2WeaponFusion::MatchRecipe(Equipped->GetWeaponId(), Equipped->GetFusionDonors()))
	{
		return Recipe->Id;
	}
	return FString();
}

FWS2ShopWeaponSlot AWS2PlayerPawn::DescribeShopWeaponSlot(int32 Slot) const
{
	FWS2ShopWeaponSlot Result;
	const UWS2WeaponComponent* Equipped = Weapons.IsValidIndex(Slot) ? Weapons[Slot] : nullptr;
	if (Equipped && Equipped->GetDef() && !Equipped->GetWeaponId().IsEmpty())
	{
		Result.Label = Equipped->GetDisplayName();
		Result.Tier = Equipped->GetTier();
		Result.WeaponId = Equipped->GetWeaponId();
		Result.FusionIngredientCount = 1 + Equipped->GetFusionDonors().Num();
		for (const FWS2FusionIngredient& Donor : Equipped->GetFusionDonors())
		{
			Result.DonorIds.Add(Donor.Id);
		}
		if (const WS2WeaponFusion::FRecipe* Recipe = WS2WeaponFusion::MatchRecipe(Result.WeaponId, Equipped->GetFusionDonors()))
		{
			Result.RecipeName = Recipe->Name;
		}
		// A secondary always yields less than the lowest merchant price for its tier.
		if (Slot > 0 && Equipped->GetFusionDonors().IsEmpty()) Result.Refund = WS2MerchantDraw::SecondaryWeaponRefund(Result.Tier);
	}
	return Result;
}

TArray<FWS2FusionRecipeView> AWS2PlayerPawn::DescribeFusionRecipes() const
{
	TArray<WS2WeaponFusion::FSlot> Snapshot;
	Snapshot.Reserve(Weapons.Num());
	for (const UWS2WeaponComponent* WeaponSlot : Weapons)
	{
		if (!WeaponSlot || WeaponSlot->GetWeaponId().IsEmpty()) continue;
		WS2WeaponFusion::FSlot& Slot = Snapshot.AddDefaulted_GetRef();
		Slot.Base.Id = WeaponSlot->GetWeaponId();
		Slot.Base.Tier = WeaponSlot->GetTier();
		Slot.Donors = WeaponSlot->GetFusionDonors();
	}
	return WS2WeaponFusion::DescribeRecipes(Snapshot);
}

bool AWS2PlayerPawn::FuseWeaponSlots(int32 Target, int32 Source)
{
	const AWS2GameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
	const bool bMutatorEnabled = Mode && Mode->IsWeaponFusionEnabled();
	if (!HasAuthority() || !bMutatorEnabled || Source == 0) return false;
	TArray<WS2WeaponFusion::FSlot> Snapshot;
	Snapshot.Reserve(Weapons.Num());
	for (const UWS2WeaponComponent* WeaponSlot : Weapons)
	{
		if (!WeaponSlot) return false;
		WS2WeaponFusion::FSlot& Slot = Snapshot.AddDefaulted_GetRef();
		Slot.Base.Id = WeaponSlot->GetWeaponId();
		Slot.Base.Tier = WeaponSlot->GetTier();
		Slot.Donors = WeaponSlot->GetFusionDonors();
	}
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const auto Allowed = [&Db, this](const FWS2FusionIngredient& Ingredient)
	{
		const WS2::FWeaponDef* Def = Db.FindWeapon(Ingredient.Id);
		return Def && Def->Tiers.IsValidIndex(Ingredient.Tier)
			&& (Def->RequiredHero.IsEmpty() || Def->RequiredHero == HeroId);
	};
	if (WS2WeaponFusion::TryFuse(Snapshot, Target, Source, bMutatorEnabled, Allowed) != WS2WeaponFusion::EResult::Success) return false;
	Weapons[Target]->SetFusionDonors(Snapshot[Target].Donors);
	if (WeaponFireView.WeaponId == FName(*Weapons[Source]->GetWeaponId()))
	{
		WeaponFireView.WeaponId = FName(*Weapons[0]->GetWeaponId());
		WeaponFireView.FiredAt = -1.f;
		WeaponFireView.bDartWindup = false;
	}
	Weapons[Source]->ClearWeapon();
	RefreshWeaponLoadout();
	return true;
}

bool AWS2PlayerPawn::RecycleSecondaryWeapon(int32 Slot)
{
	if (!HasAuthority() || Slot <= 0 || !Weapons.IsValidIndex(Slot) || !Weapons[Slot]
		|| Weapons[Slot]->GetWeaponId().IsEmpty() || !Weapons[Slot]->GetFusionDonors().IsEmpty()) return false;
	if (WeaponFireView.WeaponId == FName(*Weapons[Slot]->GetWeaponId()))
	{
		WeaponFireView.WeaponId = FName(*Weapon->GetWeaponId());
		WeaponFireView.FiredAt = -1.f;
		WeaponFireView.bDartWindup = false;
	}
	Weapons[Slot]->ClearWeapon();
	RefreshWeaponLoadout();
	return true;
}

UWS2WeaponComponent* AWS2PlayerPawn::AddOrUpgradeWeapon(const FString& WeaponId, int32 Tier)
{
	if (!CanBuyWeapon(WeaponId, Tier))
	{
		return nullptr;
	}
	for (UWS2WeaponComponent* Candidate : Weapons)
	{
		if (Candidate && Candidate->GetWeaponId() == WeaponId)
		{
			Candidate->SetWeapon(WeaponId, Tier);
			RefreshWeaponLoadout();
			return Candidate;
		}
	}
	for (UWS2WeaponComponent* Candidate : Weapons)
	{
		if (Candidate && Candidate->GetWeaponId().IsEmpty())
		{
			Candidate->SetWeapon(WeaponId, Tier);
			RefreshWeaponLoadout();
			UE_LOG(LogWS2Player, Display, TEXT("weapon slot filled: %s T%d"), *WeaponId, Tier + 1);
			return Candidate;
		}
	}
	return nullptr;
}

void AWS2PlayerPawn::RefreshDartMagazineView()
{
	if (!HasAuthority())
	{
		return;
	}

	int32 Remaining = INDEX_NONE;
	float ReadyAt = 0.f;
	for (const UWS2WeaponComponent* Slot : Weapons)
	{
		if (Slot && Slot->GetDartRoundsRemaining() != INDEX_NONE)
		{
			Remaining = Slot->GetDartRoundsRemaining();
			ReadyAt = Remaining == 0 ? HeroAbilityNow() + Slot->GetCheckpointCooldown() : 0.f;
			break;
		}
	}
	if (Remaining != DartRoundsRemaining || !FMath::IsNearlyEqual(ReadyAt, DartReloadReadyAt))
	{
		DartRoundsRemaining = Remaining;
		DartReloadReadyAt = ReadyAt;
		WeaponFireView.bDartReloading = Remaining == 0;
		// The fire view replicates to every observer; the owner-only ready time
		// alone would leave a partner's held dart frozen at rest.
		WeaponFireView.DartReloadEndsAt = Remaining == 0 ? ReadyAt : 0.f;
		ForceNetUpdate();
	}
}

float AWS2PlayerPawn::GetDartReloadSecondsLeft() const
{
	return WeaponFireView.bDartReloading
		? FMath::Max(0.f, WeaponFireView.DartReloadEndsAt - HeroAbilityNow()) : 0.f;
}

void AWS2PlayerPawn::BuildVisual()
{
	BuildHeroRig();
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FHeroDef* Hero = Db.FindHero(HeroId);

	// David ships as a single static Meshy mesh. It keeps the 126 uu hero
	// height, faces local +X and needs no skeleton or VAT material.
	if (HeroId == TEXT("david"))
	{
		if (UStaticMesh* DavidMesh = LoadObject<UStaticMesh>(nullptr,
			TEXT("/Game/Art/Invasion/Meshy/David/SM_David.SM_David"), nullptr, LOAD_NoWarn))
		{
			Body->EmptyOverrideMaterials();
			Body->SetStaticMesh(DavidMesh);
			Body->SetForcedLodModel(1);
			const FBoxSphereBounds Bounds = DavidMesh->GetBounds();
			const float SourceHeight = FMath::Max(1.f, Bounds.BoxExtent.Z * 2.f);
			const float UniformScale = 126.f / SourceHeight;
			Body->SetRelativeScale3D(FVector(UniformScale));
			Body->SetRelativeLocation(FVector(-Bounds.Origin.X, -Bounds.Origin.Y,
				Bounds.BoxExtent.Z - Bounds.Origin.Z) * UniformScale);
			HeroVat = nullptr;
			BodyMid = nullptr;
			bHeroHandPose = false;
			HeroClip.Reset();
			BodyCarryLocation = Body->GetRelativeLocation();
			WS2PackageTrace::Write(FString::Printf(
				TEXT("HERO VISUAL hero=%s mesh=%s static=1 height=126.0 scale=%.3f material=%s"),
				*HeroId, *GetNameSafe(DavidMesh), UniformScale, *GetNameSafe(Body->GetMaterial(0))));
			return;
		}
	}

	UStaticMesh* HeroMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Heroes/Slice/SM_Leonidas.SM_Leonidas"));
	const bool bSlice = HeroMesh != nullptr;
	if (!HeroMesh)
	{
		HeroMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Heroes/SM_Leonidas.SM_Leonidas"));
	}
	const bool bImported = HeroMesh != nullptr;
	if (!HeroMesh)
	{
		HeroMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	}
	Body->SetStaticMesh(HeroMesh);
	Body->SetForcedLodModel(1);
	if (bImported)
	{
		const FBoxSphereBounds Bounds = HeroMesh->GetBounds();
		const float SourceHeight = FMath::Max(1.f, Bounds.BoxExtent.Z * 2.f);
		const float UniformScale = 110.f / SourceHeight;
		Body->SetRelativeScale3D(FVector(UniformScale));
		Body->SetRelativeLocation(FVector(0.f, 0.f, -Bounds.Origin.Z * UniformScale + Bounds.BoxExtent.Z * UniformScale));
	}
	else
	{
		Body->SetRelativeLocation(FVector(0.f, 0.f, 42.f));
		Body->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.9f));
	}

	HeroVat = Db.FindVat(TEXT("SM_Leonidas"));
	BodyCarryLocation = Body->GetRelativeLocation();
	UTexture2D* Atlas = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Art/VAT/SM_Leonidas_VAT.SM_Leonidas_VAT"));
	static const bool bOldVat = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyherovat"));
	UMaterialInterface* Base = nullptr;
	if (!bOldVat && bSlice && Atlas && HeroVat && HeroVat->Frames == WS2HeroHandPose::FrameCount
		&& HeroVat->AtlasWidth == WS2HeroHandPose::AtlasWidth && Atlas->GetSizeX() == WS2HeroHandPose::AtlasWidth
		&& Atlas->GetSizeY() == WS2HeroHandPose::FrameCount)
	{
		// The cooked local-to-world VAT material also works for a single static mesh.
		Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2CrowdVAT.M_WS2CrowdVAT"));
	}
	bHeroHandPose = Base != nullptr;
	if (!Base)
	{
		Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2VAT.M_WS2VAT"));
	}
	if (Base)
	{
		BodyMid = UMaterialInstanceDynamic::Create(Base, Body);
		if (Atlas)
		{
			BodyMid->SetTextureParameterValue(TEXT("VAT"), Atlas);
		}

		const FLinearColor Color = PlayerHex(Hero ? Hero->Color : TEXT("#ffcf4a"), FLinearColor(1.f, 0.81f, 0.29f));
		FLinearColor Tint = Color * 0.55f;
		Tint.A = 1.f;
		BodyMid->SetVectorParameterValue(TEXT("Color"), Tint);
		FVector Extent = HeroVat ? HeroVat->Extent : FVector(70.f, 70.f, 140.f);
		if (bHeroHandPose)
		{
			Extent.Y = -Extent.Y;
		}
		BodyMid->SetVectorParameterValue(TEXT("VATExtent"), Extent);
		BodyMid->SetScalarParameterValue(TEXT("VATFrames"), HeroVat ? static_cast<float>(HeroVat->Frames) : 44.f);
		BodyMid->SetScalarParameterValue(TEXT("VATFps"), HeroVat ? HeroVat->Fps : 24.f);
		BodyMid->SetScalarParameterValue(TEXT("VATRandomize"), 0.f);
		const int32 NumSlots = Body->GetStaticMesh() ? Body->GetStaticMesh()->GetStaticMaterials().Num() : 0;
		for (int32 Slot = 0; Slot < NumSlots; ++Slot)
		{
			Body->SetMaterial(Slot, BodyMid);
		}
		HeroClip.Reset();
		SetHeroClip(TEXT("idle"), bHeroHandPose ? HeroLocomotionFrame(false) : INDEX_NONE);
	}
}

FString AWS2PlayerPawn::GetHeroName() const
{
	if (const WS2::FHeroDef* Hero = WS2::FDatabase::Get().FindHero(HeroId))
	{
		return Hero->Name;
	}
	return HeroId;
}

FString AWS2PlayerPawn::GetWeaponDisplayName() const
{
	FString Result;
	for (const UWS2WeaponComponent* Candidate : Weapons)
	{
		if (!Candidate || Candidate->GetWeaponId().IsEmpty())
		{
			continue;
		}
		if (!Result.IsEmpty())
		{
			Result += TEXT(" + ");
		}
		Result += Candidate->GetDisplayName();
	}
	return Result.IsEmpty() ? FString(TEXT("-")) : Result;
}

FWS2SecondaryWeaponHud AWS2PlayerPawn::GetSecondaryWeaponHud() const
{
	for (int32 Slot = 1; Slot < Weapons.Num(); ++Slot)
	{
		const UWS2WeaponComponent* Equipped = Weapons[Slot];
		if (!Equipped || Equipped->GetWeaponId().IsEmpty() || !Equipped->GetDef())
		{
			continue;
		}
		FWS2SecondaryWeaponHud Result;
		Result.Name = Equipped->GetDisplayName();
		Result.Id = FName(*Equipped->GetWeaponId());
		Result.Tier = Equipped->GetTier();
		if (const WS2WeaponFusion::FRecipe* Recipe = WS2WeaponFusion::MatchRecipe(Equipped->GetWeaponId(), Equipped->GetFusionDonors()))
		{
			Result.FusionRecipeId = FName(*Recipe->Id);
			Result.FusionName = Recipe->Name;
		}
		Result.CooldownLeft = FMath::Max(0.f, Equipped->GetCheckpointCooldown());
		Result.CooldownLength = FMath::Max(0.04f, Equipped->GetAttackInterval());
		Result.bReady = Result.CooldownLeft <= KINDA_SMALL_NUMBER;
		if (Equipped->GetDartRoundsRemaining() == 0)
		{
			Result.CooldownLeft = FMath::Max(Result.CooldownLeft, Result.CooldownLength);
			Result.bReady = false;
		}
		return Result;
	}
	return FWS2SecondaryWeaponHud();
}

int32 AWS2PlayerPawn::GetPrimaryWeaponTier() const
{
	return Weapon && !Weapon->GetWeaponId().IsEmpty() ? Weapon->GetTier() : INDEX_NONE;
}

FString AWS2PlayerPawn::GetPrimaryFusionName() const
{
	if (!Weapon || Weapon->GetWeaponId().IsEmpty())
	{
		return FString();
	}
	if (const WS2WeaponFusion::FRecipe* Recipe = WS2WeaponFusion::MatchRecipe(Weapon->GetWeaponId(), Weapon->GetFusionDonors()))
	{
		return Recipe->Name;
	}
	return FString();
}

void AWS2PlayerPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (PlayerInputComponent)
	{
		PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AWS2PlayerPawn::MoveForward);
		PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AWS2PlayerPawn::MoveRight);
	}
}

void AWS2PlayerPawn::MoveForward(float Value)
{
	InputVector.Y += Value;
}

void AWS2PlayerPawn::MoveRight(float Value)
{
	InputVector.X += Value;
}

void AWS2PlayerPawn::SetTouchMovement(const FVector2D& ScreenAxis)
{
	// Set, do not add: the touch D-pad is a full replacement for this frame and
	// must not drift when a stick axis keeps calling MoveForward/MoveRight.
	InputVector = ScreenAxis;
}

void AWS2PlayerPawn::ServerSetInput_Implementation(float Forward, float Right)
{
	RemoteInput = FVector2D(Right, Forward);
	RemoteInputTimeout = 0.2f;
	if (!IsLocallyControlled() && !bRemoteInputLogged && (FMath::Abs(Forward) > 0.01f || FMath::Abs(Right) > 0.01f))
	{
		bRemoteInputLogged = true;
		RemoteMoveOrigin = GetActorLocation();
		bRemoteMoveOriginSet = true;
		const FString Marker = FString::Printf(TEXT("REMOTE INPUT pawn=%s controller=%s forward=%.2f right=%.2f"),
			*GetName(), GetController() ? *GetController()->GetName() : TEXT("none"), Forward, Right);
		UE_LOG(LogWS2Player, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
	}
	if (AWS2GameMode::IsNetVerifyRequested() && !bNetVerifyInputLogged && (FMath::Abs(Forward) > 0.01f || FMath::Abs(Right) > 0.01f))
	{
		bNetVerifyInputLogged = true;
		UE_LOG(LogWS2Player, Display, TEXT("NETVERIFY SERVER INPUT pawn=%s forward=%.2f right=%.2f"), *GetName(), Forward, Right);
		WS2PackageTrace::Write(FString::Printf(TEXT("NETVERIFY SERVER INPUT pawn=%s forward=%.2f right=%.2f"), *GetName(), Forward, Right));
	}
}

void AWS2PlayerPawn::FireInput()
{
	if (!HasAuthority())
	{
		ServerFireOnce();
		return;
	}
	if (Weapon)
	{
		Weapon->FireFromInput();
	}
}

void AWS2PlayerPawn::ServerFireOnce_Implementation()
{
	if (HasAuthority() && Weapon)
	{
		if (!IsLocallyControlled() && !bRemoteFireLogged)
		{
			bRemoteFireLogged = true;
			const FString Marker = FString::Printf(TEXT("REMOTE ACTION fire pawn=%s controller=%s weapon=%s"),
				*GetName(), GetController() ? *GetController()->GetName() : TEXT("none"), *Weapon->GetWeaponId());
			UE_LOG(LogWS2Player, Display, TEXT("%s"), *Marker);
			WS2PackageTrace::Write(Marker);
		}
		Weapon->FireFromInput();
	}
}

void AWS2PlayerPawn::MulticastPlaySfx_Implementation(uint8 Sfx, FVector Location)
{
	WS2Audio::Play(GetWorld(), static_cast<WS2Audio::ESfx>(Sfx), Location, 0.5f, this);
}

void AWS2PlayerPawn::PostNetReceiveLocationAndRotation()
{
	const FVector PreviousVisual = VisualAnchor->GetComponentLocation();
	Super::PostNetReceiveLocationAndRotation();
	if (!HasActorBegunPlay() || IsLocallyControlled())
	{
		return;
	}

	const FVector Target = GetActorLocation();
	LanVisualOrigin = WS2SnapshotMotion::PawnBlendOrigin(Target, PreviousVisual);
	LanVisualBlendAge = 0.f;
	bLanVisualBlendActive = !LanVisualOrigin.Equals(Target);
	VisualAnchor->SetWorldLocation(LanVisualOrigin);
}

void AWS2PlayerPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	bMovedDuringLastStep = false;
	UpdateFlowLight(DeltaSeconds);
	UpdateFlowAura(DeltaSeconds);

	// The controller can pause while this frame's actor ticks are already queued.
	if (GetWorld()->IsPaused())
	{
		EvadeInput.Reset();
		if (IsLocallyControlled())
		{
			FootstepCadence.Reset();
		}
		return;
	}
	TickFlowState();
	if (bLanVisualBlendActive)
	{
		constexpr float BlendSeconds = 0.050f;
		LanVisualBlendAge += DeltaSeconds;
		const double Alpha = IsLocallyControlled() ? 1.0 : WS2SnapshotMotion::Progress(LanVisualBlendAge, BlendSeconds);
		VisualAnchor->SetWorldLocation(FMath::Lerp(LanVisualOrigin, GetActorLocation(), Alpha));
		bLanVisualBlendActive = Alpha < 1.0;
	}
	const AWS2GameState* NetState = GetWorld()->GetGameState<AWS2GameState>();
	if (IsLocallyControlled() && (IsEvading() || bDown || !NetState || !NetState->bRunStarted ||
		NetState->bShopOpen || NetState->Outcome != EWS2RunOutcome::InProgress))
	{
		FootstepCadence.Reset();
	}
	if (NetState && NetState->Outcome != EWS2RunOutcome::InProgress)
	{
		InputVector = FVector2D::ZeroVector;
		EvadeInput.Reset();
		FinishEvade(TEXT("outcome"));
		UpdateBodyPresentation(DeltaSeconds, false, true);
		return;
	}

	if (!HasAuthority())
	{
		// HeroId is replicated to every client, including observers without a
		// remote PlayerController. SelectedHeroId tracks the visuals last applied.
		if (!HeroId.IsEmpty() && HeroId != SelectedHeroId)
		{
			const FString ReplicatedHeroId = HeroId;
			ApplyHeroStats(ReplicatedHeroId, false);
			BuildVisual();
		}
		// Keep the RPC in screen axes; prediction and authority apply the same
		// basis before moving or recording the world-space evade heading.
		if (IsLocallyControlled())
		{
			const FVector2D Direction = AWS2ArenaCamera::ScreenToWorldMovement(InputVector);
			ConsumeEvadeInput(Direction);
			if (!IsEvading() && Direction.SizeSquared() > 0.0001f)
			{
				ApplyMovementStep(DeltaSeconds, Direction);
			}
			else
			{
				FootstepCadence.Reset();
			}
			if (MoveCadence.ShouldSend(InputVector, DeltaSeconds))
			{
				ServerSetInput(InputVector.Y, InputVector.X);
			}
			InputVector = FVector2D::ZeroVector;
		}
		if (IsLocallyControlled() && AWS2GameMode::IsNetVerifyRequested() && !bNetVerifyMoveLogged)
		{
			const float MoveDistance = FVector::Dist2D(GetActorLocation(), NetVerifyStartLocation);
			if (MoveDistance > 60.f)
			{
				bNetVerifyMoveLogged = true;
				UE_LOG(LogWS2Player, Display, TEXT("NETVERIFY CLIENT MOVED pawn=%s distance=%.0f pos=%s"),
					*GetName(), MoveDistance, *GetActorLocation().ToCompactString());
				WS2PackageTrace::Write(FString::Printf(TEXT("NETVERIFY CLIENT MOVED pawn=%s distance=%.0f pos=%s"),
					*GetName(), MoveDistance, *GetActorLocation().ToCompactString()));
			}
		}
		UpdateBodyPresentation(DeltaSeconds, IsEvading(), NetState && NetState->bShopOpen);
		UpdateWeaponPresentation();
		return;
	}

	AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
	if (!GameMode || GameMode->HasFinishedRun())
	{
		if (IsLocallyControlled())
		{
			FootstepCadence.Reset();
		}
		FinishEvade(TEXT("outcome"));
		UpdateBodyPresentation(DeltaSeconds, false, true);
		return;
	}

	if (!IsLocallyControlled())
	{
		RemoteInputTimeout -= DeltaSeconds;
		if (RemoteInputTimeout <= 0.f)
		{
			RemoteInput = FVector2D::ZeroVector;
		}
	}
#if !UE_BUILD_SHIPPING
	StepEvadeProof(DeltaSeconds);
#endif
	const bool bLocal = IsLocallyControlled();
	const FVector2D Direction = AWS2ArenaCamera::ScreenToWorldMovement(bLocal ? InputVector : RemoteInput);
	if (bLocal)
	{
		ConsumeEvadeInput(Direction);
	}
	const AWS2Arena* EvadeArena = GameMode->GetArena();
	if (bDown || GameMode->IsShopOpen() || !EvadeArena)
	{
		FinishEvade(TEXT("interrupted"));
	}
	const bool bEvadeStep = IsEvading();
	if (bEvadeStep)
	{
		if (bLocal)
		{
			FootstepCadence.Reset();
		}
		const FVector2D BeforeEvade = GetPos2D();
		AdvanceEvade(DeltaSeconds, *EvadeArena);
		bMovedDuringLastStep = !GetPos2D().Equals(BeforeEvade, 0.01);
	}
	else
	{
		ApplyMovementStep(DeltaSeconds, Direction);
	}
	if (GameMode->IsNetVerifyActive() && !bNetVerifyMoveLogged)
	{
		const float MoveDistance = FVector::Dist2D(GetActorLocation(), NetVerifyStartLocation);
		// The client-side trace already reports at 60 units; the authority must
		// use the same threshold or a short two-second input burst never shows
		// the replicated counterpart and the movement proof flakes.
		if (MoveDistance > 60.f)
		{
			bNetVerifyMoveLogged = true;
			const APlayerController* PC = Cast<APlayerController>(GetController());
			UE_LOG(LogWS2Player, Display, TEXT("NETVERIFY SERVER MOVED pawn=%s local=%d distance=%.0f pos=%s"),
				*GetName(), PC && PC->IsLocalController() ? 1 : 0, MoveDistance, *GetActorLocation().ToCompactString());
			WS2PackageTrace::Write(FString::Printf(TEXT("NETVERIFY SERVER MOVED pawn=%s local=%d distance=%.0f pos=%s"),
				*GetName(), PC && PC->IsLocalController() ? 1 : 0, MoveDistance, *GetActorLocation().ToCompactString()));
		}
	}
	if (!bLocal && bRemoteMoveOriginSet && !bRemoteMoveLogged)
	{
		const float RemoteDistance = FVector::Dist2D(GetActorLocation(), RemoteMoveOrigin);
		if (RemoteDistance > 60.f)
		{
			bRemoteMoveLogged = true;
			const APlayerController* PC = Cast<APlayerController>(GetController());
			const FString Marker = FString::Printf(TEXT("REMOTE MOVE pawn=%s controller=%s distance=%.0f pos=%s"),
				*GetName(), PC ? *PC->GetName() : TEXT("none"), RemoteDistance, *GetActorLocation().ToCompactString());
			UE_LOG(LogWS2Player, Display, TEXT("%s"), *Marker);
			WS2PackageTrace::Write(Marker);
		}
	}

	if (HpRegen > 0.f && !bDown && !GameMode->IsManualWaveBreak())
	{
		const float BeforeRegen = Hp;
		Hp = FMath::Min(MaxHp, Hp + HpRegen * DeltaSeconds);
		if (RegenProofElapsed >= 0.f)
		{
			RegenProofElapsed += DeltaSeconds;
			RegenProofAmount += Hp - BeforeRegen;
			if (RegenProofElapsed >= 2.f)
			{
				const FString Marker = FString::Printf(WS2_PROOF_TEXT(TEXT("STAT REGEN PROOF rate=%.3f dt=%.3f healed=%.3f hp=%.3f maxHp=%.3f"), TEXT("%.3f%.3f%.3f%.3f%.3f")),
					HpRegen, RegenProofElapsed, RegenProofAmount, Hp, MaxHp);
				UE_LOG(LogWS2Player, Display, TEXT("%s"), *Marker);
				WS2PackageTrace::Write(Marker);
				RegenProofElapsed = -1.f;
			}
		}
	}

	FindTarget();
	TickHeroAbility(*GameMode);

	UpdateBodyPresentation(DeltaSeconds, bEvadeStep, GameMode->IsShopOpen() || !EvadeArena);
	UpdateWeaponPresentation();

	InputVector = FVector2D::ZeroVector;
}

void AWS2PlayerPawn::FindTarget()
{
	AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
	if (!GameMode || !GameMode->GetCrowd())
	{
		return;
	}

	FVector2D Target = FVector2D::ZeroVector;
	const FVector2D ArenaPos = GetArenaPos();
	if (const TOptional<FVector2D>& GripDir = WS2HeroHandPose::ProofDirection();
		GripDir.IsSet() && GetNetMode() == NM_Standalone)
	{
		AimDir = GripDir.GetValue();
		AimTarget = ArenaPos + AimDir * 320.0;
		return;
	}
	// Auto-aim stops at the weapon's own reach instead of a fixed 1400 units.
	const float Reach = Weapon ? Weapon->GetRange() : 470.f;
	const double Now = GetWorld()->GetTimeSeconds();
	FVector2D Desired = FVector2D::ZeroVector;
	const bool bProofFocus = bProofBossFocus
		&& GameMode->GetCrowd()->FindProofFocusTarget(ArenaPos, Reach, bProofClearCloseAdds ? 72.f : 0.f, Target, 2.0f);
	const bool bHasTarget = bProofFocus
		|| GameMode->GetCrowd()->FindAutoAimTarget(ArenaPos, Reach, 2.0f, false, AimAutoAim, Target, nullptr, Now);
	if (bHasTarget)
	{
		AimTarget = Target;
		Desired = (Target - ArenaPos).GetSafeNormal();
	}
	else if (!LastMoveDirection.IsNearlyZero())
	{
		// Nothing in reach: the body and the held weapon follow the movement.
		Desired = LastMoveDirection;
		AimTarget = ArenaPos + Desired * 160.0;
	}
	if (Desired.IsNearlyZero())
	{
		return;
	}
	const double Step = LastAimAt < 0.0 ? 1.0 : FMath::Clamp(Now - LastAimAt, 0.0, 0.1);
	LastAimAt = Now;
	// A limited turn rate keeps a direct move from snapping the weapon sideways.
	constexpr double MaxTurnDegreesPerSecond = 900.0;
	const double MaxTurn = FMath::DegreesToRadians(MaxTurnDegreesPerSecond * Step);
	const double FromAngle = FMath::Atan2(AimDir.Y, AimDir.X);
	const double DeltaAngle = FMath::FindDeltaAngleRadians(FromAngle, FMath::Atan2(Desired.Y, Desired.X));
	if (FMath::Abs(DeltaAngle) <= MaxTurn)
	{
		AimDir = Desired;
	}
	else
	{
		const double Turned = FromAngle + FMath::Sign(DeltaAngle) * MaxTurn;
		AimDir = FVector2D(FMath::Cos(Turned), FMath::Sin(Turned));
	}
}

void AWS2PlayerPawn::ApplyMovementStep(float DeltaSeconds, const FVector2D& InDirection)
{
	FVector2D Direction = InDirection;
	if (Direction.SizeSquared() > 1.f)
	{
		Direction = Direction.GetSafeNormal();
	}

	AWS2Arena* Arena = nullptr;
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		Arena = GameMode->GetArena();
	}
	if (!Arena)
	{
		Arena = MovementArena.Get();
	}
	if (!Arena && GetWorld())
	{
		const TActorIterator<AWS2Arena> It(GetWorld());
		if (It)
		{
			Arena = *It;
			MovementArena = Arena;
		}
	}
	const bool bMoving = Direction.SizeSquared() > 0.01f;
	const FVector2D PreviousPosition = GetPos2D();
	LastAbilityMove = bMoving ? Direction.GetSafeNormal() : FVector2D::ZeroVector;
	LastMoveDirection = LastAbilityMove;
	const float AbilitySpeed = AbilityMoveUntil > 0.f && HeroAbilityNow() < AbilityMoveUntil ? AbilityMoveBonus : 0.f;
	float Speed = WS2CharacterMotion::BaseMoveSpeed * FMath::Max(0.1f, 1.f + (SpeedPct + AbilitySpeed) / 100.f) * (bDown ? 0.35f : 1.f);
	if (Arena)
	{
		Speed *= Arena->GetSpeedMultiplierAt(Arena->WorldToArena(GetPos2D()));
	}
	if (const AWS2GameState* SpeedState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
		SpeedState && SpeedState->bBossAlive && SpeedState->BossArenaState == TEXT("slow"))
	{
		Speed *= 0.80f;
	}
	// A long frame must not skip the wall check: walk the step in slices of at
	// most 50 ms and resolve the arena bound after every slice. A hitch then
	// covers the same ground as the small frames before it and cannot push the
	// player through a wall. The cap only guards against a stalled process.
	const float MaxSlice = 0.05f;
	const float MaxStepSeconds = 0.5f;
	FVector2D WorldPosition = GetPos2D();
	float Remaining = FMath::Clamp(DeltaSeconds, 0.f, MaxStepSeconds);
	while (Remaining > 0.f)
	{
		const float Slice = FMath::Min(Remaining, MaxSlice);
		WorldPosition += Direction * Speed * Slice;
		if (Arena)
		{
			FVector2D ArenaPosition = Arena->WorldToArena(WorldPosition);
			Arena->ResolveCircle(ArenaPosition, Radius);
			WorldPosition = Arena->ArenaToWorld(ArenaPosition);
		}
		Remaining -= Slice;
	}
	SetActorLocation(FVector(WorldPosition.X, WorldPosition.Y, 42.f));
	bMovedDuringLastStep = !GetPos2D().Equals(PreviousPosition, 0.01);
	if (bMoving) { RememberBodyMovement(GetPos2D() - PreviousPosition); }
	if (IsLocallyControlled())
	{
		UpdateFootsteps(PreviousPosition, bMoving, DeltaSeconds);
	}
}

void AWS2PlayerPawn::UpdateFootsteps(const FVector2D& PreviousPosition, bool bMoving, float DeltaSeconds)
{
	UWorld* World = GetWorld();
	const AWS2GameState* State = World ? World->GetGameState<AWS2GameState>() : nullptr;
	const bool bCanStep = IsLocallyControlled() && World && World->GetNetMode() != NM_DedicatedServer &&
		State && State->bRunStarted && State->Outcome == EWS2RunOutcome::InProgress &&
		!State->bShopOpen && !bDown && !IsEvading() && bMoving;
	const float Distance = FVector2D::Distance(GetPos2D(), PreviousPosition);
	if (!FootstepCadence.Advance(Distance, World ? World->GetTimeSeconds() : 0.0, DeltaSeconds, bCanStep))
	{
		return;
	}

	const float Gain = WS2Settings::EffectsGain();
	if (Gain <= 0.f || !WS2Audio::Detail::HasPlaybackDevice(*World))
	{
		return;
	}
	if (!bFootstepSoundsLoaded)
	{
		bFootstepSoundsLoaded = true;
		static const TCHAR* const Paths[] =
		{
			TEXT("/Game/Art/Audio/Footsteps/footstep00.footstep00"),
			TEXT("/Game/Art/Audio/Footsteps/footstep02.footstep02"),
			TEXT("/Game/Art/Audio/Footsteps/footstep06.footstep06"),
			TEXT("/Game/Art/Audio/Footsteps/footstep09.footstep09")
		};
		for (const TCHAR* Path : Paths)
		{
			if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, Path, nullptr, LOAD_NoWarn))
			{
				FootstepSounds.Add(Wave);
			}
		}
	}
	if (!FootstepSounds.IsEmpty())
	{
		USoundWave* Wave = FootstepSounds[NextFootstepSound % FootstepSounds.Num()];
		NextFootstepSound = (NextFootstepSound + 1) % FootstepSounds.Num();
		UGameplayStatics::PlaySound2D(World, Wave, 0.30f * Gain, 1.f, 0.f, nullptr, this, false);
		WS2PackageTrace::Write(FString::Printf(TEXT("FOOTSTEP local=1 sound=%s gain=%.3f"), *Wave->GetName(), Gain));
	}
}

int32 AWS2PlayerPawn::ApplyItemStats(const TMap<FString, float>& Stats)
{
	if (!HasAuthority())
	{
		return 0;
	}
	int32 Applied = 0;
	for (const TPair<FString, float>& Pair : Stats)
	{
		if (ApplyStat(Pair.Key, Pair.Value)) ++Applied;
	}
	return Applied;
}

bool AWS2PlayerPawn::ApplyStat(const FString& Id, float Amount)
{
	const FStatMember Member = FindStatMember(Id);
	if (!HasAuthority() || !Member || !FMath::IsFinite(Amount))
	{
		return false;
	}

	// Every positive gain, from a level-up card, an item or the per-level bonus,
	// passes the same ceiling. A gain that fits nowhere is refused so the shop
	// never charges material for a card that does nothing.
	const float Allowed = WS2::Progression::ClampGain(Id, GetStatValue(Id), Amount);
	if (Amount > 0.f && Allowed <= 0.f)
	{
		return false;
	}
	Amount = Allowed;

	if (Member == &AWS2PlayerPawn::MaxHp)
	{
		const float PreviousMax = MaxHp;
		MaxHp = FMath::Max(1.f, MaxHp + Amount);
		Hp = bDown ? 0.f : FMath::Clamp(Hp + (MaxHp - PreviousMax), 1.f, MaxHp);
	}
	else
	{
		this->*Member += Amount;
	}
	return true;
}

float AWS2PlayerPawn::GetStatValue(const FString& Id) const
{
	const FStatMember Member = FindStatMember(Id);
	return Member ? (this->*Member) : 0.f;
}

int32 AWS2PlayerPawn::GetStatPickCount(const FString& Id) const
{
	const int32* Found = StatPickCounts.Find(Id);
	return Found ? *Found : 0;
}

void AWS2PlayerPawn::NoteStatPick(const FString& Id)
{
	++StatPickCounts.FindOrAdd(Id);
}

bool AWS2PlayerPawn::HasValidSoloCheckpointStats(const FWS2SoloPawnCheckpoint& Saved)
{
	if (Saved.Stats.Num() != PlayerStatMembers().Num())
	{
		return false;
	}
	for (const TPair<FString, float>& Stat : Saved.Stats)
	{
		if (!FindStatMember(Stat.Key) || !FMath::IsFinite(Stat.Value) || FMath::Abs(Stat.Value) > 100000.f)
		{
			return false;
		}
	}
	for (const TPair<FString, int32>& Pick : Saved.StatPickCounts)
	{
		if (!FindStatMember(Pick.Key) || Pick.Value < 0 || Pick.Value > 100000)
		{
			return false;
		}
	}
	const float SavedMaxHp = Saved.Stats.FindRef(TEXT("maxHp"));
	return SavedMaxHp >= 1.f && Saved.Hp > 0.f && Saved.Hp <= SavedMaxHp;
}

void AWS2PlayerPawn::CaptureSoloCheckpoint(FWS2SoloPawnCheckpoint& Out) const
{
	Out.Hp = Hp;
	Out.ArenaPosition = GetArenaPos();
	Out.AimDirection = AimDir;
	Out.bHasDartStarterRules = true;
	Out.StatPickCounts = StatPickCounts;
	for (const TPair<FString, FStatMember>& Stat : PlayerStatMembers())
	{
		Out.Stats.Add(Stat.Key, (this->*Stat.Value) - AppliedWeaponSynergy.FindRef(Stat.Key));
	}
	for (const UWS2WeaponComponent* Slot : Weapons)
	{
		FWS2SoloWeaponCheckpoint& Saved = Out.Weapons.AddDefaulted_GetRef();
		Saved.Id = Slot->GetWeaponId();
		Saved.Tier = Slot->GetTier();
		Saved.Cooldown = FMath::Max(0.f, Slot->GetCheckpointCooldown());
		Saved.Rng = Slot->GetCheckpointRandomState();
		Saved.DartRoundsRemaining = Slot->GetDartRoundsRemaining();
		Saved.FusionDonors = Slot->GetFusionDonors();
	}
	Out.AbilityCooldownLeft = FMath::Max(0.f, HeroAbilityReadyAt - HeroAbilityNow());
	Out.AbilityCooldownLength = HeroAbilityCooldownLength;
	Out.AbilityLastEmergencyWave = HeroAbilityLastEmergencyWave;
	Out.EvadeCooldownLeft = GetEvadeCooldownLeft();
}

void AWS2PlayerPawn::RestoreSoloCheckpoint(const FWS2SoloPawnCheckpoint& Saved, AWS2Arena& Arena)
{
	AppliedWeaponSynergy.Reset();
	StatPickCounts = Saved.StatPickCounts;
	CarriedWeaponFacings.Init(FWS2WeaponSlotFacing{}, Weapons.Num());
	for (const TPair<FString, FStatMember>& Stat : PlayerStatMembers())
	{
		this->*Stat.Value = Saved.Stats.FindChecked(Stat.Key);
	}
	Hp = Saved.Hp;
	AimDir = Saved.AimDirection.GetSafeNormal();
	FVector2D Position = Arena.ClampToBounds(Saved.ArenaPosition, Radius);
	Arena.ResolveCircle(Position, Radius);
	SetActorLocation(FVector(Arena.ArenaToWorld(Position), 42.0), false, nullptr, ETeleportType::TeleportPhysics);

	const bool bMigrateSylviaStarter = !Saved.bHasDartStarterRules && HeroId == TEXT("sylvia")
		&& Saved.Weapons[0].Id == TEXT("nunchaku")
		&& !Saved.Weapons.ContainsByPredicate([](const FWS2SoloWeaponCheckpoint& Slot) { return Slot.Id == TEXT("dart"); });
	for (int32 Index = 0; Index < Weapons.Num(); ++Index)
	{
		const FWS2SoloWeaponCheckpoint& SavedSlot = Saved.Weapons[Index];
		UWS2WeaponComponent* Slot = Weapons[Index];
		if (SavedSlot.Id.IsEmpty())
		{
			Slot->ClearWeapon();
		}
		else
		{
			Slot->SetWeapon(Index == 0 && bMigrateSylviaStarter ? FString(TEXT("dart")) : SavedSlot.Id, SavedSlot.Tier);
			Slot->SetFusionDonors(SavedSlot.FusionDonors);
		}
		Slot->RestoreCheckpointTiming(SavedSlot.Cooldown, SavedSlot.Rng, SavedSlot.DartRoundsRemaining);
	}
	RefreshWeaponLoadout();
	WeaponFireView.WeaponId = FName(*Weapons[0]->GetWeaponId());
	WeaponFireView.FiredAt = -1.f;
	WeaponFireView.bDartWindup = false;
	UpdateWeaponPresentation();
	const float Now = HeroAbilityNow();
	HeroAbilityReadyAt = Now + Saved.AbilityCooldownLeft;
	HeroAbilityCooldownLength = Saved.AbilityCooldownLength;
	HeroAbilityLastEmergencyWave = Saved.AbilityLastEmergencyWave;
	EvadeReadyAt = Now + Saved.EvadeCooldownLeft;
	EvadeInput.Reset();
}

void AWS2PlayerPawn::BeginRegenProof()
{
	Hp = FMath::Min(Hp, MaxHp * 0.3f);
	RegenProofElapsed = 0.f;
	RegenProofAmount = 0.f;
}

void AWS2PlayerPawn::SetLanReconnectParked(bool bPark)
{
	if (!HasAuthority() || bLanReconnectParked == bPark) return;
	bLanReconnectParked = bPark;
	if (bPark)
	{
		bMovedDuringLastStep = false;
		ReconnectParkedAt = HeroAbilityNow();
		InputVector = RemoteInput = LastAbilityMove = FVector2D::ZeroVector;
		RemoteInputTimeout = 0.f;
		EvadeInput.Reset();
		FinishEvade(TEXT("lan_disconnect"));
		bReconnectRestoreTick = IsActorTickEnabled();
		bReconnectRestoreCollision = GetActorEnableCollision();
		bReconnectRestoreHidden = IsHidden();
		bReconnectRestoreRigTick = HeroRig && HeroRig->IsComponentTickEnabled();
		SetActorTickEnabled(false);
		SetActorEnableCollision(false);
		SetActorHiddenInGame(true);
		if (HeroRig) HeroRig->SetComponentTickEnabled(false);
		ReconnectRestoreWeaponTicks.Reset(Weapons.Num());
		for (UWS2WeaponComponent* Slot : Weapons)
		{
			ReconnectRestoreWeaponTicks.Add(Slot && Slot->IsComponentTickEnabled());
			if (Slot) Slot->SetComponentTickEnabled(false);
		}
	}
	else
	{
		const float ParkDuration = FMath::Max(0.f, HeroAbilityNow() - ReconnectParkedAt);
		if (HeroAbilityReadyAt > ReconnectParkedAt) HeroAbilityReadyAt += ParkDuration;
		if (EvadeReadyAt > ReconnectParkedAt) EvadeReadyAt += ParkDuration;
		SetActorEnableCollision(bReconnectRestoreCollision);
		SetActorHiddenInGame(bReconnectRestoreHidden);
		if (HeroRig) HeroRig->SetComponentTickEnabled(bReconnectRestoreRigTick);
		for (int32 Slot = 0; Slot < Weapons.Num(); ++Slot)
		{
			if (Weapons[Slot] && ReconnectRestoreWeaponTicks.IsValidIndex(Slot))
			{
				Weapons[Slot]->SetComponentTickEnabled(ReconnectRestoreWeaponTicks[Slot]);
			}
		}
		ReconnectRestoreWeaponTicks.Reset();
		RefreshDartMagazineView();
		SetActorTickEnabled(bReconnectRestoreTick);
	}
	ForceNetUpdate();
}

float AWS2PlayerPawn::IncomingDamageMultiplier(EWS2IncomingDamage Kind)
{
	switch (Kind)
	{
	case EWS2IncomingDamage::Contact:
	case EWS2IncomingDamage::EnemyMelee:
		return 1.45f;
	case EWS2IncomingDamage::Projectile:
		return 1.5f;
	case EWS2IncomingDamage::BossCharge:
		return 1.25f;
	default:
		return 1.f;
	}
}

void AWS2PlayerPawn::ApplyContactDamage(float Amount, EWS2IncomingDamage Kind, const FVector2D& TowardSource,
	const FString& SourceName, const FString& AttackName)
{
	if (!HasAuthority() || bLanReconnectParked || bDown || bInvulnerable || Amount <= 0.f ||
		GetWorld()->GetTimeSeconds() < ReviveProtectionUntil ||
		(AbilityProtectionUntil > 0.f && HeroAbilityNow() < AbilityProtectionUntil))
	{
		return;
	}
	AWS2GameMode* GameMode = GetWorld()->GetAuthGameMode<AWS2GameMode>();
	if (GameMode && GameMode->HasFinishedRun())
	{
		return;
	}

	if (TryPerfectEvade(Kind))
	{
		return;
	}

	if (DodgePct > 0.f && FMath::FRand() * 100.f < FMath::Min(60.f, DodgePct))
	{
		return;
	}

	Amount *= IncomingDamageMultiplier(Kind);
	const float EffectiveArmor = Armor + (AbilityArmorUntil > 0.f && HeroAbilityNow() < AbilityArmorUntil ? AbilityArmorBonus : 0.f);
	const float Reduction = 1.f - 1.f / (1.f + FMath::Abs(EffectiveArmor) * 0.12f);
	const float Mitigated = Amount * (EffectiveArmor >= 0.f ? 1.f - Reduction : 1.f + Reduction);
	const float Before = Hp;
	Hp -= Mitigated;
	if (Hp < Before)
	{
		ReportIncomingDamage(Kind, TowardSource, Before, SourceName, AttackName);
		if (GameMode)
		{
			GameMode->NotifyPlayerDamaged(this);
		}
	}

	if (Hp <= 0.f)
	{
		if (TryEmergencyPower())
		{
			return;
		}
		Hp = 0.f;
		bDown = true;
		AdrenalineUntil = 0.f;
		DeathSourceName = LastHitSourceName;
		DeathAttackName = LastHitAttackName;
		DeathDamage = LastHitDamage;
		DeathDamageKind = LastHitKind;
		{
			const WS2StageOne::FDeathCoach Coach = WS2StageOne::MakeDeathCoach(DeathSourceName, DeathAttackName, DeathDamage, DeathDamageKind);
			WS2PackageTrace::Write(FString::Printf(TEXT("DEATH COACH source=%s attack=%s damage=%.2f kind=%d cause=%s tip=%s"),
				*DeathSourceName, *DeathAttackName, DeathDamage, DeathDamageKind, *Coach.CauseLine, *Coach.Tip));
		}
		ResetFlowState();
		FinishEvade(TEXT("down"));
		if (GameMode)
		{
			GameMode->OnPlayerDown(this);
		}
	}
}

void AWS2PlayerPawn::ResetFlowState()
{
	FlowStage = 0;
	FlowProgress = 0.f;
	FlowChainKills = 0;
	FlowLastKillAt = -1000.0;
}

void AWS2PlayerPawn::ResetDeathCause()
{
	DeathSourceName.Reset();
	DeathAttackName.Reset();
	DeathDamage = 0.f;
	DeathDamageKind = 0;
	LastHitSourceName.Reset();
	LastHitAttackName.Reset();
	LastHitKind = 0;
	LastHitDamage = 0.f;
}

void AWS2PlayerPawn::RegisterFlowKill(bool bElite, bool bBoss)
{
	if (!HasAuthority() || bDown)
	{
		return;
	}
	WS2StageOne::FFlowState Flow;
	Flow.ChainKills = FlowChainKills;
	Flow.Stage = FlowStage;
	Flow.LastKillAt = FlowLastKillAt;
	const int32 OldStage = Flow.Stage;
	const double Now = static_cast<double>(HeroAbilityNow());
	const int32 NewStage = WS2StageOne::FlowRegisterKill(Flow, Now, WS2StageOne::FlowWeightForKill(bElite, bBoss));
	FlowChainKills = Flow.ChainKills;
	FlowLastKillAt = Flow.LastKillAt;
	FlowStage = Flow.Stage;
	FlowProgress = Flow.Progress;
	if (NewStage > OldStage)
	{
		const bool bZugabeReady = NewStage >= WS2StageOne::MaxFlowStage;
		MulticastPlaySfx(static_cast<uint8>(bZugabeReady ? WS2Audio::ESfx::ZugabeReady : WS2Audio::ESfx::FlowStageUp), GetActorLocation());
		if (bZugabeReady)
		{
			if (AWS2GameMode* OwnerMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
			{
				OwnerMode->ShowCoopSignal(WS2CoopSignals::EKind::ZugabeReady, this);
			}
			if (AWS2PlayerController* PC = Cast<AWS2PlayerController>(GetController()))
			{
				PC->ClientHaptic(static_cast<uint8>(WS2Haptics::EEvent::FlowReady));
			}
		}
	}
	if (NewStage > OldStage || FlowStage == 0)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("FLOW stage=%d progress=%.3f chain=%d source=kill"), FlowStage, FlowProgress, FlowChainKills));
	}
	ForceNetUpdate();
}

bool AWS2PlayerPawn::ConsumeFlowZugabe()
{
	if (!HasAuthority() || FlowStage < WS2StageOne::MaxFlowStage)
	{
		return false;
	}
	ResetFlowState();
	MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::ZugabeSpent), GetActorLocation());
	WS2PackageTrace::Write(TEXT("FLOW ZUGABE consumed cooldown=0"));
	ForceNetUpdate();
	return true;
}

void AWS2PlayerPawn::TickFlowState()
{
	if (!HasAuthority() || bDown)
	{
		return;
	}
	WS2StageOne::FFlowState Flow;
	Flow.ChainKills = FlowChainKills;
	Flow.Stage = FlowStage;
	Flow.LastKillAt = FlowLastKillAt;
	if (WS2StageOne::FlowExpireIfStale(Flow, static_cast<double>(HeroAbilityNow())))
	{
		const int32 OldStage = FlowStage;
		ResetFlowState();
		WS2PackageTrace::Write(FString::Printf(TEXT("FLOW expire oldStage=%d"), OldStage));
		ForceNetUpdate();
	}
}

void AWS2PlayerPawn::UpdateFlowLight(float DeltaSeconds)
{
	if (!FlowLight)
	{
		return;
	}
	const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	const bool bCombat = !bDown && NetState && NetState->bRunStarted && NetState->bWaveActive
		&& !NetState->bShopOpen && NetState->Outcome == EWS2RunOutcome::InProgress;
	const int32 Stage = bCombat ? FlowStage : 0;
	float TargetIntensity = 0.f;
	FLinearColor TargetColor(1.f, 0.78f, 0.32f);
	if (Stage == 1)
	{
		TargetIntensity = 320.f;
	}
	else if (Stage == 2)
	{
		TargetIntensity = 680.f;
		TargetColor = FLinearColor(1.f, 0.62f, 0.22f);
	}
	else if (Stage >= WS2StageOne::MaxFlowStage)
	{
		FlowLightPulse += DeltaSeconds * 9.f;
		TargetIntensity = 1150.f + 420.f * (0.5f + 0.5f * FMath::Sin(FlowLightPulse));
		TargetColor = FLinearColor(1.f, 0.88f, 0.42f);
	}
	FlowLight->SetLightColor(TargetColor);
	FlowLight->SetIntensity(TargetIntensity);
}

void AWS2PlayerPawn::EnsureFlowAuraMeshes()
{
	if (FlowAuraOutline && FlowAuraAccent)
	{
		return;
	}
	USceneComponent* SceneRoot = GetRootComponent();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
	if (!SceneRoot || !Cube || !Base)
	{
		return;
	}
	const WS2FlowFeel::FAuraStyle& Style = WS2FlowFeel::AuraStyle(1);
	FlowAuraOutline = WS2GroundBars::CreateMesh(*this, SceneRoot, Cube, Base, TEXT("FlowAuraOutline"), Style.OutlineColor);
	FlowAuraAccent = WS2GroundBars::CreateMesh(*this, SceneRoot, Cube, Base, TEXT("FlowAuraAccent"), Style.Accent);
	FlowAuraPaint = Cast<UMaterialInstanceDynamic>(FlowAuraAccent ? FlowAuraAccent->GetMaterial(0) : nullptr);
	FlowAuraOutlinePaint = Cast<UMaterialInstanceDynamic>(FlowAuraOutline ? FlowAuraOutline->GetMaterial(0) : nullptr);
}

void AWS2PlayerPawn::UpdateFlowAura(float DeltaSeconds)
{
	const UWorld* World = GetWorld();
	const AWS2GameState* NetState = World ? World->GetGameState<AWS2GameState>() : nullptr;
	const bool bCombat = !bDown && NetState && NetState->bRunStarted && NetState->bWaveActive
		&& !NetState->bShopOpen && NetState->Outcome == EWS2RunOutcome::InProgress;
	const bool bDedicated = World && World->GetNetMode() == NM_DedicatedServer;
	const WS2FlowFeel::FAuraStyle& Style = WS2FlowFeel::AuraStyle(bCombat ? FlowStage : 0);
	if (bDedicated || !World || !Style.bVisible)
	{
		if (FlowAuraStage != 0 || (FlowAuraAccent && FlowAuraAccent->GetInstanceCount() > 0))
		{
			if (FlowAuraAccent) { FlowAuraAccent->ClearInstances(); }
			if (FlowAuraOutline) { FlowAuraOutline->ClearInstances(); }
			FlowAuraStage = 0;
		}
		return;
	}
	EnsureFlowAuraMeshes();
	if (!FlowAuraOutline || !FlowAuraAccent || !FlowAuraPaint || !FlowAuraOutlinePaint)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	const bool bReduceFlash = WS2InterfaceStyle::ReduceFlashEnabled();
	const float Pulse = WS2FlowFeel::AuraPulse(Now, FlowStage, bReduceFlash);
	if (FlowAuraStage != FlowStage)
	{
		FlowAuraPaint->SetVectorParameterValue(TEXT("Color"), Style.Accent);
		FlowAuraOutlinePaint->SetVectorParameterValue(TEXT("Color"), Style.OutlineColor);
		FlowAuraStage = FlowStage;
	}
	const FVector Location = GetActorLocation();
	const double GroundZ = Style.GroundZ;
	FlowAuraOutline->SetWorldLocationAndRotation(FVector(Location.X, Location.Y, GroundZ), FRotator::ZeroRotator);
	FlowAuraAccent->SetWorldLocationAndRotation(FVector(Location.X, Location.Y, GroundZ), FRotator::ZeroRotator);
	TArray<FTransform> OutlineTransforms;
	OutlineTransforms.Reserve(64);
	TArray<FTransform> AccentTransforms;
	AccentTransforms.Reserve(64);
	WS2GroundBars::FBarSink Sink{ OutlineTransforms, AccentTransforms, Style.OutlineExtraWidth, Style.OutlineZDrop, Style.SegmentOverlap };
	const double AuraRadius = static_cast<double>(Style.Radius) * Pulse;
	const double Rotation = Now * Style.RotationSpeed;
	const int32 ArcCount = FMath::Max(1, Style.ArcCount);
	const double Span = 2.0 * PI / ArcCount;
	const double Gap = Style.ArcGapRadians;
	for (int32 Arc = 0; Arc < ArcCount; ++Arc)
	{
		const double Start = Rotation + Arc * Span + Gap * 0.5;
		WS2GroundBars::AddArc(Sink, FVector2D::ZeroVector, AuraRadius, Start, Start + Span - Gap,
			Style.BarWidth, 0.0, Style.BarHeight, Style.SegmentsPerArc);
	}
	for (int32 Pip = 0; Pip < Style.CrownPips; ++Pip)
	{
		const double Angle = Rotation + Pip * (2.0 * PI / FMath::Max(1, Style.CrownPips)) + Style.PipAngleOffsetRadians;
		WS2GroundBars::AddBar(Sink,
			WS2GroundBars::Polar(FVector2D::ZeroVector, AuraRadius + Style.PipInnerOffset, Angle),
			WS2GroundBars::Polar(FVector2D::ZeroVector, AuraRadius + Style.PipOuterOffset, Angle),
			Style.PipWidth, Style.PipZ, Style.PipHeight);
	}
	WS2GroundBars::FlushMesh(FlowAuraOutline, OutlineTransforms);
	WS2GroundBars::FlushMesh(FlowAuraAccent, AccentTransforms);
}

double AWS2PlayerPawn::GetTotalDamageTaken() const
{
	double Total = 0.0;
	for (const double Taken : DamageTaken)
	{
		Total += Taken;
	}
	return Total;
}

double AWS2PlayerPawn::GetDamageTakenByKind(EWS2IncomingDamage Kind) const
{
	const int32 Index = static_cast<int32>(Kind);
	return DamageTaken[Index];
}

void AWS2PlayerPawn::ResetDamageTaken()
{
	for (double& Taken : DamageTaken)
	{
		Taken = 0.0;
	}
}

double AWS2PlayerPawn::GetWaveDamageTakenTotal() const
{
	double Total = 0.0;
	for (const double Taken : WaveDamageTaken)
	{
		Total += Taken;
	}
	return Total;
}

double AWS2PlayerPawn::GetWaveDamageTakenByKind(EWS2IncomingDamage Kind) const
{
	const int32 Index = static_cast<int32>(Kind);
	return WaveDamageTaken[Index];
}

void AWS2PlayerPawn::ResetWaveDamageTaken()
{
	for (double& Taken : WaveDamageTaken)
	{
		Taken = 0.0;
	}
}

void AWS2PlayerPawn::ReportIncomingDamage(EWS2IncomingDamage Kind, const FVector2D& TowardSource, float Before,
	const FString& SourceName, const FString& AttackName)
{
	static const bool bTraceDamage = [] {
		int32 Requested = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2damagetrace="), Requested) && Requested > 0;
	}();
	const int32 Index = static_cast<int32>(Kind);
	const bool bContinuous = Kind == EWS2IncomingDamage::Contact || Kind == EWS2IncomingDamage::Poison;
	const double Now = GetWorld()->GetTimeSeconds();
	const float Remaining = FMath::Max(0.f, Hp);
	const float Taken = Before - Remaining;
	LastHitSourceName = SourceName;
	LastHitAttackName = AttackName;
	LastHitKind = static_cast<uint8>(Kind);
	LastHitDamage = Taken;
	const FVector2D Direction = TowardSource.GetSafeNormal();
	const bool bShow = Now >= NextDamageCueAt[Index];
	uint16 Sequence = 0;
	if (bShow)
	{
		NextDamageCueAt[Index] = Now + (bContinuous ? 0.55 : 0.16);
		if (++DamageCueSequence == 0)
		{
			++DamageCueSequence;
		}
		Sequence = DamageCueSequence;
		const float Severity = FMath::Clamp(Taken / FMath::Max(0.2f * MaxHp, 1.f), 0.f, 1.f);
		ClientShowDamageCue(static_cast<uint8>(Kind), Direction, Severity, Sequence);
	}
	// Always record the confirmed HP loss server-side for the wave report.
	// The trace below only adds logging; it must not gate the statistic.
	DamageTaken[Index] += Taken;
	WaveDamageTaken[Index] += Taken;
	if (bTraceDamage)
	{
		if (!bContinuous || bShow || Remaining == 0.f)
		{
			static constexpr const TCHAR* SourceNames[] = {
				TEXT("unspecified"), TEXT("contact"), TEXT("melee"), TEXT("projectile"), TEXT("boss_charge"), TEXT("poison")
			};
			static_assert(UE_ARRAY_COUNT(SourceNames) == static_cast<int32>(EWS2IncomingDamage::Count));
			const AWS2GameMode* GameMode = GetWorld()->GetAuthGameMode<AWS2GameMode>();
			const UWS2WaveDirector* Director = GameMode ? GameMode->GetDirector() : nullptr;
			WS2PackageTrace::Write(FString::Printf(
				TEXT("PLAYER DAMAGE pawn=%s kind=%s wave=%d taken=%.5f total=%.2f before=%.5f after=%.5f dirX=%.3f dirY=%.3f evade=%d cue=%u"),
				*GetName(), SourceNames[Index], Director ? Director->GetWave() : 0, Taken, DamageTaken[Index],
				Before, Remaining, Direction.X, Direction.Y, IsEvading() ? 1 : 0, static_cast<uint32>(Sequence)));
		}
	}
}

void AWS2PlayerPawn::ClientShowDamageCue_Implementation(uint8 Kind, FVector2D TowardSource, float Severity, uint16 Sequence)
{
	if (IsLocallyControlled())
	{
		DamageCue = {TowardSource, GetWorld()->GetTimeSeconds(), Severity, Sequence, static_cast<EWS2IncomingDamage>(Kind)};
		// The camera kicks on the same cue that drives the HUD flash, so the two
		// arrive on the same frame and read as one hit. Damage over time (poison)
		// shakes nothing: a kick every tick would wobble the arena for the whole
		// duration, and touch damage only gets a muted kick.
		const EWS2IncomingDamage DamageKind = static_cast<EWS2IncomingDamage>(Kind);
		if (DamageKind != EWS2IncomingDamage::Poison)
		{
			const float ShakeSeverity = DamageKind == EWS2IncomingDamage::Contact ? Severity * 0.45f : Severity;
			if (APlayerController* OwningController = Cast<APlayerController>(GetController()))
			{
				if (AWS2ArenaCamera* Camera = Cast<AWS2ArenaCamera>(OwningController->GetViewTarget()))
				{
					Camera->PlayPlayerHurtShake(ShakeSeverity);
				}
			}
		}
	}
}

void AWS2PlayerPawn::Heal(float Amount)
{
	if (!HasAuthority() || bLanReconnectParked || bDown || Amount <= 0.f)
	{
		return;
	}
	Hp = FMath::Min(MaxHp, Hp + Amount);
}

void AWS2PlayerPawn::ReviveAt(const FVector& Location)
{
	if (!HasAuthority() || !bDown)
	{
		return;
	}
	SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	InputVector = RemoteInput = FVector2D::ZeroVector;
	Hp = MaxHp;
	bDown = false;
	ResetDeathCause();
	ResetFlowState();
	ReviveProtectionUntil = GetWorld()->GetTimeSeconds() + 1.25;
	ForceNetUpdate();
}

FVector2D AWS2PlayerPawn::GetPos2D() const
{
	const FVector Location = GetActorLocation();
	return FVector2D(Location.X, Location.Y);
}

bool AWS2PlayerPawn::MovedDuringLastStep() const
{
	const UWorld* World = GetWorld();
	return bMovedDuringLastStep && World && !World->IsPaused() && !bLanReconnectParked;
}

FVector2D AWS2PlayerPawn::GetArenaPos() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const AWS2GameMode* GameMode = World->GetAuthGameMode<AWS2GameMode>())
		{
			if (const AWS2Arena* Arena = GameMode->GetArena())
			{
				return Arena->WorldToArena(GetPos2D());
			}
		}
	}
	return GetPos2D();
}
