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
}

TArray<FWS2ShopOffer> WS2MerchantDraw::Draw(const WS2::FDatabase& Db, const FGuid& RunId, int32 Wave,
	int32 PlayerSlot, int32 Reroll, const WS2::FWeaponDef* Starter, TFunctionRef<bool(const WS2::FWeaponDef&, int32)> CanBuy)
{
	const uint32 DrawKey = HashCombine(HashCombine(GetTypeHash(Wave), GetTypeHash(PlayerSlot)), GetTypeHash(Reroll));
	const uint32 RunKey = HashCombine(HashCombine(RunId.A, RunId.B), HashCombine(RunId.C, RunId.D));
	FWS2Rng Rng((static_cast<uint64>(RunKey) << 32) | DrawKey);
	const int32 MaxTier = TierCeiling(Wave);
	TArray<FWeaponCandidate, TInlineAllocator<48>> Weapons;
	int32 TotalWeight = 0;
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		if (Weapon.Tiers.IsEmpty() || (Wave < TierThreeWave && Weapon.Tiers[0].Price > EarlyWeaponPriceCeiling)) continue;
		FWeaponCandidate Candidate{ &Weapon, {}, WeaponWeight(Weapon, Starter) };
		for (int32 Tier = 0; Tier <= MaxTier && Weapon.Tiers.IsValidIndex(Tier); ++Tier)
		{
			if (CanBuy(Weapon, Tier)) Candidate.Tiers.Add(Tier);
		}
		if (!Candidate.Tiers.IsEmpty())
		{
			TotalWeight += Candidate.Weight;
			Weapons.Add(MoveTemp(Candidate));
		}
	}

	TArray<FWS2ShopOffer> Offers;
	Offers.Reserve(3);
	if (TotalWeight > 0)
	{
		int32 Ticket = Rng.RangeI(1, TotalWeight);
		for (const FWeaponCandidate& Candidate : Weapons)
		{
			Ticket -= Candidate.Weight;
			if (Ticket > 0) continue;
			FWS2ShopOffer& Offer = Offers.AddDefaulted_GetRef();
			Offer.Kind = TEXT("weapon");
			Offer.Id = Candidate.Def->Id;
			Offer.Tier = Candidate.Tiers[Rng.RangeI(0, Candidate.Tiers.Num() - 1)];
			Offer.Label = Candidate.Def->Name;
			// Change offer progression here while keeping the existing economy curve.
			Offer.Cost = 12 + Offer.Tier * 6 + Wave * 2;
			break;
		}
	}

	if (!Db.Items.IsEmpty())
	{
		const auto AddItem = [&Offers, &Db](int32 Index)
		{
			const WS2::FItemDef& Item = Db.Items[Index];
			FWS2ShopOffer& Offer = Offers.AddDefaulted_GetRef();
			Offer.Kind = TEXT("item");
			Offer.Id = Item.Id;
			Offer.Label = Item.Name;
			Offer.Cost = FMath::Max(8, Item.Price);
		};
		const int32 First = Rng.RangeI(0, Db.Items.Num() - 1);
		AddItem(First);
		if (Db.Items.Num() > 1)
		{
			const int32 Second = Rng.RangeI(0, Db.Items.Num() - 2);
			AddItem(Second < First ? Second : Second + 1);
		}
	}
	return Offers;
}
