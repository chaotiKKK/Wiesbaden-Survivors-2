#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Data.h"
#include "WS2Progression.h"

namespace
{
	const WS2::FStatDef* FindStat(const WS2::FDatabase& Db, const TCHAR* Id)
	{
		return Db.Stats.FindByPredicate([Id](const WS2::FStatDef& Stat) { return Stat.Id == Id; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ProgressionCapsTest, "WS2.Progression.StatCeilings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ProgressionCapsTest::RunTest(const FString& Parameters)
{
	using namespace WS2::Progression;

	// A gain is cut exactly at the ceiling, never above it.
	TestEqual(TEXT("movement tempo stops at +30 %"), ClampGain(TEXT("speed"), 25.f, 10.f), 5.f);
	TestEqual(TEXT("a stat at its ceiling gains nothing"), ClampGain(TEXT("speed"), 30.f, 10.f), 0.f);
	TestEqual(TEXT("attack speed stops at +100 %"), ClampGain(TEXT("atkSpd"), 90.f, 10.f), 10.f);
	TestEqual(TEXT("attack speed above the ceiling gains nothing"), ClampGain(TEXT("atkSpd"), 95.f, 10.f), 5.f);
	TestEqual(TEXT("damage stops at +150 %"), ClampGain(TEXT("dmgP"), 149.f, 10.f), 1.f);
	TestEqual(TEXT("max health has no ceiling"), ClampGain(TEXT("maxHp"), 900.f, 10.f), 10.f);
	TestEqual(TEXT("a negative gain passes unchanged"), ClampGain(TEXT("maxHp"), 20.f, -10.f), -10.f);
	TestEqual(TEXT("an unknown stat has no ceiling"), ClampGain(TEXT("unknown"), 0.f, 3.f), 3.f);
	TestEqual(TEXT("ceiling of maxHp is reported as none"), StatCap(TEXT("maxHp")), 0.f);
	TestEqual(TEXT("ceiling of tempo is 30"), StatCap(TEXT("speed")), 30.f);

	// Repeated picks decay and never fall below the documented floor.
	TestEqual(TEXT("first pick pays the full amount"), PickAmount(10.f, 0), 10.f);
	TestTrue(TEXT("second pick is worth less"), PickAmount(10.f, 1) < 10.f);
	TestTrue(TEXT("third pick is worth less than the second"), PickAmount(10.f, 2) < PickAmount(10.f, 1));
	TestTrue(TEXT("no repeat falls below 30 % of the catalog amount"),
		FMath::IsNearlyEqual(PickAmount(10.f, 40), 3.f, 0.01f));
	const float fivePicks = PickAmount(10.f, 0) + PickAmount(10.f, 1) + PickAmount(10.f, 2)
		+ PickAmount(10.f, 3) + PickAmount(10.f, 4);
	TestTrue(TEXT("five picks of one stat stay well under 50"), fivePicks < 40.f);
	TestTrue(TEXT("five picks still pay a real amount"), fivePicks > 28.f);

	// Item prices grow with the wave and keep the opening price.
	TestEqual(TEXT("wave 1 keeps the catalog price"), ItemPriceAtWave(130, 1), 130);
	TestTrue(TEXT("wave 20 gear is dearer"), ItemPriceAtWave(130, 20) > 200);
	TestEqual(TEXT("the cheapest item keeps its floor"), ItemPriceAtWave(4, 20), 17);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ProgressionBoardTest, "WS2.Progression.LevelUpBoard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ProgressionBoardTest::RunTest(const FString& Parameters)
{
	using namespace WS2::Progression;
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;

	const auto NoPicks = [](const FString&) { return 0; };
	const auto NoValue = [](const FString&) { return 0.f; };

	TSet<FString> Seen;
	TSet<FString> OffenseSeen;
	TSet<FString> DefenseSeen;
	TSet<FString> UtilitySeen;
	bool bAlwaysThree = true;
	bool bUnique = true;
	bool bFree = true;
	bool bGroups = true;

	for (int32 Seed = 1; Seed <= 256; ++Seed)
	{
		const TArray<FWS2ShopOffer> Offers = LevelOffers(Db, 4, Seed, NoPicks, NoValue);
		bAlwaysThree &= Offers.Num() == 3;
		TSet<FString> Ids;
		FString Signature;
		TSet<uint32> Groups;
		for (const FWS2ShopOffer& Offer : Offers)
		{
			Ids.Add(Offer.Id);
			Seen.Add(Offer.Id);
			Signature += Offer.Id + TEXT("|");
			bFree &= Offer.Cost == 0 && Offer.Kind == TEXT("stat") && Offer.bAvailable;
			Groups.Add(static_cast<uint32>(GroupOf(Offer.Id)));
			switch (GroupOf(Offer.Id))
			{
			case EGroup::Offense: OffenseSeen.Add(Offer.Id); break;
			case EGroup::Defense: DefenseSeen.Add(Offer.Id); break;
			default: UtilitySeen.Add(Offer.Id); break;
			}
			TestFalse(TEXT("every card names its real amount"), Offer.Effect.Contains(TEXT("{amount}")));
		}
		bUnique &= Ids.Num() == Offers.Num();
		bGroups &= Groups.Num() == 3;
		TestEqual(TEXT("the same wave and seed draw the same board"), Signature,
			[&Db, Seed, &NoPicks, &NoValue]()
			{
				FString Repeat;
				for (const FWS2ShopOffer& Offer : LevelOffers(Db, 4, Seed, NoPicks, NoValue))
				{
					Repeat += Offer.Id + TEXT("|");
				}
				return Repeat;
			}());
	}

	TestTrue(TEXT("every board has three cards"), bAlwaysThree);
	TestTrue(TEXT("no board repeats a stat"), bUnique);
	TestTrue(TEXT("every level card is free"), bFree);
	TestTrue(TEXT("every board covers offense, defense and utility"), bGroups);
	// Only stats with an offerAmount in stats.json can appear (9 / 7 / 3 today).
	TestTrue(TEXT("offense draws several different stats"), OffenseSeen.Num() >= 6);
	TestTrue(TEXT("defense draws several different stats"), DefenseSeen.Num() >= 5);
	TestTrue(TEXT("utility draws several different stats"), UtilitySeen.Num() >= 3);
	TestTrue(TEXT("cards vary across seeds"), Seen.Num() >= 18);

	// A stat at its ceiling is not offered any more.
	const FString Capped = TEXT("speed");
	const auto SpeedCapped = [&Capped](const FString& Id) { return Id == Capped ? SpeedCapPct : 0.f; };
	int32 SpeedOffers = 0;
	for (int32 Seed = 1; Seed <= 256; ++Seed)
	{
		for (const FWS2ShopOffer& Offer : LevelOffers(Db, 12, Seed, NoPicks, SpeedCapped))
		{
			SpeedOffers += Offer.Id == Capped ? 1 : 0;
		}
	}
	TestEqual(TEXT("a maxed stat leaves the board"), SpeedOffers, 0);

	// Amounts use the previous picks of the same stat.
	const auto FivePicks = [](const FString& Id) { return Id == TEXT("dmgP") ? 5 : 0; };
	bool bFoundDamage = false;
	for (int32 Seed = 1; Seed <= 64 && !bFoundDamage; ++Seed)
	{
		for (const FWS2ShopOffer& Offer : LevelOffers(Db, 6, Seed, FivePicks, NoValue))
		{
			if (Offer.Id == TEXT("dmgP"))
			{
				bFoundDamage = true;
				const WS2::FStatDef* Stat = FindStat(Db, TEXT("dmgP"));
				TestNotNull(TEXT("damage stat exists"), Stat);
				TestEqual(TEXT("sixth damage card pays the decayed amount"), Offer.Amount,
					Stat ? PickAmount(Stat->OfferAmount, 5) : 0.f);
				TestTrue(TEXT("sixth damage card is smaller than the catalog amount"),
					Stat && Offer.Amount < Stat->OfferAmount);
			}
		}
	}
	TestTrue(TEXT("a later damage card still appears"), bFoundDamage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ProgressionOfferableStatsTest, "WS2.Progression.OfferableStats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ProgressionOfferableStatsTest::RunTest(const FString& Parameters)
{
	using namespace WS2::Progression;
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	const auto NoPicks = [](const FString&) { return 0; };
	const auto NoValue = [](const FString&) { return 0.f; };

	TSet<FString> ExpectedOfferable;
	TSet<FString> ExpectedNotOfferable;
	for (const WS2::FStatDef& Stat : Db.Stats)
	{
		if (Stat.OfferAmount > 0.f && !Stat.OfferEffect.IsEmpty()) ExpectedOfferable.Add(Stat.Id);
		else ExpectedNotOfferable.Add(Stat.Id);
	}
	TestTrue(TEXT("data holds offerable stats"), ExpectedOfferable.Num() > 0);

	TSet<FString> Seen;
	for (int32 Seed = 1; Seed <= 512; ++Seed)
	{
		for (const FWS2ShopOffer& Offer : LevelOffers(Db, 1, Seed, NoPicks, NoValue))
		{
			TestEqual(TEXT("level offer is a stat"), Offer.Kind, FString(TEXT("stat")));
			Seen.Add(Offer.Id);
		}
	}
	TestEqual(TEXT("all offerable stats appear over many seeds"), Seen.Num(), ExpectedOfferable.Num());
	for (const FString& Id : ExpectedNotOfferable)
	{
		TestFalse(TEXT("a stat without an offer never appears"), Seen.Contains(Id));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ProgressionRunawayTest, "WS2.Progression.NoRunaway",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ProgressionRunawayTest::RunTest(const FString& Parameters)
{
	using namespace WS2::Progression;
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;

	// The measured campaign (Docs/Playtest-Wellen-1-20.md, Gruppe C) reached
	// level 74 with 68 level-up cards. Even all 68 on damage cannot pass the
	// ceiling, and the level bonus (+1 % each) lives under the same cap.
	const WS2::FStatDef* Damage = FindStat(Db, TEXT("dmgP"));
	if (!TestNotNull(TEXT("damage stat exists"), Damage)) return false;

	// Applied the way the game applies it: every gain passes ClampGain.
	float Applied = 0.f;
	for (int32 Pick = 0; Pick < 68; ++Pick)
	{
		Applied += ClampGain(TEXT("dmgP"), Applied, PickAmount(Damage->OfferAmount, Pick));
	}
	TestTrue(TEXT("68 damage cards stay below the ceiling"), Applied <= DamageCapPct + 0.01f);
	TestTrue(TEXT("68 damage cards still pay a real amount"), Applied > 60.f);

	float OneHundred = 0.f;
	for (int32 Pick = 0; Pick < 100; ++Pick)
	{
		OneHundred += ClampGain(TEXT("dmgP"), OneHundred, PickAmount(Damage->OfferAmount, Pick));
	}
	TestTrue(TEXT("even 100 cards never exceed the ceiling"), OneHundred <= DamageCapPct + 0.01f);

	// The old rule paid the full amount every time: 68 cards = +680 %.
	TestTrue(TEXT("the legacy stack was ten times the ceiling"),
		Damage->OfferAmount * 68.f > 4.f * DamageCapPct);
	return true;
}
#endif
