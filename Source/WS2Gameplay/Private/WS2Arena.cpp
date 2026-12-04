#include "WS2Arena.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "UnrealClient.h"
#include "WS2Data.h"
#include "WS2PackageTrace.h"
#include "WS2Math.h"
#include "WS2ProjectileCover.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Arena, Log, All);

namespace
{
	constexpr float MovingWallNetUpdateHz = 20.f;
	constexpr double MaxMovingWallPredictionSeconds = 0.1;
	constexpr const TCHAR* MovingPlanterPiece = TEXT("MovingPlanter");
	constexpr const TCHAR* ParkShelterPiece = TEXT("ParkShelter");
	constexpr const TCHAR* PromenadeLampPiece = TEXT("PromenadeLamp");

	bool TracePromenade()
	{
		static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2promenadetrace"));
		return bTrace;
	}

	FIntRect ProjectArenaMeshBounds(const APlayerController& Controller, const FBox& Bounds, FIntPoint Viewport)
	{
		FBox2D Projected(ForceInit);
		for (int32 Corner = 0; Corner < 8; ++Corner)
		{
			const FVector Position(Corner & 1 ? Bounds.Max.X : Bounds.Min.X,
				Corner & 2 ? Bounds.Max.Y : Bounds.Min.Y, Corner & 4 ? Bounds.Max.Z : Bounds.Min.Z);
			FVector2D Screen;
			if (Controller.ProjectWorldLocationToScreen(Position, Screen))
			{
				Projected += Screen;
			}
		}
		if (!Projected.bIsValid)
		{
			return FIntRect(0, 0, 0, 0);
		}
		const FIntRect Roi(
			FMath::Clamp(FMath::FloorToInt(Projected.Min.X), 0, Viewport.X),
			FMath::Clamp(FMath::FloorToInt(Projected.Min.Y), 0, Viewport.Y),
			FMath::Clamp(FMath::CeilToInt(Projected.Max.X), 0, Viewport.X),
			FMath::Clamp(FMath::CeilToInt(Projected.Max.Y), 0, Viewport.Y));
		return Roi.IsEmpty() ? FIntRect(0, 0, 0, 0) : Roi;
	}

	bool UseWarmerDammDusk(const FString& ArenaId)
	{
		static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacypark"));
		return ArenaId == TEXT("warmerdamm") && !bLegacy;
	}

	bool UseInnenstadtDressing(const FString& ArenaId)
	{
		static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacycity"));
		return ArenaId == TEXT("innenstadt") && !bLegacy;
	}

	bool HasKurparkCourtyard(const FString& ArenaId, const UStaticMeshComponent* Ground)
	{
		const UMaterialInterface* Material = Ground ? Ground->GetMaterial(0) : nullptr;
		static const FName CourtyardMaterial(TEXT("M_WS2KurparkCourtyard"));
		return ArenaId == TEXT("kurpark") && Material && Material->GetFName() == CourtyardMaterial;
	}

	FLinearColor HexToColor(const FString& Hex, const FLinearColor& Fallback)
	{
		FString Value = Hex.TrimStartAndEnd();
		if (Value.StartsWith(TEXT("#")))
		{
			Value = Value.RightChop(1);
		}
		if (Value.Len() >= 6)
		{
			const int32 R = FParse::HexNumber(*Value.Mid(0, 2));
			const int32 G = FParse::HexNumber(*Value.Mid(2, 2));
			const int32 B = FParse::HexNumber(*Value.Mid(4, 2));
			return FLinearColor(R / 255.f, G / 255.f, B / 255.f);
		}
		return Fallback;
	}

	UMaterialInterface* LoadColorMaterial()
	{
		static TWeakObjectPtr<UMaterialInterface> Cached;
		if (!Cached.IsValid())
		{
			UMaterialInterface* Found = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
			if (!Found)
			{
				Found = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
			}
			Cached = Found;
		}
		return Cached.Get();
	}

	struct FKitSpec
	{
		FString Perimeter;
		FString Building;
		FString Lamp;
		TArray<FString> Cover;
	};

	FKitSpec SpecFor(const FString& Id)
	{
		if (Id == TEXT("innenstadt"))
		{
			return { TEXT("Facade"), TEXT("Arcade"), TEXT("Lamp"), { TEXT("Column"), TEXT("Gate"), TEXT("Planter") } };
		}
		if (Id == TEXT("rheinufer"))
		{
			return { TEXT("Railing"), TEXT("Kiosk"), TEXT("Lamp"), { TEXT("Ponton"), TEXT("Crane"), TEXT("Bollard") } };
		}
		if (Id == TEXT("labor"))
		{
			return { TEXT("LabWall"), TEXT("Tank"), TEXT("Lamp"), { TEXT("Console"), TEXT("Pipe"), TEXT("Crate") } };
		}
		if (Id == TEXT("neroberg"))
		{
			return { TEXT("Pine"), TEXT("Monopteros"), TEXT("Lamp"), { TEXT("Rail"), TEXT("Funicular"), TEXT("Vista") } };
		}
		if (Id == TEXT("warmerdamm"))
		{
			return { TEXT("Hedge"), TEXT("Bandstand"), TEXT("Lamp"), { TEXT("Palm"), TEXT("Pond"), TEXT("Bench") } };
		}
		if (Id == TEXT("schlachthof"))
		{
			return { TEXT("Hall"), TEXT("Boiler"), TEXT("Lamp"), { TEXT("Hook"), TEXT("Chain"), TEXT("Trough") } };
		}
		return { TEXT("Hedge"), TEXT("Pavilion"), TEXT("Lantern"), { TEXT("Tree"), TEXT("Fountain"), TEXT("Bench") } };
	}

	FString KitNameFor(const FString& Id)
	{
		if (Id == TEXT("innenstadt")) return TEXT("Innenstadt");
		if (Id == TEXT("rheinufer")) return TEXT("Rheinufer");
		if (Id == TEXT("labor")) return TEXT("Labor");
		if (Id == TEXT("neroberg")) return TEXT("Neroberg");
		if (Id == TEXT("warmerdamm")) return TEXT("Warmerdamm");
		if (Id == TEXT("schlachthof")) return TEXT("Schlachthof");
		return TEXT("Kurpark");
	}
}

AWS2Arena::AWS2Arena()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.f);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void AWS2Arena::Configure(const WS2::FArenaDef& InDef)
{
	Def = InDef;
	KitName = KitNameFor(Def.Id);
	bConfigured = true;
	NetArenaId = Def.Id;
}

void AWS2Arena::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWS2Arena, NetArenaId);
	DOREPLIFETIME(AWS2Arena, MovingWallPhase);
}

void AWS2Arena::OnRep_NetArenaId()
{
	if (NetArenaId.IsEmpty())
	{
		return;
	}
	if (const WS2::FArenaDef* DefRow = WS2::FDatabase::Get().FindArena(NetArenaId))
	{
		Configure(*DefRow);
		Build();
	}
}

void AWS2Arena::OnRep_MovingWallPhase()
{
	MovingWallPhaseReceivedAt = GetWorld()->GetTimeSeconds();
	if (MovingWallPhase >= 0.0)
	{
		ApplyMovingWallPhase(MovingWallPhase);
	}
}

void AWS2Arena::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		if (!NetArenaId.IsEmpty())
		{
			OnRep_NetArenaId();
		}
		return;
	}

	if (!bConfigured)
	{
		if (WS2::FDatabase::Get().EnsureLoaded() && WS2::FDatabase::Get().Arenas.Num() > 0)
		{
			Def = WS2::FDatabase::Get().Arenas[0];
			KitName = KitNameFor(Def.Id);
			bConfigured = true;
		}
	}

	Build();
}

void AWS2Arena::Build()
{
	if (!bConfigured || Blocks.Num() > 0)
	{
		return;
	}

	const float W = Def.W;
	const float H = Def.H;
	const float WallThickness = 70.f;

	// floor ------------------------------------------------------------------
	Ground = NewObject<UStaticMeshComponent>(this, TEXT("Ground"));
	AddInstanceComponent(Ground);
	Ground->SetupAttachment(Root);
	Ground->RegisterComponent();
	Ground->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
	Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ground->SetCastShadow(false);
	Ground->SetRelativeLocation(FVector(0.f, 0.f, -4.f));
	Ground->SetRelativeScale3D(FVector(W / 100.f, H / 100.f, 1.f));

	if (UMaterialInterface* BaseMat = LoadColorMaterial())
	{
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseMat, this);
		const FLinearColor GroundColor = HexToColor(Def.Ground, FLinearColor(0.05f, 0.09f, 0.07f));
		// The floor must stay readable under the HUD: lift the raw palette a little.
		Mid->SetVectorParameterValue(TEXT("Color"),
			FLinearColor(GroundColor.R * 0.30f, GroundColor.G * 0.34f, GroundColor.B * 0.32f, 1.f));
		Ground->SetMaterial(0, Mid);

		UStaticMeshComponent* Backdrop = NewObject<UStaticMeshComponent>(this, TEXT("Backdrop"));
		Backdrop->SetupAttachment(Root);
		AddInstanceComponent(Backdrop);
		Backdrop->RegisterComponent();
		Backdrop->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
		Backdrop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Backdrop->SetCastShadow(false);
		Backdrop->SetRelativeLocation(FVector(0.f, 0.f, -18.f));
		Backdrop->SetRelativeScale3D(FVector(120.f, 120.f, 1.f));
		UMaterialInstanceDynamic* BackdropMid = UMaterialInstanceDynamic::Create(BaseMat, this);
		BackdropMid->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.025f, 0.04f, 0.07f, 1.f));
		Backdrop->SetMaterial(0, BackdropMid);
	}

	const bool bDuskPark = UseWarmerDammDusk(Def.Id);
	const bool bCityDressing = UseInnenstadtDressing(Def.Id);
	static const bool bUseLegacyKurpark = FParse::Param(FCommandLine::Get(), TEXT("ws2legacykurpark"));
	UMaterialInterface* GroundSurface = nullptr;
	if (Def.Id == TEXT("kurpark") && !bUseLegacyKurpark)
	{
		GroundSurface = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Game/Art/Arena/Kurpark/M_WS2KurparkCourtyard.M_WS2KurparkCourtyard"));
	}
	else if (bDuskPark)
	{
		GroundSurface = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Game/Art/Arena/Warmerdamm/M_WS2WarmerdammGround.M_WS2WarmerdammGround"));
	}
	else if (bCityDressing)
	{
		GroundSurface = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Game/Art/Arena/Innenstadt/M_WS2InnenstadtGround.M_WS2InnenstadtGround"));
	}
	if (GroundSurface)
	{
		Ground->SetMaterial(0, GroundSurface);
	}

	// perimeter: the kit's own wall module, not a shared hedge ------------------
	const FKitSpec Spec = SpecFor(Def.Id);
	const bool bCourtyard = HasKurparkCourtyard(Def.Id, Ground);
	UStaticMesh* Fence = bCourtyard ? LoadKitMesh(TEXT("CourtyardFence")) : nullptr;
	const FString PerimeterPiece = Fence ? FString() : Spec.Perimeter;
	AddBlock(FVector2D(0.f, 0.f), FVector2D(W, WallThickness), false, 190.f, PerimeterPiece);
	AddBlock(FVector2D(0.f, H - WallThickness), FVector2D(W, H), false, 190.f, PerimeterPiece);
	AddBlock(FVector2D(0.f, 0.f), FVector2D(WallThickness, H), false, 190.f, PerimeterPiece);
	AddBlock(FVector2D(W - WallThickness, 0.f), FVector2D(W, H), false, 190.f, PerimeterPiece);
	if (Fence)
	{
		UInstancedStaticMeshComponent* FencePanels = NewObject<UInstancedStaticMeshComponent>(this, TEXT("KurparkFencePanels"));
		FencePanels->SetupAttachment(Root);
		AddInstanceComponent(FencePanels);
		FencePanels->SetStaticMesh(Fence);
		FencePanels->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FencePanels->SetCanEverAffectNavigation(false);
		FencePanels->SetCastShadow(false);
		FencePanels->RegisterComponent();
		const FVector Size = Fence->GetBounds().BoxExtent * 2.0;
		const auto AddFenceSide = [this, FencePanels, Size](const FVector2D& From, const FVector2D& To)
		{
			const FVector2D Span = To - From;
			const int32 Count = FMath::Max(1, FMath::RoundToInt(Span.Size() / Size.X));
			const FVector2D Step = Span / Count;
			const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Span.Y, Span.X));
			const FVector Scale(Step.Size() / Size.X, 1.0, 1.0);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const FVector2D Center = ArenaToWorld(From + Step * (Index + 0.5));
				FencePanels->AddInstance(FTransform(FRotator(0.0, Yaw, 0.0), FVector(Center, 0.0), Scale), false);
			}
		};
		const float Inset = WallThickness * 0.5f;
		AddFenceSide({0.0, Inset}, {W, Inset});
		AddFenceSide({0.0, H - Inset}, {W, H - Inset});
		AddFenceSide({Inset, WallThickness}, {Inset, H - WallThickness});
		AddFenceSide({W - Inset, WallThickness}, {W - Inset, H - WallThickness});
		KitCounts.Add(TEXT("CourtyardFence"), FencePanels->GetInstanceCount());
	}

	if (Def.Theme == TEXT("eng"))
	{
		BuildStreetLayout();
	}
	else if (Def.Theme == TEXT("weit"))
	{
		BuildPromenadeLayout();
	}
	else if (Def.Theme == TEXT("räume") || Def.Theme == TEXT("raeume"))
	{
		BuildRoomLayout();
	}
	else if (Def.Theme == TEXT("boss"))
	{
		BuildBossLayout();
	}
	else
	{
		BuildKurparkLayout();
	}

	AddArenaMods();

	if (!MovingWalls.IsEmpty())
	{
		if (HasAuthority())
		{
			MovingWallPhase = 0.0;
			SetNetUpdateFrequency(MovingWallNetUpdateHz);
			SetMinNetUpdateFrequency(MovingWallNetUpdateHz);
		}
		if (MovingWallPhase >= 0.0)
		{
			ApplyMovingWallPhase(MovingWallPhase);
		}
	}

	if (Def.Id == TEXT("kurpark"))
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("KURPARK COURTYARD style=%s ground=%d blocks=%d digest=%08x ")
			TEXT("fence=%d pavilions=%d planters=%d fountains=%d lamps=%d"),
			bCourtyard ? TEXT("authored") : TEXT("legacy"), GroundSurface != nullptr, Blocks.Num(), GetLayoutDigest(),
			KitCounts.FindRef(TEXT("CourtyardFence")), KitCounts.FindRef(TEXT("CourtyardPavilion")),
			KitCounts.FindRef(TEXT("CourtyardPlanter")), KitCounts.FindRef(TEXT("CourtyardFountain")),
			KitCounts.FindRef(TEXT("CourtyardLantern"))));
	}
	else if (Def.Id == TEXT("warmerdamm"))
	{
		const FString Dressing = FString::Printf(TEXT("PARK DRESSING style=%s ground=%d pavilion=%d"),
			bDuskPark ? TEXT("dusk") : TEXT("legacy"), GroundSurface != nullptr, KitCounts.FindRef(TEXT("MusicPavilion")));
		UE_LOG(LogWS2Arena, Display, TEXT("%s"), *Dressing);
		WS2PackageTrace::Write(Dressing);
		if (TracePromenade())
		{
			const TCHAR* RoleName = GetNetMode() == NM_Client ? TEXT("client") :
				GetNetMode() == NM_Standalone ? TEXT("solo") : TEXT("host");
			WS2PackageTrace::Write(FString::Printf(
				TEXT("PARK PROMENADE role=%s digest=%08x blocks=%d shelters=%d bandstands=%d lanterns=%d lamps=%d ")
				TEXT("pavilion=%d wayfinder=%d planters=%d"),
				RoleName, GetLayoutDigest(), Blocks.Num(), KitCounts.FindRef(ParkShelterPiece), KitCounts.FindRef(TEXT("Bandstand")),
				KitCounts.FindRef(PromenadeLampPiece), KitCounts.FindRef(TEXT("Lamp")), KitCounts.FindRef(TEXT("MusicPavilion")),
				KitCounts.FindRef(TEXT("Wayfinder")), KitCounts.FindRef(MovingPlanterPiece)));
		}
	}
	else if (Def.Id == TEXT("innenstadt") && FParse::Param(FCommandLine::Get(), TEXT("ws2citytrace")))
	{
		TraceInnenstadtDressing(bCityDressing, GroundSurface != nullptr);
	}

	FString KitSummary;
	for (const TPair<FString, int32>& Entry : KitCounts)
	{
		KitSummary += FString::Printf(TEXT("%s=%d "), *Entry.Key, Entry.Value);
	}
	UE_LOG(LogWS2Arena, Display,
		TEXT("Arena %s built: %.0fx%.0f theme=%s kit=%s blocks=%d mods[%s] kit[%s]"),
		*Def.Id, W, H, *Def.Theme, *KitName, Blocks.Num(), *GetModSummary(), *KitSummary);
}

uint32 AWS2Arena::GetLayoutDigest() const
{
	FString Geometry;
	for (const FBlock& Block : Blocks)
	{
		const FMovingWall* Move = MovingWalls.IsValidIndex(Block.MovingWall) ? &MovingWalls[Block.MovingWall] : nullptr;
		const FVector2D Min = Move ? Move->BaseMin : Block.Min;
		const FVector2D Max = Move ? Move->BaseMax : Block.Max;
		Geometry += FString::Printf(TEXT("B%.3f,%.3f,%.3f,%.3f,%d,%d;"),
			Min.X, Min.Y, Max.X, Max.Y, Block.bCover ? 1 : 0, Block.MovingWall);
	}
	for (const FMovingWall& Wall : MovingWalls)
	{
		Geometry += FString::Printf(TEXT("M%d,%.3f,%.3f,%.3f,%.3f,%.3f;"),
			Wall.BlockIndex, Wall.Axis.X, Wall.Axis.Y, Wall.Amplitude, Wall.Speed, Wall.Phase);
	}
	for (const FPoisonPool& Pool : PoisonPools)
	{
		Geometry += FString::Printf(TEXT("P%.3f,%.3f,%.3f,%.3f;"),
			Pool.Center.X, Pool.Center.Y, Pool.Radius, Pool.Dps);
	}
	for (const FSpeedField& Field : SpeedFields)
	{
		Geometry += FString::Printf(TEXT("S%.3f,%.3f,%.3f,%.3f;"),
			Field.Center.X, Field.Center.Y, Field.Radius, Field.Multiplier);
	}
	return FCrc::StrCrc32(*Geometry);
}

void AWS2Arena::TraceInnenstadtDressing(bool bAuthored, bool bGroundLoaded) const
{
	const TCHAR* RoleName = GetNetMode() == NM_Client ? TEXT("client") : (GetNetMode() == NM_Standalone ? TEXT("solo") : TEXT("host"));
	WS2PackageTrace::Write(FString::Printf(
		TEXT("CITY DRESSING role=%s style=%s blocks=%d digest=%08x ground=%d slate=%d tile=%d court=%d poison=%d speed=%d moving=%d"),
		RoleName, bAuthored ? TEXT("authored") : TEXT("legacy"), Blocks.Num(), GetLayoutDigest(), bGroundLoaded ? 1 : 0,
		KitCounts.FindRef(TEXT("RoofSlate")), KitCounts.FindRef(TEXT("RoofTile")), KitCounts.FindRef(TEXT("RoofCourt")),
		PoisonPools.Num(), SpeedFields.Num(), MovingWalls.Num()));
}

void AWS2Arena::BuildKurparkLayout()
{
	const float W = Def.W;
	const float H = Def.H;
	const float WallThickness = 70.f;
	const FVector2D Center = GetCenter();
	FWS2Rng Rng(FCrc::StrCrc32(*Def.Id));
	const FKitSpec Spec = SpecFor(Def.Id);

	// The authored surface includes the court, without a second layer of tiles above it.
	if (!HasKurparkCourtyard(Def.Id, Ground))
	{
		for (int32 gx = -1; gx <= 1; ++gx)
		{
			for (int32 gy = -1; gy <= 1; ++gy)
			{
				const FVector2D TileCenter = Center + FVector2D(gx, gy) * 380.f;
				AddKit(TEXT("Plaza"), TileCenter, FVector2D(380.f, 380.f), 1.f, 0.f,
					HexToColor(Def.Grid, FLinearColor(0.1f, 0.14f, 0.12f)) * 1.2f);
			}
		}
	}

	int32 Placed = 0;
	int32 Attempts = 0;
	while (Placed < Def.Buildings && Attempts < 400)
	{
		++Attempts;
		const float Bw = Rng.Range(150.f, 360.f);
		const float Bh = Rng.Range(150.f, 360.f);
		const FVector2D Min(Rng.Range(WallThickness + 40.f, W - WallThickness - Bw - 40.f),
			Rng.Range(WallThickness + 40.f, H - WallThickness - Bh - 40.f));
		const FVector2D Max = Min + FVector2D(Bw, Bh);
		if (FVector2D::Distance((Min + Max) * 0.5f, Center) < 460.f + FMath::Max(Bw, Bh) * 0.5f)
		{
			continue;
		}
		if (OverlapsAny(Min, Max, 90.f))
		{
			continue;
		}
		AddBlock(Min, Max, false, 320.f, Spec.Building);
		++Placed;
	}

	Placed = 0;
	Attempts = 0;
	while (Placed < Def.Cover && Attempts < 400)
	{
		++Attempts;
		const float Size = Rng.Range(90.f, 150.f);
		const FVector2D Min(Rng.Range(WallThickness + 30.f, W - WallThickness - Size - 30.f),
			Rng.Range(WallThickness + 30.f, H - WallThickness - Size - 30.f));
		const FVector2D Max = Min + FVector2D(Size, Size);
		if (FVector2D::Distance((Min + Max) * 0.5f, Center) < 260.f)
		{
			continue;
		}
		if (OverlapsAny(Min, Max, 60.f))
		{
			continue;
		}
		AddBlock(Min, Max, true, 95.f, Spec.Cover[Placed % Spec.Cover.Num()]);
		++Placed;
	}

	const int32 Lanterns = FMath::Max(4, FMath::RoundToInt(W / 420.f));
	for (int32 i = 0; i < Lanterns; ++i)
	{
		const float X = (W / (Lanterns + 1.f)) * (i + 1);
		AddKit(Spec.Lamp, FVector2D(X, WallThickness + 46.f), FVector2D::ZeroVector, 1.f, 0.f, FLinearColor(0.55f, 0.5f, 0.35f));
		AddKit(Spec.Lamp, FVector2D(X, H - WallThickness - 46.f), FVector2D::ZeroVector, 1.f, 180.f, FLinearColor(0.55f, 0.5f, 0.35f));
	}
}

void AWS2Arena::BuildStreetLayout()
{
	// Gründerzeit blocks and Schlachthof halls: aligned rows with narrow lanes,
	// so the player can actually feel the difference from the open park.
	const float W = Def.W;
	const float H = Def.H;
	const float WallThickness = 70.f;
	const FVector2D Center = GetCenter();
	const FKitSpec Spec = SpecFor(Def.Id);
	FWS2Rng Rng(FCrc::StrCrc32(*Def.Id));
	const bool bCityDressing = UseInnenstadtDressing(Def.Id);
	const TCHAR* Roofs[] = { TEXT("RoofSlate"), TEXT("RoofTile"), TEXT("RoofCourt") };

	const int32 Columns = Def.Buildings >= 12 ? 4 : 3;
	const int32 Rows = FMath::Max(2, FMath::CeilToInt(Def.Buildings / static_cast<float>(Columns)));
	const float CellW = (W - 2.f * WallThickness - 140.f) / Columns;
	const float CellH = (H - 2.f * WallThickness - 140.f) / Rows;
	int32 Placed = 0;
	for (int32 Row = 0; Row < Rows && Placed < Def.Buildings; ++Row)
	{
		for (int32 Col = 0; Col < Columns && Placed < Def.Buildings; ++Col)
		{
			const float Bw = CellW * Rng.Range(0.62f, 0.82f);
			const float Bh = CellH * Rng.Range(0.62f, 0.82f);
			const FVector2D CellMin(WallThickness + 70.f + Col * CellW, WallThickness + 70.f + Row * CellH);
			const FVector2D Min(CellMin.X + (CellW - Bw) * 0.5f, CellMin.Y + (CellH - Bh) * 0.5f);
			const FVector2D Max = Min + FVector2D(Bw, Bh);
			if (FVector2D::Distance((Min + Max) * 0.5f, Center) < 300.f)
			{
				continue;
			}
			FString Building = Spec.Building;
			if (bCityDressing)
			{
				const FString Roof = Roofs[(Col + Row * 2) % UE_ARRAY_COUNT(Roofs)];
				if (LoadKitMesh(Roof))
				{
					Building = Roof;
				}
			}
			AddBlock(Min, Max, false, 340.f, Building);
			++Placed;
		}
	}

	const int32 CoverCount = Def.Cover;
	for (int32 i = 0; i < CoverCount; ++i)
	{
		const float Size = Rng.Range(70.f, 120.f);
		const FVector2D Min(Rng.Range(WallThickness + 50.f, W - WallThickness - Size - 50.f),
			Rng.Range(WallThickness + 50.f, H - WallThickness - Size - 50.f));
		const FVector2D Max = Min + FVector2D(Size, Size);
		if (FVector2D::Distance((Min + Max) * 0.5f, Center) < 240.f || OverlapsAny(Min, Max, 50.f))
		{
			continue;
		}
		AddBlock(Min, Max, true, 90.f, Spec.Cover[i % Spec.Cover.Num()]);
	}

	for (int32 i = 0; i < 8; ++i)
	{
		const float X = (W / 9.f) * (i + 1);
		AddKit(Spec.Lamp, FVector2D(X, WallThickness + 40.f), FVector2D::ZeroVector, 1.f, 0.f, FLinearColor(0.55f, 0.5f, 0.35f));
		AddKit(Spec.Lamp, FVector2D(X, H - WallThickness - 40.f), FVector2D::ZeroVector, 1.f, 180.f, FLinearColor(0.55f, 0.5f, 0.35f));
	}
}

void AWS2Arena::BuildPromenadeLayout()
{
	// Rheinufer / Warmer Damm: long rows along the water / avenue, open middle.
	const float W = Def.W;
	const float H = Def.H;
	const float WallThickness = 70.f;
	const FKitSpec Spec = SpecFor(Def.Id);
	const bool bDuskPark = UseWarmerDammDusk(Def.Id);
	static const bool bLegacyPromenade = FParse::Param(FCommandLine::Get(), TEXT("ws2legacypromenade"));
	const bool bAuthoredPromenade = bDuskPark && !bLegacyPromenade;
	const FString Shelter = bAuthoredPromenade && LoadKitMesh(ParkShelterPiece) ? FString(ParkShelterPiece) : Spec.Building;
	const FString Lantern = bAuthoredPromenade && LoadKitMesh(PromenadeLampPiece) ? FString(PromenadeLampPiece) : Spec.Lamp;
	FWS2Rng Rng(FCrc::StrCrc32(*Def.Id));

	const int32 PerRow = FMath::Max(2, Def.Buildings / 2);
	for (int32 Row = 0; Row < 2; ++Row)
	{
		for (int32 Col = 0; Col < PerRow; ++Col)
		{
			const float Bw = Rng.Range(140.f, 240.f);
			const float Bh = Rng.Range(120.f, 200.f);
			const float X = WallThickness + 80.f + Col * ((W - 2.f * WallThickness - 160.f) / FMath::Max(1, PerRow - 1));
			const float Y = Row == 0 ? WallThickness + 60.f : H - WallThickness - 60.f - Bh;
			const FVector2D Min(FMath::Clamp(X, WallThickness + 40.f, W - WallThickness - Bw - 40.f), Y);
			const bool bMusicPavilion = bDuskPark && Row == 0 && Col == 1 && LoadKitMesh(TEXT("MusicPavilion"));
			const float Height = bMusicPavilion ? 143.f : (bDuskPark ? 165.f : 280.f);
			AddBlock(Min, Min + FVector2D(Bw, Bh), false, Height,
				bMusicPavilion ? FString(TEXT("MusicPavilion")) : Shelter);
		}
	}

	for (int32 i = 0; i < Def.Cover; ++i)
	{
		const float Size = Rng.Range(60.f, 110.f);
		const FVector2D Min(Rng.Range(WallThickness + 40.f, W - WallThickness - Size - 40.f),
			Rng.Range(WallThickness + 40.f, H - WallThickness - Size - 40.f));
		const FVector2D Max = Min + FVector2D(Size, Size);
		if (FVector2D::Distance((Min + Max) * 0.5f, GetCenter()) < 300.f || OverlapsAny(Min, Max, 50.f))
		{
			continue;
		}
		AddBlock(Min, Max, true, 85.f, Spec.Cover[i % Spec.Cover.Num()]);
	}

	for (int32 i = 0; i < 6; ++i)
	{
		const float X = (W / 7.f) * (i + 1);
		// Reuse a promenade lamp slot near the hedge, clear of the central paths and arena modifiers.
		const bool bWayfinderSlot = Def.Id == TEXT("warmerdamm") && i == 2;
		if (!bWayfinderSlot || !AddKit(TEXT("Wayfinder"), FVector2D(X, WallThickness + 40.f),
			FVector2D::ZeroVector, 1.f, 0.f, FLinearColor::White))
		{
			AddKit(Lantern, FVector2D(X, WallThickness + 36.f), FVector2D::ZeroVector, 1.f, 0.f, FLinearColor(0.55f, 0.5f, 0.35f));
		}
		AddKit(Lantern, FVector2D(X, H - WallThickness - 36.f), FVector2D::ZeroVector, 1.f, 180.f, FLinearColor(0.55f, 0.5f, 0.35f));
	}
}

void AWS2Arena::BuildRoomLayout()
{
	// Forschungslabor: a grid of chambers separated by wall segments with doors.
	const float W = Def.W;
	const float H = Def.H;
	const float WallThickness = 70.f;
	const FKitSpec Spec = SpecFor(Def.Id);
	const FVector2D Center = GetCenter();

	const int32 Cells = 3;
	for (int32 Col = 1; Col < Cells; ++Col)
	{
		const float X = W * Col / Cells;
		for (int32 Row = 0; Row < 3; ++Row)
		{
			const float Y0 = WallThickness + Row * (H - 2.f * WallThickness) / 3.f;
			const float Y1 = Y0 + (H - 2.f * WallThickness) / 3.f;
			const float Gap = 150.f;
			AddBlock(FVector2D(X - 20.f, Y0 + Gap * 0.5f), FVector2D(X + 20.f, Y1 - Gap * 0.5f), false, 300.f, Spec.Perimeter);
		}
	}
	for (int32 Row = 1; Row < 3; ++Row)
	{
		const float Y = H * Row / 3.f;
		for (int32 Col = 0; Col < 3; ++Col)
		{
			const float X0 = WallThickness + Col * (W - 2.f * WallThickness) / 3.f;
			const float X1 = X0 + (W - 2.f * WallThickness) / 3.f;
			const float Gap = 170.f;
			AddBlock(FVector2D(X0 + Gap * 0.5f, Y - 18.f), FVector2D(X1 - Gap * 0.5f, Y + 18.f), false, 280.f, Spec.Perimeter);
		}
	}

	const int32 Tanks = FMath::Max(3, Def.Buildings / 3);
	for (int32 i = 0; i < Tanks; ++i)
	{
		const float Size = 140.f;
		const FVector2D Min(WallThickness + 100.f + (i % 3) * 320.f, WallThickness + 100.f + (i / 3) * 360.f);
		const FVector2D Max = Min + FVector2D(Size, Size);
		if (FVector2D::Distance((Min + Max) * 0.5f, Center) < 220.f || OverlapsAny(Min, Max, 50.f))
		{
			continue;
		}
		AddBlock(Min, Max, false, 280.f, Spec.Building);
	}

	const int32 Covers = FMath::Max(4, Def.Cover / 2);
	for (int32 i = 0; i < Covers; ++i)
	{
		const float Size = 80.f;
		const FVector2D Min(WallThickness + 130.f + (i % 4) * 300.f, H * 0.58f + (i / 4) * 160.f);
		const FVector2D Max = Min + FVector2D(Size, Size);
		if (OverlapsAny(Min, Max, 40.f))
		{
			continue;
		}
		AddBlock(Min, Max, true, 90.f, Spec.Cover[i % Spec.Cover.Num()]);
	}

	for (int32 i = 0; i < 8; ++i)
	{
		const float X = (W / 9.f) * (i + 1);
		AddKit(Spec.Lamp, FVector2D(X, WallThickness + 40.f), FVector2D::ZeroVector, 1.f, 0.f, FLinearColor(0.55f, 0.5f, 0.35f));
	}
}

void AWS2Arena::BuildBossLayout()
{
	// Neroberg: the Monopteros dominates the centre, only a handful of pines and
	// rails around the rim.  The boss has room to move, the player has landmarks.
	const float W = Def.W;
	const float H = Def.H;
	const float WallThickness = 70.f;
	const FKitSpec Spec = SpecFor(Def.Id);
	FWS2Rng Rng(FCrc::StrCrc32(*Def.Id));

	// Landmark off the spawn point: a solid base on the exact centre would hide
	// the player and the first enemy ring behind its top face.
	AddKit(TEXT("Monopteros"), GetCenter() + FVector2D(0.f, -430.f), FVector2D(420.f, 420.f), 1.f, 0.f,
		FLinearColor(0.7f, 0.6f, 0.55f), 480.f);

	for (int32 i = 0; i < FMath::Max(2, Def.Buildings); ++i)
	{
		const float Bw = Rng.Range(150.f, 230.f);
		const float Bh = Rng.Range(150.f, 230.f);
		const FVector2D Min(Rng.Range(WallThickness + 40.f, W - WallThickness - Bw - 40.f),
			Rng.Range(WallThickness + 40.f, H - WallThickness - Bh - 40.f));
		const FVector2D Max = Min + FVector2D(Bw, Bh);
		if (FVector2D::Distance((Min + Max) * 0.5f, GetCenter()) < 520.f)
		{
			continue;
		}
		AddBlock(Min, Max, false, 240.f, Spec.Perimeter);
	}

	for (int32 i = 0; i < Def.Cover; ++i)
	{
		const float Size = Rng.Range(80.f, 130.f);
		const FVector2D Min(Rng.Range(WallThickness + 40.f, W - WallThickness - Size - 40.f),
			Rng.Range(WallThickness + 40.f, H - WallThickness - Size - 40.f));
		const FVector2D Max = Min + FVector2D(Size, Size);
		if (FVector2D::Distance((Min + Max) * 0.5f, GetCenter()) < 360.f || OverlapsAny(Min, Max, 60.f))
		{
			continue;
		}
		AddBlock(Min, Max, true, 100.f, Spec.Cover[i % Spec.Cover.Num()]);
	}

	for (int32 i = 0; i < 10; ++i)
	{
		const float Angle = i / 10.f * 2.f * PI;
		const FVector2D Pos = GetCenter() + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * 520.f;
		AddKit(Spec.Lamp, Pos, FVector2D::ZeroVector, 1.f, 0.f, FLinearColor(0.9f, 0.2f, 0.55f));
	}
}

void AWS2Arena::AddArenaMods()
{
	FWS2Rng Rng(FCrc::StrCrc32(*(Def.Id + TEXT("_mods"))));
	const float W = Def.W;
	const float H = Def.H;
	const bool bWarmerDamm = Def.Id == TEXT("warmerdamm");
	const bool bDuskPark = UseWarmerDammDusk(Def.Id);
	const bool bCityDressing = UseInnenstadtDressing(Def.Id);
	const bool bCourtyard = HasKurparkCourtyard(Def.Id, Ground);
	const bool bTelegraphs = bDuskPark || bCityDressing || bCourtyard;
	UStaticMesh* MarkMesh = bTelegraphs
		? LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")) : nullptr;
	UMaterialInterface* MarkMaterial = MarkMesh ? LoadColorMaterial() : nullptr;

	const auto CreateMarks = [this, MarkMesh, MarkMaterial](const TCHAR* Name, const FLinearColor& Color)
		-> UInstancedStaticMeshComponent*
	{
		if (!MarkMaterial)
		{
			return nullptr;
		}
		UInstancedStaticMeshComponent* Marks = NewObject<UInstancedStaticMeshComponent>(this, Name);
		Marks->SetMobility(EComponentMobility::Movable);
		Marks->SetupAttachment(Root);
		AddInstanceComponent(Marks);
		Marks->SetStaticMesh(MarkMesh);
		Marks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Marks->SetCastShadow(false);
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(MarkMaterial, Marks);
		Mid->SetVectorParameterValue(TEXT("Color"), Color);
		Marks->SetMaterial(0, Mid);
		Marks->RegisterComponent();
		return Marks;
	};
	UInstancedStaticMeshComponent* PoisonMarks = CreateMarks(bCityDressing ? TEXT("CityPoisonMarks") : TEXT("ParkPoisonMarks"),
		FLinearColor(0.33f, 0.40f, 0.10f));
	UInstancedStaticMeshComponent* SpeedMarks = CreateMarks(bCityDressing ? TEXT("CitySpeedMarks") : TEXT("ParkSpeedMarks"),
		FLinearColor(0.13f, 0.34f, 0.43f));
	UInstancedStaticMeshComponent* TrackMarks = CreateMarks(bCityDressing ? TEXT("CityWallTracks") : TEXT("ParkWallTracks"),
		FLinearColor(0.15f, 0.14f, 0.085f));

	const auto AddMark = [this](UInstancedStaticMeshComponent& Marks, const FVector2D& From,
		const FVector2D& To, double Width, double Z)
	{
		const FVector2D Delta = To - From;
		const FVector2D Center = ArenaToWorld((From + To) * 0.5);
		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
		const FVector Scale(Delta.Size() * 0.01, Width * 0.01, 0.006);
		Marks.AddInstance(FTransform(FRotator(0.0, Yaw, 0.0), FVector(Center, Z), Scale), false);
	};
	const auto AddBoundary = [&AddMark](UInstancedStaticMeshComponent& Marks, const FVector2D& Center,
		double Radius, bool bDashed, double Z)
	{
		constexpr int32 Segments = 24;
		const double Width = bDashed ? 6.0 : 4.0;
		const double Edge = Radius - Width * 0.5;
		for (int32 Segment = 0; Segment < Segments; Segment += bDashed ? 2 : 1)
		{
			const double A = Segment * 2.0 * UE_DOUBLE_PI / Segments;
			const double B = (Segment + 1) * 2.0 * UE_DOUBLE_PI / Segments;
			const FVector2D From = Center + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Edge;
			const FVector2D To = Center + FVector2D(FMath::Cos(B), FMath::Sin(B)) * Edge;
			AddMark(Marks, From, To, Width, Z);
		}
	};

	for (int32 i = 0; i < Def.Poison; ++i)
	{
		FPoisonPool Pool;
		Pool.Radius = Rng.Range(130.f, 210.f);
		Pool.Center = FVector2D(Rng.Range(Pool.Radius + 120.f, W - Pool.Radius - 120.f),
			Rng.Range(Pool.Radius + 120.f, H - Pool.Radius - 120.f));
		Pool.Dps = 3.f + i * 0.8f;
		PoisonPools.Add(Pool);
		const FLinearColor Fill = PoisonMarks ? FLinearColor(0.047f, 0.071f, 0.032f) : FLinearColor(0.02f, 0.18f, 0.055f);
		if (!bCourtyard || !PoisonMarks)
		{
			HazardMeshes.Add(AddDisc(Pool.Center, Pool.Radius, Fill, -2.f));
		}
		if (PoisonMarks)
		{
			constexpr double MarkHeight = 1.7;
			AddBoundary(*PoisonMarks, Pool.Center, Pool.Radius, true, MarkHeight);
			const double Size = Pool.Radius * 0.145;
			const FVector2D Slash(Size, Size);
			const FVector2D Backslash(Size, -Size);
			AddMark(*PoisonMarks, Pool.Center - Slash, Pool.Center + Slash, 6.0, MarkHeight);
			AddMark(*PoisonMarks, Pool.Center - Backslash, Pool.Center + Backslash, 6.0, MarkHeight);
		}
	}

	for (int32 i = 0; i < Def.SpeedField; ++i)
	{
		FSpeedField Field;
		Field.Radius = Rng.Range(110.f, 170.f);
		Field.Center = FVector2D(Rng.Range(Field.Radius + 120.f, W - Field.Radius - 120.f),
			Rng.Range(Field.Radius + 120.f, H - Field.Radius - 120.f));
		Field.Multiplier = 1.25f + 0.08f * i;
		SpeedFields.Add(Field);
		const FLinearColor Fill = SpeedMarks ? FLinearColor(0.031f, 0.057f, 0.070f) : FLinearColor(0.015f, 0.075f, 0.16f);
		if (!bCourtyard || !SpeedMarks)
		{
			HazardMeshes.Add(AddDisc(Field.Center, Field.Radius, Fill, -1.f));
		}
		if (SpeedMarks)
		{
			constexpr double MarkHeight = 1.0;
			AddBoundary(*SpeedMarks, Field.Center, Field.Radius, false, MarkHeight);
			const double Spacing = Field.Radius * 0.105;
			for (double Side : { -1.0, 1.0 })
			{
				const FVector2D Joint = Field.Center + FVector2D(Spacing * Side, 0.0);
				const FVector2D Tip = Joint + FVector2D(Spacing * 0.7, 0.0);
				AddMark(*SpeedMarks, Joint + FVector2D(-Spacing, -Spacing), Tip, 5.0, MarkHeight);
				AddMark(*SpeedMarks, Joint + FVector2D(-Spacing, Spacing), Tip, 5.0, MarkHeight);
			}
		}
	}

	static const bool bLegacyPlanters = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyparkplanters"));
	const bool bMovingPlanter = bDuskPark && !bLegacyPlanters && LoadKitMesh(MovingPlanterPiece) != nullptr;
	const bool bCourtyardPlanter = bCourtyard && LoadKitMesh(TEXT("CourtyardPlanter")) != nullptr;
	const bool bLowBlockers = bCourtyardPlanter || bMovingPlanter || (bDuskPark && LoadKitMesh(TEXT("Hedge")) != nullptr);
	FString MovingWallPiece = SpecFor(Def.Id).Building;
	if (bLowBlockers)
	{
		MovingWallPiece = bMovingPlanter ? MovingPlanterPiece : TEXT("Hedge");
	}
	for (int32 i = 0; i < Def.MovingWalls; ++i)
	{
		const float Bw = 250.f;
		const float Bh = 46.f;
		FVector2D Center = GetCenter() + FVector2D(0.f, (i - (Def.MovingWalls - 1) * 0.5f) * 150.f);
		bool bPlaced = false;
		// The moving wall is a real arena mod: search a ring around the centre for
		// a lane that does not sit on top of an existing building.
		for (int32 Try = 0; Try < 24 && !bPlaced; ++Try)
		{
			const float Angle = Try / 24.f * 2.f * PI;
			const float Radius = Try < 8 ? 0.f : 120.f + (Try / 8) * 110.f;
			const FVector2D Candidate = GetCenter() + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius
				+ FVector2D(0.f, (i - (Def.MovingWalls - 1) * 0.5f) * 90.f);
			const FVector2D CandidateMin = Candidate - FVector2D(Bw, Bh) * 0.5f;
			const FVector2D CandidateMax = Candidate + FVector2D(Bw, Bh) * 0.5f;
			if (!OverlapsAny(CandidateMin, CandidateMax, 40.f))
			{
				Center = Candidate;
				bPlaced = true;
			}
		}
		const FVector2D Min = Center - FVector2D(Bw, Bh) * 0.5f;
		const FVector2D Max = Center + FVector2D(Bw, Bh) * 0.5f;
		AddBlock(Min, Max, false, bLowBlockers ? 58.f : 220.f, MovingWallPiece);
		FMovingWall Wall;
		Wall.BlockIndex = Blocks.Num() - 1;
		Wall.BaseMin = Min;
		Wall.BaseMax = Max;
		Wall.Axis = (i % 2 == 0) ? FVector2D(1.f, 0.f) : FVector2D(0.f, 1.f);
		Wall.Amplitude = 120.f + i * 20.f;
		Wall.Speed = 0.45f + i * 0.12f;
		Wall.Phase = i * 1.7f;
		MovingWalls.Add(Wall);
		Blocks[Wall.BlockIndex].MovingWall = MovingWalls.Num() - 1;

		if (TrackMarks)
		{
			constexpr double TrackHeight = 0.45;
			const FVector2D Travel = Wall.Axis * Wall.Amplitude;
			const FVector2D Start = Center - Travel;
			const FVector2D End = Center + Travel;
			const FVector2D Tick(-Wall.Axis.Y * 17.0, Wall.Axis.X * 17.0);
			const FVector2D Section = Travel * 0.5;
			for (int32 Dash = 0; Dash < 4; ++Dash)
			{
				AddMark(*TrackMarks, Start + Section * (Dash + 0.16), Start + Section * (Dash + 0.82), 4.0, TrackHeight);
			}
			AddMark(*TrackMarks, Start - Tick, Start + Tick, 5.0, TrackHeight);
			AddMark(*TrackMarks, End - Tick, End + Tick, 5.0, TrackHeight);
		}
	}

	if (bWarmerDamm)
	{
		const FString Line = FString::Printf(
			TEXT("PARK TELEGRAPHS style=%s poison=%d speed=%d moving=%d poisonMarks=%d speedMarks=%d trackMarks=%d"),
			bTelegraphs ? TEXT("dusk") : TEXT("legacy"), PoisonPools.Num(), SpeedFields.Num(), MovingWalls.Num(),
			PoisonMarks ? PoisonMarks->GetInstanceCount() : 0, SpeedMarks ? SpeedMarks->GetInstanceCount() : 0,
			TrackMarks ? TrackMarks->GetInstanceCount() : 0);
		UE_LOG(LogWS2Arena, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	}
}

void AWS2Arena::AddBlock(const FVector2D& Min, const FVector2D& Max, bool bCover, float Height, const FString& Piece)
{
	FBlock Block;
	Block.Min = Min;
	Block.Max = Max;
	Block.bCover = bCover;
	Blocks.Add(Block);

	const FVector2D Size = Max - Min;
	const FVector2D Center = (Min + Max) * 0.5f;
	UStaticMeshComponent* Comp = Piece.IsEmpty() ? nullptr
		: AddKit(Piece, Center, Size, 1.f, 0.f, PieceTint(Piece), Height);
	Blocks.Last().Visual = Comp;
	if (Comp && Piece.StartsWith(TEXT("Roof")) && UseInnenstadtDressing(Def.Id))
	{
		RememberCityRoof(*Comp, Blocks.Num() - 1);
	}
}

UStaticMesh* AWS2Arena::LoadKitMesh(const FString& Piece)
{
	const FString Key = Piece;
	if (UStaticMesh** Found = KitMeshes.Find(Key))
	{
		return *Found;
	}

	const FString Path = FString::Printf(TEXT("/Game/Art/Arena/%s/SM_%s_%s.SM_%s_%s"),
		*KitName, *KitName, *Piece, *KitName, *Piece);
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
	KitMeshes.Add(Key, Mesh);
	if (!Mesh)
	{
		UE_LOG(LogWS2Arena, Warning, TEXT("missing kit piece %s/%s (%s)"), *KitName, *Piece, *Path);
	}
	return Mesh;
}

UStaticMeshComponent* AWS2Arena::AddKit(const FString& Piece, const FVector2D& Center, const FVector2D& Size,
	float UniformScale, float Yaw, const FLinearColor& Tint, float TargetHeight)
{
	FString MeshPiece = Piece;
	UStaticMesh* Mesh = nullptr;
	if (HasKurparkCourtyard(Def.Id, Ground))
	{
		const FString CourtyardPiece = Piece == TEXT("Hedge") ? TEXT("CourtyardPlanter") : TEXT("Courtyard") + Piece;
		if (UStaticMesh* Authored = LoadKitMesh(CourtyardPiece))
		{
			MeshPiece = CourtyardPiece;
			Mesh = Authored;
		}
	}
	if (!Mesh)
	{
		Mesh = LoadKitMesh(Piece);
	}
	if (!Mesh)
	{
		return nullptr;
	}

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Root);
	Comp->RegisterComponent();
	AddInstanceComponent(Comp);
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetStaticMesh(Mesh);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(false);

	const FVector Extent = Mesh->GetBounds().BoxExtent * 2.f;
	FVector Scale(UniformScale);
	if (Size.X > 0.f && Size.Y > 0.f)
	{
		const float ScaleX = Size.X / FMath::Max(1.f, Extent.X);
		const float ScaleY = Size.Y / FMath::Max(1.f, Extent.Y);
		// Height is authored per block: never let the raw FBX height punch through
		// the camera or turn a facade into a skyscraper.
		const float ScaleZ = TargetHeight > 0.f ? TargetHeight / FMath::Max(1.f, Extent.Z)
			: FMath::Min(ScaleX, ScaleY);
		Scale = FVector(ScaleX, ScaleY, ScaleZ);
	}
	else if (TargetHeight > 0.f)
	{
		const float Uniform = TargetHeight / FMath::Max(1.f, Extent.Z);
		Scale = FVector(Uniform);
	}

	Comp->SetRelativeScale3D(Scale);
	Comp->SetRelativeLocation(FVector(Center.X - Def.W * 0.5f, Center.Y - Def.H * 0.5f, 0.f));
	Comp->SetRelativeRotation(FRotator(0.f, Yaw, 0.f));

	const bool bDuskPark = UseWarmerDammDusk(Def.Id);
	const bool bPaintedParkPiece = Piece == TEXT("MusicPavilion") || Piece == MovingPlanterPiece ||
		Piece == ParkShelterPiece || Piece == PromenadeLampPiece;
	const bool bAuthoredMaterial = (KitName == TEXT("Warmerdamm")
		&& (Piece == TEXT("Wayfinder") || (bDuskPark && bPaintedParkPiece)))
		|| (UseInnenstadtDressing(Def.Id) && Piece.StartsWith(TEXT("Roof"))) || MeshPiece != Piece;
	const bool bUseArenaTint = !bAuthoredMaterial;
	if (UMaterialInterface* BaseMat = bUseArenaTint ? LoadColorMaterial() : nullptr)
	{
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseMat, Comp);
		FLinearColor Use = PieceTint(Piece);
		if (bDuskPark && Piece == TEXT("Hedge") && TargetHeight > 0.f && TargetHeight < 100.f)
		{
			Use = FLinearColor(0.094f, 0.136f, 0.107f);
		}
		Use.A = 1.f;
		Mid->SetVectorParameterValue(TEXT("Color"), Use);
		const int32 NumSlots = Comp->GetStaticMesh() ? Comp->GetStaticMesh()->GetStaticMaterials().Num() : 0;
		for (int32 Slot = 0; Slot < NumSlots; ++Slot)
		{
			Comp->SetMaterial(Slot, Mid);
		}
	}

	KitCounts.FindOrAdd(MeshPiece)++;
	BlockMeshes.Add(Comp);
	return Comp;
}

FLinearColor AWS2Arena::PieceTint(const FString& Piece) const
{
	if (UseInnenstadtDressing(Def.Id))
	{
		if (Piece == TEXT("Facade")) return FLinearColor(0.100f, 0.089f, 0.077f);
		if (Piece == TEXT("Arcade")) return FLinearColor(0.106f, 0.124f, 0.143f);
		if (Piece == TEXT("Lamp")) return FLinearColor(0.40f, 0.264f, 0.108f);
		if (Piece == TEXT("Gate") || Piece == TEXT("Column")) return FLinearColor(0.245f, 0.204f, 0.153f);
		if (Piece == TEXT("Planter")) return FLinearColor(0.085f, 0.135f, 0.097f);
	}
	if (UseWarmerDammDusk(Def.Id))
	{
		if (Piece == TEXT("Lamp")) return FLinearColor(0.160f, 0.112f, 0.059f);
		if (Piece == TEXT("Hedge")) return FLinearColor(0.027f, 0.055f, 0.042f);
		if (Piece == TEXT("Bandstand")) return FLinearColor(0.083f, 0.103f, 0.096f);
		if (Piece == TEXT("Palm")) return FLinearColor(0.040f, 0.078f, 0.046f);
		if (Piece == TEXT("Pond")) return FLinearColor(0.028f, 0.056f, 0.065f);
		if (Piece == TEXT("Bench")) return FLinearColor(0.082f, 0.062f, 0.047f);
	}
	const FLinearColor FloorTint = HexToColor(Def.Ground, FLinearColor(0.1f, 0.15f, 0.12f));
	const FLinearColor Grid = HexToColor(Def.Grid, FLinearColor(0.18f, 0.2f, 0.24f));
	const FLinearColor Accent = HexToColor(Def.Accent, FLinearColor(0.8f, 0.8f, 0.4f));
	if (Piece.Contains(TEXT("Lamp"))) return Accent;
	if (Piece.Contains(TEXT("Pine")) || Piece.Contains(TEXT("Hedge")) || Piece.Contains(TEXT("Palm")) ||
		Piece.Contains(TEXT("Planter"))) return FloorTint * 0.45f + FLinearColor(0.f, 0.03f, 0.008f);
	if (Piece.Contains(TEXT("Pavilion")) || Piece.Contains(TEXT("Bandstand")) || Piece.Contains(TEXT("Monopteros")))
		return Grid * 1.65f + Accent * 0.08f;
	if (Piece.Contains(TEXT("Facade")) || Piece.Contains(TEXT("Hall")) || Piece.Contains(TEXT("Arcade")) ||
		Piece.Contains(TEXT("Kiosk")) || Piece.Contains(TEXT("LabWall")) || Piece.Contains(TEXT("Boiler")))
		return Grid * 1.4f;
	if (Piece.Contains(TEXT("Tank")) || Piece.Contains(TEXT("Pipe"))) return Grid * 1.15f;
	if (Piece.Contains(TEXT("Plaza")) || Piece.Contains(TEXT("Ponton"))) return Grid * 0.85f;
	if (Piece.Contains(TEXT("Tree")) || Piece.Contains(TEXT("Fountain")) || Piece.Contains(TEXT("Pond")) ||
		Piece.Contains(TEXT("Bench")) || Piece.Contains(TEXT("Crate")) || Piece.Contains(TEXT("Hedge")))
		return Grid * 0.78f;
	return Grid * 1.05f + FloorTint * 0.18f;
}

UStaticMeshComponent* AWS2Arena::AddDisc(const FVector2D& Center, float Radius, const FLinearColor& Color, float Z)
{
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Root);
	Comp->RegisterComponent();
	AddInstanceComponent(Comp);
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(false);
	const float ScaleXY = Radius * 2.f / 100.f;
	Comp->SetRelativeScale3D(FVector(ScaleXY, ScaleXY, 0.02f));
	Comp->SetRelativeLocation(FVector(Center.X - Def.W * 0.5f, Center.Y - Def.H * 0.5f, Z));
	if (UMaterialInterface* BaseMat = LoadColorMaterial())
	{
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseMat, Comp);
		Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(Color.R, Color.G, Color.B, 0.55f));
		Comp->SetMaterial(0, Mid);
	}
	return Comp;
}

bool AWS2Arena::OverlapsAny(const FVector2D& Min, const FVector2D& Max, float Padding) const
{
	for (const FBlock& Block : Blocks)
	{
		if (Min.X < Block.Max.X + Padding && Max.X > Block.Min.X - Padding &&
			Min.Y < Block.Max.Y + Padding && Max.Y > Block.Min.Y - Padding)
		{
			return true;
		}
	}
	return false;
}

FVector2D AWS2Arena::ClampToBounds(const FVector2D& Pos, float Radius) const
{
	const float Margin = 70.f + Radius;
	return FVector2D(
		FMath::Clamp(Pos.X, Margin, Def.W - Margin),
		FMath::Clamp(Pos.Y, Margin, Def.H - Margin));
}

bool AWS2Arena::ResolveCircle(FVector2D& Pos, float Radius) const
{
	bool bMoved = false;
	const FVector2D Clamped = ClampToBounds(Pos, Radius);
	if (!Clamped.Equals(Pos, 0.01f))
	{
		Pos = Clamped;
		bMoved = true;
	}

	for (const FBlock& Block : Blocks)
	{
		if (Pos.X > Block.Min.X - Radius && Pos.X < Block.Max.X + Radius &&
			Pos.Y > Block.Min.Y - Radius && Pos.Y < Block.Max.Y + Radius)
		{
			const float Left = Pos.X - (Block.Min.X - Radius);
			const float Right = (Block.Max.X + Radius) - Pos.X;
			const float Bottom = Pos.Y - (Block.Min.Y - Radius);
			const float Top = (Block.Max.Y + Radius) - Pos.Y;
			const float MinPen = FMath::Min(FMath::Min(Left, Right), FMath::Min(Bottom, Top));

			if (MinPen == Left)
			{
				Pos.X = Block.Min.X - Radius;
			}
			else if (MinPen == Right)
			{
				Pos.X = Block.Max.X + Radius;
			}
			else if (MinPen == Bottom)
			{
				Pos.Y = Block.Min.Y - Radius;
			}
			else
			{
				Pos.Y = Block.Max.Y + Radius;
			}
			bMoved = true;
		}
	}

	return bMoved;
}

FVector2D AWS2Arena::GetRandomOpenPoint(FWS2Rng& Rng, float Radius) const
{
	for (int32 Try = 0; Try < 40; ++Try)
	{
		const FVector2D Candidate(Rng.Range(120.f, Def.W - 120.f), Rng.Range(120.f, Def.H - 120.f));
		FVector2D Resolved = Candidate;
		if (!ResolveCircle(Resolved, Radius) && FVector2D::Distance(Resolved, Candidate) < 1.f)
		{
			return Candidate;
		}
	}
	return GetCenter();
}

bool AWS2Arena::IsClearOfMovingWallTracks(const FVector2D& Position, double Radius) const
{
	for (const FMovingWall& Wall : MovingWalls)
	{
		const FVector2D Travel(FMath::Abs(Wall.Axis.X) * Wall.Amplitude + Radius,
			FMath::Abs(Wall.Axis.Y) * Wall.Amplitude + Radius);
		if (FBox2D(Wall.BaseMin - Travel, Wall.BaseMax + Travel).IsInside(Position))
		{
			return false;
		}
	}
	return true;
}

float AWS2Arena::GetPoisonDpsAt(const FVector2D& Pos) const
{
	float Dps = 0.f;
	for (const FPoisonPool& Pool : PoisonPools)
	{
		if (FVector2D::Distance(Pos, Pool.Center) <= Pool.Radius)
		{
			Dps = FMath::Max(Dps, Pool.Dps);
		}
	}
	return Dps;
}

float AWS2Arena::GetSpeedMultiplierAt(const FVector2D& Pos) const
{
	float Multiplier = 1.f;
	for (const FSpeedField& Field : SpeedFields)
	{
		if (FVector2D::Distance(Pos, Field.Center) <= Field.Radius)
		{
			Multiplier = FMath::Max(Multiplier, Field.Multiplier);
		}
	}
	return Multiplier;
}

FString AWS2Arena::GetModSummary() const
{
	return FString::Printf(TEXT("poison=%d speedFields=%d movingWalls=%d pools=%d fields=%d walls=%d"),
		Def.Poison, Def.SpeedField, Def.MovingWalls, PoisonPools.Num(), SpeedFields.Num(), MovingWalls.Num());
}

void AWS2Arena::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (MovingWalls.IsEmpty() || MovingWallPhase < 0.0 || GetWorld()->IsPaused())
	{
		return;
	}

	double PhaseTime = MovingWallPhase;
	if (HasAuthority())
	{
		MovingWallPhase += DeltaSeconds;
		PhaseTime = MovingWallPhase;
	}
	else
	{
		// Every snapshot anchors all walls to the actual simulated phase on the host.
		// Only predict briefly so a stalled connection cannot invent further movement.
		const double SinceSnapshot = GetWorld()->GetTimeSeconds() - MovingWallPhaseReceivedAt;
		PhaseTime += FMath::Clamp(SinceSnapshot, 0.0, MaxMovingWallPredictionSeconds);
	}
	ApplyMovingWallPhase(PhaseTime);
	TraceMovingWalls(PhaseTime);
	TraceParkCover(PhaseTime);
}

void AWS2Arena::TraceParkCover(double PhaseTime)
{
	static const FString Stem = []
	{
		FString Value;
		FParse::Value(FCommandLine::Get(), TEXT("ws2parkcovertrace="), Value);
		return Value;
	}();
	if (Stem.IsEmpty() || Def.Id != TEXT("warmerdamm") || GetNetMode() != NM_Standalone ||
		ParkCoverShotIndex >= 2 || PhaseTime < 3.0 * (ParkCoverShotIndex + 1) || FScreenshotRequest::IsScreenshotRequested())
	{
		return;
	}

	APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	if (!Pawn)
	{
		return;
	}
	int32 Width = 0;
	int32 Height = 0;
	Controller->GetViewportSize(Width, Height);
	if (Width <= 0 || Height <= 0)
	{
		return;
	}

	const TCHAR* Pose = ParkCoverShotIndex == 0 ? TEXT("early") : TEXT("late");
	++ParkCoverShotIndex;
	FVector Camera;
	FRotator CameraRotation;
	Controller->GetPlayerViewPoint(Camera, CameraRotation);
	const FVector PawnPosition = Pawn->GetActorLocation();
	WS2PackageTrace::Write(FString::Printf(
		TEXT("PARK COVER SHOT pose=%s phase=%.3f viewport=%dx%d pawn=(%.3f,%.3f) camera=(%.3f,%.3f,%.3f) moving=%d"),
		Pose, PhaseTime, Width, Height, PawnPosition.X, PawnPosition.Y, Camera.X, Camera.Y, Camera.Z, MovingWalls.Num()));

	for (int32 Index = 0; Index < MovingWalls.Num(); ++Index)
	{
		const FBlock& Block = Blocks[MovingWalls[Index].BlockIndex];
		const UStaticMeshComponent* Visual = Block.Visual;
		const UStaticMesh* Mesh = Visual ? Visual->GetStaticMesh() : nullptr;
		if (!Mesh)
		{
			continue;
		}
		const FBox WorldBox = Mesh->GetBoundingBox().TransformBy(Visual->GetComponentTransform());
		const FIntRect Roi = ProjectArenaMeshBounds(*Controller, WorldBox, FIntPoint(Width, Height));
		const FVector Size = WorldBox.GetSize();
		const FVector2D VisualCenter = WorldToArena(FVector2D(WorldBox.GetCenter()));
		const double MidX = (Block.Min.X + Block.Max.X) * 0.5;
		const double OutsideX = Block.Max.X + 12.0;
		const double BeforeY = Block.Min.Y - 12.0;
		const double AfterY = Block.Max.Y + 12.0;
		const TConstArrayView<FBlock> Cover(&Block, 1);
		WS2ProjectileCover::FHit Contact;
		WS2ProjectileCover::FHit Outside;
		const bool bContact = WS2ProjectileCover::FirstContact({MidX, BeforeY}, {MidX, AfterY}, 9.0, Cover, Contact) &&
			Contact.Point.Equals({MidX, Block.Min.Y}, 0.001) && Contact.Normal.Equals({0.0, -1.0}, 0.001);
		const bool bBypass = !WS2ProjectileCover::FirstContact({OutsideX, BeforeY}, {OutsideX, AfterY}, 9.0, Cover, Outside);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("PARK COVER WALL pose=%s wall=%d mesh=%s min=(%.3f,%.3f) max=(%.3f,%.3f) visual=(%.3f,%.3f) ")
			TEXT("width=%.3f depth=%.3f height=%.3f roi=%d,%d,%d,%d contact=%d bypass=%d"),
			Pose, Index, *Mesh->GetName(), Block.Min.X, Block.Min.Y, Block.Max.X, Block.Max.Y,
			VisualCenter.X, VisualCenter.Y, Size.X, Size.Y, Size.Z, Roi.Min.X, Roi.Min.Y, Roi.Max.X, Roi.Max.Y,
			bContact ? 1 : 0, bBypass ? 1 : 0));
	}
	if (TracePromenade())
	{
		TracePromenadeMeshes(*Controller, Pose, FIntPoint(Width, Height));
	}
	FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%s.png"), *Stem, Pose), true, false);
}

void AWS2Arena::TracePromenadeMeshes(const APlayerController& Controller, const TCHAR* Pose, FIntPoint Viewport) const
{
	for (int32 Index = 0; Index < BlockMeshes.Num(); ++Index)
	{
		const UStaticMeshComponent* Visual = BlockMeshes[Index];
		const UStaticMesh* Mesh = Visual ? Visual->GetStaticMesh() : nullptr;
		if (!Mesh)
		{
			continue;
		}
		const FString Name = Mesh->GetName();
		const bool bShelter = Name == TEXT("SM_Warmerdamm_Bandstand") || Name == TEXT("SM_Warmerdamm_ParkShelter");
		const bool bLantern = Name == TEXT("SM_Warmerdamm_Lamp") || Name == TEXT("SM_Warmerdamm_PromenadeLamp");
		if (!bShelter && !bLantern)
		{
			continue;
		}

		const FBlock* Block = bShelter ? Blocks.FindByPredicate(
			[Visual](const FBlock& Value) { return Value.Visual == Visual; }) : nullptr;
		const FBox Bounds = Mesh->GetBoundingBox().TransformBy(Visual->GetComponentTransform());
		const FIntRect Roi = ProjectArenaMeshBounds(Controller, Bounds, Viewport);
		const FVector Origin = Visual->GetComponentLocation();
		const FVector Size = Bounds.GetSize();
		const FVector2D Footprint = Block ? Block->Max - Block->Min : FVector2D::ZeroVector;
		const FVector2D Center = WorldToArena(FVector2D(Bounds.GetCenter()));
		const double AlignmentError = Block ? FVector2D::Distance(Center, (Block->Min + Block->Max) * 0.5) : 0.0;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("PARK PROMENADE PROP pose=%s slot=%d kind=%s mesh=%s origin=(%.3f,%.3f,%.3f) ")
			TEXT("meshSize=(%.3f,%.3f,%.3f) footprint=(%.3f,%.3f) skew=%.3f roi=%d,%d,%d,%d"),
			Pose, Index, bShelter ? TEXT("shelter") : TEXT("lantern"), *Name, Origin.X, Origin.Y, Origin.Z,
			Size.X, Size.Y, Size.Z, Footprint.X, Footprint.Y, AlignmentError, Roi.Min.X, Roi.Min.Y, Roi.Max.X, Roi.Max.Y));
	}
}

void AWS2Arena::TraceMovingWalls(double PhaseTime)
{
	static const bool bTrace = []
	{
		int32 Flag = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2wallsyncproof="), Flag) && Flag > 0;
	}();
	if (!bTrace)
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	if (Now < NextWallProofTime)
	{
		return;
	}
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return;
	}
	NextWallProofTime = Now + 0.1;
	const TCHAR* ProofRole = GetNetMode() == NM_Standalone ? TEXT("SOLO") : HasAuthority() ? TEXT("HOST") : TEXT("CLIENT");
	const double ServerTime = GameState->GetServerWorldTimeSeconds();
	for (int32 Index = 0; Index < MovingWalls.Num(); ++Index)
	{
		const FBlock& Block = Blocks[MovingWalls[Index].BlockIndex];
		if (Block.Visual)
		{
			const FVector2D Logical = (Block.Min + Block.Max) * 0.5;
			const FVector2D Visual = WorldToArena(FVector2D(Block.Visual->GetRelativeLocation()));
			const FString Line = FString::Printf(TEXT("WALL SYNC role=%s arena=%s wall=%d serverTime=%.3f phaseTime=%.3f logical=(%.3f,%.3f) visual=(%.3f,%.3f) monotonic=%.6f"),
				ProofRole, *Def.Id, Index, ServerTime, PhaseTime, Logical.X, Logical.Y, Visual.X, Visual.Y, Now);
			UE_LOG(LogWS2Arena, Display, TEXT("%s"), *Line);
			WS2PackageTrace::Write(Line);
		}
	}
}

void AWS2Arena::ResetForRun()
{
	ParkCoverShotIndex = 0;
	if (!MovingWalls.IsEmpty())
	{
		MovingWallPhase = 0.0;
		ApplyMovingWallPhase(MovingWallPhase);
		ForceNetUpdate();
	}
}

void AWS2Arena::ApplyMovingWallPhase(double PhaseTime)
{
	for (const FMovingWall& Wall : MovingWalls)
	{
		if (!Blocks.IsValidIndex(Wall.BlockIndex))
		{
			continue;
		}
		FBlock& Block = Blocks[Wall.BlockIndex];
		const FVector2D Offset = Wall.Axis * (FMath::Sin(PhaseTime * Wall.Speed + Wall.Phase) * Wall.Amplitude);
		Block.Min = Wall.BaseMin + Offset;
		Block.Max = Wall.BaseMax + Offset;
		if (Block.Visual)
		{
			Block.Visual->SetRelativeLocation(FVector(
				(Block.Min.X + Block.Max.X) * 0.5f - Def.W * 0.5f,
				(Block.Min.Y + Block.Max.Y) * 0.5f - Def.H * 0.5f,
				0.f));
		}
	}
}
