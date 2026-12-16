#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "WS2MusicWave.h"
#include "WS2MusicSubsystem.generated.h"

class AWS2GameState;
class UAudioComponent;

enum class ERecordedContext : uint8
{
	None,
	Studio,
	Title,
	Arena,
	Shop,
	Pause
};

UCLASS()
class UWS2MusicSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static bool IsMusicEnabled();
	static void SetMusicEnabled(bool bEnabled);
	static bool IsFixtureRequested(const UWorld* World);
	void SetStudioIntroActive(bool bActive) { bStudioIntroActive = bActive; }
	void SetLocalRunMenuOpen(bool bOpen) { bLocalRunMenuOpen = bOpen; }

	virtual void OnWorldEndPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool IsTickable() const override;
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	bool PrepareWave();
	void StopPlayback(bool bFade);
	bool TickRecordedMusic(const AWS2GameState* State, double Now, bool bSawFocus);
	void RecordSawFocus(bool bSawFocus, float GainDb, double Now);
	bool StartPlayback(const AWS2GameState& State, EWS2ScoreMode Mode, double Now, bool bFixture);
	EWS2ScoreMode GetGameModeForScore(const AWS2GameState& State) const;
	void TraceMode(const AWS2GameState& State, double Now, bool bFixture) const;

	UPROPERTY()
	TObjectPtr<UWS2MusicWave> Wave;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Playback;

	TWeakObjectPtr<UAudioComponent> FadingPlayback;
	TSet<int32> MissingTracks;

	ERecordedContext RecordedContext = ERecordedContext::None;
	bool bStudioIntroActive = false;
	bool bLocalRunMenuOpen = false;
	bool bLoadFailed = false;
	bool bEndingWorld = false;
	bool bWarningDucked = false;
	bool bSawDucked = false;
	bool bDanceModeActive = false;
	int32 CurrentRunSerial = INDEX_NONE;
	int32 RecordedTrackIndex = INDEX_NONE;
	int32 ArenaResumeRun = INDEX_NONE;
	int32 ArenaResumeTrack = INDEX_NONE;
	float ArenaResumeSeconds = 0.f;
	float RecordedGainDb = 0.f;
	float TrackStartSeconds = 0.f;
	double TrackStartedAt = 0.0;
	float UserGain = 1.f;
	double StartedAt = 0.0;
	double RetryAt = 0.0;
	EWS2ScoreMode CurrentMode = EWS2ScoreMode::Calm;
};
