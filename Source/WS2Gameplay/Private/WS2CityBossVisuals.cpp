#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"

bool AWS2Crowd::TryLoadCityBossArt(const WS2::FBossDef& Def, UStaticMesh*& Mesh, UMaterialInterface*& Material)
{
	static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacycitybosses"));
	if (bLegacy)
	{
		return false;
	}

	const TCHAR* Asset = nullptr;
	if (Def.Id == TEXT("kurhaus"))
	{
		Asset = TEXT("/Game/Art/Bosses/Innenstadt/SM_KurhausColossus.SM_KurhausColossus");
	}
	else if (Def.Id == TEXT("marktturm"))
	{
		Asset = TEXT("/Game/Art/Bosses/Innenstadt/SM_MarktturmGuardian.SM_MarktturmGuardian");
	}
	if (!Asset)
	{
		return false;
	}

	Mesh = LoadObject<UStaticMesh>(nullptr, Asset);
	Material = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Art/Bosses/Innenstadt/M_WS2CityBossPaint.M_WS2CityBossPaint"));
	return Mesh && Material && Mesh->GetStaticMaterials().Num() == 1;
}

void AWS2Crowd::FaceCityBoss(FEnemy& Enemy, const FVector2D& Direction, float MaxTurn) const
{
	if (PaintedBossMeshes.Contains(Enemy.BossIndex) && !Direction.IsNearlyZero())
	{
		const float Heading = FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
		Enemy.VisualYaw = FMath::FixedTurn(Enemy.VisualYaw, Heading, MaxTurn);
	}
}

float AWS2Crowd::GetBossWindup(const FVector2D& World, float Radius) const
{
	const AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>();
	if (!State)
	{
		return 0.f;
	}

	const double Now = State->GetServerWorldTimeSeconds();
	const FWS2BossWarning* Active = nullptr;
	double Closest = FMath::Square(static_cast<double>(Radius));
	for (const FWS2BossWarning& Warning : State->BossWarnings)
	{
		const double Distance = FVector2D::DistSquared(World, FVector2D(Warning.Origin));
		if (Distance < Closest && Now >= Warning.StartTime && Now < Warning.ImpactTime)
		{
			Active = &Warning;
			Closest = Distance;
		}
	}
	return Active ? FMath::SmoothStep<double>(Active->StartTime, Active->ImpactTime, Now) : 0.f;
}

void AWS2Crowd::TraceBossVisualForWarning(const APlayerController& Controller, const FWS2BossWarning& Warning) const
{
	const TArray<WS2::FBossDef>& Bosses = WS2::FDatabase::Get().Bosses;
	const UInstancedStaticMeshComponent* ClosestMesh = nullptr;
	int32 ClosestBoss = INDEX_NONE;
	double ClosestDistance = FMath::Square(90.0);
	FTransform Body;
	for (const auto& Pair : BossToMesh)
	{
		if (!Bosses.IsValidIndex(Pair.Key) || !BossMeshes.IsValidIndex(Pair.Value))
		{
			continue;
		}
		const WS2::FBossDef& Def = Bosses[Pair.Key];
		const UInstancedStaticMeshComponent* Mesh = BossMeshes[Pair.Value];
		if (!Mesh)
		{
			continue;
		}
		for (int32 Index = 0; Index < Mesh->GetInstanceCount(); ++Index)
		{
			FTransform Transform;
			if (Mesh->GetInstanceTransform(Index, Transform, true))
			{
				const double Distance = FVector::DistSquared2D(Transform.GetLocation(), Warning.Origin);
				if (Distance < ClosestDistance)
				{
					ClosestMesh = Mesh;
					ClosestBoss = Pair.Key;
					ClosestDistance = Distance;
					Body = Transform;
				}
			}
		}
	}
	if (!ClosestMesh)
	{
		return;
	}

	const bool bPainted = PaintedBossMeshes.Contains(ClosestBoss);
	const TCHAR* StyleName = bPainted ? TEXT("authored")
		: (BossSurfaceMIDs.Contains(ClosestBoss) ? TEXT("textured") : TEXT("legacy"));
	const FVector Position = Body.GetLocation();
	const FVector Scale = Body.GetScale3D();
	const float Pose = bPainted ? FMath::Clamp((Position.Z - 20.0) / 4.0, 0.0, 1.0) : 0.f;
	FVector2D Screen(-1.0, -1.0);
	const FVector Center = Body.TransformPosition(ClosestMesh->GetStaticMesh()->GetBounds().Origin);
	Controller.ProjectWorldLocationToScreen(Center, Screen);
	const TCHAR* RoleName = GetNetMode() == NM_Client ? TEXT("CLIENT")
		: GetNetMode() == NM_ListenServer ? TEXT("HOST") : TEXT("SOLO");
	WS2PackageTrace::Write(FString::Printf(
		TEXT("BOSS VISUAL FRAME role=%s boss=%s style=%s serial=%d phase=%d origin=(%.2f,%.2f,%.2f) yaw=%.2f baseScale=%.5f pose=%.3f screen=(%.1f,%.1f) body=(%.2f,%.2f,%.2f) scale=(%.4f,%.4f,%.4f)"),
		RoleName, *Bosses[ClosestBoss].Id, StyleName, Warning.Serial,
		Warning.Phase, Warning.Origin.X, Warning.Origin.Y, Warning.Origin.Z, Body.Rotator().Yaw,
		BossScale.FindRef(ClosestBoss), Pose, Screen.X, Screen.Y, Position.X, Position.Y, Position.Z, Scale.X, Scale.Y, Scale.Z));
}
