#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#if WITH_EDITOR

#include "Sound/SoundWave.h"
#include "WS2AudioPalette.h"
#include "WS2Audio.h"

#include <cmath>

namespace
{
	struct FProbeStats
	{
		double PeakDbfs = -144.0;
		double RmsDbfs = -144.0;
		double Lufs = -144.0;
		int32 PeakSample = 0;
		int32 SampleCount = 0;
	};

	double ToDb(double Linear)
	{
		return Linear > 0.0 ? 20.0 * std::log10(Linear) : -144.0;
	}

	FProbeStats PeakAndRms(const int16* Pcm, int32 Samples)
	{
		FProbeStats Stats;
		Stats.SampleCount = Samples;
		double Sum = 0.0;
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const int32 Value = static_cast<int32>(Pcm[Index]);
			Stats.PeakSample = FMath::Max(Stats.PeakSample, FMath::Abs(Value));
			Sum += static_cast<double>(Value) * static_cast<double>(Value);
		}
		const double Count = FMath::Max(1, Samples);
		Stats.PeakDbfs = ToDb(static_cast<double>(Stats.PeakSample) / 32768.0);
		Stats.RmsDbfs = ToDb(std::sqrt(Sum / Count) / 32768.0);
		return Stats;
	}

	// ITU-R BS.1770-4 integrated loudness (48 kHz stereo): K-weighting, 400 ms
	// blocks with 100 ms hop, -70 LUFS absolute and -10 LU relative gates.
	double IntegratedLufs(const TArray<uint8>& Raw, uint32 Rate, int32 Channels)
	{
		const int16* Pcm = reinterpret_cast<const int16*>(Raw.GetData());
		const int64 FrameCount = Raw.Num() / static_cast<int64>(sizeof(int16) * Channels);
		if (Rate != 48000 || Channels != 2 || FrameCount <= 0)
		{
			return -144.0;
		}
		struct FBiquad
		{
			double B0, B1, B2, A1, A2;
			double S1 = 0.0;
			double S2 = 0.0;
		};
		const FBiquad ShelfInit { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 };
		const FBiquad HighPassInit { 1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621 };
		FBiquad Shelf[2] = { ShelfInit, ShelfInit };
		FBiquad HighPass[2] = { HighPassInit, HighPassInit };
		auto Filter = [](FBiquad& Biquad, double Input)
		{
			const double Output = Biquad.B0 * Input + Biquad.S1;
			Biquad.S1 = Biquad.B1 * Input - Biquad.A1 * Output + Biquad.S2;
			Biquad.S2 = Biquad.B2 * Input - Biquad.A2 * Output;
			return Output;
		};
		TArray<double> Filtered;
		Filtered.SetNumUninitialized(FrameCount * 2);
		for (int64 Frame = 0; Frame < FrameCount; ++Frame)
		{
			for (int32 Channel = 0; Channel < 2; ++Channel)
			{
				const double Input = static_cast<double>(Pcm[Frame * 2 + Channel]) / 32768.0;
				Filtered[Frame * 2 + Channel] = Filter(HighPass[Channel], Filter(Shelf[Channel], Input));
			}
		}
		const int64 BlockFrames = static_cast<int64>(Rate) * 400 / 1000;
		const int64 HopFrames = static_cast<int64>(Rate) * 100 / 1000;
		TArray<double> Energies;
		for (int64 Start = 0; Start + BlockFrames <= FrameCount; Start += HopFrames)
		{
			double Sum = 0.0;
			for (int64 Frame = Start; Frame < Start + BlockFrames; ++Frame)
			{
				const double Left = Filtered[Frame * 2];
				const double Right = Filtered[Frame * 2 + 1];
				Sum += Left * Left + Right * Right;
			}
			Energies.Add(Sum / static_cast<double>(BlockFrames));
		}
		if (Energies.IsEmpty())
		{
			return -144.0;
		}
		const double AbsoluteEnergy = std::pow(10.0, (-70.0 + 0.691) / 10.0);
		TArray<double> AboveAbsolute;
		for (const double Energy : Energies)
		{
			if (Energy > AbsoluteEnergy)
			{
				AboveAbsolute.Add(Energy);
			}
		}
		if (AboveAbsolute.IsEmpty())
		{
			return -70.0;
		}
		double Mean = 0.0;
		for (const double Energy : AboveAbsolute)
		{
			Mean += Energy;
		}
		Mean /= AboveAbsolute.Num();
		const double RelativeEnergy = Mean * 0.1;
		double GatedSum = 0.0;
		int32 GatedCount = 0;
		for (const double Energy : AboveAbsolute)
		{
			if (Energy > RelativeEnergy)
			{
				GatedSum += Energy;
				++GatedCount;
			}
		}
		if (GatedCount == 0)
		{
			return -70.0;
		}
		return -0.691 + 10.0 * std::log10(GatedSum / GatedCount);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2AudioLevelProbeTest, "WS2.Audio.Binka40Probe",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2AudioLevelProbeTest::RunTest(const FString& Parameters)
{
	const TCHAR* Tracks[] = {
		TEXT("/Game/Art/Audio/Music/SW_WS2Title_SteelAndNerve.SW_WS2Title_SteelAndNerve"),
		TEXT("/Game/Art/Audio/Music/SW_WS2Arena_LaserLikeTieFighter.SW_WS2Arena_LaserLikeTieFighter"),
		TEXT("/Game/Art/Audio/Music/SW_WS2Arena_LaserLikeTieFighterAlt.SW_WS2Arena_LaserLikeTieFighterAlt")
	};
	const TCHAR* Names[] = {
		TEXT("Title_SteelAndNerve"),
		TEXT("Arena_LaserLikeTieFighter"),
		TEXT("Arena_LaserLikeTieFighterAlt")
	};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Tracks); ++Index)
	{
		USoundWave* Wave = LoadObject<USoundWave>(nullptr, Tracks[Index], nullptr, LOAD_NoWarn);
		TestNotNull(*FString::Printf(TEXT("music asset %s loads"), Names[Index]), Wave);
		if (!Wave)
		{
			continue;
		}
		TArray<uint8> Pcm;
		uint32 Rate = 0;
		uint16 Channels = 0;
		const bool bLoaded = Wave->GetImportedSoundWaveData(Pcm, Rate, Channels);
		TestTrue(*FString::Printf(TEXT("music asset %s has imported PCM"), Names[Index]), bLoaded);
		if (!bLoaded || Rate != 48000 || Channels != 2 || Pcm.Num() < 4)
		{
			AddError(*FString::Printf(TEXT("music asset %s: rate=%u channels=%u bytes=%d"), Names[Index], Rate, Channels, Pcm.Num()));
			continue;
		}
		const int32 Frames = Pcm.Num() / static_cast<int32>(sizeof(int16) * Channels);
		FProbeStats Stats = PeakAndRms(reinterpret_cast<const int16*>(Pcm.GetData()), Pcm.Num() / static_cast<int32>(sizeof(int16)));
		Stats.Lufs = IntegratedLufs(Pcm, Rate, Channels);
		UE_LOG(LogTemp, Display,
			TEXT("BINKA40 PROBE music=%s rate=%u channels=%u frames=%d duration_s=%.3f peak_dbfs=%.2f rms_dbfs=%.2f lufs=%.2f"),
			Names[Index], Rate, Channels, Frames, static_cast<double>(Frames) / Rate,
			Stats.PeakDbfs, Stats.RmsDbfs, Stats.Lufs);
		TestTrue(*FString::Printf(TEXT("music asset %s has a plausible peak"), Names[Index]),
			Stats.PeakDbfs <= 0.05 && Stats.PeakDbfs > -20.0);
		TestTrue(*FString::Printf(TEXT("music asset %s has a plausible loudness"), Names[Index]),
			Stats.RmsDbfs > -40.0 && Stats.RmsDbfs < 0.0 && Stats.Lufs > -40.0 && Stats.Lufs < 0.0);
	}

	struct FSfxCase
	{
		WS2Audio::ESfx Cue;
		const TCHAR* Name;
	};
	const FSfxCase SfxCases[] = {
		{ WS2Audio::ESfx::Shot, TEXT("Shot") },
		{ WS2Audio::ESfx::WeaponPistol, TEXT("WeaponPistol") },
		{ WS2Audio::ESfx::Hit, TEXT("Hit") },
		{ WS2Audio::ESfx::Kill, TEXT("Kill") },
		{ WS2Audio::ESfx::HitCritical, TEXT("HitCritical") },
		{ WS2Audio::ESfx::PerfectEvade, TEXT("PerfectEvade") },
		{ WS2Audio::ESfx::LevelUp, TEXT("LevelUp") },
		{ WS2Audio::ESfx::BossWarning, TEXT("BossWarning") }
	};
	for (const FSfxCase& Case : SfxCases)
	{
		TArray<int16> Pcm;
		WS2Audio::Palette::Generate(Case.Cue, 0, Pcm);
		TestTrue(*FString::Printf(TEXT("sfx %s generates"), Case.Name), !Pcm.IsEmpty());
		if (Pcm.IsEmpty())
		{
			continue;
		}
		const FProbeStats Stats = PeakAndRms(Pcm.GetData(), Pcm.Num());
		UE_LOG(LogTemp, Display,
			TEXT("BINKA40 PROBE sfx=%s rate=%d peak_dbfs=%.2f rms_dbfs=%.2f samples=%d"),
			Case.Name, WS2Audio::Palette::SampleRate, Stats.PeakDbfs, Stats.RmsDbfs, Stats.SampleCount);
	}
	return true;
}

#endif // WITH_EDITOR
#endif // WITH_DEV_AUTOMATION_TESTS
