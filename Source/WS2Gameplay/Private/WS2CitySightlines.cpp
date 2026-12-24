#include "WS2Arena.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2CameraImpact.h"
#include "WS2CitySightlinesMath.h"
#include "WS2Crowd.h"
#include "WS2PackageTrace.h"

namespace
{
	constexpr float OpenSeconds = 0.08f;
	constexpr float RestoreSeconds = 0.22f;
	constexpr double HoldSeconds = 0.16;
	constexpr double CutawayHeight = 18.0;
	constexpr double ArenaOccluderCutawayHeight = 20.0;
	constexpr double ArenaOccluderMinHeight = 64.0;
	constexpr float LoweredThreshold = 0.65f;

	bool UseLegacySightlines()
	{
		static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacycitysightlines"));
		return bLegacy;
	}

	bool TraceSightlines()
	{
		static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2citysightlinetrace"));
		return bTrace;
	}

	double VisibleHeight(const UStaticMeshComponent& Mesh, const FBox& FullBounds, const FVector& FullScale)
	{
		return FullBounds.GetSize().Z * Mesh.GetRelativeScale3D().Z / FullScale.Z;
	}

	bool StillBlocksCenter(const AWS2Arena& Arena, const AWS2Arena::FBlock& Block)
	{
		FVector2D Center = (Block.Min + Block.Max) * 0.5;
		return Arena.ResolveCircle(Center, 1.f);
	}

	void TraceRoof(const AWS2Arena& Arena, const TCHAR* State, int32 SubjectIndex, int32 RoofIndex,
		const FBox& FullBounds, double Height)
	{
		const AWS2Arena::FBlock& Block = Arena.Blocks[RoofIndex];
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CITY SIGHTLINE role=%s state=%s subject=%d roof=%d height=%.1f full=%.1f collision=%d footprint=(%.1f,%.1f,%.1f,%.1f)"),
			WS2CameraImpact::Role(*Arena.GetWorld()), State, SubjectIndex, RoofIndex, Height,
			FullBounds.GetSize().Z, StillBlocksCenter(Arena, Block) ? 1 : 0,
			Block.Min.X, Block.Min.Y, Block.Max.X, Block.Max.Y));
	}
}

void AWS2Arena::RememberCityRoof(UStaticMeshComponent& Mesh, int32 BlockIndex)
{
	if (GetNetMode() == NM_DedicatedServer || !Blocks.IsValidIndex(BlockIndex) || !Mesh.GetStaticMesh())
	{
		return;
	}

	const FBox FullBounds = Mesh.GetStaticMesh()->GetBoundingBox().TransformBy(Mesh.GetComponentTransform());
	const FVector FullScale = Mesh.GetRelativeScale3D();
	if (FullBounds.IsValid && FullBounds.GetSize().Z > CutawayHeight && FullScale.Z > UE_SMALL_NUMBER)
	{
		FCityRoofSightline& Roof = CityRoofSightlines.AddDefaulted_GetRef();
		Roof.Mesh = &Mesh;
		Roof.FullBounds = FullBounds;
		Roof.FullScale = FullScale;
		Roof.BlockIndex = BlockIndex;
	}
}

void AWS2Arena::RememberVisibilityOccluder(UStaticMeshComponent& Mesh, int32 BlockIndex)
{
	if (GetNetMode() == NM_DedicatedServer || !Mesh.GetStaticMesh())
	{
		return;
	}
	const FBox FullBounds = Mesh.GetStaticMesh()->GetBoundingBox().TransformBy(Mesh.GetComponentTransform());
	const FVector FullScale = Mesh.GetRelativeScale3D();
	if (FullBounds.IsValid && FullBounds.GetSize().Z >= ArenaOccluderMinHeight && FullScale.Z > UE_SMALL_NUMBER)
	{
		FCityRoofSightline& Occluder = VisibilityOccluders.AddDefaulted_GetRef();
		Occluder.Mesh = &Mesh;
		Occluder.FullBounds = FullBounds;
		Occluder.FullScale = FullScale;
		Occluder.BlockIndex = BlockIndex;
	}
}

void AWS2Arena::UpdateVisibilityOccluders(float DeltaSeconds)
{
	if (VisibilityOccluders.IsEmpty())
	{
		return;
	}
	UWorld* World = GetWorld();
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = Controller && Controller->IsLocalController() ? Controller->GetPawn() : nullptr;
	FVector View = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	if (Controller && Pawn)
	{
		Controller->GetPlayerViewPoint(View, ViewRotation);
	}
	const bool bValidView = Pawn && !View.ContainsNaN() && !View.IsNearlyZero();
	TArray<FBox, TInlineAllocator<5>> Subjects;
	if (bValidView)
	{
		// The local player is always the first subject. Up to four nearest live
		// enemies follow, so cover also reveals threats close to the action
		// without scanning every enemy against every occluder.
		const FVector PlayerWorld = Pawn->GetActorLocation();
		const FVector Center = PlayerWorld + FVector(0.0, 0.0, 38.0);
		const FVector Extent(44.0, 44.0, 52.0);
		Subjects.Add(FBox(Center - Extent, Center + Extent));
		AWS2Crowd* Crowd = VisibilityCrowd.Get();
		if (!Crowd)
		{
			TActorIterator<AWS2Crowd> It(World);
			if (It)
			{
				VisibilityCrowd = *It;
				Crowd = *It;
			}
		}
		if (Crowd)
		{
			const TArray<AWS2Crowd::FEnemy>& Enemies = Crowd->GetEnemies();
			const FVector2D PlayerArena = WorldToArena(FVector2D(PlayerWorld.X, PlayerWorld.Y));
			struct FNearestEnemy
			{
				double DistSq = TNumericLimits<double>::Max();
				int32 Index = INDEX_NONE;
			};
			constexpr int32 NearestCount = 4;
			FNearestEnemy Nearest[NearestCount];
			for (int32 Index = 0; Index < Enemies.Num(); ++Index)
			{
				const AWS2Crowd::FEnemy& Enemy = Enemies[Index];
				if (!Enemy.bAlive)
				{
					continue;
				}
				const double DistSq = FVector2D::DistSquared(Enemy.Pos, PlayerArena);
				for (int32 SlotIndex = 0; SlotIndex < NearestCount; ++SlotIndex)
				{
					if (DistSq < Nearest[SlotIndex].DistSq)
					{
						for (int32 Shift = NearestCount - 1; Shift > SlotIndex; --Shift)
						{
							Nearest[Shift] = Nearest[Shift - 1];
						}
						Nearest[SlotIndex].DistSq = DistSq;
						Nearest[SlotIndex].Index = Index;
						break;
					}
				}
			}
			for (const FNearestEnemy& Slot : Nearest)
			{
				if (!Enemies.IsValidIndex(Slot.Index))
				{
					continue;
				}
				const AWS2Crowd::FEnemy& Enemy = Enemies[Slot.Index];
				const FVector2D EnemyWorld = ArenaToWorld(Enemy.Pos);
				const double Radius = FMath::Max(24.0, static_cast<double>(Enemy.Radius) * 1.35);
				const FVector Body(EnemyWorld.X, EnemyWorld.Y, 40.0);
				const FVector BodyExtent(Radius, Radius, 48.0);
				Subjects.Add(FBox(Body - BodyExtent, Body + BodyExtent));
			}
		}
	}

	ApplyVisibilityOccluders(View, Subjects, bValidView, DeltaSeconds);
}

void AWS2Arena::ApplyVisibilityOccluders(const FVector& View, TConstArrayView<FBox> Subjects, bool bValidView,
	float DeltaSeconds)
{
	static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyarenaocclusion"));
	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2arenaocclusiontrace"))
		|| TraceSightlines();
	const double Now = FPlatformTime::Seconds();
	const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.10f);
	for (FCityRoofSightline& Occluder : VisibilityOccluders)
	{
		UStaticMeshComponent* Mesh = Occluder.Mesh.Get();
		if (!Mesh)
		{
			continue;
		}
		int32 HiddenSubject = INDEX_NONE;
		if (bValidView)
		{
			for (int32 SubjectIndex = 0; SubjectIndex < Subjects.Num(); ++SubjectIndex)
			{
				if (WS2Sightlines::ObscuresSubject(Occluder.FullBounds, View, Subjects[SubjectIndex]))
				{
					HiddenSubject = SubjectIndex;
					break;
				}
			}
		}
		if (HiddenSubject != INDEX_NONE)
		{
			Occluder.OpenUntil = Now + HoldSeconds;
		}
		const bool bShouldOpen = Occluder.OpenUntil > Now && !bLegacy;
		const float Previous = Occluder.Open;
		Occluder.Open = WS2Sightlines::AdvanceOpen(Previous, bShouldOpen, Dt, OpenSeconds, RestoreSeconds);
		if (Occluder.Open == Previous)
		{
			continue;
		}
		const double FullHeight = Occluder.FullBounds.GetSize().Z;
		const double Height = WS2Sightlines::LoweredHeight(FullHeight, Occluder.Open, ArenaOccluderCutawayHeight);
		FVector Scale = Occluder.FullScale;
		Scale.Z *= Height / FullHeight;
		Mesh->SetRelativeScale3D(Scale);
		if (bTrace && (Occluder.Open == 1.f || Occluder.Open == 0.f))
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("ARENA SIGHTLINE arena=%s state=%s subject=%d block=%d height=%.1f full=%.1f"),
				*Def.Id, Occluder.Open == 1.f ? TEXT("lowered") : TEXT("restored"),
				HiddenSubject, Occluder.BlockIndex, Height, FullHeight));
		}
	}
}

void AWS2Arena::UpdateCitySightlines(const FVector& View, TConstArrayView<FBox> Subjects, float DeltaSeconds)
{
	if (CityRoofSightlines.IsEmpty())
	{
		return;
	}

	const double Now = FPlatformTime::Seconds();
	const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.10f);
	const bool bValidView = !View.ContainsNaN() && !View.IsNearlyZero();
	const bool bLegacy = UseLegacySightlines();
	const bool bTrace = TraceSightlines();

	for (FCityRoofSightline& Roof : CityRoofSightlines)
	{
		UStaticMeshComponent* Mesh = Roof.Mesh.Get();
		if (!Mesh)
		{
			continue;
		}

		int32 SubjectIndex = INDEX_NONE;
		if (bValidView)
		{
			for (int32 Index = 0; Index < Subjects.Num(); ++Index)
			{
				if (WS2Sightlines::ObscuresSubject(Roof.FullBounds, View, Subjects[Index]))
				{
					SubjectIndex = Index;
					break;
				}
			}
		}
		if (SubjectIndex != INDEX_NONE)
		{
			if (bTrace && Roof.OpenUntil <= Now)
			{
				TraceRoof(*this, TEXT("selected"), SubjectIndex, Roof.BlockIndex, Roof.FullBounds,
					VisibleHeight(*Mesh, Roof.FullBounds, Roof.FullScale));
			}
			Roof.OpenUntil = Now + HoldSeconds;
		}

		const bool bShouldOpen = Roof.OpenUntil > Now && !bLegacy;
		const float Previous = Roof.Open;
		Roof.Open = WS2Sightlines::AdvanceOpen(Previous, bShouldOpen, Dt, OpenSeconds, RestoreSeconds);
		if (Roof.Open == Previous)
		{
			continue;
		}

		const double FullHeight = Roof.FullBounds.GetSize().Z;
		const double Height = WS2Sightlines::LoweredHeight(FullHeight, Roof.Open, CutawayHeight);
		FVector Scale = Roof.FullScale;
		Scale.Z *= Height / FullHeight;
		Mesh->SetRelativeScale3D(Scale);

		if (bTrace && (Roof.Open == 1.f || Roof.Open == 0.f))
		{
			TraceRoof(*this, Roof.Open == 1.f ? TEXT("lowered") : TEXT("restored"), SubjectIndex,
				Roof.BlockIndex, Roof.FullBounds, Height);
		}
	}
}

void AWS2Arena::TraceCitySightlineShot(const FVector& View, const FBox& Subject, uint32 Serial, const FString& Boss) const
{
	if (!TraceSightlines() || CityRoofSightlines.IsEmpty())
	{
		return;
	}

	int32 Occluders = 0;
	int32 Lowered = 0;
	const FCityRoofSightline* First = nullptr;
	for (const FCityRoofSightline& Roof : CityRoofSightlines)
	{
		if (!Roof.Mesh.IsValid() || !WS2Sightlines::ObscuresSubject(Roof.FullBounds, View, Subject))
		{
			continue;
		}
		++Occluders;
		Lowered += Roof.Open >= LoweredThreshold ? 1 : 0;
		if (!First)
		{
			First = &Roof;
		}
	}

	const FBlock* Block = First ? &Blocks[First->BlockIndex] : nullptr;
	const double Full = First ? First->FullBounds.GetSize().Z : 0.0;
	const double Height = First ? VisibleHeight(*First->Mesh.Get(), First->FullBounds, First->FullScale) : 0.0;
	const FVector2D Min = Block ? Block->Min : FVector2D::ZeroVector;
	const FVector2D Max = Block ? Block->Max : FVector2D::ZeroVector;
	WS2PackageTrace::Write(FString::Printf(
		TEXT("CITY SIGHTLINE SHOT role=%s serial=%u boss=%s occluders=%d lowered=%d roof=%d height=%.1f full=%.1f collision=%d footprint=(%.1f,%.1f,%.1f,%.1f)"),
		WS2CameraImpact::Role(*GetWorld()), Serial, *Boss, Occluders, Lowered,
		First ? First->BlockIndex : INDEX_NONE, Height, Full, Block && StillBlocksCenter(*this, *Block) ? 1 : 0,
		Min.X, Min.Y, Max.X, Max.Y));
}
