#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2AudioPalette.h"
#include "WS2AudioMix.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2Haptics.h"
#include "WS2Hud.h"
#include "WS2InterfaceStyle.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "Kismet/GameplayStatics.h"
#include "WS2Hud.h"
#include "WS2Progression.h"
#include "WS2RunState.h"
#include "WS2SaveGame.h"
#include "WS2UpgradeFeel.h"
#include "WS2WeaponFusion.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

struct FWS2UpgradeFeelTestAccess
{
	static void EnsureMeshes(AWS2Crowd& Crowd) { Crowd.InitWeaponUpgradeMeshes(); }
	static void Render(AWS2Crowd& Crowd) { Crowd.RenderWeaponUpgrades(); }
	static double Now(AWS2Crowd& Crowd) { return Crowd.WeaponUpgradeNow(); }
	static TArray<FWS2WeaponUpgradeCue>& Cues(AWS2Crowd& Crowd) { return Crowd.WeaponUpgradeCues; }
	static TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Meshes(AWS2Crowd& Crowd)
	{
		return Crowd.WeaponUpgradeMeshes;
	}
};

namespace
{
	struct FUpgradeTestWorldCleanup
	{
		UWorld* World = nullptr;
		~FUpgradeTestWorldCleanup()
		{
			if (World)
			{
				World->DestroyWorld(false);
			}
		}
	};

	struct FReduceFlashGuard
	{
		bool bOriginal = WS2InterfaceStyle::ReduceFlashEnabled();
		~FReduceFlashGuard()
		{
			WS2InterfaceStyle::SetReduceFlashEnabled(bOriginal);
		}
	};

	bool SameColor(const FLinearColor& A, const FLinearColor& B)
	{
		return A.Equals(B, 0.002f);
	}

	bool HasNetProperty(const UClass* Class, const TCHAR* Name)
	{
		if (!Class)
		{
			return false;
		}
		const FProperty* Property = Class->FindPropertyByName(FName(Name));
		return Property && Property->HasAnyPropertyFlags(CPF_Net);
	}

	float MaxInstanceHeight(const TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Meshes)
	{
		float MaxHeight = 0.f;
		for (const UInstancedStaticMeshComponent* Mesh : Meshes)
		{
			if (!Mesh)
			{
				continue;
			}
			const int32 Count = Mesh->GetInstanceCount();
			for (int32 Index = 0; Index < Count; ++Index)
			{
				FTransform Transform;
				if (Mesh->GetInstanceTransform(Index, Transform, true))
				{
					MaxHeight = FMath::Max(MaxHeight, static_cast<float>(Transform.GetScale3D().Z));
				}
			}
		}
		return MaxHeight;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpgradeFeelCatalogTest,
	"WS2.Feel.UpgradeFeel.CatalogAndAudio",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpgradeFeelCatalogTest::RunTest(const FString&)
{
	using namespace WS2UpgradeFeel;
	FString ValidationError;
	TestTrue(*FString::Printf(TEXT("upgrade table validates: %s"), *ValidationError),
		Validate(&ValidationError) && ValidationError.IsEmpty());
	TestEqual(TEXT("five weapon tiers exist"), TierCount, 5);
	TestEqual(TEXT("five named fusion recipes exist"), FusionCount, 5);
	TestEqual(TEXT("tier one style has one pip"), TierStyle(0).Pips, 1);
	TestEqual(TEXT("tier five style has five pips"), TierStyle(4).Pips, 5);
	TestTrue(TEXT("tier accents rise in brightness"), TierStyle(4).PulseScale > TierStyle(0).PulseScale);
	for (int32 Index = 0; Index < FusionCount; ++Index)
	{
		const FFusionStyle& Style = FusionAt(Index);
		TestFalse(TEXT("fusion has an id"), Style.Id.IsEmpty());
		TestFalse(TEXT("fusion has a name"), Style.Name.IsEmpty());
		TestEqual(*FString::Printf(TEXT("fusion lookup maps %s"), *Style.Id),
			FindFusionIndex(Style.Id), Index);
		TestTrue(TEXT("fusion lookup finds the style"), FindFusion(Style.Id) == &Style);
	}
	// Upgrade banners/emblems derive name and accent from the same recipe file.
	FString RecipeText;
	TSharedPtr<FJsonObject> RecipeRoot;
	const TArray<TSharedPtr<FJsonValue>>* RecipeRows = nullptr;
	TestTrue(TEXT("fusion recipe file loads for upgrade feel"),
		FFileHelper::LoadFileToString(RecipeText, *FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/fusion_recipes.json")))
		&& FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(RecipeText), RecipeRoot) && RecipeRoot.IsValid()
		&& RecipeRoot->TryGetArrayField(TEXT("recipes"), RecipeRows) && RecipeRows);
	if (RecipeRows)
	{
		for (const TSharedPtr<FJsonValue>& Value : *RecipeRows)
		{
			const TSharedPtr<FJsonObject> Row = Value.IsValid() ? Value->AsObject() : nullptr;
			if (!Row.IsValid()) continue;
			FString Id;
			FString Name;
			FString TintHex;
			Row->TryGetStringField(TEXT("id"), Id);
			Row->TryGetStringField(TEXT("name"), Name);
			Row->TryGetStringField(TEXT("tint"), TintHex);
			TintHex.RemoveFromStart(TEXT("#"));
			const FFusionStyle* FromData = FindFusion(Id);
			if (!TestNotNull(*FString::Printf(TEXT("upgrade feel has recipe %s"), *Id), FromData)) continue;
			TestEqual(*FString::Printf(TEXT("upgrade feel name %s matches data"), *Id), FromData->Name, Name);
			if (TintHex.Len() == 6)
			{
				const FLinearColor Expected(
					FParse::HexNumber(*TintHex.Mid(0, 2)) / 255.f,
					FParse::HexNumber(*TintHex.Mid(2, 2)) / 255.f,
					FParse::HexNumber(*TintHex.Mid(4, 2)) / 255.f, 1.f);
				TestTrue(*FString::Printf(TEXT("upgrade feel accent %s matches recipe tint"), *Id),
					FromData->Accent.Equals(Expected, 0.001f));
			}
		}
	}

	// Text helpers keep the player-facing wording in one place.
	TestEqual(TEXT("tier upgrade headline"), BuildTierHeadline(TEXT("Dartpfeile"), 0, 1),
		FString(TEXT("STUFENAUFSTIEG · Dartpfeile")));
	TestEqual(TEXT("new weapon headline"), BuildTierHeadline(TEXT("Dartpfeile"), INDEX_NONE, 0),
		FString(TEXT("NEUE WAFFE · Dartpfeile")));
	TestEqual(TEXT("tier transition"), TierTransition(0, 1), FString(TEXT("Stufe 1 auf 2")));
	TestEqual(TEXT("single tier label"), TierTransition(INDEX_NONE, 0), FString(TEXT("Stufe 1")));
	TestEqual(TEXT("fusion headline"), BuildFusionHeadline(TEXT("dart_glut"), TEXT("Glutpfeile")),
		FString(TEXT("FUSION · Glutpfeile")));
	TestEqual(TEXT("unnamed fusion still has a headline"), BuildFusionHeadline(FString(), FString()),
		FString(TEXT("FUSION · Waffen verschmolzen")));
	TestEqual(TEXT("fusion subline names weapon and tier"), BuildFusionSubline(TEXT("Dartpfeile"), 1),
		FString(TEXT("Dartpfeile · Stufe 2")));
	TestEqual(TEXT("weapon badge"), BuildWeaponBadge(1, TEXT("Glutpfeile")),
		FString(TEXT("STUFE 2 · Glutpfeile")));
	TestEqual(TEXT("fusion toast"), BuildFusionToast(TEXT("Glutpfeile"), TEXT("Dartpfeile")),
		FString(TEXT("FUSION · Glutpfeile · Dartpfeile")));
	TestTrue(TEXT("unnamed fusion keeps the legacy toast wording"),
		BuildFusionToast(FString(), TEXT("Dartpfeile")).Contains(TEXT("Waffen verschmolzen")));
	TestEqual(TEXT("pips count"), PipMarks(3).Replace(TEXT(" "), TEXT("")).Len(), 3);

	// Reduced flash lowers the pulse and banner peak without hiding the cue.
	const float FullPulse = PulseEnvelope(0.5f, 1.0f, false);
	const float ReducedPulse = PulseEnvelope(0.5f, 1.0f, true);
	TestTrue(TEXT("pulse peaks at half duration"), FMath::IsNearlyEqual(FullPulse, 1.f, 0.01f));
	TestTrue(TEXT("pulse starts at zero"), PulseEnvelope(0.f, 1.0f, false) <= 0.001f);
	TestTrue(TEXT("pulse ends at zero"), PulseEnvelope(1.f, 1.0f, false) <= 0.001f);
	TestTrue(TEXT("reduced flash keeps a visible pulse"), ReducedPulse > 0.2f && ReducedPulse < 0.5f);
	TestTrue(TEXT("reduced pulse is below full pulse"), ReducedPulse < FullPulse);
	TestTrue(TEXT("full banner is fully opaque in the middle"),
		FMath::IsNearlyEqual(BannerOpacity(0.5f, 1.0f, false), 1.f, 0.01f));
	TestTrue(TEXT("reduced banner is dimmer but visible"),
		BannerOpacity(0.5f, 1.0f, true) > 0.4f && BannerOpacity(0.5f, 1.0f, true) < 0.9f);
	TestTrue(TEXT("expired banner is transparent"), BannerOpacity(0.f, 1.0f, false) <= 0.001f);
	TestTrue(TEXT("fusion accent is selected by recipe"),
		SameColor(AccentForEvent(true, 1, TEXT("dart_glut")), FusionAt(FindFusionIndex(TEXT("dart_glut"))).Accent));
	TestTrue(TEXT("tier accent is selected by tier"),
		SameColor(AccentForEvent(false, 2, FString()), TierStyle(2).Accent));
	TestTrue(TEXT("fusion duration is valid"), DurationForEvent(true, 0, TEXT("wasser_tesla")) > 0.5f);
	TestTrue(TEXT("higher tiers keep their cue visible longer"),
		DurationForEvent(false, 4, FString()) > DurationForEvent(false, 0, FString()));

	// New audio cues are appended after the boss signatures and fully covered.
	const TCHAR* CueNames[] = { TEXT("weapon_tier_up"), TEXT("fusion_complete") };
	const WS2Audio::ESfx SfxList[] = { WS2Audio::ESfx::WeaponTierUp, WS2Audio::ESfx::FusionComplete };
	TArray<TArray<int16>> Takes;
	for (int32 CueIndex = 0; CueIndex < 2; ++CueIndex)
	{
		const WS2Audio::ESfx Sfx = SfxList[CueIndex];
		TestTrue(TEXT("cue is an upgrade cue"), WS2Audio::IsUpgradeCue(Sfx));
		TestFalse(TEXT("cue is not a danger cue"), WS2Audio::IsDangerCue(Sfx));
		TestFalse(TEXT("cue is not a boss signature cue"), WS2Audio::IsBossSignatureCue(Sfx));
		const FString TraceName(WS2Audio::Detail::CueName(Sfx));
		TestEqual(*FString::Printf(TEXT("%s trace name"), CueNames[CueIndex]), TraceName, FString(CueNames[CueIndex]));
		for (int32 Variation = 0; Variation < WS2Audio::Palette::VariationCount; ++Variation)
		{
			TArray<int16> Pcm;
			WS2Audio::Palette::Generate(Sfx, Variation, Pcm);
			int32 Peak = 0;
			for (const int16 Sample : Pcm)
			{
				Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Sample)));
			}
			TestTrue(*FString::Printf(TEXT("%s take %d is audible"), *TraceName, Variation),
				!Pcm.IsEmpty() && Peak >= 512);
			TestTrue(*FString::Printf(TEXT("%s take %d is a short one-shot"), *TraceName, Variation),
				static_cast<float>(Pcm.Num()) / WS2Audio::Palette::SampleRate <= 0.7f);
			TestFalse(*FString::Printf(TEXT("%s take %d is distinct from every other upgrade take"), *TraceName, Variation),
				Takes.Contains(Pcm));
			Takes.Add(MoveTemp(Pcm));
		}
	}

	// Haptics reuse the existing settings gate and pause suppression.
	TestTrue(TEXT("upgrade haptic fires when enabled"),
		WS2Haptics::ShouldFire(WS2Haptics::EEvent::WeaponUpgrade, true, false, 10.0, -1000.0));
	TestFalse(TEXT("upgrade haptic respects disabled"),
		WS2Haptics::ShouldFire(WS2Haptics::EEvent::WeaponUpgrade, false, false, 10.0, -1000.0));
	TestFalse(TEXT("upgrade haptic respects pause"),
		WS2Haptics::ShouldFire(WS2Haptics::EEvent::WeaponUpgrade, true, true, 10.0, -1000.0));
	TestTrue(TEXT("fusion haptic bypasses the shared gap"),
		WS2Haptics::ShouldFire(WS2Haptics::EEvent::Fusion, true, false, 1.01, 1.0));
	TestEqual(TEXT("upgrade haptic duration"), WS2Haptics::DurationMs(WS2Haptics::EEvent::WeaponUpgrade), 45);
	TestEqual(TEXT("fusion haptic duration"), WS2Haptics::DurationMs(WS2Haptics::EEvent::Fusion), 70);
	TestEqual(TEXT("upgrade haptic name"), FString(WS2Haptics::EventName(WS2Haptics::EEvent::WeaponUpgrade)),
		FString(TEXT("weapon_upgrade")));
	TestEqual(TEXT("fusion haptic name"), FString(WS2Haptics::EventName(WS2Haptics::EEvent::Fusion)),
		FString(TEXT("fusion")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpgradeFeelCueTest,
	"WS2.Feel.UpgradeFeel.WorldCueAndReduceFlash",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpgradeFeelCueTest::RunTest(const FString&)
{
	using namespace WS2UpgradeFeel;
	if (!TestTrue(TEXT("database loaded"), WS2::FDatabase::Get().EnsureLoaded()))
	{
		return false;
	}
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	FUpgradeTestWorldCleanup WorldCleanup{ World };
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Player = World->SpawnActor<AWS2PlayerPawn>();
	AWS2GameState* NetState = World->SpawnActor<AWS2GameState>();
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd)
		|| !TestNotNull(TEXT("player"), Player) || !TestNotNull(TEXT("game state"), NetState))
	{
		return false;
	}
	World->SetGameState(NetState);
	FReduceFlashGuard FlashGuard;
	Arena->Blocks.Reset();
	const FVector2D Center = Arena->GetCenter();
	const FVector Origin(Center.X + 140.f, Center.Y - 90.f, 0.f);
	Crowd->Init(Arena, Player, nullptr);
	FWS2UpgradeFeelTestAccess::EnsureMeshes(*Crowd);
	if (!TestTrue(TEXT("upgrade meshes were created"), FWS2UpgradeFeelTestAccess::Meshes(*Crowd).Num() > 0))
	{
		return true;
	}

	Crowd->EmitWeaponUpgradeCue(false, 2, FString(), Origin);
	TArray<FWS2WeaponUpgradeCue>& Cues = FWS2UpgradeFeelTestAccess::Cues(*Crowd);
	if (!TestEqual(TEXT("tier cue was queued"), Cues.Num(), 1))
	{
		return true;
	}
	TestEqual(TEXT("tier cue kind"), static_cast<int32>(Cues[0].Kind), 0);
	TestEqual(TEXT("tier cue tier"), static_cast<int32>(Cues[0].Tier), 2);
	TestEqual(TEXT("tier cue has no fusion index"), static_cast<int32>(Cues[0].FusionIndex), static_cast<int32>(NoFusionIndex));
	TestTrue(TEXT("tier cue origin matches"), FVector::Dist2D(Cues[0].Origin, Origin) < 1.0);
	TestTrue(TEXT("tier cue ends after it starts"), Cues[0].EndsAt > Cues[0].StartedAt);

	// Move the cue to its midpoint so the pulse has full height.
	const double Now = FWS2UpgradeFeelTestAccess::Now(*Crowd);
	const float Half = (Cues[0].EndsAt - Cues[0].StartedAt) * 0.5f;
	Cues[0].StartedAt = static_cast<float>(Now) - Half;
	Cues[0].EndsAt = static_cast<float>(Now) + Half;

	WS2InterfaceStyle::SetReduceFlashEnabled(false);
	FWS2UpgradeFeelTestAccess::Render(*Crowd);
	const float FullHeight = MaxInstanceHeight(FWS2UpgradeFeelTestAccess::Meshes(*Crowd));
	int32 FullInstances = 0;
	for (const UInstancedStaticMeshComponent* Mesh : FWS2UpgradeFeelTestAccess::Meshes(*Crowd))
	{
		FullInstances += Mesh ? Mesh->GetInstanceCount() : 0;
	}
	TestTrue(TEXT("tier cue draws instances"), FullInstances > 0);
	TestTrue(TEXT("tier cue draws upright beams"), FullHeight > 0.6f);

	WS2InterfaceStyle::SetReduceFlashEnabled(true);
	FWS2UpgradeFeelTestAccess::Render(*Crowd);
	const float ReducedHeight = MaxInstanceHeight(FWS2UpgradeFeelTestAccess::Meshes(*Crowd));
	int32 ReducedInstances = 0;
	for (const UInstancedStaticMeshComponent* Mesh : FWS2UpgradeFeelTestAccess::Meshes(*Crowd))
	{
		ReducedInstances += Mesh ? Mesh->GetInstanceCount() : 0;
	}
	TestTrue(TEXT("reduced flash keeps the upgrade cue visible"), ReducedInstances > 0);
	TestTrue(TEXT("reduced flash dims the beams"), ReducedHeight > 0.1f && ReducedHeight < FullHeight * 0.75f);

	// Fusion cues use the recipe's own accent layer and emblem.
	WS2InterfaceStyle::SetReduceFlashEnabled(false);
	Cues.Reset();
	Crowd->EmitWeaponUpgradeCue(true, 1, TEXT("dart_glut"), Origin);
	if (!TestEqual(TEXT("fusion cue was queued"), Cues.Num(), 1))
	{
		return true;
	}
	const int32 FusionIndex = FindFusionIndex(TEXT("dart_glut"));
	TestEqual(TEXT("fusion cue kind"), static_cast<int32>(Cues[0].Kind), 1);
	TestEqual(TEXT("fusion cue recipe index"), static_cast<int32>(Cues[0].FusionIndex), FusionIndex);
	const double FusionNow = FWS2UpgradeFeelTestAccess::Now(*Crowd);
	const float FusionHalf = (Cues[0].EndsAt - Cues[0].StartedAt) * 0.5f;
	Cues[0].StartedAt = static_cast<float>(FusionNow) - FusionHalf;
	Cues[0].EndsAt = static_cast<float>(FusionNow) + FusionHalf;
	FWS2UpgradeFeelTestAccess::Render(*Crowd);
	const auto& Meshes = FWS2UpgradeFeelTestAccess::Meshes(*Crowd);
	const int32 AccentLayer = 1 + TierCount + FusionIndex;
	TestTrue(TEXT("fusion cue accent layer exists"), Meshes.IsValidIndex(AccentLayer));
	if (Meshes.IsValidIndex(AccentLayer) && Meshes[AccentLayer])
	{
		TestTrue(TEXT("fusion cue draws its recipe layer"), Meshes[AccentLayer]->GetInstanceCount() > 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpgradeFeelGameplayTest,
	"WS2.Feel.UpgradeFeel.GameplayPath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpgradeFeelGameplayTest::RunTest(const FString&)
{
	using namespace WS2UpgradeFeel;
	if (!TestTrue(TEXT("game data loads"), WS2::FDatabase::Get().EnsureLoaded()))
	{
		return false;
	}
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	FUpgradeTestWorldCleanup WorldCleanup{ World };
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
	if (!TestTrue(TEXT("game mode, state, controller, pawn, arena and crowd exist"),
		Mode && Net && PC && Pawn && Arena && Crowd && ArenaDef))
	{
		return false;
	}
	World->SetGameState(Net);
	Arena->Configure(*ArenaDef);
	Crowd->Init(Arena, Pawn, Mode);
	for (UWS2WeaponComponent* Slot : Pawn->Weapons)
	{
		if (Slot)
		{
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
	if (!TestTrue(TEXT("real shop is open"), Mode->IsShopOpen()))
	{
		return false;
	}

	// Ensure the starter dart exists and find its slot through the real roster.
	UWS2WeaponComponent* Base = nullptr;
	for (UWS2WeaponComponent* Slot : Pawn->Weapons)
	{
		if (Slot && Slot->GetWeaponId() == TEXT("dart"))
		{
			Base = Slot;
			break;
		}
	}
	if (!Base)
	{
		Base = Pawn->AddOrUpgradeWeapon(TEXT("dart"), 0);
	}
	if (!TestNotNull(TEXT("base dart exists"), Base))
	{
		return false;
	}
	const int32 BaseSlot = Pawn->GetWeaponSlot(Base);
	if (!TestTrue(TEXT("base slot is valid"), BaseSlot != INDEX_NONE))
	{
		return false;
	}
	const int32 TierBefore = Pawn->GetOwnedWeaponTier(TEXT("dart"));

	// Real PickShop transaction: upgrade the owned dart by one tier.
	auto& Personal = Mode->PersonalShops.FindChecked(Pawn);
	if (!TestTrue(TEXT("shop has at least one offer"), Personal.Offers.Num() > 0))
	{
		return false;
	}
	FWS2ShopOffer UpgradeOffer;
	UpgradeOffer.Kind = TEXT("weapon");
	UpgradeOffer.Id = TEXT("dart");
	UpgradeOffer.Label = TEXT("Dartpfeile");
	UpgradeOffer.Tier = TierBefore + 1;
	UpgradeOffer.CurrentWeaponTier = TierBefore;
	UpgradeOffer.Cost = 0;
	UpgradeOffer.Revision = Personal.Revision;
	UpgradeOffer.bAvailable = true;
	Personal.Offers[0] = UpgradeOffer;
	for (FWS2ShopOffer& Offer : Personal.Offers)
	{
		Offer.Revision = Personal.Revision;
	}
	const int32 UpgradeRevision = Personal.Revision;
	if (!TestTrue(TEXT("real weapon upgrade purchase succeeds"), Mode->PickShop(0, Pawn, UpgradeRevision)))
	{
		return false;
	}
	TestEqual(TEXT("owned dart tier rose"), Pawn->GetOwnedWeaponTier(TEXT("dart")), TierBefore + 1);
	TestEqual(TEXT("primary weapon tier view follows"), Pawn->GetPrimaryWeaponTier(), TierBefore + 1);
	TestTrue(TEXT("tier upgrade toast names the new tier"), Mode->GetState().Toast.Contains(TEXT("Stufe 2")));
	const FString TierHeadline = BuildTierHeadline(TEXT("Dartpfeile"), TierBefore, TierBefore + 1);
	TestEqual(TEXT("tier upgrade banner text"), Mode->GetState().UpgradeBannerText, TierHeadline);
	TestEqual(TEXT("tier upgrade banner transition"), Mode->GetState().UpgradeBannerSubline, TierTransition(TierBefore, TierBefore + 1));
	TestEqual(TEXT("tier upgrade banner pips"), Mode->GetState().UpgradeBannerPips, TierBefore + 2);
	TestTrue(TEXT("tier upgrade banner timer runs"), Mode->GetState().UpgradeBannerTime > 0.f
		&& Mode->GetState().UpgradeBannerDuration > 0.f);
	TestTrue(TEXT("tier upgrade banner uses the tier accent"),
		SameColor(Mode->GetState().UpgradeBannerColor, TierStyle(TierBefore + 1).Accent));

	const TConstArrayView<FWS2WeaponUpgradeCue> TierCues = Crowd->GetWeaponUpgradeCues();
	if (!TestEqual(TEXT("tier upgrade emits one world cue"), TierCues.Num(), 1))
	{
		return false;
	}
	TestEqual(TEXT("tier cue kind"), static_cast<int32>(TierCues[0].Kind), 0);
	TestEqual(TEXT("tier cue tier"), static_cast<int32>(TierCues[0].Tier), TierBefore + 1);
	TestTrue(TEXT("tier cue ends after it starts"), TierCues[0].EndsAt > TierCues[0].StartedAt);

	// Co-op snapshot and HUD view carry the banner and persistent tier badge.
	Mode->UpdateNetState();
	TestEqual(TEXT("net state replicates the upgrade banner"), Net->UpgradeBannerText, TierHeadline);
	TestEqual(TEXT("net state replicates the upgrade subline"), Net->UpgradeBannerSubline, TierTransition(TierBefore, TierBefore + 1));
	TestEqual(TEXT("net state replicates the upgrade pips"), Net->UpgradeBannerPips, TierBefore + 2);
	TestTrue(TEXT("net state replicates the upgrade accent"),
		SameColor(Net->UpgradeBannerColor, TierStyle(TierBefore + 1).Accent));
	FWS2RunState TierHud;
	Net->BuildHudState(0, TierHud);
	TestEqual(TEXT("HUD receives the upgrade banner"), TierHud.UpgradeBannerText, TierHeadline);
	TestEqual(TEXT("HUD receives the primary weapon tier"), TierHud.PrimaryWeaponTier, TierBefore + 1);
	TestTrue(TEXT("HUD shows the persistent tier badge"),
		BuildWeaponBadge(TierHud.PrimaryWeaponTier, TierHud.PrimaryFusionName) == FString::Printf(TEXT("STUFE %d"), TierBefore + 2));

	// Real shop fusion transaction: dart + flamer -> Glutpfeile.
	UWS2WeaponComponent* Donor = Pawn->AddOrUpgradeWeapon(TEXT("flamer"), 0);
	if (!TestNotNull(TEXT("donor flamer was added"), Donor))
	{
		return false;
	}
	const int32 DonorSlot = Pawn->GetWeaponSlot(Donor);
	if (!TestTrue(TEXT("donor occupies a non-base slot"), DonorSlot != INDEX_NONE && DonorSlot != BaseSlot && DonorSlot != 0))
	{
		return false;
	}
	const int32 FusionRevision = Mode->PersonalShops.FindChecked(Pawn).Revision;
	if (!TestTrue(TEXT("real shop fusion succeeds"), Mode->FuseShopWeapons(BaseSlot, DonorSlot, Pawn, FusionRevision)))
	{
		return false;
	}
	TestEqual(TEXT("fusion recipe is stored in the slot"), Pawn->GetFusionRecipeIdForSlot(BaseSlot), FString(TEXT("dart_glut")));
	TestEqual(TEXT("primary fusion name follows the recipe"), Pawn->GetPrimaryFusionName(), FString(TEXT("Glutpfeile")));
	TestEqual(TEXT("fusion banner text"), Mode->GetState().UpgradeBannerText, FString(TEXT("FUSION · Glutpfeile")));
	TestTrue(TEXT("fusion banner subline names the weapon tier"),
		Mode->GetState().UpgradeBannerSubline.Contains(TEXT("Dartpfeile"))
			&& Mode->GetState().UpgradeBannerSubline.Contains(TEXT("Stufe 2")));
	TestTrue(TEXT("fusion toast names the recipe"), Mode->GetState().Toast.Contains(TEXT("FUSION · Glutpfeile")));
	TestTrue(TEXT("fusion banner uses the recipe accent"),
		SameColor(Mode->GetState().UpgradeBannerColor, FusionAt(FindFusionIndex(TEXT("dart_glut"))).Accent));
	const TConstArrayView<FWS2WeaponUpgradeCue> FusionCues = Crowd->GetWeaponUpgradeCues();
	if (!TestEqual(TEXT("fusion emits a second world cue"), FusionCues.Num(), 2))
	{
		return false;
	}
	const FWS2WeaponUpgradeCue& FusionCue = FusionCues[1];
	TestEqual(TEXT("fusion cue kind"), static_cast<int32>(FusionCue.Kind), 1);
	TestEqual(TEXT("fusion cue tier"), static_cast<int32>(FusionCue.Tier), TierBefore + 1);
	TestEqual(TEXT("fusion cue recipe index"), static_cast<int32>(FusionCue.FusionIndex), FindFusionIndex(TEXT("dart_glut")));
	TestTrue(TEXT("fusion cue spawns at the buyer"), FVector::Dist2D(FusionCue.Origin, Pawn->GetActorLocation()) < 1.0);
	TestTrue(TEXT("fusion cue ends after it starts"), FusionCue.EndsAt > FusionCue.StartedAt);

	Mode->UpdateNetState();
	TestEqual(TEXT("net state replicates the fusion banner"), Net->UpgradeBannerText, FString(TEXT("FUSION · Glutpfeile")));
	FWS2RunState FusionHud;
	Net->BuildHudState(0, FusionHud);
	TestEqual(TEXT("HUD receives the fusion banner"), FusionHud.UpgradeBannerText, FString(TEXT("FUSION · Glutpfeile")));
	TestEqual(TEXT("HUD receives the primary fusion name"), FusionHud.PrimaryFusionName, FString(TEXT("Glutpfeile")));
	TestEqual(TEXT("HUD keeps the persistent fusion badge"),
		BuildWeaponBadge(FusionHud.PrimaryWeaponTier, FusionHud.PrimaryFusionName),
		FString::Printf(TEXT("STUFE %d · Glutpfeile"), TierBefore + 2));
	TestEqual(TEXT("fusion toast reaches the HUD snapshot"), FusionHud.Toast, Mode->GetState().Toast);

	// HUD badges stay visible on desktop, touch layout and low-vision settings.
	{
		TSharedPtr<FWS2RunState> HudModel = MakeShared<FWS2RunState>(FusionHud);
		HudModel->SecondaryWeaponTier = 1;
		HudModel->SecondaryFusionName = TEXT("Frostpfeile");
		TSharedRef<SWS2Hud> DesktopHud = SNew(SWS2Hud).State(HudModel).MobileLayout(false);
		TestTrue(TEXT("desktop HUD shows the primary tier badge"), DesktopHud->IsPrimaryUpgradeBadgeVisible());
		TestTrue(TEXT("desktop HUD shows the secondary tier badge"), DesktopHud->IsSecondaryUpgradeBadgeVisible());
		TSharedRef<SWS2Hud> MobileHud = SNew(SWS2Hud).State(HudModel).MobileLayout(true);
		TestTrue(TEXT("touch HUD keeps the primary tier badge visible"), MobileHud->IsPrimaryUpgradeBadgeVisible());
		TestTrue(TEXT("touch HUD keeps the secondary tier badge visible"), MobileHud->IsSecondaryUpgradeBadgeVisible());
		const bool bLowVisionBefore = WS2InterfaceStyle::LowVisionEnabled();
		WS2InterfaceStyle::SetLowVisionEnabled(true);
		TSharedRef<SWS2Hud> LowVisionHud = SNew(SWS2Hud).State(HudModel).MobileLayout(false);
		TestTrue(TEXT("low-vision HUD keeps the primary tier badge visible"), LowVisionHud->IsPrimaryUpgradeBadgeVisible());
		TestTrue(TEXT("low-vision HUD keeps the secondary tier badge visible"), LowVisionHud->IsSecondaryUpgradeBadgeVisible());
		WS2InterfaceStyle::SetLowVisionEnabled(bLowVisionBefore);
		HudModel->PrimaryWeaponTier = INDEX_NONE;
		HudModel->SecondaryWeaponTier = INDEX_NONE;
		TSharedRef<SWS2Hud> EmptyHud = SNew(SWS2Hud).State(HudModel).MobileLayout(true);
		TestFalse(TEXT("touch HUD hides badges without a tier"),
			EmptyHud->IsPrimaryUpgradeBadgeVisible() || EmptyHud->IsSecondaryUpgradeBadgeVisible());
	}

	// Co-op replication flags on the real classes.
	TestTrue(TEXT("crowd upgrade cue array is replicated"),
		HasNetProperty(AWS2Crowd::StaticClass(), TEXT("WeaponUpgradeCues")));
	TestTrue(TEXT("game state replicates the upgrade banner text"),
		HasNetProperty(AWS2GameState::StaticClass(), TEXT("UpgradeBannerText")));
	TestTrue(TEXT("game state replicates the upgrade banner subline"),
		HasNetProperty(AWS2GameState::StaticClass(), TEXT("UpgradeBannerSubline")));
	TestTrue(TEXT("game state replicates the upgrade banner color"),
		HasNetProperty(AWS2GameState::StaticClass(), TEXT("UpgradeBannerColor")));
	TestTrue(TEXT("game state replicates the upgrade banner pips"),
		HasNetProperty(AWS2GameState::StaticClass(), TEXT("UpgradeBannerPips")));
	TestTrue(TEXT("game state replicates the upgrade banner time"),
		HasNetProperty(AWS2GameState::StaticClass(), TEXT("UpgradeBannerTime")));
	TestTrue(TEXT("game state replicates the upgrade banner duration"),
		HasNetProperty(AWS2GameState::StaticClass(), TEXT("UpgradeBannerDuration")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ShopClarityGameplayTest,
	"WS2.Feel.UpgradeFeel.ShopClarityGameplay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ShopClarityGameplayTest::RunTest(const FString&)
{
	if (!TestTrue(TEXT("game data loads"), WS2::FDatabase::Get().EnsureLoaded()))
	{
		return false;
	}
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	FUpgradeTestWorldCleanup WorldCleanup{ World };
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
	if (!TestTrue(TEXT("game mode, state, controller, pawn, arena and crowd exist"),
		Mode && Net && PC && Pawn && Arena && Crowd && ArenaDef))
	{
		return false;
	}
	World->SetGameState(Net);
	Arena->Configure(*ArenaDef);
	Crowd->Init(Arena, Pawn, Mode);
	for (UWS2WeaponComponent* Slot : Pawn->Weapons)
	{
		if (Slot) Slot->SetAutoFireEnabled(false);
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
	// Isolated test profile: bSkipProfileStorage keeps the real WS2Profile slot untouched.
	Mode->Profile = NewObject<UWS2SaveGame>(Mode);
	Mode->bSkipProfileStorage = true;
	Mode->StartRun();
	Mode->OpenShop(false);
	if (!TestTrue(TEXT("real shop is open"), Mode->IsShopOpen()) || !TestNotNull(TEXT("test profile exists"), Mode->Profile))
	{
		return false;
	}

	// Fusion collection: a real recipe fusion is stored in the profile and reaches the HUD state.
	UWS2WeaponComponent* Base = nullptr;
	for (UWS2WeaponComponent* Slot : Pawn->Weapons)
	{
		if (Slot && Slot->GetWeaponId() == TEXT("dart"))
		{
			Base = Slot;
			break;
		}
	}
	if (!Base) Base = Pawn->AddOrUpgradeWeapon(TEXT("dart"), 0);
	UWS2WeaponComponent* Donor = Pawn->AddOrUpgradeWeapon(TEXT("flamer"), 0);
	if (!TestTrue(TEXT("base and donor weapons exist"), Base != nullptr && Donor != nullptr))
	{
		return false;
	}
	const int32 BaseSlot = Pawn->GetWeaponSlot(Base);
	const int32 DonorSlot = Pawn->GetWeaponSlot(Donor);
	const int32 FusionRevision = Mode->PersonalShops.FindChecked(Pawn).Revision;
	const WS2::FWeaponTier BaseTierBefore = Base && Base->GetDef() ? Base->GetDef()->GetTier(Base->GetTier()) : WS2::FWeaponTier();
	// The real HUD reads the replicated game state and shows the preview before the fusion is confirmed.
	Mode->UpdateNetState();
	TSharedPtr<FWS2RunState> ShopModel = MakeShared<FWS2RunState>();
	Mode->NetState->BuildHudState(Mode->ResolvePlayerSlot(Pawn), *ShopModel);
	TSharedRef<SWS2Hud> ShopHud = SNew(SWS2Hud).State(ShopModel).MobileLayout(false);
	ShopHud->SetPendingFusionForTest(BaseSlot, DonorSlot);
	const FString PreviewBeforeFusion = ShopHud->GetFusionPreviewTextForTest();
	TestTrue(TEXT("real fusion succeeds"), BaseSlot != INDEX_NONE && DonorSlot != INDEX_NONE
		&& Mode->FuseShopWeapons(BaseSlot, DonorSlot, Pawn, FusionRevision));
	// Exact check against the real weapon object: the gains shown before the fusion are
	// computed from the fused weapon's base tier and its effective tier after the merge.
	const WS2::FWeaponTier EffectiveTier = Base ? Base->GetEffectiveTier() : WS2::FWeaponTier();
	const FString AppliedGains = WS2WeaponFusion::DescribeGains(BaseTierBefore, EffectiveTier);
	TestTrue(TEXT("pre-fusion HUD preview matches the gains the real fusion applied"),
		PreviewBeforeFusion.Contains(TEXT("Wird: Glutpfeile")) && !AppliedGains.IsEmpty()
		&& PreviewBeforeFusion.EndsWith(FString(TEXT("Danach: ")) + AppliedGains));
	TestTrue(TEXT("fused weapon object carries the applied donor"),
		Base && Base->GetFusionDonors().Num() == 1 && Base->GetFusionDonors().ContainsByPredicate(
			[](const FWS2FusionIngredient& Donor) { return Donor.Id == TEXT("flamer"); }));
	TestTrue(TEXT("applied effective tier matches the preview numbers"),
		BaseTierBefore.Damage > 0.f
		&& FMath::IsNearlyEqual(EffectiveTier.Damage / BaseTierBefore.Damage, 1.10f, 0.01f)
		&& EffectiveTier.Element == TEXT("fire")
		&& EffectiveTier.Burn > BaseTierBefore.Burn + 0.5f
		&& PreviewBeforeFusion.Contains(TEXT("+10 % Schaden"))
		&& PreviewBeforeFusion.Contains(TEXT("+Feuer-Effekt"))
		&& PreviewBeforeFusion.Contains(TEXT("+Brand")));
	TestEqual(TEXT("HUD weapon slot reports the same gains as the weapon object"),
		Pawn->DescribeShopWeaponSlot(BaseSlot).FusionGains, AppliedGains);
	auto& FusedPersonal = Mode->PersonalShops.FindChecked(Pawn);
	bool bFusedRowsFresh = FusedPersonal.Offers.Num() > 0;
	for (const FWS2ShopOffer& Offer : FusedPersonal.Offers)
	{
		bFusedRowsFresh &= Offer.Revision == FusedPersonal.Revision && Offer.Compare.Num() > 0;
	}
	TestTrue(TEXT("fusion refresh links every card and rebuilds compare rows"), bFusedRowsFresh);
	TestTrue(TEXT("fusion records the recipe in the profile"), Mode->Profile->DiscoveredFusions.Contains(TEXT("dart_glut")));
	TestTrue(TEXT("fusion collection reaches the host HUD state"), Mode->GetState().DiscoveredFusions.Contains(TEXT("dart_glut")));
	TestEqual(TEXT("fusion collection holds only real recipes"),
		WS2WeaponFusion::CountDiscoveredRecipes(Mode->Profile->DiscoveredFusions), Mode->Profile->DiscoveredFusions.Num());

	// Compare rows: every seeded offer has rows; buying refreshes the remaining cards.
	auto& Personal = Mode->PersonalShops.FindChecked(Pawn);
	bool bAllComparable = Personal.Offers.Num() > 0;
	for (const FWS2ShopOffer& Offer : Personal.Offers) bAllComparable &= Offer.Compare.Num() > 0;
	TestTrue(TEXT("every shop offer ships comparison rows"), bAllComparable);
	TestTrue(TEXT("test seed raises damage inside its ceiling"), Pawn->ApplyStat(TEXT("dmgP"), 10.f));
	FWS2ShopOffer CurseOffer;
	CurseOffer.Kind = TEXT("item");
	CurseOffer.Id = TEXT("c_zorn"); // dmgP +60, crit +20, maxHp -45, dodge -10
	CurseOffer.Label = TEXT("Fluch des Zorns");
	CurseOffer.Cost = 0;
	CurseOffer.bAvailable = true;
	CurseOffer.Revision = Personal.Revision;
	FWS2ShopOffer DamageOffer;
	DamageOffer.Kind = TEXT("stat");
	DamageOffer.Id = TEXT("dmgP");
	DamageOffer.Label = TEXT("Schaden");
	DamageOffer.Amount = 10.f;
	DamageOffer.Cost = 0;
	DamageOffer.bAvailable = true;
	DamageOffer.Revision = Personal.Revision;
	if (!TestTrue(TEXT("shop board has room for the probe cards"), Personal.Offers.Num() >= 2))
	{
		return false;
	}
	Personal.Offers[0] = CurseOffer;
	Personal.Offers[1] = DamageOffer;
	const float DamageBefore = Pawn->GetStatValue(TEXT("dmgP"));
	const float HealthBefore = Pawn->GetStatValue(TEXT("maxHp"));
	const float ExpectedDamage = DamageBefore + WS2::Progression::ClampGain(TEXT("dmgP"), DamageBefore, 60.f);
	TestTrue(TEXT("real item purchase succeeds"), Mode->PickShop(0, Pawn, Personal.Revision));
	TestTrue(TEXT("item purchase raises damage"), FMath::IsNearlyEqual(Pawn->GetStatValue(TEXT("dmgP")), ExpectedDamage) && ExpectedDamage > DamageBefore);
	TestTrue(TEXT("item purchase lowers max health"), FMath::IsNearlyEqual(Pawn->GetStatValue(TEXT("maxHp")), HealthBefore - 45.f));
	if (TestTrue(TEXT("stat card stays on the board with one row"), Personal.Offers.Num() > 1 && Personal.Offers[1].Compare.Num() == 1))
	{
		const FWS2OfferCompareRow& Row = Personal.Offers[1].Compare[0];
		const float ExpectedAfter = ExpectedDamage + WS2::Progression::ClampGain(TEXT("dmgP"), ExpectedDamage, 10.f);
		TestTrue(TEXT("remaining card compares against the refreshed stat"),
			FMath::IsNearlyEqual(Row.Before, ExpectedDamage) && FMath::IsNearlyEqual(Row.After, ExpectedAfter));
	}
	// The frame sync copies the refreshed board into the replicated state the HUD reads.
	TestTrue(TEXT("host shop view carries the refreshed compare"),
		Mode->ShopOffers.Num() > 1 && Mode->ShopOffers[1].Compare.Num() == 1
		&& FMath::IsNearlyEqual(Mode->ShopOffers[1].Compare[0].Before, ExpectedDamage));
	Mode->UpdateState(0.f);
	Mode->UpdateNetState();
	if (TestTrue(TEXT("frame state carries the refreshed compare"),
		Mode->GetState().ShopOffers.Num() > 1 && Mode->GetState().ShopOffers[1].Compare.Num() == 1))
	{
		TestTrue(TEXT("host HUD sees the new before value"),
			FMath::IsNearlyEqual(Mode->GetState().ShopOffers[1].Compare[0].Before, ExpectedDamage));
	}
	TestTrue(TEXT("replicated shop offers carry the refreshed compare"),
		Mode->NetState && Mode->NetState->ShopOffers.Num() > 1 && Mode->NetState->ShopOffers[1].Compare.Num() == 1
		&& FMath::IsNearlyEqual(Mode->NetState->ShopOffers[1].Compare[0].Before, ExpectedDamage));

	// Recycling and the partner gift refresh through the same shared helper.
	UWS2WeaponComponent* Pistol = Pawn->AddOrUpgradeWeapon(TEXT("pistol"), 0);
	const int32 PistolSlot = Pistol ? Pawn->GetWeaponSlot(Pistol) : INDEX_NONE;
	const int32 RecycleRevisionBefore = Personal.Revision;
	TestTrue(TEXT("secondary weapon can be recycled through the shop"), PistolSlot > 0
		&& Mode->RecycleShopWeapon(PistolSlot, Pawn, Personal.Revision));
	TestTrue(TEXT("recycle bumps the revision and refreshes every card"),
		Personal.Revision > RecycleRevisionBefore && Personal.Offers[1].Revision == Personal.Revision
		&& Personal.Offers[1].Compare.Num() == 1
		&& FMath::IsNearlyEqual(Personal.Offers[1].Compare[0].Before, ExpectedDamage));
	Personal.Offers[1].Compare[0].Before = -999.f;
	const int32 GiftRevision = Personal.Revision;
	TestTrue(TEXT("partner fusion gift succeeds"), Mode->GrantProofFusionPartner(Pawn));
	TestTrue(TEXT("partner gift refreshes the stale compare row through the shared path"),
		Personal.Revision == GiftRevision
		&& FMath::IsNearlyEqual(Personal.Offers[1].Compare[0].Before, ExpectedDamage)
		&& Pawn->GetOwnedWeaponTier(TEXT("tesla")) >= 0);

	// Restart persistence: the profile object with its collection survives a save-slot round trip.
	const FString Slot = TEXT("WS2ShopClarityFusionTest");
	TestTrue(TEXT("test profile saves"), UGameplayStatics::SaveGameToSlot(Mode->Profile, Slot, 0));
	UWS2SaveGame* Reloaded = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
	if (TestNotNull(TEXT("test profile reloads"), Reloaded))
	{
		TestTrue(TEXT("reloaded profile keeps the discovered fusion"), Reloaded->DiscoveredFusions.Contains(TEXT("dart_glut")));
		TestEqual(TEXT("reloaded profile counts one real recipe"),
			WS2WeaponFusion::CountDiscoveredRecipes(Reloaded->DiscoveredFusions), 1);
	}
	UGameplayStatics::DeleteGameInSlot(Slot, 0);
	return true;
}
#endif
