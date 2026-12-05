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
		return (Cue >= ESfx::WeaponPistol && Cue <= ESfx::WeaponHammer) || Cue == ESfx::WeaponDart;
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
	};

	static FCuePolicy GetPolicy(WS2Audio::ESfx Sfx);
	static const TCHAR* BusName(EBus Bus);
	void ApplyCombatGain(float GainDb, bool bUserGainChanged = false);
	void RemoveExpired(double Now);
	const TArray<int16>& GetClip(WS2Audio::ESfx Cue, int32 Variation);

	TMap<uint8, double> LastPlayed;
	TMap<FObjectKey, double> LastWeaponByOwner;
	TMap<int32, TArray<int16>> ClipCache;
	TArray<FActiveVoice> Voices;
	double DuckUntil = 0.0;
	float CombatGainDb = 0.f;
	float UserGain = 1.f;
	WS2Audio::ESfx DuckCue = WS2Audio::ESfx::BossWarning;
	TMap<uint8, int32> NextVariation;
};
