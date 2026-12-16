#include "WS2TitleDanceStage.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "WS2DanceRoster.h"
#include "WS2HeroRigMaterial.h"

namespace
{
	const FVector DanceStageLocation(45000.0, 0.0, 0.0);

	template <typename T>
	T* AddDanceComponent(AActor& Owner, USceneComponent& Root, const TCHAR* Name)
	{
		T* Part = NewObject<T>(&Owner, FName(Name), RF_Transient);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetupAttachment(&Root);
		Owner.AddInstanceComponent(Part);
		return Part;
	}

	void ConfigureDanceMesh(USkeletalMeshComponent& Mesh)
	{
		Mesh.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh.SetGenerateOverlapEvents(false);
		Mesh.SetCanEverAffectNavigation(false);
		Mesh.SetCastShadow(false);
		Mesh.SetReceivesDecals(false);
		Mesh.SetVisibleInSceneCaptureOnly(true);
		Mesh.VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	}

	void AddDanceLight(AActor& Owner, USceneComponent& Root, const TCHAR* Name,
		const FVector& Position, const FLinearColor& Color, float Intensity, float Radius)
	{
		UPointLightComponent* Light = AddDanceComponent<UPointLightComponent>(Owner, Root, Name);
		Light->SetRelativeLocation(Position);
		Light->SetCastShadows(false);
		Light->SetUseInverseSquaredFalloff(true);
		Light->SetAttenuationRadius(Radius);
		Light->SetIntensity(Intensity);
		Light->SetLightColor(Color);
		Light->RegisterComponent();
	}
}

void SWS2TitleDanceStage::Construct(const FArguments& Args)
{
	World = Args._World;
	SetVisibility(EVisibility::HitTestInvisible);
	ForceVolatile(true);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.ImageType = ESlateBrushImageType::FullColor;
}

SWS2TitleDanceStage::~SWS2TitleDanceStage()
{
	if (AActor* LocalStage = Stage.Get(); LocalStage && IsInGameThread())
	{
		LocalStage->Destroy();
	}
}

bool SWS2TitleDanceStage::CreateStage()
{
	UWorld* LocalWorld = World.Get();
	UMaterialInterface* Watermark = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Art/Invasion/M_TitleAlphaCapture.M_TitleAlphaCapture"), nullptr, LOAD_NoWarn);
	if (!LocalWorld || !LocalWorld->Scene || !FApp::CanEverRender()
		|| LocalWorld->GetNetMode() == NM_DedicatedServer || !Watermark)
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 TITLE DANCE stage failed world=%d scene=%d render=%d watermark=%d"),
			LocalWorld != nullptr, LocalWorld && LocalWorld->Scene != nullptr, FApp::CanEverRender(), Watermark != nullptr);
		return false;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	AActor* LocalStage = LocalWorld->SpawnActor<AActor>(DanceStageLocation, FRotator::ZeroRotator, Params);
	if (!LocalStage)
	{
		return false;
	}
	Stage = LocalStage;
	LocalStage->SetActorEnableCollision(false);
	USceneComponent* Root = NewObject<USceneComponent>(LocalStage, TEXT("TitleDanceRoot"), RF_Transient);
	Root->SetMobility(EComponentMobility::Movable);
	LocalStage->SetRootComponent(Root);
	LocalStage->AddInstanceComponent(Root);
	Root->RegisterComponent();
	LocalStage->SetActorLocation(DanceStageLocation);

	const TArray<WS2Dance::FDancer> Roster = WS2Dance::BuildTitleDancers();
	UE_LOG(LogTemp, Display, TEXT("WS2 TITLE DANCE roster=%d"), Roster.Num());
	const float Spacing = 68.f;
	const float RowOffset = -20.f;
	// Lift the dance line into the free sky band above the painted cast; the
	// capture paints over the artwork, so feet at ground level would cover faces.
	const float StageLift = 100.f;
	for (int32 Index = 0; Index < Roster.Num(); ++Index)
	{
		const WS2Dance::FDancer& Dancer = Roster[Index];
		USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Dancer.Model.MeshPath, nullptr, LOAD_NoWarn);
		UAnimSequence* Anim = LoadObject<UAnimSequence>(nullptr, *Dancer.Model.AnimPath, nullptr, LOAD_NoWarn);
		if (!Mesh || !Anim)
		{
			UE_LOG(LogTemp, Warning, TEXT("WS2 TITLE DANCE missing hero=%s mesh=%s anim=%s"),
				*Dancer.HeroId, *Dancer.Model.MeshPath, *Dancer.Model.AnimPath);
			continue;
		}

		const FString Name = FString::Printf(TEXT("TitleDancer%d"), Index);
		USkeletalMeshComponent* Model = AddDanceComponent<USkeletalMeshComponent>(*LocalStage, *Root, *Name);
		ConfigureDanceMesh(*Model);
		Model->SetSkeletalMeshAsset(Mesh);
		ApplyDanceHeroMaterial(*Model);
		Model->RegisterComponent();
		const FBoxSphereBounds Bounds = Mesh->GetImportedBounds();
		const float Scale = Dancer.Model.Height / FMath::Max(1.0, static_cast<double>(Bounds.BoxExtent.Z * 2.0));
		Model->SetRelativeScale3D(FVector(Scale));
		const FVector Base(-Bounds.Origin.X, -Bounds.Origin.Y, Bounds.BoxExtent.Z - Bounds.Origin.Z);
		const float Lift = StageLift - ((Index % 2 == 0) ? 0.f : 12.f);
		const FVector Location = Base * Scale + FVector(0.0, RowOffset + (Index - (Roster.Num() - 1) * 0.5) * Spacing, Lift);
		Model->SetRelativeLocation(Location);
		const float BaseYaw = 180.f;
		Model->SetRelativeRotation(FRotator(0.0, BaseYaw, 0.0));
		Model->SetAnimInstanceClass(UAnimSingleNodeInstance::StaticClass());
		Model->PlayAnimation(Anim, true);
		Model->SetPlayRate(0.88f + 0.08f * (Index % 3));
		Model->SetPosition(FMath::FRandRange(0.f, FMath::Max(0.01f, Anim->GetPlayLength())));
		Dancers.Add(Model);
		BaseLocations.Add(Location);
		BaseYaws.Add(BaseYaw);
		Phases.Add(Index * 0.83f);
		UE_LOG(LogTemp, Display, TEXT("WS2 TITLE DANCE dancer=%d hero=%s model=%s material=%s"), Index, *Dancer.HeroId, *Dancer.Model.MeshPath, *Model->GetMaterial(0)->GetPathName());
	}

	// Exposure budget for the linear HDR capture: stronger values clip the
	// PBR skins to white and erase the model textures.
	AddDanceLight(*LocalStage, *Root, TEXT("TitleDanceKey"), FVector(-260, 0, 210),
		FLinearColor(1.0f, 0.90f, 0.80f), 2300.f, 900.f);
	AddDanceLight(*LocalStage, *Root, TEXT("TitleDanceFillPink"), FVector(-240, -240, 180),
		FLinearColor(1.0f, 0.52f, 0.68f), 1300.f, 900.f);
	AddDanceLight(*LocalStage, *Root, TEXT("TitleDanceFillCyan"), FVector(-240, 240, 180),
		FLinearColor(0.38f, 0.80f, 1.0f), 1300.f, 900.f);
	AddDanceLight(*LocalStage, *Root, TEXT("TitleDanceRim"), FVector(180, 0, 230),
		FLinearColor(1.0f, 0.34f, 0.76f), 2600.f, 800.f);
	AddDanceLight(*LocalStage, *Root, TEXT("TitleDancePink"), FVector(-40, -320, 140),
		FLinearColor(1.0f, 0.20f, 0.60f), 900.f, 600.f);
	AddDanceLight(*LocalStage, *Root, TEXT("TitleDanceCyan"), FVector(-40, 320, 140),
		FLinearColor(0.18f, 0.76f, 1.0f), 900.f, 600.f);
	AddDanceLight(*LocalStage, *Root, TEXT("TitleDanceCameraFill"), FVector(-700, 0, 170),
		FLinearColor(1.0f, 0.94f, 0.90f), 5200.f, 2000.f);

	USceneCaptureComponent2D* Camera = AddDanceComponent<USceneCaptureComponent2D>(*LocalStage, *Root,
		TEXT("TitleDanceCapture"));
	Camera->SetRelativeLocation(FVector(-760, -220, 160));
	Camera->SetRelativeRotation((FVector(0, 0, 40) - Camera->GetRelativeLocation()).Rotation());
	Camera->ProjectionType = ECameraProjectionMode::Orthographic;
	Camera->OrthoWidth = 1000.f;
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Camera->CaptureSource = SCS_SceneColorHDR;
	Camera->bCaptureEveryFrame = false;
	Camera->bCaptureOnMovement = false;
	Camera->ShowFlags.SetMotionBlur(false);
	Camera->ShowFlags.SetTemporalAA(false);
	Camera->ShowFlags.SetFog(false);
	Camera->ShowFlags.SetAtmosphere(false);
	Camera->CompositeMode = SCCM_Overwrite;
	Camera->ShowOnlyActors.Add(LocalStage);
	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(Camera, NAME_None, RF_Transient);
	Target->RenderTargetFormat = RTF_RGBA16f;
	Target->ClearColor = FLinearColor(0.f, 0.f, 0.f, 1.f);
	Target->InitCustomFormat(640, 360, PF_FloatRGBA, false);
	Target->ResizeTarget(640, 360);
	Camera->TextureTarget = Target;
	Camera->RegisterComponent();
	Capture = Camera;

	UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Watermark, LocalStage);
	if (!Instance)
	{
		return false;
	}
	Instance->SetTextureParameterValue(TEXT("SceneTexture"), Target);
	Instance->SetScalarParameterValue(TEXT("Feather"), 0.045f);
	TintInstance.Reset(Instance);
	Brush.SetResourceObject(Instance);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.ImageType = ESlateBrushImageType::FullColor;
	UE_LOG(LogTemp, Display, TEXT("WS2 TITLE DANCE stage ready dancers=%d"), Dancers.Num());
	return true;
}

void SWS2TitleDanceStage::UpdateDancers(double Seconds)
{
	for (int32 Index = 0; Index < Dancers.Num(); ++Index)
	{
		USkeletalMeshComponent* Dancer = Dancers[Index].Get();
		if (!Dancer || !BaseLocations.IsValidIndex(Index))
		{
			continue;
		}
		const float Phase = Phases.IsValidIndex(Index) ? Phases[Index] : 0.f;
		// The dance loop is 128 BPM: bounce on every beat, sway and roll on the
		// half-time groove so the line moves with the track instead of drifting.
		const float Beat = 2.f * UE_PI * (128.f / 60.f);
		const float BeatPhase = Beat * static_cast<float>(Seconds) + Phase * 0.35f;
		const float Bounce = FMath::Abs(FMath::Sin(BeatPhase * 0.5f)) * 10.f;
		const float SideStep = FMath::Sin(BeatPhase * 0.25f + Phase * 0.7f) * 9.f;
		const float Sway = FMath::Sin(BeatPhase * 0.25f + Phase) * 28.f;
		const float Roll = FMath::Sin(BeatPhase * 0.5f + Phase * 1.2f) * 11.f;
		Dancer->SetRelativeLocation(BaseLocations[Index] + FVector(0.0, SideStep, Bounce));
		const float BaseYaw = BaseYaws.IsValidIndex(Index) ? BaseYaws[Index] : 180.f;
		Dancer->SetRelativeRotation(FRotator(Roll, BaseYaw + Sway, 0.0));
	}
}

void SWS2TitleDanceStage::Tick(const FGeometry& Geometry, double CurrentTime, float)
{
	if (Geometry.GetLocalSize().X <= 1.0 || Geometry.GetLocalSize().Y <= 1.0)
	{
		return;
	}
	if (!bAttempted)
	{
		bAttempted = true;
		StartTime = CurrentTime;
		CreateStage();
	}
	if (bCaptureRequested)
	{
		bPaintReady = Capture.IsValid() && Capture->TextureTarget != nullptr;
		bCaptureRequested = false;
		if (bPaintReady && !bDebugExported && FParse::Param(FCommandLine::Get(), TEXT("ws2dancedebug")))
		{
			if (USceneCaptureComponent2D* DebugCamera = Capture.Get())
			{
				UKismetRenderingLibrary::ExportRenderTarget(World.Get(), DebugCamera->TextureTarget,
					FPaths::ProjectDir() + TEXT("Build"), TEXT("dance_capture.png"));
				bDebugExported = true;
				UE_LOG(LogTemp, Display, TEXT("WS2 TITLE DANCE debug capture exported dancers=%d paint=%d"), Dancers.Num(), bPaintReady ? 1 : 0);
			}
		}
	}
	if (CurrentTime < NextCaptureTime)
	{
		return;
	}
	NextCaptureTime = CurrentTime + 1.0 / 18.0;
	USceneCaptureComponent2D* Camera = Capture.Get();
	if (!Camera || !Camera->TextureTarget)
	{
		return;
	}
	UpdateDancers(CurrentTime - StartTime);
	Camera->CaptureSceneDeferred();
	bCaptureRequested = true;
}

int32 SWS2TitleDanceStage::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
	FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const
{
	if (UMaterialInstanceDynamic* Instance = TintInstance.Get())
	{
		const_cast<SWS2TitleDanceStage*>(this)->Brush.SetResourceObject(Instance);
	}
	if (Capture.IsValid() && bPaintReady)
	{
		FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(), &Brush,
			ESlateDrawEffect::None, FLinearColor::White);
	}
	return Layer;
}
