#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SCompoundWidget.h"

class AActor;
class USceneCaptureComponent2D;
class USkeletalMeshComponent;
class UStaticMeshComponent;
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
	TWeakObjectPtr<UStaticMeshComponent> Weapon;
	TAttribute<FString> HeroId;
	FString ActiveHero;
	FName GripBone;
	FSlateBrush PreviewBrush;
	double ModelForwardYaw = 0.0;
	double NextCaptureTime = 0.0;
	double SelectedAt = 0.0;
	bool bTouchLayout = false;
	bool bStageAttempted = false;
	bool bHasModel = false;
};
