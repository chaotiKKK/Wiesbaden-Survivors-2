#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "WS2MusicWave.h"
#include "WS2MusicSubsystem.generated.h"

class AWS2GameState;
class UAudioComponent;

UCLASS()
class UWS2MusicSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static bool IsMusicEnabled();
	static void SetMusicEnabled(bool bEnabled);
	static bool IsFixtureRequested(const UWorld* World);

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

	bool bLoadFailed = false;
	bool bEndingWorld = false;
	bool bWarningDucked = false;
	bool bSawDucked = false;
	int32 CurrentRunSerial = INDEX_NONE;
	int32 RecordedTrackIndex = INDEX_NONE;
	float RecordedGainDb = 0.f;
	float UserGain = 1.f;
	double StartedAt = 0.0;
	double RetryAt = 0.0;
	EWS2ScoreMode CurrentMode = EWS2ScoreMode::Calm;
};
