#include "WS2Audio.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "CoreGlobals.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2AudioMix.h"
#include "WS2AudioPalette.h"
#include "WS2BossDefeatAudio.h"
#include "WS2ImpactAudio.h"
#include "WS2PackageTrace.h"
#include "WS2Settings.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Audio, Log, All);

namespace
{
	constexpr int32 PlaybackPcmSampleRate = WS2Audio::Palette::SampleRate;

	bool UsesLegacyMix()
	{
		static const bool bLegacy = []
		{
			FString Mode;
			return (FParse::Value(FCommandLine::Get(), TEXT("ws2audiomix="), Mode) &&
				Mode.Equals(TEXT("legacy"), ESearchCase::IgnoreCase)) ||
				FParse::Param(FCommandLine::Get(), TEXT("ws2legacymix"));
		}();
		return bLegacy;
	}

	struct FVoice
	{
		float StartFreq = 440.f;
		float EndFreq = 440.f;
		float Duration = 0.12f;
		float Noise = 0.f;
		float Volume = 0.5f;
		bool bSquare = false;
		bool bArpeggio = false;
	};

	FVoice VoiceFor(WS2Audio::ESfx Sfx)
	{
		switch (Sfx)
		{
		case WS2Audio::ESfx::Shot:     return { 980.f, 260.f, 0.075f, 0.28f, 0.32f, true, false };
		case WS2Audio::ESfx::Hit:      return { 300.f, 90.f, 0.055f, 0.42f, 0.30f, false, false };
		case WS2Audio::ESfx::Kill:     return { 430.f, 105.f, 0.13f, 0.24f, 0.48f, false, false };
		case WS2Audio::ESfx::Pickup:   return { 760.f, 1320.f, 0.14f, 0.04f, 0.34f, false, false };
		case WS2Audio::ESfx::LevelUp:  return { 523.f, 1046.f, 0.38f, 0.02f, 0.38f, false, true };
		case WS2Audio::ESfx::Wave:     return { 130.f, 260.f, 0.48f, 0.06f, 0.34f, false, false };
		case WS2Audio::ESfx::Boss:     return { 58.f, 36.f, 0.95f, 0.16f, 0.42f, false, false };
		case WS2Audio::ESfx::Down:     return { 220.f, 55.f, 0.55f, 0.12f, 0.38f, false, false };
		case WS2Audio::ESfx::Shop:     return { 660.f, 990.f, 0.22f, 0.02f, 0.30f, false, false };
		case WS2Audio::ESfx::Win:      return { 523.f, 1046.f, 0.70f, 0.02f, 0.45f, false, true };
		case WS2Audio::ESfx::Ability:  return { 172.f, 690.f, 0.27f, 0.08f, 0.40f, false, true };
		case WS2Audio::ESfx::AbilityImpact: return { 116.f, 49.f, 0.29f, 0.25f, 0.45f, false, false };
		case WS2Audio::ESfx::BossWarning: return { 112.f, 366.f, 0.34f, 0.14f, 0.48f, true, false };
		case WS2Audio::ESfx::Defeat: return { 166.f, 47.f, 0.92f, 0.09f, 0.48f, false, false };
		case WS2Audio::ESfx::Revive: return { 294.f, 586.f, 0.33f, 0.025f, 0.38f, false, false };
		case WS2Audio::ESfx::PerfectEvade: return { 660.f, 1320.f, 0.26f, 0.02f, 0.42f, false, true };
		default:                       return {};
		}
	}

	void GeneratePcm(WS2Audio::ESfx Sfx, TArray<int16>& OutPcm)
	{
		if (WS2Audio::IsBossDefeatCue(Sfx))
		{
			WS2BossDefeatAudio::Build(OutPcm, PlaybackPcmSampleRate, Sfx == WS2Audio::ESfx::BossDownMetal);
			return;
		}
		if (WS2Audio::IsCoverImpactCue(Sfx) || Sfx >= WS2Audio::ESfx::WeaponCrate)
		{
			WS2Audio::Palette::Generate(Sfx, 0, OutPcm);
			return;
		}

		const FVoice Voice = VoiceFor(Sfx);
		const int32 Samples = FMath::Max(1, FMath::RoundToInt(Voice.Duration * PlaybackPcmSampleRate));
		OutPcm.SetNumUninitialized(Samples);

		float Phase = 0.f;
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(PlaybackPcmSampleRate);
			const float Alpha = Index / static_cast<float>(Samples);
			float Frequency = FMath::Lerp(Voice.StartFreq, Voice.EndFreq, Alpha);
			if (Voice.bArpeggio)
			{
				const int32 Step = FMath::Clamp(FMath::FloorToInt(Alpha * 4.f), 0, 3);
				static const float Ratios[] = { 1.f, 1.25f, 1.5f, 2.f };
				Frequency = Voice.StartFreq * Ratios[Step];
			}
			Phase += 2.f * PI * Frequency / PlaybackPcmSampleRate;

			const float Attack = FMath::Min(1.f, T * 70.f);
			const float Release = FMath::Pow(FMath::Max(0.f, 1.f - Alpha), 1.35f);
			const float Envelope = Attack * Release;
			const float Tone = Voice.bSquare
				? (FMath::Sin(Phase) >= 0.f ? 1.f : -1.f)
				: FMath::Sin(Phase) + 0.22f * FMath::Sin(Phase * 2.f);
			const float Noise = FMath::Sin(T * 9173.f) * FMath::Sin(T * 2311.f);
			const float Sample = FMath::Clamp((Tone * 0.78f + Noise * Voice.Noise) * Envelope * Voice.Volume, -1.f, 1.f);
			OutPcm[Index] = static_cast<int16>(Sample * 32767.f);
		}
	}

	const TCHAR* SfxName(WS2Audio::ESfx Sfx)
	{
		if (WS2Audio::Detail::IsWeaponHitCue(Sfx))
		{
			static_assert(WS2Audio::Detail::WeaponHitCueCount == 48, "weapon hit cue table must cover all 48 weapons");
			static const TCHAR* const WeaponHitNames[] = {
				TEXT("hit_weapon_pistol"),
				TEXT("hit_weapon_smg"),
				TEXT("hit_weapon_shotgun"),
				TEXT("hit_weapon_chaingun"),
				TEXT("hit_weapon_sniper"),
				TEXT("hit_weapon_medgun"),
				TEXT("hit_weapon_shredder"),
				TEXT("hit_weapon_knife"),
				TEXT("hit_weapon_spear"),
				TEXT("hit_weapon_hammer"),
				TEXT("hit_weapon_wrench"),
				TEXT("hit_weapon_chopper"),
				TEXT("hit_weapon_nunchaku"),
				TEXT("hit_weapon_flamer"),
				TEXT("hit_weapon_railgun"),
				TEXT("hit_weapon_plasma"),
				TEXT("hit_weapon_sonic"),
				TEXT("hit_weapon_loeschwasser"),
				TEXT("hit_weapon_musiknoten"),
				TEXT("hit_weapon_nagler"),
				TEXT("hit_weapon_schrottkanone"),
				TEXT("hit_weapon_bierwerfer"),
				TEXT("hit_weapon_magnetmine"),
				TEXT("hit_weapon_taubenschwarm"),
				TEXT("hit_weapon_kettensaege"),
				TEXT("hit_weapon_laserzirkel"),
				TEXT("hit_weapon_blitzableiter"),
				TEXT("hit_weapon_ratschlaege"),
				TEXT("hit_weapon_gravgun"),
				TEXT("hit_weapon_tesla"),
				TEXT("hit_weapon_frost"),
				TEXT("hit_weapon_spore"),
				TEXT("hit_weapon_photon"),
				TEXT("hit_weapon_arc"),
				TEXT("hit_weapon_needle"),
				TEXT("hit_weapon_vortex"),
				TEXT("hit_weapon_starfall"),
				TEXT("hit_weapon_leg_rheingold"),
				TEXT("hit_weapon_leg_neroberg"),
				TEXT("hit_weapon_leg_thermal"),
				TEXT("hit_weapon_dart"),
				TEXT("hit_weapon_getraenkekisten"),
				TEXT("hit_weapon_giftblick"),
				TEXT("hit_weapon_brandmauer_schildstoss"),
				TEXT("hit_weapon_brandmauer_ordnungsgewehr"),
				TEXT("hit_weapon_leonidas_schaumfaecher"),
				TEXT("hit_weapon_david_goliathschleuder"),
				TEXT("hit_weapon_petra_ruestungsbrecher")
			};
			return WeaponHitNames[static_cast<int32>(Sfx) - static_cast<int32>(WS2Audio::ESfx::HitWeaponPistol)];
		}
		switch (Sfx)
		{
		case WS2Audio::ESfx::Shot: return TEXT("shot");
		case WS2Audio::ESfx::Hit: return TEXT("hit");
		case WS2Audio::ESfx::HitHeavy: return TEXT("hit_heavy");
		case WS2Audio::ESfx::HitMelee: return TEXT("hit_melee");
		case WS2Audio::ESfx::HitElectric: return TEXT("hit_electric");
		case WS2Audio::ESfx::HitSlug: return TEXT("hit_slug");
		case WS2Audio::ESfx::HitWater: return TEXT("hit_water");
		case WS2Audio::ESfx::HitSonic: return TEXT("hit_sonic");
		case WS2Audio::ESfx::HitNotes: return TEXT("hit_notes");
		case WS2Audio::ESfx::HitDirective: return TEXT("hit_directive");
		case WS2Audio::ESfx::HitRail: return TEXT("hit_rail");
		case WS2Audio::ESfx::HitPlasma: return TEXT("hit_plasma");
		case WS2Audio::ESfx::HitEmber: return TEXT("hit_ember");
		case WS2Audio::ESfx::HitFrost: return TEXT("hit_frost");
		case WS2Audio::ESfx::HitToxin: return TEXT("hit_toxin");
		case WS2Audio::ESfx::HitGravity: return TEXT("hit_gravity");
		case WS2Audio::ESfx::CrateBreak: return TEXT("crate_break");
		case WS2Audio::ESfx::WeaponKnife: return TEXT("weapon_knife");
		case WS2Audio::ESfx::WeaponChainsaw: return TEXT("weapon_chainsaw");
		case WS2Audio::ESfx::Kill: return TEXT("kill");
		case WS2Audio::ESfx::Pickup: return TEXT("pickup");
		case WS2Audio::ESfx::LevelUp: return TEXT("levelup");
		case WS2Audio::ESfx::Wave: return TEXT("wave");
		case WS2Audio::ESfx::Boss: return TEXT("boss");
		case WS2Audio::ESfx::Down: return TEXT("down");
		case WS2Audio::ESfx::Shop: return TEXT("shop");
		case WS2Audio::ESfx::Win: return TEXT("win");
		case WS2Audio::ESfx::Ability: return TEXT("ability");
		case WS2Audio::ESfx::AbilityImpact: return TEXT("ability_impact");
		case WS2Audio::ESfx::BossWarning: return TEXT("boss_warning");
		case WS2Audio::ESfx::Defeat: return TEXT("defeat");
		case WS2Audio::ESfx::Revive: return TEXT("revive");
		case WS2Audio::ESfx::HitBlocked: return TEXT("hit_blocked");
		case WS2Audio::ESfx::HitCritical: return TEXT("hit_critical");
		case WS2Audio::ESfx::WeaponPistol: return TEXT("weapon_pistol");
		case WS2Audio::ESfx::WeaponSmg: return TEXT("weapon_smg");
		case WS2Audio::ESfx::WeaponShotgun: return TEXT("weapon_shotgun");
		case WS2Audio::ESfx::WeaponChaingun: return TEXT("weapon_chaingun");
		case WS2Audio::ESfx::WeaponSniper: return TEXT("weapon_sniper");
		case WS2Audio::ESfx::WeaponRail: return TEXT("weapon_rail");
		case WS2Audio::ESfx::WeaponWater: return TEXT("weapon_water");
		case WS2Audio::ESfx::WeaponNunchaku: return TEXT("weapon_nunchaku");
		case WS2Audio::ESfx::WeaponTesla: return TEXT("weapon_tesla");
		case WS2Audio::ESfx::WeaponNotes: return TEXT("weapon_notes");
		case WS2Audio::ESfx::WeaponWrench: return TEXT("weapon_wrench");
		case WS2Audio::ESfx::WeaponSonic: return TEXT("weapon_sonic");
		case WS2Audio::ESfx::WeaponDirective: return TEXT("weapon_directive");
		case WS2Audio::ESfx::WeaponHammer: return TEXT("weapon_hammer");
		case WS2Audio::ESfx::BossDownStone: return TEXT("boss_down_stone");
		case WS2Audio::ESfx::BossDownMetal: return TEXT("boss_down_metal");
		case WS2Audio::ESfx::CoverRicochet: return TEXT("cover_ricochet");
		case WS2Audio::ESfx::CoverSplash: return TEXT("cover_splash");
		case WS2Audio::ESfx::WeaponDart: return TEXT("weapon_dart");
		case WS2Audio::ESfx::PerfectEvade: return TEXT("perfect_evade");
		case WS2Audio::ESfx::WeaponCrate: return TEXT("weapon_crate");
		case WS2Audio::ESfx::WeaponMedgun: return TEXT("weapon_medgun");
		case WS2Audio::ESfx::WeaponShredder: return TEXT("weapon_shredder");
		case WS2Audio::ESfx::WeaponSpear: return TEXT("weapon_spear");
		case WS2Audio::ESfx::WeaponChopper: return TEXT("weapon_chopper");
		case WS2Audio::ESfx::WeaponFlamer: return TEXT("weapon_flamer");
		case WS2Audio::ESfx::WeaponPlasma: return TEXT("weapon_plasma");
		case WS2Audio::ESfx::WeaponNagler: return TEXT("weapon_nagler");
		case WS2Audio::ESfx::WeaponSchrottkanone: return TEXT("weapon_schrottkanone");
		case WS2Audio::ESfx::WeaponBierwerfer: return TEXT("weapon_bierwerfer");
		case WS2Audio::ESfx::WeaponMagnetmine: return TEXT("weapon_magnetmine");
		case WS2Audio::ESfx::WeaponTaubenschwarm: return TEXT("weapon_taubenschwarm");
		case WS2Audio::ESfx::WeaponLaserzirkel: return TEXT("weapon_laserzirkel");
		case WS2Audio::ESfx::WeaponBlitzableiter: return TEXT("weapon_blitzableiter");
		case WS2Audio::ESfx::WeaponGravgun: return TEXT("weapon_gravgun");
		case WS2Audio::ESfx::WeaponFrost: return TEXT("weapon_frost");
		case WS2Audio::ESfx::WeaponSpore: return TEXT("weapon_spore");
		case WS2Audio::ESfx::WeaponPhoton: return TEXT("weapon_photon");
		case WS2Audio::ESfx::WeaponArc: return TEXT("weapon_arc");
		case WS2Audio::ESfx::WeaponNeedle: return TEXT("weapon_needle");
		case WS2Audio::ESfx::WeaponVortex: return TEXT("weapon_vortex");
		case WS2Audio::ESfx::WeaponStarfall: return TEXT("weapon_starfall");
		case WS2Audio::ESfx::WeaponLegRheingold: return TEXT("weapon_leg_rheingold");
		case WS2Audio::ESfx::WeaponLegNeroberg: return TEXT("weapon_leg_neroberg");
		case WS2Audio::ESfx::WeaponLegThermal: return TEXT("weapon_leg_thermal");
		case WS2Audio::ESfx::WeaponGiftblick: return TEXT("weapon_giftblick");
		case WS2Audio::ESfx::WeaponBrandmauerSchildstoss: return TEXT("weapon_brandmauer_schildstoss");
		case WS2Audio::ESfx::WeaponBrandmauerOrdnungsgewehr: return TEXT("weapon_brandmauer_ordnungsgewehr");
		case WS2Audio::ESfx::WeaponLeonidasSchaumfaecher: return TEXT("weapon_leonidas_schaumfaecher");
		case WS2Audio::ESfx::WeaponDavidGoliathschleuder: return TEXT("weapon_david_goliathschleuder");
		case WS2Audio::ESfx::WeaponPetraRuestungsbrecher: return TEXT("weapon_petra_ruestungsbrecher");
		case WS2Audio::ESfx::SecondaryReady: return TEXT("secondary_ready");
		case WS2Audio::ESfx::FlowStageUp: return TEXT("flow_stage_up");
		case WS2Audio::ESfx::ZugabeReady: return TEXT("zugabe_ready");
		case WS2Audio::ESfx::ZugabeSpent: return TEXT("zugabe_spent");
		case WS2Audio::ESfx::ContractChosen: return TEXT("contract_chosen");
		case WS2Audio::ESfx::ContractFulfilled: return TEXT("contract_fulfilled");
		case WS2Audio::ESfx::ContractFailed: return TEXT("contract_failed");
		case WS2Audio::ESfx::BountySpawn: return TEXT("bounty_spawn");
		case WS2Audio::ESfx::BountyKill: return TEXT("bounty_kill");
		case WS2Audio::ESfx::BountyMiss: return TEXT("bounty_miss");
		case WS2Audio::ESfx::ArenaKill: return TEXT("arena_kill");
		case WS2Audio::ESfx::BrescheBreak: return TEXT("bresche_break");
		case WS2Audio::ESfx::BrescheShatter: return TEXT("bresche_shatter");
		case WS2Audio::ESfx::DangerMeleeRunner: return TEXT("danger_melee_runner");
		case WS2Audio::ESfx::DangerMeleeWalker: return TEXT("danger_melee_walker");
		case WS2Audio::ESfx::DangerRangedBolt: return TEXT("danger_ranged_bolt");
		case WS2Audio::ESfx::DangerRangedSpitter: return TEXT("danger_ranged_spitter");
		case WS2Audio::ESfx::DangerRangedBurst: return TEXT("danger_ranged_burst");
		case WS2Audio::ESfx::DangerMortar: return TEXT("danger_mortar");
		case WS2Audio::ESfx::DangerExploder: return TEXT("danger_exploder");
		case WS2Audio::ESfx::DangerBossRing: return TEXT("danger_boss_ring");
		case WS2Audio::ESfx::DangerBossFan: return TEXT("danger_boss_fan");
		case WS2Audio::ESfx::DangerBossCross: return TEXT("danger_boss_cross");
		case WS2Audio::ESfx::DangerBossScatter: return TEXT("danger_boss_scatter");
		case WS2Audio::ESfx::DangerBossCharge: return TEXT("danger_boss_charge");
		case WS2Audio::ESfx::DangerBossBulwark: return TEXT("danger_boss_bulwark");
		case WS2Audio::ESfx::DangerBossMend: return TEXT("danger_boss_mend");
		case WS2Audio::ESfx::DangerBossBlink: return TEXT("danger_boss_blink");
		case WS2Audio::ESfx::DangerBossRally: return TEXT("danger_boss_rally");
		case WS2Audio::ESfx::BossSigKurhaus: return TEXT("boss_sig_kurhaus");
		case WS2Audio::ESfx::BossSigNerobahn: return TEXT("boss_sig_nerobahn");
		case WS2Audio::ESfx::BossSigKochbrunnen: return TEXT("boss_sig_kochbrunnen");
		case WS2Audio::ESfx::BossSigRogueki: return TEXT("boss_sig_rogueki");
		case WS2Audio::ESfx::BossSigBergbahn: return TEXT("boss_sig_bergbahn");
		case WS2Audio::ESfx::BossSigSirenkollektiv: return TEXT("boss_sig_sirenkollektiv");
		case WS2Audio::ESfx::BossSigThermalquelle: return TEXT("boss_sig_thermalquelle");
		case WS2Audio::ESfx::BossSigMarktturm: return TEXT("boss_sig_marktturm");
		case WS2Audio::ESfx::WeaponTierUp: return TEXT("weapon_tier_up");
		case WS2Audio::ESfx::FusionComplete: return TEXT("fusion_complete");
		case WS2Audio::ESfx::CoopSignalDown: return TEXT("coop_down");
		case WS2Audio::ESfx::CoopSignalRevive: return TEXT("coop_revive");
		case WS2Audio::ESfx::CoopSignalReady: return TEXT("coop_ready");
		case WS2Audio::ESfx::CoopSignalSlap: return TEXT("coop_slap");
		case WS2Audio::ESfx::CoopSignalAbility: return TEXT("coop_ability");
		case WS2Audio::ESfx::CoopSignalZugabeReady: return TEXT("coop_zugabe_ready");
		case WS2Audio::ESfx::CoopSignalZugabe: return TEXT("coop_zugabe");
		case WS2Audio::ESfx::CoopSignalEvade: return TEXT("coop_evade");
		case WS2Audio::ESfx::ArenaMoodKurpark: return TEXT("arena_mood_kurpark");
		case WS2Audio::ESfx::ArenaMoodInnenstadt: return TEXT("arena_mood_innenstadt");
		case WS2Audio::ESfx::ArenaMoodSchlachthof: return TEXT("arena_mood_schlachthof");
		case WS2Audio::ESfx::ArenaMoodLabor: return TEXT("arena_mood_labor");
		case WS2Audio::ESfx::ArenaMoodRheinufer: return TEXT("arena_mood_rheinufer");
		case WS2Audio::ESfx::ArenaMoodWarmerdamm: return TEXT("arena_mood_warmerdamm");
		case WS2Audio::ESfx::ArenaMoodNeroberg: return TEXT("arena_mood_neroberg");

		default: return TEXT("unknown");
		}
	}
}

bool WS2Audio::FSecondaryReadyCueTracker::Update(bool bEquipped, bool bReady)
{
	if (!bEquipped)
	{
		Reset();
		return false;
	}
	const bool bTrigger = bWasEquipped && bReady && !bWasReady;
	bWasEquipped = true;
	bWasReady = bReady;
	return bTrigger;
}

void WS2Audio::FSecondaryReadyCueTracker::Reset()
{
	bWasEquipped = false;
	bWasReady = false;
}

bool WS2Audio::Detail::HasPlaybackDevice(const UWorld& World)
{
	return GEngine && GEngine->UseSound() && World.GetAudioDeviceRaw();
}

const TCHAR* WS2Audio::Detail::CueName(ESfx Sfx)
{
	return SfxName(Sfx);
}

static void PlayLegacy(UWorld* World, WS2Audio::ESfx Sfx, const FVector& Location, float Volume, const AActor* Source)
{
	using WS2Audio::ESfx;
	const ESfx Input = Sfx;
	const bool bCollapsedToHit = Input == ESfx::HitBlocked || Input == ESfx::HitCritical;
	if (WS2Audio::Detail::IsWeaponCue(Input))
	{
		Sfx = ESfx::Shot;
	}
	else
	{
		Sfx = WS2Audio::Detail::LegacyPlaybackCue(Input);
	}
	// Styled and per-weapon hit cues stay intact so the legacy mix keeps their clips;
	// only the cadence key collapses them onto the shared hit interval.
	const ESfx CadenceCue = WS2Audio::Detail::IsWeaponCue(Input)
		? ESfx::Shot : (bCollapsedToHit ? ESfx::Hit : WS2Audio::Detail::HitCadenceCue(Input));
	const bool bSharedHit = Input == ESfx::Hit || bCollapsedToHit || WS2Audio::Detail::IsStyledHitCue(Input);

	const double Now = FPlatformTime::Seconds();
	static TMap<uint8, double> LastPlayed;
	const double MinInterval = Sfx == ESfx::Shot ? 0.065 : (bSharedHit ? 0.055 : 0.035);
	const uint8 Key = static_cast<uint8>(CadenceCue);
	if (const double* Last = LastPlayed.Find(Key))
	{
		if (Now - *Last < MinInterval)
		{
			return;
		}
	}
	LastPlayed.Add(Key, Now);

	const float SafeVolume = FMath::Clamp(Volume, 0.f, 1.f) * WS2Settings::EffectsGain();
	if (!WS2Audio::Detail::HasPlaybackDevice(*World))
	{
		WS2Audio::Detail::TraceTrigger(*World, Sfx, Location, SafeVolume, Source);
		return;
	}

	TArray<int16> Pcm;
	GeneratePcm(Sfx, Pcm);
	if (Pcm.Num() == 0)
	{
		return;
	}

	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>();
	Wave->SetSampleRate(PlaybackPcmSampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = static_cast<float>(Pcm.Num()) / PlaybackPcmSampleRate;
	Wave->SoundGroup = SOUNDGROUP_Default;
	Wave->bLooping = false;
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()), Pcm.Num() * sizeof(int16));

	static TSet<uint8> Logged;
	if (!Logged.Contains(Key))
	{
		Logged.Add(Key);
		UE_LOG(LogWS2Audio, Display, TEXT("procedural SFX ready: type=%d samples=%d"), Key, Pcm.Num());
		WS2PackageTrace::Write(FString::Printf(TEXT("procedural SFX ready: type=%d samples=%d"), Key, Pcm.Num()));
	}

	if (Location.IsNearlyZero())
	{
		UGameplayStatics::PlaySound2D(World, Wave, SafeVolume);
	}
	else
	{
		UGameplayStatics::PlaySoundAtLocation(World, Wave, Location, SafeVolume);
	}

	WS2Audio::Detail::TraceTrigger(*World, Sfx, Location, SafeVolume, Source);
}

void WS2Audio::Detail::TraceTrigger(UWorld& World, ESfx Sfx, const FVector& Location, float Volume, const AActor* Source)
{
	static const bool bHasTrace = []
	{
		FString Trace;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2trace="), Trace) && !Trace.IsEmpty();
	}();
	if (!bHasTrace)
	{
		return;
	}

	FAudioDevice* AudioDevice = World.GetAudioDeviceRaw();
	const bool bSoundEnabled = GEngine && GEngine->UseSound();
	const int32 ActiveSources = AudioDevice ? AudioDevice->GetNumActiveSources() : 0;
	const double AudioTime = AudioDevice ? AudioDevice->GetAudioTime() : 0.0;
	const bool bDeviceMuted = AudioDevice && AudioDevice->IsAudioDeviceMuted();
	TArray<FString> OutputDevices;
	if (AudioDevice)
	{
		AudioDevice->GetAudioDeviceList(OutputDevices);
	}
	const bool bChannelOpen = bSoundEnabled && AudioDevice && (AudioTime > 0.0 || ActiveSources > 0);
	const FString SourceName = Source ? Source->GetName() : TEXT("world");
	WS2PackageTrace::Write(FString::Printf(
		TEXT("AUDIO TRIGGER sfx=%s type=%d frame=%llu source=%s loc=%.1f,%.1f,%.1f volume=%.2f channelOpen=%d audioDevice=%d soundEnabled=%d outputDevices=%d audioTime=%.3f activeSources=%d muted=%d time=%.6f"),
		SfxName(Sfx), static_cast<int32>(Sfx), static_cast<uint64>(GFrameCounter), *SourceName,
		Location.X, Location.Y, Location.Z, Volume, bChannelOpen ? 1 : 0, AudioDevice ? 1 : 0,
		bSoundEnabled ? 1 : 0, OutputDevices.Num(), AudioTime, ActiveSources, bDeviceMuted ? 1 : 0, FPlatformTime::Seconds()));
}

void WS2Audio::Play(UWorld* World, ESfx Sfx, const FVector& Location, float Volume, const AActor* Source)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (!UsesLegacyMix())
	{
		if (UWS2AudioMixSubsystem* Mix = World->GetSubsystem<UWS2AudioMixSubsystem>())
		{
			Mix->Play(Sfx, Location, Volume, Source);
			return;
		}
	}
	PlayLegacy(World, Sfx, Location, Volume, Source);
}

void WS2Audio::PrimeCue(UWorld* World, ESfx Sfx)
{
	const bool bHasPrimedClips = Detail::IsWeaponCue(Sfx) || IsBossDefeatCue(Sfx)
		|| IsCoverImpactCue(Sfx) || Detail::IsStyledHitCue(Sfx);
	if (!World || World->GetNetMode() == NM_DedicatedServer || !bHasPrimedClips ||
		UsesLegacyMix() || !Detail::HasPlaybackDevice(*World))
	{
		return;
	}
	if (UWS2AudioMixSubsystem* Mix = World->GetSubsystem<UWS2AudioMixSubsystem>())
	{
		Mix->PrimeCue(Sfx);
	}
}

void WS2Audio::Reset(UWorld* World)
{
	if (World)
	{
		if (UWS2AudioMixSubsystem* Mix = World->GetSubsystem<UWS2AudioMixSubsystem>())
		{
			Mix->ResetVoices();
		}
	}
}
