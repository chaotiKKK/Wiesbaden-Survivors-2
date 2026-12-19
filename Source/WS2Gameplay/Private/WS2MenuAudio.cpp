#include "WS2MenuAudio.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "WS2AudioMix.h"
#include "WS2PackageTrace.h"
#include "WS2Settings.h"

namespace
{
	void PlayCue(UWorld* World, WS2MenuAudio::ECue Cue, float Gain)
	{
		Gain = FMath::Clamp(Gain, 0.f, 1.f);
		if (!World || World->GetNetMode() == NM_DedicatedServer || Gain <= 0.f ||
			!WS2Audio::Detail::HasPlaybackDevice(*World))
		{
			return;
		}
		if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, WS2MenuAudio::CueAssetPath(Cue), nullptr, LOAD_NoWarn))
		{
			UGameplayStatics::PlaySound2D(World, Wave, 0.62f * Gain, 1.f, 0.f, nullptr, nullptr, true);
			WS2PackageTrace::Write(FString::Printf(TEXT("MENU AUDIO cue=%s gain=%.3f"), *Wave->GetName(), Gain));
		}
	}
}

const TCHAR* WS2MenuAudio::CueAssetPath(ECue Cue)
{
	static const TCHAR* const Paths[] =
	{
		TEXT("/Game/Art/Audio/Menu/UI_Auswahl.UI_Auswahl"),
		TEXT("/Game/Art/Audio/Menu/UI_Bestaetigen.UI_Bestaetigen"),
		TEXT("/Game/Art/Audio/Menu/UI_Zurueck.UI_Zurueck"),
		TEXT("/Game/Art/Audio/Menu/UI_Nicht_verfuegbar.UI_Nicht_verfuegbar"),
		TEXT("/Game/Art/Audio/Menu/UI_Shop_Kauf.UI_Shop_Kauf"),
		TEXT("/Game/Art/Audio/Menu/UI_Belohnung.UI_Belohnung")
	};
	static_assert(UE_ARRAY_COUNT(Paths) == static_cast<int32>(ECue::Reward) + 1, "Every menu cue needs an asset");
	const int32 Index = FMath::Clamp(static_cast<int32>(Cue), 0, static_cast<int32>(UE_ARRAY_COUNT(Paths)) - 1);
	return Paths[Index];
}

void WS2MenuAudio::Play(UWorld* World, ECue Cue)
{
	PlayCue(World, Cue, WS2Settings::EffectsGain());
}

void WS2MenuAudio::PlayWithGain(UWorld* World, ECue Cue, float Gain)
{
	PlayCue(World, Cue, Gain);
}
