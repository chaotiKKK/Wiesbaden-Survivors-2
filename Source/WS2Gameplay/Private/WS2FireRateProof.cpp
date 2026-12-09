#include "WS2FireRateProof.h"

#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"

#include "Engine/Engine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"
#include "WS2WeaponVisualTypes.h"

void FWS2WeaponRateProof::Tick(AWS2GameMode& GameMode, float RealTime)
{
#if !UE_BUILD_SHIPPING
	if (!bRequested || bFinished || !GameMode.bRunStarted || !IsValid(GameMode.PlayerPawn) || GameMode.PlayerPawn->bDown)
	{
		return;
	}
	if (!bStarted)
	{
		if (RealTime < StartDelaySeconds || GameMode.IsShopOpen())
		{
			return;
		}
		// Start inside a wave with enough time left that the 40-shot window
		// cannot cross a wave clear, which would remove the target.
		const UWS2WaveDirector* Director = GameMode.GetDirector();
		if (!Director || !Director->IsWaveActive() || Director->GetWaveTimeLeft() < WaveMarginSeconds)
		{
			return;
		}
		UWS2WeaponComponent* Weapon = GameMode.PlayerPawn->GetWeapon();
		if (!Weapon)
		{
			return;
		}
		GameMode.PlayerPawn->bInvulnerable = true;
		Weapon->SetWeapon(TEXT("chaingun"), 0);
		BaseSpread = Weapon->GetBaseSpread();
		// The engine's periodic GC lands near the 60 s mark and can hitch the
		// render thread for several game steps. Purge before the first counted
		// shot so the 40-shot window stays clean.
		if (GEngine)
		{
			GEngine->ForceGarbageCollection(true);
		}
		Interval = Weapon->GetAttackInterval();
		GameStep = GameMode.GetWorld() ? GameMode.GetWorld()->GetDeltaSeconds() : 0.f;
		if (Interval <= 0.f)
		{
			return;
		}
		if (AWS2Crowd* TargetCrowd = GameMode.GetCrowd())
		{
			WS2::FDatabase& Db = WS2::FDatabase::Get();
			if (!Db.Enemies.IsEmpty())
			{
				// Keep one high-health target in front of the player so the
				// auto-fire never loses its target mid-proof. Every one of the
				// 40 shots then measures cadence, not acquisition.
				const FVector2D TargetPos = GameMode.PlayerPawn->GetArenaPos() + GameMode.PlayerPawn->GetAimDir() * 250.f;
				TargetSlot = TargetCrowd->SpawnEnemy(Db.Enemies[0], TargetPos, false, true, 1000000.f, 1.f);
				WS2PackageTrace::Write(FString::Printf(
					TEXT("FIRE RATE PROOF TARGET slot=%d def=%s at=%.6f"),
					TargetSlot, *Db.Enemies[0].Id, GameMode.GetWorld()->GetTimeSeconds()));
			}
		}
		FParse::Value(FCommandLine::Get(), TEXT("ws2weaponrateproofshot="), ShotStem);
		ShotStem = ShotStem.IsEmpty() ? FString() : FPaths::ConvertRelativePathToFull(ShotStem);
		bStarted = true;
		// Hit-stop pauses the world clock on crits and kills. The proof measures
		// weapon cadence, so it must not inherit or collect a stopped clock.
		GameMode.HitStopUntil = 0.0;
		GameMode.ActiveHitStopSeconds = 0.f;
		GameMode.NextHitStopAt = 0.0;
		UGameplayStatics::SetGlobalTimeDilation(&GameMode, 1.f);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("FIRE RATE PROOF ENV hitstop=off shop=off gc=prepurged recoil=%s bloom_gate=%.2f recovery_gate=%.2f recovery_min=%.2f wave_margin=%.1f screenshot_wait=%.1f timeout=%.1f"),
			UWS2WeaponComponent::IsSpreadBloomEnabled() ? TEXT("bloom") : TEXT("off"),
			PeakBloomDegrees, RecoveryToleranceDegrees, RecoveryMinSeconds,
			WaveMarginSeconds, ScreenshotWaitSeconds, TimeoutSeconds));
		StartedReal = RealTime;
		LastShotSerial = Weapon->GetShotSerial();
		WS2PackageTrace::Write(FString::Printf(
			TEXT("FIRE RATE PROOF START weapon=%s interval=%.6f tolerance=%.2f shots=%d at=%.6f real=%.6f game_step=%.6f"),
			*Weapon->GetWeaponId(), Interval, Tolerance, TargetShots,
			GameMode.GetWorld()->GetTimeSeconds(), RealTime, GameStep));
		return;
	}

	++Frames;
	const double NowReal = FPlatformTime::Seconds();
	// Count the weapon's own chaingun serial. The shared fire view can be
	// overwritten by a hero ability or crate in the same frame, which would
	// hide a real shot and double the next interval.
	UWS2WeaponComponent* Weapon = GameMode.PlayerPawn->GetWeapon();
	if (!Weapon)
	{
		return;
	}
	const uint64 ShotSerial = Weapon->GetShotSerial();
	if (ShotSerial != LastShotSerial)
	{
		LastShotSerial = ShotSerial;
		if (Shots < TargetShots)
		{
			const float At = Weapon->GetLastShotAt();
			const float Delta = Shots > 0 ? At - LastAt : 0.f;
			if (Shots == 0)
			{
				FirstShotReal = NowReal;
				FirstShotFrame = Frames;
			}
			if (Shots >= 2)
			{
				// The raw mean includes every cadence interval; the steady
				// subset is reported so a target gap cannot hide in the mean.
				RawSeconds += Delta;
				if (Delta >= Interval * 0.5f && Delta <= Interval * 1.5f)
				{
					SteadySeconds += Delta;
					++SteadyCount;
				}
			}
			LastAt = At;
			LastShotReal = NowReal;
			LastShotFrame = Frames;
			++Shots;
			const float ShotSpread = Weapon->GetLastShotSpread();
			const float ShotBloom = Weapon->GetLastShotBloom();
			PeakSpread = FMath::Max(PeakSpread, ShotSpread);
			WS2PackageTrace::Write(FString::Printf(
				TEXT("FIRE RATE PROOF SHOT n=%d at=%.6f delta=%.6f spread=%.3f bloom=%.3f"),
				Shots, At, Delta, FMath::RadiansToDegrees(ShotSpread), FMath::RadiansToDegrees(ShotBloom)));
		}
	}

	if (Shots >= TargetShots)
	{
		Finish(GameMode, RealTime, Weapon);
		return;
	}

	if (RealTime - StartedReal > TimeoutSeconds)
	{
		const int32 Intervals = FMath::Max(1, Shots - 2);
		const float Mean = Intervals > 0
			? RawSeconds / static_cast<float>(Intervals) : 0.f;
		const float SteadyMean = SteadyCount > 0
			? SteadySeconds / static_cast<float>(SteadyCount) : 0.f;
		const int32 Skipped = FMath::Max(0, Intervals - SteadyCount);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("FIRE RATE PROOF RESULT shots=%d mean=%.6f steady_mean=%.6f expected=%.6f tolerance=%.2f fps=0.0 frame_ms=0.00 before=0.000000 drift=0.00%% ttk=0.000 before_ttk=0.000 images=%d steady=%d skipped=%d result=FAIL reason=timeout"),
			Shots, Mean, SteadyMean, Interval, Tolerance, Images.Num(),
			SteadyCount, Skipped));
		bFinished = true;
	}
#endif
}

void FWS2WeaponRateProof::Finish(AWS2GameMode& GameMode, float RealTime, UWS2WeaponComponent* Weapon)
{
#if !UE_BUILD_SHIPPING
	// Capture the firing frames after the measured window. The screenshot
	// writer can hitch the render thread, so it must not sit between two
	// counted shots. The weapon keeps firing at the target while the two
	// frames are written.
	if (!ShotStem.IsEmpty() && Images.Num() < 2)
	{
		if (Images.Num() == 1)
		{
			const FString& First = Images[0];
			if (!IFileManager::Get().FileExists(*First) || IFileManager::Get().FileSize(*First) <= 0)
			{
				if (FPlatformTime::Seconds() - LastShotReal < ScreenshotWaitSeconds)
				{
					return;
				}
				// Never hang the proof on a screenshot the render thread did
				// not flush; the result below records the missing image.
				bScreenshotsDone = true;
				if (Weapon)
				{
					Weapon->SetAutoFireEnabled(false);
				}
				return;
			}
		}
		const FString Path = ShotStem + (Images.IsEmpty() ? TEXT("_a.png") : TEXT("_b.png"));
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
		FScreenshotRequest::RequestScreenshot(Path, true, false);
		Images.Add(Path);
		WS2PackageTrace::Write(FString::Printf(
			TEXT("FIRE RATE PROOF IMAGE n=%d path=%s requested=%d"),
			Images.Num(), *Path, FScreenshotRequest::IsScreenshotRequested() ? 1 : 0));
		return;
	}

	if (!bScreenshotsDone)
	{
		bool bImages = Images.Num() == 2;
		for (const FString& Path : Images)
		{
			bImages = bImages && IFileManager::Get().FileExists(*Path) && IFileManager::Get().FileSize(*Path) > 0;
		}
		if (!bImages && Images.Num() == 2 && FPlatformTime::Seconds() - LastShotReal < ScreenshotWaitSeconds)
		{
			return;
		}
		bScreenshotsDone = true;
		if (Weapon)
		{
			Weapon->SetAutoFireEnabled(false);
		}
		return;
	}

	if (!bRecoveryRecorded)
	{
		const float Now = GameMode.GetWorld() ? GameMode.GetWorld()->GetTimeSeconds() : 0.f;
		if (Weapon && FMath::RadiansToDegrees(Weapon->GetSpreadBloom()) > RecoveryBloomDegrees
			&& RealTime - StartedReal < TimeoutSeconds)
		{
			return;
		}
		RecoverySpread = Weapon ? Weapon->GetEffectiveSpread() : BaseSpread;
		RecoveryBloom = Weapon ? Weapon->GetSpreadBloom() : 0.f;
		const float LastShotGame = Weapon ? Weapon->GetLastShotAt() : LastAt;
		RecoverySeconds = FMath::Max(0.f, Now - LastShotGame);
		bRecoveryRecorded = true;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("FIRE RATE PROOF RECOVERY spread=%.3f bloom=%.3f base=%.3f at=%.6f seconds=%.3f"),
			FMath::RadiansToDegrees(RecoverySpread), FMath::RadiansToDegrees(RecoveryBloom),
			FMath::RadiansToDegrees(BaseSpread), Now, RecoverySeconds));
	}

	const int32 Intervals = FMath::Max(1, Shots - 2);
	const int32 FrameCount = FMath::Max(1, LastShotFrame - FirstShotFrame);
	const float FrameTime = FMath::Max(0.f,
		static_cast<float>((LastShotReal - FirstShotReal) / static_cast<double>(FrameCount)));
	const float Fps = FrameTime > 0.f ? 1.f / FrameTime : 0.f;
	const float Before = GameStep > 0.f
		? static_cast<float>(FMath::CeilToInt(Interval / GameStep)) * GameStep : 0.f;
	const float DriftPct = Interval > 0.f
		? 100.f * (Before - Interval) / Interval : 0.f;
	const float Mean = Intervals > 0
		? RawSeconds / static_cast<float>(Intervals) : 0.f;
	const float SteadyMean = SteadyCount > 0
		? SteadySeconds / static_cast<float>(SteadyCount) : 0.f;
	const int32 Skipped = FMath::Max(0, Intervals - SteadyCount);
	const float Ttk = Mean * static_cast<float>(Intervals);
	const float BeforeTtk = Before * static_cast<float>(Intervals);
	bool bImages = Images.Num() == 2;
	for (const FString& Path : Images)
	{
		bImages = bImages && IFileManager::Get().FileExists(*Path) && IFileManager::Get().FileSize(*Path) > 0;
	}
	const bool bShots = Shots == TargetShots;
	const bool bMean = Interval > 0.f
		&& FMath::Abs(Mean - Interval) <= Interval * Tolerance;
	const bool bSteady = Skipped == 0;
	const bool bTarget = TargetSlot != INDEX_NONE;
	const bool bBloom = !UWS2WeaponComponent::IsSpreadBloomEnabled()
		|| FMath::RadiansToDegrees(PeakSpread) >= FMath::RadiansToDegrees(BaseSpread) + PeakBloomDegrees;
	const bool bRecovery = !UWS2WeaponComponent::IsSpreadBloomEnabled()
		|| (FMath::RadiansToDegrees(RecoverySpread) <= FMath::RadiansToDegrees(BaseSpread) + RecoveryToleranceDegrees
			&& RecoverySeconds >= RecoveryMinSeconds);
	const bool bPass = bShots && bMean && bSteady && bTarget && bImages && bBloom && bRecovery
		&& Fps > 0.f && Before > 0.f;
	const TCHAR* Reason = bPass
		? (UWS2WeaponComponent::IsSpreadBloomEnabled()
			? TEXT("cadence_and_recoil_within_tolerance") : TEXT("cadence_within_tolerance"))
		: !bShots ? TEXT("missing_shots")
		: !bMean ? TEXT("mean_out_of_tolerance")
		: !bSteady ? TEXT("skipped_intervals")
		: !bTarget ? TEXT("target_missing")
		: !bImages ? TEXT("missing_images")
		: !bBloom ? TEXT("bloom_missing")
		: !bRecovery ? TEXT("bloom_not_recovered")
		: TEXT("frame_rate_unavailable");
	WS2PackageTrace::Write(FString::Printf(
		TEXT("FIRE RATE PROOF RESULT shots=%d mean=%.6f steady_mean=%.6f expected=%.6f tolerance=%.2f fps=%.1f frame_ms=%.2f before=%.6f drift=%.2f%% ttk=%.3f before_ttk=%.3f images=%d steady=%d skipped=%d result=%s reason=%s"),
		Shots, Mean, SteadyMean, Interval, Tolerance, Fps, FrameTime * 1000.f,
		Before, DriftPct, Ttk, BeforeTtk, Images.Num(),
		SteadyCount, Skipped,
		bPass ? TEXT("PASS") : TEXT("FAIL"), Reason));
	bFinished = true;
#endif
}
