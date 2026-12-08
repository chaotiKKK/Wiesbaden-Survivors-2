/**
 * "Einreissen der Brandmauer" arena dressing.
 *
 * Presentation only. Nothing here touches collision, spawn points, waves, AI,
 * weapons or the run state: every prop is a non-colliding visual spawned on top
 * of the shipping arena layout, so the existing shooter plays exactly as before.
 *
 * Props come from the Meshy batch in Mods/Brandmauer/Assets/Meshy and are
 * imported to /Game/Art/Brandmauer/<slug>. When an asset is missing the same
 * silhouette is built from engine primitives, so the mod never renders a hole.
 */
#include "WS2Arena.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2GameState.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2BrandmauerArena, Log, All);

namespace
{
	const FLinearColor Gold(1.0f, 0.74f, 0.34f);
	const FLinearColor DeepTeal(0.055f, 0.20f, 0.21f);
	const FLinearColor BannerFabric(0.30f, 0.10f, 0.11f);
	const FLinearColor Parchment(0.93f, 0.87f, 0.70f);
	const FLinearColor Walnut(0.115f, 0.072f, 0.046f);
	const FLinearColor Brass(0.62f, 0.44f, 0.18f);

	/**
	 * Mod-owned Meshy mesh. Interchange keeps the glTF scene one folder deep, so
	 * the real object can be /Game/Art/Brandmauer/<slug>/StaticMeshes/<slug>
	 * while older imports sit flat. Both are tried, nested first.
	 */
	UStaticMesh* ModMesh(const TCHAR* Slug)
	{
		const FString Nested = FString::Printf(TEXT("/Game/Art/Brandmauer/%s/StaticMeshes/%s.%s"),
			Slug, Slug, Slug);
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Nested))
		{
			return Mesh;
		}
		const FString Flat = FString::Printf(TEXT("/Game/Art/Brandmauer/%s.%s"), Slug, Slug);
		return LoadObject<UStaticMesh>(nullptr, *Flat);
	}
}

UStaticMeshComponent* AWS2Arena::AddBrandmauerProp(const FString& Slug, const TCHAR* Fallback,
	const FVector2D& Center, float Scale, float Yaw, float Z, const FLinearColor& Tint)
{
	UStaticMesh* Mesh = ModMesh(*Slug);
	if (Mesh)
	{
		BrandmauerLoadedMeshes.AddUnique(Slug);
	}
	else
	{
		Mesh = LoadObject<UStaticMesh>(nullptr, Fallback);
		BrandmauerFallbackProps.AddUnique(Slug);
	}
	if (!Mesh)
	{
		return nullptr;
	}

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Root);
	AddInstanceComponent(Comp);
	Comp->RegisterComponent();
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetStaticMesh(Mesh);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(false);
	Comp->SetRelativeLocation(FVector(Center.X - Def.W * 0.5f, Center.Y - Def.H * 0.5f, Z));
	Comp->SetRelativeScale3D(FVector(Scale));
	Comp->SetRelativeRotation(FRotator(0.f, Yaw, 0.f));

	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color")))
	{
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, Comp);
		Mid->SetVectorParameterValue(TEXT("Color"), Tint);
		const int32 NumSlots = Mesh->GetStaticMaterials().Num();
		for (int32 Slot = 0; Slot < NumSlots; ++Slot)
		{
			Comp->SetMaterial(Slot, Mid);
		}
	}
	BrandmauerProps.Add(Comp);
	return Comp;
}

void AWS2Arena::BuildBrandmauerDressing()
{
	if (GetNetMode() == NM_DedicatedServer || BrandmauerProps.Num() > 0)
	{
		return;
	}

	const FVector2D Extent = GetExtent();
	const FVector2D Center = GetCenter();
	const double Inset = 300.0;
	BrandmauerBreach = 0.0;

	// Keep the podium and fixed scenery outside the main fighting space.
	AddBrandmauerProp(TEXT("env_podium"), TEXT("/Engine/BasicShapes/Cube.Cube"),
		FVector2D(Center.X, 285.0), 0.22f, 0.f, 0.f, Walnut);

	// 2. Light wall: a row of glowing panels along the north rim, the symbolic
	//    "Brandmauer". Panels are animated apart in Tick.
	UStaticMesh* PanelMesh = ModMesh(TEXT("light_wall"));
	const TCHAR* PanelFallback = TEXT("/Engine/BasicShapes/Cube.Cube");
	const int32 Panels = 7;
	const double Span = Extent.X - Inset * 2.0;
	for (int32 Index = 0; Index < Panels; ++Index)
	{
		const double X = Inset + Span * (Index + 0.5) / Panels;
		UStaticMeshComponent* Panel = AddBrandmauerProp(TEXT("light_wall"), PanelFallback,
			FVector2D(X, 168.0), PanelMesh ? 0.55f : 0.16f, 0.f, 0.f,
			Index % 2 == 0 ? Gold : FLinearColor(1.0f, 0.86f, 0.52f));
		if (Panel)
		{
			Panel->SetRelativeScale3D(PanelMesh ? FVector(0.55f) : FVector(0.12f, 0.55f, 0.95f));
			LightWallPanels.Add(Panel);
			LightWallBase.Add(Panel->GetRelativeLocation());
		}
	}

	// 3. Ballot urns at the four entrance approaches: separately importable
	//    Meshy assets, one per corner, so the election reads from every angle.
	const FVector2D Urns[] = {
		{Inset + 40.0, Extent.Y - Inset - 40.0}, {Extent.X - Inset - 40.0, Extent.Y - Inset - 40.0},
		{Inset + 40.0, Inset + 60.0}, {Extent.X - Inset - 40.0, Inset + 60.0}
	};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Urns); ++Index)
	{
		AddBrandmauerProp(TEXT("ballot_box"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),
			Urns[Index], 0.28f, Index * 45.f, 0.f, Brass);
	}

	// 4. Ballot cards on the floor, as instanced confetti around the podium.
	if (UStaticMesh* CardMesh = ModMesh(TEXT("ballot_card")))
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
		if (Base)
		{
			UMaterialInstanceDynamic* CardMid = UMaterialInstanceDynamic::Create(Base, this);
			CardMid->SetVectorParameterValue(TEXT("Color"), Parchment);
			BallotCards = AddAmbientLayer(TEXT("BrandmauerBallotCards"), CardMesh, CardMid, 1);
			if (BallotCards)
			{
				for (int32 Index = 0; Index < 14; ++Index)
				{
					const double Angle = Index * 2.399963;
					const double Radius = 120.0 + (Index % 7) * 46.0;
					const FVector Offset(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 6.0);
					// Keep the confetti small: the combat camera is close to the floor.
					BallotCards->AddInstance(FTransform(FRotator(0.f, Index * 37.f, 0.f), Offset,
						FVector(0.10f)));
				}
			}
		}
	}

	// 5. Benches: a semicircular parliament seating ring, visual only.
	if (UStaticMesh* BenchMesh = ModMesh(TEXT("env_bench")))
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
		if (Base)
		{
			UMaterialInstanceDynamic* BenchMid = UMaterialInstanceDynamic::Create(Base, this);
			BenchMid->SetVectorParameterValue(TEXT("Color"), DeepTeal);
			Benches = AddAmbientLayer(TEXT("BrandmauerBenches"), BenchMesh, BenchMid, 1);
			if (Benches)
			{
				// Two seating blocks along the side rims; the central court stays
				// open for movement, waves and boss telegraphs.
				for (int32 Row = 0; Row < 3; ++Row)
				{
					const double X = 150.0 + Row * 74.0;
					const double X2 = Extent.X - 150.0 - Row * 74.0;
					for (int32 Seat = 0; Seat < 7; ++Seat)
					{
						const double Y = 430.0 + Seat * (Extent.Y - 900.0) / 6.0;
						Benches->AddInstance(FTransform(FRotator(0.f, 0.f, 0.f),
							FVector(X - Extent.X * 0.5, Y - Extent.Y * 0.5, 0.0), FVector(0.8f)));
						Benches->AddInstance(FTransform(FRotator(0.f, 180.f, 0.f),
							FVector(X2 - Extent.X * 0.5, Y - Extent.Y * 0.5, 0.0), FVector(0.8f)));
					}
				}
			}
		}
	}

	// 6. Animated cloth banners along the north rim.
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const double X = Inset + Span * (Index + 0.5) / 6.0;
		UStaticMeshComponent* Banner = AddBrandmauerProp(TEXT("cloth_banner"),
			TEXT("/Engine/BasicShapes/Plane.Plane"), FVector2D(X, 96.0), 0.45f, 0.f, 210.f,
			Index % 2 == 0 ? DeepTeal : BannerFabric);
		if (Banner)
		{
			Banner->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
			Banners.Add(Banner);
		}
	}

	// 7. Own fictional emblem above the podium, never a party logo.
	AddBrandmauerProp(TEXT("emblem_shield"), TEXT("/Engine/BasicShapes/Plane.Plane"),
		Center + FVector2D(0.0, 210.0), 0.45f, 0.f, 150.f, Gold);

	// 8. Ceiling light rings for the warm chamber light.
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const double X = Inset + Span * (Index + 0.5) / 4.0;
		AddBrandmauerProp(TEXT("env_chandelier"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),
			FVector2D(X, Center.Y * 0.6), 0.35f, 0.f, 520.f, FLinearColor(1.0f, 0.82f, 0.48f));
	}

	// 9. Press tribune as a rim landmark in the south-east corner.
	AddBrandmauerProp(TEXT("env_press_tower"), TEXT("/Engine/BasicShapes/Cube.Cube"),
		FVector2D(Extent.X - Inset * 0.55, Extent.Y - 190.0), 0.35f, -20.f, 0.f, Walnut);

	// 10. Enemy skins: automatons and light constructs replace the readable
	//     silhouette of the two most common archetypes. Purely cosmetic; the
	//     crowd still drives hitboxes, AI and waves from the shipping data.
	BrandmauerEnemySkins = 0;
	if (ModMesh(TEXT("automaton_enemy")))
	{
		++BrandmauerEnemySkins;
	}
	if (ModMesh(TEXT("light_construct")))
	{
		++BrandmauerEnemySkins;
	}

	UE_LOG(LogWS2BrandmauerArena, Display,
		TEXT("BRANDMAUER DRESSING arena=%s props=%d panels=%d banners=%d urns=%d skins=%d"),
		*Def.Id, BrandmauerProps.Num(), LightWallPanels.Num(), Banners.Num(),
		static_cast<int32>(UE_ARRAY_COUNT(Urns)), BrandmauerEnemySkins);
	UE_LOG(LogWS2BrandmauerArena, Display, TEXT("BRANDMAUER MESHES loaded=[%s] fallback=[%s]"),
		*FString::Join(BrandmauerLoadedMeshes, TEXT(",")), *FString::Join(BrandmauerFallbackProps, TEXT(",")));
}

void AWS2Arena::AnimateBrandmauerDressing(double Seconds, float DeltaSeconds)
{
	if (BrandmauerProps.Num() == 0)
	{
		return;
	}
	// Slow, repeatable ten-second cycle; no flashes and no high-frequency motion.
	const double Phase = FMath::Fmod(Seconds, 10.0) / 10.0;
	const double Breath = 0.5 - 0.5 * FMath::Cos(Phase * 2.0 * PI);

	const AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>();
	const double TargetBreach = State && State->bRunStarted && State->Wave >= 2 ? 1.0 : 0.0;
	BrandmauerBreach = FMath::FInterpConstantTo(BrandmauerBreach, TargetBreach,
		static_cast<double>(DeltaSeconds), 0.42);

	for (int32 Index = 0; Index < LightWallPanels.Num(); ++Index)
	{
		UStaticMeshComponent* Panel = LightWallPanels[Index];
		if (!Panel || !LightWallBase.IsValidIndex(Index))
		{
			continue;
		}
		const double Side = Index < LightWallPanels.Num() / 2 ? -1.0 : 1.0;
		const FVector Base = LightWallBase[Index];
		const double Rank = FMath::Abs(Index - LightWallPanels.Num() / 2);
		const double Break = FMath::Clamp(BrandmauerBreach * 1.65 - Rank * 0.16, 0.0, 1.0);
		const double SmoothBreak = Break * Break * (3.0 - 2.0 * Break);
		Panel->SetRelativeLocation(Base + FVector(Side * (Breath * 9.0 + SmoothBreak * (84.0 + Rank * 24.0)),
			0.0, -SmoothBreak * (25.0 + Rank * 7.0)));
		Panel->SetRelativeRotation(FRotator(0.0, Side * SmoothBreak * 26.0, Side * SmoothBreak * 11.0));
	}

	for (int32 Index = 0; Index < Banners.Num(); ++Index)
	{
		if (UStaticMeshComponent* Banner = Banners[Index])
		{
			const float Sway = FMath::Sin(Phase * 2.0 * PI + Index * 1.3f) * 6.0f;
			Banner->SetRelativeRotation(FRotator(Sway, 90.f, 0.f));
		}
	}
}
