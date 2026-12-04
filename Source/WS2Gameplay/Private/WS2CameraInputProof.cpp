#include "WS2CameraInputProof.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SceneView.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2CameraInputProof, Log, All);

namespace
{
	struct FInputCase
	{
		const TCHAR* Name;
		FKey Key;
		float Value;
		FVector2D ExpectedScreen;
	};

	const FInputCase Cases[] = {
		{TEXT("w"), EKeys::W, 1.f, {0.0, -1.0}},
		{TEXT("d"), EKeys::D, 1.f, {1.0, 0.0}},
		{TEXT("s"), EKeys::S, 1.f, {0.0, 1.0}},
		{TEXT("a"), EKeys::A, 1.f, {-1.0, 0.0}},
		{TEXT("stick_up"), EKeys::Gamepad_LeftY, 0.82f, {0.0, -1.0}},
		{TEXT("stick_right"), EKeys::Gamepad_LeftX, 0.82f, {1.0, 0.0}},
		{TEXT("stick_down"), EKeys::Gamepad_LeftY, -0.82f, {0.0, 1.0}},
		{TEXT("stick_left"), EKeys::Gamepad_LeftX, -0.82f, {-1.0, 0.0}},
		{TEXT("stick_deadzone"), EKeys::Gamepad_LeftX, 0.18f, {0.0, 0.0}},
	};

	enum class EStage : uint8
	{
		Prepare, Move, Observe, BeforeBoss, Boss, Done
	};

	struct FViewSample
	{
		FIntRect Rect{};
		FMatrix Matrix = FMatrix::Identity;
		FVector Camera = FVector::ZeroVector;

		bool Project(const FVector& World, FVector2D& Screen) const
		{
			return FSceneView::ProjectWorldToScreen(World, Rect, Matrix, Screen) && !Screen.ContainsNaN();
		}

		bool InFrame(const FVector2D& Screen) const
		{
			const FVector2D Margin(Rect.Width() * 0.10, Rect.Height() * 0.10);
			return Screen.X >= Rect.Min.X + Margin.X && Screen.Y >= Rect.Min.Y + Margin.Y &&
				Screen.X <= Rect.Max.X - Margin.X && Screen.Y <= Rect.Max.Y - Margin.Y;
		}
	};

	struct FProof
	{
		TWeakObjectPtr<AWS2PlayerController> Owner;
		FViewSample Before;
		FVector Anchor = FVector::ZeroVector;
		EStage Stage = EStage::Prepare;
		double At = 0.0;
		int32 Index = 0;
		int32 Failures = 0;
		bool bSetup = false;
		bool bHorizontalPan = false;
		bool bVerticalPan = false;
		bool bRequireHorizontalPan = true;
	};

	void Trace(const FString& Text)
	{
		UE_LOG(LogWS2CameraInputProof, Display, TEXT("%s"), *Text);
		WS2PackageTrace::Write(Text);
	}

	bool ReadView(AWS2PlayerController& Controller, FViewport& Viewport, FViewSample& Out)
	{
		ULocalPlayer* LocalPlayer = Controller.GetLocalPlayer();
		FSceneViewProjectionData Projection;
		if (!LocalPlayer || !LocalPlayer->GetProjectionData(&Viewport, Projection))
		{
			return false;
		}
		Out.Rect = Projection.GetConstrainedViewRect();
		Out.Matrix = Projection.ComputeViewProjectionMatrix();
		Out.Camera = Projection.ViewOrigin;
		return Out.Rect.Width() > 0 && Out.Rect.Height() > 0 && !Out.Camera.ContainsNaN();
	}

	void SendInput(AWS2PlayerController& Controller, FViewport& Viewport, const FInputCase& Case,
		float DeltaSeconds, bool bActive)
	{
		const uint64 Stamp = FPlatformTime::Cycles64();
		if (Case.Key.IsAnalog())
		{
			Controller.InputKey(FInputKeyEventArgs(&Viewport, INPUTDEVICEID_NONE, Case.Key,
				bActive ? Case.Value : 0.f, DeltaSeconds, 1, Stamp));
		}
		else
		{
			Controller.InputKey(FInputKeyEventArgs(&Viewport, INPUTDEVICEID_NONE, Case.Key,
				bActive ? IE_Pressed : IE_Released, 1.f, false, Stamp));
		}
	}

	bool FindTestAnchor(const AWS2Arena& Arena, double PawnZ, FVector& Out)
	{
		const FVector2D Extent = Arena.GetExtent();
		const double Offsets[] = {0.0, 0.12, -0.12, 0.23, -0.23, 0.33, -0.33};
		// Prefer a free corridor on the lateral midline. Close to an arena
		// edge, a correct camera can clamp on the side the input is testing.
		for (const double Y : Offsets)
		{
			for (const double X : Offsets)
			{
				const FVector2D At = Extent * FVector2D(0.5 + X, 0.5 + Y);
				FVector2D Resolved = At;
				if (!Arena.ResolveCircle(Resolved, 160.f) && Arena.GetPoisonDpsAt(At) <= 0.f)
				{
					Out = FVector(Arena.ArenaToWorld(At), PawnZ);
					return true;
				}
			}
		}
		return false;
	}

	void Finish(FProof& Proof, const TCHAR* Reason)
	{
		Trace(FString::Printf(TEXT("CAMERA INPUT PROOF RESULT result=%s cases=%d failures=%d horizontalPan=%d verticalPan=%d requireHorizontalPan=%d reason=%s"),
			Proof.Failures == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Index, Proof.Failures,
			Proof.bHorizontalPan, Proof.bVerticalPan, Proof.bRequireHorizontalPan, Reason));
		Proof.Stage = EStage::Done;
	}

	void ObserveCase(FProof& Proof, const FViewSample& View, const FVector& Location)
	{
		const FInputCase& Case = Cases[Proof.Index];
		FVector2D StartScreen = FVector2D::ZeroVector;
		FVector2D EndScreen = FVector2D::ZeroVector;
		FVector2D PlayerScreen = FVector2D::ZeroVector;
		FVector2D PanStart = FVector2D::ZeroVector;
		FVector2D PanEnd = FVector2D::ZeroVector;
		const bool bProjected = Proof.Before.Project(Proof.Anchor, StartScreen) &&
			Proof.Before.Project(Location, EndScreen) && View.Project(Location, PlayerScreen) &&
			Proof.Before.Project(FVector(Proof.Before.Camera.X, Proof.Before.Camera.Y, Location.Z), PanStart) &&
			Proof.Before.Project(FVector(View.Camera.X, View.Camera.Y, Location.Z), PanEnd);
		const FVector2D Delta = EndScreen - StartScreen;
		const FVector2D Direction = Case.ExpectedScreen;
		const double Along = FVector2D::DotProduct(Delta, Direction);
		const double Cross = FMath::Abs(FVector2D::CrossProduct(Delta, Direction));
		const double Travel = FVector::Dist2D(Location, Proof.Anchor);
		const double Pan = FVector2D::DotProduct(PanEnd - PanStart, Direction);
		const bool bDirection = Direction.IsZero() ? Travel <= 2.0 : Travel >= 24.0 && Along >= 5.0 &&
			Cross <= FMath::Max(2.0, Along * 0.20);
		const bool bInFrame = bProjected && View.InFrame(PlayerScreen);
		const bool bPass = bInFrame && bDirection;
		if (bPass && Pan > 1.0)
		{
			Proof.bHorizontalPan |= Direction.X != 0.0;
			Proof.bVerticalPan |= Direction.Y != 0.0;
		}
		Proof.Failures += bPass ? 0 : 1;
		Trace(FString::Printf(TEXT("CAMERA INPUT PROOF CASE id=%s key=%s amount=%.2f world=(%.2f,%.2f) screen=(%.2f,%.2f) travel=%.2f pan=%.2f visible=%d result=%s"),
			Case.Name, *Case.Key.ToString(), Case.Value, Location.X - Proof.Anchor.X, Location.Y - Proof.Anchor.Y,
			Delta.X, Delta.Y, Travel, Pan, bInFrame, bPass ? TEXT("PASS") : TEXT("FAIL")));
	}

}

void WS2CameraInputProof::Tick(AWS2PlayerController& Controller, float DeltaSeconds)
{
	static const bool bRequested = []()
	{
		int32 Enabled = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2camerainputproof="), Enabled) && Enabled > 0;
	}();
	if (!bRequested || !Controller.IsLocalController() || Controller.GetNetMode() != NM_Standalone)
	{
		return;
	}

	UWorld* World = Controller.GetWorld();
	AWS2PlayerPawn* Pawn = Controller.GetPawn<AWS2PlayerPawn>();
	AWS2ArenaCamera* Camera = Cast<AWS2ArenaCamera>(Controller.GetViewTarget());
	AWS2GameMode* Game = World ? World->GetAuthGameMode<AWS2GameMode>() : nullptr;
	const AWS2GameState* State = World ? World->GetGameState<AWS2GameState>() : nullptr;
	FViewport* Viewport = World && World->GetGameViewport() ? World->GetGameViewport()->GetGameViewport() : nullptr;
	if (!World || World->IsPaused() || !Pawn || !Camera || !Game || !State || !Viewport || !State->bRunStarted ||
		State->bShopOpen || State->Outcome != EWS2RunOutcome::InProgress || !Game->GetArena() || !Game->GetCrowd())
	{
		return;
	}

	static FProof Proof;
	if (Proof.Owner.Get() != &Controller)
	{
		Proof = FProof{};
		Proof.Owner = &Controller;
	}
	if (Proof.Stage == EStage::Done)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	AWS2Arena& Arena = *Game->GetArena();
	AWS2Crowd& Crowd = *Game->GetCrowd();
	if (!Proof.bSetup)
	{
		Proof.bSetup = true;
		if (!FindTestAnchor(Arena, Pawn->GetActorLocation().Z, Proof.Anchor))
		{
			++Proof.Failures;
			Finish(Proof, TEXT("no_clear_input_lane"));
			return;
		}
		if (UWS2WaveDirector* Director = Game->GetDirector())
		{
			Director->SetComponentTickEnabled(false);
		}
		Crowd.ClearAll();
		Pawn->SetActorLocation(Proof.Anchor);
		Proof.At = Now + 0.65;
		return;
	}

	FViewSample View;
	if (!ReadView(Controller, *Viewport, View))
	{
		return;
	}
	switch (Proof.Stage)
	{
	case EStage::Prepare:
		if (Now >= Proof.At)
		{
			Proof.Before = View;
			Proof.Anchor = Pawn->GetActorLocation();
			if (Proof.Index == 0)
			{
				// Wide viewports can already show the whole arena on the horizontal
				// axis, so verify their steering, safe frame and vertical follow.
				Proof.bRequireHorizontalPan = View.Rect.Width() <= 2 * View.Rect.Height();
				FVector2D At;
				FVector2D Ahead;
				if (!View.Project(Proof.Anchor, At) || !View.Project(Proof.Anchor + FVector(100.0, 0.0, 0.0), Ahead))
				{
					++Proof.Failures;
					Finish(Proof, TEXT("invalid_base_projection"));
					return;
				}
				Trace(FString::Printf(TEXT("CAMERA INPUT PROOF BASE viewport=%dx%d height=%.2f verticalScale=%.6f"),
					View.Rect.Width(), View.Rect.Height(), View.Camera.Z,
					FMath::Abs(Ahead.Y - At.Y) / View.Rect.Height()));
			}
			SendInput(Controller, *Viewport, Cases[Proof.Index], DeltaSeconds, true);
			Proof.Stage = EStage::Move;
			Proof.At = Now + 0.22;
		}
		break;
	case EStage::Move:
		if (Now >= Proof.At)
		{
			SendInput(Controller, *Viewport, Cases[Proof.Index], DeltaSeconds, false);
			Proof.Stage = EStage::Observe;
			Proof.At = Now + 0.24;
		}
		else if (Cases[Proof.Index].Key.IsAnalog())
		{
			SendInput(Controller, *Viewport, Cases[Proof.Index], DeltaSeconds, true);
		}
		break;
	case EStage::Observe:
		if (Now >= Proof.At)
		{
			ObserveCase(Proof, View, Pawn->GetActorLocation());
			Pawn->SetActorLocation(Proof.Anchor);
			++Proof.Index;
			Proof.Stage = Proof.Index < UE_ARRAY_COUNT(Cases) ? EStage::Prepare : EStage::BeforeBoss;
			Proof.At = Now + 0.35;
		}
		break;
	case EStage::BeforeBoss:
		if (Now >= Proof.At)
		{
			Proof.Before = View;
			const WS2::FBossDef* Boss = WS2::FDatabase::Get().FindBoss(TEXT("thermalquelle"));
			FVector2D At = Pawn->GetArenaPos() + FVector2D(320.0, -130.0);
			if (At.X >= Arena.GetExtent().X - 100.0)
			{
				At.X -= 640.0;
			}
			if (!Boss || Crowd.SpawnBoss(*Boss, At, 1.f) == INDEX_NONE)
			{
				++Proof.Failures;
				Finish(Proof, TEXT("boss_failed_to_spawn"));
				return;
			}
			Proof.Stage = EStage::Boss;
			Proof.At = Now + 0.85;
		}
		break;
	case EStage::Boss:
		if (Now >= Proof.At)
		{
			const FVector At = Pawn->GetActorLocation();
			const FVector BossAt(State->BossWorldPos, At.Z);
			FVector2D PlayerScreen = FVector2D::ZeroVector;
			FVector2D BossScreen = FVector2D::ZeroVector;
			const bool bVisible = View.Project(At, PlayerScreen) && View.Project(BossAt, BossScreen) &&
				View.InFrame(PlayerScreen) && View.InFrame(BossScreen);
			const FVector2D TowardBoss = FVector2D(BossAt - At).GetSafeNormal();
			const double Bias = FVector2D::DotProduct(FVector2D(View.Camera - Proof.Before.Camera), TowardBoss);
			const bool bPass = State->bBossAlive && Camera->IsBossFrame() && bVisible && Bias >= 18.0;
			const bool bCameraFollows = Proof.bVerticalPan && (!Proof.bRequireHorizontalPan || Proof.bHorizontalPan);
			Proof.Failures += bPass && bCameraFollows ? 0 : 1;
			Trace(FString::Printf(TEXT("CAMERA INPUT PROOF BOSS active=%d distance=%.2f bias=%.2f player=(%.2f,%.2f) boss=(%.2f,%.2f) visible=%d result=%s"),
				State->bBossAlive && Camera->IsBossFrame(), FVector::Dist2D(At, BossAt), Bias,
				PlayerScreen.X, PlayerScreen.Y, BossScreen.X, BossScreen.Y, bVisible, bPass ? TEXT("PASS") : TEXT("FAIL")));
			Finish(Proof, bCameraFollows ? TEXT("complete") : TEXT("no_camera_follow"));
		}
		break;
	case EStage::Done:
		break;
	}
}
