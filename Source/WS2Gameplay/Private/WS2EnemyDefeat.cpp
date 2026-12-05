#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2Data.h"
#include "WS2PackageTrace.h"
#include "WS2WeaponVisualProfile.h"

namespace
{
	enum class EDefeatProfile : uint8
	{
		Ordinary, Armored, Volatile, Arcane, Elite
	};

	struct FDefeatLook
	{
		const TCHAR* Name;
		FLinearColor Light;
		FLinearColor Dust;
		FLinearColor Fragment;
		double Reach;
		double Lift;
		int32 Shards;
		bool bPressure;
	};

	const FDefeatLook EnemyDefeatLooks[] =
	{
		{TEXT("ordinary"), {1.38f, 0.79f, 0.41f}, {0.14f, 0.11f, 0.084f}, {0.22f, 0.19f, 0.14f}, 2.0, 0.96, 6, false},
		{TEXT("armored"), {1.73f, 1.09f, 0.48f}, {0.16f, 0.13f, 0.103f}, {0.27f, 0.26f, 0.23f}, 2.9, 1.34, 7, true},
		{TEXT("volatile"), {1.95f, 0.63f, 0.24f}, {0.19f, 0.10f, 0.062f}, {0.33f, 0.18f, 0.10f}, 3.8, 1.51, 8, true},
		{TEXT("arcane"), {0.46f, 1.35f, 1.10f}, {0.09f, 0.16f, 0.143f}, {0.15f, 0.30f, 0.27f}, 2.6, 1.30, 6, true},
		{TEXT("elite"), {1.87f, 1.36f, 0.61f}, {0.20f, 0.15f, 0.088f}, {0.38f, 0.28f, 0.15f}, 3.3, 1.56, 8, true}
	};
	static_assert(UE_ARRAY_COUNT(EnemyDefeatLooks) == static_cast<int32>(EDefeatProfile::Elite) + 1);
	constexpr int32 MaxDefeatCues = 14;
	constexpr int32 DefeatDataFloats = 3;
	constexpr float ProgressCapture = 0.16f;

	EDefeatProfile DefeatProfile(const WS2::FEnemyDef& Def, bool bElite)
	{
		if (Def.AI == TEXT("exploder") || Def.Id == TEXT("bomber"))
		{
			return EDefeatProfile::Volatile;
		}
		if (bElite || Def.Id == TEXT("elite"))
		{
			return EDefeatProfile::Elite;
		}
		if (Def.Armor >= 5.f || Def.Id == TEXT("tank"))
		{
			return EDefeatProfile::Armored;
		}
		if (Def.Id == TEXT("healer") || Def.Id == TEXT("spitter") || Def.Id == TEXT("shielder") ||
			Def.Id == TEXT("weaver") || Def.Id == TEXT("ghost"))
		{
			return EDefeatProfile::Arcane;
		}
		return EDefeatProfile::Ordinary;
	}

	UInstancedStaticMeshComponent* MakeDefeatLayer(AActor& Owner, UStaticMesh& Mesh,
		UMaterialInterface& Material, const FLinearColor& Color, bool bCard, int32 DrawOrder)
	{
		UInstancedStaticMeshComponent* Layer = NewObject<UInstancedStaticMeshComponent>(&Owner);
		Layer->SetupAttachment(Owner.GetRootComponent());
		Layer->SetMobility(EComponentMobility::Movable);
		Layer->SetStaticMesh(&Mesh);
		Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Layer->SetGenerateOverlapEvents(false);
		Layer->SetCanEverAffectNavigation(false);
		Layer->SetCastShadow(false);
		Layer->SetTranslucentSortPriority(DrawOrder);
		if (bCard)
		{
			Layer->SetNumCustomDataFloats(DefeatDataFloats);
		}
		UMaterialInstanceDynamic* Tint = UMaterialInstanceDynamic::Create(&Material, Layer);
		Tint->SetVectorParameterValue(bCard ? TEXT("Tint") : TEXT("Color"), Color);
		Layer->SetMaterial(0, Tint);
		Owner.AddInstanceComponent(Layer);
		Layer->RegisterComponent();
		return Layer;
	}

	void AddDefeatCard(UInstancedStaticMeshComponent* Layer, const FVector& Position, double Heading,
		const FVector2D& Size, int32 Row, float Progress, float Opacity)
	{
		if (!Layer || Opacity <= 0.015f)
		{
			return;
		}
		const int32 Instance = Layer->AddInstance(FTransform(FRotator(0.0, Heading, 0.0),
			Position, FVector(Size.X * 0.01, Size.Y * 0.01, 1.0)), true);
		if (Instance != INDEX_NONE)
		{
			Layer->SetCustomDataValue(Instance, 0, static_cast<float>(Row), false);
			Layer->SetCustomDataValue(Instance, 1, FMath::FloorToFloat(FMath::Clamp(Progress * 4.f, 0.f, 3.f)), false);
			Layer->SetCustomDataValue(Instance, 2, FMath::Min(1.f, Opacity), false);
		}
	}

	void AddBlendedDust(UInstancedStaticMeshComponent* Layer, const FVector& Position, double Heading,
		const FVector2D& Size, float Progress, float Opacity)
	{
		// The four-frame atlas is point-selected by the material. Crossfade two
		// adjacent frames so that a slowly expanding puff does not jump in steps.
		const float Frame = FMath::Clamp(Progress, 0.f, 1.f) * 3.f;
		const int32 First = FMath::FloorToInt(Frame);
		const float Blend = Frame - First;
		AddDefeatCard(Layer, Position, Heading, Size, 1, (First + 0.5f) * 0.25f, Opacity * (1.f - Blend));
		if (First < 3 && Blend > 0.015f)
		{
			AddDefeatCard(Layer, Position, Heading, Size, 1, (First + 1.5f) * 0.25f, Opacity * Blend);
		}
	}

	const FString& DefeatShotStem()
	{
		static const FString Stem = []
		{
			FString Value;
			FParse::Value(FCommandLine::Get(), TEXT("ws2enemydefeatshot="), Value);
			return FPaths::IsRelative(Value) ? FString() : Value;
		}();
		return Stem;
	}

	bool TraceEnemyDefeat()
	{
		static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2enemydefeattrace"));
		return bTrace || !DefeatShotStem().IsEmpty();
	}
}

void AWS2Crowd::InitEnemyDefeatMeshes()
{
	ActiveEnemyDefeats.Reserve(MaxDefeatCues);
	if (GetNetMode() == NM_DedicatedServer || !WeaponRenderCube || !WeaponRenderColor)
	{
		return;
	}

	UMaterialInterface* Atlas = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/FX/M_WS2EnemyDefeat.M_WS2EnemyDefeat"));
	const bool bCanDrawCards = Atlas && WeaponRenderPlane;
	UStaticMesh* ShardMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (!ShardMesh)
	{
		ShardMesh = WeaponRenderCube;
	}
	for (const FDefeatLook& Look : EnemyDefeatLooks)
	{
		EnemyDefeatFragments.Add(MakeDefeatLayer(*this, *ShardMesh, *WeaponRenderColor, Look.Fragment, false, 0));
		EnemyDefeatLight.Add(bCanDrawCards ? MakeDefeatLayer(*this, *WeaponRenderPlane, *Atlas, Look.Light, true, 0) : nullptr);
		EnemyDefeatDust.Add(bCanDrawCards ? MakeDefeatLayer(*this, *WeaponRenderPlane, *Atlas, Look.Dust, true, -1) : nullptr);
	}
}

void AWS2Crowd::PublishEnemyDefeat(const FEnemy& Enemy, const WS2::FEnemyDef& Def, const FVector2D& FinalBlow,
	EWS2WeaponStyle Style)
{
	if (!HasAuthority() || !Arena)
	{
		return;
	}
	const EDefeatProfile Profile = DefeatProfile(Def, Enemy.bElite);
	if (ActiveEnemyDefeats.Num() == MaxDefeatCues)
	{
		const int32 Ordinary = ActiveEnemyDefeats.IndexOfByPredicate([](const FWS2WeaponFx& Effect)
		{
			return Effect.Aperture == static_cast<float>(EDefeatProfile::Ordinary);
		});
		if (Ordinary == INDEX_NONE && Profile == EDefeatProfile::Ordinary)
		{
			return;
		}
		ActiveEnemyDefeats.RemoveAt(Ordinary == INDEX_NONE ? 0 : Ordinary, EAllowShrinking::No);
	}

	FWS2WeaponFx& Cue = ActiveEnemyDefeats.AddDefaulted_GetRef();
	Cue.Kind = EWS2WeaponFxKind::EnemyDefeat;
	Cue.Style = Style;
	Cue.Start = Arena->ArenaToWorld(Enemy.Pos);
	Cue.End = Cue.Start + FinalBlow.GetSafeNormal();
	Cue.StartedAt = GetWorld()->GetTimeSeconds();
	Cue.Aperture = static_cast<float>(Profile);
	Cue.Size = Enemy.Radius;
	Cue.StartHeight = Def.bFly ? 28.f : 0.f;
	if (TraceEnemyDefeat() && EnemyDefeatTraceCount < 240)
	{
		++EnemyDefeatTraceCount;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("ENEMY DEFEAT CUE profile=%s enemy=%s origin=(%.2f,%.2f) started=%.5f active=%d impulse=(%.3f,%.3f) family=%s"),
			EnemyDefeatLooks[static_cast<int32>(Profile)].Name, *Def.Id, Cue.Start.X, Cue.Start.Y,
			Cue.StartedAt, ActiveEnemyDefeats.Num(), Cue.End.X - Cue.Start.X, Cue.End.Y - Cue.Start.Y,
			Style < EWS2WeaponStyle::Count ? WS2WeaponVisual::Profile(Style).Family : TEXT("untyped")));
	}
}

void AWS2Crowd::RenderEnemyDefeats(TConstArrayView<FWS2WeaponFx> Effects)
{
	const auto Clear = [](const TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Components)
	{
		for (UInstancedStaticMeshComponent* Layer : Components)
		{
			if (Layer && Layer->GetInstanceCount() > 0)
			{
				Layer->ClearInstances();
			}
		}
	};
	Clear(EnemyDefeatFragments);
	Clear(EnemyDefeatLight);
	Clear(EnemyDefeatDust);
	if (Effects.IsEmpty() || EnemyDefeatFragments.IsEmpty())
	{
		return;
	}

	const UWorld& World = *GetWorld();
	const AGameStateBase* State = World.GetGameState();
	const double Now = State ? State->GetServerWorldTimeSeconds() : World.GetTimeSeconds();
	const float Life = WS2WeaponVisual::Lifetime(EWS2WeaponFxKind::EnemyDefeat);
	int32 Rendered = 0;
	for (const FWS2WeaponFx& Effect : Effects)
	{
		if (Effect.Kind != EWS2WeaponFxKind::EnemyDefeat)
		{
			continue;
		}
		const double Age = Now - Effect.StartedAt;
		if (Age < -0.07 || Age >= Life)
		{
			continue;
		}
		const float T = FMath::Max(0.f, static_cast<float>(Age / Life));
		const int32 Profile = FMath::Clamp(static_cast<int32>(Effect.Aperture), 0, static_cast<int32>(UE_ARRAY_COUNT(EnemyDefeatLooks)) - 1);
		const FDefeatLook& Look = EnemyDefeatLooks[Profile];
		UInstancedStaticMeshComponent* Light = EnemyDefeatLight[Profile];
		UInstancedStaticMeshComponent* Dust = EnemyDefeatDust[Profile];
		UInstancedStaticMeshComponent* Fragments = EnemyDefeatFragments[Profile];
		const double Radius = FMath::Clamp(static_cast<double>(Effect.Size), 8.0, 42.0);
		const FVector Origin(Effect.Start, 0.0);
		const uint32 Seed = HashCombineFast(GetTypeHash(Effect.Start), GetTypeHash(Effect.StartedAt));
		FRandomStream Random(static_cast<int32>(Seed));
		const FVector2D Travel = (Effect.End - Effect.Start).GetSafeNormal();
		const FVector Blow(Travel, 0.0);
		const double Heading = Travel.IsNearlyZero() ? static_cast<double>(Seed % 360u)
			: FMath::RadiansToDegrees(FMath::Atan2(Travel.Y, Travel.X));
		const bool bHeavy = Profile == static_cast<int32>(EDefeatProfile::Armored) || Profile == static_cast<int32>(EDefeatProfile::Elite);
		const bool bWet = Effect.Style == EWS2WeaponStyle::Water;
		const bool bHeavyBlow = Effect.Style == EWS2WeaponStyle::Steel || Effect.Style == EWS2WeaponStyle::Slug
			|| Effect.Style == EWS2WeaponStyle::Rail || Effect.Style == EWS2WeaponStyle::Scatter;
		const double Carry = bHeavyBlow ? 0.89 : bWet ? 0.42 : 0.64;
		const float Push = 1.f - FMath::Pow(1.f - T, 2.7f);
		const float Shrink = 1.f - FMath::SmoothStep(0.61f, 1.f, T);

		const float CoreAge = T / 0.26f;
		const double Core = Radius * (Look.bPressure ? 3.25 : 2.72);
		AddDefeatCard(Light, Origin + FVector(0.0, 0.0, 22.0 + Effect.StartHeight * (1.f - T)),
			Heading, FVector2D(Core * (1.0 + T), Core * 0.85), 0, CoreAge,
			0.96f * (1.f - FMath::SmoothStep(0.03f, 1.f, CoreAge)));

		if (Look.bPressure)
		{
			const float WaveAge = T / 0.66f;
			const double Diameter = Radius * (2.1 + Look.Reach * 1.84 * Push);
			AddDefeatCard(Light, Origin + FVector(0.0, 0.0, 5.0), Heading + 13.0,
				FVector2D(Diameter, Diameter), 2, WaveAge,
				0.58f * (1.f - FMath::SmoothStep(0.0f, 1.f, WaveAge)));
		}

		const int32 Plumes = Look.bPressure ? 3 : 2;
		for (int32 Index = 0; Index < Plumes; ++Index)
		{
			const double Yaw = Heading + (Index + Random.FRandRange(-0.2f, 0.2f)) * (360.0 / Plumes);
			const FVector Air = FRotator(0.0, Yaw, 0.0).Vector();
			const double Puff = Radius * Random.FRandRange(2.2f, 3.3f) * (0.50 + Push);
			const FVector Position = Origin + (Air * (0.37 + Push * Look.Reach * 0.53) + Blow * (Push * Carry)) * Radius
				+ FVector(0.0, 0.0, 6.0 + Radius * (bWet ? 0.18 : 0.38) * Push);
			const float DustOpacity = (Look.bPressure ? 0.69f : 0.57f)
				* (bWet ? 0.53f : 1.f) * FMath::SmoothStep(0.0f, 0.17f, T) * Shrink;
			AddBlendedDust(Dust, Position, Yaw + Push * 52.0, FVector2D(Puff, Puff * 0.80), T, DustOpacity);
		}

		for (int32 Index = 0; Index < Look.Shards; ++Index)
		{
			const double Yaw = Heading + (Index + Random.FRandRange(-0.32f, 0.32f)) * (360.0 / Look.Shards);
			const FVector Radial = FRotator(0.0, Yaw, 0.0).Vector();
			const double Reach = Radius * Look.Reach * Random.FRandRange(0.54f, 1.0f);
			const double MaxLift = Radius * Look.Lift * Random.FRandRange(0.67f, 1.29f);
			const double LandAt = bHeavy ? 0.58 : 0.71;
			const double Flight = FMath::Min(1.0, T / LandAt);
			const double Bounce = FMath::Clamp((T - LandAt) / 0.24, 0.0, 1.0);
			const double Length = Radius * Random.FRandRange(0.33f, bHeavy ? 0.76f : 0.63f) * Shrink;
			const double Z = FMath::Max(3.0, Length * 0.55) + Effect.StartHeight * (1.0 - Flight) + MaxLift *
				(4.0 * Flight * (1.0 - Flight) + 0.36 * Bounce * (1.0 - Bounce));
			const FVector Dispersal = (Radial + Blow * Carry) * (Reach * Push);
			const FVector Position = Origin + Radial * (Radius * 0.21) + Dispersal + FVector(0.0, 0.0, Z);
			const double Width = Random.FRandRange(0.30f, 0.54f);
			if (Length > 0.85)
			{
				const double Tumble = LandAt * Flight + Bounce * 0.14;
				const FRotator Spin(FMath::Lerp(21.0 + Tumble * 208.0, 12.0, FMath::SmoothStep(0.66, 1.0, Bounce)),
					Yaw + Tumble * 74.0, -27.0 + Tumble * 131.0);
				// The faceted, narrow cone reads as a splinter while tumbling; vary
				// proportions deterministically for the same cue on host and guests.
				Fragments->AddInstance(FTransform(Spin, Position, FVector(Length * Width, Length * 0.40, Length * 1.10) * 0.01), true);
			}
			if (Index % 2 == 0 && T < 0.48f)
			{
				const double Spark = Radius * (1.34 - T * 1.54);
				AddDefeatCard(Light, Position + Radial * Radius * 0.36, Yaw,
					FVector2D(Spark, Spark * 0.30), 3, T / 0.48f, 0.71f * (1.f - T * 2.08f));
			}
		}

		if (TraceEnemyDefeat() && TraceEnemyDefeatVisuals.Num() < 240 && !TraceEnemyDefeatVisuals.Contains(Seed))
		{
			TraceEnemyDefeatVisuals.Add(Seed);
			WS2PackageTrace::Write(FString::Printf(
				TEXT("ENEMY DEFEAT DRAW role=%s profile=%s origin=(%.2f,%.2f) started=%.5f age=%.3f layers=%s shards=%d impulse=(%.3f,%.3f) family=%s"),
				HasAuthority() ? TEXT("host") : TEXT("client"), Look.Name, Origin.X, Origin.Y, Effect.StartedAt,
				Age, Light && Dust ? TEXT("cards+geometry") : TEXT("geometry"), Look.Shards, Travel.X, Travel.Y,
				Effect.Style < EWS2WeaponStyle::Count ? WS2WeaponVisual::Profile(Effect.Style).Family : TEXT("untyped")));
		}
		const uint8 ShotBit = static_cast<uint8>(1 << Profile);
		if (T >= ProgressCapture && T <= 0.56f && !(CapturedEnemyDefeatProfiles & ShotBit)
			&& !DefeatShotStem().IsEmpty() && !FScreenshotRequest::IsScreenshotRequested())
		{
			const APlayerController* Local = World.GetFirstPlayerController();
			FVector2D Screen;
			if (Local && Local->IsLocalController() && Local->ProjectWorldLocationToScreen(Origin, Screen))
			{
				int32 Width = 0;
				int32 Height = 0;
				Local->GetViewportSize(Width, Height);
				if (Screen.X > 26.0 && Screen.X < Width - 26.0 && Screen.Y > 26.0 && Screen.Y < Height - 26.0)
				{
					const FString Shot = FString::Printf(TEXT("%s_%s.png"), *DefeatShotStem(), Look.Name);
					CapturedEnemyDefeatProfiles |= ShotBit;
					FScreenshotRequest::RequestScreenshot(Shot, true, false);
					WS2PackageTrace::Write(FString::Printf(
						TEXT("ENEMY DEFEAT SHOT role=%s profile=%s age=%.3f screen=(%.1f,%.1f) screenshot=%s"),
						HasAuthority() ? TEXT("host") : TEXT("client"), Look.Name, Age, Screen.X, Screen.Y, *Shot));
				}
			}
		}
		if (++Rendered == MaxDefeatCues)
		{
			break;
		}
	}
	for (const auto* CardComponents : {&EnemyDefeatDust, &EnemyDefeatLight})
	{
		for (UInstancedStaticMeshComponent* Layer : *CardComponents)
		{
			if (Layer && Layer->GetInstanceCount() > 0)
			{
				Layer->MarkRenderStateDirty();
			}
		}
	}
}
