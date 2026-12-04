#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "WS2EnemyHealTypes.h"
#include "WS2PackageTrace.h"

namespace
{
	constexpr double ColorFaceZ = 184.0;
	constexpr double OutlineFaceZ = ColorFaceZ - 2.0;
	constexpr double BarDepth = 1.4;
	constexpr double ShotMargin = 32.0;
	constexpr int32 DenseShotMinEnemies = 100;
	const FLinearColor HealBlue = FLinearColor::FromSRGBColor(FColor(141, 172, 250));
	const FLinearColor HealOutline = FLinearColor::FromSRGBColor(FColor(23, 29, 53));

	struct FHealProjection
	{
		FVector Camera;
		TArray<FTransform>& Outline;
		TArray<FTransform>& Color;

		double ScaleAt(const FVector& Anchor, double FaceZ) const
		{
			return Camera.Z > FMath::Max(FaceZ, Anchor.Z) + 32.0
				? (Camera.Z - FaceZ) / (Camera.Z - Anchor.Z) : 1.0;
		}

		void Bar(TArray<FTransform>& Layer, const FVector& From, const FVector& To, double Width, double FaceZ) const
		{
			const FVector2D Eye(Camera.X, Camera.Y);
			const double ScaleA = ScaleAt(From, FaceZ);
			const double ScaleB = ScaleAt(To, FaceZ);
			// Project each original world anchor onto the raised face along its own viewing ray.
			const FVector2D A = Eye + (FVector2D(From.X, From.Y) - Eye) * ScaleA;
			const FVector2D B = Eye + (FVector2D(To.X, To.Y) - Eye) * ScaleB;
			const FVector2D Delta = B - A;
			const double Length = Delta.Size();
			if (Length < 0.1)
			{
				return;
			}
			const FVector2D Center = (A + B) * 0.5;
			const FRotator Rotation(0., FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X)), 0.);
			Layer.Emplace(Rotation, FVector(Center, FaceZ - BarDepth * 0.5),
				FVector(Length, Width * (ScaleA + ScaleB) * 0.5, BarDepth) * 0.01);
		}

		void Stroke(const FVector& From, const FVector& To, double Width) const
		{
			Bar(Outline, From, To, Width + 2.7, OutlineFaceZ);
			Bar(Color, From, To, Width, ColorFaceZ);
		}

		void Plus(const FVector& Center, double HalfSize, double Width) const
		{
			const FVector Across(HalfSize, 0., 0.);
			const FVector Up(0., HalfSize, 0.);
			Stroke(Center - Across, Center + Across, Width);
			Stroke(Center - Up, Center + Up, Width);
		}
	};

	void DrawSource(const FHealProjection& Projection, const FVector& Source, double Progress, double Strength)
	{
		const double Radius = FMath::Lerp(22.0, 31.0, Progress);
		const double Hook = 9.0;
		for (const double X : { -1.0, 1.0 })
		{
			for (const double Y : { -1.0, 1.0 })
			{
				const FVector Corner = Source + FVector(X * Radius, Y * Radius, 0.);
				Projection.Stroke(Corner - FVector(X * Hook, 0., 0.), Corner, 3.9 * Strength);
				Projection.Stroke(Corner, Corner - FVector(0., Y * Hook, 0.), 3.9 * Strength);
			}
		}
		Projection.Plus(Source, 6.0, 3.5 * Strength);
	}

	void DrawLink(const FHealProjection& Projection, const FVector& Source, const FVector& Target,
		double Progress, double Strength)
	{
		const double Travel = FMath::Lerp(-0.02, 0.045, Progress);
		Projection.Stroke(Source, FMath::Lerp(Source, Target, 0.22), 4.2 * Strength);
		Projection.Stroke(FMath::Lerp(Source, Target, 0.34 + Travel),
			FMath::Lerp(Source, Target, 0.59 + Travel), 3.2 * Strength);
		Projection.Stroke(FMath::Lerp(Source, Target, 0.76), Target, 2.6 * Strength);
		Projection.Plus(Target, 7.0, 4.2 * Strength);
	}

	UInstancedStaticMeshComponent* CreateHealLayer(AActor& Owner, USceneComponent* Parent,
		UStaticMesh& Cube, UMaterialInterface& Material, const TCHAR* Name, const FLinearColor& Tint)
	{
		UInstancedStaticMeshComponent* Layer = NewObject<UInstancedStaticMeshComponent>(&Owner, FName(Name));
		Layer->SetupAttachment(Parent);
		Layer->SetMobility(EComponentMobility::Movable);
		Layer->SetStaticMesh(&Cube);
		Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Layer->SetCanEverAffectNavigation(false);
		Layer->SetCastShadow(false);
		UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(&Material, Layer);
		Instance->SetVectorParameterValue(TEXT("Color"), Tint);
		Layer->SetMaterial(0, Instance);
		Owner.AddInstanceComponent(Layer);
		Layer->RegisterComponent();
		return Layer;
	}

	void UpdateHealInstances(UInstancedStaticMeshComponent* Layer, const TArray<FTransform>& Transforms)
	{
		if (!Layer)
		{
			return;
		}
		const int32 Existing = Layer->GetInstanceCount();
		if (Existing != Transforms.Num())
		{
			if (Existing > 0)
			{
				Layer->ClearInstances();
			}
			if (!Transforms.IsEmpty())
			{
				Layer->AddInstances(Transforms, false, false, false);
			}
		}
		else if (Existing > 0)
		{
			Layer->BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
		}
	}

	const FString& HealShotPath()
	{
		static const FString Path = []
		{
			FString Target;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2healshot="), Target)
				&& !FPaths::IsRelative(Target) && FPaths::GetExtension(Target).Equals(TEXT("png"), ESearchCase::IgnoreCase))
			{
				FPaths::NormalizeFilename(Target);
				return Target;
			}
			return FString();
		}();
		return Path;
	}

	bool ProjectAnchor(const APlayerController* Controller, const FIntPoint& ViewSize,
		const FVector& Anchor, FVector2D& Screen)
	{
		return Controller && ViewSize.X > 0 && ViewSize.Y > 0
			&& Controller->ProjectWorldLocationToScreen(Anchor, Screen)
			&& Screen.X >= 0. && Screen.X < ViewSize.X && Screen.Y >= 0. && Screen.Y < ViewSize.Y;
	}

	const TCHAR* HealViewRole(ENetMode Mode)
	{
		return Mode == NM_Client ? TEXT("client") : Mode == NM_ListenServer ? TEXT("host") : TEXT("solo");
	}
}

void AWS2Crowd::RenderHealCues(TConstArrayView<FWS2EnemyHealCue> Cues)
{
	UWorld* World = GetWorld();
	if (!World || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	TArray<FTransform> OutlineTransforms;
	TArray<FTransform> ColorTransforms;
	if (Cues.IsEmpty())
	{
		UpdateHealInstances(HealCueOutline.Get(), OutlineTransforms);
		UpdateHealInstances(HealCueColor.Get(), ColorTransforms);
		return;
	}

	if (!HealCueOutline || !HealCueColor)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
		if (!Cube || !Material)
		{
			return;
		}
		HealCueOutline = CreateHealLayer(*this, Root, *Cube, *Material, TEXT("EnemyHealOutline"), HealOutline);
		HealCueColor = CreateHealLayer(*this, Root, *Cube, *Material, TEXT("EnemyHealBlue"), HealBlue);
	}

	const AGameStateBase* State = World->GetGameState();
	const double Now = State ? State->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
	const FHealProjection Projection{GetCueProjectionOrigin(), OutlineTransforms, ColorTransforms};
	constexpr int32 MaxStrokesPerCue = 10 + 5 * WS2EnemyHeal::MaxRecipients;
	OutlineTransforms.Reserve(WS2EnemyHeal::MaxCues * MaxStrokesPerCue);
	ColorTransforms.Reserve(WS2EnemyHeal::MaxCues * MaxStrokesPerCue);

	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2healtrace"));
	const FString& ShotPath = HealShotPath();
	const bool bCanCapture = !ShotPath.IsEmpty() && !bHealCueShotTaken && GetAliveCount() >= DenseShotMinEnemies
		&& !FScreenshotRequest::IsScreenshotRequested();
	const APlayerController* Controller = bTrace || bCanCapture ? World->GetFirstPlayerController() : nullptr;
	FIntPoint ViewSize(0, 0);
	if (Controller && Controller->IsLocalController())
	{
		Controller->GetViewportSize(ViewSize.X, ViewSize.Y);
	}
	FString ShotTrace;

	const int32 FirstCue = FMath::Max(0, Cues.Num() - WS2EnemyHeal::MaxCues);
	for (int32 Index = FirstCue; Index < Cues.Num(); ++Index)
	{
		const FWS2EnemyHealCue& Cue = Cues[Index];
		const double Age = Now - Cue.StartedAt;
		if (Cue.Serial <= 0 || !FMath::IsFinite(Age) || Age < -0.10 || Age >= WS2EnemyHeal::Life || Cue.Source.ContainsNaN())
		{
			continue;
		}
		const double Progress = FMath::Clamp(Age / WS2EnemyHeal::Life, 0.0, 1.0);
		const double Strength = FMath::Lerp(1.0, 0.46, FMath::Clamp((Progress - 0.59) / 0.41, 0.0, 1.0));
		const FVector Source = Cue.Source;
		DrawSource(Projection, Source, Progress, Strength);

		FVector2D SourceScreen;
		const bool bSourceVisible = ProjectAnchor(Controller, ViewSize, Source, SourceScreen);
		TArray<FString, TInlineAllocator<WS2EnemyHeal::MaxRecipients>> LinkScreens;
		const int32 RecipientCount = FMath::Min(Cue.Recipients.Num(), WS2EnemyHeal::MaxRecipients);
		for (int32 Recipient = 0; Recipient < RecipientCount; ++Recipient)
		{
			const FVector Target = Cue.Recipients[Recipient];
			if (Target.ContainsNaN() || FVector::DistSquared2D(Source, Target) < FMath::Square(8.0))
			{
				continue;
			}
			DrawLink(Projection, Source, Target, Progress, Strength);

			FVector2D TargetScreen;
			if (bSourceVisible && ProjectAnchor(Controller, ViewSize, Target, TargetScreen))
			{
				LinkScreens.Add(FString::Printf(TEXT("%d,%d>%d,%d"), FMath::RoundToInt32(SourceScreen.X),
					FMath::RoundToInt32(SourceScreen.Y), FMath::RoundToInt32(TargetScreen.X), FMath::RoundToInt32(TargetScreen.Y)));
			}
		}

		if (!bSourceVisible)
		{
			continue;
		}
		const bool bLogView = bTrace && Cue.Serial > LastHealCueViewSerial;
		const bool bReadyForShot = bCanCapture && ShotTrace.IsEmpty() && !LinkScreens.IsEmpty()
			&& Age >= 0.15 && Age <= WS2EnemyHeal::Life - 0.11
			&& SourceScreen.X >= ShotMargin && SourceScreen.X < ViewSize.X - ShotMargin
			&& SourceScreen.Y >= ShotMargin && SourceScreen.Y < ViewSize.Y - ShotMargin;
		if (bLogView || bReadyForShot)
		{
			const FString Links = LinkScreens.IsEmpty() ? TEXT("none") : FString::Join(LinkScreens, TEXT("|"));
			TArray<FString, TInlineAllocator<WS2EnemyHeal::MaxRecipients>> WorldEndpoints;
			for (const FVector& Target : Cue.Recipients)
			{
				WorldEndpoints.Add(FString::Printf(TEXT("%.1f,%.1f,%.1f"), Target.X, Target.Y, Target.Z));
			}
			const FString Endpoints = WorldEndpoints.IsEmpty() ? TEXT("none") : FString::Join(WorldEndpoints, TEXT("|"));
			const FString Details = FString::Printf(
				TEXT("role=%s serial=%d links=%d sourcePx=(%d,%d) linksPx=%s source=(%.1f,%.1f,%.1f) endpoints=%s alive=%d"),
				HealViewRole(GetNetMode()), Cue.Serial, LinkScreens.Num(), FMath::RoundToInt32(SourceScreen.X),
				FMath::RoundToInt32(SourceScreen.Y), *Links, Source.X, Source.Y, Source.Z, *Endpoints, GetAliveCount());
			if (bLogView)
			{
				LastHealCueViewSerial = Cue.Serial;
				WS2PackageTrace::Write(TEXT("HEAL CUE VIEW ") + Details);
			}
			if (bReadyForShot)
			{
				ShotTrace = FString::Printf(TEXT("HEAL CUE SHOT %s screenshot=%s"), *Details, *ShotPath);
			}
		}
	}

	UpdateHealInstances(HealCueOutline.Get(), OutlineTransforms);
	UpdateHealInstances(HealCueColor.Get(), ColorTransforms);
	if (!ShotTrace.IsEmpty())
	{
		bHealCueShotTaken = true;
		WS2PackageTrace::Write(ShotTrace);
		FScreenshotRequest::RequestScreenshot(ShotPath, true, false);
	}
}
