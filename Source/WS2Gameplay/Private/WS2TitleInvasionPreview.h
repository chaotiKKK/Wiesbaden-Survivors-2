#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SLeafWidget.h"

class AActor;
class UWorld;
class USceneCaptureComponent2D;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;

// Bounded 3D sky insert. If capture is unavailable, OnPaint draws nothing and
// the existing illustrated title remains visible.
class SWS2TitleInvasionPreview final : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SWS2TitleInvasionPreview) {}
		SLATE_ARGUMENT(UWorld*, World)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
	virtual ~SWS2TitleInvasionPreview() override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(640, 360); }
	virtual void Tick(const FGeometry&, double CurrentTime, float DeltaTime) override;
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&,
		FSlateWindowElementList&, int32, const FWidgetStyle&, bool) const override;

private:
	bool CreateStage();
	TWeakObjectPtr<UWorld> World;
	TWeakObjectPtr<AActor> Stage;
	TWeakObjectPtr<USceneCaptureComponent2D> Capture;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Ships;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Clouds;
	TWeakObjectPtr<UInstancedStaticMeshComponent> Sparks;
	FSlateBrush Brush;
	double StartTime = 0.0;
	double NextCaptureTime = 0.0;
	bool bAttempted = false;
	bool bCaptureRequested = false;
	bool bPaintReady = false;
};
