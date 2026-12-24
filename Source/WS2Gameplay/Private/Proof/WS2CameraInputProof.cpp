#include "WS2CameraInputProof.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "InputKeyEventArgs.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "SceneView.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2CombatCameraFraming.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2InterfaceStyle.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2Settings.h"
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
		Prepare, Move, Observe, Shake, ThirdWait, ThirdBack, BeforeBoss, Boss, Done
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
		bool bShakeStarted = false;
		double ThirdStartedAt = 0.0;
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
		const FVector2D ViewCenter((View.Rect.Min.X + View.Rect.Max.X) * 0.5, (View.Rect.Min.Y + View.Rect.Max.Y) * 0.5);
		const double CenterOffset = bProjected ? FVector2D::Distance(PlayerScreen, ViewCenter) : TNumericLimits<double>::Max();
		const bool bCentered = bProjected && CenterOffset <= 2.0;
		const bool bPass = bInFrame && bDirection && bCentered;
		if (bPass && Pan > 1.0)
		{
			Proof.bHorizontalPan |= Direction.X != 0.0;
			Proof.bVerticalPan |= Direction.Y != 0.0;
		}
		Proof.Failures += bPass ? 0 : 1;
		Trace(FString::Printf(TEXT("CAMERA INPUT PROOF CASE id=%s key=%s amount=%.2f world=(%.2f,%.2f) screen=(%.2f,%.2f) centerOffset=%.2f travel=%.2f pan=%.2f visible=%d result=%s"),
			Case.Name, *Case.Key.ToString(), Case.Value, Location.X - Proof.Anchor.X, Location.Y - Proof.Anchor.Y,
					Delta.X, Delta.Y, CenterOffset, Travel, Pan, bInFrame, bPass ? TEXT("PASS") : TEXT("FAIL")));
	}

	// 318 lies in the fade range (between close 280 and fade 390): the ground
	// anchor is still inside the guide band while the tall mesh top reaches
	// into the HUD stack, so only the silhouette target can produce the arrow.
	constexpr double BossProofDistances[] = { 180.0, 260.0, 318.0, 420.0, 900.0 };
	constexpr int32 BossProofCount = UE_ARRAY_COUNT(BossProofDistances);
	constexpr int32 BossProofLaneLength = 900;
	constexpr int32 BossProofInShotIndex = 1;
	constexpr int32 BossProofDeathIndex = 1;
	// The proof reads the live HUD stack measurement and the effective boss guide
	// band from the controller, so every viewport format is checked against the
	// same production values that place the arrow.

	const TCHAR* BossProofShotName(int32 Index)
	{
		switch (Index)
		{
		case 0: return TEXT("camera_06_boss_180.png");
		case 1: return TEXT("camera_08_boss_260.png");
		case 2: return TEXT("camera_12_boss_318.png");
		case 3: return TEXT("camera_13_boss_420.png");
		default: return TEXT("camera_14_boss_900.png");
		}
	}

	/** Finds a clear screen-up lane of at least 900 units for the boss distance proof. */
	bool FindBossLane(const AWS2Arena& Arena, double Length, float ClearRadius, FVector2D& OutStart, FVector2D& OutEnd)
	{
		const FVector2D Extent = Arena.GetExtent();
		const double Margin = 70.0 + ClearRadius;
		const double MinStartX = Margin;
		const double MaxStartX = Extent.X - Margin - Length;
		if (MaxStartX <= MinStartX)
		{
			return false;
		}
		const double CenterX = (MinStartX + MaxStartX) * 0.5;
		const double CenterY = Extent.Y * 0.5;
		double BestScore = TNumericLimits<double>::Max();
		FVector2D BestStart = FVector2D::ZeroVector;
		bool bFound = false;
		for (int32 Row = 0; Row <= 24; ++Row)
		{
			const int32 StepY = (Row + 1) / 2;
			const double DirY = (Row % 2 == 0) ? -1.0 : 1.0;
			const double Y = CenterY + DirY * StepY * 30.0;
			if (Y < Margin || Y > Extent.Y - Margin)
			{
				continue;
			}
			for (int32 Col = 0; Col <= 24; ++Col)
			{
				const int32 StepX = (Col + 1) / 2;
				const double DirX = (Col % 2 == 0) ? -1.0 : 1.0;
				const double X0 = CenterX + DirX * StepX * 25.0;
				if (X0 < MinStartX || X0 > MaxStartX)
				{
					continue;
				}
				const FVector2D Start(X0, Y);
				bool bClear = true;
				for (double Along = 0.0; Along <= Length && bClear; Along += 25.0)
				{
					FVector2D Sample = Start + FVector2D(Along, 0.0);
					if (Arena.ResolveCircle(Sample, ClearRadius) || Arena.GetPoisonDpsAt(Sample) > 0.f)
					{
						bClear = false;
					}
				}
				if (bClear)
				{
					const double Score = FMath::Abs(X0 - CenterX) + FMath::Abs(Y - CenterY) * 0.5;
					if (Score < BestScore)
					{
						BestScore = Score;
						BestStart = Start;
						bFound = true;
					}
				}
			}
		}
		if (!bFound)
		{
			return false;
		}
		OutStart = BestStart;
		OutEnd = BestStart + FVector2D(Length, 0.0);
		return true;
	}

	enum class EVisualStage : uint8
	{
		Center, CenterShot, Edge, EdgeShot, Shake, ShakeShot, Third, ThirdShot,
		ThirdWall, ThirdWallShot, ThirdBuilding, ThirdBuildingShot,
		BossLane, BossSpawn, BossInShot, BossInShotWait, BossSettle, BossShot,
		BossKill, BossDeathShot, BossReturn, BossReturnShot, BossAfterDeath, BossAfterShot,
		BossNext, Done
	};

	struct FVisualProof
	{
		TWeakObjectPtr<AWS2PlayerController> Owner;
		EVisualStage Stage = EVisualStage::Center;
		double At = 0.0;
		double ShotAtReal = 0.0;
		double ThirdStartedAt = 0.0;
		int32 Fails = 0;
		int32 Shots = 0;
		int32 FormatW = 0;
		int32 FormatH = 0;
		double BossWarningSeenAt = 0.0;
		double WarningBaseHudFraction = 0.0;
		bool bHasWarningBase = false;
		double LastSettleStackFraction = 0.0;
		int32 StableStackTicks = 0;
		double BossCenteredMaxOffset = 0.0;
		double BossCenteredMaxStep = 0.0;
		FVector2D LastBossPlayerScreen = FVector2D::ZeroVector;
		bool bHasBossPlayerScreen = false;
		int32 BossCenteredFrames = 0;
		bool bSetup = false;
		bool bShakeRequested = false;
		bool bShakeChecked = false;
		double ShakePlayedAt = 0.0;
		FVector Anchor = FVector::ZeroVector;
		FVector2D EdgeArena = FVector2D::ZeroVector;
		FVector2D BuildingMin = FVector2D::ZeroVector;
		FVector2D BuildingMax = FVector2D::ZeroVector;
		float BuildingHeight = 0.f;
		FString ShotPath;
		FVector ShakeBaseCamera = FVector::ZeroVector;
		// Boss dolly proof: the player is held at a fixed distance on the screen-up axis.
		int32 BossIndex = 0;
		int32 BossKillHits = 0;
		bool bSampleDolly = false;
		double BossSpawnedAt = 0.0;
		double BossDeathAt = 0.0;
		double BossKillStartedAt = 0.0;
		double BossPhaseWaitAt = 0.0;
		double PreBossHeight = 0.0;
		double BossPeakHeight = 0.0;
		double MaxHeightStep = 0.0;
		double LastHeightSample = 0.0;
		double LastHeightTime = 0.0;
		double LastBigStepAt = 0.0;
		FVector2D BossLaneStart = FVector2D::ZeroVector;
		FVector2D BossLaneEnd = FVector2D::ZeroVector;
		FVector2D BossLaneEndWorld = FVector2D::ZeroVector;
	};

	FString VisualShotDir()
	{
		static const FString Dir = []()
		{
			FString Value;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2proofdir="), Value) && !Value.IsEmpty())
			{
				return FPaths::ConvertRelativePathToFull(Value);
			}
			return FString();
		}();
		return Dir;
	}

	bool VisualProofRequested()
	{
		static const bool bRequested = []()
		{
			int32 Enabled = 0;
			return FParse::Value(FCommandLine::Get(), TEXT("ws2cameravisual="), Enabled) && Enabled > 0;
		}();
		return bRequested;
	}

	bool FindBuildingViewSpot(AWS2Arena& Arena, float Radius, FVector2D& OutSpot, FVector2D& OutMin,
		FVector2D& OutMax, float& OutHeight)
	{
		const FVector2D Extent = Arena.GetExtent();
		float BestHeight = 0.f;
		for (const AWS2Arena::FBlock& Block : Arena.Blocks)
		{
			if (Block.Height < 110.f || Block.bCover)
			{
				continue;
			}
			if (Block.Min.X <= 90.f || Block.Max.X >= Extent.X - 90.f || Block.Min.Y <= 90.f || Block.Max.Y >= Extent.Y - 90.f)
			{
				continue;
			}
			const float X = Block.Max.X + Radius + 6.f;
			if (X > Extent.X - 70.f - Radius)
			{
				continue;
			}
			const float YMid = (Block.Min.Y + Block.Max.Y) * 0.5f;
			for (int32 Step = 0; Step <= 48; ++Step)
			{
				const int32 K = (Step + 1) / 2;
				const float Dir = (Step % 2 == 0) ? -1.f : 1.f;
				const float Y = YMid + Dir * K * 14.f;
				if (Y < 70.f + Radius || Y > Extent.Y - 70.f - Radius)
				{
					continue;
				}
				const FVector2D Candidate(X, Y);
				FVector2D Resolved = Candidate;
				if (!Arena.ResolveCircle(Resolved, Radius) && FVector2D::Distance(Resolved, Candidate) < 0.5f
					&& Arena.GetPoisonDpsAt(Candidate) <= 0.f)
				{
					if (Block.Height > BestHeight)
					{
						BestHeight = Block.Height;
						OutSpot = Candidate;
						OutMin = Block.Min;
						OutMax = Block.Max;
						OutHeight = Block.Height;
					}
					break;
				}
			}
		}
		return BestHeight > 0.f;
	}

	void RequestVisualShot(FVisualProof& Proof, const TCHAR* Name, const TCHAR* Tag)
	{
		const FString Dir = VisualShotDir();
		Proof.ShotPath = FPaths::Combine(Dir, Name);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Proof.ShotPath), true);
		Proof.ShotAtReal = FPlatformTime::Seconds();
		FScreenshotRequest::RequestScreenshot(Proof.ShotPath, true, false);
		Trace(FString::Printf(TEXT("CAMERA VISUAL SHOT tag=%s path=%s"), Tag, *Proof.ShotPath));
	}

	int32 VisualShotReady(const FVisualProof& Proof)
	{
		const double RealNow = FPlatformTime::Seconds();
		if (FScreenshotRequest::IsScreenshotRequested())
		{
			return RealNow - Proof.ShotAtReal > 15.0 ? -1 : 0;
		}
		if (!IFileManager::Get().FileExists(*Proof.ShotPath))
		{
			return RealNow - Proof.ShotAtReal > 15.0 ? -1 : 0;
		}
		return RealNow - Proof.ShotAtReal >= 0.35 ? 1 : 0;
	}

	FVector2D ViewCenterOf(const FViewSample& View)
	{
		return FVector2D((View.Rect.Min.X + View.Rect.Max.X) * 0.5, (View.Rect.Min.Y + View.Rect.Max.Y) * 0.5);
	}

	void TraceVisualView(const TCHAR* Tag, const FViewSample& View, const FVector& PawnAt, AWS2ArenaCamera& Camera,
		const AWS2GameState* State, bool bBossSpawned)
	{
		FVector2D PlayerScreen = FVector2D::ZeroVector;
		const bool bProjected = View.Project(PawnAt, PlayerScreen);
		const double PlayerOffset = bProjected ? FVector2D::Distance(PlayerScreen, ViewCenterOf(View)) : TNumericLimits<double>::Max();
		FVector2D BossScreen = FVector2D::ZeroVector;
		const FVector BossAt(State ? State->BossWorldPos.X : 0.0, State ? State->BossWorldPos.Y : 0.0, PawnAt.Z);
		const bool bBossProjected = bBossSpawned && View.Project(BossAt, BossScreen);
		const bool bBossVisible = bBossProjected && View.InFrame(BossScreen);
		const double BossOffset = bBossProjected ? FVector2D::Distance(BossScreen, ViewCenterOf(View)) : -1.0;
		Trace(FString::Printf(
			TEXT("CAMERA VISUAL VIEW tag=%s viewport=%dx%d playerCenterOffset=%.2f player=(%.2f,%.2f) camera=(%.2f,%.2f,%.2f) thirdPerson=%d thirdBlend=%.4f bossVisible=%d boss=(%.2f,%.2f) bossOffset=%.2f bossSpawned=%d"),
			Tag, View.Rect.Width(), View.Rect.Height(), PlayerOffset, PlayerScreen.X, PlayerScreen.Y,
			View.Camera.X, View.Camera.Y, View.Camera.Z, Camera.IsThirdPerson() ? 1 : 0, Camera.GetThirdBlend(),
			bBossVisible ? 1 : 0, BossScreen.X, BossScreen.Y, BossOffset, bBossSpawned ? 1 : 0));
	}

	void TickVisualProof(AWS2PlayerController& Controller, float DeltaSeconds, UWorld& World, AWS2PlayerPawn& Pawn,
		AWS2ArenaCamera& Camera, AWS2GameMode& Game, const AWS2GameState& State, FViewport& Viewport)
	{
		(void)DeltaSeconds;
		static FVisualProof Proof;
		if (Proof.Owner.Get() != &Controller)
		{
			Proof = FVisualProof{};
			Proof.Owner = &Controller;
			Proof.Stage = EVisualStage::Center;
		}
		if (Proof.Stage == EVisualStage::Done)
		{
			return;
		}
		AWS2Arena& Arena = *Game.GetArena();
		AWS2Crowd& Crowd = *Game.GetCrowd();
		const double Now = World.GetTimeSeconds();
		const float PawnZ = Pawn.GetActorLocation().Z;

		const auto TeleportArena = [&](const FVector2D& ArenaPos)
		{
			const FVector2D WorldPos = Arena.ArenaToWorld(ArenaPos);
			Pawn.SetActorLocation(FVector(WorldPos.X, WorldPos.Y, PawnZ), false, nullptr, ETeleportType::TeleportPhysics);
		};

		FViewSample View;
		const bool bView = ReadView(Controller, Viewport, View);
		// Camera view and the pawn it framed belong together: HoldBossDistance()
		// moves the pawn after ReadView, so all centering checks use this snapshot.
		const FVector FramedPawn = Pawn.GetActorLocation();
		if (Proof.FormatW <= 0 && bView)
		{
			Proof.FormatW = View.Rect.Width();
			Proof.FormatH = View.Rect.Height();
			Trace(FString::Printf(TEXT("CAMERA VISUAL FORMAT viewport=%dx%d"), Proof.FormatW, Proof.FormatH));
		}
		// Continuous centering check across the whole boss sequence: every frame
		// with an active boss camera must keep the player on the view center.
		if (bView && Proof.Stage >= EVisualStage::BossSpawn && Proof.Stage <= EVisualStage::BossAfterDeath &&
			State.bBossAlive && Camera.IsBossFrame())
		{
			FVector2D CenterScreen = FVector2D::ZeroVector;
			if (View.Project(FramedPawn, CenterScreen))
			{
				Proof.BossCenteredMaxOffset = FMath::Max(Proof.BossCenteredMaxOffset,
					FVector2D::Distance(CenterScreen, ViewCenterOf(View)));
				if (Proof.bHasBossPlayerScreen)
				{
					Proof.BossCenteredMaxStep = FMath::Max(Proof.BossCenteredMaxStep,
						FVector2D::Distance(CenterScreen, Proof.LastBossPlayerScreen));
				}
				Proof.LastBossPlayerScreen = CenterScreen;
				Proof.bHasBossPlayerScreen = true;
				++Proof.BossCenteredFrames;
			}
			else
			{
				Proof.BossCenteredMaxOffset = TNumericLimits<double>::Max();
			}
		}

		if (Proof.bSampleDolly)
		{
			const double HeightSample = Camera.GetCurrentHeight();
			const double Step = FMath::Abs(HeightSample - Proof.LastHeightSample);
			if (Now - Proof.LastHeightTime <= 0.6)
			{
				Proof.MaxHeightStep = FMath::Max(Proof.MaxHeightStep, Step);
				if (Step > 2.0)
				{
					Proof.LastBigStepAt = Now;
				}
			}
			Proof.BossPeakHeight = FMath::Max(Proof.BossPeakHeight, HeightSample);
			Proof.LastHeightSample = HeightSample;
			Proof.LastHeightTime = Now;
		}

		// Keep the active boss at exactly the tested distance on the screen-up axis.
		const auto HoldBossDistance = [&]()
		{
			if (!State.bBossAlive || !Proof.bSampleDolly)
			{
				return;
			}
			const FVector2D BossWorld = State.BossWorldPos;
			if (FVector2D::Distance(BossWorld, Proof.BossLaneEndWorld) > 180.0)
			{
				return;
			}
			const double Distance = BossProofDistances[Proof.BossIndex];
			Pawn.SetActorLocation(FVector(BossWorld.X - Distance, BossWorld.Y, PawnZ), false, nullptr, ETeleportType::TeleportPhysics);
		};

		if (!Proof.bSetup)
		{
			Proof.bSetup = true;
			if (!FindTestAnchor(Arena, PawnZ, Proof.Anchor))
			{
				++Proof.Fails;
				Trace(FString::Printf(TEXT("CAMERA VISUAL RESULT result=FAIL reason=no_clear_anchor viewport=%dx%d"), Proof.FormatW, Proof.FormatH));
				Proof.Stage = EVisualStage::Done;
				UKismetSystemLibrary::QuitGame(&Controller, nullptr, EQuitPreference::Quit, false);
				return;
			}
			if (UWS2WaveDirector* Director = Game.GetDirector())
			{
				Director->SetComponentTickEnabled(false);
			}
			Crowd.ClearAll();
			// Keep the wave-1 tutorial card visible here: the third-person shots
			// verify that the HUD hides it while the close camera is active.
			const float Radius = Pawn.GetRadius();
			Proof.EdgeArena = FVector2D(70.f + Radius + 10.f, Arena.GetExtent().Y * 0.5f);
			Arena.ResolveCircle(Proof.EdgeArena, Radius);
			FVector2D BuildingSpot = FVector2D::ZeroVector;
			FVector2D BlockMin = FVector2D::ZeroVector;
			FVector2D BlockMax = FVector2D::ZeroVector;
			float BlockHeight = 0.f;
			if (!FindBuildingViewSpot(Arena, Radius, BuildingSpot, BlockMin, BlockMax, BlockHeight))
			{
				Trace(TEXT("CAMERA VISUAL WARN no_building_spot"));
			}
			Proof.BuildingMin = BuildingSpot;
			Proof.BuildingMax = BlockMin;
			Proof.BuildingHeight = BlockHeight;
			Trace(FString::Printf(TEXT("CAMERA VISUAL SETUP anchor=(%.1f,%.1f) edge=(%.1f,%.1f) building=(%.1f,%.1f) buildingHeight=%.0f buildingBlock=(%.0f,%.0f)-(%.0f,%.0f)"),
				Proof.Anchor.X, Proof.Anchor.Y, Proof.EdgeArena.X, Proof.EdgeArena.Y, Proof.BuildingMin.X, Proof.BuildingMin.Y,
				Proof.BuildingHeight, BlockMin.X, BlockMin.Y, BlockMax.X, BlockMax.Y));
			// Wait past the autostart studio/title flash so the captures show the
			// running arena only.
			Pawn.SetActorLocation(Proof.Anchor);
			Proof.At = FMath::Max(Now + 0.7, 12.0);
			Proof.Stage = EVisualStage::Center;
			return;
		}

		const auto ShotFinished = [&](const TCHAR* Tag, EVisualStage Next, double Delay) -> bool
		{
			const int32 Ready = VisualShotReady(Proof);
			if (Ready == 0)
			{
				return false;
			}
			if (Ready < 0)
			{
				++Proof.Fails;
				Trace(FString::Printf(TEXT("CAMERA VISUAL SHOT TIMEOUT tag=%s path=%s"), Tag, *Proof.ShotPath));
			}
			else
			{
				++Proof.Shots;
				Trace(FString::Printf(TEXT("CAMERA VISUAL SHOT DONE tag=%s path=%s"), Tag, *Proof.ShotPath));
			}
			Proof.Stage = Next;
			Proof.At = Now + Delay;
			return true;
		};
		const auto CheckOverhead = [&](const TCHAR* Label)
		{
			FVector2D PlayerScreen = FVector2D::ZeroVector;
			const bool bPlayerProjected = View.Project(Pawn.GetActorLocation(), PlayerScreen);
			const double Offset = bPlayerProjected ? FVector2D::Distance(PlayerScreen, ViewCenterOf(View)) : TNumericLimits<double>::Max();
			const double CameraAbovePlayer = View.Camera.Z - Pawn.GetActorLocation().Z;
			const bool bPass = bPlayerProjected && Offset <= 2.0
				&& CameraAbovePlayer >= WS2::CombatFraming::ThirdPersonBlockedHeight * 0.9;
			Proof.Fails += bPass ? 0 : 1;
			Trace(FString::Printf(TEXT("CAMERA VISUAL %s CHECK cameraAbovePlayer=%.1f playerCenterOffset=%.2f result=%s"),
				Label, CameraAbovePlayer, Offset, bPass ? TEXT("PASS") : TEXT("FAIL")));
		};

		switch (Proof.Stage)
		{
		case EVisualStage::Center:
			if (Now >= Proof.At && bView)
			{
				TraceVisualView(TEXT("center_topdown"), View, Pawn.GetActorLocation(), Camera, &State, false);
				RequestVisualShot(Proof, TEXT("camera_00_center_topdown.png"), TEXT("center_topdown"));
				Proof.Stage = EVisualStage::CenterShot;
			}
			return;
		case EVisualStage::CenterShot:
			if (ShotFinished(TEXT("center_topdown"), EVisualStage::Edge, 0.2))
			{
				TeleportArena(Proof.EdgeArena);
				Proof.At = Now + 0.7;
			}
			return;
		case EVisualStage::Edge:
			if (Now >= Proof.At && bView)
			{
				TraceVisualView(TEXT("edge_topdown"), View, Pawn.GetActorLocation(), Camera, &State, false);
				RequestVisualShot(Proof, TEXT("camera_01_edge_topdown.png"), TEXT("edge_topdown"));
				Proof.Stage = EVisualStage::EdgeShot;
			}
			return;
		case EVisualStage::EdgeShot:
			if (ShotFinished(TEXT("edge_topdown"), EVisualStage::Shake, 0.2))
			{
				Pawn.SetActorLocation(Proof.Anchor);
				Proof.At = Now + 0.6;
			}
			return;
		case EVisualStage::Shake:
			if (Now >= Proof.At && bView)
			{
				TraceVisualView(TEXT("shake_before"), View, Pawn.GetActorLocation(), Camera, &State, false);
				Proof.ShakeBaseCamera = View.Camera;
				Proof.bShakeRequested = false;
				Proof.bShakeChecked = false;
				Proof.ShakePlayedAt = FPlatformTime::Seconds();
				Camera.PlayPlayerHurtShake(1.f);
				Proof.Stage = EVisualStage::ShakeShot;
			}
			return;
		case EVisualStage::ShakeShot:
			// Let the next camera frame sample the hurt shake before capturing it.
			if (!Proof.bShakeRequested)
			{
				if (FPlatformTime::Seconds() - Proof.ShakePlayedAt < 0.035)
				{
					return;
				}
				Proof.bShakeRequested = true;
				RequestVisualShot(Proof, TEXT("camera_02_hit_shake.png"), TEXT("hit_shake"));
				return;
			}
			// The next camera frame is the one the screenshot captured.
			if (!Proof.bShakeChecked && bView && FPlatformTime::Seconds() > Proof.ShotAtReal)
			{
				Proof.bShakeChecked = true;
				FVector2D PlayerScreen = FVector2D::ZeroVector;
				const bool bPlayerProjected = View.Project(Pawn.GetActorLocation(), PlayerScreen);
				const double Offset = bPlayerProjected ? FVector2D::Distance(PlayerScreen, ViewCenterOf(View)) : TNumericLimits<double>::Max();
				const double Shift = FVector::Dist2D(View.Camera, Proof.ShakeBaseCamera);
				const bool bPass = bPlayerProjected && Offset <= 2.0 && Shift > 2.0;
				Proof.Fails += bPass ? 0 : 1;
				Trace(FString::Printf(TEXT("CAMERA VISUAL SHAKE cameraShift=%.2f playerCenterOffset=%.2f result=%s"),
					Shift, Offset, bPass ? TEXT("PASS") : TEXT("FAIL")));
			}
			if (ShotFinished(TEXT("hit_shake"), EVisualStage::Third, 0.2))
			{
				WS2Settings::SetThirdPersonCamera(true);
				Camera.SetThirdPerson(true);
				Proof.ThirdStartedAt = Now;
				Proof.Stage = EVisualStage::Third;
				Proof.At = Now + 0.1;
			}
			return;
		case EVisualStage::Third:
			if (Now >= Proof.At)
			{
				if (Camera.GetThirdBlend() < 0.999f && Now - Proof.ThirdStartedAt < 10.0)
				{
					Proof.At = Now + 0.1;
					return;
				}
				if (Camera.GetThirdBlend() < 0.999f)
				{
					++Proof.Fails;
					Trace(FString::Printf(TEXT("CAMERA VISUAL FAIL third_blend_timeout blend=%.4f"), Camera.GetThirdBlend()));
				}
				if (bView)
				{
					TraceVisualView(TEXT("third_person"), View, Pawn.GetActorLocation(), Camera, &State, false);
				}
				RequestVisualShot(Proof, TEXT("camera_03_third_person.png"), TEXT("third_person"));
				Proof.Stage = EVisualStage::ThirdShot;
			}
			return;
		case EVisualStage::ThirdShot:
			if (ShotFinished(TEXT("third_person"), EVisualStage::ThirdWall, 0.2))
			{
				TeleportArena(Proof.EdgeArena);
				Proof.At = Now + 0.7;
			}
			return;
		case EVisualStage::ThirdWall:
			if (Now >= Proof.At && bView)
			{
				TraceVisualView(TEXT("third_wall"), View, Pawn.GetActorLocation(), Camera, &State, false);
				CheckOverhead(TEXT("WALL"));
				RequestVisualShot(Proof, TEXT("camera_04_third_wall.png"), TEXT("third_wall"));
				Proof.Stage = EVisualStage::ThirdWallShot;
			}
			return;
		case EVisualStage::ThirdWallShot:
			if (ShotFinished(TEXT("third_wall"), EVisualStage::ThirdBuilding, 0.2))
			{
				if (!Proof.BuildingMin.IsZero())
				{
					TeleportArena(Proof.BuildingMin);
				}
				Proof.At = Now + 0.7;
			}
			return;
		case EVisualStage::ThirdBuilding:
			if (Now >= Proof.At && bView)
			{
				TraceVisualView(TEXT("third_building"), View, Pawn.GetActorLocation(), Camera, &State, false);
				CheckOverhead(TEXT("BUILDING"));
				RequestVisualShot(Proof, TEXT("camera_05_third_building.png"), TEXT("third_building"));
				Proof.Stage = EVisualStage::ThirdBuildingShot;
			}
			return;
		case EVisualStage::ThirdBuildingShot:
			if (ShotFinished(TEXT("third_building"), EVisualStage::BossLane, 0.2))
			{
				WS2Settings::SetThirdPersonCamera(false);
				Camera.SetThirdPerson(false);
				Pawn.SetActorLocation(Proof.Anchor);
				Proof.ThirdStartedAt = Now;
				Proof.Stage = EVisualStage::BossLane;
				Proof.At = Now + 0.1;
			}
			return;
		case EVisualStage::BossLane:
			if (Now >= Proof.At)
			{
				// Bosses only appear on boss waves, where the wave-1 tutorial is gone.
				WS2InterfaceStyle::SetOnboardingHidden(true);
				if (Camera.GetThirdBlend() > 0.001f && Now - Proof.ThirdStartedAt < 10.0)
				{
					Proof.At = Now + 0.1;
					return;
				}
				if (Camera.GetThirdBlend() > 0.001f)
				{
					++Proof.Fails;
					Trace(FString::Printf(TEXT("CAMERA VISUAL FAIL third_off_timeout blend=%.4f"), Camera.GetThirdBlend()));
				}
				if (!FindBossLane(Arena, BossProofLaneLength, 74.f, Proof.BossLaneStart, Proof.BossLaneEnd))
				{
					++Proof.Fails;
					Trace(TEXT("CAMERA VISUAL FAIL boss_lane_missing"));
					Trace(FString::Printf(TEXT("CAMERA VISUAL RESULT result=FAIL fails=%d shots=%d viewport=%dx%d"), Proof.Fails, Proof.Shots, Proof.FormatW, Proof.FormatH));
					Proof.Stage = EVisualStage::Done;
					UKismetSystemLibrary::QuitGame(&Controller, nullptr, EQuitPreference::Quit, false);
					return;
				}
				Proof.BossLaneEndWorld = Arena.ArenaToWorld(Proof.BossLaneEnd);
				Proof.BossIndex = 0;
				Proof.BossKillHits = 0;
				Proof.PreBossHeight = Camera.GetCurrentHeight();
				Proof.BossPeakHeight = Proof.PreBossHeight;
				Proof.MaxHeightStep = 0.0;
				Proof.LastHeightSample = Proof.PreBossHeight;
				Proof.LastHeightTime = Now;
				Proof.LastBigStepAt = Now;
				Proof.bSampleDolly = true;
				Trace(FString::Printf(TEXT("CAMERA VISUAL BOSS LANE start=(%.1f,%.1f) end=(%.1f,%.1f) baseHeight=%.2f"),
					Proof.BossLaneStart.X, Proof.BossLaneStart.Y, Proof.BossLaneEnd.X, Proof.BossLaneEnd.Y, Proof.PreBossHeight));
				TeleportArena(FVector2D(Proof.BossLaneEnd.X - BossProofDistances[0], Proof.BossLaneEnd.Y));
				Proof.At = Now + 0.25;
				Proof.Stage = EVisualStage::BossSpawn;
			}
			return;
		case EVisualStage::BossSpawn:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const double Distance = BossProofDistances[Proof.BossIndex];
			TeleportArena(FVector2D(Proof.BossLaneEnd.X - Distance, Proof.BossLaneEnd.Y));
			const WS2::FBossDef* Boss = WS2::FDatabase::Get().FindBoss(TEXT("thermalquelle"));
			if (!Boss || Crowd.SpawnBoss(*Boss, Proof.BossLaneEnd, 1.f, true, 1.f) == INDEX_NONE)
			{
				++Proof.Fails;
				Trace(FString::Printf(TEXT("CAMERA VISUAL FAIL boss_failed_to_spawn distance=%.0f"), Distance));
				Trace(FString::Printf(TEXT("CAMERA VISUAL RESULT result=FAIL fails=%d shots=%d viewport=%dx%d"), Proof.Fails, Proof.Shots, Proof.FormatW, Proof.FormatH));
				Proof.Stage = EVisualStage::Done;
				UKismetSystemLibrary::QuitGame(&Controller, nullptr, EQuitPreference::Quit, false);
				return;
			}
			Proof.BossSpawnedAt = Now;
			Proof.BossKillHits = 0;
			Proof.BossPhaseWaitAt = Now;
			Proof.BossWarningSeenAt = 0.0;
			Proof.bHasWarningBase = false;
			Proof.WarningBaseHudFraction = 0.0;
			Proof.StableStackTicks = 0;
			Proof.LastSettleStackFraction = 0.0;
			Trace(FString::Printf(TEXT("CAMERA VISUAL BOSS SPAWN index=%d distance=%.1f height=%.2f time=%.3f"),
				Proof.BossIndex, Distance, Camera.GetCurrentHeight(), Now));
			if (Proof.BossIndex == BossProofInShotIndex)
			{
				Proof.At = Now + 0.45;
				Proof.Stage = EVisualStage::BossInShot;
			}
			else
			{
				Proof.Stage = EVisualStage::BossSettle;
			}
			return;
		}
		case EVisualStage::BossInShot:
			HoldBossDistance();
			if (Now >= Proof.At)
			{
				TraceVisualView(TEXT("boss_in"), View, FramedPawn, Camera, &State, State.bBossAlive);
				Trace(FString::Printf(TEXT("CAMERA VISUAL DOLLY IN height=%.2f bossBlend=%.3f time=%.3f"),
					Camera.GetCurrentHeight(), Camera.GetBossBlend(), Now));
				RequestVisualShot(Proof, TEXT("camera_07_boss_260_in.png"), TEXT("boss_in"));
				Proof.Stage = EVisualStage::BossInShotWait;
			}
			return;
		case EVisualStage::BossInShotWait:
			HoldBossDistance();
			ShotFinished(TEXT("boss_in"), EVisualStage::BossSettle, 0.1);
			return;
		case EVisualStage::BossSettle:
		{
			HoldBossDistance();
			if (!bView)
			{
				return;
			}
			const double Distance = BossProofDistances[Proof.BossIndex];
			const bool bFar = Distance >= WS2::CombatFraming::BossFramingFadeRange;
			const bool bFade = !bFar && Distance > WS2::CombatFraming::BossFramingCloseRange;
			FWS2RunState BossHudState;
			State.BuildHudState(0, BossHudState);
			const bool bWarningActive = !BossHudState.BossWarningText.IsEmpty();
			const float WarningLeft = BossHudState.BossWarningSecondsLeft;
			const bool bBlendReady = Camera.GetBossBlend() >= 0.98f;
			const bool bHeightQuiet = Now - Proof.LastBigStepAt >= 0.25 && Now >= Proof.At;
			// Every boss shot waits for the warning card: that is the tallest top HUD
			// stack in any format. The HUD geometry updates on its next paint, so the
			// proof measures the real stack only after the card is part of it. Then
			// the measured band, the production arrow clamp and the captured frame
			// all show the same warning stack.
			const double HudStackFraction = Controller.GetTopHudStackBottomFraction();
			if (!bWarningActive)
			{
				Proof.BossWarningSeenAt = 0.0;
				Proof.StableStackTicks = 0;
				Proof.LastSettleStackFraction = 0.0;
				if (HudStackFraction > 0.0)
				{
					Proof.WarningBaseHudFraction = HudStackFraction;
					Proof.bHasWarningBase = true;
				}
			}
			else
			{
				if (Proof.BossWarningSeenAt <= 0.0)
				{
					Proof.BossWarningSeenAt = Now;
				}
				if (HudStackFraction > 0.0
					&& FMath::IsNearlyEqual(HudStackFraction, Proof.LastSettleStackFraction, 0.0005))
				{
					++Proof.StableStackTicks;
				}
				else
				{
					Proof.StableStackTicks = 0;
					Proof.LastSettleStackFraction = HudStackFraction;
				}
			}
			// The warning card must really be part of the measured stack before the
			// band is used: the stack bottom must grow past the pre-warning stack
			// while the card is active. If the card is already active on the first
			// settle frame, two equal measurements on consecutive frames show that
			// the layout has painted the card.
			const bool bStackGreetingWarning = Proof.bHasWarningBase
				&& HudStackFraction > Proof.WarningBaseHudFraction + 0.015;
			const bool bWarningSettled = bWarningActive && Proof.BossWarningSeenAt > 0.0
				&& (bStackGreetingWarning || (!Proof.bHasWarningBase && Proof.StableStackTicks >= 1));
			const bool bWarningReady = bWarningSettled && WarningLeft >= 0.20f;
			if (!bBlendReady || !bHeightQuiet || !bWarningReady)
			{
				if (Now - Proof.BossSpawnedAt < 24.0)
				{
					return;
				}
				++Proof.Fails;
				Trace(FString::Printf(TEXT("CAMERA VISUAL FAIL boss_settle_timeout index=%d blend=%.3f height=%.1f warning=%d warningLeft=%.2f stack=%.4f base=%.4f hasBase=%d greeting=%d stableTicks=%d"),
					Proof.BossIndex, Camera.GetBossBlend(), Camera.GetCurrentHeight(), bWarningActive ? 1 : 0, WarningLeft,
					HudStackFraction, Proof.WarningBaseHudFraction, Proof.bHasWarningBase ? 1 : 0, bStackGreetingWarning ? 1 : 0,
					Proof.StableStackTicks));
			}
			TraceVisualView(bFar ? TEXT("boss_far") : (bFade ? TEXT("boss_fade") : TEXT("boss_close")), View, FramedPawn, Camera, &State, State.bBossAlive);
			FVector2D PlayerScreen = FVector2D::ZeroVector;
			FVector2D BossScreen = FVector2D::ZeroVector;
			const FVector BossAt(State.BossWorldPos, FramedPawn.Z);
			const int32 BossDefIndex = WS2::FDatabase::Get().Bosses.IndexOfByPredicate(
				[](const WS2::FBossDef& Candidate) { return Candidate.Id == TEXT("thermalquelle"); });
			FTransform BossTransform = FTransform::Identity;
			const TArray<FVector>* BossLocalPoints = nullptr;
			const bool bBossBounds = BossDefIndex != INDEX_NONE &&
				Crowd.GetBossVisualSilhouette(BossDefIndex, BossTransform, BossLocalPoints) && BossLocalPoints;
			const bool bPlayerProjected = View.Project(FramedPawn, PlayerScreen);
			const bool bBossProjected = View.Project(BossAt, BossScreen);
			// Project every vertex of the live boss mesh instance and keep the highest
			// screen point. That is the rendered silhouette top, including the animated
			// rotation, scale, bob and wind-up pose.
			double BossTopX = View.Rect.Min.X;
			double BossTopY = View.Rect.Max.Y;
			double BossTopZ = 0.0;
			bool bBossTopProjected = bBossBounds;
			if (bBossBounds)
			{
				BossTopY = TNumericLimits<double>::Max();
				for (const FVector& LocalPoint : *BossLocalPoints)
				{
					const FVector WorldPoint = BossTransform.TransformPosition(LocalPoint);
					BossTopZ = FMath::Max(BossTopZ, WorldPoint.Z);
					FVector2D PointScreen = FVector2D::ZeroVector;
					if (View.Project(WorldPoint, PointScreen))
					{
						if (PointScreen.Y < BossTopY)
						{
							BossTopY = PointScreen.Y;
							BossTopX = PointScreen.X;
						}
					}
					else
					{
						bBossTopProjected = false;
					}
				}
			}
			if (!bBossTopProjected)
			{
				BossTopX = View.Rect.Min.X;
				BossTopY = View.Rect.Max.Y;
				BossTopZ = 0.0;
			}
			const FVector2D BossTopScreen(BossTopX, BossTopY);
			const double ViewHeight = View.Rect.Max.Y - View.Rect.Min.Y;
			// Use the real rendered HUD stack height for this viewport, plus the same
			// effective guide band the production arrow uses.
			const double HudSafeFraction = Controller.GetBossHudSafeTopFraction();
			const bool bHudMeasured = HudStackFraction > 0.0 && HudSafeFraction >= HudStackFraction;
			const double HudStackBottom = View.Rect.Min.Y + ViewHeight * HudStackFraction;
			const double HudSafeTop = View.Rect.Min.Y + ViewHeight * HudSafeFraction;
			const bool bInsideViewport = bBossProjected &&
				BossScreen.X >= View.Rect.Min.X && BossScreen.X <= View.Rect.Max.X &&
				BossScreen.Y >= View.Rect.Min.Y && BossScreen.Y <= View.Rect.Max.Y;
			// A close boss only counts as visible when its rendered mesh top clears
			// both the measured HUD stack and the guide band, not just its anchor.
			const bool bBelowHud = bInsideViewport && bBossTopProjected && bHudMeasured &&
				BossScreen.Y >= HudSafeTop && BossTopScreen.Y >= HudStackBottom && BossTopScreen.Y >= HudSafeTop;
			const double PlayerOffset = bPlayerProjected ? FVector2D::Distance(PlayerScreen, ViewCenterOf(View)) : TNumericLimits<double>::Max();
			const double ActualDistance = FVector2D::Distance(State.BossWorldPos,
				FVector2D(FramedPawn.X, FramedPawn.Y));
			FBox2D ArrowBounds(ForceInit);
			int32 ArrowLabels = 0;
			const bool bArrowValid = Controller.GetBossThreatArrowScreenBounds(ArrowBounds, ArrowLabels);
			const double PlayerClearance = 22.0 * ViewHeight / 720.0;
			const bool bArrowBelowHud = bArrowValid && bHudMeasured &&
				ArrowBounds.Min.Y >= HudStackBottom && ArrowBounds.Min.Y >= HudSafeTop;
			const bool bArrowAbovePlayer = bArrowValid && bPlayerProjected &&
				ArrowBounds.Max.Y <= PlayerScreen.Y - PlayerClearance;
			const bool bArrowInside = bArrowValid &&
				ArrowBounds.Min.X >= View.Rect.Min.X + View.Rect.Width() * 0.05 &&
				ArrowBounds.Max.X <= View.Rect.Max.X - View.Rect.Width() * 0.05 &&
				ArrowBounds.Min.Y >= View.Rect.Min.Y && ArrowBounds.Max.Y <= View.Rect.Max.Y;
			const bool bBossTopInHudBand = bBossTopProjected && BossTopScreen.Y < HudStackBottom;
			const bool bAnchorClearOfHud = bInsideViewport && BossScreen.Y >= HudSafeTop;
			const bool bClosePass = bInsideViewport && bBelowHud && ArrowLabels == 0 && bWarningActive;
			// In the fade range the boss anchor is still on screen below the guide
			// band while the tall silhouette reaches into the HUD stack, so only
			// the silhouette target can make the guide arrow lead.
			const bool bFadePass = bAnchorClearOfHud && bBossTopInHudBand && bArrowValid && ArrowLabels == 1 &&
				bArrowBelowHud && bArrowAbovePlayer && bArrowInside && bWarningActive;
			const bool bFarPass = !bInsideViewport && bArrowValid && ArrowLabels == 1 &&
				bArrowBelowHud && bArrowAbovePlayer && bArrowInside && bWarningActive;
			const bool bHeightLifted = Camera.GetCurrentHeight() > Proof.PreBossHeight + 100.0;
			const bool bFramePass = State.bBossAlive && Camera.IsBossFrame() && bPlayerProjected && PlayerOffset <= 2.0 &&
				bHeightLifted && (bFar ? bFarPass : (bFade ? bFadePass : bClosePass));
			Proof.Fails += bFramePass ? 0 : 1;
			Trace(FString::Printf(TEXT("CAMERA VISUAL BOSS CHECK index=%d viewport=%dx%d distance=%.1f actual=%.1f far=%d fade=%d inViewport=%d belowHud=%d anchorClear=%d topHidden=%d arrowLabels=%d arrow=(%.1f,%.1f,%.1f,%.1f) boss=(%.1f,%.1f) bossTop=(%.1f,%.1f) bossTopZ=%.1f hudStack=%.1f hudStackFraction=%.4f hudSafeTop=%.1f player=(%.1f,%.1f) playerCenterOffset=%.2f height=%.1f bossBlend=%.3f warning=%d warningLeft=%.2f warningBase=%.4f greeting=%d result=%s"),
				Proof.BossIndex, View.Rect.Width(), View.Rect.Height(), Distance, ActualDistance, bFar ? 1 : 0,
				bFade ? 1 : 0, bInsideViewport ? 1 : 0, bBelowHud ? 1 : 0, bAnchorClearOfHud ? 1 : 0, bBossTopInHudBand ? 1 : 0, ArrowLabels,
				ArrowBounds.Min.X, ArrowBounds.Min.Y, ArrowBounds.Max.X, ArrowBounds.Max.Y,
				BossScreen.X, BossScreen.Y, BossTopScreen.X, BossTopScreen.Y, BossTopZ,
				HudStackBottom, HudStackFraction, HudSafeTop, PlayerScreen.X, PlayerScreen.Y, PlayerOffset,
				Camera.GetCurrentHeight(), Camera.GetBossBlend(), bWarningActive ? 1 : 0, WarningLeft,
				Proof.WarningBaseHudFraction, bStackGreetingWarning ? 1 : 0,
				bFramePass ? TEXT("PASS") : TEXT("FAIL")));
			RequestVisualShot(Proof, BossProofShotName(Proof.BossIndex), bFar ? TEXT("boss_far") : (bFade ? TEXT("boss_fade") : TEXT("boss_close")));
			Proof.Stage = EVisualStage::BossShot;
			return;
		}
		case EVisualStage::BossShot:
			HoldBossDistance();
			if (ShotFinished(TEXT("boss"), EVisualStage::BossKill, 0.05))
			{
				Proof.BossKillHits = 0;
				Proof.BossKillStartedAt = Now;
				Proof.BossPhaseWaitAt = Now;
				Trace(FString::Printf(TEXT("CAMERA VISUAL BOSS KILL START index=%d distance=%.0f"),
					Proof.BossIndex, BossProofDistances[Proof.BossIndex]));
			}
			return;
		case EVisualStage::BossKill:
		{
			if (!State.bBossAlive)
			{
				Proof.BossDeathAt = Now;
				Trace(FString::Printf(TEXT("CAMERA VISUAL BOSS DEATH index=%d distance=%.0f height=%.2f bossBlend=%.3f time=%.3f"),
					Proof.BossIndex, BossProofDistances[Proof.BossIndex], Camera.GetCurrentHeight(), Camera.GetBossBlend(), Now));
				if (Proof.BossIndex == BossProofDeathIndex)
				{
					RequestVisualShot(Proof, TEXT("camera_09_boss_death.png"), TEXT("boss_death"));
					Proof.Stage = EVisualStage::BossDeathShot;
				}
				else
				{
					Proof.At = Now + 2.0;
					Proof.Stage = EVisualStage::BossAfterDeath;
				}
				return;
			}
			HoldBossDistance();
			if (Now - Proof.BossKillStartedAt > 8.0)
			{
				++Proof.Fails;
				Trace(FString::Printf(TEXT("CAMERA VISUAL FAIL boss_kill_timeout hits=%d phase=%d alive=%d"),
					Proof.BossKillHits, State.BossPhase, State.bBossAlive ? 1 : 0));
				Trace(FString::Printf(TEXT("CAMERA VISUAL RESULT result=FAIL fails=%d shots=%d viewport=%dx%d"), Proof.Fails, Proof.Shots, Proof.FormatW, Proof.FormatH));
				Proof.Stage = EVisualStage::Done;
				UKismetSystemLibrary::QuitGame(&Controller, nullptr, EQuitPreference::Quit, false);
				return;
			}
			const int32 WantPhase = FMath::Min(Proof.BossKillHits + 1, 3);
			if (Now >= Proof.BossPhaseWaitAt && State.BossPhase == WantPhase)
			{
				const FVector2D BossArena = Arena.WorldToArena(State.BossWorldPos);
				const int32 Hits = Crowd.DamageArea(BossArena, 320.f, 1.0e7f, false, FString(), 0.f, 0.f, 0.f, 1.0e6f,
					nullptr, EWS2WeaponStyle::Count, false, 0.f, nullptr, 0, FString(TEXT("camera-proof")));
				if (Hits > 0)
				{
					++Proof.BossKillHits;
				}
				Proof.BossPhaseWaitAt = Now + 0.15;
				Trace(FString::Printf(TEXT("CAMERA VISUAL BOSS KILL HIT index=%d hit=%d phase=%d hits=%d hp=%.1f"),
					Proof.BossIndex, Proof.BossKillHits, State.BossPhase, Hits, State.BossHpPct));
			}
			return;
		}
		case EVisualStage::BossDeathShot:
			if (ShotFinished(TEXT("boss_death"), EVisualStage::BossReturn, 0.15))
			{
				Proof.At = FMath::Max(Now + 0.15, Proof.BossDeathAt + 1.0);
			}
			return;
		case EVisualStage::BossReturn:
			if (Now >= Proof.At)
			{
				TraceVisualView(TEXT("boss_return"), View, Pawn.GetActorLocation(), Camera, &State, false);
				Trace(FString::Printf(TEXT("CAMERA VISUAL DOLLY RETURN height=%.2f bossBlend=%.3f time=%.3f"),
					Camera.GetCurrentHeight(), Camera.GetBossBlend(), Now));
				RequestVisualShot(Proof, TEXT("camera_10_boss_return.png"), TEXT("boss_return"));
				Proof.Stage = EVisualStage::BossReturnShot;
			}
			return;
		case EVisualStage::BossReturnShot:
			if (ShotFinished(TEXT("boss_return"), EVisualStage::BossAfterDeath, 0.15))
			{
				Proof.At = Proof.BossDeathAt + 2.4;
			}
			return;
		case EVisualStage::BossAfterDeath:
		{
			if (Now < Proof.At || !bView)
			{
				return;
			}
			const bool bBlendDone = Camera.GetBossBlend() <= 0.02f;
			const bool bHeightQuiet = Now - Proof.LastBigStepAt >= 0.25;
			if (!bBlendDone || !bHeightQuiet)
			{
				if (Now - Proof.BossDeathAt < 10.0)
				{
					return;
				}
				++Proof.Fails;
				Trace(FString::Printf(TEXT("CAMERA VISUAL FAIL boss_return_timeout index=%d blend=%.3f height=%.1f"),
					Proof.BossIndex, Camera.GetBossBlend(), Camera.GetCurrentHeight()));
			}
			FVector2D PlayerScreen = FVector2D::ZeroVector;
			const bool bPlayerProjected = View.Project(FramedPawn, PlayerScreen);
			const double PlayerOffset = bPlayerProjected ? FVector2D::Distance(PlayerScreen, ViewCenterOf(View)) : TNumericLimits<double>::Max();
			const double ReturnError = FMath::Abs(Camera.GetCurrentHeight() - Proof.PreBossHeight);
			const double ReturnTolerance = FMath::Max(25.0, Proof.PreBossHeight * 0.02);
			const bool bReturnPass = !State.bBossAlive && bPlayerProjected && PlayerOffset <= 2.0 &&
				ReturnError <= ReturnTolerance && Camera.GetBossBlend() <= 0.02f;
			Proof.Fails += bReturnPass ? 0 : 1;
			Trace(FString::Printf(TEXT("CAMERA VISUAL BOSS RETURN index=%d distance=%.0f alive=%d playerCenterOffset=%.2f height=%.2f baseHeight=%.2f returnError=%.2f tolerance=%.2f bossBlend=%.3f result=%s"),
				Proof.BossIndex, BossProofDistances[Proof.BossIndex], State.bBossAlive ? 1 : 0, PlayerOffset,
				Camera.GetCurrentHeight(), Proof.PreBossHeight, ReturnError, ReturnTolerance, Camera.GetBossBlend(),
				bReturnPass ? TEXT("PASS") : TEXT("FAIL")));
			if (Proof.BossIndex == BossProofDeathIndex)
			{
				RequestVisualShot(Proof, TEXT("camera_11_boss_after_death.png"), TEXT("boss_after_death"));
				Proof.Stage = EVisualStage::BossAfterShot;
			}
			else
			{
				Proof.Stage = EVisualStage::BossNext;
			}
			return;
		}
		case EVisualStage::BossAfterShot:
			ShotFinished(TEXT("boss_after_death"), EVisualStage::BossNext, 0.1);
			return;
		case EVisualStage::BossNext:
		{
			++Proof.BossIndex;
			if (Proof.BossIndex < BossProofCount)
			{
				TeleportArena(FVector2D(Proof.BossLaneEnd.X - BossProofDistances[Proof.BossIndex], Proof.BossLaneEnd.Y));
				Proof.At = Now + 0.25;
				Proof.Stage = EVisualStage::BossSpawn;
				return;
			}
			const double Span = Proof.BossPeakHeight - Proof.PreBossHeight;
			const double Limit = FMath::Max(200.0, Span * 0.15);
			const bool bCenteredPass = Proof.BossCenteredFrames > 0 &&
				Proof.BossCenteredMaxOffset <= 2.0 && Proof.BossCenteredMaxStep <= 1.0;
			const bool bDollyPass = Proof.MaxHeightStep <= Limit && Span > 100.0 && bCenteredPass;
			Proof.Fails += bDollyPass ? 0 : 1;
			Trace(FString::Printf(TEXT("CAMERA VISUAL DOLLY CHECK maxStep=%.2f limit=%.2f peakHeight=%.2f baseHeight=%.2f span=%.2f centeredMax=%.2f centeredStepMax=%.2f centeredFrames=%d result=%s"),
				Proof.MaxHeightStep, Limit, Proof.BossPeakHeight, Proof.PreBossHeight, Span,
				Proof.BossCenteredMaxOffset, Proof.BossCenteredMaxStep, Proof.BossCenteredFrames,
				bDollyPass ? TEXT("PASS") : TEXT("FAIL")));
			Trace(FString::Printf(TEXT("CAMERA VISUAL RESULT result=%s fails=%d shots=%d viewport=%dx%d"),
				Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails, Proof.Shots, Proof.FormatW, Proof.FormatH));
			Proof.Stage = EVisualStage::Done;
			WS2Settings::SetThirdPersonCamera(false);
			Camera.SetThirdPerson(false);
			UKismetSystemLibrary::QuitGame(&Controller, nullptr, EQuitPreference::Quit, false);
			return;
		}
		case EVisualStage::Done:
			return;
		}
	}

}

void WS2CameraInputProof::Tick(AWS2PlayerController& Controller, float DeltaSeconds)
{
	static const bool bRequested = []()
	{
		int32 Enabled = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2camerainputproof="), Enabled) && Enabled > 0;
	}();
	static const bool bVisualRequested = VisualProofRequested() && !VisualShotDir().IsEmpty();
	if ((!bRequested && !bVisualRequested) || !Controller.IsLocalController() || Controller.GetNetMode() != NM_Standalone)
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

	if (bVisualRequested)
	{
		TickVisualProof(Controller, DeltaSeconds, *World, *Pawn, *Camera, *Game, *State, *Viewport);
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
		// Wait out the startup studio intro and title flash so the menu does
		// not swallow one of the movement key presses under software rendering.
		Proof.At = FMath::Max(Now + 0.65, 12.0);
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
			if (Proof.Index < UE_ARRAY_COUNT(Cases))
			{
				Proof.Stage = EStage::Prepare;
				Proof.At = Now + 0.35;
			}
			else
			{
				Proof.Stage = EStage::Shake;
				Proof.At = Now + 0.25;
			}
		}
		break;
	case EStage::Shake:
		if (Now >= Proof.At)
		{
			if (!Proof.bShakeStarted)
			{
				Proof.bShakeStarted = true;
				Proof.Before = View;
				Camera->PlayPlayerHurtShake(1.f);
				Proof.At = Now + 0.06;
				break;
			}
			const FVector At = Pawn->GetActorLocation();
			FVector2D Screen = FVector2D::ZeroVector;
			const bool bProjected = View.Project(At, Screen);
			const FVector2D ViewCenter((View.Rect.Min.X + View.Rect.Max.X) * 0.5, (View.Rect.Min.Y + View.Rect.Max.Y) * 0.5);
			const double Offset = bProjected ? FVector2D::Distance(Screen, ViewCenter) : TNumericLimits<double>::Max();
			const double CameraShift = FVector::Dist2D(View.Camera, Proof.Before.Camera);
			const bool bPass = bProjected && Offset <= 2.0 && CameraShift > 0.5;
			Proof.Failures += bPass ? 0 : 1;
			Trace(FString::Printf(TEXT("CAMERA INPUT PROOF SHAKE cameraShift=%.2f centerOffset=%.2f player=(%.2f,%.2f) result=%s"),
				CameraShift, Offset, Screen.X, Screen.Y, bPass ? TEXT("PASS") : TEXT("FAIL")));
			WS2Settings::SetThirdPersonCamera(true);
			Camera->SetThirdPerson(true);
			Proof.ThirdStartedAt = Now;
			Proof.Stage = EStage::ThirdWait;
			Proof.At = Now + 0.1;
		}
		break;
	case EStage::ThirdWait:
		if (Now >= Proof.At)
		{
			if (Camera->GetThirdBlend() < 0.999f && Now - Proof.ThirdStartedAt < 6.0)
			{
				Proof.At = Now + 0.1;
				break;
			}
			const FVector Chest = Pawn->GetActorLocation() + FVector(0.0, 0.0, WS2::CombatFraming::ThirdPersonAimHeight);
			FVector2D Screen = FVector2D::ZeroVector;
			const bool bProjected = View.Project(Chest, Screen);
			const FVector2D ViewCenter((View.Rect.Min.X + View.Rect.Max.X) * 0.5, (View.Rect.Min.Y + View.Rect.Max.Y) * 0.5);
			const double Offset = bProjected ? FVector2D::Distance(Screen, ViewCenter) : TNumericLimits<double>::Max();
			const bool bPass = bProjected && Offset <= 2.0;
			Proof.Failures += bPass ? 0 : 1;
			Trace(FString::Printf(TEXT("CAMERA INPUT PROOF THIRD person=1 blend=%.4f chestOffset=%.2f screen=(%.2f,%.2f) result=%s"),
				Camera->GetThirdBlend(), Offset, Screen.X, Screen.Y, bPass ? TEXT("PASS") : TEXT("FAIL")));
			WS2Settings::SetThirdPersonCamera(false);
			Camera->SetThirdPerson(false);
			Proof.ThirdStartedAt = Now;
			Proof.Stage = EStage::ThirdBack;
			Proof.At = Now + 0.1;
		}
		break;
	case EStage::ThirdBack:
		if (Now >= Proof.At)
		{
			if (Camera->GetThirdBlend() > 0.001f && Now - Proof.ThirdStartedAt < 6.0)
			{
				Proof.At = Now + 0.1;
				break;
			}
			const FVector At = Pawn->GetActorLocation();
			FVector2D Screen = FVector2D::ZeroVector;
			const bool bProjected = View.Project(At, Screen);
			const FVector2D ViewCenter((View.Rect.Min.X + View.Rect.Max.X) * 0.5, (View.Rect.Min.Y + View.Rect.Max.Y) * 0.5);
			const double Offset = bProjected ? FVector2D::Distance(Screen, ViewCenter) : TNumericLimits<double>::Max();
			const bool bPass = bProjected && Offset <= 2.0;
			Proof.Failures += bPass ? 0 : 1;
			Trace(FString::Printf(TEXT("CAMERA INPUT PROOF THIRD person=0 centerOffset=%.2f screen=(%.2f,%.2f) result=%s"),
				Offset, Screen.X, Screen.Y, bPass ? TEXT("PASS") : TEXT("FAIL")));
			Proof.Stage = EStage::BeforeBoss;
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
			Proof.At = Now + 2.6;
		}
		break;
	case EStage::Boss:
		if (Now >= Proof.At)
		{
			const FVector At = Pawn->GetActorLocation();
			const FVector BossAt(State->BossWorldPos, At.Z);
			FVector2D PlayerScreen = FVector2D::ZeroVector;
			FVector2D BossScreen = FVector2D::ZeroVector;
			const bool bPlayerProjected = View.Project(At, PlayerScreen);
			const bool bBossProjected = View.Project(BossAt, BossScreen);
			const bool bPlayerVisible = bPlayerProjected && View.InFrame(PlayerScreen);
			const bool bBossVisible = bBossProjected && View.InFrame(BossScreen);
			const FVector2D ViewCenter((View.Rect.Min.X + View.Rect.Max.X) * 0.5, (View.Rect.Min.Y + View.Rect.Max.Y) * 0.5);
			const double PlayerOffset = bPlayerProjected ? FVector2D::Distance(PlayerScreen, ViewCenter) : TNumericLimits<double>::Max();
			const bool bCentered = bPlayerProjected && PlayerOffset <= 2.0;
			// The boss dolly pulls back so a close boss stays inside the frame while
			// the player remains centered. A far boss is pointed to by the HUD arrow.
			const bool bPass = State->bBossAlive && Camera->IsBossFrame() && bPlayerVisible && bCentered && bBossVisible;
			const bool bCameraFollows = Proof.bVerticalPan && (!Proof.bRequireHorizontalPan || Proof.bHorizontalPan);
			Proof.Failures += bPass && bCameraFollows ? 0 : 1;
			Trace(FString::Printf(TEXT("CAMERA INPUT PROOF BOSS active=%d distance=%.2f playerOffset=%.2f player=(%.2f,%.2f) boss=(%.2f,%.2f) bossVisible=%d result=%s"),
				State->bBossAlive && Camera->IsBossFrame(), FVector::Dist2D(At, BossAt), PlayerOffset,
				PlayerScreen.X, PlayerScreen.Y, BossScreen.X, BossScreen.Y, bBossVisible ? 1 : 0, bPass ? TEXT("PASS") : TEXT("FAIL")));
			Finish(Proof, bCameraFollows ? TEXT("complete") : TEXT("no_camera_follow"));
		}
		break;
	case EStage::Done:
		break;
	}
}
