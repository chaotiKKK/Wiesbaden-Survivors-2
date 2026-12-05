#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"

namespace
{
	constexpr int32 FragmentCount = 13;
	constexpr int32 SparkCount = 16;
	constexpr int32 DustPuffs = 9;
	constexpr int32 RingSegments = 24;
	constexpr double LiveBossHeight = 20.0;

	UInstancedStaticMeshComponent* CreateDefeatLayer(AActor& Owner, USceneComponent* Parent, UStaticMesh& Mesh)
	{
		UInstancedStaticMeshComponent* Layer = NewObject<UInstancedStaticMeshComponent>(&Owner);
		Layer->SetupAttachment(Parent);
		Layer->SetMobility(EComponentMobility::Movable);
		Layer->SetStaticMesh(&Mesh);
		Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Layer->SetGenerateOverlapEvents(false);
		Layer->SetCanEverAffectNavigation(false);
		Layer->SetCastShadow(false);
		Owner.AddInstanceComponent(Layer);
		return Layer;
	}

	UInstancedStaticMeshComponent* CreateDefeatColorLayer(AActor& Owner, USceneComponent* Parent,
		UStaticMesh& Mesh, UMaterialInterface& Material, const FLinearColor& Color)
	{
		UInstancedStaticMeshComponent* Layer = CreateDefeatLayer(Owner, Parent, Mesh);
		UMaterialInstanceDynamic* Tint = UMaterialInstanceDynamic::Create(&Material, Layer);
		Tint->SetVectorParameterValue(TEXT("Color"), Color);
		Layer->SetMaterial(0, Tint);
		Layer->RegisterComponent();
		return Layer;
	}

	void ClearLayer(UInstancedStaticMeshComponent* Layer)
	{
		if (Layer && Layer->GetInstanceCount() > 0)
		{
			Layer->ClearInstances();
		}
	}
}

int32 AWS2Crowd::DrawBossDefeat(const FWS2BossDefeatCue& Cue, float Progress)
{
	if (GetNetMode() == NM_DedicatedServer || Progress < 0.f || Progress >= 1.f)
	{
		return INDEX_NONE;
	}

	UInstancedStaticMeshComponent* LiveBody = EnsureBossMesh(Cue.BossIndex);
	UStaticMesh* BodyMesh = LiveBody ? LiveBody->GetStaticMesh() : nullptr;
	const float* BaseScale = BossScale.Find(Cue.BossIndex);
	if (!BodyMesh || !BaseScale)
	{
		return INDEX_NONE;
	}

	const bool bPainted = PaintedBossMeshes.Contains(Cue.BossIndex);
	TObjectPtr<UInstancedStaticMeshComponent>& Body = BossDefeatBodies.FindOrAdd(Cue.BossIndex);
	if (!Body)
	{
		Body = CreateDefeatLayer(*this, Root, *BodyMesh);
		for (int32 Slot = 0; Slot < LiveBody->GetNumMaterials(); ++Slot)
		{
			Body->SetMaterial(Slot, LiveBody->GetMaterial(Slot));
		}
		if (bPainted)
		{
			Body->SetNumCustomDataFloats(1);
		}
		Body->RegisterComponent();
	}

	const FVector Origin(Cue.WorldOrigin);
	const double Facing = FRotator::DecompressAxisFromByte(Cue.FacingYaw);
	const double Squash = FMath::Sin(UE_PI * FMath::SmoothStep(0.f, 0.32f, Progress));
	const double Fold = FMath::SmoothStep(0.06f, 0.83f, Progress);
	const double Settle = FMath::SmoothStep(0.43f, 1.f, Progress);
	const double Side = Cue.Serial % 2 == 0 ? 1.0 : -1.0;
	const FBoxSphereBounds Bounds = BodyMesh->GetBounds();
	const FVector Foot(0.0, 0.0, Bounds.Origin.Z - Bounds.BoxExtent.Z);
	const double Height = Bounds.BoxExtent.Z * *BaseScale * 2.0;
	const FVector Scale = *BaseScale * FVector(1.0 + 0.09 * Squash - 0.74 * Settle,
		1.0 + 0.06 * Squash - 0.72 * Settle, 1.0 - 0.15 * Squash - 0.81 * Fold);
	const FQuat Rotation = FRotator(-27.0 * Fold, Facing + Side * 16.0 * Fold, Side * 32.0 * Fold).Quaternion();
	const FVector GroundedFoot = Origin + FVector(0.0, 0.0, LiveBossHeight + Foot.Z * *BaseScale - Height * 0.23 * Settle);
	const int32 Instance = Body->AddInstance(FTransform(Rotation, GroundedFoot - Rotation.RotateVector(Foot * Scale),
		Scale), true);
	if (Instance == INDEX_NONE)
	{
		return INDEX_NONE;
	}
	if (bPainted)
	{
		const float Core = FMath::Lerp(0.85f, 0.f, FMath::SmoothStep(0.05f, 0.59f, Progress));
		Body->SetCustomDataValue(Instance, 0, Core, true);
	}
	if (!WeaponRenderCube || !WeaponRenderColor)
	{
		return 0;
	}
	if (!BossDefeatFragments)
	{
		BossDefeatFragments = CreateDefeatColorLayer(*this, Root, *WeaponRenderCube, *WeaponRenderColor,
			FLinearColor(0.45f, 0.31f, 0.19f));
		BossDefeatSparks = CreateDefeatColorLayer(*this, Root, *WeaponRenderCube, *WeaponRenderColor,
			FLinearColor(2.26f, 0.99f, 0.27f));
		BossDefeatRing = CreateDefeatColorLayer(*this, Root, *WeaponRenderCube, *WeaponRenderColor,
			FLinearColor(0.33f, 0.21f, 0.11f));
		if (WeaponRenderPlane)
		{
			UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr,
				TEXT("/Game/Art/FX/M_WS2BossCollapseDust.M_WS2BossCollapseDust"));
			if (Material)
			{
				BossDefeatDust = CreateDefeatLayer(*this, Root, *WeaponRenderPlane);
				BossDefeatDust->SetMaterial(0, UMaterialInstanceDynamic::Create(Material, BossDefeatDust));
				BossDefeatDust->RegisterComponent();
			}
		}
	}

	const bool bMetallic = IsMetallicBossDefeat(Cue.BossIndex);
	const FLinearColor FragmentTint = bMetallic ? FLinearColor(0.27f, 0.30f, 0.34f) : FLinearColor(0.45f, 0.31f, 0.19f);
	const FLinearColor SparkTint = bMetallic ? FLinearColor(3.15f, 1.16f, 0.31f) : FLinearColor(1.92f, 1.32f, 0.63f);
	const FLinearColor RingTint = bMetallic ? FLinearColor(0.64f, 0.31f, 0.13f) : FLinearColor(0.53f, 0.34f, 0.18f);
	const float RingLight = 1.f - 0.72f * FMath::SmoothStep(0.06f, 0.84f, Progress);
	CastChecked<UMaterialInstanceDynamic>(BossDefeatFragments->GetMaterial(0))->SetVectorParameterValue(TEXT("Color"), FragmentTint);
	CastChecked<UMaterialInstanceDynamic>(BossDefeatSparks->GetMaterial(0))->SetVectorParameterValue(TEXT("Color"), SparkTint);
	CastChecked<UMaterialInstanceDynamic>(BossDefeatRing->GetMaterial(0))->SetVectorParameterValue(TEXT("Color"), RingTint * RingLight);

	const double Radius = FMath::Max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y) * *BaseScale;
	const double Fade = 1.0 - FMath::SmoothStep(0.59f, 1.f, Progress);
	FRandomStream Random(static_cast<int32>(Cue.Serial));
	for (int32 Index = 0; Index < FragmentCount; ++Index)
	{
		const double Heading = Facing + (Index + Random.FRandRange(-0.31f, 0.31f)) * (360.0 / FragmentCount);
		const FVector Direction = FRotator(0.0, Heading, 0.0).Vector();
		const double FlightEnd = Random.FRandRange(0.38f, 0.70f);
		const double Flight = FMath::Min(Progress / FlightEnd, 1.0);
		const double Travel = 1.0 - FMath::Square(1.0 - Flight);
		const double Distance = Radius * (0.21 + Travel * Random.FRandRange(0.63f, 1.4f));
		const double OriginHeight = FMath::Clamp(Height, 80.0, 230.0) * Random.FRandRange(0.18f, 0.41f);
		const double Lift = OriginHeight * (1.0 + 1.5 * Flight - 2.5 * FMath::Square(Flight));
		const FVector Position = Origin + Direction * Distance + FVector(0.0, 0.0, 5.0 + Lift);
		const double Size = Random.FRandRange(7.f, 18.f) * 0.01 * Fade;
		const FRotator Spin(28.0 + Flight * Random.FRandRange(90.f, 320.f), Heading + Flight * 70.0,
			22.0 - Flight * Random.FRandRange(64.f, 171.f));
		BossDefeatFragments->AddInstance(FTransform(Spin, Position, FVector(1.03, 0.54, 0.72) * Size), true);
	}

	FRandomStream SparkRandom(static_cast<int32>(Cue.Serial ^ 0x37b5u));
	for (int32 Index = 0; Index < SparkCount; ++Index)
	{
		const double Life = SparkRandom.FRandRange(0.42f, 0.67f);
		const double Flight = Progress / Life;
		const FVector2D Direction(FRotator(0.0, Facing + SparkRandom.FRandRange(0.f, 360.f), 0.0).Vector());
		const double Speed = SparkRandom.FRandRange(0.78f, bMetallic ? 1.78f : 1.42f);
		const double Peak = SparkRandom.FRandRange(23.f, bMetallic ? 78.f : 55.f);
		if (Flight >= 1.0)
		{
			continue;
		}
		const double Push = Flight * (1.55 - 0.55 * Flight);
		const FVector Velocity(Direction * Radius * Speed * (1.55 - 1.10 * Flight), Peak * (1.55 - 3.10 * Flight));
		const FVector Position = Origin + FVector(Direction * Radius * (0.50 + Push * Speed),
			19.0 + Peak * Flight * (1.55 - 1.55 * Flight));
		const double FadeSpark = 1.0 - FMath::SmoothStep(0.44, 1.0, Flight);
		const double Thickness = (bMetallic ? 0.035 : 0.029) * FadeSpark;
		BossDefeatSparks->AddInstance(FTransform(Velocity.Rotation(), Position,
			FVector((bMetallic ? 0.46 : 0.34) * FadeSpark, Thickness, Thickness)), true);
	}

	if (BossDefeatDust)
	{
		const float Opacity = 0.79f * FMath::SmoothStep(0.04f, 0.23f, Progress)
			* (1.f - FMath::SmoothStep(0.41f, 1.f, Progress));
		UMaterialInstanceDynamic* Dust = CastChecked<UMaterialInstanceDynamic>(BossDefeatDust->GetMaterial(0));
		Dust->SetScalarParameterValue(TEXT("Opacity"), Opacity);
		Dust->SetVectorParameterValue(TEXT("Tint"),
			bMetallic ? FLinearColor(0.25f, 0.34f, 0.45f) : FLinearColor(0.52f, 0.36f, 0.23f));
		const double Spread = 1.0 - FMath::Square(1.0 - Progress);
		FRandomStream DustRandom(static_cast<int32>(Cue.Serial ^ 0x4eedu));
		for (int32 Index = 0; Index < DustPuffs && Opacity > 0.008f; ++Index)
		{
			const double Heading = Facing + (Index + DustRandom.FRandRange(-0.28f, 0.28f)) * (360.0 / DustPuffs);
			// Lead with a ground-hugging burst that clears the collapsing silhouette.
			const double Drift = Radius * (0.44 + Spread * DustRandom.FRandRange(0.72f, 1.16f));
			const FVector Position = Origin + FRotator(0.0, Heading, 0.0).Vector() * Drift
				+ FVector(0.0, 0.0, 9.0 + Index * 0.7 + Spread * (bMetallic ? 26.0 : 17.0));
			const double Size = Radius * (0.44 + Spread * DustRandom.FRandRange(0.86f, 1.36f)) * 0.01;
			const double Flatten = DustRandom.FRandRange(0.69f, 0.96f);
			BossDefeatDust->AddInstance(FTransform(FRotator(0.0, Heading + 32.0 * Spread, 0.0), Position,
				FVector(Size, Size * Flatten, 1.0)), true);
		}
	}

	const double Travel = FMath::SmoothStep(0.f, 0.94f, Progress);
	const double RingRadius = Radius * FMath::Lerp(0.76, 1.57, Travel);
	const double SegmentAngle = 360.0 / RingSegments;
	const double SegmentLength = 2.0 * RingRadius * FMath::Sin(UE_PI / RingSegments);
	for (int32 Index = 0; Index < RingSegments; ++Index)
	{
		// Interrupt the ring at three seams so it reads as the breaking footprint.
		if (Index % 8 == 7)
		{
			continue;
		}
		const double Angle = Facing + (Index + 0.5) * SegmentAngle;
		const FVector Center = Origin + FRotator(0.0, Angle, 0.0).Vector() * RingRadius + FVector(0.0, 0.0, 3.0);
		const FVector Size(SegmentLength, 4.6 * Fade, 1.5);
		BossDefeatRing->AddInstance(FTransform(FRotator(0.0, Angle + 90.0, 0.0), Center, Size * 0.01), true);
	}
	return FragmentCount;
}

void AWS2Crowd::ClearBossDefeatRender()
{
	for (const auto& Pair : BossDefeatBodies)
	{
		ClearLayer(Pair.Value.Get());
	}
	ClearLayer(BossDefeatFragments.Get());
	ClearLayer(BossDefeatSparks.Get());
	ClearLayer(BossDefeatDust.Get());
	ClearLayer(BossDefeatRing.Get());
}
