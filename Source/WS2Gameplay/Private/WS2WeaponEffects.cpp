#include "WS2Crowd.h"
#include "WS2ProofCompat.h"
#include "WS2GroundBars.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "SceneView.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2CombatFeel.h"
#include "WS2EffectDensitySettings.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2ProjectileCover.h"
#include "WS2WeaponImpactPlacement.h"
#include "WS2WeaponVisualProfile.h"

namespace
{
	constexpr int32 MaxWeaponEffects = 96;
	constexpr int32 SpawnTelegraphLayerNormalBase = 0;
	constexpr int32 SpawnTelegraphLayerNormalStripes = 1;
	constexpr int32 SpawnTelegraphLayerCatchUpBase = 2;
	constexpr int32 SpawnTelegraphLayerCatchUpStripes = 3;
	constexpr int32 SpawnTelegraphLayerCatchUpRing = 4;
	constexpr int32 SpawnTelegraphLayerSpawnCore = 5;
	constexpr int32 SpawnTelegraphLayerCount = 6;
	// A full twelve-dart ultimate can land in one frame. Leave room for that
	// volley and a few simultaneous co-op hits while keeping mobile work bounded.
	constexpr int32 MaxImpactsPerFrame = 16;
	constexpr int32 MaxAccentParticles = 48;
	constexpr int32 WeaponLayerStride = 48;
	constexpr int32 EffectTraceStride = 64;
	constexpr double WeaponFxHeight = 122.0;
	constexpr double CoverFxHeight = 370.0;
	constexpr double ReferenceHeight = 72.0;

	bool IsCoverImpact(EWS2WeaponFxKind Kind)
	{
		return Kind == EWS2WeaponFxKind::CoverSpark || Kind == EWS2WeaponFxKind::CoverSplash;
	}

	bool IsDecorativeWeaponFx(EWS2WeaponFxKind Kind)
	{
		return Kind == EWS2WeaponFxKind::Impact || Kind == EWS2WeaponFxKind::Deflect || IsCoverImpact(Kind);
	}

	bool IsOwnedOrbitFx(const FWS2WeaponFx& Effect)
	{
		return Effect.Kind == EWS2WeaponFxKind::LaserOrbit && Effect.LaserOrbitOwner != nullptr;
	}

	constexpr double SideArmMuzzleScale = 0.60;
	// Enemy shots are drawn on the projection of this legacy reference height.
	constexpr double EnemyShotGuardReferenceHeight = 38.0;

	const TCHAR* EffectName(EWS2WeaponFxKind Kind)
	{
		switch (Kind)
		{
		case EWS2WeaponFxKind::Muzzle: return TEXT("muzzle");
		case EWS2WeaponFxKind::Impact: return TEXT("impact");
		case EWS2WeaponFxKind::Deflect: return TEXT("deflect");
		case EWS2WeaponFxKind::Sweep: return TEXT("sweep");
		case EWS2WeaponFxKind::Beam: return TEXT("beam");
		case EWS2WeaponFxKind::Link: return TEXT("link");
		case EWS2WeaponFxKind::Ring: return TEXT("ring");
		case EWS2WeaponFxKind::CoverSpark: return TEXT("coverspark");
		case EWS2WeaponFxKind::CoverSplash: return TEXT("coversplash");
		case EWS2WeaponFxKind::EnemyDefeat: return TEXT("enemydefeat");
		case EWS2WeaponFxKind::WaterJet: return TEXT("waterjet");
		case EWS2WeaponFxKind::CrateBurst: return TEXT("crateburst");
		case EWS2WeaponFxKind::LaserOrbit: return TEXT("laserorbit");
		}
		return TEXT("unknown");
	}

	int32 MuzzleRow(EWS2WeaponStyle Style)
	{
		switch (Style)
		{
		case EWS2WeaponStyle::Water: return 2;
		case EWS2WeaponStyle::Sonic:
		case EWS2WeaponStyle::Notes:
		case EWS2WeaponStyle::Directive: return 3;
		default: return 0;
		}
	}

	struct FParticleFan
	{
		double SpreadDegrees;
		double Reach;
		double Lift;
		double Streak;
		double Width;
		int32 Count;
	};

	FParticleFan ParticleFan(EWS2WeaponStyle Style)
	{
		switch (Style)
		{
		case EWS2WeaponStyle::Water: return {63.0, 62.0, 28.0, 12.0, 5.2, 4};
		case EWS2WeaponStyle::Frost: return {75.0, 44.0, 26.0, 15.0, 3.6, 3};
		case EWS2WeaponStyle::Storm: return {51.0, 76.0, 34.0, 17.0, 2.4, 3};
		case EWS2WeaponStyle::Plasma:
		case EWS2WeaponStyle::Gravity: return {51.0, 56.0, 28.0, 15.0, 4.0, 3};
		case EWS2WeaponStyle::Toxin: return {80.0, 37.0, 17.0, 8.0, 5.1, 3};
		case EWS2WeaponStyle::Sonic:
		case EWS2WeaponStyle::Notes:
		case EWS2WeaponStyle::Directive: return {72.0, 36.0, 14.0, 9.0, 2.8, 2};
		default: return {64.0, 70.0, 42.0, 17.0, 2.8, 3};
		}
	}

	bool HasRoundedAccent(EWS2WeaponStyle Style)
	{
		return Style == EWS2WeaponStyle::Water || Style == EWS2WeaponStyle::Plasma
			|| Style == EWS2WeaponStyle::Gravity || Style == EWS2WeaponStyle::Toxin;
	}

	class FWeaponEffectProjection
	{
	public:
		explicit FWeaponEffectProjection(const APlayerController* InController)
			: Controller(InController)
		{
		}

		void Capture()
		{
			const ULocalPlayer* LocalPlayer = Controller->GetLocalPlayer();
			if (LocalPlayer && LocalPlayer->ViewportClient)
			{
				FSceneViewProjectionData Data;
				if (LocalPlayer->GetProjectionData(LocalPlayer->ViewportClient->Viewport, Data))
				{
					ViewRect = Data.GetConstrainedViewRect();
					ViewProjection = Data.ComputeViewProjectionMatrix();
					bCaptured = true;
				}
			}
		}

		bool Project(const FVector& World, FVector2D& Pixel) const
		{
			if (!bCaptured)
			{
				return Controller->ProjectWorldLocationToScreen(World, Pixel);
			}
			return FSceneView::ProjectWorldToScreen(World, ViewRect, ViewProjection, Pixel)
				&& Controller->PostProcessWorldToScreen(World, Pixel, false);
		}

		bool Deproject(const FVector2D& Pixel, FVector& Origin, FVector& Direction)
		{
			if (!bCaptured)
			{
				return Controller->DeprojectScreenPositionToWorld(Pixel.X, Pixel.Y, Origin, Direction);
			}
			if (!InverseProjection.IsSet())
			{
				InverseProjection = ViewProjection.InverseFast();
			}
			FSceneView::DeprojectScreenToWorld(Pixel, ViewRect, InverseProjection.GetValue(), Origin, Direction);
			return true;
		}

	private:
		const APlayerController* Controller;
		FIntRect ViewRect;
		FMatrix ViewProjection;
		TOptional<FMatrix> InverseProjection;
		bool bCaptured = false;
	};

	FBox2D ProjectBounds(const FWeaponEffectProjection& View, const FBox& Bounds)
	{
		FBox2D Screen(ForceInit);
		for (const double X : {Bounds.Min.X, Bounds.Max.X})
		{
			for (const double Y : {Bounds.Min.Y, Bounds.Max.Y})
			{
				for (const double Z : {Bounds.Min.Z, Bounds.Max.Z})
				{
					FVector2D Pixel;
					if (!View.Project(FVector(X, Y, Z), Pixel) || Pixel.ContainsNaN())
					{
						return FBox2D(ForceInit);
					}
					Screen += Pixel;
				}
			}
		}
		return Screen;
	}

	FBox2D ProjectSprite(const FWeaponEffectProjection& View, const FVector& Center, const FVector& Scale, double Yaw)
	{
		FBox2D Screen(ForceInit);
		for (const double X : {-50.0, 50.0})
		{
			for (const double Y : {-50.0, 50.0})
			{
				const FVector2D Corner = FVector2D(X * Scale.X, Y * Scale.Y).GetRotated(Yaw);
				FVector2D Pixel;
				if (!View.Project(Center + FVector(Corner, 0.0), Pixel) || Pixel.ContainsNaN())
				{
					return FBox2D(ForceInit);
				}
				Screen += Pixel;
			}
		}
		return Screen;
	}
}

void AWS2Crowd::LoadWeaponRenderAssets()
{
	// Resolve the cooked material and its atlas while the crowd initializes.
	// Synchronous asset lookup then stays outside the first shot's render work.
	WeaponRenderAtlas = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Weapons/M_WS2WeaponFX.M_WS2WeaponFX"));
	WeaponRenderColor = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
	WeaponRenderPlane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	WeaponRenderCube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	WeaponRenderSphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (GetNetMode() != NM_DedicatedServer && SpawnTelegraphLayers.IsEmpty() && WeaponRenderCube && WeaponRenderColor)
	{
		// Keep the first two layers exactly as before for normal waves, summoners
		// and boss adds. The extra layers reuse the same cube and colour material
		// for the larger catch-up cross-hatch and its bright afterglow ring.
		const WS2CombatReadability::FCombatMarkerStyle& SpawnStyle =
			WS2CombatReadability::MarkerStyle(WS2CombatReadability::EMarker::EnemyAttack);
		const FLinearColor LayerColors[SpawnTelegraphLayerCount] = {
			SpawnStyle.Outline,
			SpawnStyle.Color,
			SpawnStyle.Outline,
			SpawnStyle.AlertColor,
			FMath::Lerp(SpawnStyle.AlertColor, FLinearColor::White, 0.45f),
			// The filling centre counts every warning down to the spawn.
			SpawnStyle.Color
		};
		for (int32 LayerIndex = 0; LayerIndex < SpawnTelegraphLayerCount; ++LayerIndex)
		{
			UInstancedStaticMeshComponent* Layer = NewObject<UInstancedStaticMeshComponent>(this);
			Layer->SetupAttachment(Root);
			Layer->SetMobility(EComponentMobility::Movable);
			Layer->SetStaticMesh(WeaponRenderCube);
			Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Layer->SetGenerateOverlapEvents(false);
			Layer->SetCanEverAffectNavigation(false);
			Layer->SetCastShadow(false);
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(WeaponRenderColor, Layer);
			Mid->SetVectorParameterValue(TEXT("Color"), LayerColors[LayerIndex]);
			Layer->SetMaterial(0, Mid);
			AddInstanceComponent(Layer);
			Layer->RegisterComponent();
			SpawnTelegraphLayers.Add(Layer);
		}
	}
}

void AWS2Crowd::RenderSpawnTelegraphs()
{
	if (GetNetMode() == NM_DedicatedServer || SpawnTelegraphLayers.Num() != SpawnTelegraphLayerCount || !GetWorld())
	{
		return;
	}
	struct FCrowdTelegraphView
	{
		FWS2SpawnTelegraph Telegraph;
		int32 PatchIndex = INDEX_NONE;
	};
	TArray<FTransform> Patch;
	TArray<FTransform> Stripes;
	TArray<FTransform> CatchUpPatch;
	TArray<FTransform> CatchUpStripes;
	TArray<FTransform> CatchUpRings;
	TArray<FTransform> Core;
	TArray<FCrowdTelegraphView> VisibleCrowd;
	const AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>();
	double Now = 0.0;
	const auto SourceName = [](EWS2SpawnTelegraphSource Source)
	{
		switch (Source)
		{
		case EWS2SpawnTelegraphSource::Summoner: return TEXT("summoner");
		case EWS2SpawnTelegraphSource::BossAdd: return TEXT("bossadd");
		case EWS2SpawnTelegraphSource::WaveBeatCatchUp: return TEXT("wavecatchup");
		default: return TEXT("wave");
		}
	};
	const bool bStateActive = State && State->bRunStarted && !State->bShopOpen
		&& State->Outcome == EWS2RunOutcome::InProgress;
	if (bStateActive)
	{
		Now = HasAuthority() ? GetWorld()->GetTimeSeconds() : State->GetServerWorldTimeSeconds();
		if (CatchUpTelegraphRunSerial != State->RunSerial)
		{
			CatchUpTelegraphAfterglows.Reset();
			CatchUpTelegraphRunSerial = State->RunSerial;
		}
	}
	else
	{
		CatchUpTelegraphAfterglows.Reset();
		CatchUpTelegraphRunSerial = INDEX_NONE;
	}
	if (bStateActive)
	{
		const auto AddNormalTelegraph = [&](const FWS2SpawnTelegraph& Telegraph) -> int32
		{
			if (Telegraph.WorldPos.ContainsNaN() || Telegraph.Radius <= 1.f) return INDEX_NONE;
			if (Now < Telegraph.StartTime - WS2SpawnTelegraphVisual::TelegraphPreWindowSeconds
				|| Now > Telegraph.ImpactTime + WS2SpawnTelegraphVisual::TelegraphPostWindowSeconds) return INDEX_NONE;
			const float Duration = FMath::Max(0.08f, Telegraph.ImpactTime - Telegraph.StartTime);
			const float Progress = FMath::Clamp(static_cast<float>((Now - Telegraph.StartTime) / Duration), 0.f, 1.f);
			const float R = WS2SpawnTelegraphVisual::PatchRadius(Telegraph.Radius, Progress, false);
			const FVector2D Center = Telegraph.WorldPos;
			Patch.Emplace(FRotator::ZeroRotator, FVector(Center.X, Center.Y, 2.1f), FVector(R * 2.15f / 100.f, R * 2.15f / 100.f, 0.012f));
			{
				const float CoreR = WS2SpawnTelegraphVisual::CoreRadius(R, Progress);
				Core.Emplace(FRotator::ZeroRotator, FVector(Center.X, Center.Y, 2.3f),
					FVector(CoreR * 2.15f / 100.f, CoreR * 2.15f / 100.f, 0.014f));
			}
			const float Angle = 45.f * UE_PI / 180.f;
			const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
			const FVector2D Perp(-Dir.Y, Dir.X);
			for (int32 Bar = -3; Bar <= 3; ++Bar)
			{
				const float Offset = Bar * R * 0.27f;
				const float HalfChord = FMath::Sqrt(FMath::Max(0.f, R * R - Offset * Offset)) * 1.08f;
				if (HalfChord < 6.f) continue;
				const FVector2D BarCenter = Center + Perp * Offset;
				Stripes.Emplace(FRotator(0.f, 45.f, 0.f), FVector(BarCenter.X, BarCenter.Y, 2.5f),
					FVector(HalfChord * 2.f / 100.f, WS2SpawnTelegraphVisual::StripeWidth(R, false) / 100.f, 0.016f));
			}
			return Patch.Num() - 1;
		};
		const auto AddCatchUpTelegraph = [&](const FWS2SpawnTelegraph& Telegraph)
		{
			if (Telegraph.WorldPos.ContainsNaN() || Telegraph.Radius <= 1.f) return;
			if (Now < Telegraph.StartTime - WS2SpawnTelegraphVisual::TelegraphPreWindowSeconds
				|| Now > Telegraph.ImpactTime + WS2SpawnTelegraphVisual::TelegraphPostWindowSeconds) return;
			const float Duration = FMath::Max(0.08f, Telegraph.ImpactTime - Telegraph.StartTime);
			const float Progress = FMath::Clamp(static_cast<float>((Now - Telegraph.StartTime) / Duration), 0.f, 1.f);
			const float R = WS2SpawnTelegraphVisual::PatchRadius(Telegraph.Radius, Progress, true);
			const FVector2D Center = Telegraph.WorldPos;
			CatchUpPatch.Emplace(FRotator::ZeroRotator, FVector(Center.X, Center.Y, 2.1f),
				FVector(R * 2.15f / 100.f, R * 2.15f / 100.f, 0.012f));
			{
				const float CoreR = WS2SpawnTelegraphVisual::CoreRadius(R, Progress);
				Core.Emplace(FRotator::ZeroRotator, FVector(Center.X, Center.Y, 2.3f),
					FVector(CoreR * 2.15f / 100.f, CoreR * 2.15f / 100.f, 0.014f));
			}
			const float BarWidth = WS2SpawnTelegraphVisual::StripeWidth(R, true);
			for (int32 DirectionIndex = 0; DirectionIndex < 2; ++DirectionIndex)
			{
				const float AngleDegrees = DirectionIndex == 0 ? 45.f : 135.f;
				const float Angle = AngleDegrees * UE_PI / 180.f;
				const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
				const FVector2D Perp(-Dir.Y, Dir.X);
				for (int32 Bar = -2; Bar <= 2; ++Bar)
				{
					const float Offset = Bar * R * 0.36f;
					const float HalfChord = FMath::Sqrt(FMath::Max(0.f, R * R - Offset * Offset)) * 1.08f;
					if (HalfChord < 6.f) continue;
					const FVector2D BarCenter = Center + Perp * Offset;
					CatchUpStripes.Emplace(FRotator(0.f, AngleDegrees, 0.f), FVector(BarCenter.X, BarCenter.Y, 2.6f),
						FVector(HalfChord * 2.f / 100.f, BarWidth / 100.f, 0.016f));
				}
			}
			FCatchUpTelegraphAfterglow* Afterglow = CatchUpTelegraphAfterglows.FindByPredicate(
				[Serial = Telegraph.Serial](const FCatchUpTelegraphAfterglow& Entry) { return Entry.Serial == Serial; });
			if (!Afterglow)
			{
				Afterglow = &CatchUpTelegraphAfterglows.AddDefaulted_GetRef();
				Afterglow->Serial = Telegraph.Serial;
			}
			Afterglow->WorldPos = Center;
			Afterglow->Radius = Telegraph.Radius;
			Afterglow->ImpactTime = Telegraph.ImpactTime;
			if (!Afterglow->bHatchTraced)
			{
				Afterglow->bHatchTraced = true;
				WS2PackageTrace::Write(FString::Printf(
					TEXT("SPAWN TELEGRAPH CATCHUP HATCH wave=%d serial=%d id=%s source=%s x=%.1f y=%.1f radius=%.1f patchR=%.1f barWidth=%.1f xbars=%d start=%.3f impact=%.3f"),
					State->Wave, Telegraph.Serial, *Telegraph.EnemyId.ToString(), SourceName(Telegraph.Source),
					Center.X, Center.Y, Telegraph.Radius, R, BarWidth, 10,
					static_cast<double>(Telegraph.StartTime), static_cast<double>(Telegraph.ImpactTime)));
			}
		};
		for (const FWS2SpawnTelegraph& Telegraph : State->SpawnTelegraphs)
		{
			if (WS2SpawnTelegraphVisual::IsCatchUp(Telegraph.Source))
			{
				AddCatchUpTelegraph(Telegraph);
			}
			else
			{
				AddNormalTelegraph(Telegraph);
			}
		}
		for (const FWS2SpawnTelegraph& Telegraph : State->CrowdSpawnTelegraphs)
		{
			if (WS2SpawnTelegraphVisual::IsCatchUp(Telegraph.Source))
			{
				AddCatchUpTelegraph(Telegraph);
			}
			else
			{
				const int32 PatchIndex = AddNormalTelegraph(Telegraph);
				if (PatchIndex != INDEX_NONE)
				{
					VisibleCrowd.Add({Telegraph, PatchIndex});
				}
			}
		}
		constexpr float RingSeconds = WS2SpawnTelegraphVisual::CatchUpAfterglowSeconds;
		for (int32 Index = CatchUpTelegraphAfterglows.Num() - 1; Index >= 0; --Index)
		{
			const FCatchUpTelegraphAfterglow& Entry = CatchUpTelegraphAfterglows[Index];
			if (Now <= Entry.ImpactTime + RingSeconds) continue;
			if (Entry.bRingStartedTraced && !Entry.bRingEndedTraced)
			{
				WS2PackageTrace::Write(FString::Printf(
					TEXT("SPAWN TELEGRAPH CATCHUP RING END wave=%d serial=%d elapsed=%.3f"),
					State->Wave, Entry.Serial, Now - Entry.ImpactTime));
			}
			CatchUpTelegraphAfterglows.RemoveAtSwap(Index, 1, EAllowShrinking::No);
		}
		for (FCatchUpTelegraphAfterglow& Entry : CatchUpTelegraphAfterglows)
		{
			if (Now < Entry.ImpactTime) continue;
			const float Progress = FMath::Clamp(static_cast<float>((Now - Entry.ImpactTime) / RingSeconds), 0.f, 1.f);
			if (!Entry.bRingStartedTraced)
			{
				Entry.bRingStartedTraced = true;
				WS2PackageTrace::Write(FString::Printf(
					TEXT("SPAWN TELEGRAPH CATCHUP RING START wave=%d serial=%d x=%.1f y=%.1f radius=%.1f ringR=%.1f->%.1f duration=%.2f segments=%d"),
					State->Wave, Entry.Serial, Entry.WorldPos.X, Entry.WorldPos.Y, Entry.Radius,
					WS2SpawnTelegraphVisual::AfterglowRadius(Entry.Radius, 0.f),
					WS2SpawnTelegraphVisual::AfterglowRadius(Entry.Radius, 1.f),
					RingSeconds, WS2SpawnTelegraphVisual::CatchUpRingSegments));
			}
			const float RingR = WS2SpawnTelegraphVisual::AfterglowRadius(Entry.Radius, Progress);
			const float Apothem = RingR * FMath::Cos(UE_PI / WS2SpawnTelegraphVisual::CatchUpRingSegments);
			const float SegmentLength = 2.f * RingR * FMath::Sin(UE_PI / WS2SpawnTelegraphVisual::CatchUpRingSegments) * 1.06f;
			const float SegmentWidth = FMath::Max(3.2f, RingR * 0.075f) * FMath::Lerp(1.f, 0.38f, Progress);
			for (int32 Segment = 0; Segment < WS2SpawnTelegraphVisual::CatchUpRingSegments; ++Segment)
			{
				const float Angle = (360.f / WS2SpawnTelegraphVisual::CatchUpRingSegments) * Segment * UE_PI / 180.f;
				const FVector2D Out(FMath::Cos(Angle), FMath::Sin(Angle));
				const FVector2D SegmentCenter = Entry.WorldPos + Out * Apothem;
				const float Yaw = FMath::RadiansToDegrees(Angle) + 90.f;
				CatchUpRings.Emplace(FRotator(0.f, Yaw, 0.f), FVector(SegmentCenter.X, SegmentCenter.Y, 2.8f),
					FVector(SegmentLength / 100.f, SegmentWidth / 100.f, 0.016f));
			}
		}
	}
	const auto SetLayer = [&](int32 LayerIndex, const TArray<FTransform>& Rows)
	{
		// World-space ground telegraph layer; update in place instead of clearing it.
		WS2GroundBars::FlushMesh(SpawnTelegraphLayers[LayerIndex], Rows, true);
	};
	SetLayer(SpawnTelegraphLayerNormalBase, Patch);
	SetLayer(SpawnTelegraphLayerNormalStripes, Stripes);
	SetLayer(SpawnTelegraphLayerCatchUpBase, CatchUpPatch);
	SetLayer(SpawnTelegraphLayerCatchUpStripes, CatchUpStripes);
	SetLayer(SpawnTelegraphLayerCatchUpRing, CatchUpRings);
	SetLayer(SpawnTelegraphLayerSpawnCore, Core);
	// Verification-only: capture the first live hatched spawn field. The flag
	// is parsed once, and the request waits for a frame with real telegraphs.
	static const FString SpawnShotPath = []()
	{
		FString Value;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2spawntelegraphshot="), Value) && !Value.IsEmpty())
		{
			return FPaths::ConvertRelativePathToFull(Value);
		}
		return FString();
	}();
	static bool bSpawnShotRequested = false;
	if (!bSpawnShotRequested && !SpawnShotPath.IsEmpty() && !Patch.IsEmpty()
		&& !FScreenshotRequest::IsScreenshotRequested())
	{
		// Only capture a field that is actually inside the camera frame; the
		// first beat can otherwise sit at the far arena edge and prove nothing.
		bool bOnScreen = false;
		if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			FVector2D Viewport(0.f, 0.f);
			if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Viewport);
			for (const FTransform& Row : Patch)
			{
				FVector2D Screen;
				if (PC->ProjectWorldLocationToScreen(Row.GetLocation(), Screen)
					&& Screen.X > 90.0 && Screen.X < Viewport.X - 90.0
					&& Screen.Y > 90.0 && Screen.Y < Viewport.Y - 90.0)
				{
					bOnScreen = true;
					break;
				}
			}
		}
		if (bOnScreen)
		{
			bSpawnShotRequested = true;
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(SpawnShotPath), true);
			FScreenshotRequest::RequestScreenshot(SpawnShotPath, true, false);
			WS2PackageTrace::Write(FString::Printf(TEXT("SPAWN TELEGRAPH SHOT path=%s patches=%d stripes=%d"),
				*SpawnShotPath, Patch.Num(), Stripes.Num()));
		}
	}
	// Verification-only: capture a summoner or boss-add hatch from the
	// replicated CrowdSpawnTelegraphs path, inside the real pre-spawn window.
	// On the authority the matching pending spawn must still exist; on a
	// client the replicated telegraph and its window are checked instead.
	static const FString CrowdShotPath = []()
	{
		FString Value;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2crowdtelegraphshot="), Value) && !Value.IsEmpty())
		{
			return FPaths::ConvertRelativePathToFull(Value);
		}
		return FString();
	}();
	static bool bCrowdShotRequested = false;
	if (!bCrowdShotRequested && !CrowdShotPath.IsEmpty() && State && !VisibleCrowd.IsEmpty()
		&& !FScreenshotRequest::IsScreenshotRequested())
	{
		const APlayerController* PC = GetWorld()->GetFirstPlayerController();
		if (PC && PC->IsLocalController())
		{
			FVector2D Viewport(0.f, 0.f);
			if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Viewport);
			for (const FCrowdTelegraphView& View : VisibleCrowd)
			{
				const FWS2SpawnTelegraph& Telegraph = View.Telegraph;
				if (Telegraph.Source != EWS2SpawnTelegraphSource::BossAdd
					&& Telegraph.Source != EWS2SpawnTelegraphSource::Summoner)
				{
					continue;
				}
				if (!Patch.IsValidIndex(View.PatchIndex))
				{
					continue;
				}
				// Request in the middle of the real warning window: clearly after
				// the hatch starts, with enough time left for the screenshot frame.
				const double Elapsed = Now - static_cast<double>(Telegraph.StartTime);
				const double Remaining = static_cast<double>(Telegraph.ImpactTime) - Now;
				if (Elapsed < 0.12 || Remaining < 0.18)
				{
					continue;
				}
				if (HasAuthority())
				{
					const FPendingCrowdSpawn* Pending = PendingCrowdSpawns.FindByPredicate(
						[&Telegraph](const FPendingCrowdSpawn& Entry)
						{
							return Entry.Serial == Telegraph.Serial && Entry.Source == Telegraph.Source
								&& Entry.DefId == Telegraph.EnemyId.ToString();
						});
					if (!Pending || Now + 0.001 >= Pending->SpawnAt)
					{
						continue;
					}
				}
				FVector2D Screen(0.f, 0.f);
				if (!PC->ProjectWorldLocationToScreen(Patch[View.PatchIndex].GetLocation(), Screen) || Screen.ContainsNaN())
				{
					continue;
				}
				if (Screen.X < 90.0 || Screen.X > Viewport.X - 90.0 || Screen.Y < 90.0 || Screen.Y > Viewport.Y - 90.0)
				{
					continue;
				}
				bCrowdShotRequested = true;
				IFileManager::Get().MakeDirectory(*FPaths::GetPath(CrowdShotPath), true);
				FScreenshotRequest::RequestScreenshot(CrowdShotPath, true, false);
				WS2PackageTrace::Write(FString::Printf(
					TEXT("CROWD TELEGRAPH SHOT role=%s path=%s serial=%d id=%s source=%s now=%.3f start=%.3f impact=%.3f remaining=%.3f onScreen=1 screen=(%.1f,%.1f) viewport=%dx%d crowdTelegraphs=%d waveTelegraphs=%d crowdVisible=%d patchIndex=%d patches=%d stripes=%d pending=%d"),
					HasAuthority() ? TEXT("authority") : TEXT("client"), *CrowdShotPath, Telegraph.Serial,
					*Telegraph.EnemyId.ToString(), SourceName(Telegraph.Source), Now,
					static_cast<double>(Telegraph.StartTime), static_cast<double>(Telegraph.ImpactTime), Remaining,
					Screen.X, Screen.Y, static_cast<int32>(Viewport.X), static_cast<int32>(Viewport.Y),
					State->CrowdSpawnTelegraphs.Num(), State->SpawnTelegraphs.Num(), VisibleCrowd.Num(),
					View.PatchIndex, Patch.Num(), Stripes.Num(), HasAuthority() ? PendingCrowdSpawns.Num() : -1));
				break;
			}
		}
	}
	// Verification-only: multi-frame capture of one live wave-beat hatch and
	// one live summoner/boss-add hatch. Every frame logs fill progress, radii,
	// remaining seconds and the HUD warning text next to the screenshot.
	struct FReleaseTelegraphCapture
	{
		int32 Serial = INDEX_NONE;
		int32 ShotIndex = 0;
		int32 Attempts = 0;
		double NextAt = 0.0;
		bool bDone = false;
		int32 CompletedSerial = INDEX_NONE;
	};
	static FReleaseTelegraphCapture WaveCapture;
	static FReleaseTelegraphCapture CrowdCapture;
	static const FString WaveProofPrefix = []()
	{
		FString Value;
		if (WS2_PROOF_VALUE("ws2telegraphproof=", Value) && !Value.IsEmpty())
		{
			return FPaths::ConvertRelativePathToFull(Value);
		}
		return FString();
	}();
	static const bool bWaveProofCatchUp = WS2_PROOF_FLAG("ws2telegraphproofcatchup");
	static const float ProofSlowFactor = []()
	{
		float Value = 0.f;
		WS2_PROOF_VALUE("ws2proofslowmo=", Value);
		return Value >= 0.02f && Value < 1.f ? Value : 0.f;
	}();
	static const FString CrowdProofPrefix = []()
	{
		FString Value;
		if (WS2_PROOF_VALUE("ws2crowdproof=", Value) && !Value.IsEmpty())
		{
			return FPaths::ConvertRelativePathToFull(Value);
		}
		return FString();
	}();
	static const FString CrowdProofSourceFilter = []()
	{
		FString Value;
		WS2_PROOF_VALUE("ws2crowdproofsource=", Value);
		return Value.ToLower();
	}();
	if (bStateActive && State && (!WaveProofPrefix.IsEmpty() || !CrowdProofPrefix.IsEmpty()))
	{
		// The studio splash and first-use shader work cover roughly the first
		// seconds of a launch; wait them out so captures show the running game.
		static const double ProofRealStart = FPlatformTime::Seconds();
		if (FPlatformTime::Seconds() < ProofRealStart + 10.0)
		{
			return;
		}
		int32 Incoming = 0;
		double Earliest = TNumericLimits<double>::Max();
		bool bCatchUpIncoming = false;
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			const TArray<FWS2SpawnTelegraph>& Rows = Pass == 0 ? State->SpawnTelegraphs : State->CrowdSpawnTelegraphs;
			for (const FWS2SpawnTelegraph& Row : Rows)
			{
				if (Now < Row.StartTime - WS2SpawnTelegraphVisual::TelegraphPreWindowSeconds
					|| Now > Row.ImpactTime + WS2SpawnTelegraphVisual::TelegraphPostWindowSeconds)
				{
					continue;
				}
				++Incoming;
				if (Row.ImpactTime < Earliest)
				{
					Earliest = Row.ImpactTime;
					bCatchUpIncoming = WS2SpawnTelegraphVisual::IsCatchUp(Row.Source);
				}
			}
		}
		const FString HudWarning = Incoming > 0
			? WS2SpawnTelegraphVisual::FormatSpawnWarning(Incoming, static_cast<float>(FMath::Max(0.0, Earliest - Now)), bCatchUpIncoming)
			: FString();
		const APlayerController* ProofPC = GetWorld()->GetFirstPlayerController();
		FVector2D ProofViewport(0.f, 0.f);
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->GetViewportSize(ProofViewport);
		}
		const bool bProofShotBusy = FScreenshotRequest::IsScreenshotRequested();
		// Project the complete floor patch (plate plus stripes), not only its
		// centre, so a capture waits until the full warning is visible and no
		// HUD card covers it.
		const auto ProjectProofPatch = [&](const FWS2SpawnTelegraph& Row, bool bCatchUpRow, FVector2D& OutCenter, float& OutExtent) -> bool
		{
			if (!ProofPC || ProofViewport.X <= 0.f || ProofViewport.Y <= 0.f || Row.Radius <= 1.f)
			{
				return false;
			}
			const double HalfWorld = Row.Radius * (bCatchUpRow ? 1.72 : 1.32);
			FVector2D Center(0.0, 0.0), AlongX(0.0, 0.0), AlongY(0.0, 0.0);
			if (!ProofPC->ProjectWorldLocationToScreen(FVector(Row.WorldPos.X, Row.WorldPos.Y, 2.1f), Center) || Center.ContainsNaN()
				|| !ProofPC->ProjectWorldLocationToScreen(FVector(Row.WorldPos.X + HalfWorld, Row.WorldPos.Y, 2.1f), AlongX) || AlongX.ContainsNaN()
				|| !ProofPC->ProjectWorldLocationToScreen(FVector(Row.WorldPos.X, Row.WorldPos.Y + HalfWorld, 2.1f), AlongY) || AlongY.ContainsNaN())
			{
				return false;
			}
			OutCenter = Center;
			OutExtent = static_cast<float>(FMath::Max(FVector2D::Distance(Center, AlongX), FVector2D::Distance(Center, AlongY)));
			return true;
		};
		const auto IsProofPatchVisible = [&](const FWS2SpawnTelegraph& Row, bool bCatchUpRow, FVector2D& OutCenter, float& OutExtent) -> bool
		{
			if (!ProjectProofPatch(Row, bCatchUpRow, OutCenter, OutExtent))
			{
				return false;
			}
			const float W = ProofViewport.X;
			const float H = ProofViewport.Y;
			const float Left = OutCenter.X - OutExtent;
			const float Right = OutCenter.X + OutExtent;
			const float Top = OutCenter.Y - OutExtent;
			const float Bottom = OutCenter.Y + OutExtent;
			if (Left < 14.f || Right > W - 14.f || Top < 14.f || Bottom > H - 14.f)
			{
				return false;
			}
			const FBox2D PatchBox(FVector2D(Left, Top), FVector2D(Right, Bottom));
			// Left player card, top wave/boss column, right enemy card, bottom hint.
			const FBox2D Blocked[] = {
				FBox2D(FVector2D(0.0, 0.0), FVector2D(W * 0.185f, H * 0.345f)),
				FBox2D(FVector2D(W * 0.385f, 0.0), FVector2D(W * 0.615f, H * 0.235f)),
				FBox2D(FVector2D(W * 0.845f, 0.0), FVector2D(W, H * 0.165f)),
				FBox2D(FVector2D(0.0, H * 0.945f), FVector2D(W * 0.30f, H)),
			};
			for (const FBox2D& Card : Blocked)
			{
				if (PatchBox.Intersect(Card))
				{
					return false;
				}
			}
			return true;
		};
		const bool bProofFrameMove = WS2_PROOF_FLAG("ws2telegraphproofmove");
		static bool bProofFrameMoveDone = false;
		const auto TryFrameMove = [&](const FWS2SpawnTelegraph& Row, const TCHAR* KindName) -> bool
		{
			if (!bProofFrameMove || bProofFrameMoveDone || !Arena || !ProofPC)
			{
				return false;
			}
			APawn* ProofPawn = ProofPC->GetPawn();
			if (!ProofPawn)
			{
				return false;
			}
			const FVector2D Target(Row.WorldPos.X, Row.WorldPos.Y);
			const FVector2D TargetArena = Arena->WorldToArena(Target);
			const FVector2D Extent = Arena->GetExtent();
			// Stand south-west of the target so the projected warning patch sits in the
			// lower middle of the viewport, clear of the top warning card and side HUD.
			static const FVector2D Offsets[] = {
				FVector2D(120.f, -90.f), FVector2D(160.f, 0.f), FVector2D(100.f, 160.f),
				FVector2D(220.f, 0.f), FVector2D(60.f, -220.f), FVector2D(200.f, -150.f),
				FVector2D(80.f, 260.f), FVector2D(0.f, -300.f)
			};
			for (const FVector2D& Offset : Offsets)
			{
				const FVector2D Spot = TargetArena + Offset;
				if (Spot.X < 120.f || Spot.X > Extent.X - 120.f || Spot.Y < 120.f || Spot.Y > Extent.Y - 120.f)
				{
					continue;
				}
				FVector2D Resolved = Spot;
				if (Arena->ResolveCircle(Resolved, 36.f) || FVector2D::Distance(Resolved, Spot) > 0.5f)
				{
					continue;
				}
				if (Arena->GetPoisonDpsAt(Spot) > 0.f)
				{
					continue;
				}
				const FVector2D WorldSpot = Arena->ArenaToWorld(Spot);
				ProofPawn->SetActorLocation(FVector(WorldSpot.X, WorldSpot.Y, 42.0), false, nullptr, ETeleportType::TeleportPhysics);
				bProofFrameMoveDone = true;
				WS2PackageTrace::Write(FString::Printf(
					WS2_PROOF_TEXT(TEXT("TELEGRAPH PROOF FRAME MOVE kind=%s serial=%d targetWorld=(%.1f,%.1f) playerWorld=(%.1f,%.1f) screenOffset=(%.0f,%.0f)"), TEXT("%s%d%.1f%.1f%.1f%.1f%.0f%.0f")),
					KindName, Row.Serial, Target.X, Target.Y, WorldSpot.X, WorldSpot.Y, Offset.X, Offset.Y));
				return true;
			}
			return false;
		};
		const auto RunTelegraphCapture = [&](FReleaseTelegraphCapture& Capture, const FString& Prefix, bool bWaveKind,
			bool bCatchUp, const TCHAR* KindName, const TCHAR* ForcedSource)
		{
			if (Prefix.IsEmpty() || Capture.bDone || bProofShotBusy)
			{
				return;
			}
			// The closing catch-up pulse is captured under the proof slow motion.
			// Skip earlier catch-up pulses so screenshot latency cannot consume
			// the short beat before the second frame is requested.
			if (bWaveKind && bCatchUp && ProofSlowFactor > 0.f
				&& !FMath::IsNearlyEqual(UGameplayStatics::GetGlobalTimeDilation(GetWorld()), ProofSlowFactor, 0.005f))
			{
				return;
			}
			static const double WaveThresholds[4] = {0.04, 0.28, 0.50, 0.72};
			static const double CatchUpThresholds[2] = {0.05, 0.50};
			static const double CrowdThresholds[4] = {0.04, 0.26, 0.50, 0.74};
			const int32 MaxShots = (bWaveKind && bCatchUp) ? 2 : 4;
			if (Capture.ShotIndex >= MaxShots)
			{
				return;
			}
			const double* Thresholds = bWaveKind ? (bCatchUp ? CatchUpThresholds : WaveThresholds) : CrowdThresholds;
			const bool bCatchUpRow = bWaveKind && bCatchUp;
			const EWS2SpawnTelegraphSource Wanted = bCatchUp
				? EWS2SpawnTelegraphSource::WaveBeatCatchUp : EWS2SpawnTelegraphSource::WaveBeat;
			const auto InWindow = [&](const FWS2SpawnTelegraph& Row) -> bool
			{
				return Now >= static_cast<double>(Row.StartTime) - WS2SpawnTelegraphVisual::TelegraphPreWindowSeconds
					&& Now <= static_cast<double>(Row.ImpactTime) + WS2SpawnTelegraphVisual::TelegraphPostWindowSeconds;
			};
			const FWS2SpawnTelegraph* Target = nullptr;
			FVector2D TargetScreen(0.0, 0.0);
			float TargetExtent = 0.f;
			if (Capture.Serial != INDEX_NONE)
			{
				bool bTrackedExists = false;
				if (bWaveKind)
				{
					for (const FWS2SpawnTelegraph& Row : State->SpawnTelegraphs)
					{
						if (Row.Serial != Capture.Serial || Row.Source != Wanted || !InWindow(Row))
						{
							continue;
						}
						bTrackedExists = true;
						FVector2D Center(0.0, 0.0);
						float Extent = 0.f;
						if (IsProofPatchVisible(Row, bCatchUpRow, Center, Extent))
						{
							Target = &Row;
							TargetScreen = Center;
							TargetExtent = Extent;
						}
						break;
					}
				}
				else
				{
					for (const FCrowdTelegraphView& View : VisibleCrowd)
					{
						const FWS2SpawnTelegraph& Row = View.Telegraph;
						if (!Patch.IsValidIndex(View.PatchIndex) || Row.Serial != Capture.Serial)
						{
							continue;
						}
						if (ForcedSource && ForcedSource[0] && FCString::Stricmp(SourceName(Row.Source), ForcedSource) != 0)
						{
							continue;
						}
						bTrackedExists = true;
						FVector2D Center(0.0, 0.0);
						float Extent = 0.f;
						if (IsProofPatchVisible(Row, false, Center, Extent))
						{
							Target = &Row;
							TargetScreen = Center;
							TargetExtent = Extent;
						}
						break;
					}
				}
				if (!Target)
				{
					if (!bTrackedExists && Capture.CompletedSerial != Capture.Serial)
					{
						// The beat can vanish before all frames were caught (slow start
						// frame, short lead). Try the next beat instead of stopping at
						// an incomplete series.
						if (Capture.ShotIndex < MaxShots && Capture.Attempts < 24)
						{
							++Capture.Attempts;
							WS2PackageTrace::Write(FString::Printf(
								WS2_PROOF_TEXT(TEXT("TELEGRAPH PROOF %s RETRY kind=%s serial=%d frames=%d of=%d attempt=%d"), TEXT("%s%s%d%d%d%d")),
								bWaveKind ? TEXT("WAVE") : TEXT("CROWD"), KindName, Capture.Serial, Capture.ShotIndex, MaxShots, Capture.Attempts));
							Capture.Serial = INDEX_NONE;
							Capture.ShotIndex = 0;
							Capture.NextAt = 0.0;
							Capture.CompletedSerial = INDEX_NONE;
							// Let the next beat move the player into its own framing again;
							// the first beat may have vanished before all frames were caught.
							if (bWaveKind)
							{
								bProofFrameMoveDone = false;
							}
						}
						else
						{
							Capture.CompletedSerial = Capture.Serial;
							Capture.bDone = true;
							WS2PackageTrace::Write(FString::Printf(
								WS2_PROOF_TEXT(TEXT("TELEGRAPH PROOF %s DONE kind=%s serial=%d frames=%d of=%d incoming=%d"), TEXT("%s%s%d%d%d%d")),
								bWaveKind ? TEXT("WAVE") : TEXT("CROWD"), KindName, Capture.Serial, Capture.ShotIndex, MaxShots, Incoming));
						}
					}
					return;
				}
			}
			else
			{
				if (bWaveKind && bProofFrameMove && !bProofFrameMoveDone)
				{
					for (const FWS2SpawnTelegraph& Row : State->SpawnTelegraphs)
					{
						if (Row.Source != Wanted || !InWindow(Row))
						{
							continue;
						}
						// Only move at the start of a beat: the follow camera needs most
						// of the 0.64 s lead to settle on the framed warning patch.
						const double BeatDuration = FMath::Max(0.08, static_cast<double>(Row.ImpactTime - Row.StartTime));
						if ((Now - Row.StartTime) / BeatDuration > 0.15)
						{
							continue;
						}
						if (TryFrameMove(Row, KindName))
						{
							break;
						}
					}
				}
				double BestScore = TNumericLimits<double>::Max();
				const auto Consider = [&](const FWS2SpawnTelegraph& Row)
				{
					FVector2D Center(0.0, 0.0);
					float Extent = 0.f;
					if (!IsProofPatchVisible(Row, bCatchUpRow, Center, Extent))
					{
						return;
					}
					const double Score = FVector2D::DistSquared(Center,
						FVector2D(ProofViewport.X * 0.50, ProofViewport.Y * 0.56));
					if (Score < BestScore)
					{
						BestScore = Score;
						Target = &Row;
						TargetScreen = Center;
						TargetExtent = Extent;
					}
				};
				if (bWaveKind)
				{
					for (const FWS2SpawnTelegraph& Row : State->SpawnTelegraphs)
					{
						if (Row.Source == Wanted && InWindow(Row))
						{
							Consider(Row);
						}
					}
				}
				else
				{
					for (const FCrowdTelegraphView& View : VisibleCrowd)
					{
						const FWS2SpawnTelegraph& Row = View.Telegraph;
						if (!Patch.IsValidIndex(View.PatchIndex))
						{
							continue;
						}
						if (ForcedSource && ForcedSource[0] && FCString::Stricmp(SourceName(Row.Source), ForcedSource) != 0)
						{
							continue;
						}
						Consider(Row);
					}
				}
				if (!Target)
				{
					return;
				}
				Capture.Serial = Target->Serial;
			}
			const double Duration = FMath::Max(0.08, static_cast<double>(Target->ImpactTime - Target->StartTime));
			const double Progress = FMath::Clamp((Now - Target->StartTime) / Duration, 0.0, 1.0);
			if (Now >= Capture.NextAt && Progress >= Thresholds[Capture.ShotIndex] && Progress < 1.0)
			{
				const FString Path = FString::Printf(TEXT("%s_%d.png"), *Prefix, Capture.ShotIndex);
				IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
				FScreenshotRequest::RequestScreenshot(Path, true, false);
				Capture.NextAt = Now + 0.03;
				const float PatchR = WS2SpawnTelegraphVisual::PatchRadius(Target->Radius, static_cast<float>(Progress), bCatchUpRow);
				const float CoreR = WS2SpawnTelegraphVisual::CoreRadius(PatchR, static_cast<float>(Progress));
				WS2PackageTrace::Write(FString::Printf(
					WS2_PROOF_TEXT(TEXT("TELEGRAPH PROOF FRAME kind=%s source=%s serial=%d id=%s index=%d path=%s progress=%.2f remaining=%.2f radius=%.1f patchR=%.1f coreR=%.1f patches=%d stripes=%d catchPatches=%d catchStripes=%d catchRings=%d screen=(%.0f,%.0f) screenR=%.0f incoming=%d next=%.2f hud=\"%s\" catchUpPulse=%d viewport=%dx%d"), TEXT("%s%s%d%s%d%s%.2f%.2f%.1f%.1f%.1f%d%d%d%d%d%.0f%.0f%.0f%d%.2f%s%d%d%d")),
					KindName, SourceName(Target->Source), Target->Serial, *Target->EnemyId.ToString(), Capture.ShotIndex,
					*Path, Progress, FMath::Max(0.0, static_cast<double>(Target->ImpactTime) - Now), Target->Radius,
					PatchR, CoreR, Patch.Num(), Stripes.Num(), CatchUpPatch.Num(), CatchUpStripes.Num(), CatchUpRings.Num(),
					TargetScreen.X, TargetScreen.Y, TargetExtent, Incoming, FMath::Max(0.0, Earliest - Now), *HudWarning,
					State->bCatchUpPulseActive ? 1 : 0, static_cast<int32>(ProofViewport.X), static_cast<int32>(ProofViewport.Y)));
				++Capture.ShotIndex;
				if (Capture.ShotIndex >= MaxShots)
				{
					Capture.CompletedSerial = Capture.Serial;
					Capture.bDone = true;
					WS2PackageTrace::Write(FString::Printf(
						WS2_PROOF_TEXT(TEXT("TELEGRAPH PROOF %s DONE kind=%s serial=%d frames=%d of=%d incoming=%d"), TEXT("%s%s%d%d%d%d")),
						bWaveKind ? TEXT("WAVE") : TEXT("CROWD"), KindName, Capture.Serial, Capture.ShotIndex, MaxShots, Incoming));
				}
			}
		};
		RunTelegraphCapture(WaveCapture, WaveProofPrefix, true, bWaveProofCatchUp,
			bWaveProofCatchUp ? TEXT("wavecatchup") : TEXT("wave"), nullptr);
		RunTelegraphCapture(CrowdCapture, CrowdProofPrefix, false, false, TEXT("crowd"), *CrowdProofSourceFilter);
	}
}

void AWS2Crowd::EmitWeaponFx(EWS2WeaponFxKind Kind, EWS2WeaponStyle Style, const FVector2D& From,
	const FVector2D& To, float Size, float Aperture, const FVector* VisualOrigin, int32 SourceSlot, FName WeaponId,
	FName FusionId)
{
	if (!HasAuthority() || !Arena || Style >= EWS2WeaponStyle::Count || From.ContainsNaN() || To.ContainsNaN())
	{
		return;
	}
	if (Kind == EWS2WeaponFxKind::Impact || Kind == EWS2WeaponFxKind::Deflect || IsCoverImpact(Kind))
	{
		if (WeaponImpactFrame != GFrameCounter)
		{
			WeaponImpactFrame = GFrameCounter;
			WeaponImpactsThisFrame = 0;
		}
		if (WeaponImpactsThisFrame >= MaxImpactsPerFrame || ActiveWeaponFx.Num() >= MaxWeaponEffects - 16)
		{
			return;
		}
		++WeaponImpactsThisFrame;
	}
	if (ActiveWeaponFx.Num() >= MaxWeaponEffects)
	{
		// Decoration gives way first: live streams, muzzle flashes and gameplay
		// cues stay in the bounded queue longer than sparks and impacts.
		int32 DropIndex = ActiveWeaponFx.IndexOfByPredicate([](const FWS2WeaponFx& Effect)
		{
			return Effect.WaterHoseSeconds <= 0.f && !IsOwnedOrbitFx(Effect) && IsDecorativeWeaponFx(Effect.Kind);
		});
		if (DropIndex == INDEX_NONE)
		{
			DropIndex = ActiveWeaponFx.IndexOfByPredicate([](const FWS2WeaponFx& Effect)
			{
				return Effect.WaterHoseSeconds <= 0.f && !IsOwnedOrbitFx(Effect);
			});
		}
		if (DropIndex == INDEX_NONE)
		{
			return;
		}
		ActiveWeaponFx.RemoveAt(DropIndex, 1, EAllowShrinking::No);
	}
	FWS2WeaponFx& Fx = ActiveWeaponFx.AddDefaulted_GetRef();
	const bool bAnchored = VisualOrigin && !VisualOrigin->ContainsNaN();
	Fx.Start = bAnchored ? FVector2D(*VisualOrigin) : Arena->ArenaToWorld(From);
	Fx.StartHeight = bAnchored ? VisualOrigin->Z : ReferenceHeight;
	Fx.End = Arena->ArenaToWorld(To);
	if (Kind == EWS2WeaponFxKind::WaterJet)
	{
		WS2ProjectileCover::FHit Cut;
		if (WS2ProjectileCover::FirstContact(Arena->WorldToArena(Fx.Start), To, 0.f, Arena->Blocks, Cut))
		{
			Fx.End = Arena->ArenaToWorld(Cut.Point);
		}
	}
	Fx.StartedAt = GetWorld()->GetTimeSeconds();
	Fx.Size = Size;
	Fx.Aperture = Aperture;
	Fx.Kind = Kind;
	Fx.Style = Style;
	Fx.SourceSlot = SourceSlot;
	Fx.WeaponId = WeaponId;
	Fx.FusionId = FusionId;
	if (!FusionId.IsNone())
	{
		// Fused effects own their recipe tint; the base weapon colour would
		// turn e.g. Glutpfeile pink (dart) or hide the lightning in the water jet.
		Fx.PaletteKey = 0;
		Fx.Color = WS2WeaponVisual::FusionTint(FusionId.ToString(), Style);
	}
	else if (!WeaponId.IsNone())
	{
		Fx.PaletteKey = WS2WeaponVisual::PaletteIndex(WeaponId.ToString());
		Fx.Color = WS2WeaponVisual::WeaponFxColor(WeaponId.ToString(), Style);
		if (Kind == EWS2WeaponFxKind::Beam && Style == EWS2WeaponStyle::Toxin)
		{
			// Giftblick: bright toxic lime, readable on the darker floor.
			Fx.Color = FLinearColor(0.58f, 1.00f, 0.16f);
		}
	}
	else
	{
		Fx.PaletteKey = 0;
		Fx.Color = WS2WeaponVisual::Profile(Style).Tint;
	}
}

FVector2D AWS2Crowd::SustainWaterHose(AWS2PlayerPawn& HosePawn, const FVector& Nozzle, const FVector2D& Target,
	float PressureInterval, float Radius, int32 Slot, FName WeaponId, EWS2WeaponStyle Style, FName FusionId)
{
	if (!HasAuthority() || !Arena || Nozzle.ContainsNaN() || Target.ContainsNaN())
	{
		return Target;
	}
	const FVector2D Start = Arena->WorldToArena(FVector2D(Nozzle));
	WS2ProjectileCover::FHit Cut;
	const bool bBlocked = WS2ProjectileCover::FirstContact(Start, Target, 0.f, Arena->Blocks, Cut);
	const FVector2D End = bBlocked ? Cut.Point : Target;
	const float Now = GetWorld()->GetTimeSeconds();
	// One stream per weapon slot. Two hose weapons must not share a jet and
	// must not take over each other's muzzle.
	FWS2WeaponFx* Stream = ActiveWeaponFx.FindByPredicate([&HosePawn, Slot, WeaponId](const FWS2WeaponFx& Effect)
	{
		return Effect.WaterHoseOwner == &HosePawn && Effect.WaterHoseSlot == Slot
			&& Effect.WaterHoseId == WeaponId;
	});
	if (!Stream)
	{
		// At most one maintained stream per weapon slot. Leave the normal cue
		// pool bounded by evicting an old transient if every slot is in use.
		if (ActiveWeaponFx.Num() >= MaxWeaponEffects)
		{
			int32 OldestTransient = ActiveWeaponFx.IndexOfByPredicate([](const FWS2WeaponFx& Effect)
			{
				return Effect.WaterHoseSeconds <= 0.f && !IsOwnedOrbitFx(Effect) && IsDecorativeWeaponFx(Effect.Kind);
			});
			if (OldestTransient == INDEX_NONE)
			{
				OldestTransient = ActiveWeaponFx.IndexOfByPredicate([](const FWS2WeaponFx& Effect)
				{
					return Effect.WaterHoseSeconds <= 0.f && !IsOwnedOrbitFx(Effect);
				});
			}
			if (OldestTransient == INDEX_NONE)
			{
				return End;
			}
			ActiveWeaponFx.RemoveAt(OldestTransient, 1, EAllowShrinking::No);
		}
		Stream = &ActiveWeaponFx.AddDefaulted_GetRef();
		Stream->WaterHoseOwner = &HosePawn;
		Stream->WaterHoseSlot = Slot;
		Stream->WaterHoseId = WeaponId;
		Stream->Kind = EWS2WeaponFxKind::WaterJet;
		Stream->Style = Style;
		Stream->FusionId = FusionId;
		Stream->Aperture = 10.f;
		Stream->SourceSlot = Slot;
		Stream->WeaponId = WeaponId;
		Stream->PaletteKey = (!FusionId.IsNone() || WeaponId.IsNone()) ? 0 : WS2WeaponVisual::PaletteIndex(WeaponId.ToString());
		Stream->Color = !FusionId.IsNone() ? WS2WeaponVisual::FusionTint(FusionId.ToString(), Style)
			: WeaponId.IsNone() ? FLinearColor(0.10f, 0.82f, 0.93f) : WS2WeaponVisual::WeaponFxColor(WeaponId.ToString(), EWS2WeaponStyle::Water);
	}
	Stream->Style = Style;
	Stream->FusionId = FusionId;
	Stream->Color = !FusionId.IsNone() ? WS2WeaponVisual::FusionTint(FusionId.ToString(), Style)
		: WeaponId.IsNone() ? FLinearColor(0.10f, 0.82f, 0.93f) : WS2WeaponVisual::WeaponFxColor(WeaponId.ToString(), EWS2WeaponStyle::Water);
	if (Now - Stream->StartedAt >= Stream->WaterHoseSeconds)
	{
		Stream->StartedAt = Now;
		Stream->PreviousHoseAt = Now;
		Stream->HoseSampleAt = Now;
	}
	else if (Now > Stream->HoseSampleAt)
	{
		Stream->PreviousHoseStart = Stream->Start;
		Stream->PreviousHoseEnd = Stream->End;
		Stream->PreviousHoseAt = Stream->HoseSampleAt;
		Stream->HoseSampleAt = Now;
	}
	Stream->Start = FVector2D(Nozzle);
	Stream->StartHeight = Nozzle.Z;
	Stream->End = Arena->ArenaToWorld(End);
	Stream->Size = Radius;
	Stream->WaterHoseSeconds = Now - Stream->StartedAt + PressureInterval + 0.095f;
	// A jet that crosses an enemy sprays on that body, not only on the ground
	// at its far end. Damage keeps its full reach (up to four front targets);
	// this cue is visual only and uses the nearest body on the jet line.
	{
		const FVector2D Aim = (End - Start).GetSafeNormal();
		const float Span = FVector2D::Distance(Start, End);
		bool bEnemyHit = false;
		FVector2D EnemyHit = FVector2D::ZeroVector;
		float EnemyAlong = 0.f;
		for (const FEnemy& Enemy : Enemies)
		{
			if (!Enemy.bAlive)
			{
				continue;
			}
			const FVector2D Delta = Enemy.Pos - Start;
			const float Along = FVector2D::DotProduct(Delta, Aim);
			if (Along < 0.f || Along > Span
				|| (Delta - Aim * Along).SizeSquared() > FMath::Square(Radius * 0.68f + Enemy.Radius))
			{
				continue;
			}
			WS2ProjectileCover::FHit BodyCut;
			if (WS2ProjectileCover::FirstContact(Start, Enemy.Pos, 0.f, Arena->Blocks, BodyCut))
			{
				continue;
			}
			if (!bEnemyHit || Along < EnemyAlong)
			{
				bEnemyHit = true;
				EnemyAlong = Along;
				EnemyHit = Start + Aim * Along;
			}
		}
		if (bEnemyHit)
		{
			const float Height = FMath::Lerp(static_cast<float>(Nozzle.Z), 40.f,
				Span > 1.f ? FMath::Clamp(EnemyAlong / Span, 0.f, 1.f) : 0.f);
			const FVector Splash(Arena->ArenaToWorld(EnemyHit), Height);
			EmitWeaponFx(EWS2WeaponFxKind::Impact, EWS2WeaponStyle::Water, EnemyHit, EnemyHit + Aim * 24.f,
				26.f, 0.f, &Splash, INDEX_NONE, WeaponId, FusionId);
		}
	}
#if !UE_BUILD_SHIPPING
	static const bool bTraceHosePulse = FParse::Param(FCommandLine::Get(), TEXT("ws2hoseanchortrace"));
	static int32 HosePulseTraceCount = 0;
	if (bTraceHosePulse && HosePulseTraceCount < 250)
	{
		++HosePulseTraceCount;
		const FVector2D PulseEnd = Arena->ArenaToWorld(End);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("HOSE ALIGN PULSE frame=%llu pawn=%s time=%.6f start=(%.3f,%.3f,%.3f) ")
			TEXT("end=(%.3f,%.3f) cover=%d"),
			GFrameCounter, *HosePawn.GetName(), Now, Nozzle.X, Nozzle.Y, Nozzle.Z,
			PulseEnd.X, PulseEnd.Y, bBlocked ? 1 : 0));
	}
#endif
	if (bBlocked)
	{
		const FVector Splash(Arena->ArenaToWorld(End), FMath::Lerp(static_cast<double>(Nozzle.Z), 24.0, Cut.Time));
		EmitWeaponFx(EWS2WeaponFxKind::CoverSplash, EWS2WeaponStyle::Water, End, End + Cut.Normal * 26.0, 0.f, 0.f, &Splash, INDEX_NONE, WeaponId, FusionId);
		if (Now - LastCoverSplashAt > 0.11)
		{
			LastCoverSplashAt = Now;
			MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::CoverSplash), Splash);
		}
	}
	return End;
}

void AWS2Crowd::RenderWeaponEffects(TConstArrayView<FWS2WeaponFx> Effects)
{
#if !UE_BUILD_SHIPPING
	const WS2FrameProbe::FScope Timing(WS2FrameProbe::EScope::WeaponEffectRender);
#endif
	const WS2EffectDensity::ELevel Density = WS2EffectDensity::Current();
	const int32 AccentLimit = FMath::Min(MaxAccentParticles, WS2EffectDensity::AccentBudget(Density));
	if (Effects.IsEmpty())
	{
		FlushInstanceLayers(WeaponFxInstanceLayers, true);
		return;
	}

	const AGameStateBase* State = GetWorld()->GetGameState();
	const double Now = State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	const FVector Camera = GetCueProjectionOrigin();
	const bool bProject = Camera.Z > WeaponFxHeight + 40.0;
	// Draw cover hits above the arena roofs while preserving the original contact on screen.
	const double CoverPlane = Camera.Z > CoverFxHeight + 40.0 ? CoverFxHeight : WeaponFxHeight;
	const FVector2D View(Camera.X, Camera.Y);
	const APlayerController* LocalView = GetWorld()->GetFirstPlayerController();
	int32 ViewWidth = 0;
	int32 ViewHeight = 0;
	if (LocalView && LocalView->IsLocalController())
	{
		LocalView->GetViewportSize(ViewWidth, ViewHeight);
	}
	const FBox2D Viewport(FVector2D::ZeroVector, FVector2D(ViewWidth, ViewHeight));
	const double PixelScale = FMath::Clamp(ViewHeight / 720.0, 0.6, 2.0);
	static const bool bOldImpactLayout = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyimpactfx"));
	static const bool bLegacyProjection = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyfxprojection"));
	static const bool bLayoutFixture = FParse::Param(FCommandLine::Get(), TEXT("ws2impactfxcluster"));
	static const bool bLayoutTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2impactreservetrace"));
	static const bool bSignalTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2signaltrace"));
	// Bound the protect trace per second and per effect kind so one busy stream
	// cannot hide the shot, warning and player evidence from the same run.
	static double ProtectTraceWindowAt = -100.0;
	static int32 ProtectTraceWindowCount = 0;
	static TMap<int32, int32> ProtectTraceKindCounts;
	const auto CanTraceProtect = [Now](int32 Key) -> bool
	{
		if (Now < ProtectTraceWindowAt || Now - ProtectTraceWindowAt >= 1.0)
		{
			ProtectTraceWindowAt = Now;
			ProtectTraceWindowCount = 0;
			ProtectTraceKindCounts.Reset();
		}
		if (ProtectTraceWindowCount >= 96)
		{
			return false;
		}
		int32& KindCount = ProtectTraceKindCounts.FindOrAdd(Key);
		if (KindCount >= 24)
		{
			return false;
		}
		++KindCount;
		++ProtectTraceWindowCount;
		return true;
	};
	static const FString Omit = []()
	{
		FString Value;
		FParse::Value(FCommandLine::Get(), TEXT("ws2impactfxomit="), Value);
		return Value;
	}();
	TArray<FBox2D, TInlineAllocator<HitFeedbackKindCount * MaxVisiblePerHitKind + 12>> Protected;
	int32 ShotGuardEnd = 0;
	int32 BossGuardEnd = 0;
	int32 PlayerGuardEnd = 0;
	int32 PriorityGuardEnd = 0;
	int32 VisibleShots = 0;
	int32 VisibleWarnings = 0;
	bool bPlayerGuarded = false;
	const bool bHasShotGuards = HasAuthority() ? !EnemyProjectiles.IsEmpty() : !NetShots.IsEmpty();
	const AWS2GameState* ArenaState = GetWorld()->GetGameState<AWS2GameState>();
	FWeaponEffectProjection ScreenProjection(LocalView);
	if (ViewWidth > 0 && ViewHeight > 0 && (!bOldImpactLayout || bLayoutFixture)
		&& !Effects.IsEmpty()
		&& (bLegacyProjection || Effects.ContainsByPredicate([Now](const FWS2WeaponFx& Fx)
		{
			if (Fx.Style >= EWS2WeaponStyle::Count || Fx.Kind == EWS2WeaponFxKind::EnemyDefeat)
			{
				return false;
			}
			const float Age = Now - Fx.StartedAt;
			const float Progress = Age / WS2WeaponVisual::Lifetime(Fx);
			return Progress >= -0.28f && Progress < 1.f;
		})))
	{
		if (!bLegacyProjection)
		{
			ScreenProjection.Capture();
		}
		const auto Reserve = [&](const FBox2D& Rect, const TCHAR* Kind)
		{
			if (Rect.bIsValid && Rect.Intersect(Viewport))
			{
				Protected.Add(Rect);
				if (bLayoutFixture)
				{
					WS2PackageTrace::Write(FString::Printf(
						TEXT("IMPACT FX GUARD kind=%s rect=%.3f,%.3f,%.3f,%.3f"),
						Kind, Rect.Min.X, Rect.Min.Y, Rect.Max.X, Rect.Max.Y));
				}
			}
		};
		// Live enemy projectiles are gameplay signals. Reserve their screen area
		// before decoration, so impacts move away, shrink or drop while the shot stays clear.
		if (bHasShotGuards)
		{
			const auto ReserveShot = [&](const FVector2D& WorldPos, float Radius, bool bLaser, const FVector2D& LaserDirection)
			{
				const double GuardRadius = FMath::Max(16.0, static_cast<double>(Radius) * 2.2 + 4.0);
				FVector2D Center = WorldPos;
				if (bLaser && !LaserDirection.IsNearlyZero())
				{
					Center -= LaserDirection.GetSafeNormal() * 12.0;
				}
				const FVector2D Half = bLaser ? FVector2D(26.0, 16.0) : FVector2D(GuardRadius);
				const FBox Bounds(FVector(Center.X - Half.X, Center.Y - Half.Y, EnemyShotGuardReferenceHeight - 6.0),
					FVector(Center.X + Half.X, Center.Y + Half.Y, EnemyShotGuardReferenceHeight + 6.0));
				const int32 Before = Protected.Num();
				Reserve(ProjectBounds(ScreenProjection, Bounds).ExpandBy(2.5 * PixelScale), TEXT("enemyshot"));
				VisibleShots += Protected.Num() > Before ? 1 : 0;
			};
			if (HasAuthority())
			{
				if (Arena)
				{
					for (const FEnemyShot& Shot : EnemyProjectiles)
					{
						ReserveShot(Arena->ArenaToWorld(Shot.Pos), Shot.Radius, Shot.bSaucerLaser, Shot.Vel.GetSafeNormal());
					}
				}
			}
			else
			{
				for (const FWS2NetEnemyShot& Shot : NetShots)
				{
					ReserveShot(Shot.WorldPos, Shot.Radius, !Shot.LaserDirection.IsNearlyZero(), Shot.LaserDirection);
				}
			}
		}
		ShotGuardEnd = Protected.Num();
		// Boss warnings are gameplay signals drawn by the HUD. Reserve their
		// screen corridors too, so dense weapon effects leave them readable.
		if (ArenaState)
		{
			const double ServerTime = ArenaState->GetServerWorldTimeSeconds();
			for (const FWS2BossWarning& Warning : ArenaState->BossWarnings)
			{
				if (Warning.Serial <= 0 || Warning.Ends.IsEmpty() || Warning.ImpactTime <= Warning.StartTime
					|| ServerTime < Warning.StartTime || ServerTime >= Warning.ImpactTime)
				{
					continue;
				}
				const int32 Before = Protected.Num();
				const auto ReserveWarningRay = [&](const FVector& From, const FVector& To, double Pad)
				{
					FVector2D FromScreen, ToScreen;
					if (!ScreenProjection.Project(From, FromScreen) || !ScreenProjection.Project(To, ToScreen)
						|| FromScreen.ContainsNaN() || ToScreen.ContainsNaN())
					{
						return;
					}
					FBox2D Rect(ForceInit);
					Rect += FromScreen;
					Rect += ToScreen;
					Reserve(Rect.ExpandBy(Pad * PixelScale), TEXT("bosswarning"));
				};
				if (Warning.Style == EWS2BossWarningStyle::Charge && !Warning.Ends.IsEmpty())
				{
					FBox Corridor(ForceInit);
					Corridor += Warning.Origin;
					Corridor += Warning.Ends[0];
					const FBox2D Screen = ProjectBounds(ScreenProjection, Corridor);
					if (Screen.bIsValid)
					{
						const double Pad = FMath::Max(12.0, static_cast<double>(Warning.HalfWidth) * PixelScale + 6.0 * PixelScale);
						Reserve(Screen.ExpandBy(Pad), TEXT("bosswarning"));
					}
				}
				else
				{
					for (const FVector& End : Warning.Ends)
					{
						ReserveWarningRay(Warning.Origin, End, 12.0);
					}
				}
				VisibleWarnings += Protected.Num() > Before ? 1 : 0;
			}
		}
		BossGuardEnd = Protected.Num();
		// The local pawn is the player's anchor on screen and yields to nothing.
		if (const APawn* Pawn = LocalView ? LocalView->GetPawn() : nullptr)
		{
			FVector2D PlayerScreen;
			if (ScreenProjection.Project(Pawn->GetActorLocation() + FVector(0, 0, 20), PlayerScreen))
			{
				const FVector2D Clearance = FVector2D(38.0, 30.0) * PixelScale;
				const int32 Before = Protected.Num();
				Reserve(FBox2D(PlayerScreen - Clearance, PlayerScreen + Clearance), TEXT("player"));
				bPlayerGuarded = Protected.Num() > Before;
			}
		}
		PlayerGuardEnd = Protected.Num();
		PriorityGuardEnd = Protected.Num();
		// Effects may be redrawn between enemy snapshots. Project all geometry with the current local view.
		const FVector2D ArenaExtent = Arena ? Arena->GetExtent() : ArenaState ? ArenaState->ArenaExtent : FVector2D::ZeroVector;
		if (ArenaExtent.X > 0.0 && ArenaExtent.Y > 0.0)
		{
			for (const FWS2MeleeCue& Cue : MeleeCues)
			{
				if (Cue.ResolveAt <= Now || Cue.HalfWidth <= 0.f)
				{
					continue;
				}
				FBox2D Bounds(ForceInit);
				Bounds += Cue.Start - ArenaExtent * 0.5;
				Bounds += Cue.End - ArenaExtent * 0.5;
				const FBox2D Padded = Bounds.ExpandBy(Cue.HalfWidth + 6.f);
				Reserve(ProjectBounds(ScreenProjection, FBox(FVector(Padded.Min, 10.0), FVector(Padded.Max, 10.0))), TEXT("context"));
			}
		}
		for (const FBox& Shape : HitFeedbackWorldBounds)
		{
			const FBox2D Screen = ProjectBounds(ScreenProjection, Shape);
			if (Screen.bIsValid)
			{
				Reserve(Screen.ExpandBy(3.0 * PixelScale), TEXT("marker"));
			}
		}
		if (bSignalTrace && (VisibleShots > 0 || VisibleWarnings > 0 || bPlayerGuarded))
		{
			static double LastGuardTraceAt = -100.0;
			if (Now - LastGuardTraceAt >= 0.5)
			{
				LastGuardTraceAt = Now;
				WS2PackageTrace::Write(FString::Printf(
					TEXT("SIGNAL GUARD role=%s visibleShots=%d visibleWarnings=%d player=%d priorityGuards=%d guards=%d"),
					HasAuthority() ? TEXT("authority") : TEXT("client"), VisibleShots, VisibleWarnings,
					bPlayerGuarded ? 1 : 0, PriorityGuardEnd, Protected.Num()));
			}
		}
	}
	const auto ProjectScale = [&](double ReferenceZ, double ProjectionZ = WeaponFxHeight)
	{
		return bProject ? (Camera.Z - ProjectionZ) / FMath::Max(40.0, Camera.Z - ReferenceZ) : 1.0;
	};
	const auto Project = [&](const FVector2D& Position, double Height, double ReferenceZ = ReferenceHeight,
		double ProjectionZ = WeaponFxHeight)
	{
		const FVector2D At = View + (Position - View) * ProjectScale(ReferenceZ, ProjectionZ);
		return FVector(At.X, At.Y, Height);
	};
	const auto Layer = [this](EWS2WeaponStyle Style, EWS2WeaponFxKind Kind, int32 Row, int32 Frame,
		bool bCore, bool bMuted = false, int32 PaletteKey = 0, FLinearColor WeaponTint = FLinearColor::White) -> UInstancedStaticMeshComponent*
	{
		const bool bSprite = Row >= 0;
		const bool bCoverImpact = IsCoverImpact(Kind);
		const bool bSplash = Kind == EWS2WeaponFxKind::CoverSplash;
		const bool bWaterJet = Kind == EWS2WeaponFxKind::WaterJet && Style == EWS2WeaponStyle::Water;
		// Gewitterstrahl: electric arcs drawn through the shared water-jet pass.
		const bool bElectricJet = Kind == EWS2WeaponFxKind::WaterJet && Style == EWS2WeaponStyle::Storm;
		const int32 ColorFrame = (bCore ? 4 : 0) + Frame;
		const int32 SpecialLayerBase = static_cast<int32>(EWS2WeaponStyle::Count) * WeaponLayerStride;
		const int32 Key = bCoverImpact ? SpecialLayerBase + (bSplash ? 8 : 0) + ColorFrame
			: bElectricJet ? SpecialLayerBase + 96 + (bSprite ? Row * 4 + Frame : ColorFrame)
			: bWaterJet ? SpecialLayerBase + (bSprite ? 24 + Row * 4 + Frame : 16 + ColorFrame)
			: (PaletteKey > 0 ? (64 + PaletteKey) * WeaponLayerStride + (bSprite ? (bMuted ? 24 : 0) + Row * 4 + Frame : 16 + ColorFrame)
				: static_cast<int32>(Style) * WeaponLayerStride
				+ (bSprite ? (bMuted ? 24 : 0) + Row * 4 + Frame : 16 + ColorFrame));
		if (const auto* Existing = WeaponFxLayers.Find(Key))
		{
			return Existing->Get();
		}
#if !UE_BUILD_SHIPPING
		const WS2FrameProbe::FScope LayerTiming(WS2FrameProbe::EScope::EffectLayerSetup);
#endif
		const bool bRounded = !bCore && (bSplash || bElectricJet || (!bCoverImpact && (HasRoundedAccent(Style) || (PaletteKey > 0 && PaletteKey % 3 == 0))));
		UStaticMesh* Mesh = bSprite ? WeaponRenderPlane.Get()
			: (bRounded ? WeaponRenderSphere.Get() : WeaponRenderCube.Get());
		UMaterialInterface* Material = bSprite ? WeaponRenderAtlas.Get() : WeaponRenderColor.Get();
		if (!Mesh || !Material)
		{
			return nullptr;
		}
		UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this);
		Component->SetupAttachment(Root);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetStaticMesh(Mesh);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetGenerateOverlapEvents(false);
		Component->SetCanEverAffectNavigation(false);
		Component->SetCastShadow(false);
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Material, Component);
		const FLinearColor LayerTint = WS2WeaponVisual::EffectLayerTint(Style, bElectricJet, bWaterJet, bSprite, WeaponTint);
		const FLinearColor Tint = bCoverImpact
			? (bSplash ? FLinearColor(0.055f, 0.72f, 1.0f) : FLinearColor(1.0f, 0.32f, 0.04f))
			: LayerTint;
		const float Strength = 1.f - Frame * 0.21f;
		if (bSprite)
		{
			Mid->SetVectorParameterValue(TEXT("Tint"), Tint);
			Mid->SetScalarParameterValue(TEXT("Row"), Row);
			Mid->SetScalarParameterValue(TEXT("Frame"), Frame);
			Mid->SetScalarParameterValue(TEXT("Intensity"), Strength * (bWaterJet || bElectricJet ? 0.86f : bMuted ? 0.66f : 1.35f));
		}
		else
		{
			const bool bWaterLayer = Style == EWS2WeaponStyle::Water || bSplash;
			const bool bFlameLayer = Style == EWS2WeaponStyle::Ember;
			const bool bToxinBeam = Kind == EWS2WeaponFxKind::Beam && Style == EWS2WeaponStyle::Toxin;
			// Keep most of the weapon tint: the old white core mix erased the
			// per-weapon colour and made every flash look identical. Fire gets a
			// warm orange-red core, water a bright white-cyan core, lightning an ice-white core.
			const float WhiteMix = bToxinBeam ? (bCore ? 0.34f : 0.06f)
				: bElectricJet ? (bCore ? 0.58f : 0.14f)
				: bWaterJet ? (bCore ? 0.52f : 0.08f)
				: bFlameLayer ? (bCore ? 0.50f : 0.04f)
				: bWaterLayer ? (bCore ? 0.30f : 0.10f) : Kind == EWS2WeaponFxKind::CoverSpark ? 0.20f : 0.07f;
			const FLinearColor Color = bCore ? FMath::Lerp(Tint, FLinearColor::White, WhiteMix) : Tint;
			const float Intensity = bToxinBeam ? (bCore ? 1.08f : 0.88f)
				: bElectricJet ? (bCore ? 1.30f : 0.84f)
				: bWaterJet ? (bCore ? 1.16f : 0.78f)
				: bFlameLayer ? (bCore ? 1.16f : 0.66f)
				: bWaterLayer ? (bCore ? 1.08f : 0.76f) : (bCore ? 1.05f : 0.55f);
			Mid->SetVectorParameterValue(TEXT("Color"), Color * Strength * Intensity);
		}
		Component->SetMaterial(0, Mid);
		AddInstanceComponent(Component);
		Component->RegisterComponent();
		WeaponFxLayers.Add(Key, Component);
		return Component;
	};

	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponvisualtrace"));
	static const FString ShotStem = []
	{
		FString Path;
		FParse::Value(FCommandLine::Get(), TEXT("ws2weaponfxshot="), Path);
		return Path;
	}();

	int32 AccentParticles = 0;
	for (const FWS2WeaponFx& ReplicatedFx : Effects)
	{
		FWS2WeaponFx Fx = ReplicatedFx;
		if (Fx.Kind == EWS2WeaponFxKind::EnemyDefeat)
		{
			continue;
		}
		const float Age = Now - Fx.StartedAt;
		const float Progress = Age / WS2WeaponVisual::Lifetime(Fx);
		if (Fx.Style >= EWS2WeaponStyle::Count || Progress < -0.28f || Progress >= 1.f)
		{
			continue;
		}
		const AWS2Arena* HoseArena = nullptr;
		if (Fx.WaterHoseSeconds > 0.f)
		{
			if (!IsValid(Fx.WaterHoseOwner) || Fx.WaterHoseOwner->bDown)
			{
				continue;
			}
			const FVector2D FiredDirection = (Fx.End - Fx.Start).GetSafeNormal();
			// Use the id and the slot that opened this stream; a second hose
			// weapon must draw its own jet from its own pipe.
			const FString HoseId = Fx.WaterHoseId.IsNone() ? FString(TEXT("loeschwasser")) : Fx.WaterHoseId.ToString();
			const TOptional<FVector> RenderedEmitter = Fx.WaterHoseOwner->GetRenderedWeaponEmitter(
				HoseId, EWS2WeaponStyle::Water, Fx.WaterHoseSlot);
			const FVector Emitter = RenderedEmitter.IsSet() ? RenderedEmitter.GetValue()
				: Fx.WaterHoseOwner->GetWeaponEmitterWorld(HoseId, FiredDirection, EWS2WeaponStyle::Water, Fx.WaterHoseSlot);
#if !UE_BUILD_SHIPPING
			static const bool bTraceHoseAnchor = FParse::Param(FCommandLine::Get(), TEXT("ws2hoseanchortrace"));
			static int32 HoseAnchorTraceCount = 0;
			const double HoseSampleAge = Now - ReplicatedFx.HoseSampleAt;
			const bool bFreshHoseSample = FMath::Abs(HoseSampleAge) <= 0.010;
			if (bTraceHoseAnchor && ((GFrameCounter % 4u) == 0u || bFreshHoseSample) && HoseAnchorTraceCount < 1250)
			{
				++HoseAnchorTraceCount;
				const FVector AuthorityEmitter(ReplicatedFx.Start, ReplicatedFx.StartHeight);
				const APlayerController* ViewController = GetWorld()->GetFirstPlayerController();
				FVector2D Screen = FVector2D::ZeroVector;
				const bool bScreen = ViewController && ViewController->ProjectWorldLocationToScreen(Emitter, Screen);
				WS2PackageTrace::Write(FString::Printf(
					TEXT("HOSE ALIGN DRAW frame=%llu role=%s pawn=%s source=%s authority=(%.3f,%.3f,%.3f) ")
					TEXT("draw=(%.3f,%.3f,%.3f) authorityGap=%.3f authorityGapXY=%.3f ")
					TEXT("sampleAt=%.6f now=%.6f sampleAge=%.6f screen=%d screenPx=(%.2f,%.2f)"),
					GFrameCounter, HasAuthority() ? TEXT("authority") : TEXT("client"),
					*Fx.WaterHoseOwner->GetName(), RenderedEmitter.IsSet() ? TEXT("rendered") : TEXT("fallback"),
					AuthorityEmitter.X, AuthorityEmitter.Y, AuthorityEmitter.Z, Emitter.X, Emitter.Y, Emitter.Z,
					FVector::Distance(AuthorityEmitter, Emitter), FVector::Dist2D(AuthorityEmitter, Emitter),
					ReplicatedFx.HoseSampleAt, Now, HoseSampleAge, bScreen ? 1 : 0, Screen.X, Screen.Y));
			}
#endif
			Fx.Start = FVector2D(Emitter);
			Fx.StartHeight = Emitter.Z;
			if (FVector2D::DotProduct(Fx.End - Fx.Start, FiredDirection) <= 0.0)
			{
				continue;
			}
			HoseArena = GetLocalRenderArena();
			WS2ProjectileCover::FHit Cut;
			if (HoseArena && WS2ProjectileCover::FirstContact(HoseArena->WorldToArena(Fx.Start),
				HoseArena->WorldToArena(Fx.End), 0.f, HoseArena->Blocks, Cut))
			{
				Fx.End = HoseArena->ArenaToWorld(Cut.Point);
			}
		}
		if (Fx.Kind == EWS2WeaponFxKind::LaserOrbit && Fx.LaserOrbitOwner != nullptr)
		{
			// Owned orbit: centre it on the owner's live rendered position. A
			// vanished or downed owner shows nothing; no static fallback.
			if (!IsValid(Fx.LaserOrbitOwner) || Fx.LaserOrbitOwner->bDown)
			{
				continue;
			}
			const FVector OwnerWorld = Fx.LaserOrbitOwner->GetActorLocation();
			if (!FMath::IsFinite(OwnerWorld.X) || !FMath::IsFinite(OwnerWorld.Y))
			{
				continue;
			}
			Fx.Start = FVector2D(OwnerWorld.X, OwnerWorld.Y);
			Fx.End = Fx.Start;
		}
		const float Motion = FMath::Clamp(Progress, 0.f, 1.f);
		const int32 Frame = FMath::Clamp(FMath::FloorToInt(Motion * 4.f), 0, 3);
		const bool bCoverImpact = IsCoverImpact(Fx.Kind);
		const double DrawPlane = bCoverImpact ? CoverPlane : WeaponFxHeight;
		const FVector2D Delta = Fx.End - Fx.Start;
		const FVector2D Direction = Delta.IsNearlyZero() ? FVector2D(1.0, 0.0) : Delta.GetSafeNormal();
		const double Heading = FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
		const FVector2D Side(-Direction.Y, Direction.X);
		const bool bImpact = Fx.Kind == EWS2WeaponFxKind::Impact;
		const bool bMuzzle = Fx.Kind == EWS2WeaponFxKind::Muzzle;
		double AppliedMuzzleScale = 1.0;
		const bool bDartContact = (bImpact || Fx.Kind == EWS2WeaponFxKind::Deflect)
			&& Fx.Aperture == static_cast<float>(EWS2ProjectileSilhouette::Dart);
		const TCHAR* Family = WS2WeaponVisual::Profile(Fx.Style).Family;
		const bool bOmitImpact = bLayoutFixture && bImpact && (Omit == TEXT("all") || Omit == Family);
		const bool bSideArm = Fx.SourceSlot > 0 || (Fx.Kind == EWS2WeaponFxKind::WaterJet && Fx.WaterHoseSlot > 0);
		const bool bDeco = IsDecorativeWeaponFx(Fx.Kind);
		const TConstArrayView<FBox2D> Guards(Protected);
		const int32 SafePriorityGuards = FMath::Min(PriorityGuardEnd, Guards.Num());
		const int32 SafeSignalGuards = FMath::Min(BossGuardEnd, Guards.Num());
		const TConstArrayView<FBox2D> PriorityGuards = Guards.Slice(0, SafePriorityGuards);
		const TConstArrayView<FBox2D> SignalGuards = Guards.Slice(0, SafeSignalGuards);
		const auto GuardKind = [&](const FBox2D& Rect) -> const TCHAR*
		{
			if (!Rect.bIsValid)
			{
				return TEXT("none");
			}
			for (int32 Index = 0; Index < SafePriorityGuards; ++Index)
			{
				if (!Rect.Intersect(Guards[Index]))
				{
					continue;
				}
				if (Index < ShotGuardEnd) return TEXT("shot");
				if (Index < BossGuardEnd) return TEXT("warning");
				return TEXT("player");
			}
			return TEXT("none");
		};
		int32 Row = -1;
		int32 Submitted = 0;
		int32 SpritePart = 0;
		const auto Sprite = [&](const FVector2D& At, int32 SpriteRow, double Yaw, double Length, double Width,
			double ReferenceZ = ReferenceHeight)
		{
			const int32 Part = SpritePart++;
			const double ProjectionScale = ProjectScale(ReferenceZ);
			FVector Scale(Length * ProjectionScale * 0.01, Width * ProjectionScale * 0.01, 1.0);
			FVector Center = Project(At, WeaponFxHeight + 1.0, ReferenceZ);
			bool bCompact = false;
			bool bMuted = false;
			bool bConflict = false;
			FBox2D Authored(ForceInit);
			FBox2D Footprint(ForceInit);
			if (!Guards.IsEmpty())
			{
				Authored = ProjectSprite(ScreenProjection, Center, Scale, Yaw);
				Footprint = Authored;
				bConflict = Authored.bIsValid && Authored.Intersect(Viewport)
					&& WS2WeaponImpactPlacement::Intersects(Authored, Guards);
				if (bConflict && !bOldImpactLayout && (bImpact || bMuzzle))
				{
					const bool bContact = bImpact && Part == 0;
					const FVector2D Flight = Part == 0 ? Direction : (At - Fx.Start).GetSafeNormal();
					FVector2D Forward = FVector2D::ZeroVector;
					if (ScreenProjection.Project(Center + FVector(Flight * 24.0, 0.0), Forward))
					{
						Forward -= Authored.GetCenter();
					}
					const auto TryImpactOffset = [&](const FBox2D& StartingRect)
					{
						FVector2D Pixel;
						if (!ScreenProjection.Project(Center, Pixel))
						{
							return false;
						}
						const auto Confirm = [&](const FVector2D& Offset)
						{
							FVector Origin;
							FVector Ray;
							if (!ScreenProjection.Deproject(Pixel + Offset, Origin, Ray)
								|| FMath::Abs(Ray.Z) <= UE_SMALL_NUMBER)
							{
								return false;
							}
							const double Travel = (Center.Z - Origin.Z) / Ray.Z;
							if (Travel <= 0.0)
							{
								return false;
							}
							const FVector Shifted = Origin + Ray * Travel;
							const FBox2D Rect = ProjectSprite(ScreenProjection, Shifted, Scale, Yaw);
							if (!Rect.bIsValid || WS2WeaponImpactPlacement::Intersects(Rect, Guards)
								|| !WS2WeaponImpactPlacement::KeepsVisibleArea(StartingRect, Rect, Viewport)
								|| FVector2D::Distance(Rect.GetCenter(), Authored.GetCenter()) > 24.0 * PixelScale)
							{
								return false;
							}
							Center = Shifted;
							Footprint = Rect;
							return true;
						};
						return WS2WeaponImpactPlacement::FindOffset(
							StartingRect, Viewport, Guards, Forward, PixelScale, Confirm).IsSet();
					};
					if (!bImpact || bContact || !TryImpactOffset(Authored))
					{
						bCompact = true;
						Scale.X *= bContact ? 0.56 : bImpact ? 0.68 : 0.64;
						Scale.Y *= bContact ? 0.56 : bImpact ? 0.68 : 0.52;
						if (!bImpact)
						{
							// Taper muzzle flashes towards their model origin, without sliding them sideways.
							Center = Project(FMath::Lerp(Fx.Start, At, 0.64), Center.Z, ReferenceZ);
						}
						Footprint = ProjectSprite(ScreenProjection, Center, Scale, Yaw);
						// Keep the first flash at the collision point. Only the two flying fragments can fan out.
						bMuted = !Footprint.bIsValid || (bImpact && !bContact ? !TryImpactOffset(Footprint)
							: WS2WeaponImpactPlacement::Intersects(Footprint, Guards));
					}
				}
			}
			const bool bPriorityHit = bConflict && Authored.bIsValid && !PriorityGuards.IsEmpty()
				&& WS2WeaponImpactPlacement::Intersects(Authored, PriorityGuards);
			// Enemy shots, boss warnings and the player pawn stay visible. After
			// the compact/offset attempts, decoration and side-arm effects yield.
			// Only the main weapon's muzzle flash may stay (compact and dimmed).
			const bool bGuardBlocked = bPriorityHit && !(bMuzzle && !bSideArm)
				&& (!Footprint.bIsValid || WS2WeaponImpactPlacement::Intersects(Footprint, PriorityGuards));
			const TCHAR* HitGuard = bPriorityHit ? GuardKind(Authored) : TEXT("none");
			UInstancedStaticMeshComponent* Component = (bOmitImpact || bGuardBlocked)
				? nullptr : Layer(Fx.Style, Fx.Kind, SpriteRow, Frame, false, bMuted, Fx.PaletteKey, Fx.Color);
			if (Component)
			{
				WeaponFxInstanceLayers.FindOrAdd(Component).Emplace(FRotator(0.0, Yaw, 0.0), Center, Scale);
				Row = SpriteRow;
				++Submitted;
			}
			if (Footprint.bIsValid && (bLayoutFixture || (bLayoutTrace && bConflict && TracedImpactSpriteLayouts < 512)))
			{
				++TracedImpactSpriteLayouts;
				const double Moved = FVector2D::Distance(Authored.GetCenter(), Footprint.GetCenter());
				int32 Conflicts = 0;
				for (const FBox2D& Guard : Guards)
				{
					Conflicts += Footprint.Intersect(Guard) ? 1 : 0;
				}
				WS2PackageTrace::Write(FString::Printf(
					TEXT("IMPACT FX SPRITE role=%s kind=%s family=%s row=%d frame=%d age=%.5f part=%d origin=(%.3f,%.3f,%.3f) ")
					TEXT("rect=%.3f,%.3f,%.3f,%.3f authored=%.3f,%.3f,%.3f,%.3f moved=%.3f compact=%d muted=%d conflicts=%d submitted=%d"),
					HasAuthority() ? TEXT("authority") : TEXT("client"), EffectName(Fx.Kind), Family, SpriteRow, Frame, Age, Part,
					Fx.Start.X, Fx.Start.Y, Fx.StartHeight, Footprint.Min.X, Footprint.Min.Y, Footprint.Max.X, Footprint.Max.Y,
					Authored.Min.X, Authored.Min.Y, Authored.Max.X, Authored.Max.Y, Moved, bCompact ? 1 : 0,
					bMuted ? 1 : 0, Conflicts, Component ? 1 : 0));
			}
			const int32 ProtectKey = static_cast<int32>(Fx.Kind) * 8
				+ (FCString::Strcmp(HitGuard, TEXT("shot")) == 0 ? 0
					: FCString::Strcmp(HitGuard, TEXT("warning")) == 0 ? 1
					: FCString::Strcmp(HitGuard, TEXT("player")) == 0 ? 2 : 3);
			if (bSignalTrace && bPriorityHit && CanTraceProtect(ProtectKey))
			{
				int32 RemainingConflicts = 0;
				if (Footprint.bIsValid)
				{
					for (const FBox2D& Guard : Guards)
					{
						RemainingConflicts += Footprint.Intersect(Guard) ? 1 : 0;
					}
				}
				WS2PackageTrace::Write(FString::Printf(
					TEXT("SIGNAL PROTECT role=%s kind=%s family=%s slot=%d part=%d guard=%s side=%d deco=%d compact=%d muted=%d suppressed=%d submitted=%d conflicts=%d authored=%.2f,%.2f,%.2f,%.2f rect=%.2f,%.2f,%.2f,%.2f"),
					HasAuthority() ? TEXT("authority") : TEXT("client"), EffectName(Fx.Kind), Family, Fx.SourceSlot, Part, HitGuard,
					bSideArm ? 1 : 0, bDeco ? 1 : 0, bCompact ? 1 : 0, bMuted ? 1 : 0, bGuardBlocked ? 1 : 0, Component ? 1 : 0, RemainingConflicts,
					Authored.Min.X, Authored.Min.Y, Authored.Max.X, Authored.Max.Y,
					Footprint.bIsValid ? Footprint.Min.X : 0.0, Footprint.bIsValid ? Footprint.Min.Y : 0.0,
					Footprint.bIsValid ? Footprint.Max.X : 0.0, Footprint.bIsValid ? Footprint.Max.Y : 0.0));
			}
		};
		const auto Segment = [&](const FVector2D& A, const FVector2D& B, double Width, bool bCore,
			double StartZ = ReferenceHeight, double EndZ = ReferenceHeight, bool bAccent = false,
			EWS2WeaponStyle OverrideStyle = EWS2WeaponStyle::Count)
		{
			if (bAccent && (!WS2EffectDensity::AllowsAccent(Density) || AccentParticles >= AccentLimit || bOmitImpact || (bLayoutFixture && bOldImpactLayout)))
			{
				return;
			}
			const double DrawZ = DrawPlane - (bCore ? 0.0 : 1.6);
			const FVector ProjectedA = Project(A, DrawZ, StartZ, DrawPlane);
			const FVector ProjectedB = Project(B, DrawZ, EndZ, DrawPlane);
			const FVector Along = ProjectedB - ProjectedA;
			if (Along.SizeSquared() < 1.0)
			{
				return;
			}
			const double WorldWidth = Width * ProjectScale((StartZ + EndZ) * 0.5, DrawPlane);
			if (!Guards.IsEmpty())
			{
				FVector2D ScreenA, ScreenB;
				if (!ScreenProjection.Project(ProjectedA, ScreenA) || !ScreenProjection.Project(ProjectedB, ScreenB)
					|| ScreenA.ContainsNaN() || ScreenB.ContainsNaN())
				{
					return;
				}
				FBox2D Footprint(ForceInit);
				Footprint += ScreenA;
				Footprint += ScreenB;
				const FVector Perpendicular(-Along.Y, Along.X, 0.0);
				FVector2D Outer;
				const double Radius = ScreenProjection.Project(ProjectedB + Perpendicular.GetSafeNormal() * WorldWidth * 0.5, Outer)
					? FVector2D::Distance(ScreenB, Outer) : 1.5 * PixelScale;
				Footprint = Footprint.ExpandBy(Radius + PixelScale);
				if (!PriorityGuards.IsEmpty() && WS2WeaponImpactPlacement::Intersects(Footprint, PriorityGuards))
				{
					// Main weapon streams and beams may touch the player guard at their
					// own nozzle. Enemy shots, boss warnings, decoration and secondary
					// effects always clear the protected area.
						const bool bHitsSignal = !SignalGuards.IsEmpty() && WS2WeaponImpactPlacement::Intersects(Footprint, SignalGuards);
					const bool bHitsPlayer = SafePriorityGuards > SafeSignalGuards
						&& WS2WeaponImpactPlacement::Intersects(Footprint, Guards.Slice(SafeSignalGuards, SafePriorityGuards - SafeSignalGuards));
					// Owner beams and streams start at the player's eyes or nozzle and must
					// stay visible even as a secondary weapon; only real danger signals
					// (enemy shots, boss warnings) may hide them.
					const bool bOwnerBeam = Fx.Kind == EWS2WeaponFxKind::Beam || Fx.Kind == EWS2WeaponFxKind::WaterJet;
					if (bHitsSignal || (bHitsPlayer && (bDeco || bSideArm) && !bOwnerBeam))
					{
						const TCHAR* SegmentGuard = GuardKind(Footprint);
						const int32 ProtectKey = static_cast<int32>(Fx.Kind) * 8 + 4
							+ (FCString::Strcmp(SegmentGuard, TEXT("shot")) == 0 ? 0
								: FCString::Strcmp(SegmentGuard, TEXT("warning")) == 0 ? 1
								: FCString::Strcmp(SegmentGuard, TEXT("player")) == 0 ? 2 : 3);
						if (bSignalTrace && CanTraceProtect(ProtectKey))
						{
							int32 RemainingConflicts = 0;
							for (const FBox2D& Guard : Guards)
							{
								RemainingConflicts += Footprint.Intersect(Guard) ? 1 : 0;
							}
							WS2PackageTrace::Write(FString::Printf(
								TEXT("SIGNAL PROTECT role=%s kind=%s family=%s slot=%d part=segment guard=%s side=%d deco=%d compact=0 muted=0 suppressed=1 submitted=0 conflicts=%d rect=%.2f,%.2f,%.2f,%.2f"),
								HasAuthority() ? TEXT("authority") : TEXT("client"), EffectName(Fx.Kind), Family, Fx.SourceSlot,
								SegmentGuard, bSideArm ? 1 : 0, bDeco ? 1 : 0, RemainingConflicts,
								Footprint.Min.X, Footprint.Min.Y, Footprint.Max.X, Footprint.Max.Y));
						}
						return;
					}
				}
				if (bAccent && WS2WeaponImpactPlacement::Intersects(Footprint, Guards))
				{
					return;
				}
			}
			const bool bOverrideStyle = OverrideStyle < EWS2WeaponStyle::Count;
			const EWS2WeaponStyle LayerStyle = bOverrideStyle ? OverrideStyle : Fx.Style;
			const int32 LayerPalette = bOverrideStyle ? 0 : Fx.PaletteKey;
			const FLinearColor LayerTint = bOverrideStyle ? WS2WeaponVisual::Profile(LayerStyle).Tint : Fx.Color;
			if (UInstancedStaticMeshComponent* Component = Layer(LayerStyle, Fx.Kind, -1, Frame, bCore, false, LayerPalette, LayerTint))
			{
				const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X));
				const FVector Scale(Along.Size() * 0.01, WorldWidth * 0.01, 0.016);
				WeaponFxInstanceLayers.FindOrAdd(Component).Emplace(FRotator(0.0, Yaw, 0.0),
					(ProjectedA + ProjectedB) * 0.5, Scale);
				++Submitted;
				AccentParticles += bAccent ? 1 : 0;
			}
		};
		const auto EmitFan = [&](FParticleFan Fan, double ReferenceZ, double ReachScale)
		{
			const bool bRounded = HasRoundedAccent(Fx.Style) || Fx.Kind == EWS2WeaponFxKind::CoverSplash;
			const bool bGlint = Frame < 2 && !bRounded;
			const double Travel = 1.0 - FMath::Square(1.0 - Motion);
			const double Arc = 4.0 * Motion * (1.0 - Motion);
			const uint32 Seed = HashCombineFast(GetTypeHash(Fx.StartedAt), GetTypeHash(Fx.Start));
			const double Variation = (static_cast<double>(Seed & 31u) / 31.0 - 0.5) * 11.0;
			Fan.Count = WS2EffectDensity::FanCount(Fan.Count, Density);
			for (int32 Index = 0; Index < Fan.Count && AccentParticles < AccentLimit; ++Index)
			{
				const double FanUnit = (Index + 0.5) / Fan.Count * 2.0 - 1.0;
				const double Speed = 0.8 + static_cast<double>((Seed >> (5 * Index + 5)) & 7u) * 0.05;
				const FVector2D Ray = Direction.GetRotated(FanUnit * Fan.SpreadDegrees + Variation);
				const double Distance = (4.0 + Fan.Reach * Travel * Speed) * ReachScale;
				const double Length = Fan.Streak * FMath::Lerp(1.0, 0.28, Motion) * ReachScale;
				const double Height = ReferenceZ + Arc * Fan.Lift * Speed;
				const FVector2D Head = Fx.Start + Ray * Distance;
				const FVector2D Tail = Fx.Start + Ray * FMath::Max(0.0, Distance - Length);
				const double Width = Fan.Width * FMath::Lerp(1.0, 0.34, Motion);
				Segment(Tail, Head, Width, bGlint, Height - Arc * 4.0, Height, true);
			}
		};
		switch (Fx.Kind)
		{
		case EWS2WeaponFxKind::Muzzle:
		{
			const int32 SpriteRow = MuzzleRow(Fx.Style);
			const bool bPressure = SpriteRow == 3;
			const bool bFluid = SpriteRow == 2;
			// Slot 0 is the main weapon and keeps the full flash. Ring weapons
			// show a smaller, quieter signal so the main shot stays readable.
			AppliedMuzzleScale = bSideArm ? SideArmMuzzleScale : 1.0;
			// Movement-dependent scale (passed via Fx.Size, defaults to 1.0).
			const double MoveScale = Fx.Size > 0.f ? FMath::Clamp(static_cast<double>(Fx.Size), 0.85, 1.25) : 1.0;
			const double Length = FMath::Lerp(bFluid ? 27.0 : bPressure ? 29.0 : 23.0, 13.0, Motion)
				* MoveScale * AppliedMuzzleScale;
			// Seat the flash on the barrel mouth: the sprite's bright core sits in
			// its front half, so the quad centre tucks slightly into the muzzle and
			// then drifts forward while it fades.
			Sprite(Fx.Start + Direction * (-Length * 0.22 + Motion * 3.0),
				SpriteRow, Heading, Length, Length * (bPressure ? 0.57 : 0.42), Fx.StartHeight);
			FParticleFan Fan = ParticleFan(Fx.Style);
			Fan.Count = FMath::Min(bSideArm ? 1 : 2, Fan.Count);
			Fan.SpreadDegrees *= bPressure ? 0.78 : 0.44;
			Fan.Width *= 0.68;
			EmitFan(Fan, Fx.StartHeight, (bFluid ? 0.56 : 0.49) * (bSideArm ? 0.55 : 1.0));
			const double MuzzleScale = MoveScale * AppliedMuzzleScale;
			if (Fx.Style == EWS2WeaponStyle::Ember)
			{
				// Fire reads as flame tongues with a hot core, not as an orange water splash.
				const double Flicker = 1.0 + 0.14 * FMath::Sin(Now * 39.0 + static_cast<double>(Fx.StartedAt) * 19.0);
				for (int32 Tongue = 0; Tongue < 3; ++Tongue)
				{
					const double Angle = (Tongue - 1) * 16.0 + 6.0 * FMath::Sin(Now * 31.0 + Tongue * 2.3 + Fx.Start.X * 0.03);
					const FVector2D FlameDir = Direction.GetRotated(Angle);
					const FVector2D Base = Fx.Start + Direction * (2.0 + Tongue * 3.0);
					const double Reach = (20.0 + Tongue * 8.0 + Motion * 9.0) * MuzzleScale * Flicker;
					const FVector2D Tip = Base + FlameDir * Reach;
					const double BaseZ = Fx.StartHeight + 1.0 + Tongue;
					const double TipZ = Fx.StartHeight + (15.0 + Tongue * 5.0) * Flicker;
					Segment(Base, Tip, 7.0 * MuzzleScale, false, BaseZ, TipZ);
					Segment(FMath::Lerp(Base, Tip, 0.08), FMath::Lerp(Base, Tip, 0.70),
						2.7 * MuzzleScale, true, BaseZ + 2.0, TipZ + 1.0);
				}
			}
			else if (Fx.Style == EWS2WeaponStyle::Frost)
			{
				// Sharp ice splinters instead of round sparks.
				for (int32 Shard = 0; Shard < 3; ++Shard)
				{
					const double Angle = (Shard - 1) * 17.0;
					const FVector2D ShardDir = Direction.GetRotated(Angle);
					const double Reach = (18.0 + Shard * 4.0 + Motion * 6.0) * MuzzleScale;
					Segment(Fx.Start + Direction * 3.0, Fx.Start + ShardDir * Reach,
						4.0 * MuzzleScale, false, Fx.StartHeight, Fx.StartHeight + (3.0 + Shard) * MuzzleScale);
					Segment(Fx.Start + Direction * 5.0, Fx.Start + ShardDir * Reach * 0.72,
						1.7 * MuzzleScale, true, Fx.StartHeight + 1.0, Fx.StartHeight + 3.0);
				}
			}
			else if (Fx.Style == EWS2WeaponStyle::Storm || Fx.Style == EWS2WeaponStyle::Plasma)
			{
				// Forked muzzle arc: short jagged bolts leave the barrel with the shot.
				for (int32 Bolt = 0; Bolt < 2; ++Bolt)
				{
					const double Sign = Bolt == 0 ? -1.0 : 1.0;
					FVector2D Previous = Fx.Start + Direction * 3.0;
					for (int32 Node = 1; Node <= 3; ++Node)
					{
						const double Along = (7.0 + Node * 7.0) * MuzzleScale;
						const double Zig = Sign * ((Node & 1) ? 5.5 : -4.0) * MuzzleScale;
						const FVector2D Next = Fx.Start + Direction * Along + Side * Zig;
						const double Z = Fx.StartHeight + Node * 1.6;
						Segment(Previous, Next, (Node == 1 ? 3.0 : 2.1) * MuzzleScale, Node == 2, Z - 1.6, Z);
						Previous = Next;
					}
				}
			}
			break;
		}
		case EWS2WeaponFxKind::Impact:
		{
			const double Size = Fx.Size * FMath::Lerp(0.74, 0.91, Motion);
			FParticleFan Fan = ParticleFan(Fx.Style);
			if (bDartContact)
			{
				// The tip remains at the authoritative enemy contact. A short shaft and
				// fletching stay visible for the impact, even when the flash is dimmed
				// to avoid obscuring the hit marker.
				const FVector2D Tail = Fx.Start - Direction * 25.0;
				const double ShaftWidth = FMath::Lerp(3.2, 1.7, Motion);
				Segment(Tail, Fx.Start, ShaftWidth, true, Fx.StartHeight, Fx.StartHeight);
				Segment(Tail - Side * 5.0, Tail + Direction * 7.0, ShaftWidth * 0.8, false, Fx.StartHeight, Fx.StartHeight);
				Segment(Tail + Side * 5.0, Tail + Direction * 7.0, ShaftWidth * 0.8, false, Fx.StartHeight, Fx.StartHeight);
				Sprite(Fx.Start, 1, Heading, Size * 0.78, Size * 0.38, Fx.StartHeight);
				Fan = {25.0, 31.0, 13.0, 15.0, 2.45, 2};
				EmitFan(Fan, Fx.StartHeight, FMath::Clamp(Size / 43.0, 0.78, 1.32));
				const double DartSizeScale = FMath::Clamp(Size / 48.0, 0.62, 1.35);
				const double DartTravel = 1.0 - FMath::Square(1.0 - Motion);
				if (Fx.Style == EWS2WeaponStyle::Ember)
				{
					// Glutpfeile: short flame licks at the arrow tip, tinted by the recipe.
					for (int32 Tongue = 0; Tongue < 2; ++Tongue)
					{
						const double Angle = (Tongue == 0 ? -1.0 : 1.0) * 24.0;
						const FVector2D FlameDir = Direction.GetRotated(Angle);
						const FVector2D Tip = Fx.Start + FlameDir * (11.0 + 8.0 * DartTravel) * DartSizeScale;
						Segment(Fx.Start + FlameDir * 2.0, Tip, 4.4 * DartSizeScale, false,
							Fx.StartHeight + 1.0, Fx.StartHeight + (11.0 + 5.0 * DartTravel) * DartSizeScale);
						Segment(Fx.Start + FlameDir * 3.0, FMath::Lerp(Fx.Start, Tip, 0.64), 1.8 * DartSizeScale, true,
							Fx.StartHeight + 2.0, Fx.StartHeight + 6.0 * DartSizeScale);
					}
				}
				if (!Fx.FusionId.IsNone() && Fx.Style == EWS2WeaponStyle::Ember
					&& WS2WeaponVisual::FusionElementContains(Fx.FusionId.ToString(), TEXT("ice")))
				{
					// Fire+ice fusion (element "fire_ice"): fire burst plus frost shards on the same arrow contact.
					for (const double SideSign : {-1.0, 1.0})
					{
						const FVector2D ShardDir = Direction.GetRotated(SideSign * 34.0);
						Segment(Fx.Start + ShardDir * 3.0, Fx.Start + ShardDir * (18.0 + 11.0 * DartTravel) * DartSizeScale,
							3.4 * DartSizeScale, false, Fx.StartHeight + 3.0, Fx.StartHeight + 11.0 * DartSizeScale,
							true, EWS2WeaponStyle::Frost);
					}
				}
				break;
			}
			const int32 StyleRow = MuzzleRow(Fx.Style);
			const int32 ContactRow = StyleRow == 0 ? 1 : StyleRow;
			const bool bFluid = Fx.Style == EWS2WeaponStyle::Water;
			const bool bPressure = ContactRow == 3;
			Sprite(Fx.Start, ContactRow, Heading, Size * (bPressure ? 1.08 : 1.0), Size * (bFluid ? 0.85 : 0.68), Fx.StartHeight);
			const double Travel = 1.0 - FMath::Square(1.0 - Motion);
			const double Sign = (GetTypeHash(Fx.StartedAt) & 1u) == 0 ? -1.0 : 1.0;
			const FVector2D Drift = (Direction * (bFluid ? 0.52 : 0.8) + Side * Sign) * Travel * Size * 0.60;
			if (WS2EffectDensity::AllowsSecondaryEffects(Density))
			{
				Sprite(Fx.Start + Drift, ContactRow, Heading + Sign * (bFluid ? 53.0 : 34.0),
					Size * 0.43, Size * (bFluid ? 0.34 : 0.22), Fx.StartHeight + Travel * (bFluid ? 14.0 : 4.0));
			}
			Fan.Count = FMath::Min(Fan.Count, 3);
			EmitFan(Fan, Fx.StartHeight, FMath::Clamp(Size / 48.0, 0.60, 1.08));
			const double SizeScale = FMath::Clamp(Size / 48.0, 0.62, 1.35);
			const double HitTravel = 1.0 - FMath::Square(1.0 - Motion);
			if (Fx.Style == EWS2WeaponStyle::Ember)
			{
				// Upward licking flames plus a hot white-orange core make fire impacts unmistakable.
				for (int32 Tongue = 0; Tongue < 3; ++Tongue)
				{
					const double Angle = (Tongue - 1) * 25.0 + 8.0 * FMath::Sin(Now * 29.0 + Tongue * 1.9 + Fx.StartedAt);
					const FVector2D FlameDir = Direction.GetRotated(Angle);
					const FVector2D Base = Fx.Start + FlameDir * 2.0;
					const double Reach = (12.0 + 16.0 * HitTravel) * SizeScale * (0.88 + 0.14 * Tongue);
					const FVector2D Tip = Base + FlameDir * Reach;
					const double Rise = Fx.StartHeight + (16.0 + 11.0 * HitTravel) * SizeScale;
					Segment(Base, Tip, 6.4 * SizeScale * FMath::Lerp(1.0, 0.72, Motion), false, Fx.StartHeight, Rise);
					Segment(FMath::Lerp(Base, Tip, 0.10), FMath::Lerp(Base, Tip, 0.68),
						2.5 * SizeScale, true, Fx.StartHeight + 2.0, Rise * 0.72 + Fx.StartHeight * 0.28);
				}
			}
			else if (Fx.Style == EWS2WeaponStyle::Frost)
			{
				for (int32 Shard = 0; Shard < 3; ++Shard)
				{
					const double Angle = (Shard - 1) * 46.0 + 7.0 * FMath::Sin(Fx.StartedAt * 11.0 + Shard);
					const FVector2D ShardDir = Direction.GetRotated(Angle);
					const double Reach = (11.0 + 15.0 * HitTravel) * SizeScale * (Shard == 1 ? 1.12 : 0.88);
					Segment(Fx.Start, Fx.Start + ShardDir * Reach, 4.2 * SizeScale * (1.0 - 0.35 * Motion),
						false, Fx.StartHeight, Fx.StartHeight + (7.0 + 6.0 * HitTravel) * SizeScale);
					Segment(Fx.Start + ShardDir * 2.0, Fx.Start + ShardDir * Reach * 0.72,
						1.7 * SizeScale, true, Fx.StartHeight + 1.0, Fx.StartHeight + (7.0 + 5.0 * HitTravel) * SizeScale);
				}
			}
			else if (Fx.Style == EWS2WeaponStyle::Storm || Fx.Style == EWS2WeaponStyle::Plasma)
			{
				for (int32 Bolt = 0; Bolt < 2; ++Bolt)
				{
					const FVector2D BoltDir = Direction.GetRotated((Bolt == 0 ? -1.0 : 1.0) * (52.0 + 12.0 * HitTravel));
					const double Reach = (11.0 + 13.0 * HitTravel) * SizeScale;
					const FVector2D Bend = Side * ((Bolt == 0 ? -1.0 : 1.0) * 4.0 * SizeScale);
					Segment(Fx.Start + BoltDir * 3.0, Fx.Start + BoltDir * Reach * 0.55 + Bend,
						2.8 * SizeScale, false, Fx.StartHeight + 2.0, Fx.StartHeight + 5.0);
					Segment(Fx.Start + BoltDir * Reach * 0.55 + Bend, Fx.Start + BoltDir * Reach,
						1.5 * SizeScale, true, Fx.StartHeight + 5.0, Fx.StartHeight + 3.0);
				}
			}
			else if (Fx.Style == EWS2WeaponStyle::Toxin)
			{
				// Toxic droplets drift upward like bubbles out of the hit.
				for (int32 Bubble = 0; Bubble < 3; ++Bubble)
				{
					const FVector2D BubbleDir = Direction.GetRotated((Bubble - 1) * 42.0);
					const FVector2D Center = Fx.Start + BubbleDir * (7.0 + 9.0 * HitTravel) * SizeScale;
					const double Rise = (7.0 + 8.0 * HitTravel) * (0.7 + 0.25 * Bubble);
					Segment(Center, Center + Direction * 0.8, 4.6 * SizeScale * (1.0 - 0.3 * Motion), false,
						Fx.StartHeight + Rise, Fx.StartHeight + Rise + 2.5);
				}
			}
			break;
		}
		case EWS2WeaponFxKind::Deflect:
		{
			// Follow the reflected flight vector of a glancing strike.
			const bool bWater = Fx.Style == EWS2WeaponStyle::Water;
			const double Travel = 4.0 + Motion * Fx.Size * (bDartContact ? 1.32 : 1.0);
			const double Spread = bDartContact ? 13.0 : bWater ? 65.0 : 36.0;
			for (const double Sign : {-1.0, 1.0})
			{
				const FVector2D Ricochet = Direction.GetRotated(Sign * Spread);
				const FVector2D End = Fx.Start + Ricochet * Travel;
				const FVector2D Tail = End - Ricochet * FMath::Lerp(bDartContact ? 19.0 : 12.0, 2.5, Motion);
				const double Height = Fx.StartHeight + 44.0 * Motion * (1.0 - Motion);
				Segment(Tail, End, FMath::Lerp(bWater ? 4.7 : 3.1, 0.9, Motion), false, Height, Height);
				if (!bWater)
				{
					Segment(FMath::Lerp(Tail, End, 0.31), End, FMath::Lerp(2.15, 0.65, Motion), true, Height, Height, true);
				}
			}
			break;
		}
		case EWS2WeaponFxKind::CoverSpark:
		case EWS2WeaponFxKind::CoverSplash:
		{
			const bool bSplash = Fx.Kind == EWS2WeaponFxKind::CoverSplash;
			const double DefaultReach = bSplash ? 35.0 : 32.0;
			const double Reach = FMath::Clamp(Fx.Size > 0.f ? static_cast<double>(Fx.Size) : DefaultReach, 22.0, 54.0);
			const double Travel = 1.0 - FMath::Square(1.0 - Motion);
			const double Spread = bSplash ? 76.0 : 57.0;
			const double Length = bSplash ? FMath::Lerp(15.0, 5.0, Motion) : FMath::Lerp(11.0, 3.5, Motion);
			const double Width = bSplash ? FMath::Lerp(5.4, 1.8, Motion) : FMath::Lerp(3.9, 1.2, Motion);
			const FVector2D Contact = Fx.Start + Direction * 1.2;
			const double Height = Fx.StartHeight;
			const int32 CoverRays = Density == WS2EffectDensity::ELevel::Reduced ? 2
				: Density == WS2EffectDensity::ELevel::Minimal ? 1 : 3;
			for (int32 RayIndex = 0; RayIndex < CoverRays; ++RayIndex)
			{
				const double RayFactor = CoverRays == 1 ? 0.0 : CoverRays == 2 ? (RayIndex == 0 ? -1.0 : 1.0) : (RayIndex - 1);
				const double Angle = RayFactor * 0.85;
				const FVector2D Out = Direction.GetRotated(Angle * Spread);
				const double Distance = 8.0 + Reach * Travel * (1.0 - 0.30 * FMath::Abs(Angle));
				const FVector2D End = Contact + Out * Distance;
				const FVector2D Tail = Contact + Out * FMath::Max(0.0, Distance - Length);
				Segment(Tail, End, Width, false, Height, Height);
				Segment(FMath::Lerp(Tail, End, 0.15), FMath::Lerp(Tail, End, 0.90),
					Width * 0.43, true, Height, Height);
			}
			FParticleFan Fan = ParticleFan(bSplash ? EWS2WeaponStyle::Water : EWS2WeaponStyle::Brass);
			Fan.Count = 2;
			EmitFan(Fan, Height, Reach / 56.0);
			break;
		}
		case EWS2WeaponFxKind::Beam:
		{
			if (Fx.Style == EWS2WeaponStyle::Toxin)
			{
				// Giftblick: thick twin beams with a white-hot core, a wide outer
				// glow, bright eye flares and a small burst at the impact point.
				const double Shock = FMath::Clamp(Motion / 0.12, 0.0, 1.0);
				const double Width = FMath::Lerp(4.4, 1.35, Motion) * (1.0 + 0.22 * Shock);
				const double Length = Delta.Size();
				const double BrightStart = FMath::Min(Length, 22.0);
				const FVector2D Aim = Length > 1.0 ? Delta / Length : FVector2D(1.0, 0.0);
				const FVector2D BeamSide = FVector2D(-Aim.Y, Aim.X);
				for (const double EyeSide : {-1.0, 1.0})
				{
					const FVector2D Eye = Fx.Start + BeamSide * EyeSide * 4.7;
					const FVector2D End = Fx.End + BeamSide * EyeSide * 3.2;
					const FVector2D GlowTip = Eye + Aim * BrightStart;
					Segment(Eye, End, Width * 1.8, false, Fx.StartHeight);
					Segment(Eye, End, Width * 0.72, true, Fx.StartHeight);
					Segment(Eye, GlowTip, Width * 1.45, true, Fx.StartHeight, Fx.StartHeight);
				}
				// Eye flash and impact burst grow in the first frames so the cast
				// reads instantly even before the beam finishes extending.
				const double Burst = 1.0 - FMath::Square(1.0 - Shock);
				const int32 Spokes = 6;
				for (int32 Spoke = 0; Spoke < Spokes; ++Spoke)
				{
					const double Angle = Spoke * (2.0 * UE_DOUBLE_PI / Spokes) + 0.35;
					const FVector2D Ray(FMath::Cos(Angle), FMath::Sin(Angle));
					const double Inner = 5.0 + Burst * 9.0;
					const double Outer = Inner + (8.0 + Burst * 14.0) * FMath::Lerp(1.0, 0.45, Motion);
					Segment(Fx.End + Ray * Inner, Fx.End + Ray * Outer, FMath::Lerp(3.2, 1.1, Motion), true, Fx.StartHeight, Fx.StartHeight);
				}
				for (const double EyeSide : {-1.0, 1.0})
				{
					const FVector2D Eye = Fx.Start + BeamSide * EyeSide * 4.7;
					const double Flare = (5.0 + 7.0 * Burst) * FMath::Lerp(1.0, 0.55, Motion);
					Segment(Eye - BeamSide * Flare, Eye + BeamSide * Flare, 2.2, true, Fx.StartHeight, Fx.StartHeight);
					Segment(Eye - Aim * Flare * 0.6, Eye + Aim * Flare, 2.2, true, Fx.StartHeight, Fx.StartHeight);
				}
				break;
			}
			const double Width = FMath::Lerp(5.4, 1.05, Motion);
			const FVector2D Tip = FMath::Lerp(Fx.Start, Fx.End, 0.79);
			const double TipHeight = FMath::Lerp(static_cast<double>(Fx.StartHeight), ReferenceHeight, 0.79);
			Segment(Fx.Start, Tip, Width * 1.8, false, Fx.StartHeight, TipHeight);
			Segment(Tip, Fx.End, Width * 0.78, false, TipHeight);
			Segment(Fx.Start, Tip, Width * 0.46, true, Fx.StartHeight, TipHeight);
			Segment(Tip, Fx.End, Width * 0.24, true, TipHeight);
			if (Fx.Style == EWS2WeaponStyle::Rail)
			{
				// Twin guide rails frame the white-hot slug trail.
				const FVector2D Aim = Delta.IsNearlyZero() ? Direction : Delta.GetSafeNormal();
				const FVector2D BeamSide(-Aim.Y, Aim.X);
				for (const double Sign : {-1.0, 1.0})
				{
					Segment(Fx.Start + BeamSide * Sign * 4.4, Tip + BeamSide * Sign * 3.1, 1.5, true,
						Fx.StartHeight, TipHeight, true);
				}
			}
			else if (Fx.Style == EWS2WeaponStyle::Plasma)
			{
				// Plasma helix wraps the core with alternating bright nodes.
				const FVector2D Aim = Delta.IsNearlyZero() ? Direction : Delta.GetSafeNormal();
				const FVector2D BeamSide(-Aim.Y, Aim.X);
				FVector2D Previous = Fx.Start;
				double PreviousZ = Fx.StartHeight;
				const int32 Nodes = 5;
				for (int32 Node = 1; Node <= Nodes; ++Node)
				{
					const double T = 0.82 * Node / Nodes;
					const double Coil = FMath::Sin(T * 23.0 - Now * 21.0 + Node * 1.3) * 5.2;
					const FVector2D Next = Fx.Start + Aim * (Delta.Size() * T) + BeamSide * Coil;
					const double Z = FMath::Lerp(static_cast<double>(Fx.StartHeight), TipHeight, T) + 2.4;
					Segment(Previous, Next, 1.9, (Node & 1) == 0, PreviousZ, Z, true);
					Previous = Next;
					PreviousZ = Z;
				}
			}
			break;
		}
		case EWS2WeaponFxKind::WaterJet:
		{
			// The feed stays continuous while lighter streaks and drifting spray mark the flow.
			const bool bHose = Fx.WaterHoseSeconds > 0.f;
			double Front = WS2WeaponVisual::WaterJetFront(Fx, Age);
			const double Span = Delta.Size();
			if (Front <= 0.0 || Span < UE_SMALL_NUMBER)
			{
				break;
			}
			const double Flow = bHose ? FMath::SmoothStep(0.0, 0.085,
				static_cast<double>(Fx.WaterHoseSeconds) - Age)
				: 1.0 - 0.65 * FMath::SmoothStep(0.61, 1.0, static_cast<double>(Motion));
			const double PhaseTime = bHose ? FMath::Fmod(static_cast<double>(Age) * 2.4, 12.0)
				: static_cast<double>(Motion);
			const double Width = FMath::Clamp(static_cast<double>(Fx.Size) * 0.67, 10.0, 28.0);
			const double FlowAngle = PhaseTime * 2.0 * UE_PI;
			const double Spread = FMath::DegreesToRadians(FMath::Clamp(static_cast<double>(Fx.Aperture), 6.0, 85.0));
			const auto HeightAt = [&](double T)
			{
				return FMath::Lerp(static_cast<double>(Fx.StartHeight), 31.0, T * T) + 32.0 * T * (1.0 - T);
			};
			const auto CenterAt = [&](double T)
			{
				const double Ripple = FMath::Sin(T * 15.0 - FlowAngle) * Width * 0.10 * T;
				const FVector2D Center = bHose
					? WS2WeaponVisual::WaterHoseCenter(ReplicatedFx, Fx.Start, Fx.End, Now, T)
					: FMath::Lerp(Fx.Start, Fx.End, T);
				return Center + Side * Ripple;
			};
			const int32 Sections = bHose ? 7 : 9;
			if (HoseArena && ReplicatedFx.HoseSampleAt > ReplicatedFx.PreviousHoseAt)
			{
				FVector2D Previous = HoseArena->WorldToArena(CenterAt(0.0));
				for (int32 Section = 1; Section <= Sections; ++Section)
				{
					const double EndT = Front * Section / Sections;
					const FVector2D Next = HoseArena->WorldToArena(CenterAt(EndT));
					WS2ProjectileCover::FHit Cover;
					if (WS2ProjectileCover::FirstContact(Previous, Next, 0.f, HoseArena->Blocks, Cover))
					{
						Front *= (Section - 1 + Cover.Time) / Sections;
						break;
					}
					Previous = Next;
				}
			}
			const auto StrandAt = [&](double T, double Phase)
			{
				return CenterAt(T) + Side * (FMath::Sin(T * 24.0 - FlowAngle + Phase)
					* Width * (0.035 + T * 0.105));
			};
			for (int32 Section = 0; Section < Sections; ++Section)
			{
				// Layer sections slightly across their joins while keeping both ends on the simulated pulse.
				const double A = Front * FMath::Max(0.0, (Section - 0.12) / Sections);
				const double B = Front * FMath::Min(1.0, (Section + 1.12) / Sections);
				const double Pulse = 0.96 + 0.04 * FMath::Sin(B * 18.0 - FlowAngle);
				const double Band = Width * Pulse * Flow * FMath::Lerp(0.50, 0.97, B);
				Segment(CenterAt(A), CenterAt(B), Band, false, HeightAt(A), HeightAt(B));
				// Readable white-cyan pressure core inside the translucent hose body.
				if (Band > 2.0)
				{
					Segment(CenterAt(A), CenterAt(B), Band * 0.32, true, HeightAt(A) + 1.8, HeightAt(B) + 1.8);
				}
				if (bHose)
				{
					const double Sparkle = 0.5 + 0.5 * FMath::Sin(Section * 2.19 - FlowAngle * 2.0);
					const double Head = FMath::Lerp(A, B, FMath::Lerp(0.53, 0.89, Sparkle));
					Segment(StrandAt(A, 0.0), StrandAt(Head, 0.0), Band * FMath::Lerp(0.13, 0.25, Sparkle),
						true, HeightAt(A) + 1.5, HeightAt(Head) + 1.5);
				}
				else
				{
					Segment(StrandAt(A, 0.0), StrandAt(B, 0.0), Band * 0.21, true, HeightAt(A) + 1.5, HeightAt(B) + 1.5);
					Segment(StrandAt(A, UE_PI), StrandAt(B, UE_PI), Band * 0.085, true,
						HeightAt(A) + 1.3, HeightAt(B) + 1.3, true);
				}
			}
			const int32 Drops = bHose
				? (Density == WS2EffectDensity::ELevel::Reduced ? 3 : Density == WS2EffectDensity::ELevel::Minimal ? 2 : 5)
				: (Density == WS2EffectDensity::ELevel::Reduced ? 4 : Density == WS2EffectDensity::ELevel::Minimal ? 2 : 8);
			for (int32 Drop = 0; Drop < Drops; ++Drop)
			{
				const double Phase = FMath::Fmod(PhaseTime + Drop * 0.318, 1.0);
				const double Ahead = Front * FMath::Lerp(0.35, 1.0, Phase);
				const double SideSign = Drop % 2 == 0 ? -1.0 : 1.0;
				const double Fling = FMath::Tan(Spread * 0.32) * Span * Phase * Phase * (0.27 + 0.12 * (Drop % 4));
				const FVector2D Tip = CenterAt(Ahead) + Side * SideSign * (Width * 0.38 + Fling);
				const FVector2D Drift = (Direction * (7.0 + 6.0 * Phase) + Side * SideSign * 5.0) * Flow;
				Segment(Tip - Drift, Tip, FMath::Lerp(5.7, 1.7, Phase) * Flow, Phase < 0.25,
					HeightAt(Ahead) + 24.0 * Phase * (1.0 - Phase), HeightAt(Ahead), true);
			}
			if (Fx.Style == EWS2WeaponStyle::Storm && Front > 0.04)
			{
				// Storm-styled water fusion (recipe style "storm"): two forked lightning coils travel along the water jet.
				const bool bSecondary = WS2EffectDensity::AllowsSecondaryEffects(Density);
				for (int32 Arc = 0; Arc < 2; ++Arc)
				{
					const double ArcPhase = Arc * 1.9 + FlowAngle * 0.7;
					const int32 Nodes = 8;
					FVector2D Previous = CenterAt(Front * 0.06);
					double PreviousZ = HeightAt(Front * 0.06) + 4.0;
					for (int32 Node = 1; Node <= Nodes; ++Node)
					{
						const double T = Front * (0.06 + 0.94 * Node / Nodes);
						const double Jitter = FMath::Sin(T * 43.0 - FlowAngle * 1.8 + ArcPhase + Node * 2.1)
							* Width * (Arc == 0 ? 0.82 : 0.64);
						const FVector2D Next = CenterAt(T) + Side * Jitter;
						const double Z = HeightAt(T) + 3.0 + 2.6 * FMath::Sin(Node * 1.7 + ArcPhase);
						const bool bHot = Arc == 0 && (Node % 3 == 0);
						Segment(Previous, Next, (Arc == 0 ? 3.4 : 2.2) * Flow * (bHot ? 1.15 : 0.9), bHot,
							PreviousZ, Z, false, EWS2WeaponStyle::Storm);
						if (Arc == 0 && bSecondary && Node == 4)
						{
							const double Sign = FMath::Sin(ArcPhase) >= 0.0 ? 1.0 : -1.0;
							Segment(Next, Next + Side * Sign * Width * 0.62 - Direction * 4.0, 1.8, false,
								Z, Z + 8.0, true, EWS2WeaponStyle::Storm);
						}
						Previous = Next;
						PreviousZ = Z;
					}
				}
			}
			if (bHose && Front * Span >= Width * 1.5)
			{
				for (int32 Puff = 0; Puff < 1 && AccentParticles < AccentLimit; ++Puff)
				{
					const double Drift = FMath::Fmod(PhaseTime + 0.51 * Puff, 1.0);
					const double T = Front * FMath::Lerp(0.48, 0.86, Drift);
					const double Sign = Puff == 0 ? -1.0 : 1.0;
					const int32 Before = Submitted;
					Sprite(CenterAt(T) + Side * Sign * Width * FMath::Lerp(0.21, 0.67, Drift), 2,
						Heading + Sign * 16.0, Width * FMath::Lerp(1.18, 2.42, Drift),
						Width * FMath::Lerp(0.76, 1.48, Drift), HeightAt(T) + 8.0 * Drift);
					AccentParticles += Submitted - Before;
				}
			}
			// Older one-shot water cues have an authored endpoint splash.
			// Maintained streams splash at actual enemy or cover contacts.
			if (!bHose && Front >= 0.97)
			{
				const double FoamSize = (32.0 + 35.0 * Motion) * Width / 24.0;
				Sprite(Fx.End, 2, Heading, FoamSize, FoamSize * 0.71, 20.0);
			}
			break;
		}
		case EWS2WeaponFxKind::Link:
		{
			const double Span = FVector2D::Distance(Fx.Start, Fx.End);
			const double Break = FMath::Min(17.0, Span * 0.08);
			const double Phase = FMath::Sin((Motion * 2.15 + 0.18) * UE_PI);
			const FVector2D Joints[] = {Fx.Start, FMath::Lerp(Fx.Start, Fx.End, 0.27) + Side * Break * Phase,
				FMath::Lerp(Fx.Start, Fx.End, 0.63) - Side * Break * Phase * 0.68, Fx.End};
			const double Heights[] = {Fx.StartHeight, FMath::Lerp(static_cast<double>(Fx.StartHeight), ReferenceHeight, 0.27),
				FMath::Lerp(static_cast<double>(Fx.StartHeight), ReferenceHeight, 0.63), ReferenceHeight};
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Joints) - 1; ++Index)
			{
				Segment(Joints[Index], Joints[Index + 1], FMath::Lerp(5.4, 1.45, Motion), false, Heights[Index], Heights[Index + 1]);
				Segment(Joints[Index], Joints[Index + 1], FMath::Lerp(1.9, 0.65, Motion), true, Heights[Index], Heights[Index + 1]);
			}
			if (Fx.Style == EWS2WeaponStyle::Storm || Fx.Style == EWS2WeaponStyle::Plasma || Fx.Style == EWS2WeaponStyle::Gravity)
			{
				// Short side forks make chain lightning read as electricity, not a string of dashes.
				const FVector2D ForkOrigin = FMath::Lerp(Fx.Start, Fx.End, 0.42) - Side * Break * 0.38 * Phase;
				const double ForkZ = FMath::Lerp(static_cast<double>(Fx.StartHeight), ReferenceHeight, 0.42);
				const double ForkReach = FMath::Min(34.0, Span * 0.22);
				Segment(ForkOrigin, ForkOrigin + Direction.GetRotated(36.0) * ForkReach, 2.4, false, ForkZ, ForkZ + 8.0, true);
				Segment(ForkOrigin, ForkOrigin + Direction.GetRotated(-32.0) * ForkReach * 0.78, 1.7, true, ForkZ, ForkZ + 4.0, true);
			}
			break;
		}
		case EWS2WeaponFxKind::Sweep:
		{
			const double Arc = FMath::Clamp(Fx.Aperture, 5.f, 360.f);
			const double Start = -Arc * 0.5 + Arc * FMath::Max(0.f, (Motion - 0.28f) * 1.15f);
			const double End = -Arc * 0.5 + Arc * FMath::Min(1.f, (Motion + 0.39f) * 1.45f);
			const int32 Pieces = Density == WS2EffectDensity::ELevel::Reduced ? 6
				: Density == WS2EffectDensity::ELevel::Minimal ? 4 : 10;
			FVector2D A = Fx.Start + Direction.GetRotated(Start) * Fx.Size;
			for (int32 Index = 1; Index <= Pieces; ++Index)
			{
				const double AlongArc = Index / double(Pieces);
				const FVector2D B = Fx.Start + Direction.GetRotated(FMath::Lerp(Start, End, AlongArc)) * Fx.Size;
				const double Taper = FMath::Lerp(0.42, 1.0, AlongArc);
				Segment(A, B, FMath::Lerp(7.1, 1.55, Motion) * Taper, false);
				Segment(A, B, FMath::Lerp(2.6, 0.72, Motion) * Taper, true);
				A = B;
			}
			break;
		}
		case EWS2WeaponFxKind::Ring:
		{
			const double Radius = Fx.Size * FMath::Lerp(0.72, 1.0, Motion);
			const double Width = FMath::Lerp(4.3, 1.5, Motion);
			for (int32 Quadrant = 0; Quadrant < 4; ++Quadrant)
			{
				const double StartAngle = Quadrant * 90.0 + Motion * 12.0;
				FVector2D Previous = Fx.Start + FVector2D(Radius, 0.0).GetRotated(StartAngle);
				for (int32 Piece = 1; Piece <= 4; ++Piece)
				{
					const FVector2D Next = Fx.Start + FVector2D(Radius, 0.0).GetRotated(StartAngle + 16.0 * Piece);
					Segment(Previous, Next, Width, Piece == 3, 14.0, 14.0);
					Previous = Next;
				}
			}
			break;
		}
		case EWS2WeaponFxKind::LaserOrbit:
		{
			// Two rotating cutting arcs (43 deg each, opposite heads) at the real
			// aura radius. The server hit test reads the same shared geometry.
			const double Radius = Fx.Size;
			for (int32 Arm = 0; Arm < WS2WeaponVisual::LaserOrbitArcCount; ++Arm)
			{
				const double Head = WS2WeaponVisual::LaserOrbitHeadAngle(Now, Arm);
				FVector2D Previous = Fx.Start + FVector2D(Radius, 0.0).GetRotated(Head - WS2WeaponVisual::LaserOrbitArcSpanDegrees);
				for (int32 Piece = 1; Piece <= 5; ++Piece)
				{
					const double Along = Piece / 5.0;
					const FVector2D Next = Fx.Start + FVector2D(Radius, 0.0).GetRotated(
						Head - WS2WeaponVisual::LaserOrbitArcSpanDegrees * (1.0 - Along));
					const double Width = FMath::Lerp(1.8, 5.2, Along) * FMath::Lerp(1.0, 0.72, Motion);
					Segment(Previous, Next, Width, Piece >= 4, 23.0, 23.0);
					Previous = Next;
				}
			}
			break;
		}
		case EWS2WeaponFxKind::CrateBurst:
		{
			// Four fragments on a narrower break: the same read as before, without
			// filling a crowded screen corner.
			const double Diameter = Fx.Size * FMath::Lerp(0.58, 1.08, Motion);
			Sprite(Fx.Start, 3, 0.0, Diameter, Diameter, Fx.StartHeight);
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const double FragmentHeading = Index * 90.0 + 13.0;
				const FVector2D Travel = FVector2D(1.0, 0.0).GetRotated(FragmentHeading);
				const double Reach = Fx.Size * (0.42 + 0.05 * (Index % 2));
				const FVector2D End = Fx.Start + Travel * (7.0 + Reach * Motion);
				const double Height = Fx.StartHeight + FMath::Sin(UE_PI * Motion) * (11.0 + 4.0 * (Index % 2));
				Segment(End - Travel * FMath::Lerp(14.0, 5.0, Motion), End,
					FMath::Lerp(4.6, 1.35, Motion), Index % 2 == 0, Height - 3.0, Height);
			}
			break;
		}
		case EWS2WeaponFxKind::EnemyDefeat:
			break;
		}

		if (Submitted == 0)
		{
			continue;
		}
		const int32 Kind = static_cast<int32>(Fx.Kind);
		const int32 TraceKey = static_cast<int32>(Fx.Style) * EffectTraceStride + Kind * 4 + Frame;
		if (bTrace && Fx.Kind == EWS2WeaponFxKind::Muzzle && TracedMuzzleEvents.Num() < 128)
		{
			const uint32 Event = HashCombineFast(GetTypeHash(Fx.StartedAt), GetTypeHash(Fx.Start));
			if (!TracedMuzzleEvents.Contains(Event))
			{
				TracedMuzzleEvents.Add(Event);
				WS2PackageTrace::Write(FString::Printf(
					TEXT("WEAPON FX ANCHOR role=%s family=%s kind=muzzle slot=%d origin=(%.2f,%.2f,%.2f) started=%.5f"),
					HasAuthority() ? TEXT("authority") : TEXT("client"), WS2WeaponVisual::Profile(Fx.Style).Family,
					Fx.SourceSlot, Fx.Start.X, Fx.Start.Y, Fx.StartHeight, Fx.StartedAt));
			}
		}
		if (bTrace && !TracedWeaponEffects.Contains(TraceKey))
		{
			TracedWeaponEffects.Add(TraceKey);
			WS2PackageTrace::Write(FString::Printf(TEXT("WEAPON FX VIEW role=%s kind=%s family=%s row=%d frame=%d instances=%d size=%.1f arc=%.1f origin=(%.2f,%.2f,%.2f) started=%.5f hoseSeconds=%.5f dart=%d heading=%.2f slot=%d muzzleScale=%.2f"),
				HasAuthority() ? TEXT("authority") : TEXT("client"), EffectName(Fx.Kind),
				WS2WeaponVisual::Profile(Fx.Style).Family, Row, Frame, Submitted, Fx.Size, Fx.Aperture,
				Fx.Start.X, Fx.Start.Y, Fx.StartHeight, Fx.StartedAt, Fx.WaterHoseSeconds, bDartContact ? 1 : 0, Heading,
				Fx.SourceSlot, AppliedMuzzleScale));
		}
		if (!ShotStem.IsEmpty() && Motion >= 0.15f && Motion <= 0.68f && !CapturedWeaponEffectKinds.Contains(Kind)
			&& !FScreenshotRequest::IsScreenshotRequested())
		{
			APlayerController* Controller = GetWorld()->GetFirstPlayerController();
			FVector2D Pixel;
			int32 Width = 0;
			int32 Height = 0;
			const FVector At = bCoverImpact ? Project(Fx.Start, CoverPlane, Fx.StartHeight, CoverPlane)
				: Project(FMath::Lerp(Fx.Start, Fx.End, 0.25), WeaponFxHeight,
					FMath::Lerp(static_cast<double>(Fx.StartHeight), ReferenceHeight, 0.25));
			if (Controller && Controller->IsLocalController() && Controller->ProjectWorldLocationToScreen(At, Pixel))
			{
				Controller->GetViewportSize(Width, Height);
				if (Pixel.X >= 90 && Pixel.Y >= 90 && Pixel.X < Width - 90 && Pixel.Y < Height - 90)
				{
					CapturedWeaponEffectKinds.Add(Kind);
					if (bTrace && bCoverImpact)
					{
						FVector2D OutwardPixel;
						const FVector OutwardPoint = Project(Fx.Start + Direction * 15.0, CoverPlane, Fx.StartHeight, CoverPlane);
						const FVector2D Facing = Controller->ProjectWorldLocationToScreen(OutwardPoint, OutwardPixel)
							? (OutwardPixel - Pixel).GetSafeNormal() : FVector2D::ZeroVector;
						WS2PackageTrace::Write(FString::Printf(
							TEXT("WEAPON COVER FX SHOT role=%s kind=%s family=%s origin=(%.2f,%.2f,%.2f) normal=(%.4f,%.4f) started=%.5f screen=(%.2f,%.2f) facing=(%.4f,%.4f) alive=%d"),
							HasAuthority() ? TEXT("authority") : TEXT("client"), EffectName(Fx.Kind),
							WS2WeaponVisual::Profile(Fx.Style).Family, Fx.Start.X, Fx.Start.Y, Fx.StartHeight,
							Direction.X, Direction.Y, Fx.StartedAt, Pixel.X, Pixel.Y, Facing.X, Facing.Y, GetAliveCount()));
					}
#if !UE_BUILD_SHIPPING
					WS2FrameProbe::RecordScreenshotRequest();
#endif
					FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%s.png"), *ShotStem, EffectName(Fx.Kind)), true, false);
				}
			}
		}
	}
	FlushInstanceLayers(WeaponFxInstanceLayers, true);
}
