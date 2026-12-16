#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"

class AActor;
class UMaterialInstanceDynamic;
class USceneCaptureComponent2D;
class USkeletalMeshComponent;
class UWorld;

/** Transparent 3D dance stage over the painted title artwork. */
class SWS2TitleDanceStage final : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SWS2TitleDanceStage) {}
		SLATE_ARGUMENT(UWorld*, World)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual ~SWS2TitleDanceStage() override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(640, 360); }
	virtual void Tick(const FGeometry&, double CurrentTime, float DeltaTime) override;
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
		FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override;

private:
	bool CreateStage();
	void UpdateDancers(double Seconds);

	TWeakObjectPtr<UWorld> World;
	TWeakObjectPtr<AActor> Stage;
	TWeakObjectPtr<USceneCaptureComponent2D> Capture;
	TArray<TWeakObjectPtr<USkeletalMeshComponent>> Dancers;
	TArray<FVector> BaseLocations;
	TArray<float> BaseYaws;
	TArray<float> Phases;
	TStrongObjectPtr<UMaterialInstanceDynamic> TintInstance;
	FSlateBrush Brush;
	double StartTime = 0.0;
	double NextCaptureTime = 0.0;
	bool bAttempted = false;
	bool bCaptureRequested = false;
	bool bPaintReady = false;
	bool bDebugExported = false;
};
