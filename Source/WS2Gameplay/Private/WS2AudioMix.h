#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "WS2Audio.h"
#include "WS2AudioMix.generated.h"

class UAudioComponent;

namespace WS2Audio::Detail
{
	constexpr bool IsWeaponCue(ESfx Cue)
	{
		return (Cue >= ESfx::WeaponPistol && Cue <= ESfx::WeaponHammer) || Cue == ESfx::WeaponDart
			|| Cue == ESfx::WeaponKnife || Cue == ESfx::WeaponChainsaw
			|| (Cue >= ESfx::WeaponCrate && Cue <= ESfx::WeaponPetraRuestungsbrecher);
	}
	// Protect only the first or last local shot when the combat bus is full.
	// Generic impacts (24) and kills (26) give up a voice before a block (32).
	constexpr float CombatVoicePriority(float BasePriority, bool bOwnWeapon, int32 OwnWeaponVoices)
	{
		return bOwnWeapon && OwnWeaponVoices == 1 && BasePriority < 28.f ? 28.f : BasePriority;
	}
	constexpr bool CompetesWithSaw(ESfx Cue)
	{
		return Cue == ESfx::Hit || (Cue >= ESfx::HitHeavy && Cue <= ESfx::HitElectric)
			|| (Cue >= ESfx::HitSlug && Cue <= ESfx::HitGravity)
			|| (Cue >= ESfx::HitWeaponPistol && Cue <= ESfx::HitWeaponPetraRuestungsbrecher)
			|| Cue == ESfx::Kill || Cue == ESfx::CoverRicochet || Cue == ESfx::CoverSplash;
	}
	constexpr float CombatAttenuation(float AlertDb, float SawDb, bool bCompetesWithSaw)
	{
		return bCompetesWithSaw && SawDb < AlertDb ? SawDb : AlertDb;
	}
	bool HasPlaybackDevice(const UWorld& World);
	const TCHAR* CueName(ESfx Sfx);
	void TraceTrigger(UWorld& World, ESfx Sfx, const FVector& Location, float Volume, const AActor* Source);
}

UCLASS()
class UWS2AudioMixSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override;
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	void Play(WS2Audio::ESfx Sfx, const FVector& Location, float Volume, const AActor* Source);
	void PrimeCue(WS2Audio::ESfx Cue);
	void ResetVoices();
	bool IsCombatDucked() const { return CombatGainDb < -0.5f; }
	bool IsSawFocused(double Now) const { return Now < SawFocusUntil; }

private:
	enum class EBus : uint8
	{
		Combat,
		Feedback,
		Alert
	};

	struct FCuePolicy
	{
		EBus Bus;
		float GainDb;
		double Interval;
		float Priority;
		double DuckHold = 0.0;
	};

	struct FActiveVoice
	{
		TWeakObjectPtr<UAudioComponent> Component;
		EBus Bus;
		double EndsAt;
		float BaseGain;
		float Priority;
		bool bOwnWeapon;
		bool bCompetesWithSaw;
	};

	static FCuePolicy GetPolicy(WS2Audio::ESfx Sfx);
	static const TCHAR* BusName(EBus Bus);
	void ApplyVoiceGains(float AlertDb, float SawDb, bool bUserGainChanged = false);
	void RemoveExpired(double Now);
	const TArray<int16>& GetClip(WS2Audio::ESfx Cue, int32 Variation);

	TMap<uint8, double> LastPlayed;
	// One cadence per owner and weapon cue: switching weapons must not silence
	// the new weapon because the previous one fired in the same interval.
	TMap<uint64, double> LastWeaponByOwner;
	TMap<int32, TArray<int16>> ClipCache;
	TArray<FActiveVoice> Voices;
	double DuckUntil = 0.0;
	double SawFocusUntil = 0.0;
	float CombatGainDb = 0.f;
	float SawMaskGainDb = 0.f;
	float UserGain = 1.f;
	WS2Audio::ESfx DuckCue = WS2Audio::ESfx::BossWarning;
	TMap<uint8, int32> NextVariation;
};
