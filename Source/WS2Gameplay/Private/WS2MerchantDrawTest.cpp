#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2MerchantDraw.h"
#include "WS2Progression.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MerchantDrawTest, "WS2.Gameplay.Merchant.OfferProgression",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MerchantDrawTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	const WS2::FWeaponDef* Starter = Db.FindWeapon(TEXT("loeschwasser"));
	if (!TestNotNull(TEXT("Leonidas starter"), Starter)) return false;
	const auto CanBuy = [Starter](const WS2::FWeaponDef& Weapon, int32 Tier)
	{
		return Weapon.Id != Starter->Id || Tier > 0;
	};
	const auto OwnedTier = [Starter](const WS2::FWeaponDef& Weapon)
	{
		return Weapon.Id == Starter->Id ? 0 : INDEX_NONE;
	};
	const auto Signature = [](const TArray<FWS2ShopOffer>& Offers)
	{
		FString Result;
		for (const FWS2ShopOffer& Offer : Offers) Result += Offer.Id + FString::FromInt(Offer.Tier) + TEXT("|");
		return Result;
	};
	TSet<FString> InitialBoards;
	bool bSlotsDiffer = false;
	bool bRerollDiffers = false;
	bool bCanChooseOtherClass = false;
	bool bLaterHasTierFour = false;
	bool bLaterHasTierFive = false;
	for (uint32 Sample = 1; Sample <= 64; ++Sample)
	{
		const FGuid RunId(Sample, 0x9E3779B9u, 0x85EBCA6Bu, Sample ^ 0xC2B2AE35u);
		const TArray<FWS2ShopOffer> First = WS2MerchantDraw::Draw(Db, RunId, 1, 0, 0, Starter, CanBuy, OwnedTier);
		if (!TestEqual(TEXT("one weapon and three items"), First.Num(), 4)) return false;
		const WS2::FWeaponDef* Offered = Db.FindWeapon(First[0].Id);
		if (!TestNotNull(TEXT("first offer is a weapon"), Offered)) return false;
		TestTrue(TEXT("opening shop avoids higher tiers, high-entry weapons and redundant starter offers"),
			First[0].Tier == 0 && Offered->Tiers[0].Price <= 80 && First[0].Id != Starter->Id);
		TSet<FString> ItemIds;
		for (int32 Index = 1; Index < First.Num(); ++Index)
		{
			TestEqual(TEXT("remaining opening offers are items"), First[Index].Kind, FString(TEXT("item")));
			ItemIds.Add(First[Index].Id);
		}
		TestEqual(TEXT("all three item choices are distinct"), ItemIds.Num(), 3);
		const FString FirstSignature = Signature(First);
		InitialBoards.Add(FirstSignature);
		TestEqual(TEXT("repeating run, player and reroll yields the same draw"),
			Signature(WS2MerchantDraw::Draw(Db, RunId, 1, 0, 0, Starter, CanBuy, OwnedTier)), FirstSignature);
		bSlotsDiffer |= Signature(WS2MerchantDraw::Draw(Db, RunId, 1, 1, 0, Starter, CanBuy, OwnedTier)) != FirstSignature;
		bRerollDiffers |= Signature(WS2MerchantDraw::Draw(Db, RunId, 1, 0, 1, Starter, CanBuy, OwnedTier)) != FirstSignature;

		const TArray<FWS2ShopOffer> WaveFour = WS2MerchantDraw::Draw(Db, RunId, 4, 0, 0, Starter, CanBuy, OwnedTier);
		const TArray<FWS2ShopOffer> WaveEight = WS2MerchantDraw::Draw(Db, RunId, 8, 0, 0, Starter, CanBuy, OwnedTier);
		const TArray<FWS2ShopOffer> WaveThirteen = WS2MerchantDraw::Draw(Db, RunId, 13, 0, 0, Starter, CanBuy, OwnedTier);
		const TArray<FWS2ShopOffer> WaveSixteen = WS2MerchantDraw::Draw(Db, RunId, 16, 0, 0, Starter, CanBuy, OwnedTier);
		if (!TestEqual(TEXT("a progression board fills four slots"), WaveFour.Num(), 4)
			|| WaveEight.IsEmpty() || WaveThirteen.IsEmpty() || WaveSixteen.IsEmpty()) return false;
		TestTrue(TEXT("a milestone offer can upgrade the starter with its current tier visible"),
			WaveFour[0].Id == Starter->Id && WaveFour[0].Tier == 1 && WaveFour[0].CurrentWeaponTier == 0);
		TestTrue(TEXT("the next milestone opens tier III"), WaveEight[0].Tier == 2);
		TestTrue(TEXT("an upgrade board still permits a different weapon or gear"), WaveFour[1].Kind == TEXT("weapon")
			&& WaveFour[1].Id != Starter->Id && WaveFour[1].CurrentWeaponTier == INDEX_NONE && WaveFour[2].Kind == TEXT("item"));
		const TArray<FWS2ShopOffer> Full = WS2MerchantDraw::Draw(Db, RunId, 4, 0, 0, Starter,
			[Starter](const WS2::FWeaponDef& Weapon, int32 Tier) { return Weapon.Id == Starter->Id && Tier > 0; }, OwnedTier);
		if (!TestEqual(TEXT("a constrained inventory still fills four slots"), Full.Num(), 4)) return false;
		TestTrue(TEXT("an unavailable alternate weapon leaves three distinct equipment choices"),
			Full[0].Id == Starter->Id && Full[1].Kind == TEXT("item") && Full[2].Kind == TEXT("item") && Full[3].Kind == TEXT("item")
			&& Full[1].Id != Full[2].Id && Full[1].Id != Full[3].Id && Full[2].Id != Full[3].Id);
		bLaterHasTierFour |= WaveThirteen[0].Tier == 3;
		bLaterHasTierFive |= WaveSixteen[0].Id == Starter->Id && WaveSixteen[0].Tier == 4
			&& WaveSixteen[0].CurrentWeaponTier == 0;
		bCanChooseOtherClass |= !Offered->Classes.Contains(TEXT("elemental")) && !Offered->Classes.Contains(TEXT("support"));
	}
	TestTrue(TEXT("starts vary across runs"), InitialBoards.Num() > 32);
	TestTrue(TEXT("a different player's slot can change the draw"), bSlotsDiffer);
	TestTrue(TEXT("a personal reroll can change the draw"), bRerollDiffers);
	TestTrue(TEXT("other weapon classes are available"), bCanChooseOtherClass);
	TestTrue(TEXT("all tiers are accessible later"), bLaterHasTierFour);
	TestTrue(TEXT("the wave sixteen milestone opens tier five"), bLaterHasTierFive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MerchantGiftblickTest, "WS2.Gameplay.Merchant.SylviaGiftblick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MerchantHeroWeaponsTest, "WS2.Gameplay.Merchant.HeroWeapons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MerchantHeroWeaponsTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	const auto CanBuyAll = [](const WS2::FWeaponDef&, int32) { return true; };
	const auto OwnedNone = [](const WS2::FWeaponDef&) { return INDEX_NONE; };
	const auto SeenForHero = [&Db, &CanBuyAll, &OwnedNone](const FString& HeroId)
	{
		WS2MerchantDraw::FOfferBias Bias;
		Bias.HeroId = HeroId;
		TSet<FString> Weapons;
		TSet<FString> Tiers;
		for (uint32 Sample = 1; Sample <= 32; ++Sample)
		{
			const FGuid RunId(Sample, 0x9E3779B9u, 0x85EBCA6Bu, Sample ^ 0xC2B2AE35u);
			for (int32 Wave = 1; Wave <= 20; ++Wave)
			{
				for (int32 Reroll = 0; Reroll < 3; ++Reroll)
				{
					for (const FWS2ShopOffer& Offer : WS2MerchantDraw::Draw(Db, RunId, Wave, 0, Reroll, nullptr, CanBuyAll, OwnedNone, Bias))
					{
						if (Offer.Kind == TEXT("weapon"))
						{
							Weapons.Add(Offer.Id);
							Tiers.Add(FString::Printf(TEXT("%s@T%d"), *Offer.Id, Offer.Tier + 1));
						}
					}
				}
			}
		}
		return TPair<TSet<FString>, TSet<FString>>(MoveTemp(Weapons), MoveTemp(Tiers));
	};

	int32 CatalogWeapons = 0, CatalogTiers = 0, GeneralWeapons = 0, GeneralTiers = 0;
	TMap<FString, int32> HeroWeapons, HeroTiers;
	TArray<const WS2::FWeaponDef*> Bound;
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		++CatalogWeapons;
		CatalogTiers += Weapon.Tiers.Num();
		if (Weapon.RequiredHero.IsEmpty())
		{
			++GeneralWeapons;
			GeneralTiers += Weapon.Tiers.Num();
		}
		else
		{
			Bound.Add(&Weapon);
			HeroWeapons.Add(Weapon.RequiredHero, HeroWeapons.FindRef(Weapon.RequiredHero) + 1);
			HeroTiers.Add(Weapon.RequiredHero, HeroTiers.FindRef(Weapon.RequiredHero) + Weapon.Tiers.Num());
		}
	}
	TestTrue(TEXT("catalog holds hero-bound weapons"), Bound.Num() >= 1);
	TestTrue(TEXT("catalog holds general weapons"), GeneralWeapons > 0);
	const auto EveryTierReachable = [&Db](const FString& HeroId)
	{
		constexpr int32 TierUnlockWave[] = { 1, 4, 8, 13, 16 };
		WS2MerchantDraw::FOfferBias Bias;
		Bias.HeroId = HeroId;
		for (const WS2::FWeaponDef& Weapon : Db.Weapons)
		{
			if (!Weapon.RequiredHero.IsEmpty() && Weapon.RequiredHero != HeroId) continue;
			for (int32 Tier = 0; Tier < 5; ++Tier)
			{
				if (!Weapon.Tiers.IsValidIndex(Tier)) return false;
				const int32 Wave = Tier < 3 && Weapon.Tiers[0].Price > 80 ? 8 : TierUnlockWave[Tier];
				const TArray<FWS2ShopOffer> Offers = WS2MerchantDraw::Draw(Db, FGuid(19, 23, 29, 31),
					Wave, 0, 0, nullptr,
					[&Weapon, Tier](const WS2::FWeaponDef& Candidate, int32 CandidateTier)
					{
						return Candidate.Id == Weapon.Id && CandidateTier == Tier;
					},
					[](const WS2::FWeaponDef&) { return INDEX_NONE; }, Bias);
				if (!Offers.ContainsByPredicate([&Weapon, Tier](const FWS2ShopOffer& Offer)
				{
					return Offer.Kind == TEXT("weapon") && Offer.Id == Weapon.Id && Offer.Tier == Tier;
				}))
				{
					return false;
				}
			}
		}
		return true;
	};

	// General context: no hero weapon appears, all general ones do.
	{
		const TPair<TSet<FString>, TSet<FString>> Seen = SeenForHero(FString());
		TestEqual(TEXT("empty hero reaches all general weapons"), Seen.Key.Num(), GeneralWeapons);
		TestTrue(TEXT("empty hero reaches all general tiers"), EveryTierReachable(FString()));
		for (const WS2::FWeaponDef* Weapon : Bound)
		{
			TestFalse(TEXT("empty hero never sees a hero-bound weapon"), Seen.Key.Contains(Weapon->Id));
		}
	}
	// Each bound hero: sees general pool plus its own weapon, never others'.
	for (const WS2::FWeaponDef* Weapon : Bound)
	{
		const FString& HeroId = Weapon->RequiredHero;
		TestTrue(TEXT("bound hero exists in the data"), Db.FindHero(HeroId) != nullptr);
		const TPair<TSet<FString>, TSet<FString>> Seen = SeenForHero(HeroId);
		TestEqual(TEXT("own hero reaches general plus own weapons"), Seen.Key.Num(), GeneralWeapons + HeroWeapons.FindRef(HeroId));
		TestTrue(TEXT("own hero reaches general plus own tiers"), EveryTierReachable(HeroId));
		TestTrue(TEXT("own hero sees its bound weapon"), Seen.Key.Contains(Weapon->Id));
		for (const WS2::FWeaponDef* Other : Bound)
		{
			if (Other->RequiredHero != HeroId)
			{
				TestFalse(TEXT("own hero never sees another hero's weapon"), Seen.Key.Contains(Other->Id));
			}
		}
	}
	return true;
}

bool FWS2MerchantGiftblickTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	const WS2::FWeaponDef* Giftblick = Db.FindWeapon(TEXT("giftblick"));
	const WS2::FWeaponDef* Darts = Db.FindWeapon(TEXT("dart"));
	if (!TestNotNull(TEXT("Giftblick"), Giftblick) || !TestNotNull(TEXT("Darts"), Darts)) return false;
	TestEqual(TEXT("Giftblick has five tiers"), Giftblick->Tiers.Num(), 5);
	TestEqual(TEXT("Giftblick belongs to Sylvia"), Giftblick->RequiredHero, FString(TEXT("sylvia")));
	const auto CanBuy = [Darts](const WS2::FWeaponDef& Weapon, int32 Tier) { return &Weapon != Darts || Tier > 0; };
	const auto Owned = [Darts](const WS2::FWeaponDef& Weapon) { return &Weapon == Darts ? 0 : INDEX_NONE; };
	const auto HasGiftblick = [](const TArray<FWS2ShopOffer>& Offers)
	{
		return Offers.ContainsByPredicate([](const FWS2ShopOffer& Offer) { return Offer.Id == TEXT("giftblick"); });
	};
	WS2MerchantDraw::FOfferBias Bias;
	Bias.HeroId = TEXT("sylvia");
	const FGuid Run(1, 2, 3, 4);
	const TArray<FWS2ShopOffer> SylviaOffers = WS2MerchantDraw::Draw(Db, Run, 1, 0, 0, Darts, CanBuy, Owned, Bias);
	const FWS2ShopOffer* FirstGiftblick = SylviaOffers.FindByPredicate(
		[](const FWS2ShopOffer& Offer) { return Offer.Id == TEXT("giftblick"); });
	if (TestNotNull(TEXT("Sylvia can choose Giftblick in her first shop"), FirstGiftblick))
	{
		TestEqual(TEXT("first Giftblick costs sixteen material"), FirstGiftblick->Cost, 16);
	}
	Bias.HeroId = TEXT("leonidas");
	TestFalse(TEXT("Other heroes cannot draw Giftblick even when the caller says they can buy it"),
		HasGiftblick(WS2MerchantDraw::Draw(Db, Run, 1, 0, 0, Darts, CanBuy, Owned, Bias)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MerchantWeaponPriceTest, "WS2.Gameplay.Merchant.WeaponPriceBands",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MerchantWeaponPriceTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	const auto PriceAt = [&Db](const FString& Id, int32 Tier, int32 Wave)
	{
		WS2MerchantDraw::FOfferBias Bias;
		if (const WS2::FWeaponDef* Weapon = Db.FindWeapon(Id))
		{
			Bias.HeroId = Weapon->RequiredHero;
		}
		const TArray<FWS2ShopOffer> Offers = WS2MerchantDraw::Draw(Db, FGuid(1, 2, 3, 4), Wave, 0, 0, nullptr,
			[&Id, Tier](const WS2::FWeaponDef& Weapon, int32 CandidateTier) { return Weapon.Id == Id && CandidateTier == Tier; },
			[](const WS2::FWeaponDef&) { return INDEX_NONE; }, Bias);
		const FWS2ShopOffer* Offer = Offers.FindByPredicate([](const FWS2ShopOffer& Card) { return Card.Kind == TEXT("weapon"); });
		return Offer ? Offer->Cost : INDEX_NONE;
	};
	TestEqual(TEXT("opening pistol price"), PriceAt(TEXT("pistol"), 0, 1), 10);
	TestEqual(TEXT("opening piercing nailgun price"), PriceAt(TEXT("nagler"), 0, 1), 16);
	TestEqual(TEXT("wave four tier II pistol price"), PriceAt(TEXT("pistol"), 1, 4), 22);
	TestEqual(TEXT("wave four tier II nailgun price rounds up"), PriceAt(TEXT("nagler"), 1, 4), 28);
	TestEqual(TEXT("legendary weapons are not sold in the opening waves"), PriceAt(TEXT("leg_rheingold"), 0, 4), INDEX_NONE);
	TestEqual(TEXT("legendary entry price at wave eight"), PriceAt(TEXT("leg_rheingold"), 0, 8), 61);
	TestEqual(TEXT("legendary tier IV price at wave thirteen"), PriceAt(TEXT("leg_rheingold"), 3, 13), 89);
	TestEqual(TEXT("legendary tier V price at wave sixteen"), PriceAt(TEXT("leg_rheingold"), 4, 16), 101);

	TArray<int32> OpeningPrices, WaveFourTierTwoPrices, TierFivePrices;
	constexpr int32 FirstTierWave[] = { 1, 4, 8, 13, 16 };
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		for (int32 Tier = 0; Tier < UE_ARRAY_COUNT(FirstTierWave) && Weapon.Tiers.IsValidIndex(Tier); ++Tier)
		{
			const int32 FirstWave = Weapon.Tiers[0].Price > 80 ? FMath::Max(8, FirstTierWave[Tier]) : FirstTierWave[Tier];
			const int32 Price = PriceAt(Weapon.Id, Tier, FirstWave);
			TestTrue(TEXT("every first purchase costs more than its recycling refund"),
				Price > WS2MerchantDraw::SecondaryWeaponRefund(Tier));
			if (FirstWave == 1) OpeningPrices.Add(Price);
			if (FirstWave == 4) WaveFourTierTwoPrices.Add(Price);
			if (Tier == 4) TierFivePrices.Add(Price);
		}
	}
	OpeningPrices.Sort();
	WaveFourTierTwoPrices.Sort();
	if (!TestTrue(TEXT("both early catalog bands are populated"), !OpeningPrices.IsEmpty() && !WaveFourTierTwoPrices.IsEmpty())) return false;
	const auto Median = [](const TArray<int32>& Prices) { return 0.5 * (Prices[(Prices.Num() - 1) / 2] + Prices[Prices.Num() / 2]); };
	TestEqual(TEXT("opening catalog median stays at fourteen"), Median(OpeningPrices), 14.0);
	TestEqual(TEXT("wave four tier II catalog median stays at twenty-six"), Median(WaveFourTierTwoPrices), 26.0);
	TestEqual(TEXT("tier V catalog covers all 45 weapons"), TierFivePrices.Num(), 45);
	if (!TestTrue(TEXT("tier V catalog has all wave sixteen prices"), TierFivePrices.Num() == 45)) return false;
	TierFivePrices.Sort();
	TestEqual(TEXT("tier V wave sixteen median shop price stays at sixty-nine"), Median(TierFivePrices), 69.0);
	for (int32 Price : TierFivePrices)
	{
		TestTrue(TEXT("every tier V wave sixteen shop price stays in 64-106"), Price >= 64 && Price <= 106);
	}
	for (int32 Tier = 0; Tier <= 4; ++Tier)
	{
		TestEqual(TEXT("recycle refund follows 6 + 4 x tier"),
			WS2MerchantDraw::SecondaryWeaponRefund(Tier), 6 + 4 * Tier);
	}
	TestEqual(TEXT("tier V recycle refund is twenty-two"), WS2MerchantDraw::SecondaryWeaponRefund(4), 22);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MerchantTierFiveTest, "WS2.Gameplay.Merchant.TierFive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MerchantTierFiveTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	TestEqual(TEXT("catalog has all 45 weapons"), Db.Weapons.Num(), 45);
	int32 CatalogTiers = 0;
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		TestEqual(*FString::Printf(TEXT("%s has five tiers"), *Weapon.Id), Weapon.Tiers.Num(), 5);
		CatalogTiers += Weapon.Tiers.Num();
	}
	TestEqual(TEXT("catalog has all 225 tiers"), CatalogTiers, 225);

	const auto CanBuyAll = [](const WS2::FWeaponDef&, int32) { return true; };
	const auto OwnedNone = [](const WS2::FWeaponDef&) { return INDEX_NONE; };
	bool bTierThreeBeforeSixteen = false;
	bool bTierFourAtSixteen = false;
	for (uint32 Sample = 1; Sample <= 128; ++Sample)
	{
		const FGuid RunId(Sample, 0x9E3779B9u, 0x85EBCA6Bu, Sample ^ 0xC2B2AE35u);
		for (int32 Wave = 13; Wave <= 15; ++Wave)
		{
			for (const FWS2ShopOffer& Offer : WS2MerchantDraw::Draw(Db, RunId, Wave, 0, 0, nullptr, CanBuyAll, OwnedNone))
			{
				if (Offer.Kind != TEXT("weapon")) continue;
				TestTrue(TEXT("no tier V offer before wave sixteen"), Offer.Tier <= 3);
				bTierThreeBeforeSixteen |= Offer.Tier == 3;
			}
		}
		for (const FWS2ShopOffer& Offer : WS2MerchantDraw::Draw(Db, RunId, 16, 0, 0, nullptr, CanBuyAll, OwnedNone))
		{
			if (Offer.Kind == TEXT("weapon") && Offer.Tier == 4) bTierFourAtSixteen = true;
		}
	}
	TestTrue(TEXT("tier IV stays available before wave sixteen"), bTierThreeBeforeSixteen);
	TestTrue(TEXT("wave sixteen adds tier V offers"), bTierFourAtSixteen);

	const auto OwnedTierThree = [](const WS2::FWeaponDef&) { return 3; };
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		if (!TestTrue(*FString::Printf(TEXT("%s has a tier V row"), *Weapon.Id), Weapon.Tiers.IsValidIndex(4))) continue;
		WS2MerchantDraw::FOfferBias Bias;
		Bias.HeroId = Weapon.RequiredHero;
		const TArray<FWS2ShopOffer> Offers = WS2MerchantDraw::Draw(Db, FGuid(7, 11, 13, 17), 16, 0, 0,
			&Weapon, CanBuyAll, OwnedTierThree, Bias);
		if (!TestTrue(TEXT("wave sixteen board is populated"), !Offers.IsEmpty())) continue;
		const FWS2ShopOffer& Milestone = Offers[0];
		TestTrue(*FString::Printf(TEXT("%s milestone upgrades the owned starter"), *Weapon.Id), Milestone.Id == Weapon.Id);
		TestEqual(TEXT("wave sixteen milestone opens tier V"), Milestone.Tier, 4);
		TestEqual(TEXT("milestone shows tier IV as the current tier"), Milestone.CurrentWeaponTier, 3);
		TestEqual(TEXT("tier V cost follows the merchant formula"), Milestone.Cost,
			WS2MerchantDraw::WeaponShopPrice(Weapon.Tiers[4].Price, 4, 16));
		TestTrue(TEXT("tier V shop price stays inside the measured 64-106 band"),
			Milestone.Cost >= 64 && Milestone.Cost <= 106);
		const double PriceRatio = static_cast<double>(Weapon.Tiers[4].Price) / FMath::Max(1, Weapon.Tiers[3].Price);
		TestTrue(TEXT("tier V catalog price is 1.8-2.2x tier IV"), PriceRatio >= 1.8 - 1e-6 && PriceRatio <= 2.2 + 1e-6);
	}
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MerchantSynergyBiasTest, "WS2.Gameplay.Merchant.ScarceSynergyOptions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MerchantSynergyBiasTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	const WS2::FWeaponDef* Starter = Db.FindWeapon(TEXT("dart"));
	if (!TestNotNull(TEXT("Sylvia's starter"), Starter)) return false;
	const auto OwnedTier = [Starter](const WS2::FWeaponDef& Weapon) { return &Weapon == Starter ? 0 : INDEX_NONE; };
	const auto CanBuy = [Starter](const WS2::FWeaponDef& Weapon, int32 Tier) { return &Weapon != Starter || Tier > 0; };
	const auto Match = [&Db](const FWS2ShopOffer& Offer)
	{
		const WS2::FWeaponDef* Weapon = Db.FindWeapon(Offer.Id);
		return Weapon && Weapon->Classes.Contains(TEXT("medical"));
	};
	const WS2MerchantDraw::FOfferBias Bias{TEXT("medical"), 0.f};
	int32 BaselineMatches = 0;
	int32 BiasedMatches = 0;
	TSet<FString> OtherWeapons;
	bool bKeptMilestoneAndFullInventoryRules = true;
	for (uint32 Sample = 1; Sample <= 1024; ++Sample)
	{
		const FGuid RunId(Sample, 23, 45, Sample ^ 89);
		const TArray<FWS2ShopOffer> Baseline = WS2MerchantDraw::Draw(Db, RunId, 1, 0, 0, Starter, CanBuy, OwnedTier);
		const TArray<FWS2ShopOffer> Biased = WS2MerchantDraw::Draw(Db, RunId, 1, 0, 0, Starter, CanBuy, OwnedTier, Bias);
		if (!TestTrue(TEXT("class bias keeps a full opening board"), Baseline.Num() == 4 && Biased.Num() == 4)) return false;
		BaselineMatches += Match(Baseline[0]);
		BiasedMatches += Match(Biased[0]);
		if (!Match(Biased[0])) OtherWeapons.Add(Biased[0].Id);
		const TArray<FWS2ShopOffer> Milestone = WS2MerchantDraw::Draw(Db, RunId, 4, 0, 0, Starter, CanBuy, OwnedTier, Bias);
		const TArray<FWS2ShopOffer> Full = WS2MerchantDraw::Draw(Db, RunId, 4, 0, 0, Starter,
			[Starter](const WS2::FWeaponDef& Weapon, int32 Tier) { return &Weapon == Starter && Tier > 0; }, OwnedTier, Bias);
		bKeptMilestoneAndFullInventoryRules &= Milestone.Num() == 4 && Milestone[0].Id == Starter->Id
			&& Milestone[0].Tier == 1 && Full.Num() == 4 && Full[0].Id == Starter->Id && Full[0].Tier == 1
			&& Full[1].Kind == TEXT("item") && Full[2].Kind == TEXT("item");
	}
	TestTrue(TEXT("scarce medical sidearms become meaningfully more frequent"), BiasedMatches > BaselineMatches + 64);
	TestTrue(TEXT("the majority of opening draws can still be off-class"), BiasedMatches < 512 && OtherWeapons.Num() > 20);
	TestTrue(TEXT("the starter milestone and inventory limits still apply"), bKeptMilestoneAndFullInventoryRules);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MerchantItemLuckTest, "WS2.Gameplay.Merchant.ItemLuck",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MerchantItemLuckTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	const auto CanBuy = [](const WS2::FWeaponDef&, int32) { return false; };
	const auto OwnedTier = [](const WS2::FWeaponDef&) { return INDEX_NONE; };
	const WS2MerchantDraw::FOfferBias Lucky{FString(), 50.f};
	const WS2MerchantDraw::FOfferBias Unlucky{FString(), -50.f};
	int32 RareAtZero = 0;
	int32 RareWhenLucky = 0;
	bool bKeptPriceAndDistinctness = true;
	bool bKeptNeutralDraws = true;
	for (uint32 Sample = 1; Sample <= 1024; ++Sample)
	{
		const FGuid RunId(Sample, 13, 37, Sample ^ 91);
		const auto Draw = [&Db, &RunId, &CanBuy, &OwnedTier](const WS2MerchantDraw::FOfferBias& Bias)
		{
			return WS2MerchantDraw::Draw(Db, RunId, 4, 0, 0, nullptr, CanBuy, OwnedTier, Bias);
		};
		const TArray<FWS2ShopOffer> Neutral = Draw({});
		const TArray<FWS2ShopOffer> Biased = Draw(Lucky);
		const TArray<FWS2ShopOffer> Negative = Draw(Unlucky);
		if (!TestTrue(TEXT("an item-only board has four cards"), Neutral.Num() == WS2::MerchantOfferCount
			&& Biased.Num() == WS2::MerchantOfferCount && Negative.Num() == WS2::MerchantOfferCount)) return false;
		TSet<FString> BiasedIds;
		for (int32 Slot = 0; Slot < Neutral.Num(); ++Slot)
		{
			const WS2::FItemDef* BaseItem = Db.FindItem(Neutral[Slot].Id);
			const WS2::FItemDef* LuckyItem = Db.FindItem(Biased[Slot].Id);
			if (!TestTrue(TEXT("both draws resolve to catalog items"), BaseItem && LuckyItem)) return false;
			BiasedIds.Add(Biased[Slot].Id);
			RareAtZero += BaseItem->Rarity >= 3;
			RareWhenLucky += LuckyItem->Rarity >= 3;
			bKeptPriceAndDistinctness &= Biased[Slot].Cost == WS2::Progression::ItemPriceAtWave(LuckyItem->Price, 4);
			bKeptNeutralDraws &= Neutral[Slot].Id == Negative[Slot].Id && Neutral[Slot].Cost == Negative[Slot].Cost;
		}
		bKeptPriceAndDistinctness &= BiasedIds.Num() == WS2::MerchantOfferCount;
	}
	TestTrue(TEXT("positive luck raises the frequency of rare equipment"), RareWhenLucky > RareAtZero + 128);
	TestTrue(TEXT("luck preserves distinct cards and catalog prices"), bKeptPriceAndDistinctness);
	TestTrue(TEXT("negative and zero luck have the same legacy draw"), bKeptNeutralDraws);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MerchantBudgetLuckTest, "WS2.Gameplay.Merchant.ItemLuckRespectsBudget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MerchantBudgetLuckTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase Db;
	const auto AddItem = [&Db](const TCHAR* Id, int32 Rarity, int32 Cost)
	{
		WS2::FItemDef& Item = Db.Items.AddDefaulted_GetRef();
		Item.Id = Id;
		Item.Rarity = Rarity;
		Item.Price = Cost;
	};
	AddItem(TEXT("affordable_rare"), 2, 40);
	AddItem(TEXT("expensive_rare"), 2, 60);
	AddItem(TEXT("expensive_common"), 1, 60);
	int32 AffordableWithoutLuck = 0;
	int32 AffordableWithLuck = 0;
	int32 ExpensiveRare = 0;
	int32 ExpensiveCommon = 0;
	bool bKeptUnaffordableDraws = true;
	bool bClampedLuck = true;
	for (uint32 Sample = 1; Sample <= 1024; ++Sample)
	{
		const FGuid RunId(Sample, 59, 71, Sample ^ 13);
		const auto Draw = [&Db, &RunId](float Luck, int32 Budget)
		{
			// Wave 1 keeps the catalog price, so the budget assertions test the
			// weighting and not the wave-2 price growth.
			return WS2MerchantDraw::Draw(Db, RunId, 1, 0, 0, nullptr,
				[](const WS2::FWeaponDef&, int32) { return false; }, [](const WS2::FWeaponDef&) { return INDEX_NONE; },
				{FString(), Luck, Budget});
		};
		const TArray<FWS2ShopOffer> Neutral = Draw(0.f, 40);
		const TArray<FWS2ShopOffer> Affordable = Draw(100.f, 40);
		const TArray<FWS2ShopOffer> TooExpensive = Draw(100.f, 39);
		const TArray<FWS2ShopOffer> ExcessLuck = Draw(1000.f, 40);
		if (!TestTrue(TEXT("a small catalog shows each available item once"),
			Neutral.Num() == Db.Items.Num() && Affordable.Num() == Db.Items.Num()
			&& TooExpensive.Num() == Db.Items.Num() && ExcessLuck.Num() == Db.Items.Num())) return false;
		// With every item present, the first slot exposes the weighted draw without
		// conflating it with the other slots, which exhaust the small fixture.
		AffordableWithoutLuck += Neutral[0].Id == TEXT("affordable_rare");
		AffordableWithLuck += Affordable[0].Id == TEXT("affordable_rare");
		ExpensiveRare += Affordable[0].Id == TEXT("expensive_rare");
		ExpensiveCommon += Affordable[0].Id == TEXT("expensive_common");
		for (int32 Slot = 0; Slot < Neutral.Num(); ++Slot)
		{
			bKeptUnaffordableDraws &= Neutral[Slot].Id == TooExpensive[Slot].Id;
			bClampedLuck &= Affordable[Slot].Id == ExcessLuck[Slot].Id;
		}
	}
	TestTrue(TEXT("a rare item at the exact budget is offered more often"), AffordableWithLuck > AffordableWithoutLuck + 128);
	TestTrue(TEXT("unaffordable rare and common items retain their relative weights"), FMath::Abs(ExpensiveRare - ExpensiveCommon) < 80);
	TestTrue(TEXT("an entirely unaffordable board reuses the neutral draw"), bKeptUnaffordableDraws);
	TestTrue(TEXT("luck above 100 reuses the capped draw"), bClampedLuck);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MerchantMeleeStarterTest, "WS2.Gameplay.Merchant.MeleeStarterOffers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MerchantMeleeStarterTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	int32 MeleeConfigs = 0;
	bool bSawOtherKind = false;
	for (const WS2::FHeroDef& Hero : Db.Heroes)
	{
		const WS2::FWeaponDef* Starter = Db.FindWeapon(Hero.StartWeapon);
		if (!Starter || Starter->Kind != TEXT("melee")) continue;
		++MeleeConfigs;
			const auto CanBuy = [Starter](const WS2::FWeaponDef& Weapon, int32 Tier)
		{
			return Weapon.Id != Starter->Id || Tier > 0;
		};
		const auto OnlyStarterOwned = [Starter](const WS2::FWeaponDef& Weapon)
		{
			return Weapon.Id == Starter->Id ? 0 : INDEX_NONE;
		};
		const WS2::FWeaponDef* Second = Db.FindWeapon(Starter->Id == TEXT("wrench") ? TEXT("knife") : TEXT("wrench"));
		const auto TwoMeleeOwned = [Starter, Second](const WS2::FWeaponDef& Weapon)
		{
			return (Weapon.Id == Starter->Id || (Second && Weapon.Id == Second->Id)) ? 0 : INDEX_NONE;
		};
		WS2MerchantDraw::FOfferBias Bias;
		Bias.HeroId = Hero.Id;
		for (uint32 Sample = 1; Sample <= 32; ++Sample)
		{
			const FGuid RunId(Sample, 0x51A7u + static_cast<uint32>(MeleeConfigs), 0x9E3779B9u, Sample ^ 0x7F4A7C15u);
			for (int32 Wave = 1; Wave <= 3; ++Wave)
			{
				for (const bool bSecondOwned : {false, true})
				{
					const auto OwnedForEarly = [bSecondOwned, Starter, Second](const WS2::FWeaponDef& Weapon)
					{
						return Weapon.Id == Starter->Id || (bSecondOwned && Second && Weapon.Id == Second->Id)
							? 0 : INDEX_NONE;
					};
					const TArray<FWS2ShopOffer> Early = WS2MerchantDraw::Draw(Db, RunId, Wave, 0, 0, Starter,
						CanBuy, OwnedForEarly, Bias);
					const FWS2ShopOffer* WeaponOffer = Early.FindByPredicate([](const FWS2ShopOffer& Offer)
					{
						return Offer.Kind == TEXT("weapon");
					});
					const WS2::FWeaponDef* Offered = WeaponOffer ? Db.FindWeapon(WeaponOffer->Id) : nullptr;
					if (!TestTrue(TEXT("melee starter sees a matching weapon offer in waves one to three"),
						Early.Num() == WS2::MerchantOfferCount && WeaponOffer && Offered
						&& Offered->Kind == TEXT("melee") && WeaponOffer->Id != Starter->Id && WeaponOffer->Tier == 0))
					{
						return false;
					}
				}
			}
			const TArray<FWS2ShopOffer> WaveFour = WS2MerchantDraw::Draw(Db, RunId, 4, 0, 0, Starter,
				CanBuy, OnlyStarterOwned, Bias);
			if (!TestTrue(TEXT("wave four opens the starter upgrade next to another weapon"),
				WaveFour.Num() == WS2::MerchantOfferCount && WaveFour[0].Id == Starter->Id
				&& WaveFour[0].Tier == 1 && WaveFour[1].Kind == TEXT("weapon") && WaveFour[1].Id != Starter->Id))
			{
				return false;
			}
			const WS2::FWeaponDef* OtherDef = Db.FindWeapon(WaveFour[1].Id);
			bSawOtherKind |= OtherDef && OtherDef->Kind != TEXT("melee");
		}
	}
	TestTrue(TEXT("at least two melee starter configurations exist"), MeleeConfigs >= 2);
	TestTrue(TEXT("other weapon kinds remain reachable from wave four on"), bSawOtherKind);
	return true;
}
#endif
