#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WS2Data.h"
#include "WS2AutoAim.h"
#include "WS2Math.h"
#include "WS2WeaponFusionTypes.h"
#include "WS2WeaponComponent.generated.h"

class AWS2PlayerPawn;
class AWS2GameMode;

/**
 * Brotato-style auto-fire: finds the nearest enemy in range and fires the
 * weapon's current tier. Tier rows come verbatim from the shipping game.
 */
UCLASS(ClassGroup = (WS2), meta = (BlueprintSpawnableComponent))
class WS2GAMEPLAY_API UWS2WeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWS2WeaponComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetWeapon(const FString& InWeaponId, int32 InTier = 0);
	/** Re-seeds crit/spread draws for a repeatable campaign-proof trial. */
	void ResetProofRandomStream();
	/** Empties the slot; used by the six-slot loadout before the run starts. */
	void ClearWeapon();
	void SetAutoEquipDefault(bool bInAutoEquip) { bAutoEquipDefault = bInAutoEquip; }
	void SetTier(int32 InTier) { Tier = FMath::Max(0, InTier); }

	const FString& GetWeaponId() const { return WeaponId; }
	const WS2::FWeaponDef* GetDef() const { return Def; }
	int32 GetTier() const { return Tier; }
	const TArray<FWS2FusionIngredient>& GetFusionDonors() const { return FusionDonors; }
	void SetFusionDonors(const TArray<FWS2FusionIngredient>& InDonors) { FusionDonors = InDonors; }
	WS2::FWeaponTier GetEffectiveTier() const;
	float GetCheckpointCooldown() const { return Cooldown; }
	/** Current shot interval after attack speed, the value the cooldown uses. */
	float GetAttackInterval() const;
	uint64 GetCheckpointRandomState() const { return Rng.State; }
	void RestoreCheckpointTiming(float InCooldown, uint64 InRandomState, int32 InDartRounds = INDEX_NONE);
	int32 GetDartRoundsRemaining() const { return DartRoundsRemaining; }
	FString GetDisplayName() const;
	FString GetLastBehavior() const { return LastBehavior; }
	/** Monotonic count of chaingun shots; the fire-rate proof measures cadence from it. */
	uint64 GetShotSerial() const { return ShotSerial; }
	float GetLastShotAt() const { return LastShotAt; }
	/** Sustained-fire bloom in radians on top of the tier spread. */
	float GetSpreadBloom() const { return SpreadBloom; }
	float GetBaseSpread() const;
	float GetEffectiveSpread() const;
	float GetLastShotSpread() const { return LastShotSpread; }
	float GetLastShotBloom() const { return LastShotBloom; }
	static bool IsSpreadBloomEnabled();
	/** The fire-rate proof pauses auto-fire to measure bloom recovery. */
	void SetAutoFireEnabled(bool bEnabled) { bAutoFireEnabled = bEnabled; }
	float GetRange() const;

	/** Fires once regardless of cooldown; the content proof uses this on every tier row. */
	bool FireProofOnce();
	void FireFromInput();

private:
	friend class FWS2MeleeBalanceTest;
	friend class FWS2MuzzleMovementTest;
	friend class FWS2WaveCombatReportFireTest;
	friend class FWS2FusionGameplayTest;
	friend class FWS2BrandmauerWeaponsTest;
	friend class FWS2HeroWeaponsTest;
	friend class FWS2AutoAimTest;
	float GetAutoAimClearance(const WS2::FWeaponTier& TierData) const;
	bool SelectAutoAimTarget(const FVector2D& From, float TargetRange, float Clearance, bool bMeasureToEnemyEdge,
		FVector2D& OutTarget, FVector2D* OutVelocity, int32 MaxPierceFollowThrough);
	void StartDartThrow(const FVector2D& From, const FVector2D& Target, bool bFromInput);
	FVector2D ConsumePendingDartTarget(const FVector2D& From);
	void CancelDartThrow();
	void RefreshDartMagazineView() const;
	void FireAt(const FVector2D& From, const FVector2D& Target, bool bFromInput = false);
	float GetBloomPerShot() const;
	float GetBloomMax() const;
	void UpdateSpreadBloom(float DeltaTime);

	FString WeaponId;
	int32 Tier = 0;
	const WS2::FWeaponDef* Def = nullptr;
	TArray<FWS2FusionIngredient> FusionDonors;
	bool bAutoEquipDefault = true;

	float Cooldown = 0.f;
	float SpreadBloom = 0.f;
	float LastShotSpread = 0.f;
	float LastShotBloom = 0.f;
	bool bAutoFireEnabled = true;
	bool bRemoteFireTraceLogged = false;
	uint64 ShotSerial = 0;
	float LastShotAt = 0.f;
	int32 DartRoundsRemaining = INDEX_NONE;
	// Retain the target offset (direction * distance) through the throw windup.
	TOptional<FVector2D> PendingDartOffset;
	friend class FWS2DartFlightTest;
	bool bManualDartThrow = false;
	FString LastBehavior;
	FWS2AutoAimState AutoAim;
	FWS2Rng Rng;

	AWS2PlayerPawn* OwnerPawn = nullptr;
	AWS2GameMode* GameMode = nullptr;
};
