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
	constexpr double ShopArrivalDeadline = 900.0;
	constexpr double ContinuationSeconds = 8.0;
	constexpr double HudClockTolerance = 0.01;
	constexpr double ServerClockSyncTolerance = 0.1;
	constexpr double CountdownLeadSeconds = 1.5;
	// Snapshot age and server-time estimate on loopback LAN. The window must
	// be tighter than the 1.5 s lead-in so a clock that freezes halfway cannot
	// stay inside the bounds and pass.
	constexpr double ClockWindowSlack = 0.25;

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
	if (HudState->Clock.Mode == EWS2WaveClockMode::Countdown)
	{
		const float Seconds = HudState->Clock.Seconds;
		ShopNetProofMaxClockSeconds = FMath::Max(ShopNetProofMaxClockSeconds, Seconds);
		ShopNetProofMinClockSeconds = FMath::Min(ShopNetProofMinClockSeconds, Seconds);
		if (ShopNetProofLastClockSeconds >= 0.f)
		{
			bShopNetProofClockWentBackwards |= Seconds > ShopNetProofLastClockSeconds + 0.1f;
			if (Seconds < ShopNetProofLastClockSeconds - 0.001f)
			{
				++ShopNetProofClockDrops;
			}
		}
		ShopNetProofLastClockSeconds = Seconds;
	}
	const int32 Players = NetState->NumPlayers();
	const auto Finish = [&](bool bPass, const TCHAR* Reason)
	{
		// The replicated clock must carry real, bounded values that only fall.
		const bool bClockValue =
			ShopNetProofMaxClockSeconds >= 1.f &&
			ShopNetProofMinClockSeconds >= 0.f &&
			ShopNetProofMinClockSeconds <= 0.25f &&
			ShopNetProofMaxClockSeconds <= static_cast<float>(CountdownLeadSeconds + ClockWindowSlack) &&
			!bShopNetProofClockWentBackwards &&
			ShopNetProofClockDrops >= 3;
		const TCHAR* FinalReason = (bPass && !bClockValue) ? TEXT("clock_range_or_decline_invalid") : Reason;
		WriteShopNetProof(FString::Printf(
			TEXT("SHOP INTERMISSION NET RESULT result=%s reason=%s players=%d wave=%d active=%d open=%d revision=%d before=%d after=%d cost=%d elapsed=%.3f clockMin=%.2f clockMax=%.2f clockDrops=%d"),
			(bPass && bClockValue) ? TEXT("PASS") : TEXT("FAIL"), FinalReason, Players, NetState->Wave, NetState->bWaveActive ? 1 : 0,
			NetState->bShopOpen ? 1 : 0, ShopNetProofRevision, ShopNetProofMaterials, HudState->Materials, ShopNetProofCost, Elapsed,
			ShopNetProofMinClockSeconds, ShopNetProofMaxClockSeconds, ShopNetProofClockDrops));
		ShopNetProofStage = NetShopProofFinished;
	};
	const auto HasCountdownHud = [&]
	{
		const double Expected = FMath::Max(0.0, CountdownRemaining);
		const float Seconds = HudState->Clock.Seconds;
		// Shop/wave gating comes from the replicated state; the HUD snapshot may
		// be one frame behind. The clock itself must still come from the HUD.
		return NetState->Wave == 1 && !NetState->bWaveActive && !NetState->bShopOpen &&
			HudState->Clock.Mode == EWS2WaveClockMode::Countdown &&
			HudState->AliveEnemies == 0 &&
			Seconds >= 0.f && Seconds <= static_cast<float>(CountdownLeadSeconds + ClockWindowSlack) &&
			static_cast<double>(Seconds) >= Expected - ClockWindowSlack &&
			static_cast<double>(Seconds) <= Expected + ClockWindowSlack &&
			(Expected < 0.25 || Seconds >= 0.05f);
	};

	if (ShopNetProofStage == AwaitingOpen)
	{
		static double NextDiagnosticAt = 0.0;
		if (Now >= NextDiagnosticAt)
		{
			NextDiagnosticAt = Now + 2.0;
			WriteShopNetProof(FString::Printf(
				TEXT("SHOP INTERMISSION NET WAIT wave=%d active=%d open=%d levelUp=%d players=%d slot=%d offers=%d revision=%d canSkip=%d hud=%d run=%d"),
				NetState->Wave, NetState->bWaveActive ? 1 : 0, NetState->bShopOpen ? 1 : 0,
				NetState->bLevelUp ? 1 : 0, Players, PS ? PS->Slot : -1,
				HudState->ShopOffers.Num(), HudState->ShopRevision, HudState->bCanSkipShop ? 1 : 0,
				HudState->bLevelUp ? 1 : 0, NetState->bRunStarted ? 1 : 0));
		}
		if (NetState->Wave != 1 || Now > ShopArrivalDeadline)
		{
			Finish(false, TEXT("first_shop_not_replicated"));
			return;
		}
		if (Players != 2 || !PS || PS->Slot < 0 || !NetState->bShopOpen || NetState->bWaveActive ||
			HudState->bLevelUp || HudState->ShopOffers.IsEmpty() || HudState->ShopRevision <= 0)
		{
			return;
		}
		if (NetState->NextWaveStartsAt != 0.0 || HudState->Clock.Mode != EWS2WaveClockMode::Hidden)
		{
			Finish(false, TEXT("premature_countdown_while_shop_open"));
			return;
		}
		ShopNetProofOpenedAt = Now;
		ShopNetProofRevision = HudState->ShopRevision;
		ShopNetProofMaterials = HudState->Materials;
		ShopNetProofStage = HoldingShop;
		WriteShopNetProof(FString::Printf(
			TEXT("SHOP INTERMISSION NET OPEN players=2 wave=1 active=0 open=1 slot=%d playerId=%d canSkip=%d revision=%d materials=%d"),
			PS->Slot, PS->GetPlayerId(), HudState->bCanSkipShop ? 1 : 0, ShopNetProofRevision, ShopNetProofMaterials));
		return;
	}

	if (Players != 2 || !PS || PS->Slot < 0)
	{
		Finish(false, TEXT("peer_missing"));
		return;
	}
	if (ShopNetProofStage == HoldingShop)
	{
		if (NetState->Wave != 1 || NetState->bWaveActive || !NetState->bShopOpen ||
			NetState->NextWaveStartsAt != 0.0 || HudState->Clock.Mode != EWS2WaveClockMode::Hidden ||
			HudState->ShopRevision != ShopNetProofRevision || HudState->Materials != ShopNetProofMaterials)
		{
			Finish(false, TEXT("shop_changed_after_client_skip_attempt"));
			return;
		}
		if (Elapsed < HoldSeconds)
		{
			return;
		}

		static const FKey CardKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
		const int32 Card = HudState->ShopOffers.IndexOfByPredicate([&](const FWS2ShopOffer& Offer)
		{
			return (bOwnedProof == (Offer.Kind == TEXT("weapon"))) && Offer.bAvailable && !Offer.bAlreadyEquipped && Offer.Cost > 0 &&
				Offer.Cost <= ShopNetProofMaterials && Offer.Revision == ShopNetProofRevision;
		});
		if (Card < 0 || Card >= static_cast<int32>(UE_ARRAY_COUNT(CardKeys)))
		{
			FString Dump;
			for (const FWS2ShopOffer& Offer : HudState->ShopOffers)
			{
				Dump += FString::Printf(TEXT("[%s|%s|cost=%d|avail=%d|equipped=%d|rev=%d] "),
					*Offer.Kind, *Offer.Id, Offer.Cost, Offer.bAvailable ? 1 : 0,
					Offer.bAlreadyEquipped ? 1 : 0, Offer.Revision);
			}
			WriteShopNetProof(FString::Printf(
				TEXT("SHOP INTERMISSION NET OFFERS materials=%d revision=%d %s"),
				ShopNetProofMaterials, ShopNetProofRevision, *Dump));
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
		if (NetState->bShopOpen && HudState->Materials == ShopNetProofMaterials - ShopNetProofCost &&
			Now >= ShopNetProofNextReadyAt)
		{
			// The guest purchase does not close the shop by itself; mark this
			// player ready once the charge is replicated so both shops can finish.
			ShopNetProofNextReadyAt = Now + 0.25;
			SendVerifyKey(EKeys::Zero, true);
			SendVerifyKey(EKeys::Zero, false);
			WriteShopNetProof(TEXT("SHOP INTERMISSION NET READY action=ready key=0 slot=1"));
		}
		if (!NetState->bShopOpen && HudState->Materials == ShopNetProofMaterials - ShopNetProofCost &&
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
				ShopNetProofRevision, ShopNetProofMaterials, HudState->Materials, ShopNetProofCost));
			WriteShopNetProof(FString::Printf(
				TEXT("SHOP INTERMISSION NET COUNTDOWN players=2 targetWave=2 now=%.6f deadline=%.6f clock=%.3f lower=%.3f upper=%.3f active=0 enemies=0"),
				Now, ShopNetProofDeadline, HudState->Clock.Seconds,
				FMath::Max(0.0, CountdownRemaining) - ClockWindowSlack,
				FMath::Max(0.0, CountdownRemaining) + ClockWindowSlack));
			return;
		}
	}
	else if (NetState->Wave == 2 && NetState->bWaveActive && !NetState->bShopOpen)
	{
		if (Now + ServerClockSyncTolerance < ShopNetProofDeadline || NetState->NextWaveStartsAt != 0.0 ||
			HudState->Clock.Mode == EWS2WaveClockMode::Countdown)
		{
			Finish(false, TEXT("wave_resumed_early_or_countdown_persisted"));
			return;
		}
		const bool bTimedClock = HudState->Clock.Mode == EWS2WaveClockMode::Timed &&
			HudState->Clock.bTimedWave && HudState->Clock.Seconds > 0.f &&
			!WS2::WaveClock::FormatHud(HudState->Clock, HudState->Wave, HudState->bShopOpen,
				HudState->bWaveActive, HudState->bLevelUp, false, HudState->AliveEnemies).IsEmpty();
		if (!bTimedClock && Now < ShopNetProofDeadline + 0.5)
		{
			// Give the HUD snapshot one replication window to show Timed.
			return;
		}
		if (!bTimedClock)
		{
			Finish(false, TEXT("wave_two_clock_not_timed"));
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
