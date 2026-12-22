#include "WS2SaveGame.h"

#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "WS2Arena.h"
#include "WS2Dart.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2Progression.h"
#include "WS2WeaponFusion.h"
#include "WS2WaveDirector.h"

namespace
{
	const TCHAR* CheckpointSlot(bool bBrandmauer, int32 Index)
	{
		static const TCHAR* const BaseSlots[] = { TEXT("WS2SoloRun"), TEXT("WS2SoloRunBackup") };
		static const TCHAR* const BrandmauerSlots[] = { TEXT("WS2BrandmauerRun"), TEXT("WS2BrandmauerRunBackup") };
		return bBrandmauer ? BrandmauerSlots[Index] : BaseSlots[Index];
	}

	UWS2SoloCheckpoint* ReadCheckpoint(const TCHAR* Slot)
	{
		if (UGameplayStatics::DoesSaveGameExist(Slot, 0))
		{
			UWS2SoloCheckpoint* Save = Cast<UWS2SoloCheckpoint>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
			if (Save && !Save->bLanContinuation && Save->IsValidForCurrentData())
			{
				return Save;
			}
		}
		return nullptr;
	}

	UWS2SoloCheckpoint* ReadNewestCheckpoint(bool bBrandmauer, int32& OutIndex)
	{
		OutIndex = INDEX_NONE;
		UWS2SoloCheckpoint* Newest = nullptr;
		for (int32 Index = 0; Index < 2; ++Index)
		{
			UWS2SoloCheckpoint* Candidate = ReadCheckpoint(CheckpointSlot(bBrandmauer, Index));
			if (Candidate && (!Newest || Candidate->Generation > Newest->Generation))
			{
				Newest = Candidate;
				OutIndex = Index;
			}
		}
		return Newest;
	}

	bool FiniteNonnegative(float Value)
	{
		return FMath::IsFinite(Value) && Value >= 0.f && Value <= 86400.f;
	}

	void TraceCheckpoint(const TCHAR* Action, const UWS2SoloCheckpoint& Save, const FWS2SoloPawnCheckpoint& Pawn)
	{
		FString Loadout;
		for (const FWS2SoloWeaponCheckpoint& Slot : Pawn.Weapons)
		{
			Loadout += FString::Printf(TEXT("%s:%d|"), *Slot.Id, Slot.Tier);
		}
		TArray<FString> StatIds;
		Pawn.Stats.GetKeys(StatIds);
		StatIds.Sort();
		FString Stats;
		for (const FString& Id : StatIds)
		{
			Stats += FString::Printf(TEXT("%s=%.5f|"), *Id, Pawn.Stats.FindChecked(Id));
		}
		WS2PackageTrace::Write(FString::Printf(
			TEXT("SOLO CHECKPOINT %s arena=%s hero=%s next=%d materials=%d kills=%d level=%d xp=%d hp=%.5f stats=%08x weapons=%s"),
			Action, *Save.ArenaId, *Save.HeroId, Save.NextWave, Save.Materials, Save.Kills, Save.Level, Save.Xp,
			Pawn.Hp, FCrc::StrCrc32(*Stats), *Loadout));
	}
}

bool UWS2SoloCheckpoint::IsValidForCurrentData() const
{
	if ((Version != 1 && Version != CurrentVersion) || (Version == 1 && bWeaponFusionEnabled)
		|| !RunId.IsValid() || Generation <= 0 || Generation >= MAX_int64
		|| NextWave < (bLanContinuation ? 1 : 2) || NextWave > UWS2WaveDirector::FullWaves || Materials < 0 || Kills < 0
		|| Level < 1 || Level > 100000 || Xp < 0 || Xp >= XpNext || XpNext != WS2::Progression::NextLevelXp(Level)
		|| Rerolls < 0 || Rerolls > 1000000 || FreeRerolls < 0 || FreeRerolls > 1000000
		|| ShopRevision < 0 || ShopRevision > 1000020 || ItemsApplied < 0
		|| LevelUpShops < 0 || PeakEnemies < 0 || ShopPicks.Len() > UWS2SoloCheckpoint::MaxShopPicksChars
		|| RosterRng == 0 || PlacementRng == 0)
	{
		return false;
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FArenaDef* Arena = Db.EnsureLoaded() ? Db.FindArena(ArenaId) : nullptr;
	if (!Arena || !Db.FindHero(HeroId) || !AWS2PlayerPawn::HasValidSoloCheckpointStats(Pawn)
		|| Pawn.ArenaPosition.ContainsNaN() || Pawn.AimDirection.ContainsNaN() || Pawn.AimDirection.IsNearlyZero()
		|| Pawn.ArenaPosition.X < 0.0 || Pawn.ArenaPosition.X > Arena->W
		|| Pawn.ArenaPosition.Y < 0.0 || Pawn.ArenaPosition.Y > Arena->H
		|| !FiniteNonnegative(Pawn.AbilityCooldownLeft) || !FiniteNonnegative(Pawn.AbilityCooldownLength)
		|| Pawn.AbilityCooldownLeft > Pawn.AbilityCooldownLength + 0.01f
		|| !FiniteNonnegative(Pawn.EvadeCooldownLeft) || Pawn.EvadeCooldownLeft > AWS2PlayerPawn::EvadeCooldown
		|| Pawn.AbilityLastEmergencyWave < INDEX_NONE
		|| Pawn.AbilityLastEmergencyWave > (bLanContinuation ? NextWave : NextWave - 1)
		|| Pawn.Weapons.Num() != 6 || Pawn.Weapons[0].Id.IsEmpty())
	{
		return false;
	}
	TSet<FString> WeaponIds;
	TArray<WS2WeaponFusion::FSlot> FusionSlots;
	for (const FWS2SoloWeaponCheckpoint& Slot : Pawn.Weapons)
	{
		if ((!bWeaponFusionEnabled || Version == 1) && !Slot.FusionDonors.IsEmpty()) return false;
		WS2WeaponFusion::FSlot& FusionSlot = FusionSlots.AddDefaulted_GetRef();
		FusionSlot.Base.Id = Slot.Id;
		FusionSlot.Base.Tier = Slot.Tier;
		FusionSlot.Donors = Slot.FusionDonors;
		if (Slot.Rng == 0 || !FiniteNonnegative(Slot.Cooldown))
		{
			return false;
		}
		if (Slot.DartRoundsRemaining != INDEX_NONE && (Slot.Id != TEXT("dart")
			|| Slot.DartRoundsRemaining < 0 || Slot.DartRoundsRemaining > WS2Dart::MagazineSize
			|| (Slot.DartRoundsRemaining == 0 && Slot.Cooldown > WS2Dart::ReloadSeconds)))
		{
			return false;
		}
		if (Slot.Id.IsEmpty())
		{
			if (Slot.Tier != 0 || Slot.Cooldown != 0.f)
			{
				return false;
			}
			continue;
		}
		const WS2::FWeaponDef* Def = Db.FindWeapon(Slot.Id);
		if (!Def || !Def->Tiers.IsValidIndex(Slot.Tier) || WeaponIds.Contains(Slot.Id))
		{
			return false;
		}
		WeaponIds.Add(Slot.Id);
	}
	const auto Allowed = [&Db, this](const FWS2FusionIngredient& Ingredient)
	{
		const WS2::FWeaponDef* Def = Db.FindWeapon(Ingredient.Id);
		return Def && Def->Tiers.IsValidIndex(Ingredient.Tier)
			&& (!bWeaponFusionEnabled || Def->RequiredHero.IsEmpty() || Def->RequiredHero == HeroId);
	};
	if (WS2WeaponFusion::ValidateInventory(FusionSlots, Allowed) != WS2WeaponFusion::EResult::Success) return false;
	return true;
}

TArray<uint8> UWS2SoloCheckpoint::SerializeLanContinuation() const
{
	TArray<uint8> Bytes;
	if (bLanContinuation && IsValidForCurrentData())
	{
		FMemoryWriter Writer(Bytes);
		FObjectAndNameAsStringProxyArchive Archive(Writer, false);
		const_cast<UWS2SoloCheckpoint*>(this)->Serialize(Archive);
		if (Archive.IsError() || Bytes.Num() > UWS2SoloCheckpoint::MaxLanContinuationBytes)
		{
			Bytes.Reset();
		}
	}
	return Bytes;
}

UWS2SoloCheckpoint* UWS2SoloCheckpoint::ReadLanContinuation(const TArray<uint8>& Bytes)
{
	if (Bytes.IsEmpty() || Bytes.Num() > UWS2SoloCheckpoint::MaxLanContinuationBytes)
	{
		return nullptr;
	}
	FMemoryReader Reader(Bytes);
	FObjectAndNameAsStringProxyArchive Archive(Reader, false);
	Archive.ArMaxSerializeSize = UWS2SoloCheckpoint::MaxLanContinuationBytes;
	UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
	Save->Serialize(Archive);
	return !Archive.IsError() && Reader.AtEnd() && Save->bLanContinuation && Save->IsValidForCurrentData() ? Save : nullptr;
}

UWS2SoloCheckpoint* AWS2GameMode::LoadValidSoloCheckpoint(bool bBrandmauer)
{
	int32 SlotIndex = INDEX_NONE;
	return ReadNewestCheckpoint(bBrandmauer, SlotIndex);
}

void AWS2GameMode::SaveSoloCheckpoint()
{
	// Endless and Daily are fixed-seed, self-contained runs; the standard
	// checkpoint format stays reserved for campaign runs.
	if (RunMode != EWS2RunMode::Standard) return;
	if (!CanUseSoloCheckpoint() || HasFinishedRun() || !SoloRunId.IsValid() || PlayerPawns.Num() != 1
		|| !IsValid(PlayerPawn) || PlayerPawn->bDown || !Director || Director->IsWaveActive()
		|| Director->GetWave() >= Director->GetMaxWave())
	{
		return;
	}

	int32 CurrentSlot = INDEX_NONE;
	const UWS2SoloCheckpoint* Previous = ReadNewestCheckpoint(bBrandmauer, CurrentSlot);
	UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
	// An ordinary run keeps the legacy version so older builds do not reject
	// it; a fusion run uses version 2 to prevent silent loss on downgrade.
	Save->Version = bWeaponFusionEnabled ? UWS2SoloCheckpoint::CurrentVersion : 1;
	Save->bBrandmauer = bBrandmauer;
	Save->bWeaponFusionEnabled = bWeaponFusionEnabled;
	Save->Generation = Previous ? Previous->Generation + 1 : 1;
	Save->RunId = SoloRunId;
	Save->ArenaId = ArenaId;
	Save->HeroId = PlayerPawn->HeroId;
	Save->NextWave = Director->GetWave() + 1;
	Save->Materials = State.Materials;
	Save->Kills = State.Kills;
	Save->Level = State.Level;
	Save->Xp = State.Xp;
	Save->XpNext = State.XpNext;
	Save->Rerolls = RerollCount;
	Save->FreeRerolls = State.FreeRerolls;
	Save->ShopRevision = State.ShopRevision;
	Save->ItemsApplied = ItemsApplied;
	Save->LevelUpShops = LevelUpShops;
	Save->PeakEnemies = State.PeakEnemies;
	Save->ShopPicks = ShopPicks;
	Save->RosterRng = Director->GetRosterRandomState();
	Save->PlacementRng = Director->GetPlacementRandomState();
	PlayerPawn->CaptureSoloCheckpoint(Save->Pawn);

	// Retain the previous generation until the new file is committed.
	const TCHAR* Target = CheckpointSlot(bBrandmauer, CurrentSlot == 0 ? 1 : 0);
	if (Save->IsValidForCurrentData() && UGameplayStatics::SaveGameToSlot(Save, Target, 0))
	{
		TraceCheckpoint(TEXT("saved"), *Save, Save->Pawn);
	}
	else
	{
		AddToast(TEXT("Spielstand konnte nicht gespeichert werden"));
		WS2PackageTrace::Write(TEXT("SOLO CHECKPOINT save failed"));
	}
}

void AWS2GameMode::RestoreSoloCheckpoint(const UWS2SoloCheckpoint& Save)
{
	SoloRunId = Save.RunId;
	State.Wave = Save.NextWave - 1;
	State.WavesCleared = FMath::Max(0, Save.NextWave - 1);
	State.Materials = Save.Materials;
	State.Kills = Save.Kills;
	State.Level = Save.Level;
	State.Xp = Save.Xp;
	State.XpNext = Save.XpNext;
	State.ShopRevision = Save.ShopRevision;
	State.PeakEnemies = Save.PeakEnemies;
	RerollCount = Save.Rerolls;
	State.FreeRerolls = Save.FreeRerolls;
	ItemsApplied = Save.ItemsApplied;
	LevelUpCount = Save.Level - 1;
	LevelUpShops = Save.LevelUpShops;
	ShopPicks = Save.ShopPicks;
	PlayerPawn->RestoreSoloCheckpoint(Save.Pawn, *Arena);

	FWS2SoloPawnCheckpoint RuntimePawn;
	PlayerPawn->CaptureSoloCheckpoint(RuntimePawn);
	TraceCheckpoint(TEXT("restored"), Save, RuntimePawn);
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("ws2uitest")))
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST LOAD restored wave=%d hero=%s arena=%s hp=%.1f"),
			Save.NextWave, *Save.HeroId, *Save.ArenaId, Save.Pawn.Hp);
	}
#endif
}

void AWS2GameMode::ClearOwnedSoloCheckpoint()
{
	if (!CanUseSoloCheckpoint() || !SoloRunId.IsValid())
	{
		return;
	}
	int32 LatestIndex = INDEX_NONE;
	const UWS2SoloCheckpoint* Latest = ReadNewestCheckpoint(bBrandmauer, LatestIndex);
	if (!Latest || Latest->RunId != SoloRunId)
	{
		return;
	}
	const TCHAR* Backup = CheckpointSlot(bBrandmauer, 1 - LatestIndex);
	if (UGameplayStatics::DoesSaveGameExist(Backup, 0) && !UGameplayStatics::DeleteGameInSlot(Backup, 0))
	{
		return;
	}
	UGameplayStatics::DeleteGameInSlot(CheckpointSlot(bBrandmauer, LatestIndex), 0);
}
