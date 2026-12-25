#include "WS2Progression.h"

#include "WS2Math.h"
#include "WS2PlayerPawn.h"

namespace
{
	struct FCapRow
	{
		const TCHAR* Id;
		float Cap;
	};

	// One table for every consumer: ApplyStat, the level-up board and the checker.
	const FCapRow Caps[] = {
		{ TEXT("maxHp"), 0.f },
		{ TEXT("hpRegen"), WS2::Progression::RegenCapPerSecond },
		{ TEXT("lifesteal"), WS2::Progression::LifestealCapPct },
		{ TEXT("dmgP"), WS2::Progression::DamageCapPct },
		{ TEXT("melee"), WS2::Progression::MeleeCapPct },
		{ TEXT("ranged"), WS2::Progression::RangedCapPct },
		{ TEXT("elem"), WS2::Progression::ElementCapPct },
		{ TEXT("atkSpd"), WS2::Progression::AttackSpeedCapPct },
		{ TEXT("crit"), WS2::Progression::CritCapPoints },
		{ TEXT("critDmg"), WS2::Progression::CritDamageCapPct },
		{ TEXT("eng"), WS2::Progression::EngineeringCapPoints },
		{ TEXT("range"), WS2::Progression::RangeCapPct },
		{ TEXT("armor"), WS2::Progression::ArmorCapPoints },
		{ TEXT("dodge"), WS2::Progression::DodgeCapPoints },
		{ TEXT("speed"), WS2::Progression::SpeedCapPct },
		{ TEXT("luck"), WS2::Progression::LuckCapPoints },
		{ TEXT("harvest"), WS2::Progression::HarvestCapPoints },
		{ TEXT("xpGain"), WS2::Progression::XpGainCapPct },
		{ TEXT("expSize"), WS2::Progression::ExplosionSizeCapPct },
		{ TEXT("pierce"), WS2::Progression::PierceCapPoints },
		{ TEXT("bounce"), WS2::Progression::BounceCapPoints },
		{ TEXT("knock"), WS2::Progression::KnockbackCapPct },
		{ TEXT("abilityRank"), WS2::Progression::AbilityRankCapPoints },
		{ TEXT("abilityCdMod"), WS2::Progression::AbilityCooldownCapPct },
	};

	// Only stats with an offerAmount in stats.json reach a board: eng, luck,
	// harvest, xpGain and bounce have none today. Every group therefore needs at
	// least three such stats, or its card would always be the same one.
	const TCHAR* const OffenseIds[] = {
		TEXT("dmgP"), TEXT("atkSpd"), TEXT("ranged"), TEXT("melee"), TEXT("elem"),
		TEXT("crit"), TEXT("critDmg"), TEXT("pierce"), TEXT("expSize"), TEXT("abilityRank")
	};

	const TCHAR* const DefenseIds[] = {
		TEXT("maxHp"), TEXT("hpRegen"), TEXT("armor"), TEXT("dodge"), TEXT("speed"),
		TEXT("lifesteal")
	};

	const TCHAR* const UtilityIds[] = {
		TEXT("range"), TEXT("knock"), TEXT("abilityCdMod")
	};
}

namespace WS2::Progression
{
	float StatCap(const FString& StatId)
	{
		for (const FCapRow& Row : Caps)
		{
			if (StatId.Equals(Row.Id, ESearchCase::CaseSensitive))
			{
				return Row.Cap;
			}
		}
		return 0.f;
	}

	float PickAmount(float BaseAmount, int32 PriorPicks)
	{
		if (BaseAmount <= 0.f)
		{
			return 0.f;
		}
		const float Share = FMath::Max(RepeatFloorShare,
			FMath::Pow(RepeatDecay, static_cast<float>(FMath::Max(0, PriorPicks))));
		return BaseAmount * Share;
	}

	float ClampGain(const FString& StatId, float Current, float Gain)
	{
		// Negative gains (curses, synergy removal) never pass a ceiling; they stay.
		if (!FMath::IsFinite(Gain) || Gain <= 0.f)
		{
			return Gain;
		}
		const float Cap = StatCap(StatId);
		if (Cap <= 0.f)
		{
			return Gain;
		}
		return FMath::Clamp(Cap - Current, 0.f, Gain);
	}

	int32 ItemPriceAtWave(int32 CatalogPrice, int32 Wave)
	{
		const int32 Base = FMath::Max(8, CatalogPrice);
		const float Growth = 1.f + ItemPriceGrowthPerWave * (FMath::Clamp(Wave, 1, 20) - 1);
		return FMath::Max(8, FMath::RoundToInt(static_cast<float>(Base) * Growth));
	}

	EGroup GroupOf(const FString& StatId)
	{
		for (const TCHAR* Id : OffenseIds)
		{
			if (StatId.Equals(Id, ESearchCase::CaseSensitive)) return EGroup::Offense;
		}
		for (const TCHAR* Id : DefenseIds)
		{
			if (StatId.Equals(Id, ESearchCase::CaseSensitive)) return EGroup::Defense;
		}
		return EGroup::Utility;
	}

	FString FormatAmount(float Amount)
	{
		if (FMath::Abs(Amount - FMath::RoundToFloat(Amount)) < 0.05f)
		{
			return FString::FromInt(FMath::RoundToInt(Amount));
		}
		FString Text = FString::Printf(TEXT("%.1f"), Amount);
		Text.ReplaceInline(TEXT("."), TEXT(","));
		return Text;
	}

	TArray<FWS2ShopOffer> LevelOffers(const WS2::FDatabase& Db, int32 Wave, int32 Seed,
		TFunctionRef<int32(const FString&)> PriorPicks, TFunctionRef<float(const FString&)> CurrentValue)
	{
		FWS2Rng Rng((static_cast<uint64>(static_cast<uint32>(FMath::Max(0, Wave))) << 32)
			| static_cast<uint32>(Seed));

		// A stat is offerable while it is authored and still below its ceiling.
		const auto Offerable = [&Db, &CurrentValue](const FString& Id) -> const WS2::FStatDef*
		{
			const WS2::FStatDef* Stat = Db.Stats.FindByPredicate([&Id](const WS2::FStatDef& Candidate)
			{
				return Candidate.Id == Id;
			});
			if (!Stat || Stat->OfferAmount <= 0.f || Stat->OfferEffect.IsEmpty())
			{
				return nullptr;
			}
			const float Cap = StatCap(Id);
			if (Cap > 0.f && CurrentValue(Id) >= Cap - 0.05f)
			{
				return nullptr;
			}
			return Stat;
		};

		TArray<const WS2::FStatDef*> Chosen;
		const auto AddFromGroup = [&Offerable, &Chosen](const TCHAR* const* Ids, int32 Count,
			const TArray<const WS2::FStatDef*>& Excluded, FWS2Rng& Rng)
		{
			TArray<const WS2::FStatDef*, TInlineAllocator<12>> Pool;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				if (const WS2::FStatDef* Stat = Offerable(Ids[Index]))
				{
					if (!Excluded.Contains(Stat))
					{
						Pool.Add(Stat);
					}
				}
			}
			if (Pool.IsEmpty())
			{
				return false;
			}
			Chosen.Add(Pool[Rng.RangeI(0, Pool.Num() - 1)]);
			return true;
		};

		AddFromGroup(OffenseIds, UE_ARRAY_COUNT(OffenseIds), Chosen, Rng);
		AddFromGroup(DefenseIds, UE_ARRAY_COUNT(DefenseIds), Chosen, Rng);
		AddFromGroup(UtilityIds, UE_ARRAY_COUNT(UtilityIds), Chosen, Rng);

		// Fallback: a group may be exhausted late in a run; keep the board at
		// three cards so the player always chooses instead of losing a level-up.
		if (Chosen.Num() < 3)
		{
			TArray<const WS2::FStatDef*, TInlineAllocator<24>> Leftover;
			for (const WS2::FStatDef& Stat : Db.Stats)
			{
				if (const WS2::FStatDef* OfferableStat = Offerable(Stat.Id))
				{
					if (!Chosen.Contains(OfferableStat))
					{
						Leftover.Add(OfferableStat);
					}
				}
			}
			while (Chosen.Num() < 3 && !Leftover.IsEmpty())
			{
				const int32 Index = Rng.RangeI(0, Leftover.Num() - 1);
				Chosen.Add(Leftover[Index]);
				Leftover.RemoveAt(Index, 1, EAllowShrinking::No);
			}
		}

		TArray<FWS2ShopOffer> Offers;
		Offers.Reserve(Chosen.Num());
		for (const WS2::FStatDef* Stat : Chosen)
		{
			FWS2ShopOffer Offer;
			Offer.Kind = TEXT("stat");
			Offer.Id = Stat->Id;
			Offer.Label = Stat->Name;
			Offer.PriorPicks = PriorPicks(Stat->Id);
			Offer.Amount = PickAmount(Stat->OfferAmount, Offer.PriorPicks);
			Offer.Cost = 0;
			Offer.bAvailable = Offer.Amount > 0.01f;
			Offer.Effect = Stat->OfferEffect.Replace(TEXT("{amount}"), *FormatAmount(Offer.Amount));
			Offers.Add(MoveTemp(Offer));
		}
		return Offers;
	}

	void FillOfferCompare(const WS2::FDatabase& Db, AWS2PlayerPawn& Buyer, FWS2ShopOffer& Offer)
	{
		Offer.Compare.Reset();
		const auto FindStatDef = [&Db](const FString& Id) -> const WS2::FStatDef*
		{
			for (const WS2::FStatDef& Stat : Db.Stats)
			{
				if (Stat.Id == Id) return &Stat;
			}
			return nullptr;
		};
		const auto AddRow = [&Offer](const FString& Label, const FString& Unit, float Before, float After,
			bool bHasBefore = true, bool bLowerIsBetter = false)
		{
			FWS2OfferCompareRow& Row = Offer.Compare.AddDefaulted_GetRef();
			Row.Label = Label;
			Row.Unit = Unit;
			Row.Before = Before;
			Row.After = After;
			Row.bHasBefore = bHasBefore;
			Row.bLowerIsBetter = bLowerIsBetter;
			Row.bUnchanged = bHasBefore && FMath::IsNearlyEqual(Before, After, 0.01f);
		};
		// One value after the purchase, mirroring ApplyStat: positive gains pass the
		// ceiling, negative gains stay and MaxHp never drops below 1.
		const auto AddStatRow = [&Buyer, &AddRow, &FindStatDef](const FString& StatId, float Amount, const FString& FallbackLabel)
		{
			const WS2::FStatDef* Stat = FindStatDef(StatId);
			const float Before = Buyer.GetStatValue(StatId);
			if (!FMath::IsFinite(Amount)) return;
			const float Gain = Amount > 0.f ? ClampGain(StatId, Before, Amount) : Amount;
			float After = Before + Gain;
			if (StatId == TEXT("maxHp")) After = FMath::Max(1.f, Before + Gain);
			AddRow(Stat ? Stat->Name : FallbackLabel, Stat ? Stat->Unit : FString(), Before, After);
		};
		if (Offer.Kind == TEXT("stat"))
		{
			AddStatRow(Offer.Id, Offer.Amount, Offer.Label);
			return;
		}
		if (Offer.Kind == TEXT("item"))
		{
			const WS2::FItemDef* Item = Db.FindItem(Offer.Id);
			if (!Item) return;
			for (const TPair<FString, float>& Entry : Item->Stats)
			{
				AddStatRow(Entry.Key, Entry.Value, Entry.Key);
			}
			return;
		}
		if (Offer.Kind == TEXT("weapon"))
		{
			const WS2::FWeaponDef* Weapon = Db.FindWeapon(Offer.Id);
			if (!Weapon || !Weapon->Tiers.IsValidIndex(Offer.Tier)) return;
			const WS2::FWeaponTier& NewTier = Weapon->Tiers[Offer.Tier];
			const bool bHasBefore = Offer.CurrentWeaponTier >= 0 && Weapon->Tiers.IsValidIndex(Offer.CurrentWeaponTier);
			const WS2::FWeaponTier& OldTier = bHasBefore ? Weapon->Tiers[Offer.CurrentWeaponTier] : NewTier;
			AddRow(TEXT("Schaden"), FString(), OldTier.Damage, NewTier.Damage, bHasBefore);
			AddRow(TEXT("Takt"), TEXT("s"), OldTier.Cooldown, NewTier.Cooldown, bHasBefore, true);
			const float OldDps = bHasBefore && OldTier.Cooldown > 0.f
				? OldTier.Damage * FMath::Max(1, OldTier.Pellets) / OldTier.Cooldown : 0.f;
			const float NewDps = NewTier.Cooldown > 0.f ? NewTier.Damage * FMath::Max(1, NewTier.Pellets) / NewTier.Cooldown : 0.f;
			AddRow(TEXT("Schaden/s"), FString(), OldDps, NewDps, bHasBefore);
		}
	}
}
