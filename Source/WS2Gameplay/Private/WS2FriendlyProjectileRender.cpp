#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2HitMarkerPlacement.h"
#include "WS2PackageTrace.h"
#include "WS2WeaponVisualProfile.h"

namespace
{
	using EStyle = EWS2WeaponStyle;
	using ESilhouette = EWS2ProjectileSilhouette;

	constexpr int32 MaxParts = 3;
	constexpr int32 StyleCount = static_cast<int32>(EStyle::Count);
	constexpr double ProjectileFaceZ = 103.0;
	constexpr double PartLayerSpacing = 6.0;
	constexpr int32 OutlineLayerOffset = 100000;
	// Unlit near-black rim: keeps bright bullets readable on pale arena floors.
	const FLinearColor ProjectileOutlineColor(0.002f, 0.004f, 0.008f, 1.f);

	struct FProjectilePart
	{
		FVector2D Offset;
		FVector2D Size;
		double YawOffset = 0.0;
		float Brightness = 1.f;
		bool bRounded = false;
		/** Overrides the look's authored mesh for this part (dart body plus a plain streak). */
		const TCHAR* OwnMesh = nullptr;
		/** Explicitly marks this part as a trail/wake so speed scaling applies only to trails. */
		bool bTrail = false;
	};

	struct FProjectileLook
	{
		const TCHAR* Shape;
		TArray<FProjectilePart, TInlineAllocator<MaxParts>> Parts;
		TOptional<FLinearColor> Tint;
		const TCHAR* AuthoredMesh = nullptr;
	};

	FProjectileLook MakeProjectileLook(EStyle Style, const WS2WeaponVisual::FStyle& Profile)
	{
		const double Length = Profile.BodySize.X;
		const double Width = FMath::Max(Profile.BodySize.Y, 6.0);
		const double Trail = Profile.TailLength;
		const auto Wake = [Length, Trail](double WakeWidth, float Brightness)
		{
			// A shallow ellipsoid has a tapered silhouette at any heading.
			return FProjectilePart{{-(Length + Trail) * 0.40, 0.0}, {Trail * 1.13, WakeWidth}, 0.0, Brightness, true, nullptr, true};
		};

		switch (Style)
		{
		case EStyle::Scatter:
			return {TEXT("pellet"), {{{0, 0}, {Length, Width}, 0, 1.18f, true}}};
		case EStyle::Slug:
			return {TEXT("slug"), {Wake(3.2, 0.39f), {{0, 0}, {Length * 0.80, Width}, 0, 1.43f, true}}};
		case EStyle::Water:
			return {TEXT("drop"), {Wake(Width * 0.64, 0.45f), {{2, 0}, {Length, Width}, 0, 1.08f, true},
				{{5, -Width * 0.18}, {Length * 0.39, Width * 0.25}, -11, 1.26f, true}}};
		case EStyle::Sonic:
			return {TEXT("wave"), {{{-9, 0}, {Trail, 5}, 0, 0.50f, false, nullptr, true},
				{{1, -Width * 0.27}, {Width * 0.72, 4}, 50, 1.36f, false},
				{{1, Width * 0.27}, {Width * 0.72, 4}, -50, 1.36f, false}}};
		case EStyle::Notes:
			return {TEXT("note"), {{{-5, -Width * 0.19}, {Length, Width * 0.52}, 0, 1.17f, true},
				{{-1, Width * 0.12}, {4, Width * 0.86}, 0, 1.22f, false},
				{{3.5, Width * 0.48}, {Trail, 4.5}, -8, 1.19f, false, nullptr, true}}};
		case EStyle::Directive:
			return {TEXT("tag"), {Wake(4.5, 0.55f), {{0, 0}, {Length, Width}, 0, 1.15f, false},
				{{3, 0}, {3.5, Width * 0.83}, 0, 0.43f, false}}};
		case EStyle::Steel:
			return {TEXT("shard"), {Wake(4.5, 0.49f), {{0, 0}, {Length * 0.9, Width}, 25, 1.20f, false}}};
		case EStyle::Storm:
			return {TEXT("arc"), {{{-Trail * 0.58, 3}, {Trail * 0.95, 4}, -14, 0.63f, false, nullptr, true},
				{{-4, -3}, {Length * 0.85, 4}, 26, 0.94f, false},
				{{3, 0}, {Length * 0.65, Width * 0.67}, -17, 1.48f, false}}};
		case EStyle::Rail:
			return {TEXT("rail"), {{{-Trail * 0.56, 0}, {Trail * 1.34, 9}, 0, 0.64f, true, nullptr, true},
				{{1, 0}, {Length * 1.25, Width * 0.77}, 0, 1.63f, true}}};
		case EStyle::Plasma:
			return {TEXT("pulse"), {Wake(6, 0.52f), {{0, 0}, {Length, Width}, 45, 1.00f, false},
				{{1, 0}, {Length * 0.63, Width * 0.63}, 45, 1.48f, false}}};
		case EStyle::Ember:
			return {TEXT("ember"), {Wake(7.5, 0.68f), {{1, 0}, {Length, Width}, 9, 1.30f, true},
				{{3.5, -Width * 0.12}, {Length * 0.40, Width * 0.33}, 9, 1.66f, true}}};
		case EStyle::Frost:
			return {TEXT("crystal"), {Wake(4, 0.55f), {{0, 0}, {Length, Width * 0.73}, 32, 1.30f, false}}};
		case EStyle::Toxin:
			return {TEXT("spore"), {Wake(4.5, 0.53f), {{1, 0}, {Length, Width}, 0, 1.26f, true}}};
		case EStyle::Gravity:
			return {TEXT("gravity"), {Wake(6.5, 0.48f), {{0, 0}, {Length * 1.2, Width * 1.2}, 0, 1.24f, true},
				{{0, 0}, {Length * 0.53, Width * 0.53}, 0, 0.55f, true}}};
		default:
			return {TEXT("round"), {{{-11.0, 0}, {14.0, 3.2}, 0, 0.54f, true, nullptr, true}, {{1.5, 0}, {Length * 0.70, Width * 1.12}, 0, 1.32f, true}}};
		}
	}

	int32 ProjectileLookIndex(EStyle Style, ESilhouette Silhouette, FName FusionId)
	{
		if (!FusionId.IsNone())
		{
			// The recipe data names its visual look; the renderer only maps the
			// look name to a drawn silhouette. No recipe ids live in this file.
			const FString Look = WS2WeaponVisual::FusionLook(FusionId.ToString());
			struct FNamedFusionLook { const TCHAR* Name; int32 Index; };
			static const FNamedFusionLook NamedLooks[] = {
				{ TEXT("ember_dart"), StyleCount + 5 },
				{ TEXT("frost_dart"), StyleCount + 6 },
				{ TEXT("thermoschock_dart"), StyleCount + 7 },
				{ TEXT("frost_pellet"), StyleCount + 8 },
			};
			for (const FNamedFusionLook& Entry : NamedLooks)
			{
				if (Look == Entry.Name)
				{
					return Entry.Index;
				}
			}
		}
		if (Silhouette == ESilhouette::Dart)
		{
			return StyleCount + 2;
		}
		if (Silhouette == ESilhouette::Crate)
		{
			return StyleCount + 3;
		}
		if (Silhouette == ESilhouette::Dove)
		{
			return StyleCount + 4;
		}
		if (Style == EStyle::Brass)
		{
			if (Silhouette == ESilhouette::Smg)
			{
				return StyleCount;
			}
			if (Silhouette == ESilhouette::Chaingun)
			{
				return StyleCount + 1;
			}
		}
		return static_cast<int32>(Style);
	}

	const FProjectileLook& ProjectileLook(int32 Index)
	{
		static const TArray<FProjectileLook, TInlineAllocator<StyleCount + 9>> Looks = []
		{
			TArray<FProjectileLook, TInlineAllocator<StyleCount + 9>> Result;
			for (int32 Index = 0; Index < StyleCount; ++Index)
			{
				const EStyle IndexStyle = static_cast<EStyle>(Index);
				Result.Add(MakeProjectileLook(IndexStyle, WS2WeaponVisual::Profile(IndexStyle)));
			}
			Result.Add({TEXT("pulse"), {{{-19, 0}, {15, 4.5}, 0, 0.63f, true, nullptr, true},
				{{2, 0}, {14, 7}, 0, 1.42f, true}}, FLinearColor(0.52f, 0.69f, 1.f)});
			Result.Add({TEXT("ember"), {{{-21, 0}, {34, 6}, 0, 0.67f, true, nullptr, true},
				{{2, 0}, {17, 10}, 0, 1.43f, true}}, FLinearColor(1.f, 0.46f, 0.15f)});
			// A narrow, bright flight line makes the dart readable against light and dark
			// floors without making the projectile itself into a large flare.
			Result.Add({TEXT("fletched_dart"), {{{-18.0, 0.0}, {26.0, 4.2}, 0, 0.90f, true, nullptr, true},
				{{0, 0}, {29.0, 9.0}, 0, 1.0f, false, TEXT("dart")}},
				FLinearColor(1.f, 0.90f, 0.66f)});
			Result.Add({TEXT("beverage_crate"), {{{0, 0}, {34.0, 25.0}}}, {}, TEXT("getraenkekisten")});
			// Three doves share the whole arena, so each one reads as a slim bird, not a cloud.
			Result.Add({TEXT("dove"), {{{-7.0, -5.6}, {13.0, 4.0}, -24, 0.62f, true},
				{{-7.0, 5.6}, {13.0, 4.0}, 24, 0.62f, true},
				{{1.5, 0.0}, {15.0, 6.6}, 0, 1.10f, true}}, FLinearColor(0.84f, 0.87f, 0.92f)});
			// Fused projectiles keep the dart/crystal silhouette but own a recipe-specific
			// wake and tint, so fire, ice and thermal-shock shots never read as plain pink darts.
			Result.Add({TEXT("ember_dart"), {{{-22.0, 0.0}, {34.0, 6.5}, 0, 0.60f, true, nullptr, true},
				{{-4.0, 0.0}, {20.0, 12.0}, 0, 0.82f, true},
				{{0, 0}, {29.0, 9.0}, 0, 1.0f, false, TEXT("dart")}}, FLinearColor(1.f, 0.46f, 0.14f)});
			Result.Add({TEXT("frost_dart"), {{{-22.0, 0.0}, {32.0, 5.5}, 0, 0.58f, true, nullptr, true},
				{{-7.0, 0.0}, {18.0, 9.0}, 22, 0.84f, false},
				{{0, 0}, {29.0, 9.0}, 0, 1.0f, false, TEXT("dart")}}, FLinearColor(0.56f, 0.86f, 1.f)});
			Result.Add({TEXT("thermoschock_dart"), {{{-22.0, 0.0}, {32.0, 6.5}, 0, 0.62f, true, nullptr, true},
				{{-4.0, 0.0}, {19.0, 11.0}, -10, 0.88f, true},
				{{0, 0}, {29.0, 9.0}, 0, 1.0f, false, TEXT("dart")}}, FLinearColor(1.f, 0.80f, 0.64f)});
			Result.Add({TEXT("frost_pellet"), {{{-18.0, 0.0}, {22.0, 4.5}, 0, 0.50f, true, nullptr, true},
				{{0, 0}, {10.0, 8.0}, 32, 1.25f, false},
				{{1.0, 0.0}, {7.0, 4.5}, -24, 1.25f, false}}, FLinearColor(0.56f, 0.84f, 1.f)});
			return Result;
		}();
		return Looks[Index];
	}

	struct FProjectileShotView
	{
		FBox2D Bounds{ForceInit};
		TArray<FVector2D, TInlineAllocator<2>> Centers;

		void AddPart(const APlayerController& Controller, const FVector& Center, const FVector2D& Size, double Heading)
		{
			const FVector2D Along = FVector2D(0.5 * Size.X, 0.0).GetRotated(Heading);
			const FVector2D Across = FVector2D(0.0, 0.5 * Size.Y).GetRotated(Heading);
			FVector2D Pixel;
			if (!Controller.ProjectWorldLocationToScreen(Center, Pixel))
			{
				return;
			}
			for (const FVector2D& Offset : {Along + Across, Along - Across, -Along + Across, -Along - Across})
			{
				FVector2D Corner;
				if (!Controller.ProjectWorldLocationToScreen(Center + FVector(Offset, 0.0), Corner))
				{
					return;
				}
				Bounds += Corner;
			}
			Centers.Add(Pixel);
		}
	};
}

void AWS2Crowd::ClearWeaponProjectileRender()
{
	for (const auto& Pair : WeaponProjectileLayers)
	{
		if (UInstancedStaticMeshComponent* Layer = Pair.Value.Get(); Layer && Layer->GetInstanceCount() > 0)
		{
			Layer->ClearInstances();
		}
	}
}

void AWS2Crowd::ClearCombatFxForProof()
{
	Projectiles.Reset();
	ActiveWeaponFx.Reset();
	ActiveEnemyDefeats.Reset();
	ClearWeaponProjectileRender();
	for (auto& Pair : ProjectileInstanceLayers)
	{
		Pair.Value.Reset();
	}
	NetProjectiles.Rows.Reset();
}

FVector AWS2Crowd::ProjectileViewPosition(const FProjectile& Projectile) const
{
	const FVector2D World = Arena->ArenaToWorld(Projectile.Pos);
	if (Projectile.LaunchHeight >= 0.f)
	{
		const float Height = Projectile.LaunchHeight + Projectile.RiseSpeed * Projectile.FlightSeconds
			- 0.5f * Projectile.Gravity * FMath::Square(Projectile.FlightSeconds);
		return FVector(World, FMath::Max(2.f, Height));
	}
	return FVector(World, WS2WeaponVisual::ProjectileFlightHeight) + Projectile.LaunchOffset * Projectile.LaunchWeight();
}

void AWS2Crowd::OnRep_NetProjectiles()
{
	using namespace WS2SnapshotMotion;
	const double ArrivalAt = GetWorld()->GetTimeSeconds();
	ProjectileBlendDuration = BlendDuration(PreviousProjectileSampleAt, NetProjectiles.SampleAt,
		PreviousProjectileArrivalAt, ArrivalAt);
	PreviousProjectileSampleAt = NetProjectiles.SampleAt;
	PreviousProjectileArrivalAt = ArrivalAt;
	ProjectileBlendAge = 0.0;
	ProjectileBlendOrigins.Reset(NetProjectiles.Rows.Num());
	for (const FWS2NetProjectile& Row : NetProjectiles.Rows)
	{
		// Rows are compacted by the authority. Match the shot, then carry forward what was actually drawn.
		const FPose* Previous = DisplayedProjectilePoses.Find(Row.VisualId);
		ProjectileBlendOrigins.Add(Previous ? *Previous : FPose{Row.ViewPos,
			FRotator::DecompressAxisFromByte(Row.Heading), FMath::UnwindDegrees(FRotator::DecompressAxisFromByte(Row.Pitch))});
	}
	if (NetProjectiles.Rows.IsEmpty())
	{
		DisplayedProjectilePoses.Reset();
		ClearWeaponProjectileRender();
	}
}

void AWS2Crowd::RenderClientProjectiles(float DeltaSeconds)
{
	using namespace WS2SnapshotMotion;
	if (NetProjectiles.Rows.IsEmpty() || NetProjectiles.Rows.Num() != ProjectileBlendOrigins.Num())
	{
		return;
	}

	DisplayedProjectilePoses.Reset();
	ProjectileBlendAge = FMath::Min(ProjectileBlendAge + DeltaSeconds, ProjectileBlendDuration);
	const double Alpha = Progress(ProjectileBlendAge, ProjectileBlendDuration);
	const FVector Camera = GetCueProjectionOrigin();
	static const bool bTraceMotion = FParse::Param(FCommandLine::Get(), TEXT("ws2projectilemotiontrace"));
	for (int32 Index = 0; Index < NetProjectiles.Rows.Num(); ++Index)
	{
		const FWS2NetProjectile& Row = NetProjectiles.Rows[Index];
		const FPose& Origin = ProjectileBlendOrigins[Index];
		const FPose Target{Row.ViewPos, FRotator::DecompressAxisFromByte(Row.Heading),
			FMath::UnwindDegrees(FRotator::DecompressAxisFromByte(Row.Pitch))};
		const FPose Pose = Interpolate(Origin, Target, Alpha);
		DisplayedProjectilePoses.Add(Row.VisualId, Pose);
		// Pass a lightweight proof so the speed-dependent trail reads on LAN clients too.
		FProjectile ClientProof;
		ClientProof.Vel = FVector2D(Row.Vel.X, Row.Vel.Y);
		RenderWeaponProjectile(Pose.Position, Row.Radius, Row.Style, Row.Silhouette, Pose.Heading,
			Camera, &ClientProof, &ProjectileInstanceLayers, Pose.Pitch, Row.WeaponId, Row.FusionId);
		if (bTraceMotion && Row.Silhouette == EWS2ProjectileSilhouette::Dart)
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("PROJECTILE MOTION frame=%llu time=%.6f id=%u style=dart shown=(%.3f,%.3f,%.3f) target=(%.3f,%.3f,%.3f) from=(%.3f,%.3f,%.3f) alpha=%.3f"),
				GFrameCounter, GetWorld()->GetTimeSeconds(), Row.VisualId,
				Pose.Position.X, Pose.Position.Y, Pose.Position.Z,
				Target.Position.X, Target.Position.Y, Target.Position.Z,
				Origin.Position.X, Origin.Position.Y, Origin.Position.Z, Alpha));
		}
	}

	FlushWeaponProjectileLayers();
}

void AWS2Crowd::FlushWeaponProjectileLayers()
{
	for (auto& Pair : ProjectileInstanceLayers)
	{
		UInstancedStaticMeshComponent* Layer = WeaponProjectileLayers.FindChecked(Pair.Key).Get();
		FlushInstanceLayer(*Layer, Pair.Value);
	}
}

void AWS2Crowd::RenderWeaponProjectile(const FVector& World, float Radius, EWS2WeaponStyle Style,
	EWS2ProjectileSilhouette Silhouette, float Heading, const FVector& Camera, const FProjectile* FlightProof,
	TMap<int32, TArray<FTransform>>* FrameLayers, float FlightPitch, FName WeaponId, FName FusionId)
{
	if (World.ContainsNaN() || !FMath::IsFinite(Radius) || Radius <= 0.f || !FMath::IsFinite(Heading))
	{
		return;
	}

	if (Style >= EStyle::Count)
	{
		Style = EStyle::Brass;
	}
	static const bool bLegacyLook = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyprojectilelooks"));
	const int32 LookIndex = ProjectileLookIndex(Style, bLegacyLook ? ESilhouette::Family : Silhouette,
		bLegacyLook ? NAME_None : FusionId);
	const WS2WeaponVisual::FStyle& Profile = WS2WeaponVisual::Profile(Style);
	const FProjectileLook& Look = ProjectileLook(LookIndex);
	const FString WeaponKey = WeaponId.IsNone() ? FString() : WeaponId.ToString();
	const bool bFusion = !FusionId.IsNone();
	const int32 Palette = (WeaponKey.IsEmpty() || bFusion) ? 0 : WS2WeaponVisual::PaletteIndex(WeaponKey);
	const FLinearColor WeaponTint = bFusion
		? WS2WeaponVisual::FusionTint(FusionId.ToString(), Style)
		: Palette > 0 ? WS2WeaponVisual::WeaponFxColor(WeaponKey, Style) : Look.Tint.Get(Profile.Tint);
	// Same-style weapons stay distinguishable by a small per-weapon silhouette variant.
	const int32 Variant = Palette > 0 ? Palette % 4 : 0;
	const double VariantLength = Variant == 1 ? 1.20 : Variant == 2 ? 0.86 : 1.0;
	const double VariantWidth = Variant == 3 ? 1.24 : Variant == 1 ? 0.84 : 1.0;
	const double VariantYaw = Variant == 2 ? 18.0 : Variant == 3 ? -14.0 : 0.0;
	const double SizeScale = FMath::Clamp(static_cast<double>(Radius) / 9.0, 0.86, 1.30);
	const double WrappedHeading = FMath::UnwindDegrees(static_cast<double>(Heading));
	const FVector2D Forward = FVector2D(1.0, 0.0).GetRotated(WrappedHeading);
	const FVector2D Side(-Forward.Y, Forward.X);

	static const FString ShotStem = []
	{
		FString Value;
		FParse::Value(FCommandLine::Get(), TEXT("ws2projectileshot="), Value);
		return Value;
	}();
	const APlayerController* ProofView = nullptr;
	double Travel = 0.0;
	if (!ShotStem.IsEmpty() && FlightProof && !CapturedPlayerProjectileLooks.Contains(LookIndex)
		&& !FScreenshotRequest::IsScreenshotRequested()
		&& GetNetMode() == NM_Standalone)
	{
		if (Silhouette == ESilhouette::Crate && FlightProof->FlightSeconds > 0.18f && FlightProof->Life > 0.12f)
		{
			Travel = FlightProof->Vel.Size() * FlightProof->FlightSeconds;
			ProofView = GetWorld()->GetFirstPlayerController();
		}
		else if (Style == EStyle::Brass && FlightProof->LaunchProgressPerSecond > 0.f
			&& FlightProof->LaunchProgress < 1.f && FlightProof->LaunchWeight() <= 0.5)
		{
			// During the muzzle blend, progress is proportional to distance on the simulated path.
			Travel = FlightProof->Vel.Size() * FlightProof->LaunchProgress / FlightProof->LaunchProgressPerSecond;
			if (Travel >= 60.0)
			{
				ProofView = GetWorld()->GetFirstPlayerController();
			}
		}
	}
	TOptional<FProjectileShotView> ShotView;
	if (ProofView)
	{
		ShotView.Emplace();
	}
	int32 Submitted = 0;
	// Motion-aware trail scale for the wake (low-brightness) parts. Authored
	// trail length is preserved for the head; only the wake stretches with speed.
	const double TrailSpeedFactor = FlightProof
		? FMath::Clamp(static_cast<double>(FlightProof->Vel.Size()) / 900.0, 0.80, 1.15) : 1.0;
	for (int32 Index = 0; Index < Look.Parts.Num(); ++Index)
	{
		const FProjectilePart& Part = Look.Parts[Index];
		// Head parts stay legible while the low-intensity wake takes less screen space.
		const TCHAR* PartMesh = Part.OwnMesh ? Part.OwnMesh : Look.AuthoredMesh;
		const bool bAuthoredPart = PartMesh != nullptr;
		const bool bWake = Part.bTrail;
		// Readability scale stays brightness-based so bright trails (e.g. Sylvia dart
		// flight line) keep their larger size; only speed scaling follows bTrail.
		const double ReadabilityScale = bAuthoredPart ? 1.0 : (Part.Brightness < 0.80f) ? 0.58 : 0.92;
		const int32 Key = (LookIndex * 64 + FMath::Clamp(Palette, 0, 63)) * MaxParts + Index;
		const auto EnsureLayer = [&](int32 LayerKey, bool bOutline) -> UInstancedStaticMeshComponent*
		{
			if (UInstancedStaticMeshComponent* Existing = WeaponProjectileLayers.FindRef(LayerKey).Get())
			{
				return Existing;
			}
			if (bOutline && !WeaponRenderColor.Get())
			{
				return nullptr;
			}
#if !UE_BUILD_SHIPPING
			const WS2FrameProbe::FScope Timing(WS2FrameProbe::EScope::ProjectileLayerSetup);
#endif
			UStaticMesh* Shape = bAuthoredPart
				? LoadObject<UStaticMesh>(nullptr, *WS2WeaponVisual::StarterMeshPath(PartMesh))
				: Part.bRounded ? WeaponRenderSphere.Get() : WeaponRenderCube.Get();
			if (!Shape)
			{
				return nullptr;
			}

			UInstancedStaticMeshComponent* NewLayer = NewObject<UInstancedStaticMeshComponent>(this);
			NewLayer->SetMobility(EComponentMobility::Movable);
			NewLayer->SetupAttachment(Root);
			NewLayer->SetStaticMesh(Shape);
			NewLayer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			NewLayer->SetGenerateOverlapEvents(false);
			NewLayer->SetCanEverAffectNavigation(false);
			NewLayer->SetCastShadow(false);
			if (bOutline)
			{
				if (UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(WeaponRenderColor.Get(), NewLayer))
				{
					Mid->SetVectorParameterValue(TEXT("Color"), ProjectileOutlineColor);
					// Authored meshes keep their own materials on the main layer; the
					// outline layer overrides every slot so no bright rim leaks through.
					const int32 MaterialSlots = Shape->GetStaticMaterials().Num();
					for (int32 Slot = 0; Slot < FMath::Max(1, MaterialSlots); ++Slot)
					{
						NewLayer->SetMaterial(Slot, Mid);
					}
				}
			}
			else if (UMaterialInterface* Base = bAuthoredPart ? nullptr : WeaponRenderColor.Get())
			{
				if (UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, NewLayer))
				{
					// No white heat mix: keep the per-weapon hue intact and only scale
					// brightness inside a range that cannot clip to white.
					const float Brightness = bWake ? 0.78f : FMath::Clamp(Part.Brightness, 0.90f, 1.10f);
					FLinearColor Tint = WeaponTint * Brightness;
					Tint.A = 1.f;
					Mid->SetVectorParameterValue(TEXT("Color"), Tint);
					NewLayer->SetMaterial(0, Mid);
				}
			}
			AddInstanceComponent(NewLayer);
			NewLayer->RegisterComponent();
			WeaponProjectileLayers.Add(LayerKey, NewLayer);
			return NewLayer;
		};
		UInstancedStaticMeshComponent* Layer = EnsureLayer(Key, false);
		if (!Layer)
		{
			continue;
		}

			const FVector2D Offset = (Forward * Part.Offset.X + Side * Part.Offset.Y) * (SizeScale * ReadabilityScale);
		const FVector Reference = World + FVector(Offset, 0.0);
		// Rounded parts stay very thin so the dark rim can sit just behind them
		// without the larger outline ellipsoid poking through their curved edge.
		const double Depth = bAuthoredPart ? 0.0 : Part.bRounded ? 0.4 : 2.5;
		const WS2HitMarkerPlacement::FBarPlacement Placement =
			WS2HitMarkerPlacement::Place(Reference, Camera, ProjectileFaceZ + PartLayerSpacing * Index, Depth);
		const FVector2D WidthTaper(1.0, bWake ? 0.68 : 0.85);
		// Authored meshes use their real mesh bounds, not Part.Size. Make the actual
		// dart slightly larger in both local and replicated projectile rendering.
		const double AuthoredScale = Silhouette == ESilhouette::Dart ? 1.4 : 1.0;
		const double WakeScale = bWake ? TrailSpeedFactor : 1.0;
		// Scale only the length (X) of the wake, keep width readable.
		const FVector2D PlanarSize = FVector2D(Part.Size.X * WidthTaper.X * WakeScale * (bAuthoredPart ? 1.0 : VariantLength),
			Part.Size.Y * WidthTaper.Y * (bAuthoredPart ? 1.0 : VariantWidth)) *
			((bAuthoredPart ? AuthoredScale : SizeScale * ReadabilityScale) * Placement.Scale);
		const double PartHeading = WrappedHeading + Part.YawOffset + (bAuthoredPart ? 0.0 : VariantYaw);
		const FVector Scale = bAuthoredPart ? FVector(Placement.Scale * AuthoredScale) : FVector(PlanarSize, Depth) * 0.01;
		const double Pitch = bAuthoredPart ? FMath::Clamp(FlightPitch, -35.f, 35.f) : 0.0;
		// The crate tips forward as it descends. Its mesh pivot is the carry handle.
		const bool bCrate = Silhouette == ESilhouette::Crate;
		const FRotator Rotation(Pitch, PartHeading, bCrate ? 18.0 + FlightPitch * 0.28 : 0.0);
		const FVector Pivot = bCrate ? Rotation.RotateVector(FVector(0, 0, 15) * Placement.Scale) : FVector::ZeroVector;
		const FTransform Transform(Rotation, Placement.Center + Pivot, Scale);
		if (FrameLayers)
		{
			FrameLayers->FindOrAdd(Key).Add(Transform);
		}
		else
		{
			Layer->AddInstance(Transform, false);
		}
		// Dark silhouette rim drawn just behind the coloured part. It is slightly
		// larger in screen space so every bullet keeps a clear outline on both the
		// pale park floor and busy effects.
		if (UInstancedStaticMeshComponent* OutlineLayer = EnsureLayer(Key + OutlineLayerOffset, true))
		{
			const double OutlinePad = bWake ? 1.2 : 2.8;
			// Rounded parts curve down toward their rim; keep the larger outline
			// ellipsoid behind that curve, but still in front of the previous part.
			const double OutlineTopZ = ProjectileFaceZ + PartLayerSpacing * Index
				- (bAuthoredPart ? 1.4 : (Part.bRounded ? 0.5 : 0.9));
			const WS2HitMarkerPlacement::FBarPlacement OutlinePlacement =
				WS2HitMarkerPlacement::Place(Reference, Camera, OutlineTopZ, Depth);
			const double OutlineFactor = Silhouette == ESilhouette::Dart ? 1.14
				: Silhouette == ESilhouette::Crate ? 1.10 : 1.12;
			FVector2D OutlinePlanarSize;
			FVector OutlineScale;
			if (bAuthoredPart)
			{
				OutlinePlanarSize = PlanarSize * OutlineFactor;
				OutlineScale = FVector(OutlinePlacement.Scale * AuthoredScale * OutlineFactor);
			}
			else
			{
				const FVector2D UnscaledSize(Part.Size.X * WidthTaper.X * WakeScale * VariantLength,
					Part.Size.Y * WidthTaper.Y * VariantWidth);
				OutlinePlanarSize = UnscaledSize * (SizeScale * ReadabilityScale * OutlinePlacement.Scale)
					+ FVector2D(2.0 * OutlinePad * OutlinePlacement.Scale);
				OutlineScale = FVector(OutlinePlanarSize, Depth) * 0.01;
			}
			const FRotator OutlineRotation(Pitch, PartHeading, bCrate ? 18.0 + FlightPitch * 0.28 : 0.0);
			const FVector OutlinePivot = bCrate
				? OutlineRotation.RotateVector(FVector(0, 0, 15) * OutlinePlacement.Scale) : FVector::ZeroVector;
			const FTransform OutlineTransform(OutlineRotation, OutlinePlacement.Center + OutlinePivot, OutlineScale);
			if (FrameLayers)
			{
				FrameLayers->FindOrAdd(Key + OutlineLayerOffset).Add(OutlineTransform);
			}
			else
			{
				OutlineLayer->AddInstance(OutlineTransform, false);
			}
		}
		if (ProofView)
		{
			ShotView->AddPart(*ProofView, Placement.Center, PlanarSize, PartHeading);
		}
		++Submitted;
	}

	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponvisualtrace"));
	if (bTrace && Submitted > 0 && !TracedPlayerProjectileLooks.Contains(LookIndex))
	{
		TracedPlayerProjectileLooks.Add(LookIndex);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("WEAPON PROJECTILE VIEW role=%s family=%s shape=%s count=%d heading=%.1f x=%.1f y=%.1f"),
			HasAuthority() ? TEXT("authority") : TEXT("client"), Profile.Family, Look.Shape,
			Submitted, WrappedHeading, World.X, World.Y));
	}
	static const bool bVfxTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2projectilevfxtrace"));
	if (bVfxTrace && Submitted > 0 && !TracedPlayerProjectileLooks.Contains(LookIndex + 1000))
	{
		TracedPlayerProjectileLooks.Add(LookIndex + 1000);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("PROJECTILE VFX TRAIL family=%s shape=%s trailscale=%.2f submitted=%d"),
			Profile.Family, Look.Shape, TrailSpeedFactor, Submitted));
	}

	if (ProofView && ShotView->Centers.Num() == Look.Parts.Num() && Look.Parts.Num() > 0)
	{
		FVector2D Screen;
		int32 Width = 0;
		int32 Height = 0;
		ProofView->GetViewportSize(Width, Height);
		const FBox2D Bounds = ShotView->Bounds.ExpandBy(7.0);
		if (Bounds.Min.X >= 45.0 && Bounds.Min.Y >= 45.0 &&
			Bounds.Max.X <= Width - 45.0 && Bounds.Max.Y <= Height - 45.0 &&
			ProofView->ProjectWorldLocationToScreen(World, Screen))
		{
			FVector2D Tail = ShotView->Centers[0];
			FVector2D Head = ShotView->Centers.Last();
			if (Silhouette == ESilhouette::Dart)
			{
				ProofView->ProjectWorldLocationToScreen(World - FVector(Forward * 15.5, 0.0), Tail);
				ProofView->ProjectWorldLocationToScreen(World + FVector(Forward * 13.5, 0.0), Head);
			}
			WS2PackageTrace::Write(FString::Printf(
				TEXT("WEAPON PROJECTILE SHOT role=authority family=%s shape=%s count=%d travel=%.2f weight=%.3f ")
				TEXT("heading=%.2f origin=(%.2f,%.2f,%.2f) screen=(%.2f,%.2f) rect=%d,%d,%d,%d parts=%.2f,%.2f;%.2f,%.2f"),
				Profile.Family, Look.Shape, Submitted, Travel, FlightProof->LaunchWeight(), WrappedHeading,
				World.X, World.Y, World.Z, Screen.X, Screen.Y,
				FMath::FloorToInt32(Bounds.Min.X), FMath::FloorToInt32(Bounds.Min.Y),
				FMath::CeilToInt32(Bounds.Max.X), FMath::CeilToInt32(Bounds.Max.Y), Tail.X, Tail.Y, Head.X, Head.Y));
			CapturedPlayerProjectileLooks.Add(LookIndex);
#if !UE_BUILD_SHIPPING
			WS2FrameProbe::RecordScreenshotRequest();
#endif
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%s.png"), *ShotStem, Look.Shape), false, false);
		}
	}
}
