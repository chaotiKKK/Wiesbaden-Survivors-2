#include "WS2GameMode.h"

#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WS2Dart.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponComponent.h"

void AWS2GameMode::TickReloadProof(float RealTime)
{
#if !UE_BUILD_SHIPPING
	if (!bReloadProof || bReloadProofFinished || !bRunStarted || !IsValid(PlayerPawn) || PlayerPawn->bDown
		|| RealTime < 8.f)
	{
		return;
	}
	if (!bReloadProofStarted)
	{
		UWS2WeaponComponent* Weapon = PlayerPawn->GetWeapon();
		if (!Weapon)
		{
			return;
		}
		PlayerPawn->bInvulnerable = true;
		PlayerPawn->SetReloadPoseCaptured(false);
		Weapon->SetWeapon(TEXT("dart"), 0);
		Weapon->RestoreCheckpointTiming(WS2Dart::ReloadSeconds, 12345, 0);
		// The empty magazine starts the reload; present the dart before the
		// timer runs so the held mesh and HUD row switch immediately.
		PlayerPawn->PlayWeaponAttack(TEXT("dart"), PlayerPawn->GetAimDir(), EWS2WeaponStyle::Brass);
		bReloadProofStarted = true;
		// The reload runs on the game clock. Wall time can differ under the
		// fixed timestep, so the proof measures the same clock as the timer.
		ReloadProofStartedAt = static_cast<float>(GetWorld()->GetTimeSeconds());
		// The game clock can run well below real time during the first load.
		// Wait on the reload clock itself and keep a generous real-time guard.
		ReloadProofWaitUntil = RealTime + 20.f;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("RELOAD PROOF START weapon=%s rounds=%d duration=%.2f at=%.3f real=%.3f"),
			*Weapon->GetWeaponId(), Weapon->GetDartRoundsRemaining(), WS2Dart::ReloadSeconds,
			GetWorld()->GetTimeSeconds(), RealTime));
		return;
	}
	const bool bReloaded = PlayerPawn->GetDartRoundsRemaining() == WS2Dart::MagazineSize;
	if (!bReloaded && RealTime < ReloadProofWaitUntil)
	{
		return;
	}
	FString ShotStem;
	FParse::Value(FCommandLine::Get(), TEXT("ws2reloadproofshot="), ShotStem);
	const FString ShotPath = ShotStem.IsEmpty() ? FString() : FPaths::ConvertRelativePathToFull(ShotStem) + TEXT(".png");
	const bool bShot = !ShotPath.IsEmpty() && IFileManager::Get().FileExists(*ShotPath)
		&& IFileManager::Get().FileSize(*ShotPath) > 0;
	const bool bPoseVisible = PlayerPawn->WasReloadPoseCaptured();
	const float Duration = bReloaded
		? static_cast<float>(GetWorld()->GetTimeSeconds() - ReloadProofStartedAt) : 0.f;
	const bool bTiming = Duration >= WS2Dart::ReloadSeconds - 0.2f
		&& Duration <= WS2Dart::ReloadSeconds + 0.4f;
	const bool bPass = bReloaded && bShot && bTiming && bPoseVisible;
	const TCHAR* Reason = bPass ? TEXT("visible_reload_pose")
		: !bReloaded ? TEXT("reload_timeout")
		: !bShot ? TEXT("missing_shot")
		: !bPoseVisible ? TEXT("pose_not_visible")
		: TEXT("reload_duration_out_of_range");
	WS2PackageTrace::Write(FString::Printf(
		TEXT("RELOAD PROOF RESULT duration=%.3f expected=%.2f rounds=%d shot=%d result=%s reason=%s pose=%d"),
		Duration, WS2Dart::ReloadSeconds, PlayerPawn->GetDartRoundsRemaining(), bShot ? 1 : 0,
		bPass ? TEXT("PASS") : TEXT("FAIL"), Reason, bPoseVisible ? 1 : 0));
	bReloadProofFinished = true;
#endif
}
