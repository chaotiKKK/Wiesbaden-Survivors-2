#include "WS2GameMode.h"

#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2EnemyMelee.h"
#include "WS2EvadePath.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

namespace
{
	constexpr double MeleeReactionSeconds = 0.12;
	constexpr double MeleeEscapeWindowSeconds = 0.10;
	constexpr double PreferredEvadeTravel = 110.0;
	constexpr double MinimumEvadeTravel = 60.0;

	void WriteWeaponStats(const AWS2Crowd* Crowd, const AWS2PlayerPawn* Pawn, const TCHAR* Stage)
	{
		if (!Crowd || !Pawn)
		{
			return;
		}
		const UWS2WeaponComponent* Weapon = Pawn->GetWeapon();
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF WEAPON STATS stage=%s weapon=%s tier=%d %s"),
			Stage, Weapon ? *Weapon->GetWeaponId() : TEXT("none"), Weapon ? Weapon->GetTier() : -1,
			*Crowd->WeaponProofDiag()));
	}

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

	FString CampaignProofStrategy()
	{
		static const FString Value = []()
		{
			FString Parsed;
			FParse::Value(FCommandLine::Get(), TEXT("ws2campaignproofstrategy="), Parsed);
			Parsed = Parsed.ToLower();
			if (Parsed != TEXT("melee") && Parsed != TEXT("ranged") && Parsed != TEXT("defense"))
			{
				return FString(TEXT("mixed"));
			}
			return Parsed;
		}();
		return Value;
	}

	bool IsStrategyWeaponAllowed(const FString& Strategy, const FString& WeaponId)
	{
		if (Strategy != TEXT("melee") && Strategy != TEXT("ranged"))
		{
			return true;
		}
		const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(WeaponId);
		if (!Def)
		{
			return false;
		}
		if (Strategy == TEXT("melee"))
		{
			return Def->Kind == TEXT("melee");
		}
		return Def->Kind == TEXT("projectile") || Def->Kind == TEXT("hitscan") || Def->Kind == TEXT("chain") ||
			Def->Kind == TEXT("cone") || Def->Kind == TEXT("stream");
	}

	int32 CardPriority(const FWS2ShopOffer& Offer, bool bNeedsSustain, const FString& Strategy)
	{
		const auto IsDefensive = [&Offer]()
		{
			return Offer.Id == TEXT("hpRegen") || Offer.Id == TEXT("lifesteal") || Offer.Id == TEXT("armor");
		};
		if (Offer.Kind == TEXT("weapon"))
		{
			return 300 + 15 * Offer.Tier;
		}
		if (Offer.Kind == TEXT("stat"))
		{
			if (Strategy == TEXT("melee"))
			{
				if (IsDefensive()) return bNeedsSustain ? 400 : 240;
				if (Offer.Id == TEXT("melee")) return 280;
				if (Offer.Id == TEXT("dmgP")) return 250;
				if (Offer.Id == TEXT("dodge")) return 230;
				if (Offer.Id == TEXT("maxHp") || Offer.Id == TEXT("atkSpd")) return 220;
				if (Offer.Id == TEXT("speed")) return 200;
				if (Offer.Id == TEXT("crit") || Offer.Id == TEXT("critDmg")) return 150;
				return 100;
			}
			if (Strategy == TEXT("ranged"))
			{
				if (IsDefensive()) return bNeedsSustain ? 400 : 240;
				if (Offer.Id == TEXT("ranged")) return 280;
				if (Offer.Id == TEXT("dmgP")) return 250;
				if (Offer.Id == TEXT("dodge")) return 220;
				if (Offer.Id == TEXT("maxHp") || Offer.Id == TEXT("atkSpd")) return 220;
				if (Offer.Id == TEXT("speed")) return 200;
				if (Offer.Id == TEXT("crit") || Offer.Id == TEXT("critDmg") || Offer.Id == TEXT("elem")) return 190;
				return 100;
			}
			if (Strategy == TEXT("defense"))
			{
				if (IsDefensive()) return 420;
				if (Offer.Id == TEXT("maxHp")) return 320;
				if (Offer.Id == TEXT("dodge")) return 300;
				if (Offer.Id == TEXT("speed")) return 240;
				if (Offer.Id == TEXT("dmgP") || Offer.Id == TEXT("atkSpd")) return 160;
				return 120;
			}
			if (IsDefensive())
			{
				return bNeedsSustain ? 400 : 170;
			}
			if (Offer.Id == TEXT("dmgP") || Offer.Id == TEXT("atkSpd"))
			{
				return 160;
			}
		}
		return Strategy == TEXT("defense") && Offer.Kind == TEXT("item") ? 220 : 100;
	}
}

void AWS2GameMode::TickCampaignProof()
{
	static const bool bRequested = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignproof"));
	if (bRequested && bRunStarted && HasFinishedRun())
	{
		WriteWeaponStats(Crowd, PlayerPawn, TEXT("END"));
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF END wave=%d hp=%.2f time=%.3f"),
			Director ? Director->GetWave() : 0, PlayerPawn ? PlayerPawn->Hp : 0.f,
			GetWorld()->GetTimeSeconds()));
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		return;
	}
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
	// Proof harness: during a boss wave, aim at the boss; ranged strategies may
	// clear an add that is about to touch them first.
	PlayerPawn->SetProofBossFocus(Crowd && Crowd->HasBossAlive(), CampaignProofStrategy() != TEXT("melee"));

	if (!bCampaignProofLoadoutApplied)
	{
		bCampaignProofLoadoutApplied = true;
		if (UWS2WeaponComponent* Primary = PlayerPawn->GetWeapon())
		{
			if (!CampaignProofWeapon.IsEmpty())
			{
				int32 Tier = CampaignProofWeaponTier;
				if (Tier < 0 && Primary->GetDef())
				{
					Tier = Primary->GetDef()->Tiers.Num() - 1;
				}
				Primary->SetWeapon(CampaignProofWeapon, FMath::Max(0, Tier));
			}
		}
		if (UWS2WeaponComponent* Primary = PlayerPawn->GetWeapon())
		{
			Primary->ResetProofRandomStream();
		}
		if (Crowd)
		{
			Crowd->ResetWeaponProofStats();
			Crowd->ResetProofRandomStream();
		}
		CampaignProofMovementEpoch = GetWorld()->GetTimeSeconds();
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF LOADOUT weapon=%s tier=%d fixed=%d deterministic=%d strategy=%s"),
			PlayerPawn->GetWeapon() ? *PlayerPawn->GetWeapon()->GetWeaponId() : TEXT("none"),
			PlayerPawn->GetWeapon() ? PlayerPawn->GetWeapon()->GetTier() : -1,
			bCampaignProofFixedLoadout ? 1 : 0, bCampaignProofDeterministic ? 1 : 0, *CampaignProofStrategy()));
	}

	static const bool bMove = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignproofmove"));
	static const bool bEvade = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignproofevade"));
	static const bool bFire = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignprooffire"));
	static const bool bNoBuy = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignproofnobuy"));
	static const double EvadeDelay = [] {
		double Value = 0.0;
		FParse::Value(FCommandLine::Get(), TEXT("ws2campaignproofevadedelay="), Value);
		return FMath::Clamp(Value, 0.0, 1.5);
	}();
	static const int32 LastWave = [] {
		int32 Value = 0;
		FParse::Value(FCommandLine::Get(), TEXT("ws2campaignproofwaves="), Value);
		return FMath::Max(0, Value);
	}();
	const double Now = GetWorld()->GetTimeSeconds();

	const int32 CurrentWave = Director->GetWave();
	if (CampaignProofObservedWave != CurrentWave)
	{
		if (CampaignProofObservedWave > 0)
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF WAVE END wave=%d time=%.3f hp=%.2f maxhp=%.2f damage=%.2f"),
				CampaignProofObservedWave, Now, PlayerPawn->Hp, PlayerPawn->MaxHp,
				PlayerPawn->GetTotalDamageTaken() - CampaignProofDamageAtWaveStart));
			WriteWeaponStats(Crowd, PlayerPawn, TEXT("WAVE_END"));
		}
		CampaignProofObservedWave = CurrentWave;
		CampaignProofDamageAtWaveStart = PlayerPawn->GetTotalDamageTaken();
	}
	if (CurrentWave > 0 && Director->IsWaveActive() && CampaignProofWaveStartLogged != CurrentWave)
	{
		CampaignProofWaveStartLogged = CurrentWave;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF WAVE START wave=%d time=%.3f hp=%.2f maxhp=%.2f"),
			CurrentWave, Now, PlayerPawn->Hp, PlayerPawn->MaxHp));
	}

	if (LastWave > 0 && Director->GetWave() >= LastWave && !Director->IsWaveActive())
	{
		static bool bCompleteLogged = false;
		if (!bCompleteLogged)
		{
			bCompleteLogged = true;
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF WAVE END wave=%d time=%.3f hp=%.2f maxhp=%.2f damage=%.2f"),
				CurrentWave, Now, PlayerPawn->Hp, PlayerPawn->MaxHp,
				PlayerPawn->GetTotalDamageTaken() - CampaignProofDamageAtWaveStart));
			WriteWeaponStats(Crowd, PlayerPawn, TEXT("COMPLETE"));
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF COMPLETE wave=%d hp=%.2f time=%.3f"),
				CurrentWave, PlayerPawn->Hp, Now));
		}
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		return;
	}
	if (!bCampaignProofAnnounced)
	{
		bCampaignProofAnnounced = true;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF START arena=%s wave=%d move=%d invulnerable=%d nobuy=%d delay=%.2f last=%d hp=%.2f time=%.3f"),
			*Arena->GetDef().Id, Director->GetWave(), bMove ? 1 : 0,
			PlayerPawn->bInvulnerable ? 1 : 0, bNoBuy ? 1 : 0, EvadeDelay, LastWave,
			PlayerPawn->Hp, Now));
		if (bMove && bEvade)
		{
			WS2PackageTrace::Write(TEXT("CAMPAIGN PROOF CONTROL evade=visible_melee"));
		}
		if (bFire)
		{
			WS2PackageTrace::Write(TEXT("CAMPAIGN PROOF CONTROL fire=proof_once"));
		}
	}

	if (!bShopOpen)
	{
		if (bFire)
		{
			// Proof control: fire the real weapon, projectile and effect code at a
			// readable cadence. FireProofOnce bypasses only the input gate.
			static double LastProofFireAt = -1.0;
			static int32 ProofFireCount = 0;
			if (Now - LastProofFireAt >= 0.35)
			{
				LastProofFireAt = Now;
				if (UWS2WeaponComponent* ProofWeapon = PlayerPawn->GetWeapon())
				{
					if (ProofWeapon->FireProofOnce())
					{
						++ProofFireCount;
						if (ProofFireCount <= 3 || ProofFireCount % 20 == 0)
						{
							WS2PackageTrace::Write(FString::Printf(
								TEXT("CAMPAIGN PROOF FIRE count=%d weapon=%s tier=%d time=%.3f"),
								ProofFireCount, *ProofWeapon->GetWeaponId(), ProofWeapon->GetTier(), Now));
						}
					}
				}
			}
		}
		if (bMove)
		{
			// Follow the open centre of the promenade through the same axes as player input.
			const double Angle = (Now - (CampaignProofMovementEpoch >= 0.0 ? CampaignProofMovementEpoch : 0.0)) * 0.92;
			// A melee build circles the living boss itself so its weapon stays in
			// reach wherever the boss stands; normal waves keep the shared ring.
			// Harness movement only, no game rule.
			const bool bMeleeBoss = CampaignProofStrategy() == TEXT("melee") && Crowd->HasBossAlive();
			FVector2D OrbitCenter = Arena->GetCenter();
			FVector2D BossPos = FVector2D::ZeroVector;
			if (bMeleeBoss && Crowd->FindAliveBossInReach(OrbitCenter, 100000.f, BossPos))
			{
				OrbitCenter = BossPos;
			}
			const double OrbitRadius = bMeleeBoss ? 150.0 : 182.0;
			FVector2D Target = OrbitCenter + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * OrbitRadius;
			Arena->ResolveCircle(Target, PlayerPawn->GetRadius() + 10.f);
			const FVector2D At = PlayerPawn->GetArenaPos();
			FVector2D Intent = (Target - At).GetClampedToMaxSize(64.0) / 64.0;
			FCampaignEvade Evade;
			const int32 Wave = Director->GetWave();

			// A late input fires at its due time even if the melee attack has
			// already resolved. The hit lands, then the dash still starts.
			if (CampaignProofPendingEvadeSerial >= 0 && Now >= CampaignProofPendingEvadeAt)
			{
				Controller->RequestEvade();
				WS2PackageTrace::Write(FString::Printf(
					TEXT("CAMPAIGN PROOF EVADE INPUT wave=%d serial=%d kind=%d clear=0.00 dx=%.3f dy=%.3f hp=%.2f time=%.3f remaining=%.3f late=1"),
					Wave, CampaignProofPendingEvadeSerial, CampaignProofPendingEvadeKind,
					CampaignProofPendingEvadeHeading.X, CampaignProofPendingEvadeHeading.Y,
					PlayerPawn->Hp, Now, CampaignProofPendingEvadeResolveAt - Now));
				CampaignProofPendingEvadeSerial = -1;
				CampaignProofPendingEvadeAt = -1.0;
			}

			if (bEvade && CampaignProofPendingEvadeSerial < 0 && IsValid(Crowd) && Director->IsWaveActive() &&
				!PlayerPawn->IsEvading() && PlayerPawn->GetEvadeCooldownLeft() <= 0.f)
			{
				Evade = ChooseMeleeEvade(*Arena, *Crowd, *Controller, At, PlayerPawn->GetRadius(), Intent, Now);
				if (Evade.Cue)
				{
					Intent = Evade.Heading;
					if (CampaignProofDangerWave != Wave)
					{
						CampaignProofDangerWave = Wave;
						int32 SafePaths = 0;
						for (int32 Index = 0; Index < 16; ++Index)
						{
							const double SampleAngle = 2.0 * PI * Index / 16.0;
							const FVector2D Direction(FMath::Cos(SampleAngle), FMath::Sin(SampleAngle));
							const double Clear = WS2EvadePath::ClearDistance(*Arena, At, Direction,
								PreferredEvadeTravel, PlayerPawn->GetRadius());
							if (Clear >= MinimumEvadeTravel && !WS2EnemyMelee::Contains(
								Evade.Cue->Start, Evade.Cue->End, Evade.Cue->HalfWidth,
								At + Direction * MinimumEvadeTravel, PlayerPawn->GetRadius()))
							{
								++SafePaths;
							}
						}
						WS2PackageTrace::Write(FString::Printf(
							TEXT("CAMPAIGN PROOF DANGER wave=%d time=%.3f serial=%d kind=%d remaining=%.3f safe_paths=%d chosen_clear=%.2f hp=%.2f"),
							Wave, Now, Evade.Cue->Serial, static_cast<int32>(Evade.Cue->Kind),
							Evade.Cue->ResolveAt - Now, SafePaths, Evade.ClearTravel, PlayerPawn->Hp));
					}
					if (EvadeDelay <= 0.0)
					{
						Controller->RequestEvade();
						WS2PackageTrace::Write(FString::Printf(
							TEXT("CAMPAIGN PROOF EVADE INPUT wave=%d serial=%d kind=%d clear=%.2f dx=%.3f dy=%.3f hp=%.2f time=%.3f remaining=%.3f late=0"),
							Wave, Evade.Cue->Serial, static_cast<int32>(Evade.Cue->Kind), Evade.ClearTravel,
							Evade.Heading.X, Evade.Heading.Y, PlayerPawn->Hp, Now, Evade.Cue->ResolveAt - Now));
					}
					else
					{
						CampaignProofPendingEvadeSerial = Evade.Cue->Serial;
						CampaignProofPendingEvadeKind = static_cast<int32>(Evade.Cue->Kind);
						CampaignProofPendingEvadeAt = Now + EvadeDelay;
						CampaignProofPendingEvadeResolveAt = Evade.Cue->ResolveAt;
						CampaignProofPendingEvadeHeading = Evade.Heading;
					}
				}
			}
			const FVector2D Screen = AWS2ArenaCamera::WorldToScreenMovement(Intent);
			PlayerPawn->MoveForward(static_cast<float>(Screen.Y));
			PlayerPawn->MoveRight(static_cast<float>(Screen.X));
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
	// The balance comparison keeps the starter loadout: paid offers are skipped.
	// Free level-up rewards still resolve, otherwise the next wave blocks.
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
			const FString Strategy = CampaignProofStrategy();
			if ((bNoBuy && !bReward) ||
				!Offer.bAvailable || Offer.Revision != CampaignProofShopRevision || Offer.Cost < 0 ||
				Offer.Cost > Before || Tried.Contains(Index) ||
				(Offer.Kind == TEXT("weapon") &&
					(!PlayerPawn->CanBuyWeapon(Offer.Id, Offer.Tier) ||
						(!bReward && !IsStrategyWeaponAllowed(Strategy, Offer.Id)))))
			{
				continue;
			}

			const int32 Score = CardPriority(Offer, bNeedsSustain, Strategy);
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
