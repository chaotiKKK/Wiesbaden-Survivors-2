#include "WS2FrameRateMeter.h"

#include "HAL/PlatformTime.h"
#include "Misc/App.h"

namespace
{
	WS2FrameRateMeter::FWindow& Window()
	{
		static WS2FrameRateMeter::FWindow Value;
		return Value;
	}
}

void WS2FrameRateMeter::FWindow::Reset()
{
	Samples.Reset();
}

void WS2FrameRateMeter::FWindow::Add(double NowSeconds, double DeltaSeconds)
{
	if (!FMath::IsFinite(NowSeconds) || !FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0)
	{
		return;
	}
	if (!Samples.IsEmpty() && NowSeconds < Samples.Last().Time)
	{
		Samples.Reset();
	}
	const double Delta = FMath::Clamp(DeltaSeconds, MinimumDelta, MaximumDelta);
	FSample& Sample = Samples.AddDefaulted_GetRef();
	Sample.Time = NowSeconds;
	Sample.Delta = Delta;
	const double Cutoff = NowSeconds - WindowSeconds;
	int32 Remove = 0;
	while (Remove < Samples.Num() && Samples[Remove].Time < Cutoff)
	{
		++Remove;
	}
	if (Remove > 0)
	{
		Samples.RemoveAt(0, Remove, EAllowShrinking::No);
	}
}

float WS2FrameRateMeter::FWindow::AverageFps(double NowSeconds) const
{
	if (Samples.IsEmpty())
	{
		return 0.f;
	}
	const double Cutoff = NowSeconds - WindowSeconds;
	double Sum = 0.0;
	int32 Count = 0;
	for (const FSample& Sample : Samples)
	{
		if (Sample.Time >= Cutoff && Sample.Delta > 0.0)
		{
			Sum += Sample.Delta;
			++Count;
		}
	}
	return Count > 0 && Sum > 0.0 ? static_cast<float>(Count / Sum) : 0.f;
}

void WS2FrameRateMeter::Sample()
{
	Window().Add(FPlatformTime::Seconds(), FApp::GetDeltaTime());
}

float WS2FrameRateMeter::AverageFps()
{
	return Window().AverageFps(FPlatformTime::Seconds());
}

FString WS2FrameRateMeter::ValueText()
{
	const float Average = AverageFps();
	return Average >= 1.f
		? FString::Printf(TEXT("%d (Ø 2 s)"), FMath::RoundToInt(Average))
		: FString(TEXT("-- (Ø 2 s)"));
}

FString WS2FrameRateMeter::Line()
{
	return FString::Printf(TEXT("FPS · %s"), *ValueText());
}

void WS2FrameRateMeter::Reset()
{
	Window().Reset();
}
