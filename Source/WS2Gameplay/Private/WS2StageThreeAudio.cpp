#include "WS2StageThreeAudio.h"
#include "WS2ProofCompat.h"

#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2Crowd.h"
#include "WS2EnemyMeleeTypes.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponComponent.h"
#include "WS2StageThreeMotion.h"
#include "WS2StageThreeProofView.h"

namespace
{
	constexpr double Stage3TwoPi = 6.28318530717958647692;
	constexpr int32 Stage3LoopSeconds = UWS2AtmosphereWave::LoopSeconds;
	static_assert(UWS2AtmosphereWave::SampleRateHz == WS2StageThreeAudio::SampleRate, TEXT("ambience rate mismatch"));

	float Stage3Noise(uint32 Seed, int32 Index)
	{
		uint32 X = Seed + static_cast<uint32>(Index) * 747796405u + 2891336453u;
		X = ((X >> ((X >> 28) + 4u)) ^ X) * 277803737u;
		X = (X >> 22) ^ X;
		return static_cast<float>(X & 0xffffu) / 32767.5f - 1.f;
	}

	float Stage3Attack(float T, float Attack)
	{
		return Attack <= 0.f ? 1.f : FMath::Clamp(T / Attack, 0.f, 1.f);
	}

	float Stage3Bell(float Cycles, float Decay, float T)
	{
		const float Envelope = (1.f - FMath::Exp(-T * 90.f)) * FMath::Exp(-T * Decay);
		return FMath::Sin(static_cast<float>(Stage3TwoPi) * Cycles * T) * Envelope;
	}

	void Stage3GenerateFootstep(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.150f + 0.015f * Variation;
		const float Base = 104.f + (Variation == 1 ? 12.f : Variation == 2 ? -8.f : 0.f);
		const uint32 Seed = 4101u + Variation * 97u;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		float LowNoise = 0.f;
		float SlowNoise = 0.f;
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			const float N = Stage3Noise(Seed, Index);
			LowNoise += (N - LowNoise) * 0.24f;
			SlowNoise += (N - SlowNoise) * 0.08f;
			const float U = T / Duration;
			const float Thump = FMath::Sin(static_cast<float>(Stage3TwoPi) * (Base * T - Base * 0.45f * T * T / Duration))
				* FMath::Exp(-T * 25.f);
			const float Grit = (LowNoise - SlowNoise) * 0.9f * FMath::Exp(-T * 38.f);
			const float Click = N * FMath::Exp(-T * 170.f) * 0.26f;
			const float Sample = (Thump * 0.78f + LowNoise * 0.45f + Grit * 0.34f + Click)
				* Stage3Attack(T, 0.002f) * FMath::Pow(FMath::Max(0.f, 1.f - U), 0.55f) * 0.86f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	void Stage3GenerateStride(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.145f + 0.024f * Variation;
		const uint32 Seed = 5303u + Variation * 131u;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		float Low = 0.f;
		float Slow = 0.f;
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			const float U = T / Duration;
			const float N = Stage3Noise(Seed, Index);
			Low += (N - Low) * 0.38f;
			Slow += (N - Slow) * 0.12f;
			const float Band = Low - Slow;
			const float Cloth = FMath::Sin(static_cast<float>(Stage3TwoPi) * (176.f + Variation * 24.f) * T) * 0.12f;
			const float Envelope = FMath::Pow(FMath::Max(0.f, FMath::Sin(PI * U)), 1.15f);
			const float Sample = (Band * 1.05f + (N - Low) * 0.25f + Cloth) * Envelope * 0.62f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	void Stage3GenerateGear(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.23f + 0.015f * Variation;
		const uint32 Seed = 6607u + Variation * 149u;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		const float Offsets[] = { 0.010f + 0.006f * Variation, 0.064f + 0.009f * Variation, 0.122f + 0.012f * Variation };
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			float Mixed = 0.f;
			for (int32 Click = 0; Click < 3; ++Click)
			{
				const float Tau = T - Offsets[Click];
				if (Tau < 0.f)
				{
					continue;
				}
				const float Freq = (1520.f + Click * 470.f + Variation * 190.f) * (Click == 2 ? 1.08f : 1.f);
				const float Envelope = FMath::Exp(-Tau * (88.f + Click * 16.f));
				const float Tone = FMath::Sin(static_cast<float>(Stage3TwoPi) * Freq * Tau)
					+ 0.38f * FMath::Sin(static_cast<float>(Stage3TwoPi) * Freq * 2.31f * Tau);
				const float Tick = Stage3Noise(Seed + Click * 31u, FMath::RoundToInt(Tau * WS2StageThreeAudio::SampleRate))
					* FMath::Exp(-Tau * 230.f) * 0.55f;
				Mixed += (Tone * 0.42f + Tick) * Envelope;
			}
			const float Clunk = FMath::Sin(static_cast<float>(Stage3TwoPi) * 236.f * T) * FMath::Exp(-T * 48.f) * 0.30f;
			const float Sample = (Mixed + Clunk) * Stage3Attack(T, 0.0015f) * 0.55f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	void Stage3GenerateDash(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.275f + 0.032f * Variation;
		const uint32 Seed = 7907u + Variation * 163u;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		float Fast = 0.f;
		float Slow = 0.f;
		const float StartF = 168.f + 18.f * Variation;
		const float EndF = 520.f - 34.f * Variation;
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			const float U = T / Duration;
			const float N = Stage3Noise(Seed, Index);
			const float FastAlpha = FMath::Lerp(0.07f, 0.46f, U);
			Fast += (N - Fast) * FastAlpha;
			Slow += (N - Slow) * 0.045f;
			const float Band = (Fast - Slow) * 1.75f;
			const float Sweep = FMath::Sin(static_cast<float>(Stage3TwoPi) * (StartF * T + (EndF - StartF) * T * T / (2.f * Duration)));
			const float Envelope = FMath::Pow(FMath::Max(0.f, FMath::Sin(PI * U)), 1.25f);
			const float Sample = (Band + Sweep * 0.24f) * Envelope * 0.66f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	void Stage3GeneratePlayerHit(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.250f + 0.032f * Variation;
		const float Pitch = 0.93f + 0.07f * Variation;
		const uint32 Seed = 9203u + Variation * 181u;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		float Low = 0.f;
		float Slow = 0.f;
		float Phase = 0.f;
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			const float U = T / Duration;
			const float Freq = (106.f * Pitch) * FMath::Exp(-T * 7.5f) + 42.f;
			Phase += static_cast<float>(Stage3TwoPi) * Freq / WS2StageThreeAudio::SampleRate;
			const float N = Stage3Noise(Seed, Index);
			Low += (N - Low) * 0.25f;
			Slow += (N - Slow) * 0.06f;
			const float Thump = FMath::Sin(Phase) * FMath::Exp(-T * 15.f);
			const float Crunch = FMath::Sin(static_cast<float>(Stage3TwoPi) * 213.f * Pitch * T) * FMath::Exp(-T * 42.f) * 0.36f;
			const float Burst = (Low * 0.55f + (Low - Slow) * 0.35f) * FMath::Exp(-T * 28.f);
			const float Crack = N * FMath::Exp(-T * 210.f) * 0.32f;
			const float Sample = (Thump * 0.82f + Crunch + Burst + Crack) * Stage3Attack(T, 0.0015f)
				* FMath::Pow(FMath::Max(0.f, 1.f - U), 0.55f) * 0.82f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	void Stage3GenerateWeaponRaise(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.190f + 0.022f * Variation;
		const float Pitch = 0.94f + 0.08f * Variation;
		const uint32 Seed = 10501u + Variation * 197u;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			const float U = T / Duration;
			const float ServoFreq = (350.f + 540.f * WS2StageThree::Smooth01(T / 0.10f) - 160.f * WS2StageThree::Smooth01((T - 0.115f) / 0.06f)) * Pitch;
			const float Servo = FMath::Sin(static_cast<float>(Stage3TwoPi) * ServoFreq * T) * 0.30f
				* FMath::Pow(FMath::Max(0.f, 1.f - U), 0.7f) * Stage3Attack(T, 0.012f);
			float Clicks = 0.f;
			const float ClickTimes[] = { 0.018f, 0.104f + 0.012f * Variation };
			for (int32 Click = 0; Click < 2; ++Click)
			{
				const float Tau = T - ClickTimes[Click];
				if (Tau < 0.f) { continue; }
				const float Ping = FMath::Sin(static_cast<float>(Stage3TwoPi) * (2160.f + Click * 380.f) * Pitch * Tau)
					* FMath::Exp(-Tau * 125.f);
				const float Tick = Stage3Noise(Seed + Click * 43u, FMath::RoundToInt(Tau * WS2StageThreeAudio::SampleRate))
					* FMath::Exp(-Tau * 240.f);
				Clicks += (Ping * 0.44f + Tick * 0.38f);
			}
			const float Low = FMath::Sin(static_cast<float>(Stage3TwoPi) * 162.f * T) * FMath::Exp(-T * 26.f) * 0.18f;
			const float Sample = (Servo + Clicks + Low) * 0.64f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	void Stage3GenerateWeaponAction(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.108f + 0.012f * Variation;
		const float Pitch = 0.93f + 0.09f * Variation;
		const uint32 Seed = 11807u + Variation * 211u;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			const float N = Stage3Noise(Seed, Index);
			const float Clack = FMath::Sin(static_cast<float>(Stage3TwoPi) * 1420.f * Pitch * T) * FMath::Exp(-T * 86.f);
			const float Ring = FMath::Sin(static_cast<float>(Stage3TwoPi) * 2280.f * Pitch * T) * FMath::Exp(-T * 128.f) * 0.55f;
			const float Body = FMath::Sin(static_cast<float>(Stage3TwoPi) * 334.f * T) * FMath::Exp(-T * 58.f) * 0.55f;
			const float Transient = N * FMath::Exp(-T * 200.f) * 0.72f;
			const float Sample = (Clack * 0.42f + Ring * 0.28f + Body * 0.30f + Transient * 0.42f)
				* Stage3Attack(T, 0.0008f) * 0.72f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	void Stage3GenerateEnemyChitter(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.29f + 0.042f * Variation;
		const float Pitch = 0.88f + 0.12f * Variation;
		const float Rate = 10.5f + 2.4f * Variation;
		const uint32 Seed = 13109u + Variation * 223u;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		float Breath = 0.f;
		float Phase = 0.f;
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			const float U = T / Duration;
			const float Freq = (132.f * Pitch) * (1.f - 0.22f * U);
			Phase += static_cast<float>(Stage3TwoPi) * Freq / WS2StageThreeAudio::SampleRate;
			const float N = Stage3Noise(Seed, Index);
			Breath += (N - Breath) * 0.18f;
			const float Growl = FMath::Sin(Phase + 1.6f * FMath::Sin(Phase * 0.5f)) * 0.52f;
			const float Formant = FMath::Sin(static_cast<float>(Stage3TwoPi) * 418.f * Pitch * T + 0.9f * FMath::Sin(static_cast<float>(Stage3TwoPi) * 27.f * T)) * 0.34f
				+ FMath::Sin(static_cast<float>(Stage3TwoPi) * 763.f * Pitch * T) * 0.20f;
			const float GateWave = 0.5f + 0.5f * FMath::Sin(static_cast<float>(Stage3TwoPi) * Rate * T - 1.2f);
			const float Gate = FMath::Pow(FMath::Max(0.f, GateWave), 1.6f);
			const float Envelope = Stage3Attack(T, 0.012f) * FMath::Pow(FMath::Max(0.f, 1.f - U), 1.1f);
			const float Sample = (Growl + Formant + Breath * 0.46f) * (0.34f + 0.66f * Gate) * Envelope * 0.78f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	void Stage3GenerateEnemySwing(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.195f + 0.026f * Variation;
		const uint32 Seed = 14411u + Variation * 239u;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		float Fast = 0.f;
		float Slow = 0.f;
		const float StartF = 132.f + 14.f * Variation;
		const float EndF = 236.f + 18.f * Variation;
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			const float U = T / Duration;
			const float N = Stage3Noise(Seed, Index);
			const float Alpha = FMath::Lerp(0.09f, 0.34f, U);
			Fast += (N - Fast) * Alpha;
			Slow += (N - Slow) * 0.05f;
			const float Band = (Fast - Slow) * 1.55f;
			const float Sweep = FMath::Sin(static_cast<float>(Stage3TwoPi) * (StartF * T + (EndF - StartF) * T * T / (2.f * Duration)));
			const float Envelope = FMath::Pow(FMath::Max(0.f, FMath::Sin(PI * U)), 1.55f);
			const float Sample = (Band + Sweep * 0.34f) * Envelope * 0.68f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	void Stage3GenerateWaveClear(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.50f + 0.035f * Variation;
		const float BasePitch = Variation == 1 ? 1.06f : Variation == 2 ? 0.94f : 1.f;
		const float Notes[] = { 523.25f, 659.25f, 783.99f };
		const float Starts[] = { 0.0f, 0.105f, 0.205f };
		const uint32 Seed = 15713u + Variation * 251u;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		float AirFast = 0.f;
		float AirSlow = 0.f;
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			const float U = T / Duration;
			float Chime = 0.f;
			for (int32 Note = 0; Note < 3; ++Note)
			{
				const float Tau = T - Starts[Note];
				if (Tau < 0.f) { continue; }
				const float Freq = Notes[Note] * BasePitch;
				Chime += (Stage3Bell(Freq, 7.5f, Tau) + 0.34f * Stage3Bell(Freq * 2.f, 10.f, Tau)
					+ 0.16f * Stage3Bell(Freq * 3.01f, 14.f, Tau)) * (0.52f - Note * 0.05f);
			}
			const float N = Stage3Noise(Seed, Index);
			AirFast += (N - AirFast) * 0.22f;
			AirSlow += (N - AirSlow) * 0.04f;
			const float Air = (AirFast - AirSlow) * FMath::Pow(FMath::Max(0.f, FMath::Sin(PI * U)), 1.4f) * 0.24f;
			const float Sample = (Chime * 0.56f + Air) * FMath::Pow(FMath::Max(0.f, 1.f - U * 0.92f), 0.6f) * 0.78f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	void Stage3GenerateHeartbeat(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.36f + 0.022f * Variation;
		const float Pitch = 0.94f + 0.07f * Variation;
		const float Gap = 0.135f + 0.010f * Variation;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		float BeatPhases[2] = { 0.f, 0.f };
		const float Beats[] = { 0.f, Gap };
		const float Gains[] = { 0.86f, 0.64f };
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			float Mixed = 0.f;
			for (int32 Beat = 0; Beat < 2; ++Beat)
			{
				const float Tau = T - Beats[Beat];
				if (Tau < 0.f || Tau > 0.22f)
				{
					continue;
				}
				const float Freq = (68.f * Pitch) * FMath::Exp(-Tau * 11.f) + 40.f;
				BeatPhases[Beat] += static_cast<float>(Stage3TwoPi) * Freq / WS2StageThreeAudio::SampleRate;
				const float Thump = FMath::Sin(BeatPhases[Beat]) * FMath::Exp(-Tau * 19.f) * Stage3Attack(Tau, 0.005f);
				Mixed += Thump * Gains[Beat] * (Beat == 0 ? 1.f : 0.5f);
			}
			const float Air = FMath::Sin(static_cast<float>(Stage3TwoPi) * 52.f * T) * 0.12f * FMath::Exp(-T * 5.f);
			const float Sample = (Mixed * 0.92f + Air) * 0.86f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	void Stage3GenerateTimerTick(int32 Variation, TArray<int16>& Out)
	{
		const float Duration = 0.084f + 0.010f * Variation;
		const float Pitch = 0.92f + 0.09f * Variation;
		const uint32 Seed = 18317u + Variation * 277u;
		const int32 Samples = FMath::RoundToInt(Duration * WS2StageThreeAudio::SampleRate);
		Out.SetNumUninitialized(Samples);
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float T = Index / static_cast<float>(WS2StageThreeAudio::SampleRate);
			const float Ping = FMath::Sin(static_cast<float>(Stage3TwoPi) * 1090.f * Pitch * T) * FMath::Exp(-T * 92.f);
			const float Overtone = FMath::Sin(static_cast<float>(Stage3TwoPi) * 1650.f * Pitch * T) * FMath::Exp(-T * 130.f) * 0.42f;
			const float Click = Stage3Noise(Seed, Index) * FMath::Exp(-T * 240.f) * 0.34f;
			const float Sample = (Ping * 0.48f + Overtone + Click) * Stage3Attack(T, 0.0008f) * 0.62f;
			Out[Index] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Sample * 32767.f), -32767, 32767));
		}
	}

	// All partial and modulation frequencies are integer cycles per loop (or
	// integer Hz over the eight-second loop), so the bed wraps without a click.
	void RenderStage3Ambience(int32 FrameIndex, float Combat, float Boss, float Interior, int16& OutLeft, int16& OutRight)
	{
		const int32 Wrapped = ((FrameIndex % UWS2AtmosphereWave::LoopFrames) + UWS2AtmosphereWave::LoopFrames)
			% UWS2AtmosphereWave::LoopFrames;
		const double Time = Wrapped / static_cast<double>(UWS2AtmosphereWave::SampleRateHz);
		const float C = FMath::Clamp(Combat, 0.f, 1.f);
		const float B = FMath::Clamp(Boss, 0.f, 1.f);
		const float I = FMath::Clamp(Interior, 0.f, 1.f);

		static const double WindFreq[] = { 47.0, 83.0, 131.0, 197.0, 281.0, 397.0, 541.0 };
		static const double WindAmp[] = { 0.50, 0.40, 0.34, 0.26, 0.20, 0.14, 0.09 };
		static const double WindLfo[] = { 1.0, 2.0, 1.0, 3.0, 2.0, 4.0, 3.0 };
		static const double WindPhase[] = { 0.11, 0.37, 0.73, 0.19, 0.57, 0.83, 0.29 };
		double WindL = 0.0;
		double WindR = 0.0;
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(WindFreq); ++Index)
		{
			const double Mod = 0.55 + 0.45 * FMath::Sin(Stage3TwoPi * (WindLfo[Index] * Time / Stage3LoopSeconds + WindPhase[Index] * 1.7));
			WindL += WindAmp[Index] * Mod * FMath::Sin(Stage3TwoPi * (WindFreq[Index] * Time + WindPhase[Index]));
			WindR += WindAmp[Index] * Mod * FMath::Sin(Stage3TwoPi * (WindFreq[Index] * Time + WindPhase[Index] + 0.19));
		}
		const double Gust = 0.78 + 0.22 * FMath::Sin(Stage3TwoPi * (Time / Stage3LoopSeconds + 0.07));
		const double WindGain = 0.118 * (1.0 - 0.55 * I) * Gust;

		static const double WaterFreq[] = { 811.0, 977.0, 1153.0, 1327.0, 1601.0, 1877.0 };
		static const double WaterAmp[] = { 0.40, 0.32, 0.27, 0.22, 0.16, 0.11 };
		static const double WaterLfo[] = { 11.0, 13.0, 17.0, 19.0, 23.0, 29.0 };
		static const double WaterPhase[] = { 0.23, 0.51, 0.17, 0.79, 0.41, 0.63 };
		double WaterL = 0.0;
		double WaterR = 0.0;
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(WaterFreq); ++Index)
		{
			const double Phase = Stage3TwoPi * (WaterLfo[Index] * Time / Stage3LoopSeconds + WaterPhase[Index]);
			const double ModL = FMath::Square(0.5 + 0.5 * FMath::Sin(Phase));
			const double ModR = FMath::Square(0.5 + 0.5 * FMath::Sin(Phase + 1.1));
			WaterL += WaterAmp[Index] * ModL * FMath::Sin(Stage3TwoPi * (WaterFreq[Index] * Time + WaterPhase[Index]));
			WaterR += WaterAmp[Index] * ModR * FMath::Sin(Stage3TwoPi * (WaterFreq[Index] * Time + WaterPhase[Index] + 0.43));
		}
		const double WaterGain = 0.052 * (1.0 - 0.65 * I);

		const double HumL = FMath::Sin(Stage3TwoPi * 55.0 * Time) * 0.46
			+ FMath::Sin(Stage3TwoPi * 82.0 * Time + 0.4) * 0.28
			+ FMath::Sin(Stage3TwoPi * 110.0 * Time) * (0.20 + 0.12 * FMath::Sin(Stage3TwoPi * Time / Stage3LoopSeconds));
		const double HumR = FMath::Sin(Stage3TwoPi * 55.0 * Time + 0.25) * 0.46
			+ FMath::Sin(Stage3TwoPi * 82.0 * Time + 0.7) * 0.28
			+ FMath::Sin(Stage3TwoPi * 110.0 * Time + 0.15) * (0.20 + 0.12 * FMath::Sin(Stage3TwoPi * Time / Stage3LoopSeconds + 0.5));
		const double HumGain = 0.050 + 0.02 * I;

		const double Beat = FMath::Pow(FMath::Max(0.0, 0.5 + 0.5 * FMath::Cos(Stage3TwoPi * 2.0 * Time)), 3.0);
		const double OffBeat = FMath::Pow(FMath::Max(0.0, 0.5 + 0.5 * FMath::Cos(Stage3TwoPi * 2.0 * Time + PI)), 5.0);
		const double Drum = FMath::Sin(Stage3TwoPi * (57.0 * Time + 0.08 * FMath::Sin(Stage3TwoPi * 2.0 * Time))) * (0.55 * Beat + 0.28 * OffBeat);
		const double DroneL = FMath::Sin(Stage3TwoPi * 61.0 * Time) * (0.40 + 0.30 * FMath::Sin(Stage3TwoPi * 3.0 * Time / Stage3LoopSeconds))
			+ 0.36 * FMath::Sin(Stage3TwoPi * 73.0 * Time + 0.4 * FMath::Sin(Stage3TwoPi * 5.0 * Time / Stage3LoopSeconds))
			+ 0.16 * FMath::Sin(Stage3TwoPi * 151.0 * Time) * (0.5 + 0.5 * FMath::Sin(Stage3TwoPi * 7.0 * Time / Stage3LoopSeconds));
		const double DroneR = FMath::Sin(Stage3TwoPi * 61.0 * Time + 0.17) * (0.40 + 0.30 * FMath::Sin(Stage3TwoPi * 3.0 * Time / Stage3LoopSeconds + 0.6))
			+ 0.36 * FMath::Sin(Stage3TwoPi * 73.0 * Time + 0.55) * FMath::Cos(Stage3TwoPi * 5.0 * Time / Stage3LoopSeconds)
			+ 0.16 * FMath::Sin(Stage3TwoPi * 151.0 * Time + 0.6) * (0.5 - 0.5 * FMath::Sin(Stage3TwoPi * 7.0 * Time / Stage3LoopSeconds));
		const double CombatGain = C * 0.52;

		const double BossBeat = FMath::Pow(FMath::Max(0.0, 0.5 + 0.5 * FMath::Cos(Stage3TwoPi * 1.25 * Time)), 4.0);
		const double BossDroneL = FMath::Sin(Stage3TwoPi * 36.0 * Time + 0.5 * FMath::Sin(Stage3TwoPi * 2.0 * Time / Stage3LoopSeconds)) * 0.70
			+ FMath::Sin(Stage3TwoPi * 41.0 * Time) * 0.45 * (0.6 + 0.4 * FMath::Sin(Stage3TwoPi * 4.0 * Time / Stage3LoopSeconds))
			+ (FMath::Sin(Stage3TwoPi * 241.0 * Time) * 0.20 + FMath::Sin(Stage3TwoPi * 263.0 * Time + 0.9) * 0.18)
				* (0.6 + 0.4 * FMath::Sin(Stage3TwoPi * 6.0 * Time / Stage3LoopSeconds));
		const double BossDroneR = FMath::Sin(Stage3TwoPi * 36.0 * Time + 0.16 + 0.5 * FMath::Sin(Stage3TwoPi * 2.0 * Time / Stage3LoopSeconds)) * 0.70
			+ FMath::Sin(Stage3TwoPi * 41.0 * Time + 0.4) * 0.45 * (0.6 + 0.4 * FMath::Sin(Stage3TwoPi * 4.0 * Time / Stage3LoopSeconds + 0.8))
			+ (FMath::Sin(Stage3TwoPi * 241.0 * Time + 0.5) * 0.20 + FMath::Sin(Stage3TwoPi * 263.0 * Time + 1.2) * 0.18)
				* (0.6 + 0.4 * FMath::Cos(Stage3TwoPi * 6.0 * Time / Stage3LoopSeconds));
		const double BossPulse = FMath::Sin(Stage3TwoPi * 36.0 * Time) * BossBeat * 0.55;
		const double BossGain = B * 0.50;

		const double InteriorTone = I * 0.022 * FMath::Sin(Stage3TwoPi * 124.0 * Time);

		float Left = static_cast<float>(
			WindL * WindGain + WaterL * WaterGain + HumL * HumGain
			+ (Drum * 0.56 + DroneL * 0.24) * CombatGain
			+ (BossDroneL * 0.42 + BossPulse) * BossGain + InteriorTone);
		float Right = static_cast<float>(
			WindR * WindGain + WaterR * WaterGain + HumR * HumGain
			+ (Drum * 0.56 + DroneR * 0.24) * CombatGain
			+ (BossDroneR * 0.42 + FMath::Sin(Stage3TwoPi * 36.0 * Time + 0.12) * BossBeat * 0.55) * BossGain + InteriorTone);
		Left = FMath::Clamp(Left * 0.90f, -0.92f, 0.92f);
		Right = FMath::Clamp(Right * 0.90f, -0.92f, 0.92f);
		OutLeft = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Left * 32767.f), -32767, 32767));
		OutRight = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Right * 32767.f), -32767, 32767));
	}
}

const TCHAR* WS2StageThreeAudio::CueName(ECue Cue)
{
	switch (Cue)
	{
	case ECue::FootstepThud: return TEXT("footstep_thud");
	case ECue::StrideRustle: return TEXT("stride_rustle");
	case ECue::GearRattle: return TEXT("gear_rattle");
	case ECue::DashWhoosh: return TEXT("dash_whoosh");
	case ECue::PlayerHit: return TEXT("player_hit");
	case ECue::WeaponRaise: return TEXT("weapon_raise");
	case ECue::WeaponAction: return TEXT("weapon_action");
	case ECue::EnemyChitter: return TEXT("enemy_chitter");
	case ECue::EnemySwing: return TEXT("enemy_swing");
	case ECue::WaveClear: return TEXT("wave_clear");
	case ECue::Heartbeat: return TEXT("heartbeat");
	case ECue::TimerTick: return TEXT("timer_tick");
	default: return TEXT("unknown");
	}
}

void WS2StageThreeAudio::Generate(ECue Cue, int32 Variation, TArray<int16>& OutPcm)
{
	const int32 SafeVariation = ((Variation % VariationCount) + VariationCount) % VariationCount;
	switch (Cue)
	{
	case ECue::FootstepThud: Stage3GenerateFootstep(SafeVariation, OutPcm); break;
	case ECue::StrideRustle: Stage3GenerateStride(SafeVariation, OutPcm); break;
	case ECue::GearRattle: Stage3GenerateGear(SafeVariation, OutPcm); break;
	case ECue::DashWhoosh: Stage3GenerateDash(SafeVariation, OutPcm); break;
	case ECue::PlayerHit: Stage3GeneratePlayerHit(SafeVariation, OutPcm); break;
	case ECue::WeaponRaise: Stage3GenerateWeaponRaise(SafeVariation, OutPcm); break;
	case ECue::WeaponAction: Stage3GenerateWeaponAction(SafeVariation, OutPcm); break;
	case ECue::EnemyChitter: Stage3GenerateEnemyChitter(SafeVariation, OutPcm); break;
	case ECue::EnemySwing: Stage3GenerateEnemySwing(SafeVariation, OutPcm); break;
	case ECue::WaveClear: Stage3GenerateWaveClear(SafeVariation, OutPcm); break;
	case ECue::Heartbeat: Stage3GenerateHeartbeat(SafeVariation, OutPcm); break;
	case ECue::TimerTick: Stage3GenerateTimerTick(SafeVariation, OutPcm); break;
	default: OutPcm.Reset(); break;
	}
}

void WS2StageThreeAudio::GenerateAmbience(TArray<int16>& OutStereoPcm, int32 Frames, float Combat, float Boss,
	float Interior, int32 StartFrame)
{
	const int32 SafeFrames = FMath::Max(0, Frames);
	OutStereoPcm.SetNumUninitialized(SafeFrames * 2);
	for (int32 Frame = 0; Frame < SafeFrames; ++Frame)
	{
		RenderStage3Ambience(StartFrame + Frame, Combat, Boss, Interior,
			OutStereoPcm[Frame * 2], OutStereoPcm[Frame * 2 + 1]);
	}
}

float WS2StageThreeAudio::FootstepThudGain(bool bLocalFootstepSamples)
{
	return bLocalFootstepSamples ? 0.13f : 0.28f;
}

float WS2StageThreeAudio::HeartbeatInterval(float HpFraction)
{
	if (!FMath::IsFinite(HpFraction) || HpFraction <= 0.f || HpFraction >= 0.35f)
	{
		return 0.f;
	}
	const float Alpha = FMath::Clamp((HpFraction - 0.05f) / 0.30f, 0.f, 1.f);
	return FMath::Lerp(0.36f, 0.62f, Alpha);
}

bool WS2StageThreeAudio::ShouldPlayTimerTick(int32 SecondsLeft, int32 LastSecond)
{
	return SecondsLeft >= 1 && SecondsLeft <= 5 && SecondsLeft != LastSecond;
}

bool WS2StageThreeAudio::ShouldPlayWaveClear(bool bInitialised, bool bWasActive, bool bNowActive,
	bool bRunInProgress, bool bRunStarted)
{
	return bInitialised && bRunStarted && bRunInProgress && bWasActive && !bNowActive;
}

WS2StageThreeAudio::FCombatBed WS2StageThreeAudio::CombatBedTargets(int32 AliveEnemies, bool bBossAlive, bool bEliteAlive,
	float NearestThreatDistance, bool bRunStarted, bool bShopOpen, bool bPaused)
{
	FCombatBed Bed;
	if (!bRunStarted || bPaused || bShopOpen)
	{
		Bed.Interior = 1.f;
		return Bed;
	}
	float Combat = FMath::Clamp(AliveEnemies / 14.f, 0.f, 0.70f);
	if (bEliteAlive)
	{
		Combat += 0.20f;
	}
	if (NearestThreatDistance >= 0.f)
	{
		const float Near = 1.f - FMath::Clamp(NearestThreatDistance / 1300.f, 0.f, 1.f);
		Combat += Near * 0.35f;
	}
	else if (AliveEnemies > 0)
	{
		Combat += 0.10f;
	}
	Bed.Combat = FMath::Clamp(Combat, 0.f, 1.f);
	Bed.Boss = bBossAlive ? 1.f : 0.f;
	return Bed;
}

bool UWS2AtmosphereWave::Initialize()
{
	check(IsInGameThread());
	if (RequestedState.Load() & ReadyFlag)
	{
		return false;
	}
	NumChannels = Channels;
	SetSampleRate(SampleRateHz);
	Duration = static_cast<float>(LoopSeconds);
	bLooping = true;
	VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
	FrameCursor = 0;
	RequestedState.Store(ReadyFlag);
	return true;
}

void UWS2AtmosphereWave::SetMix(float Combat, float Boss, float Interior)
{
	check(IsInGameThread());
	const auto Pack = [](float Value)
	{
		return static_cast<uint32>(FMath::Clamp(FMath::RoundToInt(FMath::Clamp(Value, 0.f, 1.f) * MixMask), 0, static_cast<int32>(MixMask)));
	};
	const uint32 State = RequestedState.Load();
	const uint32 Mixed = Pack(Combat) | (Pack(Boss) << 10) | (Pack(Interior) << 20);
	RequestedState.Store((State & ReadyFlag) | Mixed);
}

void UWS2AtmosphereWave::GetMix(float& OutCombat, float& OutBoss, float& OutInterior) const
{
	const uint32 State = RequestedState.Load();
	OutCombat = static_cast<float>(State & MixMask) / MixMask;
	OutBoss = static_cast<float>((State >> 10) & MixMask) / MixMask;
	OutInterior = static_cast<float>((State >> 20) & MixMask) / MixMask;
}

int32 UWS2AtmosphereWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
	const int32 Frames = NumSamples / Channels;
	if (Frames <= 0)
	{
		return 0;
	}
	const uint32 State = RequestedState.Load();
	if (!(State & ReadyFlag))
	{
		return 0;
	}
	const float Combat = static_cast<float>(State & MixMask) / MixMask;
	const float Boss = static_cast<float>((State >> 10) & MixMask) / MixMask;
	const float Interior = static_cast<float>((State >> 20) & MixMask) / MixMask;
	const int32 SampleCount = Frames * Channels;
	OutAudio.SetNumUninitialized(SampleCount * sizeof(int16), EAllowShrinking::No);
	int16* Output = reinterpret_cast<int16*>(OutAudio.GetData());
	for (int32 Frame = 0; Frame < Frames; ++Frame)
	{
		int16 Left = 0;
		int16 Right = 0;
		RenderStage3Ambience(FrameCursor, Combat, Boss, Interior, Left, Right);
		*Output++ = Left;
		*Output++ = Right;
		if (++FrameCursor == LoopFrames)
		{
			FrameCursor = 0;
		}
	}
	return SampleCount;
}

bool UWS2StageThreeAudioSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool UWS2StageThreeAudioSubsystem::IsTickable() const
{
	return IsInitialized() && HasCalledBeginPlay();
}

TStatId UWS2StageThreeAudioSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UWS2StageThreeAudioSubsystem, STATGROUP_Tickables);
}

void UWS2StageThreeAudioSubsystem::Deinitialize()
{
	StopAmbience();
	LiveWaves.Reset();
	LiveWaveEnds.Reset();
	ClipCache.Reset();
	ResetTracking();
	Super::Deinitialize();
}

void UWS2StageThreeAudioSubsystem::StopAmbience()
{
	if (AmbienceComponent)
	{
		AmbienceComponent->Stop();
		AmbienceComponent = nullptr;
	}
	AmbienceWave = nullptr;
	bAmbienceStarted = false;
}

bool UWS2StageThreeAudioSubsystem::HasPlaybackDevice(const UWorld& World) const
{
	return World.GetAudioDeviceRaw() != nullptr && GEngine && GEngine->UseSound()
		&& World.GetNetMode() != NM_DedicatedServer;
}

void UWS2StageThreeAudioSubsystem::PruneWaves(double Now)
{
	for (int32 Index = LiveWaves.Num() - 1; Index >= 0; --Index)
	{
		if (!LiveWaves.IsValidIndex(Index) || LiveWaveEnds[Index] <= Now || !LiveWaves[Index])
		{
			LiveWaves.RemoveAtSwap(Index);
			LiveWaveEnds.RemoveAtSwap(Index);
		}
	}
}

void UWS2StageThreeAudioSubsystem::ResetTracking()
{
	LocalPawn = nullptr;
	bGaitValid = false;
	PreviousGaitPhase = 0.f;
	PreviousHp = -1.f;
	bEvading = false;
	LastFireSequence = INDEX_NONE;
	LastPresentedWeapon.Reset();
	LastPresentedSlot = INDEX_NONE;
	bWeaponTrackingValid = false;
	LastHeartbeatAt = -100.0;
	LastTimerSecond = INDEX_NONE;
	bWaveTrackingValid = false;
	bPreviousWaveActive = false;
	EnemyVoiceCountdown = 2.5f;
	EnemyVoiceCounter = 0;
	SeenMeleeSerials.Reset();
	RemoteTrails.Reset();
	NextProofDamageAt = -1.0;
	NextProofEvadeAt = -1.0;
	NextProofCueAt = -1.0;
	ProofCueStep = 0;
}

void UWS2StageThreeAudioSubsystem::TickStageThreeProof(UWorld& World, AWS2PlayerPawn& Pawn, bool bActiveGameplay)
{
	using namespace WS2StageThreeAudio;
	const double Now = World.GetTimeSeconds();
	if (NextProofDamageAt < 0.0 || NextProofEvadeAt < 0.0 || NextProofCueAt < 0.0)
	{
		NextProofDamageAt = Now + 0.8;
		NextProofEvadeAt = Now + 1.4;
		NextProofCueAt = Now + 0.4;
		ProofCueStep = 0;
	}
	if (!bActiveGameplay)
	{
		return;
	}
	// Real damage path: triggers the body flinch, HERO HIT trace, player hit
	// cue and (once health is low) the HUD heartbeat through the normal hooks.
	if (Now >= NextProofDamageAt && Pawn.HasAuthority() && !Pawn.bDown
		&& Pawn.Hp > FMath::Max(1.f, Pawn.MaxHp * 0.32f))
	{
		const float Amount = Pawn.Hp > Pawn.MaxHp * 0.72f
			? FMath::Max(5.f, Pawn.MaxHp * 0.28f) : FMath::Max(3.f, Pawn.MaxHp * 0.055f);
		Pawn.ApplyContactDamage(Amount, EWS2IncomingDamage::Unspecified, FVector2D(1.f, 0.2f),
			WS2_PROOF_TEXT(TEXT("stage3proof"), TEXT("")), TEXT("flinch"));
		NextProofDamageAt = Now + 0.9;
	}
	// Real evade path: only starts when the director allows a dash, exactly
	// like a player press. The subsystem then reacts to the evade edge.
	if (Now >= NextProofEvadeAt && !Pawn.IsEvading())
	{
		Pawn.BeginEvade(FVector2D(1.f, 0.35f).GetSafeNormal());
		NextProofEvadeAt = Now + 2.4;
	}
	// Situation-specific cues that a deterministic bot rarely enters.
	if (Now >= NextProofCueAt)
	{
		static const ECue ProofCues[] = { ECue::EnemySwing, ECue::EnemyChitter, ECue::WeaponRaise,
			ECue::DashWhoosh, ECue::EnemySwing };
		const ECue Cue = ProofCues[ProofCueStep % UE_ARRAY_COUNT(ProofCues)];
		PlayCue(World, Cue, Pawn.GetActorLocation(), 0.32f, nullptr, 0.f, 0);
		WS2PackageTrace::Write(FString::Printf(
			WS2_PROOF_TEXT(TEXT("STAGE3 AUDIO PROOF cue=%s step=%d hp=%.1f"), TEXT("%s%d%.1f")), CueName(Cue), ProofCueStep, Pawn.Hp));
		++ProofCueStep;
		NextProofCueAt = Now + 0.45;
	}
}

void UWS2StageThreeAudioSubsystem::TickStageThreePoseShots(UWorld& World, AWS2PlayerPawn& Pawn,
	bool bWaveActive, bool bActiveGameplay)
{
#if !UE_BUILD_SHIPPING
	using namespace WS2StageThreeProof;
	const double RealNow = FPlatformTime::Seconds();
	if (!bPoseShotsInit)
	{
		bPoseShotsInit = true;
		PoseProofStartReal = RealNow + 0.8;
		FString Value;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2stage3poseshots="), Value) && !Value.IsEmpty())
		{
			PoseShotPrefix = FPaths::ConvertRelativePathToFull(Value);
		}
		if (!PoseShotPrefix.IsEmpty())
		{
			// Slow motion only affects the proof run: the short attack recoil and
			// the hit flinch stay on screen long enough for a WARP frame capture.
			if (AWorldSettings* Settings = World.GetWorldSettings())
			{
				Settings->SetTimeDilation(PoseProofTimeDilation);
			}
			// Stop the automatic fire during the pose proof: standing and running
			// must show the plain locomotion, and the attack frame must come from
			// the harness trigger while body and aim are squared up.
			bool bAutoFireOff = false;
			if (UWS2WeaponComponent* Weapon = Pawn.GetWeapon())
			{
				Weapon->SetAutoFireEnabled(false);
				bAutoFireOff = true;
			}
			WS2PackageTrace::Write(FString::Printf(WS2_PROOF_TEXT(TEXT("STAGE3 POSE PROOF START prefix=%s dilation=%.2f autofire=%d"), TEXT("%s%.2f%d")),
				*PoseShotPrefix, PoseProofTimeDilation, bAutoFireOff ? 0 : 1));
		}
	}
	if (PoseShotPrefix.IsEmpty() || PoseShotStep >= static_cast<int32>(EPoseShot::Count))
	{
		return;
	}
	Pawn.InputVector = FVector2D::ZeroVector;
	if (!bWaveActive || !bActiveGameplay || Pawn.bDown || RealNow < PoseProofStartReal
		|| RealNow < PoseShotHoldUntilReal || FScreenshotRequest::IsScreenshotRequested())
	{
		return;
	}

	const double WorldNow = World.GetTimeSeconds();
	const float AttackAge = Pawn.WeaponFireView.FiredAt >= 0.f ? Pawn.HeroAbilityNow() - Pawn.WeaponFireView.FiredAt : -100.f;
	FPoseObservation Observation;
	Observation.bActiveGameplay = true;
	Observation.bDown = Pawn.bDown;
	Observation.bMoving = Pawn.MovingPoseLeft > 0.f;
	Observation.bEvading = Pawn.IsEvading();
	Observation.VisualSpeed = Pawn.VisualSpeed;
	Observation.IdleWeight = Pawn.HeroIdleWeight;
	Observation.RunWeight = Pawn.HeroRunClipWeight;
	Observation.bAttackActive = Pawn.WeaponFireView.FiredAt >= 0.f
		&& Pawn.WeaponFireView.FiredAt != Pawn.InterruptedFireAt
		&& AttackAge >= -0.07f && Pawn.BodyAttackDuration > 0.f && AttackAge < Pawn.BodyAttackDuration;
	Observation.AttackAge = FMath::Max(0.f, AttackAge);
	Observation.AttackDuration = Pawn.BodyAttackDuration;
	Observation.HitAge = Pawn.HitReactAge;
	Observation.HitStrength = Pawn.HitReactStrength;
	const FVector2D BodyFacing = Pawn.GetBodyFacingDirection();
	const FVector2D LiveAim = Pawn.GetAimDir().GetSafeNormal();
	Observation.FacingAimDot = FVector2D::DotProduct(BodyFacing, LiveAim);

	const EPoseShot Step = static_cast<EPoseShot>(PoseShotStep);
	if (Step == EPoseShot::Running)
	{
		// Run away from the arena edge toward open ground, then convert the
		// world direction to the camera-relative stick the pawn expects.
		const FVector2D Start = Pawn.GetArenaPos();
		FVector2D Target = Start - Start.GetSafeNormal() * 520.0;
		if (Start.Size() < 140.0 || Target.ContainsNaN())
		{
			Target = Start + FVector2D(0.0, 520.0);
		}
		const AWS2GameMode* GameMode = World.GetAuthGameMode<AWS2GameMode>();
		const AWS2Arena* Arena = GameMode ? GameMode->GetArena() : nullptr;
		if (Arena)
		{
			Arena->ResolveCircle(Target, Pawn.GetRadius() + 24.f);
		}
		const FVector2D Intent = (Target - Start).GetSafeNormal();
		if (!Intent.IsNearlyZero())
		{
			const FVector2D Screen = AWS2ArenaCamera::WorldToScreenMovement(Intent);
			Pawn.MoveForward(static_cast<float>(Screen.Y));
			Pawn.MoveRight(static_cast<float>(Screen.X));
		}
	}
	else if (Step == EPoseShot::Attack && RealNow >= NextPoseAttackAtReal)
	{
		// Real attack input on the real starter weapon; the hit is not faked.
		// The slow-motion proof frame holds the short recoil for one capture.
		// Wait for the standing body to square up to the live aim first, so the
		// shot reads as an aimed attack and not as a twisted half-turn.
		if (IsAimAlignedWithFacing(BodyFacing, LiveAim))
		{
			Pawn.FireInput();
		}
		NextPoseAttackAtReal = RealNow + 0.5;
	}
	else if (Step == EPoseShot::Hit && Pawn.HitReactAge < 0.f && Pawn.HitReactCooldown <= 0.f
		&& !Observation.bAttackActive && IsAimAlignedWithFacing(BodyFacing, LiveAim)
		&& RealNow >= NextPoseHitAtReal)
	{
		// Real damage so the flinch runs through the normal HP-drop path. Wait
		// for the attack to end and the body to settle on the aim so the flinch
		// reads as its own transition instead of mixing with the recoil.
		const float Amount = FMath::Max(4.f, Pawn.MaxHp * 0.10f);
		Pawn.ApplyContactDamage(Amount, EWS2IncomingDamage::Unspecified, FVector2D(1.f, 0.2f),
			TEXT("stage3pose"), TEXT("flinch"));
		NextPoseHitAtReal = RealNow + 0.25;
		++PoseShotHitTries;
	}

	if (IsPoseShotReady(Step, Observation))
	{
		const FString Path = PoseShotPath(PoseShotPrefix, Step);
		FScreenshotRequest::RequestScreenshot(Path, true, false);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("STAGE3 POSE SHOT state=%s path=%s speed=%.1f idleW=%.2f runW=%.2f attackAge=%.3f attackDur=%.3f hitAge=%.3f pulse=%.3f aimDot=%.3f hp=%.1f time=%.2f"),
			PoseShotName(Step), *Path, Observation.VisualSpeed, Observation.IdleWeight, Observation.RunWeight,
			Observation.AttackAge, Observation.AttackDuration, Observation.HitAge, Pawn.CurrentHitReactPulse(),
			Observation.FacingAimDot, Pawn.Hp, WorldNow));
		++PoseShotStep;
		PoseShotHoldUntilReal = RealNow + PoseShotHoldSeconds;
		if (PoseShotStep >= static_cast<int32>(EPoseShot::Count))
		{
			WS2PackageTrace::Write(FString::Printf(WS2_PROOF_TEXT(TEXT("STAGE3 POSE PROOF COMPLETE shots=%d hitTries=%d"), TEXT("%d%d")),
				PoseShotStep, PoseShotHitTries));
		}
	}
#else
	(void)World;
	(void)Pawn;
	(void)bWaveActive;
	(void)bActiveGameplay;
#endif
}

void UWS2StageThreeAudioSubsystem::StartAmbience(UWorld& World)
{
	if (bAmbienceStarted)
	{
		return;
	}
	bAmbienceStarted = true;
	if (!HasPlaybackDevice(World))
	{
		WS2PackageTrace::Write(TEXT("AUDIO STAGE3 AMBIENCE START wave=uws2atmosphere loop=8.0 rate=22050 device=0"));
		return;
	}
	UWS2AtmosphereWave* Wave = NewObject<UWS2AtmosphereWave>(this);
	if (!Wave || !Wave->Initialize())
	{
		WS2PackageTrace::Write(TEXT("AUDIO STAGE3 AMBIENCE ERROR reason=wave-init"));
		return;
	}
	Wave->SetMix(0.f, 0.f, 0.f);
	UAudioComponent* Component = UGameplayStatics::SpawnSound2D(&World, Wave, 1.f, 1.f, 0.f, nullptr, false, false);
	if (Component)
	{
		// Keep the ambience bed alive under shop/pause fades; the mix levels
		// themselves duck the combat layers instead of hard-stopping.
		Component->bIsUISound = true;
		AmbienceComponent = Component;
	}
	AmbienceWave = Wave;
	WS2PackageTrace::Write(FString::Printf(
		TEXT("AUDIO STAGE3 AMBIENCE START wave=uws2atmosphere loop=8.0 rate=22050 device=1 component=%d"),
		Component ? 1 : 0));
}

void UWS2StageThreeAudioSubsystem::PlayCue(UWorld& World, WS2StageThreeAudio::ECue Cue, const FVector& Location,
	float Volume, const AActor* Source, float MinInterval, int32 ForcedVariation)
{
	using namespace WS2StageThreeAudio;
	const double Now = World.GetTimeSeconds();
	const uint8 Key = static_cast<uint8>(Cue);
	if (MinInterval > 0.f)
	{
		if (const double* Last = LastCueAt.Find(Key))
		{
			if (Now - *Last < MinInterval)
			{
				return;
			}
		}
	}
	LastCueAt.Add(Key, Now);

	int32 Variation = 0;
	if (ForcedVariation >= 0)
	{
		Variation = ForcedVariation % VariationCount;
	}
	else
	{
		int32& Next = NextVariation.FindOrAdd(Key);
		Variation = Next % VariationCount;
		Next = (Next + 1) % VariationCount;
	}
	const uint32 ClipKey = static_cast<uint32>(Key) * 16u + static_cast<uint32>(Variation);
	TArray<int16>& Pcm = ClipCache.FindOrAdd(ClipKey);
	if (Pcm.IsEmpty())
	{
		Generate(Cue, Variation, Pcm);
	}

	const FAudioDevice* AudioDevice = World.GetAudioDeviceRaw();
	const bool bSoundEnabled = GEngine && GEngine->UseSound();
	const bool bChannelOpen = bSoundEnabled && AudioDevice
		&& (AudioDevice->GetAudioTime() > 0.0 || AudioDevice->GetNumActiveSources() > 0);
	const FString SourceName = Source ? Source->GetName() : TEXT("world");
	WS2PackageTrace::Write(FString::Printf(
		TEXT("AUDIO STAGE3 sfx=%s variation=%d frame=%llu source=%s loc=%.1f,%.1f,%.1f volume=%.3f channelOpen=%d audioDevice=%d soundEnabled=%d time=%.3f"),
		CueName(Cue), Variation, static_cast<uint64>(GFrameCounter), *SourceName,
		Location.X, Location.Y, Location.Z, FMath::Clamp(Volume, 0.f, 1.f), bChannelOpen ? 1 : 0,
		AudioDevice ? 1 : 0, bSoundEnabled ? 1 : 0, Now));

	if (!HasPlaybackDevice(World) || Pcm.IsEmpty())
	{
		return;
	}
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
	Wave->SetSampleRate(SampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = static_cast<float>(Pcm.Num()) / SampleRate;
	Wave->SoundGroup = SOUNDGROUP_Default;
	Wave->bLooping = false;
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()), Pcm.Num() * sizeof(int16));

	const bool bLocalSource = Source && Cast<APawn>(Source) && Cast<APawn>(Source)->IsLocallyControlled();
	const bool b2D = Location.IsNearlyZero() || bLocalSource;
	const float SafeVolume = FMath::Clamp(Volume, 0.f, 1.f);
	if (b2D)
	{
		UGameplayStatics::PlaySound2D(&World, Wave, SafeVolume);
	}
	else
	{
		UGameplayStatics::PlaySoundAtLocation(&World, Wave, Location, SafeVolume);
	}
	LiveWaves.Add(Wave);
	LiveWaveEnds.Add(Now + Wave->Duration + 0.4);
}

void UWS2StageThreeAudioSubsystem::UpdateAmbience(UWorld& World, AWS2PlayerPawn* LocalPawnPtr,
	const AWS2GameState* State, const AWS2Crowd* Crowd, bool bPaused, float DeltaSeconds)
{
	using namespace WS2StageThreeAudio;
	const bool bRunReady = State
		? (State->bRunStarted && State->Outcome == EWS2RunOutcome::InProgress)
		: (LocalPawnPtr != nullptr);
	float NearestThreat = -1.f;
	if (Crowd && LocalPawnPtr)
	{
		TArray<FWS2ThreatMarker> Markers;
		Crowd->GetThreatMarkers(Markers);
		const FVector LocalLocation = LocalPawnPtr->GetActorLocation();
		for (const FWS2ThreatMarker& Marker : Markers)
		{
			const float Distance = static_cast<float>(FVector::Dist2D(LocalLocation, Marker.WorldLocation));
			if (NearestThreat < 0.f || Distance < NearestThreat)
			{
				NearestThreat = Distance;
			}
		}
	}
	const FCombatBed Target = CombatBedTargets(State ? State->AliveEnemies : 0,
		State && State->bBossAlive, State && State->bEliteAlive, NearestThreat, bRunReady,
		State && State->bShopOpen, bPaused);
	CurrentCombat = FMath::FInterpTo(CurrentCombat, Target.Combat, DeltaSeconds, 1.4f);
	CurrentBoss = FMath::FInterpTo(CurrentBoss, Target.Boss, DeltaSeconds, 1.1f);
	CurrentInterior = FMath::FInterpTo(CurrentInterior, Target.Interior, DeltaSeconds, 4.5f);

	if (bRunReady && !bAmbienceStarted)
	{
		StartAmbience(World);
	}
	if (AmbienceWave)
	{
		AmbienceWave->SetMix(CurrentCombat, CurrentBoss, CurrentInterior);
	}

	const double Now = World.GetTimeSeconds();
	if (bRunReady && Now - LastAmbienceTraceAt >= 1.5)
	{
		LastAmbienceTraceAt = Now;
		const FAudioDevice* AudioDevice = World.GetAudioDeviceRaw();
		const bool bChannelOpen = GEngine && GEngine->UseSound() && AudioDevice
			&& (AudioDevice->GetAudioTime() > 0.0 || AudioDevice->GetNumActiveSources() > 0);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("AUDIO STAGE3 AMBIENCE combat=%.2f boss=%.2f interior=%.2f targetCombat=%.2f targetBoss=%.2f alive=%d bossAlive=%d nearest=%.0f playing=%d channelOpen=%d"),
			CurrentCombat, CurrentBoss, CurrentInterior, Target.Combat, Target.Boss,
			State ? State->AliveEnemies : 0, State && State->bBossAlive ? 1 : 0, NearestThreat,
			AmbienceComponent && AmbienceComponent->IsPlaying() ? 1 : 0, bChannelOpen ? 1 : 0));
	}
}

void UWS2StageThreeAudioSubsystem::UpdateLocalPawn(UWorld& World, AWS2PlayerPawn& Pawn, const AWS2GameState* State,
	const AWS2Crowd* Crowd, bool bActiveGameplay, float DeltaSeconds)
{
	using namespace WS2StageThreeAudio;
	const double Now = World.GetTimeSeconds();
	const FVector Location = Pawn.GetActorLocation();
	if (LocalPawn.Get() != &Pawn)
	{
		LocalPawn = &Pawn;
		bGaitValid = false;
		PreviousGaitPhase = Pawn.VisualGaitPhase;
		PreviousHp = Pawn.Hp;
		bEvading = Pawn.IsEvading();
		LastFireSequence = Pawn.WeaponFireView.Sequence;
		LastPresentedWeapon = Pawn.GetPresentedWeaponId();
		LastPresentedSlot = Pawn.ResolveWeaponSlot(LastPresentedWeapon, Pawn.WeaponFireView.WeaponSlot);
		bWeaponTrackingValid = true;
		LastHeartbeatAt = -100.0;
		LastTimerSecond = INDEX_NONE;
		bWaveTrackingValid = false;
		bPreviousWaveActive = State && State->bWaveActive;
		EnemyVoiceCountdown = 2.2f;
		SeenMeleeSerials.Reset();
	}

	// Stride layer: contact thud/gear plus cloth at the passing pose.
	if (bGaitValid && bActiveGameplay && Pawn.MovingPoseLeft > 0.f && Pawn.VisualSpeed > 45.f && !Pawn.IsEvading())
	{
		const float SpeedGain = FMath::Clamp(Pawn.VisualSpeed / 430.f, 0.55f, 1.25f);
		if (WS2StageThree::FootfallContactCrossed(PreviousGaitPhase, Pawn.VisualGaitPhase))
		{
			const float ThudGain = FootstepThudGain(Pawn.FootstepSounds.Num() > 0) * SpeedGain;
			PlayCue(World, ECue::FootstepThud, Location, ThudGain, &Pawn, 0.05f);
			PlayCue(World, ECue::GearRattle, Location, 0.090f * SpeedGain, &Pawn, 0.05f);
		}
		if (WS2StageThree::StridePassingCrossed(PreviousGaitPhase, Pawn.VisualGaitPhase))
		{
			PlayCue(World, ECue::StrideRustle, Location, 0.105f * SpeedGain, &Pawn, 0.05f);
		}
	}
	PreviousGaitPhase = Pawn.VisualGaitPhase;
	bGaitValid = true;

	// Incoming damage is visible on the local HUD today, but has no body sound.
	if (PreviousHp >= 0.f && Pawn.Hp < PreviousHp - 0.25f && !Pawn.bDown && bActiveGameplay)
	{
		const float Fraction = (PreviousHp - Pawn.Hp) / FMath::Max(1.f, Pawn.MaxHp);
		const float Volume = FMath::Clamp(0.42f + Fraction * 2.5f, 0.42f, 0.86f);
		PlayCue(World, ECue::PlayerHit, Location, Volume, &Pawn, 0.11f);
	}
	PreviousHp = Pawn.Hp;

	const bool bNowEvading = Pawn.IsEvading();
	if (bNowEvading && !bEvading && bActiveGameplay)
	{
		PlayCue(World, ECue::DashWhoosh, Location, 0.34f, &Pawn, 0.06f);
	}
	bEvading = bNowEvading;

	// Weapon handling: raise after a presented-weapon change and a small
	// mechanical action layer on every real shot.
	const FString WeaponId = Pawn.GetPresentedWeaponId();
	const int32 PresentedSlot = Pawn.ResolveWeaponSlot(WeaponId, Pawn.WeaponFireView.WeaponSlot);
	const int32 FireSequence = Pawn.WeaponFireView.Sequence;
	if (bWeaponTrackingValid && bActiveGameplay)
	{
		if ((WeaponId != LastPresentedWeapon || PresentedSlot != LastPresentedSlot)
			&& !WeaponId.IsEmpty() && !LastPresentedWeapon.IsEmpty())
		{
			PlayCue(World, ECue::WeaponRaise, Location, 0.24f, &Pawn, 0.08f);
		}
		const float ShotAge = Pawn.HeroAbilityNow() - Pawn.WeaponFireView.FiredAt;
		if (FireSequence != LastFireSequence && Pawn.WeaponFireView.FiredAt >= 0.f
			&& !Pawn.WeaponFireView.bDartWindup && ShotAge >= -0.05f && ShotAge < 0.30f)
		{
			PlayCue(World, ECue::WeaponAction, Location, 0.11f, &Pawn, 0.05f);
		}
	}
	LastPresentedWeapon = WeaponId;
	LastPresentedSlot = PresentedSlot;
	LastFireSequence = FireSequence;
	bWeaponTrackingValid = true;

	// Low-health heartbeat and final wave seconds as in-run HUD feedback.
	const float HpFraction = Pawn.MaxHp > 0.f ? Pawn.Hp / Pawn.MaxHp : 1.f;
	const float BeatInterval = bActiveGameplay ? HeartbeatInterval(HpFraction) : 0.f;
	if (BeatInterval > 0.f)
	{
		if (Now - LastHeartbeatAt >= BeatInterval)
		{
			const float Volume = FMath::Clamp(0.14f + (0.35f - HpFraction) * 0.45f, 0.14f, 0.28f);
			PlayCue(World, ECue::Heartbeat, Location, Volume, &Pawn, FMath::Max(0.20f, BeatInterval * 0.6f));
			LastHeartbeatAt = Now;
		}
	}
	else
	{
		LastHeartbeatAt = -100.0;
	}

	const bool bWaveActive = State && State->bWaveActive;
	const float WaveTimeLeft = State ? State->WaveTimeLeft : 0.f;
	if (bActiveGameplay && bWaveActive && WaveTimeLeft > 0.f && WaveTimeLeft <= 5.0f)
	{
		const int32 SecondsLeft = FMath::CeilToInt(WaveTimeLeft);
		if (ShouldPlayTimerTick(SecondsLeft, LastTimerSecond))
		{
			PlayCue(World, ECue::TimerTick, Location, 0.16f, &Pawn, 0.08f);
			LastTimerSecond = SecondsLeft;
		}
	}
	else if (!bWaveActive || WaveTimeLeft > 5.0f || WaveTimeLeft <= 0.f)
	{
		LastTimerSecond = INDEX_NONE;
	}

	if (ShouldPlayWaveClear(bWaveTrackingValid, bPreviousWaveActive, bWaveActive,
		!State || State->Outcome == EWS2RunOutcome::InProgress, !State || State->bRunStarted))
	{
		PlayCue(World, ECue::WaveClear, Location, 0.30f, &Pawn, 0.2f);
	}
	bPreviousWaveActive = bWaveActive;
	bWaveTrackingValid = true;

	// Enemy presence layer: periodic chitters from the nearest living target
	// and a soft swing telegraph when a melee capsule starts near the player.
	if (bActiveGameplay && Crowd)
	{
		EnemyVoiceCountdown -= DeltaSeconds;
		if (EnemyVoiceCountdown <= 0.f)
		{
			EnemyVoiceCountdown = FMath::FRandRange(2.1f, 3.3f);
			TArray<FWS2ThreatMarker> Markers;
			Crowd->GetThreatMarkers(Markers);
			float BestDistance = -1.f;
			FVector BestLocation = Location;
			for (const FWS2ThreatMarker& Marker : Markers)
			{
				const float Distance = static_cast<float>(FVector::Dist2D(Location, Marker.WorldLocation));
				if (Distance <= 1650.f && (BestDistance < 0.f || Distance < BestDistance))
				{
					BestDistance = Distance;
					BestLocation = Marker.WorldLocation;
				}
			}
			if (BestDistance >= 0.f)
			{
				const int32 Variation = EnemyVoiceCounter % VariationCount;
				++EnemyVoiceCounter;
				const float Volume = FMath::Clamp(0.34f - (BestDistance / 1650.f) * 0.20f, 0.14f, 0.34f);
				PlayCue(World, ECue::EnemyChitter, BestLocation, Volume, nullptr, 0.f, Variation);
			}
		}

		const FVector2D PawnArena = Pawn.GetArenaPos();
		for (const FWS2MeleeCue& Cue : Crowd->GetMeleeCues())
		{
			if (Cue.HalfWidth <= 0.f || SeenMeleeSerials.Contains(Cue.Serial))
			{
				continue;
			}
			const float TimeToResolve = Cue.ResolveAt - static_cast<float>(Now);
			if (TimeToResolve < -0.06f)
			{
				SeenMeleeSerials.Add(Cue.Serial);
				continue;
			}
			const FVector2D A = Cue.Start;
			const FVector2D B = Cue.End;
			const FVector2D AB = B - A;
			const float LengthSq = static_cast<float>(AB.SizeSquared());
			const float T = LengthSq > 0.01f ? FMath::Clamp(static_cast<float>(FVector2D::DotProduct(PawnArena - A, AB) / LengthSq), 0.f, 1.f) : 0.f;
			const FVector2D Closest = A + AB * T;
			const float Distance = static_cast<float>(FVector2D::Distance(PawnArena, Closest));
			if (Distance <= 540.f + Cue.HalfWidth && TimeToResolve <= 0.80f)
			{
				SeenMeleeSerials.Add(Cue.Serial);
				const float Volume = FMath::Clamp(0.36f - (Distance / 620.f) * 0.16f, 0.18f, 0.36f);
				PlayCue(World, ECue::EnemySwing, Location, Volume, &Pawn, 0.09f);
			}
		}
		if (SeenMeleeSerials.Num() > 512)
		{
			SeenMeleeSerials.Reset();
		}
	}
}

void UWS2StageThreeAudioSubsystem::UpdateRemotePawns(UWorld& World, AWS2PlayerPawn& LocalPawnRef, bool bActiveGameplay)
{
	using namespace WS2StageThreeAudio;
	const double Now = World.GetTimeSeconds();
	TArray<FTrailState> NextTrails;
	const FVector LocalLocation = LocalPawnRef.GetActorLocation();
	for (TActorIterator<AWS2PlayerPawn> It(&World); It; ++It)
	{
		AWS2PlayerPawn* Other = *It;
		if (!IsValid(Other) || Other == &LocalPawnRef)
		{
			continue;
		}
		FTrailState State;
		State.bGaitValid = false;
		for (const FTrailState& Existing : RemoteTrails)
		{
			if (Existing.Pawn.Get() == Other)
			{
				State = Existing;
				break;
			}
		}
		State.Pawn = Other;
		const bool bMoving = Other->MovingPoseLeft > 0.f && Other->VisualSpeed > 55.f
			&& !Other->IsEvading() && !Other->bDown && bActiveGameplay;
		const float Distance = static_cast<float>(FVector::Dist2D(LocalLocation, Other->GetActorLocation()));
		if (bMoving && State.bGaitValid && Distance <= 1800.f && Now - State.LastThudAt >= 0.075
			&& WS2StageThree::FootfallContactCrossed(State.PreviousGaitPhase, Other->VisualGaitPhase))
		{
			const float Volume = FMath::Clamp(0.22f - (Distance / 1800.f) * 0.12f, 0.08f, 0.22f)
				* FMath::Clamp(Other->VisualSpeed / 430.f, 0.6f, 1.2f);
			PlayCue(World, ECue::FootstepThud, Other->GetActorLocation(), Volume, Other, 0.f);
			State.LastThudAt = Now;
		}
		State.PreviousGaitPhase = Other->VisualGaitPhase;
		State.bGaitValid = true;
		NextTrails.Add(State);
	}
	RemoteTrails = MoveTemp(NextTrails);
}

void UWS2StageThreeAudioSubsystem::Tick(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.1f);
	const double Now = World->GetTimeSeconds();
	PruneWaves(Now);
	// Stage-three proof lens: remove the viewport HUD so cards, coin popups and
	// status rows cannot cover the figure. This only runs with the explicit
	// `-ws2stage3view` proof switch; the normal HUD stays untouched otherwise.
	static const bool bStage3View = FParse::Param(FCommandLine::Get(), TEXT("ws2stage3view"));
	if (bStage3View && GEngine && GEngine->GameViewport)
	{
		static double LastStage3HudClear = -1.0;
		static bool bStage3HudTrace = false;
		const double RealNow = FPlatformTime::Seconds();
		if (RealNow - LastStage3HudClear >= 0.5)
		{
			LastStage3HudClear = RealNow;
			GEngine->GameViewport->RemoveAllViewportWidgets();
			if (!bStage3HudTrace)
			{
				bStage3HudTrace = true;
				WS2PackageTrace::Write(WS2_PROOF_TEXT(TEXT("STAGE3 PROOF HUD hidden=1"), TEXT("")));
			}
		}
	}

	APlayerController* Controller = World->GetFirstPlayerController();
	AWS2PlayerPawn* OwnerPawn = Controller && Controller->IsLocalController()
		? Cast<AWS2PlayerPawn>(Controller->GetPawn()) : nullptr;
	const AWS2GameState* State = World->GetGameState<AWS2GameState>();
	AWS2Crowd* Crowd = CrowdCache.Get();
	if (!IsValid(Crowd))
	{
		Crowd = nullptr;
		TActorIterator<AWS2Crowd> It(World);
		if (It)
		{
			Crowd = *It;
		}
		CrowdCache = Crowd;
	}
	const bool bPaused = World->IsPaused() || (Controller && Controller->IsPaused());
	UpdateAmbience(*World, OwnerPawn, State, Crowd, bPaused, Dt);

	const bool bRun = State ? (State->bRunStarted && State->Outcome == EWS2RunOutcome::InProgress) : (OwnerPawn != nullptr);
	if (!OwnerPawn || !bRun)
	{
		if (bWeaponTrackingValid || bGaitValid)
		{
			ResetTracking();
		}
		return;
	}
	const bool bActiveGameplay = !bPaused && (!State || (!State->bShopOpen && !State->bLevelUp)) && !OwnerPawn->bDown;
	UpdateLocalPawn(*World, *OwnerPawn, State, Crowd, bActiveGameplay, Dt);
	const bool bWaveActive = State ? State->bWaveActive : true;
	TickStageThreePoseShots(*World, *OwnerPawn, bWaveActive, bActiveGameplay);
	static const bool bStage3Proof = WS2_PROOF_FLAG("ws2stage3proof");
	if (bStage3Proof)
	{
		TickStageThreeProof(*World, *OwnerPawn, bActiveGameplay);
	}
	if (bActiveGameplay)
	{
		UpdateRemotePawns(*World, *OwnerPawn, true);
	}
	else
	{
		RemoteTrails.Reset();
	}
}
