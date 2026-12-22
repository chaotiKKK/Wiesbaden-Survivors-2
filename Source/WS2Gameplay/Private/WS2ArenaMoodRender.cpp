#include "WS2Arena.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "WS2ArenaAtmosphere.h"
#include "WS2InterfaceStyle.h"
#include "WS2Math.h"
#include "WS2PackageTrace.h"

namespace
{
	constexpr float MoodTwoPi = 6.28318530718f;

	float MoodWave(float Time, float Rate, float Phase)
	{
		return FMath::Sin(MoodTwoPi * (Time * Rate + Phase));
	}

	float MoodFraction(float Value)
	{
		return Value - FMath::FloorToFloat(Value);
	}
}

void AWS2Arena::BuildArenaMood()
{
	if (bLegacyArenaLayout || GetNetMode() == NM_DedicatedServer || MoodMotes)
	{
		return;
	}
	const WS2ArenaAtmosphere::FMood& Mood = WS2ArenaAtmosphere::FindOrFallback(Def.Id);
	UStaticMesh* MoteMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
	if (!MoteMesh || !Base)
	{
		return;
	}
	UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Base, this);
	if (!Paint)
	{
		return;
	}
	Paint->SetVectorParameterValue(TEXT("Color"), Mood.MotifColor);
	MoodMotes = AddAmbientLayer(TEXT("ArenaMoodMotes"), MoteMesh, Paint, 0);
	if (!MoodMotes)
	{
		return;
	}
	const int32 Count = FMath::Max(1, Mood.MoteCount);
	MoodTransforms.SetNumUninitialized(Count);
	MoodAnchors.SetNumUninitialized(Count);
	FWS2Rng Rng(FCrc::StrCrc32(*(Def.Id + TEXT("_mood"))));
	const float HalfW = FMath::Max(160.f, Def.W * 0.5f - 170.f);
	const float HalfH = FMath::Max(160.f, Def.H * 0.5f - 170.f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		MoodAnchors[Index] = FVector(Rng.Range(-HalfW, HalfW), Rng.Range(-HalfH, HalfH), Rng.Range(0.f, 1.f));
		MoodTransforms[Index] = FTransform::Identity;
	}
	MoodMotes->AddInstances(MoodTransforms, false);
	AnimateArenaMood(GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0);
	WS2PackageTrace::Write(FString::Printf(
		TEXT("ARENA MOOD arena=%s label=%s motif=%s motes=%d haze=%d"),
		*Def.Id, Mood.Label, WS2ArenaAtmosphere::MotifKey(Mood.Motif), Count, RimClouds ? 1 : 0));
}

void AWS2Arena::AnimateArenaMood(double Seconds)
{
	if (!MoodMotes || MoodTransforms.IsEmpty() || MoodAnchors.Num() != MoodTransforms.Num())
	{
		return;
	}
	const WS2ArenaAtmosphere::FMood& Mood = WS2ArenaAtmosphere::FindOrFallback(Def.Id);
	const bool bReduceFlash = WS2InterfaceStyle::ReduceFlashEnabled();
	const float T = static_cast<float>(FMath::Fmod(FMath::Max(0.0, Seconds), 3600.0));
	const int32 Count = MoodTransforms.Num();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector& Anchor = MoodAnchors[Index];
		const float Phase = static_cast<float>(Anchor.Z);
		const float Reach = Mood.DriftReach;
		const float Spread = Mood.HeightSpread;
		const float Tilt = Index % 2 == 0 ? 1.f : -1.f;
		FVector Pos(Anchor.X, Anchor.Y, Mood.BaseHeight);
		FVector Scale(Mood.MoteSize);
		FRotator Rot(0.f, 0.f, 0.f);
		switch (Mood.Motif)
		{
		case WS2ArenaAtmosphere::EMotif::Pollen:
			Pos.X += Reach * 0.65f * MoodWave(T, 0.045f, Phase);
			Pos.Y += Reach * 0.50f * MoodWave(T, 0.038f, Phase + 0.31f);
			Pos.Z = Mood.BaseHeight + Spread * 0.50f * MoodWave(T, 0.070f, Phase);
			Scale = FVector(Mood.MoteSize * (0.86f + 0.18f * MoodWave(T, 0.090f, Phase * 1.7f)));
			break;
		case WS2ArenaAtmosphere::EMotif::WindowGlow:
			Pos.X += Reach * 0.75f * MoodWave(T, 0.030f, Phase);
			Pos.Y += Reach * 0.22f * MoodWave(T, 0.026f, Phase + 0.40f);
			Pos.Z = Mood.BaseHeight + Spread * (MoodFraction(T * 0.040f + Phase) - 0.5f) * 1.40f;
			Scale = FVector(Mood.MoteSize * 1.45f, Mood.MoteSize * 0.70f, Mood.MoteSize * 0.45f);
			Rot.Yaw = 90.f * Tilt;
			break;
		case WS2ArenaAtmosphere::EMotif::SteamEmbers:
		{
			const float Rise = MoodFraction(T * (0.15f + 0.06f * Phase) + Phase);
			Pos.X += 26.f * MoodWave(T, 0.26f, Phase * 2.3f);
			Pos.Y += 20.f * MoodWave(T, 0.21f, Phase * 1.7f + 0.25f);
			Pos.Z = 12.f + (Spread + 58.f) * Rise;
			const float Flicker = bReduceFlash ? 0.92f : 0.72f + 0.28f * MoodWave(T, 0.95f, Phase * 4.f);
			Scale = FVector(Mood.MoteSize * (1.15f - 0.45f * Rise) * Flicker);
			break;
		}
		case WS2ArenaAtmosphere::EMotif::LabSparks:
		{
			const float Step = FMath::FloorToFloat(T * 2.4f + Phase * 5.f);
			const float Drift = bReduceFlash ? 0.40f : 1.f;
			Pos.X += Reach * 0.55f * Drift * FMath::Sin(Step * 1.7f + Index * 2.1f);
			Pos.Y += Reach * 0.40f * Drift * FMath::Cos(Step * 2.3f + Index * 1.3f);
			Pos.Z = Mood.BaseHeight + Spread * (0.5f + 0.5f * FMath::Sin(Step * 1.1f + Index));
			const float Flicker = bReduceFlash ? 0.90f : 0.70f + 0.30f * FMath::Abs(FMath::Sin(Step * 2.7f + Index));
			Scale = FVector(Mood.MoteSize * 1.15f * Flicker);
			Rot.Yaw = Step * 45.f;
			break;
		}
		case WS2ArenaAtmosphere::EMotif::RiverMist:
			Pos.X += Reach * 0.85f * MoodWave(T, 0.028f, Phase);
			Pos.Y += Reach * 0.55f * MoodWave(T, 0.022f, Phase + 0.42f);
			Pos.Z = Mood.BaseHeight + Spread * 0.35f * MoodWave(T, 0.050f, Phase * 0.8f);
			Scale = FVector(Mood.MoteSize * 1.85f, Mood.MoteSize * 0.80f, Mood.MoteSize * 0.32f)
				* (0.85f + 0.25f * MoodWave(T, 0.052f, Phase * 1.3f));
			Rot.Yaw = (Phase - 0.5f) * 40.f;
			break;
		case WS2ArenaAtmosphere::EMotif::EveningGold:
			Pos.X += Reach * 0.45f * MoodWave(T, 0.055f, Phase);
			Pos.Y += Reach * 0.40f * MoodWave(T, 0.047f, Phase + 0.37f);
			Pos.Z = Mood.BaseHeight + Spread * 0.45f * MoodWave(T, 0.061f, Phase * 1.9f);
			Scale = FVector(Mood.MoteSize * (bReduceFlash ? 0.88f
				: 0.42f + 0.58f * FMath::Max(0.f, MoodWave(T, 0.105f, Phase))));
			break;
		case WS2ArenaAtmosphere::EMotif::SummitPetals:
		default:
		{
			const float Fall = MoodFraction(T * (0.055f + 0.035f * Phase) + Phase);
			Pos.X += Reach * 0.55f * MoodWave(T, 0.060f, Phase) + 84.f * (Fall - 0.5f) * Tilt;
			Pos.Y += Reach * 0.30f * MoodWave(T, 0.045f, Phase + 0.35f) - 52.f * (Fall - 0.5f);
			Pos.Z = Mood.BaseHeight + 42.f - Spread * 1.5f * Fall;
			Scale = FVector(Mood.MoteSize * 1.35f, Mood.MoteSize * 0.78f, Mood.MoteSize * 0.26f);
			Rot.Yaw = static_cast<float>(FMath::RadiansToDegrees(T * (0.45f + 0.3f * Tilt) + Phase * MoodTwoPi));
			Rot.Pitch = 18.f * MoodWave(T, 0.12f, Phase);
			break;
		}
		}
		MoodTransforms[Index] = FTransform(Rot, Pos, Scale);
	}
	MoodMotes->BatchUpdateInstancesTransforms(0, MoodTransforms, false, true);
}
