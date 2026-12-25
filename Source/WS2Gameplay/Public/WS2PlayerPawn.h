#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "WS2Data.h"
#include "WS2AutoAim.h"
#include "WS2RunState.h"
#include "WS2StageOneFeel.h"
#include "WS2FootstepCadence.h"
#include "WS2MovementInput.h"
#include "WS2WeaponVisualTypes.h"
#include "WS2PlayerPawn.generated.h"

class UCameraComponent;
class UAnimSequence;
class USphereComponent;
class USoundWave;
class USkeletalMeshComponent;
class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UWS2WeaponComponent;
class AWS2Arena;
class AWS2Crowd;
class AWS2GameMode;
struct FWS2SoloPawnCheckpoint;
namespace WS2WeaponVisual { struct FAttackPose; }

enum class EWS2IncomingDamage : uint8
{
	Unspecified,
	Contact,
	EnemyMelee,
	Projectile,
	BossCharge,
	Poison,
	Count
};

enum class EWS2WeaponPurchaseBlock : uint8
{
	None,
	AlreadyEquipped,
	SlotsFull,
	InvalidOffer
};

struct FWS2PlayerDamageCue
{
	FVector2D TowardSource = FVector2D::ZeroVector;
	double ReceivedAt = 0.0;
	float Severity = 0.f;
	uint16 Sequence = 0;
	EWS2IncomingDamage Kind = EWS2IncomingDamage::Unspecified;
};

/** Auto-aiming top-down survivor: movement is kinematic, fire control is in the weapon component. */
UCLASS()
class WS2GAMEPLAY_API AWS2PlayerPawn : public APawn
{
	GENERATED_BODY()

public:
	AWS2PlayerPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PostNetReceiveLocationAndRotation() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void MoveForward(float Value);
	void MoveRight(float Value);
	/** Replaces the screen-space move input for one frame (touch D-pad). */
	void SetTouchMovement(const FVector2D& ScreenAxis);

	void ApplyContactDamage(float Amount, EWS2IncomingDamage Kind = EWS2IncomingDamage::Unspecified,
		const FVector2D& TowardSource = FVector2D::ZeroVector, const FString& SourceName = FString(),
		const FString& AttackName = FString());
	/** Source multiplier applied before armor; shared with the evade proof. */
	static float IncomingDamageMultiplier(EWS2IncomingDamage Kind);
	const FWS2PlayerDamageCue& GetDamageCue() const { return DamageCue; }
	double GetTotalDamageTaken() const;
	/** Per-source erlittener HP-Verlust (Index = EWS2IncomingDamage), serverautoritaetbezogen. */
	double GetDamageTakenByKind(EWS2IncomingDamage Kind) const;
	/** Kumulativ bleibt der Proof-Zaehler; nur der Wellen-Zaehler wird je Welle zurueckgesetzt. */
	void ResetDamageTaken();
	double GetWaveDamageTakenTotal() const;
	double GetWaveDamageTakenByKind(EWS2IncomingDamage Kind) const;
	void ResetWaveDamageTaken();
	bool IsLanReconnectParked() const { return bLanReconnectParked; }
	void Heal(float Amount);
	void ReviveAt(const FVector& Location);
	/** Updates the attack pose and broadcasts the sound chosen by the authoritative weapon. */
	void PlayWeaponAttack(const FString& Id, const FVector2D& Direction, EWS2WeaponStyle Style, int32 Slot = INDEX_NONE);
	/** Shows a weapon without an attack pose; used by the eye-beam giftblick. */
	void PresentWeaponId(const FString& Id, int32 Slot = INDEX_NONE);
	bool HasWaterAbilityPressure() const;
	void PrepareDartThrow(const FVector2D& Direction, float Delay, int32 Slot = INDEX_NONE);
	void CancelDartThrow();
	void RefreshDartMagazineView();
	int32 GetDartRoundsRemaining() const { return DartRoundsRemaining; }
	float GetDartReloadSecondsLeft() const;
	/** True when the last reload proof captured the held weapon visible. */
	bool WasReloadPoseCaptured() const { return bReloadPoseCaptured; }
	void SetReloadPoseCaptured(bool bCaptured) { bReloadPoseCaptured = bCaptured; }
	FVector GetWeaponEmitterWorld(const FString& Id, const FVector2D& Direction, EWS2WeaponStyle Style, int32 Slot = INDEX_NONE);
	int32 GetWeaponSlot(const UWS2WeaponComponent* Candidate) const;
	int32 ResolveWeaponSlot(const FString& Id, int32 PreferredSlot = INDEX_NONE) const;
	TOptional<FVector> GetRenderedWeaponEmitter(const FString& Id, EWS2WeaponStyle Style, int32 Slot = INDEX_NONE) const;
	/** The mesh component that currently draws this weapon slot, or null. */
	const UStaticMeshComponent* GetRenderedWeaponComponent(const FString& Id, int32 Slot = INDEX_NONE) const;
	FVector GetEyeBeamOrigin(const FVector2D& Direction) const;
	FString GetPresentedWeaponId() const;
	bool GetActiveBladeEdge(FVector& Grip, FVector& Tip, float& Opacity, bool& bSaw) const;
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlaySfx(uint8 Sfx, FVector Location);
	void ApplyHeroStats(const FString& HeroId, bool bResetHealth = true);
	/** Authority-only, before the match starts; replaces the starter loadout and visuals. */
	void ApplyLobbyHero(const FString& NewHeroId);
	bool HasFreeWeaponSlot() const;
	EWS2WeaponPurchaseBlock GetWeaponPurchaseBlock(const FString& WeaponId, int32 Tier) const;
	int32 GetOwnedWeaponTier(const FString& WeaponId) const;
	int32 GetWeaponSynergyCount() const { return WeaponSynergyCount; }
	const FString& GetWeaponSynergyHint() const { return WeaponSynergyHint; }
	FWS2ShopWeaponSlot DescribeShopWeaponSlot(int32 Slot) const;
	/** Named fusion recipe active in one inventory slot, empty when unfused/experimental. */
	FString GetFusionRecipeIdForSlot(int32 Slot) const;
	/** Recipe list with progress for the local shop panel. */
	TArray<FWS2FusionRecipeView> DescribeFusionRecipes() const;
	bool RecycleSecondaryWeapon(int32 Slot);
	/** Authority-only transaction; source slot 0 is reserved as the starter. */
	bool FuseWeaponSlots(int32 Target, int32 Source);
	/** New weapons need an empty slot. An owned weapon requires a strictly higher tier. */
	bool CanBuyWeapon(const FString& WeaponId, int32 Tier) const
	{
		return GetWeaponPurchaseBlock(WeaponId, Tier) == EWS2WeaponPurchaseBlock::None;
	}
	/** Adds to an empty slot or upgrades a matching weapon in place. */
	UWS2WeaponComponent* AddOrUpgradeWeapon(const FString& WeaponId, int32 Tier);
	UWS2WeaponComponent* GetWeapon() const { return Weapon; }
	const FWS2WeaponFireView& GetWeaponFireView() const { return WeaponFireView; }
	/** Direct player fire input; the server remains the firing authority. */
	void FireInput();
	UFUNCTION(Server, Reliable)
	void ServerFireOnce();
	void RequestHeroAbility();
	FWS2AbilityHudState GetHeroAbilityHud() const;
	const FWS2AbilityCue& GetHeroAbilityCue() const { return HeroAbilityCue; }
	bool IsProtectedFromPoison() const;
	void RunHeroAbilityProof(AWS2GameMode& GameMode);
	void RequestEvade();
	void CancelEvadeInput() { EvadeInput.Reset(); }
	float GetEvadeCooldownLeft() const;
	bool IsEvading() const;
	/** Remaining seconds of the perfect-dodge fire-rate surge, zero when inactive. */
	float GetAdrenalineSecondsLeft() const;
	bool HasAdrenaline() const;
	/** Flow meter: fast kills build three stages; stage 3 arms a free hero ability. */
	void RegisterFlowKill(bool bElite, bool bBoss);
	int32 GetFlowStage() const { return FlowStage; }
	float GetFlowProgress() const { return FlowProgress; }
	int32 GetFlowChainKills() const { return FlowChainKills; }
	bool IsFlowZugabeReady() const { return FlowStage >= WS2StageOne::MaxFlowStage; }
	bool ConsumeFlowZugabe();
	/** Verification-only: arms the Adrenalin buff so the build bar can be captured with a running timer. */
	void GrantHudProofBuff();
	/** Build bar snapshot: hero class synergy and running buffs with remaining seconds. */
	FWS2BuildBarHud GetBuildBarHud() const;
	const FString& GetDeathSourceName() const { return DeathSourceName; }
	const FString& GetDeathAttackName() const { return DeathAttackName; }
	float GetDeathDamage() const { return DeathDamage; }
	uint8 GetDeathDamageKind() const { return DeathDamageKind; }
	const FWS2AbilityCue& GetEvadeCue() const { return EvadeCue; }
	static constexpr float EvadeCooldown = 1.60f;

	FVector2D GetPos2D() const;
	/** Player position in arena space (top-left origin), used by the simulation. */
	FVector2D GetArenaPos() const;
	void SetLanReconnectParked(bool bPark);
	/** Campaign-proof harness only: auto-aim prefers a living boss in weapon reach. */
	void SetProofBossFocus(bool bEnabled, bool bClearCloseAdds, float AddThreatRange = 0.f)
	{
		bProofBossFocus = bEnabled;
		bProofClearCloseAdds = bClearCloseAdds;
		ProofAddThreatRange = AddThreatRange;
	}
	bool IsProofBossFocus() const { return bProofBossFocus; }
	bool IsProofClearCloseAdds() const { return bProofClearCloseAdds; }
	float GetProofAddThreatRange() const { return ProofAddThreatRange; }
	FVector2D GetAimDir() const { return AimDir; }
	/** Gameplay-facing direction of the rendered hero; used by the frontal proof lens. */
	FVector2D GetBodyFacingDirection() const { return BodyFacingDirection(); }
	/** Instantaneous movement direction of the last step; used for manual throws so they do not lag behind the smoothed aim. */
	FVector2D GetLastMoveDirection() const { return LastMoveDirection; }
	/** Whether the authoritative movement step actually displaced the pawn. */
	bool MovedDuringLastStep() const;
	float GetRadius() const { return Radius; }
	float GetAttackSpeedPct() const;
	float GetDamagePct() const { return DamagePct; }
	float GetRangedPct() const { return RangedPct; }
	float GetCritPct() const;
	float GetCritDmgPct() const { return CritDmgPct; }
	float GetMeleePct() const { return MeleePct; }
	float GetElementPct() const { return ElementPct; }
	float GetKnockbackPct() const { return KnockbackPct; }
	float GetLifestealPct() const { return LifestealPct; }
	float GetRangeMultiplier() const { return 1.f + RangePct / 100.f; }
	float GetExplosionSizeMultiplier() const { return FMath::Max(0.f, 1.f + ExplosionSizePct / 100.f); }
	float GetPierceBonus() const { return PierceBonus; }
	float GetPickupRadius() const { return PickupRadius; }
	FString GetHeroName() const;
	FString GetWeaponDisplayName() const;
	/** Name, tier and cooldown of the first occupied secondary slot. */
	FWS2SecondaryWeaponHud GetSecondaryWeaponHud() const;
	/** Tier of the primary weapon slot, INDEX_NONE when empty. */
	int32 GetPrimaryWeaponTier() const;
	/** Matching fusion recipe name of the primary weapon slot, empty if none. */
	FString GetPrimaryFusionName() const;
	/** What the primary fusion adds over its unfused base row, empty if unfused. */
	FString GetPrimaryFusionGains() const;

	/**
	 * Applies one item's stat block; the shop calls this for every purchased item.
	 * Returns how many stats actually changed, so a fully capped item is not sold.
	 */
	int32 ApplyItemStats(const TMap<FString, float>& Stats);
	bool ApplyStat(const FString& Id, float Amount);
	float GetStatValue(const FString& Id) const;
	/** How many level-up cards this pawn already took for one stat. */
	int32 GetStatPickCount(const FString& Id) const;
	/** Notes one level-up card so the next one of the same stat is worth less. */
	void NoteStatPick(const FString& Id);
	void CaptureSoloCheckpoint(FWS2SoloPawnCheckpoint& Out) const;
	void RestoreSoloCheckpoint(const FWS2SoloPawnCheckpoint& Saved, AWS2Arena& Arena);
	static bool HasValidSoloCheckpointStats(const FWS2SoloPawnCheckpoint& Saved);
	void BeginRegenProof();
	UStaticMeshComponent* GetBody() const { return Body; }

	UPROPERTY(Replicated)
	FString HeroId = TEXT("leonidas");

	/** Set before FinishSpawning so BeginPlay configures the selected hero. */
	FString SelectedHeroId = TEXT("leonidas");

	UPROPERTY(Replicated)
	float Hp = 100.f;

	UPROPERTY(Replicated)
	float MaxHp = 100.f;

	float HpRegen = 0.f;
	float AttackSpeedPct = 0.f;
	float DamagePct = 0.f;
	float RangedPct = 0.f;
	float CritPct = 0.f;
	float RangePct = 0.f;
	float Armor = 0.f;

	UPROPERTY(Replicated)
	float SpeedPct = 0.f;

	float CritDmgPct = 0.f;
	float MeleePct = 0.f;
	float ElementPct = 0.f;
	float KnockbackPct = 0.f;
	float LifestealPct = 0.f;
	float DodgePct = 0.f;
	float Luck = 0.f;
	float Harvest = 0.f;
	float XpGainPct = 0.f;
	float ExplosionSizePct = 0.f;
	float PierceBonus = 0.f;
	float BounceBonus = 0.f;
	float Engineering = 0.f;
	UPROPERTY(Replicated)
	float AbilityRankBonus = 0.f;
	UPROPERTY(Replicated)
	float AbilityCooldownPoints = 0.f;
	float PickupRadius = 260.f;

	UPROPERTY(Replicated)
	bool bDown = false;

	UPROPERTY(Replicated)
	int32 FlowStage = 0;

	UPROPERTY(Replicated)
	float FlowProgress = 0.f;

	UPROPERTY(Replicated)
	int32 FlowChainKills = 0;

	UPROPERTY(Replicated)
	FString DeathSourceName;

	UPROPERTY(Replicated)
	FString DeathAttackName;

	UPROPERTY(Replicated)
	float DeathDamage = 0.f;

	UPROPERTY(Replicated)
	uint8 DeathDamageKind = 0;

	bool bInvulnerable = false;
	float RemoteInputTimeout = 0.f;
	bool bLanReconnectParked = false;
	bool bReconnectRestoreTick = false;
	bool bReconnectRestoreCollision = false;
	bool bReconnectRestoreHidden = false;
	bool bReconnectRestoreRigTick = false;
	TArray<bool> ReconnectRestoreWeaponTicks;
	float ReconnectParkedAt = 0.f;
	FVector NetVerifyStartLocation = FVector::ZeroVector;
	bool bNetVerifyMoveLogged = false;
	bool bNetVerifyInputLogged = false;

private:
	friend class FWS2HeroRunAttackContinuityTest;
	friend class FWS2StageThreeAnimationTest;
	friend class UWS2StageThreeAudioSubsystem;
	friend class FWS2RingWeaponMuzzleTest;
	friend class FWS2BodyFacingTest;
	friend class FWS2MovementStepTest;
	friend class FWS2PlayerEnemyPassThroughTest;
	friend class FWS2BossArenaStatesTest;
	friend class FWS2MuzzleMovementTest;
	friend class FWS2FusionPresentationTest;
	friend class FWS2HeroWeaponsTest;
	friend class FWS2FusionGameplayTest;
	friend class FWS2UpgradeFeelGameplayTest;
	friend class FWS2ShopClarityGameplayTest;
	friend struct FWS2CoopSignalsTestAccess;
	friend struct FWS2ArenaAtmosphereTestAccess;
	friend struct FWS2RunProgressTestAccess;
	friend struct FWS2FirstStepsTestAccess;
	friend struct FWS2FlowFeelTestAccess;
	friend class FWS2BrandmauerWeaponsTest;
	friend class FWS2BrandmauerClientPresentationTest;
	friend struct FWS2WeaponMuzzleProof;
	friend class UWS2WeaponComponent;
	void RefreshWeaponLoadout();
	int32 WeaponSynergyCount = 0;
	TMap<FString, float> AppliedWeaponSynergy;
	TMap<FString, int32> StatPickCounts;
	FString WeaponSynergyHint;
	void ReportIncomingDamage(EWS2IncomingDamage Kind, const FVector2D& TowardSource, float Before,
		const FString& SourceName, const FString& AttackName);
	void ResetFlowState();
	void TickFlowState();
	void UpdateFlowLight(float DeltaSeconds);
	void ResetDeathCause();
	double FlowLastKillAt = -1000.0;
	FString LastHitSourceName;
	FString LastHitAttackName;
	uint8 LastHitKind = 0;
	float LastHitDamage = 0.f;
	float FlowLightPulse = 0.f;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> FlowLight = nullptr;

	/** Ground aura that mirrors the Flow stage; built lazily on first use. */
	void EnsureFlowAuraMeshes();
	void UpdateFlowAura(float DeltaSeconds);
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> FlowAuraOutline = nullptr;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> FlowAuraAccent = nullptr;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> FlowAuraPaint = nullptr;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> FlowAuraOutlinePaint = nullptr;
	int32 FlowAuraStage = 0;

	UFUNCTION(Client, Unreliable)
	void ClientShowDamageCue(uint8 Kind, FVector2D TowardSource, float Severity, uint16 Sequence);

	FWS2PlayerDamageCue DamageCue;
	uint16 DamageCueSequence = 0;
	double NextDamageCueAt[static_cast<int32>(EWS2IncomingDamage::Count)]{};
	double DamageTaken[static_cast<int32>(EWS2IncomingDamage::Count)]{};
	double WaveDamageTaken[static_cast<int32>(EWS2IncomingDamage::Count)]{};

	void FindTarget();
	void SetHeroClip(const FString& Clip, int32 PinnedFrame = INDEX_NONE);
	int32 HeroLocomotionFrame(bool bMoving) const;
	FTransform MakeHeroVisualPose(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion, bool bCosmetic = true) const;
	void UpdateBodyPresentation(float DeltaSeconds, bool bEvading, bool bGameplaySuspended);
	void RememberBodyMovement(const FVector2D& WorldDisplacement);
	FVector2D BodyFacingDirection() const;
	void UpdateVisualMotion(float DeltaSeconds, bool bMoving, bool bEvading, const FVector2D& Facing, float MeasuredSpeed);
	void BuildVisual();
	void BuildHeroRig();
	void UpdateHeroRig(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion,
		bool bMoving, bool bEvading, bool bAttack, float AttackPhase, float DeltaSeconds);
	/** Current 0..1 hit flinch envelope used by the rig fallback and the carried weapons. */
	float CurrentHitReactPulse() const;
	TOptional<FVector> HeroRigGrip(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion, bool bCosmetic) const;
	TOptional<FVector> HeroAimGrip(const FVector2D& Facing, const WS2WeaponVisual::FAttackPose& Motion) const;
	void UpdateWeaponPresentation();
	void UpdateBladeForeground();
	void UpdateCarriedWeaponPresentation(int32 HeldSlot);
	FVector2D ResolveWeaponFacing(const FString& Id, float Phase);
	void ApplyMovementStep(float DeltaSeconds, const FVector2D& Direction);
	void UpdateFootsteps(const FVector2D& PreviousPosition, bool bMoving, float DeltaSeconds);
	void ConsumeEvadeInput(const FVector2D& Direction);
	void BeginEvade(const FVector2D& Direction);
	void AdvanceEvade(float DeltaSeconds, const AWS2Arena& Arena);
	void FinishEvade(const TCHAR* Reason);
	/** Absorbs an avoidable hit during the dodge and arms the perfect-dodge surge once. */
	bool TryPerfectEvade(EWS2IncomingDamage Kind);
	void StepEvadeProof(float DeltaSeconds);

	UFUNCTION(Server, Reliable)
	void ServerRequestEvade(FVector2D Direction);

	UFUNCTION()
	void OnRep_EvadeCue();

	void ResetHeroAbility();
	void TickHeroAbility(AWS2GameMode& GameMode);
	int32 ApplyWaterAbilityPressure(AWS2Crowd& Crowd, const AWS2Arena& Arena);
	bool TryHeroAbility(AWS2GameMode& GameMode, bool bPassive);
	bool TryEmergencyPower();
	float HeroAbilityNow() const;
	float HeroAbilityBaseCooldown(const WS2::FHeroAbilityDef& Ability) const;
	void SetHeroAbilityCue(EWS2AbilityCueShape Shape, const FVector2D& Origin,
		const FVector2D& Target, float Size, FColor Tint, float Length, const AWS2Arena& Arena);
	FVector2D MoveForAbility(const FVector2D& From, const FVector2D& Heading, float Distance, AWS2Arena& Arena);

	UFUNCTION(Server, Reliable)
	void ServerUseHeroAbility();

	UFUNCTION(Server, Unreliable)
	void ServerSetInput(float Forward, float Right);

	UPROPERTY()
	USphereComponent* Collision = nullptr;

	UPROPERTY()
	TObjectPtr<USceneComponent> VisualAnchor;

	FVector LanVisualOrigin = FVector::ZeroVector;
	float LanVisualBlendAge = 0.f;
	bool bLanVisualBlendActive = false;

	UPROPERTY()
	UStaticMeshComponent* Body = nullptr;

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> HeroRig = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> HeroRigTimeline = nullptr;

	/** The delivered humanoid rigs ship as separate Idle/Walk/Run takes. */
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> HeroIdleClip = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> HeroWalkClip = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> HeroRunClip = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> HeroCurrentClip = nullptr;

	bool bHeroSeparateClips = false;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> HeldWeapon;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BladeForeground;
	TWeakObjectPtr<APlayerController> BladeForegroundView;
	float BladeEdgeOpacity = 0.f;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> CarriedWeapons;

	UPROPERTY(Replicated)
	TArray<FName> CarriedWeaponIds;

	// Authoritative latest fired direction for each slot, including late joiners.
	UPROPERTY(Replicated)
	TArray<FWS2WeaponSlotFacing> CarriedWeaponFacings;

	/** Replicated fusion recipe id per carried slot (NAME_None if unfused). */
	UPROPERTY(Replicated)
	TArray<FName> CarriedFusionRecipeIds;


	UPROPERTY(Replicated)
	FWS2WeaponFireView WeaponFireView;

	UPROPERTY(Replicated)
	int32 DartRoundsRemaining = INDEX_NONE;

	UPROPERTY(Replicated)
	float DartReloadReadyAt = 0.f;

	/** Verification-only: set when the reload-pose screenshot saw the held mesh. */
	bool bReloadPoseCaptured = false;

	FName LoadedWeaponLook = NAME_None;
	TArray<FName> LoadedCarriedWeaponIds;
	TArray<FName> LoadedCarriedFusionRecipeIds;
	FName WeaponCarryBone;
	TSet<FName> TracedWeaponEmitters;

	UPROPERTY()
	TArray<UWS2WeaponComponent*> Weapons;

	UPROPERTY()
	UWS2WeaponComponent* Weapon = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundWave>> FootstepSounds;

	FWS2FootstepCadence FootstepCadence;
	int32 NextFootstepSound = 0;
	bool bFootstepSoundsLoaded = false;

	FVector2D InputVector = FVector2D::ZeroVector;
	FWS2MoveCadence MoveCadence;
	TWeakObjectPtr<AWS2Arena> MovementArena;
	FVector2D RemoteInput = FVector2D::ZeroVector;
	FVector RemoteMoveOrigin = FVector::ZeroVector;
	bool bRemoteInputLogged = false;
	bool bRemoteMoveOriginSet = false;
	bool bRemoteMoveLogged = false;
	bool bRemoteFireLogged = false;
	bool bRemoteAbilityLogged = false;
	FVector2D LastAbilityMove = FVector2D::ZeroVector;
	/** Direction of the last real movement step; the aim follows it when no enemy is in reach. */
	FVector2D LastMoveDirection = FVector2D::ZeroVector;
	bool bMovedDuringLastStep = false;
	/** Time of the last auto-aim update, used for the limited turn rate. */
	double LastAimAt = -1.0;
	FVector2D LastEvadeHeading = FVector2D(1.f, 0.f);
	FVector2D EvadeHeading = FVector2D::ZeroVector;
	double EvadeGoalDistance = 0.0;
	double EvadeTravelled = 0.0;
	float EvadeElapsed = 0.f;
	FWS2EvadeInput EvadeInput;
	UPROPERTY(Replicated)
	float EvadeReadyAt = 0.f;
	UPROPERTY(Replicated)
	float EvadeMotionEndAt = 0.f;
	UPROPERTY(ReplicatedUsing = OnRep_EvadeCue)
	FWS2AbilityCue EvadeCue;

	/** Server-only start of the current dash, used by the i-frame check. */
	float EvadeStartedAt = 0.f;

	/** Server end of the fire-rate surge granted by a perfect dodge. */
	UPROPERTY(Replicated)
	float AdrenalineUntil = 0.f;

	bool bEvadeRewarded = false;

	UPROPERTY(Replicated)
	FVector2D AimDir = FVector2D(1.f, 0.f);

	FVector2D AimTarget = FVector2D::ZeroVector;
	FWS2AutoAimState AimAutoAim;
	bool bProofBossFocus = false;
	bool bProofClearCloseAdds = false;
	float ProofAddThreatRange = 0.f;
	float Radius = 34.f;
	float FireAnimTime = 0.f;
	float RegenProofElapsed = -1.f;
	float RegenProofAmount = 0.f;

	UPROPERTY(Replicated)
	FWS2AbilityCue HeroAbilityCue;
	UPROPERTY(Replicated)
	float HeroAbilityReadyAt = 0.f;
	UPROPERTY(Replicated)
	float HeroAbilityCooldownLength = 0.f;
	UPROPERTY(Replicated)
	int32 HeroAbilityLastEmergencyWave = INDEX_NONE;
	UPROPERTY(Replicated)
	float AbilityMoveBonus = 0.f;
	UPROPERTY(Replicated)
	float AbilityMoveUntil = 0.f;

	float AbilityAttackBonus = 0.f;
	float AbilityAttackUntil = 0.f;
	float AbilityCritBonus = 0.f;
	float AbilityCritUntil = 0.f;
	float AbilityArmorBonus = 0.f;
	float AbilityArmorUntil = 0.f;
	float AbilityProtectionUntil = 0.f;
	double ReviveProtectionUntil = 0.0;
	float AbilityPoisonUntil = 0.f;

	enum class EAbilityEmitter : uint8 { None, Turret, DelayedBlast, Pull, Bullseye, Water };
	EAbilityEmitter AbilityEmitter = EAbilityEmitter::None;
	int32 WaterAbilityTicksLeft = 0;
	FVector2D AbilityEmitterOrigin = FVector2D::ZeroVector;
	float AbilityEmitterNext = 0.f;
	float AbilityEmitterEnd = 0.f;
	float AbilityEmitterPower = 0.f;
	float AbilityEmitterRadius = 0.f;
	int32 BullseyeTargetSlot = INDEX_NONE;
	uint64 BullseyeTargetLife = 0;
	int32 HeroAbilitySequence = 0;
	int32 HeroAbilityLastEffect = 0;

	UPROPERTY()
	UMaterialInstanceDynamic* BodyMid = nullptr;

	const WS2::FVatInfo* HeroVat = nullptr;
	FVector BodyCarryLocation = FVector::ZeroVector;
	FVector HeroRigBaseLocation = FVector::ZeroVector;
	/** Local forward yaw of the loaded skeletal mesh (most Meshy rigs face +Y). */
	float HeroRigForwardYaw = 0.f;
	FDelegateHandle FinalizedGripHandle;
	int32 FinalizedGripTraceCount = 0;
	float HeroLocomotionClock = 0.f;
	float HeroRigBlendTime = 0.f;
	float HeroRunWeight = 0.f;
	float HeroAttackWeight = 0.f;
	float HeroEvadeWeight = 0.f;
	// Smooth crossfade weights for the separate Idle/Walk/Run humanoid takes.
	float HeroIdleWeight = 1.f;
	float HeroWalkWeight = 0.f;
	float HeroRunClipWeight = 0.f;
	// Short visual flinch triggered by incoming damage.
	float HitReactAge = -1.f;
	float HitReactStrength = 0.f;
	float HitReactCooldown = 0.f;
	float LastPresentedHp = -1.f;
	// Raise animation after a presented weapon changes.
	float WeaponSwapStartTime = -1000.f;
	FString LastPresentedWeaponForAnimation;
	int32 LastPresentedSlotForAnimation = INDEX_NONE;
	float HeroAttackTime = 50.f / 24.f;
	float HeroEvadeTime = 75.f / 24.f;
	bool bHeroHandPose = false;
	float VisualMotionTime = 0.f;
	float VisualGaitPhase = 0.f;
	float VisualSpeed = 0.f;
	float VisualTurnRate = 0.f;
	float VisualLeanRoll = 0.f;
	float VisualLeanPitch = 0.f;
	float VisualBob = 0.f;
	float VisualSway = 0.f;
	FTransform StableHeroRigTransform = FTransform::Identity;
	bool bStableHeroRigValid = false;
	// Retain the former aim-oriented origin for authority-side weapon physics.
	FTransform StableWeaponAimRigTransform = FTransform::Identity;
	bool bStableWeaponAimRigValid = false;
	float VisualFacingYaw = 0.f;
	// Cosmetic weapon-facing follow for barrels, ring slots and the firing arm.
	// Emitters keep using the exact aim; this only smooths what the player sees.
	float VisualWeaponFacingYaw = 0.f;
	FVector2D VisualWeaponFacing = FVector2D(1.f, 0.f);
	float LastWeaponPresentationAt = -1.f;
	FName LastFacingWeaponId;
	int32 LastFacingWeaponSlot = INDEX_NONE;
	bool bVisualWeaponFacingReady = false;
	// Body facing follows movement only; weapon aim remains independent.
	float BodyFacingYaw = 0.f;
	FVector2D LocalBodyMoveDirection = FVector2D(1.f, 0.f);
	UPROPERTY(Replicated)
	FVector2D ReplicatedBodyMoveDirection = FVector2D(1.f, 0.f);
	float StopSettleAge = -1.f;
	float EvadeRecoveryAge = -1.f;
	float IdlePhaseOffset = 0.f;
	bool bVisualWasMoving = false;
	bool bVisualWasEvading = false;
	bool bVisualMotionReady = false;
	bool bHeroGaitWasMoving = false;
	FString HeroClip;
	int32 HeroPinnedFrame = INDEX_NONE;
	FVector LastBodyPoseLocation = FVector::ZeroVector;
	float MovingPoseLeft = 0.f;
	float InterruptedFireAt = -1.f;
	FName BodyPoseWeaponId;
	EWS2WeaponStyle BodyPoseStyle = EWS2WeaponStyle::Brass;
	float BodyAttackDuration = 0.f;
	bool bBodySwing = false;
	int32 WeaponFacingSequence = INDEX_NONE;
	int8 BladePresentationSide = 0;
	int32 BodyPoseTraceSequence = INDEX_NONE;
	int32 BodyPoseTraceStage = INDEX_NONE;
	int32 BodyPoseTraceCount = 0;
};
