#include "WS2GameMode.h"

#include "HAL/PlatformTime.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponComponent.h"

void AWS2GameMode::TickWeaponAudioProof(float RealTime)
{
	if (!IsWeaponAudioProofActive() || !bRunStarted || !IsValid(PlayerPawn) || RealTime < WeaponAudioProofNextAt)
	{
		return;
	}

	static const TCHAR* WeaponIds[] = {
		TEXT("pistol"), TEXT("smg"), TEXT("shotgun"), TEXT("chaingun"), TEXT("sniper"), TEXT("railgun"),
		TEXT("loeschwasser"), TEXT("nunchaku"), TEXT("tesla"), TEXT("musiknoten"), TEXT("wrench"),
		TEXT("sonic"), TEXT("ratschlaege"), TEXT("hammer"), TEXT("dart")
	};
	constexpr int32 WeaponCount = UE_ARRAY_COUNT(WeaponIds);
	const int32 Count = WeaponCount * WeaponAudioProofTakes;
	if (WeaponAudioProofIndex >= Count)
	{
		return;
	}

	const TCHAR* Id = WeaponIds[WeaponAudioProofIndex % WeaponCount];
	bool bFired = false;
	if (UWS2WeaponComponent* Weapon = PlayerPawn->GetWeapon())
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
