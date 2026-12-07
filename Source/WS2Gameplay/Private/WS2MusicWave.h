#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "Templates/Atomic.h"
#include "WS2MusicWave.generated.h"

enum class EWS2ScoreMode : uint8
{
	Calm,
	Skirmish,
	Pressure,
	Boss,
	Shop,
	Pause
};

/** Four aligned music stems rendered through a single stereo voice. */
UCLASS()
class UWS2MusicWave : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	static constexpr int32 SampleRateHz = 24000;
	static constexpr int32 FramesPerBeat = SampleRateHz * 60 / 128;
	static constexpr int32 LoopFrames = FramesPerBeat * 4 * 16;

	/** Load on the game thread before starting playback. Use one wave per component. */
	bool Initialize(int32 StartFrame = 0);
	void SetScoreMode(EWS2ScoreMode Mode);
	void SetWarningDuck(bool bActive);

protected:
	int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;

private:
	static constexpr int32 StemCount = 4;
	static constexpr int32 Channels = 2;
	static constexpr uint32 ModeMask = 0xff;
	static constexpr uint32 DuckFlag = 1u << 8;
	static constexpr uint32 ReadyFlag = 1u << 9;

	struct FGainRamp
	{
		float Current = 0.f;
		float Target = 0.f;
		float Step = 0.f;
		int32 Remaining = 0;

		void SetTarget(float Gain, int32 Frames);
		float Advance();
	};

	void SetModeTarget(EWS2ScoreMode Mode);

	// Controls are written on the game thread and consumed as one value per audio callback.
	TAtomic<uint32> RequestedState{static_cast<uint32>(EWS2ScoreMode::Calm)};
	TArray<int16> Stems[StemCount];
	float HeadroomGain = 1.f;

	// After Initialize, only the audio callback advances or modifies playback state.
	FGainRamp StemGains[StemCount];
	FGainRamp DuckGain{1.f, 1.f, 0.f, 0};
	EWS2ScoreMode ActiveMode = EWS2ScoreMode::Calm;
	int32 FrameCursor = 0;
	bool bRenderingStarted = false;
	bool bDucking = false;
};
