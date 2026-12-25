#include "WS2Crowd.h"
#include "WS2ProofCompat.h"

#include "WS2CombatFeel.h"
#include "WS2EffectDensitySettings.h"
#include "WS2FlowFeel.h"
#include "WS2InterfaceStyle.h"
#include "WS2EnemyRoleMarker.h"
#include "WS2WaveRoles.h"
#include "WS2Dart.h"
#include "WS2WeaponVisualProfile.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "StaticMeshResources.h"
#include "Templates/UnrealTemplate.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2BossAbilities.h"
#include "WS2BossSignatures.h"
#include "WS2CharacterMotion.h"
#include "WS2EnemyNavigation.h"
#include "WS2BrandmauerFactions.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2HitMarkerPlacement.h"
#include "WS2Haptics.h"
#include "WS2ImpactAudio.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2ProjectileCover.h"
#include "WS2StatusGlyphs.h"
#include "WS2WaveCadence.h"
#include "WS2WeaponImpactPlacement.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Crowd, Log, All);

static TAutoConsoleVariable<int32> CVarNoVat(
	TEXT("ws2.NoVat"), 0, TEXT("Debug: zero the vertex-animation offsets (0=off, 1=on)."));
// Party badges on the field. The plates are flat on the floor so the top-down
// camera reads them, and one instanced layer per faction keeps the cost at four
// draw calls instead of one per body. Set 0 for a comparison run without marks.
static TAutoConsoleVariable<int32> CVarBrandmauerBadges(
	TEXT("ws2.BrandmauerBadges"), 1, TEXT("Brandmauer: party badge under every enemy (0=off, 1=on)."));
static TAutoConsoleVariable<float> CVarBrandmauerBadgeScale(
	TEXT("ws2.BrandmauerBadgeScale"), 1.f, TEXT("Brandmauer: badge size multiplier."));
// The top-down camera has its screen-up along world -X, so 90 puts the mark's
// long side on screen-right. Kept as a switch until a device shot confirms it.
static TAutoConsoleVariable<int32> CVarBrandmauerBadgeYaw(
	TEXT("ws2.BrandmauerBadgeYaw"), 90, TEXT("Brandmauer: badge yaw in degrees."));

namespace
{
	// Enemy status bits (mirrored in FWS2NetEnemy::StatusFlags).
	constexpr uint8 EnemyStatusPoison = 1u << 0;
	constexpr uint8 EnemyStatusBurn = 1u << 1;
	constexpr uint8 EnemyStatusSlow = 1u << 2;
	constexpr uint8 EnemyStatusMark = 1u << 3;
	constexpr uint8 EnemyStatusStun = 1u << 4;
	constexpr uint8 EnemyStatusBrittle = 1u << 5;

	uint8 EnemyStatusFlags(const AWS2Crowd::FEnemy& Enemy)
	{
		uint8 Flags = 0;
		if (Enemy.BurnTime > 0.f)
		{
			Flags |= Enemy.BurnStyle == EWS2WeaponStyle::Toxin ? EnemyStatusPoison : EnemyStatusBurn;
		}
		if (Enemy.SlowTime > 0.f)
		{
			Flags |= EnemyStatusSlow;
		}
		if (Enemy.AbilityMarkTime > 0.f)
		{
			Flags |= EnemyStatusMark;
		}
		if (Enemy.AbilityStunTime > 0.f || Enemy.ShockTime > 0.f)
		{
			Flags |= EnemyStatusStun;
		}
		if (Enemy.Bresche.BrittleTime > 0.f)
		{
			Flags |= EnemyStatusBrittle;
		}
		return Flags;
	}

	const TCHAR* SpawnTelegraphSourceName(EWS2SpawnTelegraphSource Source)
	{
		switch (Source)
		{
		case EWS2SpawnTelegraphSource::Summoner: return TEXT("summoner");
		case EWS2SpawnTelegraphSource::BossAdd: return TEXT("bossadd");
		case EWS2SpawnTelegraphSource::WaveBeatCatchUp: return TEXT("wavecatchup");
		default: return TEXT("wave");
		}
	}

	int64 SaturatingPickupSum(int64 Current, int64 Amount)
	{
		check(Current >= 0 && Amount >= 0);
		return Current > MAX_int64 - Amount ? MAX_int64 : Current + Amount;
	}

	constexpr float TankTurnRate = 240.f;
	// Measured 2026-12-06: 0.5 made a 6-damage starter hit deal 0 against 12 armor.
	constexpr float ArmorMitigationPerPoint = 0.30f;
	// No tier is neutralised: low-damage weapons keep this share of their hit.
	constexpr float ArmorMinDamageShare = 0.15f;

	bool TraceTankHeadingEnabled()
	{
		static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2tankheadingtrace"));
		return bTrace;
	}
	constexpr float HitFeedbackDuration = 0.14f;

	// Readability helper for dense waves, on by default since 1.1.62: 1 draws a
	// contact shadow inside the body footprint, 2 draws it wider so a dark rim
	// stays visible where bodies overlap, 0 restores the authored look without
	// a shadow (-ws2enemyshadow=0).
	int32 EnemyShadowMode()
	{
		static const int32 Mode = []
		{
			int32 Value = 1;
			FParse::Value(FCommandLine::Get(), TEXT("ws2enemyshadow="), Value);
			return FMath::Clamp(Value, 0, 2);
		}();
		return Mode;
	}
	constexpr double HitFeedbackFaceHeight = 215.0;
	constexpr double HitFeedbackDepth = 3.0;
	constexpr float HitFeedbackReferenceHeight = 720.f;
	constexpr float CriticalFlashOffset = 0.15f;
	constexpr float CriticalFlashSpan = 0.06f;
	constexpr double EnemyShotCueHeight = 130.0;
	constexpr double LegacyEnemyShotHeight = 38.0;
	constexpr double EnemyShotMinCameraHeight = EnemyShotCueHeight + 32.0;
	constexpr double LegacyPickupBaseHeight = 18.0;
	constexpr double LegacyPickupTopHeight = 24.0;
	constexpr double PickupCueHeight = 74.0;
	constexpr double PickupMeshHeight = 2.5;
	constexpr int32 RichPickupAmount = 4;
	// The broken crate gives every enemy in the radius its full damage, but only
	// the four nearest show a contact spark.
	constexpr int32 CrateContactLimit = 4;
	constexpr double AbilityDisplacementStep = 18.0;
	constexpr double AbilityPullSpace = 36.0;
	// A slow of 0.45 is the old universal 55 % slow. Weapon data can now set
	// stronger or weaker values; abilities keep this default.
	constexpr float DefaultSlowStrength = 0.45f;
	constexpr float MaxSlowStrength = 0.85f;
	constexpr float BounceSearchRange = 360.f;
	constexpr float BounceDamageFalloff = 0.55f;

	void ApplyEnemySlow(AWS2Crowd::FEnemy& Enemy, float Seconds, float Strength)
	{
		if (Seconds <= 0.f || !Enemy.bAlive)
		{
			return;
		}
		const float NewStrength = FMath::Clamp(Strength > 0.f ? Strength : DefaultSlowStrength, 0.02f, MaxSlowStrength);
		bool bApplied = false;
		if (Enemy.SlowTime <= 0.f || NewStrength > Enemy.SlowStrength + UE_KINDA_SMALL_NUMBER)
		{
			Enemy.SlowStrength = NewStrength;
			Enemy.SlowTime = FMath::Max(Enemy.SlowTime, Seconds);
			bApplied = true;
		}
		else if (FMath::IsNearlyEqual(NewStrength, Enemy.SlowStrength, UE_KINDA_SMALL_NUMBER))
		{
			Enemy.SlowTime = FMath::Max(Enemy.SlowTime, Seconds);
			bApplied = true;
		}
		static const bool bTraceSlow = FParse::Param(FCommandLine::Get(), TEXT("ws2slowtrace"));
		static int32 SlowTraceCount = 0;
		if (bTraceSlow && SlowTraceCount < 240)
		{
			++SlowTraceCount;
			const float Active = Enemy.SlowStrength > 0.f ? Enemy.SlowStrength : DefaultSlowStrength;
			WS2PackageTrace::Write(FString::Printf(
				TEXT("WEAPON SLOW APPLY requested=%.3f active=%.3f factor=%.3f seconds=%.2f applied=%d"),
				NewStrength, Active, 1.f - FMath::Clamp(Active, 0.f, MaxSlowStrength), Seconds, bApplied ? 1 : 0));
		}
	}

	void ApplyEnemyAbilityStun(AWS2Crowd::FEnemy& Enemy, float Duration)
	{
		// Briefly interrupt a boss without allowing long crowd-control locks.
		const float EffectiveDuration = Enemy.bBoss ? FMath::Min(Duration, 0.4f) : Duration;
		Enemy.AbilityStunTime = FMath::Max(Enemy.AbilityStunTime, EffectiveDuration);
	}

	constexpr double CueProjectionScale(double CameraHeight, double LayerHeight, double ReferenceHeight)
	{
		return (CameraHeight - LayerHeight) / (CameraHeight - ReferenceHeight);
	}

	bool UseLegacyHitFeedback()
	{
		static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyhitfeedback"));
		return bLegacy;
	}

	bool UseDirectionalNormalHit()
	{
		static const bool bLegacyShape = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyhitglyph"));
		return !bLegacyShape && !UseLegacyHitFeedback();
	}

	bool TraceImpactProof()
	{
		static const bool bProof = []
		{
			int32 Value = 0;
			return WS2_PROOF_VALUE("ws2impactproof=", Value) && Value > 0;
		}();
		return bProof;
	}

	bool UseLegacyEnemyVisualScale()
	{
		static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyenemyscale"));
		return bLegacy;
	}

	float NormalEnemyVisualRadius(float CollisionRadius, bool bLegacy)
	{
		if (bLegacy)
		{
			return FMath::Max(CollisionRadius * 2.f, 30.f);
		}

		// Keep the authored outline readable at the far camera height while
		// reserving most of the gap between physical neighbors for gameplay.
		return FMath::Max(CollisionRadius * 1.58f, 18.f);
	}

	constexpr EWS2ImpactFeedback GetImpactFeedback(float Applied, bool bCrit)
	{
		if (Applied <= 0.f)
		{
			return EWS2ImpactFeedback::Blocked;
		}
		return bCrit ? EWS2ImpactFeedback::Critical : EWS2ImpactFeedback::Normal;
	}

	float EncodeHitFeedback(EWS2ImpactFeedback Feedback, float Time)
	{
		if (Time <= 0.f)
		{
			return 0.f;
		}

		// Legacy hosts send 0..0.14 s. Keep that range for normal hits so mixed
		// builds retain a bounded body pulse without changing the network layout.
		if (Feedback == EWS2ImpactFeedback::Blocked)
		{
			return -Time;
		}
		if (Feedback == EWS2ImpactFeedback::Critical)
		{
			return CriticalFlashOffset + CriticalFlashSpan * Time / HitFeedbackDuration;
		}
		return Time;
	}

	struct FDecodedHitFeedback
	{
		EWS2ImpactFeedback Kind = EWS2ImpactFeedback::None;
		float Strength = 0.f;
	};

	FDecodedHitFeedback DecodeHitFeedback(float Flash)
	{
		if (Flash < 0.f)
		{
			return { EWS2ImpactFeedback::Blocked, FMath::Min(-Flash / HitFeedbackDuration, 1.f) };
		}
		if (Flash >= CriticalFlashOffset)
		{
			return { EWS2ImpactFeedback::Critical, FMath::Min((Flash - CriticalFlashOffset) / CriticalFlashSpan, 1.f) };
		}
		if (Flash > 0.f)
		{
			return { EWS2ImpactFeedback::Normal, FMath::Min(Flash / HitFeedbackDuration, 1.f) };
		}
		return {};
	}

	FLinearColor CrowdHex(const FString& Hex, const FLinearColor& Fallback)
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

	UMaterialInterface* CrowdColorMaterial()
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

	enum class EThermalSurface : uint8 { Body, Trim, Fittings, Crown, Unknown };

	EThermalSurface ThermalSurfaceFromSlot(const FString& Name)
	{
		// The FBX LODs append suffixes to the same four authored slots.
		if (Name.StartsWith(TEXT("enemy_body"), ESearchCase::IgnoreCase)) return EThermalSurface::Body;
		if (Name.StartsWith(TEXT("boss_trim"), ESearchCase::IgnoreCase)) return EThermalSurface::Trim;
		if (Name.StartsWith(TEXT("enemy_glow"), ESearchCase::IgnoreCase)) return EThermalSurface::Fittings;
		if (Name.StartsWith(TEXT("boss_core"), ESearchCase::IgnoreCase)) return EThermalSurface::Crown;
		return EThermalSurface::Unknown;
	}

	UMaterialInterface* ApplyThermalBossSurface(UInstancedStaticMeshComponent& Mesh)
	{
#if !UE_BUILD_SHIPPING
		static const bool bUseLegacyThermalBoss = FParse::Param(FCommandLine::Get(), TEXT("ws2legacythermalboss"));
		if (bUseLegacyThermalBoss) return nullptr;
#endif
		if (!Mesh.GetStaticMesh()) return nullptr;
		const TArray<FStaticMaterial>& Slots = Mesh.GetStaticMesh()->GetStaticMaterials();
		if (Slots.IsEmpty()) return nullptr;
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), nullptr, LOAD_NoWarn);
		FLinearColor DefaultColor;
		if (!Base || !Base->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes)
			|| !Base->GetShadingModels().HasShadingModel(MSM_DefaultLit)
			|| !Base->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), DefaultColor)) return nullptr;

		// Shader and mesh sections already ship with the project. Reuse one skin
		// per surface across the existing sections without adding another pass.
		const FColor Palette[] = {
			FColor(89, 116, 130), FColor(41, 54, 64), FColor(176, 111, 69), FColor(237, 170, 85)
		};
		static_assert(UE_ARRAY_COUNT(Palette) == static_cast<int32>(EThermalSurface::Unknown));
		UMaterialInstanceDynamic* Materials[UE_ARRAY_COUNT(Palette)] = {};
		for (int32 Slot = 0; Slot < Slots.Num(); ++Slot)
		{
			EThermalSurface Surface = ThermalSurfaceFromSlot(Slots[Slot].MaterialSlotName.ToString());
			if (Surface == EThermalSurface::Unknown) Surface = ThermalSurfaceFromSlot(Slots[Slot].ImportedMaterialSlotName.ToString());
			if (Surface == EThermalSurface::Unknown) Surface = EThermalSurface::Body;
			const int32 Index = static_cast<int32>(Surface);
			UMaterialInstanceDynamic*& Material = Materials[Index];
			if (!Material)
			{
				Material = UMaterialInstanceDynamic::Create(Base, &Mesh);
				if (!Material) return nullptr;
				Material->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Palette[Index]));
				Material->SetScalarParameterValue(TEXT("Roughness"), 0.63f);
			}
			Mesh.SetMaterial(Slot, Material);
		}
		return Base;
	}

	UMaterialInterface* BossSurfaceMaterial()
	{
		static TWeakObjectPtr<UMaterialInterface> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UMaterialInterface>(nullptr,
				TEXT("/Game/Art/Bosses/M_WS2BossSurface.M_WS2BossSurface"), nullptr, LOAD_NoWarn);
		}
		return Cached.Get();
	}

	UTexture2D* LoadBossSurfaceTexture(const FString& AssetKey, const TCHAR* Suffix)
	{
		// AssetKey is SM_Boss_<Name>; the painted texture sits next to it.
		FString Boss = AssetKey;
		Boss.RemoveFromStart(TEXT("SM_Boss_"));
		const FString Name = FString::Printf(TEXT("T_Boss_%s_%s"), *Boss, Suffix);
		const FString Path = FString::Printf(TEXT("/Game/Art/Bosses/Textures/%s.%s"), *Name, *Name);
		return LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn);
	}

	UMaterialInterface* VatMaterial()
	{
		static TWeakObjectPtr<UMaterialInterface> Cached;
		if (!Cached.IsValid())
		{
			UMaterialInterface* Found = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2VAT.M_WS2VAT"));
			Cached = Found;
		}
		return Cached.Get();
	}

	UMaterialInterface* FacingVatMaterial()
	{
		static TWeakObjectPtr<UMaterialInterface> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2CrowdVAT.M_WS2CrowdVAT"));
		}
		return Cached.Get();
	}

	FString TitleCase(const FString& Id)
	{
		FString Result;
		bool bUpper = true;
		for (const TCHAR Ch : Id)
		{
			if (Ch == TEXT('_') || Ch == TEXT('-') || Ch == TEXT(' '))
			{
				bUpper = true;
				continue;
			}
			Result.AppendChar(bUpper ? FChar::ToUpper(Ch) : Ch);
			bUpper = false;
		}
		return Result;
	}

	UTexture* LoadEnemyVatAtlas(const FString& AssetKey)
	{
		return LoadObject<UTexture>(nullptr,
			*FString::Printf(TEXT("/Game/Art/VAT/%s_VAT.%s_VAT"), *AssetKey, *AssetKey));
	}

	UStaticMesh* LoadPairedEnemyVat(const FString& Key, UMaterialInterface* Material,
		FString& OutAssetKey, UTexture*& OutAtlas)
	{
		const WS2::FVatInfo* Vat = WS2::FDatabase::Get().FindVat(Key);
		if (!Vat || Vat->Frames <= 1 || Vat->AtlasWidth <= 0 || !FMath::IsFinite(Vat->Fps)
			|| Vat->Fps <= 0.f || Vat->Extent.ContainsNaN() || Vat->Extent.GetMin() <= 0.0 || !Material)
		{
			return nullptr;
		}
		UTexture2D* Atlas = Cast<UTexture2D>(LoadEnemyVatAtlas(Key));
		if (!Atlas)
		{
			return nullptr;
		}
#if WITH_EDITOR
		// A cold editor can still be building the platform texture on first load.
		const FIntPoint AtlasSize = Atlas->GetImportedSize();
#else
		const FIntPoint AtlasSize(Atlas->GetSizeX(), Atlas->GetSizeY());
#endif
		if (AtlasSize != FIntPoint(Vat->AtlasWidth, Vat->Frames))
		{
			return nullptr;
		}
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,
			*FString::Printf(TEXT("/Game/Art/Enemies/Slice/%s.%s"), *Key, *Key));
		if (Mesh)
		{
			OutAssetKey = Key;
			OutAtlas = Atlas;
		}
		return Mesh;
	}

	const TCHAR* FacingEnemyVariant(const FString& Id)
	{
		if (Id == TEXT("runner")) return TEXT("SM_RunnerFeral");
		if (Id == TEXT("walker")) return TEXT("SM_WalkerWeathered");
		if (Id == TEXT("swarm")) return TEXT("SM_SwarmBrood");
		if (Id == TEXT("shooter")) return TEXT("SM_ShooterLookout");
		if (Id == TEXT("healer")) return TEXT("SM_HealerMedic");
		if (Id == TEXT("spitter")) return TEXT("SM_SpitterReservoir");
		if (Id == TEXT("mortar")) return TEXT("SM_EnemyMortar");
		return nullptr;
	}

	uint8 QuantizeHealPose(double Now, double Until)
	{
		if (Now >= Until)
		{
			return 0;
		}
		const double Left = FMath::Min((Until - Now) / WS2EnemyHeal::Life, 1.0);
		return static_cast<uint8>(FMath::RoundToInt(FMath::Square(Left) * 255.0));
	}

	/** By default, each enemy row uses the asset named after its id. */
	FString EnemyAssetKey(const WS2::FEnemyDef& Def)
	{
		return TEXT("SM_") + TitleCase(Def.Id);
	}

	FString BossAssetKey(const WS2::FBossDef& Def)
	{
		return TEXT("SM_Boss_") + TitleCase(Def.Id);
	}

	FString ShapeFallback(const FString& Shape)
	{
		if (Shape == TEXT("dot")) return TEXT("SM_Swarm");
		if (Shape == TEXT("tri") || Shape == TEXT("prism")) return TEXT("SM_Runner");
		if (Shape == TEXT("brick") || Shape == TEXT("box")) return TEXT("SM_Tank");
		return TEXT("SM_Walker");
	}
}

AWS2Crowd::AWS2Crowd()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f / WS2SnapshotMotion::SnapshotInterval);
	SetMinNetUpdateFrequency(10.f);
	SetNetCullDistanceSquared(1.0e12f);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Rng = FWS2Rng(0x51EDC0DEull);
}

void AWS2Crowd::BeginPlay()
{
	Super::BeginPlay();
	Enemies.Reserve(2048);

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	SpawnCounts.Init(0, Db.NumEnemies());
	KillCounts.Init(0, Db.NumEnemies());

	// Build every archetype component up front: registering an instanced mesh while
	// the match is already running is what used to end the process mid-wave.
	for (int32 Index = 0; Index < Db.NumEnemies(); ++Index)
	{
		EnsureEnemyMesh(Index);
	}
	for (int32 Index = 0; Index < Db.Bosses.Num(); ++Index)
	{
		EnsureBossMesh(Index);
	}
	// Effect/pickup components are deliberately created before the first frame:
	// lazily registering one on the first kill produced a 30 ms hitch that polluted
	// the minimum even though the steady-state frame rate was fine.
	EnsureEnemyShotMeshes();
	EnsurePickupMesh();
	InitHitFeedbackMeshes();
	InitDangerMeshes();
	if (EnemyShadowMode() > 0)
	{
		// Register the shadow layer before the first frame: lazily registering
		// it on the first spawned enemy would cost one visible hitch.
		EnsureEnemyShadowMesh();
	}
	InitBossSignatureMeshes();
	InitWeaponUpgradeMeshes();
	InitCoopSignalMeshes();
	LoadWeaponRenderAssets();
	InitEnemyDefeatMeshes();
	WS2Audio::PrimeCue(GetWorld(), WS2Audio::ESfx::BossDownStone);
	WS2Audio::PrimeCue(GetWorld(), WS2Audio::ESfx::BossDownMetal);
	WS2Audio::PrimeCue(GetWorld(), WS2Audio::ESfx::CoverRicochet);
	WS2Audio::PrimeCue(GetWorld(), WS2Audio::ESfx::CoverSplash);
	WS2Audio::PrimeCue(GetWorld(), WS2Audio::ESfx::HitHeavy);
	WS2Audio::PrimeCue(GetWorld(), WS2Audio::ESfx::HitMelee);
	WS2Audio::PrimeCue(GetWorld(), WS2Audio::ESfx::HitElectric);
	WS2Audio::PrimeCue(GetWorld(), WS2Audio::ESfx::CrateBreak);
	bTraceHitFeedback = FParse::Param(FCommandLine::Get(), TEXT("ws2hitfeedbacktrace"));
	FParse::Value(FCommandLine::Get(), TEXT("ws2hitfeedbackshots="), HitFeedbackShotStem);
	FParse::Value(FCommandLine::Get(), TEXT("ws2enemyvisualshots="), EnemyVisualShotStem);
	UE_LOG(LogWS2Crowd, Display, TEXT("Crowd ready: %d enemy archetypes, %d bosses, %d weapons enemyVisualScale=%s"),
		Db.NumEnemies(), Db.Bosses.Num(), Db.Weapons.Num(), UseLegacyEnemyVisualScale() ? TEXT("legacy") : TEXT("collision"));
	if (!HasAuthority())
	{
		bClientEnemySnapshotPending = true;
		OnRep_NetProjectiles();
		OnRep_NetGroundObjects();
	}
}

void AWS2Crowd::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AWS2Crowd, bBrandmauer, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AWS2Crowd, bBrandmauerSkins, COND_InitialOnly);
	DOREPLIFETIME(AWS2Crowd, NetEnemies);
	DOREPLIFETIME(AWS2Crowd, NetProjectiles);
	DOREPLIFETIME(AWS2Crowd, NetWeaponFx);
	DOREPLIFETIME(AWS2Crowd, NetShots);
	DOREPLIFETIME(AWS2Crowd, NetPickups);
	DOREPLIFETIME(AWS2Crowd, NetAliveCount);
	DOREPLIFETIME(AWS2Crowd, MeleeCues);
	DOREPLIFETIME(AWS2Crowd, ShooterCues);
	DOREPLIFETIME(AWS2Crowd, MortarCues);
	DOREPLIFETIME(AWS2Crowd, DangerCues);
	DOREPLIFETIME(AWS2Crowd, BossSignatureCues);
	DOREPLIFETIME(AWS2Crowd, WeaponUpgradeCues);
	DOREPLIFETIME(AWS2Crowd, CoopSignalCues);
	DOREPLIFETIME(AWS2Crowd, HealCues);
	DOREPLIFETIME(AWS2Crowd, BossDefeatCue);
}

void AWS2Crowd::Init(AWS2Arena* InArena, AWS2PlayerPawn* InPlayer, AWS2GameMode* InGameMode)
{
	Arena = InArena;
	GameMode = InGameMode;
	Players.Reset();
	AddPlayer(InPlayer);
	Enemies.Reserve(2048);
	EnemyNavigation.Reset();
	if (HasAuthority() && !FParse::Param(FCommandLine::Get(), TEXT("ws2legacyenemynav")))
	{
		EnemyNavigation = MakeShared<FWS2EnemyNavigation>();
	}
}

void AWS2Crowd::AddPlayer(AWS2PlayerPawn* InPlayer)
{
	if (!InPlayer)
	{
		return;
	}
	Players.AddUnique(InPlayer);
	if (!Player)
	{
		Player = InPlayer;
	}
}

void AWS2Crowd::RemovePlayer(AWS2PlayerPawn* InPlayer)
{
	RemoveLaserOrbitFx(InPlayer);
	LaserOrbitStates.RemoveAll([InPlayer](const FLaserOrbitState& State)
	{
		return State.Owner.Get() == InPlayer;
	});
	ForgetExpiredPickupOwner(InPlayer);
	Players.Remove(InPlayer);
	for (FEnemy& Enemy : Enemies)
	{
		if (Enemy.MeleeTarget.Get() == InPlayer)
		{
			CancelEnemyMelee(Enemy, TEXT("target"));
		}
		if (Enemy.ShooterTarget.Get() == InPlayer)
		{
			CancelEnemyShooter(Enemy, TEXT("target"));
		}
	}
	MeleeCadences.Remove(TWeakObjectPtr<AWS2PlayerPawn>(InPlayer));
	ShooterCadences.Remove(TWeakObjectPtr<AWS2PlayerPawn>(InPlayer));
	BossVolleyNextHitAt.Remove(TWeakObjectPtr<AWS2PlayerPawn>(InPlayer));
	if (Player == InPlayer)
	{
		Player = Players.Num() > 0 ? Players[0] : nullptr;
	}
}

void AWS2Crowd::PrunePlayers()
{
	const int32 Before = Players.Num();
	Players.RemoveAll([](AWS2PlayerPawn* Candidate) { return !IsValid(Candidate); });
	const auto PruneCadences = [](auto& Cadences)
	{
		for (auto It = Cadences.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() && It.Value().Pending == 0)
			{
				It.RemoveCurrent();
			}
		}
	};
	PruneCadences(MeleeCadences);
	PruneCadences(ShooterCadences);
	for (auto It = BossVolleyNextHitAt.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}
	if (!IsValid(Player))
	{
		Player = Players.Num() > 0 ? Players[0] : nullptr;
	}
	if (Players.Num() != Before)
	{
		UE_LOG(LogWS2Crowd, Display, TEXT("pruned player roster %d -> %d"), Before, Players.Num());
	}
}

AWS2PlayerPawn* AWS2Crowd::NearestPlayer(const FVector2D& From) const
{
	AWS2PlayerPawn* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (AWS2PlayerPawn* Candidate : Players)
	{
		if (!IsValid(Candidate))
		{
			continue;
		}
		const float DistSq = FVector2D::DistSquared(From, Candidate->GetArenaPos());
		const float Bias = Candidate->bDown ? 1.0e12f : 0.f;
		if (DistSq + Bias < BestDistSq)
		{
			BestDistSq = DistSq + Bias;
			Best = Candidate;
		}
	}
	return Best;
}

UStaticMesh* AWS2Crowd::LoadEnemyArchetype(const WS2::FEnemyDef& Def, FString& OutAssetKey) const
{
	OutAssetKey = EnemyAssetKey(Def);
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,
		*FString::Printf(TEXT("/Game/Art/Enemies/Slice/%s.%s"), *OutAssetKey, *OutAssetKey));
	if (!Mesh)
	{
		Mesh = LoadObject<UStaticMesh>(nullptr,
			*FString::Printf(TEXT("/Game/Art/Enemies/%s.%s"), *OutAssetKey, *OutAssetKey));
	}
	if (!Mesh)
	{
		const FString Fallback = ShapeFallback(Def.Shape);
		Mesh = LoadObject<UStaticMesh>(nullptr,
			*FString::Printf(TEXT("/Game/Art/Enemies/Slice/%s.%s"), *Fallback, *Fallback));
		UE_LOG(LogWS2Crowd, Warning, TEXT("missing archetype %s (%s), using %s"), *OutAssetKey, *Def.Id, *Fallback);
	}
	if (!Mesh)
	{
		Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	}
	return Mesh;
}

UInstancedStaticMeshComponent* AWS2Crowd::EnsureEnemyMesh(int32 DefIndex)
{
	if (const int32* Existing = DefToMesh.Find(DefIndex))
	{
		return EnemyMeshes[*Existing];
	}

	const WS2::FEnemyDef& Def = WS2::FDatabase::Get().EnemyByIndex(DefIndex);
	const bool bTank = Def.Id == TEXT("tank");
	const bool bSwarm = Def.Id == TEXT("swarm");
	const bool bShooter = Def.Id == TEXT("shooter");
	const bool bHealer = Def.Id == TEXT("healer");
	const bool bSpitterArt = Def.Id == TEXT("spitter");
	const bool bMortarArt = Def.Id == TEXT("mortar");
	if (bTank)
	{
		TankMeshDefIndex = DefIndex;
	}
	if (bHealer)
	{
		HealerMeshDefIndex = DefIndex;
	}
	if (bMortarArt)
	{
		MortarMeshDefIndex = DefIndex;
	}
	const bool bLegacyTank = bTank && FParse::Param(FCommandLine::Get(), TEXT("ws2legacytank"));
	static const bool bLegacyTankPaint = FParse::Param(FCommandLine::Get(), TEXT("ws2legacytankpaint"));
	static const bool bLegacyInfantry = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyinfantry"));
	static const bool bLegacySwarm = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyswarm"));
	static const bool bLegacyShooterArt = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyshooterart"));
	static const bool bLegacyHealerArt = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyhealerart"));
	static const bool bLegacyRangedArt = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyrangedart"));
	const bool bLegacyFacing = bHealer ? bLegacyHealerArt : bShooter ? bLegacyShooterArt
		: bSwarm ? bLegacySwarm : (bSpitterArt || bMortarArt) ? bLegacyRangedArt : bLegacyInfantry;
	const TCHAR* FacingVariant = FacingEnemyVariant(Def.Id);
	FString AssetKey;
	UTexture* Atlas = nullptr;
	UMaterialInterface* Base = VatMaterial();
	UStaticMesh* Saucer = bShooter && !bLegacyShooterArt
		? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Invasion/SM_InvaderSaucer.SM_InvaderSaucer")) : nullptr;
	if (Saucer)
	{
		SaucerMeshDefIndex = DefIndex;
	}
	UMaterialInterface* FacingBase = !Saucer && FacingVariant && !bLegacyFacing ? FacingVatMaterial() : nullptr;
	UStaticMesh* Archetype = Saucer;
	if (FacingBase)
	{
		Archetype = LoadPairedEnemyVat(FacingVariant, FacingBase, AssetKey, Atlas);
	}
	const bool bFacingAuthored = FacingBase && Archetype;
	bool bPaintedTank = false;
	if (bTank && !bLegacyTank)
	{
		if (!bLegacyTankPaint)
		{
			UMaterialInterface* TankPaint = FacingVatMaterial();
			Archetype = LoadPairedEnemyVat(TEXT("SM_TankFieldArmor"), TankPaint, AssetKey, Atlas);
			if (Archetype)
			{
				Base = TankPaint;
				bPaintedTank = true;
			}
		}
		if (!Archetype)
		{
			Archetype = LoadPairedEnemyVat(TEXT("SM_TankArmored"), Base, AssetKey, Atlas);
		}
	}
	const bool bArmoredTank = bTank && Archetype != nullptr;
	static const bool bLegacyTankHeading = FParse::Param(FCommandLine::Get(), TEXT("ws2legacytankheading"));
	if (bPaintedTank && !bLegacyTankHeading)
	{
		FacingEnemyMeshes.Add(DefIndex);
	}
	if (Saucer)
	{
		FacingEnemyMeshes.Add(DefIndex);
	}
	if (bFacingAuthored)
	{
		Base = FacingBase;
		FacingEnemyMeshes.Add(DefIndex);
	}
	if (!Archetype)
	{
		Archetype = LoadEnemyArchetype(Def, AssetKey);
	}

	// Mod machine skins (opt-in, -ws2brandmauerskins=1): the fiction's slate
	// runner, brass shield automaton and floating light core replace a few
	// silhouettes. Only the mesh and its flat colour change; hitboxes, speed,
	// AI and waves keep using the shipping enemy definition untouched.
	bool bModSkin = false;
	FLinearColor ModSkinTint(0.72f, 0.58f, 0.34f);
	if (bBrandmauerSkins)
	{
		const TCHAR* SkinSlug = bTank ? nullptr
			: Def.Id == TEXT("swarm") ? TEXT("splitter_runner")
			: Def.Id == TEXT("healer") ? TEXT("light_core") : nullptr;
		if (SkinSlug)
		{
			UStaticMesh* Skin = LoadObject<UStaticMesh>(nullptr,
				*FString::Printf(TEXT("/Game/Art/Brandmauer/%s/StaticMeshes/%s.%s"), SkinSlug, SkinSlug, SkinSlug));
			if (!Skin)
			{
				Skin = LoadObject<UStaticMesh>(nullptr,
					*FString::Printf(TEXT("/Game/Art/Brandmauer/%s.%s"), SkinSlug, SkinSlug));
			}
			if (Skin)
			{
				Archetype = Skin;
				Base = nullptr;
				FacingEnemyMeshes.Remove(DefIndex);
				HealerMeshDefIndex = INDEX_NONE;
				bModSkin = true;
				ModSkinTint = WS2BrandmauerFactions::EnemyTint(Def.Id);
			}
		}

		if (Def.Id == TEXT("tank"))
		{
			UStaticMesh* Shield = LoadObject<UStaticMesh>(nullptr,
				TEXT("/Game/Art/Brandmauer/shield_automaton/StaticMeshes/shield_automaton.shield_automaton"));
			if (!Shield)
			{
				Shield = LoadObject<UStaticMesh>(nullptr,
					TEXT("/Game/Art/Brandmauer/shield_automaton.shield_automaton"));
			}
			if (Shield)
			{
				Archetype = Shield;
				Base = nullptr;
				FacingEnemyMeshes.Remove(DefIndex);
				TankMeshDefIndex = INDEX_NONE;
				bModSkin = true;
				ModSkinTint = WS2BrandmauerFactions::EnemyTint(Def.Id);
			}
		}
	}

	// Waechter (sentinel): the shipped eye body read as one more salmon sphere
	// inside a dense wave, so the sentinel gets an authored flat hull instead of
	// the generic eye. Only the visual changes - collision, armour and the beam
	// keep using Def untouched. The three authored slots are tinted below in the
	// order the hull was built with (Tools/build_sentinel_shell.py): hull, trim,
	// lens. A missing asset falls back to the previous body, so an uncooked build
	// still renders something readable.
	UStaticMesh* SentinelHull = Def.AI == TEXT("sentinel")
		? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Enemies/SM_SentinelShell.SM_SentinelShell"))
		: nullptr;
	if (SentinelHull)
	{
		Archetype = SentinelHull;
		Base = nullptr;
		FacingEnemyMeshes.Remove(DefIndex);
		SentinelHullDefs.Add(DefIndex);
	}

	UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(this);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetupAttachment(Root);
	AddInstanceComponent(Mesh);

	Mesh->SetStaticMesh(Archetype);
	// One atlas per archetype, baked on LOD0's vertex order: force LOD0 or the
	// cheaper LODs would sample columns that do not exist.
	// Mod skins are single-LOD imports; forcing a cheaper LOD would blank them.
	Mesh->SetForcedLodModel(bModSkin ? 0 : 1);

	const FBoxSphereBounds ArchetypeBounds = Archetype->GetBounds();
	const float MeshRadius = FMath::Max(ArchetypeBounds.BoxExtent.X, ArchetypeBounds.BoxExtent.Y);
	const float VisualRadius = Saucer ? 35.f : NormalEnemyVisualRadius(Def.Radius, UseLegacyEnemyVisualScale());
	float Scale = FMath::Clamp(VisualRadius / FMath::Max(1.f, MeshRadius), 0.02f, 20.f);
	if (bModSkin)
	{
		// The machine skins are flatter than the soldiers they replace, so a
		// small visual lift keeps them readable at the arena camera distance.
		// Collision, AI and wave budgets still use Def.Radius untouched.
		Scale *= 1.35f;
		UE_LOG(LogWS2Crowd, Display, TEXT("BRANDMAUER SKIN id=%s mesh=%s tint=(%.2f,%.2f,%.2f)"),
			*Def.Id, *GetPathNameSafe(Archetype), ModSkinTint.R, ModSkinTint.G, ModSkinTint.B);
	}
	DefScale.Add(DefIndex, Scale);
	UE_LOG(LogWS2Crowd, Display, TEXT("ENEMY VISUAL id=%s collisionR=%.2f visualR=%.2f"),
		*Def.Id, Def.Radius, MeshRadius * Scale);
	if (SentinelHull)
	{
		const FString Hull = FString::Printf(
			TEXT("SENTINEL SHELL mesh=%s slots=%d scale=%.3f visualR=%.2f"),
			*GetPathNameSafe(SentinelHull), SentinelHull->GetStaticMaterials().Num(), Scale, MeshRadius * Scale);
		UE_LOG(LogWS2Crowd, Display, TEXT("%s"), *Hull);
		WS2PackageTrace::Write(Hull);
	}

	const WS2::FVatInfo* Vat = WS2::FDatabase::Get().FindVat(AssetKey);
	int32 FixedFrame = INDEX_NONE;
	if (Saucer)
	{
		WS2PackageTrace::Write(TEXT("INVASION SAUCER mesh=SM_InvaderSaucer"));
	}
	else if (Base)
	{
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, Mesh);
		if (!Atlas)
		{
			Atlas = LoadEnemyVatAtlas(AssetKey);
		}
		if (Atlas)
		{
			Mid->SetTextureParameterValue(TEXT("VAT"), Atlas);
		}
		else
		{
			// A missing atlas still gets a readable colour instead of a grey body.
			Mid->SetVectorParameterValue(TEXT("VATExtent"), FVector::ZeroVector);
		}
		FLinearColor Tint = CrowdHex(Def.Color, FLinearColor(0.9f, 0.3f, 0.35f)) * 0.65f;
		Tint.A = 1.f;
		if (bBrandmauer)
		{
			// Party-coloured machines: the four other parties form the horde's
			// factions. Only the colour changes; AI, hitboxes and waves stay
			// exactly as they are. Authored atlas bodies get a lighter wash so
			// their detail survives the party tint.
			Tint = WS2BrandmauerFactions::EnemyTint(Def.Id);
		}
		const FLinearColor AppliedTint = bFacingAuthored || bPaintedTank
			? (bBrandmauer ? FMath::Lerp(FLinearColor::White, Tint, 0.55f) : FLinearColor::White)
			: Tint;
		Mid->SetVectorParameterValue(TEXT("Color"), AppliedTint);
		const bool bNoVat = CVarNoVat.GetValueOnGameThread() > 0 || (bTank && !Atlas);
		FVector Extent = Vat ? Vat->Extent : FVector(20.f, 20.f, 20.f);
		// The flat tank material needs pre-scaled offsets. The painted material
		// applies the instance transform, including the scale, to the same atlas.
		if (bArmoredTank && !bPaintedTank)
		{
			Extent *= Scale;
		}
		Mid->SetVectorParameterValue(TEXT("VATExtent"), bNoVat ? FVector::ZeroVector : Extent);
		const float Frames = Vat ? static_cast<float>(Vat->Frames) : 16.f;
		int32 RequestedFrame = INDEX_NONE;
		const TCHAR* FrameOption = nullptr;
		if (bTank)
		{
			FrameOption = TEXT("ws2tankframe=");
		}
		else if (bFacingAuthored)
		{
			FrameOption = bHealer ? TEXT("ws2healerframe=") : bShooter ? TEXT("ws2shooterframe=")
				: bSwarm ? TEXT("ws2swarmframe=") : bSpitterArt ? TEXT("ws2spitterframe=")
				: bMortarArt ? TEXT("ws2mortarframe=") : TEXT("ws2infantryframe=");
		}
		if (FrameOption && Vat && Atlas && FParse::Value(FCommandLine::Get(), FrameOption, RequestedFrame)
			&& RequestedFrame >= 0)
		{
			FixedFrame = FMath::Min(RequestedFrame, Vat->Frames - 1);
		}
		const bool bFixedFrame = FixedFrame != INDEX_NONE;
		Mid->SetScalarParameterValue(TEXT("VATFrames"), Frames);
		Mid->SetScalarParameterValue(TEXT("VATFps"), Vat ? Vat->Fps : 24.f);
		Mid->SetScalarParameterValue(TEXT("VATCount"), bFixedFrame ? 1.f : Frames);
		Mid->SetScalarParameterValue(TEXT("VATStart"), bFixedFrame ? static_cast<float>(FixedFrame) : 0.f);
		Mid->SetScalarParameterValue(TEXT("VATRandomize"), bFixedFrame ? 0.f : 1.f);
		const int32 NumSlots = Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetStaticMaterials().Num() : 0;
		for (int32 Slot = 0; Slot < NumSlots; ++Slot)
		{
			Mesh->SetMaterial(Slot, Mid);
		}
		EnemyMaterials.Add(Mid);

		UE_LOG(LogWS2Crowd, Display, TEXT("archetype %s: mesh=%s vat=%s frames=%d shape=%s ai=%s"),
			*AssetKey, *GetNameSafe(Archetype), Atlas ? *Atlas->GetName() : TEXT("none"),
			Vat ? Vat->Frames : 0, *Def.Shape, *Def.AI);
	}
	else if (UMaterialInterface* ColorBase = CrowdColorMaterial())
	{
		Base = ColorBase;
		const int32 NumSlots = Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetStaticMaterials().Num() : 0;
		const FLinearColor BodyTint = CrowdHex(Def.Color, FLinearColor(0.9f, 0.3f, 0.35f));
		// Value contrast is what survives at the arena camera distance, where the
		// hull is only about thirty pixels wide. In the Brandmauer line the hull
		// turns brass so the machine still belongs to the mod's cast. The lens
		// stays amber on purpose: the kill markers are HDR red and the player ring
		// is white, so a white lens would compete with both.
		const FLinearColor SentinelColors[] = {
			bBrandmauer ? WS2BrandmauerFactions::EnemyTint(Def.Id) : FLinearColor(0.52f, 0.075f, 0.045f),
			FLinearColor(0.035f, 0.030f, 0.035f),
			FLinearColor(1.0f, 0.66f, 0.22f),
		};
		const int32 PaletteSize = UE_ARRAY_COUNT(SentinelColors);
		for (int32 Slot = 0; Slot < NumSlots; ++Slot)
		{
			// A part beyond the authored palette borrows the trim colour instead of
			// falling back to the enemy's body tint, which would paint the hull salmon.
			const FLinearColor SlotTint = SentinelHull
				? SentinelColors[Slot < PaletteSize ? Slot : 1]
				: BodyTint;
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(ColorBase, Mesh);
			Mid->SetVectorParameterValue(TEXT("Color"), SlotTint);
			Mesh->SetMaterial(Slot, Mid);
			EnemyMaterials.Add(Mid);
		}
	}

	if (bModSkin && Archetype)
	{
		// Unreal falls back to the imported white glTF material, which read as
		// paper cut-outs. Give every machine skin the mod's flat colour so the
		// silhouettes stay readable: brass runner, teal light core, brass shield.
		if (UMaterialInterface* ModBase = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Game/Art/M_WS2Color.M_WS2Color")))
		{
			UMaterialInstanceDynamic* SkinMid = UMaterialInstanceDynamic::Create(ModBase, Mesh);
			SkinMid->SetVectorParameterValue(TEXT("Color"), ModSkinTint);
			const int32 SkinSlots = Archetype->GetStaticMaterials().Num();
			for (int32 Slot = 0; Slot < SkinSlots; ++Slot)
			{
				Mesh->SetMaterial(Slot, SkinMid);
			}
			EnemyMaterials.Add(SkinMid);
		}
	}

	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->RegisterComponent();
	Mesh->MarkRenderStateDirty();

	if (bTank)
	{
		const FString TankVisual = FString::Printf(
			TEXT("TANK VISUAL variant=%s forcedLegacy=%d mesh=%s atlas=%s frames=%d tankFrame=%d scale=%.3f"),
			bArmoredTank ? TEXT("armored") : TEXT("legacy"), bLegacyTank, *GetPathNameSafe(Archetype),
			*GetPathNameSafe(Atlas), Vat ? Vat->Frames : 0, FixedFrame, Scale);
		UE_LOG(LogWS2Crowd, Display, TEXT("%s"), *TankVisual);
		WS2PackageTrace::Write(TankVisual);
		const FStaticMeshRenderData* RenderData = Archetype->GetRenderData();
		const uint32 Colors = RenderData && RenderData->LODResources.Num() > 0
			? RenderData->LODResources[0].VertexBuffers.ColorVertexBuffer.GetNumVertices() : 0;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("TANK PAINT mode=%s material=%s vertexColors=%u"),
			bPaintedTank ? TEXT("field") : bArmoredTank ? TEXT("flat") : TEXT("legacy"),
			*GetPathNameSafe(Base), Colors));
	}
	if (FacingVariant)
	{
		const FStaticMeshRenderData* RenderData = Archetype->GetRenderData();
		const uint32 Colors = RenderData && RenderData->LODResources.Num() > 0
			? RenderData->LODResources[0].VertexBuffers.ColorVertexBuffer.GetNumVertices() : 0;
		const FString Visual = FString::Printf(
			TEXT("ENEMY VARIANT id=%s variant=%s mesh=%s atlas=%s material=%s frames=%d scale=%.3f radius=%.1f vertexColors=%u fixedFrame=%d"),
			*Def.Id, bFacingAuthored ? TEXT("authored") : TEXT("legacy"), *GetPathNameSafe(Archetype),
			*GetPathNameSafe(Atlas), *GetPathNameSafe(Base), Vat ? Vat->Frames : 0, Scale, Def.Radius, Colors, FixedFrame);
		UE_LOG(LogWS2Crowd, Display, TEXT("%s"), *Visual);
		WS2PackageTrace::Write(Visual);
	}

	const int32 MeshIndex = EnemyMeshes.Add(Mesh);
	DefToMesh.Add(DefIndex, MeshIndex);
	KeyToMesh.Add(AssetKey, MeshIndex);
	return Mesh;
}

UInstancedStaticMeshComponent* AWS2Crowd::EnsureBossMesh(int32 BossDefIndex)
{
	if (const int32* Existing = BossToMesh.Find(BossDefIndex))
	{
		return BossMeshes[*Existing];
	}

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!Db.Bosses.IsValidIndex(BossDefIndex))
	{
		return nullptr;
	}
	const WS2::FBossDef& Def = Db.Bosses[BossDefIndex];
	FString AssetKey;
	UStaticMesh* Archetype = nullptr;
	UMaterialInterface* BossPaint = nullptr;
	const bool bPainted = TryLoadCityBossArt(Def, Archetype, BossPaint);
	if (!bPainted)
	{
		Archetype = LoadBossArchetype(Def, AssetKey);
	}

	UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(this);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetupAttachment(Root);
	AddInstanceComponent(Mesh);
	Mesh->SetStaticMesh(Archetype);

	const FBoxSphereBounds Bounds = Archetype->GetBounds();
	const float MeshRadius = FMath::Max(1.f, FMath::Max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y));
	const float VisualRadius = FMath::Max(Def.Radius * 2.4f, 100.f);
	BossScale.Add(BossDefIndex, FMath::Clamp(VisualRadius / MeshRadius, 0.02f, 30.f));
	const bool bThermalBoss = Def.Id == TEXT("thermalquelle");
	UMaterialInterface* AppliedMaterial = bPainted ? BossPaint : nullptr;

	if (bPainted)
	{
		AssetKey = GetNameSafe(Archetype);
		PaintedBossMeshes.Add(BossDefIndex);
		Mesh->SetMaterial(0, BossPaint);
		Mesh->SetNumCustomDataFloats(1);
	}
	else
	{
		// Textured boss surface: one shared lit material, per-boss base and glow
		// textures, tinted by the boss colour. The material pulses on its own and
		// the runtime Charge feeds the attack windup into the emissive glow.
		UMaterialInterface* Surface = BossSurfaceMaterial();
		UTexture2D* BaseTex = Surface ? LoadBossSurfaceTexture(AssetKey, TEXT("Base")) : nullptr;
		UTexture2D* GlowTex = Surface ? LoadBossSurfaceTexture(AssetKey, TEXT("Glow")) : nullptr;
		if (Surface && BaseTex)
		{
			if (UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Surface, Mesh))
			{
				FLinearColor Tint = CrowdHex(Def.Color, FLinearColor(1.f, 0.7f, 0.3f));
				Tint.A = 1.f;
				Mid->SetTextureParameterValue(TEXT("BaseTex"), BaseTex);
				if (GlowTex)
				{
					Mid->SetTextureParameterValue(TEXT("GlowTex"), GlowTex);
				}
				Mid->SetVectorParameterValue(TEXT("Tint"), Tint);
				Mid->SetScalarParameterValue(TEXT("Charge"), 0.f);
				const int32 NumSlots = Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetStaticMaterials().Num() : 0;
				for (int32 Slot = 0; Slot < NumSlots; ++Slot) Mesh->SetMaterial(Slot, Mid);
				AppliedMaterial = Mid;
				BossMaterials.Add(Mid);
				BossSurfaceMIDs.Add(BossDefIndex, Mid);
			}
		}
		if (!AppliedMaterial && bThermalBoss) AppliedMaterial = ApplyThermalBossSurface(*Mesh);
		if (!AppliedMaterial)
		{
			AppliedMaterial = CrowdColorMaterial();
			if (AppliedMaterial)
			{
				UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(AppliedMaterial, Mesh);
				FLinearColor Tint = CrowdHex(Def.Color, FLinearColor(1.f, 0.7f, 0.3f));
				Tint.A = 1.f;
				Mid->SetVectorParameterValue(TEXT("Color"), Tint);
				const int32 NumSlots = Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetStaticMaterials().Num() : 0;
				for (int32 Slot = 0; Slot < NumSlots; ++Slot) Mesh->SetMaterial(Slot, Mid);
				BossMaterials.Add(Mid);
			}
		}
	}

	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->RegisterComponent();
	Mesh->MarkRenderStateDirty();

	const int32 MeshIndex = BossMeshes.Add(Mesh);
	BossToMesh.Add(BossDefIndex, MeshIndex);
	static const bool bTraceBossVisual = FParse::Param(FCommandLine::Get(), TEXT("ws2bossvisualtrace"));
	if (bTraceBossVisual)
	{
		const TCHAR* RoleName = GetNetMode() == NM_Client ? TEXT("CLIENT")
			: GetNetMode() == NM_ListenServer ? TEXT("HOST") : TEXT("SOLO");
		const TCHAR* Style = bPainted ? TEXT("authored") : TEXT("legacy");
		if (BossSurfaceMIDs.Contains(BossDefIndex)) Style = TEXT("textured");
		else if (bThermalBoss && AppliedMaterial && AppliedMaterial != CrowdColorMaterial()) Style = TEXT("lit_slots");
		WS2PackageTrace::Write(FString::Printf(
			TEXT("BOSS VISUAL INIT role=%s boss=%s style=%s mesh=%s assetMaterial=%s loaded=%d baseScale=%.5f"),
			RoleName, *Def.Id, Style, *GetPathNameSafe(Archetype),
			*GetPathNameSafe(AppliedMaterial), Archetype != nullptr, BossScale.FindRef(BossDefIndex)));
	}
	UE_LOG(LogWS2Crowd, Display, TEXT("boss archetype %s: mesh=%s phases=%d"),
		*AssetKey, *GetNameSafe(Archetype), Def.Phases.Num());
	return Mesh;
}

UStaticMesh* AWS2Crowd::LoadBossArchetype(const WS2::FBossDef& Def, FString& OutAssetKey) const
{
	OutAssetKey = BossAssetKey(Def);
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,
		*FString::Printf(TEXT("/Game/Art/Bosses/%s.%s"), *OutAssetKey, *OutAssetKey));
	if (!Mesh)
	{
		Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		UE_LOG(LogWS2Crowd, Warning, TEXT("missing boss archetype %s"), *OutAssetKey);
	}
	return Mesh;
}

void AWS2Crowd::EnsureEnemyShotMeshes()
{
	if (EnemyShotMesh)
	{
		return;
	}

	if (GameMode) GameMode->SetFrameTag(TEXT("first-enemy-shot-mesh"));

	const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyenemyshot"));
	UStaticMesh* Cube = bLegacy ? nullptr : LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Shape = Cube ? Cube : LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	const auto CreateLayer = [this, Shape](const TCHAR* Name, const FLinearColor& Color)
	{
		UInstancedStaticMeshComponent* Layer = NewObject<UInstancedStaticMeshComponent>(this, Name);
		Layer->SetMobility(EComponentMobility::Movable);
		Layer->SetupAttachment(Root);
		AddInstanceComponent(Layer);
		Layer->SetStaticMesh(Shape);
		Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Layer->SetCastShadow(false);
		if (UMaterialInterface* Base = CrowdColorMaterial())
		{
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, Layer);
			Mid->SetVectorParameterValue(TEXT("Color"), Color);
			Layer->SetMaterial(0, Mid);
		}
		Layer->RegisterComponent();
		return Layer;
	};

	if (Cube)
	{
		EnemyShotOutlineMesh = CreateLayer(TEXT("EnemyShotOutline"), FLinearColor(0.04f, 0.009f, 0.018f));
	}
	EnemyShotMesh = CreateLayer(TEXT("EnemyShots"), Cube
		? FLinearColor(1.f, 0.28f, 0.33f) : FLinearColor(1.f, 0.22f, 0.22f));
	if (Cube)
	{
		EnemyShotCoreMesh = CreateLayer(TEXT("EnemyShotCore"), FLinearColor(1.f, 0.96f, 0.78f));
		SaucerLaserShell = CreateLayer(TEXT("SaucerLaserShell"), FLinearColor(0.76f, 0.045f, 0.83f));
		SaucerLaserCore = CreateLayer(TEXT("SaucerLaserCore"), FLinearColor(1.f, 0.73f, 0.98f));
	}
	UE_LOG(LogWS2Crowd, Display, TEXT("ENEMY SHOT VISUAL shape=%s layers=%d worldZ=%.0f"),
		Cube ? TEXT("diamond") : TEXT("sphere"), Cube ? 3 : 1, Cube ? EnemyShotCueHeight : LegacyEnemyShotHeight);
}

void AWS2Crowd::ClearEnemyShotMeshes()
{
	if (EnemyShotMesh && EnemyShotMesh->GetInstanceCount() > 0)
	{
		EnemyShotMesh->ClearInstances();
	}
	if (EnemyShotOutlineMesh && EnemyShotOutlineMesh->GetInstanceCount() > 0)
	{
		EnemyShotOutlineMesh->ClearInstances();
	}
	if (EnemyShotCoreMesh && EnemyShotCoreMesh->GetInstanceCount() > 0)
	{
		EnemyShotCoreMesh->ClearInstances();
	}
	if (SaucerLaserShell && SaucerLaserShell->GetInstanceCount() > 0)
	{
		SaucerLaserShell->ClearInstances();
		SaucerLaserCore->ClearInstances();
	}
}

FVector AWS2Crowd::GetCueProjectionOrigin() const
{

	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (!Controller || !Controller->IsLocalController() || !Controller->PlayerCameraManager
		|| Controller->PlayerCameraManager->IsOrthographic())
	{
		return FVector::ZeroVector;
	}

	FVector Origin;
	FRotator Rotation;
	Controller->GetPlayerViewPoint(Origin, Rotation);
	return Origin.Z > EnemyShotMinCameraHeight && Rotation.Vector().Z < -0.9
		? Origin : FVector::ZeroVector;
}

void AWS2Crowd::RenderEnemyShot(const FVector2D& World, float Radius, const FVector& ProjectionOrigin,
	const FVector2D& LaserDirection)
{
	if (SaucerLaserShell && !LaserDirection.IsNearlyZero())
	{
		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(LaserDirection.Y, LaserDirection.X));
		const FVector2D Center = World - 12.0 * LaserDirection;
		const FRotator Rotation(0.0, Yaw, 0.0);
		GroundInstanceLayers.FindOrAdd(SaucerLaserShell.Get()).Emplace(Rotation, FVector(Center, 48.0), FVector(0.34, 0.096, 0.03));
		GroundInstanceLayers.FindOrAdd(SaucerLaserCore.Get()).Emplace(Rotation, FVector(Center + 4.0 * LaserDirection, 51.0),
			FVector(0.28, 0.033, 0.02));
		return;
	}
	if (!EnemyShotMesh)
	{
		return;
	}

	if (!EnemyShotOutlineMesh)
	{
		const float Scale = Radius * 2.f / 100.f;
		GroundInstanceLayers.FindOrAdd(EnemyShotMesh).Emplace(FRotator::ZeroRotator,
			FVector(World.X, World.Y, LegacyEnemyShotHeight), FVector(Scale));
		return;
	}

	// Map each front face onto the original shot's viewing rays. Translating and
	// scaling together keeps the outline center and diameter aligned on screen.
	const bool bProject = ProjectionOrigin.Z > EnemyShotMinCameraHeight;
	const double OutlineCenterZ = bProject ? EnemyShotCueHeight : LegacyEnemyShotHeight - 1.5;
	const double BaseScale = Radius * 1.4142135623730951 / 100.0;
	const FVector2D ViewXY(ProjectionOrigin.X, ProjectionOrigin.Y);
	const auto LayerTransform = [&](double CenterZ, double Depth, double RelativeScale)
	{
		const double Factor = bProject ? CueProjectionScale(ProjectionOrigin.Z, CenterZ + Depth * 0.5, LegacyEnemyShotHeight) : 1.0;
		const FVector2D Center = ViewXY + (World - ViewXY) * Factor;
		const double Scale = BaseScale * RelativeScale * Factor;
		return FTransform(FRotator(0.0, 45.0, 0.0), FVector(Center.X, Center.Y, CenterZ),
			FVector(Scale, Scale, Depth / 100.0));
	};

	GroundInstanceLayers.FindOrAdd(EnemyShotOutlineMesh).Add(LayerTransform(OutlineCenterZ, 3.0, 1.0));
	GroundInstanceLayers.FindOrAdd(EnemyShotMesh).Add(LayerTransform(OutlineCenterZ + 3.0, 2.0, 0.68));
	if (EnemyShotCoreMesh)
	{
		const double CoreRelative = WS2Danger::ShotCoreScale * WS2Danger::CoreScale(WS2InterfaceStyle::ReduceFlashEnabled());
		GroundInstanceLayers.FindOrAdd(EnemyShotCoreMesh).Add(LayerTransform(OutlineCenterZ + 5.0, 1.4, CoreRelative));
	}
}

UInstancedStaticMeshComponent* AWS2Crowd::EnsureEnemyShadowMesh()
{
	if (EnemyShadowMesh)
	{
		return EnemyShadowMesh;
	}
	EnemyShadowMesh = NewObject<UInstancedStaticMeshComponent>(this, TEXT("EnemyShadow"));
	EnemyShadowMesh->SetMobility(EComponentMobility::Movable);
	EnemyShadowMesh->SetupAttachment(Root);
	AddInstanceComponent(EnemyShadowMesh);
	EnemyShadowMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	EnemyShadowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EnemyShadowMesh->SetCastShadow(false);
	if (UMaterialInterface* Base = CrowdColorMaterial())
	{
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, EnemyShadowMesh);
		Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.012f, 0.010f, 0.016f));
		EnemyShadowMesh->SetMaterial(0, Mid);
	}
	EnemyShadowMesh->RegisterComponent();
	WS2PackageTrace::Write(FString::Printf(TEXT("ENEMY SHADOW mode=%d mesh=Cylinder color=0.012,0.010,0.016"),
		EnemyShadowMode()));
	UE_LOG(LogWS2Crowd, Display, TEXT("ENEMY SHADOW layer ready mode=%d"), EnemyShadowMode());
	return EnemyShadowMesh;
}

void AWS2Crowd::RenderEnemyShadow(const FVector2D& World, float Radius)
{
	const int32 Mode = EnemyShadowMode();
	if (Mode <= 0 || Radius <= 0.f)
	{
		return;
	}
	UInstancedStaticMeshComponent* Mesh = EnsureEnemyShadowMesh();
	if (!Mesh)
	{
		return;
	}
	// Mode 1 stays inside the authored footprint, mode 2 reaches past it so the
	// rim survives neighbours that stand on top of each other.
	const float Factor = Mode >= 2 ? 1.95f : 1.35f;
	const float DiscRadius = Radius * Factor;
	const double Diameter = 100.0;
	const FVector Scale(DiscRadius * 2.0 / Diameter, DiscRadius * 2.0 / Diameter, 0.04);
	// Collected per frame and flushed in place at the end of UpdateRender.
	EnemyShadowInstances.Add(FTransform(FRotator::ZeroRotator, FVector(World.X, World.Y, 2.0), Scale));
}

UInstancedStaticMeshComponent* AWS2Crowd::EnsurePickupMesh()
{
	if (PickupMesh)
	{
		return PickupMesh;
	}

	if (GameMode) GameMode->SetFrameTag(TEXT("first-pickup-mesh"));
	UStaticMesh* SalvageMesh = FParse::Param(FCommandLine::Get(), TEXT("ws2legacypickup")) ? nullptr :
		LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Props/SM_MaterialSalvage.SM_MaterialSalvage"));
	bSalvagePickup = SalvageMesh != nullptr;
	PickupMesh = NewObject<UInstancedStaticMeshComponent>(this, TEXT("Pickups"));
	PickupMesh->SetupAttachment(Root);
	AddInstanceComponent(PickupMesh);
	PickupMesh->SetMobility(EComponentMobility::Movable);
	PickupMesh->SetStaticMesh(bSalvagePickup ? SalvageMesh :
		LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	PickupMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PickupMesh->SetCastShadow(false);

	if (UMaterialInterface* Base = CrowdColorMaterial())
	{
		if (bSalvagePickup)
		{
			const TArray<FStaticMaterial>& Slots = SalvageMesh->GetStaticMaterials();
			for (int32 Index = 0; Index < Slots.Num(); ++Index)
			{
				const FString Name = GetNameSafe(Slots[Index].MaterialInterface);
				FLinearColor Tint(0.023f, 0.047f, 0.039f);
				if (Name.Contains(TEXT("Rim")))
				{
					Tint = FLinearColor(0.20f, 0.70f, 0.46f);
				}
				else if (Name.Contains(TEXT("Core")))
				{
					Tint = FLinearColor(0.51f, 0.94f, 0.70f);
				}
				UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, PickupMesh);
				Mid->SetVectorParameterValue(TEXT("Color"), Tint);
				PickupMesh->SetMaterial(Index, Mid);
			}
		}
		else
		{
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, PickupMesh);
			Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.35f, 1.f, 0.6f));
			PickupMesh->SetMaterial(0, Mid);
		}
	}
	PickupMesh->RegisterComponent();
	return PickupMesh;
}

void AWS2Crowd::RenderPickup(const FVector2D& World, bool bRich, const FVector& ProjectionOrigin)
{
	if (!bSalvagePickup)
	{
		GroundInstanceLayers.FindOrAdd(PickupMesh).Emplace(FRotator::ZeroRotator,
			FVector(World, LegacyPickupBaseHeight), FVector(0.22f, 0.22f, 0.12f));
		return;
	}

	// Draw the badge above short enemies without shifting its screen position
	// away from the actual pickup.
	const bool bProject = ProjectionOrigin.Z > PickupCueHeight + 32.0;
	const double BaseZ = bProject ? PickupCueHeight : LegacyPickupBaseHeight;
	const double Factor = bProject
		? CueProjectionScale(ProjectionOrigin.Z, BaseZ + PickupMeshHeight, LegacyPickupTopHeight) : 1.0;
	const FVector2D CameraXY(ProjectionOrigin.X, ProjectionOrigin.Y);
	const FVector2D Center = CameraXY + (World - CameraXY) * Factor;
	const double Scale = (bRich ? 1.22 : 1.0) * Factor;
	GroundInstanceLayers.FindOrAdd(PickupMesh).Emplace(FRotator(0.0, 30.0, 0.0), FVector(Center, BaseZ), FVector(Scale, Scale, 1.0));
}

void AWS2Crowd::TracePickupVisual(int32 RichCount)
{
	static const bool bTrace = []
	{
		int32 Flag = 0;
		return WS2_PROOF_VALUE("ws2lootproof=", Flag) && Flag > 0;
	}();
	const int32 Tier = RichCount > 0 ? 1 : 0;
	if (!bTrace || Tier <= TracedPickupTier || PickupMesh->GetInstanceCount() == 0)
	{
		return;
	}
	TracedPickupTier = Tier;
	const FString Line = FString::Printf(TEXT("PICKUP VISUAL role=%s style=%s shape=%s pickups=%d rich=%d"),
		HasAuthority() ? TEXT("authority") : TEXT("client"), bSalvagePickup ? TEXT("salvage") : TEXT("legacy"),
		bSalvagePickup ? TEXT("hex-badge") : TEXT("disc"), PickupMesh->GetInstanceCount(), RichCount);
	UE_LOG(LogWS2Crowd, Display, TEXT("%s"), *Line);
	WS2PackageTrace::Write(Line);
}

void AWS2Crowd::InitHitFeedbackMeshes()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Material = CrowdColorMaterial();
	if (!Cube || !Material)
	{
		return;
	}

	const auto CreateLayer = [this, Cube, Material](const FLinearColor& Color)
	{
		UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(this);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetupAttachment(Root);
		AddInstanceComponent(Mesh);
		Mesh->SetStaticMesh(Cube);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Material, Mesh);
		Mid->SetVectorParameterValue(TEXT("Color"), Color);
		Mesh->SetMaterial(0, Mid);
		Mesh->RegisterComponent();
		return Mesh;
	};
	const FLinearColor Colors[HitFeedbackKindCount] = {
		FLinearColor(0.30f, 0.88f, 1.f),
		FLinearColor(1.f, 0.96f, 0.83f),
		FLinearColor(1.f, 0.55f, 0.10f)
	};
	for (const FLinearColor& Color : Colors)
	{
		HitFeedbackMeshes.Add(CreateLayer(Color));
	}
	for (int32 StyleIndex = 0; StyleIndex < static_cast<int32>(EWS2WeaponStyle::Count); ++StyleIndex)
	{
		HitFeedbackStyleMeshes.Add(CreateLayer(WS2WeaponVisual::HitFeedbackColor(static_cast<EWS2WeaponStyle>(StyleIndex))));
	}
	if (!UseLegacyHitFeedback())
	{
		HitFeedbackOutlineMesh = CreateLayer(FLinearColor(0.021f, 0.017f, 0.024f));
	}
}

FVector2D AWS2Crowd::ResolveWaveSpawnPosition(const FVector2D& Position, float Radius, FWS2Rng& PositionRng)
{
	// Public callers can request a position before arena initialization. Preserve
	// invalid input so the spawn entry points can reject it rather than silently
	// transforming a malformed request into a valid spawn at the origin.
	if (!IsValid(Arena) || Position.ContainsNaN() || !FMath::IsFinite(Radius) || Radius <= 0.f)
	{
		return Position;
	}
	return DepenetrateSpawn(Arena->ClampToBounds(Position, Radius), Radius, PositionRng);
}

int32 AWS2Crowd::SpawnEnemy(const WS2::FEnemyDef& Def, const FVector2D& Position, bool bElite, bool bResolvedPosition,
	float HealthScale, float DamageScale, float SpeedScale, bool bBounty, uint8 WaveRoleTag)
{
	if (!IsValid(Arena) || Position.ContainsNaN() || !FMath::IsFinite(Def.Radius) || Def.Radius <= 0.f)
	{
		return INDEX_NONE;
	}

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const int32 DefIndex = Db.Enemies.IndexOfByPredicate(
		[&Def](const WS2::FEnemyDef& Candidate) { return Candidate.Id == Def.Id; });
	if (DefIndex == INDEX_NONE)
	{
		return INDEX_NONE;
	}

	const FVector2D ResolvedPosition = bResolvedPosition ? Position : ResolveWaveSpawnPosition(Position, Def.Radius, Rng);
	if (ResolvedPosition.ContainsNaN())
	{
		return INDEX_NONE;
	}

	FEnemy Enemy;
	Enemy.DefIndex = DefIndex;
	MaxEnemyRadius = FMath::Max(MaxEnemyRadius, Def.Radius);
	Enemy.Pos = ResolvedPosition;
	Enemy.MaxHp = FMath::Max(1.f, Def.Hp * HealthScale);
	Enemy.Hp = Enemy.MaxHp;
	Enemy.SpawnTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	Enemy.Radius = Def.Radius;
	Enemy.Speed = Def.Speed * FMath::Max(0.05f, SpeedScale);
	Enemy.Damage = Def.Dmg * DamageScale;
	Enemy.DamageScale = DamageScale;
	Enemy.Armor = Def.Armor;
	Enemy.bAlive = true;
	Enemy.bFlying = Def.bFly;
	Enemy.WaveRole = WaveRoleTag;
	Enemy.bSwarmAgent = WaveRoleTag == static_cast<uint8>(WS2WaveRoles::ERole::Schwarm)
		&& WS2WaveRoles::IsSwarmAgentType(Def.Id, Def.bFly);
	Enemy.bTrackVisualFacing = Def.Id == TEXT("tank") || FacingEnemyVariant(Def.Id) != nullptr;
	static const bool bLegacyShooter = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyshooter"));
	Enemy.bSpitter = Def.Id == TEXT("spitter");
	Enemy.bMortar = Def.Id == TEXT("mortar");
	Enemy.bTelegraphedShooter = (Def.AI == TEXT("ranged") && (Def.Id != TEXT("shooter") || !bLegacyShooter))
			|| Def.AI == TEXT("bomber") || Def.AI == TEXT("sentinel") || Def.AI == TEXT("siren") || Def.AI == TEXT("spiral");
	Enemy.bTrackVisualFacing = Enemy.bTrackVisualFacing || Enemy.bSpitter || Enemy.bMortar;
	static const bool bLegacyMelee = FParse::Param(FCommandLine::Get(), TEXT("ws2legacymelee"));
	if (!bLegacyMelee)
	{
		Enemy.MeleeKind = Def.Id == TEXT("runner") ? EWS2MeleeKind::Runner
			: Def.Id == TEXT("walker") ? EWS2MeleeKind::Walker : EWS2MeleeKind::None;
	}
	if (Enemy.bTrackVisualFacing)
	{
		if (const AWS2PlayerPawn* Target = NearestPlayer(Enemy.Pos))
		{
			const FVector2D Direction = Target->GetArenaPos() - Enemy.Pos;
			Enemy.VisualYaw = FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
		}
	}
	Enemy.bElite = bElite || bBounty || Def.Id.Contains(TEXT("elite")) || Def.Id.Contains(TEXT("juggernaut"));
	Enemy.bBounty = bBounty;
	WS2CombatDepth::InitBresche(Enemy.Bresche, WS2CombatDepth::BrescheThreshold(Enemy.MaxHp, Enemy.bElite, Enemy.bBoss));
	Enemy.FireTimer = Rng.Range(0.6f, 1.8f);
	Enemy.AbilityTimer = Rng.Range(1.5f, 3.5f);
	Enemy.ChargeCooldown = Rng.Range(1.0f, 2.5f);
	if (Def.AI == TEXT("shielded") || Def.AI == TEXT("aura"))
	{
		Enemy.MaxShield = Enemy.MaxHp * 0.45f;
		Enemy.Shield = Enemy.MaxShield;
	}
	if (Def.AI == TEXT("healer") || Def.AI == TEXT("summoner") || Def.AI == TEXT("sentry"))
	{
		Enemy.FireTimer = Rng.Range(1.2f, 2.4f);
	}

	EnsureEnemyMesh(DefIndex);

	Enemy.Life = ++NextEnemyLife;
	int32 Slot = INDEX_NONE;
	if (FreeSlots.Num() > 0)
	{
		Slot = FreeSlots.Pop(EAllowShrinking::No);
		Enemies[Slot] = Enemy;
	}
	else
	{
		Slot = Enemies.Add(Enemy);
	}

	if (SpawnCounts.IsValidIndex(DefIndex))
	{
		++SpawnCounts[DefIndex];
	}

	Grid.Insert(Slot, Enemies[Slot].Pos);
	++AliveCount;
	PeakEnemies = FMath::Max(PeakEnemies, AliveCount);
	return Slot;
}

int32 AWS2Crowd::SpawnBoss(const WS2::FBossDef& Def, const FVector2D& Position, float HpScale,
	bool bResolvedPosition, float DamageScale, float EffectiveArmor)
{
	if (!IsValid(Arena) || Position.ContainsNaN() || !FMath::IsFinite(Def.Radius) || Def.Radius <= 0.f)
	{
		return INDEX_NONE;
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const int32 BossDefIndex = Db.Bosses.IndexOfByPredicate(
		[&Def](const WS2::FBossDef& Candidate) { return Candidate.Id == Def.Id; });
	if (BossDefIndex == INDEX_NONE)
	{
		return INDEX_NONE;
	}

	const FVector2D ResolvedPosition = bResolvedPosition ? Position : ResolveWaveSpawnPosition(Position, Def.Radius, Rng);
	if (ResolvedPosition.ContainsNaN())
	{
		return INDEX_NONE;
	}

	FEnemy Enemy;
	Enemy.DefIndex = 0;
	Enemy.BossIndex = BossDefIndex;
	Enemy.bBoss = true;
	Enemy.MaxHp = FMath::Max(1.f, Def.Hp * FMath::Max(0.001f, HpScale));
	Enemy.Hp = Enemy.MaxHp;
	WS2CombatDepth::InitBresche(Enemy.Bresche, WS2CombatDepth::BrescheThreshold(Enemy.MaxHp, true, true));
	Enemy.Radius = Def.Radius;
	Enemy.Speed = Def.Speed;
	Enemy.Damage = Def.Dmg * DamageScale;
	Enemy.DamageScale = DamageScale;
	Enemy.Armor = FMath::Max(0.f, EffectiveArmor >= 0.f ? EffectiveArmor : Def.Armor);
	Enemy.bAlive = true;
	Enemy.Phase = 0;
	Enemy.FireTimer = 1.4f;
	Enemy.Pos = ResolvedPosition;
	MaxEnemyRadius = FMath::Max(MaxEnemyRadius, Def.Radius);

	EnsureBossMesh(BossDefIndex);
	if (const AWS2PlayerPawn* Target = NearestPlayer(Enemy.Pos))
	{
		FaceCityBoss(Enemy, Target->GetArenaPos() - Enemy.Pos, 360.f);
	}

	Enemy.Life = ++NextEnemyLife;
	int32 Slot = INDEX_NONE;
	if (FreeSlots.Num() > 0)
	{
		Slot = FreeSlots.Pop(EAllowShrinking::No);
		Enemies[Slot] = Enemy;
	}
	else
	{
		Slot = Enemies.Add(Enemy);
	}
	Grid.Insert(Slot, Enemies[Slot].Pos);
	++AliveCount;
	PeakEnemies = FMath::Max(PeakEnemies, AliveCount);

	FBossRuntime Runtime;
	Runtime.BossDefIndex = BossDefIndex;
	Runtime.EnemySlot = Slot;
	Runtime.Phase = 0;
	Runtime.Hp = Enemy.Hp;
	Runtime.MaxHp = Enemy.MaxHp;
	Runtime.SpawnTime = ElapsedTime;
	Runtime.PhaseReached.Add(0);
	if (Def.Phases.Num() > 0)
	{
		Runtime.PhasePatterns.Add(Def.Phases[0].Pattern);
		Runtime.PhaseAbilities.Add(WS2BossAbilities::Parse(Def.Phases[0].Ability));
	}
	BossRuntimes.Add(Runtime);
	BeginBossPhaseAbility(Enemies[Slot], Def, 0);
	if (const WS2BossSignatures::FSignature* Signature = WS2BossSignatures::ForBossIndex(BossDefIndex))
	{
		EmitBossSignatureCue(BossDefIndex, 0, 0, Enemies[Slot].Pos, Signature->IntroSeconds);
		PlayBossSignatureSfx(BossDefIndex, Enemies[Slot].Pos);
	}

	const TCHAR* FirstAbility = Def.Phases.Num() > 0
		? WS2BossAbilities::Key(WS2BossAbilities::Parse(Def.Phases[0].Ability)) : TEXT("none");
	UE_LOG(LogWS2Crowd, Display,
		TEXT("BOSS SPAWN id=%s name=%s hp=%.0f (scale %.3f) phases=%d arena=%s ability=%s"),
		*Def.Id, *Def.Name, Enemy.MaxHp, HpScale, Def.Phases.Num(), *Def.Arena, FirstAbility);
	return Slot;
}

int32 AWS2Crowd::SpawnRoster(const FVector2D& Center, float RingRadius)
{
	if (!Arena)
	{
		return 0;
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	int32 Spawned = 0;
	const float GoldenAngle = PI * (3.f - FMath::Sqrt(5.f));
	for (int32 Index = 0; Index < Db.Enemies.Num(); ++Index)
	{
		const WS2::FEnemyDef& Def = Db.Enemies[Index];
		const float Angle = Index * GoldenAngle;
		const float Radius = RingRadius * (0.85f + 0.3f * Rng.FRand());
		FVector2D Pos = Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
		Arena->ResolveCircle(Pos, Def.Radius);
		if (SpawnEnemy(Def, Pos) != INDEX_NONE)
		{
			++Spawned;
		}
	}
	UE_LOG(LogWS2Crowd, Display, TEXT("ROSTER spawn: %d/%d enemy types around (%.0f,%.0f)"),
		Spawned, Db.Enemies.Num(), Center.X, Center.Y);
	return Spawned;
}

bool AWS2Crowd::HasBossAlive() const
{
	for (const FBossRuntime& Runtime : BossRuntimes)
	{
		if (!Runtime.bDefeated && Runtime.Hp > 0.f)
		{
			return true;
		}
	}
	return false;
}

int32 AWS2Crowd::GetActiveBossPhase() const
{
	for (const FBossRuntime& Runtime : BossRuntimes)
	{
		if (!Runtime.bDefeated && Runtime.Hp > 0.f)
		{
			return Runtime.Phase;
		}
	}
	return 0;
}

bool AWS2Crowd::GetActiveBossTask(FString& OutTask, FString& OutCounter) const
{
	const auto& Bosses = WS2::FDatabase::Get().Bosses;
	for (const FBossRuntime& Runtime : BossRuntimes)
	{
		if (Runtime.bDefeated || Runtime.Hp <= 0.f || !Bosses.IsValidIndex(Runtime.BossDefIndex)) continue;
		const WS2::FBossDef& Def = Bosses[Runtime.BossDefIndex];
		if (!Def.Phases.IsValidIndex(Runtime.Phase)) continue;
		const WS2::FBossPhase& Phase = Def.Phases[Runtime.Phase];
		OutTask = Phase.Task;
		const WS2BossAbilities::EAbility Ability = WS2BossAbilities::Parse(Phase.Ability);
		if (Ability != WS2BossAbilities::EAbility::None)
		{
			if (!OutTask.IsEmpty()) OutTask += TEXT(" · ");
			OutTask += WS2BossAbilities::DisplayName(Ability);
		}
		OutCounter = Phase.Counter;
		return true;
	}
	OutTask.Reset();
	OutCounter.Reset();
	return false;
}

bool AWS2Crowd::GetActiveBossAbility(FString& OutKey, FString& OutName, FString& OutEffect, float& OutShieldPct) const
{
	OutKey.Reset();
	OutName.Reset();
	OutEffect.Reset();
	OutShieldPct = 0.f;
	const auto& Bosses = WS2::FDatabase::Get().Bosses;
	for (const FBossRuntime& Runtime : BossRuntimes)
	{
		if (Runtime.bDefeated || Runtime.Hp <= 0.f || !Bosses.IsValidIndex(Runtime.BossDefIndex)) continue;
		const WS2::FBossDef& Def = Bosses[Runtime.BossDefIndex];
		if (!Def.Phases.IsValidIndex(Runtime.Phase)) continue;
		const WS2BossAbilities::EAbility Ability = WS2BossAbilities::Parse(Def.Phases[Runtime.Phase].Ability);
		if (!WS2BossAbilities::IsSupported(Ability))
		{
			return false;
		}
		OutKey = WS2BossAbilities::Key(Ability);
		OutName = WS2BossAbilities::DisplayName(Ability);
		OutEffect = WS2BossAbilities::EffectText(Ability);
		if (Ability == WS2BossAbilities::EAbility::Bulwark && Enemies.IsValidIndex(Runtime.EnemySlot))
		{
			const FEnemy& Enemy = Enemies[Runtime.EnemySlot];
			if (Enemy.bAlive && Enemy.bBoss && Enemy.MaxShield > 0.f)
			{
				OutShieldPct = FMath::Clamp(Enemy.Shield / Enemy.MaxShield, 0.f, 1.f);
			}
		}
		return true;
	}
	return false;
}

void AWS2Crowd::DrainBossAbilityAnnouncements(TArray<FBossAbilityAnnouncement>& Out)
{
	Out.Reset();
	Out.Append(PendingBossAbilityAnnouncements);
	PendingBossAbilityAnnouncements.Reset();
}

bool AWS2Crowd::GetActiveBossArenaInfo(FString& OutState, FString& OutName, FString& OutAddAI) const
{
	const auto& Bosses = WS2::FDatabase::Get().Bosses;
	for (const FBossRuntime& Runtime : BossRuntimes)
	{
		if (Runtime.bDefeated || Runtime.Hp <= 0.f || !Bosses.IsValidIndex(Runtime.BossDefIndex)) continue;
		const WS2::FBossDef& Def = Bosses[Runtime.BossDefIndex];
		if (!Def.Phases.IsValidIndex(Runtime.Phase)) continue;
		OutState = Def.Phases[Runtime.Phase].ArenaState;
		OutName = Def.Phases[Runtime.Phase].ArenaName;
		OutAddAI = Def.Phases[Runtime.Phase].AddAI;
		return true;
	}
	OutState.Reset();
	OutName.Reset();
	OutAddAI.Reset();
	return false;
}

void AWS2Crowd::GetThreatMarkers(TArray<FWS2ThreatMarker>& OutMarkers) const
{
	OutMarkers.Reset();
	if (HasAuthority())
	{
		const bool bShowRegular = AliveCount > 0 && AliveCount <= 6;
		for (const FEnemy& Enemy : Enemies)
		{
			const EWS2EnemyRoleMarker EnemyRole = Enemy.bBoss ? EWS2EnemyRoleMarker::None
				: WS2EnemyRoleMarker::ForDefIndex(Enemy.DefIndex);
			if (!Enemy.bAlive || (!Enemy.bBoss && EnemyRole == EWS2EnemyRoleMarker::None && !bShowRegular))
			{
				continue;
			}
			const FVector2D World = Arena ? Arena->ArenaToWorld(Enemy.Pos) : Enemy.Pos;
			FWS2ThreatMarker& Marker = OutMarkers.AddDefaulted_GetRef();
			Marker.WorldLocation = FVector(World.X, World.Y, 0.0);
			Marker.bBoss = Enemy.bBoss;
			Marker.bElite = false;
			Marker.bBounty = false;
			Marker.RoleMarker = static_cast<uint8>(EnemyRole);
			Marker.BossDefIndex = Enemy.bBoss ? Enemy.BossIndex : INDEX_NONE;
		}
	}
	else
	{
		const bool bShowRegular = !NetEnemies.Rows.IsEmpty() && NetEnemies.Rows.Num() <= 6;
		for (const FWS2NetEnemy& Row : NetEnemies.Rows)
		{
			const EWS2EnemyRoleMarker EnemyRole = Row.bBoss ? EWS2EnemyRoleMarker::None
				: WS2EnemyRoleMarker::ForDefIndex(Row.DefIndex);
			if (!Row.bBoss && EnemyRole == EWS2EnemyRoleMarker::None && !bShowRegular)
			{
				continue;
			}
			FWS2ThreatMarker& Marker = OutMarkers.AddDefaulted_GetRef();
			Marker.WorldLocation = Row.WorldPos;
			Marker.bBoss = Row.bBoss;
			Marker.bElite = false;
			Marker.bBounty = false;
			Marker.RoleMarker = static_cast<uint8>(EnemyRole);
			Marker.BossDefIndex = Row.bBoss ? Row.BossIndex : INDEX_NONE;
		}
	}
	// Bounty, bosses, elites and special roles first so a full arrow list never drops them.
	OutMarkers.StableSort([](const FWS2ThreatMarker& A, const FWS2ThreatMarker& B)
	{
		const auto Rank = [](const FWS2ThreatMarker& Marker)
		{
			if (Marker.bBoss) return 3;
			return Marker.RoleMarker != 0 ? 1 : 0;
		};
		return Rank(A) > Rank(B);
	});
}

void AWS2Crowd::ClearBountyMarkers()
{
	for (FEnemy& Enemy : Enemies)
	{
		Enemy.bBounty = false;
	}
}

void AWS2Crowd::ApplyArenaHazardDamage(const AWS2Arena& InArena, float DeltaSeconds)
{
	if (!HasAuthority() || !Arena || DeltaSeconds <= 0.f)
	{
		return;
	}
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		if (!Enemies[Index].bAlive || Enemies[Index].bBoss)
		{
			continue;
		}
		const FVector2D Pos = Enemies[Index].Pos;
		const float PoisonDps = InArena.GetPoisonDpsAt(Pos) * 5.f;
		const float WallDps = InArena.GetMovingWallDpsAt(Pos, Enemies[Index].Radius * 0.5f);
		const float Dps = FMath::Max(PoisonDps, WallDps);
		if (Dps <= 0.f)
		{
			continue;
		}
		const TCHAR* Hazard = WallDps >= PoisonDps && WallDps > 0.f ? TEXT("Bewegte Wand") : TEXT("Giftfläche");
		Enemies[Index].Hp -= Dps * Dt;
		if (Enemies[Index].Hp <= 0.f)
		{
			KillEnemy(Index, FVector2D::ZeroVector, EWS2WeaponStyle::Count, nullptr, true, Hazard);
		}
	}
}

bool AWS2Crowd::GetBossInfo(FString& OutName, FVector2D& OutWorldPosition, float& OutHpPct) const
{
	FString Kind;
	return GetBossInfo(OutName, OutWorldPosition, OutHpPct, Kind);
}

bool AWS2Crowd::GetProofBossDefId(FString& OutId) const
{
	OutId.Reset();
	for (const FEnemy& Enemy : Enemies)
	{
		if (Enemy.bAlive && Enemy.bBoss)
		{
			OutId = WS2::FDatabase::Get().Bosses[Enemy.BossIndex].Id;
			return true;
		}
	}
	return false;
}

bool AWS2Crowd::GetBossVisualBox(int32 BossDefIndex, FTransform& OutTransform, FBox& OutLocalBounds) const
{
	OutTransform = FTransform::Identity;
	OutLocalBounds = FBox(ForceInit);
	const int32* MeshIndex = BossToMesh.Find(BossDefIndex);
	if (!MeshIndex || !BossMeshes.IsValidIndex(*MeshIndex) || !BossMeshes[*MeshIndex])
	{
		return false;
	}
	UInstancedStaticMeshComponent* Mesh = BossMeshes[*MeshIndex];
	const UStaticMesh* Asset = Mesh ? Mesh->GetStaticMesh() : nullptr;
	const int32* Instance = BossInstanceIndex.Find(BossDefIndex);
	if (!Asset || !Instance || *Instance < 0 || *Instance >= Mesh->GetInstanceCount())
	{
		return false;
	}
	// The live instance transform carries the animated rotation, breathing
	// scale, height bob and wind-up pitch, so the oriented mesh box reflects
	// what the camera and the HUD clearance proof must clear.
	FTransform InstanceTransform = FTransform::Identity;
	if (!Mesh->GetInstanceTransform(*Instance, InstanceTransform, true))
	{
		return false;
	}
	const FBoxSphereBounds Bounds = Asset->GetBounds();
	if (Bounds.BoxExtent.IsNearlyZero())
	{
		return false;
	}
	OutTransform = InstanceTransform;
	OutLocalBounds = FBox(Bounds.Origin - Bounds.BoxExtent, Bounds.Origin + Bounds.BoxExtent);
	return true;
}

bool AWS2Crowd::GetBossVisualSilhouette(int32 BossDefIndex, FTransform& OutTransform, const TArray<FVector>*& OutLocalPoints) const
{
	OutTransform = FTransform::Identity;
	OutLocalPoints = nullptr;
	const int32* MeshIndex = BossToMesh.Find(BossDefIndex);
	if (!MeshIndex || !BossMeshes.IsValidIndex(*MeshIndex) || !BossMeshes[*MeshIndex])
	{
		return false;
	}
	UInstancedStaticMeshComponent* Mesh = BossMeshes[*MeshIndex];
	const UStaticMesh* Asset = Mesh ? Mesh->GetStaticMesh() : nullptr;
	const int32* Instance = BossInstanceIndex.Find(BossDefIndex);
	if (!Asset || !Instance || *Instance < 0 || *Instance >= Mesh->GetInstanceCount())
	{
		return false;
	}
	FTransform InstanceTransform = FTransform::Identity;
	if (!Mesh->GetInstanceTransform(*Instance, InstanceTransform, true))
	{
		return false;
	}
	TArray<FVector>& Points = BossSilhouettePoints.FindOrAdd(BossDefIndex);
	if (Points.Num() == 0)
	{
		// The Slate paint path runs while the renderer may already have released
		// or moved the mesh vertex buffers. Reading RenderData->LODResources here
		// crashed on Android (SIGSEGV in PositionVertexBuffer). The bounds box is
		// available on every platform and keeps the guide arrow above the boss.
		FTransform BoundsTransform = FTransform::Identity;
		FBox LocalBounds(ForceInit);
		if (GetBossVisualBox(BossDefIndex, BoundsTransform, LocalBounds))
		{
			Points.Reserve(8);
			for (int32 Corner = 0; Corner < 8; ++Corner)
			{
				Points.Add(FVector((Corner & 1) ? LocalBounds.Max.X : LocalBounds.Min.X,
					(Corner & 2) ? LocalBounds.Max.Y : LocalBounds.Min.Y,
					(Corner & 4) ? LocalBounds.Max.Z : LocalBounds.Min.Z));
			}
		}
	}
	OutTransform = InstanceTransform;
	OutLocalPoints = &Points;
	return Points.Num() > 0;
}

bool AWS2Crowd::GetBossInfo(FString& OutName, FVector2D& OutWorldPosition, float& OutHpPct,
	FString& OutKind) const
{
	OutKind.Reset();
	// Named bosses take priority over the slice elite.
	for (const FEnemy& Enemy : Enemies)
	{
		if (Enemy.bAlive && Enemy.bBoss)
		{
			const WS2::FBossDef& Def = WS2::FDatabase::Get().Bosses[Enemy.BossIndex];
			OutName = Def.Name;
			OutWorldPosition = Arena ? Arena->ArenaToWorld(Enemy.Pos) : Enemy.Pos;
			OutHpPct = Enemy.MaxHp > 0.f ? FMath::Clamp(Enemy.Hp / Enemy.MaxHp, 0.f, 1.f) : 0.f;
			OutKind = TEXT("boss");
			return true;
		}
	}
	for (const FEnemy& Enemy : Enemies)
	{
		if (!Enemy.bAlive || !Enemy.bElite || Enemy.bBoss)
		{
			continue;
		}
		const WS2::FEnemyDef& Def = WS2::FDatabase::Get().EnemyByIndex(Enemy.DefIndex);
		OutName = Def.Name;
		OutWorldPosition = Arena ? Arena->ArenaToWorld(Enemy.Pos) : Enemy.Pos;
		OutHpPct = Enemy.MaxHp > 0.f ? FMath::Clamp(Enemy.Hp / Enemy.MaxHp, 0.f, 1.f) : 0.f;
		OutKind = TEXT("elite");
		return true;
	}
	return false;
}

int32 AWS2Crowd::SpawnBurst(const WS2::FEnemyDef& Def, int32 Count, float RingRadius)
{
	if (!Arena)
	{
		return 0;
	}
	const FVector2D Center = Arena->GetCenter();
	int32 Spawned = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		const float Angle = Rng.Range(0.f, 2.f * PI);
		const float Radius = RingRadius > 0.f ? RingRadius * FMath::Sqrt(Rng.FRand()) : Rng.Range(120.f, 420.f);
		const FVector2D Pos = Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
		if (SpawnEnemy(Def, Pos) != INDEX_NONE)
		{
			++Spawned;
		}
	}
	return Spawned;
}

void AWS2Crowd::RunStatCombatProof(AWS2PlayerPawn* Shooter)
{
	const auto Trace = [](const FString& Fields)
	{
		const FString Line = WS2_PROOF_TEXT(TEXT("STAT COMBAT PROOF "), TEXT("")) + Fields;
		UE_LOG(LogWS2Crowd, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	};
	if (!HasAuthority() || !Arena || Arena->GetDef().Id != TEXT("warmerdamm") || !GetWorld() ||
		!IsValid(Shooter) || !Players.Contains(Shooter) || Shooter->bDown || Shooter->MaxHp < 10.f ||
		!Enemies.IsEmpty() || !Projectiles.IsEmpty() || !Pickups.IsEmpty() || !FreeSlots.IsEmpty() ||
		AliveCount != 0 || !KillCounts.IsValidIndex(0))
	{
		Trace(TEXT("result=fail reason=expected_empty_warmerdamm_and_live_registered_shooter"));
		return;
	}

	constexpr float Step = 0.05f;
	constexpr float ProjectileSpeed = 1100.f;
	const FVector2D Travel(ProjectileSpeed * Step, 0.f);
	const FVector2D SplashOffset(0.f, 93.f);
	const auto IsOpen = [this](FVector2D Position, float Radius)
	{
		return !Arena->ResolveCircle(Position, Radius);
	};
	FVector2D Impact = FVector2D::ZeroVector;
	for (const FVector2D& Offset : {FVector2D(-300.f, 140.f), FVector2D(300.f, -140.f),
		FVector2D(-260.f, -170.f), FVector2D(260.f, 170.f), FVector2D(-460.f, 0.f), FVector2D(460.f, 0.f)})
	{
		const FVector2D Candidate = Arena->GetCenter() + Offset;
		if (FVector2D::DistSquared(Shooter->GetArenaPos(), Candidate) > FMath::Square(180.f) &&
			IsOpen(Candidate, 35.f) && IsOpen(Candidate - Travel, 12.f) &&
			IsOpen(Candidate + Travel, 12.f) && IsOpen(Candidate + SplashOffset, 12.f))
		{
			Impact = Candidate;
			break;
		}
	}
	if (Impact.IsZero())
	{
		Trace(TEXT("result=fail reason=no_open_fixture"));
		return;
	}

	const FVector2D OtherPosition = Arena->ArenaToWorld(Impact);
	const FTransform OtherTransform(FRotator::ZeroRotator, FVector(OtherPosition.X, OtherPosition.Y, 42.f));
	AWS2PlayerPawn* Other = GetWorld()->SpawnActorDeferred<AWS2PlayerPawn>(AWS2PlayerPawn::StaticClass(),
		OtherTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Other)
	{
		Trace(TEXT("result=fail reason=other_pawn_spawn"));
		return;
	}
	Other->SetReplicates(false);
	Other->SetActorHiddenInGame(true);
	Other->FinishSpawning(OtherTransform);
	AddPlayer(Other);

	const float TestHp = Shooter->MaxHp * 0.4f;
	const float OtherHp = Other->MaxHp * 0.4f;
	Other->Hp = OtherHp;
	const bool bOtherIsNearest = NearestPlayer(Impact) == Other;

	// Keep the start of the actual run deterministic, including combat statistics and economy.
	TGuardValue<AWS2GameMode*> QuietGameMode(GameMode, nullptr);
	TGuardValue<float> QuietHit(LastHitSfxTime, TNumericLimits<float>::Max());
	TGuardValue<float> QuietCriticalHit(LastCriticalHitSfxTime, TNumericLimits<float>::Max());
	TGuardValue<float> QuietKill(LastKillSfxTime, TNumericLimits<float>::Max());
	TGuardValue<FWS2Rng> RestoreRng(Rng, Rng);
	TGuardValue<float> RestoreHp(Shooter->Hp, TestHp);
	TGuardValue<bool> RestoreDown(Shooter->bDown, false);
	TGuardValue<float> RestoreLifesteal(Shooter->LifestealPct, 50.f);
	TGuardValue<float> RestorePierce(Shooter->PierceBonus, 0.f);
	TGuardValue<float> RestoreExplosionSize(Shooter->ExplosionSizePct, 0.f);
	TGuardValue<int32> RestoreFires(ProjectileFires, ProjectileFires);
	TGuardValue<int32> RestoreHits(ProjectileHits, ProjectileHits);
	TGuardValue<int32> RestoreKills(KillCount, KillCount);
	TGuardValue<int32> RestoreArchetypeKills(KillCounts[0], KillCounts[0]);
	TGuardValue<FWS2PendingCameraImpact> RestoreImpact(PendingCameraImpact, FWS2PendingCameraImpact{});
	TGuardValue<float> RestoreHitStop(PendingHitStop, 0.f);
	int32 SavedFeedback[HitFeedbackKindCount];
	FMemory::Memcpy(SavedFeedback, HitFeedbackTotals, sizeof(SavedFeedback));

	const auto ResetFixture = [this]()
	{
		Enemies.Reset();
		FreeSlots.Reset();
		Projectiles.Reset();
		Pickups.Reset();
		Grid.Reset();
		AliveCount = 0;
	};
	const auto AddTarget = [this](const FVector2D& Position, float Hp, float Shield = 0.f, float Armor = 0.f)
	{
		FEnemy Target;
		Target.Pos = Position;
		Target.Hp = Target.MaxHp = Hp;
		Target.Shield = Target.MaxShield = Shield;
		Target.Armor = Armor;
		Target.bAlive = true;
		++AliveCount;
		return Enemies.Add(Target);
	};
	const auto Shoot = [this, &Travel, &Impact, Shooter](float Damage, float BlastRadius)
	{
		SpawnProjectileEx(Impact - Travel, FVector2D(1.f, 0.f), Damage, ProjectileSpeed, 1, 0.f,
			Shooter->GetPierceBonus(), false, 0.f, BlastRadius,
			FString(), 0.f, 0.f, 0.f, 0.f, 150.f, Shooter->GetLifestealPct(), 0.f,
			Shooter, Shooter->GetExplosionSizeMultiplier());
	};
	const auto Near = [](float Actual, float Expected) { return FMath::IsNearlyEqual(Actual, Expected, 0.001f); };

	const int32 Shielded = AddTarget(Impact, 20.f, 65.f);
	RebuildGrid();
	Shoot(40.f, 0.f);
	UpdateProjectiles(Step);
	const float ShieldHpLoss = 20.f - Enemies[Shielded].Hp;
	const float ShieldConsumed = 65.f - Enemies[Shielded].Shield;
	const float ShieldHeal = Shooter->Hp - TestHp;

	ResetFixture();
	const int32 Overkill = AddTarget(Impact, 3.f, 25.f, 8.f);
	RebuildGrid();
	Shoot(40.f, 0.f);
	UpdateProjectiles(Step);
	const float OverkillHpLoss = 3.f - FMath::Max(0.f, Enemies[Overkill].Hp);
	const float OverkillHeal = Shooter->Hp - TestHp;
	const float OtherHeal = Other->Hp - OtherHp;

	ResetFixture();
	Shooter->Hp = 0.f;
	Shooter->bDown = true;
	const int32 DownTarget = AddTarget(Impact, 20.f);
	RebuildGrid();
	Shoot(10.f, 0.f);
	UpdateProjectiles(Step);
	const float DownHp = Shooter->Hp;
	const bool bDownPreserved = Shooter->bDown;
	const bool bLifestealPass = bOtherIsNearest && Near(ShieldHpLoss, 0.f) && Near(ShieldConsumed, 40.f) &&
		Near(ShieldHeal, 0.f) && Near(OverkillHpLoss, 3.f) && Near(OverkillHeal, 1.5f) &&
		Near(OtherHeal, 0.f) && bDownPreserved && Near(DownHp, 0.f) && Near(Enemies[DownTarget].Hp, 10.f);
	Trace(FString::Printf(TEXT("case=lifesteal pass=%d nearestOther=%d shieldLoss=%.2f shieldConsumed=%.2f shieldHeal=%.2f overkillLoss=%.2f overkillHeal=%.2f otherHeal=%.2f down=%d downHp=%.2f"),
		bLifestealPass ? 1 : 0, bOtherIsNearest ? 1 : 0, ShieldHpLoss, ShieldConsumed, ShieldHeal,
		OverkillHpLoss, OverkillHeal, OtherHeal, bDownPreserved ? 1 : 0, DownHp));

	Shooter->Hp = TestHp;
	Shooter->bDown = false;
	Shooter->LifestealPct = 0.f;

	const auto FirePierce = [&](float Bonus, float& FirstLoss, float& SecondLoss)
	{
		ResetFixture();
		Shooter->PierceBonus = Bonus;
		const int32 First = AddTarget(Impact, 30.f);
		const int32 Second = AddTarget(Impact + Travel, 30.f);
		RebuildGrid();
		Shoot(10.f, 0.f);
		UpdateProjectiles(Step);
		UpdateProjectiles(Step);
		FirstLoss = 30.f - Enemies[First].Hp;
		SecondLoss = 30.f - Enemies[Second].Hp;
	};
	float BaseFirst = 0.f;
	float BaseSecond = 0.f;
	float BoostFirst = 0.f;
	float BoostSecond = 0.f;
	FirePierce(0.f, BaseFirst, BaseSecond);
	FirePierce(1.f, BoostFirst, BoostSecond);
	const bool bPiercePass = Near(BaseFirst, 10.f) && Near(BaseSecond, 0.f) &&
		Near(BoostFirst, 10.f) && Near(BoostSecond, 10.f);
	Trace(FString::Printf(TEXT("case=pierce pass=%d baseFirst=%.2f baseSecond=%.2f bonusFirst=%.2f bonusSecond=%.2f"),
		bPiercePass ? 1 : 0, BaseFirst, BaseSecond, BoostFirst, BoostSecond));

	const auto FireBlast = [&](float Bonus, float AuthoredRadius)
	{
		ResetFixture();
		Shooter->PierceBonus = 0.f;
		Shooter->ExplosionSizePct = Bonus;
		AddTarget(Impact, 50.f);
		const int32 Edge = AddTarget(Impact + SplashOffset, 50.f);
		RebuildGrid();
		Shoot(10.f, AuthoredRadius);
		UpdateProjectiles(Step);
		return 50.f - Enemies[Edge].Hp;
	};
	const float BaseSplash = FireBlast(0.f, 60.f);
	const float BoostSplash = FireBlast(50.f, 60.f);
	const float NoSplash = FireBlast(50.f, 0.f);
	const bool bBlastPass = Near(BaseSplash, 0.f) && Near(BoostSplash, 6.f) && Near(NoSplash, 0.f);
	Trace(FString::Printf(TEXT("case=blast pass=%d distance=%.0f baseRadius=60 bonusRadius=90 baseEdgeLoss=%.2f bonusEdgeLoss=%.2f noBlastEdgeLoss=%.2f"),
		bBlastPass ? 1 : 0, SplashOffset.Size(), BaseSplash, BoostSplash, NoSplash));

	ResetFixture();
	RemovePlayer(Other);
	Other->Destroy();
	FMemory::Memcpy(HitFeedbackTotals, SavedFeedback, sizeof(SavedFeedback));
	Trace(bLifestealPass && bPiercePass && bBlastPass ? TEXT("result=pass") : TEXT("result=fail"));
}

void AWS2Crowd::SpawnProjectile(const FVector2D& From, const FVector2D& Dir, float Damage, float Speed,
	int32 Pellets, float Spread, float Pierce, bool bCrit, float Knockback,
	AWS2PlayerPawn* Shooter, const FString& Origin)
{
	SpawnProjectileEx(From, Dir, Damage, Speed, Pellets, Spread, Pierce, bCrit, Knockback,
		0.f, FString(), 0.f, 0.f, 0.f, 0.f, 150.f, 0.f, 0.f,
		Shooter, 1.f, EWS2WeaponStyle::Brass, nullptr, EWS2ProjectileSilhouette::Family, nullptr, Origin);
}

int32 AWS2Crowd::SpawnProjectileEx(const FVector2D& From, const FVector2D& Dir, float Damage, float Speed,
	int32 Pellets, float Spread, float Pierce, bool bCrit, float Knockback,
	float BlastRadius, const FString& Element, float SlowTime, float BurnDps, float StunTime,
	float Chain, float ChainRange, float Lifesteal, float ArmorPierce,
	AWS2PlayerPawn* Shooter, float ExplosionRadiusScale, EWS2WeaponStyle Style, const FVector* VisualOrigin,
	EWS2ProjectileSilhouette Silhouette, const FVector2D* AimPoint, const FString& DamageOrigin,
	float SlowStrength, int32 Bounces, FName FusionId)
{
	const FVector2D NominalDir = Dir.GetSafeNormal();
	const float SplashRadius = BlastRadius > 0.f ? BlastRadius * FMath::Max(0.f, ExplosionRadiusScale) : 0.f;
	const float ProjectileSpeed = FMath::Max(1.f, Speed);
	const bool bAnchored = Arena && VisualOrigin && !VisualOrigin->ContainsNaN();
	const bool bPhysicalLaunch = bAnchored && AimPoint && !AimPoint->ContainsNaN();
	const bool bCrate = Silhouette == EWS2ProjectileSilhouette::Crate;
	if (bCrate && (!Arena || !AimPoint || AimPoint->ContainsNaN()))
	{
		return 0;
	}
	// The thrown body is wider than a bullet, while area damage starts at its landing point.
	const float ContactRadius = bCrate ? 13.f : WS2ProjectileCover::FriendlyRadius(BlastRadius);
	// Doves are a visible flock, not a pellet count. The hard limit is counted over
	// every flying dove, so two players and repeated volleys share the same three.
	int32 SpawnCount = FMath::Max(1, Pellets);
	if (bDoveProofRunning)
	{
		++DoveProofVolleys;
	}
	if (Silhouette == EWS2ProjectileSilhouette::Dove)
	{
		const int32 Requested = SpawnCount;
		const int32 Live = LiveDoveCount();
		const int32 Budget = MaxVisibleDoves - Live;
		static const bool bTraceDoves = FParse::Param(FCommandLine::Get(), TEXT("ws2dovetrace"));
		if (bTraceDoves)
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("DOVE CAP live=%d requested=%d budget=%d"),
				Live, SpawnCount, FMath::Max(0, Budget)));
		}
		if (Budget <= 0)
		{
			if (bDoveProofRunning)
			{
				++DoveProofCapped;
			}
			return 0;
		}
		SpawnCount = FMath::Min(SpawnCount, Budget);
		if (bDoveProofRunning && SpawnCount < Requested)
		{
			++DoveProofCapped;
		}
	}
	FVector2D Start = From;
	FVector2D BaseDir = NominalDir;
	if (bPhysicalLaunch)
	{
		const FVector2D Emitter = Arena->WorldToArena(FVector2D(*VisualOrigin));
		const FVector2D ToTarget = *AimPoint - Emitter;
		WS2ProjectileCover::FHit Between;
		// If the muzzle reaches past a point-blank target or through cover, sweep from the player side.
		if (FVector2D::DotProduct(ToTarget, NominalDir) > ContactRadius
			&& !WS2ProjectileCover::FirstContact(From, Emitter, ContactRadius, Arena->Blocks, Between))
		{
			Start = Emitter;
			BaseDir = ToTarget.GetSafeNormal();
		}
	}
	const FVector Origin = bAnchored ? FVector(Arena->ArenaToWorld(Start), WS2WeaponVisual::ProjectileFlightHeight) : FVector::ZeroVector;
	const FVector LaunchOffset = bAnchored && !bPhysicalLaunch ? *VisualOrigin - Origin : FVector::ZeroVector;
	const float BlendRate = bAnchored ? ProjectileSpeed / (bPhysicalLaunch ? 125.0 : 60.0 + 2.0 * LaunchOffset.Size()) : 0.f;
	static const bool bTraceLaunch = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponvisualtrace"));
	if (bTraceLaunch && bAnchored && !TracedProjectileLaunchStyles.Contains(Style))
	{
		TracedProjectileLaunchStyles.Add(Style);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("WEAPON PROJECTILE LAUNCH role=authority family=%s phase=launch visual=(%.2f,%.2f,%.2f) collision=(%.2f,%.2f) weight=1.000"),
			WS2WeaponVisual::Profile(Style).Family, VisualOrigin->X, VisualOrigin->Y, VisualOrigin->Z, Origin.X, Origin.Y));
	}
	for (int32 i = 0; i < SpawnCount; ++i)
	{
		FProjectile Projectile;
		Projectile.Pos = Start;
		const float SpreadDegrees = FMath::RadiansToDegrees(Rng.Range(-Spread, Spread));
		Projectile.Vel = BaseDir.GetRotated(SpreadDegrees).GetSafeNormal() * ProjectileSpeed;
		Projectile.LaunchOffset = LaunchOffset;
		Projectile.LaunchProgressPerSecond = BlendRate;
		Projectile.LaunchProgress = bAnchored ? 0.f : 1.f;
		Projectile.Damage = Damage;
		Projectile.Life = 1.8f + FMath::Min(1.2f, BlastRadius * 0.004f);
		Projectile.Radius = ContactRadius;
		if (bCrate)
		{
			const FVector2D Extent = Arena->GetExtent();
			const FVector2D Landing(
				FMath::Clamp(AimPoint->X, 15.0, Extent.X - 15.0), FMath::Clamp(AimPoint->Y, 15.0, Extent.Y - 15.0));
			const FVector2D Throw = Landing - Start;
			const double Duration = FMath::Clamp(Throw.Size() / ProjectileSpeed + 0.18, 0.48, 0.94);
			Projectile.Vel = Throw / Duration;
			Projectile.LaunchHeight = bAnchored ? FMath::Max(8.f, static_cast<float>(VisualOrigin->Z)) : 85.f;
			Projectile.Gravity = 1240.f;
			Projectile.RiseSpeed = (12.0 - Projectile.LaunchHeight) / Duration + 0.5 * Projectile.Gravity * Duration;
			Projectile.Life = Duration;
			if (bTraceLaunch)
			{
				WS2PackageTrace::Write(FString::Printf(
					TEXT("CRATE THROW id=%u from=(%.1f,%.1f,%.1f) aim=(%.1f,%.1f) flight=%.3f rise=%.1f"),
					NextProjectileVisualId + 1, Start.X, Start.Y, Projectile.LaunchHeight,
					Landing.X, Landing.Y, Duration, Projectile.RiseSpeed));
			}
		}
		else if (bPhysicalLaunch)
		{
			Projectile.LaunchHeight = FMath::Max(8.f, static_cast<float>(VisualOrigin->Z));
			if (Silhouette == EWS2ProjectileSilhouette::Dart)
			{
				Projectile.Gravity = 410.f;
				// Use the actual aim distance, including range upgrades. A fixed
				// short maximum made longer throws reach the ground before the target.
				const double TimeToTarget = FMath::Max(0.13, FVector2D::Distance(Start, *AimPoint) / ProjectileSpeed);
				const double ImpactHeight = 32.0;
				Projectile.RiseSpeed = (ImpactHeight - Projectile.LaunchHeight) / TimeToTarget
					+ 0.5 * Projectile.Gravity * TimeToTarget;
				const double Landing = (Projectile.RiseSpeed + FMath::Sqrt(FMath::Square(Projectile.RiseSpeed)
					+ 2.f * Projectile.Gravity * Projectile.LaunchHeight)) / Projectile.Gravity;
				// The same lifetime governs server collision and replicated flight;
				// never expire before the intended target merely due to the generic
				// bullet lifetime. Ground contact still ends missed shots.
				Projectile.Life = FMath::Min(FMath::Max(Projectile.Life, static_cast<float>(TimeToTarget + 0.05)),
					static_cast<float>(Landing));
			}
		}
		Projectile.PierceLeft = FMath::Max(0, FMath::RoundToInt(Pierce));
		Projectile.Knockback = Knockback;
		Projectile.bCrit = bCrit;
		Projectile.Style = Style;
		Projectile.FusionId = FusionId;
		Projectile.Silhouette = Silhouette;
		Projectile.BlastRadius = SplashRadius;
		Projectile.Element = Element;
		Projectile.SlowTime = SlowTime;
		Projectile.SlowStrength = SlowStrength;
		Projectile.BounceLeft = FMath::Max(0, Bounces);
		Projectile.BurnDps = BurnDps;
		Projectile.StunTime = StunTime;
		Projectile.Chain = Chain;
		Projectile.ChainRange = ChainRange;
		Projectile.Lifesteal = Lifesteal;
		// Herkunft immer speichern, nicht nur fuer Lifesteal: sonst fehlen
		// Projektil-, Ketten- und Sprengschaden ohne Lifesteal im Bericht.
		Projectile.Shooter = Shooter;
		Projectile.Origin = DamageOrigin;
		Projectile.ArmorPierce = ArmorPierce;
		Projectile.Hits.Reserve(8);
		Projectile.ProofShot = WeaponProofActiveShot;
		Projectile.VisualId = ++NextProjectileVisualId;
		Projectiles.Add(MoveTemp(Projectile));
		++ProjectileFires;
	}
	if (bDoveProofRunning)
	{
		DoveProofSpawned += SpawnCount;
	}
	return SpawnCount;
}

int32 AWS2Crowd::LiveDoveCount() const
{
	int32 Count = 0;
	for (const FProjectile& Projectile : Projectiles)
	{
		Count += Projectile.Silhouette == EWS2ProjectileSilhouette::Dove ? 1 : 0;
	}
	return Count;
}

bool AWS2Crowd::FindNearestEnemy(const FVector2D& From, float MaxRange, FVector2D& OutPosition,
	float ProjectileClearance, bool bMeasureToEnemyEdge, FVector2D* OutVelocity) const
{
	const int32 Index = FindNearestEnemyIndex(From, MaxRange, ProjectileClearance, bMeasureToEnemyEdge);
	if (Index == INDEX_NONE)
	{
		return false;
	}
	if (OutVelocity)
	{
		*OutVelocity = Enemies[Index].Vel;
	}
	OutPosition = Enemies[Index].Pos;
	return true;
}

bool AWS2Crowd::EnemyHasLineOfSight(const FVector2D& From, const FEnemy& Enemy, float ProjectileClearance) const
{
	if (ProjectileClearance < 0.f || !Arena)
	{
		return true;
	}
	const double DistSq = FVector2D::DistSquared(From, Enemy.Pos);
	const FVector2D Direction = (Enemy.Pos - From).GetSafeNormal();
	const double Reach = FMath::Max(0.0, FMath::Sqrt(DistSq) - Enemy.Radius - ProjectileClearance);
	const FVector2D Contact = From + Direction * Reach;
	WS2ProjectileCover::FHit Block;
	return !WS2ProjectileCover::FirstContact(From, Contact, ProjectileClearance, Arena->Blocks, Block)
		&& !WS2ProjectileCover::FirstContact(Contact, Enemy.Pos, 0.0, Arena->Blocks, Block);
}

bool AWS2Crowd::FindAutoAimTarget(const FVector2D& From, float MaxRange, float ProjectileClearance,
	bool bMeasureToEnemyEdge, FWS2AutoAimState& State, FVector2D& OutPosition,
	FVector2D* OutVelocity, double Now, int32 MaxPierceFollowThrough) const
{
	if (Now < 0.0)
	{
		Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	}
	const double MaxRangeSq = FMath::Square(static_cast<double>(MaxRange));
	TArray<FWS2AutoAimCandidate> Candidates;
	Candidates.Reserve(Enemies.Num());
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		const FEnemy& Enemy = Enemies[Index];
		if (!Enemy.bAlive)
		{
			continue;
		}
		const double DistSq = FVector2D::DistSquared(From, Enemy.Pos);
		if (bMeasureToEnemyEdge)
		{
			if (DistSq > FMath::Square(static_cast<double>(MaxRange + Enemy.Radius)))
			{
				continue;
			}
		}
		else if (DistSq >= MaxRangeSq)
		{
			continue;
		}
		if (!EnemyHasLineOfSight(From, Enemy, ProjectileClearance))
		{
			continue;
		}
		FWS2AutoAimCandidate Candidate;
		Candidate.Index = Index;
		Candidate.Life = Enemy.Life;
		const float CenterDistance = static_cast<float>(FMath::Sqrt(DistSq));
		Candidate.Distance = bMeasureToEnemyEdge ? FMath::Max(0.f, CenterDistance - Enemy.Radius) : CenterDistance;
		Candidate.Hp = Enemy.Hp;
		Candidate.MaxHp = Enemy.MaxHp;
		Candidate.bElite = Enemy.bElite;
		Candidate.bBoss = Enemy.bBoss;
		if (MaxPierceFollowThrough > 0 && !bMeasureToEnemyEdge && CenterDistance > 1.f)
		{
			const FVector2D Direction = (Enemy.Pos - From) / CenterDistance;
			const int32 MaxFollowThrough = FMath::Min(MaxPierceFollowThrough, 4);
			int32 Count = 0;
			for (int32 Other = 0; Other < Enemies.Num() && Count <= MaxFollowThrough; ++Other)
			{
				if (Other == Index) continue;
				const FEnemy& Body = Enemies[Other];
				if (!Body.bAlive) continue;
				const FVector2D Offset = Body.Pos - From;
				const double Along = FVector2D::DotProduct(Offset, Direction);
				if (Along <= 0.0 || Along > CenterDistance + MaxRange) continue;
				const double PerpSq = Offset.SizeSquared() - Along * Along;
				const double Reach = ProjectileClearance + Body.Radius + 2.0;
				if (PerpSq > FMath::Square(Reach)) continue;
				WS2ProjectileCover::FHit Wall;
				if (Arena && WS2ProjectileCover::FirstContact(
					From + Direction * FMath::Max(0.0, Along - Reach), Body.Pos, 0.0, Arena->Blocks, Wall))
				{
					continue;
				}
				++Count;
			}
			Candidate.ExtraBonus = WS2AutoAim::PierceFollowThroughPx * static_cast<float>(Count);
		}
		Candidates.Add(Candidate);
	}

	const FWS2AutoAimSelection Selection = WS2AutoAim::Select(Candidates, State, Now);
	if (!Candidates.IsValidIndex(Selection.CandidateIndex))
	{
		return false;
	}
	const FWS2AutoAimCandidate& Chosen = Candidates[Selection.CandidateIndex];
	if (!Enemies.IsValidIndex(Chosen.Index))
	{
		State.Reset();
		return false;
	}
	const FEnemy& Target = Enemies[Chosen.Index];
	if (!Target.bAlive || Target.Life != Chosen.Life)
	{
		State.Reset();
		return false;
	}
	OutPosition = Target.Pos;
	if (OutVelocity)
	{
		*OutVelocity = Target.Vel;
	}
	return true;
}

bool AWS2Crowd::FindAliveBossInReach(const FVector2D& From, float MaxRange, FVector2D& OutPosition,
	float ProjectileClearance) const
{
	double BestDistSq = TNumericLimits<double>::Max();
	int32 BestIndex = INDEX_NONE;
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		const FEnemy& Enemy = Enemies[Index];
		if (!Enemy.bAlive || !Enemy.bBoss)
		{
			continue;
		}
		const double DistSq = FVector2D::DistSquared(From, Enemy.Pos);
		if (DistSq > FMath::Square(static_cast<double>(MaxRange + Enemy.Radius)) || DistSq >= BestDistSq)
		{
			continue;
		}
		if (!EnemyHasLineOfSight(From, Enemy, ProjectileClearance))
		{
			continue;
		}
		BestDistSq = DistSq;
		BestIndex = Index;
	}
	if (BestIndex == INDEX_NONE)
	{
		return false;
	}
	OutPosition = Enemies[BestIndex].Pos;
	return true;
}

bool AWS2Crowd::FindProofFocusTarget(const FVector2D& From, float Reach, float AddThreatRange, FVector2D& OutPosition,
	float ProjectileClearance) const
{
	// Proof bot: a living boss in reach gets the attack, so measured boss
	// kill times show the build's damage instead of the add horde. A small
	// close-add guard (non-melee) only clears enemies about to touch the bot.
	if (AddThreatRange > 0.f)
	{
		// Shield sources are cleared across the whole summon ring so they cannot
		// shield the boss before they walk into the close-add guard.
		const double ShieldRange = FMath::Min(static_cast<double>(Reach),
			FMath::Max(static_cast<double>(AddThreatRange), 520.0));
		double BestThreatSq = TNumericLimits<double>::Max();
		double BestShieldSq = TNumericLimits<double>::Max();
		int32 BestThreat = INDEX_NONE;
		int32 BestShield = INDEX_NONE;
		for (int32 Index = 0; Index < Enemies.Num(); ++Index)
		{
			const FEnemy& Enemy = Enemies[Index];
			if (!Enemy.bAlive || Enemy.bBoss)
			{
				continue;
			}
			const double DistSq = FVector2D::DistSquared(From, Enemy.Pos);
			const FString& AI = WS2::FDatabase::Get().EnemyByIndex(Enemy.DefIndex).AI;
			const bool bShieldSource = AI == TEXT("shielded") || AI == TEXT("aura");
			const double Range = bShieldSource ? ShieldRange : static_cast<double>(AddThreatRange);
			if (DistSq > FMath::Square(Range + Enemy.Radius))
			{
				continue;
			}
			if (!EnemyHasLineOfSight(From, Enemy, ProjectileClearance))
			{
				continue;
			}
			if (bShieldSource)
			{
				if (DistSq < BestShieldSq)
				{
					BestShieldSq = DistSq;
					BestShield = Index;
				}
			}
			else if (DistSq < BestThreatSq)
			{
				BestThreatSq = DistSq;
				BestThreat = Index;
			}
		}
		const int32 Chosen = BestShield != INDEX_NONE ? BestShield : BestThreat;
		if (Chosen != INDEX_NONE)
		{
			OutPosition = Enemies[Chosen].Pos;
			return true;
		}
	}
	if (FindAliveBossInReach(From, Reach, OutPosition, ProjectileClearance))
	{
		return true;
	}
	const int32 Index = FindNearestEnemyIndex(From, Reach, ProjectileClearance, false);
	if (Index == INDEX_NONE)
	{
		return false;
	}
	OutPosition = Enemies[Index].Pos;
	return true;
}

bool AWS2Crowd::FindBestPierceTarget(const FVector2D& From, float MaxRange, float ProjectileClearance,
	int32 MaxPierce, FVector2D& OutPosition, FVector2D* OutVelocity) const
{
	if (!Arena || MaxPierce < 1)
	{
		return FindNearestEnemy(From, MaxRange, OutPosition, ProjectileClearance, false, OutVelocity);
	}
	const int32 MaxFollowThrough = FMath::Min(MaxPierce, 4);
	const double MaxRangeSq = FMath::Square(static_cast<double>(MaxRange));
	int32 BestIndex = INDEX_NONE;
	int32 BestCount = 0;
	double BestDistSq = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		const FEnemy& Aimed = Enemies[Index];
		if (!Aimed.bAlive)
		{
			continue;
		}
		const double DistSq = FVector2D::DistSquared(From, Aimed.Pos);
		if (DistSq >= MaxRangeSq)
		{
			continue;
		}
		const FVector2D Direction = (Aimed.Pos - From).GetSafeNormal();
		if (Direction.IsNearlyZero())
		{
			continue;
		}
		WS2ProjectileCover::FHit Wall;
		if (WS2ProjectileCover::FirstContact(From, Aimed.Pos, ProjectileClearance, Arena->Blocks, Wall))
		{
			continue;
		}
		const double AimDistance = FMath::Sqrt(DistSq);
		int32 Count = 0;
		for (int32 Other = 0; Other < Enemies.Num() && Count <= MaxFollowThrough; ++Other)
		{
			const FEnemy& Body = Enemies[Other];
			if (Other == Index || !Body.bAlive)
			{
				continue;
			}
			const FVector2D Offset = Body.Pos - From;
			const double Along = FVector2D::DotProduct(Offset, Direction);
			if (Along <= 0.0 || Along > AimDistance + MaxRange)
			{
				continue;
			}
			const double PerpSq = Offset.SizeSquared() - Along * Along;
			const double Reach = ProjectileClearance + Body.Radius + 2.0;
			if (PerpSq > FMath::Square(Reach))
			{
				continue;
			}
			if (WS2ProjectileCover::FirstContact(From + Direction * FMath::Max(0.0, Along - Reach),
				Body.Pos, 0.0, Arena->Blocks, Wall))
			{
				continue;
			}
			++Count;
		}
		// A line without a follow-through body is no better than nearest-body aim
		// and must not pull fire away from a closer threat.
		if (Count > BestCount || (Count == BestCount && Count > 0 && DistSq < BestDistSq))
		{
			BestCount = Count;
			BestDistSq = DistSq;
			BestIndex = Index;
		}
	}
	if (BestIndex == INDEX_NONE || BestCount == 0)
	{
		return FindNearestEnemy(From, MaxRange, OutPosition, ProjectileClearance, false, OutVelocity);
	}
	OutPosition = Enemies[BestIndex].Pos;
	if (OutVelocity)
	{
		*OutVelocity = Enemies[BestIndex].Vel;
	}
	return true;
}

int32 AWS2Crowd::FindNearestEnemyIndex(const FVector2D& From, float MaxRange, float ProjectileClearance,
	bool bMeasureToEnemyEdge) const
{
	double BestDistSq = bMeasureToEnemyEdge ? TNumericLimits<double>::Max()
		: FMath::Square(static_cast<double>(MaxRange));
	int32 BestIndex = INDEX_NONE;
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		const FEnemy& Enemy = Enemies[Index];
		if (!Enemy.bAlive)
		{
			continue;
		}
		const double DistSq = FVector2D::DistSquared(From, Enemy.Pos);
		if (DistSq >= BestDistSq || (bMeasureToEnemyEdge
			&& DistSq > FMath::Square(static_cast<double>(MaxRange + Enemy.Radius))))
		{
			continue;
		}
		if (!EnemyHasLineOfSight(From, Enemy, ProjectileClearance))
		{
			continue;
		}
		BestDistSq = DistSq;
		BestIndex = Index;
	}
	return BestIndex;
}

bool AWS2Crowd::FindBullseyeTarget(const FVector2D& From, float MaxRange, int32& OutSlot,
	uint64& OutLife, FVector2D& OutPosition) const
{
	const int32 Index = FindNearestEnemyIndex(From, MaxRange, 2.f, false);
	if (Index == INDEX_NONE)
	{
		return false;
	}
	OutSlot = Index;
	OutLife = Enemies[Index].Life;
	OutPosition = Enemies[Index].Pos;
	return true;
}

bool AWS2Crowd::GetBullseyeTarget(int32 Slot, uint64 Life, FVector2D& OutPosition) const
{
	if (Life == 0 || !Enemies.IsValidIndex(Slot) || !Enemies[Slot].bAlive || Enemies[Slot].Life != Life)
	{
		return false;
	}
	OutPosition = Enemies[Slot].Pos;
	return true;
}

bool AWS2Crowd::HitBullseyeTarget(int32 Slot, uint64 Life, const FVector2D& From, float VolleyDamage,
	FVector2D& OutPosition, float& OutDamageDealt, AWS2PlayerPawn* Shooter, const FString& Origin)
{
	if (!HasAuthority() || !GetBullseyeTarget(Slot, Life, OutPosition))
	{
		return false;
	}
	// All twelve darts arrive together. Resolve their damage as one event so a
	// lethal volley can award a defeat only once.
	OutDamageDealt = DamageEnemy(Slot, VolleyDamage, true, (OutPosition - From).GetSafeNormal(), 0.f,
		FString(), 0.f, 0.f, 0.f, 0.f, false, EWS2WeaponStyle::Brass, nullptr, Shooter, true, Origin);
	RegisterHit(WS2Dart::MagazineSize - 1);
	return true;
}

void AWS2Crowd::CreditPickup(AWS2PlayerPawn* Collector, int64 Amount, TOptional<FVector> WorldOrigin)
{
	if (!HasAuthority() || !IsValid(GameMode) || GameMode->HasFinishedRun() || Amount <= 0)
	{
		return;
	}
	// An individual balance at its limit must not block a teammate's payout.
	const int64 BankRoom = GameMode->GetMaterialPayoutCapacity();
	int32 Payable = static_cast<int32>(FMath::Min(Amount, BankRoom));
	if (Payable <= 0)
	{
		return;
	}
	AWS2PlayerController* Controller = IsValid(Collector)
		? Collector->GetController<AWS2PlayerController>() : nullptr;
	if (IsValid(Controller))
	{
		const int64 ReceiptRoom = FMath::Clamp<int64>(
			static_cast<int64>(MAX_int32) - Controller->RecordMaterialPickup(0), 0, MAX_int32);
		const int32 Attributed = static_cast<int32>(FMath::Min<int64>(Payable, ReceiptRoom));
		if (Attributed > 0)
		{
			GameMode->CollectMaterials(Collector, Attributed, WorldOrigin);
			Payable -= Attributed;
		}
	}
	if (Payable > 0 && IsValid(GameMode) && !GameMode->HasFinishedRun())
	{
		// The team receives the rest even when no controller can record it.
		GameMode->CollectMaterials(nullptr, Payable);
	}
}

void AWS2Crowd::ClearCompletedWave(bool bKeepBossDefeat)
{
	if (HasAuthority() && IsValid(GameMode))
	{
		for (const TPair<TWeakObjectPtr<AWS2PlayerPawn>, int64>& Credit : ExpiredPickupCredits)
		{
			CreditPickup(Credit.Key.Get(), Credit.Value);
		}
		CreditPickup(nullptr, UnattributedExpiredPickupCredits);
		for (const FPickup& Pickup : Pickups)
		{
			// Use the same nearest-player attribution as a normal pickup. The
			// shared material bank is still credited if no pawn remains valid.
			CreditPickup(NearestPlayer(Pickup.Pos), Pickup.Amount);
		}
	}
	ClearAll(bKeepBossDefeat);
}

void AWS2Crowd::ClearAll(bool bKeepBossDefeat)
{
#if !UE_BUILD_SHIPPING
	if (!WaveApproachObservations.IsEmpty())
	{
		AbortWaveApproaches();
	}
#endif
	if (!bKeepBossDefeat)
	{
		BossDefeatCue = {};
		ClearBossDefeatRender();
		bBossDefeatVisible = false;
	}
	for (FEnemy& Enemy : Enemies)
	{
		CancelBossWarning(Enemy, TEXT("reset"));
		CancelEnemyMelee(Enemy, TEXT("reset"));
		CancelEnemyShooter(Enemy, TEXT("reset"));
		CancelEnemyMortar(Enemy, TEXT("reset"));
		Enemy.bAlive = false;
	}
	for (FBossRuntime& Runtime : BossRuntimes)
	{
		Runtime.EnemySlot = INDEX_NONE;
	}
	BossSummons.Reset();
	PendingCrowdSpawns.Reset();
	BossShieldVisualStates.Reset();
	PendingBossAbilityAnnouncements.Reset();
	DamageNumbers.Reset();
	if (AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr)
	{
		if (!NetState->CrowdSpawnTelegraphs.IsEmpty())
		{
			NetState->CrowdSpawnTelegraphs.Reset();
			NetState->ForceNetUpdate();
		}
	}
	FreeSlots.Reset();
	Enemies.Reset();
	Grid.Reset();
	Projectiles.Reset();
	EnemyProjectiles.Reset();
	Pickups.Reset();
	ExpiredPickupCredits.Reset();
	UnattributedExpiredPickupCredits = 0;
	BossVolleyNextHitAt.Reset();
	BossVolleyClock = 0.0;
	AliveCount = 0;
	MeleeCadences.Reset();
	MeleeCues.Reset();
	ShooterCadences.Reset();
	ShooterCues.Reset();
	MortarCues.Reset();
	DangerCues.Reset();
	RenderDangerLanguage();
	BossSignatureCues.Reset();
	ClearBossSignatureRender();
	WeaponUpgradeCues.Reset();
	ClearWeaponUpgradeRender();
	CoopSignalCues.Reset();
	ClearCoopSignalRender();
	HealCues.Reset();
	RenderHealCues(HealCues);
	ClearFactionBadges();
	for (UInstancedStaticMeshComponent* Mesh : EnemyMeshes)
	{
		if (Mesh)
		{
			Mesh->ClearInstances();
		}
	}
	for (UInstancedStaticMeshComponent* Mesh : BossMeshes)
	{
		if (Mesh)
		{
			Mesh->ClearInstances();
		}
	}
	BossInstanceIndex.Reset();
	ClearWeaponProjectileRender();
	LaserOrbitStates.Reset();
	bLaserOrbitFeedback = false;
	ActiveWeaponFx.Reset();
	ActiveEnemyDefeats.Reset();
	RenderEnemyDefeats({});
	NetWeaponFx.Reset();
	RenderWeaponEffects(NetWeaponFx);
	ClearEnemyShotMeshes();
	if (PickupMesh)
	{
		PickupMesh->ClearInstances();
	}
	ClearHitFeedbackMeshes();
	EnemyGaits.Reset();
	PendingGaitLife = 0;
	PendingGaitSpeed = 0.f;
	NetEnemies.Rows.Reset();
	NetEnemies.SampleAt = 0.0;
	NetProjectiles.Rows.Reset();
	NetProjectiles.SampleAt = 0.0;
	NetShots.Reset();
	NetPickups.Reset();
	NetAliveCount = 0;
	ForceNetUpdate();
}

void AWS2Crowd::ResetForRun()
{
	ClearAll();
	Rng = FWS2Rng(0x51EDC0DEull);
	SpawnCounts.Init(0, SpawnCounts.Num());
	KillCounts.Init(0, KillCounts.Num());
	BossRuntimes.Reset();
	MaxEnemyRadius = 12.f;
	PeakEnemies = ProjectileFires = ProjectileHits = KillCount = OverlapPairs = 0;
	ProjectileWallHits = ProjectileMisses = ProjectileExpires = 0;
	WeaponProofTargets.Reset();
	WeaponProofNextShot = 1;
	WeaponProofActiveShot = 0;
	WorstOverlap = ElapsedTime = NetSnapshotTimer = 0.f;
	PendingHitStop = 0.f;
	PendingCameraImpact = {};
	LastHitSfxTime = LastCriticalHitSfxTime = LastKillSfxTime = LastPickupSfxTime = -1.f;
	LastCoverRicochetAt = LastCoverSplashAt = -1.0;
	for (int32 Index = 0; Index < HitFeedbackKindCount; ++Index)
	{
		HitFeedbackTotals[Index] = HitFeedbackPeak[Index] = 0;
		bHitFeedbackLogged[Index] = bHitFeedbackShotRequested[Index] = false;
	}
	RunWeaponDamageByWeaponId.Reset();
	RunAbilityDamageByPlayer.Reset();
	RunUnattributedDamageByPlayer.Reset();
	// Warning serials belong to the connection, so clients cannot confuse a new warning with an old one.
}

void AWS2Crowd::RebuildGrid()
{
	Grid.Reset();
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		if (Enemies[Index].bAlive)
		{
			Grid.Insert(Index, Enemies[Index].Pos);
		}
	}
}

void AWS2Crowd::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority())
	{
		RenderClientEnemies(DeltaSeconds);
		if (bNetGroundObjectsDirty)
		{
			RenderNetGroundObjects();
		}
		RenderClientProjectiles(DeltaSeconds);
					RenderDangerLanguage();
		{
			const double SignatureNow = BossSignatureNow();
			BossSignatureCues.RemoveAll([SignatureNow](const FWS2BossSignatureCue& Cue) { return SignatureNow >= Cue.EndsAt; });
			RenderBossSignatures();
			const double UpgradeNow = WeaponUpgradeNow();
			WeaponUpgradeCues.RemoveAll([UpgradeNow](const FWS2WeaponUpgradeCue& Cue) { return UpgradeNow >= Cue.EndsAt; });
			RenderWeaponUpgrades();
			const double CoopNow = CoopSignalNow();
			CoopSignalCues.RemoveAll([CoopNow](const FWS2CoopSignalCue& Cue) { return CoopNow >= Cue.EndsAt; });
			RenderCoopSignals();
		}
		RenderHealCues(HealCues);
		const bool bBossDefeatShot = UpdateBossDefeat();
		UpdateLocalCitySightlines(DeltaSeconds, bBossDefeatShot);
		RenderWeaponEffects(NetWeaponFx);
		RenderEnemyDefeats(NetWeaponFx);
		RenderSpawnTelegraphs();
#if !UE_BUILD_SHIPPING
		// Dev-only client check: every replicated stream must be drawn from the
		// pipe of its own ring slot on this client, not from a stale world point.
		static const bool bMuzzleClientTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2muzzleclienttrace"));
		if (bMuzzleClientTrace && !NetWeaponFx.IsEmpty())
		{
			static double NextClientTrace = 0.0;
			static int32 ClientTraceCount = 0;
			const double ClientNow = GetWorld()->GetTimeSeconds();
			if (ClientNow >= NextClientTrace && ClientTraceCount < 240)
			{
				NextClientTrace = ClientNow + 0.25;
				++ClientTraceCount;
				int32 Streams = 0;
				FString Line;
				for (const FWS2WeaponFx& Fx : NetWeaponFx)
				{
					if (Fx.WaterHoseSeconds <= 0.f || !Fx.WaterHoseOwner)
					{
						continue;
					}
					++Streams;
					const FString Id = Fx.WaterHoseId.IsNone() ? FString(TEXT("loeschwasser")) : Fx.WaterHoseId.ToString();
					const TOptional<FVector> Rendered = Fx.WaterHoseOwner->GetRenderedWeaponEmitter(Id, EWS2WeaponStyle::Water, Fx.WaterHoseSlot);
					const UStaticMeshComponent* Comp = Fx.WaterHoseOwner->GetRenderedWeaponComponent(Id, Fx.WaterHoseSlot);
					const FVector Start(Fx.Start.X, Fx.Start.Y, Fx.StartHeight);
					double TipDelta = -1.0;
					if (Comp && Comp->GetStaticMesh() && Rendered.IsSet())
					{
						const FBox Box = Comp->GetStaticMesh()->GetBoundingBox();
						const FVector Size = Box.GetSize();
						int32 Axis = 0;
						if (Size.Y > Size[Axis]) Axis = 1;
						if (Size.Z > Size[Axis]) Axis = 2;
						FVector Local = WS2WeaponVisual::MuzzleLocal(Id, EWS2WeaponStyle::Water);
						Local[Axis] = Box.Max[Axis];
						TipDelta = FVector::Dist(Rendered.GetValue(), Comp->GetComponentTransform().TransformPosition(Local));
					}
					Line += FString::Printf(TEXT(" slot=%d id=%s start=(%.2f,%.2f,%.2f) rendered=%s tip_delta=%.3f"),
						Fx.WaterHoseSlot, *Id, Start.X, Start.Y, Start.Z,
						Rendered.IsSet() ? *FString::Printf(TEXT("(%.2f,%.2f,%.2f)"), Rendered->X, Rendered->Y, Rendered->Z) : TEXT("none"),
						TipDelta);
				}
				WS2PackageTrace::Write(FString::Printf(WS2_PROOF_TEXT(TEXT("MUZZLE PROOF CLIENT role=client time=%.3f streams=%d fx=%d%s"), TEXT("%.3f%d%d%s")),
					ClientNow, Streams, NetWeaponFx.Num(), *Line));
			}
		}
#endif
		return;
	}
	if (!Arena || Players.Num() == 0 || (GameMode && GameMode->HasFinishedRun()))
	{
		HealCues.Reset();
		RenderHealCues(HealCues);
		RenderWeaponEffects({});
		RenderEnemyDefeats({});
		DangerCues.Reset();
		RenderDangerLanguage();
		BossSignatureCues.Reset();
		ClearBossSignatureRender();
		WeaponUpgradeCues.Reset();
		ClearWeaponUpgradeRender();
		UpdateLocalCitySightlines(DeltaSeconds, false);
		return;
	}
	if (!Player)
	{
		Player = NearestPlayer(Arena->GetCenter());
	}

	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	if (Dt <= 0.f)
	{
		return;
	}
	ElapsedTime += Dt;

#if !UE_BUILD_SHIPPING
	PrepareEnemyVisualProof();
#endif
	// Verification-only: one authored mortar so its ground cue can be captured
	// without waiting for the random wave roster to roll it.
	static const bool bMortarDemo = FParse::Param(FCommandLine::Get(), TEXT("ws2mortardemo"));
	static bool bMortarDemoSpawned = false;
	if (bMortarDemo && !bMortarDemoSpawned && GameMode && GameMode->IsRunStarted() && Player)
	{
		if (const WS2::FEnemyDef* MortarDef = WS2::FDatabase::Get().FindEnemy(TEXT("mortar")))
		{
			const int32 Slot = SpawnEnemy(*MortarDef, Player->GetArenaPos() + FVector2D(260.0, 0.0));
			if (Enemies.IsValidIndex(Slot))
			{
				Enemies[Slot].FireTimer = 0.10f;
				bMortarDemoSpawned = true;
			}
		}
	}
#if !UE_BUILD_SHIPPING
	StepBossWarningProof();
	StepReleaseProof();
	StepEnemyMeleeProof(Dt);
	StepShooterProof(Dt);
	StepDoveProof(Dt);
	const bool bCoverProof = StepEnemyProjectileCoverProof() || StepProjectileCoverProof();
	const bool bProofHoldsEnemyUpdate = !bCoverProof && !StepHealProof() && !StepHitFeedbackProof(Dt);
#else
	constexpr bool bCoverProof = false;
	constexpr bool bProofHoldsEnemyUpdate = true;
#endif
	if (bProofHoldsEnemyUpdate)
	{
		RebuildGrid();
		UpdateEnemies(Dt);
#if !UE_BUILD_SHIPPING
		if (!WaveApproachObservations.IsEmpty())
		{
			SampleWaveApproaches();
		}
#endif
	}
	if (GameMode && GameMode->HasFinishedRun())
	{
		RenderCoopSignals();
		return;
	}
#if !UE_BUILD_SHIPPING
	StepEnemyNavigationProof(Dt);
#endif
	for (const FBossSummonRequest& Summon : BossSummons)
	{
		SummonForBoss(Summon.Origin, Summon.Id, Summon.DamageScale, Summon.AddAI);
	}
	BossSummons.Reset();
	TickPendingCrowdSpawns();
	if (!bCoverProof)
	{
		UpdateProjectiles(Dt);
	}
	UpdateEnemyProjectiles(Dt);
	if (GameMode && GameMode->HasFinishedRun())
	{
		RenderCoopSignals();
		return;
	}
	AdvanceMortarCues(GetWorld()->GetTimeSeconds());
	if (GameMode && GameMode->HasFinishedRun())
	{
		RenderCoopSignals();
		return;
	}
	UpdatePickups(Dt);
	{
		// Sustained LaserOrbit: one pro-rata sweep check per interval per owner
		// at the owner's live position and the server clock the renderer uses.
		// Expired, downed or removed owners are pruned first.
		const double OrbitNow = LaserOrbitNow();
		PruneLaserOrbitStates(OrbitNow);
		for (FLaserOrbitState& State : LaserOrbitStates)
		{
			AWS2PlayerPawn* OrbitOwner = State.Owner.Get();
			if (OrbitOwner && OrbitNow >= State.NextCheckAt)
			{
				ApplyLaserOrbitCheck(State, OrbitOwner->GetArenaPos(), OrbitNow, nullptr);
			}
		}
	}
	UpdateRender();
	const bool bBossDefeatShot = UpdateBossDefeat();
	UpdateLocalCitySightlines(DeltaSeconds, bBossDefeatShot);
	const float DangerNow = GetWorld()->GetTimeSeconds();
	if (DangerCues.RemoveAll([DangerNow](const FWS2DangerCue& Cue) { return DangerNow >= Cue.EndsAt; }) > 0)
	{
		ForceNetUpdate();
	}
	const double SignatureNow = BossSignatureNow();
	if (BossSignatureCues.RemoveAll([SignatureNow](const FWS2BossSignatureCue& Cue) { return SignatureNow >= Cue.EndsAt; }) > 0)
	{
		ForceNetUpdate();
	}
	const double UpgradeNow = WeaponUpgradeNow();
	if (WeaponUpgradeCues.RemoveAll([UpgradeNow](const FWS2WeaponUpgradeCue& Cue) { return UpgradeNow >= Cue.EndsAt; }) > 0)
	{
		ForceNetUpdate();
	}
	const double CoopNow = CoopSignalNow();
	if (CoopSignalCues.RemoveAll([CoopNow](const FWS2CoopSignalCue& Cue) { return CoopNow >= Cue.EndsAt; }) > 0)
	{
		ForceNetUpdate();
	}
	RenderDangerLanguage();
	RenderBossSignatures();
	RenderWeaponUpgrades();
	RenderCoopSignals();
	RenderSpawnTelegraphs();
	const float Now = GetWorld()->GetTimeSeconds();
	HealCues.RemoveAll([Now](const FWS2EnemyHealCue& Cue) { return Now - Cue.StartedAt >= WS2EnemyHeal::Life; });
	RenderHealCues(HealCues);
#if !UE_BUILD_SHIPPING
	CaptureEnemyVisualProof();
#endif

	// A solo run has no consumer for the replicated crowd arrays. Retain the
	// fractional frame on hosts, so 30 Hz rendering still samples at 20 Hz.
	if (GetNetMode() != NM_Standalone)
	{
		constexpr float Interval = static_cast<float>(WS2SnapshotMotion::SnapshotInterval);
		NetSnapshotTimer += Dt;
		if (NetSnapshotTimer >= Interval)
		{
			// A forced boss-death sample or a hitch must only send once this tick.
			NetSnapshotTimer = FMath::Fmod(NetSnapshotTimer, Interval);
			UpdateNetSnapshot();
		}
	}
}

static void ClampEnemyStepAgainstPlayer(FVector2D& EnemyPos, const FVector2D& MotionStart,
	const FVector2D& PlayerPos, float MinDist)
{
	const double MinDistSq = FMath::Square(static_cast<double>(MinDist));
	if (FVector2D::DistSquared(MotionStart, PlayerPos) <= MinDistSq)
	{
		// The player walked into this body: the enemy must not be shoved away.
		EnemyPos = MotionStart;
		return;
	}
	if (FVector2D::DistSquared(EnemyPos, PlayerPos) >= MinDistSq)
	{
		return;
	}
	const FVector2D Motion = EnemyPos - MotionStart;
	const FVector2D FromPlayer = MotionStart - PlayerPos;
	const double A = Motion.SizeSquared();
	const double B = 2.0 * FVector2D::DotProduct(FromPlayer, Motion);
	const double C = FromPlayer.SizeSquared() - MinDistSq;
	const double Disc = B * B - 4.0 * A * C;
	if (A <= 1e-12 || Disc < 0.0)
	{
		EnemyPos = MotionStart;
		return;
	}
	const double T = FMath::Clamp((-B - FMath::Sqrt(Disc)) / (2.0 * A), 0.0, 1.0);
	EnemyPos = MotionStart + Motion * static_cast<float>(T);
}

int32 AWS2Crowd::GetSwarmAgentCount() const
{
	int32 Count = 0;
	for (const FEnemy& Enemy : Enemies)
	{
		if (Enemy.bAlive && Enemy.bSwarmAgent)
		{
			++Count;
		}
	}
	return Count;
}

void AWS2Crowd::UpdateEnemies(float Dt)
{
#if !UE_BUILD_SHIPPING
	const WS2FrameProbe::FScope Timing(WS2FrameProbe::EScope::EnemySimulation);
#endif
	if (EnemyNavigation && AliveCount > 0)
	{
		float BossRadius = 0.f;
		for (const FBossRuntime& Runtime : BossRuntimes)
		{
			if (!Runtime.bDefeated && Enemies.IsValidIndex(Runtime.EnemySlot))
			{
				BossRadius = FMath::Max(BossRadius, Enemies[Runtime.EnemySlot].Radius);
			}
		}
		TArray<FBox2D, TInlineAllocator<32>> Blockers;
		for (const AWS2Arena::FBlock& Block : Arena->Blocks)
		{
			Blockers.Emplace(Block.Min, Block.Max);
		}
		TArray<FVector2D, TInlineAllocator<4>> Targets;
		for (const AWS2PlayerPawn* Candidate : Players)
		{
			Targets.Add(IsValid(Candidate) ? Candidate->GetArenaPos() : FVector2D::ZeroVector);
		}
#if !UE_BUILD_SHIPPING
		const WS2FrameProbe::FScope NavigationTiming(WS2FrameProbe::EScope::Navigation);
#endif
		EnemyNavigation->Update(Arena->GetExtent(), Blockers, Targets, Dt, BossRadius);
	}

	const float Now = GetWorld()->GetTimeSeconds();
	static const bool bTraceBossNavigation = []
	{
		int32 Enabled = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2bossnavtrace="), Enabled) && Enabled > 0;
	}();
	static const bool bTraceSlowMove = FParse::Param(FCommandLine::Get(), TEXT("ws2slowtrace"));
	static int32 SlowMoveTraceCount = 0;
	static double NextSlowMoveTraceAt = 0.0;
	UpdateBossArena(Dt);
	FString BossArenaState;
	FString BossArenaName;
	FString BossArenaAddAI;
	if (!GetActiveBossArenaInfo(BossArenaState, BossArenaName, BossArenaAddAI)) { BossArenaState.Reset(); }
	FVector2D BossAnchor = Arena ? Arena->GetCenter() : FVector2D::ZeroVector;
	for (const FEnemy& BossCandidate : Enemies)
	{
		if (BossCandidate.bAlive && BossCandidate.bBoss) { BossAnchor = BossCandidate.Pos; break; }
	}
	TArray<int32> Neighbors;
	// Simple boid steering updates one quarter of the swarm agents per frame.
	const int32 SwarmFrame = SwarmPhase++ & 3;
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		FEnemy& Enemy = Enemies[Index];
		if (!Enemy.bAlive)
		{
			continue;
		}
		if (Enemy.BrescheFeedback > 0.f)
		{
			WS2StatusGlyphs::TickPressurePulse(Enemy.BrescheFeedback, Dt);
		}
		AWS2PlayerPawn* TargetPlayer = NearestPlayer(Enemy.Pos);
		if (!TargetPlayer)
		{
			CancelEnemyMelee(Enemy, TEXT("target"));
			CancelEnemyShooter(Enemy, TEXT("target"));
			CancelEnemyMortar(Enemy, TEXT("target"));
			if (Enemy.HasCommittedBossMotion())
			{
				CancelBossWarning(Enemy, TEXT("target"));
				Enemy.ActiveBossCharge.Reset();
			}
			continue;
		}
		const FVector2D PlayerPos = TargetPlayer->GetArenaPos();
		const float PlayerRadius = TargetPlayer->GetRadius();

		if (Enemy.AbilityMarkTime > 0.f)
		{
			Enemy.AbilityMarkTime = FMath::Max(0.f, Enemy.AbilityMarkTime - Dt);
		}
		WS2CombatDepth::TickBresche(Enemy.Bresche, Dt);
		const bool bAbilityStunned = Enemy.AbilityStunTime > 0.f;
		if (bAbilityStunned)
		{
			Enemy.AbilityStunTime = FMath::Max(0.f, Enemy.AbilityStunTime - Dt);
		}
		if (Enemy.HasteTime > 0.f)
		{
			Enemy.HasteTime = FMath::Max(0.f, Enemy.HasteTime - Dt);
			if (Enemy.HasteTime <= 0.f)
			{
				Enemy.HasteMul = 1.f;
			}
		}

		if (Enemy.BurnTime > 0.f)
		{
			Enemy.BurnTime = FMath::Max(0.f, Enemy.BurnTime - Dt);
			DamageEnemy(Index, Enemy.BurnDps * Dt, false, FVector2D::ZeroVector, 0.f, FString(),
				0.f, 0.f, 0.f, 0.f, true, Enemy.BurnStyle, nullptr, Enemy.BurnShooter.Get(), true, Enemy.BurnOrigin);
			if (Enemy.BurnTime == 0.f)
			{
				Enemy.BurnDps = 0.f;
				Enemy.BurnStyle = EWS2WeaponStyle::Count;
				Enemy.BurnOrigin.Reset();
			}
			if (!Enemies[Index].bAlive)
			{
				continue;
			}
		}

		const FVector2D ToPlayer = PlayerPos - Enemy.Pos;
		const float Dist = ToPlayer.Size();
		const FVector2D ChaseDir = Dist > 1.f ? ToPlayer / Dist : FVector2D::ZeroVector;

		const bool bHeldAtStart = Enemy.HasCommittedBossMotion();
		if (bAbilityStunned && bHeldAtStart)
		{
			CancelBossWarning(Enemy, TEXT("stun"));
			Enemy.ActiveBossCharge.Reset();
			Enemy.FireTimer = FMath::Max(0.3f, Enemy.FireTimer);
		}
		if (!bAbilityStunned)
		{
			if (Enemy.bBoss)
			{
				UpdateBoss(Enemy, Index, Dt, PlayerPos);
			}
			else
			{
				UpdateEnemyProfile(Enemy, Dt, PlayerPos, Dist);
			}
		}

		const float ActiveSlowStrength = Enemy.SlowStrength > 0.f ? Enemy.SlowStrength : DefaultSlowStrength;
		const float SlowFactor = Enemy.SlowTime > 0.f
			? 1.f - FMath::Clamp(ActiveSlowStrength, 0.f, MaxSlowStrength) : 1.f;
		if (Enemy.SlowTime > 0.f)
		{
			Enemy.SlowTime = FMath::Max(0.f, Enemy.SlowTime - Dt);
			if (Enemy.SlowTime <= 0.f)
			{
				Enemy.SlowStrength = 0.f;
			}
		}

		if (bHeldAtStart || Enemy.HasCommittedBossMotion() || !Enemy.bAlive)
		{
			Enemy.HitFeedbackTime = FMath::Max(0.f, Enemy.HitFeedbackTime - Dt);
			continue;
		}

		FVector2D MoveDir = ChaseDir;
		float SpeedMul = 1.f;
		bool bSeekPlayer = false;
		const bool bWeaponShocked = Enemy.ShockTime > 0.f;
		if (bWeaponShocked)
		{
			Enemy.ShockTime = FMath::Max(0.f, Enemy.ShockTime - Dt);
		}
		const bool bMeleeWindup = Enemy.MeleeKind != EWS2MeleeKind::None
			&& UpdateEnemyMelee(Enemy, TargetPlayer, Now, bWeaponShocked || bAbilityStunned);
		const bool bShooterWindup = !Enemy.bBoss && Enemy.bTelegraphedShooter
			&& UpdateEnemyShooter(Enemy, TargetPlayer, Now, bWeaponShocked || bAbilityStunned);
		const bool bMortarWindup = Enemy.bMortar
			&& UpdateEnemyMortar(Enemy, TargetPlayer, Now, bWeaponShocked || bAbilityStunned);
		if (bMeleeWindup && GameMode && GameMode->HasFinishedRun())
		{
			return;
		}
		if (bWeaponShocked || bAbilityStunned || bMeleeWindup || bShooterWindup || bMortarWindup)
		{
			MoveDir = FVector2D::ZeroVector;
			SpeedMul = 0.f;
		}
		else if (Enemy.bBoss)
		{
			bSeekPlayer = true;
			SpeedMul = BossArenaState == TEXT("overdrive") ? 0.82f : 0.65f;
			if (const WS2BossSignatures::FSignature* Signature = WS2BossSignatures::ForBossIndex(Enemy.BossIndex))
			{
				MoveDir = WS2BossSignatures::MoveDirection(*Signature, ChaseDir, ElapsedTime);
			}
		}
		else
		{
			const WS2::FEnemyDef& Def = WS2::FDatabase::Get().EnemyByIndex(Enemy.DefIndex);
			const FString AddAI = Enemy.BossAddAI.ToString();
			bSeekPlayer = true;
			if (BossArenaState == TEXT("slow")) { SpeedMul *= 1.12f; }
			if (AddAI == TEXT("flanker"))
			{
				bSeekPlayer = false;
				const FVector2D Tangent(-ChaseDir.Y, ChaseDir.X);
				const float Side = (Index & 1) ? 1.f : -1.f;
				const float Radial = FMath::Clamp((Dist - 390.f) / 260.f, -1.f, 1.f);
				MoveDir = (Tangent * Side + ChaseDir * Radial).GetSafeNormal();
				SpeedMul = 1.18f;
			}
			else if (AddAI == TEXT("orbiter"))
			{
				bSeekPlayer = false;
				const FVector2D Tangent(-ChaseDir.Y, ChaseDir.X);
				const float Side = (Index & 1) ? 1.f : -1.f;
				const float Radial = FMath::Clamp((Dist - 300.f) / 210.f, -1.f, 1.f);
				MoveDir = (Tangent * Side * 1.15f + ChaseDir * Radial).GetSafeNormal();
				SpeedMul = 1.04f;
			}
			else if (AddAI == TEXT("bomber"))
			{
				// Fast pressure add: closes distance quickly, still body-blocked by the pack.
				bSeekPlayer = true;
				SpeedMul = 1.32f;
			}
			else if (AddAI == TEXT("guardian"))
			{
				// Stays between the boss and the player, circling slowly around the boss.
				bSeekPlayer = false;
				const FVector2D GuardPos = BossAnchor + (PlayerPos - BossAnchor).GetSafeNormal() * 185.f;
				const FVector2D ToGuard = GuardPos - Enemy.Pos;
				if (ToGuard.SizeSquared() > FMath::Square(34.f))
				{
					MoveDir = ToGuard.GetSafeNormal();
					SpeedMul = 1.02f;
				}
				else
				{
					bSeekPlayer = true;
					SpeedMul = 0.55f;
				}
			}
			if (!AddAI.IsEmpty())
			{
			}
			else if (Def.AI == TEXT("orbit"))
			{
				bSeekPlayer = false;
				const FVector2D Tangent(-ChaseDir.Y, ChaseDir.X);
				const float Radial = FMath::Clamp((Dist - 300.f) / 300.f, -1.f, 1.f);
				MoveDir = (Tangent + ChaseDir * Radial).GetSafeNormal();
			}
			else if (Def.AI == TEXT("spiral"))
			{
				bSeekPlayer = false;
				const FVector2D Tangent(-ChaseDir.Y, ChaseDir.X);
				MoveDir = (Tangent + ChaseDir * 0.35f).GetSafeNormal();
				SpeedMul = 1.1f;
			}
			else if (Def.AI == TEXT("ranged") || Def.AI == TEXT("mortar") || Def.AI == TEXT("sentinel") ||
				Def.AI == TEXT("bomber") || Def.AI == TEXT("siren"))
			{
				bSeekPlayer = Dist > 620.f;
				if (Dist < 340.f)
				{
					MoveDir = -ChaseDir;
				}
				else if (!bSeekPlayer)
				{
					MoveDir = FVector2D(-ChaseDir.Y, ChaseDir.X) * 0.7f;
				}
				SpeedMul = 0.8f;
			}
			else if (Def.AI == TEXT("weaver"))
			{
				bSeekPlayer = false;
				const FVector2D Tangent(-ChaseDir.Y, ChaseDir.X);
				MoveDir = (ChaseDir + Tangent * FMath::Sin(ElapsedTime * 4.f + Index)).GetSafeNormal();
			}
			else if (Def.AI == TEXT("mirror"))
			{
				bSeekPlayer = false;
				const FVector2D Tangent(-ChaseDir.Y, ChaseDir.X);
				MoveDir = (ChaseDir + Tangent * 0.7f).GetSafeNormal();
			}
			else if (Def.AI == TEXT("charger") && Enemy.ChargeTimer > 0.f)
			{
				bSeekPlayer = false;
				MoveDir = Enemy.ChargeDir;
				SpeedMul = 3.2f;
				Enemy.ChargeTimer = FMath::Max(0.f, Enemy.ChargeTimer - Dt);
			}
			else if (Def.AI == TEXT("teleport") || Def.AI == TEXT("blinker"))
			{
				bSeekPlayer = false;
				MoveDir = ChaseDir * 0.5f;
			}
		}

		if (bTraceSlowMove && SlowFactor < 1.f && Now >= NextSlowMoveTraceAt && SlowMoveTraceCount < 60)
		{
			NextSlowMoveTraceAt = Now + 0.35;
			++SlowMoveTraceCount;
			WS2PackageTrace::Write(FString::Printf(
				TEXT("WEAPON SLOW MOVE enemy=%d strength=%.3f factor=%.3f baseSpeed=%.1f slowTime=%.2f"),
				Index, ActiveSlowStrength, SlowFactor, Enemy.Speed * SpeedMul, Enemy.SlowTime));
		}
		// Swarm behaviour: cheap Schwarm-role ground enemies add separation (1.0),
		// cohesion (0.15) and alignment (0.2) to their chase direction. Neighbours
		// come from the spatial grid, capped at 8, and only every fourth agent is
		// recomputed per frame. Heavy units, bosses and isolated agents keep the
		// untouched chase path.
		if (Enemy.bSwarmAgent && !Enemy.bBoss && bSeekPlayer && !Enemy.bFlying && SpeedMul > 0.f
			&& !bWeaponShocked && !bAbilityStunned && !bMeleeWindup && !bShooterWindup && !bMortarWindup)
		{
			if ((Index & 3) == SwarmFrame)
			{
				TArray<int32> SwarmNeighborSlots;
				Grid.Query(Enemy.Pos, 220.f, SwarmNeighborSlots);
				TArray<WS2WaveRoles::FSwarmNeighbor> SwarmMates;
				SwarmMates.Reserve(8);
				for (const int32 Other : SwarmNeighborSlots)
				{
					if (Other == Index || !Enemies.IsValidIndex(Other))
					{
						continue;
					}
					const FEnemy& Mate = Enemies[Other];
					if (!Mate.bAlive || !Mate.bSwarmAgent || Mate.bBoss)
					{
						continue;
					}
					SwarmMates.Add({ Mate.Pos, Mate.SwarmDir, Mate.Radius });
					if (SwarmMates.Num() >= 8)
					{
						break;
					}
				}
				Enemy.SwarmOffset = WS2WaveRoles::ComputeSwarmOffset(Enemy.Pos, SwarmMates);
				++SwarmSteerUpdates;
			}
			if (!Enemy.SwarmOffset.IsNearlyZero())
			{
				const FVector2D Steered = (ChaseDir + Enemy.SwarmOffset).GetSafeNormal();
				MoveDir = Steered.IsNearlyZero() ? ChaseDir : Steered;
			}
		}

		const float HasteFactor = Enemy.HasteTime > 0.f ? FMath::Max(1.f, Enemy.HasteMul) : 1.f;
		const double StepLength = Enemy.Speed * SpeedMul * SlowFactor * HasteFactor * Dt;
		const FVector2D MotionStart = Enemy.Pos;
		bool bDirect = false;
		FVector2D NavigationStep = FVector2D::ZeroVector;
		if (bSeekPlayer && !Enemy.bFlying && EnemyNavigation && Dist > 1.f)
		{
			NavigationStep = EnemyNavigation->Step(Enemy.Pos, Players.IndexOfByKey(TargetPlayer), Enemy.Radius,
				StepLength, Enemy.bBoss ? &bDirect : nullptr);
			if (Enemy.bBoss && !NavigationStep.IsNearlyZero())
			{
				if (const WS2BossSignatures::FSignature* Signature = WS2BossSignatures::ForBossIndex(Enemy.BossIndex))
				{
					const float StepMagnitude = static_cast<float>(NavigationStep.Size());
					// On routed obstacle paths the pattern stays visible at half strength so
					// navigation clearance keeps priority over lateral shaping.
					const float LateralScale = bDirect ? 1.f : 0.5f;
					NavigationStep = WS2BossSignatures::MoveDirection(*Signature, NavigationStep, ElapsedTime, LateralScale) * StepMagnitude;
				}
			}
			if (Enemy.bSwarmAgent && !Enemy.SwarmOffset.IsNearlyZero() && !NavigationStep.IsNearlyZero())
			{
				// Keep the routed step length, but bend its direction by the boid
				// offset so swarm agents also use it while navigation is active.
				const float NavLength = static_cast<float>(NavigationStep.Size());
				const FVector2D Steered = (NavigationStep.GetSafeNormal() + Enemy.SwarmOffset).GetSafeNormal();
				if (!Steered.IsNearlyZero())
				{
					NavigationStep = Steered * NavLength;
				}
			}
			Enemy.Pos += NavigationStep;
		}
		else
		{
			Enemy.Pos += MoveDir * StepLength;
		}
		if (!Enemy.bFlying)
		{
			Arena->ResolveCircle(Enemy.Pos, Enemy.Radius);
		}
		else
		{
			Enemy.Pos = Arena->ClampToBounds(Enemy.Pos, Enemy.Radius);
		}
		// A sliding wall can separate the body during a tell. The model still
		// faces its locked strike direction until the tell has resolved.
		if (Enemy.bSwarmAgent)
		{
			const FVector2D Motion = Enemy.Pos - MotionStart;
			if (Motion.SizeSquared() > FMath::Square(Dt * 5.0))
			{
				Enemy.SwarmDir = Motion.GetSafeNormal();
			}
		}
		if (Enemy.bTrackVisualFacing && !bMeleeWindup && !bShooterWindup && !bMortarWindup)
		{
			const FVector2D Motion = Enemy.Pos - MotionStart;
			if (Motion.SizeSquared() > FMath::Square(Dt * 5.0))
			{
				const float Heading = FMath::RadiansToDegrees(FMath::Atan2(Motion.Y, Motion.X));
				const float TurnRate = Enemy.DefIndex == TankMeshDefIndex ? TankTurnRate : 720.f;
				Enemy.VisualYaw = FMath::FixedTurn(Enemy.VisualYaw, Heading, TurnRate * Dt);
			}
		}
		if (Enemy.bBoss)
		{
			FaceCityBoss(Enemy, Enemy.Pos - MotionStart, 200.f * Dt);
		}
		if (!Enemy.bFlying)
		{
			ClampEnemyStepAgainstPlayer(Enemy.Pos, MotionStart, PlayerPos, Enemy.Radius + PlayerRadius);
		}
		if (bTraceBossNavigation && Enemy.bBoss && bSeekPlayer && EnemyNavigation && GameMode &&
			Now >= NextBossNavigationTraceAt)
		{
			NextBossNavigationTraceAt = Now + 0.20f;
			const WS2::FBossDef& Def = WS2::FDatabase::Get().Bosses[Enemy.BossIndex];
			const FVector2D From = Arena->ArenaToWorld(MotionStart);
			const FVector2D To = Arena->ArenaToWorld(Enemy.Pos);
			const FVector2D Target = Arena->ArenaToWorld(PlayerPos);
			WS2PackageTrace::Write(FString::Printf(
				TEXT("BOSS NAV boss=%s wave=%d phase=%d slot=%d radius=%.1f t=%.3f from=(%.3f,%.3f) to=(%.3f,%.3f) target=(%.3f,%.3f) direct=%s routed=%d hp=%.1f"),
				*Def.Id, GameMode->GetState().Wave, Enemy.Phase + 1, Index, Enemy.Radius, Now,
				From.X, From.Y, To.X, To.Y, Target.X, Target.Y, bDirect ? TEXT("clear") : TEXT("blocked"),
				!bDirect && !NavigationStep.IsNearlyZero(), Enemy.Hp));
		}

		// Resolve this body against its neighbours straight away. The global pass
		// below only has crumbs left to fix, which is what keeps a 300-body horde
		// from collapsing into one pile.
		Grid.Query(Enemy.Pos, (Enemy.Radius + MaxEnemyRadius) * 1.15f, Neighbors);
		for (int32 Other : Neighbors)
		{
			if (Other == Index || !Enemies.IsValidIndex(Other) || !Enemies[Other].bAlive)
			{
				continue;
			}
			const FEnemy& Mate = Enemies[Other];
			FVector2D Delta = Enemy.Pos - Mate.Pos;
			float Gap = Delta.Size();
			const float Wanted = (Enemy.Radius + Mate.Radius) * 0.98f;
			if (Gap >= Wanted)
			{
				continue;
			}
			if (Gap < 0.01f)
			{
				Delta = FVector2D(1.f, 0.f);
				Gap = 0.01f;
			}
			Enemy.Pos += (Delta / Gap) * (Wanted - Gap);
		}

		if (!bAbilityStunned && !Enemy.bBoss && Enemy.MeleeKind == EWS2MeleeKind::None
			&& Dist < Enemy.Radius + PlayerRadius)
		{
			const WS2::FEnemyDef& Def = WS2::FDatabase::Get().EnemyByIndex(Enemy.DefIndex);
			if (Def.AI == TEXT("exploder"))
			{
				DamageArea(Enemy.Pos, 120.f, FMath::Max(12.f, Enemy.Damage + 8.f), false, TEXT("boom"), 0.f, 0.f, 0.f, 0.f);
				Enemy.Hp = 0.f;
				KillEnemy(Index);
			}
			else
			{
				TargetPlayer->ApplyContactDamage(Enemy.Damage * Dt * 1.8f, EWS2IncomingDamage::Contact,
					Enemy.Pos - TargetPlayer->GetArenaPos(), Def.Name, TEXT("Kontakt"));
				if (Enemy.bAlive && (Def.AI == TEXT("leech") || Def.AI == TEXT("vampire")))
				{
					Enemy.Hp = FMath::Min(Enemy.MaxHp, Enemy.Hp + Enemy.Damage * Dt * 0.6f);
				}
			}
		}

		if (Enemy.HitFeedbackTime > 0.f)
		{
			Enemy.HitFeedbackTime = FMath::Max(0.f, Enemy.HitFeedbackTime - Dt);
		}
	}

	ResolveOverlaps(Dt);
	UpdateEnemyDangerStates(GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0);
}

void AWS2Crowd::UpdateEnemyProfile(FEnemy& Enemy, float Dt, const FVector2D& PlayerPos, float Dist)
{
	const WS2::FEnemyDef& Def = WS2::FDatabase::Get().EnemyByIndex(Enemy.DefIndex);
	Enemy.FireTimer -= Dt;
	Enemy.AbilityTimer -= Dt;

	const FVector2D Dir = (PlayerPos - Enemy.Pos).GetSafeNormal();
	const FLinearColor Color = CrowdHex(Def.Color, FLinearColor(1.f, 0.3f, 0.3f));

	if (!Enemy.bTelegraphedShooter && Def.AI == TEXT("ranged") &&
		Enemy.FireTimer <= 0.f && Dist < 760.f)
	{
		const float Damage = WS2::WaveCadence::VolleyDamage(
			FMath::Max(6.f, Def.Xp * 2.f + Def.Dmg), Enemy.DamageScale);
		FireEnemyShot(Enemy.Pos, Dir, 300.f, Damage, Color, 9.f, true);
		Enemy.FireTimer = 1.9f;
	}
	else if (Def.AI == TEXT("summoner") && Enemy.AbilityTimer <= 0.f)
	{
		if (const WS2::FEnemyDef* Minion = WS2::FDatabase::Get().FindEnemy(TEXT("shardling")))
		{
			const int32 Wave = GameMode ? FMath::Clamp(GameMode->GetState().Wave, 1, 20) : 1;
			const int32 PartySize = FMath::Clamp(GetPlayerCount(), 1, 4);
			const bool bLateHorde = WS2::WaveCadence::IsLateHordeWave(Wave);
			QueueTelegraphedSpawn(*Minion, Enemy.Pos + FVector2D(Rng.Range(-90.f, 90.f), Rng.Range(-90.f, 90.f)),
				bLateHorde ? WS2::WaveCadence::EnemyDamageScale(Wave, PartySize) : 1.f, NAME_None,
				bLateHorde ? WS2::WaveCadence::EnemyHealthScaleFor(Minion->Hp, Wave, PartySize) : 1.f);
		}
		Enemy.AbilityTimer = 4.5f;
	}
	else if (Def.AI == TEXT("healer") && Enemy.AbilityTimer <= 0.f)
	{
		if (HealEnemiesNear(Enemy.Pos, WS2EnemyHeal::Radius, WS2EnemyHeal::Amount))
		{
			Enemy.HealPoseUntil = GetWorld()->GetTimeSeconds() + WS2EnemyHeal::Life;
		}
		Enemy.AbilityTimer = WS2EnemyHeal::Cooldown;
	}
	else if ((Def.AI == TEXT("shielded") || Def.AI == TEXT("aura")) && Enemy.AbilityTimer <= 0.f)
	{
		TArray<int32> Near;
		Grid.Query(Enemy.Pos, 280.f, Near);
		for (int32 Other : Near)
		{
			if (!Enemies.IsValidIndex(Other) || !Enemies[Other].bAlive || Other == INDEX_NONE)
			{
				continue;
			}
			FEnemy& Mate = Enemies[Other];
			Mate.MaxShield = FMath::Max(Mate.MaxShield, Mate.MaxHp * 0.35f);
			Mate.Shield = FMath::Min(Mate.MaxShield, Mate.Shield + Mate.MaxHp * 0.12f);
		}
		Enemy.AbilityTimer = 3.2f;
	}
	else if ((Def.AI == TEXT("teleport") || Def.AI == TEXT("blinker")) && Enemy.AbilityTimer <= 0.f)
	{
		FVector2D Blink = PlayerPos + FVector2D(Rng.Range(-260.f, 260.f), Rng.Range(-260.f, 260.f));
		Arena->ResolveCircle(Blink, Enemy.Radius);
		Enemy.Pos = Blink;
		Enemy.AbilityTimer = 3.6f;
		UE_LOG(LogWS2Crowd, Verbose, TEXT("AI teleport %s"), *Def.Id);
	}
	else if (Def.AI == TEXT("charger") && Enemy.ChargeCooldown <= 0.f && Dist < 620.f)
	{
		Enemy.ChargeTimer = 0.75f;
		Enemy.ChargeDir = Dir;
		Enemy.ChargeCooldown = 3.4f;
		UE_LOG(LogWS2Crowd, Verbose, TEXT("AI charge %s"), *Def.Id);
	}
	if (Enemy.ChargeCooldown > 0.f)
	{
		Enemy.ChargeCooldown = FMath::Max(0.f, Enemy.ChargeCooldown - Dt);
	}
}

void AWS2Crowd::UpdateBossArena(float Dt)
{
	if (!Arena || Dt <= 0.f || (GameMode && (GameMode->IsShopOpen() || GameMode->HasFinishedRun())))
	{
		return;
	}
	FString ArenaState, ArenaName, AddAI;
	if (!GetActiveBossArenaInfo(ArenaState, ArenaName, AddAI) || ArenaState.IsEmpty())
	{
		return;
	}
	FVector2D BossPos = Arena->GetCenter();
	for (const FEnemy& Enemy : Enemies)
	{
		if (Enemy.bAlive && Enemy.bBoss)
		{
			BossPos = Enemy.Pos;
			break;
		}
	}
	if (ArenaState == TEXT("burn"))
	{
		for (AWS2PlayerPawn* Pawn : Players)
		{
			if (IsValid(Pawn) && !Pawn->bDown)
			{
				Pawn->ApplyContactDamage(1.7f * Dt, EWS2IncomingDamage::Poison, Pawn->GetArenaPos() - BossPos, TEXT("Boss"), TEXT("Giftnebel"));
			}
		}
	}
	else if (ArenaState == TEXT("pull"))
	{
		for (AWS2PlayerPawn* Pawn : Players)
		{
			if (!IsValid(Pawn) || Pawn->bDown) continue;
			FVector2D Pos = Pawn->GetArenaPos();
			const FVector2D ToBoss = BossPos - Pos;
			if (ToBoss.SizeSquared() > FMath::Square(90.f))
			{
				Pos += ToBoss.GetSafeNormal() * 82.f * Dt;
				Arena->ResolveCircle(Pos, Pawn->GetRadius());
				// Pos is arena space; the pawn actor lives in world space.
				const FVector2D WorldPos = Arena->ArenaToWorld(Pos);
				Pawn->SetActorLocation(FVector(WorldPos.X, WorldPos.Y, 42.f), false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
	}
}

void AWS2Crowd::PlaceProofTargetInFront(const FVector2D& From, const FVector2D& Direction, float Distance)
{
	if (!HasAuthority() || !Arena)
	{
		return;
	}
	const FVector2D Dir = Direction.IsNearlyZero() ? FVector2D(1.0, 0.0) : Direction.GetSafeNormal();
	FVector2D Target = From + Dir * Distance;
	Arena->ResolveCircle(Target, 18.f);
	int32 Best = INDEX_NONE;
	double BestDistSq = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		const FEnemy& Enemy = Enemies[Index];
		if (!Enemy.bAlive || Enemy.bBoss)
		{
			continue;
		}
		const double DistSq = FVector2D::DistSquared(Enemy.Pos, Target);
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Index;
		}
	}
	if (Best != INDEX_NONE)
	{
		Enemies[Best].Pos = Target;
		Enemies[Best].Vel = FVector2D::ZeroVector;
		return;
	}
	if (const WS2::FEnemyDef* Dummy = WS2::FDatabase::Get().FindEnemy(TEXT("walker")))
	{
		SpawnEnemy(*Dummy, Target, false, true, 100000.f, 1.f);
	}
}

void AWS2Crowd::QueueTelegraphedSpawn(const WS2::FEnemyDef& Def, const FVector2D& Position, float DamageScale, FName BossAddAI,
	float HealthScale)
{
	if (!HasAuthority() || !Arena || !GetWorld())
	{
		return;
	}
	if (GameMode && GameMode->HasFinishedRun())
	{
		return;
	}
	FVector2D Pos = Position;
	Arena->ResolveCircle(Pos, Def.Radius);
	const double Now = GetWorld()->GetTimeSeconds();
	const EWS2SpawnTelegraphSource Source = BossAddAI.IsNone()
		? EWS2SpawnTelegraphSource::Summoner : EWS2SpawnTelegraphSource::BossAdd;
	const float Lead = WS2SpawnTelegraphVisual::CrowdLeadSeconds;
	FPendingCrowdSpawn Pending;
	Pending.DefId = Def.Id;
	Pending.Position = Pos;
	Pending.DamageScale = DamageScale;
	Pending.HealthScale = HealthScale;
	Pending.BossAddAI = BossAddAI;
	Pending.Source = Source;
	Pending.SpawnAt = Now + Lead;
	Pending.Serial = ++NextCrowdSpawnSerial;
	PendingCrowdSpawns.Add(MoveTemp(Pending));
	if (AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>())
	{
		FWS2SpawnTelegraph& Telegraph = State->CrowdSpawnTelegraphs.AddDefaulted_GetRef();
		Telegraph.Serial = NextCrowdSpawnSerial;
		Telegraph.WorldPos = Arena->ArenaToWorld(Pos);
		Telegraph.Radius = FMath::Clamp(Def.Radius * 2.0f, 48.f, 86.f);
		Telegraph.StartTime = static_cast<float>(Now);
		Telegraph.ImpactTime = static_cast<float>(Now + Lead);
		Telegraph.EnemyId = FName(*Def.Id);
		Telegraph.Source = Source;
		State->ForceNetUpdate();
	}
	WS2PackageTrace::Write(FString::Printf(TEXT("CROWD SPAWN TELEGRAPH serial=%d id=%s source=%s bossAddAI=%s at=(%.1f,%.1f) start=%.3f impact=%.3f"),
		NextCrowdSpawnSerial, *Def.Id, SpawnTelegraphSourceName(Source), *BossAddAI.ToString(), Pos.X, Pos.Y, Now, Now + Lead));
}

void AWS2Crowd::TickPendingCrowdSpawns()
{
	if (!HasAuthority() || PendingCrowdSpawns.IsEmpty() || !GetWorld())
	{
		return;
	}
	AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>();
	if (State && (State->bShopOpen || State->Outcome != EWS2RunOutcome::InProgress))
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	bool bChanged = false;
	for (int32 Index = PendingCrowdSpawns.Num() - 1; Index >= 0; --Index)
	{
		const FPendingCrowdSpawn Pending = PendingCrowdSpawns[Index];
		if (Now + 0.001 < Pending.SpawnAt)
		{
			continue;
		}
		PendingCrowdSpawns.RemoveAtSwap(Index);
		bChanged = true;
		const WS2::FEnemyDef* Def = WS2::FDatabase::Get().FindEnemy(Pending.DefId);
		if (!Def)
		{
			continue;
		}
		const int32 Slot = SpawnEnemy(*Def, Pending.Position, false, true, Pending.HealthScale, Pending.DamageScale);
		if (Enemies.IsValidIndex(Slot) && !Pending.BossAddAI.IsNone())
		{
			Enemies[Slot].BossAddAI = Pending.BossAddAI;
		}
		if (State)
		{
			State->CrowdSpawnTelegraphs.RemoveAll([Serial = Pending.Serial](const FWS2SpawnTelegraph& Telegraph)
			{
				return Telegraph.Serial == Serial;
			});
		}
		WS2PackageTrace::Write(FString::Printf(TEXT("CROWD SPAWN RELEASED serial=%d id=%s source=%s at=(%.1f,%.1f) now=%.3f slot=%d"),
			Pending.Serial, *Pending.DefId, SpawnTelegraphSourceName(Pending.Source), Pending.Position.X, Pending.Position.Y, Now, Slot));
	}
	if (State && bChanged)
	{
		State->ForceNetUpdate();
	}
}

void AWS2Crowd::SummonForBoss(const FVector2D& Origin, const FString& SummonId, float DamageScale, const FString& AddAI)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Minion = Db.FindEnemy(SummonId);
	if (!Minion)
	{
		Minion = Db.FindEnemy(TEXT("runner"));
	}
	if (!Minion)
	{
		return;
	}
	// Boss adds hatch on a ring outside the boss body, on the side facing the
	// nearest player. Offsets inside the boss footprint put the floor hatch
	// under the boss mesh, where the player can neither see nor read it.
	float BossVisualRadius = 110.f;
	float ClosestBossSq = TNumericLimits<float>::Max();
	for (const FEnemy& Enemy : Enemies)
	{
		if (!Enemy.bAlive || !Enemy.bBoss) continue;
		const float DistSq = static_cast<float>((Enemy.Pos - Origin).SizeSquared());
		if (DistSq < ClosestBossSq)
		{
			ClosestBossSq = DistSq;
			BossVisualRadius = FMath::Max(110.f, Enemy.Radius * 2.4f);
		}
	}
	const float SummonRing = BossVisualRadius + 92.f;
	const float MinBossClearance = BossVisualRadius + 58.f;
	FVector2D RingDir(FMath::Cos(Rng.Range(0.f, 2.f * UE_PI)), FMath::Sin(Rng.Range(0.f, 2.f * UE_PI)));
	float ClosestPlayerSq = TNumericLimits<float>::Max();
	for (const AWS2PlayerPawn* Pawn : Players)
	{
		if (!IsValid(Pawn) || Pawn->bDown) continue;
		const FVector2D ToPlayer = Pawn->GetArenaPos() - Origin;
		const float DistSq = static_cast<float>(ToPlayer.SizeSquared());
		if (DistSq > FMath::Square(40.f) && DistSq < ClosestPlayerSq)
		{
			ClosestPlayerSq = DistSq;
			RingDir = ToPlayer.GetSafeNormal();
		}
	}
	static const float RingAngles[] = {-30.f, 30.f, -66.f, 66.f, -104.f, 104.f, -145.f, 145.f, 180.f, 0.f};
	int32 Queued = 0;
	for (const float AngleDeg : RingAngles)
	{
		if (Queued >= 2) break;
		const float Rad = FMath::DegreesToRadians(AngleDeg);
		const FVector2D Dir(RingDir.X * FMath::Cos(Rad) - RingDir.Y * FMath::Sin(Rad),
			RingDir.X * FMath::Sin(Rad) + RingDir.Y * FMath::Cos(Rad));
		FVector2D Pos = Origin + Dir * SummonRing;
		Arena->ResolveCircle(Pos, Minion->Radius + 4.f);
		if ((Pos - Origin).SizeSquared() < FMath::Square(MinBossClearance)) continue;
		QueueTelegraphedSpawn(*Minion, Pos, DamageScale, FName(*AddAI));
		++Queued;
	}
	while (Queued < 2)
	{
		const float Rad = FMath::DegreesToRadians(static_cast<float>(Queued) * 180.f + 90.f);
		const FVector2D Dir(RingDir.X * FMath::Cos(Rad) - RingDir.Y * FMath::Sin(Rad),
			RingDir.X * FMath::Sin(Rad) + RingDir.Y * FMath::Cos(Rad));
		FVector2D Pos = Origin + Dir * SummonRing;
		Arena->ResolveCircle(Pos, Minion->Radius + 4.f);
		QueueTelegraphedSpawn(*Minion, Pos, DamageScale, FName(*AddAI));
		++Queued;
	}
	UE_LOG(LogWS2Crowd, Display, TEXT("BOSS SUMMON id=%s damageScale=%.3f addAI=%s ring=%.1f"),
		*Minion->Id, DamageScale, *AddAI, SummonRing);
}

void AWS2Crowd::FireEnemyShot(const FVector2D& From, const FVector2D& Dir, float Speed, float Damage,
	const FLinearColor& Color, float Radius, bool bBlockedByCover, bool bBossVolley)
{
	if (!Arena)
	{
		return;
	}
	FEnemyShot Shot;
	Shot.Pos = From;
	Shot.Vel = Dir.GetSafeNormal() * FMath::Max(60.f, Speed);
	Shot.Life = EnemyProjectileLifetime;
	Shot.Radius = Radius;
	Shot.Damage = Damage;
	Shot.Color = Color;
	Shot.bBlockedByCover = bBlockedByCover;
	Shot.bBossVolley = bBossVolley;
	EnemyProjectiles.Add(Shot);
}

int32 AWS2Crowd::DamageArc(const FVector2D& From, const FVector2D& Dir, float Range, float ArcDegrees,
	float Damage, bool bCrit, const FString& Element, float SlowTime, float BurnDps, float StunTime,
	float ArmorPierce, float Knockback, float* DamageDealt, EWS2WeaponStyle Style, AWS2PlayerPawn* Shooter,
	const FString& Origin, float SlowStrength)
{
	int32 Hits = 0;
	const FVector2D Aim = Dir.GetSafeNormal();
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(ArcDegrees, 5.f, 360.f) * 0.5f));
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		FEnemy& Enemy = Enemies[Index];
		if (!Enemy.bAlive)
		{
			continue;
		}
		const FVector2D Delta = Enemy.Pos - From;
		const float Dist = Delta.Size();
		if (Dist > Range + Enemy.Radius)
		{
			continue;
		}
		if (Dist > 1.f && FVector2D::DotProduct(Delta / Dist, Aim) < CosHalf)
		{
			continue;
		}
		const float RemovedHp = DamageEnemy(Index, Damage, bCrit, Aim, Knockback, Element, SlowTime, BurnDps, StunTime, ArmorPierce, false, Style, nullptr, Shooter, true, Origin, SlowStrength);
		if (DamageDealt)
		{
			*DamageDealt += RemovedHp;
		}
		++Hits;
	}
	return Hits;
}

int32 AWS2Crowd::DamageLine(const FVector2D& From, const FVector2D& Dir, float Range, float Damage, bool bCrit,
	const FString& Element, float SlowTime, float BurnDps, float StunTime, float ArmorPierce,
	float* DamageDealt, EWS2WeaponStyle Style, float Knockback, float HalfWidth, bool bRespectCover, float CoverSafePush,
	AWS2PlayerPawn* Shooter, const FString& Origin, float SlowStrength)
{
	struct FLineTarget
	{
		int32 EnemyIndex;
		float Distance;
	};
	constexpr float WaterPressure[] = {1.f, 0.72f, 0.50f, 0.32f};
	constexpr int32 PressureSlots = UE_ARRAY_COUNT(WaterPressure);
	const bool bWaterPressure = Style == EWS2WeaponStyle::Water;
	TArray<FLineTarget, TInlineAllocator<PressureSlots>> FrontTargets;
	const FVector2D Aim = Dir.GetSafeNormal();
	int32 Hits = 0;
	bool bMoved = false;
	const auto ApplyLineHit = [&](int32 Index, float Strength)
	{
		const float RemovedHp = DamageEnemy(Index, Damage * Strength, bCrit, Aim, Knockback * Strength,
			Element, SlowTime * Strength, BurnDps, StunTime, ArmorPierce, false, Style, nullptr, Shooter, true, Origin, SlowStrength);
		if (DamageDealt)
		{
			*DamageDealt += RemovedHp;
		}
		if (CoverSafePush > 0.f && Arena && Enemies[Index].bAlive)
		{
			bMoved |= DisplaceAbilityEnemy(Enemies[Index], From, Aim, CoverSafePush * Strength);
		}
		++Hits;
	};
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		FEnemy& Enemy = Enemies[Index];
		if (!Enemy.bAlive)
		{
			continue;
		}
		const FVector2D Delta = Enemy.Pos - From;
		const float Along = FVector2D::DotProduct(Delta, Aim);
		if (Along < 0.f || Along > Range ||
			(FrontTargets.Num() == PressureSlots && Along >= FrontTargets.Last().Distance))
		{
			continue;
		}
		const FVector2D Perp = Delta - Aim * Along;
		if (Perp.SizeSquared() > FMath::Square(HalfWidth + Enemy.Radius))
		{
			continue;
		}
		WS2ProjectileCover::FHit Cut;
		if (bRespectCover && Arena && WS2ProjectileCover::FirstContact(From, Enemy.Pos, 0.f, Arena->Blocks, Cut))
		{
			continue;
		}
		if (!bWaterPressure)
		{
			ApplyLineHit(Index, 1.f);
			continue;
		}

		// Keep the nearest targets in depth order without allocating or using
		// the enemy pool's insertion order to decide who absorbs the jet.
		int32 InsertAt = FrontTargets.Num();
		while (InsertAt > 0 && FrontTargets[InsertAt - 1].Distance > Along)
		{
			--InsertAt;
		}
		if (FrontTargets.Num() == PressureSlots)
		{
			FrontTargets.Pop(EAllowShrinking::No);
		}
		FrontTargets.Insert(FLineTarget{Index, Along}, InsertAt);
	}
	for (int32 Index = 0; Index < FrontTargets.Num(); ++Index)
	{
		ApplyLineHit(FrontTargets[Index].EnemyIndex, WaterPressure[Index]);
	}
	if (bMoved)
	{
		RebuildGrid();
	}
	return Hits;
}

int32 AWS2Crowd::DamageArea(const FVector2D& Center, float Radius, float Damage, bool bCrit,
	const FString& Element, float SlowTime, float BurnDps, float StunTime, float ArmorPierce,
	float* DamageDealt, EWS2WeaponStyle Style, bool bRespectCover, float Knockback,
	AWS2PlayerPawn* Shooter, int32 MaxDetailedContacts, const FString& Origin, float SlowStrength)
{
	// Only capped crate bursts need a pre-pass. A small fixed array avoids an
	// allocation and retains ascending slot order when distances are equal.
	struct FNearestContact
	{
		int32 Index = INDEX_NONE;
		double DistanceSquared = 0.0;
	};
	FNearestContact Nearest[CrateContactLimit];
	int32 NearestCount = 0;
	const int32 DetailLimit = FMath::Clamp(MaxDetailedContacts, 0, CrateContactLimit);
	const auto IsEligible = [&](const FEnemy& Enemy)
	{
		if (!Enemy.bAlive || (Enemy.Pos - Center).Size() > Radius + Enemy.Radius)
		{
			return false;
		}
		WS2ProjectileCover::FHit Cover;
		return !bRespectCover || !Arena ||
			!WS2ProjectileCover::FirstContact(Center, Enemy.Pos, 0.0, Arena->Blocks, Cover);
	};
	if (DetailLimit > 0)
	{
		for (int32 Index = 0; Index < Enemies.Num(); ++Index)
		{
			const FEnemy& Enemy = Enemies[Index];
			if (!IsEligible(Enemy)) continue;
			const double DistanceSquared = (Enemy.Pos - Center).SizeSquared();
			int32 InsertAt = 0;
			while (InsertAt < NearestCount && Nearest[InsertAt].DistanceSquared <= DistanceSquared) ++InsertAt;
			if (InsertAt >= DetailLimit) continue;
			const int32 NewCount = FMath::Min(NearestCount + 1, DetailLimit);
			for (int32 Position = NewCount - 1; Position > InsertAt; --Position)
			{
				Nearest[Position] = Nearest[Position - 1];
			}
			Nearest[InsertAt] = FNearestContact{Index, DistanceSquared};
			NearestCount = NewCount;
		}
	}

	int32 Hits = 0;
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		FEnemy& Enemy = Enemies[Index];
		if (!IsEligible(Enemy)) continue;
		bool bDetailed = DetailLimit == 0;
		for (int32 Position = 0; Position < NearestCount && !bDetailed; ++Position)
		{
			bDetailed = Nearest[Position].Index == Index;
		}
		const FVector2D Delta = Enemy.Pos - Center;
		const float RemovedHp = DamageEnemy(Index, Damage, bCrit, Delta.GetSafeNormal(), Knockback, Element,
			SlowTime, BurnDps, StunTime, ArmorPierce, false, Style, nullptr, Shooter, bDetailed, Origin, SlowStrength);
		if (DamageDealt)
		{
			*DamageDealt += RemovedHp;
		}
		++Hits;
	}
	return Hits;
}

bool AWS2Crowd::DisplaceAbilityEnemy(FEnemy& Enemy, const FVector2D& Origin, const FVector2D& Fallback,
	float PushDistance) const
{
	if (Enemy.bBoss || PushDistance == 0.f)
	{
		return false;
	}

	const FVector2D Offset = Enemy.Pos - Origin;
	const double OriginDistance = Offset.Size();
	const FVector2D Away = OriginDistance > UE_SMALL_NUMBER ? Offset / OriginDistance : Fallback;
	const bool bPull = PushDistance < 0.f;
	const double MaxDistance = bPull ? FMath::Max(0.0, OriginDistance - Enemy.Radius - AbilityPullSpace)
		: Arena->GetExtent().Size();
	const double Travel = FMath::Min(FMath::Abs(static_cast<double>(PushDistance)), MaxDistance);
	if (Travel <= UE_SMALL_NUMBER)
	{
		return false;
	}

	// Sample at less than one grid cell or wall thickness to prevent tunnelling.
	const int32 Steps = FMath::CeilToInt(Travel / AbilityDisplacementStep);
	const FVector2D Step = Away * ((bPull ? -Travel : Travel) / Steps);
	const FVector2D Start = Enemy.Pos;
	for (int32 Index = 0; Index < Steps; ++Index)
	{
		const FVector2D Candidate = Enemy.Pos + Step;
		FVector2D Resolved = Candidate;
		if (Arena->ResolveCircle(Resolved, Enemy.Radius))
		{
			break;
		}
		Enemy.Pos = Candidate;
	}
	return !Enemy.Pos.Equals(Start, UE_KINDA_SMALL_NUMBER);
}

int32 AWS2Crowd::ApplyAbilityImpact(const FVector2D& Origin, const FVector2D& Direction, float Radius,
	float ArcDegrees, float Damage, float SlowSeconds, float StunSeconds, float PushDistance,
	float MarkSeconds, float MarkBonus, bool bRespectCover, AWS2PlayerPawn* Shooter)
{
	if (!HasAuthority() || !Arena || Origin.ContainsNaN() || Direction.ContainsNaN() ||
		!FMath::IsFinite(Radius) || !FMath::IsFinite(ArcDegrees) || !FMath::IsFinite(Damage) ||
		!FMath::IsFinite(SlowSeconds) || !FMath::IsFinite(StunSeconds) || !FMath::IsFinite(PushDistance) ||
		!FMath::IsFinite(MarkSeconds) || !FMath::IsFinite(MarkBonus) || Radius <= 0.f || ArcDegrees <= 0.f)
	{
		return 0;
	}

	const bool bCircle = ArcDegrees >= 360.f;
	const FVector2D Aim = Direction.GetSafeNormal();
	if (!bCircle && Aim.IsNearlyZero())
	{
		return 0;
	}
	const double CosHalfArc = bCircle ? -1.0 : FMath::Cos(FMath::DegreesToRadians(ArcDegrees * 0.5));
	const FVector2D PushFallback = Aim.IsNearlyZero() ? FVector2D(1.0, 0.0) : Aim;
	const bool bMark = MarkSeconds > 0.f && MarkBonus > 0.f;
	int32 Affected = 0;
	bool bMoved = false;
	// Stable slot order also works when a retaliatory ability is used mid-crowd tick.
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		FEnemy& Enemy = Enemies[Index];
		if (!Enemy.bAlive)
		{
			continue;
		}
		const FVector2D Offset = Enemy.Pos - Origin;
		const double DistanceSquared = Offset.SizeSquared();
		const double Reach = static_cast<double>(Radius) + Enemy.Radius;
		if (DistanceSquared > FMath::Square(Reach) ||
			(!bCircle && DistanceSquared > UE_SMALL_NUMBER &&
			FVector2D::DotProduct(Offset, Aim) < CosHalfArc * FMath::Sqrt(DistanceSquared)))
		{
			continue;
		}

		if (bRespectCover)
		{
			WS2ProjectileCover::FHit Cut;
			if (WS2ProjectileCover::FirstContact(Origin, Enemy.Pos, 0.f, Arena->Blocks, Cut))
			{
				continue;
			}
		}

		bool bAffected = Damage > 0.f;
		if (bAffected)
		{
			DamageEnemy(Index, Damage, false, FVector2D::ZeroVector, 0.f, FString(), 0.f, 0.f, 0.f, 0.f, false, EWS2WeaponStyle::Count, nullptr, Shooter, true, FString(TEXT("ability")));
		}
		if (Enemy.bAlive)
		{
			if (SlowSeconds > 0.f)
			{
				ApplyEnemySlow(Enemy, SlowSeconds, 0.f);
				bAffected = true;
			}
			if (StunSeconds > 0.f)
			{
				ApplyEnemyAbilityStun(Enemy, StunSeconds);
				bAffected = true;
			}
			if (bMark && (Enemy.AbilityMarkTime <= 0.f || MarkBonus >= Enemy.AbilityMarkBonus))
			{
				// Equal marks refresh. Weaker marks cannot extend a stronger one.
				Enemy.AbilityMarkTime = MarkBonus == Enemy.AbilityMarkBonus
					? FMath::Max(Enemy.AbilityMarkTime, MarkSeconds) : MarkSeconds;
				Enemy.AbilityMarkBonus = MarkBonus;
				bAffected = true;
			}
			if (DisplaceAbilityEnemy(Enemy, Origin, PushFallback, PushDistance))
			{
				bAffected = true;
				bMoved = true;
			}
		}
		Affected += bAffected ? 1 : 0;
	}
	if (bMoved)
	{
		RebuildGrid();
	}
	return Affected;
}

bool AWS2Crowd::ApplyAbilityHook(const FVector2D& From, const FVector2D& Target, float Damage, float StunSeconds,
	float PullDistance, FVector2D& OutPosition, AWS2PlayerPawn* Shooter)
{
	if (!HasAuthority() || !Arena || From.ContainsNaN() || Target.ContainsNaN() ||
		!FMath::IsFinite(Damage) || !FMath::IsFinite(StunSeconds) || !FMath::IsFinite(PullDistance))
	{
		return false;
	}

	int32 TargetIndex = INDEX_NONE;
	double ClosestSquared = 1.0;
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		const FEnemy& Enemy = Enemies[Index];
		const double DistanceSquared = FVector2D::DistSquared(Enemy.Pos, Target);
		if (Enemy.bAlive && DistanceSquared <= 1.0 && (TargetIndex == INDEX_NONE || DistanceSquared < ClosestSquared))
		{
			ClosestSquared = DistanceSquared;
			TargetIndex = Index;
		}
	}
	if (TargetIndex == INDEX_NONE)
	{
		return false;
	}

	FEnemy& Enemy = Enemies[TargetIndex];
	const bool bMoved = DisplaceAbilityEnemy(Enemy, From, FVector2D::ZeroVector, -FMath::Max(0.f, PullDistance));
	OutPosition = Enemy.Pos;
	if (Damage > 0.f)
	{
		DamageEnemy(TargetIndex, Damage, false, FVector2D::ZeroVector, 0.f, FString(), 0.f, 0.f, 0.f, 0.f, false, EWS2WeaponStyle::Count, nullptr, Shooter, true, FString(TEXT("ability")));
	}
	if (Enemy.bAlive && StunSeconds > 0.f)
	{
		ApplyEnemyAbilityStun(Enemy, StunSeconds);
	}
	if (bMoved)
	{
		RebuildGrid();
	}
	return true;
}

int32 AWS2Crowd::DamageChain(const FVector2D& From, float Damage, int32 Links, float ChainRange, bool bCrit,
	const FString& Element, float StunTime, float ArmorPierce, float* DamageDealt, EWS2WeaponStyle Style, const FVector* VisualOrigin,
	AWS2PlayerPawn* Shooter, const FString& Origin)
{
	int32 Hits = 0;
	FVector2D Cursor = From;
	TSet<int32> AlreadyHit;
	for (int32 Link = 0; Link < FMath::Max(1, Links); ++Link)
	{
		int32 Best = INDEX_NONE;
		double BestDistSq = FMath::Square(static_cast<double>(ChainRange));
		for (int32 Index = 0; Index < Enemies.Num(); ++Index)
		{
			const FEnemy& Enemy = Enemies[Index];
			if (!Enemy.bAlive || AlreadyHit.Contains(Index))
			{
				continue;
			}
			const double DistSq = FVector2D::DistSquared(Cursor, Enemy.Pos);
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				Best = Index;
			}
		}
		if (Best == INDEX_NONE)
		{
			break;
		}
		AlreadyHit.Add(Best);
		EmitWeaponFx(EWS2WeaponFxKind::Link, Style, Cursor, Enemies[Best].Pos, 0.f, 0.f,
			Hits == 0 ? VisualOrigin : nullptr, INDEX_NONE, FName(*Origin));
		const float RemovedHp = DamageEnemy(Best, Damage * FMath::Pow(0.82f, static_cast<float>(Link)), bCrit,
			(Enemies[Best].Pos - Cursor).GetSafeNormal(), 0.f, Element, 0.f, 0.f, StunTime, ArmorPierce, false, Style, nullptr, Shooter, true, Origin);
		if (DamageDealt)
		{
			*DamageDealt += RemovedHp;
		}
		Cursor = Enemies[Best].Pos;
		++Hits;
	}
	return Hits;
}

FVector2D AWS2Crowd::DepenetrateSpawn(const FVector2D& Wanted, float Radius, FWS2Rng& PositionRng)
{
	FVector2D Pos = Wanted;
	TArray<int32> Near;
	const float Lookup = Radius + MaxEnemyRadius;

	for (int32 Attempt = 0; Attempt < 8; ++Attempt)
	{
		Grid.Query(Pos, Lookup, Near);
		FVector2D Push = FVector2D::ZeroVector;
		bool bBlocked = false;
		for (int32 Other : Near)
		{
			if (!Enemies.IsValidIndex(Other) || !Enemies[Other].bAlive)
			{
				continue;
			}

			FVector2D Delta = Pos - Enemies[Other].Pos;
			float Gap = Delta.Size();
			const float WantedGap = (Radius + Enemies[Other].Radius) * 1.02f;
			if (Gap >= WantedGap)
			{
				continue;
			}

			bBlocked = true;
			if (Gap < 1.f)
			{
				Delta = FVector2D(PositionRng.Range(-1.f, 1.f), PositionRng.Range(-1.f, 1.f)).GetSafeNormal();
				Gap = 1.f;
			}
			Push += (Delta / Gap) * (WantedGap - Gap + 0.5f);
		}

		if (!bBlocked)
		{
			break;
		}
		Pos += Push;
		Arena->ResolveCircle(Pos, Radius);
	}
	return Pos;
}

void AWS2Crowd::ResolveOverlaps(float Dt)
{
	(void)Dt;
#if !UE_BUILD_SHIPPING
	const WS2FrameProbe::FScope Timing(WS2FrameProbe::EScope::EnemyOverlap);
#endif
	TArray<int32> Neighbors;
	for (int32 Pass = 0; Pass < MaxOverlapPasses; ++Pass)
	{
		if (Pass > 0)
		{
			RebuildGrid();
		}
		ResolveOverlapsOnce(Neighbors);
		if (OverlapPairs == 0)
		{
			break;
		}
	}

	RebuildGrid();
	MeasureOverlaps(Neighbors);
}

void AWS2Crowd::ResolveOverlapsOnce(TArray<int32>& Neighbors)
{
	WorstOverlap = 0.f;
	OverlapPairs = 0;

	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		FEnemy& Enemy = Enemies[Index];
		if (!Enemy.bAlive)
		{
			continue;
		}

		Grid.Query(Enemy.Pos, Enemy.Radius + MaxEnemyRadius, Neighbors);
		const bool bEnemyHeld = Enemy.HasCommittedBossMotion();

		for (int32 Other : Neighbors)
		{
			if (Other <= Index || !Enemies.IsValidIndex(Other) || !Enemies[Other].bAlive)
			{
				continue;
			}

			FEnemy& Mate = Enemies[Other];
			const FVector2D Delta = Enemy.Pos - Mate.Pos;
			const double DistSq = Delta.SizeSquared();
			const float Wanted = (Enemy.Radius + Mate.Radius) * 0.98f;
			if (DistSq >= FMath::Square(double(Wanted)))
			{
				continue;
			}
			const bool bMateHeld = Mate.HasCommittedBossMotion();
			if (bEnemyHeld && bMateHeld)
			{
				continue;
			}

			const float Gap = float(FMath::Sqrt(DistSq));
			const float Overlap = Wanted - Gap;
			WorstOverlap = FMath::Max(WorstOverlap, Overlap);
			++OverlapPairs;

			// Exact spawn ties need a unit direction, never a 100x correction.
			const FVector2D Correction = Gap > 0.f ? Delta * (Overlap / Gap)
				: FVector2D(((Index ^ Other) & 1) ? Overlap : -Overlap, 0.0);
			Enemy.Pos += Correction * (bEnemyHeld ? 0.f : bMateHeld ? 1.f : 0.5f);
			Mate.Pos -= Correction * (bMateHeld ? 0.f : bEnemyHeld ? 1.f : 0.5f);
		}
	}

	for (FEnemy& Enemy : Enemies)
	{
		if (Enemy.bAlive && !Enemy.HasCommittedBossMotion())
		{
			Arena->ResolveCircle(Enemy.Pos, Enemy.Radius);
		}
	}
}

void AWS2Crowd::MeasureOverlaps(TArray<int32>& Neighbors)
{
	OverlapPairs = 0;
	WorstOverlap = 0.f;
	AWS2PlayerPawn* Nearest = NearestPlayer(Player ? Player->GetArenaPos() : FVector2D::ZeroVector);
	const FVector2D PlayerPos = Nearest ? Nearest->GetArenaPos() : FVector2D::ZeroVector;
	const float PlayerRadius = Nearest ? Nearest->GetRadius() : 0.f;

	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		const FEnemy& Enemy = Enemies[Index];
		if (!Enemy.bAlive)
		{
			continue;
		}

		if (Nearest)
		{
			const double PlayerDistSq = FVector2D::DistSquared(Enemy.Pos, PlayerPos);
			const float Wanted = Enemy.Radius + PlayerRadius;
			if (PlayerDistSq < FMath::Square(double(Wanted - 0.05f)))
			{
				const float PlayerGap = float(FMath::Sqrt(PlayerDistSq));
				WorstOverlap = FMath::Max(WorstOverlap, Wanted - PlayerGap);
				++OverlapPairs;
			}
		}

		Grid.Query(Enemy.Pos, Enemy.Radius + MaxEnemyRadius, Neighbors);
		for (int32 Other : Neighbors)
		{
			if (Other <= Index || !Enemies.IsValidIndex(Other) || !Enemies[Other].bAlive)
			{
				continue;
			}
			const double DistSq = FVector2D::DistSquared(Enemy.Pos, Enemies[Other].Pos);
			const float Wanted = (Enemy.Radius + Enemies[Other].Radius) * 0.98f;
			if (DistSq < FMath::Square(double(Wanted - 0.05f)))
			{
				const float Gap = float(FMath::Sqrt(DistSq));
				WorstOverlap = FMath::Max(WorstOverlap, Wanted - Gap);
				++OverlapPairs;
			}
		}
	}
}

void AWS2Crowd::UpdateProjectiles(float Dt)
{
#if !UE_BUILD_SHIPPING
	const WS2FrameProbe::FScope Timing(WS2FrameProbe::EScope::FriendlyShotSimulation);
#endif
	static const bool bTraceLaunch = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponvisualtrace"));
	static const bool bTraceCover = FParse::Param(FCommandLine::Get(), TEXT("ws2covertrace"));
	static const bool bTraceBounce = FParse::Param(FCommandLine::Get(), TEXT("ws2bouncetrace"));
	static int32 BounceTraceCount = 0;
	struct FEnemyContact
	{
		int32 Index;
		double Distance;
	};
	TArray<int32> Candidates;
	TArray<FEnemyContact, TInlineAllocator<8>> Contacts;
	const FVector2D Extent = Arena->GetExtent();
	const auto FindBounceTarget = [this](const FProjectile& Shot, const FVector2D& FromPos) -> int32
	{
		if (!Arena)
		{
			return INDEX_NONE;
		}
		TArray<int32> BounceCandidates;
		Grid.Query(FromPos, BounceSearchRange + MaxEnemyRadius, BounceCandidates);
		int32 Best = INDEX_NONE;
		double BestDistanceSq = FMath::Square(BounceSearchRange);
		for (const int32 Candidate : BounceCandidates)
		{
			if (!Enemies.IsValidIndex(Candidate) || !Enemies[Candidate].bAlive || Shot.Hits.Contains(Candidate))
			{
				continue;
			}
			const FVector2D Offset = Enemies[Candidate].Pos - FromPos;
			const double DistanceSq = Offset.SizeSquared();
			if (DistanceSq <= 1.0 || DistanceSq >= BestDistanceSq)
			{
				continue;
			}
			WS2ProjectileCover::FHit Blocked;
			if (WS2ProjectileCover::FirstContact(FromPos, Enemies[Candidate].Pos, 0.0, Arena->Blocks, Blocked))
			{
				continue;
			}
			BestDistanceSq = DistanceSq;
			Best = Candidate;
		}
		return Best;
	};

	for (int32 Index = Projectiles.Num() - 1; Index >= 0; --Index)
	{
		FProjectile& Projectile = Projectiles[Index];
		const float ActiveStep = FMath::Min(Dt, Projectile.Life);
		if (ActiveStep <= 0.f)
		{
			Projectiles.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			continue;
		}
		const FVector2D From = Projectile.Pos;
		const FVector2D Travel = Projectile.Vel * ActiveStep;
		const double Length = Travel.Size();
		const FVector2D Direction = Projectile.Vel.GetSafeNormal();
		const float LaunchStart = Projectile.LaunchProgress;
		const float FlightStart = Projectile.FlightSeconds;
		const auto AdvanceTo = [&](double Distance)
		{
			Projectile.Pos = From + Direction * Distance;
			const double Fraction = Length > UE_SMALL_NUMBER ? Distance / Length : 1.0;
			const float TravelTime = static_cast<float>(Fraction) * ActiveStep;
			Projectile.FlightSeconds = FlightStart + TravelTime;
			Projectile.LaunchProgress = FMath::Min(1.f, LaunchStart + TravelTime * Projectile.LaunchProgressPerSecond);
		};
		Projectile.Life -= Dt;

		WS2ProjectileCover::FHit Wall;
		const bool bWall = WS2ProjectileCover::FirstContact(From, From + Travel, Projectile.Radius, Arena->Blocks, Wall);
		const double OpenLength = bWall ? Length * Wall.Time : Length;
		if (Projectile.Silhouette == EWS2ProjectileSilhouette::Crate)
		{
			AdvanceTo(OpenLength);
			if (bWall || Projectile.Life <= 0.f)
			{
				const FVector2D Contact = Projectile.Pos;
				const FVector WorldContact = ProjectileViewPosition(Projectile);
				EmitWeaponFx(EWS2WeaponFxKind::CrateBurst, Projectile.Style, Contact, Contact, Projectile.BlastRadius, 0.f, &WorldContact, INDEX_NONE, FName(*Projectile.Origin), Projectile.FusionId);
				MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::CrateBreak), WorldContact);
				float RemovedHp = 0.f;
				const uint64 SavedProofShot = WeaponProofActiveShot;
				WeaponProofActiveShot = Projectile.ProofShot;
				const int32 Hits = DamageArea(Contact, Projectile.BlastRadius, Projectile.Damage, Projectile.bCrit,
					Projectile.Element, Projectile.SlowTime, Projectile.BurnDps, Projectile.StunTime, Projectile.ArmorPierce,
												&RemovedHp, Projectile.Style, true, Projectile.Knockback, Projectile.Shooter.Get(), CrateContactLimit, Projectile.Origin,
												Projectile.SlowStrength);
				WeaponProofActiveShot = SavedProofShot;
				if (AWS2PlayerPawn* Shooter = Projectile.Shooter.Get(); Shooter && !Shooter->bDown && RemovedHp > 0.f)
				{
					Shooter->Heal(RemovedHp * Projectile.Lifesteal * 0.01f);
				}
				if (bTraceLaunch)
				{
					WS2PackageTrace::Write(FString::Printf(
						TEXT("CRATE BREAK id=%u at=(%.1f,%.1f) height=%.1f flight=%.3f wall=%d radius=%.1f hits=%d damage=%.1f"),
						Projectile.VisualId, Contact.X, Contact.Y, ProjectileViewPosition(Projectile).Z,
						Projectile.FlightSeconds, bWall, Projectile.BlastRadius, Hits, RemovedHp));
				}
				Projectiles.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			}
			continue;
		}
		Grid.Query(From + Direction * (OpenLength * 0.5), OpenLength * 0.5 + Projectile.Radius + MaxEnemyRadius, Candidates);
		Contacts.Reset();
		for (const int32 Candidate : Candidates)
		{
			if (!Enemies.IsValidIndex(Candidate) || !Enemies[Candidate].bAlive || Projectile.Hits.Contains(Candidate))
			{
				continue;
			}
			const FEnemy& Enemy = Enemies[Candidate];
			const FVector2D Offset = Enemy.Pos - From;
			const double Along = FVector2D::DotProduct(Offset, Direction);
			const double ChordSq = FMath::Square(static_cast<double>(Projectile.Radius + Enemy.Radius))
				- FMath::Max(0.0, Offset.SizeSquared() - Along * Along);
			if (ChordSq < 0.0)
			{
				continue;
			}
			const double Chord = FMath::Sqrt(ChordSq);
			const double Entry = FMath::Max(0.0, Along - Chord);
			if (Along + Chord < 0.0 || Entry > OpenLength || (bWall && Entry + UE_SMALL_NUMBER >= OpenLength))
			{
				continue;
			}
			WS2ProjectileCover::FHit Occlusion;
			if (!WS2ProjectileCover::FirstContact(From + Direction * Entry, Enemy.Pos, 0.0, Arena->Blocks, Occlusion))
			{
				Contacts.Add(FEnemyContact{Candidate, Entry});
			}
		}
		Contacts.Sort([](const FEnemyContact& A, const FEnemyContact& B)
		{
			return A.Distance < B.Distance || (A.Distance == B.Distance && A.Index < B.Index);
		});

		bool bSpentOnEnemy = false;
		bool bBounced = false;
		for (const FEnemyContact& Contact : Contacts)
		{
			const int32 Candidate = Contact.Index;
			// A chain or blast from an earlier contact can already have removed this target.
			if (!Enemies.IsValidIndex(Candidate) || !Enemies[Candidate].bAlive)
			{
				continue;
			}
			const FVector2D EnemyOrigin = Enemies[Candidate].Pos;
			AdvanceTo(Contact.Distance);

			if (bTraceLaunch && Projectile.LaunchProgress < 1.f && Projectile.LaunchProgressPerSecond > 0.f
				&& !TracedProjectileContactStyles.Contains(Projectile.Style))
			{
				TracedProjectileContactStyles.Add(Projectile.Style);
				const FVector View = ProjectileViewPosition(Projectile);
				const FVector2D CollisionCenter = Arena->ArenaToWorld(Projectile.Pos);
				WS2PackageTrace::Write(FString::Printf(
					TEXT("WEAPON PROJECTILE LAUNCH role=authority family=%s phase=contact visual=(%.2f,%.2f,%.2f) collision=(%.2f,%.2f) weight=%.3f"),
					WS2WeaponVisual::Profile(Projectile.Style).Family, View.X, View.Y, View.Z,
					CollisionCenter.X, CollisionCenter.Y, Projectile.LaunchWeight()));
			}
			Projectile.Hits.Add(Candidate);
			float RemovedHp = DamageEnemy(Candidate, Projectile.Damage, Projectile.bCrit, Direction, Projectile.Knockback,
				Projectile.Element, Projectile.SlowTime, Projectile.BurnDps, Projectile.StunTime,
				Projectile.ArmorPierce, false, Projectile.Style, &Projectile, Projectile.Shooter.Get(), true, Projectile.Origin,
				Projectile.SlowStrength);

			float* DamageDealt = Projectile.Lifesteal > 0.f ? &RemovedHp : nullptr;
			const uint64 SavedProofShot = WeaponProofActiveShot;
			WeaponProofActiveShot = Projectile.ProofShot;
			if (Projectile.Chain > 0.f)
			{
				DamageChain(EnemyOrigin, Projectile.Damage * 0.7f,
					FMath::RoundToInt(Projectile.Chain), Projectile.ChainRange, false,
					Projectile.Element, Projectile.StunTime, Projectile.ArmorPierce, DamageDealt, Projectile.Style,
					nullptr, Projectile.Shooter.Get(), Projectile.Origin);
			}
			if (Projectile.BlastRadius > 0.f)
			{
				EmitWeaponFx(EWS2WeaponFxKind::Ring, Projectile.Style, EnemyOrigin, EnemyOrigin, Projectile.BlastRadius, 0.f, nullptr, INDEX_NONE, FName(*Projectile.Origin), Projectile.FusionId);
				DamageArea(EnemyOrigin, Projectile.BlastRadius, Projectile.Damage * 0.6f, false,
					Projectile.Element, Projectile.SlowTime, Projectile.BurnDps, 0.f, 0.f, DamageDealt, Projectile.Style,
					false, 0.f, Projectile.Shooter.Get(), 0, Projectile.Origin, Projectile.SlowStrength);
			}
			WeaponProofActiveShot = SavedProofShot;
			if (DamageDealt && RemovedHp > 0.f)
			{
				if (AWS2PlayerPawn* Shooter = Projectile.Shooter.Get(); Shooter && !Shooter->bDown)
				{
					Shooter->Heal(RemovedHp * Projectile.Lifesteal * 0.01f);
				}
			}
			if (Projectile.BounceLeft > 0)
			{
				const int32 Next = FindBounceTarget(Projectile, EnemyOrigin);
				if (Next != INDEX_NONE)
				{
					const FVector2D NextOrigin = Enemies[Next].Pos;
					const FVector2D NextDirection = (NextOrigin - EnemyOrigin).GetSafeNormal();
					const float ProjectileSpeed = Projectile.Vel.Size();
					if (!NextDirection.IsNearlyZero() && ProjectileSpeed > 0.f)
					{
						Projectile.Pos = EnemyOrigin;
						Projectile.Vel = NextDirection * ProjectileSpeed;
						Projectile.Damage *= BounceDamageFalloff;
						Projectile.Life = FMath::Max(Projectile.Life, 0.65f);
						--Projectile.BounceLeft;
						bBounced = true;
						if (bTraceBounce && BounceTraceCount < 200)
						{
							++BounceTraceCount;
							WS2PackageTrace::Write(FString::Printf(
								TEXT("WEAPON BOUNCE kind=enemy style=%d from=(%.2f,%.2f) to=(%.2f,%.2f) left=%d damage=%.2f distance=%.1f"),
								static_cast<int32>(Projectile.Style), EnemyOrigin.X, EnemyOrigin.Y, NextOrigin.X, NextOrigin.Y,
								Projectile.BounceLeft, Projectile.Damage, FVector2D::Distance(EnemyOrigin, NextOrigin)));
						}
						break;
					}
				}
			}
			if (Projectile.PierceLeft <= 0)
			{
				bSpentOnEnemy = true;
				break;
			}
			--Projectile.PierceLeft;
		}
		if (bBounced)
		{
			continue;
		}

		bool bWallBounced = false;
		if (!bSpentOnEnemy)
		{
			AdvanceTo(OpenLength);
			if (bWall)
			{
				const bool bWater = Projectile.Style == EWS2WeaponStyle::Water;
				const EWS2WeaponFxKind Kind = bWater ? EWS2WeaponFxKind::CoverSplash : EWS2WeaponFxKind::CoverSpark;
				const FVector WorldAnchor(Arena->ArenaToWorld(Wall.Point), ProjectileViewPosition(Projectile).Z);
				EmitWeaponFx(Kind, Projectile.Style, Wall.Point, Wall.Point + Wall.Normal * 30.0, 0.f, 0.f, &WorldAnchor, INDEX_NONE, FName(*Projectile.Origin), Projectile.FusionId);
				++ProjectileWallHits;
				const double Now = GetWorld()->GetTimeSeconds();
				double& LastCoverCueAt = bWater ? LastCoverSplashAt : LastCoverRicochetAt;
				// Keep every visual contact. Short bursts share a sound per material before replication.
				const bool bPlayCoverCue = Now - LastCoverCueAt >= (bWater ? 0.110 : 0.090);
				if (bTraceCover)
				{
					const TCHAR* RoleName = GetNetMode() == NM_ListenServer ? TEXT("host") : TEXT("solo");
					WS2PackageTrace::Write(FString::Printf(
						TEXT("COVER CONTACT role=%s family=%s kind=%s point=(%.2f,%.2f,%.2f) normal=(%.2f,%.2f) audio=%s time=%.6f"),
						RoleName, WS2WeaponVisual::Profile(Projectile.Style).Family,
						bWater ? TEXT("coversplash") : TEXT("coverspark"), WorldAnchor.X, WorldAnchor.Y, WorldAnchor.Z,
						Wall.Normal.X, Wall.Normal.Y, bPlayCoverCue ? TEXT("sent") : TEXT("limited"), FPlatformTime::Seconds()));
				}
				if (bPlayCoverCue)
				{
					LastCoverCueAt = Now;
					const WS2Audio::ESfx Cue = bWater ? WS2Audio::ESfx::CoverSplash : WS2Audio::ESfx::CoverRicochet;
					MulticastPlaySfx(static_cast<uint8>(Cue), WorldAnchor);
				}
				if (Projectile.BounceLeft > 0)
				{
					const FVector2D Incoming = Projectile.Vel.GetSafeNormal();
					const float ProjectileSpeed = Projectile.Vel.Size();
					FVector2D Reflected = Incoming - 2.0 * FVector2D::DotProduct(Incoming, Wall.Normal) * Wall.Normal;
					if (Reflected.SizeSquared() <= UE_SMALL_NUMBER)
					{
						Reflected = Wall.Normal;
					}
					Reflected = Reflected.GetSafeNormal();
					if (!Reflected.IsNearlyZero() && ProjectileSpeed > 0.f)
					{
						Projectile.Pos = Wall.Point + Wall.Normal * 0.75;
						Projectile.Vel = Reflected * ProjectileSpeed;
						Projectile.Damage *= BounceDamageFalloff;
						Projectile.Life = FMath::Max(Projectile.Life, 0.65f);
						--Projectile.BounceLeft;
						bWallBounced = true;
						if (bTraceBounce && BounceTraceCount < 200)
						{
							++BounceTraceCount;
							WS2PackageTrace::Write(FString::Printf(
								TEXT("WEAPON BOUNCE kind=wall style=%d from=(%.2f,%.2f) dir=(%.3f,%.3f) left=%d damage=%.2f"),
								static_cast<int32>(Projectile.Style), Wall.Point.X, Wall.Point.Y,
								Projectile.Vel.X, Projectile.Vel.Y, Projectile.BounceLeft, Projectile.Damage));
						}
					}
				}
			}
		}
		const bool bOffArena = Projectile.Pos.X < 0.f || Projectile.Pos.Y < 0.f
			|| Projectile.Pos.X > Extent.X || Projectile.Pos.Y > Extent.Y;
		if (!bSpentOnEnemy && !bWallBounced && Projectile.Hits.IsEmpty())
		{
			// Cover contacts after a pierce are follow-through, not a wasted shot.
			if (bWall)
			{
				++ProjectileMisses;
			}
			else if (Projectile.Life <= 0.f || bOffArena)
			{
				++ProjectileMisses;
				++ProjectileExpires;
			}
		}
		if (bSpentOnEnemy || (bWall && !bWallBounced) || Projectile.Life <= 0.f || bOffArena)
		{
			Projectiles.RemoveAtSwap(Index, 1, EAllowShrinking::No);
		}
	}
}

bool AWS2Crowd::AdvanceGroundEnemyShot(FEnemyShot& Shot, float DeltaSeconds)
{
	const FVector2D From = Shot.Pos;
	const bool bSpitter = Shot.ShooterSerial != 0;
	if (bSpitter && Shot.DistanceLeft <= UE_KINDA_SMALL_NUMBER)
	{
		return true;
	}
	const FVector2D Step = Shot.Vel * FMath::Min(Shot.Life, DeltaSeconds);
	const FVector2D Delta = bSpitter ? Step.GetClampedToMaxSize(FMath::Max(0.0, Shot.DistanceLeft)) : Step;
	const FVector2D To = From + Delta;
	const double Length = Delta.Size();
	const FVector2D Direction = Delta.GetSafeNormal();
	WS2ProjectileCover::FHit Wall;
	const bool bWall = WS2ProjectileCover::FirstContact(From, To, Shot.Radius, Arena->Blocks, Wall);
	const double OpenLength = bWall ? Length * Wall.Time : Length;

	AWS2PlayerPawn* Victim = nullptr;
	double ClosestHit = OpenLength;
	for (AWS2PlayerPawn* Target : Players)
	{
		if (!IsValid(Target) || Target->bDown)
		{
			continue;
		}
		const FVector2D Center = Target->GetArenaPos();
		const FVector2D Offset = Center - From;
		const double Along = FVector2D::DotProduct(Offset, Direction);
		const double ChordSquared = FMath::Square(static_cast<double>(Shot.Radius + Target->GetRadius()))
			- FMath::Max(0.0, Offset.SizeSquared() - Along * Along);
		if (ChordSquared <= 0.0)
		{
			continue;
		}
		const double Chord = FMath::Sqrt(ChordSquared);
		const double Entry = FMath::Max(0.0, Along - Chord);
		if (Along + Chord < 0.0 || Entry > ClosestHit || (Victim && Entry == ClosestHit) ||
			(bWall && Entry + UE_SMALL_NUMBER >= OpenLength))
		{
			continue;
		}
		WS2ProjectileCover::FHit Occlusion;
		if (!WS2ProjectileCover::FirstContact(From + Direction * Entry, Center, 0.0, Arena->Blocks, Occlusion))
		{
			Victim = Target;
			ClosestHit = Entry;
		}
	}

	Shot.Pos = From + Direction * ClosestHit;
	Shot.Life -= DeltaSeconds;
	if (bSpitter)
	{
		Shot.DistanceLeft -= ClosestHit;
	}
	if (Victim)
	{
		Victim->ApplyContactDamage(Shot.Damage, EWS2IncomingDamage::Projectile, -Shot.Vel, TEXT("Gegner"), TEXT("Projektil"));
	}
	else if (bWall)
	{
		const FVector WorldAnchor(Arena->ArenaToWorld(Wall.Point), LegacyEnemyShotHeight);
		EmitWeaponFx(EWS2WeaponFxKind::CoverSpark, EWS2WeaponStyle::Brass,
			Wall.Point, Wall.Point + Wall.Normal * 30.0, 0.f, 0.f, &WorldAnchor);
	}
	const FVector2D Extent = Arena->GetExtent();
	const bool bExpired = Shot.Life <= 0.f || (bSpitter && Shot.DistanceLeft <= UE_KINDA_SMALL_NUMBER) ||
		Shot.Pos.X < 0.0 || Shot.Pos.Y < 0.0 || Shot.Pos.X > Extent.X || Shot.Pos.Y > Extent.Y;
	const bool bFinished = Victim || bWall || bExpired;
	static const bool bTraceSpitter = [] {
		int32 Enabled = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2spittertrace="), Enabled) && Enabled > 0;
	}();
	if (bFinished && bSpitter && bTraceSpitter)
	{
		const TCHAR* Result = Victim ? TEXT("hit") : bWall ? TEXT("cover") : TEXT("range");
		WS2PackageTrace::Write(FString::Printf(TEXT("SPITTER BOLT serial=%d result=%s x=%.2f y=%.2f"),
			Shot.ShooterSerial, Result, Shot.Pos.X, Shot.Pos.Y));
	}
	return bFinished;
}

void AWS2Crowd::UpdateEnemyProjectiles(float Dt)
{
	if (Players.Num() == 0)
	{
		return;
	}
	const FVector2D Extent = Arena->GetExtent();
	BossVolleyClock += FMath::Max(0.f, Dt);
	const double Now = BossVolleyClock;

	for (int32 Index = EnemyProjectiles.Num() - 1; Index >= 0; --Index)
	{
		FEnemyShot& Shot = EnemyProjectiles[Index];
		if (Shot.ShooterSerial != 0 && !Shot.bBlockedByCover)
		{
			if (AdvanceShooterBolt(Shot, Dt))
			{
				EnemyProjectiles.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			}
			continue;
		}
		if (Shot.bBlockedByCover)
		{
			if (AdvanceGroundEnemyShot(Shot, Dt))
			{
				EnemyProjectiles.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			}
			continue;
		}
		Shot.Pos += Shot.Vel * Dt;
		Shot.Life -= Dt;

		bool bDead = Shot.Life <= 0.f || Shot.Pos.X < 0.f || Shot.Pos.Y < 0.f ||
			Shot.Pos.X > Extent.X || Shot.Pos.Y > Extent.Y;
		if (!bDead)
		{
			bool bSkippedByVolleyGuard = false;
			for (AWS2PlayerPawn* Target : Players)
			{
				if (IsValid(Target) && FVector2D::Distance(Shot.Pos, Target->GetArenaPos()) < Target->GetRadius() + Shot.Radius)
				{
					if (Shot.bBossVolley)
					{
						// A whole fan spawning at close range must not stack in one frame:
						// one volley hit per player, then a short guard before the next.
						double& NextHitAt = BossVolleyNextHitAt.FindOrAdd(TWeakObjectPtr<AWS2PlayerPawn>(Target));
						if (Now < NextHitAt)
						{
							// Check the remaining players first so an unguarded
							// co-op partner in the same frame can still be hit.
							bSkippedByVolleyGuard = true;
							continue;
						}
						NextHitAt = Now + WS2BossAbilities::BossVolleyHitGuard;
					}
					Target->ApplyContactDamage(Shot.Damage, EWS2IncomingDamage::Projectile, -Shot.Vel, TEXT("Gegner"), TEXT("Projektil"));
					bDead = true;
					break;
				}
			}
			if (bSkippedByVolleyGuard && !bDead)
			{
				// No other player was hit: consume the shot like before so a fan
				// cannot hit the same guarded player again after the window.
				bDead = true;
			}
		}
		if (bDead)
		{
			EnemyProjectiles.RemoveAtSwap(Index, 1, EAllowShrinking::No);
		}
	}
}

void AWS2Crowd::ForgetExpiredPickupOwner(AWS2PlayerPawn* LeavingPlayer)
{
	if (!LeavingPlayer)
	{
		return;
	}
	const TWeakObjectPtr<AWS2PlayerPawn> Key(LeavingPlayer);
	if (const int64* Pending = ExpiredPickupCredits.Find(Key))
	{
		UnattributedExpiredPickupCredits = SaturatingPickupSum(UnattributedExpiredPickupCredits, *Pending);
		ExpiredPickupCredits.Remove(Key);
	}
}

void AWS2Crowd::PreserveExpiredPickup(AWS2PlayerPawn* Nearest, int32 Amount)
{
	if (!HasAuthority() || Amount <= 0)
	{
		return;
	}
	// Drop attribution for disconnected or destroyed pawns without retaining
	// their objects. This also keeps the map bounded by the current roster.
	for (auto It = ExpiredPickupCredits.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			UnattributedExpiredPickupCredits = SaturatingPickupSum(UnattributedExpiredPickupCredits, It.Value());
			It.RemoveCurrent();
		}
	}
	int64& Credit = IsValid(Nearest)
		? ExpiredPickupCredits.FindOrAdd(TWeakObjectPtr<AWS2PlayerPawn>(Nearest))
		: UnattributedExpiredPickupCredits;
	Credit = SaturatingPickupSum(Credit, Amount);
}

void AWS2Crowd::UpdatePickups(float Dt)
{
	for (int32 Index = Pickups.Num() - 1; Index >= 0; --Index)
	{
		FPickup& Pickup = Pickups[Index];
		Pickup.Life -= Dt;
		AWS2PlayerPawn* Nearest = NearestPlayer(Pickup.Pos);
		if (!Nearest)
		{
			if (Pickup.Life <= 0.f)
			{
				PreserveExpiredPickup(nullptr, Pickup.Amount);
				Pickups.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			}
			continue;
		}
		const FVector2D PlayerPos = Nearest->GetArenaPos();

		const FVector2D Delta = PlayerPos - Pickup.Pos;
		const float Dist = Delta.Size();
		// The magnet is pure comfort: a ready Flow stage widens the pull, and an
		// uncollected pickup is still credited to the nearest player on expiry.
		const int32 FlowStage = Nearest->GetFlowStage();
		const float MagnetRadius = WS2FlowFeel::PickupMagnetRadius(FlowStage);
		const float MagnetSpeed = WS2FlowFeel::PickupMagnetSpeed(FlowStage);
		if (Dist < MagnetRadius && Dist > 1.f)
		{
			Pickup.Pos += (Delta / Dist) * FMath::Min(MagnetSpeed * Dt, Dist);
		}

		if (Dist < 55.f)
		{
			const TOptional<FVector> PickupOrigin = Arena
				? TOptional<FVector>(FVector(Arena->ArenaToWorld(Pickup.Pos), 12.f)) : TOptional<FVector>();
			CreditPickup(Nearest, Pickup.Amount, PickupOrigin);
			if (PickupOrigin.IsSet() && GetWorld() && GetWorld()->GetTimeSeconds() - LastPickupSfxTime > 0.075f)
			{
				LastPickupSfxTime = GetWorld()->GetTimeSeconds();
				MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::Pickup), PickupOrigin.GetValue());
			}
			Pickups.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			continue;
		}

		if (Pickup.Life <= 0.f)
		{
			PreserveExpiredPickup(Nearest, Pickup.Amount);
			Pickups.RemoveAtSwap(Index, 1, EAllowShrinking::No);
		}
	}
}

void AWS2Crowd::SpawnPickupAt(const FVector2D& Position, int32 Amount)
{
	if (!HasAuthority())
	{
		return;
	}
	FPickup Pickup;
	Pickup.Pos = Position;
	Pickup.Amount = FMath::Max(1, Amount);
	Pickup.Life = 22.f;
	Pickups.Add(Pickup);
}

float AWS2Crowd::MitigateEnemyDamage(float Damage, float Armor, float ArmorPierce)
{
	const float EffectiveArmor = FMath::Max(0.f, Armor * (1.f - FMath::Clamp(ArmorPierce, 0.f, 0.9f)));
	if (Damage <= 0.f)
	{
		return 0.f;
	}
	// Armor softens a hit but never neutralises a weapon completely: measured
	// 2026-12-06, the low-damage tiers did exactly zero against tank, elite
	// and colossus armor. The floor keeps every tier able to contribute.
	const float Floor = Damage * ArmorMinDamageShare;
	return FMath::Max(Floor, Damage - EffectiveArmor * ArmorMitigationPerPoint);
}

void AWS2Crowd::BreakBresche(int32 Index, AWS2PlayerPawn* Shooter, bool bFromShatter)
{
	if (!Enemies.IsValidIndex(Index))
	{
		return;
	}
	FEnemy& Enemy = Enemies[Index];
	if (!Enemy.bAlive || Enemy.Bresche.BrittleTime <= 0.f)
	{
		return;
	}
	const bool bBoss = Enemy.bBoss;
	if (!bBoss)
	{
		const float Stun = bFromShatter ? WS2CombatDepth::ShatterStunSeconds : WS2CombatDepth::BreakStunSeconds;
		Enemy.AbilityStunTime = FMath::Max(Enemy.AbilityStunTime, Stun);
	}
	if (!bFromShatter)
	{
		const int32 ShooterId = Shooter && Shooter->GetPlayerState() ? Shooter->GetPlayerState()->GetPlayerId() : -1;
		PendingCameraImpact.Offer(EWS2CameraImpactKind::Critical, Enemy.Pos, ShooterId);
		PendingHitStop = FMath::Max(PendingHitStop, WS2CombatFeel::HitStopSeconds(WS2CombatFeel::EHitWeight::Critical));
		if (AWS2PlayerController* PC = Shooter ? Cast<AWS2PlayerController>(Shooter->GetController()) : nullptr)
		{
			PC->ClientHaptic(static_cast<uint8>(WS2Haptics::EEvent::BrescheBreak));
		}
	}
	if (Arena)
	{
		const FVector2D World = Arena->ArenaToWorld(Enemy.Pos);
		MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::BrescheBreak), FVector(World.X, World.Y, 0.f));
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ws2combattrace")))
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("BRESCHE BREAK enemy=%d boss=%d elite=%d hp=%.1f brittle=%.2f splash=%d"),
			Index, bBoss ? 1 : 0, Enemy.bElite ? 1 : 0, Enemy.Hp, Enemy.Bresche.BrittleTime, bFromShatter ? 1 : 0));
	}
}

float AWS2Crowd::DamageEnemy(int32 Index, float Damage, bool bCrit, const FVector2D& Dir, float Knockback,
	const FString& Element, float SlowTime, float BurnDps, float StunTime, float ArmorPierce, bool bPeriodic,
	EWS2WeaponStyle Style, const FProjectile* Projectile, AWS2PlayerPawn* Shooter, bool bEmitContact,
	const FString& Origin, float SlowStrength)
{
	// Herkunft zuerst aus dem expliziten Trigger, sonst aus dem fliegenden
	// Projektil. Leere Herkunft bedeutet: nie als Waffenschaden ausweisen.
	const FString EffectiveOrigin = !Origin.IsEmpty() ? Origin
		: (Projectile ? Projectile->Origin : FString());
	if (!Enemies.IsValidIndex(Index))
	{
		return 0.f;
	}

	FEnemy& Enemy = Enemies[Index];
	if (!Enemy.bAlive)
	{
		return 0.f;
	}
	if (Enemy.Bresche.Threshold <= 0.f)
	{
		WS2CombatDepth::InitBresche(Enemy.Bresche, WS2CombatDepth::BrescheThreshold(Enemy.MaxHp, Enemy.bElite || Enemy.bBounty, Enemy.bBoss));
	}

	float Remaining = FMath::Max(0.f, Damage);
	float Absorbed = 0.f;
	if (Enemy.Shield > 0.f)
	{
		Absorbed = FMath::Min(Enemy.Shield, Remaining);
		Enemy.Shield -= Absorbed;
		if (Enemy.Shield <= 0.f)
		{
			Enemy.Shield = 0.f;
			++Enemy.ShieldBreakSerial;
		}
		Remaining -= Absorbed;
	}

	const float Mitigated = MitigateEnemyDamage(Remaining, Enemy.Armor, ArmorPierce);
	const float MarkMultiplier = Enemy.AbilityMarkTime > 0.f ? 1.f + Enemy.AbilityMarkBonus : 1.f;
	const float BrescheMultiplier = WS2CombatDepth::DamageMultiplierFor(Enemy.Bresche.IsBrittle());
	float Applied = Mitigated * MarkMultiplier * BrescheMultiplier;
	if (Enemy.BossAddAI != TEXT("guardian"))
	{
		// A living guardian add shields nearby adds and the boss with a damage aura.
		for (const FEnemy& Other : Enemies)
		{
			if (Other.bAlive && Other.BossAddAI == TEXT("guardian")
				&& FVector2D::DistSquared(Other.Pos, Enemy.Pos) <= FMath::Square(360.f))
			{
				Applied *= 0.78f;
				break;
			}
		}
	}
	const auto& Bosses = WS2::FDatabase::Get().Bosses;
	if (Enemy.bBoss && Bosses.IsValidIndex(Enemy.BossIndex))
	{
		const auto& Phases = Bosses[Enemy.BossIndex].Phases;
		if (Phases.IsValidIndex(Enemy.Phase + 1))
		{
			// A burst can reach the next phase. Let the boss present the transition before taking further damage.
			const float Floor = Enemy.MaxHp * Phases[Enemy.Phase + 1].At;
			Applied = FMath::Min(Applied, FMath::Max(0.f, Enemy.Hp - Floor));
		}
	}
	const float HpBefore = Enemy.Hp;
	Enemy.Hp -= Applied;
	const float RemovedHp = FMath::Max(0.f, HpBefore - FMath::Max(0.f, Enemy.Hp));
	if (!bPeriodic && Damage > 0.f && Applied > 0.f)
	{
		++Enemy.HitCount;
		if (Enemy.FirstHitTime < 0.0 && GetWorld())
		{
			Enemy.FirstHitTime = GetWorld()->GetTimeSeconds();
		}
		const uint64 ProofShot = Projectile ? Projectile->ProofShot : WeaponProofActiveShot;
		if (ProofShot != 0)
		{
			if (TSet<int32>* Targets = WeaponProofTargets.Find(ProofShot))
			{
				Targets->Add(Index);
			}
		}
	}
	if (!bPeriodic && Damage > 0.f && RemovedHp > 0.f && Shooter)
	{
		// Only HP actually removed builds pressure: no shield absorption, no overkill.
		const float PressureBefore = Enemy.Bresche.Pressure;
		if (WS2CombatDepth::AddPressure(Enemy.Bresche, RemovedHp, bCrit))
		{
			BreakBresche(Index, Shooter, false);
		}
		else if (Enemy.Bresche.Pressure > PressureBefore)
		{
			Enemy.BrescheFeedback = WS2StatusGlyphs::PressurePulseSeconds;
		}
	}
	// Periodic ticks (burn) stay silent. Sustained LaserOrbit slices run with
	// bPeriodic=true plus bLaserOrbitFeedback so the hit marker and throttled
	// contact SFX show while damage numbers stay at shot cadence.
	if ((!bPeriodic || bLaserOrbitFeedback) && Damage > 0.f)
	{
		static const bool bLaserProof = WS2_PROOF_FLAG("ws2laserproof");
		const EWS2ImpactFeedback Feedback = GetImpactFeedback(Applied, bCrit);
		if (bLaserProof && bLaserOrbitFeedback)
		{
			++LaserOrbitProof.FeedbackEvents;
		}
		++HitFeedbackTotals[static_cast<int32>(Feedback) - 1];
		const int32 WeaponPalette = WS2WeaponVisual::PaletteIndex(EffectiveOrigin);
		if (Enemy.HitFeedbackTime <= 0.f || Feedback >= Enemy.HitFeedback)
		{
			Enemy.HitFeedback = Feedback;
			Enemy.HitFeedbackTime = HitFeedbackDuration;
			Enemy.HitFeedbackHeading = Feedback == EWS2ImpactFeedback::Normal ? WS2HitMarkerPlacement::EncodeHeading(Dir) : 0;
			Enemy.HitFeedbackStyle = Style == EWS2WeaponStyle::Count ? 0 : static_cast<uint8>(Style);
			Enemy.HitFeedbackVariant = static_cast<uint8>(FMath::Clamp(WeaponPalette, 0, 255));
		}
		const bool bCriticalImpact = Feedback == EWS2ImpactFeedback::Critical;
		const bool bBlocked = Feedback == EWS2ImpactFeedback::Blocked;
		const FVector2D Contact = Enemy.Pos - Dir * FMath::Min(Enemy.Radius * 0.55f, 20.f);
		// A capped blast still applies its damage and feedback here; it only skips the contact spark.
		if (bEmitContact && Projectile)
		{
			const WS2WeaponImpactPlacement::FContact Surface = WS2WeaponImpactPlacement::ProjectileContact(
				Enemy.Pos, Enemy.Radius, Projectile->Pos, Dir);
			const FVector Impact(Arena->ArenaToWorld(Surface.Point), ProjectileViewPosition(*Projectile).Z);
			// Movement-aware impact: faster projectiles read as a slightly larger,
			// brighter contact; slow rounds stay subtle and readable.
			const float ProjectileSpeed = Projectile->Vel.Size();
			const float ImpactMoveScale = FMath::Clamp(ProjectileSpeed / 900.f, 0.85f, 1.25f);
			const float ImpactSize = (bCriticalImpact ? 48.f : (bBlocked ? 28.f : 34.f)) * ImpactMoveScale;
			EmitWeaponFx(bBlocked ? EWS2WeaponFxKind::Deflect : EWS2WeaponFxKind::Impact, Style,
				Surface.Point, Surface.Point + (bBlocked ? Surface.Ricochet : Dir) * 30.f,
				ImpactSize, static_cast<float>(Projectile->Silhouette), &Impact, INDEX_NONE, FName(*EffectiveOrigin), Projectile->FusionId);
			static const bool bTraceVfx = FParse::Param(FCommandLine::Get(), TEXT("ws2projectilevfxtrace"));
			if (bTraceVfx)
			{
				WS2PackageTrace::Write(FString::Printf(
					TEXT("PROJECTILE VFX IMPACT style=%d speed=%.0f scale=%.2f size=%.1f blocked=%d"),
					static_cast<int32>(Style), ProjectileSpeed, ImpactMoveScale, ImpactSize, bBlocked ? 1 : 0));
			}
		}
		else if (bEmitContact)
		{
			EmitWeaponFx(bBlocked ? EWS2WeaponFxKind::Deflect : EWS2WeaponFxKind::Impact, Style,
				Contact, Contact + Dir * (bBlocked ? -30.f : 30.f), bCriticalImpact ? 48.f : (bBlocked ? 28.f : 34.f), 0.f, nullptr, INDEX_NONE, FName(*EffectiveOrigin),
				Projectile ? Projectile->FusionId : NAME_None);
		}
		if (bCriticalImpact)
		{
			PendingCameraImpact.Offer(EWS2CameraImpactKind::Critical, Contact,
			Shooter && Shooter->GetPlayerState() ? Shooter->GetPlayerState()->GetPlayerId() : -1);
			// Ordinary contacts no longer stop the clock; only crits carry weight here.
			PendingHitStop = FMath::Max(PendingHitStop, WS2CombatFeel::HitStopSeconds(WS2CombatFeel::EHitWeight::Critical));
		}
		else if (!bBlocked && (Enemy.bElite || Enemy.bBoss))
		{
			PendingCameraImpact.Offer(EWS2CameraImpactKind::EliteHit, Contact,
			Shooter && Shooter->GetPlayerState() ? Shooter->GetPlayerState()->GetPlayerId() : -1);
		}
		float& LastImpactSfxTime = bCriticalImpact ? LastCriticalHitSfxTime : LastHitSfxTime;
		if (Arena && GetWorld() && GetWorld()->GetTimeSeconds() - LastImpactSfxTime > 0.085f)
		{
			LastImpactSfxTime = GetWorld()->GetTimeSeconds();
			WS2Audio::ESfx Cue = WS2Audio::ESfx::Hit;
			if (bCriticalImpact)
			{
				Cue = WS2Audio::ESfx::HitCritical;
			}
			else if (bBlocked)
			{
				Cue = WS2Audio::ESfx::HitBlocked;
			}
			else if (Feedback == EWS2ImpactFeedback::Normal)
			{
				const EWS2ProjectileSilhouette Silhouette = Projectile ? Projectile->Silhouette : EWS2ProjectileSilhouette::Family;
				Cue = WS2Audio::Detail::WeaponContactCue(Style, Silhouette, WeaponPalette);
			}
			const FVector2D HitWorld = Arena->ArenaToWorld(Enemy.Pos);
			MulticastPlaySfx(static_cast<uint8>(Cue), FVector(HitWorld.X, HitWorld.Y, 0.f));
		}
	}
	++ProjectileHits;
	if (GameMode && GameMode->IsNetVerifyActive() && NetVerifyDamageLogs < 40 && Applied > 0.f)
	{
		++NetVerifyDamageLogs;
		UE_LOG(LogWS2Crowd, Display, TEXT("NETVERIFY SERVER DAMAGE enemy=%d applied=%.1f hp=%.1f pos=%.0f,%.0f"),
			Index, Applied, Enemy.Hp, Enemy.Pos.X, Enemy.Pos.Y);
		WS2PackageTrace::Write(FString::Printf(TEXT("NETVERIFY SERVER DAMAGE enemy=%d applied=%.1f hp=%.1f pos=%.0f,%.0f"),
			Index, Applied, Enemy.Hp, Enemy.Pos.X, Enemy.Pos.Y));
	}
	const bool bFusionThermal = Element == TEXT("fire_ice");
	if (Element == TEXT("fire") || bFusionThermal)
	{
		const float NextDps = BurnDps > 0.f ? BurnDps : 3.f;
		if (NextDps >= Enemy.BurnDps)
		{
			Enemy.BurnStyle = EWS2WeaponStyle::Count;
			Enemy.BurnShooter = Shooter;
			Enemy.BurnOrigin = EffectiveOrigin;
		}
		Enemy.BurnTime = FMath::Max(Enemy.BurnTime, 2.2f);
		Enemy.BurnDps = FMath::Max(Enemy.BurnDps, NextDps);
	}
	else if (Element == TEXT("ice")) { ApplyEnemySlow(Enemy, SlowTime > 0.f ? SlowTime : 1.6f, SlowStrength); }
	else if (Element.IsEmpty() && Style == EWS2WeaponStyle::Water && SlowTime > 0.f)
	{
		ApplyEnemySlow(Enemy, SlowTime, SlowStrength);
	}
	else if (Element == TEXT("shock")) { Enemy.ShockTime = FMath::Max(Enemy.ShockTime, StunTime > 0.f ? StunTime : 0.35f); }
	else if (Element == TEXT("poison"))
	{
		const float NextDps = BurnDps > 0.f ? BurnDps : 2.f;
		if (NextDps >= Enemy.BurnDps)
		{
			Enemy.BurnStyle = Style;
			Enemy.BurnShooter = Shooter;
			Enemy.BurnOrigin = EffectiveOrigin;
		}
		Enemy.BurnTime = FMath::Max(Enemy.BurnTime, 3.0f);
		Enemy.BurnDps = FMath::Max(Enemy.BurnDps, NextDps);
	}
	else if (Element == TEXT("boom")) { ApplyEnemySlow(Enemy, 0.4f, 0.f); }
	// This explicit fusion-only element combines both statuses; ordinary fire
	// and ice shots retain their existing mutually exclusive behaviour.
	if (bFusionThermal && SlowTime > 0.f) ApplyEnemySlow(Enemy, SlowTime, SlowStrength);

	if (Knockback > 0.f && !Enemy.HasCommittedBossMotion())
	{
		Enemy.Pos += Dir.GetSafeNormal() * Knockback * 0.035f;
	}
	if (Absorbed + RemovedHp > 0.f)
	{
		// Bestaetigter Schaden: entnommene HP plus absorbiertes Schild.
		// Periodisches DoT (bPeriodic) laeuft ueber denselben Eintritt mit dem
		// hinterlegten BurnShooter und dessen BurnOrigin; kein zweites Buchen.
		const double Confirmed = static_cast<double>(Absorbed + RemovedHp);
		if (Shooter)
		{
			CreditWaveWeaponDamage(Shooter, Confirmed, EffectiveOrigin, EffectiveOrigin == TEXT("ability"));
		}
		else
		{
			CreditWaveUnattributedDamage(nullptr, Confirmed);
		}
	}
	if (!bPeriodic && Damage > 0.f && Arena && Absorbed + RemovedHp > 0.05f)
	{
		const FVector2D HitWorld = Arena->ArenaToWorld(Enemy.Pos);
		MulticastDamageNumber(FVector(HitWorld.X, HitWorld.Y, 0.f), Absorbed + RemovedHp, bCrit, Enemy.Radius);
	}
	if (Enemy.Hp <= 0.f)
	{
		KillEnemy(Index, Dir, Style, Shooter);
	}
	return RemovedHp;
}

void AWS2Crowd::KillEnemy(int32 Index, const FVector2D& FinalBlow, EWS2WeaponStyle Style, AWS2PlayerPawn* Shooter,
	bool bArenaHazard, const FString& HazardName)
{
	if (!Enemies.IsValidIndex(Index))
	{
		return;
	}
	FEnemy& Enemy = Enemies[Index];
	if (!Enemy.bAlive)
	{
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("ws2combattrace")) && !Enemy.bBoss &&
		WS2::FDatabase::Get().Enemies.IsValidIndex(Enemy.DefIndex) && GetWorld())
	{
		const double Now = GetWorld()->GetTimeSeconds();
		const double Ttk = Enemy.FirstHitTime >= 0.0 ? Now - Enemy.FirstHitTime : 0.0;
		const double Life = Now - Enemy.SpawnTime;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("COMBAT KILL wave=%d id=%s maxhp=%.1f ttk=%.3f life=%.3f hits=%d"),
			GameMode ? GameMode->GetState().Wave : 0, *WS2::FDatabase::Get().EnemyByIndex(Enemy.DefIndex).Id,
			Enemy.MaxHp, Ttk, Life, Enemy.HitCount));
	}
#if !UE_BUILD_SHIPPING
	if (!WaveApproachObservations.IsEmpty())
	{
		FinishWaveApproachOnDeath(Index, Enemy.Life);
	}
#endif
	const bool bBrittleShatter = Shooter != nullptr && !bArenaHazard && !Enemy.bBoss && Enemy.Bresche.BrittleTime > 0.f;
	const FVector2D ShatterPos = Enemy.Pos;
	CancelBossWarning(Enemy, TEXT("death"));
	CancelEnemyMelee(Enemy, TEXT("death"));
	CancelEnemyShooter(Enemy, TEXT("death"));
	CancelEnemyMortar(Enemy, TEXT("death"));
	Enemy.ActiveBossCharge.Reset();
	Enemy.bAlive = false;
	EnemyGaits.Remove(Enemy.Life);
	--AliveCount;
	++KillCount;
	if (Shooter)
	{
		CreditWaveKill(Shooter);
	}
	if (GameMode && GameMode->IsNetVerifyActive())
	{
		UE_LOG(LogWS2Crowd, Display, TEXT("NETVERIFY SERVER KILL enemy=%d pos=%.0f,%.0f alive=%d"),
			Index, Enemy.Pos.X, Enemy.Pos.Y, AliveCount);
		WS2PackageTrace::Write(FString::Printf(TEXT("NETVERIFY SERVER KILL enemy=%d pos=%.0f,%.0f alive=%d"),
			Index, Enemy.Pos.X, Enemy.Pos.Y, AliveCount));
	}
	FreeSlots.AddUnique(Index);
	if (!Enemy.bBoss && Arena && GetWorld() && GetWorld()->GetTimeSeconds() - LastKillSfxTime > 0.068f)
	{
		LastKillSfxTime = GetWorld()->GetTimeSeconds();
		const FVector2D KillWorld = Arena->ArenaToWorld(Enemy.Pos);
		MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::Kill), FVector(KillWorld.X, KillWorld.Y, 0.f));
	}

	if (Enemy.bBoss)
	{
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		if (Db.Bosses.IsValidIndex(Enemy.BossIndex))
		{
			const WS2::FBossDef& Def = Db.Bosses[Enemy.BossIndex];
			int32 Attacks = 0;
			if (FBossRuntime* Runtime = BossRuntimes.FindByPredicate(
				[Index](const FBossRuntime& Candidate)
				{
					return Candidate.EnemySlot == Index && !Candidate.bDefeated;
				}))
			{
				Attacks = Runtime->Attacks;
				Runtime->bDefeated = true;
				Runtime->Phase = Enemy.Phase;
				Runtime->Hp = 0.f;
				Runtime->PhaseReached.AddUnique(Enemy.Phase);
			}
			UE_LOG(LogWS2Crowd, Display, TEXT("BOSS DEFEATED id=%s name=%s phase=%d attacks=%d"),
				*Def.Id, *Def.Name, Enemy.Phase + 1, Attacks);
			WS2PackageTrace::Write(FString::Printf(
				TEXT("BOSS DEATH id=%s phase=%d attacks=%d hits=%d time=%.3f"),
				*Def.Id, Enemy.Phase + 1, Attacks, Enemy.HitCount,
				GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0));
			PendingHitStop = FMath::Max(PendingHitStop, WS2CombatFeel::HitStopSeconds(WS2CombatFeel::EHitWeight::BossKill));
			PendingCameraImpact.Offer(EWS2CameraImpactKind::BossDown, Enemy.Pos,
				Shooter && Shooter->GetPlayerState() ? Shooter->GetPlayerState()->GetPlayerId() : -1);
			PublishBossDefeat(Enemy);
			if (GameMode)
			{
				GameMode->AddBossKill(Def.Id, Def.Mat, Def.Xp);
				GameMode->OnEnemyKilled(Def.Id, Def.Name, true, true, Enemy.bBounty, Def.Xp, Enemy.Pos, Shooter, bArenaHazard, HazardName);
			}
		}
		return;
	}

	const WS2::FEnemyDef& Def = WS2::FDatabase::Get().EnemyByIndex(Enemy.DefIndex);
	PublishEnemyDefeat(Enemy, Def, FinalBlow, Style);
	if (KillCounts.IsValidIndex(Enemy.DefIndex))
	{
		++KillCounts[Enemy.DefIndex];
	}

	FPickup Pickup;
	Pickup.Pos = Enemy.Pos;
	Pickup.Amount = FMath::Max(1, Def.Mat);
	Pickup.Life = 22.f;
	Pickups.Add(Pickup);

	// Every kill carries weight; elites and bosses override the ordinary stop.
	PendingHitStop = FMath::Max(PendingHitStop, WS2CombatFeel::HitStopSeconds(Enemy.bElite
			? WS2CombatFeel::EHitWeight::EliteKill : WS2CombatFeel::EHitWeight::Kill));
	if (Enemy.bElite)
	{
		PendingCameraImpact.Offer(EWS2CameraImpactKind::EliteDown, Enemy.Pos,
			Shooter && Shooter->GetPlayerState() ? Shooter->GetPlayerState()->GetPlayerId() : -1);
	}
	else
	{
		PendingCameraImpact.Offer(EWS2CameraImpactKind::Kill, Enemy.Pos,
			Shooter && Shooter->GetPlayerState() ? Shooter->GetPlayerState()->GetPlayerId() : -1);
	}

	if (bBrittleShatter)
	{
		const float RadiusSq = FMath::Square(WS2CombatDepth::ShatterRadius);
		int32 Splashed = 0;
		int32 NeighborBreaks = 0;
		for (int32 OtherIndex = 0; OtherIndex < Enemies.Num(); ++OtherIndex)
		{
			if (OtherIndex == Index)
			{
				continue;
			}
			FEnemy& Other = Enemies[OtherIndex];
			if (!Other.bAlive || Other.bBoss || FVector2D::DistSquared(Other.Pos, ShatterPos) > RadiusSq)
			{
				continue;
			}
			if (Other.Bresche.Threshold <= 0.f)
			{
				WS2CombatDepth::InitBresche(Other.Bresche, WS2CombatDepth::BrescheThreshold(Other.MaxHp, Other.bElite || Other.bBounty, false));
			}
			const float PressureBefore = Other.Bresche.Pressure;
			++Splashed;
			if (WS2CombatDepth::AddShatterPressure(Other.Bresche))
			{
				BreakBresche(OtherIndex, Shooter, true);
				++NeighborBreaks;
			}
			else if (Other.Bresche.Pressure > PressureBefore)
			{
				Other.BrescheFeedback = WS2StatusGlyphs::PressurePulseSeconds;
			}
		}
		if (Arena)
		{
			const FVector2D ShatterWorld = Arena->ArenaToWorld(ShatterPos);
			MulticastPlaySfx(static_cast<uint8>(WS2Audio::ESfx::BrescheShatter), FVector(ShatterWorld.X, ShatterWorld.Y, 0.f));
		}
		PendingHitStop = FMath::Max(PendingHitStop, WS2CombatFeel::HitStopSeconds(WS2CombatFeel::EHitWeight::EliteKill));
		if (FParse::Param(FCommandLine::Get(), TEXT("ws2combattrace")))
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("BRESCHE SHATTER enemy=%d splashed=%d breaks=%d radius=%.0f"),
				Index, Splashed, NeighborBreaks, WS2CombatDepth::ShatterRadius));
		}
	}
	if (GameMode)
	{
		GameMode->AddKill(Def.Xp);
		GameMode->OnEnemyKilled(Def.Id, Def.Name, Enemy.bElite, false, Enemy.bBounty, Def.Xp, Enemy.Pos, Shooter, bArenaHazard, HazardName);
	}
}


void AWS2Crowd::NoteWavePlayer(AWS2PlayerPawn* Pawn)
{
	if (!Pawn || !HasAuthority())
	{
		return;
	}
	WavePawnsSeen.Add(TWeakObjectPtr<AWS2PlayerPawn>(Pawn));
}

double AWS2Crowd::LaserOrbitNow() const
{
	if (GetWorld())
	{
		if (const AGameStateBase* State = GetWorld()->GetGameState())
		{
			return State->GetServerWorldTimeSeconds();
		}
		return GetWorld()->GetTimeSeconds();
	}
	return 0.0;
}

int32 AWS2Crowd::SustainLaserOrbit(AWS2PlayerPawn& OwnerPawn, float Radius, float DamagePerHit,
	bool bCrit, const FString& Element, float SlowTime, float BurnDps, float StunTime,
	float ArmorPierce, float Interval, float RefreshSeconds, float* DamageDealt, AWS2PlayerPawn* Shooter,
	double NowSecondsOverride, float LifestealPct, const FString& Origin)
{
	if (!HasAuthority() || !Arena || Radius <= 0.f || DamagePerHit <= 0.f || Interval <= 0.f || OwnerPawn.bDown)
	{
		return 0;
	}
	const double Now = NowSecondsOverride >= 0.0 ? NowSecondsOverride : LaserOrbitNow();
	FLaserOrbitState* State = LaserOrbitStates.FindByPredicate([&OwnerPawn](const FLaserOrbitState& Candidate)
	{
		return Candidate.Owner.Get() == &OwnerPawn;
	});
	if (!State)
	{
		// One sustained orbit per pawn, so two owners never share centre or phase.
		if (LaserOrbitStates.Num() >= 8)
		{
			PruneLaserOrbitStates();
		}
		if (LaserOrbitStates.Num() >= 8)
		{
			return 0;
		}
		State = &LaserOrbitStates.AddDefaulted_GetRef();
		State->Owner = &OwnerPawn;
	}
	State->Radius = Radius;
	State->Shooter = Shooter ? Shooter : &OwnerPawn;
	State->Origin = Origin;
	State->DamagePerHit = DamagePerHit;
	State->bCrit = bCrit;
	State->Element = Element;
	State->SlowTime = SlowTime;
	State->BurnDps = BurnDps;
	State->StunTime = StunTime;
	State->ArmorPierce = ArmorPierce;
	State->Interval = Interval;
	State->LifestealPct = FMath::Max(0.f, LifestealPct);
	const double RefreshWindow = (RefreshSeconds > 0.f
		? FMath::Max(0.10, static_cast<double>(RefreshSeconds))
		: FMath::Max(0.10, static_cast<double>(Interval))) + 0.095;
	State->RefreshExpiresAt = Now + RefreshWindow;
	State->LastCheckAt = Now;
	State->NextCheckAt = Now + Interval;
	// Immediate slice at the caller's FireAt phase; later Tick slices carry lifesteal.
	const int32 Hits = ApplyLaserOrbitCheck(*State, OwnerPawn.GetArenaPos(), Now, DamageDealt);
	// One owned, replicated effect per pawn, refreshed every shot. The renderer
	// re-centres it on the owner every frame; it follows the pawn.
	FWS2WeaponFx* Fx = ActiveWeaponFx.FindByPredicate([&OwnerPawn](const FWS2WeaponFx& Effect)
	{
		return Effect.Kind == EWS2WeaponFxKind::LaserOrbit && Effect.LaserOrbitOwner.Get() == &OwnerPawn;
	});
	if (!Fx)
	{
		if (ActiveWeaponFx.Num() >= 96)
		{
			const int32 OldestTransient = ActiveWeaponFx.IndexOfByPredicate([](const FWS2WeaponFx& Effect)
			{
				return Effect.WaterHoseSeconds <= 0.f && Effect.Kind != EWS2WeaponFxKind::LaserOrbit;
			});
			if (OldestTransient == INDEX_NONE)
			{
				return Hits;
			}
			ActiveWeaponFx.RemoveAt(OldestTransient, 1, EAllowShrinking::No);
		}
		Fx = &ActiveWeaponFx.AddDefaulted_GetRef();
		Fx->Kind = EWS2WeaponFxKind::LaserOrbit;
		Fx->Style = EWS2WeaponStyle::Rail;
		Fx->WeaponId = FName(TEXT("laserzirkel"));
		Fx->PaletteKey = WS2WeaponVisual::PaletteIndex(TEXT("laserzirkel"));
		Fx->Color = WS2WeaponVisual::WeaponFxColor(TEXT("laserzirkel"), EWS2WeaponStyle::Rail);
		Fx->LaserOrbitOwner = &OwnerPawn;
	}
	Fx->Size = Radius;
	Fx->Aperture = static_cast<float>(RefreshWindow);
	Fx->Start = Arena->ArenaToWorld(OwnerPawn.GetArenaPos());
	Fx->End = Fx->Start;
	Fx->StartHeight = 72.f;
	Fx->StartedAt = static_cast<float>(Now);
	return Hits;
}

int32 AWS2Crowd::StepLaserOrbitCheck(AWS2PlayerPawn& OwnerPawn, double NowSecondsOverride)
{
	if (!HasAuthority() || !Arena || OwnerPawn.bDown)
	{
		return 0;
	}
	FLaserOrbitState* State = LaserOrbitStates.FindByPredicate([&OwnerPawn](const FLaserOrbitState& Candidate)
	{
		return Candidate.Owner.Get() == &OwnerPawn;
	});
	if (!State || State->DamagePerHit <= 0.f)
	{
		return 0;
	}
	const double Now = NowSecondsOverride >= 0.0 ? NowSecondsOverride : LaserOrbitNow();
	return ApplyLaserOrbitCheck(*State, OwnerPawn.GetArenaPos(), Now, nullptr);
}

int32 AWS2Crowd::ApplyLaserOrbitCheck(FLaserOrbitState& State, const FVector2D& Center, double Now, float* DamageDealt)
{
	// Windowed sweep over [LastCheckAt capped to 0.4 s / 10 intervals back, Now]
	// so a hitch or low framerate neither loses crossings nor replays unbounded
	// damage. DPS on an arc stays DamagePerHit per Interval at any framerate.
	const double CapSeconds = FMath::Max(0.4, 10.0 * static_cast<double>(State.Interval));
	double WindowStart = State.LastCheckAt;
	if (WindowStart > Now)
	{
		WindowStart = Now;
	}
	else if (WindowStart < Now - CapSeconds)
	{
		WindowStart = Now - CapSeconds;
	}
	const double WindowSeconds = Now - WindowStart;
	const bool bSweep = WindowSeconds > 0.0 && State.Interval > 0.f;
	const bool bLifestealSlice = DamageDealt == nullptr && State.LifestealPct > 0.f;
	static const bool bLaserProof = WS2_PROOF_FLAG("ws2laserproof");
	if (bLaserProof)
	{
		++LaserOrbitProof.Checks;
	}
	AWS2PlayerPawn* CreditShooter = State.Shooter.Get();
	if (!CreditShooter)
	{
		CreditShooter = State.Owner.Get();
	}
	struct FOrbitHit
	{
		int32 Index = INDEX_NONE;
		FVector2D Pos = FVector2D::ZeroVector;
		double DistanceSquared = 0.0;
		double Fraction = 0.0;
	};
	TArray<FOrbitHit> HitsList;
	HitsList.Reserve(FMath::Min(Enemies.Num(), 64));
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		const FEnemy& Enemy = Enemies[Index];
		if (!Enemy.bAlive)
		{
			continue;
		}
		const FVector2D Delta = Enemy.Pos - Center;
		const double DistanceSquared = Delta.SizeSquared();
		const double Outer = static_cast<double>(State.Radius) + Enemy.Radius;
		const double Inner = FMath::Max(0.0, static_cast<double>(State.Radius) - Enemy.Radius);
		if (DistanceSquared > Outer * Outer || DistanceSquared < Inner * Inner)
		{
			continue;
		}
		const double Fraction = bSweep
			? WS2WeaponVisual::LaserOrbitArcSweepFraction(Center, Enemy.Pos, State.Radius, Enemy.Radius, WindowStart, Now)
			: (WS2WeaponVisual::IsOnLaserOrbitArc(Center, Enemy.Pos, State.Radius, Enemy.Radius, Now) ? 1.0 : 0.0);
		if (bLaserProof)
		{
			++LaserOrbitProof.RingEnemyChecks;
			if (Fraction <= 0.0)
			{
				++LaserOrbitProof.RingNoArcEnemyChecks;
				if (LaserOrbitProofClipBudget > 0)
				{
					--LaserOrbitProofClipBudget;
					const double Bearing = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
					WS2PackageTrace::Write(FString::Printf(
						WS2_PROOF_TEXT(TEXT("LASER PROOF RING-NOARC t=%.3f enemy=%d dist=%.1f bearing=%.1f frac=0.0000 hp=%.1f"), TEXT("%.3f%d%.1f%.1f%.1f")),
						Now, Index, FMath::Sqrt(DistanceSquared), Bearing, Enemy.Hp));
				}
			}
		}
		if (Fraction <= 0.0 || State.DamagePerHit <= 0.f)
		{
			continue;
		}
		const double Scale = bSweep ? Fraction * WindowSeconds / static_cast<double>(State.Interval) : 1.0;
		if (State.DamagePerHit * static_cast<float>(Scale) <= 0.f)
		{
			continue;
		}
		HitsList.Add(FOrbitHit{Index, Enemy.Pos, DistanceSquared, Fraction});
	}
	// Rank the nearest hits first so only LaserOrbitContactLimit enemies spark.
	const int32 SparkLimit = FMath::Min(HitsList.Num(), LaserOrbitContactLimit);
	for (int32 Slot = 0; Slot < SparkLimit; ++Slot)
	{
		int32 Best = Slot;
		for (int32 Candidate = Slot + 1; Candidate < HitsList.Num(); ++Candidate)
		{
			if (HitsList[Candidate].DistanceSquared < HitsList[Best].DistanceSquared)
			{
				Best = Candidate;
			}
		}
		if (Best != Slot)
		{
			Swap(HitsList[Slot], HitsList[Best]);
		}
	}
	int32 Hits = 0;
	int32 SparksEmitted = 0;
	const bool bWasLaserOrbitFeedback = bLaserOrbitFeedback;
	bLaserOrbitFeedback = true;
	for (int32 Slot = 0; Slot < HitsList.Num(); ++Slot)
	{
		const FOrbitHit& Hit = HitsList[Slot];
		const int32 Index = Hit.Index;
		if (!Enemies.IsValidIndex(Index) || !Enemies[Index].bAlive)
		{
			continue;
		}
		const double Scale = bSweep ? Hit.Fraction * WindowSeconds / static_cast<double>(State.Interval) : 1.0;
		const float SliceDamage = State.DamagePerHit * static_cast<float>(Scale);
		if (SliceDamage <= 0.f)
		{
			continue;
		}
		const FVector2D Delta = Hit.Pos - Center;
		const bool bSpark = Slot < SparkLimit && SparksEmitted < LaserOrbitContactLimit;
		if (bSpark)
		{
			++SparksEmitted;
		}
		const float RemovedHp = DamageEnemy(Index, SliceDamage, State.bCrit, Delta.GetSafeNormal(), 0.f,
			State.Element, State.SlowTime, State.BurnDps, State.StunTime, State.ArmorPierce, true,
			EWS2WeaponStyle::Rail, nullptr, CreditShooter, bSpark, State.Origin);
		if (bLaserProof)
		{
			LaserOrbitProof.DamageDealt += RemovedHp;
			if (bSpark)
			{
				++LaserOrbitProof.ContactSparks;
			}
			if (RemovedHp > 0.f)
			{
				++LaserOrbitProof.ArcHits;
			}
			if (LaserOrbitProofTraceBudget > 0)
			{
				--LaserOrbitProofTraceBudget;
				const double Bearing = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
				WS2PackageTrace::Write(FString::Printf(
					WS2_PROOF_TEXT(TEXT("LASER PROOF ARC-HIT t=%.3f enemy=%d dist=%.1f bearing=%.1f frac=%.4f slice=%.3f removed=%.3f hp=%.1f spark=%d window=%.3f"), TEXT("%.3f%d%.1f%.1f%.4f%.3f%.3f%.1f%d%.3f")),
					Now, Index, FMath::Sqrt(Hit.DistanceSquared), Bearing, Hit.Fraction, SliceDamage, RemovedHp,
					Enemies.IsValidIndex(Index) ? Enemies[Index].Hp : 0.f, bSpark ? 1 : 0, WindowSeconds));
			}
		}
		if (DamageDealt)
		{
			*DamageDealt += RemovedHp;
		}
		else if (bLifestealSlice && RemovedHp > 0.f && CreditShooter && !CreditShooter->bDown)
		{
			// Later sustained slices heal proportionally; the immediate slice is
			// healed by FireAt through DamageDealt.
			CreditShooter->Heal(RemovedHp * State.LifestealPct * 0.01f);
		}
		++Hits;
	}
	bLaserOrbitFeedback = bWasLaserOrbitFeedback;
	State.LastCheckAt = Now;
	State.NextCheckAt = Now + State.Interval;
	return Hits;
}

void AWS2Crowd::RemoveLaserOrbitFx(AWS2PlayerPawn* OwnerPawn)
{
	if (!OwnerPawn)
	{
		return;
	}
	ActiveWeaponFx.RemoveAll([OwnerPawn](const FWS2WeaponFx& Effect)
	{
		return Effect.Kind == EWS2WeaponFxKind::LaserOrbit && Effect.LaserOrbitOwner.Get() == OwnerPawn;
	});
}

void AWS2Crowd::PruneLaserOrbitStates(double NowSecondsOverride)
{
	const double Now = NowSecondsOverride >= 0.0 ? NowSecondsOverride : LaserOrbitNow();
	for (int32 Index = LaserOrbitStates.Num() - 1; Index >= 0; --Index)
	{
		const TWeakObjectPtr<AWS2PlayerPawn> OrbitOwner = LaserOrbitStates[Index].Owner;
		if (!OrbitOwner.IsValid() || OrbitOwner->bDown || Now >= LaserOrbitStates[Index].RefreshExpiresAt)
		{
			RemoveLaserOrbitFx(OrbitOwner.Get());
			LaserOrbitStates.RemoveAt(Index, 1, EAllowShrinking::No);
		}
	}
}

void AWS2Crowd::CreditWaveWeaponDamage(AWS2PlayerPawn* Pawn, double Amount, const FString& Origin,
	bool bAbilityOrigin)
{
	if (!Pawn || !HasAuthority() || !(Amount > 0.0) || !FMath::IsFinite(Amount))
	{
		return;
	}
	const TWeakObjectPtr<AWS2PlayerPawn> Key(Pawn);
	WavePawnsSeen.Add(Key);
	if (bAbilityOrigin)
	{
		WaveAbilityDamageKnownPlayers.Add(Key);
		double& Total = WaveAbilityDamageByPlayer.FindOrAdd(Key);
		Total += Amount;
		RunAbilityDamageByPlayer.FindOrAdd(Key) += Amount;
		return;
	}
	if (Origin.IsEmpty())
	{
		// Known player, unknown weapon: keep it only in the per-player
		// unattributed counter. The global total counts damage with unknown
		// player origin only, so the same damage must not appear twice.
		double& Total = WaveUnattributedDamageByPlayer.FindOrAdd(Key);
		Total += Amount;
		RunUnattributedDamageByPlayer.FindOrAdd(Key) += Amount;
		return;
	}
	WaveWeaponDamageKnownPlayers.Add(Key);
	double& Total = WaveWeaponDamageByPlayer.FindOrAdd(Key);
	Total += Amount;
	TMap<FString, double>& ByWeapon = WaveWeaponDamageByWeaponId.FindOrAdd(Key);
	double& WeaponTotal = ByWeapon.FindOrAdd(Origin);
	WeaponTotal += Amount;
	TMap<FString, double>& RunByWeapon = RunWeaponDamageByWeaponId.FindOrAdd(Key);
	RunByWeapon.FindOrAdd(Origin) += Amount;
}

void AWS2Crowd::CreditWaveUnattributedDamage(AWS2PlayerPawn* Pawn, double Amount)
{
	if (!HasAuthority() || !(Amount > 0.0) || !FMath::IsFinite(Amount))
	{
		return;
	}
	WaveUnattributedDamageTotal += Amount;
	if (Pawn)
	{
		const TWeakObjectPtr<AWS2PlayerPawn> Key(Pawn);
		WavePawnsSeen.Add(Key);
		double& Total = WaveUnattributedDamageByPlayer.FindOrAdd(Key);
		Total += Amount;
		RunUnattributedDamageByPlayer.FindOrAdd(Key) += Amount;
	}
}

#if !UE_BUILD_SHIPPING
void AWS2Crowd::AddRunDamageForProof(AWS2PlayerPawn* Pawn, const TArray<FWS2WaveWeaponReport>& Weapons,
	double AbilityDamage, double UnattributedDamage)
{
	if (!Pawn)
	{
		return;
	}
	const TWeakObjectPtr<AWS2PlayerPawn> Key(Pawn);
	TMap<FString, double>& RunByWeapon = RunWeaponDamageByWeaponId.FindOrAdd(Key);
	for (const FWS2WaveWeaponReport& Row : Weapons)
	{
		if (!Row.WeaponId.IsEmpty() && Row.DamageDealt > 0.0 && FMath::IsFinite(Row.DamageDealt))
		{
			RunByWeapon.FindOrAdd(Row.WeaponId) += Row.DamageDealt;
		}
	}
	if (AbilityDamage > 0.0 && FMath::IsFinite(AbilityDamage))
	{
		RunAbilityDamageByPlayer.FindOrAdd(Key) += AbilityDamage;
	}
	if (UnattributedDamage > 0.0 && FMath::IsFinite(UnattributedDamage))
	{
		RunUnattributedDamageByPlayer.FindOrAdd(Key) += UnattributedDamage;
	}
}
#endif

void AWS2Crowd::CreditWaveKill(AWS2PlayerPawn* Pawn)
{
	if (!Pawn || !HasAuthority())
	{
		return;
	}
	const TWeakObjectPtr<AWS2PlayerPawn> Key(Pawn);
	WavePawnsSeen.Add(Key);
	int32& Total = WaveKillsByPlayer.FindOrAdd(Key);
	++Total;
}

void AWS2Crowd::BeginWaveReportStats()
{
	if (!HasAuthority())
	{
		return;
	}
	WaveWeaponDamageByPlayer.Reset();
	WaveWeaponDamageByWeaponId.Reset();
	WaveAbilityDamageByPlayer.Reset();
	WaveUnattributedDamageByPlayer.Reset();
	WaveUnattributedDamageTotal = 0.0;
	WaveKillsByPlayer.Reset();
	WaveWeaponDamageKnownPlayers.Reset();
	WaveAbilityDamageKnownPlayers.Reset();
	WavePawnsSeen.Reset();
	for (AWS2PlayerPawn* Pawn : Players)
	{
		NoteWavePlayer(Pawn);
	}
}

void AWS2Crowd::GetWaveReportStats(AWS2PlayerPawn* Pawn, double& OutWeaponDamage, bool& bOutKnown, int32& OutKills) const
{
	OutWeaponDamage = 0.0;
	bOutKnown = false;
	OutKills = 0;
	if (!Pawn)
	{
		return;
	}
	const TWeakObjectPtr<AWS2PlayerPawn> Key(Pawn);
	if (const double* Damage = WaveWeaponDamageByPlayer.Find(Key))
	{
		OutWeaponDamage = *Damage;
	}
	bOutKnown = WaveWeaponDamageKnownPlayers.Contains(Key);
	if (const int32* Kills = WaveKillsByPlayer.Find(Key))
	{
		OutKills = *Kills;
	}
}

void AWS2Crowd::GetWaveWeaponDamageByWeapon(AWS2PlayerPawn* Pawn, TArray<FWS2WaveWeaponReport>& OutRows) const
{
	OutRows.Reset();
	if (!Pawn)
	{
		return;
	}
	const TWeakObjectPtr<AWS2PlayerPawn> Key(Pawn);
	const TMap<FString, double>* ByWeapon = WaveWeaponDamageByWeaponId.Find(Key);
	if (!ByWeapon)
	{
		return;
	}
	for (const TPair<FString, double>& Entry : *ByWeapon)
	{
		FWS2WaveWeaponReport Row;
		Row.WeaponId = Entry.Key;
		Row.DamageDealt = Entry.Value;
		if (const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(Entry.Key))
		{
			Row.WeaponName = Def->Name;
		}
		if (Row.WeaponName.IsEmpty())
		{
			Row.WeaponName = Entry.Key;
		}
		OutRows.Add(Row);
	}
	OutRows.Sort([](const FWS2WaveWeaponReport& A, const FWS2WaveWeaponReport& B)
	{
		return A.DamageDealt == B.DamageDealt ? A.WeaponId < B.WeaponId : A.DamageDealt > B.DamageDealt;
	});
}

void AWS2Crowd::GetRunWeaponDamageByWeapon(AWS2PlayerPawn* Pawn, TArray<FWS2WaveWeaponReport>& OutRows) const
{
	OutRows.Reset();
	if (!Pawn)
	{
		return;
	}
	const TMap<FString, double>* ByWeapon = RunWeaponDamageByWeaponId.Find(TWeakObjectPtr<AWS2PlayerPawn>(Pawn));
	if (!ByWeapon)
	{
		return;
	}
	for (const TPair<FString, double>& Entry : *ByWeapon)
	{
		if (!(Entry.Value > 0.0))
		{
			continue;
		}
		FWS2WaveWeaponReport Row;
		Row.WeaponId = Entry.Key;
		Row.DamageDealt = Entry.Value;
		if (const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(Entry.Key))
		{
			Row.WeaponName = Def->Name;
		}
		if (Row.WeaponName.IsEmpty())
		{
			Row.WeaponName = Entry.Key;
		}
		OutRows.Add(Row);
	}
	OutRows.Sort([](const FWS2WaveWeaponReport& A, const FWS2WaveWeaponReport& B)
	{
		return A.DamageDealt == B.DamageDealt ? A.WeaponId < B.WeaponId : A.DamageDealt > B.DamageDealt;
	});
}

bool AWS2Crowd::GetRunBestWeapon(AWS2PlayerPawn* Pawn, FWS2WaveWeaponReport& OutRow) const
{
	OutRow = FWS2WaveWeaponReport();
	if (!Pawn)
	{
		return false;
	}
	const TMap<FString, double>* ByWeapon = RunWeaponDamageByWeaponId.Find(TWeakObjectPtr<AWS2PlayerPawn>(Pawn));
	if (!ByWeapon)
	{
		return false;
	}
	const TPair<FString, double>* Best = nullptr;
	for (const TPair<FString, double>& Entry : *ByWeapon)
	{
		if (Entry.Value > 0.0 && (!Best || Entry.Value > Best->Value
			|| (Entry.Value == Best->Value && Entry.Key < Best->Key)))
		{
			Best = &Entry;
		}
	}
	if (!Best)
	{
		return false;
	}
	OutRow.WeaponId = Best->Key;
	OutRow.DamageDealt = Best->Value;
	if (const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(Best->Key))
	{
		OutRow.WeaponName = Def->Name;
	}
	if (OutRow.WeaponName.IsEmpty())
	{
		OutRow.WeaponName = Best->Key;
	}
	return true;
}

double AWS2Crowd::GetRunAbilityDamage(AWS2PlayerPawn* Pawn) const
{
	if (!Pawn)
	{
		return 0.0;
	}
	const double* Damage = RunAbilityDamageByPlayer.Find(TWeakObjectPtr<AWS2PlayerPawn>(Pawn));
	return Damage ? *Damage : 0.0;
}

double AWS2Crowd::GetRunUnattributedDamageForPlayer(AWS2PlayerPawn* Pawn) const
{
	if (!Pawn)
	{
		return 0.0;
	}
	const double* Damage = RunUnattributedDamageByPlayer.Find(TWeakObjectPtr<AWS2PlayerPawn>(Pawn));
	return Damage ? *Damage : 0.0;
}

double AWS2Crowd::GetWaveAbilityDamage(AWS2PlayerPawn* Pawn, bool& bOutKnown) const
{
	bOutKnown = false;
	if (!Pawn)
	{
		return 0.0;
	}
	const TWeakObjectPtr<AWS2PlayerPawn> Key(Pawn);
	bOutKnown = WaveAbilityDamageKnownPlayers.Contains(Key);
	if (const double* Damage = WaveAbilityDamageByPlayer.Find(Key))
	{
		return *Damage;
	}
	return 0.0;
}

double AWS2Crowd::GetWaveUnattributedDamageForPlayer(AWS2PlayerPawn* Pawn) const
{
	if (!Pawn)
	{
		return 0.0;
	}
	const TWeakObjectPtr<AWS2PlayerPawn> Key(Pawn);
	if (const double* Damage = WaveUnattributedDamageByPlayer.Find(Key))
	{
		return *Damage;
	}
	return 0.0;
}

double AWS2Crowd::GetCreditedWeaponDamage(AWS2PlayerPawn* Pawn) const
{
	double Damage = 0.0; bool bKnown = false; int32 Kills = 0;
	GetWaveReportStats(Pawn, Damage, bKnown, Kills);
	return Damage;
}

bool AWS2Crowd::HasCreditedWeaponDamage(AWS2PlayerPawn* Pawn) const
{
	double Damage = 0.0; bool bKnown = false; int32 Kills = 0;
	GetWaveReportStats(Pawn, Damage, bKnown, Kills);
	return bKnown;
}

int32 AWS2Crowd::GetCreditedKills(AWS2PlayerPawn* Pawn) const
{
	double Damage = 0.0; bool bKnown = false; int32 Kills = 0;
	GetWaveReportStats(Pawn, Damage, bKnown, Kills);
	return Kills;
}

void AWS2Crowd::BeginWeaponProofShot()
{
	WeaponProofActiveShot = WeaponProofNextShot++;
	WeaponProofTargets.Add(WeaponProofActiveShot, TSet<int32>());
}

void AWS2Crowd::ResetWeaponProofStats()
{
	WeaponProofTargets.Reset();
	WeaponProofNextShot = 1;
	WeaponProofActiveShot = 0;
	LaserOrbitProof = FLaserOrbitProofStats();
	LaserOrbitProofTraceBudget = WS2_PROOF_FLAG("ws2laserproof") ? 40 : 0;
	LaserOrbitProofClipBudget = WS2_PROOF_FLAG("ws2laserproof") ? 6 : 0;
}

void AWS2Crowd::ResetProofRandomStream()
{
	Rng = FWS2Rng(0x51EDC0DEull);
}

FString AWS2Crowd::WeaponProofDiag() const
{
	int32 HitShots = 0;
	int32 TotalTargets = 0;
	int32 MaxTargets = 0;
	for (const TPair<uint64, TSet<int32>>& Entry : WeaponProofTargets)
	{
		const int32 Targets = Entry.Value.Num();
		if (Targets > 0)
		{
			++HitShots;
			TotalTargets += Targets;
			MaxTargets = FMath::Max(MaxTargets, Targets);
		}
	}
	const int32 Shots = WeaponProofTargets.Num();
	const float HitsPerShot = Shots > 0 ? static_cast<float>(TotalTargets) / Shots : 0.f;
	const float MissShare = Shots > 0 ? 100.f * (Shots - HitShots) / Shots : 0.f;
	if (WS2_PROOF_FLAG("ws2laserproof"))
	{
		return FString::Printf(TEXT("shots=%d hit_shots=%d targets=%d hits_per_shot=%.3f miss_share=%.1f max_targets=%d laser_checks=%d laser_arc_hits=%d laser_ring_enemy_checks=%d laser_ring_noarc_checks=%d laser_sparks=%d laser_feedback=%d laser_damage_dealt=%.1f"),
			Shots, HitShots, TotalTargets, HitsPerShot, MissShare, MaxTargets,
			LaserOrbitProof.Checks, LaserOrbitProof.ArcHits, LaserOrbitProof.RingEnemyChecks,
			LaserOrbitProof.RingNoArcEnemyChecks, LaserOrbitProof.ContactSparks,
			LaserOrbitProof.FeedbackEvents, LaserOrbitProof.DamageDealt);
	}
	return FString::Printf(TEXT("shots=%d hit_shots=%d targets=%d hits_per_shot=%.3f miss_share=%.1f max_targets=%d"),
		Shots, HitShots, TotalTargets, HitsPerShot, MissShare, MaxTargets);
}

FString AWS2Crowd::GunplayDiag() const
{
	const bool bLead = !FParse::Param(FCommandLine::Get(), TEXT("ws2nolead"));
	const bool bPierceAim = !FParse::Param(FCommandLine::Get(), TEXT("ws2nopierceaim"));
	const float HitsPerFire = ProjectileFires > 0 ? static_cast<float>(ProjectileHits) / ProjectileFires : 0.f;
	const float MissRate = ProjectileFires > 0 ? 100.f * ProjectileMisses / ProjectileFires : 0.f;
	return FString::Printf(
		TEXT("lead=%d pierceAim=%d shots=%d hits=%d kills=%d wallHits=%d misses=%d expired=%d hitsPerFire=%.2f missRate=%.1f%%"),
		bLead ? 1 : 0, bPierceAim ? 1 : 0, ProjectileFires, ProjectileHits, KillCount, ProjectileWallHits,
		ProjectileMisses, ProjectileExpires, HitsPerFire, MissRate);
}

FString AWS2Crowd::RenderDiag() const
{
	int32 Instances = 0;
	int32 BossInstances = 0;
	for (const UInstancedStaticMeshComponent* Mesh : EnemyMeshes)
	{
		if (Mesh)
		{
			Instances += Mesh->GetInstanceCount();
		}
	}
	for (const UInstancedStaticMeshComponent* Mesh : BossMeshes)
	{
		if (Mesh)
		{
			BossInstances += Mesh->GetInstanceCount();
		}
	}

	FString MeshPath = TEXT("none");
	FString MatPath = TEXT("none");
	FString Param = TEXT("n/a");
	if (EnemyMeshes.Num() > 0 && EnemyMeshes[0])
	{
		MeshPath = EnemyMeshes[0]->GetStaticMesh() ? EnemyMeshes[0]->GetStaticMesh()->GetPathName() : TEXT("no-mesh");
		if (const UMaterialInterface* Bound = EnemyMeshes[0]->GetMaterial(0))
		{
			MatPath = Bound->GetPathName();
			if (const UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Bound))
			{
				FLinearColor Value;
				if (Mid->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), Value))
				{
					Param = Value.ToString();
				}
			}
		}
	}

	FString Sample = TEXT("none");
	for (const FEnemy& Enemy : Enemies)
	{
		if (Enemy.bAlive)
		{
			const FVector2D World = Arena ? Arena->ArenaToWorld(Enemy.Pos) : Enemy.Pos;
			Sample = FString::Printf(TEXT("def=%d boss=%d pos=(%.0f,%.0f) r=%.0f"),
				Enemy.DefIndex, Enemy.bBoss ? 1 : 0, World.X, World.Y, Enemy.Radius);
			break;
		}
	}

	int32 Near = 0;
	int32 Mid = 0;
	int32 Far = 0;
	float DistSum = 0.f;
	const FVector2D PlayerPos = Player ? Player->GetArenaPos() : FVector2D::ZeroVector;
	for (const FEnemy& Enemy : Enemies)
	{
		if (!Enemy.bAlive)
		{
			continue;
		}
		const float Dist = FVector2D::Distance(Enemy.Pos, PlayerPos);
		DistSum += Dist;
		if (Dist < 400.f) ++Near;
		else if (Dist < 800.f) ++Mid;
		else ++Far;
	}
	const float AvgDist = AliveCount > 0 ? DistSum / AliveCount : 0.f;

	return FString::Printf(
		TEXT("meshes=%d bossMeshes=%d instances=%d bossInstances=%d mesh=%s mat=%s color=%s near=%d mid=%d far=%d avgDist=%.0f ")
		TEXT("overlapPairs=%d worstOverlap=%.2f fires=%d hits=%d kills=%d enemyShots=%d sample=%s ")
		TEXT("feedbackHits=%d/%d/%d feedbackVisible=%d/%d/%d feedbackPeak=%d/%d/%d ")
		TEXT("enemyShotInstances=%d/%d"),
		EnemyMeshes.Num(), BossMeshes.Num(), Instances, BossInstances, *MeshPath, *MatPath, *Param,
		Near, Mid, Far, AvgDist, OverlapPairs, WorstOverlap, ProjectileFires, ProjectileHits, KillCount,
		EnemyProjectiles.Num(), *Sample,
		HitFeedbackTotals[0], HitFeedbackTotals[1], HitFeedbackTotals[2],
		HitFeedbackVisible[0], HitFeedbackVisible[1], HitFeedbackVisible[2],
		HitFeedbackPeak[0], HitFeedbackPeak[1], HitFeedbackPeak[2],
		EnemyShotMesh ? EnemyShotMesh->GetInstanceCount() : 0,
		EnemyShotOutlineMesh ? EnemyShotOutlineMesh->GetInstanceCount() : 0);
}

void AWS2Crowd::ClearHitFeedbackMeshes()
{
	// Hard clear for wave resets and the impact proof: drops every marker layer.
	HitFeedbackOccupied.Reset();
	HitFeedbackWorldBounds.Reset();
	for (auto& Pair : HitFeedbackFrameLayers)
	{
		Pair.Value.Reset();
	}
	if (HitFeedbackOutlineMesh && HitFeedbackOutlineMesh->GetInstanceCount() > 0)
	{
		HitFeedbackOutlineMesh->ClearInstances();
	}
	for (int32 Index = 0; Index < HitFeedbackMeshes.Num(); ++Index)
	{
		if (HitFeedbackMeshes[Index] && HitFeedbackMeshes[Index]->GetInstanceCount() > 0)
		{
			HitFeedbackMeshes[Index]->ClearInstances();
		}
	}
	for (UInstancedStaticMeshComponent* Mesh : HitFeedbackStyleMeshes)
	{
		if (Mesh && Mesh->GetInstanceCount() > 0)
		{
			Mesh->ClearInstances();
		}
	}
	for (int32 Index = 0; Index < HitFeedbackKindCount; ++Index)
	{
		HitFeedbackVisible[Index] = 0;
	}
}

void AWS2Crowd::BeginHitFeedbackFrame()
{
	HitFeedbackOccupied.Reset();
	HitFeedbackWorldBounds.Reset();
	for (auto& Pair : HitFeedbackFrameLayers)
	{
		Pair.Value.Reset();
	}
	for (int32 Index = 0; Index < HitFeedbackKindCount; ++Index)
	{
		HitFeedbackVisible[Index] = 0;
	}
}

void AWS2Crowd::FlushHitFeedbackMeshes()
{
	// Same incremental pattern as the body and ground layers: keep the existing
	// prefix and only add or remove the tail. Layers without markers this frame
	// drop out once; they are never cleared and refilled while markers are live.
	for (auto& Pair : HitFeedbackFrameLayers)
	{
		FlushInstanceLayer(*Pair.Key, Pair.Value.Transforms, false);
		Pair.Value.CustomData.Reset();
	}
}

uint8 AWS2Crowd::GetRangedPose(const FEnemy& Enemy, double Now) const
{
	if (!Enemy.bSpitter && !Enemy.bMortar && Enemy.DefIndex != SaucerMeshDefIndex)
	{
		return 0;
	}
	if (Now < Enemy.RangedRecoilUntil)
	{
		const double Left = FMath::Clamp((Enemy.RangedRecoilUntil - Now) / RangedRecoilDuration, 0.0, 1.0);
		return static_cast<uint8>(128 + FMath::RoundToInt(127.0 * Left * Left));
	}

	const auto Brace = [Now](double Start, double End) -> uint8
	{
		const double Progress = FMath::Clamp((Now - Start) / FMath::Max(End - Start, 1.e-6), 0.0, 1.0);
		const double Smooth = Progress * Progress * (3.0 - 2.0 * Progress);
		return static_cast<uint8>(1 + FMath::RoundToInt(126.0 * Smooth));
	};
	if ((Enemy.bSpitter || Enemy.DefIndex == SaucerMeshDefIndex) && Enemy.ShooterSerial != 0)
	{
		if (const FWS2ShooterCue* Cue = ShooterCues.FindByPredicate(
			[Serial = Enemy.ShooterSerial](const FWS2ShooterCue& Candidate) { return Candidate.Serial == Serial; }))
		{
			return Brace(Cue->StartedAt, Cue->FireAt);
		}
	}
	if (Enemy.bMortar && Enemy.MortarSerial != 0)
	{
		if (const FWS2MortarCue* Cue = MortarCues.FindByPredicate(
			[Serial = Enemy.MortarSerial](const FWS2MortarCue& Candidate) { return Candidate.Serial == Serial; }))
		{
			return Brace(Cue->StartedAt, Cue->LaunchAt);
		}
	}
	return 0;
}

void AWS2Crowd::EnsureEnemyStatusMeshes()
{
	if (bEnemyStatusMeshesReady || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Material = CrowdColorMaterial();
	if (!Cube || !Sphere || !Material)
	{
		return;
	}
	bEnemyStatusMeshesReady = true;
	// Strong saturated colours for the floor ring; paler tints for the sparks.
	const FLinearColor RingColors[WS2StatusGlyphs::StatusCount] = {
		FLinearColor(0.16f, 0.90f, 0.08f), // poison
		FLinearColor(1.00f, 0.24f, 0.03f), // burn
		FLinearColor(0.10f, 0.50f, 1.00f), // slow
		FLinearColor(1.00f, 0.08f, 0.24f), // mark
		FLinearColor(1.00f, 0.74f, 0.06f), // stun
		FLinearColor(0.90f, 0.82f, 1.00f)}; // brittle
	const FLinearColor SparkColors[WS2StatusGlyphs::StatusCount] = {
		FLinearColor(0.80f, 1.00f, 0.34f),
		FLinearColor(1.00f, 0.76f, 0.24f),
		FLinearColor(0.58f, 0.88f, 1.00f),
		FLinearColor(1.00f, 0.62f, 0.72f),
		FLinearColor(1.00f, 0.97f, 0.66f),
		FLinearColor(0.92f, 0.90f, 1.00f)};
	// Brighter fixed glyphs: the silhouette carries the meaning, the colour helps.
	const FLinearColor GlyphColors[WS2StatusGlyphs::StatusCount] = {
		FLinearColor(0.66f, 1.00f, 0.52f),
		FLinearColor(1.00f, 0.62f, 0.32f),
		FLinearColor(0.62f, 0.86f, 1.00f),
		FLinearColor(1.00f, 0.56f, 0.68f),
		FLinearColor(1.00f, 0.92f, 0.58f),
		FLinearColor(0.94f, 0.94f, 1.00f)};
	const auto CreateLayer = [this, Material](UStaticMesh* Shape, const FLinearColor& Color)
	{
		UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(this);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetupAttachment(Root);
		AddInstanceComponent(Mesh);
		Mesh->SetStaticMesh(Shape);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCanEverAffectNavigation(false);
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Material, Mesh);
		if (Mid)
		{
			Mid->SetVectorParameterValue(TEXT("Color"), Color);
		}
		Mesh->SetMaterial(0, Mid ? static_cast<UMaterialInterface*>(Mid) : Material);
		Mesh->RegisterComponent();
		return Mesh;
	};
	for (int32 Type = 0; Type < WS2StatusGlyphs::StatusCount; ++Type)
	{
		EnemyStatusRingLayers.Add(CreateLayer(Cube, RingColors[Type]));
		EnemyStatusSparkLayers.Add(CreateLayer(Sphere, SparkColors[Type]));
		EnemyStatusGlyphLayers.Add(CreateLayer(Cube, GlyphColors[Type]));
	}
	// Role signs use one cube layer per special role; index 0 is the unused None slot.
	EnemyRoleMarkerLayers.Reset();
	EnemyRoleMarkerLayers.Add(nullptr);
	for (int32 RoleIndex = 1; RoleIndex < static_cast<int32>(EWS2EnemyRoleMarker::Count); ++RoleIndex)
	{
		EnemyRoleMarkerLayers.Add(CreateLayer(Cube, WS2EnemyRoleMarker::Color(static_cast<EWS2EnemyRoleMarker>(RoleIndex))));
	}
	// Bresche pressure ring: dark capacity track, warm amber fill, pale gain sparks.
	BrescheTrackLayer = CreateLayer(Cube, FLinearColor(0.20f, 0.24f, 0.30f));
	BrescheFillLayer = CreateLayer(Cube, FLinearColor(1.00f, 0.70f, 0.22f));
	BreschePulseLayer = CreateLayer(Sphere, FLinearColor(1.00f, 0.94f, 0.70f));
	// Bulwark shield wall: same cube/sphere instanced layers as the status rings.
	BossShieldLayers.Reset();
	BossShieldLayers.Add(CreateLayer(Cube, FLinearColor(0.05f, 0.14f, 0.30f)));
	BossShieldLayers.Add(CreateLayer(Cube, FLinearColor(0.16f, 0.72f, 1.00f)));
	BossShieldLayers.Add(CreateLayer(Cube, FLinearColor(0.66f, 0.94f, 1.00f)));
	BossShieldLayers.Add(CreateLayer(Sphere, FLinearColor(0.86f, 0.98f, 1.00f)));
	const WS2CombatReadability::FCombatMarkerStyle& EliteStyle =
		WS2CombatReadability::MarkerStyle(WS2CombatReadability::EMarker::EliteAura);
	EliteAuraOutlineLayer = CreateLayer(Cube, EliteStyle.Outline);
	EliteAuraLayer = CreateLayer(Cube, EliteStyle.Color);
}

void AWS2Crowd::DrawBreschePressure(const FVector2D& World, float Radius, uint8 StatusFlags, float Fraction, float Pulse)
{
	// The brittle status ring replaces the pressure ring in the same moment the
	// guard breaks (pressure resets, bit 32 becomes visible).
	if (Fraction <= 0.f || (StatusFlags & EnemyStatusBrittle) || !GetWorld()
		|| !BrescheTrackLayer || !BrescheFillLayer || !BreschePulseLayer)
	{
		return;
	}
	constexpr double StartAngle = UE_DOUBLE_PI; // Screen-up at 12 o'clock; fill grows clockwise.
	const double Step = 2.0 * UE_DOUBLE_PI / WS2StatusGlyphs::PressureRingSegments;
	constexpr double TrackBarScale = 0.78;
	constexpr double FillBarScale = 0.88;
	constexpr double FillWidthScale = 1.30;
	constexpr double TipOffset = 0.4;
	// Shared layout with the status ring: inner lane with a fixed gap, so the
	// two bands never overlap at any body radius.
	const WS2StatusGlyphs::FPressureRingLayout Layout = WS2StatusGlyphs::PressureRingLayout(Radius);
	const double R = Layout.PressureRadius;
	const double Thick = Layout.PressureThickness;
	const double Arc = 2.0 * UE_DOUBLE_PI * R / WS2StatusGlyphs::PressureRingSegments;
	const auto AddBar = [&](UInstancedStaticMeshComponent* Layer, double Angle, double LengthScale, double Width, double Z)
	{
		const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
		const FVector2D Pos = World + Dir * R;
		EnemyInstanceLayers.FindOrAdd(Layer).Add(FTransform(
			FRotator(0.0, FMath::RadiansToDegrees(Angle) + 90.0, 0.0),
			FVector(Pos.X, Pos.Y, Z), FVector(Arc * LengthScale / 100.0, Width / 100.0, 0.035)));
	};
	for (int32 Segment = 0; Segment < WS2StatusGlyphs::PressureRingSegments; ++Segment)
	{
		AddBar(BrescheTrackLayer, StartAngle + (Segment + 0.5) * Step, TrackBarScale, Thick, 3.6);
	}
	const float Fill = FMath::Clamp(Fraction, 0.f, 1.f);
	for (int32 Segment = 0; Segment < WS2StatusGlyphs::PressureRingSegments; ++Segment)
	{
		const float Coverage = WS2StatusGlyphs::PressureSegmentCoverage(Fill, Segment);
		if (Coverage <= 0.01f)
		{
			break;
		}
		// Clockwise fill: decreasing angle, growing from the segment's leading edge.
		AddBar(BrescheFillLayer, StartAngle - (Segment + 0.5 * Coverage) * Step,
			FillBarScale * Coverage, Thick * FillWidthScale, 4.2);
	}
	const double TipAngle = StartAngle - Fill * 2.0 * UE_DOUBLE_PI;
	const FVector2D TipDir(FMath::Cos(TipAngle), FMath::Sin(TipAngle));
	const FVector2D TipPos = World + TipDir * (R + TipOffset);
	const double TipSize = FMath::Max(4.2, Thick * 1.5);
	EnemyInstanceLayers.FindOrAdd(BrescheFillLayer).Add(FTransform(
		FRotator(0.0, FMath::RadiansToDegrees(TipAngle) + 45.0, 0.0),
		FVector(TipPos.X, TipPos.Y, 5.4), FVector(TipSize / 100.0, TipSize / 100.0, 0.05)));
	// Short, non-intrusive gain pulse: four pale sparks leave the fill front and fade.
	const double PulseAlpha = FMath::Clamp(static_cast<double>(Pulse), 0.0, 1.0);
	if (PulseAlpha > 0.0)
	{
		const double Age = 1.0 - PulseAlpha;
		for (int32 Spark = 0; Spark < 4; ++Spark)
		{
			const double Angle = TipAngle + (Spark - 1.5) * (0.14 + 0.10 * Age);
			const double Dist = R + 3.0 + 11.0 * Age + (Spark % 2) * 2.0;
			const FVector2D SparkPos = World + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Dist;
			const double Size = (5.4 - 2.8 * Age) * (0.4 + 0.6 * PulseAlpha);
			EnemyInstanceLayers.FindOrAdd(BreschePulseLayer).Add(FTransform(
				FRotator(0.0, FMath::RadiansToDegrees(Angle), 0.0),
				FVector(SparkPos.X, SparkPos.Y, 8.0 + 12.0 * Age), FVector(Size / 100.0)));
		}
	}
}

void AWS2Crowd::DrawEliteAura(const FVector2D& World, float Radius)
{
	if (!Arena || !GetWorld() || !EliteAuraOutlineLayer || !EliteAuraLayer)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const double Outer = FMath::Max(36.0, static_cast<double>(Radius) * 2.15 + 14.0);
	const double Width = FMath::Clamp(static_cast<double>(Radius) * 0.22, 2.6, 5.4);
	const double Spin = Now * 0.85;
	constexpr int32 Bars = 12;
	const double Arc = 2.0 * UE_DOUBLE_PI * Outer / Bars;
	const float Glow = WS2CombatReadability::IntensityScale(
		WS2CombatReadability::EMarker::EliteAura, WS2InterfaceStyle::ReduceFlashEnabled());
	const double Breathe = 1.0 + 0.045 * Glow * FMath::Sin(Now * 3.4);
	const auto AddBar = [&](UInstancedStaticMeshComponent* Layer, double Angle, double LengthScale, double BarWidth, double Z)
	{
		const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
		const FVector2D Pos = World + Dir * Outer * Breathe;
		EnemyInstanceLayers.FindOrAdd(Layer).Add(FTransform(
			FRotator(0.0, FMath::RadiansToDegrees(Angle) + 90.0, 0.0),
			FVector(Pos.X, Pos.Y, Z), FVector(Arc * LengthScale / 100.0, BarWidth / 100.0, 0.035)));
	};
	for (int32 Bar = 0; Bar < Bars; ++Bar)
	{
		// Two rotating gaps keep the ring visibly alive against the floor.
		if (Bar % 6 == 2) continue;
		const double Angle = (Bar + 0.5) * (2.0 * UE_DOUBLE_PI / Bars) + Spin;
		AddBar(EliteAuraOutlineLayer, Angle, 0.72, Width + 2.8, 2.0);
		AddBar(EliteAuraLayer, Angle, 0.58, Width, 2.9);
	}
	for (int32 Node = 0; Node < 4; ++Node)
	{
		const double Angle = Node * (UE_DOUBLE_PI * 0.5) - Spin * 0.6;
		const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
		const FVector2D Pos = World + Dir * (Outer * Breathe + 7.0);
		const double NodeSize = 7.5 * (0.82 + 0.18 * Glow);
		EnemyInstanceLayers.FindOrAdd(EliteAuraLayer).Add(FTransform(
			FRotator(0.0, FMath::RadiansToDegrees(Angle) + 45.0, 0.0),
			FVector(Pos.X, Pos.Y, 3.4), FVector(NodeSize / 100.0, NodeSize / 100.0, 0.055)));
	}
}

void AWS2Crowd::DrawEnemyRoleMarker(const FVector2D& World, float Radius, int32 DefIndex, bool bElite)
{
	const EWS2EnemyRoleMarker EnemyRole = WS2EnemyRoleMarker::ForDefIndex(DefIndex);
	const int32 RoleIndex = static_cast<int32>(EnemyRole);
	if (RoleIndex <= 0 || !GetWorld() || !EnemyRoleMarkerLayers.IsValidIndex(RoleIndex)
		|| !EnemyRoleMarkerLayers[RoleIndex])
	{
		return;
	}
	const double EliteClear = bElite
		? FMath::Max(36.0, static_cast<double>(Radius) * 2.15 + 14.0) + 5.0 : 0.0;
	TArray<WS2EnemyRoleMarker::FBar> Bars;
	WS2EnemyRoleMarker::BuildBars(EnemyRole, Radius, GetWorld()->GetTimeSeconds() * 0.35, Bars,
		static_cast<float>(EliteClear));
	TArray<FTransform>& Transforms = EnemyInstanceLayers.FindOrAdd(EnemyRoleMarkerLayers[RoleIndex]);
	for (const WS2EnemyRoleMarker::FBar& Bar : Bars)
	{
		// Above the status ring (3.5) and glyph plane (4.6), below every body.
		Transforms.Add(FTransform(FRotator(0.0, Bar.Yaw, 0.0),
			FVector(World.X + Bar.Offset.X, World.Y + Bar.Offset.Y, 5.0),
			FVector(Bar.Length / 100.0, Bar.Width / 100.0, 0.035)));
	}
}

void AWS2Crowd::DrawEnemyStatus(const FVector2D& World, float Radius, uint8 StatusFlags)
{
	if (StatusFlags == 0 || !GetWorld() || EnemyStatusRingLayers.Num() < WS2StatusGlyphs::StatusCount
		|| EnemyStatusSparkLayers.Num() < WS2StatusGlyphs::StatusCount
		|| EnemyStatusGlyphLayers.Num() < WS2StatusGlyphs::StatusCount)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const WS2StatusGlyphs::FPressureRingLayout Layout = WS2StatusGlyphs::PressureRingLayout(Radius);
	const double R = Layout.StatusRadius;
	const double ParticleTop = FMath::Clamp(static_cast<double>(Radius) * 2.4, 92.0, 210.0);
	const double Thick = Layout.StatusThickness;
	const WS2EffectDensity::ELevel Density = WS2EffectDensity::Current();
	const int32 RingBars = Density == WS2EffectDensity::ELevel::Minimal ? 4
		: (Density == WS2EffectDensity::ELevel::Reduced ? 6 : 8);
	const bool bSparks = Density == WS2EffectDensity::ELevel::Full;
	const auto AddRing = [&](int32 Type, double RingRadius, double Phase)
	{
		UInstancedStaticMeshComponent* Layer = EnemyStatusRingLayers[Type];
		if (!Layer)
		{
			return;
		}
		TArray<FTransform>& Transforms = EnemyInstanceLayers.FindOrAdd(Layer);
		const double Arc = 2.0 * UE_DOUBLE_PI * RingRadius / RingBars;
		const double Speed = Type == 5 ? 3.0 : (Type == 4 ? 2.4 : (Type == 1 || Type == 3 ? -0.7 : 0.7));
		const double Spin = Now * Speed;
		for (int32 Bar = 0; Bar < RingBars; ++Bar)
		{
			const double Angle = (Bar + 0.5) * (2.0 * UE_DOUBLE_PI / RingBars) + Spin + Phase;
			const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
			const FVector2D Pos = World + Dir * RingRadius;
			const FTransform T(FRotator(0.0, FMath::RadiansToDegrees(Angle) + 90.0, 0.0),
				FVector(Pos.X, Pos.Y, 3.5), FVector(Arc * 0.62 / 100.0, Thick / 100.0, 0.035));
			Transforms.Add(T);
		}
	};
	const auto AddSpark = [&](int32 Type, const FVector2D& At, double Z, double Size)
	{
		if (!bSparks)
		{
			return;
		}
		UInstancedStaticMeshComponent* Layer = EnemyStatusSparkLayers[Type];
		if (!Layer)
		{
			return;
		}
		EnemyInstanceLayers.FindOrAdd(Layer).Add(FTransform(FRotator::ZeroRotator,
			FVector(At.X, At.Y, Z), FVector(Size / 100.0)));
	};
	// Fixed silhouettes at a fixed angle per status. The top-down camera has
	// screen-up along world -X, so the glyph plane uses U = -X and V = +Y.
	// No time term here: the shape stays put while the ring bars and sparks move.
	const double GlyphSize = FMath::Clamp(static_cast<double>(Radius) * 0.55, 11.0, 22.0);
	const FVector2D GlyphUp(-1.0, 0.0);
	const FVector2D GlyphRight(0.0, 1.0);
	const auto AddGlyph = [&](int32 Type, double InRingRadius)
	{
		UInstancedStaticMeshComponent* Layer = EnemyStatusGlyphLayers[Type];
		if (!Layer)
		{
			return;
		}
		const double Angle = Type * (2.0 * UE_DOUBLE_PI / static_cast<double>(WS2StatusGlyphs::StatusCount));
		const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
		const FVector2D Anchor = World + Dir * (InRingRadius + GlyphSize * 1.25 + 2.0);
		// The glyph silhouettes are fixed; build them once instead of allocating
		// a fresh array for every status-bearing enemy on every frame.
		static const TArray<TArray<WS2StatusGlyphs::FBar>> CachedBars = []()
		{
			TArray<TArray<WS2StatusGlyphs::FBar>> Built;
			Built.SetNum(WS2StatusGlyphs::StatusCount);
			for (int32 GlyphType = 0; GlyphType < WS2StatusGlyphs::StatusCount; ++GlyphType)
			{
				Built[GlyphType] = WS2StatusGlyphs::Build(static_cast<WS2StatusGlyphs::EStatus>(GlyphType));
			}
			return Built;
		}();
		TArray<FTransform>& Transforms = EnemyInstanceLayers.FindOrAdd(Layer);
		const TArray<WS2StatusGlyphs::FBar>& Bars = CachedBars[Type];
		for (const WS2StatusGlyphs::FBar& Bar : Bars)
		{
			const FVector2D Delta = Bar.B - Bar.A;
			const FVector2D Mid = (Bar.A + Bar.B) * 0.5;
			const FVector2D Pos = Anchor + GlyphUp * (Mid.X * GlyphSize) + GlyphRight * (Mid.Y * GlyphSize);
			const double LengthNorm = Delta.Size();
			if (LengthNorm < 0.5)
			{
				const double Side = FMath::Max(2.6, GlyphSize * 0.26);
				Transforms.Add(FTransform(FRotator::ZeroRotator,
					FVector(Pos.X, Pos.Y, 4.6), FVector(Side / 100.0, Side / 100.0, 0.035)));
				continue;
			}
			const FVector2D WorldDir = GlyphUp * Delta.X + GlyphRight * Delta.Y;
			const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(WorldDir.Y, WorldDir.X));
			const double BarThick = FMath::Max(2.8, GlyphSize * 0.17);
			Transforms.Add(FTransform(FRotator(0.0, Yaw, 0.0),
				FVector(Pos.X, Pos.Y, 4.6), FVector(LengthNorm * GlyphSize / 100.0, BarThick / 100.0, 0.035)));
		}
	};
	const double StunZ = FMath::Max(96.0, ParticleTop * 0.78);
	int32 Active = 0;
	for (int32 Type = 0; Type < WS2StatusGlyphs::StatusCount; ++Type)
	{
		if (!(StatusFlags & static_cast<uint8>(1u << Type)))
		{
			continue;
		}
		const double RingRadius = R + Active * 4.5;
		AddRing(Type, RingRadius, 0.0);
		AddGlyph(Type, RingRadius);
		++Active;
		switch (Type)
		{
		case 0: // Poison: rising, swirling toxic bubbles.
			for (int32 Bubble = 0; Bubble < 5; ++Bubble)
			{
				const double Phase = FMath::Fmod(Now * 0.9 + Bubble * 0.2, 1.0);
				const double Angle = Bubble * (2.0 * UE_DOUBLE_PI / 5.0) + Now * 1.4;
				const double Dist = RingRadius * (0.5 + 0.22 * FMath::Sin(Now * 3.0 + Bubble));
				const double Size = (12.5 - 4.2 * Phase) * (0.9 + 0.1 * FMath::Min(1.0, static_cast<double>(Radius) / 22.0));
				AddSpark(0, World + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Dist,
					16.0 + Phase * (ParticleTop - 16.0), Size);
			}
			break;
		case 1: // Burn: erratic rising embers.
			for (int32 Ember = 0; Ember < 4; ++Ember)
			{
				const double Phase = FMath::Fmod(Now * 1.7 + Ember * 0.25, 1.0);
				const double Angle = Ember * 1.6 + Now * 0.8;
				const double Dist = RingRadius * (0.45 + 0.25 * FMath::Sin(Now * 2.3 + Ember));
				const double Size = 10.0 * (1.0 - 0.5 * Phase);
				AddSpark(1, World + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Dist,
					15.0 + Phase * (ParticleTop - 15.0), Size);
			}
			break;
		case 2: // Slow: pale blue frost motes orbiting low around the body.
			for (int32 Mote = 0; Mote < 4; ++Mote)
			{
				const double Angle = Mote * (UE_DOUBLE_PI * 0.5) + Now * 0.8;
				const double Dist = RingRadius * 0.9;
				AddSpark(2, World + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Dist,
					34.0 + 8.0 * FMath::Sin(Now * 2.0 + Mote), 8.5);
			}
			break;
		case 3: // Mark: four pulsing crosshair ticks outside the ring.
		{
			UInstancedStaticMeshComponent* Layer = EnemyStatusRingLayers[3];
			const double Pulse = 1.0 + 0.14 * FMath::Sin(Now * 6.0);
			if (Layer)
			{
				for (int32 Tick = 0; Tick < 4; ++Tick)
				{
					const double Angle = Tick * (UE_DOUBLE_PI * 0.5) + UE_DOUBLE_PI * 0.25;
					const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
					const FVector2D Pos = World + Dir * (RingRadius + 13.0 * Pulse);
					const FTransform T(FRotator(0.0, FMath::RadiansToDegrees(Angle) + 90.0, 0.0),
						FVector(Pos.X, Pos.Y, 4.5), FVector(0.022, Thick * 1.25 * Pulse / 100.0, 0.04));
					EnemyInstanceLayers.FindOrAdd(Layer).Add(T);
				}
			}
			break;
		}
		case 4: // Stun: yellow stars circling above the head.
			for (int32 Star = 0; Star < 3; ++Star)
			{
				const double Angle = Star * (2.0 * UE_DOUBLE_PI / 3.0) + Now * 4.8;
				const double Dist = RingRadius * 0.55;
				AddSpark(4, World + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Dist,
					StunZ + 9.0 * FMath::Sin(Now * 5.5 + Star), 9.5);
			}
			break;
		case 5: // Brittle: sharp ivory shards flickering around the cracked guard.
			for (int32 Shard = 0; Shard < 5; ++Shard)
			{
				const double Phase = FMath::Fmod(Now * 2.2 + Shard * 0.21, 1.0);
				const double Angle = Shard * (2.0 * UE_DOUBLE_PI / 5.0) - Now * 1.9;
				const double Dist = RingRadius * (0.62 + 0.30 * Phase);
				const double Size = 11.0 * (1.0 - 0.55 * Phase);
				AddSpark(5, World + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Dist,
					20.0 + Phase * (ParticleTop - 20.0), Size);
			}
			break;
		default:
			break;
		}
	}
}

void AWS2Crowd::DrawBossShield(const FVector2D& World, float Radius, float ShieldPct, uint16 PulseSerial, uint16 BreakSerial, uint64 Life)
{
	if (!GetWorld() || BossShieldLayers.Num() < 4)
	{
		return;
	}
	UInstancedStaticMeshComponent* TrackLayer = BossShieldLayers[0];
	UInstancedStaticMeshComponent* FillLayer = BossShieldLayers[1];
	UInstancedStaticMeshComponent* PulseLayer = BossShieldLayers[2];
	UInstancedStaticMeshComponent* SparkLayer = BossShieldLayers[3];
	if (!TrackLayer || !FillLayer || !PulseLayer || !SparkLayer)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const WS2BossShieldVisual::FFrame Frame = WS2BossShieldVisual::Advance(
		BossShieldVisualStates.FindOrAdd(Life), ShieldPct, PulseSerial, BreakSerial, Now);
	static const bool bTraceShield = FParse::Param(FCommandLine::Get(), TEXT("ws2shieldvisualtrace"));
	if (Frame.bPulseEdge || Frame.bBreakEdge || bTraceShield)
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("BOSS SHIELD VISUAL life=%llu state=%s active=%d pct=%.2f pulse=%.2f break=%.2f time=%.3f"),
			Life, Frame.bBreakEdge ? TEXT("break") : (Frame.bPulseEdge ? TEXT("pulse") : (Frame.bActive ? TEXT("active") : TEXT("idle"))),
			Frame.bActive ? 1 : 0, Frame.Pct, Frame.Pulse, Frame.Break, Now));
	}
	if (!Frame.bActive && Frame.Pulse <= 0.f && Frame.Break <= 0.f)
	{
		return;
	}
	const double R = FMath::Max(58.0, static_cast<double>(Radius) * 2.05 + 14.0);
	const double Thick = FMath::Clamp(static_cast<double>(Radius) * 0.11, 5.5, 11.0);
	const double Arc = 2.0 * UE_DOUBLE_PI * R / WS2BossShieldVisual::RingSegments;
	const double Spin = Now * 0.35;
	const double Breathe = 1.0 + 0.06 * FMath::Sin(Now * 4.0);
	const auto AddBar = [&](UInstancedStaticMeshComponent* Layer, double Angle, double RingRadius, double Length, double Width, double Z)
	{
		const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
		const FVector2D Pos = World + Dir * RingRadius;
		EnemyInstanceLayers.FindOrAdd(Layer).Add(FTransform(
			FRotator(0.0, FMath::RadiansToDegrees(Angle) + 90.0, 0.0),
			FVector(Pos.X, Pos.Y, Z), FVector(Length / 100.0, Width / 100.0, 0.035)));
	};
	const auto AddSpark = [&](const FVector2D& At, double Z, double Size)
	{
		EnemyInstanceLayers.FindOrAdd(SparkLayer).Add(FTransform(FRotator::ZeroRotator,
			FVector(At.X, At.Y, Z), FVector(Size / 100.0)));
	};
	constexpr double SegmentStep = 2.0 * UE_DOUBLE_PI / WS2BossShieldVisual::RingSegments;
	if (Frame.bActive)
	{
		for (int32 Bar = 0; Bar < WS2BossShieldVisual::RingSegments; ++Bar)
		{
			AddBar(TrackLayer, (Bar + 0.5) * SegmentStep + Spin, R, Arc * 0.80, Thick * 1.10, 2.8);
		}
		const double FillThick = Thick * Breathe * (1.0 + 0.18 * Frame.Pulse);
		for (int32 Bar = 0; Bar < WS2BossShieldVisual::RingSegments; ++Bar)
		{
			const double Fraction = FMath::Clamp(static_cast<double>(Frame.Pct) * WS2BossShieldVisual::RingSegments - Bar, 0.0, 1.0);
			if (Fraction <= 0.001)
			{
				continue;
			}
			AddBar(FillLayer, (Bar + 0.5 * Fraction) * SegmentStep + Spin, R, Arc * 0.88 * Fraction, FillThick, 4.6);
		}
		const double NodeSize = FMath::Max(8.0, Thick * (1.20 + 0.30 * Frame.Pulse));
		for (int32 Node = 0; Node < 4; ++Node)
		{
			const double Angle = Node * (UE_DOUBLE_PI * 0.5) + Spin;
			const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
			const FVector2D Pos = World + Dir * (R * 1.02);
			EnemyInstanceLayers.FindOrAdd(FillLayer).Add(FTransform(FRotator(0.0, FMath::RadiansToDegrees(Angle) + 45.0, 0.0),
				FVector(Pos.X, Pos.Y, 5.2), FVector(NodeSize / 100.0, NodeSize / 100.0, 0.055)));
		}
		for (int32 Spark = 0; Spark < 6; ++Spark)
		{
			const double Angle = Spark * (2.0 * UE_DOUBLE_PI / 6.0) + Now * 1.25;
			const double Dist = R * (1.0 + 0.015 * FMath::Sin(Now * 2.4 + Spark));
			AddSpark(World + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Dist,
				30.0 + 14.0 * FMath::Sin(Now * 2.1 + Spark * 1.7), 8.5 + 1.8 * FMath::Sin(Now * 3.0 + Spark));
		}
	}
	if (Frame.Pulse > 0.f)
	{
		const double Progress = 1.0 - static_cast<double>(Frame.Pulse);
		const double PulseRadius = R * (1.05 + 0.42 * Progress);
		const double PulseWidth = Thick * (1.25 + 1.10 * Frame.Pulse);
		const double PulseArc = 2.0 * UE_DOUBLE_PI * PulseRadius / WS2BossShieldVisual::RingSegments;
		for (int32 Bar = 0; Bar < WS2BossShieldVisual::RingSegments; ++Bar)
		{
			AddBar(PulseLayer, (Bar + 0.5) * SegmentStep - Spin * 0.8, PulseRadius,
				PulseArc * 0.82, PulseWidth * (0.35 + 0.65 * Frame.Pulse), 5.7);
		}
		for (int32 Spark = 0; Spark < 10; ++Spark)
		{
			const double Angle = Spark * (2.0 * UE_DOUBLE_PI / 10.0) + Spin * 0.5;
			const double Dist = R * (1.02 + 0.55 * Progress);
			AddSpark(World + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Dist,
				26.0 + 62.0 * Progress, 4.0 + 9.0 * Frame.Pulse);
		}
	}
	if (Frame.Break > 0.f)
	{
		const double Progress = 1.0 - static_cast<double>(Frame.Break);
		const double BurstRadius = R * (1.0 + 0.78 * Progress);
		const double BurstArc = 2.0 * UE_DOUBLE_PI * BurstRadius / 12.0;
		for (int32 Bar = 0; Bar < 12; ++Bar)
		{
			const double Angle = (Bar + 0.5) * (2.0 * UE_DOUBLE_PI / 12.0) + Spin * 1.6;
			AddBar(PulseLayer, Angle, BurstRadius, BurstArc * 0.60 * (0.35 + 0.65 * Frame.Break),
				Thick * 1.45 * Frame.Break, 6.4 + 8.0 * Progress);
		}
		for (int32 Spark = 0; Spark < 14; ++Spark)
		{
			const double Angle = Spark * (2.0 * UE_DOUBLE_PI / 14.0) - Spin * 1.2;
			const double Dist = R * (1.04 + 0.86 * Progress);
			AddSpark(World + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Dist,
				24.0 + 76.0 * Progress, 3.5 + 10.5 * Frame.Break);
		}
	}
}

void AWS2Crowd::RenderEnemy(const FVector2D& World, float Radius, int32 DefIndex, int32 BossIndex,
	bool bBoss, float Flash, uint8 HitFeedbackHeading, float VisualYaw, uint8 HealPose, uint8 RangedPose, int32 Row, const FVector& Camera,
	const FWS2NetEnemy* ClientRow, uint8 StatusFlags, float ShieldPct, uint16 ShieldPulseSerial, uint16 ShieldBreakSerial,
	float BreschePressure, float BreschePulse, uint8 HitFeedbackStyle, bool bElite, uint8 HitFeedbackVariant)
{
	const TArray<UInstancedStaticMeshComponent*>& Meshes = bBoss ? BossMeshes : EnemyMeshes;
	const int32 Key = bBoss ? BossIndex : DefIndex;
	const int32* MeshIndex = (bBoss ? BossToMesh : DefToMesh).Find(Key);
	if (!MeshIndex || !Meshes.IsValidIndex(*MeshIndex) || !Meshes[*MeshIndex])
	{
		return;
	}

	UInstancedStaticMeshComponent* Mesh = Meshes[*MeshIndex];
	const float* BaseScale = (bBoss ? BossScale : DefScale).Find(Key);
	const FDecodedHitFeedback Feedback = DecodeHitFeedback(Flash);
	float Pulse = 1.f;
	if (Feedback.Kind == EWS2ImpactFeedback::Critical)
	{
		Pulse += Feedback.Strength * 0.28f;
	}
	else if (Feedback.Kind == EWS2ImpactFeedback::Normal)
	{
		const EWS2WeaponStyle FeedbackStyle = static_cast<EWS2WeaponStyle>(
			FMath::Clamp<int32>(HitFeedbackStyle, 0, static_cast<int32>(EWS2WeaponStyle::Count) - 1));
		Pulse += Feedback.Strength * HitFeedbackPulseScale(FeedbackStyle, false, HitFeedbackVariant);
	}
	const float Scale = Pulse * (BaseScale ? *BaseScale : 1.f);
	const bool bPaintedBoss = bBoss && PaintedBossMeshes.Contains(BossIndex);
	// Every boss leans back while a telegraphed attack charges up, not only the
	// two authored city bosses.
	const float Windup = bBoss ? GetBossWindup(ClientRow ? FVector2D(ClientRow->WorldPos) : World, Radius) : 0.f;
	const bool bHealer = !bBoss && DefIndex == HealerMeshDefIndex;
	const bool bAuthored = !bBoss && FacingEnemyMeshes.Contains(DefIndex);
	const bool bTurningTank = bAuthored && DefIndex == TankMeshDefIndex;
	const bool bSaucer = !bBoss && DefIndex == SaucerMeshDefIndex;
	const bool bSentinel = !bBoss && SentinelHullDefs.Contains(DefIndex);
	const float Cast = bHealer && bAuthored ? HealPose / 255.f : 0.f;
	const bool bRangedPose = bAuthored && RangedPose != 0;
	const bool bRecoil = bRangedPose && RangedPose >= 128;
	const float Brace = bRangedPose && !bRecoil ? RangedPose / 127.f : 0.f;
	const float Recoil = bRecoil ? (RangedPose - 128) / 127.f : 0.f;
	const bool bMortar = bRangedPose && DefIndex == MortarMeshDefIndex;
	float Pitch = 10.f * Cast + (bMortar ? 3.f * Brace + 12.f * Recoil : -9.f * Brace + 13.f * Recoil);
	const float HeightScale = 1.f - 0.08f * Windup - 0.075f * Cast - 0.14f * Brace - 0.055f * Recoil;
	const double Hover = bSaucer ? 34.0 + 5.3 * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.2 + World.X * 0.012)
		- 7.0 * Brace + 2.0 * Recoil : 0.0;
	const FVector BodyCenter(World.X, World.Y, bBoss ? 20.f + 4.f * Windup : Hover);
	// Tank armor was baked with local +Y at the front. Other facing meshes use +X.
	// The Waechter's plates scan slowly so the authored hull never reads as a
	// decal that was dropped on the floor. Visual only: nothing aims with it.
	float Yaw = bSentinel ? FMath::Fmod(GetWorld()->GetTimeSeconds() * 22.f, 360.f)
		: bTurningTank ? VisualYaw - 90.f : (bBoss || bAuthored ? VisualYaw : 0.f);
	const float WidthScale = 1.f + 0.025f * Windup + 0.08f * Brace;

	// Movement-reactive presentation. The offsets are visual only: X/Y, facing
	// yaw, collision and damage stay exactly as the simulation reports them.
	float ExtraPitch = 0.f;
	float ExtraRoll = 0.f;
	float ExtraYaw = 0.f;
	float ExtraHeight = 0.f;
	float ExtraScale = 1.f;
	const uint64 GaitLife = ClientRow ? ClientRow->Life : PendingGaitLife;
	float PlanarSpeed = ClientRow ? 0.f : PendingGaitSpeed;
	if (GaitLife != 0 && GetWorld())
	{
		const double GaitNow = GetWorld()->GetTimeSeconds();
		// KillEnemy and BeginClientEnemySnapshot retire the corresponding life.
		FEnemyGaitState& Gait = EnemyGaits.FindOrAdd(GaitLife);
		const double GaitElapsed = Gait.LastAt > 0.0
			? FMath::Clamp(GaitNow - Gait.LastAt, 0.0, 0.25) : 0.0;
		if (Gait.FirstSeenAt <= 0.0)
		{
			Gait.FirstSeenAt = GaitNow;
		}
		// The client has no velocity field in the snapshot. The same measured
		// fallback also covers authority paths that move the position without
		// filling Vel, so the gait never freezes at speed zero on the host.
		// A long render gap would turn one step into a speed spike, so a gap
		// longer than 120 ms reports a standing body.
		const float MeasuredSpeed = GaitElapsed > 1e-4 && GaitElapsed <= 0.12
			? static_cast<float>(FVector2D::Distance(World, Gait.LastWorld) / GaitElapsed) : 0.f;
		if (ClientRow || PlanarSpeed <= 0.01f)
		{
			PlanarSpeed = MeasuredSpeed;
		}
		Gait.LastWorld = World;
		Gait.LastAt = GaitNow;
		// Spawn age uses real time, not accumulated render frames, so a client
		// whose blend pauses mid-rise still finishes the rise on the next update.
		Gait.Age = static_cast<float>(GaitNow - Gait.FirstSeenAt);
		const float GaitStep = static_cast<float>(FMath::Max(GaitElapsed, 1e-4));
		Gait.SmoothedSpeed = FMath::FInterpTo(Gait.SmoothedSpeed,
			FMath::Clamp(PlanarSpeed, 0.f, 1200.f), GaitStep, 10.f);
		Gait.Phase = WS2CharacterMotion::AdvancePhase(Gait.Phase,
			WS2CharacterMotion::EnemyGaitPlayRate(Gait.SmoothedSpeed), GaitStep);
		const float Ease = WS2CharacterMotion::SpawnEase(Gait.Age);
		ExtraScale = FMath::Lerp(0.88f, 1.f, Ease);
		const float SpawnRise = -(1.f - Ease) * 9.f;
		ExtraHeight = SpawnRise;
		float GaitBob = 0.f;
		float GaitLean = 0.f;
		float GaitRoll = 0.f;
		if (bBoss)
		{
			// Each boss signature drives its own breathing, step beat, body lean,
			// yaw sway, scan speed and arrival/phase pulse. Purely visual.
			const WS2BossSignatures::FSignature* Signature = WS2BossSignatures::ForBossIndex(BossIndex);
			const float Phase = static_cast<float>(GaitLife % 256) * (2.f * PI / 256.f);
			const float WindupPhase = FMath::Clamp(Windup, 0.f, 1.f);
			const float BreatheHz = Signature ? Signature->BreatheHz : 0.30f;
			const float StepHz = Signature ? Signature->StepHz : 0.60f;
			const float Breathe = FMath::Sin(GaitNow * 2.f * PI * BreatheHz + Phase);
			const float StepBeat = FMath::Sin(GaitNow * 2.f * PI * StepHz + Phase * 1.7f);
			const float Moving = FMath::Clamp(Gait.SmoothedSpeed / 240.f, 0.f, 1.f);
			const float BobAmp = Signature ? Signature->BobAmp : 5.5f;
			const float StepDrop = Signature ? Signature->StepDrop : 3.0f;
			const float SquashAmp = Signature ? Signature->SquashAmp : 0.030f;
			const float RollAmp = Signature ? Signature->RollAmp : 2.2f;
			const float PitchAmp = Signature ? Signature->PitchAmp : 2.6f;
			const float WindupPitch = Signature ? Signature->WindupPitch : 9.f;
			const float StepLift = Signature ? Signature->StepLift : 4.f;
			const float StepLean = Signature ? Signature->StepLean : 3.f;
			ExtraHeight += BobAmp * Breathe - StepDrop * StepBeat * WindupPhase
				+ StepLift * FMath::Abs(FMath::Sin(Gait.Phase)) * Moving;
			ExtraScale *= 1.f + SquashAmp * Breathe + 0.035f * WindupPhase;
			ExtraPitch += -WindupPitch * WindupPhase + PitchAmp * Breathe + StepLean * Moving;
			ExtraRoll += RollAmp * StepBeat * (0.35f + 0.65f * WindupPhase);
			if (Signature)
			{
				ExtraYaw += Signature->SwayYawAmp * FMath::Sin(GaitNow * 2.f * PI * Signature->SwayYawHz + Phase);
				float SignaturePulse = 0.f;
				const double CueNow = BossSignatureNow();
				for (const FWS2BossSignatureCue& Cue : BossSignatureCues)
				{
					if (Cue.BossIndex != BossIndex || Cue.EndsAt <= Cue.StartedAt) continue;
					if (CueNow < Cue.StartedAt || CueNow >= Cue.EndsAt) continue;
					SignaturePulse = FMath::Max(SignaturePulse, 1.f - static_cast<float>((CueNow - Cue.StartedAt) / (Cue.EndsAt - Cue.StartedAt)));
				}
				const float PulseDamping = WS2InterfaceStyle::ReduceFlashEnabled() ? WS2Danger::ReduceFlashPulseScale : 1.f;
				ExtraScale *= 1.f + Signature->PulseScale * SignaturePulse * PulseDamping;
				ExtraHeight += Signature->PulseLift * SignaturePulse * PulseDamping;
				if (!bPaintedBoss)
				{
					if (Signature->SpinStepDeg > 0.f)
					{
						Yaw = FMath::Fmod(FMath::FloorToFloat(GaitNow * (Signature->SpinDegPerSec / Signature->SpinStepDeg))
							* Signature->SpinStepDeg, 360.f);
					}
					else
					{
						Yaw = FMath::Fmod(GaitNow * Signature->SpinDegPerSec + Phase * 57.29578f, 360.f);
					}
				}
			}
		}
		else
		{
			const float SpeedScale = WS2CharacterMotion::EnemySpeedScale(Gait.SmoothedSpeed);
			const float BobScale = bSaucer ? 0.5f : 1.f;
			// The bob is lifted from 0 instead of moving around 0, so feet never
			// clip into the arena floor on the down beat.
			GaitBob = (WS2CharacterMotion::EnemyBob(Gait.Phase, SpeedScale) + 2.4f) * 0.5f * BobScale;
			ExtraHeight += GaitBob;
			if (!bSaucer)
			{
				GaitLean = WS2CharacterMotion::EnemyLeanPitch(SpeedScale);
				GaitRoll = WS2CharacterMotion::EnemyRoll(Gait.Phase, SpeedScale);
				ExtraPitch += GaitLean;
				ExtraRoll += GaitRoll;
			}
		}
		static const bool bTraceGait = FParse::Param(FCommandLine::Get(), TEXT("ws2enemygaittrace"));
		static TMap<uint64, double> NextGaitTraceAt;
		if (bTraceGait)
		{
			double& NextTrace = NextGaitTraceAt.FindOrAdd(GaitLife);
			if (GaitNow >= NextTrace)
			{
				NextTrace = GaitNow + 0.35;
				const ENetMode Mode = GetNetMode();
				const TCHAR* TraceRoleName = Mode == NM_Client ? TEXT("client")
					: Mode == NM_ListenServer ? TEXT("host") : TEXT("solo");
				const int32 Def = ClientRow ? ClientRow->DefIndex : Row;
				WS2PackageTrace::Write(FString::Printf(
					TEXT("ENEMY GAIT role=%s life=%llu def=%d phase=%.3f age=%.3f speed=%.1f bob=%.2f lean=%.2f roll=%.2f spawnScale=%.3f spawnRise=%.2f yaw=%.1f world=(%.2f,%.2f)"),
					TraceRoleName, GaitLife, Def, Gait.Phase, Gait.Age, Gait.SmoothedSpeed, GaitBob, GaitLean, GaitRoll,
					ExtraScale, SpawnRise, VisualYaw, World.X, World.Y));
			}
		}
	}
	const FVector BodyScale = FVector(Scale * ExtraScale) * FVector(WidthScale, WidthScale, HeightScale);
	const FTransform Transform(FRotator(Pitch + ExtraPitch, Yaw + ExtraYaw, ExtraRoll),
		BodyCenter + FVector(0.f, 0.f, ExtraHeight), BodyScale);
	int32 Instance;
	if (ClientRow)
	{
		Instance = SubmitClientEnemyBody(*Mesh, *ClientRow, Transform, VisualYaw);
	}
	else if (bBoss)
	{
		// Boss materials and silhouette queries read the live ISM instance index.
		Instance = SubmitDirectInstance(*Mesh, Transform);
	}
	else if (bTurningTank && TraceTankHeadingEnabled())
	{
		// Tank heading diagnostic uses the same in-place direct-write path.
		Instance = SubmitDirectInstance(*Mesh, Transform);
	}
	else
	{
		Instance = EnemyInstanceLayers.FindOrAdd(Mesh).Add(Transform);
	}
	if (bBoss && Instance != INDEX_NONE)
	{
		// Authority and client boss bodies both live in BossMeshes, so the live
		// instance index is valid for silhouette queries on either side.
		BossInstanceIndex.Add(BossIndex, Instance);
	}
	if (bPaintedBoss && Instance != INDEX_NONE)
	{
		Mesh->SetCustomDataValue(Instance, 0, Windup);
	}
	if (bBoss && !bPaintedBoss)
	{
		if (UMaterialInstanceDynamic* const* BossMid = BossSurfaceMIDs.Find(BossIndex))
		{
			(*BossMid)->SetScalarParameterValue(TEXT("Charge"), FMath::Clamp(Windup, 0.f, 1.f));
		}
	}
	static const bool bBossRenderProof = WS2_PROOF_FLAG("ws2bossrenderproof");
	if (bBoss && bBossRenderProof && Instance != INDEX_NONE && GetWorld() && BossMeshes.IsValidIndex(*MeshIndex))
	{
		static double NextBossRenderProofAt = 0.0;
		const double ProofNow = GetWorld()->GetTimeSeconds();
		if (ProofNow >= NextBossRenderProofAt)
		{
			NextBossRenderProofAt = ProofNow + 0.08;
			const TArray<WS2::FBossDef>& ProofBosses = WS2::FDatabase::Get().Bosses;
			const FString ProofBossId = ProofBosses.IsValidIndex(BossIndex) ? ProofBosses[BossIndex].Id : FString::FromInt(BossIndex);
			const TCHAR* ProofStyle = bPaintedBoss ? TEXT("authored")
				: (BossSurfaceMIDs.Contains(BossIndex) ? TEXT("textured") : TEXT("legacy"));
			WS2PackageTrace::Write(FString::Printf(
				WS2_PROOF_TEXT(TEXT("BOSS RENDER PROOF boss=%s style=%s windup=%.3f charge=%.3f paintedCustom=%d pitch=%.2f roll=%.2f scaleZ=%.3f bodyZ=%.2f at=%.3f"), TEXT("%s%s%.3f%.3f%d%.2f%.2f%.3f%.2f%.3f")),
				*ProofBossId, ProofStyle, Windup, FMath::Clamp(Windup, 0.f, 1.f), bPaintedBoss ? 1 : 0,
				Transform.Rotator().Pitch, Transform.Rotator().Roll, Transform.GetScale3D().Z, Transform.GetLocation().Z, ProofNow));
		}
	}
	if (bHealer && Instance != INDEX_NONE)
	{
		TraceHealerBody(*Mesh, Transform, Row, VisualYaw, Yaw, Cast, bAuthored);
	}
	if (bTurningTank && Instance != INDEX_NONE && TraceTankHeadingEnabled())
	{
		const uint16 HeadingBit = static_cast<uint16>(1u << (FRotator::CompressAxisToByte(VisualYaw) / 16));
		if (!(TracedTankHeadingBins & HeadingBit))
		{
			FTransform Submitted = Transform;
			if (ClientRow || Mesh->GetInstanceTransform(Instance, Submitted, false))
			{
				TracedTankHeadingBins |= HeadingBit;
				const FVector Front = Submitted.GetUnitAxis(EAxis::Y);
				const double FrontYaw = FMath::RadiansToDegrees(FMath::Atan2(Front.Y, Front.X));
				const double Error = FMath::Abs(FMath::FindDeltaAngleDegrees(static_cast<double>(VisualYaw), FrontYaw));
				const ENetMode Mode = GetNetMode();
				const TCHAR* TraceRole = Mode == NM_Client ? TEXT("CLIENT") : Mode == NM_ListenServer ? TEXT("HOST") : TEXT("SOLO");
				WS2PackageTrace::Write(FString::Printf(
					TEXT("TANK HEADING role=%s heading=%.3f front=%.3f error=%.5f bin=%04x world=(%.2f,%.2f)"),
					TraceRole, VisualYaw, FrontYaw, Error, HeadingBit, World.X, World.Y));
			}
		}
	}
	static const bool bTraceRangedArt = FParse::Param(FCommandLine::Get(), TEXT("ws2rangedarttrace"));
	if (bTraceRangedArt && bRangedPose && Instance != INDEX_NONE && FMath::Max(Brace, Recoil) >= 0.65f)
	{
		const uint8 PhaseBit = static_cast<uint8>(1u << ((bMortar ? 2 : 0) + (bRecoil ? 1 : 0)));
		if (!(TracedRangedBodyPhases & PhaseBit))
		{
			TracedRangedBodyPhases |= PhaseBit;
			const ENetMode Mode = GetNetMode();
			const TCHAR* TraceRole = Mode == NM_Client ? TEXT("CLIENT") : Mode == NM_ListenServer ? TEXT("HOST") : TEXT("SOLO");
			WS2PackageTrace::Write(FString::Printf(
				TEXT("RANGED ART POSE role=%s id=%s phase=%s pitch=%.2f height=%.3f yaw=%.1f strength=%.3f"),
				TraceRole, bMortar ? TEXT("mortar") : TEXT("spitter"), bRecoil ? TEXT("recoil") : TEXT("brace"),
				Pitch, HeightScale, Yaw, FMath::Max(Brace, Recoil)));
		}
	}

	if (Feedback.Kind != EWS2ImpactFeedback::None)
	{
		const FBoxSphereBounds Bounds = Mesh->GetStaticMesh()->GetBounds();
		const double BodyCueHeight = BodyCenter.Z + ExtraHeight
			+ (Bounds.Origin.Z + Bounds.BoxExtent.Z) * BodyScale.Z + 14.0;
		// Guard bars must clear nearby bodies as well as the target in a dense wave.
		const double CueHeight = Feedback.Kind == EWS2ImpactFeedback::Blocked
			? FMath::Max(BodyCueHeight, 170.0) : BodyCueHeight;
		DrawHitFeedback(Feedback.Kind, Feedback.Strength, FVector(World.X, World.Y, CueHeight), Radius, Camera,
			HitFeedbackHeading, HitFeedbackStyle, HitFeedbackVariant);
	}
	if (!bBoss)
	{
		DrawEnemyRoleMarker(World, Radius, DefIndex, false);
	}
	DrawEnemyStatus(World, Radius, StatusFlags);
	DrawBreschePressure(World, Radius, StatusFlags, BreschePressure, BreschePulse);
	if (bBoss)
	{
		DrawBossShield(World, Radius, ShieldPct, ShieldPulseSerial, ShieldBreakSerial, ClientRow ? ClientRow->Life : PendingGaitLife);
	}
}

void AWS2Crowd::TraceHealerBody(const UInstancedStaticMeshComponent& Mesh, const FTransform& Transform, int32 Row,
	float VisualYaw, float RenderYaw, float Cast, bool bAuthored)
{
	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2healerarttrace"));
	if (!bTrace)
	{
		return;
	}
	UWorld* World = GetWorld();
	double& NextTraceAt = Cast > 0.f ? NextHealerCastTraceAt : NextHealerIdleTraceAt;
	const double Now = World->GetTimeSeconds();
	if (Now < NextTraceAt)
	{
		return;
	}
	const APlayerController* Controller = World->GetFirstPlayerController();
	if (!Controller || !Controller->IsLocalController())
	{
		return;
	}
	const FVector Feet = Transform.GetLocation();
	const FBoxSphereBounds Bounds = Mesh.GetStaticMesh()->GetBounds();
	const FVector BodyTop = Transform.TransformPosition(Bounds.Origin + FVector(0.0, 0.0, Bounds.BoxExtent.Z));
	FVector2D Screen;
	FVector2D TopScreen;
	int32 Width = 0;
	int32 Height = 0;
	Controller->GetViewportSize(Width, Height);
	if (!Controller->ProjectWorldLocationToScreen(Feet, Screen)
		|| !Controller->ProjectWorldLocationToScreen(BodyTop, TopScreen)
		|| Screen.X < 0 || Screen.Y < 0 || Screen.X >= Width || Screen.Y >= Height)
	{
		return;
	}
	NextTraceAt = Now + (Cast > 0.f ? 0.06 : 0.25);
	const ENetMode Mode = World->GetNetMode();
	const TCHAR* RoleName = Mode == NM_Client ? TEXT("client") : Mode == NM_ListenServer ? TEXT("host") : TEXT("solo");
	WS2PackageTrace::Write(FString::Printf(
		TEXT("HEALER BODY role=%s variant=%s slot=%d time=%.3f screen=(%.1f,%.1f) bodyTopPx=(%.1f,%.1f) world=(%.1f,%.1f) yaw=%.1f renderYaw=%.1f cast=%.3f alive=%d"),
		RoleName, bAuthored ? TEXT("authored") : TEXT("legacy"), Row, Now, Screen.X, Screen.Y, TopScreen.X, TopScreen.Y,
		Feet.X, Feet.Y, VisualYaw, RenderYaw, Cast, GetAliveCount()));
}

namespace
{
	FBox2D ProjectHitFootprint(const APlayerController& Controller, const FBox2D& World, double Z)
	{
		FBox2D Screen(ForceInit);
		for (const double X : {World.Min.X, World.Max.X})
		{
			for (const double Y : {World.Min.Y, World.Max.Y})
			{
				FVector2D Point;
				if (!Controller.ProjectWorldLocationToScreen(FVector(X, Y, Z), Point) || Point.ContainsNaN())
				{
					return FBox2D(ForceInit);
				}
				Screen += Point;
			}
		}
		return Screen;
	}

	bool HitFootprintFits(const FBox2D& Candidate, const FBox2D& Viewport, TConstArrayView<FBox2D> Occupied)
	{
		if (!Viewport.IsInside(Candidate))
		{
			return false;
		}
		for (const FBox2D& Other : Occupied)
		{
			if (Candidate.Intersect(Other))
			{
				return false;
			}
		}
		return true;
	}

	TOptional<FVector2D> FindFreeHitOffset(const FBox2D& Footprint, const FBox2D& Viewport,
		TConstArrayView<FBox2D> Occupied, double PixelScale, TFunctionRef<bool(const FVector2D&)> Accept)
	{
		constexpr double Diagonal = 0.7071067811865476;
		constexpr double NearAxis = 0.8660254037844386;
		const FVector2D Directions[] = {
			{0.0, -1.0}, {-1.0, 0.0}, {1.0, 0.0}, {0.0, 1.0},
			{-Diagonal, -Diagonal}, {Diagonal, -Diagonal}, {-Diagonal, Diagonal}, {Diagonal, Diagonal},
			{-NearAxis, -0.5}, {NearAxis, -0.5}, {-NearAxis, 0.5}, {NearAxis, 0.5},
			{-0.5, -NearAxis}, {0.5, -NearAxis}, {-0.5, NearAxis}, {0.5, NearAxis},
			{-0.8, -0.6}, {0.8, -0.6}, {-0.8, 0.6}, {0.8, 0.6},
			{-0.6, -0.8}, {0.6, -0.8}, {-0.6, 0.8}, {0.6, 0.8}
		};
		for (double Distance = 4.0; Distance <= 32.0; Distance += 4.0)
		{
			for (const FVector2D& Direction : Directions)
			{
				const FVector2D Offset = Direction * (Distance * PixelScale);
				const FBox2D Candidate(Footprint.Min + Offset, Footprint.Max + Offset);
				if (HitFootprintFits(Candidate, Viewport, Occupied) && Accept(Offset))
				{
					return Offset;
				}
			}
		}
		return {};
	}
}

void AWS2Crowd::DrawHitFeedback(EWS2ImpactFeedback Feedback, float Strength, const FVector& Reference,
	float Radius, const FVector& Camera, uint8 Heading, uint8 HitFeedbackStyle, uint8 HitFeedbackVariant)
{
	const int32 Index = static_cast<int32>(Feedback) - 1;
	if (!HitFeedbackMeshes.IsValidIndex(Index) || HitFeedbackVisible[Index] >= MaxVisiblePerHitKind)
	{
		return;
	}

	UInstancedStaticMeshComponent* Mesh = HitFeedbackMeshes[Index];
	const bool bLegacy = UseLegacyHitFeedback();
	const int32 StyleIndex = FMath::Clamp(static_cast<int32>(HitFeedbackStyle), 0, static_cast<int32>(EWS2WeaponStyle::Count) - 1);
	const EWS2WeaponStyle Style = static_cast<EWS2WeaponStyle>(StyleIndex);
	if (Feedback == EWS2ImpactFeedback::Normal && !bLegacy
		&& HitFeedbackStyleMeshes.IsValidIndex(StyleIndex) && HitFeedbackStyleMeshes[StyleIndex])
	{
		Mesh = HitFeedbackStyleMeshes[StyleIndex];
	}
	const bool bDirectionalNormal = Feedback == EWS2ImpactFeedback::Normal && UseDirectionalNormalHit();
	APlayerController* Controller = bLegacy ? nullptr : GetWorld()->GetFirstPlayerController();
	int32 Width = 0;
	int32 Height = 0;
	if (Controller && Controller->IsLocalController())
	{
		Controller->GetViewportSize(Width, Height);
	}

	// Keep the narrowest glyph readable on compact displays while leaving space for the critical and guard cues.
	const float SizeScale = Feedback == EWS2ImpactFeedback::Normal && Width > 0 && Height > 0
		? FMath::Clamp(HitFeedbackReferenceHeight / static_cast<float>(Height), 1.f, 1.45f) : 1.f;
	const float Size = FMath::Clamp(Radius, 15.f, 36.f) * SizeScale;
	const float Thickness = Feedback == EWS2ImpactFeedback::Blocked
		? 4.f + 3.5f * Strength : ((bDirectionalNormal ? 4.1f : 2.5f) + 3.f * Strength) * SizeScale;
	const double OutlineRim = bDirectionalNormal ? 4.8 : 3.2;
	const double RaisedFaceZ = FMath::Max(HitFeedbackFaceHeight, Reference.Z + 5.0);
	const bool bCanRaise = !Camera.ContainsNaN() && Camera.Z - RaisedFaceZ >= 24.0;
	const double FaceZ = bCanRaise ? RaisedFaceZ : Reference.Z;
	const FVector ProjectionCamera = bCanRaise ? Camera : FVector::ZeroVector;

	struct FHitBar
	{
		FVector2D Offset;
		float Yaw;
		float Length;
	};
	TArray<FHitBar, TInlineAllocator<8>> Bars;
	if (Feedback == EWS2ImpactFeedback::Blocked)
	{
		const float GuardSize = FMath::Max(Size, 18.f);
		const double Separation = GuardSize * (0.52f - 0.12f * Strength);
		const float Length = GuardSize * (1.30f + 0.20f * Strength);
		Bars.Add({FVector2D(-Separation, 0.0), 90.f, Length});
		Bars.Add({FVector2D(Separation, 0.0), 90.f, Length});
	}
	else if (Feedback == EWS2ImpactFeedback::Normal)
	{
		const int32 Pattern = HitFeedbackPattern(Style);
		const int32 PaletteKey = HitFeedbackVariant;
		const int32 Geometry = HitFeedbackGeometryVariant(PaletteKey);
		const float BaseLength = Size * (0.45f + 0.65f * Strength);
		const float VariantLength = Geometry > 0 ? 1.f + ((Geometry - 1) % 5) * 0.04f : 1.f;
		const float VariantSkew = PaletteKey > 0 ? (((PaletteKey * 3) % 5) - 2) * 3.2f : 0.f;
		const auto AddRelative = [&Bars, Size, Strength, VariantLength, VariantSkew](
			float HeadingYaw, float RelativeDeg, float LengthScale, float SideOffset, float BackOffset)
		{
			const float Angle = HeadingYaw + RelativeDeg + VariantSkew;
			const float Rad = FMath::DegreesToRadians(Angle);
			const FVector2D Dir(FMath::Cos(Rad), FMath::Sin(Rad));
			const FVector2D Perp(-Dir.Y, Dir.X);
			Bars.Add({Dir * (BackOffset * Size) + Perp * (SideOffset * Size), Angle,
				Size * (0.45f + 0.65f * Strength) * LengthScale * VariantLength});
		};
		const auto AddWeaponTick = [&](float HeadingYaw)
		{
			if (Geometry <= 0) return;
			const int32 TickLengthStep = ((Geometry - 1) / 5) % 4;
			const int32 TickSideStep = ((Geometry - 1) / 20) % 3;
			AddRelative(HeadingYaw, 135.f + (((PaletteKey * 7) % 5) - 2) * 12.f,
				0.34f + TickLengthStep * 0.06f, (TickSideStep - 1) * 0.42f, -0.16f);
		};
		const auto AddPatternAccents = [&](float HeadingYaw)
		{
			switch (Pattern)
			{
			case 0: break;
			case 1:
				AddRelative(HeadingYaw, -58.f, 0.62f, -0.48f, -0.10f);
				AddRelative(HeadingYaw, 58.f, 0.62f, 0.48f, -0.10f);
				break;
			case 2: AddRelative(HeadingYaw, 0.f, 1.45f, 0.f, -0.18f); break;
			case 3:
				AddRelative(HeadingYaw, -14.f, 0.82f, -0.30f, 0.05f);
				AddRelative(HeadingYaw, 14.f, 0.82f, 0.30f, 0.05f);
				break;
			case 4:
				AddRelative(HeadingYaw, -34.f, 0.55f, -0.34f, -0.25f);
				AddRelative(HeadingYaw, 0.f, 0.75f, 0.f, -0.34f);
				AddRelative(HeadingYaw, 34.f, 0.55f, 0.34f, -0.25f);
				break;
			case 5:
				AddRelative(HeadingYaw, 0.f, 0.58f, -0.42f, 0.10f);
				AddRelative(HeadingYaw, 0.f, 0.58f, 0.42f, -0.08f);
				AddRelative(HeadingYaw, 90.f, 0.40f, -0.42f, 0.10f);
				break;
			case 6:
				AddRelative(HeadingYaw, 90.f, 0.95f, 0.f, 0.f);
				AddRelative(HeadingYaw, 0.f, 0.55f, 0.f, 0.32f);
				break;
			case 7:
				AddRelative(HeadingYaw, -55.f, 0.88f, -0.12f, -0.12f);
				AddRelative(HeadingYaw, 55.f, 0.88f, 0.12f, -0.12f);
				break;
			case 8:
				AddRelative(HeadingYaw, 0.f, 0.42f, 0.f, -0.54f);
				AddRelative(HeadingYaw, 0.f, 0.70f, 0.f, -0.34f);
				AddRelative(HeadingYaw, 0.f, 1.02f, 0.f, -0.14f);
				break;
			case 9:
				AddRelative(HeadingYaw, 0.f, 1.55f, 0.f, -0.20f);
				AddRelative(HeadingYaw, 0.f, 1.10f, 0.34f, -0.20f);
				break;
			case 10:
				AddRelative(HeadingYaw, -68.f, 0.82f, -0.18f, -0.12f);
				AddRelative(HeadingYaw, 68.f, 0.82f, 0.18f, -0.12f);
				AddRelative(HeadingYaw, 0.f, 0.48f, 0.f, 0.36f);
				break;
			case 11:
				AddRelative(HeadingYaw, -38.f, 0.46f, -0.44f, -0.22f);
				AddRelative(HeadingYaw, 12.f, 0.64f, 0.06f, -0.32f);
				AddRelative(HeadingYaw, 52.f, 0.46f, 0.48f, -0.12f);
				break;
			case 12:
				AddRelative(HeadingYaw, -60.f, 0.92f, -0.20f, -0.05f);
				AddRelative(HeadingYaw, 60.f, 0.92f, 0.20f, -0.05f);
				AddRelative(HeadingYaw, 90.f, 0.58f, 0.f, 0.f);
				break;
			case 13:
				AddRelative(HeadingYaw, -22.f, 0.58f, -0.34f, -0.26f);
				AddRelative(HeadingYaw, 22.f, 0.58f, 0.34f, -0.26f);
				AddRelative(HeadingYaw, 180.f, 1.10f, 0.f, 0.10f);
				break;
			case 14:
				AddRelative(HeadingYaw, 0.f, 0.74f, -0.42f, -0.08f);
				AddRelative(HeadingYaw, 0.f, 0.74f, 0.42f, -0.08f);
				AddRelative(HeadingYaw, 90.f, 0.74f, 0.f, -0.42f);
				AddRelative(HeadingYaw, 90.f, 0.74f, 0.f, 0.42f);
				break;
			default: break;
			}
		};
		if (bDirectionalNormal && Heading != 0)
		{
			const WS2HitMarkerPlacement::FNormalMarker Mark = WS2HitMarkerPlacement::NormalMarker(Heading, Size, Strength);
			const FVector2D Mid = (Mark.Left + Mark.Right) * 0.5;
			const FVector2D CenterDir = (Mark.Tip - Mid).IsNearlyZero() ? FVector2D(1.0, 0.0) : (Mark.Tip - Mid).GetSafeNormal();
			const float HeadingYaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(CenterDir.Y, CenterDir.X)));
			for (const FVector2D& Tail : {Mark.Left, Mark.Right})
			{
				const FVector2D Segment = Mark.Tip - Tail;
				Bars.Add({(Mark.Tip + Tail) * 0.5,
					static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Segment.Y, Segment.X))),
					static_cast<float>(Segment.Size())});
			}
			AddPatternAccents(HeadingYaw);
			AddWeaponTick(HeadingYaw);
		}
		else if (Pattern == 0)
		{
			Bars.Add({FVector2D::ZeroVector, -35.f, BaseLength});
			AddWeaponTick(-35.f);
		}
		else
		{
			AddPatternAccents(-35.f);
			AddWeaponTick(-35.f);
		}
	}
	else
	{
		const float Length = Size * (1.05f + 0.70f * Strength);
		Bars.Add({FVector2D::ZeroVector, -45.f, Length});
		Bars.Add({FVector2D::ZeroVector, 45.f, Length});
	}

	static const bool bStacked = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyhitstack"));
	static const bool bClusterProof = FParse::Param(FCommandLine::Get(), TEXT("ws2impactcluster"));
	static const bool bTraceSpacing = bClusterProof || FParse::Param(FCommandLine::Get(), TEXT("ws2hitspacingtrace"));
	FVector Visual = Reference;
	if (!bLegacy)
	{
		if (Width > 0 && Height > 0)
		{
			const double PixelScale = FMath::Clamp(Height / static_cast<double>(HitFeedbackReferenceHeight), 0.6, 2.0);
			if (HitFeedbackOccupied.IsEmpty())
			{
				if (const APawn* Pawn = Controller->GetPawn())
				{
					FVector2D PlayerScreen;
					if (Controller->ProjectWorldLocationToScreen(Pawn->GetActorLocation() + FVector(0, 0, 20), PlayerScreen))
					{
						const FVector2D Clearance = FVector2D(31.0, 24.0) * PixelScale;
						HitFeedbackOccupied.Emplace(PlayerScreen - Clearance, PlayerScreen + Clearance);
					}
				}

				// The close-range attack outline shares this part of the screen with hit feedback.
				const AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>();
				const FVector2D Extent = Arena ? Arena->GetExtent() : State ? State->ArenaExtent : FVector2D::ZeroVector;
				const double Now = HasAuthority() ? GetWorld()->GetTimeSeconds()
					: State ? State->GetServerWorldTimeSeconds() : 0.0;
				if (Extent.X > 0.0 && Extent.Y > 0.0)
				{
					for (const FWS2MeleeCue& Cue : MeleeCues)
					{
						if (Cue.ResolveAt > Now && Cue.HalfWidth > 0.f)
						{
							FBox2D Attack(ForceInit);
							Attack += Cue.Start - Extent * 0.5;
							Attack += Cue.End - Extent * 0.5;
							const FBox2D Screen = ProjectHitFootprint(*Controller, Attack.ExpandBy(Cue.HalfWidth + 6.f), 10.0);
							if (Screen.bIsValid)
							{
								HitFeedbackOccupied.Add(Screen);
								if (bClusterProof)
								{
									WS2PackageTrace::Write(FString::Printf(
										TEXT("HIT SPACING RESERVATION kind=melee rect=%.2f,%.2f,%.2f,%.2f"),
										Screen.Min.X, Screen.Min.Y, Screen.Max.X, Screen.Max.Y));
								}
							}
						}
					}
				}
			}

			FBox2D World(ForceInit);
			const double Rim = HitFeedbackOutlineMesh ? OutlineRim : 0.0;
			for (const FHitBar& Bar : Bars)
			{
				const double Angle = FMath::DegreesToRadians(static_cast<double>(Bar.Yaw));
				const double X = FMath::Abs(FMath::Cos(Angle));
				const double Y = FMath::Abs(FMath::Sin(Angle));
				const double LengthHalf = (Bar.Length + Rim) * 0.5;
				const double WidthHalf = (Thickness + Rim) * 0.5;
				const FVector2D Half(X * LengthHalf + Y * WidthHalf, Y * LengthHalf + X * WidthHalf);
				const FVector2D At = FVector2D(Reference.X, Reference.Y) + Bar.Offset;
				World += At - Half;
				World += At + Half;
			}
			FBox2D Footprint = ProjectHitFootprint(*Controller, World, Reference.Z);
			const FBox2D Viewport(FVector2D(10.0, 10.0), FVector2D(Width - 10.0, Height - 10.0));
			FVector2D Anchor;
			if (Footprint.bIsValid && Controller->ProjectWorldLocationToScreen(Reference, Anchor))
			{
				Footprint = Footprint.ExpandBy(2.0 * PixelScale);
				FVector2D Offset = FVector2D::ZeroVector;
				bool bConflict = !HitFootprintFits(Footprint, Viewport, HitFeedbackOccupied);
				if (bConflict && !bStacked && Viewport.IsInside(Anchor))
				{
					const auto ConfirmPlacement = [&](const FVector2D& Move)
					{
						FVector Origin;
						FVector Ray;
						if (!Controller->DeprojectScreenPositionToWorld(
								Anchor.X + Move.X, Anchor.Y + Move.Y, Origin, Ray) ||
							FMath::Abs(Ray.Z) <= UE_SMALL_NUMBER)
						{
							return false;
						}
						const double Travel = (Reference.Z - Origin.Z) / Ray.Z;
						if (Travel <= 0.0)
						{
							return false;
						}

						// Check the actual projected footprint after returning to the reference plane.
						FVector Shifted = Origin + Ray * Travel;
						Shifted.Z = Reference.Z;
						const FVector2D Delta(Shifted.X - Reference.X, Shifted.Y - Reference.Y);
						const FBox2D ShiftedWorld(World.Min + Delta, World.Max + Delta);
						const FBox2D ShiftedScreen = ProjectHitFootprint(*Controller, ShiftedWorld, Reference.Z);
						if (!ShiftedScreen.bIsValid)
						{
							return false;
						}
						const FBox2D Padded = ShiftedScreen.ExpandBy(2.0 * PixelScale);
						if (!HitFootprintFits(Padded, Viewport, HitFeedbackOccupied))
						{
							return false;
						}
						Visual = Shifted;
						Footprint = Padded;
						return true;
					};
					if (const TOptional<FVector2D> Candidate = FindFreeHitOffset(
						Footprint, Viewport, HitFeedbackOccupied, PixelScale, ConfirmPlacement))
					{
						Offset = *Candidate;
						bConflict = false;
					}
				}
				HitFeedbackOccupied.Add(Footprint);
				if (bTraceSpacing && (!Offset.IsNearlyZero() || bConflict || bClusterProof))
				{
					const TCHAR* Names[] = { TEXT("blocked"), TEXT("normal"), TEXT("critical") };
					WS2PackageTrace::Write(FString::Printf(
						TEXT("HIT SPACING role=%s kind=%s anchor=%.2f,%.2f marker=%.2f,%.2f rect=%.2f,%.2f,%.2f,%.2f offset=%.2f conflict=%d"),
						HasAuthority() ? TEXT("authority") : TEXT("client"), Names[Index], Anchor.X, Anchor.Y,
						Anchor.X + Offset.X, Anchor.Y + Offset.Y, Footprint.Min.X, Footprint.Min.Y,
						Footprint.Max.X, Footprint.Max.Y, Offset.Size(), bConflict ? 1 : 0));
				}
			}
		}
	}

	FBox DrawBounds(ForceInit);
	const auto QueueInstance = [this](UInstancedStaticMeshComponent& Layer, const FTransform& Instance)
	{
		HitFeedbackFrameLayers.FindOrAdd(&Layer).Transforms.Add(Instance);
	};
	const auto AddBar = [&](const FVector& Position, float Angle, float Length)
	{
		const FRotator Rotation(0.f, Angle, 0.f);
		if (bLegacy)
		{
			QueueInstance(*Mesh, FTransform(Rotation, Position, FVector(Length, Thickness, HitFeedbackDepth) * 0.01));
			return;
		}
		const auto Submit = [&](UInstancedStaticMeshComponent& Layer, double TopZ, double Rim)
		{
			const auto Placement = WS2HitMarkerPlacement::Place(Position, ProjectionCamera, TopZ, HitFeedbackDepth);
			if (Placement.Scale > 0.0)
			{
				const FTransform Instance(Rotation, Placement.Center, FVector((Length + Rim) * Placement.Scale,
					(Thickness + Rim) * Placement.Scale, HitFeedbackDepth) * 0.01);
				QueueInstance(Layer, Instance);
				if (const UStaticMesh* BarMesh = Layer.GetStaticMesh())
				{
					DrawBounds += BarMesh->GetBoundingBox().TransformBy(Instance * Layer.GetComponentTransform());
				}
			}
		};
		if (HitFeedbackOutlineMesh)
		{
			Submit(*HitFeedbackOutlineMesh, FaceZ - 3.5, OutlineRim);
		}
		Submit(*Mesh, FaceZ, 0.0);
	};

	for (const FHitBar& Bar : Bars)
	{
		AddBar(Visual + FVector(Bar.Offset, 0.0), Bar.Yaw, Bar.Length);
	}
	if (DrawBounds.IsValid)
	{
		HitFeedbackWorldBounds.Add(DrawBounds);
	}

	++HitFeedbackVisible[Index];
	HitFeedbackPeak[Index] = FMath::Max(HitFeedbackPeak[Index], HitFeedbackVisible[Index]);
	if (bTraceHitFeedback || !HitFeedbackShotStem.IsEmpty() || TraceImpactProof())
	{
		const FVector Marker = bLegacy ? Reference
			: WS2HitMarkerPlacement::Place(Visual, ProjectionCamera, FaceZ, HitFeedbackDepth).Center
				+ FVector(0.0, 0.0, HitFeedbackDepth * 0.5);
		// Count of this layer's bars queued so far this frame, as the live ISM
		// count was before the layer was flushed incrementally.
		const FWS2InstanceFrameBuffer* FrameBuffer = HitFeedbackFrameLayers.Find(Mesh);
		const int32 LayerCount = FrameBuffer ? FrameBuffer->Transforms.Num() : 0;
		TraceHitFeedback(Index, Reference, Marker, LayerCount, bLegacy, Heading);
	}
}

void AWS2Crowd::TraceHitFeedback(int32 Index, const FVector& Reference, const FVector& Marker, int32 InstanceCount,
	bool bLegacy, uint8 Heading)
{
	const TCHAR* Names[HitFeedbackKindCount] = { TEXT("blocked"), TEXT("normal"), TEXT("critical") };
	const TCHAR* NormalShape = Heading != 0 && UseDirectionalNormalHit() ? TEXT("impact-chevron") : TEXT("impact-slash");
	const TCHAR* Shapes[HitFeedbackKindCount] = { TEXT("guard-bars"), NormalShape, TEXT("critical-cross") };
	const TCHAR* TraceRole = HasAuthority() ? TEXT("authority") : TEXT("client");

	const bool bFirstDraw = bTraceHitFeedback && !bHitFeedbackLogged[Index];
	if (bFirstDraw)
	{
		bHitFeedbackLogged[Index] = true;
		const FString Line = FString::Printf(TEXT("HIT FEEDBACK DRAW role=%s kind=%s shape=%s instances=%d alive=%d heading=%d"),
			TraceRole, Names[Index], Shapes[Index], InstanceCount, GetAliveCount(), static_cast<int32>(Heading));
		UE_LOG(LogWS2Crowd, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	}

	const bool bCapture = !HitFeedbackShotStem.IsEmpty() && !bHitFeedbackShotRequested[Index]
		&& !FScreenshotRequest::IsScreenshotRequested();
	if (!TraceImpactProof() && !bCapture && !(bFirstDraw && HitFeedbackShotStem.IsEmpty()))
	{
		return;
	}

	APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	FVector2D Screen;
	FVector2D Anchor;
	if (!Controller || !Controller->IsLocalController() || !Controller->ProjectWorldLocationToScreen(Marker, Screen)
		|| !Controller->ProjectWorldLocationToScreen(Reference, Anchor))
	{
		return;
	}
	WS2PackageTrace::Write(FString::Printf(
		TEXT("HIT FEEDBACK ANCHOR role=%s kind=%s mode=%s anchor=%.2f,%.2f marker=%.2f,%.2f drift=%.4f refZ=%.2f drawZ=%.2f"),
		TraceRole, Names[Index], bLegacy ? TEXT("legacy") : TEXT("projected"), Anchor.X, Anchor.Y, Screen.X, Screen.Y,
		FVector2D::Distance(Anchor, Screen), Reference.Z, Marker.Z));
	if (!bCapture)
	{
		return;
	}
	int32 Width = 0;
	int32 Height = 0;
	Controller->GetViewportSize(Width, Height);
	if (Screen.X < 12.f || Screen.Y < 12.f || Screen.X >= Width - 12.f || Screen.Y >= Height - 12.f)
	{
		return;
	}

	const FString Path = FString::Printf(TEXT("%s_%s.png"), *HitFeedbackShotStem, Names[Index]);
#if !UE_BUILD_SHIPPING
	WS2FrameProbe::RecordScreenshotRequest();
#endif
	FScreenshotRequest::RequestScreenshot(Path, true, false);
	bHitFeedbackShotRequested[Index] = true;
	const FString Line = FString::Printf(TEXT("HIT FEEDBACK SHOT role=%s kind=%s screen=(%.1f,%.1f) viewport=%dx%d path=%s"),
		TraceRole, Names[Index], Screen.X, Screen.Y, Width, Height, *Path);
	UE_LOG(LogWS2Crowd, Display, TEXT("%s"), *Line);
	WS2PackageTrace::Write(Line);
}

void AWS2Crowd::EnsureFactionBadges()
{
	if (bFactionBadgesReady || !bBrandmauer)
	{
		return;
	}
	bFactionBadgesReady = true;
	if (CVarBrandmauerBadges.GetValueOnGameThread() <= 0)
	{
		return;
	}
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	// The arena zone material samples one texture for colour and opacity, so a
	// party mark with an alpha channel becomes a readable badge without a
	// new material asset. The same material is already used for the hazard
	// overlays and is built for instanced meshes.
	UMaterialInterface* LogoBase = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Art/Arena/Zones/M_WS2ArenaZoneOverlay.M_WS2ArenaZoneOverlay"));
	UMaterialInterface* PlateBase = CrowdColorMaterial();
	if (!Plane || !LogoBase || !PlateBase)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("BRANDMAUER BADGE unavailable plane=%d logo=%d plate=%d"),
			Plane != nullptr, LogoBase != nullptr, PlateBase != nullptr));
		return;
	}

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	const TArray<FString>& FactionIds = WS2BrandmauerFactions::EnemyFactionIds();
	BadgeFactionOfDef.Init(INDEX_NONE, Db.Enemies.Num());
	for (int32 Index = 0; Index < Db.Enemies.Num(); ++Index)
	{
		const WS2BrandmauerFactions::FDef* Faction = WS2BrandmauerFactions::ForEnemy(Db.Enemies[Index].Id);
		if (Faction)
		{
			BadgeFactionOfDef[Index] = FactionIds.IndexOfByKey(Faction->Id);
		}
	}

	const auto CreateBadgeLayer = [this, Plane](const TCHAR* Name, UMaterialInterface* Material, int32 Priority)
	{
		UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(this, Name);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetupAttachment(Root);
		AddInstanceComponent(Mesh);
		Mesh->SetStaticMesh(Plane);
		Mesh->SetMaterial(0, Material);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->TranslucencySortPriority = Priority;
		Mesh->RegisterComponent();
		return Mesh;
	};

	int32 MissingLogos = 0;
	for (const FString& FactionId : FactionIds)
	{
		const WS2BrandmauerFactions::FDef* Faction = WS2BrandmauerFactions::Find(FactionId);
		UTexture2D* Logo = Faction && !Faction->Logo.IsEmpty()
			? LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Art/Brandmauer/Logos/T_%s.T_%s"),
				*Faction->Logo, *Faction->Logo))
			: nullptr;
		if (!Logo)
		{
			++MissingLogos;
		}

		// A missing texture keeps the plate, so the party colour still reads.
		UMaterialInterface* LogoMaterial = PlateBase;
		if (Logo)
		{
			if (UMaterialInstanceDynamic* LogoMid = UMaterialInstanceDynamic::Create(LogoBase, this))
			{
				LogoMid->SetTextureParameterValue(TEXT("ZoneOverlay"), Logo);
				LogoMaterial = LogoMid;
			}
		}
		FactionBadgeLogos.Add(CreateBadgeLayer(*FString::Printf(TEXT("FactionBadge_%s"), *FactionId), LogoMaterial, 3));
		FactionBadgeTextures.Add(Logo);

		const FLinearColor PlateColor = Faction
			? WS2BrandmauerFactions::PlateOf(Faction->Id) : FLinearColor(0.85f, 0.85f, 0.83f);
		UMaterialInstanceDynamic* PlateMid = UMaterialInstanceDynamic::Create(PlateBase, this);
		if (PlateMid)
		{
			PlateMid->SetVectorParameterValue(TEXT("Color"), PlateColor);
		}
		FactionBadgePlates.Add(CreateBadgeLayer(*FString::Printf(TEXT("FactionPlate_%s"), *FactionId),
			PlateMid ? static_cast<UMaterialInterface*>(PlateMid) : PlateBase, 2));

		WS2PackageTrace::Write(FString::Printf(TEXT("BRANDMAUER BADGE faction=%s logo=%s load=%d enemies=%d"),
			*FactionId, Faction ? *Faction->Logo : TEXT("-"), Logo != nullptr, Faction ? Faction->Enemies.Num() : 0));
	}
	WS2PackageTrace::Write(FString::Printf(TEXT("BRANDMAUER BADGE READY factions=%d missingLogos=%d planes=%d yaw=%d"),
		FactionBadgeLogos.Num(), MissingLogos, Plane->GetStaticMaterials().Num(), CVarBrandmauerBadgeYaw.GetValueOnGameThread()));
}

void AWS2Crowd::ClearFactionBadges()
{
	for (TObjectPtr<UInstancedStaticMeshComponent>& Mesh : FactionBadgeLogos)
	{
		if (Mesh)
		{
			Mesh->ClearInstances();
		}
	}
	for (TObjectPtr<UInstancedStaticMeshComponent>& Mesh : FactionBadgePlates)
	{
		if (Mesh)
		{
			Mesh->ClearInstances();
		}
	}
}

void AWS2Crowd::RenderFactionBadge(const FVector2D& World, float Radius, int32 DefIndex)
{
	if (!BadgeFactionOfDef.IsValidIndex(DefIndex))
	{
		return;
	}
	const int32 Faction = BadgeFactionOfDef[DefIndex];
	if (!FactionBadgeLogos.IsValidIndex(Faction) || !FactionBadgePlates.IsValidIndex(Faction)
		|| !FactionBadgeLogos[Faction] || !FactionBadgePlates[Faction] || !FactionBadgeTextures[Faction])
	{
		return;
	}

	const float SizeScale = FMath::Clamp(CVarBrandmauerBadgeScale.GetValueOnGameThread(), 0.3f, 4.f);
	// 512x256 marks: the long side follows screen-right, the short side screen-down.
	const float Width = FMath::Clamp(Radius * 1.3f, 30.f, 65.f) * SizeScale;
	const float Height = Width * 0.5f;
	// Place the badge on the upper surface of the rendered enemy, rather than
	// drawing a separate ground marker. Bounds are authored in mesh space.
	float Top = Radius * 2.f;
	if (const int32* MeshIndex = DefToMesh.Find(DefIndex))
	{
		if (EnemyMeshes.IsValidIndex(*MeshIndex) && EnemyMeshes[*MeshIndex]
			&& EnemyMeshes[*MeshIndex]->GetStaticMesh())
		{
			const FBoxSphereBounds Bounds = EnemyMeshes[*MeshIndex]->GetStaticMesh()->GetBounds();
			const float* Scale = DefScale.Find(DefIndex);
			Top = FMath::Max(Top, static_cast<float>((Bounds.Origin.Z + Bounds.BoxExtent.Z) * (Scale ? *Scale : 1.f)));
		}
	}
	if (DefIndex == SaucerMeshDefIndex && GetWorld())
	{
		Top += 34.f + 5.3f * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.2 + World.X * 0.012);
	}
	const FVector Center(World.X, World.Y, Top + 2.4f);
	const FRotator Rotation(0.f, static_cast<float>(CVarBrandmauerBadgeYaw.GetValueOnGameThread()), 0.f);
	EnemyInstanceLayers.FindOrAdd(FactionBadgePlates[Faction].Get()).Emplace(Rotation, FVector(Center.X, Center.Y, Center.Z - 0.35f),
		FVector(Width * 1.09f / 100.f, Height * 1.30f / 100.f, 1.f));
	EnemyInstanceLayers.FindOrAdd(FactionBadgeLogos[Faction].Get()).Emplace(Rotation, Center,
		FVector(Width / 100.f, Height / 100.f, 1.f));
}

void AWS2Crowd::FlushInstanceLayer(UInstancedStaticMeshComponent& Mesh, TArray<FTransform>& Transforms, bool bWorldSpace)
{
	const int32 Previous = Mesh.GetInstanceCount();
	const int32 Count = Transforms.Num();
	if (Count == 0)
	{
		if (Previous > 0)
		{
			Mesh.ClearInstances();
		}
		return;
	}
	// Each layer owns its whole, collision-free ISM. Keep the existing prefix
	// and change only the tail when the live count changes. This preserves
	// submission order even when a simulation slot is reused in the same frame.
	if (Previous == 0)
	{
		Mesh.SetRemoveSwap(); // Tail removals retain capacity during repeated bursts.
		Mesh.AddInstances(Transforms, false, bWorldSpace, false);
	}
	else
	{
		for (int32 Index = Previous - 1; Index >= Count; --Index)
		{
			Mesh.RemoveInstance(Index);
		}
		const TConstArrayView<FTransform> Prefix(Transforms.GetData(), FMath::Min(Previous, Count));
		Mesh.BatchUpdateInstancesTransforms(0, Prefix, bWorldSpace, false, true);
		for (int32 Index = Previous; Index < Count; ++Index)
		{
			Mesh.AddInstance(Transforms[Index], bWorldSpace);
		}
	}
	Transforms.Reset();
}

void AWS2Crowd::FlushInstanceLayers(TMap<UInstancedStaticMeshComponent*, TArray<FTransform>>& Layers, bool bWorldSpace)
{
	for (auto& Pair : Layers)
	{
		FlushInstanceLayer(*Pair.Key, Pair.Value, bWorldSpace);
	}
}

int32 AWS2Crowd::SubmitDirectInstance(UInstancedStaticMeshComponent& Mesh, const FTransform& Transform)
{
	// Instance changes are tracked by the component's instance data manager, so
	// the renderer picks up updates, additions and removals without a full
	// render state rebuild. The index stays the live ISM instance index.
	const int32 Index = DirectFrameCursor.FindOrAdd(&Mesh)++;
	if (Index < Mesh.GetInstanceCount())
	{
		Mesh.UpdateInstanceTransform(Index, Transform, false, false, false);
		return Index;
	}
	return Mesh.AddInstance(Transform, false);
}

void AWS2Crowd::TrimFrameInstances()
{
	const auto TrimMesh = [this](UInstancedStaticMeshComponent* Mesh)
	{
		if (!Mesh)
		{
			return;
		}
		const int32 Written = DirectFrameCursor.FindRef(Mesh);
		const int32 Existing = Mesh->GetInstanceCount();
		if (Existing <= Written)
		{
			return;
		}
		Mesh->SetRemoveSwap();
		for (int32 Index = Existing - 1; Index >= Written; --Index)
		{
			Mesh->RemoveInstance(Index);
		}
	};
	for (UInstancedStaticMeshComponent* Mesh : BossMeshes)
	{
		TrimMesh(Mesh);
	}
	// The tank heading diagnostic writes its bodies directly while the trace is on.
	if (TraceTankHeadingEnabled() && FacingEnemyMeshes.Contains(TankMeshDefIndex))
	{
		if (const int32* MeshIndex = DefToMesh.Find(TankMeshDefIndex))
		{
			if (EnemyMeshes.IsValidIndex(*MeshIndex))
			{
				TrimMesh(EnemyMeshes[*MeshIndex]);
			}
		}
	}
}

void AWS2Crowd::UpdateRender()
{
#if !UE_BUILD_SHIPPING
	const WS2FrameProbe::FScope Timing(WS2FrameProbe::EScope::CrowdRender);
#endif
	if (!Arena)
	{
		return;
	}

	// Boss bodies, the tank heading diagnostic and contact shadows update their
	// existing instances in place. Only the per-frame write cursor and the
	// collected transforms start empty.
	DirectFrameCursor.Reset();
	EnemyShadowInstances.Reset();
	EnsureFactionBadges();
	EnsureEnemyStatusMeshes();

	BeginHitFeedbackFrame();
	const FVector ProjectionOrigin = GetCueProjectionOrigin();
	const double Now = GetWorld()->GetTimeSeconds();
	for (const FEnemy& Enemy : Enemies)
	{
		if (!Enemy.bAlive)
		{
			continue;
		}

		const FVector2D World = Arena->ArenaToWorld(Enemy.Pos);
		if (!Enemy.bBoss)
		{
			RenderEnemyShadow(World, Enemy.Radius);
		}
		float Yaw = Enemy.VisualYaw;
		if (Enemy.bBoss)
		{
			Yaw = PaintedBossMeshes.Contains(Enemy.BossIndex)
				? FRotator::DecompressAxisFromByte(FRotator::CompressAxisToByte(Yaw)) : ElapsedTime * 12.f;
		}
		PendingGaitLife = Enemy.Life;
		PendingGaitSpeed = Enemy.Vel.Size();
		RenderEnemy(World, Enemy.Radius, Enemy.DefIndex, Enemy.BossIndex, Enemy.bBoss,
			EncodeHitFeedback(Enemy.HitFeedback, Enemy.HitFeedbackTime), Enemy.HitFeedbackHeading, Yaw,
			QuantizeHealPose(Now, Enemy.HealPoseUntil), GetRangedPose(Enemy, Now),
			static_cast<int32>(&Enemy - Enemies.GetData()), ProjectionOrigin, nullptr, EnemyStatusFlags(Enemy),
			Enemy.bBoss && Enemy.MaxShield > 0.f ? FMath::Clamp(Enemy.Shield / Enemy.MaxShield, 0.f, 1.f) : 0.f,
			Enemy.ShieldPulseSerial, Enemy.ShieldBreakSerial,
			WS2CombatDepth::PressureFraction(Enemy.Bresche),
			WS2StatusGlyphs::PressurePulseEnvelope(Enemy.BrescheFeedback),
			Enemy.HitFeedbackStyle, Enemy.bElite, Enemy.HitFeedbackVariant);
		if (!Enemy.bBoss)
		{
			RenderFactionBadge(World, Enemy.Radius, Enemy.DefIndex);
		}
		PendingGaitLife = 0;
		PendingGaitSpeed = 0.f;
	}

	FlushHitFeedbackMeshes();
	FlushInstanceLayers(EnemyInstanceLayers);
	if (EnemyShadowMesh)
	{
		FlushInstanceLayer(*EnemyShadowMesh, EnemyShadowInstances, false);
	}
	TrimFrameInstances();
	static const bool bTraceLaunch = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponvisualtrace"));
	for (const FProjectile& Projectile : Projectiles)
	{
		const FVector World = ProjectileViewPosition(Projectile);
		const float Heading = FMath::RadiansToDegrees(FMath::Atan2(Projectile.Vel.Y, Projectile.Vel.X));
		RenderWeaponProjectile(World, Projectile.Radius, Projectile.Style, Projectile.Silhouette, Heading,
			ProjectionOrigin, &Projectile, &ProjectileInstanceLayers, Projectile.FlightPitch(),
			Projectile.Origin.IsEmpty() ? FName(NAME_None) : FName(*Projectile.Origin), Projectile.FusionId);
		if (bTraceLaunch && Projectile.LaunchProgress >= 1.f && Projectile.LaunchProgressPerSecond > 0.f &&
			!TracedProjectileSettledStyles.Contains(Projectile.Style))
		{
			TracedProjectileSettledStyles.Add(Projectile.Style);
			const FVector2D CollisionCenter = Arena->ArenaToWorld(Projectile.Pos);
			WS2PackageTrace::Write(FString::Printf(
				TEXT("WEAPON PROJECTILE LAUNCH role=authority family=%s phase=settled visual=(%.2f,%.2f,%.2f) collision=(%.2f,%.2f) weight=0.000"),
				WS2WeaponVisual::Profile(Projectile.Style).Family, World.X, World.Y, World.Z, CollisionCenter.X, CollisionCenter.Y));
		}
	}

	FlushWeaponProjectileLayers();
	for (const FEnemyShot& Shot : EnemyProjectiles)
	{
		RenderEnemyShot(Arena->ArenaToWorld(Shot.Pos), Shot.Radius, ProjectionOrigin,
			Shot.bSaucerLaser ? Shot.Vel.GetSafeNormal() : FVector2D::ZeroVector);
	}

	EnsurePickupMesh();
	int32 RichCount = 0;
	for (const FPickup& Pickup : Pickups)
	{
		const bool bRich = Pickup.Amount >= RichPickupAmount;
		RichCount += bRich ? 1 : 0;
		RenderPickup(Arena->ArenaToWorld(Pickup.Pos), bRich, ProjectionOrigin);
	}
	FlushInstanceLayers(GroundInstanceLayers);
	TracePickupVisual(RichCount);
	ActiveWeaponFx.RemoveAll([Now](const FWS2WeaponFx& Fx)
	{
		return Now - Fx.StartedAt >= WS2WeaponVisual::Lifetime(Fx);
	});
	RenderWeaponEffects(ActiveWeaponFx);
	ActiveEnemyDefeats.RemoveAll([Now](const FWS2WeaponFx& Effect)
	{
		return Now - Effect.StartedAt >= WS2WeaponVisual::Lifetime(Effect);
	});
	RenderEnemyDefeats(ActiveEnemyDefeats);
}

void AWS2Crowd::UpdateNetSnapshot()
{
	if (!Arena)
	{
		return;
	}

	NetEnemies.Rows.Reset(AliveCount);
	const double Now = GetWorld()->GetTimeSeconds();
	NetEnemies.SampleAt = AliveCount > 0 ? Now : 0.0;
	for (const FEnemy& Enemy : Enemies)
	{
		if (!Enemy.bAlive)
		{
			continue;
		}
		FWS2NetEnemy Row;
		const FVector2D World = Arena->ArenaToWorld(Enemy.Pos);
		// Record the packed XY on both peers, including the host's raw snapshot trace.
		Row.WorldPos = FVector(FMath::RoundToDouble(World.X * 10.0) / 10.0,
			FMath::RoundToDouble(World.Y * 10.0) / 10.0, 0.0);
		Row.Life = Enemy.Life;
		Row.Radius = Enemy.Radius;
		Row.Flash = EncodeHitFeedback(Enemy.HitFeedback, Enemy.HitFeedbackTime);
		Row.HitFeedbackHeading = Enemy.HitFeedbackTime > 0.f ? Enemy.HitFeedbackHeading : 0;
		Row.HitFeedbackStyle = Enemy.HitFeedbackTime > 0.f ? Enemy.HitFeedbackStyle : 0;
		Row.HitFeedbackVariant = Enemy.HitFeedbackTime > 0.f ? Enemy.HitFeedbackVariant : 0;
		Row.DefIndex = Enemy.DefIndex;
		Row.BossIndex = Enemy.BossIndex;
		Row.bBoss = Enemy.bBoss;
		Row.bElite = Enemy.bElite;
		Row.bBounty = Enemy.bBounty;
		Row.bFlying = Enemy.bFlying;
		Row.FacingYaw = FRotator::CompressAxisToByte(Enemy.VisualYaw);
		Row.HealPose = QuantizeHealPose(Now, Enemy.HealPoseUntil);
		Row.RangedPose = GetRangedPose(Enemy, Now);
		Row.DangerKind = Enemy.DangerKind;
		Row.DangerProgress = Enemy.DangerProgress;
		Row.StatusFlags = EnemyStatusFlags(Enemy);
		Row.BreschePct = WS2StatusGlyphs::EncodePressurePct(WS2CombatDepth::PressureFraction(Enemy.Bresche));
		Row.ShieldPct = Enemy.Shield > 0.f && Enemy.MaxShield > 0.f
			? static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Enemy.Shield / Enemy.MaxShield * 255.f), 1, 255)) : 0;
		Row.ShieldPulseSerial = Enemy.ShieldPulseSerial;
		Row.ShieldBreakSerial = Enemy.ShieldBreakSerial;
		NetEnemies.Rows.Add(Row);
	}
	if (GetNetMode() == NM_ListenServer && TraceTankHeadingEnabled())
	{
		TraceTankSnapshot(TEXT("HOST"));
	}

	NetProjectiles.Rows.Reset(Projectiles.Num());
	NetProjectiles.SampleAt = Projectiles.IsEmpty() ? 0.0 : Now;
	for (const FProjectile& Projectile : Projectiles)
	{
		FWS2NetProjectile Row;
		Row.ViewPos = ProjectileViewPosition(Projectile);
		Row.VisualId = Projectile.VisualId;
		Row.Radius = Projectile.Radius;
		Row.Style = Projectile.Style;
		Row.Silhouette = Projectile.Silhouette;
		Row.WeaponId = Projectile.Origin.IsEmpty() ? FName(NAME_None) : FName(*Projectile.Origin);
		Row.FusionId = Projectile.FusionId;
		Row.Heading = FRotator::CompressAxisToByte(FMath::RadiansToDegrees(FMath::Atan2(Projectile.Vel.Y, Projectile.Vel.X)));
		Row.Pitch = FRotator::CompressAxisToByte(Projectile.FlightPitch());
		Row.Vel = FVector(Projectile.Vel.X, Projectile.Vel.Y, 0.f);
		NetProjectiles.Rows.Add(Row);
	}

	NetWeaponFx.Reset(64);
	for (const FWS2WeaponFx& Effect : ActiveWeaponFx)
	{
		if (Effect.WaterHoseSeconds > 0.f
			|| (Effect.Kind == EWS2WeaponFxKind::LaserOrbit && Effect.LaserOrbitOwner != nullptr))
		{
			NetWeaponFx.Add(Effect);
		}
	}
	// Keep connected streams and owned orbits even if a dense wave fills the transient budget.
	int32 SkipTransient = FMath::Max(0, ActiveWeaponFx.Num() + ActiveEnemyDefeats.Num() - 64);
	for (const FWS2WeaponFx& Effect : ActiveWeaponFx)
	{
		if (Effect.WaterHoseSeconds > 0.f
			|| (Effect.Kind == EWS2WeaponFxKind::LaserOrbit && Effect.LaserOrbitOwner != nullptr))
		{
			continue;
		}
		if (SkipTransient > 0)
		{
			--SkipTransient;
			continue;
		}
		NetWeaponFx.Add(Effect);
	}
	// Defeat cues share the visual snapshot budget and arrive with the removal of the living enemy.
	NetWeaponFx.Append(ActiveEnemyDefeats);

	NetShots.Reset(EnemyProjectiles.Num());
	for (const FEnemyShot& Shot : EnemyProjectiles)
	{
		FWS2NetEnemyShot Row;
		Row.WorldPos = Arena->ArenaToWorld(Shot.Pos);
		Row.Radius = Shot.Radius;
		Row.LaserDirection = Shot.bSaucerLaser ? Shot.Vel.GetSafeNormal() : FVector2D::ZeroVector;
		NetShots.Add(Row);
	}

	NetPickups.Reset(Pickups.Num());
	for (const FPickup& Pickup : Pickups)
	{
		FWS2NetPickup Row;
		Row.WorldPos = Arena->ArenaToWorld(Pickup.Pos);
		Row.bRich = Pickup.Amount >= RichPickupAmount;
		NetPickups.Add(Row);
	}

	NetAliveCount = AliveCount;
	ForceNetUpdate();
}

void AWS2Crowd::TraceTankSnapshot(const TCHAR* TraceRole) const
{
	uint32 Digest = 0;
	uint16 Headings = 0;
	int32 Tanks = 0;
	for (const FWS2NetEnemy& Row : NetEnemies.Rows)
	{
		if (!Row.bBoss && Row.DefIndex == TankMeshDefIndex)
		{
			// Quantize only the diagnostic coordinates. The replicated rows are kept intact.
			const int32 Values[] = {FMath::RoundToInt(Row.WorldPos.X * 100.0),
				FMath::RoundToInt(Row.WorldPos.Y * 100.0), Row.FacingYaw};
			Digest = FCrc::MemCrc32(Values, sizeof(Values), Digest);
			Headings |= static_cast<uint16>(1u << (Row.FacingYaw / 16));
			++Tanks;
		}
	}
	if (Tanks > 0)
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("TANK NET role=%s tanks=%d digest=%08x headings=%04x mono=%.6f"),
			TraceRole, Tanks, Digest, Headings, FPlatformTime::Seconds()));
	}
}

void AWS2Crowd::OnRep_NetSnapshot()
{
	bClientEnemySnapshotPending = true;
	if (AWS2GameMode::IsNetVerifyRequested() && !bNetVerifyHitSnapshotLogged)
	{
		int32 Flashing = 0;
		for (const FWS2NetEnemy& Enemy : NetEnemies.Rows)
		{
			if (FMath::Abs(Enemy.Flash) > 0.01f)
			{
				++Flashing;
			}
		}
		if (Flashing > 0)
		{
			bNetVerifyHitSnapshotLogged = true;
			UE_LOG(LogWS2Crowd, Display, TEXT("NETVERIFY CLIENT SNAPSHOT HIT flashes=%d enemies=%d projectiles=%d pickups=%d"),
				Flashing, NetEnemies.Rows.Num(), NetProjectiles.Rows.Num(), NetPickups.Num());
		}
	}
	if (!bLoggedClientSnapshot)
	{
		bLoggedClientSnapshot = true;
		UE_LOG(LogWS2Crowd, Display, TEXT("CLIENT SNAPSHOT enemies=%d projectiles=%d shots=%d pickups=%d"),
			NetEnemies.Rows.Num(), NetProjectiles.Rows.Num(), NetShots.Num(), NetPickups.Num());
	}
	if (GetNetMode() == NM_Client && TraceTankHeadingEnabled())
	{
		TraceTankSnapshot(TEXT("CLIENT"));
	}
}

void AWS2Crowd::MulticastPlaySfx_Implementation(uint8 Sfx, FVector Location)
{
	const WS2Audio::ESfx Cue = static_cast<WS2Audio::ESfx>(Sfx);
	// Non-boss danger cues play louder only while the enemy danger option is on.
	const float Volume = WS2Audio::CrowdSfxVolume(Cue, WS2InterfaceStyle::EnemyDangerMarkersEnabled());
	WS2Audio::Play(GetWorld(), Cue, Location, Volume);
}

void AWS2Crowd::MulticastDamageNumber_Implementation(FVector WorldLocation, float Amount, bool bCrit, float Radius)
{
	AddLocalDamageNumber(WorldLocation, Amount, bCrit, Radius);
}

float AWS2Crowd::HitFeedbackPulseScale(EWS2WeaponStyle Style, bool bCrit, int32 PaletteKey)
{
	if (bCrit)
	{
		return 0.28f;
	}
	float Base = 0.f;
	switch (Style)
	{
	case EWS2WeaponStyle::Brass: Base = 0.12f; break;
	case EWS2WeaponStyle::Scatter: Base = 0.20f; break;
	case EWS2WeaponStyle::Slug: Base = 0.22f; break;
	case EWS2WeaponStyle::Water: Base = 0.10f; break;
	case EWS2WeaponStyle::Sonic: Base = 0.15f; break;
	case EWS2WeaponStyle::Notes: Base = 0.13f; break;
	case EWS2WeaponStyle::Directive: Base = 0.14f; break;
	case EWS2WeaponStyle::Steel: Base = 0.18f; break;
	case EWS2WeaponStyle::Storm: Base = 0.16f; break;
	case EWS2WeaponStyle::Rail: Base = 0.21f; break;
	case EWS2WeaponStyle::Plasma: Base = 0.17f; break;
	case EWS2WeaponStyle::Ember: Base = 0.15f; break;
	case EWS2WeaponStyle::Frost: Base = 0.11f; break;
	case EWS2WeaponStyle::Toxin: Base = 0.19f; break;
	case EWS2WeaponStyle::Gravity: Base = 0.20f; break;
	default: Base = 0.12f; break;
	}
	if (PaletteKey > 0)
	{
		Base *= 0.88f + ((PaletteKey * 2) % 7) * 0.025f;
	}
	return Base;
}

int32 AWS2Crowd::HitFeedbackPattern(EWS2WeaponStyle Style)
{
	if (Style == EWS2WeaponStyle::Count)
	{
		return 0;
	}
	return FMath::Clamp(static_cast<int32>(Style), 0, static_cast<int32>(EWS2WeaponStyle::Count) - 1);
}

int32 AWS2Crowd::HitFeedbackGeometryVariant(int32 PaletteKey)
{
	if (PaletteKey <= 0)
	{
		return 0;
	}
	// Length (mod 5), accent tick length (mod 4) and tick side (mod 3)
	// combine through coprime moduli, so 60 keys yield unique shapes.
	const int32 LengthStep = (PaletteKey - 1) % 5;
	const int32 TickLengthStep = (PaletteKey * 3) % 4;
	const int32 TickSideStep = (PaletteKey * 5) % 3;
	return 1 + LengthStep + 5 * TickLengthStep + 20 * TickSideStep;
}

bool AWS2Crowd::ShouldMergeDamageNumber(const FDamageNumber& Existing, const FVector& WorldLocation,
	bool bCrit, double Now)
{
	return Existing.bCrit == bCrit && Now - Existing.StartedAt >= 0.0 && Now - Existing.StartedAt <= 0.35
		&& FVector2D::DistSquared(FVector2D(Existing.WorldLocation), FVector2D(WorldLocation)) <= FMath::Square(72.0);
}

void AWS2Crowd::AddLocalDamageNumber(const FVector& WorldLocation, float Amount, bool bCrit, float Radius)
{
	if (Amount <= 0.f)
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	DamageNumbers.RemoveAll([Now](const FDamageNumber& Existing)
	{
		return Now - Existing.StartedAt >= 1.1;
	});
	for (FDamageNumber& Existing : DamageNumbers)
	{
		// Bundle rapid hits on the same target area into one growing number;
		// crits stay visually separate so the gold crit cue is never diluted.
		if (ShouldMergeDamageNumber(Existing, WorldLocation, bCrit, Now))
		{
			Existing.Amount += Amount;
			Existing.Radius = FMath::Max(Existing.Radius, Radius);
			Existing.StartedAt = Now;
			Existing.Hits = FMath::Min(Existing.Hits + 1, 99);
			++DamageNumberRevision;
			return;
		}
	}
	if (DamageNumbers.Num() >= MaxDamageNumberCount)
	{
		DamageNumbers.RemoveAt(0, 1, EAllowShrinking::No);
	}
	FDamageNumber& Added = DamageNumbers.AddDefaulted_GetRef();
	Added.WorldLocation = WorldLocation;
	Added.Amount = Amount;
	Added.Radius = Radius;
	Added.bCrit = bCrit;
	Added.StartedAt = Now;
	++DamageNumberRevision;
}

void AWS2Crowd::OnRep_NetGroundObjects()
{
	bNetGroundObjectsDirty = true;
}

void AWS2Crowd::RenderNetGroundObjects()
{
	bNetGroundObjectsDirty = false;
	const FVector ProjectionOrigin = GetCueProjectionOrigin();
	for (const FWS2NetEnemyShot& Shot : NetShots)
	{
		RenderEnemyShot(Shot.WorldPos, Shot.Radius, ProjectionOrigin, Shot.LaserDirection);
	}

	int32 RichCount = 0;
	if (PickupMesh)
	{
		for (const FWS2NetPickup& Pickup : NetPickups)
		{
			RichCount += Pickup.bRich ? 1 : 0;
			RenderPickup(Pickup.WorldPos, Pickup.bRich, ProjectionOrigin);
		}
	}
	FlushInstanceLayers(GroundInstanceLayers);
	if (PickupMesh)
	{
		TracePickupVisual(RichCount);
	}
}
