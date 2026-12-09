#include "WS2MenuAudio.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "WS2AudioMix.h"
#include "WS2PackageTrace.h"
#include "WS2Settings.h"

void WS2MenuAudio::Play(UWorld* World, ECue Cue)
{
	const float Gain = WS2Settings::EffectsGain();
	if (!World || World->GetNetMode() == NM_DedicatedServer || Gain <= 0.f ||
		!WS2Audio::Detail::HasPlaybackDevice(*World))
	{
		return;
	}

	static const TCHAR* const Paths[] =
	{
		TEXT("/Game/Art/Audio/Menu/UI_Auswahl.UI_Auswahl"),
		TEXT("/Game/Art/Audio/Menu/UI_Bestaetigen.UI_Bestaetigen"),
		TEXT("/Game/Art/Audio/Menu/UI_Zurueck.UI_Zurueck"),
		TEXT("/Game/Art/Audio/Menu/UI_Nicht_verfuegbar.UI_Nicht_verfuegbar"),
		TEXT("/Game/Art/Audio/Menu/UI_Shop_Kauf.UI_Shop_Kauf"),
		TEXT("/Game/Art/Audio/Menu/UI_Belohnung.UI_Belohnung")
	};
	const int32 Index = static_cast<int32>(Cue);
	if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, Paths[Index], nullptr, LOAD_NoWarn))
	{
		UGameplayStatics::PlaySound2D(World, Wave, 0.62f * Gain, 1.f, 0.f, nullptr, nullptr, true);
		WS2PackageTrace::Write(FString::Printf(TEXT("MENU AUDIO cue=%s gain=%.3f"), *Wave->GetName(), Gain));
	}
}
