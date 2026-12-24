#include "WS2WeaponVisualProfile.h"

#include "WS2WeaponFusion.h"
#include "WS2Data.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	using EStyle = EWS2WeaponStyle;
	using ECue = WS2Audio::ESfx;
	using FPose = WS2WeaponVisual::FAttackPose;

	struct FPoseKey
	{
		float Time;
		FPose Pose;
	};

	struct FAttackTrack
	{
		float Duration;
		FPoseKey Accent;
		FPoseKey Return;
	};

	struct FStarter
	{
		EStyle Style;
		ECue Cue;
		FVector Emitter;
		FAttackTrack Motion;
	};

	const TMap<FString, FStarter>& Starters()
	{
		static const TMap<FString, FStarter> Profiles = {
			// Emitters use imported local centimeters. Motion keys are seconds from contact.
			// Each pose lists back/side/lift (cm), weapon pitch/yaw/roll, then body pitch/roll (degrees).
			{ TEXT("pistol"), { EStyle::Brass, ECue::WeaponPistol, {25.3, 0.0, 8.6},
				{0.155f, {0.018f, {9.7f, 0.8f, 1.9f, 14.f, -2.f, -1.5f, 5.3f, -1.6f}},
					{0.078f, {0.6f, -0.5f, 0.f, -2.f, 1.f, 0.5f, 0.4f, 0.3f}}} } },
			{ TEXT("smg"), { EStyle::Brass, ECue::WeaponSmg, {35.1, 0.0, 7.4},
				{0.108f, {0.019f, {6.1f, 1.9f, 1.1f, 9.f, 3.6f, 2.f, 3.6f, -1.4f}},
					{0.061f, {1.f, -0.9f, 0.f, -1.f, -2.f, -1.2f, 0.5f, 0.4f}}} } },
			{ TEXT("shotgun"), { EStyle::Scatter, ECue::WeaponShotgun, {52.9, 0.0, 8.4},
				{0.272f, {0.044f, {18.f, 4.7f, 4.6f, 19.f, 8.f, 4.f, 13.f, -3.4f}},
					{0.137f, {3.f, -1.6f, 0.f, -4.f, -4.f, -2.f, 2.f, 1.f}}} } },
			{ TEXT("chaingun"), { EStyle::Brass, ECue::WeaponChaingun, {42.6, 0.0, 7.9},
				{0.105f, {0.021f, {8.8f, 3.0f, 0.9f, 4.6f, 6.f, 2.f, 6.f, -2.7f}},
					{0.070f, {2.f, -2.8f, 0.f, 0.f, -6.f, -2.f, 2.f, 1.5f}}} } },
			{ TEXT("sniper"), { EStyle::Slug, ECue::WeaponSniper, {62.9, 0.0, 7.8},
				{0.305f, {0.052f, {20.f, -1.6f, 2.8f, 15.f, -3.f, -1.5f, 11.f, -2.8f}},
					{0.171f, {5.f, 0.7f, 0.f, 2.f, 1.f, 0.f, 3.f, 0.3f}}} } },
			{ TEXT("railgun"), { EStyle::Rail, ECue::WeaponRail, {58.3, 0.0, 8.8},
				{0.335f, {0.049f, {21.f, 0.3f, 1.2f, 5.f, 0.6f, 0.f, 11.f, -1.f}},
					{0.153f, {8.f, -0.25f, 0.f, 1.f, -0.4f, 0.f, 4.f, 0.f}}} } },
			{ TEXT("loeschwasser"), { EStyle::Water, ECue::WeaponWater, {31.2, 0.0, 7.6},
				{0.320f, {0.060f, {3.8f, -0.5f, 1.4f, -2.0f, 0.8f, -1.4f, 4.8f, -0.4f}},
					{0.230f, {3.2f, 0.4f, 1.3f, -1.3f, 0.1f, 0.8f, 4.1f, -0.25f}}} } },
			{ TEXT("nunchaku"), { EStyle::Steel, ECue::WeaponNunchaku, FVector::ZeroVector,
				{0.220f, {0.055f, {-2.f, 5.f, 7.f, -8.f, 71.f, 9.f, 1.f, -5.f}},
					{0.120f, {1.f, -3.f, 3.f, 5.f, -26.f, -5.f, 0.5f, 3.f}}} } },
			{ TEXT("dart"), { EStyle::Brass, ECue::WeaponDart, FVector::ZeroVector,
				{0.120f, {0.035f, {-11.f, -6.f, -2.f, -15.f, 14.f, -11.f, -8.f, 4.f}},
					{0.086f, {1.f, 3.f, 3.f, 6.f, -7.f, 4.f, 2.f, -2.f}}} } },
			{ TEXT("getraenkekisten"), { EStyle::Ember, ECue::WeaponNunchaku, FVector::ZeroVector,
				{0.36f, {0.071f, {-21.f, -8.f, 15.f, -29.f, 21.f, -16.f, -15.f, 7.f}},
					{0.210f, {3.f, 5.f, -2.f, 8.f, -5.f, 3.f, 3.f, -2.f}}} } },
			{ TEXT("tesla"), { EStyle::Storm, ECue::WeaponTesla, {39.9, 0.0, 5.6},
				{0.170f, {0.045f, {4.5f, 2.8f, 2.f, 5.f, 12.f, 6.f, 5.f, 4.f}},
					{0.110f, {1.f, -2.f, 0.f, -2.f, -8.f, -4.f, 1.f, -2.f}}} } },
			{ TEXT("musiknoten"), { EStyle::Notes, ECue::WeaponNotes, {40.4, -2.7, 5.1},
				{0.170f, {0.046f, {3.f, -2.f, 3.2f, 7.f, -10.f, -4.f, 3.f, -3.f}},
					{0.104f, {-1.f, 1.5f, 0.6f, 0.f, 7.f, 3.f, 0.f, 1.2f}}} } },
			{ TEXT("wrench"), { EStyle::Steel, ECue::WeaponWrench, FVector::ZeroVector,
				{0.250f, {0.067f, {-3.f, 5.f, 4.f, -7.f, 43.f, 7.f, 1.5f, -4.f}},
					{0.144f, {0.f, 2.f, 1.f, -2.f, 18.f, 2.f, 0.5f, -1.f}}} } },
			{ TEXT("knife"), { EStyle::Steel, ECue::WeaponKnife, FVector::ZeroVector,
				{0.167f, {0.038f, {-13.f, -3.f, 1.f, -5.f, 25.f, -14.f, -4.f, 3.f}},
					{0.088f, {2.f, 3.f, 0.f, 4.f, -11.f, 6.f, 2.f, -1.f}}} } },
			{ TEXT("kettensaege"), { EStyle::Steel, ECue::WeaponChainsaw, FVector::ZeroVector,
				{0.142f, {0.037f, {-7.f, 2.f, 2.f, -9.f, 5.f, -3.f, -10.f, 2.f}},
					{0.085f, {4.f, -1.f, 1.f, 6.f, -4.f, 4.f, -3.f, -2.f}}} } },
			{ TEXT("sonic"), { EStyle::Sonic, ECue::WeaponSonic, {36.6, 0.0, 2.7},
				{0.170f, {0.037f, {5.f, 2.f, 2.6f, 7.f, 9.f, 2.f, 5.f, 3.f}},
					{0.097f, {-1.f, 0.6f, 0.3f, -1.f, -2.f, -1.f, 1.f, -1.f}}} } },
			{ TEXT("ratschlaege"), { EStyle::Directive, ECue::WeaponDirective, {36.5, 0.0, 6.4},
				{0.180f, {0.040f, {5.f, 1.5f, 1.f, 5.f, 5.f, 4.f, 4.f, 2.f}},
					{0.108f, {-2.f, -1.f, 0.2f, -2.f, -2.f, -1.f, 0.f, -0.8f}}} } },
			{ TEXT("hammer"), { EStyle::Steel, ECue::WeaponHammer, FVector::ZeroVector,
				{0.340f, {0.105f, {-4.f, 6.f, 16.f, -16.f, 62.f, 9.f, 3.f, -8.f}},
					{0.218f, {3.f, 2.f, 3.f, 5.f, 28.f, 3.f, -1.f, -3.f}}} } },
			// Brandmauer: imported Meshy rifle, muzzle at the front tip (+X) of the oriented mesh.
			{ TEXT("brandmauer_ordnungsgewehr"), { EStyle::Slug, ECue::WeaponBrandmauerOrdnungsgewehr, {47.4, 0.0, 7.6},
				{0.270f, {0.048f, {17.f, -1.2f, 2.4f, 14.f, -2.4f, -1.2f, 9.5f, -2.4f}},
					{0.150f, {4.f, 0.5f, 0.f, 1.5f, 0.8f, 0.f, 2.5f, 0.3f}}} } }
		};
		return Profiles;
	}

	bool IsHeavy(EStyle Style)
	{
		return Style == EStyle::Scatter || Style == EStyle::Slug || Style == EStyle::Rail;
	}

	bool UseStarterMotion()
	{
		static const bool bOldMotion = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyweaponmotion"));
		return !bOldMotion;
	}

	FPose BlendPose(const FPoseKey& A, const FPoseKey& B, float Age)
	{
		const float Alpha = FMath::SmoothStep(A.Time, B.Time, Age);
		return {
			FMath::Lerp(A.Pose.Back, B.Pose.Back, Alpha),
			FMath::Lerp(A.Pose.Side, B.Pose.Side, Alpha),
			FMath::Lerp(A.Pose.Lift, B.Pose.Lift, Alpha),
			FMath::Lerp(A.Pose.Pitch, B.Pose.Pitch, Alpha),
			FMath::Lerp(A.Pose.Yaw, B.Pose.Yaw, Alpha),
			FMath::Lerp(A.Pose.Roll, B.Pose.Roll, Alpha),
			FMath::Lerp(A.Pose.BodyPitch, B.Pose.BodyPitch, Alpha),
			FMath::Lerp(A.Pose.BodyRoll, B.Pose.BodyRoll, Alpha)
		};
	}
}

const WS2WeaponVisual::FStyle& WS2WeaponVisual::Profile(EWS2WeaponStyle Style)
{
	static const FStyle Profiles[] = {
		{TEXT("brass"), TEXT("pistol"), FLinearColor(1.0f, 0.70f, 0.26f), {21, 4.5}, 25.f, ECue::WeaponPistol},
		{TEXT("scatter"), TEXT("shotgun"), FLinearColor(1.0f, 0.84f, 0.53f), {9, 6}, 8.f, ECue::WeaponShotgun},
		{TEXT("slug"), TEXT("sniper"), FLinearColor(1.0f, 0.93f, 0.76f), {31, 6}, 48.f, ECue::WeaponSniper},
		{TEXT("water"), TEXT("loeschwasser"), FLinearColor(0.10f, 0.82f, 0.93f), {19, 7.8}, 21.f, ECue::WeaponWater},
		{TEXT("sonic"), TEXT("sonic"), FLinearColor(0.72f, 0.47f, 1.f), {8, 20}, 8.f, ECue::WeaponSonic},
		{TEXT("notes"), TEXT("musiknoten"), FLinearColor(0.85f, 0.66f, 1.f), {11, 18}, 12.f, ECue::WeaponNotes},
		{TEXT("directive"), TEXT("ratschlaege"), FLinearColor(0.97f, 0.94f, 0.77f), {16, 9}, 13.f, ECue::WeaponDirective},
		{TEXT("steel"), TEXT("wrench"), FLinearColor(0.92f, 0.96f, 1.f), {12, 6}, 10.f, ECue::WeaponWrench},
		{TEXT("storm"), TEXT("tesla"), FLinearColor(0.31f, 0.77f, 1.f), {16, 10}, 21.f, ECue::WeaponTesla},
		{TEXT("rail"), TEXT("railgun"), FLinearColor(0.28f, 0.98f, 0.75f), {25, 4.5}, 32.f, ECue::WeaponRail},
		{TEXT("plasma"), TEXT("railgun"), FLinearColor(0.48f, 0.94f, 0.77f), {15, 11}, 19.f, ECue::WeaponRail},
		{TEXT("ember"), TEXT("loeschwasser"), FLinearColor(1.f, 0.47f, 0.14f), {15, 11}, 22.f, ECue::WeaponWater},
		{TEXT("frost"), TEXT("tesla"), FLinearColor(0.61f, 0.87f, 1.f), {16, 10}, 19.f, ECue::WeaponTesla},
		{TEXT("toxin"), TEXT("tesla"), FLinearColor(0.72f, 0.94f, 0.37f), {13, 10}, 15.f, ECue::WeaponSonic},
		{TEXT("gravity"), TEXT("sonic"), FLinearColor(0.64f, 0.43f, 0.97f), {12, 12}, 15.f, ECue::WeaponSonic},
	};
	static_assert(UE_ARRAY_COUNT(Profiles) == static_cast<int32>(EWS2WeaponStyle::Count));
	return Profiles[FMath::Clamp(static_cast<int32>(Style), 0, static_cast<int32>(EWS2WeaponStyle::Count) - 1)];
}

EWS2WeaponStyle WS2WeaponVisual::StyleFor(const FString& Id, const FString& Kind, const FString& Element)
{
	// The three chain weapons share the Tesla mesh but keep their own arc colour.
	if (Id == TEXT("blitzableiter")) return EStyle::Storm;
	if (Id == TEXT("tesla")) return EStyle::Plasma;
	if (Id == TEXT("leg_neroberg")) return EStyle::Gravity;
	// Hero-bound secondaries reuse existing starter meshes in a matching style.
	if (Id == TEXT("leonidas_schaumfaecher")) return EStyle::Water;
	if (Id == TEXT("david_goliathschleuder")) return EStyle::Slug;
	if (const FStarter* Starter = Starters().Find(Id)) return Starter->Style;
	if (Id == TEXT("giftblick")) return EStyle::Toxin;
	if (Kind == TEXT("melee")) return EStyle::Steel;
	if (Kind == TEXT("hitscan")) return EStyle::Rail;
	if (Kind == TEXT("chain")) return EStyle::Storm;
	if (Element == TEXT("fire") || Id == TEXT("flamer")) return EStyle::Ember;
	if (Element == TEXT("ice") || Id == TEXT("frost")) return EStyle::Frost;
	if (Element == TEXT("poison") || Id == TEXT("spore")) return EStyle::Toxin;
	if (Element == TEXT("shock")) return EStyle::Storm;
	if (Id == TEXT("gravgun") || Kind == TEXT("aura")) return EStyle::Gravity;
	if (Id == TEXT("plasma") || Id == TEXT("photon") || Kind == TEXT("charge")) return EStyle::Plasma;
	if (Id == TEXT("shredder") || Id == TEXT("schrottkanone")) return EStyle::Scatter;
	return EStyle::Brass;
}

bool WS2WeaponVisual::TryWeaponStyleFromName(const FString& StyleName, EWS2WeaponStyle& OutStyle)
{
	for (int32 Index = 0; Index < static_cast<int32>(EStyle::Count); ++Index)
	{
		const EStyle Candidate = static_cast<EStyle>(Index);
		if (FCString::Stricmp(Profile(Candidate).Family, *StyleName) == 0)
		{
			OutStyle = Candidate;
			return true;
		}
	}
	return false;
}

EWS2WeaponStyle WS2WeaponVisual::FusionStyleFor(const FString& RecipeId, EWS2WeaponStyle Fallback)
{
	const WS2WeaponFusion::FRecipe* Recipe = WS2WeaponFusion::FindRecipe(RecipeId);
	EStyle Style = Fallback;
	if (Recipe && TryWeaponStyleFromName(Recipe->Style, Style))
	{
		return Style;
	}
	return Fallback;
}

FLinearColor WS2WeaponVisual::FusionTint(const FString& RecipeId, EWS2WeaponStyle FallbackStyle)
{
	const WS2WeaponFusion::FRecipe* Recipe = WS2WeaponFusion::FindRecipe(RecipeId);
	if (Recipe && Recipe->Tint.A > 0.99f)
	{
		return Recipe->Tint;
	}
	return Profile(FallbackStyle).Tint;
}

FLinearColor WS2WeaponVisual::EffectLayerTint(EWS2WeaponStyle Style, bool bElectricJet, bool bWaterJet,
	bool bSprite, const FLinearColor& WeaponTint)
{
	const FLinearColor EffectTint = WeaponTint.Equals(FLinearColor::White, 0.001f)
		? Profile(Style).Tint : WeaponTint;
	if (bElectricJet)
	{
		return EffectTint;
	}
	if (bWaterJet)
	{
		return bSprite ? FMath::Lerp(EffectTint, FLinearColor::White, 0.30f) : EffectTint;
	}
	return EffectTint;
}

FString WS2WeaponVisual::FusionLook(const FString& RecipeId)
{
	const WS2WeaponFusion::FRecipe* Recipe = WS2WeaponFusion::FindRecipe(RecipeId);
	return Recipe ? Recipe->Look : FString();
}

bool WS2WeaponVisual::FusionElementContains(const FString& RecipeId, const TCHAR* ElementToken)
{
	const WS2WeaponFusion::FRecipe* Recipe = WS2WeaponFusion::FindRecipe(RecipeId);
	if (!Recipe || !ElementToken || !*ElementToken)
	{
		return false;
	}
	TArray<FString> Parts;
	Recipe->Element.ParseIntoArray(Parts, TEXT("_"), true);
	return Parts.Contains(FString(ElementToken));
}

FLinearColor WS2WeaponVisual::WeaponColor(const FString& Id, EWS2WeaponStyle Style)
{
	const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(Id);
	if (Def && Def->Color.Len() >= 6)
	{
		FString Value = Def->Color;
		Value.RemoveFromStart(TEXT("#"));
		if (Value.Len() >= 6)
		{
			const FLinearColor Linear(
				FParse::HexNumber(*Value.Mid(0, 2)) / 255.f,
				FParse::HexNumber(*Value.Mid(2, 2)) / 255.f,
				FParse::HexNumber(*Value.Mid(4, 2)) / 255.f, 1.f);
			return Linear;
		}
	}
	return Profile(Style).Tint;
}

FLinearColor WS2WeaponVisual::WeaponFxColor(const FString& Id, EWS2WeaponStyle Style)
{
	FLinearColor Color = WeaponColor(Id, Style);
	// Unlit FX materials clip values above 1 and wash pale colours to white.
	// Keep the authored hue, force strong saturation and a safe brightness so
	// every weapon owns a distinct, readable projectile/flash colour.
	FLinearColor Hsv = Color.LinearRGBToHSV();
	Hsv.G = FMath::Max(Hsv.G, 0.96f);
	Hsv.B = FMath::Clamp(Hsv.B, 0.45f, 0.60f);
	Color = Hsv.HSVToLinearRGB();
	Color.A = 1.f;
	return Color;
}

FLinearColor WS2WeaponVisual::HitFeedbackColor(EWS2WeaponStyle Style, int32 PaletteKey)
{
	FLinearColor Color = Profile(Style).Tint;
	FLinearColor Hsv = Color.LinearRGBToHSV();
	Hsv.G = FMath::Clamp(FMath::Max(Hsv.G, 0.80f), 0.f, 1.f);
	Hsv.B = FMath::Clamp(FMath::Max(Hsv.B, 0.72f), 0.f, 1.f);
	if (Style == EWS2WeaponStyle::Frost)
	{
		// Frost and Storm share a source hue; keep their markers distinct.
		Hsv.G = 0.86f;
		Hsv.B = 0.88f;
	}
	if (PaletteKey > 0)
	{
		// Stable per-weapon shift. Hue, saturation and value each cycle on a
		// different prime, so every weapon id keeps its own marker colour while
		// the style still supplies the base hue and the family look.
		Hsv.R = FMath::Frac(Hsv.R + ((PaletteKey * 4) % 11 - 5) * 0.009f + 1.f);
		Hsv.G = 0.82f + ((PaletteKey * 2) % 7) * 0.02f;
		Hsv.B = 0.82f + ((PaletteKey * 3) % 5) * 0.03f;
	}
	Color = Hsv.HSVToLinearRGB();
	Color.A = 1.f;
	return Color;
}

int32 WS2WeaponVisual::PaletteIndex(const FString& Id)
{
	if (Id.IsEmpty())
	{
		return 0;
	}
	const TArray<WS2::FWeaponDef>& Weapons = WS2::FDatabase::Get().Weapons;
	for (int32 Index = 0; Index < Weapons.Num(); ++Index)
	{
		if (Weapons[Index].Id == Id)
		{
			return Index + 1;
		}
	}
	return 0;
}

FString WS2WeaponVisual::ModelId(const FString& Id, EWS2WeaponStyle Style)
{
	// Chain weapons keep the Tesla mesh; only their effect style differs.
	if (Id == TEXT("blitzableiter") || Id == TEXT("tesla") || Id == TEXT("leg_neroberg"))
	{
		return TEXT("tesla");
	}
	if (Id == TEXT("petra_ruestungsbrecher"))
	{
		return TEXT("hammer");
	}
	return Starters().Contains(Id) ? Id : FString(Profile(Style).FallbackModel);
}

FString WS2WeaponVisual::StarterMeshPath(const FString& Id)
{
	return FString::Printf(TEXT("/Game/Art/Weapons/Starter/SM_WS2Starter_%s.SM_WS2Starter_%s"), *Id, *Id);
}

FString WS2WeaponVisual::FusedMeshPath(const FString& RecipeId)
{
	// Imported fused mesh paths come from the recipe data (see Tools/import_fused_weapons.py).
	const WS2WeaponFusion::FRecipe* Recipe = WS2WeaponFusion::FindRecipe(RecipeId);
	return Recipe ? Recipe->MeshPath : FString();
}

FVector WS2WeaponVisual::EmitterLocal(const FString& Id, EWS2WeaponStyle Style)
{
	const FStarter* Starter = Starters().Find(ModelId(Id, Style));
	return Starter ? Starter->Emitter : FVector::ZeroVector;
}

FVector WS2WeaponVisual::MuzzleLocal(const FString& Id, EWS2WeaponStyle Style)
{
	const FVector Authored = EmitterLocal(Id, Style);
	// Thrown props and blades have no barrel: keep their authored origin.
	if (Authored.IsNearlyZero())
	{
		return Authored;
	}
	const FString Model = ModelId(Id, Style);
	static TMap<FString, FVector> Cache;
	if (const FVector* Cached = Cache.Find(Model))
	{
		return *Cached;
	}
	FVector Result = Authored;
	const FString Path = StarterMeshPath(Model);
	if (!Path.IsEmpty())
	{
		if (const UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path))
		{
			const FBox Box = Mesh->GetBoundingBox();
			if (Box.IsValid)
			{
				const FVector Size = Box.GetSize();
				if (Size.X >= Size.Y && Size.X >= Size.Z)
				{
					// Forward-facing weapon: the muzzle is its front tip, so the
					// flash and the jet leave the barrel the player sees.
					Result.X = Box.Max.X;
				}
				Result.X = FMath::Clamp(Result.X, Box.Min.X, Box.Max.X);
				Result.Y = FMath::Clamp(Result.Y, Box.Min.Y, Box.Max.Y);
				Result.Z = FMath::Clamp(Result.Z, Box.Min.Z, Box.Max.Z);
			}
		}
	}
	Cache.Add(Model, Result);
	return Result;
}

FVector WS2WeaponVisual::FusedEmitterLocal(const FString& RecipeId)
{
	// The imported fused meshes have no sockets. Their muzzle is the far tip of
	// the longest local axis, so the rendered and authoritative origins agree
	// with the mesh that is actually loaded.
	static TMap<FString, FVector> Cache;
	if (const FVector* Cached = Cache.Find(RecipeId))
	{
		return *Cached;
	}
	FVector Result = FVector::ZeroVector;
	const FString Path = FusedMeshPath(RecipeId);
	if (!Path.IsEmpty())
	{
		if (const UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path))
		{
			const FBox Box = Mesh->GetBoundingBox();
			const FVector Size = Box.GetSize();
			if (Size.X >= Size.Y && Size.X >= Size.Z)
			{
				Result = FVector(Box.Max.X, 0.0, 0.0);
			}
			else if (Size.Z >= Size.Y)
			{
				Result = FVector(0.0, 0.0, Box.Max.Z);
			}
			else
			{
				Result = FVector(0.0, Box.Max.Y, 0.0);
			}
		}
	}
	Cache.Add(RecipeId, Result);
	return Result;
}

float WS2WeaponVisual::AttackDuration(const FString& Id, EWS2WeaponStyle Style, bool bSwing)
{
	if (const FStarter* Starter = UseStarterMotion() ? Starters().Find(Id) : nullptr)
	{
		return Starter->Motion.Duration;
	}
	if (bSwing)
	{
		return Id == TEXT("hammer") ? 0.34f : Id == TEXT("nunchaku") ? 0.22f : 0.25f;
	}
	return IsHeavy(Style) ? 0.22f : 0.16f;
}

WS2WeaponVisual::FAttackPose WS2WeaponVisual::AttackPose(
	const FString& Id, EWS2WeaponStyle Style, bool bSwing, float Age)
{
	if (Id == TEXT("dart"))
	{
		const FAttackTrack& Track = Starters().FindChecked(Id).Motion;
		const FPoseKey Draw{-0.035f, {9.f, 5.f, 11.f, 31.f, -32.f, 16.f, 7.f, -8.f}};
		const FPoseKey Release{0.f, {-8.f, -1.f, 6.f, 0.f, 0.f, 0.f, -9.f, 4.f}};
		if (Age <= Draw.Time)
		{
			return BlendPose({-DartWindupSeconds, {}}, Draw, Age);
		}
		if (Age <= Release.Time)
		{
			return BlendPose(Draw, Release, Age);
		}
		if (Age <= Track.Accent.Time)
		{
			return BlendPose(Release, Track.Accent, Age);
		}
		if (Age <= Track.Return.Time)
		{
			return BlendPose(Track.Accent, Track.Return, Age);
		}
		return BlendPose(Track.Return, {Track.Duration, {}}, Age);
	}

	const bool bHeavy = IsHeavy(Style);
	const bool bResonant = Style == EStyle::Storm || Style == EStyle::Sonic || Style == EStyle::Notes;
	const float Weight = bHeavy ? 1.f : 0.55f;
	// Contact is also the pose used to place the authoritative muzzle, beam and link origins.
	const FPose Contact = Id == TEXT("getraenkekisten") ? FPose{-13.f, -2.f, 18.f, -8.f, 0.f, 0.f, -10.f, 3.f}
		: Id == TEXT("loeschwasser") ? FPose{3.1f, 0.f, 1.1f, -1.3f, 0.f, 0.f, 4.f, 0.f}
		: bSwing ? FPose{0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 4.f, 0.f}
		: FPose{bHeavy ? 14.f : 6.f, 0.f, 0.f, bHeavy ? 12.f : 5.f, 0.f, 0.f, 10.f * Weight,
			bResonant ? 0.f : -3.1f * Weight};
	if (Age <= 0.f)
	{
		return Contact;
	}
	if (const FStarter* Starter = UseStarterMotion() ? Starters().Find(Id) : nullptr)
	{
		const FAttackTrack& Track = Starter->Motion;
		if (Age <= Track.Accent.Time)
		{
			return BlendPose({0.f, Contact}, Track.Accent, Age);
		}
		if (Age <= Track.Return.Time)
		{
			return BlendPose(Track.Accent, Track.Return, Age);
		}
		return BlendPose(Track.Return, {Track.Duration, {}}, Age);
	}

	const float Phase = FMath::Min(Age / AttackDuration(Id, Style, bSwing), 1.f);
	const float Kick = FMath::Square(1.f - Phase);
	if (bSwing)
	{
		const float Sweep = FMath::Sin(Phase * static_cast<float>(UE_PI));
		const float Pulse = Sweep * (1.f - Phase);
		const bool bHammer = Id == TEXT("hammer");
		const float SweepAngle = bHammer ? 70.f : Id == TEXT("nunchaku") ? 83.f : 52.f;
		const float FollowThrough = Phase < 1.f ? FMath::Sin(FMath::Pow(Phase, bHammer ? 0.84f : 0.61f) * UE_PI) : 0.f;
		return {0.f, 0.f, (bHammer ? 20.f : 8.f) * Pulse, -13.f * Pulse, SweepAngle * FollowThrough, 0.f,
			Contact.BodyPitch * Kick, -4.f * Sweep * Kick};
	}
	const float Oscillation = bResonant ? FMath::Sin(Phase * 4.f * static_cast<float>(UE_PI)) * Kick : 0.f;
	return {Contact.Back * Kick, 0.f, 0.f, Contact.Pitch * Kick, Oscillation * 12.f, 0.f,
		Contact.BodyPitch * Kick, bResonant ? Oscillation * 6.f : Contact.BodyRoll * Kick};
}

WS2WeaponVisual::FAttackPose WS2WeaponVisual::ReloadPose(const FString& Id, float Progress)
{
	if (Id != TEXT("dart"))
	{
		return {};
	}
	const float Phase = FMath::Clamp(Progress, 0.f, 1.f);
	const float Raise = FMath::Sin(Phase * static_cast<float>(UE_PI));
	// Turn the dart upward across the palm and back. The animated hand owns
	// the grip location, so this pose is intentionally rotation-only.
	return {0.f, 0.f, 0.f, -28.f * Raise, 38.f * Raise, 22.f * Raise, 0.f, 0.f};
}

WS2Audio::ESfx WS2WeaponVisual::SoundFor(const FString& Id, EWS2WeaponStyle Style)
{
	using ECue = WS2Audio::ESfx;
	static const TMap<FString, ECue> WeaponCues = {
		{ TEXT("pistol"), ECue::WeaponPistol }, { TEXT("smg"), ECue::WeaponSmg },
		{ TEXT("shotgun"), ECue::WeaponShotgun }, { TEXT("chaingun"), ECue::WeaponChaingun },
		{ TEXT("sniper"), ECue::WeaponSniper }, { TEXT("railgun"), ECue::WeaponRail },
		{ TEXT("loeschwasser"), ECue::WeaponWater }, { TEXT("nunchaku"), ECue::WeaponNunchaku },
		{ TEXT("tesla"), ECue::WeaponTesla }, { TEXT("musiknoten"), ECue::WeaponNotes },
		{ TEXT("wrench"), ECue::WeaponWrench }, { TEXT("sonic"), ECue::WeaponSonic },
		{ TEXT("ratschlaege"), ECue::WeaponDirective }, { TEXT("hammer"), ECue::WeaponHammer },
		{ TEXT("dart"), ECue::WeaponDart }, { TEXT("knife"), ECue::WeaponKnife },
		{ TEXT("kettensaege"), ECue::WeaponChainsaw },
		{ TEXT("getraenkekisten"), ECue::WeaponCrate }, { TEXT("medgun"), ECue::WeaponMedgun },
		{ TEXT("shredder"), ECue::WeaponShredder }, { TEXT("spear"), ECue::WeaponSpear },
		{ TEXT("chopper"), ECue::WeaponChopper }, { TEXT("flamer"), ECue::WeaponFlamer },
		{ TEXT("plasma"), ECue::WeaponPlasma }, { TEXT("nagler"), ECue::WeaponNagler },
		{ TEXT("schrottkanone"), ECue::WeaponSchrottkanone }, { TEXT("bierwerfer"), ECue::WeaponBierwerfer },
		{ TEXT("magnetmine"), ECue::WeaponMagnetmine }, { TEXT("taubenschwarm"), ECue::WeaponTaubenschwarm },
		{ TEXT("laserzirkel"), ECue::WeaponLaserzirkel }, { TEXT("blitzableiter"), ECue::WeaponBlitzableiter },
		{ TEXT("gravgun"), ECue::WeaponGravgun }, { TEXT("frost"), ECue::WeaponFrost },
		{ TEXT("spore"), ECue::WeaponSpore }, { TEXT("photon"), ECue::WeaponPhoton },
		{ TEXT("arc"), ECue::WeaponArc }, { TEXT("needle"), ECue::WeaponNeedle },
		{ TEXT("vortex"), ECue::WeaponVortex }, { TEXT("starfall"), ECue::WeaponStarfall },
		{ TEXT("leg_rheingold"), ECue::WeaponLegRheingold }, { TEXT("leg_neroberg"), ECue::WeaponLegNeroberg },
		{ TEXT("leg_thermal"), ECue::WeaponLegThermal }, { TEXT("giftblick"), ECue::WeaponGiftblick },
		{ TEXT("brandmauer_schildstoss"), ECue::WeaponBrandmauerSchildstoss },
		{ TEXT("leonidas_schaumfaecher"), ECue::WeaponLeonidasSchaumfaecher },
		{ TEXT("david_goliathschleuder"), ECue::WeaponDavidGoliathschleuder },
		{ TEXT("petra_ruestungsbrecher"), ECue::WeaponPetraRuestungsbrecher },
		// brandmauer_ordnungsgewehr intentionally has no entry here: its cue lives in Starters().
	};
	if (const ECue* Cue = WeaponCues.Find(Id))
	{
		return *Cue;
	}
	if (const FStarter* Starter = Starters().Find(Id))
	{
		return Starter->Cue;
	}
	return Profile(Style).Cue;
}

float WS2WeaponVisual::Lifetime(EWS2WeaponFxKind Kind)
{
	if (Kind == EWS2WeaponFxKind::CrateBurst)
	{
		return 0.43f;
	}

	switch (Kind)
	{
	case EWS2WeaponFxKind::Muzzle: return 0.105f;
	case EWS2WeaponFxKind::Impact: return 0.23f;
	case EWS2WeaponFxKind::Deflect: return 0.16f;
	case EWS2WeaponFxKind::Sweep: return 0.24f;
	case EWS2WeaponFxKind::Beam: return 0.20f;
	case EWS2WeaponFxKind::Link: return 0.24f;
	case EWS2WeaponFxKind::EnemyDefeat: return 0.72f;
	case EWS2WeaponFxKind::WaterJet: return 0.46f;
	case EWS2WeaponFxKind::LaserOrbit: return 0.27f;
	default: return 0.30f;
	}
}

float WS2WeaponVisual::Lifetime(const FWS2WeaponFx& Effect)
{
	if (Effect.Kind == EWS2WeaponFxKind::EnemyDefeat && !Effect.bDetailedDefeat)
	{
		return 0.49f;
	}
	// The evil-eye toxin beam is a signature effect and must stay readable for
	// longer than a normal hitscan line.
	if (Effect.Kind == EWS2WeaponFxKind::Beam && Effect.Style == EWS2WeaponStyle::Toxin)
	{
		return 0.36f;
	}
	// A sustained LaserOrbit carries its refresh window in Aperture; an
	// unowned transient keeps the short kind lifetime.
	if (Effect.Kind == EWS2WeaponFxKind::LaserOrbit && Effect.LaserOrbitOwner != nullptr)
	{
		return FMath::Max(Lifetime(Effect.Kind), Effect.Aperture);
	}
	return Effect.WaterHoseSeconds > 0.f ? Effect.WaterHoseSeconds : Lifetime(Effect.Kind);
}

FVector2D WS2WeaponVisual::WaterHoseCenter(const FWS2WeaponFx& Effect, const FVector2D& Nozzle,
	const FVector2D& End, double Now, double Along)
{
	const FVector2D Straight = FMath::Lerp(Nozzle, End, Along);
	const double SpanSeconds = FMath::Min(0.18, FVector2D::Distance(Effect.Start, Effect.End) / 2800.0);
	const double SampleInterval = Effect.HoseSampleAt - Effect.PreviousHoseAt;
	if (SampleInterval <= UE_SMALL_NUMBER)
	{
		return Straight;
	}
	const double StreamPosition = FMath::Clamp(Along, 0.0, 1.0);
	const double TravelSeconds = FMath::Max(0.001, SpanSeconds * StreamPosition);
	const double Blend = FMath::SmoothStep(0.0, TravelSeconds, FMath::Max(0.0, Now - Effect.HoseSampleAt));
	const FVector2D PreviousCenter = FMath::Lerp(Effect.PreviousHoseStart, Effect.PreviousHoseEnd, Along);
	const FVector2D CurrentCenter = FMath::Lerp(Effect.Start, Effect.End, Along);
	const FVector2D Offset = (PreviousCenter - CurrentCenter).GetClampedToMaxSize(128.0);
	// Bend only the body of the stream: both the live nozzle and the clipped
	// impact remain anchored while water already in flight trails a moving aim.
	const double BendEnvelope = 4.0 * StreamPosition * (1.0 - StreamPosition);
	return Straight + Offset * ((1.0 - Blend) * BendEnvelope);
}

double WS2WeaponVisual::WaterJetFront(const FWS2WeaponFx& Effect, float Age)
{
	const double Rise = Effect.WaterHoseSeconds > 0.f ? 0.075 : 0.095;
	return FMath::SmoothStep(0.0, Rise, static_cast<double>(Age));
}
