#pragma once

#include "CoreMinimal.h"

/** Local, display-only frame-rate measurement over a rolling two-second window. */
namespace WS2FrameRateMeter
{
	constexpr double WindowSeconds = 2.0;
	constexpr double MinimumDelta = 0.0001;
	constexpr double MaximumDelta = 0.5;

	class FWindow
	{
	public:
		void Reset();
		void Add(double NowSeconds, double DeltaSeconds);
		float AverageFps(double NowSeconds) const;
		int32 SampleCount() const { return Samples.Num(); }

	private:
		struct FSample
		{
			double Time = 0.0;
			double Delta = 0.0;
		};
		TArray<FSample, TInlineAllocator<256>> Samples;
	};

	/** Records the real frame delta of the local player controller tick. */
	void Sample();
	float AverageFps();
	/** "58 (Ø 2 s)" after a sample, or "-- (Ø 2 s)" before enough frames arrive. */
	FString ValueText();
	/** Complete readout line for the options card: "FPS · 58 (Ø 2 s)". */
	FString Line();
	void Reset();
}
