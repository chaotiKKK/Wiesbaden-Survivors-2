#include "WS2ShopIndependentNetProof.h"

#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2PlayerState.h"

namespace
{
	struct FProofState
	{
		bool bInjected = false;
		bool bFailed = false;
		bool bFinished = false;
		bool bSawMerchant = false;
		bool bBought = false;
		bool bReady = false;
		bool bWaitingLogged = false;
		bool bSlapSent = false;
		int32 LevelRounds = 0;
		int32 LastLevelRevision = INDEX_NONE;
		int32 MerchantRevision = INDEX_NONE;
		int32 MerchantBefore = 0;
		int32 PeerMerchantBefore = 0;
		int32 MerchantCost = 0;
		double GuestWaitStarted = 0.0;
	};
	FProofState Proof;

	void Marker(const TCHAR* Message)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("SHOPINDPROOF %s"), Message));
	}
	void Fail(const TCHAR* Reason)
	{
		Proof.bFailed = true;
		WS2PackageTrace::Write(FString::Printf(TEXT("SHOPINDPROOF FAIL %s"), Reason));
	}
	const FWS2CoopPlayer* FindSlot(const AWS2GameState& State, int32 Slot)
	{
		return State.Players.FindByPredicate([Slot](const FWS2CoopPlayer& Row) { return Row.Slot == Slot; });
	}
}

bool WS2ShopIndependentNetProof::IsRequested()
{
	static const bool bRequested = []
	{
		int32 Value = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2shopindependentproof="), Value) && Value > 0;
	}();
	return bRequested;
}

void WS2ShopIndependentNetProof::Tick(AWS2PlayerController& Controller, const AWS2GameState* State)
{
	if (!IsRequested() || Proof.bFailed || Proof.bFinished || !Controller.IsLocalController() ||
		!State || !State->bRunStarted || State->NumPlayers() != 2) return;
	const bool bHost = Controller.HasAuthority() && Controller.GetNetMode() == NM_ListenServer;
	const bool bGuest = Controller.GetNetMode() == NM_Client;
	if (!bHost && !bGuest) return;
	const AWS2PlayerState* PS = Controller.GetPlayerState<AWS2PlayerState>();
	if (!PS || PS->Slot != (bHost ? 0 : 1)) return;
	AWS2GameMode* Mode = bHost ? Controller.GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
	if (bHost && !Proof.bInjected)
	{
		if (!Mode || Mode->GetPlayerPawns().Num() != 2) return;
		// Keep both proof pawns alive through wave 1: a downed guest is skipped by
		// TryShopSlap and made the shop/slap proof depend on wave damage rolls.
		for (AWS2PlayerPawn* Pawn : Mode->GetPlayerPawns())
		{
			if (IsValid(Pawn)) Pawn->bInvulnerable = true;
		}
		// Two distinct level-up decisions: the early curve costs 20 XP for level 2
		// and 30 XP for level 3, so grant the current threshold twice instead of
		// the stale fixed 20 XP.
		Mode->AddKill(Mode->GetState().XpNext);
		Mode->AddKill(Mode->GetState().XpNext);
		Proof.bInjected = true;
		Marker(TEXT("HOST_TWO_LEVELS_QUEUED"));
		return;
	}
	const FWS2CoopPlayer* Host = FindSlot(*State, 0);
	const FWS2CoopPlayer* Own = FindSlot(*State, PS->Slot);
	const FWS2CoopPlayer* Guest = FindSlot(*State, 1);
	if (!Host || !Own || !Guest) return;
	const FWS2CoopPlayer* Peer = bHost ? Guest : Host;
	FWS2RunState Hud;
	State->BuildHudState(PS->Slot, Hud);

	if (State->bShopOpen && State->bLevelUp)
	{
		if (!Own->bShopDone && !Hud.ShopOffers.IsEmpty() && Hud.ShopRevision != Proof.LastLevelRevision)
		{
			for (const FWS2ShopOffer& Offer : Hud.ShopOffers)
			{
				if (Offer.Kind != TEXT("stat") || Offer.Cost != 0 || !Offer.bAvailable)
				{
					Fail(TEXT("invalid_level_offer")); return;
				}
			}
			if (bGuest && !Host->bShopDone) return;
			if (bGuest)
			{
				if (Proof.GuestWaitStarted <= 0.0) { Proof.GuestWaitStarted = FPlatformTime::Seconds(); return; }
				if (FPlatformTime::Seconds() - Proof.GuestWaitStarted < 1.0) return;
			}
			Proof.GuestWaitStarted = 0.0;
			Proof.LastLevelRevision = Hud.ShopRevision;
			++Proof.LevelRounds;
			Controller.PickShop(0);
			Marker(bHost ? TEXT("HOST_LEVEL_PICK") : TEXT("GUEST_LEVEL_PICK"));
			return;
		}
		if (bHost && Own->bShopDone && !Guest->bShopDone && !Proof.bWaitingLogged)
		{
			Marker(TEXT("HOST_WAITS_FOR_GUEST"));
			Proof.bWaitingLogged = true;
		}
		return;
	}

	if (State->bShopOpen && !State->bLevelUp)
	{
		if (Proof.LevelRounds < 2) { Fail(TEXT("fewer_than_two_level_choices")); return; }
		if (!Proof.bSawMerchant)
		{
			Proof.bSawMerchant = true;
			Marker(bHost ? TEXT("HOST_MERCHANT_OPEN") : TEXT("GUEST_MERCHANT_OPEN"));
		}
		static const bool bGuestBuysFirst = FParse::Param(FCommandLine::Get(), TEXT("ws2shopguestfirst"));
		const bool bBuysFirst = bGuest == bGuestBuysFirst;
		static const bool bProofSlap = FParse::Param(FCommandLine::Get(), TEXT("ws2shopslapproof"));
		if (bProofSlap && bHost && Own->bShopDone && !Guest->bShopDone && !Proof.bSlapSent && Mode)
		{
			AWS2PlayerPawn* Sender = Controller.GetPawn<AWS2PlayerPawn>();
			AWS2PlayerPawn* const* Recipient = Mode->GetPlayerPawns().FindByPredicate(
				[Sender](const AWS2PlayerPawn* Pawn) { return IsValid(Pawn) && Pawn != Sender; });
			if (Sender && Recipient)
			{
				Sender->SetActorLocation((*Recipient)->GetActorLocation());
				Proof.bSlapSent = true;
				Controller.RequestShopSlap();
			}
		}
		if (!bBuysFirst && !Peer->bShopDone) return;
		if (bProofSlap && bGuest && Peer->bShopDone && Proof.GuestWaitStarted <= 0.0)
		{
			Proof.GuestWaitStarted = FPlatformTime::Seconds();
		}
		if (bProofSlap && bGuest && Proof.GuestWaitStarted > 0.0
			&& FPlatformTime::Seconds() - Proof.GuestWaitStarted < 0.5)
		{
			return;
		}
		if (!Proof.bBought)
		{
			if (!Hud.bPersonalMaterials) { Fail(TEXT("missing_personal_material_balance")); return; }
			const int32 Index = Hud.ShopOffers.IndexOfByPredicate([&Hud](const FWS2ShopOffer& Offer)
			{
				return Offer.Kind == TEXT("item") && Offer.bAvailable && Offer.Cost > 0 && Offer.Cost <= Hud.Materials;
			});
			if (Index == INDEX_NONE) { Fail(TEXT("no_affordable_item")); return; }
			Proof.MerchantRevision = Hud.ShopRevision;
			Proof.MerchantBefore = Hud.Materials;
			Proof.PeerMerchantBefore = Peer->MaterialBalance;
			Proof.MerchantCost = Hud.ShopOffers[Index].Cost;
			Proof.bBought = true;
			Controller.PickShop(Index);
			Marker(bHost ? TEXT("HOST_MERCHANT_BUY") : TEXT("GUEST_MERCHANT_BUY"));
			return;
		}
		if (!Proof.bReady && Hud.ShopRevision != Proof.MerchantRevision)
		{
			if (Hud.Materials != Proof.MerchantBefore - Proof.MerchantCost)
			{
				Fail(TEXT("merchant_deduction_mismatch")); return;
			}
			if (Peer->MaterialBalance != Proof.PeerMerchantBefore)
			{
				Fail(TEXT("merchant_changed_peer_material")); return;
			}
			WS2PackageTrace::Write(FString::Printf(
				TEXT("SHOPINDPROOF %s_WALLET buyer_before=%d buyer_after=%d cost=%d peer_before=%d peer_after=%d"),
				bHost ? TEXT("HOST") : TEXT("GUEST"), Proof.MerchantBefore, Hud.Materials, Proof.MerchantCost,
				Proof.PeerMerchantBefore, Peer->MaterialBalance));
			Controller.SkipShop();
			Proof.bReady = true;
			Marker(bHost ? TEXT("HOST_READY") : TEXT("GUEST_READY"));
		}
		return;
	}
	if (Proof.bSawMerchant && !State->bShopOpen && Proof.bReady)
	{
		Proof.bFinished = true;
		Marker(bHost ? TEXT("HOST_PASS") : TEXT("GUEST_PASS"));
	}
}
