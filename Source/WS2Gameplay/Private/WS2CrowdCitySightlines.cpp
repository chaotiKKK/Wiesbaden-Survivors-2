#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "WS2Arena.h"
#include "WS2GameState.h"
#include "WS2PlayerPawn.h"

AWS2Arena* AWS2Crowd::GetLocalRenderArena()
{
	if (Arena)
	{
		return Arena;
	}
	if (!LocalRenderArena.IsValid())
	{
		const TActorIterator<AWS2Arena> It(GetWorld());
		if (It)
		{
			LocalRenderArena = *It;
		}
	}
	return LocalRenderArena.Get();
}

void AWS2Crowd::UpdateLocalCitySightlines(float DeltaSeconds, bool bBossDefeatShot)
{
	UWorld& World = *GetWorld();
	const AWS2GameState* State = World.GetGameState<AWS2GameState>();
	if (!State || State->ArenaId != TEXT("innenstadt") || World.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	AWS2Arena* City = GetLocalRenderArena();
	if (!City || !City->HasCitySightlineRoofs())
	{
		return;
	}

	const APlayerController* Controller = World.GetFirstPlayerController();
	const FVector View = GetCueProjectionOrigin();
	TArray<FBox, TInlineAllocator<4>> Subjects;
	FBox CollapseBounds {ForceInit};
	if (Controller && Controller->IsLocalController() && View.Z > 450.0 &&
		State->bRunStarted && !State->bShopOpen && State->Outcome == EWS2RunOutcome::InProgress)
	{
		int32 Width = 0;
		int32 Height = 0;
		Controller->GetViewportSize(Width, Height);
		const auto AddSubject = [&](const FBox& Bounds)
		{
			FVector2D Center;
			constexpr double ViewMargin = 120.0;
			if (Controller->ProjectWorldLocationToScreen(Bounds.GetCenter(), Center) &&
				Center.X >= -ViewMargin && Center.X <= Width + ViewMargin &&
				Center.Y >= -ViewMargin && Center.Y <= Height + ViewMargin)
			{
				Subjects.Add(Bounds);
			}
		};

		if (const AWS2PlayerPawn* Pawn = Controller->GetPawn<AWS2PlayerPawn>())
		{
			const FVector Center = Pawn->GetActorLocation() + FVector(0.0, 0.0, 35.0);
			const FVector Extent(Pawn->GetRadius(), Pawn->GetRadius(), 46.0);
			AddSubject(FBox(Center - Extent, Center + Extent));
		}

		const auto AddBoss = [&](const UInstancedStaticMeshComponent* Mesh, bool bCollapse)
		{
			const UStaticMesh* Body = Mesh ? Mesh->GetStaticMesh() : nullptr;
			if (!Body)
			{
				return;
			}
			const FBox LocalBounds = Body->GetBoundingBox();
			for (int32 Index = 0; Index < Mesh->GetInstanceCount(); ++Index)
			{
				FTransform Transform;
				if (Mesh->GetInstanceTransform(Index, Transform, true))
				{
					const FBox Bounds = LocalBounds.TransformBy(Transform.ToMatrixWithScale());
					AddSubject(Bounds);
					if (bCollapse)
					{
						CollapseBounds += Bounds;
					}
				}
			}
		};
		for (const UInstancedStaticMeshComponent* Mesh : BossMeshes)
		{
			AddBoss(Mesh, false);
		}
		for (const auto& Pair : BossDefeatBodies)
		{
			AddBoss(Pair.Value.Get(), true);
		}
	}

	const float Dilation = World.GetWorldSettings()->GetEffectiveTimeDilation();
	const float RealDelta = DeltaSeconds / FMath::Max(Dilation, 0.01f);
	City->UpdateCitySightlines(View, Subjects, RealDelta);
	if (bBossDefeatShot && CollapseBounds.IsValid)
	{
		const FString& Boss = WS2::FDatabase::Get().Bosses[BossDefeatCue.BossIndex].Id;
		City->TraceCitySightlineShot(View, CollapseBounds, BossDefeatCue.Serial, Boss);
	}
}
