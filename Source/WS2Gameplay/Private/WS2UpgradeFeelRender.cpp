#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "WS2GameState.h"
#include "WS2InterfaceStyle.h"
#include "WS2UpgradeFeel.h"

namespace
{
	using namespace WS2UpgradeFeel;

	constexpr int32 AccentLayers = TierCount + FusionCount + 1;
	constexpr double GroundZ = 7.9;
	constexpr double BarDepth = 1.8;

	struct FUpgradeSink
	{
		TArray<FTransform>& Outline;
		TArray<FTransform>& Accent;
	};

	UInstancedStaticMeshComponent* CreateUpgradeMesh(AActor& Owner, USceneComponent* Root, UStaticMesh* Cube,
		UMaterialInterface* Material, const TCHAR* Name, const FLinearColor& Color)
	{
		UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(&Owner, Name);
		Mesh->SetupAttachment(Root);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(Cube);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
		UMaterialInstanceDynamic* Tint = UMaterialInstanceDynamic::Create(Material, Mesh);
		Tint->SetVectorParameterValue(TEXT("Color"), Color);
		Mesh->SetMaterial(0, Tint);
		Owner.AddInstanceComponent(Mesh);
		Mesh->RegisterComponent();
		return Mesh;
	}

	void FlushUpgradeMesh(UInstancedStaticMeshComponent* Mesh, const TArray<FTransform>& Transforms)
	{
		if (!Mesh)
		{
			return;
		}
		const int32 Existing = Mesh->GetInstanceCount();
		if (Existing != Transforms.Num())
		{
			if (Existing > 0)
			{
				Mesh->ClearInstances();
			}
			if (!Transforms.IsEmpty())
			{
				Mesh->AddInstances(Transforms, false, false, false);
			}
		}
		else if (Existing > 0)
		{
			Mesh->BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
		}
	}

	FVector2D Polar(const FVector2D& Center, double Radius, double Angle)
	{
		return Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
	}

	void AddFlatBar(TArray<FTransform>& Out, const FVector2D& From, const FVector2D& To, double Width, double Z)
	{
		const FVector2D Delta = To - From;
		const double Length = Delta.Size();
		if (Length <= UE_SMALL_NUMBER || Width <= UE_SMALL_NUMBER || !FMath::IsFinite(Length))
		{
			return;
		}
		const FVector2D Center = (From + To) * 0.5;
		const double Angle = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
		Out.Emplace(FRotator(0.0, Angle, 0.0), FVector(Center.X, Center.Y, Z),
			FVector(Length / 100.0, Width / 100.0, BarDepth / 100.0));
	}

	void AddBar(FUpgradeSink& Sink, const FVector2D& From, const FVector2D& To, double Width, double Z)
	{
		AddFlatBar(Sink.Outline, From, To, Width + 3.6, Z - 0.8);
		AddFlatBar(Sink.Accent, From, To, Width, Z);
	}

	void AddArc(FUpgradeSink& Sink, const FVector2D& Center, double Radius, double StartAngle, double EndAngle,
		double Width, double Z, int32 Segments)
	{
		const int32 Steps = FMath::Max(1, Segments);
		const double Step = (EndAngle - StartAngle) / Steps;
		for (int32 Index = 0; Index < Steps; ++Index)
		{
			const double A0 = StartAngle + Index * Step;
			const double A1 = A0 + Step;
			AddBar(Sink, Polar(Center, Radius, A0), Polar(Center, Radius, A1), Width, Z);
		}
	}

	void AddBeam(TArray<FTransform>& Accent, const FVector2D& Position, double Height, double Width, double Z)
	{
		if (Height <= 0.0 || Width <= 0.0)
		{
			return;
		}
		Accent.Emplace(FRotator::ZeroRotator, FVector(Position.X, Position.Y, Z + Height * 0.5),
			FVector(Width / 100.0, Width / 100.0, Height / 100.0));
	}

	void BuildTierDiamond(FUpgradeSink& Sink, const FVector2D& Center, double Radius, double Z, double Rotation)
	{
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const double A0 = Rotation + Side * PI * 0.5;
			const double A1 = A0 + PI * 0.5;
			AddBar(Sink, Polar(Center, Radius, A0), Polar(Center, Radius, A1), 4.4, Z);
		}
		AddArc(Sink, Center, Radius * 0.46, Rotation, Rotation + 2.0 * PI, 3.0, Z + 0.2, 8);
	}

	void BuildFusionEmblem(FUpgradeSink& Sink, EEmblem Emblem, const FVector2D& Center, double Radius,
		double Rotation, double Z)
	{
		switch (Emblem)
		{
		case EEmblem::Flame:
			for (int32 Ray = 0; Ray < 3; ++Ray)
			{
				const double Angle = Rotation - PI * 0.5 + (Ray - 1) * 0.42;
				AddBar(Sink, Polar(Center, Radius * 0.28, Angle), Polar(Center, Radius * 1.18 - FMath::Abs(Ray - 1) * Radius * 0.18, Angle),
					4.8, Z);
			}
			AddArc(Sink, Center, Radius * 0.78, Rotation + PI * 0.15, Rotation + PI * 0.85, 3.8, Z + 0.2, 8);
			break;
		case EEmblem::Frost:
			for (int32 Ray = 0; Ray < 6; ++Ray)
			{
				const double Angle = Rotation + Ray * PI / 3.0;
				AddBar(Sink, Polar(Center, Radius * 0.30, Angle), Polar(Center, Radius * 1.10, Angle), 4.4, Z);
				if (Ray % 2 == 0)
				{
					AddBar(Sink, Polar(Center, Radius * 0.70, Angle), Polar(Center, Radius * 0.98, Angle + 0.28), 3.0, Z + 0.2);
				}
			}
			break;
		case EEmblem::Thermo:
			for (int32 Ray = 0; Ray < 3; ++Ray)
			{
				const double FireAngle = Rotation - PI * 0.5 + (Ray - 1) * 0.46;
				AddBar(Sink, Polar(Center, Radius * 0.30, FireAngle), Polar(Center, Radius * 1.12, FireAngle), 4.4, Z);
				const double IceAngle = FireAngle + PI;
				AddBar(Sink, Polar(Center, Radius * 0.30, IceAngle), Polar(Center, Radius * 1.04, IceAngle), 4.0, Z + 0.2);
			}
			AddBar(Sink, Polar(Center, Radius * 0.75, Rotation + PI * 0.5), Polar(Center, Radius * 0.75, Rotation - PI * 0.5),
				3.4, Z + 0.4);
			break;
		case EEmblem::Storm:
			{
				const FVector2D Bolt[] = {
					Polar(Center, Radius * 0.98, Rotation + 2.65),
					Polar(Center, Radius * 0.54, Rotation + 3.45),
					Polar(Center, Radius * 0.82, Rotation + 4.05),
					Polar(Center, Radius * 0.44, Rotation + 5.05),
					Polar(Center, Radius * 0.98, Rotation + 5.75)
				};
				for (int32 Point = 0; Point + 1 < UE_ARRAY_COUNT(Bolt); ++Point)
				{
					AddBar(Sink, Bolt[Point], Bolt[Point + 1], 4.6, Z + 0.2 * Point);
				}
				AddArc(Sink, Center, Radius * 1.02, Rotation + 0.2, Rotation + 1.15, 3.4, Z + 0.3, 6);
			}
			break;
		case EEmblem::Splinter:
			for (int32 Ray = 0; Ray < 4; ++Ray)
			{
				const double Angle = Rotation + PI * 0.25 + Ray * PI * 0.5;
				AddBar(Sink, Polar(Center, Radius * 0.42, Angle), Polar(Center, Radius * 1.16, Angle), 5.2, Z);
				AddBar(Sink, Polar(Center, Radius * 0.44, Angle + 0.34), Polar(Center, Radius * 0.86, Angle + 0.34), 3.2, Z + 0.2);
				AddBar(Sink, Polar(Center, Radius * 0.44, Angle - 0.34), Polar(Center, Radius * 0.86, Angle - 0.34), 3.2, Z + 0.2);
			}
			break;
		default:
			BuildTierDiamond(Sink, Center, Radius * 0.92, Z, Rotation);
			BuildTierDiamond(Sink, Center, Radius * 0.56, Z + 0.2, -Rotation);
			break;
		}
	}

	int32 AccentSlotFor(bool bFusion, int32 TierIndex, uint8 FusionIndex)
	{
		if (!bFusion)
		{
			return ClampTier(TierIndex);
		}
		if (FusionIndex < FusionCount)
		{
			return TierCount + static_cast<int32>(FusionIndex);
		}
		return TierCount + FusionCount;
	}
}

void AWS2Crowd::InitWeaponUpgradeMeshes()
{
	if (GetNetMode() == NM_DedicatedServer || !WeaponUpgradeMeshes.IsEmpty())
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
	if (!Cube || !Material)
	{
		return;
	}
	const FLinearColor OutlineColor(0.015f, 0.018f, 0.030f, 1.f);
	WeaponUpgradeMeshes.Add(CreateUpgradeMesh(*this, Root, Cube, Material, TEXT("WeaponUpgradeOutline"), OutlineColor));
	for (int32 TierIndex = 0; TierIndex < TierCount; ++TierIndex)
	{
		const FString Name = FString::Printf(TEXT("WeaponUpgradeTier%d"), TierIndex);
		WeaponUpgradeMeshes.Add(CreateUpgradeMesh(*this, Root, Cube, Material, *Name,
			WS2UpgradeFeel::TierStyle(TierIndex).Accent));
	}
	for (int32 FusionIndex = 0; FusionIndex < FusionCount; ++FusionIndex)
	{
		const FString Name = FString::Printf(TEXT("WeaponUpgradeFusion%d"), FusionIndex);
		WeaponUpgradeMeshes.Add(CreateUpgradeMesh(*this, Root, Cube, Material, *Name,
			WS2UpgradeFeel::FusionAt(FusionIndex).Accent));
	}
	WeaponUpgradeMeshes.Add(CreateUpgradeMesh(*this, Root, Cube, Material, TEXT("WeaponUpgradeFusionFallback"),
		WS2UpgradeFeel::FallbackFusion().Accent));
}

void AWS2Crowd::ClearWeaponUpgradeRender()
{
	for (UInstancedStaticMeshComponent* Mesh : WeaponUpgradeMeshes)
	{
		if (Mesh && Mesh->GetInstanceCount() > 0)
		{
			Mesh->ClearInstances();
		}
	}
}

double AWS2Crowd::WeaponUpgradeNow() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0;
	}
	const AWS2GameState* State = World->GetGameState<AWS2GameState>();
	return HasAuthority() ? World->GetTimeSeconds() : (State ? State->GetServerWorldTimeSeconds() : 0.0);
}

void AWS2Crowd::EmitWeaponUpgradeCue(bool bFusion, int32 Tier, const FString& RecipeId, const FVector& WorldOrigin)
{
	if (!HasAuthority() || !GetWorld())
	{
		return;
	}
	const double Now = WeaponUpgradeNow();
	const float Duration = WS2UpgradeFeel::DurationForEvent(bFusion, Tier, RecipeId);
	if (Duration <= 0.f)
	{
		return;
	}
	FWS2WeaponUpgradeCue& Cue = WeaponUpgradeCues.AddDefaulted_GetRef();
	Cue.Serial = ++NextWeaponUpgradeSerial;
	Cue.Kind = bFusion ? 1 : 0;
	Cue.Tier = static_cast<uint8>(WS2UpgradeFeel::ClampTier(Tier));
	const int32 FusionIndex = bFusion ? WS2UpgradeFeel::FindFusionIndex(RecipeId) : INDEX_NONE;
	Cue.FusionIndex = FusionIndex >= 0 && FusionIndex < WS2UpgradeFeel::FusionCount
		? static_cast<uint8>(FusionIndex) : WS2UpgradeFeel::NoFusionIndex;
	Cue.Origin = FVector(WorldOrigin.X, WorldOrigin.Y, 0.0);
	Cue.StartedAt = static_cast<float>(Now);
	Cue.EndsAt = static_cast<float>(Now + Duration);
	ForceNetUpdate();
}

void AWS2Crowd::RenderWeaponUpgrades()
{
	if (GetNetMode() == NM_DedicatedServer || WeaponUpgradeMeshes.Num() != 1 + AccentLayers)
	{
		return;
	}
	TArray<FTransform> Outline;
	TArray<FTransform> Accents[AccentLayers];
	const double Now = WeaponUpgradeNow();
	const bool bReduceFlash = WS2InterfaceStyle::ReduceFlashEnabled();

	for (const FWS2WeaponUpgradeCue& Cue : WeaponUpgradeCues)
	{
		if (Cue.EndsAt <= Cue.StartedAt || Now < Cue.StartedAt || Now >= Cue.EndsAt)
		{
			continue;
		}
		const double Progress = FMath::Clamp((Now - Cue.StartedAt) / (Cue.EndsAt - Cue.StartedAt), 0.0, 1.0);
		const float Envelope = WS2UpgradeFeel::PulseEnvelope(
			static_cast<float>(Now - Cue.StartedAt), static_cast<float>(Cue.EndsAt - Cue.StartedAt), bReduceFlash);
		const bool bFusion = Cue.Kind != 0;
		const int32 TierIndex = WS2UpgradeFeel::ClampTier(Cue.Tier);
		const int32 AccentSlot = AccentSlotFor(bFusion, TierIndex, Cue.FusionIndex);
		const WS2UpgradeFeel::FTierStyle& TierLook = WS2UpgradeFeel::TierStyle(TierIndex);
		const WS2UpgradeFeel::FFusionStyle* FusionLook = bFusion
			? (Cue.FusionIndex < WS2UpgradeFeel::FusionCount
				? &WS2UpgradeFeel::FusionAt(Cue.FusionIndex) : &WS2UpgradeFeel::FallbackFusion())
			: nullptr;
		const float StylePulse = FusionLook ? FusionLook->PulseScale : TierLook.PulseScale;
		const double Radius = (bFusion ? 92.0 : 78.0) + (bFusion ? 62.0 : 48.0) * Progress;
		const FVector2D Center(Cue.Origin.X, Cue.Origin.Y);
		FUpgradeSink Sink{ Outline, Accents[AccentSlot] };

		AddArc(Sink, Center, Radius, 0.0, 2.0 * PI, 5.2 * (1.0 - 0.3 * Progress), GroundZ, 28);
		if (bFusion)
		{
			AddArc(Sink, Center, Radius * 0.64, Progress * 1.5, Progress * 1.5 + PI * 1.35, 3.8, GroundZ + 0.3, 18);
			AddArc(Sink, Center, Radius * 0.64, Progress * 1.5 + PI * 1.65, Progress * 1.5 + PI * 2.0, 3.8, GroundZ + 0.3, 5);
			BuildFusionEmblem(Sink, FusionLook->Emblem, Center, 24.0 + 16.0 * static_cast<double>(Envelope * StylePulse),
				Progress * 0.9, GroundZ + 0.5);
		}
		else
		{
			const int32 Pips = FMath::Clamp(TierLook.Pips, 1, TierCount);
			for (int32 Pip = 0; Pip < Pips; ++Pip)
			{
				const double Angle = -PI * 0.5 + Pip * (2.0 * PI / Pips);
				AddBar(Sink, Polar(Center, Radius * 0.56, Angle), Polar(Center, Radius * 1.05, Angle), 4.2, GroundZ + 0.4);
			}
			BuildTierDiamond(Sink, Center, 19.0 + 13.0 * static_cast<double>(Envelope * StylePulse),
				GroundZ + 0.5, Progress * 1.3);
		}

		const int32 Beams = bFusion ? 8 : 4;
		const double BeamHeight = 18.0 + 106.0 * static_cast<double>(Envelope * StylePulse);
		for (int32 BeamIndex = 0; BeamIndex < Beams; ++BeamIndex)
		{
			const double Angle = BeamIndex * (2.0 * PI / Beams) + Progress * 0.8;
			const FVector2D Position = Polar(Center, Radius, Angle);
			AddBeam(Accents[AccentSlot], Position, BeamHeight, bFusion ? 4.2 : 3.4, GroundZ);
		}
	}

	FlushUpgradeMesh(WeaponUpgradeMeshes[0], Outline);
	for (int32 Layer = 0; Layer < AccentLayers; ++Layer)
	{
		FlushUpgradeMesh(WeaponUpgradeMeshes[1 + Layer], Accents[Layer]);
	}
}
