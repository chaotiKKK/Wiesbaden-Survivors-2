#include "WS2MusicSubsystem.h"

#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "WS2AudioMix.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Music, Log, All);

namespace
{
	constexpr float MusicVolume = 0.34f;
	constexpr double FixtureModeSeconds = 5.0;
	constexpr TCHAR MusicSettingsSection[] = TEXT("WS2.Audio");
	constexpr TCHAR MusicSetting[] = TEXT("MusicEnabled");

	bool& MusicPreference()
	{
		static bool bEnabled = []
		{
			bool bStored = true;
			if (GConfig)
			{
				GConfig->GetBool(MusicSettingsSection, MusicSetting, bStored, GGameUserSettingsIni);
			}
			return bStored;
		}();
		return bEnabled;
	}

	bool MusicAllowedByCommandLine()
	{
		static const bool bAllowed = []
		{
			int32 Music = 1;
			int32 WeaponIsolation = 0;
			FParse::Value(FCommandLine::Get(), TEXT("ws2music="), Music);
			FParse::Value(FCommandLine::Get(), TEXT("ws2weaponaudioproof="), WeaponIsolation);
			return Music > 0 && WeaponIsolation == 0;
		}();
		return bAllowed;
	}

	bool TraceMusic()
	{
		static const bool bTrace = []
		{
			int32 Requested = 0;
			FParse::Value(FCommandLine::Get(), TEXT("ws2musictrace="), Requested);
			return Requested > 0;
		}();
		return bTrace;
	}

	const TCHAR* ModeName(EWS2ScoreMode Mode)
	{
		switch (Mode)
		{
		case EWS2ScoreMode::Skirmish: return TEXT("skirmish");
		case EWS2ScoreMode::Pressure: return TEXT("pressure");
		case EWS2ScoreMode::Boss: return TEXT("boss");
		case EWS2ScoreMode::Shop: return TEXT("shop");
		case EWS2ScoreMode::Pause: return TEXT("pause");
		default: return TEXT("calm");
		}
	}

	EWS2ScoreMode FixtureMode(double Seconds)
	{
		static constexpr EWS2ScoreMode Sequence[] = {
			EWS2ScoreMode::Calm, EWS2ScoreMode::Skirmish, EWS2ScoreMode::Pressure,
			EWS2ScoreMode::Boss, EWS2ScoreMode::Shop, EWS2ScoreMode::Pause, EWS2ScoreMode::Calm
		};
		constexpr int32 ModeCount = UE_ARRAY_COUNT(Sequence);
		const int32 Index = FMath::Clamp(FMath::FloorToInt(Seconds / FixtureModeSeconds), 0, ModeCount - 1);
		return Sequence[Index];
	}
}

bool UWS2MusicSubsystem::IsMusicEnabled()
{
	return MusicPreference();
}

void UWS2MusicSubsystem::SetMusicEnabled(bool bEnabled)
{
	if (MusicPreference() == bEnabled)
	{
		return;
	}
	MusicPreference() = bEnabled;
	if (GConfig)
	{
		GConfig->SetBool(MusicSettingsSection, MusicSetting, bEnabled, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

bool UWS2MusicSubsystem::IsFixtureRequested(const UWorld* World)
{
	static const bool bRequested = []
	{
		int32 Requested = 0;
		FParse::Value(FCommandLine::Get(), TEXT("ws2musicproof="), Requested);
		return Requested > 0;
	}();
	return bRequested && World && World->GetNetMode() == NM_Standalone;
}

bool UWS2MusicSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool UWS2MusicSubsystem::IsTickable() const
{
	return IsInitialized() && HasCalledBeginPlay() && !bEndingWorld && MusicAllowedByCommandLine();
}

TStatId UWS2MusicSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UWS2MusicSubsystem, STATGROUP_Tickables);
}

void UWS2MusicSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (MusicAllowedByCommandLine() && IsMusicEnabled() && InWorld.GetNetMode() != NM_DedicatedServer &&
		WS2Audio::Detail::HasPlaybackDevice(InWorld))
	{
		PrepareWave();
	}
}

void UWS2MusicSubsystem::OnWorldEndPlay(UWorld& InWorld)
{
	bEndingWorld = true;
	StopPlayback(false);
	Super::OnWorldEndPlay(InWorld);
}

void UWS2MusicSubsystem::Deinitialize()
{
	StopPlayback(false);
	Super::Deinitialize();
}

bool UWS2MusicSubsystem::PrepareWave()
{
	if (Wave)
	{
		return true;
	}
	if (bLoadFailed)
	{
		return false;
	}
	UWS2MusicWave* Prepared = NewObject<UWS2MusicWave>(this);
	if (!Prepared->Initialize())
	{
		bLoadFailed = true;
		UE_LOG(LogWS2Music, Warning, TEXT("Adaptive score could not load its four stems."));
		if (TraceMusic())
		{
			WS2PackageTrace::Write(TEXT("MUSIC ERROR reason=stem-load"));
		}
		return false;
	}
	Wave = Prepared;
	return true;
}

void UWS2MusicSubsystem::StopPlayback(bool bFade)
{
	if (!bFade)
	{
		if (UAudioComponent* Retiring = FadingPlayback.Get())
		{
			Retiring->Stop();
		}
		FadingPlayback.Reset();
	}
	if (Playback)
	{
		if (bFade)
		{
			FadingPlayback = Playback.Get();
			Playback->FadeOut(0.24f, 0.f);
		}
		else
		{
			Playback->Stop();
		}
		Playback = nullptr;
		Wave = nullptr;
	}
	else if (!bFade)
	{
		Wave = nullptr;
	}
	bWarningDucked = false;
	CurrentRunSerial = INDEX_NONE;
}

bool UWS2MusicSubsystem::StartPlayback(const AWS2GameState& State, EWS2ScoreMode Mode, double Now, bool bFixture)
{
	if (Now < RetryAt || !PrepareWave())
	{
		return false;
	}
	if (UAudioComponent* Retiring = FadingPlayback.Get())
	{
		Retiring->Stop();
	}
	FadingPlayback.Reset();
	Playback = UGameplayStatics::CreateSound2D(GetWorld(), Wave, MusicVolume);
	if (!Playback)
	{
		RetryAt = Now + 1.0;
		return false;
	}
	Playback->SetUISound(true);
	CurrentRunSerial = State.RunSerial;
	CurrentMode = Mode;
	StartedAt = Now;
	Wave->SetScoreMode(Mode);
	Playback->FadeIn(0.12f, 1.f);
	if (TraceMusic())
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("MUSIC START startFrame=0 sampleRate=%d frames=%d mode=%s time=%.6f run=%d"),
			UWS2MusicWave::SampleRateHz, UWS2MusicWave::LoopFrames, ModeName(Mode), Now, CurrentRunSerial));
	}
	TraceMode(State, Now, bFixture);
	return true;
}

EWS2ScoreMode UWS2MusicSubsystem::GetGameModeForScore(const AWS2GameState& State) const
{
	if (UGameplayStatics::IsGamePaused(GetWorld()))
	{
		return EWS2ScoreMode::Pause;
	}
	if (State.bShopOpen && !State.bWaveActive)
	{
		return EWS2ScoreMode::Shop;
	}
	if (State.bBossAlive)
	{
		return EWS2ScoreMode::Boss;
	}
	if (!State.bWaveActive || State.AliveEnemies <= 0)
	{
		return EWS2ScoreMode::Calm;
	}

	const int32 EnterPressure = 10 + 3 * FMath::Max(0, State.NumPlayers() - 1);
	const int32 Threshold = CurrentMode == EWS2ScoreMode::Pressure ? EnterPressure - 3 : EnterPressure;
	return State.AliveEnemies >= Threshold ? EWS2ScoreMode::Pressure : EWS2ScoreMode::Skirmish;
}

void UWS2MusicSubsystem::TraceMode(const AWS2GameState& State, double Now, bool bFixture) const
{
	if (TraceMusic())
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("MUSIC MODE mode=%s time=%.6f source=%s wave=%d alive=%d"), ModeName(CurrentMode), Now,
			bFixture ? TEXT("fixture") : TEXT("game"), State.Wave, State.AliveEnemies));
	}
}

void UWS2MusicSubsystem::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer || !WS2Audio::Detail::HasPlaybackDevice(*World))
	{
		return;
	}
	const AWS2GameState* State = World->GetGameState<AWS2GameState>();
	// The start flag can be visible before the first populated game-state snapshot.
	if (!IsMusicEnabled() || !State || !State->bRunStarted || State->RunSerial <= 0 ||
		State->Outcome != EWS2RunOutcome::InProgress)
	{
		StopPlayback(true);
		return;
	}

	if (Playback && (!Playback->IsPlaying() || State->RunSerial != CurrentRunSerial))
	{
		StopPlayback(false);
	}
	const bool bFixture = IsFixtureRequested(World);
	const double Now = FPlatformTime::Seconds();
	const EWS2ScoreMode Desired = bFixture ? FixtureMode(Playback ? Now - StartedAt : 0.0) : GetGameModeForScore(*State);
	if (!Playback && !StartPlayback(*State, Desired, Now, bFixture))
	{
		return;
	}
	if (CurrentMode != Desired)
	{
		CurrentMode = Desired;
		Wave->SetScoreMode(Desired);
		TraceMode(*State, Now, bFixture);
	}

	const UWS2AudioMixSubsystem* Mix = World->GetSubsystem<UWS2AudioMixSubsystem>();
	const bool bDuck = !bFixture && Mix && Mix->IsCombatDucked();
	if (bWarningDucked != bDuck)
	{
		bWarningDucked = bDuck;
		Wave->SetWarningDuck(bDuck);
		if (TraceMusic())
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("MUSIC DUCK active=%d gainDb=%.2f time=%.6f"),
				bDuck ? 1 : 0, bDuck ? -7.5 : 0.0, Now));
		}
	}
}
