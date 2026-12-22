#pragma once

#include "CoreMinimal.h"

/**
 * One shared table for the eight named bosses. Each boss gets its own arrival
 * name, floor emblem, accent colour, movement pattern and body gait. The table
 * changes presentation only: health, speed, timings and damage stay in
 * Content/Data/bosses.json and are never edited here.
 */
namespace WS2BossSignatures
{
	enum class EMotion : uint8
	{
		Stomp,
		Slither,
		KettleSway,
		GlitchStep,
		RailJink,
		ChoirOrbit,
		SteamSurge,
		Procession,
		Count
	};

	enum class EEmblem : uint8
	{
		CrownGate,
		Coil,
		Cauldron,
		DataLattice,
		RailTies,
		ChoirArcs,
		Geyser,
		BellTower,
		Count
	};

	struct FSignature
	{
		const TCHAR* Id = TEXT("");
		const TCHAR* Name = TEXT("");
		const TCHAR* CueName = TEXT("");
		const TCHAR* EmblemName = TEXT("");
		EMotion Motion = EMotion::Stomp;
		EEmblem Emblem = EEmblem::CrownGate;
		uint8 CueSlot = 0;
		FLinearColor Accent = FLinearColor::White;
		/** Lateral share of the steered chase direction (0 keeps a straight chase). */
		float Lateral = 0.f;
		/** Sine cycles per second for the lateral wave. */
		float Frequency = 1.f;
		float Phase = 0.f;
		/** Constant tangential share for orbiting patterns. */
		float Bias = 0.f;
		/** >1 broadens the wave flanks; high values snap between sides (glitch/rail). */
		float Sharpness = 1.f;
		float IntroSeconds = 1.8f;
		float PhaseSeconds = 1.5f;
		// Body gait; angles in degrees, heights in world units.
		float BreatheHz = 0.30f;
		float StepHz = 0.60f;
		float BobAmp = 5.5f;
		float StepDrop = 3.0f;
		float SquashAmp = 0.030f;
		float RollAmp = 2.2f;
		float PitchAmp = 2.6f;
		float WindupPitch = 9.0f;
		float StepLift = 4.0f;
		float StepLean = 3.0f;
		float SwayYawAmp = 4.0f;
		float SwayYawHz = 0.50f;
		float SpinDegPerSec = 12.f;
		/** 0 keeps the spin continuous; >0 turns it into a stepped scan. */
		float SpinStepDeg = 0.f;
		float EmblemScale = 1.55f;
		float EmblemSpinDegPerSec = 8.f;
		float PulseScale = 0.08f;
		float PulseLift = 8.f;
	};

	inline constexpr int32 SignatureCount = 8;

	WS2CORE_API const FSignature& At(int32 SignatureIndex);
	WS2CORE_API const FSignature* FindById(const FString& BossId);
	/** Resolves the boss definition index from the loaded database. */
	WS2CORE_API const FSignature* ForBossIndex(int32 BossDefIndex);
	/** Stable fallback for callers that only have an index without a loaded database. */
	template <typename BossDefArray>
	const FSignature* ForBossDefIndex(int32 BossDefIndex, const BossDefArray& Bosses)
	{
		if (!Bosses.IsValidIndex(BossDefIndex))
		{
			return nullptr;
		}
		return FindById(Bosses[BossDefIndex].Id);
	}

	/** Signed lateral share at simulation time; deterministic and engine-neutral. */
	WS2CORE_API float LateralAt(const FSignature& Signature, double Time);
	/** Unit chase vector with the signature's lateral shape; magnitude is always 1. */
	WS2CORE_API FVector2D MoveDirection(const FSignature& Signature, const FVector2D& ChaseDir, double Time,
		float LateralScale = 1.f);
	WS2CORE_API bool Validate(FString* OutError = nullptr);
}
