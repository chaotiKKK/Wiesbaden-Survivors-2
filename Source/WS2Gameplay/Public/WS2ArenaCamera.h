#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WS2CameraImpactTypes.h"
#include "WS2ArenaCamera.generated.h"

class UCameraComponent;
class AWS2Arena;
class AWS2PlayerPawn;

/**
 * Perspective camera with a stable vertical scale across window shapes.
 * Keeps the local player in the exact screen center and follows every move.
 */
UCLASS()
class WS2GAMEPLAY_API AWS2ArenaCamera : public AActor
{
	GENERATED_BODY()

public:
	AWS2ArenaCamera();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void SetTargetPlayer(AWS2PlayerPawn* InPlayer);
	void SetArenaExtent(const FVector2D& InExtent);
	void PlayShopSlapShake();
	/** Kicks the frame for one local player hit; severity comes from the damage cue. */
	void PlayPlayerHurtShake(float Severity);
	void ApplyCombatImpact(const FWS2CameraImpact& Impact, const APawn* LocalPawn);
	void SetBossTarget(bool bActive, const FVector2D& WorldPosition, float HpPct, bool bNamedBoss);
	void HoldBossDefeatFrame(const FVector2D& WorldPosition, double Seconds);
	/** Input X is screen right and input Y is screen up. */
	static FVector2D ScreenToWorldMovement(const FVector2D& ScreenInput);
	static FVector2D WorldToScreenMovement(const FVector2D& WorldInput);
	bool IsBossFrame() const { return bBossFrame; }
	float GetCurrentHeight() const { return CurrentHeight; }
	float GetBossBlend() const { return BossBlend; }
	int32 GetShakeCount() const { return ShakeCount; }
	int32 GetPunchCount() const { return PunchCount; }
	int32 GetBossFrames() const { return BossFrames; }
	int32 GetDollyBands() const { return DollyBands; }
	/** Third-person follow view along the screen-up axis. */
	void ToggleThirdPerson();
	void SetThirdPerson(bool bEnabled) { bThirdPerson = bEnabled; }
	bool IsThirdPerson() const { return bThirdPerson; }
	float GetThirdBlend() const { return ThirdBlend; }
	/** Arena whose walls and houses keep the third-person lens out of geometry. */
	void SetArena(AWS2Arena* InArena);
	AWS2Arena* GetArena() const { return Arena.Get(); }

private:
	FVector ConstrainThirdPerson(const FVector& PlayerWorld, const FVector& DesiredView) const;
	float ComputeHeight(int32 AliveEnemies) const;
	void RefreshViewportAspect();
	const TCHAR* DensityBand(int32 AliveEnemies) const;

	UPROPERTY()
	USceneComponent* Root = nullptr;

	UPROPERTY()
	UCameraComponent* Camera = nullptr;

	TWeakObjectPtr<AWS2PlayerPawn> Player;

	TWeakObjectPtr<AWS2Arena> Arena;

	FVector2D Extent = FVector2D(1900.f, 1500.f);
	float CurrentHeight = 3200.f;
	float ViewAspect = 16.f / 9.f;
	float BossBlend = 0.f;
	float BossNamedBlend = 0.f;
	float ThirdBlend = 0.f;
	bool bThirdPerson = false;
	bool bFrameInitialized = false;
	FWS2CameraImpact ActiveImpact;
	double ImpactStartedAt = 0.0;
	double ShopSlapStartedAt = -1.0;
	double PlayerHurtStartedAt = -1.0;
	float PlayerHurtSeverity = 0.f;
	float ImpactDistanceScale = 0.f;
	int32 LastImpactSequence = 0;
	bool bImpactFrameTraced = false;
	bool bBossFrame = false;
	bool bNamedBossFrame = false;
	FVector2D BossPos = FVector2D::ZeroVector;
	FVector2D BossDefeatPosition = FVector2D::ZeroVector;
	double BossDefeatFrameUntil = 0.0;
	FString LastBand = TEXT("");
	int32 ShakeCount = 0;
	int32 PunchCount = 0;
	int32 BossFrames = 0;
	int32 DollyBands = 0;
};
