#include "WS2AudioMix.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Sound/SoundWaveProcedural.h"
#include "WS2AudioPalette.h"
#include "WS2ImpactAudio.h"
#include "WS2MenuAudio.h"
#include "WS2MusicSubsystem.h"
#include "WS2PackageTrace.h"
#include "WS2Settings.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace
{
	constexpr int32 NumVariations = WS2Audio::Palette::VariationCount;
	constexpr int32 TakesFor(WS2Audio::ESfx Cue)
	{
		return WS2Audio::IsBossDefeatCue(Cue) ? 1 : NumVariations;
	}

	constexpr float CombatDuckDb = -9.f;
	constexpr float MasterGainDb = -3.f;
	constexpr double RecoverySeconds = 0.24;
	constexpr float LocalSawBoostDb = 8.f;
	constexpr float LocalSawVoicePriority = 31.5f;
	constexpr float KillVoicePriority = 31.f;
	constexpr float SawMaskDb = -6.5f;
	constexpr double SawFocusSeconds = 0.15;
	constexpr double SawRecoverySeconds = 0.10;
	constexpr double GenericShotInterval = 0.075;
	constexpr double WeaponShotInterval = 0.050;

	float LinearGain(float Decibels)
	{
		return FMath::Pow(10.f, Decibels / 20.f);
	}

	void TraceMix(WS2Audio::ESfx Sfx, const TCHAR* Bus, float GainDb, int32 Variation, int32 Active,
		const TCHAR* Action, double Time, const AActor* Source = nullptr, const TCHAR* Reason = TEXT("none"),
		int32 BusActive = INDEX_NONE, bool bOwnWeapon = false, float Priority = 0.f)
	{
		static const bool bTrace = []
		{
			int32 Requested = 0;
			return FParse::Value(FCommandLine::Get(), TEXT("ws2audiomixtrace="), Requested) && Requested > 0;
		}();
		if (bTrace)
		{
			const FString SourceName = Source ? Source->GetName() : TEXT("world");
			WS2PackageTrace::Write(FString::Printf(
				TEXT("AUDIO MIX sfx=%s bus=%s gainDb=%.2f variation=%d active=%d action=%s time=%.6f source=%s reason=%s busActive=%d ownWeapon=%d priority=%.1f"),
				WS2Audio::Detail::CueName(Sfx), Bus, GainDb, Variation, Active, Action, Time,
				*SourceName, Reason, BusActive, bOwnWeapon ? 1 : 0, Priority));
		}
	}
}

UWS2AudioMixSubsystem::FCuePolicy UWS2AudioMixSubsystem::GetPolicy(WS2Audio::ESfx Sfx)
{
	using WS2Audio::ESfx;
	if (Sfx >= ESfx::WeaponCrate && Sfx <= ESfx::WeaponPetraRuestungsbrecher)
	{
		return {EBus::Combat, -6.f, WeaponShotInterval, 16.f};
	}
	if (WS2Audio::Detail::IsWeaponHitCue(Sfx))
	{
		return {EBus::Combat, -4.f, 0.058, 24.f};
	}
	switch (Sfx)
	{
	case ESfx::Shot:          return {EBus::Combat,  -6.f, GenericShotInterval, 16.f};
	case ESfx::WeaponSmg:
	case ESfx::WeaponChaingun: return {EBus::Combat, -7.f, WeaponShotInterval, 16.f};
	case ESfx::WeaponRail:
	case ESfx::WeaponTesla:
	case ESfx::WeaponNotes:
	case ESfx::WeaponSonic:
	case ESfx::WeaponDirective: return {EBus::Combat, -6.f, WeaponShotInterval, 16.f};
	case ESfx::WeaponDart:    return {EBus::Combat, -5.f, WeaponShotInterval, 16.f};
	case ESfx::WeaponKnife:   return {EBus::Combat, -5.f, WeaponShotInterval, 16.f};
	case ESfx::WeaponChainsaw: return {EBus::Combat, -8.f, 0.073, 18.f};
	case ESfx::WeaponPistol:
	case ESfx::WeaponShotgun:
	case ESfx::WeaponSniper:
	case ESfx::WeaponWater:
	case ESfx::WeaponNunchaku:
	case ESfx::WeaponWrench:
	case ESfx::WeaponHammer: return {EBus::Combat, -5.f, WeaponShotInterval, 16.f};
	case ESfx::CoverRicochet: return {EBus::Combat, -6.f, 0.075, 19.f};
	case ESfx::CoverSplash:   return {EBus::Combat, -5.f, 0.090, 19.f};
	case ESfx::CrateBreak:    return {EBus::Combat, -1.5f, 0.075, 25.f};
	case ESfx::HitHeavy:
	case ESfx::HitMelee:
	case ESfx::HitElectric:
	case ESfx::HitSlug:
	case ESfx::HitWater:
	case ESfx::HitSonic:
	case ESfx::HitNotes:
	case ESfx::HitDirective:
	case ESfx::HitRail:
	case ESfx::HitPlasma:
	case ESfx::HitEmber:
	case ESfx::HitFrost:
	case ESfx::HitToxin:
	case ESfx::HitGravity:
	case ESfx::Hit:           return {EBus::Combat,  -4.f, 0.058, 24.f};
	case ESfx::HitBlocked:    return {EBus::Combat,  -2.f, 0.085, 32.f};
	case ESfx::Kill:          return {EBus::Combat,  -1.5f, 0.065, KillVoicePriority};
	case ESfx::HitCritical:   return {EBus::Feedback, 1.f, 0.095, 56.f};
	case ESfx::PerfectEvade:  return {EBus::Feedback, 1.5f, 0.180, 74.f};
	case ESfx::Pickup:        return {EBus::Feedback,-6.f, 0.100, 37.f};
	case ESfx::SecondaryReady: return {EBus::Feedback,-7.f, 0.350, 38.f};
	case ESfx::FlowStageUp:    return {EBus::Feedback,-2.f, 0.160, 58.f};
	case ESfx::ZugabeReady:    return {EBus::Feedback, 0.5f, 0.200, 80.f};
	case ESfx::ZugabeSpent:    return {EBus::Feedback,-0.5f, 0.200, 71.f};
	case ESfx::ContractChosen: return {EBus::Feedback,-3.f, 0.150, 45.f};
	case ESfx::ContractFulfilled: return {EBus::Feedback, 0.5f, 0.200, 78.f};
	case ESfx::ContractFailed: return {EBus::Feedback,-2.5f, 0.200, 47.f};
	case ESfx::BountySpawn:    return {EBus::Alert,   2.f, 0.200, 86.f, 0.25};
	case ESfx::BountyKill:     return {EBus::Feedback, 0.5f, 0.150, 79.f};
	case ESfx::BountyMiss:     return {EBus::Feedback,-2.f, 0.200, 49.f};
	case ESfx::ArenaKill:      return {EBus::Feedback, 0.5f, 0.075, 73.f};
	case ESfx::BrescheBreak:   return {EBus::Feedback, 0.f, 0.085, 60.f};
	case ESfx::BrescheShatter: return {EBus::Feedback, 1.f, 0.120, 74.f};
	case ESfx::DangerMeleeRunner:   return {EBus::Alert, 0.5f, 0.085, 84.f};
	case ESfx::DangerMeleeWalker:   return {EBus::Alert, 0.8f, 0.095, 86.f};
	case ESfx::DangerRangedBolt:    return {EBus::Alert, 0.6f, 0.080, 82.f};
	case ESfx::DangerRangedSpitter: return {EBus::Alert, 0.6f, 0.085, 83.f};
	case ESfx::DangerRangedBurst:   return {EBus::Alert, 1.0f, 0.100, 87.f};
	case ESfx::DangerMortar:        return {EBus::Alert, 1.2f, 0.110, 88.f};
	case ESfx::DangerExploder:      return {EBus::Alert, 1.0f, 0.095, 86.f};
	case ESfx::DangerBossRing:      return {EBus::Alert, 1.4f, 0.105, 90.f};
	case ESfx::DangerBossFan:       return {EBus::Alert, 1.4f, 0.105, 91.f};
	case ESfx::DangerBossCross:     return {EBus::Alert, 1.4f, 0.110, 92.f};
	case ESfx::DangerBossScatter:   return {EBus::Alert, 1.4f, 0.110, 91.f};
	case ESfx::DangerBossCharge:    return {EBus::Alert, 1.6f, 0.115, 94.f};
	case ESfx::DangerBossBulwark:   return {EBus::Alert, 1.2f, 0.105, 90.f};
	case ESfx::DangerBossMend:      return {EBus::Alert, 1.2f, 0.105, 89.f};
	case ESfx::DangerBossBlink:     return {EBus::Alert, 1.2f, 0.100, 90.f};
	case ESfx::DangerBossRally:     return {EBus::Alert, 1.2f, 0.105, 89.f};
	case ESfx::BossSigKurhaus:      return {EBus::Alert, 1.6f, 0.125, 86.f, 0.30f};
	case ESfx::BossSigNerobahn:     return {EBus::Alert, 1.4f, 0.115, 84.f, 0.28f};
	case ESfx::BossSigKochbrunnen:  return {EBus::Alert, 1.4f, 0.120, 84.f, 0.26f};
	case ESfx::BossSigRogueki:      return {EBus::Alert, 1.5f, 0.110, 85.f, 0.28f};
	case ESfx::BossSigBergbahn:     return {EBus::Alert, 1.6f, 0.120, 86.f, 0.30f};
	case ESfx::BossSigSirenkollektiv: return {EBus::Alert, 1.3f, 0.120, 84.f, 0.24f};
	case ESfx::BossSigThermalquelle: return {EBus::Alert, 1.5f, 0.120, 85.f, 0.28f};
	case ESfx::BossSigMarktturm:    return {EBus::Alert, 1.7f, 0.125, 86.f, 0.32f};
	case ESfx::WeaponTierUp:        return {EBus::Feedback, 0.8f, 0.220, 82.f, 0.20f};
	case ESfx::FusionComplete:      return {EBus::Feedback, 1.6f, 0.360, 89.f, 0.30f};
	case ESfx::CoopSignalDown:        return {EBus::Alert, -1.0f, 0.200, 88.f, 0.28f};
	case ESfx::CoopSignalRevive:      return {EBus::Feedback, 0.0f, 0.180, 78.f};
	case ESfx::CoopSignalReady:       return {EBus::Feedback, -2.0f, 0.160, 62.f};
	case ESfx::CoopSignalSlap:        return {EBus::Feedback, -1.0f, 0.120, 70.f};
	case ESfx::CoopSignalAbility:     return {EBus::Feedback, -3.0f, 0.120, 56.f};
	case ESfx::CoopSignalZugabeReady: return {EBus::Feedback, 0.0f, 0.200, 81.f};
	case ESfx::CoopSignalZugabe:      return {EBus::Feedback, -1.0f, 0.180, 74.f};
	case ESfx::CoopSignalEvade:       return {EBus::Feedback, -1.5f, 0.160, 70.f};
	case ESfx::ArenaMoodKurpark:      return {EBus::Feedback, 0.6f, 1.200, 93.f, 0.18f};
	case ESfx::ArenaMoodInnenstadt:   return {EBus::Feedback, 0.4f, 1.200, 93.f, 0.18f};
	case ESfx::ArenaMoodSchlachthof:  return {EBus::Feedback, 0.8f, 1.200, 94.f, 0.20f};
	case ESfx::ArenaMoodLabor:        return {EBus::Feedback, 0.2f, 1.200, 93.f, 0.16f};
	case ESfx::ArenaMoodRheinufer:    return {EBus::Feedback, 0.5f, 1.200, 94.f, 0.18f};
	case ESfx::ArenaMoodWarmerdamm:   return {EBus::Feedback, 0.8f, 1.200, 95.f, 0.20f};
	case ESfx::ArenaMoodNeroberg:     return {EBus::Feedback, 0.6f, 1.200, 94.f, 0.18f};
	case ESfx::LevelUp:       return {EBus::Feedback,-1.f, 0.180, 64.f};
	case ESfx::Wave:          return {EBus::Feedback,-2.f, 0.200, 52.f};
	case ESfx::Shop:          return {EBus::Feedback,-3.f, 0.125, 45.f};
	case ESfx::Ability:       return {EBus::Feedback,-1.f, 0.120, 60.f};
	case ESfx::AbilityImpact: return {EBus::Feedback, 0.f, 0.135, 66.f};
	case ESfx::Revive:        return {EBus::Alert,   -1.f, 0.150, 76.f};
	case ESfx::Boss:          return {EBus::Alert,    0.f, 0.300, 83.f, 0.50};
	case ESfx::Down:          return {EBus::Alert,    0.f, 0.180, 90.f, 0.42};
	case ESfx::Win:           return {EBus::Alert,    0.f, 0.250, 92.f, 0.50};
	case ESfx::BossWarning:   return {EBus::Alert,    2.f, 0.125, 96.f, 0.44};
	case ESfx::BossDownStone:
	case ESfx::BossDownMetal: return {EBus::Alert,    1.f, 0.240, 98.f, 0.42};
	case ESfx::Defeat:        return {EBus::Alert,    0.f, 0.300, 100.f, 0.58};
	default:                  return {EBus::Combat,  -6.f, 0.100, 15.f};
	}
}

const TCHAR* UWS2AudioMixSubsystem::BusName(EBus Bus)
{
	switch (Bus)
	{
	case EBus::Alert: return TEXT("alert");
	case EBus::Feedback: return TEXT("feedback");
	default: return TEXT("combat");
	}
}

void UWS2AudioMixSubsystem::Play(WS2Audio::ESfx Sfx, const FVector& Location, float Volume, const AActor* Source)
{
	UWorld* World = GetWorld();
	if (!World || Volume <= 0.f)
	{
		return;
	}
	const FCuePolicy Policy = GetPolicy(Sfx);
	const double Now = FPlatformTime::Seconds();
	const uint8 Key = static_cast<uint8>(Sfx);
	const uint8 CadenceKey = static_cast<uint8>(WS2Audio::Detail::HitCadenceCue(Sfx));
	RemoveExpired(Now);
	const TCHAR* Bus = BusName(Policy.Bus);

	const bool bWeaponShot = Sfx == WS2Audio::ESfx::Shot || WS2Audio::Detail::IsWeaponCue(Sfx);
	const APawn* Shooter = bWeaponShot ? Cast<APawn>(Source) : nullptr;
	const bool bOwnWeapon = Shooter && Shooter->IsPlayerControlled() && Shooter->IsLocallyControlled();
	const bool bOwnSaw = bOwnWeapon && Sfx == WS2Audio::ESfx::WeaponChainsaw;
	const bool bCompetesWithSaw = WS2Audio::Detail::CompetesWithSaw(Sfx);
	const float GainDb = Policy.GainDb + MasterGainDb + (bOwnSaw ? LocalSawBoostDb : 0.f);
	const float BasePriority = bOwnSaw ? LocalSawVoicePriority : Policy.Priority;
	const FObjectKey Owner(Source);
	const uint64 WeaponKey = HashCombine(GetTypeHash(Owner), static_cast<uint64>(Key));
	const double* Last = bWeaponShot ? LastWeaponByOwner.Find(WeaponKey) : LastPlayed.Find(CadenceKey);
	if (Last && Now - *Last < Policy.Interval)
	{
		TraceMix(Sfx, Bus, GainDb, INDEX_NONE, Voices.Num(), TEXT("limit"), Now,
			Source, bWeaponShot ? TEXT("owner_cadence") : TEXT("cue_cadence"));
		return;
	}

	int32 BusCount = 0;
	int32 OwnWeaponVoices = 0;
	for (const FActiveVoice& Voice : Voices)
	{
		if (Voice.Bus == Policy.Bus)
		{
			++BusCount;
			OwnWeaponVoices += Voice.bOwnWeapon ? 1 : 0;
		}
	}
	const float VoicePriority = WS2Audio::Detail::CombatVoicePriority(
		BasePriority, bOwnWeapon, OwnWeaponVoices + 1);
	const int32 BusLimit = Policy.Bus == EBus::Combat ? 6 : (Policy.Bus == EBus::Feedback ? 5 : 3);
	if (BusCount >= BusLimit)
	{
		int32 WeakestVoice = INDEX_NONE;
		float WeakestPriority = TNumericLimits<float>::Max();
		for (int32 Index = 0; Index < Voices.Num(); ++Index)
		{
			const FActiveVoice& Voice = Voices[Index];
			if (Voice.Bus != Policy.Bus)
			{
				continue;
			}
			const float Priority = WS2Audio::Detail::CombatVoicePriority(Voice.Priority, Voice.bOwnWeapon, OwnWeaponVoices);
			if (Priority < WeakestPriority)
			{
				WeakestVoice = Index;
				WeakestPriority = Priority;
			}
		}

		if (WeakestVoice == INDEX_NONE || WeakestPriority >= VoicePriority)
		{
			TraceMix(Sfx, Bus, GainDb, INDEX_NONE, Voices.Num(), TEXT("limit"), Now,
				Source, TEXT("voice_budget"), BusCount, bOwnWeapon, VoicePriority);
			return;
		}
		if (UAudioComponent* OldComponent = Voices[WeakestVoice].Component.Get())
		{
			OldComponent->Stop();
		}
		Voices.RemoveAtSwap(WeakestVoice);
		--BusCount;
	}

	int32& NextTake = NextVariation.FindOrAdd(Key);
	const int32 Variation = NextTake;
	NextTake = (NextTake + 1) % TakesFor(Sfx);
	const bool bCanPlay = WS2Audio::Detail::HasPlaybackDevice(*World);
	const TArray<int16>* Pcm = bCanPlay ? &GetClip(Sfx, Variation) : nullptr;
	if (Pcm && Pcm->IsEmpty())
	{
		return;
	}

	if (Policy.DuckHold > 0.0)
	{
		const double NextDuckUntil = Now + Policy.DuckHold;
		const bool bChangingDuck = CombatGainDb >= -0.01f || NextDuckUntil > DuckUntil;
		DuckCue = Sfx;
		DuckUntil = FMath::Max(DuckUntil, NextDuckUntil);
		ApplyVoiceGains(CombatDuckDb, SawMaskGainDb);
		if (bChangingDuck)
		{
			TraceMix(Sfx, TEXT("combat"), CombatDuckDb, INDEX_NONE, Voices.Num(), TEXT("duck"), Now, Source);
		}
	}

	if (bOwnSaw && bCanPlay && WS2Settings::EffectsGain() > 0.f)
	{
		SawFocusUntil = Now + SawFocusSeconds;
		ApplyVoiceGains(CombatGainDb, SawMaskDb);
	}
	const float AttenuationDb = Policy.Bus == EBus::Combat
		? WS2Audio::Detail::CombatAttenuation(CombatGainDb, SawMaskGainDb, bCompetesWithSaw) : 0.f;
	const float BaseGain = FMath::Clamp(Volume, 0.f, 1.f) * LinearGain(GainDb);
	const float AppliedGain = BaseGain * WS2Settings::EffectsGain() * LinearGain(AttenuationDb);
	if (Pcm)
	{
		USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
		Wave->SetSampleRate(WS2Audio::Palette::SampleRate);
		Wave->NumChannels = 1;
		Wave->Duration = static_cast<float>(Pcm->Num()) / WS2Audio::Palette::SampleRate;
		Wave->bLooping = false;
		Wave->Priority = VoicePriority;
		Wave->bBypassVolumeScaleForPriority = Policy.Bus == EBus::Alert;
		Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm->GetData()), Pcm->Num() * sizeof(int16));
		UAudioComponent* Component = Location.IsNearlyZero()
			? UGameplayStatics::SpawnSound2D(World, Wave, AppliedGain)
			: UGameplayStatics::SpawnSoundAtLocation(World, Wave, Location, FRotator::ZeroRotator, AppliedGain);
		if (Component)
		{
			// Procedural voices provide silence after their queue empties, so retire the component explicitly.
			Voices.Add({Component, Policy.Bus, Now + Wave->Duration + 0.035, BaseGain, BasePriority, bOwnWeapon, bCompetesWithSaw});
			++BusCount;
		}
	}
	if (bWeaponShot)
	{
		LastWeaponByOwner.Add(WeaponKey, Now);
		for (auto It = LastWeaponByOwner.CreateIterator(); It; ++It)
		{
			if (Now - It.Value() >= GenericShotInterval)
			{
				It.RemoveCurrent();
			}
		}
	}
	else
	{
		LastPlayed.Add(CadenceKey, Now);
	}
	TraceMix(Sfx, Bus, GainDb + AttenuationDb,
		Variation, Voices.Num(), TEXT("play"), Now, Source, TEXT("none"), BusCount, bOwnWeapon, VoicePriority);
	WS2Audio::Detail::TraceTrigger(*World, Sfx, Location, AppliedGain, Source);
}

const TArray<int16>& UWS2AudioMixSubsystem::GetClip(WS2Audio::ESfx Cue, int32 Variation)
{
	const int32 Key = static_cast<uint8>(Cue) * NumVariations + Variation;
	TArray<int16>& Pcm = ClipCache.FindOrAdd(Key);
	if (Pcm.IsEmpty())
	{
		WS2Audio::Palette::Generate(Cue, Variation, Pcm);
	}
	return Pcm;
}

void UWS2AudioMixSubsystem::PrimeCue(WS2Audio::ESfx Cue)
{
	for (int32 Variation = 0; Variation < TakesFor(Cue); ++Variation)
	{
		GetClip(Cue, Variation);
	}
}

void UWS2AudioMixSubsystem::RemoveExpired(double Now)
{
	for (int32 Index = Voices.Num() - 1; Index >= 0; --Index)
	{
		FActiveVoice& Voice = Voices[Index];
		UAudioComponent* Component = Voice.Component.Get();
		if (!Component || Now >= Voice.EndsAt)
		{
			if (Component)
			{
				Component->Stop();
			}
			Voices.RemoveAtSwap(Index);
		}
	}
}

void UWS2AudioMixSubsystem::ApplyVoiceGains(float AlertDb, float SawDb, bool bUserGainChanged)
{
	const bool bAlertChanged = AlertDb != CombatGainDb;
	const bool bSawChanged = SawDb != SawMaskGainDb;
	if (!bUserGainChanged && !bAlertChanged && !bSawChanged)
	{
		return;
	}
	CombatGainDb = AlertDb;
	SawMaskGainDb = SawDb;
	for (const FActiveVoice& Voice : Voices)
	{
		const bool bCombat = Voice.Bus == EBus::Combat;
		if (bUserGainChanged || (bCombat && (bAlertChanged || Voice.bCompetesWithSaw)))
		{
			if (UAudioComponent* Component = Voice.Component.Get())
			{
				const float DuckGain = bCombat
					? LinearGain(WS2Audio::Detail::CombatAttenuation(AlertDb, SawDb, Voice.bCompetesWithSaw)) : 1.f;
				Component->SetVolumeMultiplier(Voice.BaseGain * UserGain * DuckGain);
			}
		}
	}
}

void UWS2AudioMixSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double Now = FPlatformTime::Seconds();
	RemoveExpired(Now);
	const float DesiredUserGain = WS2Settings::EffectsGain();
	const bool bUserGainChanged = DesiredUserGain != UserGain;
	UserGain = DesiredUserGain;
	float AlertDb = CombatGainDb;
	float SawDb = SawMaskGainDb;
	if (CombatGainDb < 0.f && Now >= DuckUntil)
	{
		const float Recovery = static_cast<float>(FMath::Clamp((Now - DuckUntil) / RecoverySeconds, 0.0, 1.0));
		AlertDb = CombatDuckDb * (1.f - Recovery);
		if (Recovery >= 1.f)
		{
			TraceMix(DuckCue, TEXT("combat"), 0.f, INDEX_NONE, Voices.Num(), TEXT("restore"), Now);
		}
	}
	if (SawMaskGainDb < 0.f && Now >= SawFocusUntil)
	{
		const float Recovery = static_cast<float>(FMath::Clamp((Now - SawFocusUntil) / SawRecoverySeconds, 0.0, 1.0));
		SawDb = SawMaskDb * (1.f - Recovery);
	}
	ApplyVoiceGains(AlertDb, SawDb, bUserGainChanged);
}

bool UWS2AudioMixSubsystem::IsTickable() const
{
	return !Voices.IsEmpty() || CombatGainDb < 0.f || SawMaskGainDb < 0.f;
}

TStatId UWS2AudioMixSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UWS2AudioMixSubsystem, STATGROUP_Tickables);
}

void UWS2AudioMixSubsystem::ResetVoices()
{
	for (const FActiveVoice& Voice : Voices)
	{
		if (UAudioComponent* Component = Voice.Component.Get())
		{
			Component->Stop();
		}
	}
	Voices.Reset();
	LastPlayed.Reset();
	LastWeaponByOwner.Reset();
	NextVariation.Reset();
	CombatGainDb = 0.f;
	DuckUntil = 0.0;
	SawMaskGainDb = 0.f;
	SawFocusUntil = 0.0;
}

void UWS2AudioMixSubsystem::Deinitialize()
{
	ResetVoices();
	Super::Deinitialize();
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CombatVoiceBudgetTest, "WS2.Combat.Audio.LocalWeaponVoice",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CombatVoiceBudgetTest::RunTest(const FString& Parameters)
{
	using WS2Audio::Detail::CombatVoicePriority;
	constexpr float Shot = 16.f;
	constexpr float Hit = 24.f;
	constexpr float Kill = 26.f;
	constexpr float Block = 32.f;
	const float Protected = CombatVoicePriority(Shot, true, 1);
	TestTrue(TEXT("a first or last local shot outranks an ordinary impact or kill"), Protected > Hit && Protected > Kill);
	TestTrue(TEXT("a shield still outranks the local shot"), CombatVoicePriority(Block, false, 1) > Protected);
	TestEqual(TEXT("extra simultaneous local shots use their normal priority"), CombatVoicePriority(Shot, true, 2), Shot);
	TestEqual(TEXT("teammate shots retain their original priority"), CombatVoicePriority(Shot, false, 1), Shot);
	TestEqual(TEXT("world feedback keeps its original priority"), CombatVoicePriority(Hit, false, 1), Hit);
	using namespace WS2Audio;
	TestTrue(TEXT("Saw focus reduces ordinary combat voices while preserving blocks and the local saw"),
		Detail::CompetesWithSaw(ESfx::HitMelee) && Detail::CompetesWithSaw(ESfx::Kill)
		&& !Detail::CompetesWithSaw(ESfx::HitBlocked) && !Detail::CompetesWithSaw(ESfx::WeaponChainsaw)
		&& Detail::CombatAttenuation(0.f, SawMaskDb, true) == SawMaskDb
		&& Detail::CombatAttenuation(CombatDuckDb, SawMaskDb, true) == CombatDuckDb
		&& Detail::CombatAttenuation(0.f, SawMaskDb, false) == 0.f
		&& LocalSawVoicePriority > KillVoicePriority && LocalSawVoicePriority < Block);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ImpactFamilyAudioTest, "WS2.Combat.Audio.ImpactFamilyRouting",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ImpactFamilyAudioTest::RunTest(const FString& Parameters)
{
	using namespace WS2Audio;
	using Detail::WeaponContactCue;
	using Detail::HitCadenceCue;

	TestTrue(TEXT("shotgun and chain gun use the heavy contact, slug has its own punch"),
		WeaponContactCue(EWS2WeaponStyle::Scatter) == ESfx::HitHeavy &&
		WeaponContactCue(EWS2WeaponStyle::Slug) == ESfx::HitSlug &&
		WeaponContactCue(EWS2WeaponStyle::Brass, EWS2ProjectileSilhouette::Chaingun) == ESfx::HitHeavy);
	TestTrue(TEXT("melee, electrical and rail hits have distinct contacts"),
		WeaponContactCue(EWS2WeaponStyle::Steel) == ESfx::HitMelee &&
		WeaponContactCue(EWS2WeaponStyle::Storm) == ESfx::HitElectric &&
		WeaponContactCue(EWS2WeaponStyle::Rail) == ESfx::HitRail);
	TestTrue(TEXT("standard light and unprofiled hits use the generic sound"),
		WeaponContactCue(EWS2WeaponStyle::Brass, EWS2ProjectileSilhouette::Smg) == ESfx::Hit &&
		WeaponContactCue(EWS2WeaponStyle::Count) == ESfx::Hit);
	TestTrue(TEXT("water has its own wet contact"),
		WeaponContactCue(EWS2WeaponStyle::Water) == ESfx::HitWater);
	TArray<ESfx> StyleCues;
	for (int32 RawStyle = 0; RawStyle < static_cast<int32>(EWS2WeaponStyle::Count); ++RawStyle)
	{
		const ESfx Cue = WeaponContactCue(static_cast<EWS2WeaponStyle>(RawStyle));
		TestFalse(TEXT("every weapon style has its own normal contact cue"), StyleCues.Contains(Cue));
		StyleCues.Add(Cue);
	}
	TestEqual(TEXT("all weapon styles keep distinct contact cues"), StyleCues.Num(), 15);
	TestTrue(TEXT("blocks and crits keep their own budgets"),
		HitCadenceCue(ESfx::HitBlocked) == ESfx::HitBlocked &&
		HitCadenceCue(ESfx::HitCritical) == ESfx::HitCritical);

	TArray<ESfx> ContactCues = { ESfx::HitHeavy, ESfx::HitMelee, ESfx::HitElectric, ESfx::Hit };
	for (int32 RawCue = static_cast<int32>(ESfx::HitSlug); RawCue <= static_cast<int32>(ESfx::HitGravity); ++RawCue)
	{
		ContactCues.Add(static_cast<ESfx>(RawCue));
	}
	TArray<TArray<int16>> ContactClips;
	for (const ESfx Cue : ContactCues)
	{
		TestTrue(TEXT("normal contacts share the original cadence"), HitCadenceCue(Cue) == ESfx::Hit);
		for (int32 Variation = 0; Variation < Palette::VariationCount; ++Variation)
		{
			TArray<int16> Clip;
			Palette::Generate(Cue, Variation, Clip);
			TestTrue(TEXT("contact takes are short and distinct"), Clip.Num() > 0 &&
				Clip.Num() <= FMath::RoundToInt(0.112f * Palette::SampleRate) && !ContactClips.Contains(Clip));
			ContactClips.Add(MoveTemp(Clip));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SecondaryReadyAudioTest, "WS2.Audio.SecondaryReadyCue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SecondaryReadyAudioTest::RunTest(const FString& Parameters)
{
	using namespace WS2Audio;
	FSecondaryReadyCueTracker Tracker;
	TestFalse(TEXT("no secondary before purchase"), Tracker.Update(false, false));
	TestFalse(TEXT("buying a ready secondary does not play the cooldown cue"), Tracker.Update(true, true));
	TestFalse(TEXT("an already ready secondary stays silent"), Tracker.Update(true, true));
	TestFalse(TEXT("firing starts the cooldown silently"), Tracker.Update(true, false));
	TestFalse(TEXT("still cooling stays silent"), Tracker.Update(true, false));
	TestTrue(TEXT("finishing the cooldown plays the cue once"), Tracker.Update(true, true));
	TestFalse(TEXT("the ready state does not repeat the cue"), Tracker.Update(true, true));
	TestFalse(TEXT("a second cooldown is silent"), Tracker.Update(true, false));
	TestTrue(TEXT("a second ready transition cues again"), Tracker.Update(true, true));
	TestFalse(TEXT("removing the secondary resets the edge"), Tracker.Update(false, false));
	TestFalse(TEXT("re-equipping while ready stays silent"), Tracker.Update(true, true));
	TestFalse(TEXT("equipping a cooling secondary arms the tracker"), Tracker.Update(true, false));
	TestTrue(TEXT("the cooling secondary cues when it becomes ready"), Tracker.Update(true, true));

	TestEqual(TEXT("the ready cue has a stable trace name"),
		FString(Detail::CueName(ESfx::SecondaryReady)), FString(TEXT("secondary_ready")));
	TestFalse(TEXT("the ready cue is not routed as a weapon shot"), Detail::IsWeaponCue(ESfx::SecondaryReady));
	TArray<TArray<int16>> Clips;
	for (int32 Variation = 0; Variation < Palette::VariationCount; ++Variation)
	{
		TArray<int16> Clip;
		Palette::Generate(ESfx::SecondaryReady, Variation, Clip);
		TestTrue(TEXT("each ready cue take has samples"), !Clip.IsEmpty()
			&& Clip.Num() <= FMath::RoundToInt(0.25f * Palette::SampleRate));
		TestFalse(TEXT("each ready cue take is distinct"), Clips.Contains(Clip));
		Clips.Add(MoveTemp(Clip));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2AudioCoverageTest, "WS2.Audio.FullCoverage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2AudioCoverageTest::RunTest(const FString& Parameters)
{
	using namespace WS2Audio;
	const int32 CueCount = static_cast<int32>(ESfx::ArenaMoodNeroberg) + 1;
	TestTrue(TEXT("The cue palette covers every registered SFX"), CueCount >= 123);
	TestEqual(TEXT("Coverage reaches the final arena mood cue"),
		CueCount, static_cast<int32>(ESfx::ArenaMoodNeroberg) + 1);
	for (int32 RawCue = 0; RawCue < CueCount; ++RawCue)
	{
		const ESfx Cue = static_cast<ESfx>(RawCue);
		const FString Name(Detail::CueName(Cue));
		TestTrue(*FString::Printf(TEXT("Cue %d has a trace name"), RawCue), !Name.IsEmpty() && Name != TEXT("unknown"));
		TArray<TArray<int16>> Takes;
		const int32 Variations = IsBossDefeatCue(Cue) ? 1 : Palette::VariationCount;
		for (int32 Variation = 0; Variation < Variations; ++Variation)
		{
			TArray<int16> Pcm;
			Palette::Generate(Cue, Variation, Pcm);
			int32 Peak = 0;
			for (const int16 Sample : Pcm)
			{
				Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Sample)));
			}
			TestTrue(*FString::Printf(TEXT("%s take %d has audible samples"), *Name, Variation),
				!Pcm.IsEmpty() && Peak >= 512);
			if (Variations > 1)
			{
				TestFalse(*FString::Printf(TEXT("%s take %d is distinct"), *Name, Variation), Takes.Contains(Pcm));
				Takes.Add(MoveTemp(Pcm));
			}
		}
	}

	for (int32 RawCue = 0; RawCue <= static_cast<int32>(WS2MenuAudio::ECue::Reward); ++RawCue)
	{
		FString Relative(WS2MenuAudio::CueAssetPath(static_cast<WS2MenuAudio::ECue>(RawCue)));
		Relative.RemoveFromStart(TEXT("/Game/"));
		int32 DotIndex = INDEX_NONE;
		if (Relative.FindLastChar(TEXT('.'), DotIndex)) { Relative.LeftInline(DotIndex); }
		const FString AssetFile = FPaths::Combine(FPaths::ProjectContentDir(), Relative + TEXT(".uasset"));
		TestTrue(*FString::Printf(TEXT("Menu cue asset exists: %s"), *Relative), FPaths::FileExists(AssetFile));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2VolumeMixTest, "WS2.Audio.VolumeMix",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2VolumeMixTest::RunTest(const FString& Parameters)
{
	if (!TestNotNull(TEXT("config cache"), GConfig)) { return false; }
	struct FScopedAudioFixture
	{
		FString OriginalIni = GGameUserSettingsIni;
		float OriginalMaster = WS2Settings::Level(WS2Settings::EVolume::Master);
		float OriginalMusic = WS2Settings::Level(WS2Settings::EVolume::Music);
		float OriginalEffects = WS2Settings::Level(WS2Settings::EVolume::Effects);
		bool bOriginalMusicEnabled = UWS2MusicSubsystem::IsMusicEnabled();
		FString TestIni;
		FScopedAudioFixture()
		{
			TestIni = FConfigCacheIni::NormalizeConfigIniPath(FPaths::CreateTempFilename(
				*FPaths::ProjectSavedDir(), TEXT("WS2AudioVolume-"), TEXT(".ini")));
			GConfig->Add(TestIni, FConfigFile());
			GGameUserSettingsIni = TestIni;
		}
		~FScopedAudioFixture()
		{
			WS2Settings::SetLevel(WS2Settings::EVolume::Master, OriginalMaster);
			WS2Settings::SetLevel(WS2Settings::EVolume::Music, OriginalMusic);
			WS2Settings::SetLevel(WS2Settings::EVolume::Effects, OriginalEffects);
			UWS2MusicSubsystem::SetMusicEnabled(bOriginalMusicEnabled);
			GGameUserSettingsIni = OriginalIni;
			GConfig->UnloadFile(TestIni);
			IFileManager::Get().Delete(*TestIni, false, true);
		}
	} Fixture;

	WS2Settings::SetLevel(WS2Settings::EVolume::Master, 0.8f);
	WS2Settings::SetLevel(WS2Settings::EVolume::Music, 0.5f);
	WS2Settings::SetLevel(WS2Settings::EVolume::Effects, 0.25f);
	TestTrue(TEXT("Master and music multiply into music gain"), FMath::IsNearlyEqual(WS2Settings::MusicGain(), 0.4f, 0.001f));
	TestTrue(TEXT("Master and effects multiply into effects gain"), FMath::IsNearlyEqual(WS2Settings::EffectsGain(), 0.2f, 0.001f));
	int32 StoredMaster = 0;
	TestTrue(TEXT("Volume persists in WS2.Audio"),
		GConfig->GetInt(TEXT("WS2.Audio"), TEXT("MasterPercent"), StoredMaster, Fixture.TestIni) && StoredMaster == 80);
	WS2Settings::SetLevel(WS2Settings::EVolume::Master, 2.f);
	TestEqual(TEXT("Volume clamps at 100 percent"), WS2Settings::Level(WS2Settings::EVolume::Master), 1.f);
	WS2Settings::SetLevel(WS2Settings::EVolume::Master, -1.f);
	TestEqual(TEXT("Volume clamps at 0 percent"), WS2Settings::Level(WS2Settings::EVolume::Master), 0.f);
	UWS2MusicSubsystem::SetMusicEnabled(false);
	TestFalse(TEXT("Music can be switched off independently"), UWS2MusicSubsystem::IsMusicEnabled());
	bool bStoredEnabled = true;
	TestTrue(TEXT("Music toggle persists in WS2.Audio"),
		GConfig->GetBool(TEXT("WS2.Audio"), TEXT("MusicEnabled"), bStoredEnabled, Fixture.TestIni) && !bStoredEnabled);
	UWS2MusicSubsystem::SetMusicEnabled(true);
	TestTrue(TEXT("Music can be enabled again"), UWS2MusicSubsystem::IsMusicEnabled());
	return true;
}
#endif
