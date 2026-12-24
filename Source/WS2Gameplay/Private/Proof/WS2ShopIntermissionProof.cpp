#include "WS2GameMode.h"

#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2ShopIntermissionProof, Log, All);

namespace
{
	enum EShopIntermissionProofPhase : uint8
	{
		AwaitingFirstShop,
		ObservingShop,
		AwaitingWaveCountdown,
		AwaitingWaveTwo,
		ShopIntermissionProofComplete
	};

	constexpr double ShopIntermissionHoldSeconds = 10.5;
	constexpr double FirstShopTimeout = 60.0;
	constexpr double ContinuationTimeout = 8.0;
	constexpr double ExpectedCountdown = 1.5;
	constexpr double ClockTolerance = 0.01;
	constexpr float WaveTwoObservation = 1.f;

	void WriteShopIntermissionProof(const FString& Marker)
	{
		UE_LOG(LogWS2ShopIntermissionProof, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
	}
}

void AWS2GameMode::TickShopIntermissionProof()
{
	static const FString RequestedMode = []
	{
		FString Mode;
		FParse::Value(FCommandLine::Get(), TEXT("ws2intermissionproof="), Mode);
		return Mode;
	}();
	if (RequestedMode.IsEmpty() || ShopIntermissionProofPhase == ShopIntermissionProofComplete || !bRunStarted || !Director)
	{
		return;
	}

	const bool bBuy = RequestedMode == TEXT("buy");
	const bool bSkip = RequestedMode == TEXT("skip");
	static const bool bCheckRegen = FParse::Param(FCommandLine::Get(), TEXT("ws2intermissionregencheck"));
	const TCHAR* Mode = bBuy ? TEXT("buy") : (bSkip ? TEXT("skip") : TEXT("invalid"));
	const double Now = GetWorld()->GetTimeSeconds();
	const int32 Wave = Director->GetWave();
	const bool bActive = Director->IsWaveActive();
	const double Held = ShopIntermissionProofOpenedAt >= 0.0 ? Now - ShopIntermissionProofOpenedAt : 0.0;
	const auto Finish = [&](bool bPass, const TCHAR* Reason)
	{
		WriteShopIntermissionProof(FString::Printf(
			TEXT("SHOP INTERMISSION PROOF RESULT mode=%s result=%s reason=%s wave=%d active=%d open=%d elapsed=%.3f revision=%d waveTwoStarts=%d materials=%d hp=%.2f regenCheck=%d clockSamples=%d clockDrops=%d"),
			Mode, bPass ? TEXT("PASS") : TEXT("FAIL"), Reason, Director->GetWave(), Director->IsWaveActive() ? 1 : 0,
			bShopOpen ? 1 : 0, Held, ShopIntermissionProofRevision, ShopIntermissionProofWaveTwoStarts,
			State.Materials, IsValid(PlayerPawn) ? PlayerPawn->Hp : 0.f, bCheckRegen ? 1 : 0,
			ShopIntermissionProofClockSamples, ShopIntermissionProofClockDrops));
		ShopIntermissionProofPhase = ShopIntermissionProofComplete;
	};
	if ((!bBuy && !bSkip) || bProofMode || !NetState)
	{
		Finish(false, TEXT("invalid_mode_or_automated_run"));
		return;
	}

	if (ShopIntermissionProofPhase == AwaitingFirstShop)
	{
		if (ShopEvents.IsEmpty() && Wave == 1 && Now <= FirstShopTimeout)
		{
			return;
		}
		// A pending level-up opens its own reward shop before the merchant phase.
		// Take the free reward deterministically so every run reaches the same
		// merchant shop instead of stalling on a shop that cannot be skipped.
		if (bShopOpen && bLevelUpShop)
		{
			if (IsValid(PlayerPawn) && Now >= ShopIntermissionProofNextAutoPickAt)
			{
				ShopIntermissionProofNextAutoPickAt = Now + 0.25;
				int32 Picked = INDEX_NONE;
				for (int32 Index = 0; Index < ShopOffers.Num() && Picked == INDEX_NONE; ++Index)
				{
					if (PickShop(Index, PlayerPawn, State.ShopRevision))
					{
						Picked = Index;
					}
				}
				WriteShopIntermissionProof(FString::Printf(
					TEXT("SHOP INTERMISSION PROOF LEVELUP mode=%s revision=%d picked=%d pending=%d open=%d"),
					Mode, State.ShopRevision, Picked, PendingLevelUps, bShopOpen ? 1 : 0));
			}
			return;
		}
		if (!bShopOpen || bLevelUpShop || ShopEvents.IsEmpty() || ShopEvents.Last().Wave != 1 || Wave != 1 || bActive ||
			ShopOffers.IsEmpty() || !IsValid(PlayerPawn) || PlayerPawn->bDown)
		{
			Finish(false, TEXT("first_shop_not_reached"));
			return;
		}
		ShopIntermissionProofEventsAtOpen = ShopEvents.Num();
		ShopIntermissionProofOpenedAt = Now;
		ShopIntermissionProofWallet = State.Materials;
		ShopIntermissionProofRevision = State.ShopRevision;
		if (bCheckRegen)
		{
			PlayerPawn->Hp = PlayerPawn->MaxHp * 0.75f;
			PlayerPawn->HpRegen = 3.f;
		}
		ShopIntermissionProofHp = PlayerPawn->Hp;
		ShopIntermissionProofPhase = ObservingShop;
		WriteShopIntermissionProof(FString::Printf(
			TEXT("SHOP INTERMISSION PROOF OPEN mode=%s wave=1 active=0 open=1 materials=%d revision=%d hp=%.2f invulnerable=%d"),
			Mode, State.Materials, State.ShopRevision, PlayerPawn->Hp, PlayerPawn->bInvulnerable ? 1 : 0));
		return;
	}

	if (ShopIntermissionProofPhase == ObservingShop)
	{
		if (!bShopOpen || bLevelUpShop || Wave != 1 || bActive || ShopEvents.Num() != ShopIntermissionProofEventsAtOpen ||
			ShopIntermissionProofWaveTwoStarts != 0 || NetState->NextWaveStartsAt != 0.0)
		{
			Finish(false, TEXT("shop_closed_or_wave_advanced_early"));
			return;
		}
		if (State.Materials != ShopIntermissionProofWallet || State.ShopRevision != ShopIntermissionProofRevision)
		{
			Finish(false, TEXT("shop_mutated_without_input"));
			return;
		}
		if (!IsValid(PlayerPawn) || PlayerPawn->bDown || PlayerPawn->Hp < ShopIntermissionProofHp)
		{
			Finish(false, TEXT("player_damaged_during_shop"));
			return;
		}
		if (bCheckRegen && !FMath::IsNearlyEqual(PlayerPawn->Hp, ShopIntermissionProofHp))
		{
			Finish(false, TEXT("passive_regen_advanced_during_shop"));
			return;
		}
		ShopIntermissionProofHp = PlayerPawn->Hp;
		if (Held < ShopIntermissionHoldSeconds)
		{
			return;
		}

		AWS2PlayerController* Controller = PlayerPawn->GetController<AWS2PlayerController>();
		if (!Controller || !Controller->IsLocalController())
		{
			Finish(false, TEXT("no_local_shop_controller"));
			return;
		}
		WriteShopIntermissionProof(FString::Printf(
			TEXT("SHOP INTERMISSION PROOF HELD mode=%s elapsed=%.3f wave=1 active=0 open=1 materials=%d hp=%.2f invulnerable=%d"),
			Mode, Held, State.Materials, PlayerPawn->Hp, PlayerPawn->bInvulnerable ? 1 : 0));

		if (bBuy)
		{
			// Pick an available non-weapon card to avoid already-owned loadout tiers.
			const int32 Card = ShopOffers.IndexOfByPredicate([&](const FWS2ShopOffer& Offer)
			{
				return Offer.Kind != TEXT("weapon") && Offer.bAvailable && Offer.Cost > 0 &&
					Offer.Cost <= State.Materials && Offer.Revision == ShopIntermissionProofRevision;
			});
			if (Card == INDEX_NONE)
			{
				Finish(false, TEXT("no_affordable_card"));
				return;
			}
			ShopIntermissionProofExpectedCost = ShopOffers[Card].Cost;
			Controller->PickShop(Card);
		}
		else
		{
			Controller->SkipShop();
		}
		if (bShopOpen || ShopEvents.Num() != ShopIntermissionProofEventsAtOpen ||
			State.Materials != ShopIntermissionProofWallet - ShopIntermissionProofExpectedCost ||
			(bBuy && (ShopIntermissionProofEventsAtOpen <= 0 ||
				ShopEvents[ShopIntermissionProofEventsAtOpen - 1].Pick.IsEmpty())))
		{
			Finish(false, TEXT("action_did_not_close_shop_or_charge_exact_cost"));
			return;
		}
		ShopIntermissionProofHp = PlayerPawn->Hp;
		ShopIntermissionProofDeadline = Now + ExpectedCountdown;
		ShopIntermissionProofPhase = AwaitingWaveCountdown;
		ShopIntermissionProofLastClockSeconds = -1.f;
		ShopIntermissionProofClockSamples = 0;
		ShopIntermissionProofClockDrops = 0;
		WriteShopIntermissionProof(FString::Printf(
			TEXT("SHOP INTERMISSION PROOF ACTION mode=%s revision=%d open=0 before=%d after=%d cost=%d"),
			Mode, ShopIntermissionProofRevision, ShopIntermissionProofWallet, State.Materials,
			ShopIntermissionProofExpectedCost));
		return;
	}

	if (bShopOpen || ShopEvents.Num() != ShopIntermissionProofEventsAtOpen || ShopIntermissionProofWaveTwoStarts > 1 || Wave > 2)
	{
		Finish(false, TEXT("unexpected_shop_or_wave_after_action"));
		return;
	}
	if (bActive && Now + ClockTolerance < ShopIntermissionProofDeadline)
	{
		Finish(false, TEXT("wave_started_before_countdown_deadline"));
		return;
	}
	if (Now < ShopIntermissionProofDeadline && !bActive)
	{
		FWS2RunState CountdownHud;
		NetState->BuildHudState(0, CountdownHud);
		const double Remaining = NetState->NextWaveStartsAt - NetState->GetServerWorldTimeSeconds();
		const double Expected = FMath::Max(0.0, Remaining);
		const float Seconds = CountdownHud.Clock.Seconds;
		const float Lower = static_cast<float>(Expected - ClockTolerance);
		const float Upper = static_cast<float>(Expected + ClockTolerance);
		if (Wave != 1 || CountdownHud.Wave != 1 || CountdownHud.bWaveActive || CountdownHud.bShopOpen ||
			!FMath::IsNearlyEqual(NetState->NextWaveStartsAt, ShopIntermissionProofDeadline, ClockTolerance) ||
			CountdownHud.Clock.Mode != EWS2WaveClockMode::Countdown ||
			Seconds <= 0.f || Seconds < Lower || Seconds > Upper ||
			Seconds > static_cast<float>(ExpectedCountdown + ClockTolerance))
		{
			Finish(false, TEXT("countdown_missing_or_invalid_in_hud"));
			return;
		}
		// The same clock value the HUD reads must fall as the deadline approaches.
		if (ShopIntermissionProofLastClockSeconds >= 0.f &&
			Seconds > ShopIntermissionProofLastClockSeconds + 0.02f)
		{
			Finish(false, TEXT("countdown_clock_increased"));
			return;
		}
		if (ShopIntermissionProofLastClockSeconds >= 0.f &&
			Seconds < ShopIntermissionProofLastClockSeconds - 0.001f)
		{
			++ShopIntermissionProofClockDrops;
		}
		if (ShopIntermissionProofClockSamples == 0)
		{
			WriteShopIntermissionProof(FString::Printf(
				TEXT("SHOP INTERMISSION PROOF CLOCK mode=countdown seconds=%.3f remaining=%.3f lower=%.3f upper=%.3f samples=%d drops=%d"),
				Seconds, Expected, Lower, Upper, ShopIntermissionProofClockSamples + 1, ShopIntermissionProofClockDrops));
		}
		ShopIntermissionProofLastClockSeconds = Seconds;
		++ShopIntermissionProofClockSamples;
		if (CountdownHud.AliveEnemies != 0 || !IsValid(PlayerPawn) || PlayerPawn->bDown ||
			!FMath::IsNearlyEqual(PlayerPawn->Hp, ShopIntermissionProofHp))
		{
			Finish(false, TEXT("combat_or_health_changed_during_countdown"));
			return;
		}
		if (ShopIntermissionProofPhase == AwaitingWaveCountdown)
		{
			ShopIntermissionProofPhase = AwaitingWaveTwo;
			WriteShopIntermissionProof(FString::Printf(
				TEXT("SHOP INTERMISSION PROOF COUNTDOWN mode=%s targetWave=2 now=%.6f deadline=%.6f clock=%.3f samples=%d drops=%d active=0 enemies=0"),
				Mode, Now, NetState->NextWaveStartsAt, CountdownHud.Clock.Seconds,
				ShopIntermissionProofClockSamples, ShopIntermissionProofClockDrops));
		}
	}
	else if (ShopIntermissionProofPhase == AwaitingWaveCountdown)
	{
		Finish(false, TEXT("wave_countdown_not_observed"));
		return;
	}

	if (Wave == 2 && bActive && ShopIntermissionProofWaveTwoStarts == 1 &&
		Director->GetWaveDuration() - Director->GetWaveTimeLeft() >= WaveTwoObservation)
	{
		FWS2RunState CombatHud;
		NetState->BuildHudState(0, CombatHud);
		if (NetState->NextWaveStartsAt != 0.0 || CombatHud.Clock.Mode == EWS2WaveClockMode::Countdown)
		{
			Finish(false, TEXT("countdown_persisted_after_wave_start"));
			return;
		}
		const bool bTimedClock = CombatHud.Clock.Mode == EWS2WaveClockMode::Timed &&
			CombatHud.Clock.bTimedWave &&
			CombatHud.Clock.Seconds > 0.f &&
			CombatHud.Clock.Seconds <= Director->GetWaveDuration() + 1.f &&
			!WS2::WaveClock::FormatHud(CombatHud.Clock, CombatHud.Wave, CombatHud.bShopOpen,
				CombatHud.bWaveActive, CombatHud.bLevelUp, false, CombatHud.AliveEnemies).IsEmpty();
		const bool bResumedRegen = !bCheckRegen ||
			(IsValid(PlayerPawn) && PlayerPawn->Hp >= ShopIntermissionProofHp + 2.f);
		const bool bClockDecreased = ShopIntermissionProofClockDrops > 0;
		const bool bPass = bResumedRegen && bClockDecreased && bTimedClock;
		Finish(bPass, bPass ? TEXT("shop_held_and_wave_two_started_once")
			: (!bTimedClock ? TEXT("wave_two_clock_not_timed")
				: (bClockDecreased ? TEXT("passive_regen_did_not_resume") : TEXT("clock_never_decreased"))));
	}
	else if (Held >= ShopIntermissionHoldSeconds + ContinuationTimeout)
	{
		Finish(false, TEXT("wave_two_did_not_resume"));
	}
}
