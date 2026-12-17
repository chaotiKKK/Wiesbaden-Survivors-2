#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SCompoundWidget.h"
#include "WS2WeaponVisualTypes.h"

class AActor;
class USceneCaptureComponent2D;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UAnimSequence;
class UWorld;

// The menu owns the only reference to this widget and its local display stage.
class SWS2HeroPreview final : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWS2HeroPreview) : _TouchLayout(false) {}
		SLATE_ARGUMENT(UWorld*, World)
		SLATE_ATTRIBUTE(FString, HeroId)
		SLATE_ARGUMENT(bool, TouchLayout)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SWS2HeroPreview() override;
	virtual void Tick(const FGeometry& AllottedGeometry, double CurrentTime, float DeltaTime) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnTouchStarted(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnTouchMoved(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnTouchEnded(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	bool CreateStage();
	bool ShowHero(const FString& Id);
	void UpdatePose(float Seconds);

	TWeakObjectPtr<UWorld> World;
	TWeakObjectPtr<AActor> Stage;
	TWeakObjectPtr<USceneCaptureComponent2D> Capture;
	TWeakObjectPtr<USkeletalMeshComponent> Character;
	TWeakObjectPtr<USkeletalMeshComponent> Companion;
	TWeakObjectPtr<UStaticMeshComponent> StaticCharacter;
	TWeakObjectPtr<UStaticMeshComponent> Weapon;
	TWeakObjectPtr<UStaticMeshComponent> Pedestal;
	TAttribute<FString> HeroId;
	FString ActiveHero;
	FString WeaponId;
	FName GripBone;
	TWeakObjectPtr<UAnimSequence> SeparateIdleClip;
	TWeakObjectPtr<UAnimSequence> SeparateWalkClip;
	TWeakObjectPtr<UAnimSequence> SeparateRunClip;
	bool bSeparateClips = false;
	FVector ModelBaseLocation = FVector::ZeroVector;
	FVector CompanionBaseLocation = FVector::ZeroVector;
	double CompanionForwardYaw = 0.0;
	float CompanionIdleLength = 0.f;
	bool bHasCompanion = false;
	FSlateBrush PreviewBrush;
	EWS2WeaponStyle WeaponStyle = EWS2WeaponStyle::Brass;
	double ModelForwardYaw = 0.0;
	double UserYaw = 0.0;
	FVector2D LastPointerPosition = FVector2D::ZeroVector;
	int32 DragPointerIndex = INDEX_NONE;
	bool bDragging = false;
	double NextCaptureTime = 0.0;
	double SelectedAt = 0.0;
	float PreviewTimelineLength = 0.f;
	int32 MotionTraceSamples = 0;
	bool bTouchLayout = false;
	bool bStageAttempted = false;
	bool bHasModel = false;
	bool bShowWeaponAction = false;
	bool bMeleeWeapon = false;
	bool bStaticHero = false;
	FText MissingHint;
	FLinearColor MissingTint = FLinearColor(0.10f, 0.30f, 0.37f, 0.85f);
};
