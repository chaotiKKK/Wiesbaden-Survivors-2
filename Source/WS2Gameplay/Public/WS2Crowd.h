#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "WS2Data.h"
#include "WS2DangerLanguage.h"
#include "WS2BossAbilities.h"
#include "WS2BossShieldVisual.h"
#include "WS2CombatDepth.h"
#include "WS2AutoAim.h"
#include "WS2CoopSignals.h"
#include "WS2CameraImpactTypes.h"
#include "WS2EnemyHealTypes.h"
#include "WS2EnemyMeleeTypes.h"
#include "WS2Math.h"
#include "WS2RunState.h"
#include "WS2ShooterTypes.h"
#include "WS2SnapshotMotion.h"
#include "WS2WeaponVisualTypes.h"
#include "WS2Crowd.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;
class UTexture2D;
class AWS2Arena;
class AWS2PlayerPawn;
class AWS2GameMode;
class APlayerController;
class FWS2EnemyNavigation;
struct FWS2DangerTestAccess;
struct FWS2BossSignatureTestAccess;

enum class EWS2ImpactFeedback : uint8
{
	None,
	Blocked,
	Normal,
	Critical
};

/** Compact visual rows replicated from the authoritative crowd to every client. */
USTRUCT()
struct FWS2NetEnemy
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize10 WorldPos = FVector::ZeroVector;
	UPROPERTY() uint64 Life = 0;
	UPROPERTY() float Radius = 12.f;
	UPROPERTY() float Flash = 0.f;
	UPROPERTY() uint8 HitFeedbackHeading = 0;
	UPROPERTY() uint8 HitFeedbackStyle = 0;
	UPROPERTY() uint8 HitFeedbackVariant = 0;
	UPROPERTY() int32 DefIndex = 0;
	UPROPERTY() int32 BossIndex = -1;
	UPROPERTY() bool bBoss = false;
	UPROPERTY() bool bElite = false;
	UPROPERTY() bool bBounty = false;
	UPROPERTY() bool bFlying = false;
	UPROPERTY() uint8 FacingYaw = 0;
	UPROPERTY() uint8 HealPose = 0;
	UPROPERTY() uint8 RangedPose = 0;
	/** Encoded WS2Danger::EKind + 1 while the enemy winds up an attack, 0 otherwise. */
	UPROPERTY() uint8 DangerKind = 0;
	/** 0..255 wind-up progress for the attacker glow. */
	UPROPERTY() uint8 DangerProgress = 0;
	/** Bit mask: 1 poison, 2 burn, 4 slow, 8 mark, 16 stun, 32 brittle. */
	UPROPERTY() uint8 StatusFlags = 0;
	/** Bresche pressure fill: 0 = empty or brittle, 1..255 = 0.4 %..100 % of the threshold. */
	UPROPERTY() uint8 BreschePct = 0;
	/** Bulwark shield fraction of its cap, 0 = no shield, 1..255 = 0.4 %..100 %. */
	UPROPERTY() uint8 ShieldPct = 0;
	UPROPERTY() uint16 ShieldPulseSerial = 0;
	UPROPERTY() uint16 ShieldBreakSerial = 0;
};

USTRUCT()
struct FWS2NetEnemySnapshot
{
	GENERATED_BODY()

	UPROPERTY() TArray<FWS2NetEnemy> Rows;
	UPROPERTY() double SampleAt = 0.0;
};

/** Off-screen warning marker for any active enemy or boss danger. */
struct FWS2DangerMarker
{
	FVector WorldLocation = FVector::ZeroVector;
	/** Encoded WS2Danger::EKind + 1. */
	uint8 Kind = 0;
	float Progress = 0.f;
};

/** Lightweight world target for the local HUD's off-screen arrows. */
struct FWS2ThreatMarker
{
	FVector WorldLocation = FVector::ZeroVector;
	/** Boss definition index for the rendered silhouette; INDEX_NONE for other markers. */
	int32 BossDefIndex = INDEX_NONE;
	bool bBoss = false;
	bool bElite = false;
	bool bBounty = false;
	/** Encoded EWS2EnemyRoleMarker; 0 for ordinary enemies. */
	uint8 RoleMarker = 0;
};

USTRUCT()
struct FWS2BossDefeatCue
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize10 WorldOrigin = FVector::ZeroVector;
	UPROPERTY() double StartedAt = 0.0;
	UPROPERTY() uint32 Serial = 0;
	UPROPERTY() uint8 BossIndex = 0;
	UPROPERTY() uint8 FacingYaw = 0;
};

/** Replicated lingering danger shape of a boss ability (ring, mend, blink, rally). */
USTRUCT()
struct FWS2DangerCue
{
	GENERATED_BODY()

	UPROPERTY() int32 Serial = 0;
	UPROPERTY() uint8 Kind = 0;
	UPROPERTY() FVector Origin = FVector::ZeroVector;
	UPROPERTY() FVector Target = FVector::ZeroVector;
	UPROPERTY() float Radius = 0.f;
	UPROPERTY() float StartedAt = 0.f;
	UPROPERTY() float EndsAt = 0.f;
};

/** Replicated intro/phase pulse of a boss signature (arrival or phase change). */
USTRUCT()
struct FWS2BossSignatureCue
{
	GENERATED_BODY()

	UPROPERTY() int32 Serial = 0;
	UPROPERTY() uint8 BossIndex = 0;
	/** 0 = arrival, 1 = phase change. */
	UPROPERTY() uint8 Kind = 0;
	UPROPERTY() uint8 Phase = 0;
	UPROPERTY() FVector Origin = FVector::ZeroVector;
	UPROPERTY() float StartedAt = 0.f;
	UPROPERTY() float EndsAt = 0.f;
};

/** Replicated ground burst of a weapon tier upgrade or a completed fusion. */
USTRUCT()
struct FWS2WeaponUpgradeCue
{
	GENERATED_BODY()

	UPROPERTY() int32 Serial = 0;
	/** 0 = tier/new weapon, 1 = fusion. */
	UPROPERTY() uint8 Kind = 0;
	UPROPERTY() uint8 Tier = 0;
	/** Index into WS2UpgradeFeel fusion table, 255 for an unnamed experiment. */
	UPROPERTY() uint8 FusionIndex = 255;
	UPROPERTY() FVector Origin = FVector::ZeroVector;
	UPROPERTY() float StartedAt = 0.f;
	UPROPERTY() float EndsAt = 0.f;
};

/** Replicated ground burst of a co-op signal (down, revive, ready, slap, ...). */
USTRUCT()
struct FWS2CoopSignalCue
{
	GENERATED_BODY()

	UPROPERTY() int32 Serial = 0;
	UPROPERTY() uint8 Kind = 0;
	UPROPERTY() uint8 Slot = 0;
	UPROPERTY() FVector Origin = FVector::ZeroVector;
	UPROPERTY() float StartedAt = 0.f;
	UPROPERTY() float EndsAt = 0.f;
};

USTRUCT()
struct FWS2NetProjectile
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize10 ViewPos = FVector::ZeroVector;
	UPROPERTY() uint32 VisualId = 0;
	UPROPERTY() float Radius = 8.f;
	UPROPERTY() EWS2WeaponStyle Style = EWS2WeaponStyle::Brass;
	UPROPERTY() EWS2ProjectileSilhouette Silhouette = EWS2ProjectileSilhouette::Family;
	UPROPERTY() FName WeaponId = NAME_None;
	UPROPERTY() FName FusionId = NAME_None;
	UPROPERTY() uint8 Heading = 0;
	UPROPERTY() uint8 Pitch = 0;
	UPROPERTY() FVector_NetQuantize10 Vel = FVector::ZeroVector;
};

USTRUCT()
struct FWS2NetProjectileSnapshot
{
	GENERATED_BODY()

	UPROPERTY() TArray<FWS2NetProjectile> Rows;
	UPROPERTY() double SampleAt = 0.0;
};

USTRUCT()
struct FWS2NetEnemyShot
{
	GENERATED_BODY()

	UPROPERTY() FVector2D WorldPos = FVector2D::ZeroVector;
	UPROPERTY() float Radius = 10.f;
	UPROPERTY() FVector2D LaserDirection = FVector2D::ZeroVector;
};

USTRUCT()
struct FWS2NetPickup
{
	GENERATED_BODY()

	UPROPERTY() FVector2D WorldPos = FVector2D::ZeroVector;
	UPROPERTY() bool bRich = false;
};

/**
 * The horde layer: one actor owns every enemy, projectile and pickup in the run.
 * Nothing here is a UCharacter - entities are plain structs simulated on a fixed
 * sub-step and rendered through instanced meshes, which is what keeps hundreds of
 * bodies affordable.
 */
/** Per-frame instance buffer for one layer that is flushed incrementally. */
struct FWS2InstanceFrameBuffer
{
	TArray<FTransform> Transforms;
	/** Optional 3-float card data per instance (row, atlas frame, opacity). */
	TArray<float> CustomData;

	void Reset()
	{
		Transforms.Reset();
		CustomData.Reset();
	}
};

UCLASS()
class WS2GAMEPLAY_API AWS2Crowd : public AActor
{
	GENERATED_BODY()

public:
	AWS2Crowd();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	TConstArrayView<FWS2MeleeCue> GetMeleeCues() const { return MeleeCues; }
	TConstArrayView<FWS2DangerCue> GetDangerCues() const { return DangerCues; }
	TConstArrayView<FWS2BossSignatureCue> GetBossSignatureCues() const { return BossSignatureCues; }
	TConstArrayView<FWS2WeaponUpgradeCue> GetWeaponUpgradeCues() const { return WeaponUpgradeCues; }
	/** Server-side: queues a replicated world burst at the buyer. */
	void EmitWeaponUpgradeCue(bool bFusion, int32 Tier, const FString& RecipeId, const FVector& WorldOrigin);
	TConstArrayView<FWS2CoopSignalCue> GetCoopSignalCues() const { return CoopSignalCues; }
	/** Server-side: queues a replicated ground cue for one co-op signal. */
	void EmitCoopSignalCue(WS2CoopSignals::EKind Kind, int32 Slot, const FVector& WorldOrigin);

	void Init(AWS2Arena* InArena, AWS2PlayerPawn* InPlayer, AWS2GameMode* InGameMode);
	void AddPlayer(AWS2PlayerPawn* InPlayer);

	/** Server-only: reset per-player weapon damage/kills for a new wave. */
	void BeginWaveReportStats();
	/** Server-only totals for the wave report; bKnown is false per player without reliable credit. */
	void GetWaveReportStats(AWS2PlayerPawn* Pawn, double& OutWeaponDamage, bool& bOutKnown, int32& OutKills) const;
	void GetWaveWeaponDamageByWeapon(AWS2PlayerPawn* Pawn, TArray<FWS2WaveWeaponReport>& OutRows) const;
	/** Server-only run-wide weapon damage rows, sorted by confirmed damage; survives wave resets. */
	void GetRunWeaponDamageByWeapon(AWS2PlayerPawn* Pawn, TArray<FWS2WaveWeaponReport>& OutRows) const;
	/** Server-only run-wide best weapon by confirmed damage; survives wave resets. */
	bool GetRunBestWeapon(AWS2PlayerPawn* Pawn, FWS2WaveWeaponReport& OutRow) const;
	/** Server-only run-wide hero ability damage; survives wave resets. */
	double GetRunAbilityDamage(AWS2PlayerPawn* Pawn) const;
	/** Server-only run-wide player-attributed damage without weapon origin; survives wave resets. */
	double GetRunUnattributedDamageForPlayer(AWS2PlayerPawn* Pawn) const;
#if !UE_BUILD_SHIPPING
	/** Dev capture helper: seeds synthetic per-run damage for multi-source result screenshots (-ws2proofmultidamage). */
	void AddRunDamageForProof(AWS2PlayerPawn* Pawn, const TArray<FWS2WaveWeaponReport>& Weapons,
		double AbilityDamage, double UnattributedDamage);
#endif
	double GetWaveAbilityDamage(AWS2PlayerPawn* Pawn, bool& bOutKnown) const;
	double GetWaveUnattributedDamageForPlayer(AWS2PlayerPawn* Pawn) const;
	double GetWaveUnattributedDamage() const { return WaveUnattributedDamageTotal; }
	void RemovePlayer(AWS2PlayerPawn* InPlayer);

	/** Drops roster entries whose pawn was torn down (client left mid-run). */
	void PrunePlayers();
	AWS2PlayerPawn* NearestPlayer(const FVector2D& From) const;
	int32 GetPlayerCount() const { return Players.Num(); }

	/** User rule: at most three visible doves at once, shared by every shooter and both players. */
	static constexpr int32 MaxVisibleDoves = 3;
	/** Doves that are still flying on the authority; the cap is counted here, not per volley. */
	int32 LiveDoveCount() const;

	/** Pure enemy armor mitigation, exposed so a balance regression cannot hide in DamageEnemy. */
	static float MitigateEnemyDamage(float Damage, float Armor, float ArmorPierce);

	int32 SpawnEnemy(const WS2::FEnemyDef& Def, const FVector2D& Position, bool bElite = false,
		bool bResolvedPosition = false, float HealthScale = 1.f, float DamageScale = 1.f,
		float SpeedScale = 1.f, bool bBounty = false, uint8 WaveRoleTag = 0xFF);
	/** Kills non-boss enemies that stand in poison pools or moving walls. */
	void ApplyArenaHazardDamage(const AWS2Arena& InArena, float DeltaSeconds);
	void ClearBountyMarkers();
	void TrackWaveApproachRelease(int32 Wave, int32 Beat, uint32 WarningSerial, int32 EnemySlot, const FString& EnemyId);
	void FinishWaveApproachAtHorn(int32 Wave);
	FVector2D ResolveWaveSpawnPosition(const FVector2D& Position, float Radius, FWS2Rng& PositionRng);
	int32 SpawnBoss(const WS2::FBossDef& Def, const FVector2D& Position, float HpScale,
		bool bResolvedPosition = false, float DamageScale = 1.f, float EffectiveArmor = -1.f);
	/** Spawns one of every requested enemy type in a ring; used by the roster proof. */
	int32 SpawnRoster(const FVector2D& Center, float RingRadius);
	/** Framing target: a named boss if one lives, otherwise the slice elite. OutKind names which one. */
	bool GetBossInfo(FString& OutName, FVector2D& OutWorldPosition, float& OutHpPct,
		FString& OutKind) const;
	bool GetBossInfo(FString& OutName, FVector2D& OutWorldPosition, float& OutHpPct) const;
	/** Boss/elite targets plus trailing enemies when only a few remain; works solo and on clients. */
	void GetThreatMarkers(TArray<FWS2ThreatMarker>& OutMarkers) const;
	/** All active attack wind-ups and ground dangers for screen-edge warning arrows. */
	void GetDangerMarkers(TArray<FWS2DangerMarker>& OutMarkers) const;
	/** Campaign-proof harness only: living boss data id and simulation clock for attack-lane tracking. */
	bool GetProofBossDefId(FString& OutId) const;
	/** Rendered boss instance transform and cached local mesh vertices for a true silhouette check. */
	bool GetBossVisualSilhouette(int32 BossDefIndex, FTransform& OutTransform, const TArray<FVector>*& OutLocalPoints) const;
	float GetProofElapsedTime() const { return ElapsedTime; }
	void TraceBossVisualForWarning(const APlayerController& Controller, const FWS2BossWarning& Warning) const;
	int32 SpawnBurst(const WS2::FEnemyDef& Def, int32 Count, float RingRadius);

	void RunStatCombatProof(AWS2PlayerPawn* Shooter);
	void TickCameraImpactProof(float ElapsedSeconds);
	void TickCameraImpactKindProof(float ElapsedSeconds);

	void SpawnProjectile(const FVector2D& From, const FVector2D& Dir, float Damage, float Speed,
		int32 Pellets, float Spread, float Pierce, bool bCrit, float Knockback,
		AWS2PlayerPawn* Shooter = nullptr, const FString& Origin = FString());
	int32 SpawnProjectileEx(const FVector2D& From, const FVector2D& Dir, float Damage, float Speed,
		int32 Pellets, float Spread, float Pierce, bool bCrit, float Knockback,
		float BlastRadius, const FString& Element, float SlowTime, float BurnDps, float StunTime,
		float Chain, float ChainRange, float Lifesteal, float ArmorPierce,
		AWS2PlayerPawn* Shooter = nullptr, float ExplosionRadiusScale = 1.f, EWS2WeaponStyle Style = EWS2WeaponStyle::Brass,
		const FVector* VisualOrigin = nullptr, EWS2ProjectileSilhouette Silhouette = EWS2ProjectileSilhouette::Family,
		const FVector2D* AimPoint = nullptr, const FString& DamageOrigin = FString(),
		float SlowStrength = 0.f, int32 Bounces = 0, FName FusionId = NAME_None);
	void EmitWeaponFx(EWS2WeaponFxKind Kind, EWS2WeaponStyle Style, const FVector2D& From,
		const FVector2D& To, float Size = 0.f, float Aperture = 0.f, const FVector* VisualOrigin = nullptr,
		int32 SourceSlot = INDEX_NONE, FName WeaponId = NAME_None, FName FusionId = NAME_None);
	FVector2D SustainWaterHose(AWS2PlayerPawn& HosePawn, const FVector& Nozzle, const FVector2D& Target,
		float PressureInterval, float Radius, int32 Slot = INDEX_NONE, FName WeaponId = NAME_None,
		EWS2WeaponStyle Style = EWS2WeaponStyle::Water, FName FusionId = NAME_None);
	/** Proof counters for the sustained LaserOrbit path; populated only with
	 *  the explicit -ws2laserproof command-line flag. */
	struct FLaserOrbitProofStats
	{
		int32 Checks = 0;
		int32 ArcHits = 0;
		int32 RingEnemyChecks = 0;
		int32 RingNoArcEnemyChecks = 0;
		int32 ContactSparks = 0;
		int32 FeedbackEvents = 0;
		double DamageDealt = 0.0;
	};
	const FLaserOrbitProofStats& GetLaserOrbitProofStats() const { return LaserOrbitProof; }
	/** Sustained LaserOrbit (laserzirkel): server-side steady slice stream centred
	 *  on OwnerPawn's live position. DamagePerHit is the slice dealt per check;
	 *  only enemies on the visible arcs (shared geometry in WS2WeaponVisualProfile.h)
	 *  take damage. */
	int32 SustainLaserOrbit(AWS2PlayerPawn& OwnerPawn, float Radius, float DamagePerHit,
		bool bCrit, const FString& Element, float SlowTime, float BurnDps, float StunTime,
		float ArmorPierce, float Interval, float RefreshSeconds, float* DamageDealt = nullptr,
		AWS2PlayerPawn* Shooter = nullptr, double NowSecondsOverride = -1.0, float LifestealPct = 0.f,
		const FString& Origin = FString());
	int32 StepLaserOrbitCheck(AWS2PlayerPawn& OwnerPawn, double NowSecondsOverride = -1.0);
	double LaserOrbitNow() const;

	bool FindNearestEnemy(const FVector2D& From, float MaxRange, FVector2D& OutPosition,
		float ProjectileClearance = -1.f, bool bMeasureToEnemyEdge = false,
		FVector2D* OutVelocity = nullptr) const;
	/**
	 * Auto-aim selection with priority bonuses, 15 % / 0.15 s hysteresis and
	 * per-salvo lock. ProjectileClearance >= 0 requires a clear line of sight.
	 */
	bool FindAutoAimTarget(const FVector2D& From, float MaxRange, float ProjectileClearance,
		bool bMeasureToEnemyEdge, FWS2AutoAimState& State, FVector2D& OutPosition,
		FVector2D* OutVelocity = nullptr, double Now = -1.0, int32 MaxPierceFollowThrough = 0) const;
	/** Nearest living boss whose body lies inside MaxRange plus its body radius. */
	bool FindAliveBossInReach(const FVector2D& From, float MaxRange, FVector2D& OutPosition,
		float ProjectileClearance = -1.f) const;
	/** Proof focus: clear very close adds first (guard > 0), otherwise aim at a living boss in reach, else nearest enemy. */
	bool FindProofFocusTarget(const FVector2D& From, float Reach, float AddThreatRange, FVector2D& OutPosition,
		float ProjectileClearance = -1.f) const;
	/**
	 * Picks the enemy whose firing line exposes the most live bodies within
	 * MaxPierce follow-through hits. Pierce weapons otherwise waste their
	 * signature because the nearest body rarely has another one behind it.
	 */
	bool FindBestPierceTarget(const FVector2D& From, float MaxRange, float ProjectileClearance,
		int32 MaxPierce, FVector2D& OutPosition, FVector2D* OutVelocity = nullptr) const;
	bool FindBullseyeTarget(const FVector2D& From, float MaxRange, int32& OutSlot,
		uint64& OutLife, FVector2D& OutPosition) const;
	bool GetBullseyeTarget(int32 Slot, uint64 Life, FVector2D& OutPosition) const;
	bool HitBullseyeTarget(int32 Slot, uint64 Life, const FVector2D& From, float VolleyDamage,
		FVector2D& OutPosition, float& OutDamageDealt, AWS2PlayerPawn* Shooter = nullptr,
		const FString& Origin = FString());

	/** Each returns bodies hit and can add the enemy HP removed to a shared accumulator. */
	int32 DamageArc(const FVector2D& From, const FVector2D& Dir, float Range, float ArcDegrees,
		float Damage, bool bCrit, const FString& Element, float SlowTime, float BurnDps, float StunTime,
		float ArmorPierce, float Knockback, float* DamageDealt = nullptr,
		EWS2WeaponStyle Style = EWS2WeaponStyle::Count, AWS2PlayerPawn* Shooter = nullptr,
		const FString& Origin = FString(), float SlowStrength = 0.f);
	int32 DamageLine(const FVector2D& From, const FVector2D& Dir, float Range, float Damage, bool bCrit,
		const FString& Element, float SlowTime, float BurnDps, float StunTime, float ArmorPierce,
		float* DamageDealt = nullptr, EWS2WeaponStyle Style = EWS2WeaponStyle::Count,
		float Knockback = 0.f, float HalfWidth = 28.f, bool bRespectCover = false, float CoverSafePush = 0.f,
		AWS2PlayerPawn* Shooter = nullptr, const FString& Origin = FString(), float SlowStrength = 0.f);
	int32 DamageArea(const FVector2D& Center, float Radius, float Damage, bool bCrit, const FString& Element,
		float SlowTime, float BurnDps, float StunTime, float ArmorPierce, float* DamageDealt = nullptr,
		EWS2WeaponStyle Style = EWS2WeaponStyle::Count, bool bRespectCover = false, float Knockback = 0.f,
		AWS2PlayerPawn* Shooter = nullptr, int32 MaxDetailedContacts = 0, const FString& Origin = FString(),
		float SlowStrength = 0.f);
	/** Ability rings and cones affect live enemy bodies on the authority. MarkBonus is fractional. */
	int32 ApplyAbilityImpact(const FVector2D& Origin, const FVector2D& Direction, float Radius, float ArcDegrees,
		float Damage, float SlowSeconds, float StunSeconds, float PushDistance, float MarkSeconds, float MarkBonus,
		bool bRespectCover = false, AWS2PlayerPawn* Shooter = nullptr);
	bool ApplyAbilityHook(const FVector2D& From, const FVector2D& Target, float Damage, float StunSeconds,
		float PullDistance, FVector2D& OutPosition, AWS2PlayerPawn* Shooter = nullptr);

	int32 DamageChain(const FVector2D& From, float Damage, int32 Links, float ChainRange, bool bCrit,
		const FString& Element, float StunTime, float ArmorPierce, float* DamageDealt = nullptr,
		EWS2WeaponStyle Style = EWS2WeaponStyle::Count, const FVector* VisualOrigin = nullptr,
		AWS2PlayerPawn* Shooter = nullptr, const FString& Origin = FString());
	bool HealEnemiesNear(const FVector2D& Center, float Radius, float Amount);

	void RegisterShot(int32 Count = 1) { ProjectileFires += FMath::Max(0, Count); }
	void RegisterHit(int32 Count = 1) { ProjectileHits += FMath::Max(0, Count); }
	/** Starts one weapon trigger; every target damaged by it is collected once. */
	void BeginWeaponProofShot();
	void ResetWeaponProofStats();
	/** Re-seeds the shared spawn/spread stream at a weapon-trial loadout. */
	void ResetProofRandomStream();
	FString WeaponProofDiag() const;
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlaySfx(uint8 Sfx, FVector Location);
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastDamageNumber(FVector WorldLocation, float Amount, bool bCrit, float Radius);

	struct FDamageNumber
	{
		FVector WorldLocation = FVector::ZeroVector;
		float Amount = 0.f;
		float Radius = 12.f;
		double StartedAt = 0.0;
		bool bCrit = false;
		/** Number of hits bundled into this number. */
		int32 Hits = 1;
	};
	/** Merge rule for bundled floating damage numbers (same crit, nearby, fresh). */
	static bool ShouldMergeDamageNumber(const FDamageNumber& Existing, const FVector& WorldLocation,
		bool bCrit, double Now);
	static constexpr int32 MaxDamageNumberCount = 48;
	static float HitFeedbackPulseScale(EWS2WeaponStyle Style, bool bCrit, int32 PaletteKey = 0);
	static int32 HitFeedbackPattern(EWS2WeaponStyle Style);
	/** Stable per-weapon marker geometry signature; 0 is the generic style shape. */
	static int32 HitFeedbackGeometryVariant(int32 PaletteKey);
	const TArray<FDamageNumber>& GetDamageNumbers() const { return DamageNumbers; }
	uint32 GetDamageNumberRevision() const { return DamageNumberRevision; }

	int32 GetAliveCount() const { return HasAuthority() ? AliveCount : NetAliveCount; }
	int32 GetProjectileCount() const { return HasAuthority() ? Projectiles.Num() : NetProjectiles.Rows.Num(); }
	int32 GetEnemyProjectileCount() const { return HasAuthority() ? EnemyProjectiles.Num() : NetShots.Num(); }
	int32 GetPeakEnemies() const { return PeakEnemies; }
	int32 GetProjectileFires() const { return ProjectileFires; }
	int32 GetProjectileHits() const { return ProjectileHits; }
	int32 GetProjectileWallHits() const { return ProjectileWallHits; }
	/** Projectiles that ended on cover or expired without touching an enemy. */
	int32 GetProjectileMisses() const { return ProjectileMisses; }
	int32 GetProjectileExpires() const { return ProjectileExpires; }
	int32 GetKillCount() const { return KillCount; }
	/** Test/proof read: confirmed HP+shield damage credited to this shooter. */
	double GetCreditedWeaponDamage(AWS2PlayerPawn* Pawn) const;
	bool HasCreditedWeaponDamage(AWS2PlayerPawn* Pawn) const;
	int32 GetCreditedKills(AWS2PlayerPawn* Pawn) const;
	float GetWorstOverlap() const { return WorstOverlap; }
	int32 GetOverlapPairs() const { return OverlapPairs; }
	/** Alive cheap swarm members that receive the simple boid steering. */
	int32 GetSwarmAgentCount() const;
	/** Boid steering recomputations so far (round-robin, a quarter per frame). */
	int32 GetSwarmSteerUpdates() const { return SwarmSteerUpdates; }
	/** One-line gunplay self-check: shots, hits, kills, cover contacts and clean misses. */
	FString GunplayDiag() const;
	/** One-line render self-check: instance totals, mesh and material actually bound. */
	void ConfigureBrandmauer(bool bTheme, bool bSkins)
	{
		bBrandmauer = bTheme;
		bBrandmauerSkins = bSkins;
	}

	FString RenderDiag() const;
	void ClearAll(bool bKeepBossDefeat = false);
	/** Collect outstanding materials before a successfully completed wave is cleared. */
	void ClearCompletedWave(bool bKeepBossDefeat = false);
	void ResetForRun();
	void SpawnPickupAt(const FVector2D& Position, int32 Amount);
	int32 GetPickupCount() const { return HasAuthority() ? Pickups.Num() : NetPickups.Num(); }

	float ConsumeHitStop()
	{
		const float Value = PendingHitStop;
		PendingHitStop = 0.f;
		return Value;
	}
	FWS2PendingCameraImpact ConsumeCameraImpact()
	{
		const FWS2PendingCameraImpact Impact = PendingCameraImpact;
		PendingCameraImpact = {};
		return Impact;
	}

	struct FBossLockedShot
	{
		FVector2D Direction = FVector2D::ZeroVector;
		float Speed = 0.f;
		float Damage = 0.f;
		float Radius = 0.f;
	};

	struct FBossAttackPlan
	{
		FWS2BossWarning Warning;
		FVector2D Origin = FVector2D::ZeroVector;
		TArray<FBossLockedShot> Shots;
		FVector2D ChargeEnd = FVector2D::ZeroVector;
		float ChargeSpeed = 0.f;
		float ChargeDamage = 0.f;
		TArray<TWeakObjectPtr<AWS2PlayerPawn>, TInlineAllocator<4>> ChargeVictims;
	};

	struct FEnemy
	{
		uint64 Life = 0;
		FVector2D Pos = FVector2D::ZeroVector;
		FVector2D Vel = FVector2D::ZeroVector;
		FVector2D ChargeDir = FVector2D::ZeroVector;
		FVector2D MeleeOrigin = FVector2D::ZeroVector;
		/** Director role tag (0xFF none); bSwarmAgent gets the simple boid steering. */
		uint8 WaveRole = 0xFF;
		bool bSwarmAgent = false;
		FVector2D SwarmOffset = FVector2D::ZeroVector;
		FVector2D SwarmDir = FVector2D::ZeroVector;
		float Hp = 10.f;
		float MaxHp = 10.f;
		// Combat trace only: lifetime and hits are logged when -ws2combattrace is on.
		double SpawnTime = 0.0;
		double FirstHitTime = -1.0;
		int32 HitCount = 0;
		float Radius = 12.f;
		float Speed = 100.f;
		float Damage = 6.f;
		float DamageScale = 1.f;
		float VisualYaw = 0.f;
		double HealPoseUntil = 0.0;
		double RangedRecoilUntil = 0.0;
		float Armor = 0.f;
		float HitFeedbackTime = 0.f;
		uint8 HitFeedbackHeading = 0;
		float SlowTime = 0.f;
		// 0 means no active slow; 0.3 slows movement to 70 % for the active weapon.
		float SlowStrength = 0.f;
		float HasteTime = 0.f;
		float HasteMul = 1.f;
		float BurnTime = 0.f;
		float BurnDps = 0.f;
		EWS2WeaponStyle BurnStyle = EWS2WeaponStyle::Count;
		TWeakObjectPtr<AWS2PlayerPawn> BurnShooter;
		FString BurnOrigin;
		float ShockTime = 0.f;
		float AbilityStunTime = 0.f;
		float AbilityMarkTime = 0.f;
		float AbilityMarkBonus = 0.f;
		/** Guard pressure ("Bresche"): direct hits crack it, brittle amplifies damage. */
		WS2CombatDepth::FBrescheState Bresche;
		/** Remaining seconds of the short visual pressure-gain pulse. */
		float BrescheFeedback = 0.f;
		float FireTimer = 0.f;
		float BossAbilityTimer = 0.f;
		/** Encoded WS2Danger::EKind + 1 and 0..255 progress, computed on the authority. */
		uint8 DangerKind = 0;
		uint8 DangerProgress = 0;
		bool bExploderAnnounced = false;
		bool bBossAbilityAnnounced = false;
		float AbilityTimer = 0.f;
		float ChargeTimer = 0.f;
		float ChargeCooldown = 0.f;
		float MeleeReadyAt = 0.f;
		float Shield = 0.f;
		float MaxShield = 0.f;
		uint16 ShieldPulseSerial = 0;
		uint16 ShieldBreakSerial = 0;
		int32 DefIndex = 0;
		int32 BossIndex = -1;
		int32 Phase = 0;
		int32 MeleeSerial = 0;
		int32 ShooterSerial = 0;
		int32 MortarSerial = 0;
		EWS2MeleeKind MeleeKind = EWS2MeleeKind::None;
		EWS2ImpactFeedback HitFeedback = EWS2ImpactFeedback::None;
		uint8 HitFeedbackStyle = 0;
		uint8 HitFeedbackVariant = 0;
		bool bAlive = false;
		bool bElite = false;
		bool bBoss = false;
		bool bBounty = false;
		bool bFlying = false;
		bool bTrackVisualFacing = false;
		bool bTelegraphedShooter = false;
		bool bSpitter = false;
		bool bMortar = false;
		/** AI role for boss-summoned adds: flanker, bomber, orbiter, guardian or empty. */
		FName BossAddAI = NAME_None;
		TSharedPtr<FBossAttackPlan> BossAttack;
		TSharedPtr<FBossAttackPlan> ActiveBossCharge;
		TWeakObjectPtr<AWS2PlayerPawn> MeleeTarget;
		TWeakObjectPtr<AWS2PlayerPawn> ShooterTarget;

		bool HasCommittedBossMotion() const { return BossAttack.IsValid() || ActiveBossCharge.IsValid(); }
	};

	struct FProjectile
	{
		FVector2D Pos = FVector2D::ZeroVector;
		FVector2D Vel = FVector2D::ZeroVector;
		FVector LaunchOffset = FVector::ZeroVector;
		float LaunchHeight = -1.f;
		float RiseSpeed = 0.f;
		float Gravity = 0.f;
		float FlightSeconds = 0.f;
		float LaunchProgress = 1.f;
		float LaunchProgressPerSecond = 0.f;
		double FlightPitch() const
		{
			return FMath::RadiansToDegrees(FMath::Atan2(
				static_cast<double>(RiseSpeed - Gravity * FlightSeconds), Vel.Size()));
		}

		double LaunchWeight() const
		{
			const double Progress = LaunchProgress;
			return 1.0 - Progress * Progress * (3.0 - 2.0 * Progress);
		}
		float Damage = 0.f;
		float Life = 0.f;
		float Radius = 8.f;
		float Knockback = 0.f;
		float BlastRadius = 0.f;
		float SlowTime = 0.f;
		float SlowStrength = 0.f;
		float BurnDps = 0.f;
		float StunTime = 0.f;
		float Chain = 0.f;
		float ChainRange = 150.f;
		float Lifesteal = 0.f;
		float ArmorPierce = 0.f;
		TWeakObjectPtr<AWS2PlayerPawn> Shooter;
		FString Origin;
		uint32 VisualId = 0;
		int32 PierceLeft = 0;
		int32 BounceLeft = 0;
		bool bCrit = false;
		FString Element;
		FName FusionId = NAME_None;
		EWS2WeaponStyle Style = EWS2WeaponStyle::Brass;
		EWS2ProjectileSilhouette Silhouette = EWS2ProjectileSilhouette::Family;
		TArray<int32> Hits;
		uint64 ProofShot = 0;
	};

	struct FEnemyShot
	{
		FVector2D Pos = FVector2D::ZeroVector;
		FVector2D Vel = FVector2D::ZeroVector;
		float Life = 1.8f;
		float Radius = 10.f;
		float Damage = 8.f;
		FLinearColor Color = FLinearColor(1.f, 0.3f, 0.3f);
		double DistanceLeft = 0.0;
		int32 ShooterSerial = 0;
		bool bBlockedByCover = false;
		bool bSaucerLaser = false;
		bool bBossVolley = false;
	};

	struct FPickup
	{
		FVector2D Pos = FVector2D::ZeroVector;
		int32 Amount = 1;
		float Life = 20.f;
	};

	/** One boss instance's phase log, written verbatim into the arena result JSON. */
	struct FBossRuntime
	{
		int32 BossDefIndex = -1;
		int32 EnemySlot = -1;
		int32 Phase = 0;
		int32 Attacks = 0;
		bool bDefeated = false;
		float SpawnTime = 0.f;
		float Hp = 0.f;
		float MaxHp = 0.f;
		TArray<int32> PhaseReached;
		TArray<FString> PhasePatterns;
		TArray<WS2BossAbilities::EAbility> PhaseAbilities;
		int32 AbilityCasts = 0;
	};

	struct FBossAbilityAnnouncement
	{
		WS2BossAbilities::EAbility Ability = WS2BossAbilities::EAbility::None;
		int32 PhaseIndex = 0;
		bool bPhaseStart = false;
	};

	bool HasBossAlive() const;
	int32 GetActiveBossPhase() const;
	/** Active boss phase ability for the HUD; false without a live named boss ability. */
	bool GetActiveBossAbility(FString& OutKey, FString& OutName, FString& OutEffect, float& OutShieldPct) const;
	/** Moves pending phase-start/cast announcements out for the game mode's toast path. */
	void DrainBossAbilityAnnouncements(TArray<FBossAbilityAnnouncement>& Out);
	/** Current phase goal and counter hint; false when no named boss is alive. */
	bool GetActiveBossTask(FString& OutTask, FString& OutCounter) const;
	/** Signature display name of the live named boss, empty when no named boss lives. */
	FString GetActiveBossSignatureName() const;
	/** Active boss phase arena state, display name and add AI role; false without a live named boss. */
	bool GetActiveBossArenaInfo(FString& OutState, FString& OutName, FString& OutAddAI) const;
	const TArray<FEnemy>& GetEnemies() const { return Enemies; }
	const TArray<int32>& GetFreeSlots() const { return FreeSlots; }
	const TArray<int32>& GetEnemySpawnCounts() const { return SpawnCounts; }
	const TArray<int32>& GetEnemyKillCounts() const { return KillCounts; }
	const TArray<FBossRuntime>& GetBossRuntimes() const { return BossRuntimes; }
	/** Proof helper: drops in-flight shots and transient weapon FX so the next shot is isolated. */
	void ClearCombatFxForProof();
	/** Proof helper: moves one non-boss enemy in front of the shooter so chain/melee FX find a target. */
	void PlaceProofTargetInFront(const FVector2D& From, const FVector2D& Direction, float Distance);
private:
	friend class FWS2ExpiredWavePickupTest;
	friend class FWS2FlowPickupMagnetTest;
	friend class FWS2BossPartyDamageTest;
	friend class FWS2VolleyImpactBudgetTest;
	friend class FWS2DartFlightTest;
	friend class FWS2MeleeBalanceTest;
	friend class FWS2MuzzleMovementTest;
	friend class FWS2WaveCombatReportFireTest;
	friend class FWS2LaserOrbitDamageTest;
	friend class FWS2BrescheCrowdTest;
	friend class FWS2FusionHitTest;
	friend class FWS2FusionGameplayTest;
	friend class FWS2UpgradeFeelGameplayTest;
	friend class FWS2BrandmauerWeaponsTest;
	friend class FWS2HeroWeaponsTest;
	friend class FWS2WaterJetTimingTest;
	friend class FWS2EnemyDefeatBudgetTest;
	friend class FWS2CrowdLayerTest;
	friend class FWS2PlayerEnemyPassThroughTest;
	friend struct FWS2WeaponMuzzleProof;
	static constexpr float EnemyProjectileLifetime = 2.4f;
	static constexpr double RangedRecoilDuration = 0.28;

	friend class FWS2SignalHierarchyTest;
	friend class FWS2SlowStrengthTest;
	friend class FWS2BounceTest;
	friend class FWS2BossArenaStatesTest;
	friend class FWS2BossPhaseAbilitiesTest;
	friend class FWS2BossAbilityPresentationTest;
	friend class FWS2BossAddAITest;
	friend class FWS2BossGuardianAuraTest;
	void RebuildGrid();
	void UpdateEnemies(float Dt);
	void UpdateEnemyMovement(FEnemy& Enemy, float Dt, const FVector2D& PlayerPos, float Dist,
		const FVector2D& ChaseDir);
	void UpdateEnemyProfile(FEnemy& Enemy, float Dt, const FVector2D& PlayerPos, float Dist);
	void UpdateBoss(FEnemy& Enemy, int32 EnemySlot, float Dt, const FVector2D& PlayerPos);
	/** Starts a boss phase: clears old shield state, applies the initial bulwark shield and arms the phase ability. */
	void BeginBossPhaseAbility(FEnemy& Enemy, const WS2::FBossDef& Def, int32 PhaseIndex);
	/** Casts the phase ability when its timer is due during the boss idle window. Returns true on cast. */
	bool TryBossAbility(FEnemy& Enemy, int32 EnemySlot, const WS2::FBossDef& Def, const FVector2D& PlayerPos);
	/** Applies the gameplay effect of the active boss phase arena state (burn, pull). Runs on authority only. */
	void UpdateBossArena(float Dt);
	void BeginBossWarning(FEnemy& Enemy, const WS2::FBossDef& Def, const FVector2D& PlayerPos);
	void ResolveBossWarning(FEnemy& Enemy, int32 EnemySlot, const WS2::FBossDef& Def, float Now);
	void CancelBossWarning(FEnemy& Enemy, const TCHAR* Reason);
	void RemoveBossWarning(int32 Serial);
	void StepBossCharge(FEnemy& Enemy, float Dt);
	void StepBossWarningProof();
	/** Verification-only: -ws2proof=boss|summoner|status|bossability screenshots and traces. */
	void StepReleaseProof();
	void StepEnemyNavigationProof(float Dt);
	void StepEnemyMeleeProof(float Dt);
	bool UpdateEnemyMelee(FEnemy& Enemy, AWS2PlayerPawn* Target, float Now, bool bInterrupted);
	void CancelEnemyMelee(FEnemy& Enemy, const TCHAR* Reason);
	void ReleaseEnemyMelee(FEnemy& Enemy);
	void InitMeleeCueMeshes();
	void RenderMeleeCues(TConstArrayView<FWS2MeleeCue> Cues);
	bool UpdateEnemyShooter(FEnemy& Enemy, AWS2PlayerPawn* Target, float Now, bool bInterrupted);
	void ClearShooterCue(FEnemy& Enemy);
	void CancelEnemyShooter(FEnemy& Enemy, const TCHAR* Reason);
	bool AdvanceShooterBolt(FEnemyShot& Shot, float DeltaSeconds);
	bool AdvanceGroundEnemyShot(FEnemyShot& Shot, float DeltaSeconds);
	void InitShooterCueMeshes();
	void RenderShooterCues(TConstArrayView<FWS2ShooterCue> Cues);
	bool UpdateEnemyMortar(FEnemy& Enemy, AWS2PlayerPawn* Target, double Now, bool bInterrupted);
	void CancelEnemyMortar(FEnemy& Enemy, const TCHAR* Reason);
	void AdvanceMortarCues(double Now);
	void InitMortarCueMeshes();
	void RenderMortarCues(TConstArrayView<FWS2MortarCue> Cues);
	void InitDangerMeshes();
	void RenderDangerLanguage();
	double BossSignatureNow() const;
	void InitBossSignatureMeshes();
	void RenderBossSignatures();
	void ClearBossSignatureRender();
	void EmitBossSignatureCue(int32 BossIndex, uint8 Kind, int32 Phase, const FVector2D& ArenaPos, float Duration);
	void PlayBossSignatureSfx(int32 BossIndex, const FVector2D& ArenaPos);
	double WeaponUpgradeNow() const;
	void InitWeaponUpgradeMeshes();
	void RenderWeaponUpgrades();
	void ClearWeaponUpgradeRender();
	double CoopSignalNow() const;
	void InitCoopSignalMeshes();
	void RenderCoopSignals();
	void ClearCoopSignalRender();
	void UpdateEnemyDangerStates(double Now);
	void PlayDangerSfx(WS2Danger::EKind Kind, const FVector& WorldLocation);
	void EmitDangerCue(WS2Danger::EKind Kind, const FVector2D& Origin, const FVector2D& Target, float Radius, float Duration);
	void StepShooterProof(float DeltaSeconds);
	bool StepHealProof();
	bool StepProjectileCoverProof();
	bool StepEnemyProjectileCoverProof();
	/** -ws2doveproof: automated proof of the three-dove cap and of the weapon reach. */
	void StepDoveProof(float DeltaSeconds);
	bool bDoveProofRunning = false;
	int32 DoveProofStage = 0;
	double DoveProofStageAt = 0.0;
	int32 DoveProofShooters = 0;
	int32 DoveProofVolleys = 0;
	int32 DoveProofSpawned = 0;
	int32 DoveProofCapped = 0;
	int32 DoveProofMaxLive = 0;
	int32 DoveProofTargetSlot = INDEX_NONE;
	float DoveProofRange = 0.f;
	int32 DoveProofDummies[2] = {INDEX_NONE, INDEX_NONE};
	FVector2D DoveProofShooterPos[2] = {FVector2D::ZeroVector, FVector2D::ZeroVector};
	void RenderHealCues(TConstArrayView<FWS2EnemyHealCue> Cues);
	bool bEnemyProjectileCoverProofComplete = false;
	int32 CoverProofCaseIndex = INDEX_NONE;
	int32 CoverProofBlockIndex = INDEX_NONE;
	double NextCoverProofAt = 0.0;
	FVector2D CoverProofPoint = FVector2D::ZeroVector;
	FVector2D CoverProofNormal = FVector2D::ZeroVector;
	FVector2D CoverProofOpen = FVector2D::ZeroVector;
	void PrepareEnemyVisualProof();
	void CaptureEnemyVisualProof();
	void FireEnemyShot(const FVector2D& From, const FVector2D& Dir, float Speed, float Damage,
		const FLinearColor& Color, float Radius = 10.f, bool bBlockedByCover = false, bool bBossVolley = false);
	void SummonForBoss(const FVector2D& Origin, const FString& SummonId, float DamageScale, const FString& AddAI);
	void ResolveOverlaps(float Dt);
	void ResolveOverlapsOnce(TArray<int32>& Neighbors);
	FVector2D DepenetrateSpawn(const FVector2D& Wanted, float Radius, FWS2Rng& PositionRng);
	void MeasureOverlaps(TArray<int32>& Neighbors);
	void UpdateProjectiles(float Dt);
	void UpdateEnemyProjectiles(float Dt);
	void UpdatePickups(float Dt);
	void CreditPickup(AWS2PlayerPawn* Collector, int64 Amount, TOptional<FVector> WorldOrigin = {});
	void PreserveExpiredPickup(AWS2PlayerPawn* Nearest, int32 Amount);
	void ForgetExpiredPickupOwner(AWS2PlayerPawn* LeavingPlayer);
	void UpdateRender();
	static void FlushInstanceLayer(UInstancedStaticMeshComponent& Mesh, TArray<FTransform>& Transforms,
		bool bWorldSpace = false);
	static void FlushInstanceLayers(TMap<UInstancedStaticMeshComponent*, TArray<FTransform>>& Layers,
		bool bWorldSpace = false);
	/**
	 * Direct-write body layers (authority boss bodies and the tank heading
	 * diagnostic): existing instances are updated in place and only the
	 * trailing instances are added or removed each frame. The instance index
	 * stays the live ISM index, because painted bosses and silhouette queries
	 * read it in the same frame.
	 */
	int32 SubmitDirectInstance(UInstancedStaticMeshComponent& Mesh, const FTransform& Transform);
	void TrimFrameInstances();
	/**
	 * Party badges on the field: one flat plate plus the party logo on the
	 * floor beside every enemy. Four instanced layers per role instead of one
	 * component per body keep the draw calls constant on Android.
	 */
	void EnsureFactionBadges();
	void ClearFactionBadges();
	void RenderFactionBadge(const FVector2D& World, float Radius, int32 DefIndex);
	void UpdateNetSnapshot();
	void BeginClientEnemySnapshot();
	void RenderClientEnemies(float DeltaSeconds);
	void RenderNetGroundObjects();
	WS2SnapshotMotion::FPose ClientEnemyPose(const FWS2NetEnemy& Enemy) const;
	int32 SubmitClientEnemyBody(UInstancedStaticMeshComponent& Mesh, const FWS2NetEnemy& Enemy,
		const FTransform& Transform, float VisualYaw);
	void TraceTankSnapshot(const TCHAR* TraceRole) const;
	bool StepHitFeedbackProof(float DeltaSeconds);
	void InitHitFeedbackMeshes();
	void ClearHitFeedbackMeshes();
	/** Starts a frame: clears the layout trackers and the per-layer write buffers. */
	void BeginHitFeedbackFrame();
	/** Writes all hit-feedback layers incrementally (prefix in place, tail add/remove). */
	void FlushHitFeedbackMeshes();
	void EnsureEnemyStatusMeshes();
	/** Rendered boss instance transform and mesh-local bounds (scale, rotation, pulse and bob included). */
	bool GetBossVisualBox(int32 BossDefIndex, FTransform& OutTransform, FBox& OutLocalBounds) const;
	void DrawEnemyStatus(const FVector2D& World, float Radius, uint8 StatusFlags);
	/** Draws the role-specific floor sign under a special enemy. */
	void DrawEnemyRoleMarker(const FVector2D& World, float Radius, int32 DefIndex, bool bElite);
	void DrawEliteAura(const FVector2D& World, float Radius);
	void DrawBreschePressure(const FVector2D& World, float Radius, uint8 StatusFlags, float Fraction, float Pulse);
	void DrawBossShield(const FVector2D& World, float Radius, float ShieldPct, uint16 PulseSerial, uint16 BreakSerial, uint64 Life);
	void RenderEnemy(const FVector2D& World, float Radius, int32 DefIndex, int32 BossIndex,
		bool bBoss, float Flash, uint8 HitFeedbackHeading, float VisualYaw, uint8 HealPose, uint8 RangedPose, int32 Row, const FVector& Camera,
		const FWS2NetEnemy* ClientRow = nullptr, uint8 StatusFlags = 0,
		float ShieldPct = 0.f, uint16 ShieldPulseSerial = 0, uint16 ShieldBreakSerial = 0,
		float BreschePressure = 0.f, float BreschePulse = 0.f,
		uint8 HitFeedbackStyle = 0, bool bElite = false, uint8 HitFeedbackVariant = 0);
	uint8 GetRangedPose(const FEnemy& Enemy, double Now) const;
	void TraceHealerBody(const UInstancedStaticMeshComponent& Mesh, const FTransform& Transform, int32 Row,
		float VisualYaw, float RenderYaw, float Cast, bool bAuthored);
	static bool TryLoadCityBossArt(const WS2::FBossDef& Def, UStaticMesh*& Mesh, UMaterialInterface*& Material);
	void FaceCityBoss(FEnemy& Enemy, const FVector2D& Direction, float MaxTurn) const;
	float GetBossWindup(const FVector2D& World, float Radius) const;
	void DrawHitFeedback(EWS2ImpactFeedback Feedback, float Strength, const FVector& Reference, float Radius, const FVector& Camera,
		uint8 Heading = 0, uint8 HitFeedbackStyle = 0, uint8 HitFeedbackVariant = 0);
	void TraceHitFeedback(int32 Index, const FVector& Reference, const FVector& Marker, int32 InstanceCount, bool bLegacy, uint8 Heading);
	bool DisplaceAbilityEnemy(FEnemy& Enemy, const FVector2D& Origin, const FVector2D& Fallback,
		float PushDistance) const;
	void KillEnemy(int32 Index, const FVector2D& FinalBlow = FVector2D::ZeroVector,
		EWS2WeaponStyle Style = EWS2WeaponStyle::Count, AWS2PlayerPawn* Shooter = nullptr,
		bool bArenaHazard = false, const FString& HazardName = FString());
	void BreakBresche(int32 Index, AWS2PlayerPawn* Shooter, bool bFromShatter);
	void InitEnemyDefeatMeshes();
	void PublishEnemyDefeat(const FEnemy& Enemy, const WS2::FEnemyDef& Def, const FVector2D& FinalBlow,
		EWS2WeaponStyle Style);
	void RenderEnemyDefeats(TConstArrayView<FWS2WeaponFx> Effects);
	void FlushEnemyDefeatLayers();
	void PublishBossDefeat(const FEnemy& Enemy);
	static bool IsMetallicBossDefeat(int32 BossIndex);
	bool UpdateBossDefeat();
	void UpdateLocalCitySightlines(float DeltaSeconds, bool bBossDefeatShot);
	void ClearBossDefeatRender();
	int32 DrawBossDefeat(const FWS2BossDefeatCue& Cue, float Progress);
	float DamageEnemy(int32 Index, float Damage, bool bCrit, const FVector2D& Dir, float Knockback,
		const FString& Element = FString(), float SlowTime = 0.f, float BurnDps = 0.f,
		float StunTime = 0.f, float ArmorPierce = 0.f, bool bPeriodic = false,
		EWS2WeaponStyle Style = EWS2WeaponStyle::Count, const FProjectile* Projectile = nullptr,
		AWS2PlayerPawn* Shooter = nullptr, bool bEmitContact = true, const FString& Origin = FString(),
		float SlowStrength = 0.f);

	UInstancedStaticMeshComponent* EnsureEnemyMesh(int32 DefIndex);
	UInstancedStaticMeshComponent* EnsureBossMesh(int32 BossDefIndex);
	void LoadWeaponRenderAssets();
	/** Draws the replicated short spawn previews as small hatched floor patches. */
	void RenderSpawnTelegraphs();
	void ClearWeaponProjectileRender();
	void FlushWeaponProjectileLayers();
	FVector ProjectileViewPosition(const FProjectile& Projectile) const;
	void RenderClientProjectiles(float DeltaSeconds);
	void RenderWeaponProjectile(const FVector& World, float Radius, EWS2WeaponStyle Style,
		EWS2ProjectileSilhouette Silhouette, float Heading, const FVector& Camera, const FProjectile* FlightProof = nullptr,
		TMap<int32, TArray<FTransform>>* FrameLayers = nullptr, float FlightPitch = 0.f, FName WeaponId = NAME_None,
		FName FusionId = NAME_None);
	void RenderWeaponEffects(TConstArrayView<FWS2WeaponFx> Effects);
	AWS2Arena* GetLocalRenderArena();
	void EnsureEnemyShotMeshes();
	void ClearEnemyShotMeshes();
	FVector GetCueProjectionOrigin() const;
	void RenderEnemyShot(const FVector2D& World, float Radius, const FVector& ProjectionOrigin,
		const FVector2D& LaserDirection);
	UInstancedStaticMeshComponent* EnsurePickupMesh();

	UInstancedStaticMeshComponent* EnsureEnemyShadowMesh();
	void RenderEnemyShadow(const FVector2D& World, float Radius);
	void RenderPickup(const FVector2D& World, bool bRich, const FVector& ProjectionOrigin);
	void TracePickupVisual(int32 RichCount);
	UStaticMesh* LoadEnemyArchetype(const WS2::FEnemyDef& Def, FString& OutAssetKey) const;
	UStaticMesh* LoadBossArchetype(const WS2::FBossDef& Def, FString& OutAssetKey) const;

	struct FWaveApproachObservation
	{
		int32 Wave = 0;
		int32 Beat = 0;
		uint32 WarningSerial = 0;
		int32 EnemySlot = INDEX_NONE;
		uint64 Life = 0;
		double Reach = 0.0;
		double Closest = TNumericLimits<double>::Max();
	};

	struct FWaveApproachSample
	{
		FVector2D EnemyWorld = FVector2D::ZeroVector;
		FVector2D PlayerWorld = FVector2D::ZeroVector;
		double Distance = 0.0;
		bool bClearInRange = false;
	};

	bool ReadWaveApproachSample(FWaveApproachObservation& Observation, FWaveApproachSample& Sample) const;
	void WriteWaveApproachOutcome(const FWaveApproachObservation& Observation, double Time, const TCHAR* Status,
		const FWaveApproachSample* Sample) const;
	void SampleWaveApproaches();
	void FinishWaveApproachOnDeath(int32 EnemySlot, uint64 Life);
	void AbortWaveApproaches();
	/** Queues a summoner/boss-add spawn behind a visible hatched telegraph. */
	void QueueTelegraphedSpawn(const WS2::FEnemyDef& Def, const FVector2D& Position, float DamageScale, FName BossAddAI = NAME_None,
		float HealthScale = 1.f);
	void AddLocalDamageNumber(const FVector& WorldLocation, float Amount, bool bCrit, float Radius);
	void TickPendingCrowdSpawns();

	struct FPendingCrowdSpawn
	{
		FString DefId;
		FVector2D Position = FVector2D::ZeroVector;
		float DamageScale = 1.f;
		float HealthScale = 1.f;
		FName BossAddAI = NAME_None;
		EWS2SpawnTelegraphSource Source = EWS2SpawnTelegraphSource::Summoner;
		double SpawnAt = 0.0;
		int32 Serial = 0;
	};
	TArray<FPendingCrowdSpawn> PendingCrowdSpawns;
	int32 NextCrowdSpawnSerial = 0;
	TArray<FDamageNumber> DamageNumbers;
	uint32 DamageNumberRevision = 0;

	TArray<FEnemy> Enemies;
	TArray<int32> FreeSlots;
	uint64 NextEnemyLife = 0;
	TArray<FWaveApproachObservation, TInlineAllocator<10>> WaveApproachObservations;
	int32 FindNearestEnemyIndex(const FVector2D& From, float MaxRange,
		float ProjectileClearance, bool bMeasureToEnemyEdge) const;
	bool EnemyHasLineOfSight(const FVector2D& From, const FEnemy& Enemy, float ProjectileClearance) const;
	TArray<FProjectile> Projectiles;
	uint32 NextProjectileVisualId = 0;
	TArray<FEnemyShot> EnemyProjectiles;
	TArray<FPickup> Pickups;
	// Bounded by active players, not by the number of expired drops.
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, int64> ExpiredPickupCredits;
	int64 UnattributedExpiredPickupCredits = 0;
	FWS2SpatialGrid Grid;
	FWS2Rng Rng;

	struct FBossSummonRequest
	{
		FVector2D Origin = FVector2D::ZeroVector;
		FString Id;
		float DamageScale = 1.f;
		FString AddAI;
	};
	TArray<FBossSummonRequest, TInlineAllocator<4>> BossSummons;
	int32 NextBossWarningSerial = 0;
	int32 NextMeleeSerial = 0;
	struct FMeleeCadence
	{
		int32 Pending = 0;
		float NextStartAt = 0.f;
	};
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, FMeleeCadence> MeleeCadences;
	TSet<int32> TracedMeleeCueSerials;

	UPROPERTY(Replicated)
	TArray<FWS2MeleeCue> MeleeCues;

	UPROPERTY()
	TArray<UInstancedStaticMeshComponent*> MeleeCueMeshes;

	int32 NextShooterSerial = 0;
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, FMeleeCadence> ShooterCadences;
	/** Per player: earliest projectile clock time a boss volley projectile may hit again. */
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, double> BossVolleyNextHitAt;
	/** Advances only in UpdateEnemyProjectiles, so the volley window is testable and pauses with the game. */
	double BossVolleyClock = 0.0;
	TSet<int32> TracedShooterCueSerials;
	TSet<int32> TracedMortarCueSerials;
	bool bShooterCaptureTaken = false;
	bool bSpitterCaptureTaken = false;
	bool bMortarCaptureTaken = false;
	int32 NextMortarSerial = 0;

	UPROPERTY(Replicated)
	TArray<FWS2ShooterCue> ShooterCues;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> ShooterCueMeshes;

	UPROPERTY(Replicated)
	TArray<FWS2MortarCue> MortarCues;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> MortarCueMeshes;

	int32 NextDangerCueSerial = 0;

	UPROPERTY(Replicated)
	TArray<FWS2DangerCue> DangerCues;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> DangerMeshes;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> EnemyShotCoreMesh = nullptr;

	int32 NextBossSignatureSerial = 0;

	UPROPERTY(Replicated)
	TArray<FWS2BossSignatureCue> BossSignatureCues;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> BossSignatureMeshes;

	int32 NextWeaponUpgradeSerial = 0;

	UPROPERTY(Replicated)
	TArray<FWS2WeaponUpgradeCue> WeaponUpgradeCues;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> WeaponUpgradeMeshes;

	int32 NextCoopSignalSerial = 0;

	UPROPERTY(Replicated)
	TArray<FWS2CoopSignalCue> CoopSignalCues;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> CoopSignalMeshes;

	friend struct FWS2DangerTestAccess;
	friend struct FWS2BossSignatureTestAccess;
	friend struct FWS2UpgradeFeelTestAccess;
	friend struct FWS2CoopSignalsTestAccess;
	friend class FWS2DangerLanguageRuntimeTest;

	UPROPERTY(Replicated)
	FWS2BossDefeatCue BossDefeatCue;

	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UInstancedStaticMeshComponent>> BossDefeatBodies;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> BossDefeatFragments;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> BossDefeatSparks;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> BossDefeatDust;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> BossDefeatRing;

	uint32 NextBossDefeatSerial = 0;
	uint32 ViewedBossDefeatSerial = 0;
	uint32 CapturedBossDefeatSerial = 0;
	double BossDefeatPlaybackStartedAt = 0.0;
	bool bBossDefeatVisible = false;

	UPROPERTY(Replicated)
	TArray<FWS2EnemyHealCue> HealCues;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> HealCueOutline;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> HealCueColor;

	int32 NextHealCueSerial = 0;
	int32 LastHealCueViewSerial = 0;
	bool bHealCueShotTaken = false;
	int32 HealerMeshDefIndex = INDEX_NONE;
	int32 MortarMeshDefIndex = INDEX_NONE;
	int32 TankMeshDefIndex = INDEX_NONE;
	int32 SaucerMeshDefIndex = INDEX_NONE;
	/** Waechter with the authored hull: the plates scan, so the body is not static. */
	/** Enemy defs that actually received the authored Waechter hull (scan animation gate). */
	TSet<int32> SentinelHullDefs;
	uint8 TracedRangedBodyPhases = 0;
	uint16 TracedTankHeadingBins = 0;
	double NextHealerIdleTraceAt = 0.0;
	double NextHealerCastTraceAt = 0.0;
	bool bHealProofStarted = false;

	int32 BossProofCase = 0;
	int32 BossProofSlot = INDEX_NONE;
	int32 BossProofAttackBaseline = 0;
	int32 BossProofObservedSerial = 0;
	float BossProofStageAt = 0.f;
	bool bBossProofComplete = false;
	/** Ticks the matrix observed the replicated boss clock while a fixture lived. */
	int32 BossProofClockBossTicks = 0;
	/** The matrix waits one frame for the clock to return to Timed after the last fixture. */
	bool bBossProofAwaitingClockReturn = false;
	float BossProofClockReturnDeadline = 0.f;
	int32 BossProofReportedPhases = 0;
	int32 BossProofReportedAborts = 0;

	UPROPERTY()
	USceneComponent* Root = nullptr;

	UPROPERTY()
	TArray<UInstancedStaticMeshComponent*> EnemyMeshes;

	/** Party badge layers, one per enemy faction, in WS2BrandmauerFactions order. */
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> FactionBadgeLogos;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> FactionBadgePlates;

	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> FactionBadgeTextures;

	/** Enemy def index -> badge faction index, or INDEX_NONE for no faction. */
	TArray<int32> BadgeFactionOfDef;
	bool bFactionBadgesReady = false;

	UPROPERTY()
	TArray<UInstancedStaticMeshComponent*> BossMeshes;

	UPROPERTY()
	TArray<UMaterialInterface*> EnemyMaterials;

	UPROPERTY()
	TArray<UMaterialInterface*> BossMaterials;
	// Runtime material of each textured boss, keyed by boss def index. The
	// Charge scalar feeds the windup into the emissive pulse.
	TMap<int32, class UMaterialInstanceDynamic*> BossSurfaceMIDs;

	UPROPERTY()
	TObjectPtr<UStaticMesh> WeaponRenderPlane;
	UPROPERTY()
	TObjectPtr<UStaticMesh> WeaponRenderCube;
	UPROPERTY()
	TObjectPtr<UStaticMesh> WeaponRenderSphere;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> WeaponRenderAtlas;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> WeaponRenderColor;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> SpawnTelegraphLayers;
	// Local render cache: each catch-up spawn keeps its bright ring for 0.42 s
	// after the telegraph disappears from the replicated array.
	struct FCatchUpTelegraphAfterglow
	{
		int32 Serial = 0;
		FVector2D WorldPos = FVector2D::ZeroVector;
		float Radius = 60.f;
		float ImpactTime = 0.f;
		bool bHatchTraced = false;
		bool bRingStartedTraced = false;
		bool bRingEndedTraced = false;
	};
	TArray<FCatchUpTelegraphAfterglow> CatchUpTelegraphAfterglows;
	int32 CatchUpTelegraphRunSerial = INDEX_NONE;
	UPROPERTY()
	TMap<int32, TObjectPtr<UInstancedStaticMeshComponent>> WeaponProjectileLayers;
	TSet<int32> TracedPlayerProjectileLooks;
	TSet<int32> CapturedPlayerProjectileLooks;
	TSet<EWS2WeaponStyle> TracedProjectileLaunchStyles;
	TSet<EWS2WeaponStyle> TracedProjectileSettledStyles;
	TSet<EWS2WeaponStyle> TracedProjectileContactStyles;
	UPROPERTY()
	TMap<int32, TObjectPtr<UInstancedStaticMeshComponent>> WeaponFxLayers;
	TMap<UInstancedStaticMeshComponent*, TArray<FTransform>> WeaponFxInstanceLayers;
	TSet<uint32> TracedMuzzleEvents;
	struct FLaserOrbitState
	{
		TWeakObjectPtr<AWS2PlayerPawn> Owner;
		/** Pawn credited for this orbit's damage; defaults to Owner. */
		TWeakObjectPtr<AWS2PlayerPawn> Shooter;
		FString Origin;
		float Radius = 0.f;
		float DamagePerHit = 0.f;
		bool bCrit = false;
		FString Element;
		float SlowTime = 0.f;
		float BurnDps = 0.f;
		float StunTime = 0.f;
		float ArmorPierce = 0.f;
		float Interval = 0.f;
		float LifestealPct = 0.f;
		double NextCheckAt = 0.0;
		/** Server time of the last applied check; sweep window start. */
		double LastCheckAt = 0.0;
		/** No state check runs after this; refreshed by every FireAt call. */
		double RefreshExpiresAt = 0.0;
	};
	struct FLaserOrbitProofStats LaserOrbitProof;
	TArray<FLaserOrbitState> LaserOrbitStates;
	bool bLaserOrbitFeedback = false;
	int32 LaserOrbitProofTraceBudget = 0;
	int32 LaserOrbitProofClipBudget = 0;
	static constexpr int32 LaserOrbitContactLimit = 4;
	int32 ApplyLaserOrbitCheck(FLaserOrbitState& State, const FVector2D& Center, double Now, float* DamageDealt);
	void RemoveLaserOrbitFx(AWS2PlayerPawn* OwnerPawn);
	void PruneLaserOrbitStates(double NowSecondsOverride = -1.0);

	UPROPERTY(Transient)
	TArray<FWS2WeaponFx> ActiveWeaponFx;
	TArray<FWS2WeaponFx> ActiveEnemyDefeats;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> EnemyDefeatFragments;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> EnemyDefeatLight;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> EnemyDefeatDust;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> EnemyDefeatMarks;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> EnemyDefeatMarkOutline;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> EnemyDefeatGroundShade;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> EnemyDefeatGroundLight;
	/** Per-frame transforms per enemy-defeat layer; flushed incrementally in RenderEnemyDefeats. */
	TMap<UInstancedStaticMeshComponent*, FWS2InstanceFrameBuffer> EnemyDefeatFrameLayers;
	TSet<uint32> TraceEnemyDefeatVisuals;
	int32 EnemyDefeatTraceCount = 0;
	uint8 CapturedEnemyDefeatProfiles = 0;
	TSet<int32> TracedWeaponEffects;
	TSet<int32> CapturedWeaponEffectKinds;
	uint64 WeaponImpactFrame = 0;
	int32 WeaponImpactsThisFrame = 0;

	UPROPERTY()
	UInstancedStaticMeshComponent* EnemyShotMesh = nullptr;

	UPROPERTY()
	UInstancedStaticMeshComponent* EnemyShotOutlineMesh = nullptr;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> SaucerLaserShell = nullptr;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> SaucerLaserCore = nullptr;

	UPROPERTY()
	UInstancedStaticMeshComponent* PickupMesh = nullptr;

	// Opt-in readability helper: a dark contact shadow under every regular
	// enemy. It separates the pale bodies when the arena holds hundreds of
	// them; without -ws2enemyshadow it costs nothing and changes nothing.
	UPROPERTY()
	UInstancedStaticMeshComponent* EnemyShadowMesh = nullptr;
	/** Per-frame shadow transforms; flushed in place into EnemyShadowMesh. */
	TArray<FTransform> EnemyShadowInstances;
	/** Instances written per direct-write mesh in this frame; the tail is trimmed afterwards. */
	TMap<UInstancedStaticMeshComponent*, int32> DirectFrameCursor;
	/** Per-frame transforms per hit-feedback layer; flushed incrementally after the enemy loop. */
	TMap<UInstancedStaticMeshComponent*, FWS2InstanceFrameBuffer> HitFeedbackFrameLayers;

	bool bSalvagePickup = false;
	int32 TracedPickupTier = INDEX_NONE;

	UPROPERTY()
	TArray<UInstancedStaticMeshComponent*> HitFeedbackMeshes;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> HitFeedbackOutlineMesh;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> HitFeedbackStyleMeshes;

	// Status overlays (poison, burn, slow, mark, stun, brittle): flat floor rings plus
	// bright rising particles, shared by every enemy to keep draw calls low.
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> EnemyStatusRingLayers;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> EnemyStatusSparkLayers;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> EnemyStatusGlyphLayers;
	/** Floor signs of the five special enemy roles, indexed by EWS2EnemyRoleMarker. */
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> EnemyRoleMarkerLayers;
	/** Bresche pressure ring: dark track, cool-white fill and the short gain-pulse sparks from WS2GroundMarkers. */
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> BrescheTrackLayer;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> BrescheFillLayer;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> BreschePulseLayer;
	/** 0 track, 1 shield fill, 2 pulse/break ring, 3 shield sparks; existing cube/sphere layers. */
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> BossShieldLayers;
	/** Elite aura: dark outer rim and rotating lavender-violet segments. */
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> EliteAuraOutlineLayer;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> EliteAuraLayer;
	TMap<uint64, WS2BossShieldVisual::FState> BossShieldVisualStates;
	TArray<FBossAbilityAnnouncement> PendingBossAbilityAnnouncements;
	bool bEnemyStatusMeshesReady = false;

	static constexpr int32 HitFeedbackKindCount = 3;
	static constexpr int32 MaxVisiblePerHitKind = 8;
	TArray<FBox2D, TInlineAllocator<HitFeedbackKindCount * MaxVisiblePerHitKind + 5>> HitFeedbackOccupied;
	TArray<FBox, TInlineAllocator<HitFeedbackKindCount * MaxVisiblePerHitKind>> HitFeedbackWorldBounds;
	int32 TracedImpactSpriteLayouts = 0;
	int32 HitFeedbackTotals[HitFeedbackKindCount] = {};
	int32 HitFeedbackVisible[HitFeedbackKindCount] = {};
	int32 HitFeedbackPeak[HitFeedbackKindCount] = {};
	bool bHitFeedbackLogged[HitFeedbackKindCount] = {};
	bool bHitFeedbackShotRequested[HitFeedbackKindCount] = {};
	bool bTraceHitFeedback = false;
	FString HitFeedbackShotStem;

	TMap<int32, int32> DefToMesh;
	TMap<int32, int32> BossToMesh;
	TSet<int32> PaintedBossMeshes;
	TMap<FString, int32> KeyToMesh;
	TMap<int32, float> DefScale;
	TSet<int32> FacingEnemyMeshes;
	FString EnemyVisualShotStem;
	int32 EnemyVisualProofTick = 0;
	TMap<int32, float> BossScale;
	TMap<int32, int32> BossInstanceIndex;
	mutable TMap<int32, TArray<FVector>> BossSilhouettePoints;

	TArray<int32> SpawnCounts;
	TArray<int32> KillCounts;
	TArray<FBossRuntime> BossRuntimes;

	// Kampfbericht: serverautoritative, pro Spieler getrennt erfasste Werte.
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, double> WaveWeaponDamageByPlayer;
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, TMap<FString, double>> WaveWeaponDamageByWeaponId;
	// Run-wide weapon damage, never reset at wave start (see GetRunBestWeapon).
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, TMap<FString, double>> RunWeaponDamageByWeaponId;
	// Run-wide ability and player-attributed unattributed damage, reset only per run.
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, double> RunAbilityDamageByPlayer;
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, double> RunUnattributedDamageByPlayer;
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, double> WaveAbilityDamageByPlayer;
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, double> WaveUnattributedDamageByPlayer;
	double WaveUnattributedDamageTotal = 0.0;
	TMap<TWeakObjectPtr<AWS2PlayerPawn>, int32> WaveKillsByPlayer;
	// Spieler, denen diese Welle zuverlaessig Waffenschaden zugeordnet wurde.
	TSet<TWeakObjectPtr<AWS2PlayerPawn>> WaveWeaponDamageKnownPlayers;
	TSet<TWeakObjectPtr<AWS2PlayerPawn>> WaveAbilityDamageKnownPlayers;
	TSet<TWeakObjectPtr<AWS2PlayerPawn>> WavePawnsSeen;
	void NoteWavePlayer(AWS2PlayerPawn* Pawn);
	void CreditWaveWeaponDamage(AWS2PlayerPawn* Pawn, double Amount, const FString& Origin,
		bool bAbilityOrigin);
	void CreditWaveUnattributedDamage(AWS2PlayerPawn* Pawn, double Amount);
	void CreditWaveKill(AWS2PlayerPawn* Pawn);

	/** Largest enemy radius ever spawned: every separation query widens to cover it. */
	float MaxEnemyRadius = 12.f;
	/** Hard overlap passes per tick; more passes only run while overlaps remain. */
	static constexpr int32 MaxOverlapPasses = 16;

	AWS2Arena* Arena = nullptr;
	TWeakObjectPtr<AWS2Arena> LocalRenderArena;
	AWS2PlayerPawn* Player = nullptr;
	// GC tracks this pointer and clears it when a destroyed game mode is freed.
	UPROPERTY(Transient)
	AWS2GameMode* GameMode = nullptr;
	TArray<AWS2PlayerPawn*> Players;
	TSharedPtr<FWS2EnemyNavigation> EnemyNavigation;
	float NextBossNavigationTraceAt = 0.f;
	float NetSnapshotTimer = 0.f;

	UPROPERTY(Replicated)
	bool bBrandmauer = false;

	UPROPERTY(Replicated)
	bool bBrandmauerSkins = false;

	UPROPERTY(ReplicatedUsing = OnRep_NetSnapshot)
	FWS2NetEnemySnapshot NetEnemies;

	/** Visual-only gait state per replicated life. It never feeds the simulation. */
	struct FEnemyGaitState
	{
		float Phase = 0.f;
		float Age = 0.f;
		float SmoothedSpeed = 0.f;
		FVector2D LastWorld = FVector2D::ZeroVector;
		double LastAt = 0.0;
		double FirstSeenAt = 0.0;
	};

	struct FClientEnemyTrack
	{
		WS2SnapshotMotion::FPose Displayed;
		UInstancedStaticMeshComponent* Mesh = nullptr;
		int32 InstanceIndex = INDEX_NONE;
	};

	struct FClientEnemyMesh
	{
		TArray<uint64> Lives;
		TArray<FTransform> Transforms;
		bool bTransformsDirty = false;
	};

	TMap<uint64, FClientEnemyTrack> ClientEnemyTracks;
	// Guest-side pressure memory: detects gains for the local pulse and retires with the life.
	TMap<uint64, uint8> ClientBreschePct;
	TMap<uint64, double> ClientBreschePulseUntil;
	TMap<UInstancedStaticMeshComponent*, FClientEnemyMesh> ClientEnemyMeshes;
	// Body/badge and ground layers flush independently: on guests the latter
	// only change with a server snapshot, whereas bodies blend every frame.
	TMap<UInstancedStaticMeshComponent*, TArray<FTransform>> EnemyInstanceLayers;
	TMap<UInstancedStaticMeshComponent*, TArray<FTransform>> GroundInstanceLayers;
	TMap<uint64, FEnemyGaitState> EnemyGaits;
	// Authority-side context for RenderEnemy, which the client path replaces
	// with the replicated life and the interpolated pose itself.
	uint64 PendingGaitLife = 0;
	float PendingGaitSpeed = 0.f;
	TSet<uint64> ClientSnapshotLives;
	TArray<WS2SnapshotMotion::FPose> EnemyBlendOrigins;
	TMap<uint64, int32> TracedEnemyMotionLives;
	double PreviousEnemySampleAt = 0.0;
	double PreviousEnemyArrivalAt = 0.0;
	double EnemyBlendDuration = 0.0;
	double EnemyBlendAge = 0.0;
	bool bClientEnemySnapshotPending = false;
	bool bNetGroundObjectsDirty = false;

	UPROPERTY(ReplicatedUsing = OnRep_NetProjectiles)
	FWS2NetProjectileSnapshot NetProjectiles;

	TMap<uint32, WS2SnapshotMotion::FPose> DisplayedProjectilePoses;
	TArray<WS2SnapshotMotion::FPose> ProjectileBlendOrigins;
	TMap<int32, TArray<FTransform>> ProjectileInstanceLayers;
	double PreviousProjectileSampleAt = 0.0;
	double PreviousProjectileArrivalAt = 0.0;
	double ProjectileBlendDuration = 0.0;
	double ProjectileBlendAge = 0.0;

	UPROPERTY(Replicated)
	TArray<FWS2WeaponFx> NetWeaponFx;

	UPROPERTY(ReplicatedUsing = OnRep_NetGroundObjects)
	TArray<FWS2NetEnemyShot> NetShots;

	UPROPERTY(ReplicatedUsing = OnRep_NetGroundObjects)
	TArray<FWS2NetPickup> NetPickups;

	UPROPERTY(Replicated)
	int32 NetAliveCount = 0;

	UFUNCTION()
	void OnRep_NetSnapshot();

	UFUNCTION()
	void OnRep_NetProjectiles();

	UFUNCTION()
	void OnRep_NetGroundObjects();

	float ElapsedTime = 0.f;
	int32 AliveCount = 0;
	int32 PeakEnemies = 0;
	int32 MaterialPasses = 4;
	int32 ProjectileFires = 0;
	int32 ProjectileHits = 0;
	int32 ProjectileWallHits = 0;
	int32 ProjectileMisses = 0;
	TMap<uint64, TSet<int32>> WeaponProofTargets;
	uint64 WeaponProofNextShot = 1;
	uint64 WeaponProofActiveShot = 0;
	int32 ProjectileExpires = 0;
	int32 KillCount = 0;
	float WorstOverlap = 0.f;
	int32 OverlapPairs = 0;
	int32 SwarmPhase = 0;
	int32 SwarmSteerUpdates = 0;
	float PendingHitStop = 0.f;
	FWS2PendingCameraImpact PendingCameraImpact;
	bool bLoggedClientSnapshot = false;
	float LastHitSfxTime = -1.f;
	float LastCriticalHitSfxTime = -1.f;
	double LastCoverRicochetAt = -1.0;
	double LastCoverSplashAt = -1.0;
	float LastKillSfxTime = -1.f;
	float LastPickupSfxTime = -1.f;
	int32 NetVerifyDamageLogs = 0;
	uint8 CameraImpactProofCasesDone = 0;
	bool bNetVerifyHitSnapshotLogged = false;
	bool bNetVerifyVisualFacingLogged = false;
};
