#pragma once

#include "CoreMinimal.h"
#include "WS2WeaponVisualTypes.generated.h"

class AWS2PlayerPawn;

UENUM()
enum class EWS2WeaponStyle : uint8
{
	Brass, Scatter, Slug, Water, Sonic, Notes, Directive, Steel, Storm, Rail,
	Plasma, Ember, Frost, Toxin, Gravity, Count
};

UENUM()
enum class EWS2ProjectileSilhouette : uint8
{
	Family, Smg, Chaingun, Dart, Crate, Dove
};

UENUM()
enum class EWS2WeaponFxKind : uint8
{
	Muzzle, Impact, Sweep, Beam, Link, Ring, Deflect, CoverSpark, CoverSplash, EnemyDefeat, WaterJet, CrateBurst, LaserOrbit
};

USTRUCT()
struct FWS2WeaponFx
{
	GENERATED_BODY()

	UPROPERTY() FVector2D Start = FVector2D::ZeroVector;
	UPROPERTY() FVector2D End = FVector2D::ZeroVector;
	UPROPERTY() float StartedAt = 0.f;
	UPROPERTY() float Size = 0.f;
	// Sweep/water angle, defeat profile index, or projectile silhouette on contact.
	UPROPERTY() float Aperture = 0.f;
	UPROPERTY() float StartHeight = 72.f;
	UPROPERTY() EWS2WeaponStyle Style = EWS2WeaponStyle::Brass;
	UPROPERTY() EWS2WeaponFxKind Kind = EWS2WeaponFxKind::Muzzle;
	/** Weapon that emitted this effect; empty falls back to the style palette. */
	UPROPERTY() FName WeaponId = NAME_None;
	/** Fusion recipe id (e.g. wasser_tesla). Empty for plain weapons. */
	UPROPERTY() FName FusionId = NAME_None;
	UPROPERTY() int32 PaletteKey = 0;
	UPROPERTY() FLinearColor Color = FLinearColor::White;
	// Slot 0 keeps the full muzzle flash; ring weapons only show a small signal.
	UPROPERTY() int32 SourceSlot = INDEX_NONE;
	// Nearby, nearly simultaneous defeats may share one marker and splash.
	UPROPERTY() uint8 DefeatCount = 1;
	UPROPERTY() bool bDetailedDefeat = true;
	// A maintained stream uses its owner's rendered nozzle and one shared lifetime.
	UPROPERTY() TObjectPtr<AWS2PlayerPawn> WaterHoseOwner = nullptr;
	// LaserOrbit only: pawn whose live position centres the rotating arcs for
	// effect and damage. Kept separate from WaterHoseOwner.
	UPROPERTY() TObjectPtr<AWS2PlayerPawn> LaserOrbitOwner = nullptr;
	UPROPERTY() float WaterHoseSeconds = 0.f;
	// Each maintained jet belongs to one weapon slot, so two hose weapons keep
	// two separate streams with their own muzzle.
	UPROPERTY() int32 WaterHoseSlot = INDEX_NONE;
	UPROPERTY() FName WaterHoseId = NAME_None;
	UPROPERTY() FVector2D PreviousHoseStart = FVector2D::ZeroVector;
	UPROPERTY() FVector2D PreviousHoseEnd = FVector2D::ZeroVector;
	UPROPERTY() float PreviousHoseAt = 0.f;
	UPROPERTY() float HoseSampleAt = 0.f;
};

USTRUCT()
struct FWS2WeaponSlotFacing
{
	GENERATED_BODY()

	// An ID travels with the direction so a delayed loadout update cannot
	// apply a previous weapon's facing to a newly occupied slot.
	UPROPERTY() FName WeaponId = NAME_None;
	UPROPERTY() FVector2D Direction = FVector2D::ZeroVector;
	// Server game time of contact. The other slots can finish their own
	// animations even when multiple weapons fire in one replication update.
	UPROPERTY() float FiredAt = -1.f;
};

USTRUCT()
struct FWS2WeaponFireView
{
	GENERATED_BODY()

	UPROPERTY() FName WeaponId = NAME_None;
	// Slot identity keeps identical weapons and remote presentation distinct.
	UPROPERTY() int32 WeaponSlot = INDEX_NONE;
	UPROPERTY() FVector2D Direction = FVector2D(1.0, 0.0);
	UPROPERTY() float FiredAt = -1.f;
	UPROPERTY() uint16 Sequence = 0;
	UPROPERTY() bool bDartWindup = false;
	UPROPERTY() bool bDartReloading = false;
	// Shared reload clock; non-zero while the magazine is empty.
	UPROPERTY() float DartReloadEndsAt = 0.f;
};
