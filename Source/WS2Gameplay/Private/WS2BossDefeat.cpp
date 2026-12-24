#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2Audio.h"
#include "WS2AudioMix.h"
#include "WS2CameraImpact.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"

namespace
{
	constexpr double CollapseDuration = 0.32;
	constexpr double CueLifetime = CollapseDuration + 0.10;
	constexpr double CaptureAge = 0.13;

	double SynchronizedTime(UWorld& World)
	{
		const AWS2GameState* State = World.GetGameState<AWS2GameState>();
		return State ? State->GetServerWorldTimeSeconds() : World.GetTimeSeconds();
	}

	const FString& DefeatShotStem()
	{
		static const FString Stem = []
		{
			FString Value;
			FParse::Value(FCommandLine::Get(), TEXT("ws2bossdefeatshot="), Value);
			return Value;
		}();
		return Stem;
	}

	bool TraceDefeat()
	{
		static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2bossdefeattrace"));
		return bTrace || !DefeatShotStem().IsEmpty();
	}
}

bool AWS2Crowd::IsMetallicBossDefeat(int32 BossIndex)
{
	const FString& Boss = WS2::FDatabase::Get().Bosses[BossIndex].Id;
	return Boss == TEXT("marktturm") || Boss == TEXT("bergbahn") ||
		Boss == TEXT("rogueki") || Boss == TEXT("sirenkollektiv");
}

void AWS2Crowd::PublishBossDefeat(const FEnemy& Enemy)
{
	if (!Arena)
	{
		return;
	}

	const FVector2D Position = Arena->ArenaToWorld(Enemy.Pos);
	const float Yaw = PaintedBossMeshes.Contains(Enemy.BossIndex)
		? Enemy.VisualYaw : ElapsedTime * 12.f;
	BossDefeatCue.WorldOrigin = FVector(FMath::GridSnap(Position.X, 0.1), FMath::GridSnap(Position.Y, 0.1), 0.0);
	BossDefeatCue.StartedAt = SynchronizedTime(*GetWorld());
	BossDefeatCue.Serial = ++NextBossDefeatSerial;
	BossDefeatCue.BossIndex = static_cast<uint8>(Enemy.BossIndex);
	BossDefeatCue.FacingYaw = FRotator::CompressAxisToByte(Yaw);
	// Ship the cue with the crowd snapshot that removes the living boss.
	NetSnapshotTimer = 0.05f;
	if (TraceDefeat())
	{
		const FString& Boss = WS2::FDatabase::Get().Bosses[Enemy.BossIndex].Id;
		const FVector& Origin = BossDefeatCue.WorldOrigin;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("BOSS DEFEAT CUE serial=%u boss=%s origin=(%.1f,%.1f,%.1f) started=%.3f"),
			BossDefeatCue.Serial, *Boss, Origin.X, Origin.Y, Origin.Z, BossDefeatCue.StartedAt));
	}
}

bool AWS2Crowd::UpdateBossDefeat()
{
	if (BossDefeatCue.Serial == 0)
	{
		// The layers are flushed in place while the collapse plays; empty them
		// once when it ends.
		if (bBossDefeatVisible)
		{
			ClearBossDefeatRender();
			bBossDefeatVisible = false;
		}
		return false;
	}

	UWorld& World = *GetWorld();
	const double Now = FPlatformTime::Seconds();
	if (ViewedBossDefeatSerial != BossDefeatCue.Serial)
	{
		ViewedBossDefeatSerial = BossDefeatCue.Serial;
		const double NetworkAge = HasAuthority() ? 0.0 : SynchronizedTime(World) - BossDefeatCue.StartedAt;
		// Once started, use elapsed real time so solo hit-stop doesn't stretch the collapse.
		BossDefeatPlaybackStartedAt = Now - FMath::Clamp(NetworkAge, 0.0, CollapseDuration);
		if (NetworkAge < CollapseDuration && World.GetNetMode() != NM_DedicatedServer)
		{
			const WS2Audio::ESfx Sfx = IsMetallicBossDefeat(BossDefeatCue.BossIndex)
				? WS2Audio::ESfx::BossDownMetal : WS2Audio::ESfx::BossDownStone;
			const FVector& Origin = BossDefeatCue.WorldOrigin;
			WS2Audio::Play(&World, Sfx, Origin, 0.74f);
			if (const APlayerController* Local = World.GetFirstPlayerController(); Local && Local->IsLocalController())
			{
				if (AWS2ArenaCamera* Camera = Cast<AWS2ArenaCamera>(Local->GetViewTarget()))
				{
					Camera->HoldBossDefeatFrame(FVector2D(Origin), CollapseDuration - FMath::Max(NetworkAge, 0.0));
				}
			}
			if (TraceDefeat())
			{
				const FString& Boss = WS2::FDatabase::Get().Bosses[BossDefeatCue.BossIndex].Id;
				WS2PackageTrace::Write(FString::Printf(
					TEXT("BOSS DEFEAT SOUND role=%s serial=%u boss=%s sfx=%s origin=(%.1f,%.1f,%.1f)"),
					WS2CameraImpact::Role(World), BossDefeatCue.Serial, *Boss, WS2Audio::Detail::CueName(Sfx),
					Origin.X, Origin.Y, Origin.Z));
			}
		}
	}
	const double Age = Now - BossDefeatPlaybackStartedAt;
	if (Age >= CueLifetime && HasAuthority())
	{
		BossDefeatCue = {};
	}
	if (Age >= CollapseDuration || World.GetNetMode() == NM_DedicatedServer)
	{
		if (bBossDefeatVisible)
		{
			ClearBossDefeatRender();
			bBossDefeatVisible = false;
		}
		return false;
	}

	const float Progress = static_cast<float>(Age / CollapseDuration);
	const int32 Fragments = DrawBossDefeat(BossDefeatCue, Progress);
	if (Fragments == INDEX_NONE && bBossDefeatVisible)
	{
		// Early rejection: drop the layers from the previous frame once.
		ClearBossDefeatRender();
	}
	bBossDefeatVisible = Fragments != INDEX_NONE;
	if (!bBossDefeatVisible || !TraceDefeat())
	{
		return false;
	}

	const FString& Boss = WS2::FDatabase::Get().Bosses[BossDefeatCue.BossIndex].Id;
	const FVector& Origin = BossDefeatCue.WorldOrigin;
	const TCHAR* RoleName = WS2CameraImpact::Role(World);
	WS2PackageTrace::Write(FString::Printf(
		TEXT("BOSS DEFEAT FRAME role=%s serial=%u boss=%s origin=(%.1f,%.1f,%.1f) age=%.3f pose=%.3f fragments=%d"),
		RoleName, BossDefeatCue.Serial, *Boss, Origin.X, Origin.Y, Origin.Z, Age, Progress, Fragments));

	if (Age < CaptureAge || DefeatShotStem().IsEmpty() || CapturedBossDefeatSerial == BossDefeatCue.Serial)
	{
		return false;
	}
	const APlayerController* Controller = World.GetFirstPlayerController();
	FVector2D Screen;
	if (!Controller || !Controller->IsLocalController() ||
		!Controller->ProjectWorldLocationToScreen(Origin + FVector(0.0, 0.0, 90.0), Screen))
	{
		return false;
	}

	FVector2D PlayerScreen(-1.0, -1.0);
	if (const APawn* LocalPawn = Controller->GetPawn())
	{
		Controller->ProjectWorldLocationToScreen(LocalPawn->GetActorLocation(), PlayerScreen);
	}
	int32 Width = 0;
	int32 Height = 0;
	Controller->GetViewportSize(Width, Height);
	const FString Shot = FString::Printf(TEXT("%s_%s.png"), *DefeatShotStem(), *Boss);
	CapturedBossDefeatSerial = BossDefeatCue.Serial;
	FScreenshotRequest::RequestScreenshot(Shot, true, false);
	WS2PackageTrace::Write(FString::Printf(
		TEXT("BOSS DEFEAT SHOT role=%s serial=%u boss=%s origin=(%.1f,%.1f,%.1f) age=%.3f pose=%.3f ")
		TEXT("palette=%s fragments=%d sparks=%d dust=%d screen=(%.1f,%.1f) playerScreen=(%.1f,%.1f) viewport=%dx%d screenshot=%s"),
		RoleName, BossDefeatCue.Serial, *Boss, Origin.X, Origin.Y, Origin.Z, Age, Progress,
		IsMetallicBossDefeat(BossDefeatCue.BossIndex) ? TEXT("steel") : TEXT("sandstone"), Fragments,
		BossDefeatSparks ? BossDefeatSparks->GetInstanceCount() : 0,
		BossDefeatDust ? BossDefeatDust->GetInstanceCount() : 0, Screen.X, Screen.Y,
		PlayerScreen.X, PlayerScreen.Y, Width, Height, *Shot));
	return true;
}
