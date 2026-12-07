#include "WS2MusicWave.h"

#include "Audio.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2MusicWave, Log, All);

namespace
{
	constexpr const TCHAR* StemFiles[] = {
		TEXT("WarmerDamm_Ambience.wav"), TEXT("WarmerDamm_Pulse.wav"),
		TEXT("WarmerDamm_Pressure.wav"), TEXT("WarmerDamm_Boss.wav")
	};

	// Columns follow StemFiles, rows follow EWS2ScoreMode.
	constexpr float ModeGains[][4] = {
		{0.85f, 0.f, 0.f, 0.f},
		{0.82f, 0.70f, 0.f, 0.f},
		{0.72f, 0.86f, 0.72f, 0.f},
		{0.59f, 0.78f, 0.65f, 0.88f},
		{0.48f, 0.f, 0.f, 0.f},
		{0.20f, 0.f, 0.f, 0.f}
	};

	constexpr float WarningGain = 0.4216965f; // −7.5 dB
	constexpr float MaxMixPeak = 0.85f * 32767.f;
	static_assert(UE_ARRAY_COUNT(ModeGains) == static_cast<int32>(EWS2ScoreMode::Pause) + 1);

	constexpr int32 FadeFrames(int32 Milliseconds)
	{
		return UWS2MusicWave::SampleRateHz * Milliseconds / 1000;
	}

	bool LoadStem(const FString& Path, int32 Channels, int32 Samples, TArray<int16>& Out)
	{
		TArray<uint8> Bytes;
		const int32 PayloadBytes = Samples * sizeof(int16);
		if (!FFileHelper::LoadFileToArray(Bytes, *Path) || Bytes.Num() < PayloadBytes + 44)
		{
			UE_LOG(LogWS2MusicWave, Warning, TEXT("Missing or incomplete score stem %s"), *Path);
			return false;
		}

		FWaveModInfo Info;
		const uint8* End = Bytes.GetData() + Bytes.Num();
		if (!Info.ReadWaveInfo(Bytes.GetData(), Bytes.Num()) ||
			*Info.pFormatTag != FWaveModInfo::WAVE_INFO_FORMAT_PCM ||
			*Info.pChannels != Channels || *Info.pBitsPerSample != 16 ||
			*Info.pSamplesPerSec != UWS2MusicWave::SampleRateHz ||
			Info.SampleDataSize != static_cast<uint32>(PayloadBytes) ||
			Info.SampleDataStart < Bytes.GetData() || Info.SampleDataStart > End - PayloadBytes)
		{
			UE_LOG(LogWS2MusicWave, Warning, TEXT("Score stem %s is not a full-length stereo PCM16 WAV at %d Hz"),
				*Path, UWS2MusicWave::SampleRateHz);
			return false;
		}

		Out.SetNumUninitialized(Samples);
		FMemory::Memcpy(Out.GetData(), Info.SampleDataStart, PayloadBytes);
		return true;
	}
}

bool UWS2MusicWave::Initialize(int32 StartFrame)
{
	check(IsInGameThread());
	const uint32 State = RequestedState.Load();
	if (State & ReadyFlag)
	{
		return false;
	}

	static_assert(StemCount == UE_ARRAY_COUNT(StemFiles));
	static_assert(StemCount == UE_ARRAY_COUNT(ModeGains[0]));
	constexpr int32 Samples = LoopFrames * Channels;
	TArray<int16> Loaded[StemCount];
	const FString Directory = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("Music"));
	for (int32 Stem = 0; Stem < StemCount; ++Stem)
	{
		if (!LoadStem(FPaths::Combine(Directory, StemFiles[Stem]), Channels, Samples, Loaded[Stem]))
		{
			return false;
		}
	}

	// Bound all fade combinations, even if a modded stem arrives at full scale.
	float PeakBudget = 0.f;
	for (int32 Stem = 0; Stem < StemCount; ++Stem)
	{
		int32 Peak = 0;
		for (const int16 Sample : Loaded[Stem])
		{
			Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Sample)));
		}
		float MaxGain = 0.f;
		for (const auto& Gains : ModeGains)
		{
			MaxGain = FMath::Max(MaxGain, Gains[Stem]);
		}
		PeakBudget += Peak * MaxGain;
		Stems[Stem] = MoveTemp(Loaded[Stem]);
	}
	HeadroomGain = FMath::Min(1.f, MaxMixPeak / FMath::Max(1.f, PeakBudget));

	NumChannels = Channels;
	SetSampleRate(SampleRateHz);
	Duration = static_cast<float>(LoopFrames) / SampleRateHz;
	bLooping = true;
	VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
	FrameCursor = ((StartFrame % LoopFrames) + LoopFrames) % LoopFrames;
	RequestedState.Store(State | ReadyFlag);
	return true;
}

void UWS2MusicWave::SetScoreMode(EWS2ScoreMode Mode)
{
	check(IsInGameThread());
	const uint32 ModeIndex = static_cast<uint32>(Mode);
	if (ModeIndex <= static_cast<uint32>(EWS2ScoreMode::Pause))
	{
		const uint32 State = RequestedState.Load();
		RequestedState.Store((State & ~ModeMask) | ModeIndex);
	}
}

void UWS2MusicWave::SetWarningDuck(bool bActive)
{
	check(IsInGameThread());
	const uint32 State = RequestedState.Load();
	RequestedState.Store(bActive ? (State | DuckFlag) : (State & ~DuckFlag));
}

int32 UWS2MusicWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
	// Unreal requests interleaved samples and expects the number of samples back.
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

	const EWS2ScoreMode Mode = static_cast<EWS2ScoreMode>(State & ModeMask);
	if (!bRenderingStarted)
	{
		SetModeTarget(Mode);
		bRenderingStarted = true;
	}

	const bool bNewDuck = (State & DuckFlag) != 0;
	if (bNewDuck != bDucking)
	{
		bDucking = bNewDuck;
		DuckGain.SetTarget(bDucking ? WarningGain : 1.f, FadeFrames(bDucking ? 36 : 330));
	}

	const bool bImmediate = Mode == EWS2ScoreMode::Shop || Mode == EWS2ScoreMode::Pause;
	if (bImmediate && Mode != ActiveMode)
	{
		SetModeTarget(Mode);
	}
	int32 FramesToModeSwitch = (Mode != ActiveMode)
		? (FramesPerBeat - FrameCursor % FramesPerBeat) % FramesPerBeat
		: Frames;

	const int32 SampleCount = Frames * Channels;
	OutAudio.SetNumUninitialized(SampleCount * sizeof(int16), EAllowShrinking::No);
	int16* Output = reinterpret_cast<int16*>(OutAudio.GetData());
	for (int32 Frame = 0; Frame < Frames; ++Frame)
	{
		if (Frame == FramesToModeSwitch)
		{
			SetModeTarget(Mode);
		}

		const int32 StemIndex = FrameCursor * Channels;
		float Left = 0.f, Right = 0.f;
		for (int32 Stem = 0; Stem < StemCount; ++Stem)
		{
			const float Gain = StemGains[Stem].Advance();
			Left += Stems[Stem][StemIndex] * Gain;
			Right += Stems[Stem][StemIndex + 1] * Gain;
		}

		const float Gain = DuckGain.Advance() * HeadroomGain;
		*Output++ = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Left * Gain), -32768, 32767));
		*Output++ = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Right * Gain), -32768, 32767));
		if (++FrameCursor == LoopFrames)
		{
			FrameCursor = 0;
		}
	}
	return SampleCount;
}

void UWS2MusicWave::SetModeTarget(EWS2ScoreMode Mode)
{
	ActiveMode = Mode;
	const int32 TransitionMs = Mode == EWS2ScoreMode::Pause ? 160 : (Mode == EWS2ScoreMode::Shop ? 240 : 400);
	const float* Gains = ModeGains[static_cast<int32>(Mode)];
	for (int32 Stem = 0; Stem < StemCount; ++Stem)
	{
		StemGains[Stem].SetTarget(Gains[Stem], FadeFrames(TransitionMs));
	}
}

void UWS2MusicWave::FGainRamp::SetTarget(float Gain, int32 Frames)
{
	Target = Gain;
	Remaining = Frames;
	Step = (Target - Current) / Remaining;
}

float UWS2MusicWave::FGainRamp::Advance()
{
	const float Gain = Current;
	if (Remaining > 0)
	{
		Current = --Remaining > 0 ? Current + Step : Target;
	}
	return Gain;
}
