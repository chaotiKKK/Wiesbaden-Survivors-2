#include "WS2EffectDensitySettings.h"

#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace
{
	struct FMode
	{
		const TCHAR* ConfigValue;
		const TCHAR* Label;
	};

	constexpr FMode Modes[] = {
		{TEXT("full"), TEXT("VOLL")},
		{TEXT("reduced"), TEXT("REDUZIERT")},
		{TEXT("minimal"), TEXT("MINIMAL")},
	};
	constexpr int32 ModeCount = UE_ARRAY_COUNT(Modes);
	constexpr TCHAR DensitySettingsSection[] = TEXT("WS2.Presentation");
	constexpr TCHAR DensitySettingsKey[] = TEXT("EffectDensity");

	int32 FindMode(const FString& Value)
	{
		for (int32 Index = 0; Index < ModeCount; ++Index)
		{
			if (Value.Equals(Modes[Index].ConfigValue, ESearchCase::IgnoreCase))
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	int32 LoadPreference()
	{
		FString Value;
		if (GConfig && GConfig->GetString(DensitySettingsSection, DensitySettingsKey, Value, GGameUserSettingsIni))
		{
			const int32 Stored = FindMode(Value);
			if (Stored != INDEX_NONE)
			{
				return Stored;
			}
		}
		return 0;
	}

	int32& Preference()
	{
		static int32 Index = LoadPreference();
		return Index;
	}

	int32 Override()
	{
		static const int32 Index = []()
		{
			FString Value;
			return FParse::Value(FCommandLine::Get(), TEXT("ws2effectdensity="), Value)
				? FindMode(Value) : INDEX_NONE;
		}();
		return Index;
	}

	WS2EffectDensity::ELevel EffectiveLevel()
	{
		const int32 Forced = Override();
		return static_cast<WS2EffectDensity::ELevel>(Forced == INDEX_NONE ? Preference() : Forced);
	}

	void Store(int32 Index)
	{
		if (GConfig)
		{
			GConfig->SetString(DensitySettingsSection, DensitySettingsKey, Modes[Index].ConfigValue, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}
}

WS2EffectDensity::ELevel WS2EffectDensity::Current()
{
	return EffectiveLevel();
}

const TCHAR* WS2EffectDensity::Label(ELevel Level)
{
	return Modes[FMath::Clamp(static_cast<int32>(Level), 0, ModeCount - 1)].Label;
}

const TCHAR* WS2EffectDensity::Label()
{
	return Label(Current());
}

const TCHAR* WS2EffectDensity::ConfigValue(ELevel Level)
{
	return Modes[FMath::Clamp(static_cast<int32>(Level), 0, ModeCount - 1)].ConfigValue;
}

void WS2EffectDensity::Cycle()
{
	if (IsOverridden())
	{
		return;
	}
	int32& Index = Preference();
	Index = (Index + 1) % ModeCount;
	Store(Index);
}

void WS2EffectDensity::SetLevel(ELevel Level)
{
	if (IsOverridden())
	{
		return;
	}
	int32& Index = Preference();
	Index = FMath::Clamp(static_cast<int32>(Level), 0, ModeCount - 1);
	Store(Index);
}

void WS2EffectDensity::Reset()
{
	if (IsOverridden())
	{
		return;
	}
	int32& Index = Preference();
	Index = 0;
	Store(Index);
}

bool WS2EffectDensity::IsOverridden()
{
	return Override() != INDEX_NONE;
}

int32 WS2EffectDensity::AccentBudget(ELevel Level)
{
	switch (Level)
	{
	case ELevel::Reduced: return 24;
	case ELevel::Minimal: return 12;
	default: return 48;
	}
}

int32 WS2EffectDensity::FanCount(int32 FullCount, ELevel Level)
{
	if (FullCount <= 0)
	{
		return 0;
	}
	switch (Level)
	{
	case ELevel::Reduced: return FMath::Max(1, (FullCount + 1) / 2);
	case ELevel::Minimal: return 1;
	default: return FullCount;
	}
}

bool WS2EffectDensity::AllowsSecondaryEffects(ELevel Level)
{
	return Level == ELevel::Full;
}

bool WS2EffectDensity::AllowsAccent(ELevel Level)
{
	return Level != ELevel::Minimal;
}

#if WITH_DEV_AUTOMATION_TESTS
void WS2EffectDensity::ReloadForTest()
{
	Preference() = LoadPreference();
}
#endif
