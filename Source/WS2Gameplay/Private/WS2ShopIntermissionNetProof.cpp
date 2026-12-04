#include "WS2PlayerController.h"

#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerState.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2ShopIntermissionNetProof, Log, All);

namespace
{
	enum EShopNetProofStage : uint8
	{
		AwaitingOpen,
		HoldingShop,
		AwaitingPayment,
		AwaitingNextWave,
		NetShopProofFinished
	};

	constexpr double HoldSeconds = 10.5;
	constexpr double ShopArrivalDeadline = 75.0;
	constexpr double ContinuationSeconds = 8.0;
	constexpr double HudClockTolerance = 0.01;
	constexpr double ServerClockSyncTolerance = 0.1;

	void WriteShopNetProof(const FString& Marker)
	{
		UE_LOG(LogWS2ShopIntermissionNetProof, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
	}
}

void AWS2PlayerController::UpdateShopIntermissionNetProof(const AWS2GameState* NetState)
{
	static const bool bOwnedProof = FParse::Param(FCommandLine::Get(), TEXT("ws2shopownedproof"));
	static const bool bRequested = []
	{
		int32 Requested = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2intermissionlan="), Requested) && Requested > 0;
	}();
	if (!bRequested || bNetVerify || ShopNetProofStage == NetShopProofFinished || !IsLocalController() || HasAuthority() ||
		!NetState || !NetState->bRunStarted || !HudState.IsValid())
	{
		return;
	}
	const AWS2PlayerState* PS = GetPlayerState<AWS2PlayerState>();
	const double Now = NetState->GetServerWorldTimeSeconds();
	const double CountdownRemaining = NetState->NextWaveStartsAt - Now;
	const double Elapsed = ShopNetProofOpenedAt >= 0.0 ? Now - ShopNetProofOpenedAt : 0.0;
	const int32 Players = NetState->NumPlayers();
	const auto Finish = [&](bool bPass, const TCHAR* Reason)
	{
		WriteShopNetProof(FString::Printf(
			TEXT("SHOP INTERMISSION NET RESULT result=%s reason=%s players=%d wave=%d active=%d open=%d revision=%d before=%d after=%d cost=%d elapsed=%.3f"),
			bPass ? TEXT("PASS") : TEXT("FAIL"), Reason, Players, NetState->Wave, NetState->bWaveActive ? 1 : 0,
			NetState->bShopOpen ? 1 : 0, ShopNetProofRevision, ShopNetProofMaterials, NetState->Materials, ShopNetProofCost, Elapsed));
		ShopNetProofStage = NetShopProofFinished;
	};
	const auto HasCountdownHud = [&]
	{
		return HudState->Wave == 1 && !HudState->bWaveActive && !HudState->bShopOpen &&
			HudState->WaveStartCountdown >= 0.f && HudState->AliveEnemies == 0 &&
			FMath::IsNearlyEqual(static_cast<double>(HudState->WaveStartCountdown), CountdownRemaining, HudClockTolerance);
	};

	if (ShopNetProofStage == AwaitingOpen)
	{
		if (NetState->Wave != 1 || Now > ShopArrivalDeadline)
		{
			Finish(false, TEXT("first_shop_not_replicated"));
			return;
		}
		if (Players != 2 || !PS || PS->Slot != 1 || !NetState->bShopOpen || NetState->bWaveActive ||
			HudState->ShopOffers.IsEmpty() || HudState->ShopRevision <= 0)
		{
			return;
		}
		if (HudState->bCanSkipShop)
		{
			Finish(false, TEXT("remote_client_allowed_to_skip"));
			return;
		}
		if (NetState->NextWaveStartsAt != 0.0 || HudState->WaveStartCountdown >= 0.f)
		{
			Finish(false, TEXT("premature_countdown_while_shop_open"));
			return;
		}
		ShopNetProofOpenedAt = Now;
		ShopNetProofRevision = HudState->ShopRevision;
		ShopNetProofMaterials = NetState->Materials;
		ShopNetProofStage = HoldingShop;
		WriteShopNetProof(FString::Printf(
			TEXT("SHOP INTERMISSION NET OPEN players=2 wave=1 active=0 open=1 slot=%d playerId=%d canSkip=0 revision=%d materials=%d"),
			PS->Slot, PS->GetPlayerId(), ShopNetProofRevision, ShopNetProofMaterials));
		SendVerifyKey(EKeys::Zero, true);
		SendVerifyKey(EKeys::Zero, false);
		WriteShopNetProof(TEXT("SHOP INTERMISSION NET INPUT action=skip key=0 slot=1"));
		return;
	}

	if (Players != 2 || !PS || PS->Slot != 1)
	{
		Finish(false, TEXT("peer_missing"));
		return;
	}
	if (ShopNetProofStage == HoldingShop)
	{
		if (NetState->Wave != 1 || NetState->bWaveActive || !NetState->bShopOpen || HudState->bCanSkipShop ||
			NetState->NextWaveStartsAt != 0.0 || HudState->WaveStartCountdown >= 0.f ||
			HudState->ShopRevision != ShopNetProofRevision || NetState->Materials != ShopNetProofMaterials)
		{
			Finish(false, TEXT("shop_changed_after_client_skip_attempt"));
			return;
		}
		if (Elapsed < HoldSeconds)
		{
			return;
		}

		static const FKey CardKeys[] = { EKeys::One, EKeys::Two, EKeys::Three };
		const int32 Card = HudState->ShopOffers.IndexOfByPredicate([&](const FWS2ShopOffer& Offer)
		{
			return (bOwnedProof == (Offer.Kind == TEXT("weapon"))) && Offer.bAvailable && !Offer.bAlreadyEquipped && Offer.Cost > 0 &&
				Offer.Cost <= ShopNetProofMaterials && Offer.Revision == ShopNetProofRevision;
		});
		if (Card < 0 || Card >= static_cast<int32>(UE_ARRAY_COUNT(CardKeys)))
		{
			Finish(false, bOwnedProof ? TEXT("guest_weapon_not_available") : TEXT("no_affordable_item_or_stat"));
			return;
		}
		const FWS2ShopOffer& Offer = HudState->ShopOffers[Card];
		ShopNetProofCost = Offer.Cost;
		ShopNetProofStage = AwaitingPayment;
		WriteShopNetProof(FString::Printf(
			TEXT("SHOP INTERMISSION NET INPUT action=buy key=%d slot=1 held=%.3f revision=%d kind=%s id=%s before=%d cost=%d"),
			Card + 1, Elapsed, ShopNetProofRevision, *Offer.Kind, *Offer.Id, ShopNetProofMaterials, ShopNetProofCost));
		SendVerifyKey(CardKeys[Card], true);
		SendVerifyKey(CardKeys[Card], false);
		return;
	}

	if (ShopNetProofStage == AwaitingPayment)
	{
		if (NetState->Wave != 1 || NetState->bWaveActive)
		{
			Finish(false, TEXT("wave_resumed_before_payment_and_countdown_replicated"));
			return;
		}
		if (!NetState->bShopOpen && NetState->Materials == ShopNetProofMaterials - ShopNetProofCost &&
			CountdownRemaining > HudClockTolerance)
		{
			if (!HasCountdownHud())
			{
				Finish(false, TEXT("replicated_countdown_missing_or_invalid_in_hud"));
				return;
			}
			ShopNetProofDeadline = NetState->NextWaveStartsAt;
			ShopNetProofStage = AwaitingNextWave;
			WriteShopNetProof(FString::Printf(
				TEXT("SHOP INTERMISSION NET PAID players=2 wave=1 active=0 open=0 revision=%d before=%d after=%d cost=%d"),
				ShopNetProofRevision, ShopNetProofMaterials, NetState->Materials, ShopNetProofCost));
			WriteShopNetProof(FString::Printf(
				TEXT("SHOP INTERMISSION NET COUNTDOWN players=2 targetWave=2 now=%.6f deadline=%.6f hud=%.3f active=0 enemies=0"),
				Now, ShopNetProofDeadline, HudState->WaveStartCountdown));
			return;
		}
	}
	else if (NetState->Wave == 2 && NetState->bWaveActive && !NetState->bShopOpen)
	{
		if (Now + ServerClockSyncTolerance < ShopNetProofDeadline || NetState->NextWaveStartsAt != 0.0 ||
			HudState->WaveStartCountdown >= 0.f)
		{
			Finish(false, TEXT("wave_resumed_early_or_countdown_persisted"));
			return;
		}
		Finish(true, TEXT("client_bought_after_hold_and_wave_two_replicated"));
		return;
	}
	else if (NetState->Wave != 1 || NetState->bWaveActive || NetState->bShopOpen ||
		(Now < ShopNetProofDeadline - HudClockTolerance &&
			(NetState->NextWaveStartsAt != ShopNetProofDeadline || !HasCountdownHud())))
	{
		Finish(false, TEXT("wave_countdown_changed_before_start"));
		return;
	}
	if (Elapsed > HoldSeconds + ContinuationSeconds)
	{
		Finish(false, TEXT("purchase_or_next_wave_not_replicated"));
	}
}
