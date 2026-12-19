#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Sound/SoundWaveProcedural.h"
#include "Templates/Atomic.h"
#include "WS2StageThreeAudio.generated.h"

class AActor;
class UAudioComponent;
class AWS2Crowd;
class AWS2GameState;
class AWS2PlayerPawn;
class USoundWaveProcedural;

/**
 * Procedural sound layer of the third polish pass. Every cue is synthesized at
 * runtime so it works without external sample vendors or an audio API key.
 */
namespace WS2StageThreeAudio
{
	constexpr int32 SampleRate = 22050;
	constexpr int32 VariationCount = 3;

	enum class ECue : uint8
	{
		FootstepThud = 0,
		StrideRustle,
		GearRattle,
		DashWhoosh,
		PlayerHit,
		WeaponRaise,
		WeaponAction,
		EnemyChitter,
		EnemySwing,
		WaveClear,
		Heartbeat,
		TimerTick,
		Count
	};

	constexpr int32 CueCount = static_cast<int32>(ECue::Count);

	const TCHAR* CueName(ECue Cue);
	/** Mono PCM16 at SampleRate; deterministic per cue and variation. */
	void Generate(ECue Cue, int32 Variation, TArray<int16>& OutPcm);
	/** Stereo interleaved PCM16 at SampleRate; seamless over the 8 s loop. */
	void GenerateAmbience(TArray<int16>& OutStereoPcm, int32 Frames, float Combat, float Boss,
		float Interior, int32 StartFrame = 0);

	/** Boot thud is quieter when the local sample footsteps already play. */
	float FootstepThudGain(bool bLocalFootstepSamples);
	/** Seconds between heartbeats; zero above the low-health threshold. */
	float HeartbeatInterval(float HpFraction);
	bool ShouldPlayTimerTick(int32 SecondsLeft, int32 LastSecond);
	bool ShouldPlayWaveClear(bool bInitialised, bool bWasActive, bool bNowActive,
		bool bRunInProgress, bool bRunStarted);

	struct FCombatBed
	{
		float Combat = 0.f;
		float Boss = 0.f;
		float Interior = 0.f;
	};

	FCombatBed CombatBedTargets(int32 AliveEnemies, bool bBossAlive, bool bEliteAlive,
		float NearestThreatDistance, bool bRunStarted, bool bShopOpen, bool bPaused);
}

/** Seamless stereo ambience bed: park wind/water and dynamic combat/boss pressure. */
UCLASS()
class UWS2AtmosphereWave : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	static constexpr int32 SampleRateHz = WS2StageThreeAudio::SampleRate;
	static constexpr int32 Channels = 2;
	static constexpr int32 LoopSeconds = 8;
	static constexpr int32 LoopFrames = SampleRateHz * LoopSeconds;

	/** Load on the game thread before starting playback. */
	bool Initialize();
	void SetMix(float Combat, float Boss, float Interior);
	/** Test/proof helper: current requested levels. */
	void GetMix(float& OutCombat, float& OutBoss, float& OutInterior) const;

protected:
	int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;

private:
	static constexpr uint32 MixMask = 0x3ffu;
	static constexpr uint32 ReadyFlag = 1u << 30;

	// Packed as three 10-bit levels plus a ready flag; one atomic read per callback.
	TAtomic<uint32> RequestedState{0};
	int32 FrameCursor = 0;
};

/**
 * Local audio presentation: synthesized ambience, footsteps, player hit sound,
 * weapon handling, enemy presence/vocal cues and in-run HUD feedback.
 */
UCLASS()
class UWS2StageThreeAudioSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool IsTickable() const override;
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	struct FTrailState
	{
		TWeakObjectPtr<AWS2PlayerPawn> Pawn;
		float PreviousGaitPhase = 0.f;
		bool bGaitValid = false;
		double LastThudAt = -100.0;
	};

	void ResetTracking();
	void StartAmbience(UWorld& World);
	void StopAmbience();
	void UpdateAmbience(UWorld& World, AWS2PlayerPawn* LocalPawn, const AWS2GameState* State,
		const AWS2Crowd* Crowd, bool bPaused, float DeltaSeconds);
	void UpdateLocalPawn(UWorld& World, AWS2PlayerPawn& Pawn, const AWS2GameState* State,
		const AWS2Crowd* Crowd, bool bActiveGameplay, float DeltaSeconds);
	void UpdateRemotePawns(UWorld& World, AWS2PlayerPawn& LocalPawn, bool bActiveGameplay);
	/** Verification harness for `-ws2stage3proof`: real damage/evade edges plus cue playback. */
	void TickStageThreeProof(UWorld& World, AWS2PlayerPawn& Pawn, bool bActiveGameplay);
	/** Verification harness for `-ws2stage3poseshots=<prefix>`: drives standing, running,
	 *  firing and a real hit to capture one frontal proof picture per state. */
	void TickStageThreePoseShots(UWorld& World, AWS2PlayerPawn& Pawn, bool bWaveActive, bool bActiveGameplay);
	void PlayCue(UWorld& World, WS2StageThreeAudio::ECue Cue, const FVector& Location, float Volume,
		const AActor* Source = nullptr, float MinInterval = 0.f, int32 ForcedVariation = -1);
	bool HasPlaybackDevice(const UWorld& World) const;
	void PruneWaves(double Now);

	UPROPERTY(Transient)
	TObjectPtr<UWS2AtmosphereWave> AmbienceWave;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> AmbienceComponent;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundWaveProcedural>> LiveWaves;

	TArray<double> LiveWaveEnds;
	TMap<uint32, TArray<int16>> ClipCache;
	TMap<uint8, int32> NextVariation;
	TMap<uint8, double> LastCueAt;

	TWeakObjectPtr<AWS2PlayerPawn> LocalPawn;
	TWeakObjectPtr<AWS2Crowd> CrowdCache;
	TArray<FTrailState> RemoteTrails;

	bool bAmbienceStarted = false;
	float CurrentCombat = 0.f;
	float CurrentBoss = 0.f;
	float CurrentInterior = 0.f;
	double LastAmbienceTraceAt = -100.0;

	float PreviousGaitPhase = 0.f;
	bool bGaitValid = false;
	float PreviousHp = -1.f;
	bool bEvading = false;
	int32 LastFireSequence = INDEX_NONE;
	FString LastPresentedWeapon;
	int32 LastPresentedSlot = INDEX_NONE;
	bool bWeaponTrackingValid = false;
	double LastHeartbeatAt = -100.0;
	int32 LastTimerSecond = INDEX_NONE;
	bool bWaveTrackingValid = false;
	bool bPreviousWaveActive = false;
	float EnemyVoiceCountdown = 2.5f;
	int32 EnemyVoiceCounter = 0;
	TSet<int32> SeenMeleeSerials;
	double NextProofDamageAt = -1.0;
	double NextProofEvadeAt = -1.0;
	double NextProofCueAt = -1.0;
	int32 ProofCueStep = 0;

	bool bPoseShotsInit = false;
	FString PoseShotPrefix;
	int32 PoseShotStep = 0;
	double PoseProofStartReal = 0.0;
	double PoseShotHoldUntilReal = 0.0;
	double NextPoseAttackAtReal = 0.0;
	double NextPoseHitAtReal = 0.0;
	int32 PoseShotHitTries = 0;
};
