#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponComponent.h"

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
    Mode->bRunStarted = true;
    Mode->PerfRequest = 1; // Never create a real solo checkpoint from this test.
    Mode->State.Materials = 1000;
    Mode->AddKill(20); // exactly two levels: thresholds 6 and 14
    TestEqual(TEXT("both earned levels remain pending"), Mode->PendingLevelUps, 2);
    Mode->CompleteWaveClear();
    TestTrue(TEXT("reward phase opens"), Mode->bShopOpen && Mode->bLevelUpShop);
    for (int32 Round = 0; Round < 2; ++Round)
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
    const int32 HostBeforeReroll = ShopA->Revision;
    const int32 GuestBeforeReroll = ShopB->Revision;
    const int32 WalletBeforeReroll = Mode->State.Materials;
    Mode->RerollShop(GuestBeforeReroll, B);
    TestEqual(TEXT("reroll charges the published cost once"), Mode->State.Materials, WalletBeforeReroll - Mode->State.GetShopRerollCost());
    TestEqual(TEXT("guest reroll preserves host revision"), ShopA->Revision, HostBeforeReroll);
    TestEqual(TEXT("host has not used a personal reroll"), ShopA->MerchantRerolls, 0);
    TestEqual(TEXT("guest used one personal reroll"), ShopB->MerchantRerolls, 1);
    TestTrue(TEXT("guest receives a new merchant revision"), ShopB->Revision > GuestBeforeReroll);

    UWS2WeaponComponent* Primary = A->GetWeapon();
    if (!TestNotNull(TEXT("host primary slot"), Primary)) { World->DestroyWorld(false); return false; }
    Primary->SetWeapon(TEXT("dart"), 0);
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
    TestEqual(TEXT("rejected weapon purchase leaves shared wallet alone"), Mode->State.Materials, WalletBeforeDeniedWeapon);
    TestEqual(TEXT("rejected purchase preserves primary darts"), Primary->GetWeaponId(), FString(TEXT("dart")));

    FullSlotOffer.Id = TEXT("dart");
    FullSlotOffer.Tier = 1;
    const int32 UpgradeCost = FullSlotOffer.Cost;
    Mode->UpdateNetState();
    Net->BuildHudState(0, HostHud);
    TestTrue(TEXT("full loadout keeps the existing-weapon upgrade available"),
        HostHud.ShopOffers.IsValidIndex(0) && HostHud.ShopOffers[0].bAvailable);
    TestTrue(TEXT("host buys an in-place dart upgrade"), Mode->PickShop(0, A, ShopA->Revision));
    TestTrue(TEXT("upgraded darts stay in the original primary slot"), A->GetWeapon() == Primary
        && Primary->GetWeaponId() == TEXT("dart") && Primary->GetTier() == 1);
    TestEqual(TEXT("weapon upgrade charges its price once"), Mode->State.Materials, WalletBeforeDeniedWeapon - UpgradeCost);

    const int32 RevA = ShopA->Revision, RevB = ShopB->Revision;
    const int32 WalletBefore = Mode->State.Materials, Cost = ShopA->Offers[1].Cost;
    TestTrue(TEXT("host buys an item"), Mode->PickShop(1, A, RevA));
    TestEqual(TEXT("shared wallet charged once"), Mode->State.Materials, WalletBefore - Cost);
    TestFalse(TEXT("duplicate purchase rejected"), Mode->PickShop(1, A, RevA));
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
    const int32 WalletBeforeLateBuy = Mode->State.Materials;
    const int32 LateCost = LateShop->Offers[1].Cost;
    TestTrue(TEXT("late joiner buys an item"), Mode->PickShop(1, Late, LateInitialRevision));
    TestEqual(TEXT("late purchase charges shared wallet"), Mode->State.Materials, WalletBeforeLateBuy - LateCost);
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
    TestEqual(TEXT("late duplicates do not charge wallet"), Mode->State.Materials, WalletBeforeLateBuy - LateCost);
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
    Mode->SkipShop(LateRevision, Late);
    TestFalse(TEXT("guest leaving cannot block the next wave"), Mode->bShopOpen);
    TestTrue(TEXT("next wave countdown started"), Mode->NextWaveStartsAt > 0.0);
    World->DestroyWorld(false);
    return true;
}
#endif
