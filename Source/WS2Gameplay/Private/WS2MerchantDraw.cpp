#include "WS2MerchantDraw.h"

#include "WS2Math.h"
#include "WS2Progression.h"

namespace
{
	constexpr int32 TierTwoWave = 4;
	constexpr int32 TierThreeWave = 8;
	constexpr int32 TierFourWave = 13;
	constexpr int32 TierFiveWave = 16;
	constexpr int32 EarlyWeaponPriceCeiling = 80;
	constexpr int32 MaxSynergyWeightBonus = 3;
	constexpr float MaxItemLuck = 100.f;

	struct FWeaponCandidate
	{
		const WS2::FWeaponDef* Def;
		TArray<int32, TInlineAllocator<4>> Tiers;
		int32 Weight;
		int32 OwnedTier;
	};

	int32 TierCeiling(int32 Wave)
	{
		return (Wave >= TierTwoWave ? 1 : 0) + (Wave >= TierThreeWave ? 1 : 0)
			+ (Wave >= TierFourWave ? 1 : 0) + (Wave >= TierFiveWave ? 1 : 0);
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

	void BiasNewWeapons(TArray<FWeaponCandidate, TInlineAllocator<48>>& Weapons, const FString& SynergyClass)
	{
		int32 TotalNewWeight = 0;
		int32 MatchingWeight = 0;
		int32 MatchingCandidates = 0;
		for (const FWeaponCandidate& Candidate : Weapons)
		{
			if (Candidate.OwnedTier != INDEX_NONE) continue;
			TotalNewWeight += Candidate.Weight;
			if (Candidate.Def->Classes.Contains(SynergyClass))
			{
				MatchingWeight += Candidate.Weight;
				++MatchingCandidates;
			}
		}
		// Move scarce class paths toward one third of the new-weapon weight.
		// The cap preserves room for other builds, even with a small matching pool.
		const int32 MissingWeight = TotalNewWeight - 3 * MatchingWeight;
		if (MatchingCandidates == 0 || MissingWeight <= 0) return;
		const int32 Divisor = 2 * MatchingCandidates;
		const int32 Bonus = FMath::Min(MaxSynergyWeightBonus, (MissingWeight + Divisor - 1) / Divisor);
		for (FWeaponCandidate& Candidate : Weapons)
		{
			if (Candidate.OwnedTier == INDEX_NONE && Candidate.Def->Classes.Contains(SynergyClass))
			{
				Candidate.Weight += Bonus;
			}
		}
	}

	int32 ItemPrice(const WS2::FItemDef& Item, int32 Wave)
	{
		// Catalog gear gets dearer with the wave: 6,5 k unused material in the
		// measured wave-20 run showed the old fixed prices as no sink at all.
		return WS2::Progression::ItemPriceAtWave(Item.Price, Wave);
	}

	int32 ItemWeight(const WS2::FItemDef& Item, int32 Wave, int32 Luck, int32 Budget)
	{
		const bool bAbilityMilestone = (Wave >= TierTwoWave && Item.Stats.FindRef(TEXT("abilityRank")) > 0.f)
			|| (Wave >= TierThreeWave && Item.Stats.FindRef(TEXT("abilityCdMod")) > 0.f);
		const int32 BaseWeight = bAbilityMilestone ? 4 : 1;
		if (Luck == 0) return BaseWeight;
		const int32 RaritySteps = ItemPrice(Item, Wave) <= Budget ? FMath::Clamp(Item.Rarity, 1, 4) - 1 : 0;
		return BaseWeight * (100 + Luck * RaritySteps);
	}

}

int32 WS2MerchantDraw::WeaponShopPrice(int32 CatalogPrice, int32 Tier, int32 Wave)
{
	// Catalog prices roughly double with each tier. Normalize that growth before
	// adding the merchant's established tier and wave progression.
	const int32 Divisor = 2 << Tier;
	const int32 NormalizedPrice = CatalogPrice / Divisor + (CatalogPrice % Divisor != 0 ? 1 : 0);
	const int32 Core = CatalogPrice > 0 ? FMath::Max(8, NormalizedPrice) : 12;
	return Core + Tier * 6 + Wave * 2;
}

int32 WS2MerchantDraw::SecondaryWeaponRefund(int32 Tier)
{
	return 6 + 4 * FMath::Clamp(Tier, 0, 4);
}

TArray<FWS2ShopOffer> WS2MerchantDraw::Draw(const WS2::FDatabase& Db, const FGuid& RunId, int32 Wave,
	int32 PlayerSlot, int32 Reroll, const WS2::FWeaponDef* Starter, TFunctionRef<bool(const WS2::FWeaponDef&, int32)> CanBuy,
	TFunctionRef<int32(const WS2::FWeaponDef&)> GetOwnedTier, const FOfferBias& Bias)
{
	const uint32 DrawKey = HashCombine(HashCombine(GetTypeHash(Wave), GetTypeHash(PlayerSlot)), GetTypeHash(Reroll));
	const uint32 RunKey = HashCombine(HashCombine(RunId.A, RunId.B), HashCombine(RunId.C, RunId.D));
	FWS2Rng Rng((static_cast<uint64>(RunKey) << 32) | DrawKey);
	const int32 MaxTier = TierCeiling(Wave);
	TArray<FWeaponCandidate, TInlineAllocator<48>> Weapons;
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		if (!Weapon.RequiredHero.IsEmpty() && Weapon.RequiredHero != Bias.HeroId) continue;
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
	if (!Bias.SynergyClass.IsEmpty()) BiasNewWeapons(Weapons, Bias.SynergyClass);
	// A melee starter needs a real weapon choice before tier upgrades open in
	// wave four. Without this, the single opening weapon slot is a lottery over
	// all weapon kinds and pure melee builds starve before their first upgrade.
	const bool bMeleeStarter = Starter && Starter->Kind == TEXT("melee");

	TArray<FWS2ShopOffer> Offers;
	Offers.Reserve(WS2::MerchantOfferCount);
	const auto DrawWeapon = [&Weapons, &Rng](bool bUpgradeOnly, const FWeaponCandidate* Excluded, bool bMeleeOnly)
		-> const FWeaponCandidate*
	{
		const auto Weight = [bUpgradeOnly, Excluded, bMeleeOnly](const FWeaponCandidate& Candidate)
		{
			return &Candidate != Excluded && (!bUpgradeOnly || Candidate.OwnedTier != INDEX_NONE)
				&& (!bMeleeOnly || Candidate.Def->Kind == TEXT("melee")) ? Candidate.Weight : 0;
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
		Offer.Cost = WeaponShopPrice(Candidate.Def->Tiers[Offer.Tier].Price, Offer.Tier, Wave);
	};
	const FWeaponCandidate* Upgrade = nullptr;
	if (Wave == TierTwoWave || Wave == TierThreeWave || Wave == TierFourWave || Wave == TierFiveWave)
	{
		Upgrade = Weapons.FindByPredicate([Starter](const FWeaponCandidate& Candidate)
		{
			return Candidate.Def == Starter && Candidate.OwnedTier != INDEX_NONE;
		});
	}
	if (!Upgrade) Upgrade = DrawWeapon(true, nullptr, false);
	if (Upgrade) AddWeapon(*Upgrade);
	const FWeaponCandidate* Other = Wave == 1 && Reroll == 0 ? Weapons.FindByPredicate([](const FWeaponCandidate& Candidate)
	{
		return Candidate.OwnedTier == INDEX_NONE && !Candidate.Def->RequiredHero.IsEmpty();
	}) : nullptr;
	if (bMeleeStarter && Wave < TierTwoWave && (!Other || Other->Def->Kind != TEXT("melee")))
	{
		if (const FWeaponCandidate* MeleeOther = DrawWeapon(false, Upgrade, true))
		{
			Other = MeleeOther;
		}
	}
	if (!Other) Other = DrawWeapon(false, Upgrade, false);
	if (Other) AddWeapon(*Other);

	// An upgrade and an alternate weapon each take one slot when eligible.
	// Gear fills the remaining slots, including when no weapon can be bought.
	const int32 ItemSlots = WS2::MerchantOfferCount - Offers.Num();
	int32 Luck = FMath::IsFinite(Bias.Luck) ? FMath::RoundToInt(FMath::Clamp(Bias.Luck, 0.f, MaxItemLuck)) : 0;
	if (Luck > 0 && !Db.Items.FindByPredicate([&Bias, Wave](const WS2::FItemDef& Item)
	{
		return Item.Rarity > 1 && ItemPrice(Item, Wave) <= Bias.MaterialBudget;
	}))
	{
		Luck = 0; // Reuse the original seeded draw when all weights would gain the same scale.
	}
	TArray<int32, TInlineAllocator<WS2::MerchantOfferCount>> ChosenItems;
	for (int32 Slot = 0; Slot < ItemSlots; ++Slot)
	{
		int32 TotalWeight = 0;
		for (int32 Index = 0; Index < Db.Items.Num(); ++Index)
		{
			if (!ChosenItems.Contains(Index)) TotalWeight += ItemWeight(Db.Items[Index], Wave, Luck, Bias.MaterialBudget);
		}
		if (TotalWeight == 0) break;
		int32 Ticket = Rng.RangeI(1, TotalWeight);
		for (int32 Index = 0; Index < Db.Items.Num(); ++Index)
		{
			if (ChosenItems.Contains(Index)) continue;
			const WS2::FItemDef& Item = Db.Items[Index];
			Ticket -= ItemWeight(Item, Wave, Luck, Bias.MaterialBudget);
			if (Ticket > 0) continue;
			ChosenItems.Add(Index);
			FWS2ShopOffer& Offer = Offers.AddDefaulted_GetRef();
			Offer.Kind = TEXT("item");
			Offer.Id = Item.Id;
			Offer.Label = Item.Name;
			Offer.Cost = ItemPrice(Item, Wave);
			break;
		}
	}
	return Offers;
}
