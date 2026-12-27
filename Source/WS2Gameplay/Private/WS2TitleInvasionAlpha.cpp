#include "WS2TitleInvasionAlpha.h"
#include "WS2TitleInvasionMotion.h"
#include "WS2ImpactMotionSettings.h"
#include "WS2PackageTrace.h"

#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraTypes.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Rendering/DrawElements.h"

namespace
{
	const FVector InvasionStageLocation(35000.0, 0.0, 0.0);
	constexpr double CaptureIntervalWindows = 1.0 / 18.0;
	constexpr double CaptureIntervalAndroid = 1.0 / 10.0;

	template <typename T>
	T* AddComponent(AActor& Owner, USceneComponent& Root, const TCHAR* Name)
	{
		T* Part = NewObject<T>(&Owner, FName(Name), RF_Transient);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetupAttachment(&Root);
		Owner.AddInstanceComponent(Part);
		return Part;
	}

	void ConfigureMesh(UStaticMeshComponent& Part)
	{
		Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part.SetCanEverAffectNavigation(false);
		Part.SetCastShadow(false);
		Part.SetVisibleInSceneCaptureOnly(true);
	}

	UMaterialInstanceDynamic* Tint(UStaticMeshComponent& Part, UMaterialInterface* Base, const TCHAR* SlotName, const FLinearColor& Color)
	{
		UMaterialInstanceDynamic* Material = Part.CreateDynamicMaterialInstance(0, Base);
		if (Material)
		{
			Material->SetVectorParameterValue(SlotName, Color);
		}
		return Material;
	}
}

void SWS2TitleInvasionAlpha::Construct(const FArguments& Args)
{
	World = Args._World;
	SetVisibility(EVisibility::HitTestInvisible);
	ForceVolatile(true);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.ImageType = ESlateBrushImageType::FullColor;
}

SWS2TitleInvasionAlpha::~SWS2TitleInvasionAlpha()
{
	if (AActor* LocalStage = Stage.Get(); LocalStage && IsInGameThread())
	{
		LocalStage->Destroy();
	}
}

bool SWS2TitleInvasionAlpha::Fail(const TCHAR* Reason)
{
	WS2PackageTrace::Write(FString::Printf(TEXT("TITLE ALPHA FAIL reason=%s"), Reason));
	return false;
}

UMaterialInstanceDynamic* SWS2TitleInvasionAlpha::CreateDynamicInstanceForTest(UMaterialInterface* Base)
{
	UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Base, Stage.Get());
	if (!Instance)
	{
		return nullptr;
	}
	TintInstance.Reset(Instance);
	Brush.SetResourceObject(Instance);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.ImageType = ESlateBrushImageType::FullColor;
	return Instance;
}

void SWS2TitleInvasionAlpha::EnsureBrushResource()
{
	if (UMaterialInstanceDynamic* Instance = GetTintInstance())
	{
		Brush.SetResourceObject(Instance);
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.ImageType = ESlateBrushImageType::FullColor;
	}
}

bool SWS2TitleInvasionAlpha::CreateStage(const FVector2D& ViewSize)
{
	UWorld* LocalWorld = World.Get();
	UStaticMesh* ShipMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Invasion/SM_InvaderSaucer.SM_InvaderSaucer"), nullptr, LOAD_NoWarn);
	UMaterialInterface* Watermark = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Invasion/M_TitleAlphaCapture.M_TitleAlphaCapture"), nullptr, LOAD_NoWarn);
	if (!LocalWorld || !LocalWorld->Scene || !FApp::CanEverRender() || LocalWorld->GetNetMode() == NM_DedicatedServer)
	{
		return Fail(TEXT("world"));
	}
	if (!ShipMesh)
	{
		return Fail(TEXT("shipmesh"));
	}
	// Without the watermark material the capture would be an opaque rectangle
	// again; fail soft instead of ever drawing that.
	if (!Watermark)
	{
		return Fail(TEXT("watermark"));
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	AActor* LocalStage = LocalWorld->SpawnActor<AActor>(InvasionStageLocation, FRotator::ZeroRotator, Params);
	if (!LocalStage) { return Fail(TEXT("spawn")); }
	Stage = LocalStage;
	LocalStage->SetActorEnableCollision(false);
	USceneComponent* Root = NewObject<USceneComponent>(LocalStage, TEXT("TitleAlphaRoot"), RF_Transient);
	Root->SetMobility(EComponentMobility::Movable);
	LocalStage->SetRootComponent(Root);
	LocalStage->AddInstanceComponent(Root);
	Root->RegisterComponent();
	LocalStage->SetActorLocation(InvasionStageLocation);

	const FVector Extent = ShipMesh->GetBounds().BoxExtent;
	const float MeshDiameter = FMath::Max(1.f, static_cast<float>(FMath::Max(Extent.X, Extent.Y) * 2.0));
	const float WorldPerPixel = static_cast<float>(WS2TitleInvasionMotion::StageOrthoWidth / FMath::Max(1.0, ViewSize.X));
	const float ArtPixelWorldScale = WorldPerPixel * static_cast<float>(WS2TitleInvasionMotion::ArtworkCoverScale(ViewSize));
	for (int32 Index = 0; Index < WS2TitleInvasionMotion::ShipCount; ++Index)
	{
		const FString Name = FString::Printf(TEXT("TitleAlphaShip%d"), Index);
		UStaticMeshComponent* Ship = AddComponent<UStaticMeshComponent>(*LocalStage, *Root, *Name);
		ConfigureMesh(*Ship);
		Ship->SetStaticMesh(ShipMesh);
		const float ShipWorldDiameter = static_cast<float>(WS2TitleInvasionMotion::ShipDiameterPixels(Index)) * ArtPixelWorldScale;
		const float ShipScale = ShipWorldDiameter / MeshDiameter;
		Ship->SetRelativeScale3D(FVector(ShipScale));
		Ship->SetRelativeLocation(WS2TitleInvasionMotion::ArtworkUVToStage(
			WS2TitleInvasionMotion::ShipCenterUV(Index), ViewSize));
		Ship->RegisterComponent();
		Ships.Add(Ship);
	}

	// The artwork already carries storm clouds. Keeping the capture free of
	// extra full-screen cloud cards avoids a second, mismatched background.

	// The large center saucer owns the sole city attack. The other ships remain
	// readable silhouettes without extra beams that would crowd the composition.
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), nullptr, LOAD_NoWarn);
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"), nullptr, LOAD_NoWarn);
	UMaterialInterface* ColorMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"), nullptr, LOAD_NoWarn);
	if (Cylinder && ColorMaterial)
	{
		for (int32 Index = 0; Index < WS2TitleInvasionMotion::BeamCount; ++Index)
		{
			const FString ShellName = FString::Printf(TEXT("TitleAlphaBeamShell%d"), Index);
			UStaticMeshComponent* Shell = AddComponent<UStaticMeshComponent>(*LocalStage, *Root, *ShellName);
			ConfigureMesh(*Shell);
			Shell->SetStaticMesh(Cylinder);
			Tint(*Shell, ColorMaterial, TEXT("Color"), FLinearColor(.75f, .18f, .95f));
			Shell->RegisterComponent();
			Beams.Add(Shell);

			const FString CoreName = FString::Printf(TEXT("TitleAlphaBeamCore%d"), Index);
			UStaticMeshComponent* Core = AddComponent<UStaticMeshComponent>(*LocalStage, *Root, *CoreName);
			ConfigureMesh(*Core);
			Core->SetStaticMesh(Cylinder);
			Tint(*Core, ColorMaterial, TEXT("Color"), FLinearColor(1.f, .78f, 1.f));
			Core->RegisterComponent();
			BeamCores.Add(Core);

			if (Sphere)
			{
				const FString GlowName = FString::Printf(TEXT("TitleAlphaMuzzleGlow%d"), Index);
				UStaticMeshComponent* Glow = AddComponent<UStaticMeshComponent>(*LocalStage, *Root, *GlowName);
				ConfigureMesh(*Glow);
				Glow->SetStaticMesh(Sphere);
				Tint(*Glow, ColorMaterial, TEXT("Color"), FLinearColor(1.f, .62f, 1.f));
				Glow->RegisterComponent();
				MuzzleGlows.Add(Glow);
			}
		}
	}

	// Impact sparks and wind dust as instanced spheres on the same stage.
	if (Sphere && ColorMaterial)
	{
		UInstancedStaticMeshComponent* Effect = AddComponent<UInstancedStaticMeshComponent>(*LocalStage, *Root, TEXT("TitleAlphaSparks"));
		Effect->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Effect->SetCanEverAffectNavigation(false);
		Effect->SetCastShadow(false);
		Effect->SetVisibleInSceneCaptureOnly(true);
		Effect->SetStaticMesh(Sphere);
		Tint(*Effect, ColorMaterial, TEXT("Color"), FLinearColor(.9f, .32f, 1.f));
		Effect->RegisterComponent();
		for (int32 Index = 0; Index < WS2TitleInvasionMotion::SparkCount; ++Index) { Effect->AddInstance(FTransform::Identity); }
		Sparks = Effect;

		UInstancedStaticMeshComponent* Wind = AddComponent<UInstancedStaticMeshComponent>(*LocalStage, *Root, TEXT("TitleAlphaWindDust"));
		Wind->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Wind->SetCanEverAffectNavigation(false);
		Wind->SetCastShadow(false);
		Wind->SetVisibleInSceneCaptureOnly(true);
		Wind->SetStaticMesh(Sphere);
		Tint(*Wind, ColorMaterial, TEXT("Color"), FLinearColor(.85f, .35f, .50f));
		Wind->RegisterComponent();
		for (int32 Index = 0; Index < WS2TitleInvasionMotion::WindSparkCount; ++Index) { Wind->AddInstance(FTransform::Identity); }
		WindSparks = Wind;
	}

	UPointLightComponent* Light = AddComponent<UPointLightComponent>(*LocalStage, *Root, TEXT("TitleAlphaLight"));
	Light->SetRelativeLocation(FVector(-180, 0, 160));
	Light->SetCastShadows(false);
	Light->SetAttenuationRadius(900.f);
	Light->SetUseInverseSquaredFalloff(false);
	Light->SetIntensity(8.f);
	Light->SetLightColor(FLinearColor(.72f, .47f, 1.f));
	Light->RegisterComponent();
	UPointLightComponent* FrontLight = AddComponent<UPointLightComponent>(*LocalStage, *Root, TEXT("TitleAlphaFrontLight"));
	FrontLight->SetRelativeLocation(FVector(-320, 0, 120));
	FrontLight->SetCastShadows(false);
	FrontLight->SetAttenuationRadius(1400.f);
	FrontLight->SetUseInverseSquaredFalloff(false);
	FrontLight->SetIntensity(3.f);
	FrontLight->SetLightColor(FLinearColor(.85f, .70f, 1.f));
	FrontLight->RegisterComponent();

	// The stage fog is NOT a world ExponentialHeightFog actor component:
	// registering one would make the renderer fog EVERY camera in this
	// shared world (main view included) with the title density. Fog is
	// therefore isolated to the capture: SceneCaptureComponent2D has no
	// fog override, so the stage goes fog-free and takes its depth from
	// the darker cloud tints instead. No shared-world fog remains.

	USceneCaptureComponent2D* Camera = AddComponent<USceneCaptureComponent2D>(*LocalStage, *Root, TEXT("TitleAlphaCapture"));
	// Pulled back from -300 after the first sight check so the (now
	// smaller) hulls sit inside the frame with sky around them.
	Camera->SetRelativeLocation(FVector(-500, 0, 0));
	Camera->SetRelativeRotation(FRotator::ZeroRotator);
	Camera->ProjectionType = ECameraProjectionMode::Orthographic;
	Camera->OrthoWidth = WS2TitleInvasionMotion::StageOrthoWidth;
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	// HDR scene colour: rgb is the scene, alpha carries INVERTED opacity.
	// The watermark material inverts it back, so empty sky stays transparent.
	Camera->CaptureSource = SCS_SceneColorHDR;
	Camera->bCaptureEveryFrame = false;
	Camera->bCaptureOnMovement = false;
	Camera->ShowFlags.SetMotionBlur(false);
	Camera->ShowFlags.SetTemporalAA(false);
	Camera->CompositeMode = SCCM_Overwrite;
	Camera->ShowOnlyActors.Add(LocalStage);
	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(Camera, NAME_None, RF_Transient);
	Target->RenderTargetFormat = RTF_RGBA16f;
	Target->ClearColor = FLinearColor(0.f, 0.f, 0.f, 1.f);
#if PLATFORM_ANDROID
	constexpr uint32 CaptureWidth = 320;
#else
	constexpr uint32 CaptureWidth = 640;
#endif
	const uint32 CaptureHeight = static_cast<uint32>(FMath::Clamp(
		FMath::RoundToInt(CaptureWidth * ViewSize.Y / FMath::Max(1.f, ViewSize.X)), 180, 1600));
	Target->InitCustomFormat(CaptureWidth, CaptureHeight, PF_FloatRGBA, false);
	Target->ResizeTarget(CaptureWidth, CaptureHeight);
	Camera->TextureTarget = Target;
	Camera->RegisterComponent();
	Capture = Camera;
	LastViewSize = ViewSize;

	// The brush uses the watermark material instead of the raw texture: it
	// inverts the capture alpha and applies the feather ramp, then writes a
	// normal alpha-blended slate quad. Normal blending (no NoBlending) is
	// the whole point - transparent sky shows the painted backdrop through.
	if (UMaterialInstanceDynamic* Instance = CreateDynamicInstanceForTest(Watermark))
	{
		if (UTextureRenderTarget2D* BoundTarget = Capture.IsValid() ? Cast<UTextureRenderTarget2D>(Capture->TextureTarget) : nullptr)
		{
			Instance->SetTextureParameterValue(TEXT("SceneTexture"), BoundTarget);
		}
		Instance->SetScalarParameterValue(TEXT("Feather"), 0.045f);
	}
	else
	{
		return Fail(TEXT("watermark-instance"));
	}
	WS2PackageTrace::Write(TEXT("TITLE ALPHA STAGE OK"));
	return true;
}

void SWS2TitleInvasionAlpha::UpdateCaptureProjection(const FVector2D& ViewSize)
{
	if (ViewSize.X <= 1.f || ViewSize.Y <= 1.f) { return; }
	if (USceneCaptureComponent2D* Camera = Capture.Get())
	{
		Camera->OrthoWidth = WS2TitleInvasionMotion::StageOrthoWidth;
		if (UTextureRenderTarget2D* Target = Cast<UTextureRenderTarget2D>(Camera->TextureTarget))
		{
#if PLATFORM_ANDROID
			constexpr uint32 CaptureWidth = 320;
#else
			constexpr uint32 CaptureWidth = 640;
#endif
			const uint32 CaptureHeight = static_cast<uint32>(FMath::Clamp(
				FMath::RoundToInt(CaptureWidth * ViewSize.Y / ViewSize.X), 180, 1600));
			if (Target->SizeX != CaptureWidth || Target->SizeY != CaptureHeight)
			{
				Target->ResizeTarget(CaptureWidth, CaptureHeight);
			}
		}
	}
	LastViewSize = ViewSize;
}

void SWS2TitleInvasionAlpha::ApplyTime(double Seconds, const FVector2D& ViewSize)
{
	const float WorldPerPixel = static_cast<float>(WS2TitleInvasionMotion::StageOrthoWidth / FMath::Max(1.0, ViewSize.X));
	const float ArtPixelWorldScale = WorldPerPixel * static_cast<float>(WS2TitleInvasionMotion::ArtworkCoverScale(ViewSize));
	for (int32 Index = 0; Index < Ships.Num(); ++Index)
	{
		if (UStaticMeshComponent* Ship = Ships[Index].Get())
		{
			if (UStaticMesh* Mesh = Ship->GetStaticMesh())
			{
				const FVector Extent = Mesh->GetBounds().BoxExtent;
				const float MeshDiameter = FMath::Max(1.f, static_cast<float>(FMath::Max(Extent.X, Extent.Y) * 2.0));
				const float WorldDiameter = static_cast<float>(WS2TitleInvasionMotion::ShipDiameterPixels(Index)) * ArtPixelWorldScale;
				Ship->SetRelativeScale3D(FVector(WorldDiameter / MeshDiameter));
			}
			Ship->SetRelativeLocation(WS2TitleInvasionMotion::ArtworkUVToStage(
				WS2TitleInvasionMotion::ShipCenterUV(Index), ViewSize)
				+ WS2TitleInvasionMotion::ShipPosition(Seconds, Index) * ArtPixelWorldScale);
			Ship->SetRelativeRotation(WS2TitleInvasionMotion::ShipRotation(Seconds, Index));
		}
	}
	for (int32 Index = 0; Index < Beams.Num(); ++Index)
	{
		// The narrow attack tracks from the central saucer to the skyline target.
		const float Strength = WS2TitleInvasionMotion::BeamStrength(Seconds, Index);
		FVector Origin = WS2TitleInvasionMotion::ArtworkUVToStage(
			WS2TitleInvasionMotion::BeamOriginUV(Index), ViewSize);
		FVector Target = WS2TitleInvasionMotion::ArtworkUVToStage(
			WS2TitleInvasionMotion::BeamTargetUV(Index), ViewSize);
		Origin.X = -8.0;
		Target.X = -8.0;
		const FVector Direction = Target - Origin;
		const float Length = FMath::Max(1.f, static_cast<float>(Direction.Size()));
		const FQuat BeamRotation = FQuat::FindBetweenVectors(FVector::UpVector, Direction / Length);
		const FVector Center = (Origin + Target) * .5;
		if (UStaticMeshComponent* Shell = Beams[Index].Get())
		{
			Shell->SetRelativeLocation(Center);
			Shell->SetRelativeRotation(BeamRotation.Rotator());
			const float ShellWidth = ArtPixelWorldScale * (1.3f + 2.4f * Strength) / 100.f;
			Shell->SetRelativeScale3D(FVector(ShellWidth, ShellWidth, Length / 100.f));
		}
		if (UStaticMeshComponent* Core = BeamCores[Index].Get())
		{
			Core->SetRelativeLocation(Center);
			Core->SetRelativeRotation(BeamRotation.Rotator());
			const float CoreWidth = ArtPixelWorldScale * (.65f + .8f * Strength) / 100.f;
			Core->SetRelativeScale3D(FVector(CoreWidth, CoreWidth, Length / 100.f));
		}
		if (UStaticMeshComponent* Glow = MuzzleGlows[Index].Get())
		{
			Glow->SetRelativeLocation(Origin);
			const float GlowScale = ArtPixelWorldScale * (1.0f + 3.0f * Strength) / 100.f;
			Glow->SetRelativeScale3D(FVector(GlowScale));
		}
	}
	if (UInstancedStaticMeshComponent* Effect = Sparks.Get())
	{
		for (int32 Index = 0; Index < WS2TitleInvasionMotion::SparkCount; ++Index)
		{
			const int32 ShipIndex = Index / 8;
			const int32 Particle = Index % 8;
			const double Phase = FMath::Fmod(FMath::Max(0.0, Seconds) + ShipIndex * 5.3, 8.0);
			const double Age = FMath::Clamp((Phase - .80 - Particle * .10) / .70, 0.0, 1.0);
			const float Strength = WS2TitleInvasionMotion::BeamStrength(Seconds, ShipIndex);
			const double Angle = Particle * 2.399963 + ShipIndex;
			const double Radius = Age * (12.0 + (Particle % 4) * 5.0) * WS2TitleInvasionMotion::ArtworkCoverScale(ViewSize);
			FVector Position = WS2TitleInvasionMotion::ArtworkUVToStage(
				WS2TitleInvasionMotion::BeamTargetUV(ShipIndex), ViewSize);
			Position.X = -10.0;
			Position.Y += FMath::Cos(Angle) * Radius;
			Position.Z += FMath::Sin(Angle) * Radius;
			const double Envelope = Strength > .75f ? FMath::Square(FMath::Sin(PI * Age)) : 0.0;
			const float ParticleScale = static_cast<float>(.035 * Envelope * ArtPixelWorldScale);
			Effect->UpdateInstanceTransform(Index, FTransform(FRotator::ZeroRotator, Position, FVector(ParticleScale)),
				false, Index == WS2TitleInvasionMotion::SparkCount - 1, true);
		}
	}
	if (UInstancedStaticMeshComponent* Wind = WindSparks.Get())
	{
		for (int32 Index = 0; Index < WS2TitleInvasionMotion::WindSparkCount; ++Index)
		{
			const double A = WS2TitleInvasionMotion::Angle(Seconds) * (Index % 3 + 1) + Index * 1.1;
			const FVector2D UV(.33 + .095 * (Index % 7) + .008 * FMath::Sin(A),
				.025 + .028 * (Index % 4) + .008 * FMath::Cos(A));
			FVector Position = WS2TitleInvasionMotion::ArtworkUVToStage(UV, ViewSize);
			Position.X = -12.0;
			const float PixelScale = ArtPixelWorldScale;
			const float Alpha = .45f + .25f * FMath::Sin(A * 2.0);
			Wind->UpdateInstanceTransform(Index, FTransform(FRotator::ZeroRotator, Position,
				FVector(.018f * PixelScale * Alpha)), false, Index == WS2TitleInvasionMotion::WindSparkCount - 1, true);
		}
	}
}

UTextureRenderTarget2D* SWS2TitleInvasionAlpha::GetCaptureTargetForTest()
{
	if (USceneCaptureComponent2D* Camera = Capture.Get())
	{
		return Cast<UTextureRenderTarget2D>(Camera->TextureTarget);
	}
	return nullptr;
}

void SWS2TitleInvasionAlpha::Tick(const FGeometry& Geometry, double CurrentTime, float)
{
	const FVector2D ViewSize = Geometry.GetLocalSize();
	if (ViewSize.X <= 1.f || ViewSize.Y <= 1.f) { return; }
	if (!bAttempted)
	{
		bAttempted = true;
		StartTime = CurrentTime;
		CreateStage(ViewSize);
	}
	else if (!ViewSize.Equals(LastViewSize, 1.0))
	{
		UpdateCaptureProjection(ViewSize);
	}
	// A deferred capture queued on an earlier tick has run with the last
	// render by now; mark the target paintable BEFORE any gate below can
	// return early. In frozen mode the capture gate stops the repeat
	// path after exactly one capture (see ShouldCaptureNow), and the
	// previous order set bPaintReady only inside that one gated path, so
	// it stayed false forever: with reduced effects active at menu
	// start the insert never appeared at all (alpha7 review). Pendant
	// zur CaptureSceneDeferred-Verzögerung: der RenderTarget-Inhalt ist
	// erst ab dem nächsten Frame gültig, also erst hier freigeben.
	if (bCaptureRequested)
	{
		if (USceneCaptureComponent2D* Pending = Capture.Get())
		{
			bPaintReady = Pending->TextureTarget != nullptr;
		}
		bCaptureRequested = false;
	}
	// Reduced/off camera effects freeze the insert on one still frame; the
	// player setting stays respected on the title screen as well.
	const float MotionScale = WS2ImpactMotion::Scale();
	if (MotionScale <= 0.01f)
	{
		if (!bFrozen)
		{
			bFrozen = true;
			FrozenTime = FMath::Fmod(FMath::Max(0.0, CurrentTime - StartTime), WS2TitleInvasionMotion::LoopSeconds);
			if (Capture.IsValid()) { ApplyTime(FrozenTime, ViewSize); }
		}
	}
	else
	{
		bFrozen = false;
	}
#if PLATFORM_ANDROID
	const double Interval = CaptureIntervalAndroid;
#else
	const double Interval = CaptureIntervalWindows;
#endif
	// Frozen mode captures exactly one still frame (see ShouldCaptureNow):
	// after that the widget does no capture work at all, instead of
	// re-rendering the identical frame 18 (or 10) times per second.
	if (!WS2TitleInvasionMotion::ShouldCaptureNow(bFrozen, bFrozenCaptured, CurrentTime, NextCaptureTime, Interval)) { return; }
	USceneCaptureComponent2D* Camera = Capture.Get();
	if (!Camera || !Camera->TextureTarget) { return; }
	const double T = bFrozen ? FrozenTime : (CurrentTime - StartTime);
	ApplyTime(T, ViewSize);
	Camera->CaptureSceneDeferred();
	bCaptureRequested = true;
}

int32 SWS2TitleInvasionAlpha::OnPaint(const FPaintArgs&, const FGeometry& Geometry,
	const FSlateRect&, FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const
{
	// Slate widgets expose no OnWidgetRebuilt hook, so re-establish the
	// brush resource from the strong reference at paint start. After a
	// title reopen the widget is rebuilt and this keeps the draw pointed
	// at the living instance instead of a stale raw pointer.
	const_cast<SWS2TitleInvasionAlpha*>(this)->EnsureBrushResource();
	if (Capture.IsValid() && bPaintReady)
	{
		// Normal alpha blending: the watermark material makes empty sky
		// transparent, so the backdrop shows through - no rectangle.
		FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(), &Brush,
			ESlateDrawEffect::None, FLinearColor::White);
	}
	return Layer;
}
