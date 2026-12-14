#include "WS2TitleInvasionPreview.h"
#include "WS2TitleInvasionMotion.h"

#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Rendering/DrawElements.h"

namespace
{
	const FVector PreviewStageLocation(35000.0, 0.0, 0.0);
	template <typename T>
	T* AddPreviewComponent(AActor& Owner, USceneComponent& Root, const TCHAR* Name)
	{
		T* Part = NewObject<T>(&Owner, FName(Name), RF_Transient);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetupAttachment(&Root);
		Owner.AddInstanceComponent(Part);
		return Part;
	}
	void ConfigurePreviewMesh(UStaticMeshComponent& Part)
	{
		Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part.SetCanEverAffectNavigation(false);
		Part.SetCastShadow(false);
		Part.SetVisibleInSceneCaptureOnly(true);
	}
}

void SWS2TitleInvasionPreview::Construct(const FArguments& Args)
{
	World = Args._World;
	SetVisibility(EVisibility::HitTestInvisible);
	ForceVolatile(true);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.ImageType = ESlateBrushImageType::FullColor;
}

SWS2TitleInvasionPreview::~SWS2TitleInvasionPreview()
{
	if (AActor* LocalStage = Stage.Get(); LocalStage && IsInGameThread())
	{
		LocalStage->Destroy();
	}
}

bool SWS2TitleInvasionPreview::CreateStage()
{
	UWorld* LocalWorld = World.Get();
	UStaticMesh* ShipMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Invasion/SM_InvaderSaucer.SM_InvaderSaucer"), nullptr, LOAD_NoWarn);
	if (!LocalWorld || !LocalWorld->Scene || !FApp::CanEverRender() || LocalWorld->GetNetMode() == NM_DedicatedServer || !ShipMesh)
	{
		return false;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	AActor* LocalStage = LocalWorld->SpawnActor<AActor>(PreviewStageLocation, FRotator::ZeroRotator, Params);
	if (!LocalStage) { return false; }
	Stage = LocalStage;
	LocalStage->SetActorEnableCollision(false);
	USceneComponent* Root = NewObject<USceneComponent>(LocalStage, TEXT("TitleInvasionRoot"), RF_Transient);
	Root->SetMobility(EComponentMobility::Movable);
	LocalStage->SetRootComponent(Root);
	LocalStage->AddInstanceComponent(Root);
	Root->RegisterComponent();
	LocalStage->SetActorLocation(PreviewStageLocation);

	const FVector Extent = ShipMesh->GetBounds().BoxExtent;
	const float ShipScale = 110.f / FMath::Max(1.f, static_cast<float>(FMath::Max(Extent.X, Extent.Y) * 2.0));
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FString Name = FString::Printf(TEXT("TitleShip%d"), Index);
		UStaticMeshComponent* Ship = AddPreviewComponent<UStaticMeshComponent>(*LocalStage, *Root, *Name);
		ConfigurePreviewMesh(*Ship);
		Ship->SetStaticMesh(ShipMesh);
		Ship->SetRelativeScale3D(FVector(ShipScale * (Index == 0 ? 1.f : 0.58f)));
		Ship->RegisterComponent();
		Ships.Add(Ship);
	}

	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"), nullptr, LOAD_NoWarn);
	UMaterialInterface* CloudMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Invasion/M_InvasionCloud.M_InvasionCloud"), nullptr, LOAD_NoWarn);
	if (Plane && CloudMaterial)
	{
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FString Name = FString::Printf(TEXT("TitleCloud%d"), Index);
			UStaticMeshComponent* Cloud = AddPreviewComponent<UStaticMeshComponent>(*LocalStage, *Root, *Name);
			ConfigurePreviewMesh(*Cloud);
			Cloud->SetStaticMesh(Plane);
			Cloud->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
			Cloud->SetRelativeScale3D(FVector(3.4f, 2.4f, 1.f));
			if (UMaterialInstanceDynamic* Material = Cloud->CreateDynamicMaterialInstance(0, CloudMaterial))
			{
				Material->SetVectorParameterValue(TEXT("CloudTint"), FLinearColor(.30f, .14f, .38f));
				Material->SetScalarParameterValue(TEXT("Density"), .48f);
			}
			Cloud->RegisterComponent();
			Clouds.Add(Cloud);
		}
	}
	UStaticMesh* SparkMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"), nullptr, LOAD_NoWarn);
	UMaterialInterface* SparkMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"), nullptr, LOAD_NoWarn);
	if (SparkMesh && SparkMaterial)
	{
		UInstancedStaticMeshComponent* Effect = AddPreviewComponent<UInstancedStaticMeshComponent>(*LocalStage, *Root, TEXT("TitleSparks"));
		Effect->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Effect->SetCanEverAffectNavigation(false);
		Effect->SetCastShadow(false);
		Effect->SetVisibleInSceneCaptureOnly(true);
		Effect->SetStaticMesh(SparkMesh);
		if (UMaterialInstanceDynamic* Material = Effect->CreateDynamicMaterialInstance(0, SparkMaterial))
		{
			Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(.85f, .32f, 1.f));
		}
		Effect->RegisterComponent();
		for (int32 Index = 0; Index < 12; ++Index) { Effect->AddInstance(FTransform::Identity); }
		Sparks = Effect;
	}
	UPointLightComponent* Light = AddPreviewComponent<UPointLightComponent>(*LocalStage, *Root, TEXT("TitleInvasionLight"));
	Light->SetRelativeLocation(FVector(-180, 0, 160));
	Light->SetCastShadows(false);
	Light->SetAttenuationRadius(900.f);
	Light->SetUseInverseSquaredFalloff(false);
	Light->SetIntensity(8.f);
	Light->SetLightColor(FLinearColor(.72f, .47f, 1.f));
	Light->RegisterComponent();

	USceneCaptureComponent2D* Camera = AddPreviewComponent<USceneCaptureComponent2D>(*LocalStage, *Root, TEXT("TitleInvasionCapture"));
	Camera->SetRelativeLocation(FVector(-500, 0, 95));
	Camera->SetRelativeRotation((FVector(0, 0, 60) - Camera->GetRelativeLocation()).Rotation());
	Camera->FOVAngle = 40.f;
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Camera->CaptureSource = SCS_FinalColorLDR;
	Camera->bCaptureEveryFrame = false;
	Camera->bCaptureOnMovement = false;
	Camera->ShowFlags.SetMotionBlur(false);
	Camera->ShowFlags.SetTemporalAA(false);
	Camera->ShowFlags.SetFog(false);
	Camera->ShowOnlyActors.Add(LocalStage);
	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(Camera, NAME_None, RF_Transient);
	Target->RenderTargetFormat = RTF_RGBA8;
	Target->ClearColor = FLinearColor(.015f, .012f, .045f, 1.f);
#if PLATFORM_ANDROID
	Target->InitAutoFormat(320, 180);
#else
	Target->InitAutoFormat(640, 360);
#endif
	Camera->TextureTarget = Target;
	Camera->RegisterComponent();
	Capture = Camera;
	Brush.SetResourceObject(Target);
	return true;
}

void SWS2TitleInvasionPreview::Tick(const FGeometry&, double CurrentTime, float)
{
	if (CurrentTime < NextCaptureTime) { return; }
#if PLATFORM_ANDROID
	NextCaptureTime = CurrentTime + 1.0 / 10.0;
#else
	NextCaptureTime = CurrentTime + 1.0 / 18.0;
#endif
	if (!bAttempted) { bAttempted = true; StartTime = CurrentTime; CreateStage(); }
	USceneCaptureComponent2D* Camera = Capture.Get();
	if (!Camera) { return; }
	const double T = CurrentTime - StartTime;
	for (int32 Index = 0; Index < Ships.Num(); ++Index)
	{
		if (UStaticMeshComponent* Ship = Ships[Index].Get())
		{
			Ship->SetRelativeLocation(WS2TitleInvasionMotion::ShipPosition(T, Index));
			Ship->SetRelativeRotation(WS2TitleInvasionMotion::ShipRotation(T, Index));
		}
	}
	for (int32 Index = 0; Index < Clouds.Num(); ++Index)
	{
		if (UStaticMeshComponent* Cloud = Clouds[Index].Get())
		{
			Cloud->SetRelativeLocation(WS2TitleInvasionMotion::CloudPosition(T, Index));
		}
	}
	if (UInstancedStaticMeshComponent* Effect = Sparks.Get())
	{
		for (int32 Index = 0; Index < 12; ++Index)
		{
			Effect->UpdateInstanceTransform(Index, WS2TitleInvasionMotion::Spark(T, Index), false, Index == 11, true);
		}
	}
	bPaintReady = bCaptureRequested;
	Camera->CaptureSceneDeferred();
	bCaptureRequested = true;
}

int32 SWS2TitleInvasionPreview::OnPaint(const FPaintArgs&, const FGeometry& Geometry,
	const FSlateRect&, FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const
{
	if (Capture.IsValid() && bPaintReady)
	{
		FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(), &Brush,
			ESlateDrawEffect::NoBlending, FLinearColor::White);
	}
	return Layer;
}
