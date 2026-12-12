#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WS2Henry.generated.h"

class UAnimSequence;
class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class USceneComponent;
class AWS2Arena;
class AWS2Crowd;
class AWS2GameMode;
class AWS2PlayerPawn;

class FWS2WaveCombatReportHenryTest;

/**
 * Jasmin's dog. The server owns target choice, movement, and the bite damage;
 * clients receive the replicated actor transform, target slot, and attack
 * serial. The primitive body remains as a fallback, while the reviewed Henry
 * rig (65 bones, five clips) is the normal presentation.
 */
UCLASS()
class WS2GAMEPLAY_API AWS2Henry : public AActor
{
	GENERATED_BODY()

public:
	AWS2Henry();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Dev proof hook used by the candidate screenshot pass. */
	void PlayProofClip(const FString& ClipName);
	bool HasSkeletalRig() const;

private:
	friend class FWS2WaveCombatReportHenryTest;

	void ServerTick(float DeltaSeconds);
	int32 PickTarget(const FVector2D& OwnerPosition) const;
	FVector2D FollowPosition(const FVector2D& OwnerPosition) const;
	void MoveDog(const FVector2D& Goal, float DeltaSeconds);
	void Bite(int32 TargetIndex, float Now);
	void Animate(float DeltaSeconds);
	void UpdateClipProof(float Now);
	void PlayClip(UAnimSequence* Clip, bool bLoop);
	void LoadSkeletalRig();
	void SetPrimitiveVisible(bool bVisible);
	void ApplyColors();

	UFUNCTION()
	void OnRep_AttackSerial();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> Rig;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Sweater;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> EarLeft;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> EarRight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Tail;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Nose;

	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> Legs;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> IdleClip;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> WalkClip;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> RunClip;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> GrowlClip;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> LungeClip;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> CurrentClip;

	UPROPERTY(Replicated)
	int32 TargetSlot = INDEX_NONE;

	UPROPERTY(ReplicatedUsing = OnRep_AttackSerial)
	uint32 AttackSerial = 0;

	UPROPERTY(Transient)
	TObjectPtr<AWS2PlayerPawn> OwnerPawn;

	UPROPERTY(Transient)
	TObjectPtr<AWS2GameMode> GameMode;

	UPROPERTY(Transient)
	TObjectPtr<AWS2Crowd> Crowd;

	UPROPERTY(Transient)
	TObjectPtr<AWS2Arena> Arena;

	FVector2D DogArena = FVector2D::ZeroVector;
	int32 CurrentTarget = INDEX_NONE;
	float NextAttackAt = 0.f;
	float NextRetargetAt = 0.f;
	float BiteUntil = 0.f;
	float ClientBiteUntil = 0.f;
	FVector BodyBase = FVector::ZeroVector;
	FVector HeadBase = FVector::ZeroVector;
	FRotator TailBase = FRotator::ZeroRotator;
	bool bSkeletalReady = false;
	float VisualSpeed = 0.f;
	FVector LastVisualLocation = FVector::ZeroVector;
	bool bVisualLocationReady = false;
	int32 ProofClipIndex = INDEX_NONE;
	float NextProofAt = 0.f;
};
