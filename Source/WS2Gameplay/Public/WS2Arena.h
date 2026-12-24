#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WS2Data.h"
#include "WS2Math.h"
#include "WS2Arena.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class APlayerController;
class AWS2Crowd;

/**
 * Runtime-built arena. Everything (floor, perimeter, blocks, cover, hazards) is
 * generated from the extracted arena data, so no hand-authored level is required.
 * Coordinates are local 2D: (0,0) top-left to (W,H) bottom-right.
 */
UCLASS()
class WS2GAMEPLAY_API AWS2Arena : public AActor
{
	GENERATED_BODY()

public:
	AWS2Arena();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void Configure(const WS2::FArenaDef& InDef);
	void EnableBrandmauerDressing() { bBrandmauer = true; }
	void ResetForRun();
	bool ResolveCircle(FVector2D& Pos, float Radius) const;
	FVector2D ClampToBounds(const FVector2D& Pos, float Radius) const;
	FVector2D GetRandomOpenPoint(FWS2Rng& Rng, float Radius) const;
	bool IsClearOfMovingWallTracks(const FVector2D& Position, double Radius) const;

	FVector2D GetExtent() const { return FVector2D(Def.W, Def.H); }
	FVector2D GetCenter() const { return FVector2D(Def.W * 0.5f, Def.H * 0.5f); }
	const WS2::FArenaDef& GetDef() const { return Def; }
	FString GetKitName() const { return KitName; }

	bool HasCitySightlineRoofs() const { return !CityRoofSightlines.IsEmpty(); }
	void UpdateCitySightlines(const FVector& View, TConstArrayView<FBox> Subjects, float DeltaSeconds);
	void TraceCitySightlineShot(const FVector& View, const FBox& Subject, uint32 Serial, const FString& Boss) const;

	FVector2D ArenaToWorld(const FVector2D& P) const { return FVector2D(P.X - Def.W * 0.5f, P.Y - Def.H * 0.5f); }
	FVector2D WorldToArena(const FVector2D& W) const { return FVector2D(W.X + Def.W * 0.5f, W.Y + Def.H * 0.5f); }

	/** Arena modifiers from the source data, actually sampled by the simulation. */
	float GetPoisonDpsAt(const FVector2D& Pos) const;
	/** Crush damage per second when a circle overlaps a moving wall block. */
	float GetMovingWallDpsAt(const FVector2D& Pos, float Radius) const;
	float GetSpeedMultiplierAt(const FVector2D& Pos) const;
	FString GetModSummary() const;

	struct FBlock
	{
		FVector2D Min = FVector2D::ZeroVector;
		FVector2D Max = FVector2D::ZeroVector;
		bool bCover = false;
		/** Extrusion above the floor; the follow camera uses it to block against walls and houses. */
		float Height = 0.f;
		int32 MovingWall = -1;
		UStaticMeshComponent* Visual = nullptr;
	};

	struct FPoisonPool
	{
		FVector2D Center = FVector2D::ZeroVector;
		float Radius = 180.f;
		float Dps = 4.f;
	};

	struct FSpeedField
	{
		FVector2D Center = FVector2D::ZeroVector;
		float Radius = 150.f;
		float Multiplier = 1.35f;
	};

	struct FMovingWall
	{
		int32 BlockIndex = INDEX_NONE;
		FVector2D BaseMin = FVector2D::ZeroVector;
		FVector2D BaseMax = FVector2D::ZeroVector;
		FVector2D Axis = FVector2D(1.f, 0.f);
		float Amplitude = 180.f;
		float Speed = 0.6f;
		float Phase = 0.f;
	};

	TArray<FBlock> Blocks;

private:
	friend struct FWS2ArenaAtmosphereTestAccess;

	struct FCityRoofSightline
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		FBox FullBounds {ForceInit};
		FVector FullScale = FVector::OneVector;
		int32 BlockIndex = INDEX_NONE;
		double OpenUntil = 0.0;
		float Open = 0.f;
	};

	TArray<FCityRoofSightline> CityRoofSightlines;
	/** Tall arena props that are lowered while they hide the local player or nearby enemies. */
	TArray<FCityRoofSightline> VisibilityOccluders;
	TWeakObjectPtr<AWS2Crowd> VisibilityCrowd;

	void RememberCityRoof(UStaticMeshComponent& Mesh, int32 BlockIndex);
	void RememberVisibilityOccluder(UStaticMeshComponent& Mesh, int32 BlockIndex);
	void UpdateVisibilityOccluders(float DeltaSeconds);
	void ApplyVisibilityOccluders(const FVector& View, TConstArrayView<FBox> Subjects, bool bValidView, float DeltaSeconds);
	void Build();
	void BuildOpenArenaLayout();
	void BuildKurparkLayout();
	void BuildStreetLayout();
	void BuildPromenadeLayout();
	void BuildRoomLayout();
	void BuildBossLayout();
	void AddArenaMods();
	void BuildAtmosphere();
	void AnimateAtmosphere(double Seconds);
	void BuildArenaMood();
	void AnimateArenaMood(double Seconds);
	void RegisterLivingDressing(UStaticMeshComponent& Component, const FString& Piece, bool bPaintedTree);
	UInstancedStaticMeshComponent* AddAmbientLayer(FName Name, UStaticMesh* Mesh, UMaterialInterface* Material,
		int32 SortPriority);
	TOptional<FVector2D> FindOpenRimZone(float& Radius, int32 Index) const;
	uint32 GetLayoutDigest() const;
	void TraceInnenstadtDressing(bool bAuthored, bool bGroundLoaded) const;
	void TraceOpenArena(bool bGroundLoaded) const;
	void AddBlock(const FVector2D& Min, const FVector2D& Max, bool bCover, float Height, const FString& Piece,
		float Yaw = 0.f);
	bool OverlapsAny(const FVector2D& Min, const FVector2D& Max, float Padding) const;

	UStaticMeshComponent* AddKit(const FString& Piece, const FVector2D& Center, const FVector2D& Size,
		float UniformScale, float Yaw, const FLinearColor& Tint, float TargetHeight = 0.f);
	bool ApplyOpenRimMaterials(UStaticMeshComponent& Component, const FString& Piece);
	void TraceOpenRimMaterials() const;
	UStaticMesh* LoadKitMesh(const FString& Piece);
	UStaticMeshComponent* AddDisc(const FVector2D& Center, float Radius, const FLinearColor& Color, float Z);

	/**
	 * "Einreissen der Brandmauer" dressing. Visual only: no collision, no spawn
	 * or wave changes. Called from Build() when the optional mod start is active.
	 */
	void BuildBrandmauerDressing();
	void AnimateBrandmauerDressing(double Seconds, float DeltaSeconds);
	UStaticMeshComponent* AddBrandmauerProp(const FString& Slug, const TCHAR* Fallback,
		const FVector2D& Center, float Scale, float Yaw, float Z, const FLinearColor& Tint);

	TArray<UStaticMeshComponent*> BrandmauerProps;
	TArray<UStaticMeshComponent*> LightWallPanels;
	TArray<FVector> LightWallBase;
	TArray<UStaticMeshComponent*> Banners;
	UInstancedStaticMeshComponent* BallotCards = nullptr;
	UInstancedStaticMeshComponent* Benches = nullptr;
	TArray<FString> BrandmauerLoadedMeshes;
	TArray<FString> BrandmauerFallbackProps;
	int32 BrandmauerEnemySkins = 0;
	double BrandmauerBreach = 0.0;
	void ApplyMovingWallPhase(double PhaseTime);
	void TraceMovingWalls(double PhaseTime);
	void TraceParkCover(double PhaseTime);
	void TracePromenadeMeshes(const APlayerController& Controller, const TCHAR* Pose, FIntPoint Viewport) const;
	FLinearColor PieceTint(const FString& Piece) const;

	TMap<FString, UStaticMesh*> KitMeshes;
	TMap<FString, int32> KitCounts;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UMaterialInstanceDynamic>> RimMaterialInstances;

	int32 RimPaintedMeshes = 0;
	int32 RimPaintedSlots = 0;
	int32 RimPaintedLamps = 0;
	int32 RimFallbackMeshes = 0;

	struct FFountain
	{
		FVector BasinCenter = FVector::ZeroVector;
		double BasinRadius = 0.0;
		double Nozzle = 0.0;
	};
	TArray<FFountain, TInlineAllocator<4>> Fountains;
	TArray<FTransform> SprayTransforms;
	TArray<FTransform> RippleTransforms;
	int32 SwayingTrees = 0;
	double NextAtmosphereUpdate = 0.0;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> WaterDrops;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> WaterRipples;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> RimClouds;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> CloudShadows;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> MoodMotes;

	TArray<FTransform> MoodTransforms;
	TArray<FVector> MoodAnchors;

	WS2::FArenaDef Def;
	FString KitName;
	bool bConfigured = false;
	double MovingWallPhaseReceivedAt = 0.0;
	double NextWallProofTime = 0.0;
	int32 ParkCoverShotIndex = 0;

	TArray<FPoisonPool> PoisonPools;
	TArray<FSpeedField> SpeedFields;
	TArray<FMovingWall> MovingWalls;

	UPROPERTY(Replicated)
	bool bLegacyArenaLayout = false;

	UPROPERTY(Replicated)
	bool bBrandmauer = false;

	UPROPERTY(ReplicatedUsing = OnRep_NetArenaId)
	FString NetArenaId;

	UFUNCTION()
	void OnRep_NetArenaId();

	UPROPERTY(ReplicatedUsing = OnRep_MovingWallPhase)
	double MovingWallPhase = -1.0;

	UFUNCTION()
	void OnRep_MovingWallPhase();

	UPROPERTY()
	USceneComponent* Root = nullptr;

	UPROPERTY()
	UStaticMeshComponent* Ground = nullptr;

	UPROPERTY()
	TArray<UStaticMeshComponent*> WallMeshes;

	UPROPERTY()
	TArray<UStaticMeshComponent*> BlockMeshes;

	UPROPERTY()
	TArray<UStaticMeshComponent*> HazardMeshes;
};
