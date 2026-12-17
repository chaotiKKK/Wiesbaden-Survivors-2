#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2SaveGame.h"
#include "WS2WeaponComponent.h"
#include "WS2WaveDirector.h"
#include "WS2Progression.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2IntermissionIntegrationTest, "WS2.Network.Intermission.IndividualRewardsAndShop",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2IntermissionIntegrationTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("world"), World)) return false;
    AWS2GameMode* Mode = World->SpawnActor<AWS2GameMode>();
    AWS2GameState* Net = World->SpawnActor<AWS2GameState>();
    AWS2PlayerController* Host = World->SpawnActor<AWS2PlayerController>();
    AWS2PlayerController* Guest = World->SpawnActor<AWS2PlayerController>();
    AWS2PlayerPawn* A = World->SpawnActor<AWS2PlayerPawn>(FVector(0, 0, 0), FRotator::ZeroRotator);
    AWS2PlayerPawn* B = World->SpawnActor<AWS2PlayerPawn>(FVector(1000, 0, 0), FRotator::ZeroRotator);
    if (!Mode || !Net || !Host || !Guest || !A || !B || !WS2::FDatabase::Get().EnsureLoaded())
    {
        AddError(TEXT("Could not set up test world or load game data"));
        World->DestroyWorld(false);
        return false;
    }
    Host->Possess(A); Guest->Possess(B);
    Mode->NetState = Net;
    Mode->PlayerPawn = A;
    Mode->PlayerPawns = {A, B};
    Mode->ControllerPawns.Add(Host, A);
    Mode->ControllerPawns.Add(Guest, B);
    const WS2::FItemDef* ScarceItem = WS2::FDatabase::Get().FindItem(TEXT("lupe"));
    if (!TestNotNull(TEXT("scarcity fixture item"), ScarceItem))
    {
        World->DestroyWorld(false); return false;
    }
    for (const bool bGuestFirst : {false, true})
    {
        AWS2GameMode* Economy = World->SpawnActor<AWS2GameMode>();
        AWS2GameState* EconomyNet = World->SpawnActor<AWS2GameState>();
        if (!TestNotNull(TEXT("scarcity fixture mode"), Economy) || !TestNotNull(TEXT("scarcity fixture state"), EconomyNet))
        {
            World->DestroyWorld(false); return false;
        }
        Economy->NetState = EconomyNet;
        Economy->PlayerPawn = A;
        Economy->PlayerPawns = {A, B};
        Economy->ControllerPawns.Add(Host, A);
        Economy->ControllerPawns.Add(Guest, B);
        Economy->bWorldReady = true;
        Economy->Director = NewObject<UWS2WaveDirector>(Economy);
        Economy->AddInstanceComponent(Economy->Director);
        Economy->State.Materials = Economy->StartingMaterials;
        Economy->StartRun();
        Economy->OpenShop(false);

        const auto OpeningOffers = Economy->PersonalShops.FindChecked(A).Offers;
        const auto GuestOffers = Economy->PersonalShops.FindChecked(B).Offers;
        if (TestEqual(TEXT("full personal merchant"), OpeningOffers.Num(), WS2::MerchantOfferCount))
        {
            const int32 Slot = WS2::MerchantOfferCount - 1;
            const FWS2ShopOffer Choice = OpeningOffers[Slot];
            const int32 RerollWave = Economy->State.Wave;
            const int32 BaseCost = FWS2RunState::ShopRerollCost(RerollWave, 0);
            const int32 NextCost = FWS2RunState::ShopRerollCost(RerollWave, 1);
            TestEqual(TEXT("reroll base is 5 + 2 x wave"), BaseCost, 5 + 2 * RerollWave);
            TestTrue(TEXT("the second reroll in the same shop costs 50 % more"),
                NextCost > BaseCost && FMath::IsNearlyEqual(static_cast<float>(NextCost), BaseCost * 1.5f, 0.51f));
            TestTrue(TEXT("the third reroll costs 50 % more than the second"),
                FMath::IsNearlyEqual(static_cast<float>(FWS2RunState::ShopRerollCost(RerollWave, 2)), NextCost * 1.5f, 0.51f));
            TestEqual(TEXT("reroll cost is capped at 500"), FWS2RunState::ShopRerollCost(20, 20), 500);
            Economy->MutableMaterialBalance(A) = 1000;
            Economy->SyncMaterialView();
            TestTrue(TEXT("host can reserve its own last card"), Economy->ToggleShopReservation(Slot, A, Choice.Revision));
            TestFalse(TEXT("stale reservation RPC cannot change the card"), Economy->ToggleShopReservation(Slot, A, Choice.Revision));
            Economy->UpdateNetState();
            FWS2RunState ShopHud;
            EconomyNet->BuildHudState(0, ShopHud);
            TestEqual(TEXT("the shop shows the reroll price before the click"), ShopHud.GetShopRerollCost(), BaseCost);
            const int32 WalletBeforeReroll = Economy->GetMaterialBalance(A);
            Economy->RerollShop(Economy->PersonalShops.FindChecked(A).Revision, A);
            const FWS2ShopOffer AfterReroll = Economy->PersonalShops.FindChecked(A).Offers[Slot];
            TestEqual(TEXT("the first reroll deducts exactly the shown price"),
                Economy->GetMaterialBalance(A), WalletBeforeReroll - BaseCost);
            TestEqual(TEXT("the reroll count is stored for this shop"),
                Economy->PersonalShops.FindChecked(A).ShopRerolls, 1);
            TestTrue(TEXT("reservation keeps the offer and its price in the same slot"),
                AfterReroll.bReserved && AfterReroll.Id == Choice.Id && AfterReroll.Cost == Choice.Cost);
            Economy->UpdateNetState();
            EconomyNet->BuildHudState(0, ShopHud);
            TestEqual(TEXT("the shop shows the increased price before the next click"),
                ShopHud.GetShopRerollCost(), NextCost);
            TestTrue(TEXT("host reservation and reroll preserve the guest's board"),
                Economy->PersonalShops.FindChecked(B).Offers == GuestOffers);
            Economy->OpenShop(true);
            Economy->OpenShop(false);
            const auto& FreshShop = Economy->PersonalShops.FindChecked(A);
            const FWS2ShopOffer InNextMerchant = FreshShop.Offers[Slot];
            TestTrue(TEXT("reservation survives a level reward and a fresh merchant phase"),
                InNextMerchant.bReserved && InNextMerchant.Id == Choice.Id && InNextMerchant.Cost == Choice.Cost);
            TestEqual(TEXT("a fresh shop resets the reroll count"), FreshShop.ShopRerolls, 0);
            Economy->UpdateNetState();
            EconomyNet->BuildHudState(0, ShopHud);
            TestEqual(TEXT("the fresh shop shows the base price again"), ShopHud.GetShopRerollCost(), BaseCost);
            const int32 WalletFreshShop = Economy->GetMaterialBalance(A);
            Economy->RerollShop(FreshShop.Revision, A);
            TestEqual(TEXT("a fresh-shop reroll charges the base price again"),
                Economy->GetMaterialBalance(A), WalletFreshShop - BaseCost);
            const FWS2ShopOffer FreshAfterReroll = Economy->PersonalShops.FindChecked(A).Offers[Slot];
            TestTrue(TEXT("the reservation also survives a reroll in the fresh shop"),
                FreshAfterReroll.bReserved && FreshAfterReroll.Id == Choice.Id && FreshAfterReroll.Cost == Choice.Cost);
            TestTrue(TEXT("host can release its reservation"),
                Economy->ToggleShopReservation(Slot, A, FreshAfterReroll.Revision));
            TestFalse(TEXT("released card is unlocked"), Economy->PersonalShops.FindChecked(A).Offers[Slot].bReserved);

            bool bAllReserved = true;
            for (int32 Index = 0; Index < WS2::MerchantOfferCount; ++Index)
            {
                auto& Shop = Economy->PersonalShops.FindChecked(A);
                if (!Shop.Offers.IsValidIndex(Index)) { bAllReserved = false; break; }
                if (!Shop.Offers[Index].bReserved)
                {
                    bAllReserved &= Economy->ToggleShopReservation(Index, A, Shop.Revision);
                }
            }
            TestTrue(TEXT("all four cards can be reserved"), bAllReserved &&
                Economy->PersonalShops.FindChecked(A).Offers.ContainsByPredicate([](const FWS2ShopOffer& Offer) { return !Offer.bReserved; }) == false);
            const int32 WalletBeforeBlocked = Economy->GetMaterialBalance(A);
            const int32 RevisionBeforeBlocked = Economy->PersonalShops.FindChecked(A).Revision;
            const int32 RerollsBeforeBlocked = Economy->PersonalShops.FindChecked(A).ShopRerolls;
            const auto OffersBeforeBlocked = Economy->PersonalShops.FindChecked(A).Offers;
            Economy->RerollShop(RevisionBeforeBlocked, A);
            TestEqual(TEXT("a full reservation board blocks the reroll without charge"),
                Economy->GetMaterialBalance(A), WalletBeforeBlocked);
            TestEqual(TEXT("a blocked reroll does not raise the reroll count"),
                Economy->PersonalShops.FindChecked(A).ShopRerolls, RerollsBeforeBlocked);
            TestEqual(TEXT("a blocked reroll keeps the board revision"),
                Economy->PersonalShops.FindChecked(A).Revision, RevisionBeforeBlocked);
            TestTrue(TEXT("a blocked reroll keeps every reserved card"),
                Economy->PersonalShops.FindChecked(A).Offers == OffersBeforeBlocked);
            Economy->MutableMaterialBalance(A) = Economy->StartingMaterials;
            Economy->SyncMaterialView();
        }

        FWS2ShopOffer Card;
        Card.Kind = TEXT("item");
        Card.Id = ScarceItem->Id;
        Card.Label = ScarceItem->Name;
        Card.Cost = ScarceItem->Price;
        const int32 StartingBalance = Economy->StartingMaterials;
        TestTrue(TEXT("one wallet can cover one offer but cannot cover both purchases"),
            Card.Cost <= StartingBalance && Card.Cost * 2 > StartingBalance);
        auto& ShopA = Economy->PersonalShops.FindChecked(A);
        auto& ShopB = Economy->PersonalShops.FindChecked(B);
        Economy->SetPersonalOffers(ShopA, {Card});
        Economy->SetPersonalOffers(ShopB, {Card});
        AWS2PlayerPawn* First = bGuestFirst ? B : A;
        AWS2PlayerPawn* Second = bGuestFirst ? A : B;
        const int32 FirstSlot = bGuestFirst ? 1 : 0;
        const int32 SecondSlot = bGuestFirst ? 0 : 1;
        const int32 FirstRevision = bGuestFirst ? ShopB.Revision : ShopA.Revision;
        const int32 SecondRevision = bGuestFirst ? ShopA.Revision : ShopB.Revision;
        Economy->UpdateNetState();
        FWS2RunState FirstHud, SecondHud;
        EconomyNet->BuildHudState(FirstSlot, FirstHud);
        EconomyNet->BuildHudState(SecondSlot, SecondHud);
        FWS2RunState UnassignedHud;
        EconomyNet->BuildHudState(INDEX_NONE, UnassignedHud);
        TestTrue(TEXT("no temporary host budget or offers before slot assignment"),
            UnassignedHud.Materials == 0 && UnassignedHud.ShopOffers.IsEmpty());
        TestTrue(TEXT("both HUDs identify personal material"), FirstHud.bPersonalMaterials && SecondHud.bPersonalMaterials);
        TestEqual(TEXT("first player gets the full personal starting balance"), FirstHud.Materials, StartingBalance);
        TestEqual(TEXT("second player gets the full personal starting balance"), SecondHud.Materials, StartingBalance);
        TestTrue(TEXT("first player can buy their own offer"), Economy->PickShop(0, First, FirstRevision));
        TestFalse(TEXT("stale repeat does not charge the first player again"), Economy->PickShop(0, First, FirstRevision));
        Economy->UpdateNetState();
        EconomyNet->BuildHudState(FirstSlot, FirstHud);
        EconomyNet->BuildHudState(SecondSlot, SecondHud);
        TestEqual(TEXT("first purchase debits only its owner"), FirstHud.Materials, StartingBalance - Card.Cost);
        TestEqual(TEXT("other player's purchasing power is independent"), SecondHud.Materials, StartingBalance);
        TestTrue(TEXT("both can buy under scarcity regardless of ordering"), Economy->PickShop(0, Second, SecondRevision));
    }
    Mode->bRunStarted = true;
    Mode->PerfRequest = 1; // Never create a real solo checkpoint from this test.
    Mode->State.bPersonalMaterials = true;
    Mode->AddMaterials(1000);
    // Mirror StartRun's initial production progression state, then replay
    // AddKill's exact XP loop with the production NextLevelXp curve.
    Mode->State.Level = 1;
    Mode->State.Xp = 0;
    Mode->State.XpNext = WS2::Progression::NextLevelXp(Mode->State.Level);
    const int32 XpAward = 200;
    int32 ExpectedEarnedLevels = 0;
    int32 SimLevel = Mode->State.Level;
    int32 SimXp = Mode->State.Xp + XpAward;
    int32 SimXpNext = Mode->State.XpNext;
    while (SimXp >= SimXpNext)
    {
        SimXp -= SimXpNext;
        ++SimLevel;
        SimXpNext = WS2::Progression::NextLevelXp(SimLevel);
        ++ExpectedEarnedLevels;
    }
    TestEqual(TEXT("level thresholds follow the production curve"),
        SimXpNext, WS2::Progression::NextLevelXp(SimLevel));
    TestTrue(TEXT("200 XP crosses more than the old two thresholds"), ExpectedEarnedLevels == 4);
    Mode->AddKill(XpAward);
    TestEqual(TEXT("all earned levels remain pending"), Mode->PendingLevelUps, ExpectedEarnedLevels);
    TestEqual(TEXT("AddKill lands on the simulated level"), Mode->State.Level, SimLevel);
    TestEqual(TEXT("AddKill lands on the simulated remainder XP"), Mode->State.Xp, SimXp);
    TestEqual(TEXT("AddKill lands on the simulated next threshold"), Mode->State.XpNext, SimXpNext);
    TestTrue(TEXT("guest can earn personal harvest"), B->ApplyStat(TEXT("harvest"), 3.f));
    const int32 HostBeforeHarvest = Mode->GetMaterialBalance(A);
    const int32 GuestBeforeHarvest = Mode->GetMaterialBalance(B);
    Mode->CompleteWaveClear();
    TestTrue(TEXT("reward phase opens"), Mode->bShopOpen && Mode->bLevelUpShop);
    Mode->CompleteWaveClear();
    TestEqual(TEXT("wave clear pays harvest once to its owner"), Mode->GetMaterialBalance(B), GuestBeforeHarvest + 3);
    TestEqual(TEXT("harvest never credits the peer"), Mode->GetMaterialBalance(A), HostBeforeHarvest);
    for (int32 Round = 0; Round < ExpectedEarnedLevels; ++Round)
    {
        auto* ShopA = Mode->PersonalShops.Find(A);
        auto* ShopB = Mode->PersonalShops.Find(B);
        if (!TestNotNull(TEXT("host offers"), ShopA) || !TestNotNull(TEXT("guest offers"), ShopB)
            || !TestTrue(TEXT("reward offers exist"), !ShopA->Offers.IsEmpty() && !ShopB->Offers.IsEmpty()))
        {
            World->DestroyWorld(false); return false;
        }
        const int32 RevA = ShopA->Revision, RevB = ShopB->Revision;
        const FWS2ShopOffer OfferA = ShopA->Offers[0], OfferB = ShopB->Offers[0];
        TestTrue(TEXT("only free character stats in level-up"), OfferA.Kind == TEXT("stat") && OfferA.Cost == 0 && OfferB.Kind == TEXT("stat") && OfferB.Cost == 0);
        const float BeforeA = A->GetStatValue(OfferA.Id), BeforeB = B->GetStatValue(OfferB.Id);
        TestFalse(TEXT("stale reward RPC rejected"), Mode->PickShop(0, A, RevA - 1));
        TestTrue(TEXT("host chooses"), Mode->PickShop(0, A, RevA));
        TestEqual(TEXT("host stat changed once"), A->GetStatValue(OfferA.Id), BeforeA + OfferA.Amount);
        TestFalse(TEXT("duplicate host choice rejected"), Mode->PickShop(0, A, RevA));
        Mode->UpdateNetState();
        FWS2RunState HostRewardHud, GuestRewardHud;
        Net->BuildHudState(0, HostRewardHud);
        Net->BuildHudState(1, GuestRewardHud);
        TestTrue(TEXT("host sees waiting state after choosing a reward"), HostRewardHud.bWaitingForShopPeers);
        TestFalse(TEXT("guest can still choose without a waiting state"), GuestRewardHud.bWaitingForShopPeers);
        TestTrue(TEXT("guest can still choose"), Mode->bLevelUpShop && Mode->PickShop(0, B, RevB));
        TestEqual(TEXT("guest stat changed once"), B->GetStatValue(OfferB.Id), BeforeB + OfferB.Amount);
        TestFalse(TEXT("old guest choice rejected after transition"), Mode->PickShop(0, B, RevB));
    }
    TestTrue(TEXT("merchant follows all rewards"), Mode->bShopOpen && !Mode->bLevelUpShop);
    auto* ShopA = Mode->PersonalShops.Find(A);
    auto* ShopB = Mode->PersonalShops.Find(B);
    if (!TestNotNull(TEXT("host merchant"), ShopA) || !TestNotNull(TEXT("guest merchant"), ShopB)
        || !TestTrue(TEXT("merchant offers items"), ShopA->Offers.Num() >= 2 && ShopA->Offers[1].Kind == TEXT("item")))
    {
        World->DestroyWorld(false); return false;
    }
    Mode->UpdateNetState();
    FWS2RunState BonusHud;
    Net->BuildHudState(0, BonusHud);
    TestEqual(TEXT("shop shows the owning player's current class progress"), BonusHud.ShopHint, A->GetWeaponSynergyHint());
    const int32 HostBeforeReroll = ShopA->Revision;
    const int32 GuestBeforeReroll = ShopB->Revision;
    const int32 RerollWave = Mode->State.Wave;
    const int32 FirstRerollCost = FWS2RunState::ShopRerollCost(RerollWave, 0);
    const int32 SecondRerollCost = FWS2RunState::ShopRerollCost(RerollWave, 1);
    TestTrue(TEXT("the second reroll in the same shop costs 50 % more"),
        SecondRerollCost > FirstRerollCost
        && FMath::IsNearlyEqual(static_cast<float>(SecondRerollCost), FirstRerollCost * 1.5f, 0.51f));
    Mode->MutableMaterialBalance(B) = 1000;
    Mode->SyncMaterialView();
    Mode->UpdateNetState();
    FWS2RunState PriceHud;
    Net->BuildHudState(1, PriceHud);
    TestEqual(TEXT("guest sees the first reroll price before the click"), PriceHud.GetShopRerollCost(), FirstRerollCost);
    const int32 WalletBeforeReroll = Mode->GetMaterialBalance(B);
    const int32 HostWalletBeforeReroll = Mode->GetMaterialBalance(A);
    Mode->RerollShop(GuestBeforeReroll, B);
    Mode->RerollShop(GuestBeforeReroll, B);
    TestEqual(TEXT("reroll charges the published cost once"), Mode->GetMaterialBalance(B), WalletBeforeReroll - FirstRerollCost);
    TestEqual(TEXT("guest reroll cannot charge the host"), Mode->GetMaterialBalance(A), HostWalletBeforeReroll);
    TestEqual(TEXT("guest reroll preserves host revision"), ShopA->Revision, HostBeforeReroll);
    TestEqual(TEXT("host has not used a personal reroll"), ShopA->MerchantRerolls, 0);
    TestEqual(TEXT("guest used one personal reroll"), ShopB->MerchantRerolls, 1);
    TestEqual(TEXT("guest shop counts its reroll"), ShopB->ShopRerolls, 1);
    TestTrue(TEXT("guest receives a new merchant revision"), ShopB->Revision > GuestBeforeReroll);
    Mode->UpdateNetState();
    Net->BuildHudState(1, PriceHud);
    TestEqual(TEXT("guest sees the raised price before the next click"), PriceHud.GetShopRerollCost(), SecondRerollCost);
    const int32 WalletAfterFirstReroll = Mode->GetMaterialBalance(B);
    const int32 GuestSecondRevision = ShopB->Revision;
    Mode->RerollShop(GuestSecondRevision, B);
    TestEqual(TEXT("the second reroll deducts the raised price"),
        Mode->GetMaterialBalance(B), WalletAfterFirstReroll - SecondRerollCost);
    TestEqual(TEXT("the second reroll is counted in the same shop"), ShopB->ShopRerolls, 2);
    TestEqual(TEXT("guest used two personal rerolls"), ShopB->MerchantRerolls, 2);
    TestTrue(TEXT("the second reroll advances the merchant revision"), ShopB->Revision > GuestSecondRevision);

    UWS2WeaponComponent* Primary = A->GetWeapon();
    if (!TestNotNull(TEXT("host primary slot"), Primary)) { World->DestroyWorld(false); return false; }
    A->ApplyHeroStats(TEXT("sylvia"));
    for (const TCHAR* Id : {TEXT("pistol"), TEXT("smg"), TEXT("shotgun"), TEXT("knife"), TEXT("spear")})
    {
        TestNotNull(TEXT("weapon fits into the remaining slots"), A->AddOrUpgradeWeapon(Id, 0));
    }
    TestFalse(TEXT("all six host slots are occupied"), A->HasFreeWeaponSlot());

    // The card was prepared before the last slot filled. Validate both the HUD copy
    // and a request using the still-current server offer.
    FWS2ShopOffer& FullSlotOffer = ShopA->Offers[0];
    FullSlotOffer.Id = TEXT("hammer");
    FullSlotOffer.Tier = 0;
    Mode->UpdateNetState();
    FWS2RunState HostHud;
    Net->BuildHudState(0, HostHud);
    TestTrue(TEXT("full loadout is explained in the shop"), HostHud.ShopHint.Contains(TEXT("Waffenplätze belegt")));
    TestTrue(TEXT("outdated new-weapon card is disabled without an already-owned label"),
        HostHud.ShopOffers.IsValidIndex(0) && !HostHud.ShopOffers[0].bAvailable && !HostHud.ShopOffers[0].bAlreadyEquipped);
    const int32 WalletBeforeDeniedWeapon = Mode->State.Materials;
    TestFalse(TEXT("full host loadout rejects new weapon purchase"), Mode->PickShop(0, A, ShopA->Revision));
    TestEqual(TEXT("rejected weapon purchase leaves the owner's balance alone"), Mode->State.Materials, WalletBeforeDeniedWeapon);
    TestEqual(TEXT("rejected purchase preserves primary darts"), Primary->GetWeaponId(), FString(TEXT("dart")));

    Mode->State.Wave = 4;
    const int32 GuestRevisionBeforeUpgrade = ShopB->Revision;
    Mode->RefillMerchant(A, *ShopA);
    const int32 UpgradeIndex = ShopA->Offers.IndexOfByPredicate([](const FWS2ShopOffer& Offer)
    {
        return Offer.Id == TEXT("dart") && Offer.Tier == 1;
    });
    const int32 HostItemIndex = ShopA->Offers.IndexOfByPredicate([](const FWS2ShopOffer& Offer) { return Offer.Kind == TEXT("item"); });
    if (!TestTrue(TEXT("merchant draw offers darts and gear with a full loadout"),
        UpgradeIndex != INDEX_NONE && HostItemIndex != INDEX_NONE))
    {
        World->DestroyWorld(false); return false;
    }
    const int32 UpgradeCost = ShopA->Offers[UpgradeIndex].Cost;
    Mode->UpdateNetState();
    Net->BuildHudState(0, HostHud);
    TestTrue(TEXT("full loadout shows an eligible upgrade with the buyer's current tier"),
        HostHud.ShopOffers.IsValidIndex(UpgradeIndex) && HostHud.ShopOffers[UpgradeIndex].bAvailable
        && HostHud.ShopOffers[UpgradeIndex].CurrentWeaponTier == 0);
    TestTrue(TEXT("host buys an in-place dart upgrade"), Mode->PickShop(UpgradeIndex, A, ShopA->Revision));
    TestTrue(TEXT("upgraded darts stay in the original primary slot"), A->GetWeapon() == Primary
        && Primary->GetWeaponId() == TEXT("dart") && Primary->GetTier() == 1);
    TestEqual(TEXT("weapon upgrade charges its price once"), Mode->State.Materials, WalletBeforeDeniedWeapon - UpgradeCost);
    TestEqual(TEXT("a host's weapon upgrade keeps the guest's revision"), ShopB->Revision, GuestRevisionBeforeUpgrade);

    Mode->UpdateNetState();
    Net->BuildHudState(0, HostHud);
    if (!TestTrue(TEXT("the host sees all six weapon slots"), HostHud.ShopWeaponSlots.Num() == 6))
    {
        World->DestroyWorld(false); return false;
    }
    TestEqual(TEXT("primary slot cannot be recycled"), HostHud.ShopWeaponSlots[0].Refund, 0);
    const int32 Refund = HostHud.ShopWeaponSlots[1].Refund;
    const int32 RecycleRevision = ShopA->Revision;
    const int32 WalletBeforeRecycle = Mode->State.Materials;
    const int32 GuestBalanceBeforeRecycle = Mode->GetMaterialBalance(B);
    const FString GuestWeapon = B->GetWeapon()->GetWeaponId();
    const auto GuestOffersBeforeRecycle = ShopB->Offers;
    TestTrue(TEXT("recyclable secondary has a material value"), Refund > 0);
    TestFalse(TEXT("primary recycle refused"), Mode->RecycleShopWeapon(0, A, RecycleRevision));
    TestFalse(TEXT("peer cannot use host revision"), Mode->RecycleShopWeapon(1, B, RecycleRevision));
    TestTrue(TEXT("host recycles a secondary"), Mode->RecycleShopWeapon(1, A, RecycleRevision));
    TestEqual(TEXT("recycle credits displayed refund exactly once"), Mode->State.Materials, WalletBeforeRecycle + Refund);
    TestEqual(TEXT("the peer receives none of the refund"), Mode->GetMaterialBalance(B), GuestBalanceBeforeRecycle);
    TestTrue(TEXT("secondary slot is available and primary stays"), A->HasFreeWeaponSlot() && Primary->GetWeaponId() == TEXT("dart"));
    TestFalse(TEXT("stale recycle refused"), Mode->RecycleShopWeapon(1, A, RecycleRevision));
    TestFalse(TEXT("empty secondary refused"), Mode->RecycleShopWeapon(1, A, ShopA->Revision));
    TestEqual(TEXT("failed recycle does not credit materials"), Mode->State.Materials, WalletBeforeRecycle + Refund);
    TestTrue(TEXT("recycle preserves peer inventory, offers and revision"), B->GetWeapon()->GetWeaponId() == GuestWeapon
        && ShopB->Offers == GuestOffersBeforeRecycle && ShopB->Revision == GuestRevisionBeforeUpgrade);
    FWS2SoloPawnCheckpoint RecycledInventory;
    A->CaptureSoloCheckpoint(RecycledInventory);
    TestTrue(TEXT("checkpoint captures the free secondary and upgraded primary"), RecycledInventory.Weapons.Num() == 6
        && RecycledInventory.Weapons[0].Id == TEXT("dart") && RecycledInventory.Weapons[0].Tier == 1
        && RecycledInventory.Weapons[1].Id.IsEmpty());
    Mode->State.Wave = 1;

    const int32 RevA = ShopA->Revision, RevB = ShopB->Revision;
    const int32 WalletBefore = Mode->State.Materials, Cost = ShopA->Offers[HostItemIndex].Cost;
    TestTrue(TEXT("host buys an item"), Mode->PickShop(HostItemIndex, A, RevA));
    TestEqual(TEXT("owner balance charged once"), Mode->State.Materials, WalletBefore - Cost);
    TestFalse(TEXT("duplicate purchase rejected"), Mode->PickShop(HostItemIndex, A, RevA));
    TestEqual(TEXT("duplicate does not charge"), Mode->State.Materials, WalletBefore - Cost);
    TestTrue(TEXT("guest's own offer still available"), Mode->PickShop(1, B, RevB));
    AWS2PlayerPawn* Late = World->SpawnActor<AWS2PlayerPawn>(FVector(2000, 0, 0), FRotator::ZeroRotator);
    if (!TestNotNull(TEXT("late joining pawn"), Late)) { World->DestroyWorld(false); return false; }
    Mode->PlayerPawns.Add(Late);
    Mode->AddMerchantParticipant(Late);
    auto* LateShop = Mode->PersonalShops.Find(Late);
    if (!TestNotNull(TEXT("late joiner gets a personal merchant session"), LateShop)
        || !TestTrue(TEXT("late joiner has an item offer"), LateShop->Offers.Num() >= 2 && LateShop->Offers[1].Kind == TEXT("item")))
    {
        World->DestroyWorld(false); return false;
    }
    const int32 LateInitialRevision = LateShop->Revision;
    TestTrue(TEXT("late merchant revision is unique"), LateInitialRevision != RevA && LateInitialRevision != RevB);
    const int32 HostRevisionBeforeLateBuy = Mode->PersonalShops.FindChecked(A).Revision;
    const int32 GuestRevisionBeforeLateBuy = Mode->PersonalShops.FindChecked(B).Revision;
    const int32 LateCost = LateShop->Offers[1].Cost;
    TestEqual(TEXT("a late entrant has no starting material"), Mode->GetMaterialBalance(Late), 0);
    TestFalse(TEXT("a late entrant cannot spend another participant's material"), Mode->PickShop(1, Late, LateInitialRevision));
    B->bDown = true;
    const int32 DownedBalance = Mode->GetMaterialBalance(B);
    const int32 WalletBeforeLoot = Mode->GetMaterialBalance(A);
    Mode->CollectMaterials(A, LateCost);
    B->bDown = false;
    TestEqual(TEXT("a team pickup credits the downed member once"), Mode->GetMaterialBalance(B), DownedBalance + LateCost);
    TestEqual(TEXT("a team pickup credits its collector once"), Mode->GetMaterialBalance(A), WalletBeforeLoot + LateCost);
    TestEqual(TEXT("a team pickup credits the late entrant once"), Mode->GetMaterialBalance(Late), LateCost);
    const int32 WalletBeforeLateBuy = Mode->GetMaterialBalance(A);
    TestTrue(TEXT("late joiner buys an item"), Mode->PickShop(1, Late, LateInitialRevision));
    TestEqual(TEXT("late purchase consumes only the late entrant's material"), Mode->GetMaterialBalance(Late), 0);
    TestEqual(TEXT("late purchase preserves the host's balance"), Mode->GetMaterialBalance(A), WalletBeforeLateBuy);
    LateShop = Mode->PersonalShops.Find(Late);
    if (!TestNotNull(TEXT("late shop persists after purchase"), LateShop)) { World->DestroyWorld(false); return false; }
    const int32 LateRevision = LateShop->Revision;
    TestTrue(TEXT("late purchase changes only its own revision"), LateRevision != LateInitialRevision
        && Mode->PersonalShops.FindChecked(A).Revision == HostRevisionBeforeLateBuy
        && Mode->PersonalShops.FindChecked(B).Revision == GuestRevisionBeforeLateBuy);
    TestFalse(TEXT("purchased late offer is consumed"), LateShop->Offers[1].bAvailable);
    for (const FWS2ShopOffer& Offer : LateShop->Offers)
        TestEqual(TEXT("late offers carry the new revision"), Offer.Revision, LateRevision);
    TestFalse(TEXT("late duplicate with old revision rejected"), Mode->PickShop(1, Late, LateInitialRevision));
    TestFalse(TEXT("late duplicate with current revision rejected"), Mode->PickShop(1, Late, LateRevision));
    TestEqual(TEXT("late duplicates do not charge anyone"), Mode->GetMaterialBalance(A), WalletBeforeLateBuy);
    Mode->UpdateNetState();
    FWS2RunState GuestHud;
    Net->BuildHudState(1, GuestHud);
    TestTrue(TEXT("guest sees an individual ready button"), GuestHud.bCanSkipShop);
    const int32 LatestHostRevision = Mode->PersonalShops.FindChecked(A).Revision;
    Mode->SkipShop(LatestHostRevision, A);
    TestTrue(TEXT("host ready cannot close guest's shop"), Mode->bShopOpen);
    Mode->Logout(Guest);
    Mode->PruneIntermissionPlayers();
    TestTrue(TEXT("new participant can finish independently after guest leaves"), Mode->bShopOpen);
    AWS2PlayerPawn* Rejoined = World->SpawnActor<AWS2PlayerPawn>(FVector(1000, 0, 0), FRotator::ZeroRotator);
    if (!TestNotNull(TEXT("rejoined pawn"), Rejoined)) { World->DestroyWorld(false); return false; }
    Mode->PlayerPawns.Add(Rejoined);
    Mode->AddMerchantParticipant(Rejoined);
    TestEqual(TEXT("rejoining does not mint another starting balance"), Mode->GetMaterialBalance(Rejoined), 0);
    Mode->CollectMaterials(Late, 11);
    TestEqual(TEXT("a rejoined pawn receives new team loot once"), Mode->GetMaterialBalance(Rejoined), 11);
    Mode->SkipShop(Mode->PersonalShops.FindChecked(Rejoined).Revision, Rejoined);
    Mode->SkipShop(LateRevision, Late);
    TestFalse(TEXT("guest leaving cannot block the next wave"), Mode->bShopOpen);
    TestTrue(TEXT("next wave countdown started"), Mode->NextWaveStartsAt > 0.0);
    World->DestroyWorld(false);
    return true;
}
#endif
