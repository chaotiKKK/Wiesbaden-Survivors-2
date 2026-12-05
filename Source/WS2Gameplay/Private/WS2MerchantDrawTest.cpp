#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2MerchantDraw.h"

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
	for (uint32 Sample = 1; Sample <= 64; ++Sample)
	{
		const FGuid RunId(Sample, 0x9E3779B9u, 0x85EBCA6Bu, Sample ^ 0xC2B2AE35u);
		const TArray<FWS2ShopOffer> First = WS2MerchantDraw::Draw(Db, RunId, 1, 0, 0, Starter, CanBuy, OwnedTier);
		if (!TestEqual(TEXT("one weapon and two items"), First.Num(), 3)) return false;
		const WS2::FWeaponDef* Offered = Db.FindWeapon(First[0].Id);
		if (!TestNotNull(TEXT("first offer is a weapon"), Offered)) return false;
		TestTrue(TEXT("opening shop avoids higher tiers, high-entry weapons and redundant starter offers"),
			First[0].Tier == 0 && Offered->Tiers[0].Price <= 80 && First[0].Id != Starter->Id);
		TestTrue(TEXT("both item offers are distinct"), First[1].Kind == TEXT("item") && First[2].Kind == TEXT("item")
			&& First[1].Id != First[2].Id);
		const FString FirstSignature = Signature(First);
		InitialBoards.Add(FirstSignature);
		TestEqual(TEXT("repeating run, player and reroll yields the same draw"),
			Signature(WS2MerchantDraw::Draw(Db, RunId, 1, 0, 0, Starter, CanBuy, OwnedTier)), FirstSignature);
		bSlotsDiffer |= Signature(WS2MerchantDraw::Draw(Db, RunId, 1, 1, 0, Starter, CanBuy, OwnedTier)) != FirstSignature;
		bRerollDiffers |= Signature(WS2MerchantDraw::Draw(Db, RunId, 1, 0, 1, Starter, CanBuy, OwnedTier)) != FirstSignature;

		const TArray<FWS2ShopOffer> WaveFour = WS2MerchantDraw::Draw(Db, RunId, 4, 0, 0, Starter, CanBuy, OwnedTier);
		const TArray<FWS2ShopOffer> WaveEight = WS2MerchantDraw::Draw(Db, RunId, 8, 0, 0, Starter, CanBuy, OwnedTier);
		const TArray<FWS2ShopOffer> WaveThirteen = WS2MerchantDraw::Draw(Db, RunId, 13, 0, 0, Starter, CanBuy, OwnedTier);
		if (!TestEqual(TEXT("a progression board fills three slots"), WaveFour.Num(), 3)
			|| WaveEight.IsEmpty() || WaveThirteen.IsEmpty()) return false;
		TestTrue(TEXT("a milestone offer can upgrade the starter with its current tier visible"),
			WaveFour[0].Id == Starter->Id && WaveFour[0].Tier == 1 && WaveFour[0].CurrentWeaponTier == 0);
		TestTrue(TEXT("the next milestone opens tier III"), WaveEight[0].Tier == 2);
		TestTrue(TEXT("an upgrade board still permits a different weapon or gear"), WaveFour[1].Kind == TEXT("weapon")
			&& WaveFour[1].Id != Starter->Id && WaveFour[1].CurrentWeaponTier == INDEX_NONE && WaveFour[2].Kind == TEXT("item"));
		const TArray<FWS2ShopOffer> Full = WS2MerchantDraw::Draw(Db, RunId, 4, 0, 0, Starter,
			[Starter](const WS2::FWeaponDef& Weapon, int32 Tier) { return Weapon.Id == Starter->Id && Tier > 0; }, OwnedTier);
		if (!TestEqual(TEXT("a constrained inventory still fills the three slots"), Full.Num(), 3)) return false;
		TestTrue(TEXT("an unavailable alternate weapon leaves two distinct equipment choices"),
			Full[0].Id == Starter->Id && Full[1].Kind == TEXT("item") && Full[2].Kind == TEXT("item") && Full[1].Id != Full[2].Id);
		bLaterHasTierFour |= WaveThirteen[0].Tier == 3;
		bCanChooseOtherClass |= !Offered->Classes.Contains(TEXT("elemental")) && !Offered->Classes.Contains(TEXT("support"));
	}
	TestTrue(TEXT("starts vary across runs"), InitialBoards.Num() > 32);
	TestTrue(TEXT("a different player's slot can change the draw"), bSlotsDiffer);
	TestTrue(TEXT("a personal reroll can change the draw"), bRerollDiffers);
	TestTrue(TEXT("other weapon classes are available"), bCanChooseOtherClass);
	TestTrue(TEXT("all tiers are accessible later"), bLaterHasTierFour);
	return true;
}
#endif
