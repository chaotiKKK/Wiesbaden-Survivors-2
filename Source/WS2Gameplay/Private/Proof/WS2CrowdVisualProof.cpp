#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2EnemyMelee.h"
#include "WS2GameMode.h"
#include "WS2HitMarkerPlacement.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace
{
	constexpr int32 ProofHordeSize = 300;
	constexpr int32 EarlyTick = 30;
	constexpr int32 DenseTick = 180;

	struct FRangedVisualPopulation
	{
		int32 Count = 0;
		int32 Visible = 0;
		int32 Submitted = 0;
		int32 Aligned = 0;
		uint16 FacingBins = 0;
		uint16 RenderBins = 0;
		FString FeetPixels;
	};

	uint16 FacingBin(double Yaw)
	{
		return static_cast<uint16>(1u << (FRotator::CompressAxisToByte(Yaw) / 16));
	}
}

void AWS2Crowd::PrepareEnemyVisualProof()
{
	if (EnemyVisualShotStem.IsEmpty() || EnemyVisualProofTick != 0 || GetNetMode() != NM_Standalone
		|| AliveCount != ProofHordeSize || !GameMode || !GameMode->IsRunStarted() || !Player || !Player->bInvulnerable)
	{
		return;
	}

	UWS2WaveDirector* Director = GameMode->GetDirector();
	if (!Director || !Director->IsWaveActive())
	{
		return;
	}
	// Let the same live 300 actors steer and collide for both captures.
	// During the proof no reinforcements or kills can change the composition.
	Director->SetComponentTickEnabled(false);
	TInlineComponentArray<UWS2WeaponComponent*> Weapons(Player);
	for (UWS2WeaponComponent* Weapon : Weapons)
	{
		Weapon->SetComponentTickEnabled(false);
	}
#if WITH_EDITOR
	if (GShaderCompilingManager)
	{
		GShaderCompilingManager->FinishAllCompilation();
	}
#endif
	EnemyVisualProofTick = 1;
}

void AWS2Crowd::CaptureEnemyVisualProof()
{
	if (EnemyVisualProofTick <= 0 || EnemyVisualProofTick > DenseTick)
	{
		return;
	}
	const int32 Tick = EnemyVisualProofTick++;
	if (Tick != EarlyTick && Tick != DenseTick)
	{
		return;
	}
	APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (!Controller || !Controller->IsLocalController() || !Arena || FScreenshotRequest::IsScreenshotRequested())
	{
		return;
	}

	static const bool bImpactCluster = FParse::Param(FCommandLine::Get(), TEXT("ws2impactcluster"));
	if (bImpactCluster && Player)
	{
		ClearHitFeedbackMeshes();
		const FVector Camera = GetCueProjectionOrigin();
		const FVector Anchor = Player->GetActorLocation() + FVector(-38.0, 72.0, 38.0);
		const FVector Ground = WS2HitMarkerPlacement::Place(Anchor, Camera, 10.0, 0.0).Center;
		const FVector2D ArenaGround = FVector2D(Ground.X, Ground.Y) + Arena->GetExtent() * 0.5;
		const WS2EnemyMelee::FProfile& Runner = WS2EnemyMelee::Profile(EWS2MeleeKind::Runner);
		const float Now = GetWorld()->GetTimeSeconds();
		const int32 OriginalCueCount = MeleeCues.Num();
		FWS2MeleeCue& RunnerCue = MeleeCues.AddDefaulted_GetRef();
		RunnerCue.Serial = 1003;
		RunnerCue.Kind = EWS2MeleeKind::Runner;
		RunnerCue.Start = ArenaGround + FVector2D(-Runner.Reach * 0.5, 0.0);
		RunnerCue.End = RunnerCue.Start + FVector2D(Runner.Reach, 0.0);
		RunnerCue.HalfWidth = Runner.HalfWidth;
		RunnerCue.StartedAt = Now - Runner.Windup * 0.35f;
		RunnerCue.ResolveAt = Now + Runner.Windup * 0.65f;
		RenderMeleeCues(MeleeCues);
		DrawHitFeedback(EWS2ImpactFeedback::Critical, 1.f, Anchor, 17.f, Camera);
		DrawHitFeedback(EWS2ImpactFeedback::Blocked, 1.f, Anchor + FVector(14.0, -5.0, 0.0), 17.f, Camera);
		DrawHitFeedback(EWS2ImpactFeedback::Normal, 1.f, Anchor + FVector(3.0, 18.0, 0.0), 17.f, Camera,
			WS2HitMarkerPlacement::EncodeHeading(FVector2D(1.0, -0.5)));
		// Markers are buffered per frame now; write them before the capture.
		FlushHitFeedbackMeshes();
		static const bool bImpactSprites = FParse::Param(FCommandLine::Get(), TEXT("ws2impactfxcluster"));
		if (bImpactSprites && HitFeedbackWorldBounds.Num() == 3)
		{
			const auto ImpactFromMarker = [&](int32 MarkerIndex, EWS2WeaponStyle Style, double Direction, float Size)
			{
				const FVector VisibleCenter = HitFeedbackWorldBounds[MarkerIndex].GetCenter();
				const FVector Contact = WS2HitMarkerPlacement::Place(VisibleCenter, Camera, 72.0, 0.0).Center;
				FWS2WeaponFx Fx;
				Fx.Kind = EWS2WeaponFxKind::Impact;
				Fx.Style = Style;
				Fx.Start = FVector2D(Contact);
				Fx.End = Fx.Start + FVector2D(Direction, 0.0) * 30.0;
				Fx.StartHeight = 72.0f;
				Fx.StartedAt = Now - 0.080f;
				Fx.Size = Size;
				return Fx;
			};
			const FWS2WeaponFx Impacts[] = {
				ImpactFromMarker(2, EWS2WeaponStyle::Water, 1.0, 34.0f),
				ImpactFromMarker(0, EWS2WeaponStyle::Brass, -1.0, 48.0f)
			};
			RenderWeaponEffects(MakeArrayView(Impacts));
		}
		MeleeCues.SetNum(OriginalCueCount, EAllowShrinking::No);
	}

	static const bool bMeleeOutlineProof = FParse::Param(FCommandLine::Get(), TEXT("ws2meleeoutlineproof"));
	if (bMeleeOutlineProof && Player)
	{
		const FVector2D Center = Player->GetArenaPos();
		const float Now = GetWorld()->GetTimeSeconds();
		const auto MakeCue = [Now](int32 Serial, EWS2MeleeKind Kind, const FVector2D& Start,
			const FVector2D& Direction)
		{
			const WS2EnemyMelee::FProfile& Profile = WS2EnemyMelee::Profile(Kind);
			FWS2MeleeCue Cue;
			Cue.Serial = Serial;
			Cue.Kind = Kind;
			Cue.Start = Start;
			Cue.End = Start + Direction * Profile.Reach;
			Cue.HalfWidth = Profile.HalfWidth;
			Cue.StartedAt = Now - Profile.Windup * 0.35f;
			Cue.ResolveAt = Now + Profile.Windup * 0.65f;
			return Cue;
		};
		const FWS2MeleeCue Cues[] = {
			MakeCue(1001, EWS2MeleeKind::Runner, Center + FVector2D(-60.0, -6.0), FVector2D(1.0, 0.0)),
			MakeCue(1002, EWS2MeleeKind::Walker, Center + FVector2D(38.0, 98.0), FVector2D(0.0, -1.0)),
		};
		// Submit two fixed footprint samples for the capture, outside the damage simulation.
		RenderMeleeCues(MakeArrayView(Cues));
	}

	int32 Width = 0;
	int32 Height = 0;
	Controller->GetViewportSize(Width, Height);
	int32 Runner = 0;
	int32 Walker = 0;
	int32 Swarm = 0;
	int32 Healer = 0;
	int32 VisibleRunner = 0;
	int32 VisibleWalker = 0;
	int32 VisibleSwarm = 0;
	int32 VisibleHealer = 0;
	int32 Tank = 0;
	int32 VisibleTank = 0;
	int32 SubmittedTank = 0;
	int32 StaticTank = 0;
	int32 AlignedTank = 0;
	uint16 TankHeadingBins = 0;
	uint16 TankRenderBins = 0;
	uint32 TankHeadingDigest = 0;
	FString TankCenters;
	FString TankFrontPixels;
	uint32 PositionDigest = 0;
	uint16 FacingBins = 0;
	uint16 HealerFacingBins = 0;
	FRangedVisualPopulation Spitter;
	FRangedVisualPopulation Mortar;
	for (const FEnemy& Enemy : Enemies)
	{
		if (!Enemy.bAlive)
		{
			continue;
		}
		PositionDigest = FCrc::MemCrc32(&Enemy.Pos, sizeof(Enemy.Pos), PositionDigest);
		if (Enemy.bBoss)
		{
			continue;
		}
		const FString& Id = WS2::FDatabase::Get().EnemyByIndex(Enemy.DefIndex).Id;
		const bool bRunner = Id == TEXT("runner");
		const bool bSwarm = Id == TEXT("swarm");
		const bool bHealer = Id == TEXT("healer");
		const bool bTank = Id == TEXT("tank");
		FRangedVisualPopulation* Ranged = Id == TEXT("spitter") ? &Spitter : Id == TEXT("mortar") ? &Mortar : nullptr;
		if (!Ranged && !bRunner && !bSwarm && !bHealer && !bTank && Id != TEXT("walker"))
		{
			continue;
		}
		const FVector2D World = Arena->ArenaToWorld(Enemy.Pos);
		FVector2D Screen;
		const double ProjectionHeight = bTank ? 24.0 : 0.0;
		const bool bVisible = Controller->ProjectWorldLocationToScreen(FVector(World, ProjectionHeight), Screen)
			&& Screen.X >= 0 && Screen.Y >= 0 && Screen.X < Width && Screen.Y < Height;
		if (bTank)
		{
			// The mesh's local +Y side is the front of the painted tank.
			const int32 Instance = Tank++;
			if (bVisible)
			{
				++VisibleTank;
				TankHeadingBins |= FacingBin(Enemy.VisualYaw);
				TankHeadingDigest = FCrc::MemCrc32(&Enemy.VisualYaw, sizeof(Enemy.VisualYaw), TankHeadingDigest);
				TankCenters.Appendf(TEXT("%s%d,%d"), TankCenters.IsEmpty() ? TEXT("") : TEXT(";"),
					FMath::FloorToInt32(Screen.X), FMath::FloorToInt32(Screen.Y));
				const int32* MeshIndex = DefToMesh.Find(Enemy.DefIndex);
				FTransform Submitted;
				if (MeshIndex && EnemyMeshes.IsValidIndex(*MeshIndex) && EnemyMeshes[*MeshIndex]
					&& EnemyMeshes[*MeshIndex]->GetInstanceTransform(Instance, Submitted, false)
					&& Submitted.GetLocation().Equals(FVector(World, 0.0), 0.05))
				{
					++SubmittedTank;
					const FVector Forward = Submitted.TransformVectorNoScale(FVector(0.0, 1.0, 0.0));
					const double RenderHeading = FMath::RadiansToDegrees(FMath::Atan2(Forward.Y, Forward.X));
					TankRenderBins |= FacingBin(RenderHeading);
					if (FMath::Abs(FMath::FindDeltaAngleDegrees(static_cast<double>(Enemy.VisualYaw), RenderHeading)) <= 0.1)
					{
						++AlignedTank;
					}
					if (Submitted.GetRotation().IsIdentity())
					{
						++StaticTank;
					}
					FVector2D FrontScreen;
					const FVector Front = FVector(World, ProjectionHeight) + Forward * 18.0;
					if (Controller->ProjectWorldLocationToScreen(Front, FrontScreen))
					{
						TankFrontPixels.Appendf(TEXT("%s%d,%d"), TankFrontPixels.IsEmpty() ? TEXT("") : TEXT(";"),
							FMath::FloorToInt32(FrontScreen.X), FMath::FloorToInt32(FrontScreen.Y));
					}
				}
			}
			continue;
		}
		if (Ranged)
		{
			// UpdateRender submits live instances in slot order, separately for each enemy definition.
			const int32 Instance = Ranged->Count++;
			if (!bVisible)
			{
				continue;
			}
			++Ranged->Visible;
			Ranged->FacingBins |= FacingBin(Enemy.VisualYaw);
			Ranged->FeetPixels.Appendf(TEXT("%s%d,%d"), Ranged->FeetPixels.IsEmpty() ? TEXT("") : TEXT(";"),
				FMath::FloorToInt32(Screen.X), FMath::FloorToInt32(Screen.Y));
			const int32* MeshIndex = DefToMesh.Find(Enemy.DefIndex);
			FTransform Submitted;
			if (MeshIndex && EnemyMeshes.IsValidIndex(*MeshIndex) && EnemyMeshes[*MeshIndex]
				&& EnemyMeshes[*MeshIndex]->GetInstanceTransform(Instance, Submitted, false)
				&& Submitted.GetLocation().Equals(FVector(World, 0.0), 0.05))
			{
				++Ranged->Submitted;
				const double SubmittedYaw = Submitted.Rotator().Yaw;
				Ranged->RenderBins |= FacingBin(SubmittedYaw);
				if (FMath::Abs(FMath::FindDeltaAngleDegrees(static_cast<double>(Enemy.VisualYaw), SubmittedYaw)) <= 0.1)
				{
					++Ranged->Aligned;
				}
			}
			continue;
		}
		int32& Count = bHealer ? Healer : bSwarm ? Swarm : bRunner ? Runner : Walker;
		int32& VisibleCount = bHealer ? VisibleHealer : bSwarm ? VisibleSwarm : bRunner ? VisibleRunner : VisibleWalker;
		++Count;
		if (bVisible)
		{
			++VisibleCount;
		}
		if (bHealer)
		{
			HealerFacingBins |= FacingBin(Enemy.VisualYaw);
		}
		else if (!bSwarm)
		{
			FacingBins |= FacingBin(Enemy.VisualYaw);
		}
	}

	const TCHAR* Shot = Tick == EarlyTick ? TEXT("early") : TEXT("dense");
	const FString File = FString::Printf(TEXT("%s_%s.png"), *EnemyVisualShotStem, Shot);
	FScreenshotRequest::RequestScreenshot(File, true, false);
	WS2PackageTrace::Write(FString::Printf(
		TEXT("ENEMY VISUAL SHOT role=authority shot=%s tick=%d alive=%d runner=%d walker=%d visibleRunner=%d visibleWalker=%d positionDigest=%08x facingMask=%04x swarm=%d visibleSwarm=%d healer=%d visibleHealer=%d healerFacingMask=%04x viewport=%dx%d")
		TEXT(" spitter=%d visibleSpitter=%d spitterFacingMask=%04x spitterRenderMask=%04x spitterSubmitted=%d spitterAligned=%d spitterFeetPx=%s")
		TEXT(" mortar=%d visibleMortar=%d mortarFacingMask=%04x mortarRenderMask=%04x mortarSubmitted=%d mortarAligned=%d mortarFeetPx=%s")
		TEXT(" tank=%d visibleTank=%d tankSubmitted=%d tankStatic=%d tankCenters=%s")
		TEXT(" tankHeadingMask=%04x tankRenderMask=%04x tankAligned=%d tankHeadingDigest=%08x tankFrontPx=%s"),
		Shot, Tick, AliveCount, Runner, Walker, VisibleRunner, VisibleWalker, PositionDigest, FacingBins, Swarm, VisibleSwarm,
		Healer, VisibleHealer, HealerFacingBins, Width, Height,
		Spitter.Count, Spitter.Visible, Spitter.FacingBins, Spitter.RenderBins, Spitter.Submitted, Spitter.Aligned,
		Spitter.FeetPixels.IsEmpty() ? TEXT("none") : *Spitter.FeetPixels,
		Mortar.Count, Mortar.Visible, Mortar.FacingBins, Mortar.RenderBins, Mortar.Submitted, Mortar.Aligned,
		Mortar.FeetPixels.IsEmpty() ? TEXT("none") : *Mortar.FeetPixels,
		Tank, VisibleTank, SubmittedTank, StaticTank, TankCenters.IsEmpty() ? TEXT("none") : *TankCenters,
		TankHeadingBins, TankRenderBins, AlignedTank, TankHeadingDigest, TankFrontPixels.IsEmpty() ? TEXT("none") : *TankFrontPixels));
}
