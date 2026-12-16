#include "WS2ImpactMotionSettings.h"

#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace
{
	struct FMode
	{
		const TCHAR* ConfigValue;
		const TCHAR* Label;
		float Scale;
	};

	constexpr FMode Modes[] = {
		{TEXT("full"), TEXT("KAMERAEFFEKTE VOLL"), 1.f},
		{TEXT("reduced"), TEXT("KAMERAEFFEKTE REDUZIERT"), 0.40f},
		{TEXT("off"), TEXT("KAMERAEFFEKTE AUS"), 0.f},
	};
	constexpr int32 ImpactMotionModeCount = UE_ARRAY_COUNT(Modes);
	constexpr TCHAR ImpactMotionSettingsSection[] = TEXT("WS2.Presentation");
	constexpr TCHAR ImpactMotionSettingsKey[] = TEXT("ImpactMotion");

	int32 FindMode(const FString& Value)
	{
		for (int32 Index = 0; Index < ImpactMotionModeCount; ++Index)
		{
			if (Value.Equals(Modes[Index].ConfigValue, ESearchCase::IgnoreCase))
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	int32& Preference()
	{
		static int32 Index = []()
		{
			FString Value;
			if (GConfig && GConfig->GetString(ImpactMotionSettingsSection, ImpactMotionSettingsKey, Value, GGameUserSettingsIni))
			{
				const int32 Stored = FindMode(Value);
				if (Stored != INDEX_NONE)
				{
					return Stored;
				}
			}
			return 0;
		}();
		return Index;
	}

	int32 Override()
	{
		static const int32 Index = []()
		{
			FString Value;
			return FParse::Value(FCommandLine::Get(), TEXT("ws2impactmotion="), Value)
				? FindMode(Value) : INDEX_NONE;
		}();
		return Index;
	}

	const FMode& EffectiveMode()
	{
		const int32 ForcedIndex = Override();
		return Modes[ForcedIndex == INDEX_NONE ? Preference() : ForcedIndex];
	}
}

float WS2ImpactMotion::Scale()
{
	return EffectiveMode().Scale;
}

const TCHAR* WS2ImpactMotion::Label()
{
	return EffectiveMode().Label;
}

void WS2ImpactMotion::Cycle()
{
	if (IsOverridden())
	{
		return;
	}

	int32& Index = Preference();
	Index = (Index + 1) % ImpactMotionModeCount;
	if (GConfig)
	{
		GConfig->SetString(ImpactMotionSettingsSection, ImpactMotionSettingsKey, Modes[Index].ConfigValue, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

void WS2ImpactMotion::Reset()
{
	if (IsOverridden())
	{
		return;
	}
	int32& Index = Preference();
	Index = 0;
	if (GConfig)
	{
		GConfig->SetString(ImpactMotionSettingsSection, ImpactMotionSettingsKey, Modes[Index].ConfigValue, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

bool WS2ImpactMotion::IsOverridden()
{
	return Override() != INDEX_NONE;
}
