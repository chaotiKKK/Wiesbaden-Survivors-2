#include "WS2GameMode.h"

#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2Crowd.h"
#include "WS2EnemyMelee.h"
#include "WS2EvadePath.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"

namespace
{
	constexpr double MeleeReactionSeconds = 0.12;
	constexpr double MeleeEscapeWindowSeconds = 0.10;
	constexpr double PreferredEvadeTravel = 110.0;
	constexpr double MinimumEvadeTravel = 60.0;

	struct FCampaignEvade
	{
		const FWS2MeleeCue* Cue = nullptr;
		FVector2D Heading = FVector2D::ZeroVector;
		double ClearTravel = 0.0;
	};

	FCampaignEvade ChooseMeleeEvade(const AWS2Arena& Arena, const AWS2Crowd& Crowd,
		const AWS2PlayerController& Controller, const FVector2D& At, double Radius,
		const FVector2D& TravelIntent, double Now)
	{
		FCampaignEvade Evade;
		int32 Width = 0;
		int32 Height = 0;
		Controller.GetViewportSize(Width, Height);
		for (const FWS2MeleeCue& Cue : Crowd.GetMeleeCues())
		{
			if (Now - Cue.StartedAt < MeleeReactionSeconds || Cue.ResolveAt - Now < MeleeEscapeWindowSeconds ||
				(Evade.Cue && Cue.ResolveAt >= Evade.Cue->ResolveAt) ||
				!WS2EnemyMelee::Contains(Cue.Start, Cue.End, Cue.HalfWidth, At, Radius))
			{
				continue;
			}

			// The rendered outline is raised along the viewing ray from the ground capsule.
			const FVector2D Center = Arena.ArenaToWorld((Cue.Start + Cue.End) * 0.5);
			FVector2D Screen;
			if (!Controller.ProjectWorldLocationToScreen(FVector(Center.X, Center.Y, 10.0), Screen) ||
				Screen.X < 0.0 || Screen.Y < 0.0 || Screen.X >= Width || Screen.Y >= Height ||
				!WS2EnemyMelee::IsClear(Arena, Cue.Start, At))
			{
				continue;
			}

			const FVector2D Along = (Cue.End - Cue.Start).GetSafeNormal();
			const FVector2D Across(-Along.Y, Along.X);
			const FVector2D Preferred = FVector2D::DotProduct(Across, TravelIntent) >= 0.0 ? Across : -Across;
			const FVector2D Directions[] = {Preferred, -Preferred};
			FCampaignEvade Exit;
			for (const FVector2D& Direction : Directions)
			{
				const double Clear = WS2EvadePath::ClearDistance(Arena, At, Direction, PreferredEvadeTravel, Radius);
				if (Clear >= MinimumEvadeTravel && Clear > Exit.ClearTravel &&
					!WS2EnemyMelee::Contains(Cue.Start, Cue.End, Cue.HalfWidth, At + Direction * MinimumEvadeTravel, Radius))
				{
					Exit = {&Cue, Direction, Clear};
				}
			}
			if (Exit.Cue)
			{
				Evade = Exit;
			}
		}
		return Evade;
	}

	int32 CardPriority(const FWS2ShopOffer& Offer, bool bNeedsSustain)
	{
		if (Offer.Kind == TEXT("weapon"))
		{
			return 300 + 15 * Offer.Tier;
		}
		if (Offer.Kind == TEXT("stat"))
		{
			if (Offer.Id == TEXT("hpRegen") || Offer.Id == TEXT("lifesteal") || Offer.Id == TEXT("armor"))
			{
				return bNeedsSustain ? 400 : 170;
			}
			if (Offer.Id == TEXT("dmgP") || Offer.Id == TEXT("atkSpd"))
			{
				return 160;
			}
		}
		return 100;
	}
}

void AWS2GameMode::TickCampaignProof()
{
	static const bool bRequested = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignproof"));
	if (!bRequested || GetNetMode() != NM_Standalone || bProofMode || !bRunStarted ||
		HasFinishedRun() || !Director || !Arena || !IsValid(PlayerPawn) || PlayerPawn->bDown)
	{
		return;
	}

	AWS2PlayerController* Controller = PlayerPawn->GetController<AWS2PlayerController>();
	if (!Controller || !Controller->IsLocalController())
	{
		return;
	}

	static const bool bMove = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignproofmove"));
	static const bool bEvade = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignproofevade"));
	const double Now = GetWorld()->GetTimeSeconds();
	if (!bCampaignProofAnnounced)
	{
		bCampaignProofAnnounced = true;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF START arena=%s wave=%d move=%d invulnerable=%d hp=%.2f time=%.3f"),
			*Arena->GetDef().Id, Director->GetWave(), bMove ? 1 : 0,
			PlayerPawn->bInvulnerable ? 1 : 0, PlayerPawn->Hp, Now));
		if (bMove && bEvade)
		{
			WS2PackageTrace::Write(TEXT("CAMPAIGN PROOF CONTROL evade=visible_melee"));
		}
	}

	if (!bShopOpen)
	{
		if (bMove)
		{
			// Follow the open centre of the promenade through the same axes as player input.
			const double Angle = Now * 0.92;
			FVector2D Target = Arena->GetCenter() + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * 182.0;
			Arena->ResolveCircle(Target, PlayerPawn->GetRadius() + 10.f);
			const FVector2D At = PlayerPawn->GetArenaPos();
			FVector2D Intent = (Target - At).GetClampedToMaxSize(64.0) / 64.0;
			FCampaignEvade Evade;
			if (bEvade && IsValid(Crowd) && Director->IsWaveActive() &&
				!PlayerPawn->IsEvading() && PlayerPawn->GetEvadeCooldownLeft() <= 0.f)
			{
				Evade = ChooseMeleeEvade(*Arena, *Crowd, *Controller, At, PlayerPawn->GetRadius(), Intent, Now);
				if (Evade.Cue)
				{
					Intent = Evade.Heading;
				}
			}
			const FVector2D Screen = AWS2ArenaCamera::WorldToScreenMovement(Intent);
			PlayerPawn->MoveForward(static_cast<float>(Screen.Y));
			PlayerPawn->MoveRight(static_cast<float>(Screen.X));
			if (Evade.Cue)
			{
				Controller->RequestEvade();
				WS2PackageTrace::Write(FString::Printf(
					TEXT("CAMPAIGN PROOF EVADE INPUT wave=%d serial=%d kind=%d clear=%.2f dx=%.3f dy=%.3f hp=%.2f time=%.3f remaining=%.3f"),
					Director->GetWave(), Evade.Cue->Serial, static_cast<int32>(Evade.Cue->Kind), Evade.ClearTravel,
					Evade.Heading.X, Evade.Heading.Y, PlayerPawn->Hp, Now, Evade.Cue->ResolveAt - Now));
			}
		}
		return;
	}

	if (CampaignProofShopRevision != State.ShopRevision)
	{
		CampaignProofShopRevision = State.ShopRevision;
		CampaignProofShopOpenedAt = Now;
	}
	constexpr double ShopReadingTime = 0.6;
	if (CampaignProofShopOpenedAt < 0.0 || Now - CampaignProofShopOpenedAt < ShopReadingTime)
	{
		return;
	}
	CampaignProofShopOpenedAt = -1.0;

	const int32 Wave = Director->GetWave();
	const bool bNeedsSustain = PlayerPawn->Hp < PlayerPawn->MaxHp * 0.6f;
	const bool bReward = bLevelUpShop;
	// Retain the campaign probe's one paid purchase per intermission. The
	// merchant now stays open after buying, so confirm readiness separately.
	const bool bMerchantPurchased = !bReward && !ShopEvents.IsEmpty() && !ShopEvents.Last().Pick.IsEmpty();
	TArray<int32, TInlineAllocator<3>> Tried;
	while (bShopOpen && State.ShopRevision == CampaignProofShopRevision)
	{
		const int32 Before = State.Materials;
		const int32 PendingBefore = PendingLevelUps;
		int32 Choice = INDEX_NONE;
		int32 BestScore = MIN_int32;
		for (int32 Index = 0; !bMerchantPurchased && Index < ShopOffers.Num(); ++Index)
		{
			const FWS2ShopOffer& Offer = ShopOffers[Index];
			if (!Offer.bAvailable || Offer.Revision != CampaignProofShopRevision || Offer.Cost < 0 ||
				Offer.Cost > Before || Tried.Contains(Index) ||
				(Offer.Kind == TEXT("weapon") && !PlayerPawn->CanBuyWeapon(Offer.Id, Offer.Tier)))
			{
				continue;
			}

			const int32 Score = CardPriority(Offer, bNeedsSustain);
			if (Score > BestScore)
			{
				Choice = Index;
				BestScore = Score;
			}
		}

		const FWS2ShopOffer* Offer = ShopOffers.IsValidIndex(Choice) ? &ShopOffers[Choice] : nullptr;
		const int32 Cost = Offer ? Offer->Cost : 0;
		if (bReward && !Offer)
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF SHOP FAIL wave=%d revision=%d reason=no_usable_reward"), Wave, CampaignProofShopRevision));
			return;
		}
		const TCHAR* Action = bReward ? TEXT("reward") : (Offer ? TEXT("buy") : TEXT("skip"));
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF SHOP wave=%d revision=%d action=%s index=%d kind=%s id=%s cost=%d before=%d hp=%.2f time=%.3f"),
			Wave, CampaignProofShopRevision, Action, Choice, Offer ? *Offer->Kind : TEXT("none"),
			Offer ? *Offer->Id : TEXT("none"), Cost, Before, PlayerPawn->Hp, Now));
		if (Offer)
		{
			Controller->PickShop(Choice);
		}
		else
		{
			Controller->SkipShop();
		}

		bool bApplied = false;
		if (bReward)
		{
			bApplied = bShopOpen && Cost == 0 && State.Materials == Before && PendingLevelUps == PendingBefore - 1 &&
				State.ShopRevision > CampaignProofShopRevision && bLevelUpShop == (PendingLevelUps > 0) && NextWaveStartsAt <= 0.0;
		}
		else if (Choice != INDEX_NONE)
		{
			bApplied = bShopOpen && !bLevelUpShop && Cost > 0 && State.Materials == Before - Cost &&
				State.ShopRevision > CampaignProofShopRevision && ShopOffers.IsValidIndex(Choice) &&
				!ShopOffers[Choice].bAvailable && NextWaveStartsAt <= 0.0;
		}
		else
		{
			bApplied = !bShopOpen && State.Materials == Before && NextWaveStartsAt > Now;
		}
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF RECEIPT wave=%d revision=%d action=%s result=%s cost=%d before=%d after=%d hp=%.2f time=%.3f next=%.3f"),
			Wave, CampaignProofShopRevision, Action, bApplied ? TEXT("applied") : TEXT("rejected"),
			Cost, Before, State.Materials, PlayerPawn->Hp, Now, NextWaveStartsAt));
		if (bApplied || !bShopOpen || Choice == INDEX_NONE || State.Materials != Before || NextWaveStartsAt > Now)
		{
			return;
		}
		Tried.Add(Choice);
	}
}
