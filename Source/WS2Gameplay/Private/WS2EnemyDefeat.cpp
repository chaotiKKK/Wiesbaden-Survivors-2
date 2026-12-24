#include "WS2Crowd.h"

#include "Algo/Count.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "Math/RotationMatrix.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2CombatFeel.h"
#include "WS2Data.h"
#include "WS2GroundBars.h"
#include "WS2InterfaceStyle.h"
#include "WS2ImpactMotionSettings.h"
#include "WS2PackageTrace.h"
#include "WS2WeaponVisualProfile.h"

namespace
{
	enum class EDefeatProfile : uint8
	{
		Ordinary, Armored, Volatile, Arcane, Elite, Corroded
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
		bool bPlated = false;
	};

	const FDefeatLook EnemyDefeatLooks[] =
	{
		{TEXT("ordinary"), {2.30f, 0.24f, 0.10f}, {0.24f, 0.11f, 0.08f}, {0.58f, 0.16f, 0.10f}, 3.15, 1.42, 14, false},
		{TEXT("armored"), {2.05f, 0.18f, 0.09f}, {0.20f, 0.10f, 0.09f}, {0.42f, 0.19f, 0.18f}, 3.3, 1.5, 12, true, true},
		{TEXT("volatile"), {2.55f, 0.30f, 0.06f}, {0.28f, 0.09f, 0.04f}, {0.62f, 0.14f, 0.06f}, 4.25, 1.68, 16, true},
		{TEXT("arcane"), {1.95f, 0.15f, 0.18f}, {0.20f, 0.08f, 0.12f}, {0.50f, 0.10f, 0.16f}, 3.0, 1.46, 11, true},
		{TEXT("elite"), {2.65f, 0.28f, 0.07f}, {0.30f, 0.10f, 0.06f}, {0.72f, 0.20f, 0.09f}, 3.75, 1.74, 16, true, true},
		{TEXT("corroded"), {1.70f, 0.24f, 0.06f}, {0.24f, 0.14f, 0.06f}, {0.48f, 0.24f, 0.08f}, 1.95, 2.05, 12, false}
	};
	static_assert(UE_ARRAY_COUNT(EnemyDefeatLooks) == static_cast<int32>(EDefeatProfile::Corroded) + 1);
	constexpr int32 MaxDefeatCues = 28;
	constexpr int32 MaxDetailedDefeats = 12;
	constexpr int32 MaxOrdinaryDetailedDefeats = 9;
	constexpr float DefeatMergeWindow = 0.06f;
	constexpr float DefeatMarkerHeadStart = 0.16f;
	constexpr int32 DefeatDataFloats = 3;
	constexpr float ProgressCapture = 0.16f;
	constexpr int32 DefeatMarkBars = 4;
	constexpr int32 DefeatFixedGroundCards = 4;
	constexpr int32 MaxDefeatGroundSparks = 3;
	static_assert(DefeatFixedGroundCards + MaxDefeatGroundSparks == 7);

	// Kill feedback is deliberately red across every profile: the X marker and
	// the ground splash must read as one event even when debris and silhouette
	// differ. Values above 1 are intentional HDR tints for the unlit cards.
	const FLinearColor DefeatMarkRed(1.85f, 0.16f, 0.10f);
	const FLinearColor DefeatMarkEliteRed(2.45f, 0.24f, 0.07f);
	const FLinearColor DefeatGroundRed(1.65f, 0.10f, 0.07f);
	const FLinearColor DefeatGroundEliteRed(2.20f, 0.17f, 0.05f);
	const FLinearColor DefeatMarkOutlineRed(0.06f, 0.004f, 0.006f);
	const FLinearColor DefeatGroundShadeRed(0.035f, 0.008f, 0.010f);

	struct FDefeatCueTiming
	{
		float MarkScale;
		float SplashProgress;
		float SplashSpread;
		float SplashOpacity;
		int32 Sparks;
	};

	FDefeatCueTiming DefeatCueTiming(float Age, bool bElite, float MotionScale)
	{
		const float MarkScale = 1.f - FMath::SmoothStep(bElite ? 0.26f : 0.22f, bElite ? 0.42f : 0.36f, Age);
		const float Splash = FMath::Clamp(Age / (bElite ? 0.48f : 0.41f), 0.f, 1.f);
		const float UnspentSpread = 1.f - FMath::Clamp(Age / 0.19f, 0.f, 1.f);
		const float Spread = 1.f - UnspentSpread * UnspentSpread;
		const float Opacity = 0.94f * (1.f - FMath::SmoothStep(0.09f, 1.f, Splash));
		const int32 Sparks = MotionScale <= 0.f || Splash >= 0.72f ? 0
			: MotionScale < 0.70f ? (bElite ? 2 : 1) : (bElite ? MaxDefeatGroundSparks : 2);
		return {MarkScale, Splash, Spread, Opacity, Sparks};
	}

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

	using FDefeatFrameMap = TMap<UInstancedStaticMeshComponent*, FWS2InstanceFrameBuffer>;

	bool AddDefeatCard(FDefeatFrameMap& FrameData, UInstancedStaticMeshComponent* Layer, const FVector& Position,
		double Heading, const FVector2D& Size, int32 Row, float Progress, float Opacity)
	{
		if (!Layer || Opacity <= 0.015f)
		{
			return false;
		}
		FWS2InstanceFrameBuffer& Buffer = FrameData.FindOrAdd(Layer);
		Buffer.Transforms.Add(FTransform(FRotator(0.0, Heading, 0.0),
			Position, FVector(Size.X * 0.01, Size.Y * 0.01, 1.0)));
		Buffer.CustomData.Add(static_cast<float>(Row));
		Buffer.CustomData.Add(FMath::FloorToFloat(FMath::Clamp(Progress * 4.f, 0.f, 3.f)));
		Buffer.CustomData.Add(FMath::Min(1.f, Opacity));
		return true;
	}

	void AddBlendedDust(FDefeatFrameMap& FrameData, UInstancedStaticMeshComponent* Layer, const FVector& Position,
		double Heading, const FVector2D& Size, float Progress, float Opacity)
	{
		// The four-frame atlas is point-selected by the material. Crossfade two
		// adjacent frames so that a slowly expanding puff does not jump in steps.
		const float Frame = FMath::Clamp(Progress, 0.f, 1.f) * 3.f;
		const int32 First = FMath::FloorToInt(Frame);
		const float Blend = Frame - First;
		AddDefeatCard(FrameData, Layer, Position, Heading, Size, 1, (First + 0.5f) * 0.25f, Opacity * (1.f - Blend));
		if (First < 3 && Blend > 0.015f)
		{
			AddDefeatCard(FrameData, Layer, Position, Heading, Size, 1, (First + 1.5f) * 0.25f, Opacity * Blend);
		}
	}

	int32 AddDefeatMark(FDefeatFrameMap& FrameData, UInstancedStaticMeshComponent* Outline,
		UInstancedStaticMeshComponent* Face, const FRotationMatrix& View, const FVector& Origin, double Size)
	{
		if (!Outline || !Face || Size < 9.0)
		{
			return 0;
		}
		const FVector Right = View.GetScaledAxis(EAxis::Y);
		const FVector Up = View.GetScaledAxis(EAxis::Z);
		const FVector TowardsCamera = -View.GetScaledAxis(EAxis::X);
		const double Stroke = Size * 0.14;
		int32 Bars = 0;
		// Four separated strokes leave the center open for the enemy and the existing hit glyph.
		for (int32 Index = 0; Index < DefeatMarkBars; ++Index)
		{
			const FVector Diagonal = Right * (Index < 2 ? -1.0 : 1.0) + Up * (Index % 2 == 0 ? -1.0 : 1.0);
			const FQuat Rotation = FRotationMatrix::MakeFromXZ(Diagonal, TowardsCamera).ToQuat();
			const FVector Center = Origin + Diagonal * (Size * 0.39);
			FrameData.FindOrAdd(Outline).Transforms.Add(FTransform(Rotation, Center,
				FVector(Size * 0.55 + Stroke, Stroke * 2.0, 1.8) * 0.01));
			FrameData.FindOrAdd(Face).Transforms.Add(FTransform(Rotation, Center + TowardsCamera * 1.4,
				FVector(Size * 0.55, Stroke, 1.2) * 0.01));
			++Bars;
		}
		return Bars;
	}

	int32 AddGroundDefeatSplash(FDefeatFrameMap& FrameData, UInstancedStaticMeshComponent* Shade,
		UInstancedStaticMeshComponent* Light, const FVector& Origin, const FVector& Travel, double Heading,
		double Radius, bool bElite, bool bDetailed, double ClusterScale, float MotionScale,
		const FDefeatCueTiming& Timing, uint32 Seed)
	{
		if (!Shade || !Light || Timing.SplashOpacity <= 0.015f)
		{
			return 0;
		}
		const float Progress = Timing.SplashProgress;
		const double Spread = FMath::Lerp(0.80, static_cast<double>(Timing.SplashSpread), static_cast<double>(MotionScale));
		const float PatternAge = MotionScale > 0.f ? Progress : 0.27f;
		const double Length = FMath::Clamp(Radius * (bElite ? 8.6 : 8.0), 102.0, 202.0)
			* (0.59 + 0.52 * Spread) * ClusterScale;
		const double Width = Length * (bElite ? 0.80 : 0.76);
		const FVector Along = Travel.IsNearlyZero() ? FRotator(0.0, Heading, 0.0).Vector() : Travel;
		const FVector Across(-Along.Y, Along.X, 0.0);
		const FVector Floor = Origin + Along * (Length * (0.03 + 0.10 * Spread));
		const float Opacity = Timing.SplashOpacity;
		const auto Place = [&](UInstancedStaticMeshComponent* Layer, const FVector& Position, double Height, double Yaw,
			double W, double H, int32 Row, float FrameAge, float Strength)
		{
			return AddDefeatCard(FrameData, Layer, Position + FVector(0.0, 0.0, Height), Yaw, FVector2D(W, H),
				Row, FrameAge, Opacity * Strength) ? 1 : 0;
		};
		// A dark irregular rim separates the wet shape from pale paving. The two colored lobes break its symmetry.
		int32 Cards = Place(Shade, Floor, 3.6, Heading - 19.0, Length, Width, 1, PatternAge, 1.f);
		Cards += Place(Light, Floor + Across * (Width * 0.08), 5.0, Heading + 13.0,
			Length * 0.80, Width * 0.79, 1, PatternAge, 0.96f - 0.24f * Progress);
		if (!bDetailed)
		{
			return Cards;
		}
		Cards += Place(Shade, Floor - Along * (Length * 0.04), 4.0, Heading + 26.0,
			Length * 1.12, Width * 1.13, 2, PatternAge, 0.86f);
		Cards += Place(Light, Floor + Along * (Length * 0.24) - Across * (Width * 0.20), 5.4, Heading - 29.0,
			Length * 0.62, Width * 0.53, 1, PatternAge, 0.82f - 0.22f * Progress);

		FRandomStream Spray(static_cast<int32>(Seed ^ 0x78ed44abu));
		for (int32 Index = 0; Index < Timing.Sparks; ++Index)
		{
			const double Yaw = Heading + 18.0 + (Index + Spray.FRandRange(-0.20f, 0.20f)) * (360.0 / Timing.Sparks);
			const FVector Out = FRotator(0.0, Yaw, 0.0).Vector();
			const double Distance = Length * (0.17 + Spread * Spray.FRandRange(0.30f, 0.47f));
			const double Spark = Length * Spray.FRandRange(0.22f, 0.38f) * (1.0 - Progress * 0.53);
			Cards += Place(Light, Floor + Out * Distance, 5.8, Yaw,
				Spark, Spark * 0.32, 3, Progress / 0.72f, 0.93f - 0.66f * Progress);
		}
		return Cards;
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
	UMaterialInterface* FragmentMaterial = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Art/FX/M_WS2EnemyDefeatFragment.M_WS2EnemyDefeatFragment"));
	UStaticMesh* PlateMesh = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/Art/FX/SM_WS2Defeat_AlloyPlate.SM_WS2Defeat_AlloyPlate"));
	UStaticMesh* ShardMesh = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/Art/FX/SM_WS2Defeat_Shard.SM_WS2Defeat_Shard"));
	if (!ShardMesh)
	{
		ShardMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	}
	UStaticMesh& Plate = PlateMesh ? *PlateMesh : *WeaponRenderCube;
	UStaticMesh& Shard = ShardMesh ? *ShardMesh : *WeaponRenderCube;
	UMaterialInterface& FragmentPaint = FragmentMaterial ? *FragmentMaterial : *WeaponRenderColor;
	for (const FDefeatLook& Look : EnemyDefeatLooks)
	{
		EnemyDefeatFragments.Add(MakeDefeatLayer(*this, Look.bPlated ? Plate : Shard, FragmentPaint, Look.Fragment, false, 0));
		EnemyDefeatLight.Add(bCanDrawCards ? MakeDefeatLayer(*this, *WeaponRenderPlane, *Atlas, Look.Light, true, 0) : nullptr);
		EnemyDefeatDust.Add(bCanDrawCards ? MakeDefeatLayer(*this, *WeaponRenderPlane, *Atlas, Look.Dust, true, -1) : nullptr);
	}
	EnemyDefeatMarkOutline = MakeDefeatLayer(*this, *WeaponRenderCube, *WeaponRenderColor,
		DefeatMarkOutlineRed, false, 0);
	EnemyDefeatMarks.Add(MakeDefeatLayer(*this, *WeaponRenderCube, *WeaponRenderColor,
		DefeatMarkRed, false, 0));
	EnemyDefeatMarks.Add(MakeDefeatLayer(*this, *WeaponRenderCube, *WeaponRenderColor,
		DefeatMarkEliteRed, false, 0));
	EnemyDefeatGroundShade = bCanDrawCards ? MakeDefeatLayer(*this, *WeaponRenderPlane, *Atlas,
		DefeatGroundShadeRed, true, 2) : nullptr;
	EnemyDefeatGroundLight.Add(bCanDrawCards ? MakeDefeatLayer(*this, *WeaponRenderPlane, *Atlas,
		DefeatGroundRed, true, 3) : nullptr);
	EnemyDefeatGroundLight.Add(bCanDrawCards ? MakeDefeatLayer(*this, *WeaponRenderPlane, *Atlas,
		DefeatGroundEliteRed, true, 3) : nullptr);
}

void AWS2Crowd::PublishEnemyDefeat(const FEnemy& Enemy, const WS2::FEnemyDef& Def, const FVector2D& FinalBlow,
	EWS2WeaponStyle Style)
{
	if (!HasAuthority() || !Arena)
	{
		return;
	}
	EDefeatProfile Profile = DefeatProfile(Def, Enemy.bElite);
	if (Style == EWS2WeaponStyle::Toxin && (Profile == EDefeatProfile::Ordinary || Profile == EDefeatProfile::Arcane))
	{
		Profile = EDefeatProfile::Corroded;
	}
	FWS2WeaponFx Cue;
	Cue.Kind = EWS2WeaponFxKind::EnemyDefeat;
	Cue.Style = Style;
	Cue.Start = Arena->ArenaToWorld(Enemy.Pos);
	Cue.End = Cue.Start + FinalBlow.GetSafeNormal();
	Cue.StartedAt = GetWorld()->GetTimeSeconds();
	Cue.Aperture = static_cast<float>(Profile);
	Cue.Size = Enemy.Radius;
	Cue.StartHeight = Def.bFly ? 28.f : 0.f;
	const FDefeatLook& Look = EnemyDefeatLooks[static_cast<int32>(Profile)];
	const auto TraceCue = [&](const FWS2WeaponFx* Visible)
	{
		if (TraceEnemyDefeat() && EnemyDefeatTraceCount < 240)
		{
			++EnemyDefeatTraceCount;
			const FVector2D Mark = Visible ? Visible->Start : Cue.Start;
			WS2PackageTrace::Write(FString::Printf(
				TEXT("ENEMY DEFEAT CUE profile=%s enemy=%s origin=(%.2f,%.2f) started=%.5f active=%d impulse=(%.3f,%.3f) family=%s marker=(%.2f,%.2f) markerStarted=%.5f groupCount=%d"),
				Look.Name, *Def.Id, Cue.Start.X, Cue.Start.Y, Cue.StartedAt, ActiveEnemyDefeats.Num(),
				Cue.End.X - Cue.Start.X, Cue.End.Y - Cue.Start.Y,
				Style < EWS2WeaponStyle::Count ? WS2WeaponVisual::Profile(Style).Family : TEXT("untyped"),
				Mark.X, Mark.Y, Visible ? Visible->StartedAt : Cue.StartedAt, Visible ? Visible->DefeatCount : 0));
		}
	};

	if (!Look.bPressure && ActiveEnemyDefeats.Num() >= MaxOrdinaryDetailedDefeats)
	{
		// Once the rich-effect budget fills, overlapping defeats can share a wet mark.
		// Keep the anchor and animation start fixed as new bodies enter the same burst.
		FWS2WeaponFx* Nearest = nullptr;
		double BestDistanceSquared = FMath::Square(36.0);
		for (FWS2WeaponFx& Existing : ActiveEnemyDefeats)
		{
			if (Existing.Aperture != Cue.Aperture || Existing.Style != Cue.Style || Existing.StartHeight != Cue.StartHeight
				|| Cue.StartedAt - Existing.StartedAt > DefeatMergeWindow || Existing.DefeatCount == MAX_uint8)
			{
				continue;
			}
			const double DistanceSquared = FVector2D::DistSquared(Existing.Start, Cue.Start);
			if (DistanceSquared < BestDistanceSquared)
			{
				Nearest = &Existing;
				BestDistanceSquared = DistanceSquared;
			}
		}
		if (Nearest)
		{
			++Nearest->DefeatCount;
			TraceCue(Nearest);
			return;
		}
	}

	if (ActiveEnemyDefeats.Num() >= MaxDefeatCues)
	{
		int32 Replace = ActiveEnemyDefeats.IndexOfByPredicate([&Cue, &Look](const FWS2WeaponFx& Existing)
		{
			const FDefeatLook& ExistingLook = EnemyDefeatLooks[static_cast<int32>(Existing.Aperture)];
			return !ExistingLook.bPressure && (Look.bPressure || Cue.StartedAt - Existing.StartedAt >= DefeatMarkerHeadStart);
		});
		if (Replace == INDEX_NONE && Look.bPressure)
		{
			Replace = ActiveEnemyDefeats.IndexOfByPredicate([&Cue](const FWS2WeaponFx& Existing)
			{
				return Cue.StartedAt - Existing.StartedAt >= DefeatMarkerHeadStart;
			});
		}
		if (Replace == INDEX_NONE)
		{
			TraceCue(nullptr);
			return;
		}
		ActiveEnemyDefeats.RemoveAt(Replace, EAllowShrinking::No);
	}
	const int32 DetailLimit = Look.bPressure ? MaxDetailedDefeats : MaxOrdinaryDetailedDefeats;
	Cue.bDetailedDefeat = Algo::CountIf(ActiveEnemyDefeats, [](const FWS2WeaponFx& Existing)
	{
		return Existing.bDetailedDefeat;
	}) < static_cast<SIZE_T>(DetailLimit);
	ActiveEnemyDefeats.Add(Cue);
	TraceCue(&ActiveEnemyDefeats.Last());
}

void AWS2Crowd::RenderEnemyDefeats(TConstArrayView<FWS2WeaponFx> Effects)
{
	// Every defeat layer keeps its existing instances: this frame only collects
	// transforms and card data, and FlushEnemyDefeatLayers updates the prefix in
	// place and adds or removes the tail.
	FDefeatFrameMap& FrameData = EnemyDefeatFrameLayers;
	for (auto& Pair : FrameData)
	{
		Pair.Value.Reset();
	}
	if (Effects.IsEmpty() || EnemyDefeatFragments.IsEmpty())
	{
		FlushEnemyDefeatLayers();
		return;
	}

	const UWorld& World = *GetWorld();
	const AGameStateBase* State = World.GetGameState();
	const double Now = State ? State->GetServerWorldTimeSeconds() : World.GetTimeSeconds();
	const float MotionScale = WS2ImpactMotion::Scale();
	const bool bReduceFlash = WS2InterfaceStyle::ReduceFlashEnabled();
	FVector CameraLocation = FVector::ZeroVector;
	FRotator ViewRotation(-90.0, 0.0, 0.0);
	int32 ViewportWidth = 0;
	int32 ViewportHeight = 0;
	const APlayerController* Local = World.GetFirstPlayerController();
	if (Local && Local->IsLocalController())
	{
		Local->GetPlayerViewPoint(CameraLocation, ViewRotation);
		Local->GetViewportSize(ViewportWidth, ViewportHeight);
	}
	const FRotationMatrix View(ViewRotation);
	const double MarkScreenScale = ViewportWidth > 0 && ViewportHeight > 0
		? FMath::Clamp(720.0 / ViewportHeight, 1.0, 1.34) : 1.0;
	int32 Rendered = 0;
	for (const FWS2WeaponFx& Effect : Effects)
	{
		if (Effect.Kind != EWS2WeaponFxKind::EnemyDefeat)
		{
			continue;
		}
		const double Age = Now - Effect.StartedAt;
		const float Life = WS2WeaponVisual::Lifetime(Effect);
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
		const bool bElite = Profile == static_cast<int32>(EDefeatProfile::Elite);
		const bool bCorroded = Profile == static_cast<int32>(EDefeatProfile::Corroded);
		const WS2CombatFeel::FDefeatFlashBudget FlashBudget = WS2CombatFeel::DefeatFlashBudget(bReduceFlash, bElite);
		FDefeatCueTiming Timing = DefeatCueTiming(static_cast<float>(Age), bElite, MotionScale);
		if (bReduceFlash)
		{
			Timing.SplashOpacity *= FlashBudget.SplashAlphaScale;
			Timing.Sparks = FMath::Min(Timing.Sparks, FlashBudget.MaxTrailSparks);
		}
		const FVector MarkOrigin = Origin + FVector(0.0, 0.0, 56.0 + Effect.StartHeight)
			+ View.GetScaledAxis(EAxis::Z) * (17.0 + Radius * 0.43);
		const double ClusterStrength = FMath::Clamp((static_cast<double>(Effect.DefeatCount) - 1.0) * 0.25, 0.0, 1.0);
		const double MarkSize = FMath::Clamp(Radius * (bElite ? 2.34 : 2.12), 34.0, bElite ? 62.0 : 53.0)
			* MarkScreenScale * Timing.MarkScale * FMath::Lerp(1.0, 1.10, ClusterStrength);
		const int32 Palette = bElite ? 1 : 0;
		const int32 MarkBars = AddDefeatMark(FrameData, EnemyDefeatMarkOutline.Get(), EnemyDefeatMarks[Palette].Get(),
			View, MarkOrigin, MarkSize);
		const int32 SplashCards = AddGroundDefeatSplash(FrameData, EnemyDefeatGroundShade.Get(),
			EnemyDefeatGroundLight[Palette].Get(), Origin, Blow, Heading, Radius, bElite, Effect.bDetailedDefeat,
			FMath::Lerp(1.0, 1.24, ClusterStrength), MotionScale, Timing, Seed);
		bool bBurstCore = false;
		bool bBurstRim = false;
		int32 ShardsDrawn = 0;
		if (Effect.bDetailedDefeat)
		{
			const FBox FragmentBounds = Fragments->GetStaticMesh()->GetBoundingBox();
			const bool bWet = Effect.Style == EWS2WeaponStyle::Water;
			const bool bHeavyBlow = Effect.Style == EWS2WeaponStyle::Steel || Effect.Style == EWS2WeaponStyle::Slug
				|| Effect.Style == EWS2WeaponStyle::Rail || Effect.Style == EWS2WeaponStyle::Scatter;
			const double Carry = bHeavyBlow ? 0.89 : bWet ? 0.42 : 0.64;
			const float Push = 1.f - FMath::Pow(1.f - T, 2.7f);
			const float Shrink = 1.f - FMath::SmoothStep(0.61f, 1.f, T);

			const float CoreAge = T / 0.26f;
			const double Core = FMath::Max(62.0, Radius * (Look.bPressure ? 4.6 : 4.3));
			const FVector BurstCenter = Origin + FVector(0.0, 0.0, 36.0 + Effect.StartHeight * (1.f - T));
			bBurstCore = AddDefeatCard(FrameData, Light, BurstCenter, Heading,
				FVector2D(Core * (0.87 + Push * 0.74), Core * (0.79 + Push * 0.60)), 0, CoreAge,
				(1.f - FMath::SmoothStep(0.13f, 1.f, CoreAge)) * FlashBudget.BurstAlphaScale);

			const float RimAge = T / 0.40f;
			const double RimSize = Core * (0.98 + 2.15 * Push * MotionScale);
			bBurstRim = AddDefeatCard(FrameData, Light, BurstCenter - FVector(0.0, 0.0, 1.0), Heading,
				FVector2D(RimSize, RimSize), 2, RimAge,
				0.86f * (1.f - FMath::SmoothStep(0.09f, 1.f, RimAge)) * FlashBudget.BurstAlphaScale);

			// Every kill gets a red ground shockwave. Pressure profiles push it
			// farther and brighter, but ordinary and corroded kills must not look
			// flat next to them.
			const float WaveAge = T / 0.66f;
			const double Diameter = Radius * (2.4 + Look.Reach * (Look.bPressure ? 2.05 : 1.55) * Push);
			const float WaveOpacity = (Look.bPressure ? 0.58f : 0.36f)
				* (1.f - FMath::SmoothStep(0.0f, 1.f, WaveAge)) * FlashBudget.SplashAlphaScale;
			AddDefeatCard(FrameData, Light, Origin + FVector(0.0, 0.0, 5.0), Heading + 13.0,
				FVector2D(Diameter, Diameter), 2, WaveAge, WaveOpacity);

			const int32 Plumes = FMath::Min(Look.bPressure ? 4 : 3, FlashBudget.MaxPlumes);
			for (int32 Index = 0; Index < Plumes; ++Index)
			{
				const double Yaw = Heading + (Index + Random.FRandRange(-0.2f, 0.2f)) * (360.0 / Plumes);
				const FVector Air = FRotator(0.0, Yaw, 0.0).Vector();
				const double Puff = Radius * Random.FRandRange(1.65f, 2.55f) * (0.50 + Push);
				const FVector Position = Origin + (Air * (0.37 + Push * Look.Reach * 0.53) + Blow * (Push * Carry)) * Radius
					+ FVector(0.0, 0.0, 6.0 + Radius * (bWet ? 0.18 : 0.38) * Push);
				const float DustOpacity = (Look.bPressure ? 0.69f : 0.57f)
					* (bWet ? 0.53f : 1.f) * FMath::SmoothStep(0.0f, 0.17f, T) * Shrink * FlashBudget.DustAlphaScale;
				AddBlendedDust(FrameData, Dust, Position, Yaw + Push * 52.0, FVector2D(Puff, Puff * 0.80), T, DustOpacity);
			}

			// Clear radial pop: every kill throws a ring of bright fragments
			// outward before the heavier shards arc and settle.
			const int32 PopSparks = FMath::Min(bElite ? 10 : 8, FlashBudget.MaxPopSparks);
			for (int32 Index = 0; Index < PopSparks; ++Index)
			{
				const double Yaw = (Index + Random.FRandRange(-0.18f, 0.18f)) * (360.0 / PopSparks);
				const FVector Radial = FRotator(0.0, Yaw, 0.0).Vector();
				const float PopAge = FMath::Clamp(T / 0.34f, 0.f, 1.f);
				const double Distance = Radius * (0.55 + PopAge * 2.25);
				const double Spark = FMath::Max(18.0, Radius * 1.95) * (1.f - PopAge * 0.72f);
				const FVector PopPos = Origin + Radial * Distance + Blow * (PopAge * Radius * 0.42)
					+ FVector(0.0, 0.0, 22.0 + Radius * 0.65 + Radius * 0.5 * (1.f - PopAge));
				AddDefeatCard(FrameData, Light, PopPos, Yaw, FVector2D(Spark, Spark * 0.42), 3, PopAge,
					0.98f * (1.f - FMath::SmoothStep(0.25f, 1.f, PopAge)));
			}
			const float FragmentFade = 1.f - FMath::SmoothStep(bCorroded ? 0.15f : 0.76f, bCorroded ? 0.65f : 1.f, T);
			int32 TrailSparksDrawn = 0;
			for (int32 Index = 0; Index < Look.Shards; ++Index)
			{
				const double Yaw = Heading + (Index + Random.FRandRange(-0.32f, 0.32f)) * (360.0 / Look.Shards);
				const FVector Radial = FRotator(0.0, Yaw, 0.0).Vector();
				const double Reach = Radius * Look.Reach * Random.FRandRange(0.88f, 1.42f) * MotionScale;
				const double MaxLift = Radius * Look.Lift * Random.FRandRange(0.82f, 1.48f);
				const double LandAt = Look.bPlated ? 0.57 : 0.70;
				const double Flight = FMath::Min(1.0, T / LandAt);
				const double Bounce = FMath::Clamp((T - LandAt) / 0.19, 0.0, 1.0);
				const double Length = FMath::Max(12.0, Radius * Random.FRandRange(0.70f, Look.bPlated ? 1.34f : 1.19f))
					* FragmentFade * (bCorroded ? 0.45 : 1.0);
				const double Width = Random.FRandRange(0.47f, 0.73f);
				const double Settled = FMath::SmoothStep(0.45, 1.0, Bounce);
				const double Tumble = LandAt * Flight + Bounce * 0.13;
				const FRotator Spin(FMath::Lerp(21.0 + Tumble * 208.0, Look.bPlated ? 6.0 : 79.0, Settled),
					Yaw + Tumble * 74.0, FMath::Lerp(-27.0 + Tumble * 131.0, 4.0, Settled));
				const FVector Scale = (Look.bPlated ? FVector(1.26, Width, 0.65) : FVector(Width, Width * 0.86, 1.10))
					* (Length * 0.01);
				FTransform Fragment(Spin, FVector::ZeroVector, Scale);
				const double Airborne = (Effect.StartHeight + Radius * 0.85) * (1.0 - Flight) + MaxLift *
					(4.0 * Flight * (1.0 - Flight) + 0.36 * Bounce * (1.0 - Bounce));
				const double AboveGround = 1.0 - FragmentBounds.TransformBy(Fragment).Min.Z + Airborne;
				const double Slide = 1.0 - FMath::Pow(1.0 - Flight, 3.0);
				const FVector Dispersal = (Radial + Blow * Carry) * (Reach * (0.88 * Slide + 0.12 * Bounce));
				const FVector Position = Origin + Radial * (Radius * 0.21) + Dispersal + FVector(0.0, 0.0, AboveGround);
				if (Length > 0.85)
				{
					Fragment.SetTranslation(Position);
					FrameData.FindOrAdd(Fragments).Transforms.Add(Fragment);
					++ShardsDrawn;
				}
				if (T < 0.40f && (Index % 2 == 0 || T < 0.18f)
					&& (!bReduceFlash || TrailSparksDrawn < FlashBudget.MaxTrailSparks))
				{
					++TrailSparksDrawn;
					const double Spark = FMath::Max(16.0, Radius * 2.05) * (1.0 - T);
					AddDefeatCard(FrameData, Light, Position + Radial * Radius * 0.46, Yaw,
						FVector2D(Spark, Spark * 0.43), 3, T / 0.36f,
						0.97f * (1.f - FMath::SmoothStep(0.08f, 0.36f, T)));
				}
			}
		}

		const uint32 TraceKey = HashCombineFast(Seed, GetTypeHash(Effect.DefeatCount));
		if (TraceEnemyDefeat() && TraceEnemyDefeatVisuals.Num() < 240 && !TraceEnemyDefeatVisuals.Contains(TraceKey))
		{
			TraceEnemyDefeatVisuals.Add(TraceKey);
			WS2PackageTrace::Write(FString::Printf(
				TEXT("ENEMY DEFEAT DRAW role=%s profile=%s origin=(%.2f,%.2f) started=%.5f age=%.3f layers=%s shards=%d impulse=(%.3f,%.3f) family=%s mesh=%s palette=red killMarkBars=%d groundSplashCards=%d popCore=%d popRim=%d groupCount=%d detailed=%d"),
				HasAuthority() ? TEXT("host") : TEXT("client"), Look.Name, Origin.X, Origin.Y, Effect.StartedAt,
				Age, Light && Dust ? TEXT("cards+geometry") : TEXT("geometry"), ShardsDrawn, Travel.X, Travel.Y,
				Effect.Style < EWS2WeaponStyle::Count ? WS2WeaponVisual::Profile(Effect.Style).Family : TEXT("untyped"),
				*Fragments->GetStaticMesh()->GetName(), MarkBars, SplashCards, bBurstCore ? 1 : 0, bBurstRim ? 1 : 0,
				Effect.DefeatCount, Effect.bDetailedDefeat ? 1 : 0));
		}
		const uint8 ShotBit = static_cast<uint8>(1 << Profile);
		if (T >= ProgressCapture && T <= 0.56f && !(CapturedEnemyDefeatProfiles & ShotBit)
			&& !DefeatShotStem().IsEmpty() && !FScreenshotRequest::IsScreenshotRequested())
		{
			FVector2D Screen;
			if (Local && Local->IsLocalController() && Local->ProjectWorldLocationToScreen(Origin, Screen))
			{
				if (Screen.X > 26.0 && Screen.X < ViewportWidth - 26.0 && Screen.Y > 26.0 && Screen.Y < ViewportHeight - 26.0)
				{
					const FString Shot = FString::Printf(TEXT("%s_%s.png"), *DefeatShotStem(), Look.Name);
					CapturedEnemyDefeatProfiles |= ShotBit;
					FScreenshotRequest::RequestScreenshot(Shot, true, false);
					FVector2D MarkScreen = FVector2D::ZeroVector;
					Local->ProjectWorldLocationToScreen(MarkOrigin, MarkScreen);
					WS2PackageTrace::Write(FString::Printf(
						TEXT("ENEMY DEFEAT SHOT role=%s profile=%s age=%.3f screen=(%.1f,%.1f) screenshot=%s started=%.5f markScreen=(%.1f,%.1f) palette=red killMarkBars=%d groundSplashCards=%d alive=%d"),
						HasAuthority() ? TEXT("host") : TEXT("client"), Look.Name, Age, Screen.X, Screen.Y, *Shot,
						Effect.StartedAt, MarkScreen.X, MarkScreen.Y, MarkBars, SplashCards, GetAliveCount()));
				}
			}
		}
		if (++Rendered == MaxDefeatCues)
		{
			break;
		}
	}
	FlushEnemyDefeatLayers();
}

void AWS2Crowd::FlushEnemyDefeatLayers()
{
	for (auto& Pair : EnemyDefeatFrameLayers)
	{
		UInstancedStaticMeshComponent* Layer = Pair.Key;
		FWS2InstanceFrameBuffer& Buffer = Pair.Value;
		if (!Layer)
		{
			Buffer.Reset();
			continue;
		}
		const int32 Count = Buffer.Transforms.Num();
		const bool bCards = Buffer.CustomData.Num() == Count * DefeatDataFloats;
		WS2GroundBars::FlushMesh(Layer, Buffer.Transforms, true);
		if (bCards && Count > 0)
		{
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Layer->SetCustomDataValue(Index, 0, Buffer.CustomData[Index * DefeatDataFloats + 0], false);
				Layer->SetCustomDataValue(Index, 1, Buffer.CustomData[Index * DefeatDataFloats + 1], false);
				Layer->SetCustomDataValue(Index, 2, Buffer.CustomData[Index * DefeatDataFloats + 2], false);
			}
			Layer->MarkRenderStateDirty();
		}
		Buffer.Reset();
	}
}
