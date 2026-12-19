#include "WS2MusicSubsystem.h"

#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Sound/SoundWave.h"
#include "WS2AudioMix.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2Settings.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogWS2Music, Log, All);

namespace
{
	constexpr float MusicVolume = 0.34f;
	constexpr float TitleMusicVolume = 0.46f;
	constexpr float SawMusicDuckDb = -5.5f;
	constexpr float WarningMusicDuckDb = -7.5f;
	constexpr float SawMusicAttack = 0.035f;
	constexpr float SawMusicRelease = 0.22f;

	float CombatMusicGainDb(float ContextGainDb, bool bWarning, bool bSawFocus)
	{
		return FMath::Min3(ContextGainDb, bWarning ? WarningMusicDuckDb : 0.f, bSawFocus ? SawMusicDuckDb : 0.f);
	}
	constexpr int32 TitleTrack = 0;
	constexpr int32 FirstArenaTrack = 1;
	constexpr int32 SecondArenaTrack = 2;
	constexpr int32 NewTitleTrack = 3;
	constexpr int32 StudioTrack = 4;
	constexpr int32 ShopTrack = 5;
	constexpr int32 PauseTrack = 6;

	ERecordedContext ScoreContext(bool bRun, bool bStudio, bool bPause, bool bShop, bool bResult)
	{
		if (!bRun)
		{
			return bStudio ? ERecordedContext::Studio : ERecordedContext::Title;
		}
		if (bResult)
		{
			return ERecordedContext::Result;
		}
		if (bPause)
		{
			return ERecordedContext::Pause;
		}
		return bShop ? ERecordedContext::Shop : ERecordedContext::Arena;
	}

	float RecordedContextGainDb(ERecordedContext Context, int32 Track)
	{
		if (Context == ERecordedContext::Pause && Track != PauseTrack)
		{
			return -9.f;
		}
		if (Context == ERecordedContext::Shop && Track != ShopTrack)
		{
			return -5.f;
		}
		return 0.f;
	}

	bool IsTitleTrack(int32 Track)
	{
		return Track == TitleTrack || Track == NewTitleTrack || Track == StudioTrack;
	}

	const TCHAR* ContextName(ERecordedContext Context)
	{
		switch (Context)
		{
		case ERecordedContext::Studio: return TEXT("studio");
		case ERecordedContext::Title: return TEXT("title");
		case ERecordedContext::Shop: return TEXT("shop");
		case ERecordedContext::Pause: return TEXT("pause");
		case ERecordedContext::Result: return TEXT("result");
		default: return TEXT("arena");
		}
	}
	const TCHAR* const RecordedTracks[] = {
		TEXT("/Game/Art/Audio/Music/SW_WS2Title_SteelAndNerve.SW_WS2Title_SteelAndNerve"),
		TEXT("/Game/Art/Audio/Music/SW_WS2Arena_LaserLikeTieFighter.SW_WS2Arena_LaserLikeTieFighter"),
		TEXT("/Game/Art/Audio/Music/SW_WS2Arena_LaserLikeTieFighterAlt.SW_WS2Arena_LaserLikeTieFighterAlt"),
		TEXT("/Game/Art/Audio/Menu/Hauptmenue_Abend_ueber_Wiesbaden.Hauptmenue_Abend_ueber_Wiesbaden"),
		TEXT("/Game/Art/Audio/Menu/Intro_Studiologo.Intro_Studiologo"),
		TEXT("/Game/Art/Audio/Menu/Shop_Durchatmen.Shop_Durchatmen"),
		TEXT("/Game/Art/Audio/Menu/Pause_Echo_ueber_dem_Damm.Pause_Echo_ueber_dem_Damm")
	};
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
			const bool bProofWithMusic = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponaudiomusic"));
			return Music > 0 && (WeaponIsolation == 0 || bProofWithMusic);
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
	if (!bFade || Playback)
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
	bSawDucked = false;
	CurrentRunSerial = INDEX_NONE;
	RecordedTrackIndex = INDEX_NONE;
	RecordedContext = ERecordedContext::None;
	RecordedGainDb = 0.f;
}

void UWS2MusicSubsystem::RecordSawFocus(bool bSawFocus, float GainDb, double Now)
{
	if (bSawDucked != bSawFocus)
	{
		bSawDucked = bSawFocus;
		if (TraceMusic())
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("MUSIC SAW active=%d gainDb=%.2f time=%.6f"),
				bSawFocus ? 1 : 0, GainDb, Now));
		}
	}
}

bool UWS2MusicSubsystem::TickRecordedMusic(const AWS2GameState* State, double Now, bool bSawFocus)
{
	const bool bTitle = !State || !State->bRunStarted;
	const int32 RunSerial = bTitle ? INDEX_NONE : State->RunSerial;
	if (!bTitle && RunSerial <= 0)
	{
		StopPlayback(true);
		return true;
	}
	const bool bResult = !bTitle && State->Outcome != EWS2RunOutcome::InProgress;

	const bool bPaused = !bResult && (bLocalRunMenuOpen || UGameplayStatics::IsGamePaused(GetWorld()));
	const bool bShop = !bResult && State && State->bShopOpen && !State->bWaveActive;
	const ERecordedContext Desired = ScoreContext(!bTitle, bStudioIntroActive, bPaused, bShop, bResult);
	if (Desired != ERecordedContext::Arena && RecordedContext == ERecordedContext::Arena
		&& Playback && Playback->IsPlaying() && RunSerial == CurrentRunSerial)
	{
		ArenaResumeRun = RunSerial;
		ArenaResumeTrack = RecordedTrackIndex;
		ArenaResumeSeconds = TrackStartSeconds + static_cast<float>(Now - TrackStartedAt);
	}
	const bool bSameContext = RecordedTrackIndex != INDEX_NONE && CurrentRunSerial == RunSerial && RecordedContext == Desired;
	const bool bPlaying = bSameContext && Playback && Playback->IsPlaying();
	if (!bPlaying && bSameContext && Desired == ERecordedContext::Studio)
	{
		return true; // An idle frame at the end of the splash never restarts its one-shot.
	}
	const bool bResumeArena = Desired == ERecordedContext::Arena && ArenaResumeRun == RunSerial
		&& ArenaResumeTrack != INDEX_NONE;
	const int32 ArenaTrack = bResumeArena ? ArenaResumeTrack
		: (bSameContext && RecordedTrackIndex == FirstArenaTrack ? SecondArenaTrack : FirstArenaTrack);
	int32 Track = ArenaTrack;
	int32 Alternate = ArenaTrack == FirstArenaTrack ? SecondArenaTrack : FirstArenaTrack;
	switch (Desired)
	{
	case ERecordedContext::Studio: Track = StudioTrack; Alternate = INDEX_NONE; break;
	// The supplied song is the preferred title theme; do not fall back to the
	// synthetic menu loop if the recording is unavailable.
	case ERecordedContext::Title: Track = TitleTrack; Alternate = INDEX_NONE; break;
	case ERecordedContext::Shop: Track = ShopTrack; Alternate = ArenaTrack; break;
	case ERecordedContext::Pause: Track = PauseTrack; Alternate = ArenaTrack; break;
	case ERecordedContext::Result: Track = NewTitleTrack; Alternate = INDEX_NONE; break;
	default: break;
	}

	const UWS2AudioMixSubsystem* Mix = GetWorld()->GetSubsystem<UWS2AudioMixSubsystem>();
	const bool bDuck = !bTitle && !bResult && Mix && Mix->IsCombatDucked();
	if (bPlaying)
	{
		Track = RecordedTrackIndex;
	}
	float GainDb = CombatMusicGainDb(RecordedContextGainDb(Desired, Track), bDuck, bSawFocus);

	if (!bPlaying)
	{
		USoundWave* TrackWave = nullptr;
		const int32 Candidates[] = {Track, Alternate};
		for (const int32 Candidate : Candidates)
		{
			Track = Candidate;
			if (Track == INDEX_NONE || MissingTracks.Contains(Track))
			{
				continue;
			}
			if (Now < RetryAt)
			{
				return true;
			}
			TrackWave = LoadObject<USoundWave>(nullptr, RecordedTracks[Track], nullptr, LOAD_NoWarn);
			if (TrackWave)
			{
				break;
			}
			MissingTracks.Add(Track);
			UE_LOG(LogWS2Music, Warning, TEXT("Music track unavailable: %s"), RecordedTracks[Track]);
		}
		if (!TrackWave)
		{
			if (RecordedTrackIndex != INDEX_NONE)
			{
				StopPlayback(true);
			}
			return Desired == ERecordedContext::Studio;
		}

		// Loading may select the arena fallback, whose menu attenuation differs.
		GainDb = CombatMusicGainDb(RecordedContextGainDb(Desired, Track), bDuck, bSawFocus);
		StopPlayback(true);
		Playback = UGameplayStatics::CreateSound2D(GetWorld(), TrackWave, UserGain * (IsTitleTrack(Track) ? TitleMusicVolume : MusicVolume));
		if (!Playback)
		{
			RetryAt = Now + 1.0;
			return true;
		}
		Playback->SetUISound(true);
		TrackStartSeconds = bResumeArena && Track == ArenaResumeTrack
			? FMath::Clamp(ArenaResumeSeconds, 0.f, FMath::Max(0.f, TrackWave->Duration - 0.75f)) : 0.f;
		TrackStartedAt = Now;
		if (bResumeArena)
		{
			ArenaResumeTrack = INDEX_NONE;
		}
		Playback->FadeIn(0.35f, FMath::Pow(10.f, GainDb / 20.f), TrackStartSeconds);
		RecordedTrackIndex = Track;
		RecordedContext = Desired;
		CurrentRunSerial = RunSerial;
		RecordedGainDb = GainDb;
		if (TraceMusic())
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("MUSIC TRACK context=%s track=%s seconds=%.3f gainDb=%.2f time=%.6f run=%d"),
				ContextName(Desired), *TrackWave->GetName(), TrackWave->Duration, GainDb, Now, RunSerial));
		}
	}
	else if (RecordedGainDb != GainDb)
	{
		float AdjustSeconds = GainDb < RecordedGainDb ? 0.18f : 0.45f;
		if (bSawFocus != bSawDucked)
		{
			AdjustSeconds = bSawFocus ? SawMusicAttack : SawMusicRelease;
		}
		Playback->AdjustVolume(AdjustSeconds, FMath::Pow(10.f, GainDb / 20.f));
		RecordedGainDb = GainDb;
	}
	RecordSawFocus(bSawFocus, GainDb, Now);
	if (bWarningDucked != bDuck)
	{
		bWarningDucked = bDuck;
		if (TraceMusic())
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("MUSIC DUCK active=%d gainDb=%.2f time=%.6f"),
				bDuck ? 1 : 0, GainDb, Now));
		}
	}
	return true;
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
	Playback = UGameplayStatics::CreateSound2D(GetWorld(), Wave, UserGain * MusicVolume);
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
	if (bLocalRunMenuOpen || UGameplayStatics::IsGamePaused(GetWorld()))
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
	if (State.FlowStage >= 3)
	{
		return EWS2ScoreMode::Pressure;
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
	if (!IsMusicEnabled())
	{
		StopPlayback(true);
		return;
	}
	const float DesiredUserGain = WS2Settings::MusicGain();
	if (UserGain != DesiredUserGain)
	{
		UserGain = DesiredUserGain;
		if (Playback)
		{
			Playback->SetVolumeMultiplier(UserGain * (IsTitleTrack(RecordedTrackIndex) ? TitleMusicVolume : MusicVolume));
		}
	}
	const bool bFixture = IsFixtureRequested(World);
	const double Now = FPlatformTime::Seconds();
	const UWS2AudioMixSubsystem* Mix = World->GetSubsystem<UWS2AudioMixSubsystem>();
	const bool bSawFocus = !bFixture && State && State->bRunStarted
		&& State->Outcome == EWS2RunOutcome::InProgress && Mix && Mix->IsSawFocused(Now);
	if (!bFixture && TickRecordedMusic(State, Now, bSawFocus))
	{
		return;
	}

	// The start flag can be visible before the first populated game-state snapshot.
	if (!State || !State->bRunStarted || State->RunSerial <= 0 ||
		State->Outcome != EWS2RunOutcome::InProgress)
	{
		StopPlayback(true);
		return;
	}

	if (Playback && (!Playback->IsPlaying() || State->RunSerial != CurrentRunSerial))
	{
		StopPlayback(false);
	}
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

	if (bSawFocus != bSawDucked)
	{
		const float SawGainDb = bSawFocus ? SawMusicDuckDb : 0.f;
		Playback->AdjustVolume(bSawFocus ? SawMusicAttack : SawMusicRelease, FMath::Pow(10.f, SawGainDb / 20.f));
		RecordSawFocus(bSawFocus, SawGainDb, Now);
	}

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

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MenuMusicContextTest, "WS2.Audio.MenuMusicContexts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MenuMusicContextTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Studio stays on its own cue"), ScoreContext(false, true, false, false, false) == ERecordedContext::Studio);
	TestTrue(TEXT("Completing or skipping the intro selects the title"), ScoreContext(false, false, false, false, false) == ERecordedContext::Title);
	TestTrue(TEXT("Shop uses its own loop"), ScoreContext(true, false, false, true, false) == ERecordedContext::Shop);
	TestTrue(TEXT("Local pause takes precedence over shop, including LAN"), ScoreContext(true, false, true, true, false) == ERecordedContext::Pause);
	TestTrue(TEXT("Leaving a menu restores the arena"), ScoreContext(true, false, false, false, false) == ERecordedContext::Arena);
	TestTrue(TEXT("Finished run selects the result music"), ScoreContext(true, false, false, false, true) == ERecordedContext::Result);
	TestTrue(TEXT("Finished run keeps result music instead of pause or shop"), ScoreContext(true, false, true, true, true) == ERecordedContext::Result);
	TestEqual(TEXT("Dedicated result track needs no extra attenuation"), RecordedContextGainDb(ERecordedContext::Result, NewTitleTrack), 0.f);
	TestEqual(TEXT("Dedicated shop track needs no extra attenuation"), RecordedContextGainDb(ERecordedContext::Shop, ShopTrack), 0.f);
	TestEqual(TEXT("Dedicated pause track needs no extra attenuation"), RecordedContextGainDb(ERecordedContext::Pause, PauseTrack), 0.f);
	TestEqual(TEXT("Shop arena fallback remains attenuated"), RecordedContextGainDb(ERecordedContext::Shop, FirstArenaTrack), -5.f);
	TestEqual(TEXT("Pause arena fallback remains attenuated"), RecordedContextGainDb(ERecordedContext::Pause, SecondArenaTrack), -9.f);
	TestEqual(TEXT("Warning still ducks dedicated shop music"), CombatMusicGainDb(RecordedContextGainDb(ERecordedContext::Shop, ShopTrack), true, false), WarningMusicDuckDb);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SawMusicFocusTest, "WS2.Combat.Audio.SawMusicFocus",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SawMusicFocusTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Arena music yields briefly to the local saw"), CombatMusicGainDb(0.f, false, true), SawMusicDuckDb);
	TestEqual(TEXT("Music returns to the normal arena level"), CombatMusicGainDb(0.f, false, false), 0.f);
	TestEqual(TEXT("The boss warning remains stronger than the saw focus"), CombatMusicGainDb(0.f, true, true), WarningMusicDuckDb);
	TestEqual(TEXT("The lower pause level is preserved during either cue"), CombatMusicGainDb(-9.f, true, true), -9.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2RecordedMusicAssetsTest, "WS2.Audio.RecordedMusicAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2RecordedMusicAssetsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("All seven recorded tracks are registered"), static_cast<int32>(UE_ARRAY_COUNT(RecordedTracks)), 7);
	for (const TCHAR* Path : RecordedTracks)
	{
		FString Relative(Path);
		Relative.RemoveFromStart(TEXT("/Game/"));
		int32 DotIndex = INDEX_NONE;
		if (Relative.FindLastChar(TEXT('.'), DotIndex))
		{
			Relative.LeftInline(DotIndex);
		}
		const FString AssetFile = FPaths::Combine(FPaths::ProjectContentDir(), Relative + TEXT(".uasset"));
		TestTrue(*FString::Printf(TEXT("Recorded track exists: %s"), Path), FPaths::FileExists(AssetFile));
	}
	TestTrue(TEXT("Title context uses the supplied title theme"), TitleTrack == 0);
	TestTrue(TEXT("Result context reuses the calm menu recording"), NewTitleTrack == 3);
	return true;
}
#endif
