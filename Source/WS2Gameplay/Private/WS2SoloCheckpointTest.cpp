#include "WS2SaveGame.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "WS2Arena.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"
#include "WS2Progression.h"
#include "WS2WaveDirector.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SoloCheckpointSerialization, "WS2.Run.SoloCheckpoint.Serialization",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SoloCheckpointSerialization::RunTest(const FString& Parameters)
{
	UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
	Save->Version = UWS2SoloCheckpoint::CurrentVersion;
	Save->bWeaponFusionEnabled = true;
	Save->RunId = FGuid::NewGuid();
	Save->Generation = 3;
	Save->ArenaId = TEXT("warmerdamm");
	Save->HeroId = TEXT("leonidas");
	Save->NextWave = 3;
	Save->Materials = 39;
	Save->Pawn.Hp = 52.75f;
	Save->Pawn.Stats.Add(TEXT("maxHp"), 112.f);
	Save->Pawn.StatPickCounts.Add(TEXT("dmgP"), 3);
	FWS2SoloWeaponCheckpoint& Weapon = Save->Pawn.Weapons.AddDefaulted_GetRef();
	Weapon.Id = TEXT("pistol");
	Weapon.Tier = 2;
	Weapon.Cooldown = 0.35f;
	Weapon.Rng = 501;
	FWS2FusionIngredient& SavedDonor = Weapon.FusionDonors.AddDefaulted_GetRef();
	SavedDonor.Id = TEXT("shotgun");
	SavedDonor.Tier = 1;
	FWS2SoloWeaponCheckpoint& Dart = Save->Pawn.Weapons.AddDefaulted_GetRef();
	Dart.Id = TEXT("dart");
	Dart.Cooldown = 0.75f;
	Dart.Rng = 722;
	Dart.DartRoundsRemaining = 0;
	Save->Pawn.bHasDartStarterRules = true;
	Save->RosterRng = 77123;

	TArray<uint8> Bytes;
	if (!TestTrue(TEXT("Checkpoint serializes"), UGameplayStatics::SaveGameToMemory(Save, Bytes)))
	{
		return false;
	}
	const UWS2SoloCheckpoint* Copy = Cast<UWS2SoloCheckpoint>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("Checkpoint deserializes as its own type"), Copy))
	{
		return false;
	}
	TestTrue(TEXT("Identity survives"), Copy->RunId == Save->RunId && Copy->Generation == 3
		&& Copy->ArenaId == Save->ArenaId && Copy->HeroId == Save->HeroId);
	TestTrue(TEXT("Progress survives"), Copy->NextWave == 3 && Copy->Materials == 39 && Copy->RosterRng == 77123);
	TestTrue(TEXT("Stats and exact weapon state survive"), Copy->Pawn.Hp == 52.75f
		&& Copy->Pawn.Stats.FindRef(TEXT("maxHp")) == 112.f && Copy->Pawn.Weapons.Num() == 2
		&& Copy->Pawn.Weapons[0].Id == TEXT("pistol") && Copy->Pawn.Weapons[0].Tier == 2
		&& Copy->Pawn.Weapons[0].Cooldown == 0.35f && Copy->Pawn.Weapons[0].Rng == 501);
	TestTrue(TEXT("Level-up pick counters survive the save/load round trip"),
		Copy->Pawn.StatPickCounts.FindRef(TEXT("dmgP")) == 3);
	TestTrue(TEXT("A partially elapsed reload and the current starter rules survive"),
		Copy->Pawn.bHasDartStarterRules && Copy->Pawn.Weapons.Num() == 2 && Copy->Pawn.Weapons[1].Id == TEXT("dart")
		&& Copy->Pawn.Weapons[1].DartRoundsRemaining == 0 && Copy->Pawn.Weapons[1].Cooldown == 0.75f);
	TestTrue(TEXT("fusion preference and original donor tier survive"), Copy->bWeaponFusionEnabled
		&& Copy->Pawn.Weapons[0].FusionDonors.Num() == 1
		&& Copy->Pawn.Weapons[0].FusionDonors[0].Id == TEXT("shotgun")
		&& Copy->Pawn.Weapons[0].FusionDonors[0].Tier == 1);
	TestTrue(TEXT("Legacy checkpoint defaults leave the Dart magazine and pick counters empty"),
		!FWS2SoloPawnCheckpoint{}.bHasDartStarterRules && FWS2SoloPawnCheckpoint{}.StatPickCounts.IsEmpty()
		&& FWS2SoloWeaponCheckpoint{}.DartRoundsRemaining == INDEX_NONE);
	TestFalse(TEXT("A partial checkpoint cannot be offered for loading"), Copy->IsValidForCurrentData());
	TestFalse(TEXT("A default or obsolete in-memory checkpoint cannot load"), NewObject<UWS2SoloCheckpoint>()->IsValidForCurrentData());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SoloCheckpointTierFiveTest, "WS2.Solo.Checkpoint.TierFive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SoloCheckpointTierFiveTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("tier five checkpoint world"), World)) return false;
	AWS2PlayerPawn* Survivor = World->SpawnActor<AWS2PlayerPawn>();
	if (!TestNotNull(TEXT("tier five survivor"), Survivor))
	{
		World->DestroyWorld(false);
		return false;
	}
	Survivor->ApplyHeroStats(TEXT("leonidas"));
	UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
	Save->Version = 1;
	Save->bWeaponFusionEnabled = false;
	Save->Generation = 1;
	Save->RunId = FGuid::NewGuid();
	Save->ArenaId = TEXT("warmerdamm");
	Save->HeroId = TEXT("leonidas");
	Save->NextWave = 17;
	Save->Materials = 123;
	Save->Kills = 456;
	Save->Level = 1;
	Save->Xp = 0;
	Save->XpNext = WS2::Progression::NextLevelXp(1);
	Save->RosterRng = 77123;
	Save->PlacementRng = 374817;
	Survivor->CaptureSoloCheckpoint(Save->Pawn);
	if (!TestTrue(TEXT("captured loadout has six weapon slots"), Save->Pawn.Weapons.Num() == 6)
		|| !TestTrue(TEXT("starter weapon is present"), !Save->Pawn.Weapons[0].Id.IsEmpty()))
	{
		World->DestroyWorld(false);
		return false;
	}
	Save->Pawn.Weapons[0].Tier = 4;
	Save->Pawn.StatPickCounts.Add(TEXT("dmgP"), 2);
	TestTrue(TEXT("tier V checkpoint is valid for the current data"), Save->IsValidForCurrentData());
	Save->Pawn.StatPickCounts.Add(TEXT("not_a_stat"), 1);
	TestFalse(TEXT("an unknown pick counter invalidates the checkpoint"), Save->IsValidForCurrentData());
	Save->Pawn.StatPickCounts.Remove(TEXT("not_a_stat"));
	Save->Pawn.StatPickCounts.Add(TEXT("dmgP"), -1);
	TestFalse(TEXT("a negative pick counter invalidates the checkpoint"), Save->IsValidForCurrentData());
	Save->Pawn.StatPickCounts.Add(TEXT("dmgP"), 100001);
	TestFalse(TEXT("a pick counter above 100000 invalidates the checkpoint"), Save->IsValidForCurrentData());
	Save->Pawn.StatPickCounts.Add(TEXT("dmgP"), 100000);
	TestTrue(TEXT("the pick counter validation maximum remains valid"), Save->IsValidForCurrentData());
	Save->Pawn.StatPickCounts.Add(TEXT("dmgP"), 2);
	TArray<uint8> Bytes;
	if (!TestTrue(TEXT("tier V checkpoint serializes"), UGameplayStatics::SaveGameToMemory(Save, Bytes)))
	{
		World->DestroyWorld(false);
		return false;
	}
	const UWS2SoloCheckpoint* Copy = Cast<UWS2SoloCheckpoint>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (TestNotNull(TEXT("tier V checkpoint deserializes as its own type"), Copy))
	{
		TestEqual(TEXT("tier V survives the save/load round trip"), Copy->Pawn.Weapons[0].Tier, 4);
		TestEqual(TEXT("pick counters survive the tier V round trip"),
			Copy->Pawn.StatPickCounts.FindRef(TEXT("dmgP")), 2);
		TestTrue(TEXT("loaded tier V checkpoint remains valid"), Copy->IsValidForCurrentData());
	}
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LanContinuationSerialization, "WS2.LAN.HostContinuation.Snapshot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LanContinuationSerialization::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("LAN snapshot world"), World))
	{
		return false;
	}
	AWS2PlayerPawn* Survivor = World->SpawnActor<AWS2PlayerPawn>();
	if (!TestNotNull(TEXT("surviving guest"), Survivor))
	{
		World->DestroyWorld(false);
		return false;
	}
	Survivor->ApplyHeroStats(TEXT("sylvia"));

	UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
	Save->Version = UWS2SoloCheckpoint::CurrentVersion;
	Save->Generation = 1;
	Save->RunId = FGuid::NewGuid();
	Save->ArenaId = TEXT("warmerdamm");
	Save->HeroId = TEXT("sylvia");
	Save->NextWave = 1;
	Save->Materials = 37;
	Save->Kills = 5;
	Save->Level = 1;
	Save->Xp = 3;
	Save->XpNext = WS2::Progression::NextLevelXp(1);
	Save->RosterRng = 77123;
	Save->PlacementRng = 374817;
	Survivor->NoteStatPick(TEXT("dmgP"));
	Survivor->NoteStatPick(TEXT("dmgP"));
	Survivor->NoteStatPick(TEXT("speed"));
	Survivor->CaptureSoloCheckpoint(Save->Pawn);
	TestTrue(TEXT("A wave-one multiplayer recovery must carry an explicit continuation"), Save->SerializeLanContinuation().IsEmpty());
	Save->bLanContinuation = true;
	Save->bWeaponFusionEnabled = true;
	FWS2FusionIngredient& LanDonor = Save->Pawn.Weapons[0].FusionDonors.AddDefaulted_GetRef();
	LanDonor.Id = TEXT("pistol");
	LanDonor.Tier = 0;
	const TArray<uint8> Bytes = Save->SerializeLanContinuation();
	const UWS2SoloCheckpoint* Copy = UWS2SoloCheckpoint::ReadLanContinuation(Bytes);
	if (TestNotNull(TEXT("The complete authoritative guest snapshot round trips"), Copy))
	{
		TestTrue(TEXT("Guest loadout and wave progress survive"), Copy->NextWave == 1 && Copy->Materials == 37
			&& Copy->Kills == 5 && Copy->Xp == 3 && Copy->Pawn.Weapons[0].Id == TEXT("dart")
			&& Copy->Pawn.Weapons[0].DartRoundsRemaining == Save->Pawn.Weapons[0].DartRoundsRemaining);
		TestTrue(TEXT("LAN continuation retains fusion and original donor"), Copy->bWeaponFusionEnabled
			&& Copy->Pawn.Weapons[0].FusionDonors.Num() == 1
			&& Copy->Pawn.Weapons[0].FusionDonors[0].Id == TEXT("pistol"));
		TestTrue(TEXT("Level-up pick decay survives the LAN continuation"),
			Copy->Pawn.StatPickCounts.FindRef(TEXT("dmgP")) == 2
			&& Copy->Pawn.StatPickCounts.FindRef(TEXT("speed")) == 1);
		Save->bWeaponFusionEnabled = false;
		TestTrue(TEXT("mutator-off save rejects fused items"), Save->SerializeLanContinuation().IsEmpty());
		Save->bWeaponFusionEnabled = true;
		Save->Pawn.Weapons[1].Id = TEXT("pistol");
		TestTrue(TEXT("a donor duplicated in another slot is rejected"), Save->SerializeLanContinuation().IsEmpty());
		Save->Pawn.Weapons[1].Id.Reset();
		Save->Pawn.Weapons[0].FusionDonors.Reset();
		Save->bWeaponFusionEnabled = false;
		Save->Version = 1;
		TestFalse(TEXT("legacy unfused LAN continuation remains readable"), Save->SerializeLanContinuation().IsEmpty());
		TArray<uint8> Invalid = Bytes;
		Invalid.Add(1);
		TestNull(TEXT("Trailing upload data is rejected"), UWS2SoloCheckpoint::ReadLanContinuation(Invalid));
	}
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SoloCheckpointPickDecayTest, "WS2.Solo.Checkpoint.PickDecay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SoloCheckpointPickDecayTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("pick decay world"), World)) return false;
	AWS2PlayerPawn* Source = World->SpawnActor<AWS2PlayerPawn>();
	AWS2PlayerPawn* Resumed = World->SpawnActor<AWS2PlayerPawn>();
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	if (!Source || !Resumed || !Arena)
	{
		AddError(TEXT("Could not spawn the pick decay test world"));
		World->DestroyWorld(false);
		return false;
	}
	Source->ApplyHeroStats(TEXT("leonidas"));
	Resumed->ApplyHeroStats(TEXT("leonidas"));
	Source->NoteStatPick(TEXT("dmgP"));
	Source->NoteStatPick(TEXT("dmgP"));
	Source->NoteStatPick(TEXT("dmgP"));
	Source->NoteStatPick(TEXT("speed"));

	FWS2SoloPawnCheckpoint Saved;
	Source->CaptureSoloCheckpoint(Saved);
	TestEqual(TEXT("capture keeps the damage pick count"), Saved.StatPickCounts.FindRef(TEXT("dmgP")), 3);
	TestEqual(TEXT("capture keeps other pick counts"), Saved.StatPickCounts.FindRef(TEXT("speed")), 1);

	Resumed->NoteStatPick(TEXT("armor"));
	Resumed->RestoreSoloCheckpoint(Saved, *Arena);
	TestEqual(TEXT("restore keeps the damage pick decay"), Resumed->GetStatPickCount(TEXT("dmgP")), 3);
	TestEqual(TEXT("restore keeps other pick decay"), Resumed->GetStatPickCount(TEXT("speed")), 1);
	TestEqual(TEXT("restore replaces stale pick counters"), Resumed->GetStatPickCount(TEXT("armor")), 0);

	const WS2::FStatDef* Damage = Db.Stats.FindByPredicate(
		[](const WS2::FStatDef& Stat) { return Stat.Id == TEXT("dmgP"); });
	if (TestNotNull(TEXT("damage stat exists"), Damage))
	{
		bool bSawDamage = false;
		for (int32 Seed = 1; Seed <= 128 && !bSawDamage; ++Seed)
		{
			const TArray<FWS2ShopOffer> Offers = WS2::Progression::LevelOffers(Db, 4, Seed,
				[Resumed](const FString& Id) { return Resumed->GetStatPickCount(Id); },
				[Resumed](const FString& Id) { return Resumed->GetStatValue(Id); });
			for (const FWS2ShopOffer& Offer : Offers)
			{
				if (Offer.Id != TEXT("dmgP")) continue;
				bSawDamage = true;
				TestTrue(TEXT("a resumed player keeps the decayed card amount"),
					FMath::IsNearlyEqual(Offer.Amount, WS2::Progression::PickAmount(Damage->OfferAmount, 3), 0.001f));
				TestTrue(TEXT("resumed card is smaller than the catalog amount"),
					Offer.Amount < Damage->OfferAmount);
			}
		}
		TestTrue(TEXT("a damage card appears after resume"), bSawDamage);
	}
	Resumed->NoteStatPick(TEXT("dmgP"));
	Resumed->ApplyHeroStats(TEXT("leonidas"));
	TestEqual(TEXT("a fresh hero setup drops old pick counters"),
		Resumed->GetStatPickCount(TEXT("dmgP")), 0);
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LanContinuationWorstCase, "WS2.LAN.HostContinuation.WorstCase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LanContinuationWorstCase::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	const WS2::FArenaDef* ArenaDef = Db.FindArena(TEXT("warmerdamm"));
	if (!TestNotNull(TEXT("worst-case arena exists"), ArenaDef)) return false;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("worst-case LAN world"), World)) return false;
	const auto Finish = [World](bool bResult) { World->DestroyWorld(false); return bResult; };
	AWS2PlayerPawn* Source = World->SpawnActor<AWS2PlayerPawn>();
	AWS2PlayerPawn* Resumed = World->SpawnActor<AWS2PlayerPawn>();
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	if (!Source || !Resumed || !Arena)
	{
		AddError(TEXT("Could not spawn the worst-case LAN test world"));
		return Finish(false);
	}
	const FString HeroId(TEXT("leonidas"));
	Source->ApplyHeroStats(HeroId);
	Resumed->ApplyHeroStats(HeroId);

	UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
	Save->Version = UWS2SoloCheckpoint::CurrentVersion;
	Save->bLanContinuation = true;
	Save->bBrandmauer = true;
	Save->bWeaponFusionEnabled = true;
	Save->Generation = MAX_int64 - 1;
	Save->RunId = FGuid::NewGuid();
	Save->ArenaId = ArenaDef->Id;
	Save->HeroId = HeroId;
	Save->NextWave = UWS2WaveDirector::FullWaves;
	Save->Materials = 99999;
	Save->Kills = 99999;
	Save->Level = 74;
	Save->XpNext = WS2::Progression::NextLevelXp(Save->Level);
	Save->Xp = Save->XpNext - 1;
	Save->Rerolls = 1000000;
	Save->ShopRevision = 1000020;
	Save->ItemsApplied = 99999;
	Save->LevelUpShops = 99999;
	Save->PeakEnemies = 99999;
	Save->RosterRng = 0xFFFFFFFFFFFFFFFFULL;
	Save->PlacementRng = 0xFFFFFFFFFFFFFFFEULL;
	Source->CaptureSoloCheckpoint(Save->Pawn);
	Save->Pawn.bHasDartStarterRules = true;
	Save->Pawn.ArenaPosition = FVector2D(ArenaDef->W, ArenaDef->H);
	Save->Pawn.AimDirection = FVector2D(1.0, 0.0);
	Save->Pawn.AbilityCooldownLeft = 30.f;
	Save->Pawn.AbilityCooldownLength = 30.f;
	Save->Pawn.AbilityLastEmergencyWave = Save->NextWave;
	Save->Pawn.EvadeCooldownLeft = AWS2PlayerPawn::EvadeCooldown;

	// Every pawn stat at its authored ceiling; maxHp has no ceiling, so use the
	// highest campaign value (base + 73 level-ups + 68 maxHp cards).
	constexpr float MaxHpAtCampaignCap = 110.f + 73.f * 6.f + 68.f * 10.f;
	for (TPair<FString, float>& Stat : Save->Pawn.Stats)
	{
		const float Cap = WS2::Progression::StatCap(Stat.Key);
		Stat.Value = Cap > 0.f ? Cap : MaxHpAtCampaignCap;
		// 68 cards is the measured maximum of a full 20-wave campaign. The
		// counter is a fixed-width int, so the validator maximum 100000 has
		// exactly the same serialized size.
		Save->Pawn.StatPickCounts.Add(Stat.Key, 68);
	}
	Save->Pawn.Hp = Save->Pawn.Stats.FindRef(TEXT("maxHp"));
	const int32 StatCount = Save->Pawn.StatPickCounts.Num();
	TestEqual(TEXT("worst case has every authored stat"), StatCount, Db.Stats.Num());

	// Longest allowed weapon ids for this hero: six fully fused slots, each
	// with a base and three donors (WS2WeaponFusion::MaxIngredients = 4).
	TArray<FString> WeaponIds;
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		if (Weapon.Tiers.IsEmpty()) continue;
		if (!Weapon.RequiredHero.IsEmpty() && Weapon.RequiredHero != HeroId) continue;
		WeaponIds.Add(Weapon.Id);
	}
	WeaponIds.Sort([](const FString& A, const FString& B)
	{
		return A.Len() != B.Len() ? A.Len() > B.Len() : A < B;
	});
	if (!TestTrue(TEXT("enough allowed weapons for 24 fusion ingredients"), WeaponIds.Num() >= 24))
	{
		return Finish(false);
	}
	Save->Pawn.Weapons.SetNum(6);
	for (int32 SlotIndex = 0; SlotIndex < 6; ++SlotIndex)
	{
		FWS2SoloWeaponCheckpoint& Slot = Save->Pawn.Weapons[SlotIndex];
		const int32 BaseIndex = SlotIndex * 4;
		const WS2::FWeaponDef* BaseDef = Db.FindWeapon(WeaponIds[BaseIndex]);
		if (!TestNotNull(TEXT("fusion base weapon exists"), BaseDef)) return Finish(false);
		Slot = FWS2SoloWeaponCheckpoint();
		Slot.Id = BaseDef->Id;
		Slot.Tier = BaseDef->Tiers.Num() - 1;
		Slot.Cooldown = 0.75f;
		Slot.Rng = static_cast<uint64>(SlotIndex + 1) * 1000003ULL + 17ULL;
		Slot.DartRoundsRemaining = INDEX_NONE;
		for (int32 DonorIndex = 1; DonorIndex < 4; ++DonorIndex)
		{
			const WS2::FWeaponDef* DonorDef = Db.FindWeapon(WeaponIds[BaseIndex + DonorIndex]);
			if (!TestNotNull(TEXT("fusion donor weapon exists"), DonorDef)) return Finish(false);
			FWS2FusionIngredient& Donor = Slot.FusionDonors.AddDefaulted_GetRef();
			Donor.Id = DonorDef->Id;
			Donor.Tier = DonorDef->Tiers.Num() - 1;
		}
	}

	// Fill the progress log to the validation cap with real item purchases: the
	// longest item token is 20 chars (bollwerkplatte), the 12-char tail token is
	// kaffee, so 8192 chars are exactly 409 full tokens plus one tail token.
	const FString LongShopToken(TEXT("item:bollwerkplatte;"));
	const FString TailShopToken(TEXT("item:kaffee;"));
	while (Save->ShopPicks.Len() + LongShopToken.Len() <= UWS2SoloCheckpoint::MaxShopPicksChars)
	{
		Save->ShopPicks += LongShopToken;
	}
	if (UWS2SoloCheckpoint::MaxShopPicksChars - Save->ShopPicks.Len() == TailShopToken.Len())
	{
		Save->ShopPicks += TailShopToken;
	}
	if (!TestEqual(TEXT("worst-case shop picks fill the validation cap"), Save->ShopPicks.Len(),
		UWS2SoloCheckpoint::MaxShopPicksChars))
	{
		return Finish(false);
	}
	const FString FullShopPicks = Save->ShopPicks;
	Save->ShopPicks += TEXT("x");
	TestFalse(TEXT("shop picks above the validation cap are rejected"), Save->IsValidForCurrentData());
	TestTrue(TEXT("oversized shop picks produce no LAN snapshot"), Save->SerializeLanContinuation().IsEmpty());
	Save->ShopPicks = FullShopPicks;

	if (!TestTrue(TEXT("worst-case checkpoint is valid"), Save->IsValidForCurrentData()))
	{
		return Finish(false);
	}
	TArray<uint8> RawBytes;
	{
		FMemoryWriter Writer(RawBytes);
		FObjectAndNameAsStringProxyArchive Archive(Writer, false);
		Save->Serialize(Archive);
	}
	AddInfo(FString::Printf(TEXT("worst-case checkpoint bytes=%d limit=%d stats=%d fusion_ingredients=%d shopchars=%d"),
		RawBytes.Num(), UWS2SoloCheckpoint::MaxLanContinuationBytes, StatCount,
		Save->Pawn.Weapons.Num() * 4, Save->ShopPicks.Len()));
	const TArray<uint8> Bytes = Save->SerializeLanContinuation();
	if (!TestTrue(TEXT("worst-case LAN snapshot is not empty"), !Bytes.IsEmpty())
		|| !TestTrue(TEXT("worst-case LAN snapshot fits MaxLanContinuationBytes"),
			Bytes.Num() <= UWS2SoloCheckpoint::MaxLanContinuationBytes)
		|| !TestEqual(TEXT("LAN snapshot equals the raw tagged stream"), Bytes.Num(), RawBytes.Num()))
	{
		return Finish(false);
	}
	const UWS2SoloCheckpoint* Copy = UWS2SoloCheckpoint::ReadLanContinuation(Bytes);
	if (!TestNotNull(TEXT("worst-case LAN snapshot round trips"), Copy))
	{
		return Finish(false);
	}
	TestTrue(TEXT("worst-case snapshot keeps mode flags"), Copy->bLanContinuation && Copy->bWeaponFusionEnabled
		&& Copy->bBrandmauer);
	TestTrue(TEXT("version survives LAN snapshot"), Copy->Version == Save->Version);
	TestTrue(TEXT("run id survives LAN snapshot"), Copy->RunId == Save->RunId);
	TestTrue(TEXT("generation survives LAN snapshot"), Copy->Generation == Save->Generation);
	TestTrue(TEXT("arena survives LAN snapshot"), Copy->ArenaId == Save->ArenaId);
	TestTrue(TEXT("hero survives LAN snapshot"), Copy->HeroId == Save->HeroId);
	TestEqual(TEXT("next wave survives LAN snapshot"), Copy->NextWave, Save->NextWave);
	TestEqual(TEXT("materials survive LAN snapshot"), Copy->Materials, Save->Materials);
	TestEqual(TEXT("kills survive LAN snapshot"), Copy->Kills, Save->Kills);
	TestEqual(TEXT("level survives LAN snapshot"), Copy->Level, Save->Level);
	TestEqual(TEXT("xp survives LAN snapshot"), Copy->Xp, Save->Xp);
	TestEqual(TEXT("xp next survives LAN snapshot"), Copy->XpNext, Save->XpNext);
	TestEqual(TEXT("rerolls survive LAN snapshot"), Copy->Rerolls, Save->Rerolls);
	TestEqual(TEXT("shop revision survives LAN snapshot"), Copy->ShopRevision, Save->ShopRevision);
	TestEqual(TEXT("items applied survive LAN snapshot"), Copy->ItemsApplied, Save->ItemsApplied);
	TestEqual(TEXT("level-up shops survive LAN snapshot"), Copy->LevelUpShops, Save->LevelUpShops);
	TestEqual(TEXT("peak enemies survive LAN snapshot"), Copy->PeakEnemies, Save->PeakEnemies);
	TestTrue(TEXT("shop picks survive LAN snapshot"), Copy->ShopPicks == Save->ShopPicks);
	TestTrue(TEXT("roster rng survives LAN snapshot"), Copy->RosterRng == Save->RosterRng);
	TestTrue(TEXT("placement rng survives LAN snapshot"), Copy->PlacementRng == Save->PlacementRng);
	TestTrue(TEXT("pawn hp survives LAN snapshot"), FMath::IsNearlyEqual(Copy->Pawn.Hp, Save->Pawn.Hp, 0.001f));
	TestTrue(TEXT("pawn position survives LAN snapshot"),
		Copy->Pawn.ArenaPosition.Equals(Save->Pawn.ArenaPosition, 0.001));
	TestTrue(TEXT("pawn aim survives LAN snapshot"),
		Copy->Pawn.AimDirection.Equals(Save->Pawn.AimDirection, 0.001));
	TestTrue(TEXT("pawn starter rules survive LAN snapshot"),
		Copy->Pawn.bHasDartStarterRules == Save->Pawn.bHasDartStarterRules);
	TestTrue(TEXT("ability cooldown left survives LAN snapshot"),
		FMath::IsNearlyEqual(Copy->Pawn.AbilityCooldownLeft, Save->Pawn.AbilityCooldownLeft, 0.001f));
	TestTrue(TEXT("ability cooldown length survives LAN snapshot"),
		FMath::IsNearlyEqual(Copy->Pawn.AbilityCooldownLength, Save->Pawn.AbilityCooldownLength, 0.001f));
	TestEqual(TEXT("ability emergency wave survives LAN snapshot"),
		Copy->Pawn.AbilityLastEmergencyWave, Save->Pawn.AbilityLastEmergencyWave);
	TestTrue(TEXT("evade cooldown survives LAN snapshot"),
		FMath::IsNearlyEqual(Copy->Pawn.EvadeCooldownLeft, Save->Pawn.EvadeCooldownLeft, 0.001f));
	TestEqual(TEXT("worst-case snapshot keeps all pick counters"),
		Copy->Pawn.StatPickCounts.Num(), Save->Pawn.StatPickCounts.Num());
	for (const TPair<FString, int32>& Pick : Save->Pawn.StatPickCounts)
	{
		TestEqual(FString::Printf(TEXT("pick counter %s survives LAN snapshot"), *Pick.Key),
			Copy->Pawn.StatPickCounts.FindRef(Pick.Key), Pick.Value);
	}
	for (const TPair<FString, float>& Stat : Save->Pawn.Stats)
	{
		TestTrue(FString::Printf(TEXT("stat %s survives LAN snapshot"), *Stat.Key),
			FMath::IsNearlyEqual(Copy->Pawn.Stats.FindRef(Stat.Key), Stat.Value, 0.001f));
	}
	TestEqual(TEXT("worst-case snapshot keeps six weapon slots"), Copy->Pawn.Weapons.Num(), 6);
	int32 ExpectedDonors = 0;
	int32 CopiedDonors = 0;
	for (int32 SlotIndex = 0; SlotIndex < Save->Pawn.Weapons.Num() && Copy->Pawn.Weapons.IsValidIndex(SlotIndex); ++SlotIndex)
	{
		const FWS2SoloWeaponCheckpoint& ExpectedSlot = Save->Pawn.Weapons[SlotIndex];
		const FWS2SoloWeaponCheckpoint& ActualSlot = Copy->Pawn.Weapons[SlotIndex];
		ExpectedDonors += ExpectedSlot.FusionDonors.Num();
		TestTrue(FString::Printf(TEXT("weapon slot %d survives with its fusion"), SlotIndex),
			ActualSlot.Id == ExpectedSlot.Id && ActualSlot.Tier == ExpectedSlot.Tier
			&& FMath::IsNearlyEqual(ActualSlot.Cooldown, ExpectedSlot.Cooldown, 0.001f)
			&& ActualSlot.Rng == ExpectedSlot.Rng
			&& ActualSlot.DartRoundsRemaining == ExpectedSlot.DartRoundsRemaining
			&& ActualSlot.FusionDonors.Num() == ExpectedSlot.FusionDonors.Num());
		CopiedDonors += ActualSlot.FusionDonors.Num();
		for (int32 DonorIndex = 0; DonorIndex < ExpectedSlot.FusionDonors.Num()
			&& ActualSlot.FusionDonors.IsValidIndex(DonorIndex); ++DonorIndex)
		{
			TestTrue(FString::Printf(TEXT("weapon slot %d donor %d survives"), SlotIndex, DonorIndex),
				ActualSlot.FusionDonors[DonorIndex] == ExpectedSlot.FusionDonors[DonorIndex]);
		}
	}
	TestEqual(TEXT("worst-case snapshot carries 18 fusion donors"), ExpectedDonors, 18);
	TestEqual(TEXT("all frozen fusion donors survive"), CopiedDonors, ExpectedDonors);

	// The LAN path restores the decoded snapshot into the remaining guest pawn.
	Resumed->NoteStatPick(TEXT("stale_counter"));
	Resumed->NoteStatPick(TEXT("armor"));
	Resumed->RestoreSoloCheckpoint(Copy->Pawn, *Arena);
	TestEqual(TEXT("restore removes a stale pick counter missing from the snapshot"),
		Resumed->GetStatPickCount(TEXT("stale_counter")), 0);
	TestEqual(TEXT("restore overwrites the pre-existing armor pick"),
		Resumed->GetStatPickCount(TEXT("armor")), Save->Pawn.StatPickCounts.FindRef(TEXT("armor")));
	for (const TPair<FString, int32>& Pick : Save->Pawn.StatPickCounts)
	{
		TestEqual(FString::Printf(TEXT("restored pawn keeps pick counter %s"), *Pick.Key),
			Resumed->GetStatPickCount(Pick.Key), Pick.Value);
	}
	FWS2SoloPawnCheckpoint RestoredPawn;
	Resumed->CaptureSoloCheckpoint(RestoredPawn);
	TestEqual(TEXT("restored pawn keeps all pick counters on recapture"),
		RestoredPawn.StatPickCounts.Num(), Save->Pawn.StatPickCounts.Num());
	for (const TPair<FString, int32>& Pick : Save->Pawn.StatPickCounts)
	{
		TestEqual(FString::Printf(TEXT("recaptured pawn keeps pick counter %s"), *Pick.Key),
			RestoredPawn.StatPickCounts.FindRef(Pick.Key), Pick.Value);
	}
	TestTrue(TEXT("restored pawn keeps hp and starter rules"),
		FMath::IsNearlyEqual(RestoredPawn.Hp, Save->Pawn.Hp, 0.01f) && RestoredPawn.bHasDartStarterRules);
	TestTrue(TEXT("restored pawn keeps ability cooldowns and evade cooldown"),
		FMath::IsNearlyEqual(RestoredPawn.AbilityCooldownLength, Save->Pawn.AbilityCooldownLength, 0.01f)
		&& FMath::IsNearlyEqual(RestoredPawn.AbilityCooldownLeft, Save->Pawn.AbilityCooldownLeft, 0.25f)
		&& FMath::IsNearlyEqual(RestoredPawn.EvadeCooldownLeft, Save->Pawn.EvadeCooldownLeft, 0.25f));
	TestEqual(TEXT("restored pawn keeps the emergency wave"),
		RestoredPawn.AbilityLastEmergencyWave, Save->Pawn.AbilityLastEmergencyWave);
	TestTrue(TEXT("restored pawn stays inside the arena bounds"),
		RestoredPawn.ArenaPosition.X >= 0.0 && RestoredPawn.ArenaPosition.X <= ArenaDef->W
		&& RestoredPawn.ArenaPosition.Y >= 0.0 && RestoredPawn.ArenaPosition.Y <= ArenaDef->H);
	TestEqual(TEXT("restored pawn keeps six weapon slots"), RestoredPawn.Weapons.Num(), 6);
	int32 RestoredDonors = 0;
	for (int32 SlotIndex = 0; SlotIndex < Save->Pawn.Weapons.Num() && RestoredPawn.Weapons.IsValidIndex(SlotIndex); ++SlotIndex)
	{
		const FWS2SoloWeaponCheckpoint& ExpectedSlot = Save->Pawn.Weapons[SlotIndex];
		const FWS2SoloWeaponCheckpoint& ActualSlot = RestoredPawn.Weapons[SlotIndex];
		TestTrue(FString::Printf(TEXT("restored weapon slot %d keeps its fusion state"), SlotIndex),
			ActualSlot.Id == ExpectedSlot.Id && ActualSlot.Tier == ExpectedSlot.Tier
			&& FMath::IsNearlyEqual(ActualSlot.Cooldown, ExpectedSlot.Cooldown, 0.01f)
			&& ActualSlot.Rng == ExpectedSlot.Rng
			&& ActualSlot.DartRoundsRemaining == ExpectedSlot.DartRoundsRemaining
			&& ActualSlot.FusionDonors.Num() == ExpectedSlot.FusionDonors.Num());
		RestoredDonors += ActualSlot.FusionDonors.Num();
		for (int32 DonorIndex = 0; DonorIndex < ExpectedSlot.FusionDonors.Num()
			&& ActualSlot.FusionDonors.IsValidIndex(DonorIndex); ++DonorIndex)
		{
			TestTrue(FString::Printf(TEXT("restored weapon slot %d donor %d keeps its fusion"), SlotIndex, DonorIndex),
				ActualSlot.FusionDonors[DonorIndex] == ExpectedSlot.FusionDonors[DonorIndex]);
		}
	}
	TestEqual(TEXT("restored pawn keeps all frozen donors"), RestoredDonors, 18);
	return Finish(true);
}
#endif
