#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogWS2ImpactProof, Log, All);

namespace
{
	constexpr double CoverTop = 190.0;
	constexpr double CoverDepth = 180.0;
	constexpr double CoverWidth = 140.0;
	constexpr double InitialSettle = 0.65;
	constexpr double ArmSettle = 0.16;
	constexpr double CaseSeparation = 0.15;
	constexpr double ShotTimeout = 3.0;
	constexpr float FullMarkerTime = 0.14f;
	constexpr int32 CaseCount = 6;
	constexpr EWS2ImpactFeedback Kinds[] = {
		EWS2ImpactFeedback::Blocked, EWS2ImpactFeedback::Normal, EWS2ImpactFeedback::Critical
	};
	const TCHAR* const KindNames[] = { TEXT("blocked"), TEXT("normal"), TEXT("critical") };

	struct FImpactFixture
	{
		TWeakObjectPtr<AWS2Crowd> Owner;
		TWeakObjectPtr<UStaticMeshComponent> Cover;
		FString ShotStem;
		FString ShotPath;
		FVector World = FVector::ZeroVector;
		FVector Camera = FVector::ZeroVector;
		FRotator CameraRotation = FRotator::ZeroRotator;
		FVector2D Anchor = FVector2D::ZeroVector;
		FIntPoint Viewport = FIntPoint::ZeroValue;
		double NextAt = 0.0;
		double RequestedAt = 0.0;
		int32 EnemySlot = INDEX_NONE;
		int32 CaseIndex = 0;
		bool bArmed = false;
		bool bRequested = false;
		bool bFinished = false;
	};

	void ImpactTrace(const FString& Line)
	{
		UE_LOG(LogWS2ImpactProof, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	}

	bool FindImpactTarget(const AWS2Arena& Arena, const AWS2PlayerPawn& Player,
		APlayerController& Controller, const FIntPoint& Viewport, FVector2D& Out)
	{
		const FVector2D Extent = Arena.GetExtent();
		const FVector2D PlayerAt = Player.GetArenaPos();
		const double Fractions[] = { 0.68, 0.32, 0.57, 0.43, 0.24, 0.76 };
		for (const double Y : Fractions)
		{
			for (const double X : Fractions)
			{
				const FVector2D At(Extent.X * X, Extent.Y * Y);
				FVector2D Resolved = At;
				if (FVector2D::DistSquared(At, PlayerAt) < FMath::Square(210.0) ||
					Arena.ResolveCircle(Resolved, static_cast<float>(CoverWidth * 0.62)) || Arena.GetPoisonDpsAt(At) > 0.0)
				{
					continue;
				}

				FVector2D Screen;
				if (Controller.ProjectWorldLocationToScreen(FVector(Arena.ArenaToWorld(At), CoverTop), Screen) &&
					Screen.X > 150.0 && Screen.X < Viewport.X - 150.0 &&
					Screen.Y > 180.0 && Screen.Y < Viewport.Y - 110.0)
				{
					Out = At;
					return true;
				}
			}
		}
		return false;
	}
}

bool AWS2Crowd::StepHitFeedbackProof(float Dt)
{
	static const bool bEnabled = []
	{
		int32 Requested = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2impactproof="), Requested) && Requested > 0;
	}();
	if (!bEnabled || GetNetMode() != NM_Standalone)
	{
		return false;
	}

	static FImpactFixture Fixture;
	if (Fixture.Owner.Get() != this)
	{
		Fixture = FImpactFixture{};
		Fixture.Owner = this;
	}
	if (Fixture.bFinished)
	{
		return true;
	}
	const auto Fail = [](const TCHAR* Reason)
	{
		ImpactTrace(FString::Printf(TEXT("IMPACT PROOF SUMMARY cases=%d result=FAIL reason=%s"), Fixture.CaseIndex, Reason));
		Fixture.bFinished = true;
	};

	const double Now = GetWorld()->GetTimeSeconds();
	APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (Fixture.EnemySlot == INDEX_NONE)
	{
		AWS2ArenaCamera* Camera = Controller ? Cast<AWS2ArenaCamera>(Controller->GetViewTarget()) : nullptr;
		UWS2WaveDirector* Director = GameMode ? GameMode->GetDirector() : nullptr;
		if (!Controller || !Controller->IsLocalController() || !Camera || !Arena || !Player ||
			!Director || !GameMode->IsRunStarted())
		{
			return false;
		}
		Controller->GetPlayerViewPoint(Fixture.Camera, Fixture.CameraRotation);
		Controller->GetViewportSize(Fixture.Viewport.X, Fixture.Viewport.Y);
		if (Fixture.Camera.Z < CoverTop + 100.0 || Fixture.Viewport.X <= 0 || Fixture.Viewport.Y <= 0)
		{
			return false;
		}
		if (!FParse::Value(FCommandLine::Get(), TEXT("ws2impactproofshots="), Fixture.ShotStem) ||
			FPaths::IsRelative(Fixture.ShotStem) || !HitFeedbackShotStem.IsEmpty())
		{
			Fail(TEXT("need_absolute_impact_proof_stem_only"));
			return true;
		}
		FPaths::NormalizeFilename(Fixture.ShotStem);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Fixture.ShotStem), true);

		FVector2D At;
		const WS2::FEnemyDef* Def = WS2::FDatabase::Get().FindEnemy(TEXT("swarm"));
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
		if (!Def || !Cube || !Base || !FindImpactTarget(*Arena, *Player, *Controller, Fixture.Viewport, At))
		{
			Fail(TEXT("missing_proof_target_or_occluder"));
			return true;
		}

		Director->SetComponentTickEnabled(false);
		TInlineComponentArray<UWS2WeaponComponent*> Weapons(Player);
		for (UWS2WeaponComponent* Weapon : Weapons)
		{
			Weapon->SetComponentTickEnabled(false);
		}
		Camera->SetActorTickEnabled(false);
		ClearAll();
		Fixture.EnemySlot = SpawnEnemy(*Def, At, false, true);
		Fixture.World = FVector(Arena->ArenaToWorld(At), 0.0);
		if (!Enemies.IsValidIndex(Fixture.EnemySlot))
		{
			Fail(TEXT("swarm_spawn_failed"));
			return true;
		}

		// A synthetic foreground silhouette blocks the old bar heights without
		// changing the arena collision, enemy mesh, camera, or reference anchor.
		UStaticMeshComponent* Cover = NewObject<UStaticMeshComponent>(this);
		Cover->SetMobility(EComponentMobility::Movable);
		Cover->SetupAttachment(Root);
		Cover->SetStaticMesh(Cube);
		Cover->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Cover->SetCanEverAffectNavigation(false);
		Cover->SetCastShadow(false);
		Cover->SetHiddenInGame(true);
		UMaterialInstanceDynamic* Tint = UMaterialInstanceDynamic::Create(Base, Cover);
		Tint->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.075f, 0.075f, 0.075f));
		Cover->SetMaterial(0, Tint);
		AddInstanceComponent(Cover);
		Cover->RegisterComponent();
		Cover->SetWorldScale3D(FVector(CoverWidth, CoverWidth, CoverDepth) * 0.01);
		Fixture.Cover = Cover;
#if WITH_EDITOR
		if (GShaderCompilingManager)
		{
			GShaderCompilingManager->FinishAllCompilation();
		}
#endif
		Fixture.NextAt = Now + InitialSettle;
		return true;
	}

	if (!Controller || !Enemies.IsValidIndex(Fixture.EnemySlot) || !Enemies[Fixture.EnemySlot].bAlive ||
		AliveCount != 1 || !Fixture.Cover.IsValid() || Fixture.CaseIndex >= CaseCount)
	{
		Fail(TEXT("impact_fixture_changed"));
		return true;
	}
	if (Now < Fixture.NextAt)
	{
		return true;
	}

	FEnemy& Enemy = Enemies[Fixture.EnemySlot];
	const int32 KindIndex = Fixture.CaseIndex / 2;
	const EWS2ImpactFeedback Kind = Kinds[KindIndex];
	const TCHAR* KindName = KindNames[KindIndex];
	const bool bOccluded = Fixture.CaseIndex % 2 != 0;
	const TCHAR* CoverName = bOccluded ? TEXT("occluded") : TEXT("clear");
	if (!Fixture.bArmed)
	{
		FVector CurrentCamera;
		FRotator CurrentRotation;
		FIntPoint CurrentViewport = FIntPoint::ZeroValue;
		Controller->GetPlayerViewPoint(CurrentCamera, CurrentRotation);
		Controller->GetViewportSize(CurrentViewport.X, CurrentViewport.Y);
		if (!CurrentCamera.Equals(Fixture.Camera, 0.05) || !CurrentRotation.Equals(Fixture.CameraRotation, 0.01) ||
			CurrentViewport != Fixture.Viewport)
		{
			// The controller's first cached POV can precede the camera tick on
			// initialization. Capture the final frozen POV before the first pair.
			if (Fixture.CaseIndex != 0 || CurrentViewport != Fixture.Viewport || CurrentCamera.Z < CoverTop + 100.0)
			{
				Fail(TEXT("impact_camera_changed"));
				return true;
			}
			Fixture.Camera = CurrentCamera;
			Fixture.CameraRotation = CurrentRotation;
		}
		const int32* MeshIndex = DefToMesh.Find(Enemy.DefIndex);
		const float* BaseScale = DefScale.Find(Enemy.DefIndex);
		const UStaticMeshComponent* Body = MeshIndex && EnemyMeshes.IsValidIndex(*MeshIndex) ? EnemyMeshes[*MeshIndex] : nullptr;
		if (!Body || !Body->GetStaticMesh() || !BaseScale)
		{
			Fail(TEXT("swarm_visual_bounds_missing"));
			return true;
		}
		const FBoxSphereBounds Bounds = Body->GetStaticMesh()->GetBounds();
		const float Pulse = Kind == EWS2ImpactFeedback::Critical ? 1.28f :
			Kind == EWS2ImpactFeedback::Normal ? 1.14f : 1.0f;
		const double BodyZ = (Bounds.Origin.Z + Bounds.BoxExtent.Z) * (Pulse * *BaseScale) + 14.0;
		const double ReferenceZ = Kind == EWS2ImpactFeedback::Blocked ? FMath::Max(BodyZ, 170.0) : BodyZ;
		const FVector Reference(Fixture.World.X, Fixture.World.Y, ReferenceZ);
		if (ReferenceZ + 4.0 >= CoverTop ||
			!Controller->ProjectWorldLocationToScreen(Reference, Fixture.Anchor))
		{
			Fail(TEXT("legacy_marker_not_behind_cover"));
			return true;
		}

		const double Fraction = (Fixture.Camera.Z - CoverTop) / (Fixture.Camera.Z - ReferenceZ);
		const FVector CoverTopCenter = Fixture.Camera + (Reference - Fixture.Camera) * Fraction;
		Fixture.Cover->SetWorldLocation(CoverTopCenter - FVector(0.0, 0.0, CoverDepth * 0.5));
		Fixture.Cover->SetHiddenInGame(!bOccluded);
		Fixture.ShotPath = FString::Printf(TEXT("%s_%s_%s.png"), *Fixture.ShotStem, KindName, CoverName);
		if (IFileManager::Get().FileExists(*Fixture.ShotPath))
		{
			Fail(TEXT("impact_output_already_exists"));
			return true;
		}
		Fixture.bArmed = true;
		Fixture.NextAt = Now + ArmSettle;
		ImpactTrace(FString::Printf(
			TEXT("IMPACT PROOF CASE kind=%s cover=%s anchor=(%.2f,%.2f) viewport=%dx%d ")
			TEXT("world=(%.2f,%.2f,%.2f) camera=(%.2f,%.2f,%.2f) rotation=(%.2f,%.2f,%.2f)"),
			KindName, CoverName, Fixture.Anchor.X, Fixture.Anchor.Y, Fixture.Viewport.X, Fixture.Viewport.Y,
			Fixture.World.X, Fixture.World.Y, Fixture.World.Z, Fixture.Camera.X, Fixture.Camera.Y, Fixture.Camera.Z,
			Fixture.CameraRotation.Pitch, Fixture.CameraRotation.Yaw, Fixture.CameraRotation.Roll));
	}

	Enemy.HitFeedback = Kind;
	Enemy.HitFeedbackTime = FullMarkerTime;
	if (Now < Fixture.NextAt)
	{
		return true;
	}
	if (!Fixture.bRequested)
	{
		if (FScreenshotRequest::IsScreenshotRequested())
		{
			return true;
		}
		FScreenshotRequest::RequestScreenshot(Fixture.ShotPath, true, false);
		Fixture.bRequested = true;
		Fixture.RequestedAt = Now;
		ImpactTrace(FString::Printf(TEXT("IMPACT PROOF SHOT kind=%s cover=%s anchor=(%.2f,%.2f) viewport=%dx%d path=%s"),
			KindName, CoverName, Fixture.Anchor.X, Fixture.Anchor.Y, Fixture.Viewport.X, Fixture.Viewport.Y, *Fixture.ShotPath));
		return true;
	}
	if (Now > Fixture.RequestedAt + ShotTimeout)
	{
		Fail(TEXT("impact_capture_timed_out"));
		return true;
	}
	if (Now < Fixture.RequestedAt + Dt || FScreenshotRequest::IsScreenshotRequested() ||
		IFileManager::Get().FileSize(*Fixture.ShotPath) <= 0)
	{
		return true;
	}

	Enemy.HitFeedback = EWS2ImpactFeedback::None;
	Enemy.HitFeedbackTime = 0.0f;
	Fixture.Cover->SetHiddenInGame(true);
	Fixture.bArmed = false;
	Fixture.bRequested = false;
	Fixture.NextAt = Now + CaseSeparation;
	if (++Fixture.CaseIndex == CaseCount)
	{
		ImpactTrace(FString::Printf(TEXT("IMPACT PROOF SUMMARY cases=%d result=PASS"), CaseCount));
		Fixture.bFinished = true;
	}
	return true;
}
