#include "WS2BossDefeatAudio.h"

#include "Containers/ArrayView.h"

namespace WS2BossDefeatAudio
{
	namespace
	{
		struct FMode
		{
			float Frequency;
			float Decay;
			float Gain;
		};

		struct FFragment
		{
			float Delay;
			FMode Mode;
		};

		constexpr FMode BronzeModes[] = {
			{ 139.f, 7.3f, 0.27f },
			{ 262.f, 7.9f, 0.47f },
			{ 317.f, 11.f, 0.23f },
			{ 485.f, 14.f, 0.18f },
			{ 703.f, 18.f, 0.13f },
			{ 1087.f, 26.f, 0.13f },
			{ 1663.f, 39.f, 0.09f },
		};

		constexpr FFragment StoneFragments[] = {
			{ 0.052f, { 917.f, 69.f, 0.27f } },
			{ 0.084f, { 488.f, 49.f, 0.24f } },
			{ 0.136f, { 713.f, 55.f, 0.20f } },
			{ 0.173f, { 369.f, 44.f, 0.22f } },
			{ 0.219f, { 840.f, 60.f, 0.16f } },
			{ 0.265f, { 594.f, 48.f, 0.14f } },
			{ 0.328f, { 782.f, 52.f, 0.095f } },
			{ 0.387f, { 423.f, 45.f, 0.072f } },
		};

		constexpr FFragment BronzeFragments[] = {
			{ 0.037f, { 1743.f, 82.f, 0.21f } },
			{ 0.078f, { 1411.f, 55.f, 0.23f } },
			{ 0.122f, { 1765.f, 66.f, 0.14f } },
			{ 0.176f, { 961.f, 41.f, 0.21f } },
			{ 0.224f, { 1327.f, 58.f, 0.16f } },
			{ 0.269f, { 1183.f, 45.f, 0.12f } },
			{ 0.335f, { 1511.f, 58.f, 0.086f } },
			{ 0.397f, { 973.f, 51.f, 0.058f } },
		};

		float Envelope(float Time, float Attack, float Decay)
		{
			return FMath::Min(1.f, Time / Attack) * FMath::Exp(-Decay * Time);
		}

		float Tone(float Time, float Frequency)
		{
			return FMath::Sin(2.f * PI * Time * Frequency);
		}

		float Fall(float Time, float BaseFrequency, float Bend)
		{
			constexpr float BendRate = 22.f;
			const float Cycles = BaseFrequency * Time + Bend * (1.f - FMath::Exp(-BendRate * Time)) / BendRate;
			return FMath::Sin(2.f * PI * Cycles);
		}

		float Body(float Time, float Grit, float Air)
		{
			// A crack before the low collapse and an uneven impact as the mass settles.
			const float Crack = Envelope(Time, 0.0015f, 87.f) * (1.25f * Grit + 0.53f * Air);
			const float Weight = Envelope(Time, 0.006f, 15.f) * (0.98f * Fall(Time, 43.f, 39.f)
				+ 0.57f * Fall(Time, 126.f, 62.f) + 0.24f * Fall(Time, 242.f, 64.f));
			const float Settle = Time - 0.158f;
			const float Ground = Settle >= 0.f
				? Envelope(Settle, 0.009f, 22.f) * (0.34f * Fall(Settle, 51.f, 23.f)
					+ 0.28f * Fall(Settle, 142.f, 34.f) + 0.38f * Grit) : 0.f;
			return Crack + Weight + Ground;
		}

		float Scatter(float Time, float Grit, float Air, TConstArrayView<FFragment> Fragments)
		{
			float Result = 0.f;
			for (const FFragment& Fragment : Fragments)
			{
				const float Age = Time - Fragment.Delay;
				if (Age >= 0.f)
				{
					Result += Fragment.Mode.Gain * Envelope(Age, 0.0025f, Fragment.Mode.Decay)
						* (0.59f * Tone(Age, Fragment.Mode.Frequency) + 1.24f * Grit + 0.37f * Air);
				}
			}
			return Result;
		}

		float Bell(float Time)
		{
			const float Age = Time - 0.031f;
			if (Age < 0.f)
			{
				return 0.f;
			}

			// Inharmonic modes of a struck bronze body keep the tail apart from the victory melody.
			const float Damping = FMath::Min(1.f, Age * 176.f);
			float Result = 0.f;
			for (const FMode& Mode : BronzeModes)
			{
				Result += Mode.Gain * Tone(Age, Mode.Frequency) * FMath::Exp(-Mode.Decay * Age);
			}
			return Damping * Result;
		}

		float FilterStep(float Frequency, float Rate)
		{
			return 1.f - FMath::Exp(-2.f * PI * Frequency / Rate);
		}
	}

	void Build(TArray<int16>& OutPCM, int32 SampleRate, bool bMetallic)
	{
		if (SampleRate <= 0)
		{
			OutPCM.Reset();
			return;
		}

		const float Rate = static_cast<float>(SampleRate);
		const float Duration = bMetallic ? 0.86f : 0.72f;
		const int32 Count = FMath::RoundToInt(Duration * Rate);
		const float LowStep = FilterStep(380.f, Rate);
		const float MidStep = FilterStep(2400.f, Rate);
		const float DCStep = FilterStep(8.f, Rate);
		const TConstArrayView<FFragment> Fragments = bMetallic
			? MakeArrayView(BronzeFragments) : MakeArrayView(StoneFragments);
		TArray<float> Signal;
		Signal.SetNumUninitialized(Count);
		uint32 NoiseState = bMetallic ? 0x9DE482E5u : 0x15B6E937u;
		float Low = 0.f;
		float Mid = 0.f;
		float Average = 0.f;
		float Peak = 0.f;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float Time = static_cast<float>(Index) / Rate;
			NoiseState = 1664525u * NoiseState + 1013904223u;
			const float White = static_cast<float>(NoiseState >> 8u) * (2.f / 16777215.f) - 1.f;
			Low += (White - Low) * LowStep;
			Mid += (White - Mid) * MidStep;
			const float Grit = (Mid - Low) * 1.8f;
			const float Air = White - Mid;

			const float Dust = 0.27f * Envelope(Time, 0.071f, 9.5f) * (1.2f * Grit + 0.2f * Air);
			float Sample = Body(Time, Grit, Air) + Dust + Scatter(Time, Grit, Air, Fragments);
			if (bMetallic)
			{
				Sample += Bell(Time);
			}

			Average += (Sample - Average) * DCStep;
			Sample -= Average;
			const float Fade = FMath::Min(1.f, static_cast<float>(Count - 1 - Index) / (Rate * 0.062f));
			Sample = Sample * Fade * Fade / (1.f + 0.16f * FMath::Abs(Sample));
			Signal[Index] = Sample;
			Peak = FMath::Max(Peak, FMath::Abs(Sample));
		}

		const float Scale = Peak > 0.f ? 0.72f * 32767.f / Peak : 0.f;
		OutPCM.SetNumUninitialized(Count);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			OutPCM[Index] = static_cast<int16>(FMath::RoundToInt(Signal[Index] * Scale));
		}
	}
}
