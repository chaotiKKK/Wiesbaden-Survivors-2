#include "WS2BossSignatures.h"

#include "WS2Data.h"
#include "WS2GroundMarkers.h"

namespace WS2BossSignatures
{
	namespace
	{
		const FSignature Signatures[SignatureCount] = {
			// 0 Kurhaus: heavy, wide city colossus. Slow breathing, hard double stomp,
			// short shoulder surges while closing.
			{
				TEXT("kurhaus"), TEXT("Koloss-Tritt"), TEXT("boss_sig_kurhaus"), TEXT("Kronentor"),
				EMotion::Stomp, EEmblem::CrownGate, 0,
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::BossSigKurhaus),
				0.18f, 4.4f, 0.f, 0.f, 3.2f, 2.1f, 1.6f,
				0.24f, 0.72f, 7.0f, 4.6f, 0.034f, 3.2f, 3.4f, 12.f, 5.2f, 4.2f, 2.6f, 0.34f, 8.f, 0.f,
				1.62f, 4.f, 0.10f, 10.f
			},
			// 1 Nerobahn: coil slug. Wide serpentine weave with a slight spiral bias.
			{
				TEXT("nerobahn"), TEXT("Wurmlauf"), TEXT("boss_sig_nerobahn"), TEXT("Windung"),
				EMotion::Slither, EEmblem::Coil, 1,
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::BossSigNerobahn),
				0.52f, 2.35f, 0.35f, 0.16f, 1.f, 1.9f, 1.45f,
				0.36f, 0.95f, 5.0f, 2.2f, 0.030f, 4.4f, 2.2f, 10.f, 3.4f, 4.0f, 7.0f, 0.46f, 21.f, 0.f,
				1.48f, 14.f, 0.08f, 8.f
			},
			// 2 Kochbrunnen: kettle walker. Slow, boiling sway with a soft squat pulse.
			{
				TEXT("kochbrunnen"), TEXT("Kesselgang"), TEXT("boss_sig_kochbrunnen"), TEXT("Kesselkranz"),
				EMotion::KettleSway, EEmblem::Cauldron, 2,
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::BossSigKochbrunnen),
				0.30f, 1.05f, 1.20f, 0.f, 1.35f, 2.0f, 1.6f,
				0.28f, 0.52f, 8.5f, 4.0f, 0.044f, 2.8f, 2.0f, 8.5f, 5.8f, 3.6f, 5.0f, 0.30f, 6.f, 0.f,
				1.50f, -5.f, 0.07f, 7.f
			},
			// 3 Rogueki: data construct. Stepped glitch strafe and stepped body scan.
			{
				TEXT("rogueki"), TEXT("Daten-Slip"), TEXT("boss_sig_rogueki"), TEXT("Datenraster"),
				EMotion::GlitchStep, EEmblem::DataLattice, 3,
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::BossSigRogueki),
				0.44f, 5.8f, 0.6f, 0.18f, 11.f, 1.6f, 1.25f,
				0.52f, 1.30f, 4.2f, 0.6f, 0.024f, 4.8f, 1.6f, 7.0f, 1.4f, 5.5f, 9.0f, 0.60f, 36.f, 18.f,
				1.34f, 26.f, 0.06f, 5.f
			},
			// 4 Bergbahn: rail beast. Snaps onto alternating rails with a metallic lean.
			{
				TEXT("bergbahn"), TEXT("Schienenfahrt"), TEXT("boss_sig_bergbahn"), TEXT("Schienenpaar"),
				EMotion::RailJink, EEmblem::RailTies, 4,
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::BossSigBergbahn),
				0.50f, 1.30f, 0.25f, 0.f, 16.f, 2.2f, 1.7f,
				0.22f, 0.80f, 6.0f, 4.2f, 0.026f, 2.4f, 3.0f, 11.f, 4.6f, 4.8f, 3.2f, 0.28f, 5.f, 0.f,
				1.68f, 7.f, 0.09f, 9.f
			},
			// 5 Sirenkollektiv: choir orbit. Wide circling weave around the target.
			{
				TEXT("sirenkollektiv"), TEXT("Chor-Kreisen"), TEXT("boss_sig_sirenkollektiv"), TEXT("Chorbogen"),
				EMotion::ChoirOrbit, EEmblem::ChoirArcs, 5,
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::BossSigSirenkollektiv),
				0.62f, 1.55f, 0.0f, 0.58f, 1.f, 1.9f, 1.45f,
				0.40f, 1.10f, 6.5f, 4.8f, 0.038f, 3.6f, 1.8f, 9.0f, 3.0f, 5.4f, 11.f, 0.44f, 16.f, 0.f,
				1.56f, 16.f, 0.11f, 9.f
			},
			// 6 Thermalquelle: geyser. Short pressure surges with a sharp wobble burst.
			{
				TEXT("thermalquelle"), TEXT("Dampfstoß"), TEXT("boss_sig_thermalquelle"), TEXT("Geysirstern"),
				EMotion::SteamSurge, EEmblem::Geyser, 6,
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::BossSigThermalquelle),
				0.26f, 3.45f, 0.70f, 0.f, 2.8f, 1.7f, 1.3f,
				0.34f, 1.55f, 5.5f, 1.8f, 0.036f, 3.0f, 2.4f, 8.0f, 6.8f, 3.8f, 7.5f, 0.38f, 11.f, 0.f,
				1.44f, 12.f, 0.10f, 11.f
			},
			// 7 Marktturm: bell tower. Stately pendulum procession and a slow tower scan.
			{
				TEXT("marktturm"), TEXT("Glocken-Prozession"), TEXT("boss_sig_marktturm"), TEXT("Turmglocke"),
				EMotion::Procession, EEmblem::BellTower, 7,
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::BossSigMarktturm),
				0.22f, 0.72f, 1.80f, 0.f, 1.f, 2.3f, 1.75f,
				0.20f, 0.46f, 6.8f, 3.4f, 0.030f, 2.0f, 2.8f, 11.5f, 4.0f, 2.8f, 2.4f, 0.24f, 4.f, 0.f,
				1.60f, 3.f, 0.09f, 9.f
			}
		};

	}

	const FSignature& At(int32 SignatureIndex)
	{
		const int32 Index = FMath::Clamp(SignatureIndex, 0, SignatureCount - 1);
		return Signatures[Index];
	}

	const FSignature* FindById(const FString& BossId)
	{
		for (const FSignature& Signature : Signatures)
		{
			if (BossId == Signature.Id)
			{
				return &Signature;
			}
		}
		return nullptr;
	}

	const FSignature* ForBossIndex(int32 BossDefIndex)
	{
		const TArray<WS2::FBossDef>& Bosses = WS2::FDatabase::Get().Bosses;
		return ForBossDefIndex(BossDefIndex, Bosses);
	}

	float LateralAt(const FSignature& Signature, double Time)
	{
		const float Angle = static_cast<float>(Time) * 2.f * PI * Signature.Frequency + Signature.Phase;
		float Wave = FMath::Sin(Angle);
		if (Signature.Sharpness > 1.f)
		{
			Wave = FMath::Clamp(Wave * Signature.Sharpness, -1.f, 1.f);
		}
		return Signature.Bias + Signature.Lateral * Wave;
	}

	FVector2D MoveDirection(const FSignature& Signature, const FVector2D& ChaseDir, double Time, float LateralScale)
	{
		if (ChaseDir.IsNearlyZero())
		{
			return FVector2D::ZeroVector;
		}
		const FVector2D Chase = ChaseDir.GetSafeNormal();
		const FVector2D Tangent(-Chase.Y, Chase.X);
		const FVector2D Steered = Chase + Tangent * (LateralAt(Signature, Time) * LateralScale);
		return Steered.IsNearlyZero() ? Chase : Steered.GetSafeNormal();
	}

	bool Validate(FString* OutError)
	{
		auto Fail = [OutError](const FString& Message)
		{
			if (OutError)
			{
				*OutError = Message;
			}
			return false;
		};
		TSet<FString> Ids;
		TSet<FString> Names;
		TSet<FString> Cues;
		TSet<FString> Emblems;
		TSet<int32> Slots;
		TSet<int32> Colors;
		TSet<uint8> MotionSet;
		TSet<uint8> EmblemSet;
		for (int32 Index = 0; Index < SignatureCount; ++Index)
		{
			const FSignature& Signature = Signatures[Index];
			const FString Id(Signature.Id);
			const FString Name(Signature.Name);
			const FString Cue(Signature.CueName);
			const FString Emblem(Signature.EmblemName);
			if (Id.IsEmpty() || Name.IsEmpty() || Cue.IsEmpty() || Emblem.IsEmpty())
			{
				return Fail(FString::Printf(TEXT("Signature %d has an empty field"), Index));
			}
			if (Ids.Contains(Id)) { return Fail(FString::Printf(TEXT("Duplicate signature id %s"), *Id)); }
			if (Names.Contains(Name)) { return Fail(FString::Printf(TEXT("Duplicate signature name %s"), *Name)); }
			if (Cues.Contains(Cue)) { return Fail(FString::Printf(TEXT("Duplicate signature cue %s"), *Cue)); }
			if (Emblems.Contains(Emblem)) { return Fail(FString::Printf(TEXT("Duplicate signature emblem %s"), *Emblem)); }
			if (Slots.Contains(Signature.CueSlot) || Signature.CueSlot >= SignatureCount)
			{
				return Fail(FString::Printf(TEXT("Signature %s has an invalid cue slot"), *Id));
			}
			const int32 ColorKey = (FMath::RoundToInt(Signature.Accent.R * 255.f) << 16)
				| (FMath::RoundToInt(Signature.Accent.G * 255.f) << 8)
				| FMath::RoundToInt(Signature.Accent.B * 255.f);
			if (Colors.Contains(ColorKey))
			{
				return Fail(FString::Printf(TEXT("Signature %s reuses an accent colour"), *Id));
			}
			if (!(Signature.IntroSeconds > 0.5f && Signature.PhaseSeconds > 0.5f))
			{
				return Fail(FString::Printf(TEXT("Signature %s has an invalid cue duration"), *Id));
			}
			if (!(Signature.Lateral > 0.f && Signature.Frequency > 0.f && Signature.SpinDegPerSec > 0.f))
			{
				return Fail(FString::Printf(TEXT("Signature %s has invalid motion values"), *Id));
			}
			if (Signature.Motion == EMotion::Count || Signature.Emblem == EEmblem::Count)
			{
				return Fail(FString::Printf(TEXT("Signature %s has no motion or emblem"), *Id));
			}
			if (MotionSet.Contains(static_cast<uint8>(Signature.Motion)) || EmblemSet.Contains(static_cast<uint8>(Signature.Emblem)))
			{
				return Fail(FString::Printf(TEXT("Signature %s reuses a motion or emblem"), *Id));
			}
			MotionSet.Add(static_cast<uint8>(Signature.Motion));
			EmblemSet.Add(static_cast<uint8>(Signature.Emblem));
			Ids.Add(Id);
			Names.Add(Name);
			Cues.Add(Cue);
			Emblems.Add(Emblem);
			Slots.Add(Signature.CueSlot);
			Colors.Add(ColorKey);
		}

		const TArray<WS2::FBossDef>& Bosses = WS2::FDatabase::Get().Bosses;
		if (Bosses.Num() != SignatureCount)
		{
			return Fail(FString::Printf(TEXT("Database has %d bosses, signature table has %d"), Bosses.Num(), SignatureCount));
		}
		for (int32 Index = 0; Index < Bosses.Num(); ++Index)
		{
			const FSignature* Signature = ForBossIndex(Index);
			if (!Signature)
			{
				return Fail(FString::Printf(TEXT("Boss %s has no signature"), *Bosses[Index].Id));
			}
			if (&At(Signature->CueSlot) != Signature)
			{
				return Fail(FString::Printf(TEXT("Boss %s signature slot is out of order"), *Bosses[Index].Id));
			}
		}
		if (OutError)
		{
			OutError->Reset();
		}
		return true;
	}
}
