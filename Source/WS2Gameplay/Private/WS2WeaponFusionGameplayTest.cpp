#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "WS2Data.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"
#include "WS2WeaponVisualProfile.h"

namespace
{
	enum class EFusionOrder : uint8
	{
		Default,
		ThermoschockForward,
		ThermoschockReverse
	};

	struct FFusionGameplayRecipe
	{
		const TCHAR* RecipeId;
		const TCHAR* RecipeName;
		const TCHAR* BaseId;
		const TCHAR* DonorA;
		const TCHAR* DonorB;
		const TCHAR* IntermediateRecipe;
		EWS2WeaponStyle Style;
		EFusionOrder Order;
	};

	struct FThermoschockOutcome
	{
		bool bCaptured = false;
		FString RecipeId;
		FString RecipeName;
		FString Element;
		float Damage = 0.f;
		float Burn = 0.f;
		float SlowTime = 0.f;
		float Slow = 0.f;
		float Stun = 0.f;
		int32 Ingredients = 0;
	};

	const TCHAR* OrderLabel(EFusionOrder Order)
	{
		switch (Order)
		{
		case EFusionOrder::ThermoschockForward: return TEXT("forward");
		case EFusionOrder::ThermoschockReverse: return TEXT("reverse");
		default: return TEXT("single");
		}
	}

	struct FTestWorldCleanup
	{
		UWorld* World = nullptr;
		~FTestWorldCleanup()
		{
			if (World)
			{
				World->DestroyWorld(false);
			}
		}
	};

	FVector FusedMeshTipLocal(const FBox& Box)
	{
		const FVector Size = Box.GetSize();
		FVector Tip = FVector::ZeroVector;
		if (Size.X >= Size.Y && Size.X >= Size.Z)
		{
			Tip.X = Box.Max.X;
		}
		else if (Size.Z >= Size.Y)
		{
			Tip.Z = Box.Max.Z;
		}
		else
		{
			Tip.Y = Box.Max.Y;
		}
		return Tip;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2FusionGameplayTest,
	"WS2.Mutator.WeaponFusion.GameplayPath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2FusionGameplayTest::RunTest(const FString&)
{
	// Every named recipe goes through the real shop fusion transaction and a
	// late recipe update. Thermoschock needs two sequential shop fusions so
	// the specific second-stage recipe wins over the intermediate Glutpfeile.
	const FFusionGameplayRecipe Recipes[] = {
		{ TEXT("dart_frost"), TEXT("Frostpfeile"), TEXT("dart"), TEXT("frost"), nullptr, nullptr,
			EWS2WeaponStyle::Frost, EFusionOrder::Default },
		{ TEXT("wasser_tesla"), TEXT("Gewitterstrahl"), TEXT("loeschwasser"), TEXT("tesla"), nullptr, nullptr,
			EWS2WeaponStyle::Storm, EFusionOrder::Default },
		{ TEXT("schrot_frost"), TEXT("Eisschrot"), TEXT("shotgun"), TEXT("frost"), nullptr, nullptr,
			EWS2WeaponStyle::Frost, EFusionOrder::Default },
		{ TEXT("dart_thermoschock"), TEXT("Thermoschock-Darts"), TEXT("dart"), TEXT("flamer"), TEXT("frost"),
			TEXT("dart_glut"), EWS2WeaponStyle::Ember, EFusionOrder::ThermoschockForward },
		{ TEXT("dart_glut"), TEXT("Glutpfeile"), TEXT("dart"), TEXT("flamer"), nullptr, nullptr,
			EWS2WeaponStyle::Ember, EFusionOrder::Default },
		{ TEXT("dart_thermoschock"), TEXT("Thermoschock-Darts"), TEXT("dart"), TEXT("frost"), TEXT("flamer"),
			TEXT("dart_frost"), EWS2WeaponStyle::Ember, EFusionOrder::ThermoschockReverse },
	};
	if (!TestTrue(TEXT("game data loads"), WS2::FDatabase::Get().EnsureLoaded()))
	{
		return false;
	}

	bool bAllPassed = true;
	const auto Check = [this, &bAllPassed](bool bCondition, const FString& What)
	{
		TestTrue(*What, bCondition);
		if (!bCondition)
		{
			bAllPassed = false;
		}
		return bCondition;
	};
	FThermoschockOutcome ThermoschockOutcomes[2];
	for (const FFusionGameplayRecipe& Case : Recipes)
	{
		const FString Prefix = FString(Case.RecipeId) + TEXT(": ");

		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		if (!Check(World != nullptr, Prefix + TEXT("test world is created")))
		{
			continue;
		}
		FTestWorldCleanup WorldCleanup{ World };
		UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
		World->SetGameInstance(GameInstance);
		World->GetWorldSettings()->DefaultGameMode = AWS2GameMode::StaticClass();
		World->SetGameMode(FURL());
		AWS2GameMode* Mode = World->GetAuthGameMode<AWS2GameMode>();
		AWS2GameState* Net = World->SpawnActor<AWS2GameState>();
		AWS2PlayerController* PC = World->SpawnActor<AWS2PlayerController>();
		AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator);
		AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
		AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
		const WS2::FArenaDef* ArenaDef = WS2::FDatabase::Get().FindArena(TEXT("innenstadt"));
		if (!Check(Mode && Net && PC && Pawn && Arena && Crowd && ArenaDef,
			Prefix + TEXT("game mode, state, controller, pawn, arena and crowd exist")))
		{
			continue;
		}
		Arena->Configure(*ArenaDef);
		Crowd->Init(Arena, Pawn, Mode);
		for (UWS2WeaponComponent* Slot : Pawn->Weapons)
		{
			if (Slot)
			{
				Slot->OwnerPawn = Pawn;
				Slot->GameMode = Mode;
				Slot->SetAutoFireEnabled(false);
			}
		}

		PC->Possess(Pawn);
		Pawn->HeroId = TEXT("sylvia");
		Pawn->ApplyHeroStats(TEXT("sylvia"));
		Pawn->BuildVisual();
		Mode->NetState = Net;
		Mode->Crowd = Crowd;
		Mode->Arena = Arena;
		Mode->PlayerPawn = Pawn;
		Mode->PlayerPawns = { Pawn };
		Mode->ControllerPawns.Add(PC, Pawn);
		Mode->bWorldReady = true;
		Mode->Director = NewObject<UWS2WaveDirector>(Mode);
		Mode->AddInstanceComponent(Mode->Director);
		Mode->State.Materials = Mode->StartingMaterials;
		Mode->bWeaponFusionEnabled = true;
		Mode->StartRun();
		Mode->OpenShop(false);
		if (!Check(Mode->IsShopOpen(), Prefix + TEXT("real shop is open")))
		{
			continue;
		}

		// Real inventory transaction: the starter dart is already in slot 0;
		// ingredient purchases use AddOrUpgradeWeapon, the same call PickShop
		// uses for weapon offers. Find the base and donors by id.
		UWS2WeaponComponent* Base = nullptr;
		for (UWS2WeaponComponent* Slot : Pawn->Weapons)
		{
			if (Slot && Slot->GetWeaponId() == Case.BaseId)
			{
				Base = Slot;
				break;
			}
		}
		if (!Base)
		{
			Base = Pawn->AddOrUpgradeWeapon(Case.BaseId, 0);
		}
		UWS2WeaponComponent* DonorA = Pawn->AddOrUpgradeWeapon(Case.DonorA, 0);
		UWS2WeaponComponent* DonorB = Case.DonorB ? Pawn->AddOrUpgradeWeapon(Case.DonorB, 0) : nullptr;
		if (!Check(Base && DonorA && (!Case.DonorB || DonorB),
			FString::Printf(TEXT("%sbase %s and donors are equipped"), *Prefix, Case.BaseId)))
		{
			continue;
		}

		const int32 BaseSlot = Pawn->GetWeaponSlot(Base);
		const int32 DonorASlot = Pawn->GetWeaponSlot(DonorA);
		const int32 DonorBSlot = DonorB ? Pawn->GetWeaponSlot(DonorB) : INDEX_NONE;
		const bool bSlotsValid = BaseSlot != INDEX_NONE && DonorASlot != INDEX_NONE
			&& (!Case.DonorB || DonorBSlot != INDEX_NONE)
			&& BaseSlot != DonorASlot && BaseSlot != DonorBSlot && DonorASlot != DonorBSlot;
		if (!Check(bSlotsValid, Prefix + TEXT("ingredients occupy distinct slots")))
		{
			continue;
		}
		Pawn->PresentWeaponId(Case.BaseId, BaseSlot);

		// Real shop fusion path, not a direct donor write. Each step refreshes
		// the shop revision and consumes the donor through FuseShopWeapons.
		const int32 FusionSteps = Case.DonorB ? 2 : 1;
		bool bFusionPathOk = true;
		for (int32 Step = 0; Step < FusionSteps; ++Step)
		{
			const int32 SourceSlot = Step == 0 ? DonorASlot : DonorBSlot;
			const int32 Revision = Mode->PersonalShops.FindChecked(Pawn).Revision;
			if (!Check(Mode->FuseShopWeapons(BaseSlot, SourceSlot, Pawn, Revision),
				FString::Printf(TEXT("%sshop fusion step %d succeeds"), *Prefix, Step + 1)))
			{
				bFusionPathOk = false;
				break;
			}
			const TCHAR* ExpectedRecipe = Step + 1 == FusionSteps ? Case.RecipeId : Case.IntermediateRecipe;
			const FName StepRecipe = Pawn->CarriedFusionRecipeIds.IsValidIndex(BaseSlot)
				? Pawn->CarriedFusionRecipeIds[BaseSlot] : NAME_None;
			Check(StepRecipe == FName(ExpectedRecipe),
				FString::Printf(TEXT("%sshop fusion step %d produces %s"), *Prefix, Step + 1, ExpectedRecipe));
			Check(Pawn->CarriedWeaponIds.IsValidIndex(BaseSlot)
				&& Pawn->CarriedWeaponIds[BaseSlot] == FName(Case.BaseId),
				FString::Printf(TEXT("%sshop fusion step %d keeps the base in its slot"), *Prefix, Step + 1));
			Check(Pawn->CarriedWeaponIds.IsValidIndex(SourceSlot) && Pawn->CarriedWeaponIds[SourceSlot].IsNone(),
				FString::Printf(TEXT("%sshop fusion step %d consumes the donor slot"), *Prefix, Step + 1));
		}
		if (!bFusionPathOk)
		{
			continue;
		}

		const FName Recipe = Pawn->CarriedFusionRecipeIds.IsValidIndex(BaseSlot)
			? Pawn->CarriedFusionRecipeIds[BaseSlot] : NAME_None;
		if (!Check(Recipe == FName(Case.RecipeId),
			FString::Printf(TEXT("%sreal fusion produced %s"), *Prefix, Case.RecipeId)))
		{
			continue;
		}
		const FWS2ShopWeaponSlot ShopSlot = Pawn->DescribeShopWeaponSlot(BaseSlot);
		Check(ShopSlot.RecipeName == FString(Case.RecipeName),
			FString::Printf(TEXT("%sshop labels the slot %s"), *Prefix, Case.RecipeName));
		Check(ShopSlot.FusionIngredientCount == FusionSteps + 1,
			FString::Printf(TEXT("%sshop slot records %d ingredients"), *Prefix, FusionSteps + 1));
		if (Case.Order == EFusionOrder::ThermoschockForward || Case.Order == EFusionOrder::ThermoschockReverse)
		{
			FThermoschockOutcome& Outcome = ThermoschockOutcomes[Case.Order == EFusionOrder::ThermoschockForward ? 0 : 1];
			const WS2::FWeaponTier Effective = Base->GetEffectiveTier();
			Outcome.bCaptured = true;
			Outcome.RecipeId = Recipe.ToString();
			Outcome.RecipeName = ShopSlot.RecipeName;
			Outcome.Element = Effective.Element;
			Outcome.Damage = Effective.Damage;
			Outcome.Burn = Effective.Burn;
			Outcome.SlowTime = Effective.SlowTime;
			Outcome.Slow = Effective.Slow;
			Outcome.Stun = Effective.Stun;
			Outcome.Ingredients = ShopSlot.FusionIngredientCount;
		}

		// The fused weapon exists and is usable before its recipe arrives. This
		// is the separate-replication order: weapon ids first, recipe ids later.
		Pawn->CarriedFusionRecipeIds[BaseSlot] = NAME_None;
		Pawn->UpdateWeaponPresentation();
		UStaticMesh* StarterMesh = LoadObject<UStaticMesh>(nullptr,
			*WS2WeaponVisual::StarterMeshPath(WS2WeaponVisual::ModelId(Case.BaseId, Case.Style)));
		if (!Check(StarterMesh != nullptr, Prefix + TEXT("starter mesh asset exists")))
		{
			continue;
		}
		Check(Pawn->HeldWeapon->GetStaticMesh() == StarterMesh,
			Prefix + TEXT("held model is the starter mesh before the recipe arrives"));
		Check(Pawn->CarriedWeapons.IsValidIndex(BaseSlot)
			&& Pawn->CarriedWeapons[BaseSlot]->GetStaticMesh() == StarterMesh,
			Prefix + TEXT("slot model is the starter mesh before the recipe arrives"));
		Check(Pawn->LoadedCarriedFusionRecipeIds.IsValidIndex(BaseSlot)
			&& Pawn->LoadedCarriedFusionRecipeIds[BaseSlot].IsNone(),
			Prefix + TEXT("slot cache has no recipe yet"));
		Check(Pawn->LoadedWeaponLook == FName(Case.BaseId),
			Prefix + TEXT("held cache key has no recipe yet"));
		const TOptional<FVector> EarlyMuzzle = Pawn->GetRenderedWeaponEmitter(Case.BaseId, Case.Style, BaseSlot);
		Check(EarlyMuzzle.IsSet(), Prefix + TEXT("weapon is usable before the recipe arrives"));

		// Late recipe delivery: only the recipe changes, the weapon id stays.
		Pawn->CarriedFusionRecipeIds[BaseSlot] = Recipe;
		Pawn->UpdateWeaponPresentation();
		UStaticMesh* FusedMesh = LoadObject<UStaticMesh>(nullptr, *WS2WeaponVisual::FusedMeshPath(Case.RecipeId));
		if (!Check(FusedMesh != nullptr, Prefix + TEXT("fused mesh asset exists")))
		{
			continue;
		}
		Check(Pawn->HeldWeapon->GetStaticMesh() == FusedMesh,
			Prefix + TEXT("held model is the fused mesh after the late recipe"));
		Check(Pawn->CarriedWeapons.IsValidIndex(BaseSlot)
			&& Pawn->CarriedWeapons[BaseSlot]->GetStaticMesh() == FusedMesh,
			Prefix + TEXT("slot model is the fused mesh after the late recipe"));
		Check(Pawn->LoadedCarriedFusionRecipeIds.IsValidIndex(BaseSlot)
			&& Pawn->LoadedCarriedFusionRecipeIds[BaseSlot] == Recipe,
			Prefix + TEXT("slot cache stores the late recipe"));
		const FName ExpectedLook(*(FString(Case.BaseId) + TEXT("|") + Case.RecipeId));
		Check(Pawn->LoadedWeaponLook == ExpectedLook,
			Prefix + TEXT("held cache key is id|recipe"));

		const TOptional<FVector> LateMuzzle = Pawn->GetRenderedWeaponEmitter(Case.BaseId, Case.Style, BaseSlot);
		if (!Check(LateMuzzle.IsSet(), Prefix + TEXT("rendered muzzle exists after the late recipe")))
		{
			continue;
		}
		const FBox Box = FusedMesh->GetBoundingBox();
		if (!Check(Box.IsValid != 0, Prefix + TEXT("fused mesh bounds are valid")))
		{
			continue;
		}
		const FVector ExpectedLocal = FusedMeshTipLocal(Box);
		const FVector ExpectedWorld = Pawn->HeldWeapon->GetComponentTransform().TransformPosition(ExpectedLocal);
		Check(FVector::Dist(LateMuzzle.GetValue(), ExpectedWorld) < 0.1,
			FString::Printf(TEXT("%srendered muzzle sits at the fused mesh tip (delta %.3f)"),
				*Prefix, FVector::Dist(LateMuzzle.GetValue(), ExpectedWorld)));
		Check(EarlyMuzzle.IsSet() && FVector::Dist(LateMuzzle.GetValue(), EarlyMuzzle.GetValue()) > 1.0,
			FString::Printf(TEXT("%smuzzle differs from the starter tip (delta %.3f)"), *Prefix,
				EarlyMuzzle.IsSet() ? FVector::Dist(LateMuzzle.GetValue(), EarlyMuzzle.GetValue()) : -1.0));
		Check(Pawn->GetRenderedWeaponComponent(Case.BaseId, BaseSlot) == Pawn->HeldWeapon,
			Prefix + TEXT("rendered component is the held fused slot"));
		const TOptional<FVector> DefaultSlotMuzzle = Pawn->GetRenderedWeaponEmitter(Case.BaseId, Case.Style);
		Check(DefaultSlotMuzzle.IsSet() && FVector::Dist(DefaultSlotMuzzle.GetValue(), ExpectedWorld) < 0.1,
			Prefix + TEXT("default held-slot lookup uses the same fused tip"));

		const FVector WorldMuzzle = Pawn->GetWeaponEmitterWorld(Case.BaseId, FVector2D(1.0, 0.0),
			Case.Style, BaseSlot);
		Check(FVector::Dist(WorldMuzzle, ExpectedWorld) < 0.1,
			FString::Printf(TEXT("%sauthoritative muzzle uses the fused tip (delta %.3f)"),
				*Prefix, FVector::Dist(WorldMuzzle, ExpectedWorld)));
		Check(FVector::Dist(WorldMuzzle, LateMuzzle.GetValue()) < 0.1,
			Prefix + TEXT("rendered and authoritative muzzles agree"));

		// Non-held ring slot: presenting another weapon must keep the fused
		// slot model and resolve the muzzle from that slot's own transform.
		int32 OtherSlot = INDEX_NONE;
		for (int32 Slot = 0; Slot < Pawn->CarriedWeaponIds.Num(); ++Slot)
		{
			if (Slot != BaseSlot && !Pawn->CarriedWeaponIds[Slot].IsNone())
			{
				OtherSlot = Slot;
				break;
			}
		}
		if (OtherSlot == INDEX_NONE)
		{
			UWS2WeaponComponent* Other = Pawn->AddOrUpgradeWeapon(TEXT("pistol"), 0);
			OtherSlot = Pawn->GetWeaponSlot(Other);
		}
		if (Check(OtherSlot != INDEX_NONE && Pawn->CarriedWeaponIds.IsValidIndex(OtherSlot),
			Prefix + TEXT("another weapon can be presented while the fusion stays in the ring")))
		{
			Pawn->PresentWeaponId(Pawn->CarriedWeaponIds[OtherSlot].ToString(), OtherSlot);
			Pawn->UpdateWeaponPresentation();
			const UStaticMeshComponent* SlotComponent = Pawn->GetRenderedWeaponComponent(Case.BaseId, BaseSlot);
			const UStaticMeshComponent* ExpectedSlotComponent = Pawn->CarriedWeapons.IsValidIndex(BaseSlot)
				? Pawn->CarriedWeapons[BaseSlot].Get() : nullptr;
			Check(SlotComponent == ExpectedSlotComponent,
				Prefix + TEXT("non-held slot component serves the fused slot"));
			const TOptional<FVector> RingMuzzle = Pawn->GetRenderedWeaponEmitter(Case.BaseId, Case.Style, BaseSlot);
			const FVector RingTipWorld = SlotComponent
				? SlotComponent->GetComponentTransform().TransformPosition(ExpectedLocal) : FVector::ZeroVector;
			Check(RingMuzzle.IsSet() && FVector::Dist(RingMuzzle.GetValue(), RingTipWorld) < 0.1,
				FString::Printf(TEXT("%snon-held ring muzzle sits at the fused slot mesh tip (delta %.3f)"),
					*Prefix, RingMuzzle.IsSet() ? FVector::Dist(RingMuzzle.GetValue(), RingTipWorld) : -1.0));
			UE_LOG(LogTemp, Display,
				TEXT("FUSION GAMEPLAY RING recipe=%s order=%s mesh_tip=(%.2f,%.2f,%.2f) ring_muzzle=(%.2f,%.2f,%.2f) delta=%.3f"),
				Case.RecipeId, OrderLabel(Case.Order), RingTipWorld.X, RingTipWorld.Y, RingTipWorld.Z,
				RingMuzzle.IsSet() ? RingMuzzle.GetValue().X : 0.f,
				RingMuzzle.IsSet() ? RingMuzzle.GetValue().Y : 0.f,
				RingMuzzle.IsSet() ? RingMuzzle.GetValue().Z : 0.f,
				RingMuzzle.IsSet() ? FVector::Dist(RingMuzzle.GetValue(), RingTipWorld) : -1.f);
		}

		// Duplicate ids must not appear; the purchase path reuses the existing slot.
		const auto BaseCount = [Pawn, &Case]()
		{
			return Pawn->CarriedWeaponIds.FilterByPredicate(
				[&Case](const FName& Id) { return Id == FName(Case.BaseId); }).Num();
		};
		Check(BaseCount() == 1, Prefix + TEXT("one base slot after fusion"));
		Check(Pawn->AddOrUpgradeWeapon(Case.BaseId, 0) == nullptr,
			Prefix + TEXT("duplicate purchase is blocked"));
		Check(BaseCount() == 1, Prefix + TEXT("still one base slot after duplicate purchase"));
		Check(Pawn->GetWeaponPurchaseBlock(Case.BaseId, 0) == EWS2WeaponPurchaseBlock::AlreadyEquipped,
			Prefix + TEXT("duplicate purchase is reported as already equipped"));

		// Real shot from the ring-carried fusion. The fire path promotes the
		// firing slot to the presented weapon; the effect must still leave the
		// measured tip of the fused mesh that the player sees.
		const bool bStartedInRing = Pawn->GetPresentedWeaponId() != Case.BaseId
			&& Pawn->CarriedWeapons.IsValidIndex(BaseSlot)
			&& Pawn->CarriedWeapons[BaseSlot]
			&& Pawn->CarriedWeapons[BaseSlot]->GetStaticMesh() == FusedMesh
			&& Pawn->LoadedCarriedFusionRecipeIds.IsValidIndex(BaseSlot)
			&& Pawn->LoadedCarriedFusionRecipeIds[BaseSlot] == Recipe;
		Check(bStartedInRing, Prefix + TEXT("fused weapon starts the real shot from the ring"));
		Crowd->ClearCombatFxForProof();
		Crowd->PlaceProofTargetInFront(Pawn->GetArenaPos(), FVector2D(1.0, 0.0), 260.f);
		Base->SetAutoFireEnabled(false);
		if (!Check(Base->FireProofOnce(), Prefix + TEXT("real FireProofOnce shot fires")))
		{
			continue;
		}
		Check(Pawn->WeaponFireView.WeaponSlot == BaseSlot,
			Prefix + TEXT("real shot presents the fused slot"));
		if (!Check(Pawn->HeldWeapon && Pawn->HeldWeapon->GetStaticMesh() == FusedMesh,
			Prefix + TEXT("firing component is the fused mesh after the ring start")))
		{
			continue;
		}
		const FVector ShotTipWorld = Pawn->HeldWeapon->GetComponentTransform().TransformPosition(ExpectedLocal);
		const FString Kind = Base->GetDef() ? Base->GetDef()->Kind : FString();
		const bool bDartShot = FString(Case.BaseId) == TEXT("dart");
		FVector EffectOrigin = FVector::ZeroVector;
		float EffectDelta = -1.f;
		int32 EffectProjectiles = 0;
		float MuzzleFxDelta = -1.f;
		float StreamDelta = -1.f;
		bool bEffectFound = false;
		if (Kind == TEXT("stream"))
		{
			const FWS2WeaponFx* Stream = nullptr;
			for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
			{
				if (Fx.WaterHoseSeconds > 0.f && Fx.WaterHoseOwner == Pawn && Fx.WaterHoseSlot == BaseSlot)
				{
					Stream = &Fx;
					break;
				}
			}
			if (Check(Stream != nullptr, Prefix + TEXT("real stream shot emits a water effect for the fused slot")))
			{
				EffectOrigin = FVector(Stream->Start.X, Stream->Start.Y, Stream->StartHeight);
				EffectDelta = FVector::Dist(EffectOrigin, ShotTipWorld);
				StreamDelta = EffectDelta;
				bEffectFound = true;
				Check(Stream->SourceSlot == BaseSlot, Prefix + TEXT("stream effect records the fused slot"));
				Check(Stream->WaterHoseId == FName(Case.BaseId),
					Prefix + TEXT("stream effect records the base weapon"));
				Check(Stream->FusionId == Recipe,
					Prefix + TEXT("stream effect records the fusion recipe"));
				Check(Stream->Style == Case.Style,
					Prefix + TEXT("stream effect renders with the fusion style"));
				Check(EffectDelta < 0.1,
					FString::Printf(TEXT("%sstream effect starts at the fused mesh tip (delta %.3f)"), *Prefix, EffectDelta));
			}
		}
		else
		{
			Check(Crowd->Projectiles.Num() > 0, Prefix + TEXT("real projectile shot spawns a projectile"));
			for (const AWS2Crowd::FProjectile& Projectile : Crowd->Projectiles)
			{
				++EffectProjectiles;
				const FVector View = Crowd->ProjectileViewPosition(Projectile);
				const float Delta = FVector::Dist(View, ShotTipWorld);
				if (!bEffectFound || Delta < EffectDelta)
				{
					bEffectFound = true;
					EffectOrigin = View;
					EffectDelta = Delta;
				}
				Check(Delta < 0.1,
					FString::Printf(TEXT("%sprojectile effect starts at the fused mesh tip (delta %.3f)"), *Prefix, Delta));
				Check(Projectile.Shooter.Get() == Pawn, Prefix + TEXT("projectile belongs to the firing pawn"));
				Check(Projectile.Style == Case.Style, Prefix + TEXT("projectile uses the fusion style"));
				Check(Projectile.FusionId == Recipe, Prefix + TEXT("projectile records the fusion recipe"));
			}
			if (!bDartShot)
			{
				const FWS2WeaponFx* Muzzle = nullptr;
				for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
				{
					if (Fx.Kind == EWS2WeaponFxKind::Muzzle && Fx.SourceSlot == BaseSlot
						&& Fx.WeaponId == FName(Case.BaseId))
					{
						Muzzle = &Fx;
						break;
					}
				}
				if (Check(Muzzle != nullptr, Prefix + TEXT("real projectile shot emits a muzzle effect")))
				{
					const FVector MuzzleWorld(Muzzle->Start.X, Muzzle->Start.Y, Muzzle->StartHeight);
					MuzzleFxDelta = FVector::Dist(MuzzleWorld, ShotTipWorld);
					Check(MuzzleFxDelta < 0.1,
						FString::Printf(TEXT("%smuzzle effect starts at the fused mesh tip (delta %.3f)"), *Prefix, MuzzleFxDelta));
				}
			}
		}
		Check(bEffectFound && EffectDelta >= 0.f && EffectDelta < 0.1,
			Prefix + TEXT("recorded shot effect matches the measured fused mesh tip"));
		UE_LOG(LogTemp, Display,
			TEXT("FUSION GAMEPLAY SHOT recipe=%s base=%s order=%s kind=%s ring_start=%d presented_slot=%d mesh_tip=(%.2f,%.2f,%.2f) effect_origin=(%.2f,%.2f,%.2f) effect_delta=%.3f projectiles=%d muzzle_fx_delta=%.3f stream_delta=%.3f"),
			Case.RecipeId, Case.BaseId, OrderLabel(Case.Order), *Kind, bStartedInRing ? 1 : 0,
			Pawn->WeaponFireView.WeaponSlot, ShotTipWorld.X, ShotTipWorld.Y, ShotTipWorld.Z,
			EffectOrigin.X, EffectOrigin.Y, EffectOrigin.Z, EffectDelta, EffectProjectiles, MuzzleFxDelta, StreamDelta);
	}

	const FThermoschockOutcome& Forward = ThermoschockOutcomes[0];
	const FThermoschockOutcome& Reverse = ThermoschockOutcomes[1];
	const bool bBothOrders = Check(Forward.bCaptured && Reverse.bCaptured,
		TEXT("Thermoschock order: both shop fusion orders completed"));
	bool bSameOutcome = false;
	if (bBothOrders)
	{
		Check(Forward.RecipeId == TEXT("dart_thermoschock") && Reverse.RecipeId == TEXT("dart_thermoschock"),
			TEXT("Thermoschock order: both orders resolve to dart_thermoschock"));
		Check(Forward.RecipeName == Reverse.RecipeName && Forward.RecipeName == TEXT("Thermoschock-Darts"),
			TEXT("Thermoschock order: both orders use the same recipe name"));
		Check(Forward.Ingredients == Reverse.Ingredients && Forward.Ingredients == 3,
			TEXT("Thermoschock order: both orders record three ingredients"));
		Check(Forward.Element == Reverse.Element && Forward.Element == TEXT("fire_ice"),
			TEXT("Thermoschock order: both orders produce the fire_ice element"));
		Check(FMath::IsNearlyEqual(Forward.Damage, Reverse.Damage, 0.001f)
			&& FMath::IsNearlyEqual(Forward.Burn, Reverse.Burn, 0.001f)
			&& FMath::IsNearlyEqual(Forward.SlowTime, Reverse.SlowTime, 0.001f)
			&& FMath::IsNearlyEqual(Forward.Slow, Reverse.Slow, 0.001f)
			&& FMath::IsNearlyEqual(Forward.Stun, Reverse.Stun, 0.001f),
			TEXT("Thermoschock order: both orders produce the same effective tier"));
		bSameOutcome = Forward.RecipeId == Reverse.RecipeId
			&& Forward.RecipeName == Reverse.RecipeName
			&& Forward.Ingredients == Reverse.Ingredients
			&& Forward.Element == Reverse.Element
			&& FMath::IsNearlyEqual(Forward.Damage, Reverse.Damage, 0.001f)
			&& FMath::IsNearlyEqual(Forward.Burn, Reverse.Burn, 0.001f)
			&& FMath::IsNearlyEqual(Forward.SlowTime, Reverse.SlowTime, 0.001f)
			&& FMath::IsNearlyEqual(Forward.Slow, Reverse.Slow, 0.001f)
			&& FMath::IsNearlyEqual(Forward.Stun, Reverse.Stun, 0.001f);
	}
	UE_LOG(LogTemp, Display,
		TEXT("FUSION GAMEPLAY THERMOSCHOCK ORDER forward_recipe=%s reverse_recipe=%s forward_name=%s reverse_name=%s element=%s/%s damage=%.3f/%.3f burn=%.3f/%.3f slow_time=%.3f/%.3f slow=%.3f/%.3f stun=%.3f/%.3f ingredients=%d/%d match=%d"),
		*Forward.RecipeId, *Reverse.RecipeId, *Forward.RecipeName, *Reverse.RecipeName,
		*Forward.Element, *Reverse.Element, Forward.Damage, Reverse.Damage, Forward.Burn, Reverse.Burn,
		Forward.SlowTime, Reverse.SlowTime, Forward.Slow, Reverse.Slow, Forward.Stun, Reverse.Stun,
		Forward.Ingredients, Reverse.Ingredients, bSameOutcome ? 1 : 0);
	return bAllPassed;
}
#endif
