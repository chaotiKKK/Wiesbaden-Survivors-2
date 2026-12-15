#include "WS2GameMode.h"

#include "HAL/PlatformTime.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponComponent.h"

void AWS2GameMode::TickWeaponProjectileProof(float RealTime)
{
	if (!bWeaponProjectileProof || !bRunStarted || !IsValid(PlayerPawn) || RealTime < WeaponProjectileProofNextAt)
	{
		return;
	}

	const TArray<WS2::FWeaponDef>& Weapons = WS2::FDatabase::Get().Weapons;
	const int32 Count = Weapons.Num();
	if (Count == 0)
	{
		return;
	}

	if (!WeaponProjectileProofCaptureId.IsEmpty())
	{
		if (RealTime < WeaponProjectileProofCaptureAt)
		{
			return;
		}
		IFileManager::Get().MakeDirectory(*WeaponProjectileProofDir, true);
		const FString Shot = FString::Printf(TEXT("%s/proj_%s.png"), *WeaponProjectileProofDir, *WeaponProjectileProofCaptureId);
		FScreenshotRequest::RequestScreenshot(Shot, true, false);
		WS2PackageTrace::Write(FString::Printf(TEXT("WEAPON PROJECTILE PROOF SHOT id=%s screenshot=%s"),
			*WeaponProjectileProofCaptureId, *Shot));
		WeaponProjectileProofCaptureId.Reset();
		++WeaponProjectileProofIndex;
		// All 45 weapons must finish inside the first 20 s wave so the shop
		// cannot cover the captures. The next fire waits for the PNG request to finish.
		WeaponProjectileProofNextAt = RealTime + 0.20f;
		if (WeaponProjectileProofIndex == Count)
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("WEAPON PROJECTILE PROOF RESULT fired=%d expected=%d result=%s"),
				WeaponProjectileProofFired, Count, WeaponProjectileProofFired == Count ? TEXT("PASS") : TEXT("FAIL")));
		}
		return;
	}

	if (WeaponProjectileProofIndex >= Count)
	{
		return;
	}
	if (FScreenshotRequest::IsScreenshotRequested())
	{
		return;
	}
	if (UWS2WeaponComponent* Weapon = PlayerPawn->GetWeapon())
	{
		const FString Id = Weapons[WeaponProjectileProofIndex].Id;
		if (AWS2Crowd* ProofCrowd = GetCrowd())
		{
			// Isolate this weapon's shot: old projectiles, beams and flashes would
			// otherwise leak into the next capture and blur weapon attribution.
			ProofCrowd->ClearCombatFxForProof();
		}
		Weapon->SetWeapon(Id, 0);
		if (AWS2Crowd* ProofCrowd = GetCrowd())
		{
			// Guarantee a target inside chain/melee reach so the effect itself is visible.
			ProofCrowd->PlaceProofTargetInFront(PlayerPawn->GetArenaPos(), PlayerPawn->GetAimDir(), 120.f);
		}
		const bool bFired = Weapon->FireProofOnce();
		WeaponProjectileProofFired += bFired ? 1 : 0;
		WS2PackageTrace::Write(FString::Printf(TEXT("WEAPON PROJECTILE PROOF FIRE index=%d id=%s fired=%d"),
			WeaponProjectileProofIndex, *Id, bFired ? 1 : 0));
		WeaponProjectileProofCaptureId = Id;
		WeaponProjectileProofCaptureAt = RealTime + 0.07f;
		WeaponProjectileProofNextAt = WeaponProjectileProofCaptureAt;
	}
}

void AWS2GameMode::TickWeaponAudioProof(float RealTime)
{
	if (!IsWeaponAudioProofActive() || !bRunStarted || !IsValid(PlayerPawn) || RealTime < WeaponAudioProofNextAt)
	{
		return;
	}

	static const TCHAR* const StarterIds[] = {
		TEXT("pistol"), TEXT("smg"), TEXT("shotgun"), TEXT("chaingun"), TEXT("sniper"), TEXT("railgun"),
		TEXT("loeschwasser"), TEXT("nunchaku"), TEXT("tesla"), TEXT("musiknoten"), TEXT("wrench"),
		TEXT("sonic"), TEXT("ratschlaege"), TEXT("hammer"), TEXT("dart")
	};
	static const TCHAR* const MeleeIds[] = {TEXT("knife"), TEXT("kettensaege")};
#if !UE_BUILD_SHIPPING
	static const bool bGaze = FParse::Param(FCommandLine::Get(), TEXT("ws2giftblickproof"));
#else
	constexpr bool bGaze = false;
#endif
	static const TCHAR* const GazeIds[] = {TEXT("giftblick")};
	static const bool bMelee = FParse::Param(FCommandLine::Get(), TEXT("ws2weaponaudiomelee"));
	const TArrayView<const TCHAR* const> WeaponIds = bGaze ? TArrayView<const TCHAR* const>(GazeIds) : bMelee
		? TArrayView<const TCHAR* const>(MeleeIds) : TArrayView<const TCHAR* const>(StarterIds);
	const int32 WeaponCount = WeaponIds.Num();
	const int32 Count = WeaponCount * WeaponAudioProofTakes;
	if (WeaponAudioProofIndex >= Count)
	{
		return;
	}

	const TCHAR* Id = WeaponIds[WeaponAudioProofIndex % WeaponCount];
	bool bFired = false;
	if (bGaze)
	{
		if (UWS2WeaponComponent* Secondary = PlayerPawn->AddOrUpgradeWeapon(Id, WeaponAudioProofIndex))
		{
			bFired = PlayerPawn->GetWeapon()->GetWeaponId() == TEXT("dart") && Secondary->FireProofOnce();
		}
	}
	else if (UWS2WeaponComponent* Weapon = PlayerPawn->GetWeapon())
	{
		Weapon->SetWeapon(Id, 0);
		bFired = Weapon->GetWeaponId() == Id && Weapon->FireProofOnce();
	}
	WeaponAudioProofFired += bFired ? 1 : 0;
	WS2PackageTrace::Write(FString::Printf(TEXT("WEAPON AUDIO PROOF FIRE index=%d id=%s count=%d time=%.6f"),
		WeaponAudioProofIndex, Id, bFired ? 1 : 0, FPlatformTime::Seconds()));
	++WeaponAudioProofIndex;
	WeaponAudioProofNextAt = RealTime + 0.65f;

	if (WeaponAudioProofIndex == Count)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("WEAPON AUDIO PROOF RESULT fired=%d expected=%d result=%s"),
			WeaponAudioProofFired, Count, WeaponAudioProofFired == Count ? TEXT("PASS") : TEXT("FAIL")));
	}
}

