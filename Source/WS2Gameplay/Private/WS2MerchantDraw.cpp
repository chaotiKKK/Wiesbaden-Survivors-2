#include "WS2MerchantDraw.h"

#include "WS2Math.h"

namespace
{
	constexpr int32 TierTwoWave = 4;
	constexpr int32 TierThreeWave = 8;
	constexpr int32 TierFourWave = 13;
	constexpr int32 EarlyWeaponPriceCeiling = 80;

	struct FWeaponCandidate
	{
		const WS2::FWeaponDef* Def;
		TArray<int32, TInlineAllocator<4>> Tiers;
		int32 Weight;
		int32 OwnedTier;
	};

	int32 TierCeiling(int32 Wave)
	{
		return (Wave >= TierTwoWave ? 1 : 0) + (Wave >= TierThreeWave ? 1 : 0) + (Wave >= TierFourWave ? 1 : 0);
	}

	int32 WeaponWeight(const WS2::FWeaponDef& Weapon, const WS2::FWeaponDef* Starter)
	{
		if (Starter)
		{
			if (Weapon.Id == Starter->Id) return 4;
			for (const FString& Class : Starter->Classes)
			{
				if (Weapon.Classes.Contains(Class)) return 2;
			}
		}
		return 1;
	}

	int32 ItemWeight(const WS2::FItemDef& Item, int32 Wave)
	{
		if (Wave >= TierTwoWave && Item.Stats.FindRef(TEXT("abilityRank")) > 0.f) return 4;
		if (Wave >= TierThreeWave && Item.Stats.FindRef(TEXT("abilityCdMod")) > 0.f) return 4;
		return 1;
	}
}

TArray<FWS2ShopOffer> WS2MerchantDraw::Draw(const WS2::FDatabase& Db, const FGuid& RunId, int32 Wave,
	int32 PlayerSlot, int32 Reroll, const WS2::FWeaponDef* Starter, TFunctionRef<bool(const WS2::FWeaponDef&, int32)> CanBuy,
	TFunctionRef<int32(const WS2::FWeaponDef&)> GetOwnedTier)
{
	const uint32 DrawKey = HashCombine(HashCombine(GetTypeHash(Wave), GetTypeHash(PlayerSlot)), GetTypeHash(Reroll));
	const uint32 RunKey = HashCombine(HashCombine(RunId.A, RunId.B), HashCombine(RunId.C, RunId.D));
	FWS2Rng Rng((static_cast<uint64>(RunKey) << 32) | DrawKey);
	const int32 MaxTier = TierCeiling(Wave);
	TArray<FWeaponCandidate, TInlineAllocator<48>> Weapons;
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		const int32 OwnedTier = GetOwnedTier(Weapon);
		if (Weapon.Tiers.IsEmpty() || (OwnedTier == INDEX_NONE && Wave < TierThreeWave
			&& Weapon.Tiers[0].Price > EarlyWeaponPriceCeiling)) continue;
		FWeaponCandidate Candidate{ &Weapon, {}, WeaponWeight(Weapon, Starter), OwnedTier };
		for (int32 Tier = OwnedTier + 1; Tier <= MaxTier && Weapon.Tiers.IsValidIndex(Tier); ++Tier)
		{
			if (CanBuy(Weapon, Tier)) Candidate.Tiers.Add(Tier);
		}
		if (!Candidate.Tiers.IsEmpty())
		{
			Weapons.Add(MoveTemp(Candidate));
		}
	}

	TArray<FWS2ShopOffer> Offers;
	Offers.Reserve(3);
	const auto DrawWeapon = [&Weapons, &Rng](bool bUpgradeOnly, const FWeaponCandidate* Excluded)
		-> const FWeaponCandidate*
	{
		const auto Weight = [bUpgradeOnly, Excluded](const FWeaponCandidate& Candidate)
		{
			return &Candidate != Excluded && (!bUpgradeOnly || Candidate.OwnedTier != INDEX_NONE) ? Candidate.Weight : 0;
		};
		int32 TotalWeight = 0;
		for (const FWeaponCandidate& Candidate : Weapons) TotalWeight += Weight(Candidate);
		if (TotalWeight == 0) return nullptr;
		int32 Ticket = Rng.RangeI(1, TotalWeight);
		for (const FWeaponCandidate& Candidate : Weapons)
		{
			Ticket -= Weight(Candidate);
			if (Ticket <= 0) return &Candidate;
		}
		return nullptr;
	};
	const auto AddWeapon = [&Offers, &Rng, Wave](const FWeaponCandidate& Candidate)
	{
		FWS2ShopOffer& Offer = Offers.AddDefaulted_GetRef();
		Offer.Kind = TEXT("weapon");
		Offer.Id = Candidate.Def->Id;
		Offer.CurrentWeaponTier = Candidate.OwnedTier;
		Offer.Tier = Candidate.OwnedTier != INDEX_NONE ? Candidate.Tiers.Last()
			: Candidate.Tiers[Rng.RangeI(0, Candidate.Tiers.Num() - 1)];
		Offer.Label = Candidate.Def->Name;
		Offer.Cost = 12 + Offer.Tier * 6 + Wave * 2;
	};
	const FWeaponCandidate* Upgrade = nullptr;
	if (Wave == TierTwoWave || Wave == TierThreeWave || Wave == TierFourWave)
	{
		Upgrade = Weapons.FindByPredicate([Starter](const FWeaponCandidate& Candidate)
		{
			return Candidate.Def == Starter && Candidate.OwnedTier != INDEX_NONE;
		});
	}
	if (!Upgrade) Upgrade = DrawWeapon(true, nullptr);
	if (Upgrade) AddWeapon(*Upgrade);
	if (const FWeaponCandidate* Other = DrawWeapon(false, Upgrade)) AddWeapon(*Other);

	// An empty or capped inventory preserves the two item slots. An upgrade
	// and a separate weapon each take one slot when both are eligible.
	const int32 ItemSlots = FMath::Min(2, 3 - Offers.Num());
	int32 PreviousItem = INDEX_NONE;
	for (int32 Slot = 0; Slot < ItemSlots; ++Slot)
	{
		int32 TotalWeight = 0;
		for (int32 Index = 0; Index < Db.Items.Num(); ++Index)
		{
			if (Index != PreviousItem) TotalWeight += ItemWeight(Db.Items[Index], Wave);
		}
		if (TotalWeight == 0) break;
		int32 Ticket = Rng.RangeI(1, TotalWeight);
		for (int32 Index = 0; Index < Db.Items.Num(); ++Index)
		{
			if (Index == PreviousItem) continue;
			const WS2::FItemDef& Item = Db.Items[Index];
			Ticket -= ItemWeight(Item, Wave);
			if (Ticket > 0) continue;
			PreviousItem = Index;
			FWS2ShopOffer& Offer = Offers.AddDefaulted_GetRef();
			Offer.Kind = TEXT("item");
			Offer.Id = Item.Id;
			Offer.Label = Item.Name;
			Offer.Cost = FMath::Max(8, Item.Price);
			break;
		}
	}
	return Offers;
}
