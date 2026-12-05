#include "WS2HeroPreview.h"

#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "WS2Data.h"
#include "WS2HeroRigMaterial.h"
#include "WS2InterfaceStyle.h"
#include "WS2PackageTrace.h"
#include "WS2WeaponVisualProfile.h"

namespace
{
	const FVector StageLocation(25000.0, 0.0, 0.0);
	const FName GripSocket(TEXT("grip_r"));
	const FName MeshyHand(TEXT("RightHand"));

	double GetModelForwardYaw(const USkeletalMesh& Mesh)
	{
		const FReferenceSkeleton& Ref = Mesh.GetRefSkeleton();
		const int32 Foot = Ref.FindBoneIndex(FName(TEXT("RightFoot")));
		const int32 Toe = Ref.FindBoneIndex(FName(TEXT("RightToeBase")));
		if (Foot == INDEX_NONE || Toe == INDEX_NONE)
		{
			return 0.0;
		}
		const FVector FootPosition = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Foot).GetLocation();
		const FVector ToePosition = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Toe).GetLocation();
		return (ToePosition - FootPosition).GetSafeNormal2D().Rotation().Yaw;
	}

	template <typename T>
	T* AddHeroPreviewComponent(AActor& Actor, USceneComponent& Parent, const TCHAR* Name)
	{
		T* Component = NewObject<T>(&Actor, FName(Name), RF_Transient);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetupAttachment(&Parent);
		Actor.AddInstanceComponent(Component);
		return Component;
	}

	void ConfigureHeroPreviewMesh(UPrimitiveComponent& Component)
	{
		Component.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component.SetGenerateOverlapEvents(false);
		Component.SetCanEverAffectNavigation(false);
		Component.SetCastShadow(false);
		Component.SetVisibleInSceneCaptureOnly(true);
	}

	void AddHeroPreviewSurface(AActor& Actor, USceneComponent& Parent, const TCHAR* Name,
		UStaticMesh* Mesh, UMaterialInterface& Material, const FTransform& Transform, const FLinearColor& Color)
	{
		if (!Mesh)
		{
			return;
		}
		UStaticMeshComponent* Surface = AddHeroPreviewComponent<UStaticMeshComponent>(Actor, Parent, Name);
		ConfigureHeroPreviewMesh(*Surface);
		Surface->SetStaticMesh(Mesh);
		Surface->SetRelativeTransform(Transform);
		if (UMaterialInstanceDynamic* Tint = Surface->CreateDynamicMaterialInstance(0, &Material))
		{
			Tint->SetVectorParameterValue(TEXT("Color"), Color);
		}
		Surface->RegisterComponent();
	}

	void AddHeroPreviewLight(AActor& Actor, USceneComponent& Parent, const TCHAR* Name,
		const FVector& Position, const FLinearColor& Color, float Intensity)
	{
		UPointLightComponent* Light = AddHeroPreviewComponent<UPointLightComponent>(Actor, Parent, Name);
		Light->SetRelativeLocation(Position);
		Light->SetCastShadows(false);
		Light->SetUseInverseSquaredFalloff(false);
		Light->SetLightFalloffExponent(3.0f);
		Light->SetAttenuationRadius(450.f);
		Light->SetIntensity(Intensity);
		Light->SetLightColor(Color);
		Light->RegisterComponent();
	}
}

void SWS2HeroPreview::Construct(const FArguments& InArgs)
{
	World = InArgs._World;
	HeroId = InArgs._HeroId;
	bTouchLayout = InArgs._TouchLayout;
	PreviewBrush.DrawAs = ESlateBrushDrawType::Image;
	PreviewBrush.ImageType = ESlateBrushImageType::FullColor;
	const float Size = bTouchLayout ? 264.f : 412.f;
	ForceVolatile(true);
	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(Size)
		.HeightOverride(Size)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Keine 3D-Vorschau")))
			.Font_Lambda([bTouch = bTouchLayout] { return WS2InterfaceStyle::Font(bTouch ? 20.f : 12.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Muted)
		]
	];
}

SWS2HeroPreview::~SWS2HeroPreview()
{
	if (AActor* LocalStage = Stage.Get(); LocalStage && IsInGameThread())
	{
		LocalStage->Destroy();
	}
}

bool SWS2HeroPreview::CreateStage()
{
	UWorld* LocalWorld = World.Get();
	if (!LocalWorld || !LocalWorld->Scene || !FApp::CanEverRender() || LocalWorld->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}

	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parameters.ObjectFlags |= RF_Transient;
	AActor* LocalStage = LocalWorld->SpawnActor<AActor>(StageLocation, FRotator::ZeroRotator, Parameters);
	if (!LocalStage)
	{
		return false;
	}
	Stage = LocalStage;
	LocalStage->SetActorEnableCollision(false);
	USceneComponent* Root = NewObject<USceneComponent>(LocalStage, TEXT("HeroPreviewRoot"), RF_Transient);
	Root->SetMobility(EComponentMobility::Movable);
	LocalStage->SetRootComponent(Root);
	LocalStage->AddInstanceComponent(Root);
	Root->RegisterComponent();
	LocalStage->SetActorLocation(StageLocation);

	USkeletalMeshComponent* Model = AddHeroPreviewComponent<USkeletalMeshComponent>(*LocalStage, *Root, TEXT("PreviewCharacter"));
	ConfigureHeroPreviewMesh(*Model);
	Model->RegisterComponent();
	// An off-screen, manually posed mesh must still produce fresh bone matrices.
	Model->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Model->SetComponentTickEnabled(false);
	Character = Model;

	UStaticMeshComponent* Held = AddHeroPreviewComponent<UStaticMeshComponent>(*LocalStage, *Root, TEXT("PreviewWeapon"));
	ConfigureHeroPreviewMesh(*Held);
	Held->RegisterComponent();
	Weapon = Held;

	USceneCaptureComponent2D* Camera = AddHeroPreviewComponent<USceneCaptureComponent2D>(*LocalStage, *Root, TEXT("PreviewCapture"));
	Camera->SetRelativeLocation(FVector(230.0, 110.0, 83.0));
	Camera->SetRelativeRotation((FVector(0.0, 0.0, 66.0) - Camera->GetRelativeLocation()).Rotation());
	Camera->FOVAngle = 34.f;
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Camera->CaptureSource = SCS_FinalColorLDR;
	Camera->bCaptureEveryFrame = false;
	Camera->bCaptureOnMovement = false;
	Camera->ShowFlags.SetMotionBlur(false);
	Camera->ShowFlags.SetTemporalAA(false);
	Camera->ShowFlags.SetLocalExposure(false);
	Camera->ShowFlags.SetScreenSpaceReflections(false);
	Camera->ShowFlags.SetAtmosphere(false);
	Camera->ShowFlags.SetFog(false);
	Camera->PostProcessBlendWeight = 1.f;
	FPostProcessSettings& PostProcess = Camera->PostProcessSettings;
	PostProcess.bOverride_AutoExposureMethod = true;
	PostProcess.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	PostProcess.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PostProcess.AutoExposureApplyPhysicalCameraExposure = false;
	PostProcess.bOverride_AutoExposureBias = true;
	PostProcess.AutoExposureBias = -0.10f;
	PostProcess.bOverride_VignetteIntensity = true;
	PostProcess.VignetteIntensity = 0.32f;
	Camera->ShowOnlyActors.Add(LocalStage);
	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(Camera, NAME_None, RF_Transient);
	Target->RenderTargetFormat = RTF_RGBA8;
	Target->ClearColor = FLinearColor(0.008f, 0.020f, 0.032f, 1.0f);
	const int32 Resolution = bTouchLayout ? 320 : 512;
	Target->InitAutoFormat(Resolution, Resolution);
	Camera->TextureTarget = Target;
	Camera->RegisterComponent();
	Capture = Camera;
	PreviewBrush.SetResourceObject(Target);

	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Art/M_WS2Color.M_WS2Color"), nullptr, LOAD_NoWarn))
	{
		AddHeroPreviewSurface(*LocalStage, *Root, TEXT("PreviewBackWall"),
			LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"), nullptr, LOAD_NoWarn), *Material,
			FTransform(FRotator(0.0, 26.0, 0.0), FVector(-110.0, -51.0, 66.0), FVector(0.03, 3.6, 3.6)),
			FLinearColor(0.032f, 0.068f, 0.09f));
		AddHeroPreviewSurface(*LocalStage, *Root, TEXT("PreviewPedestal"),
			LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), nullptr, LOAD_NoWarn), *Material,
			FTransform(FRotator::ZeroRotator, FVector(0.0, 0.0, -5.0), FVector(0.76, 0.76, 0.075)),
			FLinearColor(0.038f, 0.11f, 0.14f));
	}
	AddHeroPreviewLight(*LocalStage, *Root, TEXT("PreviewKey"), FVector(145.0, 45.0, 160.0), FLinearColor(1.0f, 0.92f, 0.84f), 17.f);
	AddHeroPreviewLight(*LocalStage, *Root, TEXT("PreviewFill"), FVector(110.0, -100.0, 115.0), FLinearColor(0.78f, 0.90f, 1.0f), 10.f);
	AddHeroPreviewLight(*LocalStage, *Root, TEXT("PreviewRim"), FVector(-90.0, 75.0, 145.0), FLinearColor(0.44f, 0.89f, 1.0f), 11.f);
	return true;
}

bool SWS2HeroPreview::ShowHero(const FString& Id)
{
	USkeletalMeshComponent* Model = Character.Get();
	UStaticMeshComponent* Held = Weapon.Get();
	if (!Model || !Held)
	{
		return false;
	}
	const WS2::FDatabase& Database = WS2::FDatabase::Get();
	const WS2::FHeroDef* Hero = Database.FindHero(Id);
	if (!Hero)
	{
		return false;
	}
	const FString Name = Id == TEXT("leonidas") ? TEXT("Leonidas") : Id == TEXT("sebbo") ? TEXT("Sebastian") :
		Id == TEXT("sylvia") ? TEXT("Sylvia") : Id;
	const FString Package = FString::Printf(TEXT("SK_%s"), *Name);
	const FString LegacyRoot = TEXT("/Game/Art/Invasion");
	FString Folder = FString::Printf(TEXT("%s/Meshy/%s"), *LegacyRoot, *Name);
	USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *Folder, *Package, *Package), nullptr, LOAD_NoWarn);
	if (!Mesh)
	{
		Folder = LegacyRoot;
		Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *Folder, *Package, *Package), nullptr, LOAD_NoWarn);
	}
	if (!Mesh)
	{
		Model->SetVisibility(false);
		Held->SetVisibility(false);
		return false;
	}
	const FBoxSphereBounds Bounds = Mesh->GetImportedBounds();
	const double Height = Id == TEXT("leonidas") ? 109.0 : Id == TEXT("sebbo") ? 133.0 : 126.0;
	const double Scale = Height / FMath::Max(1.0, Bounds.BoxExtent.Z * 2.0);
	Model->SetAnimInstanceClass(nullptr);
	Model->SetSkeletalMeshAsset(Mesh);
	ApplyMeshyHeroMaterial(*Model);
	ModelForwardYaw = GetModelForwardYaw(*Mesh);
	if (USceneCaptureComponent2D* Camera = Capture.Get())
	{
		const FVector OrbitDirection = FVector(230.f, 110.f, 0.f).GetSafeNormal();
		const double Distance = Height * 0.60 / FMath::Tan(FMath::DegreesToRadians(Camera->FOVAngle * 0.5f));
		const FVector Position = OrbitDirection * Distance + FVector(0.0, 0.0, Height * 0.65);
		Camera->SetRelativeLocation(Position);
		Camera->SetRelativeRotation((FVector(0.0, 0.0, Height * 0.51) - Position).Rotation());
	}
	Model->SetRelativeScale3D(FVector(Scale));
	Model->SetRelativeLocation(FVector(-Bounds.Origin.X, -Bounds.Origin.Y, Bounds.BoxExtent.Z - Bounds.Origin.Z) * Scale);
	Model->SetVisibility(true);
	if (UAnimSequence* Timeline = LoadObject<UAnimSequence>(nullptr,
		*FString::Printf(TEXT("%s/%s_Anim.%s_Anim"), *Folder, *Package, *Package), nullptr, LOAD_NoWarn))
	{
		Model->PlayAnimation(Timeline, false);
		Model->SetPlayRate(0.f);
	}
	GripBone = Model->DoesSocketExist(GripSocket) ? GripSocket : MeshyHand;

	const FString StartWeapon = Hero->StartWeapon.IsEmpty() ? TEXT("pistol") : Hero->StartWeapon;
	const WS2::FWeaponDef* Def = Database.FindWeapon(StartWeapon);
	const EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(StartWeapon, Def ? Def->Kind : FString(),
		Def && !Def->Tiers.IsEmpty() ? Def->Tiers[0].Element : FString());
	const FString WeaponPath = WS2WeaponVisual::StarterMeshPath(WS2WeaponVisual::ModelId(StartWeapon, Style));
	Held->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *WeaponPath, nullptr, LOAD_NoWarn));
	Held->SetVisibility(Held->GetStaticMesh() && Model->DoesSocketExist(GripBone));
	WS2PackageTrace::Write(FString::Printf(TEXT("HERO PREVIEW hero=%s mesh=%s weapon=%s grip=%s visible=%d material=%s forwardYaw=%.1f"),
		*Id, *GetPathNameSafe(Mesh), *GetPathNameSafe(Held->GetStaticMesh()), *GripBone.ToString(), Held->IsVisible() ? 1 : 0,
		*GetPathNameSafe(Model->GetMaterial(0)), ModelForwardYaw));
	return true;
}

void SWS2HeroPreview::UpdatePose(float Seconds)
{
	USkeletalMeshComponent* Model = Character.Get();
	UStaticMeshComponent* Held = Weapon.Get();
	USceneCaptureComponent2D* Camera = Capture.Get();
	if (!Model || !Held || !Camera)
	{
		return;
	}
	const double CameraYaw = Camera->GetRelativeLocation().Rotation().Yaw;
	const double FacingYaw = CameraYaw - 18.0 + 8.0 * FMath::Sin(Seconds * 0.68f);
	Model->SetRelativeRotation(FRotator(0.0, FacingYaw - ModelForwardYaw, 0.0));
	Model->SetPosition(FMath::Fmod(Seconds * 0.72f, 23.f / 24.f), false);
	Model->RefreshBoneTransforms();
	if (Held->IsVisible())
	{
		Held->SetWorldLocationAndRotation(Model->GetSocketLocation(GripBone), FRotator(0.0, FacingYaw - 30.0, 0.0));
	}
	Camera->CaptureSceneDeferred();
}

void SWS2HeroPreview::Tick(const FGeometry& AllottedGeometry, double CurrentTime, float DeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, CurrentTime, DeltaTime);
	if (CurrentTime < NextCaptureTime || AllottedGeometry.GetLocalSize().IsNearlyZero())
	{
		return;
	}
	NextCaptureTime = CurrentTime + (bTouchLayout ? 1.0 / 12.0 : 1.0 / 18.0);
	if (!bStageAttempted)
	{
		bStageAttempted = true;
		CreateStage();
	}
	if (!Stage.IsValid())
	{
		return;
	}
	const FString Selected = HeroId.Get(FString());
	if (Selected != ActiveHero)
	{
		ActiveHero = Selected;
		bHasModel = ShowHero(Selected);
		SelectedAt = CurrentTime;
	}
	if (bHasModel)
	{
		UpdatePose(static_cast<float>(CurrentTime - SelectedAt));
	}
}

int32 SWS2HeroPreview::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (bHasModel && Capture.IsValid())
	{
		// Final-color captures do not guarantee useful alpha on every renderer.
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(),
			&PreviewBrush, ESlateDrawEffect::NoBlending, FLinearColor::White);
		return LayerId;
	}
	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}
