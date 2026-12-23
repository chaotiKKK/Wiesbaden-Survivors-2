#include "WS2AutoQuality.h"

#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace
{
	constexpr TCHAR AutoQualitySection[] = TEXT("WS2.Graphics");
	constexpr TCHAR AutoQualityKey[] = TEXT("AutoQuality");

	bool LoadPreference()
	{
		bool bValue = true;
		if (GConfig && GConfig->GetBool(AutoQualitySection, AutoQualityKey, bValue, GGameUserSettingsIni))
		{
			return bValue;
		}
		return true;
	}

	bool& Preference()
	{
		static bool bValue = LoadPreference();
		return bValue;
	}

	bool OverrideValue(bool& OutEnabled)
	{
		static const int32 Forced = []()
		{
			int32 Value = 0;
			return FParse::Value(FCommandLine::Get(), TEXT("ws2autoquality="), Value) ? (Value != 0 ? 1 : 0) : -1;
		}();
		if (Forced < 0)
		{
			return false;
		}
		OutEnabled = Forced != 0;
		return true;
	}

	void Store(bool bEnabled)
	{
		if (GConfig)
		{
			GConfig->SetBool(AutoQualitySection, AutoQualityKey, bEnabled, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}
}

int32 WS2AutoQuality::QualityLevelForTier(int32 Tier)
{
	return FMath::Clamp(Tier, MinTier, MaxTier);
}

const TCHAR* WS2AutoQuality::Label()
{
	return Enabled() ? TEXT("AN") : TEXT("AUS");
}

bool WS2AutoQuality::Enabled()
{
	bool bForced = true;
	if (OverrideValue(bForced))
	{
		return bForced;
	}
	return Preference();
}

bool WS2AutoQuality::IsOverridden()
{
	bool bUnused = true;
	return OverrideValue(bUnused);
}

void WS2AutoQuality::SetEnabled(bool bEnable)
{
	if (IsOverridden())
	{
		return;
	}
	Preference() = bEnable;
	Store(bEnable);
}

bool WS2AutoQuality::Toggle()
{
	const bool bNext = !Enabled();
	SetEnabled(bNext);
	return Enabled();
}

void WS2AutoQuality::Reset()
{
	if (IsOverridden())
	{
		return;
	}
	Preference() = true;
	Store(true);
}

#if WITH_DEV_AUTOMATION_TESTS
void WS2AutoQuality::ReloadForTest()
{
	Preference() = LoadPreference();
}
#endif

WS2AutoQuality::FController::FController()
{
	Reset(2);
}

WS2AutoQuality::FController::FController(int32 InTier)
{
	Reset(InTier);
}

void WS2AutoQuality::FController::Reset(int32 InTier)
{
	CurrentTier = FMath::Clamp(InTier, MinTier, MaxTier);
	Elapsed = 0.0;
	WindowElapsed = 0.0;
	WindowMs = 0.0;
	WorstFrameMs = 0.0;
	WindowFrames = 0;
	Cooldown = 0.0;
	AverageFrameMs = 0.0;
}

WS2AutoQuality::FDecision WS2AutoQuality::FController::Observe(double DeltaSeconds)
{
	FDecision Decision;
	Decision.Tier = CurrentTier;
	Decision.AverageFrameMs = AverageFrameMs;

	if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0)
	{
		return Decision;
	}
	// A long hitch is still a slow frame, but one absurd delta must not poison
	// the whole window, so cap the contribution at one second.
	const double Delta = FMath::Min(DeltaSeconds, 1.0);
	Elapsed += Delta;
	if (Elapsed < WarmupSeconds)
	{
		return Decision;
	}
	if (Cooldown > 0.0)
	{
		Cooldown = FMath::Max(0.0, Cooldown - Delta);
		WindowElapsed = 0.0;
		WindowMs = 0.0;
		WorstFrameMs = 0.0;
		WindowFrames = 0;
		return Decision;
	}

	WindowElapsed += Delta;
	WindowMs += Delta * 1000.0;
	WorstFrameMs = FMath::Max(WorstFrameMs, Delta * 1000.0);
	++WindowFrames;
	if (WindowElapsed < WindowSeconds)
	{
		return Decision;
	}

	AverageFrameMs = WindowMs / FMath::Max(1, WindowFrames);
	Decision.WorstFrameMs = WorstFrameMs;
	const double WindowWorstMs = WorstFrameMs;
	WindowElapsed = 0.0;
	WindowMs = 0.0;
	WorstFrameMs = 0.0;
	WindowFrames = 0;

	if (CurrentTier > MinTier && AverageFrameMs > DowngradeFrameMs)
	{
		--CurrentTier;
		Cooldown = CooldownSeconds;
		Decision.Tier = CurrentTier;
		Decision.bChanged = true;
		Decision.AverageFrameMs = AverageFrameMs;
		Decision.Reason = TEXT("slow");
	}
	else if (CurrentTier > MinTier && WindowWorstMs >= HitchFrameMs)
	{
		// A single long hitch is visible even when the average stays near 60 fps.
		--CurrentTier;
		Cooldown = CooldownSeconds;
		Decision.Tier = CurrentTier;
		Decision.bChanged = true;
		Decision.AverageFrameMs = AverageFrameMs;
		Decision.Reason = TEXT("hitch");
	}
	else if (CurrentTier < MaxTier && AverageFrameMs < UpgradeFrameMs && WindowWorstMs < HitchFrameMs)
	{
		++CurrentTier;
		Cooldown = CooldownSeconds;
		Decision.Tier = CurrentTier;
		Decision.bChanged = true;
		Decision.AverageFrameMs = AverageFrameMs;
		Decision.Reason = TEXT("fast");
	}
	return Decision;
}
