#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2BossSignatures.h"
#include "WS2DangerLanguage.h"
#include "WS2Data.h"
#include "WS2GameState.h"
#include "WS2InterfaceStyle.h"

namespace
{
	using namespace WS2BossSignatures;

	constexpr double SealZ = 7.5;
	constexpr double SealThickness = 2.0;
	constexpr int32 OutlineLayer = 0;
	constexpr int32 AccentLayerOffset = 1;

	struct FSealSink
	{
		TArray<FTransform>& Outline;
		TArray<FTransform>& Accent;
	};

	UInstancedStaticMeshComponent* CreateSignatureMesh(AActor& Owner, USceneComponent* Root, UStaticMesh* Cube,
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

	void FlushSignatureMesh(UInstancedStaticMeshComponent* Mesh, const TArray<FTransform>& Transforms)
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

	void AddFlatBar(TArray<FTransform>& Out, const FVector2D& From, const FVector2D& To, double Width, double FaceZ)
	{
		const FVector2D Delta = To - From;
		const double Length = Delta.Size();
		if (Length <= UE_SMALL_NUMBER || Width <= UE_SMALL_NUMBER || !FMath::IsFinite(Length))
		{
			return;
		}
		const FVector2D Center = (From + To) * 0.5;
		const double Angle = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
		Out.Emplace(FRotator(0.0, Angle, 0.0), FVector(Center.X, Center.Y, FaceZ),
			FVector(Length / 100.0, Width / 100.0, SealThickness / 100.0));
	}

	void AddSealBar(FSealSink& Sink, const FVector2D& From, const FVector2D& To, double Width, double FaceZ)
	{
		AddFlatBar(Sink.Outline, From, To, Width + 4.4, FaceZ - 1.1);
		AddFlatBar(Sink.Accent, From, To, Width, FaceZ);
	}

	void AddSealArc(FSealSink& Sink, const FVector2D& Center, double Radius, double StartAngle, double EndAngle,
		double Width, double FaceZ, int32 Segments)
	{
		const double Step = (EndAngle - StartAngle) / Segments;
		for (int32 Index = 0; Index < Segments; ++Index)
		{
			const double A0 = StartAngle + Index * Step;
			const double A1 = A0 + Step;
			AddSealBar(Sink, Polar(Center, Radius, A0), Polar(Center, Radius, A1), Width, FaceZ);
		}
	}

	void AddSealDashedRing(FSealSink& Sink, const FVector2D& Center, double Radius, double StartAngle,
		double Width, double FaceZ, int32 Dashes, double Fill)
	{
		const double Step = 2.0 * UE_PI / Dashes;
		for (int32 Index = 0; Index < Dashes; ++Index)
		{
			const double A0 = StartAngle + Index * Step;
			const double A1 = A0 + Step * FMath::Clamp(Fill, 0.12, 0.9);
			AddSealArc(Sink, Center, Radius, A0, A1, Width, FaceZ, 2);
		}
	}

	void AddSealPolygon(FSealSink& Sink, const FVector2D& Center, double Radius, int32 Sides,
		double Rotation, double Width, double FaceZ)
	{
		for (int32 Index = 0; Index < Sides; ++Index)
		{
			const double A0 = Rotation + Index * 2.0 * UE_PI / Sides;
			const double A1 = Rotation + (Index + 1) * 2.0 * UE_PI / Sides;
			AddSealBar(Sink, Polar(Center, Radius, A0), Polar(Center, Radius, A1), Width, FaceZ);
		}
	}

	void AddSealSpoke(FSealSink& Sink, const FVector2D& Center, double Rotation, double Inner, double Outer,
		double Width, double FaceZ)
	{
		AddSealBar(Sink, Polar(Center, Inner, Rotation), Polar(Center, Outer, Rotation), Width, FaceZ);
	}

	/** Draws the persistent boss floor seal; every emblem is unique in silhouette. */
	void BuildBossSeal(EEmblem Emblem, const FVector2D& Center, double Radius, double Rotation, double FaceZ,
		TArray<FTransform>& Outline, TArray<FTransform>& Accent)
	{
		FSealSink Sink{ Outline, Accent };
		switch (Emblem)
		{
		case EEmblem::CrownGate:
			// Square gate ring with four crown spikes and a central cross.
			AddSealPolygon(Sink, Center, Radius, 4, Rotation + PI * 0.25, 6.0, FaceZ);
			for (int32 Corner = 0; Corner < 4; ++Corner)
			{
				const double Angle = Rotation + PI * 0.25 + Corner * PI * 0.5;
				AddSealSpoke(Sink, Center, Angle, Radius * 0.94, Radius * 1.22, 5.0, FaceZ);
				AddSealSpoke(Sink, Center, Angle + 0.16, Radius * 1.02, Radius * 1.30, 3.2, FaceZ);
			}
			AddSealBar(Sink, Polar(Center, Radius * 0.42, Rotation), Polar(Center, Radius * 0.42, Rotation + PI), 4.4, FaceZ);
			AddSealBar(Sink, Polar(Center, Radius * 0.42, Rotation + PI * 0.5), Polar(Center, Radius * 0.42, Rotation + PI * 1.5), 4.4, FaceZ);
			break;
		case EEmblem::Coil:
			// Broken double coil around an inner curved knot.
			AddSealArc(Sink, Center, Radius, Rotation + 0.1, Rotation + PI * 0.82, 5.4, FaceZ, 7);
			AddSealArc(Sink, Center, Radius, Rotation + PI * 1.02, Rotation + PI * 1.78, 5.4, FaceZ, 7);
			AddSealArc(Sink, Center, Radius * 0.62, Rotation + PI + 0.2, Rotation + PI * 2.05, 4.4, FaceZ, 6);
			AddSealDashedRing(Sink, Center, Radius * 0.34, Rotation, 3.4, FaceZ, 5, 0.55);
			break;
		case EEmblem::Cauldron:
			// Round kettle with four droplets and a triangular flame core.
			AddSealArc(Sink, Center, Radius, Rotation, Rotation + 2.0 * PI, 5.6, FaceZ, 14);
			for (int32 Side = 0; Side < 4; ++Side)
			{
				const double Angle = Rotation + Side * PI * 0.5;
				const FVector2D Tip = Polar(Center, Radius * 1.26, Angle);
				const FVector2D Inner = Polar(Center, Radius * 0.80, Angle);
				const FVector2D Left = Polar(Center, Radius * 0.96, Angle + 0.18);
				const FVector2D Right = Polar(Center, Radius * 0.96, Angle - 0.18);
				AddSealBar(Sink, Inner, Left, 4.0, FaceZ);
				AddSealBar(Sink, Inner, Right, 4.0, FaceZ);
				AddSealBar(Sink, Left, Tip, 3.4, FaceZ);
				AddSealBar(Sink, Right, Tip, 3.4, FaceZ);
			}
			AddSealPolygon(Sink, Center, Radius * 0.46, 3, Rotation - PI * 0.5, 4.4, FaceZ);
			AddSealDashedRing(Sink, Center, Radius * 0.20, Rotation + 0.4, 3.0, FaceZ, 4, 0.6);
			break;
		case EEmblem::DataLattice:
			// Diamond lattice with corner brackets and a central bit-square.
			AddSealPolygon(Sink, Center, Radius, 4, Rotation + PI * 0.25, 5.4, FaceZ);
			AddSealPolygon(Sink, Center, Radius * 0.72, 4, Rotation + PI * 0.25, 3.4, FaceZ);
			for (int32 Corner = 0; Corner < 4; ++Corner)
			{
				const double Angle = Rotation + PI * 0.25 + Corner * PI * 0.5;
				AddSealSpoke(Sink, Center, Angle, Radius * 0.66, Radius * 1.16, 4.2, FaceZ);
			}
			for (int32 Branch = 0; Branch < 4; ++Branch)
			{
				const double Angle = Rotation + Branch * PI * 0.5;
				AddSealSpoke(Sink, Center, Angle, Radius * 0.15, Radius * 0.56, 3.8, FaceZ);
			}
			AddSealPolygon(Sink, Center, Radius * 0.16, 4, Rotation, 3.0, FaceZ);
			break;
		case EEmblem::RailTies:
			// Parallel rails with cross ties and outer buffer bars.
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				const double Offset = Side * Radius * 0.38;
				const FVector2D Axis(FMath::Cos(Rotation), FMath::Sin(Rotation));
				const FVector2D SideAxis(-Axis.Y, Axis.X);
				AddSealBar(Sink, Center + SideAxis * Offset - Axis * Radius * 1.05,
					Center + SideAxis * Offset + Axis * Radius * 1.05, 5.4, FaceZ);
			}
			for (int32 Tie = -3; Tie <= 3; ++Tie)
			{
				const FVector2D Axis(FMath::Cos(Rotation), FMath::Sin(Rotation));
				const FVector2D SideAxis(-Axis.Y, Axis.X);
				const FVector2D TieCenter = Center + Axis * (Tie * Radius * 0.30);
				AddSealBar(Sink, TieCenter - SideAxis * Radius * 0.48, TieCenter + SideAxis * Radius * 0.48, 3.6, FaceZ);
			}
			AddSealDashedRing(Sink, Center, Radius * 1.16, Rotation + PI * 0.25, 2.8, FaceZ, 8, 0.42);
			break;
		case EEmblem::ChoirArcs:
			// Three layered chorusing arcs with a small central sound lens.
			AddSealArc(Sink, Center, Radius, Rotation + 0.15, Rotation + PI * 1.35, 5.4, FaceZ, 9);
			AddSealArc(Sink, Center, Radius * 0.74, Rotation + PI * 0.9, Rotation + PI * 2.15, 4.6, FaceZ, 8);
			AddSealArc(Sink, Center, Radius * 0.48, Rotation + PI * 1.55, Rotation + PI * 2.85, 4.0, FaceZ, 6);
			AddSealPolygon(Sink, Center, Radius * 0.16, 6, Rotation, 3.0, FaceZ);
			break;
		case EEmblem::Geyser:
			// Eight eruption spokes around a broken steam ring.
			for (int32 Spoke = 0; Spoke < 8; ++Spoke)
			{
				const double Angle = Rotation + Spoke * PI * 0.25;
				AddSealSpoke(Sink, Center, Angle, Radius * 0.42, Radius * (Spoke % 2 == 0 ? 1.28 : 1.04), 4.2, FaceZ);
			}
			AddSealDashedRing(Sink, Center, Radius, Rotation + 0.2, 3.8, FaceZ, 8, 0.58);
			AddSealArc(Sink, Center, Radius * 0.30, Rotation, Rotation + 2.0 * PI, 3.6, FaceZ, 8);
			break;
		case EEmblem::BellTower:
			// Octagonal tower plinth, bell arch and clapper stroke.
			AddSealPolygon(Sink, Center, Radius, 8, Rotation + PI / 8.0, 5.0, FaceZ);
			AddSealArc(Sink, Center, Radius * 0.58, Rotation + PI * 0.06, Rotation + PI * 0.94, 4.6, FaceZ, 7);
			AddSealSpoke(Sink, Center, Rotation + PI * 0.5, Radius * 0.56, Radius * 0.20, 4.4, FaceZ);
			AddSealSpoke(Sink, Center, Rotation - PI * 0.5, Radius * 0.24, Radius * 0.66, 3.4, FaceZ);
			AddSealDashedRing(Sink, Center, Radius * 0.88, Rotation, 2.8, FaceZ, 8, 0.45);
			break;
		default:
			break;
		}
	}

	/** Short-lived pulsing ring for arrival and phase changes. */
	void BuildBossPulse(EEmblem Emblem, const FVector2D& Center, double BodyRadius, double Progress,
		double FaceZ, bool bReduceFlash, TArray<FTransform>& Outline, TArray<FTransform>& Accent)
	{
		const double Damping = bReduceFlash ? WS2Danger::ReduceFlashPulseScale : 1.0;
		const double Ease = 1.0 - FMath::Square(1.0 - FMath::Clamp(Progress, 0.0, 1.0));
		const double Radius = BodyRadius * (1.30 + 1.15 * Ease) + 24.0;
		const double Width = FMath::Lerp(7.0, 2.2, Progress) * Damping;
		FSealSink Sink{ Outline, Accent };
		const double Fill = FMath::Lerp(0.72, 0.38, Progress);
		AddSealDashedRing(Sink, Center, Radius, static_cast<float>(Progress) * 1.4 + BodyRadius, Width, FaceZ, 12, Fill);
		if (!bReduceFlash)
		{
			AddSealDashedRing(Sink, Center, Radius * 0.86, -static_cast<float>(Progress) * 1.1, Width * 0.55,
				FaceZ - 0.4, 8, Fill * 0.85);
		}
		// Four outward ticks underline the signature emblem as the pulse expands.
		for (int32 Tick = 0; Tick < 4; ++Tick)
		{
			const double Angle = Tick * PI * 0.5 + (Emblem == EEmblem::Coil ? 0.4 : 0.0);
			const double Inner = Radius * 1.04;
			const double Outer = Radius * (1.16 + 0.10 * Ease);
			AddSealSpoke(Sink, Center, Angle, Inner, Outer, FMath::Max(1.8, Width * 0.7), FaceZ);
		}
	}
}

void AWS2Crowd::InitBossSignatureMeshes()
{
	if (GetNetMode() == NM_DedicatedServer || !BossSignatureMeshes.IsEmpty())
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
	BossSignatureMeshes.Add(CreateSignatureMesh(*this, Root, Cube, Material, TEXT("BossSigOutline"), OutlineColor));
	for (int32 Index = 0; Index < WS2BossSignatures::SignatureCount; ++Index)
	{
		const WS2BossSignatures::FSignature& Signature = WS2BossSignatures::At(Index);
		const FString Name = FString::Printf(TEXT("BossSigAccent%d"), Index);
		BossSignatureMeshes.Add(CreateSignatureMesh(*this, Root, Cube, Material, *Name, Signature.Accent));
	}
}

void AWS2Crowd::ClearBossSignatureRender()
{
	for (UInstancedStaticMeshComponent* Mesh : BossSignatureMeshes)
	{
		if (Mesh && Mesh->GetInstanceCount() > 0)
		{
			Mesh->ClearInstances();
		}
	}
}

double AWS2Crowd::BossSignatureNow() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0;
	}
	const AWS2GameState* State = World->GetGameState<AWS2GameState>();
	return HasAuthority() ? World->GetTimeSeconds() : (State ? State->GetServerWorldTimeSeconds() : 0.0);
}

void AWS2Crowd::PlayBossSignatureSfx(int32 BossIndex, const FVector2D& ArenaPos)
{
	if (!HasAuthority() || !Arena)
	{
		return;
	}
	const WS2BossSignatures::FSignature* Signature = WS2BossSignatures::ForBossIndex(BossIndex);
	if (!Signature)
	{
		return;
	}
	const FVector2D World = Arena->ArenaToWorld(ArenaPos);
	MulticastPlaySfx(static_cast<uint8>(WS2Audio::BossSignatureCue(Signature->CueSlot)),
		FVector(World.X, World.Y, 0.0));
}

void AWS2Crowd::EmitBossSignatureCue(int32 BossIndex, uint8 Kind, int32 Phase, const FVector2D& ArenaPos, float Duration)
{
	if (!HasAuthority() || !Arena || !WS2BossSignatures::ForBossIndex(BossIndex) || Duration <= 0.f)
	{
		return;
	}
	const double Now = BossSignatureNow();
	const FVector2D World = Arena->ArenaToWorld(ArenaPos);
	FWS2BossSignatureCue& Cue = BossSignatureCues.AddDefaulted_GetRef();
	Cue.Serial = ++NextBossSignatureSerial;
	Cue.BossIndex = static_cast<uint8>(FMath::Clamp(BossIndex, 0, 255));
	Cue.Kind = Kind == 1 ? 1 : 0;
	Cue.Phase = static_cast<uint8>(FMath::Clamp(Phase, 0, 255));
	Cue.Origin = FVector(World.X, World.Y, 0.0);
	Cue.StartedAt = static_cast<float>(Now);
	Cue.EndsAt = static_cast<float>(Now + Duration);
	ForceNetUpdate();
}

FString AWS2Crowd::GetActiveBossSignatureName() const
{
	const TArray<WS2::FBossDef>& Bosses = WS2::FDatabase::Get().Bosses;
	for (const FBossRuntime& Runtime : BossRuntimes)
	{
		if (Runtime.bDefeated || Runtime.Hp <= 0.f || !Bosses.IsValidIndex(Runtime.BossDefIndex))
		{
			continue;
		}
		if (!Enemies.IsValidIndex(Runtime.EnemySlot))
		{
			continue;
		}
		const FEnemy& Enemy = Enemies[Runtime.EnemySlot];
		if (!Enemy.bAlive || !Enemy.bBoss)
		{
			continue;
		}
		if (const WS2BossSignatures::FSignature* Signature = WS2BossSignatures::ForBossIndex(Runtime.BossDefIndex))
		{
			return FString(Signature->Name);
		}
	}
	return FString();
}

void AWS2Crowd::RenderBossSignatures()
{
	if (GetNetMode() == NM_DedicatedServer || BossSignatureMeshes.Num() != WS2BossSignatures::SignatureCount + 1)
	{
		return;
	}
	TArray<FTransform> Outline;
	TArray<FTransform> Accents[WS2BossSignatures::SignatureCount];
	const double Now = BossSignatureNow();
	const bool bReduceFlash = WS2InterfaceStyle::ReduceFlashEnabled();
	const double SealFaceZ = SealZ;

	if (Arena)
	{
		auto DrawSeal = [&](int32 BossIndex, const FVector2D& World, float BodyRadius)
		{
			const WS2BossSignatures::FSignature* Signature = WS2BossSignatures::ForBossIndex(BossIndex);
			if (!Signature || Signature->CueSlot >= WS2BossSignatures::SignatureCount)
			{
				return;
			}
			const double Radius = BodyRadius * Signature->EmblemScale + 16.0;
			const double Rotation = FMath::DegreesToRadians(Now * Signature->EmblemSpinDegPerSec);
			BuildBossSeal(Signature->Emblem, World, Radius, Rotation, SealFaceZ,
				Outline, Accents[Signature->CueSlot]);
		};
		if (HasAuthority())
		{
			for (const FEnemy& Enemy : Enemies)
			{
				if (Enemy.bAlive && Enemy.bBoss)
				{
					DrawSeal(Enemy.BossIndex, Arena->ArenaToWorld(Enemy.Pos), Enemy.Radius);
				}
			}
		}
		else
		{
			for (const FWS2NetEnemy& Row : NetEnemies.Rows)
			{
				if (Row.bBoss && Row.BossIndex >= 0)
				{
					DrawSeal(Row.BossIndex, FVector2D(Row.WorldPos), Row.Radius);
				}
			}
		}
	}

	for (const FWS2BossSignatureCue& Cue : BossSignatureCues)
	{
		if (Cue.EndsAt <= Cue.StartedAt || Now < Cue.StartedAt || Now >= Cue.EndsAt)
		{
			continue;
		}
		const WS2BossSignatures::FSignature* Signature = WS2BossSignatures::ForBossIndex(Cue.BossIndex);
		if (!Signature || Signature->CueSlot >= WS2BossSignatures::SignatureCount)
		{
			continue;
		}
		const TArray<WS2::FBossDef>& Bosses = WS2::FDatabase::Get().Bosses;
		const float BodyRadius = Bosses.IsValidIndex(Cue.BossIndex) ? Bosses[Cue.BossIndex].Radius : 48.f;
		const double Progress = FMath::Clamp((Now - Cue.StartedAt) / (Cue.EndsAt - Cue.StartedAt), 0.0, 1.0);
		BuildBossPulse(Signature->Emblem, FVector2D(Cue.Origin), BodyRadius, Progress,
			SealFaceZ + 1.6, bReduceFlash, Outline, Accents[Signature->CueSlot]);
	}

	FlushSignatureMesh(BossSignatureMeshes[OutlineLayer], Outline);
	for (int32 Index = 0; Index < WS2BossSignatures::SignatureCount; ++Index)
	{
		FlushSignatureMesh(BossSignatureMeshes[AccentLayerOffset + Index], Accents[Index]);
	}
}
