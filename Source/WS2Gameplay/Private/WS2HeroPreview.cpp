#include "WS2HeroPreview.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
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
#include "HAL/IConsoleManager.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "WS2CharacterMotion.h"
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
	constexpr float IdleClipEnd = 23.f / 24.f;
	constexpr float IdlePlayRate = 0.72f;
	constexpr float RunClipStart = 25.f / 24.f;
	constexpr float RunClipEnd = 48.f / 24.f;
	constexpr float WeaponActionStart = 50.f / 24.f;
	constexpr float WeaponActionEnd = 73.f / 24.f;
	constexpr float WeaponContactAt = (WeaponActionEnd - WeaponActionStart) * 0.42f;
	constexpr float RunInSeconds = 0.60f;
	constexpr float RunLeanPitch = -7.f;
	constexpr float HenryPreviewHeight = 58.6f;
	constexpr float HenryPreviewSide = 40.f;

	bool UsePreviewWeaponLighting()
	{
#if PLATFORM_ANDROID
		const TConsoleVariableData<int32>* LocalLights =
			IConsoleManager::Get().FindTConsoleVariableDataInt(TEXT("r.Mobile.Forward.EnableLocalLights"));
		return LocalLights && LocalLights->GetValueOnGameThread() != 0;
#else
		return true;
#endif
	}

	double GetModelForwardYaw(const USkeletalMesh& Mesh)
	{
		const FReferenceSkeleton& Ref = Mesh.GetRefSkeleton();
		const int32 Foot = Ref.FindBoneIndex(FName(TEXT("RightFoot"))) != INDEX_NONE
			? Ref.FindBoneIndex(FName(TEXT("RightFoot"))) : Ref.FindBoneIndex(FName(TEXT("foot_r")));
		const int32 Toe = Ref.FindBoneIndex(FName(TEXT("RightToeBase"))) != INDEX_NONE
			? Ref.FindBoneIndex(FName(TEXT("RightToeBase"))) : Ref.FindBoneIndex(FName(TEXT("ball_r")));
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

	UStaticMeshComponent* AddHeroPreviewSurface(AActor& Actor, USceneComponent& Parent, const TCHAR* Name,
		UStaticMesh* Mesh, UMaterialInterface& Material, const FTransform& Transform, const FLinearColor& Color)
	{
		if (!Mesh)
		{
			return nullptr;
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
		return Surface;
	}

	void AddHeroPreviewLight(AActor& Actor, USceneComponent& Parent, const TCHAR* Name,
		const FVector& Position, const FLinearColor& Color, float Intensity)
	{
		UPointLightComponent* Light = AddHeroPreviewComponent<UPointLightComponent>(Actor, Parent, Name);
		Light->SetRelativeLocation(Position);
		Light->SetCastShadows(false);
		Light->SetLightingChannels(true, true, false);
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
	const float Size = bTouchLayout ? 320.f : 412.f;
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
			.Font_Lambda([bTouch = bTouchLayout] { return WS2InterfaceStyle::Font(bTouch ? 24.f : 12.f, false); })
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

FReply SWS2HeroPreview::OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
	bDragging = true;
	DragPointerIndex = Event.GetPointerIndex();
	LastPointerPosition = Event.GetScreenSpacePosition();
	return FReply::Handled().CaptureMouse(AsShared());
}

FReply SWS2HeroPreview::OnMouseMove(const FGeometry&, const FPointerEvent& Event)
{
	if (!bDragging || DragPointerIndex != static_cast<int32>(Event.GetPointerIndex())) { return FReply::Unhandled(); }
	const FVector2D Position = Event.GetScreenSpacePosition();
	UserYaw = FMath::UnwindDegrees(UserYaw + (Position.X - LastPointerPosition.X) * 0.6);
	LastPointerPosition = Position;
	return FReply::Handled();
}

FReply SWS2HeroPreview::OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event)
{
	if (!bDragging || Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
	bDragging = false;
	DragPointerIndex = INDEX_NONE;
	return FReply::Handled().ReleaseMouseCapture();
}

FReply SWS2HeroPreview::OnTouchStarted(const FGeometry&, const FPointerEvent& Event)
{
	if (bDragging) { return FReply::Unhandled(); }
	bDragging = true;
	DragPointerIndex = Event.GetPointerIndex();
	LastPointerPosition = Event.GetScreenSpacePosition();
	return FReply::Handled().CaptureMouse(AsShared());
}

FReply SWS2HeroPreview::OnTouchMoved(const FGeometry& Geometry, const FPointerEvent& Event)
{
	return OnMouseMove(Geometry, Event);
}

FReply SWS2HeroPreview::OnTouchEnded(const FGeometry&, const FPointerEvent& Event)
{
	if (!bDragging || DragPointerIndex != static_cast<int32>(Event.GetPointerIndex())) { return FReply::Unhandled(); }
	bDragging = false;
	DragPointerIndex = INDEX_NONE;
	return FReply::Handled().ReleaseMouseCapture();
}

void SWS2HeroPreview::OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	bDragging = false;
	DragPointerIndex = INDEX_NONE;
	SCompoundWidget::OnMouseCaptureLost(CaptureLostEvent);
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

	UStaticMeshComponent* Static = AddHeroPreviewComponent<UStaticMeshComponent>(*LocalStage, *Root, TEXT("PreviewStaticCharacter"));
	ConfigureHeroPreviewMesh(*Static);
	Static->SetVisibility(false);
	Static->RegisterComponent();
	StaticCharacter = Static;

	UStaticMeshComponent* Held = AddHeroPreviewComponent<UStaticMeshComponent>(*LocalStage, *Root, TEXT("PreviewWeapon"));
	ConfigureHeroPreviewMesh(*Held);
	// The arena sun uses channel zero, even when the preview capture hides its geometry.
	const bool bPreviewWeaponLighting = UsePreviewWeaponLighting();
	Held->SetLightingChannels(!bPreviewWeaponLighting, bPreviewWeaponLighting, false);
	Held->RegisterComponent();
	Weapon = Held;

	USkeletalMeshComponent* Dog = AddHeroPreviewComponent<USkeletalMeshComponent>(*LocalStage, *Root, TEXT("PreviewHenry"));
	ConfigureHeroPreviewMesh(*Dog);
	Dog->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Dog->SetComponentTickEnabled(false);
	Dog->SetVisibility(false);
	Dog->RegisterComponent();
	Companion = Dog;
	WS2PackageTrace::Write(FString::Printf(TEXT("HERO PREVIEW LIGHTING weaponChannel=%d"), bPreviewWeaponLighting ? 1 : 0));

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
	PostProcess.AutoExposureBias = -0.60f;
	PostProcess.bOverride_BloomIntensity = true;
	PostProcess.BloomIntensity = 0.f;
	PostProcess.bOverride_VignetteIntensity = true;
	PostProcess.VignetteIntensity = 0.32f;
	Camera->ShowOnlyActors.Add(LocalStage);
	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(Camera, NAME_None, RF_Transient);
	Target->RenderTargetFormat = RTF_RGBA8;
	Target->ClearColor = FLinearColor(0.008f, 0.020f, 0.032f, 1.0f);
	const int32 Resolution = bTouchLayout ? 384 : 512;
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
		Pedestal = AddHeroPreviewSurface(*LocalStage, *Root, TEXT("PreviewPedestal"),
			LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), nullptr, LOAD_NoWarn), *Material,
			FTransform(FRotator::ZeroRotator, FVector(0.0, 0.0, -5.0), FVector(0.76, 0.76, 0.075)),
			FLinearColor(0.038f, 0.11f, 0.14f));
	}
	AddHeroPreviewLight(*LocalStage, *Root, TEXT("PreviewKey"), FVector(145.0, 45.0, 160.0), FLinearColor(1.0f, 0.92f, 0.84f), 8.f);
	AddHeroPreviewLight(*LocalStage, *Root, TEXT("PreviewFill"), FVector(110.0, -100.0, 115.0), FLinearColor(0.78f, 0.90f, 1.0f), 4.5f);
	AddHeroPreviewLight(*LocalStage, *Root, TEXT("PreviewRim"), FVector(-90.0, 75.0, 145.0), FLinearColor(0.44f, 0.89f, 1.0f), 5.f);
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
	USkeletalMeshComponent* Dog = Companion.Get();
	if (Dog)
	{
		Dog->SetVisibility(false);
		Dog->SetAnimInstanceClass(nullptr);
	}
	bHasCompanion = false;
	CompanionIdleLength = 0.f;
	CompanionForwardYaw = 0.0;
	if (UStaticMeshComponent* Stand = Pedestal.Get())
	{
		Stand->SetRelativeLocation(FVector(0.0, 0.0, -5.0));
		Stand->SetRelativeScale3D(FVector(0.76, 0.76, 0.075));
	}
	// David ships as a static Meshy mesh. The preview shows it with the same
	// stage, height and camera as the rigged cast, without a held weapon.
	if (Id == TEXT("david"))
	{
		if (UStaticMeshComponent* Static = StaticCharacter.Get())
		{
			if (UStaticMesh* StaticMesh = LoadObject<UStaticMesh>(nullptr,
				TEXT("/Game/Art/Invasion/Meshy/David/SM_David.SM_David"), nullptr, LOAD_NoWarn))
			{
				Model->SetVisibility(false);
				Held->SetVisibility(false);
				const FBoxSphereBounds Bounds = StaticMesh->GetBounds();
				const double Height = 126.0;
				const double Scale = Height / FMath::Max(1.0, Bounds.BoxExtent.Z * 2.0);
				Static->SetStaticMesh(StaticMesh);
				Static->SetForcedLodModel(1);
				Static->SetRelativeScale3D(FVector(Scale));
				ModelBaseLocation = FVector(-Bounds.Origin.X, -Bounds.Origin.Y,
					Bounds.BoxExtent.Z - Bounds.Origin.Z) * Scale;
				Static->SetRelativeLocation(ModelBaseLocation);
				Static->SetRelativeRotation(FRotator(0.0, 0.0, 0.0));
				Static->SetVisibility(true);
				if (USceneCaptureComponent2D* Camera = Capture.Get())
				{
					const FVector OrbitDirection = FVector(230.f, 110.f, 0.f).GetSafeNormal();
					const double Distance = Height * 0.60 / FMath::Tan(FMath::DegreesToRadians(Camera->FOVAngle * 0.5f));
					const FVector Position = OrbitDirection * Distance + FVector(0.0, 0.0, Height * 0.65);
					Camera->SetRelativeLocation(Position);
					Camera->SetRelativeRotation((FVector(0.0, 0.0, Height * 0.51) - Position).Rotation());
				}
				PreviewTimelineLength = 0.f;
				bShowWeaponAction = false;
				MotionTraceSamples = 0;
				bSeparateClips = false;
				bStaticHero = true;
				SeparateIdleClip.Reset();
				SeparateWalkClip.Reset();
				SeparateRunClip.Reset();
				MissingHint = FText::GetEmpty();
				MissingTint = FLinearColor::White;
				WS2PackageTrace::Write(FString::Printf(
					TEXT("HERO PREVIEW hero=%s mesh=%s weapon=none grip=none visible=1 material=%s forwardYaw=0.0 static=1"),
					*Id, *GetNameSafe(StaticMesh), *GetNameSafe(Static->GetMaterial(0))));
				return true;
			}
		}
	}
	if (UStaticMeshComponent* Static = StaticCharacter.Get())
	{
		Static->SetVisibility(false);
	}
	bStaticHero = false;
	const bool bAkanusak = Id == TEXT("akanusak");
	// Mod figures carry a rig alias so the preview and the arena use the same body.
	const FString Name = !Hero->Rig.IsEmpty() ? Hero->Rig : bAkanusak ? TEXT("Akanusak")
		: Id == TEXT("leonidas") ? TEXT("Leonidas") : Id == TEXT("sebbo") ? TEXT("Sebastian") :
		Id == TEXT("sylvia") ? TEXT("Sylvia") : Id == TEXT("jasmin") ? TEXT("Jasmin") : Id == TEXT("ulrike") ? TEXT("Ulrike") :
		Id == TEXT("bollwerk") ? TEXT("GROXS") : Id;
	const FString Package = FString::Printf(TEXT("SK_%s"), *Name);
	const FString LegacyRoot = TEXT("/Game/Art/Invasion");
	FString Folder = bAkanusak ? TEXT("/Game/Beta2/Akanusak") : FString::Printf(TEXT("%s/Meshy/%s"), *LegacyRoot, *Name);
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
		const FLinearColor HeroTint = !Hero->Color.IsEmpty()
			? FLinearColor(FColor::FromHex(Hero->Color)) : FLinearColor(0.10f, 0.30f, 0.37f);
		MissingTint = FLinearColor(HeroTint.R * 0.28f, HeroTint.G * 0.28f, HeroTint.B * 0.28f, 0.85f);
		MissingHint = FText::FromString(FString::Printf(TEXT("%s - Vorschau folgt"), *Hero->Name));
		return false;
	}
	const FBoxSphereBounds Bounds = Mesh->GetImportedBounds();
	const double Height = bAkanusak || Name == TEXT("Leonidas") ? 109.0 : Name == TEXT("Sebastian") ? 133.0
		: Name == TEXT("Ulrike") ? 120.0 : Name == TEXT("GROXS") ? 148.0 : 126.0;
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
	ModelBaseLocation = FVector(-Bounds.Origin.X, -Bounds.Origin.Y, Bounds.BoxExtent.Z - Bounds.Origin.Z) * Scale;
	Model->SetRelativeLocation(ModelBaseLocation);
	Model->SetVisibility(true);
	PreviewTimelineLength = 0.f;
	bShowWeaponAction = false;
	MotionTraceSamples = 0;
	bSeparateClips = false;
	SeparateIdleClip.Reset();
	SeparateWalkClip.Reset();
	SeparateRunClip.Reset();
	if (UAnimSequence* Timeline = LoadObject<UAnimSequence>(nullptr,
		*FString::Printf(TEXT("%s/%s_Anim.%s_Anim"), *Folder, *Package, *Package), nullptr, LOAD_NoWarn))
	{
		PreviewTimelineLength = Timeline->GetPlayLength();
		Model->SetAnimInstanceClass(nullptr);
		Model->PlayAnimation(Timeline, false);
		Model->SetPlayRate(0.f);
	}
	else if (Id == TEXT("jasmin") || Id == TEXT("ulrike"))
	{
		auto LoadSeparate = [&Folder, &Package](const TCHAR* Suffix)
		{
			const FString Asset = FString::Printf(TEXT("%s_%s"), *Package, Suffix);
			return LoadObject<UAnimSequence>(nullptr,
				*FString::Printf(TEXT("%s/%s.%s"), *Folder, *Asset, *Asset), nullptr, LOAD_NoWarn);
		};
		SeparateIdleClip = LoadSeparate(TEXT("Idle"));
		SeparateWalkClip = LoadSeparate(TEXT("Walk"));
		SeparateRunClip = LoadSeparate(TEXT("Run"));
		bSeparateClips = SeparateIdleClip.IsValid() && SeparateRunClip.IsValid();
		if (bSeparateClips)
		{
			Model->SetAnimInstanceClass(UAnimSingleNodeInstance::StaticClass());
			Model->PlayAnimation(SeparateRunClip.Get(), true);
			Model->SetPlayRate(1.f);
		}
	}
	GripBone = Model->DoesSocketExist(GripSocket) ? GripSocket
		: (Model->GetBoneIndex(FName(TEXT("hand_r"))) != INDEX_NONE ? FName(TEXT("hand_r")) : MeshyHand);

	WeaponId = Hero->StartWeapon.IsEmpty() ? TEXT("pistol") : Hero->StartWeapon;
	const WS2::FWeaponDef* Def = Database.FindWeapon(WeaponId);
	WeaponStyle = WS2WeaponVisual::StyleFor(WeaponId, Def ? Def->Kind : FString(),
		Def && !Def->Tiers.IsEmpty() ? Def->Tiers[0].Element : FString());
	bMeleeWeapon = Def && Def->Kind == TEXT("melee");
	const FString WeaponPath = WS2WeaponVisual::StarterMeshPath(WS2WeaponVisual::ModelId(WeaponId, WeaponStyle));
	Held->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *WeaponPath, nullptr, LOAD_NoWarn));
	Held->SetVisibility(Held->GetStaticMesh() &&
		(Model->DoesSocketExist(GripBone) || Model->GetBoneIndex(GripBone) != INDEX_NONE));
	if (Id == TEXT("jasmin") && Dog)
	{
		USkeletalMesh* HenryMesh = LoadObject<USkeletalMesh>(nullptr,
			TEXT("/Game/Art/Invasion/Meshy/Henry/SK_Henry.SK_Henry"), nullptr, LOAD_NoWarn);
		if (HenryMesh)
		{
			Dog->SetAnimInstanceClass(nullptr);
			Dog->SetSkeletalMeshAsset(HenryMesh);
			ApplyHenryFurMaterial(*Dog);
			const FBoxSphereBounds HenryBounds = HenryMesh->GetImportedBounds();
			const double HenryScale = HenryPreviewHeight / FMath::Max(1.0, HenryBounds.BoxExtent.Z * 2.0);
			CompanionBaseLocation = FVector(-HenryBounds.Origin.X, -HenryBounds.Origin.Y,
				HenryBounds.BoxExtent.Z - HenryBounds.Origin.Z) * HenryScale;
			Dog->SetRelativeScale3D(FVector(HenryScale));
			Dog->RefreshBoneTransforms();
			const int32 HeadBone = Dog->GetBoneIndex(TEXT("head"));
			const int32 HipsBone = Dog->GetBoneIndex(TEXT("hips"));
			if (HeadBone != INDEX_NONE && HipsBone != INDEX_NONE)
			{
				const FVector HeadDir = Dog->GetBoneLocation(FName(TEXT("head")), EBoneSpaces::ComponentSpace)
					- Dog->GetBoneLocation(FName(TEXT("hips")), EBoneSpaces::ComponentSpace);
				if (!HeadDir.IsNearlyZero())
				{
					CompanionForwardYaw = -FMath::RadiansToDegrees(FMath::Atan2(HeadDir.Y, HeadDir.X));
				}
			}
			if (UAnimSequence* IdleClip = LoadObject<UAnimSequence>(nullptr,
				TEXT("/Game/Art/Invasion/Meshy/Henry/SK_Henry_Idle.SK_Henry_Idle"), nullptr, LOAD_NoWarn))
			{
				CompanionIdleLength = IdleClip->GetPlayLength();
				Dog->SetAnimInstanceClass(UAnimSingleNodeInstance::StaticClass());
				Dog->PlayAnimation(IdleClip, true);
				Dog->SetPlayRate(1.f);
				Dog->SetPosition(0.f, false);
			}
			if (UStaticMeshComponent* Stand = Pedestal.Get())
			{
				Stand->SetRelativeScale3D(FVector(1.05, 1.05, 0.075));
			}
			Dog->SetVisibility(true);
			bHasCompanion = true;
		}
	}
	bShowWeaponAction = Held->IsVisible() && PreviewTimelineLength >= WeaponActionEnd;
	WS2PackageTrace::Write(FString::Printf(TEXT("HERO PREVIEW hero=%s mesh=%s weapon=%s grip=%s visible=%d material=%s forwardYaw=%.1f"),
		*Id, *GetPathNameSafe(Mesh), *GetPathNameSafe(Held->GetStaticMesh()), *GripBone.ToString(), Held->IsVisible() ? 1 : 0,
		*GetPathNameSafe(Model->GetMaterial(0)), ModelForwardYaw));
	if (bHasCompanion && Dog)
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("HERO PREVIEW HENRY hero=%s mesh=%s visible=1 fur=brown material=%s idle=%.3f"),
			*Id, *GetPathNameSafe(Dog->GetSkeletalMeshAsset()), *GetPathNameSafe(Dog->GetMaterial(0)), CompanionIdleLength));
	}
	MissingHint = FText::GetEmpty();
	MissingTint = FLinearColor::White;
	return true;
}

void SWS2HeroPreview::UpdatePose(float Seconds)
{
	USkeletalMeshComponent* Model = Character.Get();
	UStaticMeshComponent* Held = Weapon.Get();
	USceneCaptureComponent2D* Camera = Capture.Get();
	if (bStaticHero)
	{
		UStaticMeshComponent* Static = StaticCharacter.Get();
		if (!Static || !Static->IsVisible() || !Camera)
		{
			return;
		}
		const double CameraYaw = Camera->GetRelativeLocation().Rotation().Yaw;
		const double FacingYaw = CameraYaw - 18.0 + UserYaw;
		// Static heroes (no skeleton) get the same idle-run-idle rhythm as the
		// rigged cast through a full-body procedural run cycle: footfall bounce,
		// forward lean, lateral sway and a small roll. No more frozen statue.
		const double Loop = 5.4;
		const double T = FMath::Fmod(Seconds, Loop);
		const bool bRun = T >= 1.8 && T < 4.8;
		const float RunPhase = bRun ? FMath::Fmod(static_cast<float>(T - 1.8) * 2.6f, 1.f) : 0.f;
		const float Lift = bRun
			? WS2CharacterMotion::FootfallLift(RunPhase) * 2.4f
			: 0.7f * FMath::Sin(static_cast<float>(Seconds) * 1.25f);
		const float Sway = bRun ? WS2CharacterMotion::BodySway(RunPhase) * 1.1f : 0.f;
		const float Lean = bRun ? -7.0f : 0.f;
		const double SwayRadians = FMath::DegreesToRadians(FacingYaw);
		const FVector Lateral(-FMath::Sin(SwayRadians), FMath::Cos(SwayRadians), 0.0);
		const double RunYawSway = bRun ? WS2CharacterMotion::BodySway(RunPhase) * 3.0 : 0.0;
		const double Roll = bRun ? 2.8 * FMath::Sin(RunPhase * UE_TWO_PI) : 0.0;
		Static->SetRelativeLocation(ModelBaseLocation + Lateral * Sway + FVector(0.0, 0.0, Lift));
		Static->SetRelativeRotation(FRotator(Lean, FacingYaw + 5.0 * FMath::Sin(Seconds * 0.68f) + RunYawSway, Roll));
		Camera->CaptureSceneDeferred();
		return;
	}
	if (!Model || !Held || !Camera)
	{
		return;
	}
	const double CameraYaw = Camera->GetRelativeLocation().Rotation().Yaw;
	const double FacingYaw = CameraYaw - 18.0 + UserYaw + 8.0 * FMath::Sin(Seconds * 0.68f);
	bool bWeaponAction = false;
	bool bRun = false;
	float RunPhase = 0.f;
	WS2WeaponVisual::FAttackPose WeaponPose;
	if (PreviewTimelineLength > UE_SMALL_NUMBER)
	{
		const float IdleLength = FMath::Min(IdleClipEnd, PreviewTimelineLength);
		const float IdleSeconds = 2.f * IdleLength / IdlePlayRate;
		const bool bCanRun = PreviewTimelineLength >= RunClipEnd - UE_SMALL_NUMBER;
		const float RunSeconds = bCanRun ? (RunClipEnd - RunClipStart) / WS2CharacterMotion::BaseRunPlayRate : 0.f;
		const float ActionSeconds = bShowWeaponAction ? WeaponActionEnd - WeaponActionStart : 0.f;
		const float LoopTotal = IdleSeconds + RunSeconds + ActionSeconds;
		const float RunIn = bCanRun ? RunInSeconds : 0.f;
		float PoseTime = 0.f;

		if (bCanRun && Seconds < RunIn)
		{
			bRun = true;
			RunPhase = FMath::Fmod(Seconds * WS2CharacterMotion::BaseRunPlayRate, RunClipEnd - RunClipStart) / (RunClipEnd - RunClipStart);
			PoseTime = RunClipStart + FMath::Min(Seconds * WS2CharacterMotion::BaseRunPlayRate, RunClipEnd - RunClipStart - 0.001f);
		}
		else
		{
			const float LoopSeconds = LoopTotal > UE_SMALL_NUMBER
				? FMath::Fmod(Seconds - RunIn, LoopTotal) : 0.f;
			if (LoopSeconds < IdleSeconds)
			{
				PoseTime = FMath::Fmod(LoopSeconds * IdlePlayRate, IdleLength);
			}
			else if (bCanRun && LoopSeconds < IdleSeconds + RunSeconds)
			{
				const float RunElapsed = LoopSeconds - IdleSeconds;
				bRun = true;
				RunPhase = FMath::Fmod(RunElapsed * WS2CharacterMotion::BaseRunPlayRate, RunClipEnd - RunClipStart) / (RunClipEnd - RunClipStart);
				PoseTime = RunClipStart + FMath::Min(RunElapsed * WS2CharacterMotion::BaseRunPlayRate, RunClipEnd - RunClipStart - 0.001f);
			}
			else if (bShowWeaponAction)
			{
				bWeaponAction = true;
				const float ActionElapsed = LoopSeconds - IdleSeconds - RunSeconds;
				PoseTime = FMath::Min(WeaponActionStart + ActionElapsed, WeaponActionEnd);
				// Play the gameplay response when the raised arm reaches the contact pose.
				const float Age = ActionElapsed - WeaponContactAt;
				const float WindupSeconds = WeaponId == TEXT("dart") ? WS2WeaponVisual::DartWindupSeconds : 0.f;
				if (Age >= -WindupSeconds)
				{
					WeaponPose = WS2WeaponVisual::AttackPose(WeaponId, WeaponStyle, bMeleeWeapon, Age);
				}
			}
			else
			{
				PoseTime = FMath::Fmod(FMath::Max(0.f, LoopSeconds - IdleSeconds - RunSeconds) * IdlePlayRate, IdleLength);
			}
		}

		const float Lift = bRun ? WS2CharacterMotion::FootfallLift(RunPhase) * 1.2f : 0.f;
		const float Sway = bRun ? WS2CharacterMotion::BodySway(RunPhase) * 0.55f : 0.f;
		const double SwayRadians = FMath::DegreesToRadians(FacingYaw);
		const FVector Lateral(-FMath::Sin(SwayRadians), FMath::Cos(SwayRadians), 0.0);
		Model->SetRelativeLocation(ModelBaseLocation + Lateral * Sway + FVector(0.0, 0.0, Lift));
		Model->SetPosition(PoseTime, false);
	}
	else
	{
		Model->SetRelativeLocation(ModelBaseLocation);
	}
	const double RunYawSway = bRun ? WS2CharacterMotion::BodySway(RunPhase) * 1.5 : 0.0;
	Model->SetRelativeRotation(FRotator(WeaponPose.BodyPitch + (bRun ? RunLeanPitch : 0.f),
		FacingYaw - ModelForwardYaw + RunYawSway, WeaponPose.BodyRoll));
	Model->RefreshBoneTransforms();
	if (USkeletalMeshComponent* Dog = Companion.Get())
	{
		if (bHasCompanion)
		{
			const FVector OrbitDirection = FVector(230.0, 110.0, 0.0).GetSafeNormal();
			const FVector ScreenRight = FVector::CrossProduct(FVector::UpVector, -OrbitDirection);
			Dog->SetRelativeLocation(CompanionBaseLocation + ScreenRight * HenryPreviewSide);
			Dog->SetRelativeRotation(FRotator(0.0, FacingYaw + CompanionForwardYaw, 0.0));
			if (CompanionIdleLength > UE_SMALL_NUMBER)
			{
				Dog->SetPosition(FMath::Fmod(FMath::Max(0.f, Seconds), CompanionIdleLength), false);
			}
			Dog->RefreshBoneTransforms();
		}
	}
	if (Held->IsVisible())
	{
		const FVector GripPosition = Model->GetSocketLocation(GripBone);
		const double AimYaw = FacingYaw - 30.0;
		Held->SetWorldLocationAndRotation(GripPosition, WS2WeaponVisual::HeldRotation(AimYaw, WeaponPose));
		static const bool bTraceMotion = FParse::Param(FCommandLine::Get(), TEXT("ws2heromotiontrace"));
		if (bTraceMotion && MotionTraceSamples < 96)
		{
			const FVector LocalGrip = Model->GetSocketTransform(GripBone, RTS_Component).GetLocation() * Model->GetComponentScale().Z;
			const FRotator Mounted = Held->GetComponentRotation();
			WS2PackageTrace::Write(FString::Printf(
				TEXT("HERO PREVIEW MOTION hero=%s sample=%d t=%.3f phase=%s clip=%.3f yaw=%.2f gripLocal=(%.3f,%.3f,%.3f) "
					"anchorError=%.4f weaponPitch=%.2f weaponYaw=%.2f weaponRoll=%.2f"),
				*ActiveHero, ++MotionTraceSamples, Seconds,
				bWeaponAction ? TEXT("weapon") : (bRun ? TEXT("run") : TEXT("idle")),
				Model->GetPosition(), FacingYaw, LocalGrip.X, LocalGrip.Y, LocalGrip.Z,
				FVector::Distance(GripPosition, Held->GetComponentLocation()), Mounted.Pitch,
				FMath::FindDeltaAngleDegrees(AimYaw, Mounted.Yaw), Mounted.Roll));
		}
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
	if (!MissingHint.IsEmpty())
	{
		if (const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
		{
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(),
				WhiteBrush, ESlateDrawEffect::None, MissingTint);
		}
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(),
			MissingHint.ToString(), FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), bTouchLayout ? 24 : 18),
			ESlateDrawEffect::NoPixelSnapping, FLinearColor::White);
		return LayerId + 1;
	}
	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}
