#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"

class AActor;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTextureRenderTarget2D;
class USceneCaptureComponent2D;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;

// Full-canvas 3D title layer. The HDR scene capture's inverse-opacity alpha
// is converted by the watermark material, so the sky remains transparent and
// the 3D saucers, laser paths and impact effects sit directly in the artwork.
// A detached actor and show-only capture keep the title scene out of gameplay.
// If the stage or its material cannot be created, the widget paints nothing.
// Reduced camera effects freeze the motion on a single still frame.
class SWS2TitleInvasionAlpha final : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SWS2TitleInvasionAlpha) {}
		SLATE_ARGUMENT(UWorld*, World)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
	virtual ~SWS2TitleInvasionAlpha() override;
	// Test-only seam: creates the dynamic watermark instance for a base
	// material and returns it. Production code calls this from CreateStage
	// with the loaded watermark material; the lifetime automation test
	// calls it with a transient test material to prove the reference
	// behaviour under GC without needing a renderer. Not used by gameplay
	// code outside CreateStage.
	UMaterialInstanceDynamic* CreateDynamicInstanceForTest(UMaterialInterface* Base = nullptr);
	UMaterialInstanceDynamic* GetTintInstanceForTest() const { return TintInstance != nullptr ? TintInstance.Get() : nullptr; }

	// Test-only seams for the widget/renderer freeze test (alpha8). The
	// real widget code path runs in the test; these accessors only expose
	// state the renderer/verifier needs and never change behaviour.
	// True once the first deferred capture has completed one render pass
	// and OnPaint may draw the insert.
	bool IsPaintReadyForTest() const { return bPaintReady; }
	// The capture render target, for pixel read-back in the test.
	UTextureRenderTarget2D* GetCaptureTargetForTest();

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(640, 360); }
	virtual void Tick(const FGeometry&, double CurrentTime, float DeltaTime) override;
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&,
		FSlateWindowElementList&, int32, const FWidgetStyle&, bool) const override;

private:
	bool CreateStage(const FVector2D& ViewSize);
	void UpdateCaptureProjection(const FVector2D& ViewSize);
	void ApplyTime(double Seconds, const FVector2D& ViewSize);
	bool Fail(const TCHAR* Reason);
	// Dynamic watermark instance reference (see TintInstance below).
	UMaterialInstanceDynamic* GetTintInstance() const { return TintInstance != nullptr ? TintInstance.Get() : nullptr; }
	// Re-applies the brush resource from the strong reference. Called at
	// the start of every paint, so a rebuilt widget (title reopen) always
	// draws with the living instance instead of a stale raw pointer.
	void EnsureBrushResource();

	TWeakObjectPtr<UWorld> World;
	TWeakObjectPtr<AActor> Stage;
	TWeakObjectPtr<USceneCaptureComponent2D> Capture;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Ships;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Clouds;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Beams;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> BeamCores;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> MuzzleGlows;
	TWeakObjectPtr<UInstancedStaticMeshComponent> Sparks;
	TWeakObjectPtr<UInstancedStaticMeshComponent> WindSparks;
	// Strong reference (not TWeakObjectPtr): the dynamic watermark instance
	// is the brush's resource object. A weak reference let the garbage
	// collector collect it while the title screen was alive (or force it
	// gone on the next title reopen), leaving a brush that points at a
	// dead resource. StrongObjectPtr keeps exactly this instance alive
	// for the widget's lifetime and is released with the widget.
	TStrongObjectPtr<UMaterialInstanceDynamic> TintInstance;
	FSlateBrush Brush;
	FVector2D LastViewSize = FVector2D::ZeroVector;
	double StartTime = 0.0;
	double FrozenTime = 0.0;
	double NextCaptureTime = 0.0;
	bool bAttempted = false;
	bool bCaptureRequested = false;
	bool bPaintReady = false;
	bool bFrozen = false;
	bool bFrozenCaptured = false;
};
