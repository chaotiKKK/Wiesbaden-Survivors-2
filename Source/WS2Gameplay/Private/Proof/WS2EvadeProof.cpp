#include "WS2EvadeProof.h"
#include "WS2PlayerPawn.h"

#include "IImageWrapper.h"
#include "IImageWrapperModule.h"

#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2Crowd.h"
#include "WS2EnemyMelee.h"
#include "WS2EvadeFeel.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerController.h"
#include "WS2WaveDirector.h"
#include "WS2InterfaceStyle.h"
#include "WS2WeaponComponent.h"

#if !UE_BUILD_SHIPPING
DEFINE_LOG_CATEGORY_STATIC(LogWS2EvadeProof, Log, All);

namespace
{
	enum class ECase : uint8 { Open, WallClip, Blocked, Cooldown, RunnerHold, RunnerEscape };
	enum class EEvadeStage : uint8 { Setup, Traverse, RepeatPress, Recharge, Rearmed, RunnerCue, RunnerImpact };

	constexpr ECase EvadeProofCases[] = {ECase::Open, ECase::WallClip, ECase::Blocked,
		ECase::Cooldown, ECase::RunnerHold, ECase::RunnerEscape};
	const TCHAR* const CaseNames[] = {TEXT("open"), TEXT("wall_clip"), TEXT("blocked"),
		TEXT("cooldown"), TEXT("runner_hold"), TEXT("runner_escape")};
	constexpr float EvadeProofStartingHealth = 80.f;
	constexpr float FullDistance = 125.f;
	constexpr float ClipDistance = 62.f;
	constexpr float BlockedDistance = 8.f;
	constexpr float Exposure = 7.f;
	constexpr float DistanceTolerance = 0.8f;

	struct FTravel
	{
		FVector2D Start = FVector2D::ZeroVector;
		double Distance = 0.0;
		double Lateral = 0.0;
		float PressedAt = 0.f;
		float InitialCooldown = 0.f;
		float Duration = 0.f;
		bool bSawActive = false;
	};

	struct FProgress
	{
		TWeakObjectPtr<AWS2PlayerPawn> Owner;
		EEvadeStage Stage = EEvadeStage::Setup;
		int32 CaseIndex = 0;
		int32 WallIndex = INDEX_NONE;
		AWS2Arena::FBlock Wall;
		FVector2D Side = FVector2D::ZeroVector;
		FVector2D RunnerAt = FVector2D::ZeroVector;
		FVector2D RunnerPlayerAt = FVector2D::ZeroVector;
		FWS2MeleeCue Cue;
		FTravel First;
		FTravel Rearmed;
		FVector2D RepeatAt = FVector2D::ZeroVector;
		float RepeatCooldown = 0.f;
		float ReadyAt = 0.f;
		float StartedAt = 0.f;
		bool bInitialized = false;
		bool bBlockedDuringEvade = false;
		bool bLateHit = false;
		bool bVulnerableAfterEvade = false;
		bool bSecondHit = false;
		bool bSurgeExpired = false;
		bool bRecovered = false;
		float RunnerDamage = 0.f;
		float FirstHitAt = 0.f;
		float FirstSurge = 0.f;
		float SecondSurge = 0.f;
		float SurgeAfterDash = 0.f;
		float FirstShotAt = 0.f;
		float SecondShotAt = 0.f;
		float WarmupUntil = 0.f;
		int32 StableFrames = 0;
		bool bFirstShotTaken = false;
		bool bSecondShotTaken = false;
		bool bThirdShotTaken = false;
		bool bFirstShotActive = false;
		bool bWarmupDashDone = false;
		bool bShotFilesVerified = false;
		bool bHudColorVerified = false;
		bool bHudBarVerified = false;
		bool bRestingLayoutMeasured = false;
		bool bRestingLayoutVerified = false;
		bool bCyanRejected = false;
		FColor HudFillColor = FColor::Black;
		float HudCoverage1 = 0.f;
		FColor HudFillColor2 = FColor::Black;
		float HudCoverage2 = 0.f;
		FString SurgeLayoutLine;
		FString RestingLayoutLine;
		bool bHudLayoutAvailable = false;
		int32 HudCaptureWidth = 0;
		int32 HudCaptureHeight = 0;
		float HudRestingCoverage = 0.f;
		bool bLayoutFileCleared = false;
		float HudPeak = -1.f;
		float HudFirstSurge = -1.f;
		float HudSecondSurge = -1.f;
		float HudRestingSurge = -1.f;
		float ThirdShotAt = 0.f;
		float RestingDeadline = 0.f;
		int32 SurgeDodgeTop = INDEX_NONE;
		int32 SurgeAdrenalineTop = INDEX_NONE;
		int32 SurgeLevelTop = INDEX_NONE;
		int32 SurgeWeaponTop = INDEX_NONE;
		int32 RestingDodgeTop = INDEX_NONE;
		int32 RestingAdrenalineTop = INDEX_NONE;
		int32 RestingLevelTop = INDEX_NONE;
		int32 RestingWeaponTop = INDEX_NONE;
		bool bFinished = false;
		bool bCaseShotPending = false;
		bool bCaseShotTaken = false;
		bool bCaseShotPass = false;
		FString CaseShotReason;
		FString CaseShotPath;
		float CaseShotRequestedAt = 0.f;
	};

	void EvadeProofTrace(const FString& Line)
	{
		UE_LOG(LogWS2EvadeProof, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	}

	FString EvadeHudShotPath(const TCHAR* Suffix)
	{
		static const FString Base = []
		{
			FString Value;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2evadehudshot="), Value)
				&& !FPaths::IsRelative(Value)
				&& FPaths::GetExtension(Value).Equals(TEXT("png"), ESearchCase::IgnoreCase))
			{
				FPaths::NormalizeFilename(Value);
				Value.RemoveFromEnd(TEXT(".png"), ESearchCase::IgnoreCase);
				return Value;
			}
			return FString();
		}();
		return Base.IsEmpty() ? FString() : FString::Printf(TEXT("%s_%s.png"), *Base, Suffix);
	}

	bool IsEvadeHudCapture()
	{
		static const bool bCapture = !EvadeHudShotPath(TEXT("probe")).IsEmpty();
		return bCapture;
	}

	bool IsCaseShotEnabled()
	{
		static const bool bEnabled = IsEvadeHudCapture() && []
		{
			int32 Request = 0;
			return FParse::Param(FCommandLine::Get(), TEXT("ws2evadecaseshots"))
				|| (FParse::Value(FCommandLine::Get(), TEXT("ws2evadecaseshots="), Request) && Request > 0);
		}();
		return bEnabled;
	}

	bool IsAdrenalinePixel(const FColor& Pixel, const FColor& Adrenaline)
	{
		return FMath::Abs(Pixel.R - Adrenaline.R) <= 30
			&& FMath::Abs(Pixel.G - Adrenaline.G) <= 30
			&& FMath::Abs(Pixel.B - Adrenaline.B) <= 30;
	}

	bool LoadBgraPng(const FString& Path, TArray<FColor>& OutPixels, int32& OutWidth, int32& OutHeight)
	{
		TArray<uint8> Compressed;
		if (!FFileHelper::LoadFileToArray(Compressed, *Path) || Compressed.IsEmpty())
		{
			return false;
		}
		IImageWrapperModule& Module = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
		const TSharedPtr<IImageWrapper> Wrapper = Module.CreateImageWrapper(EImageFormat::PNG);
		if (!Wrapper.IsValid() || !Wrapper->SetCompressed(Compressed.GetData(), Compressed.Num()))
		{
			return false;
		}
		TArray<uint8> Raw;
		if (!Wrapper->GetRaw(ERGBFormat::BGRA, 8, Raw))
		{
			return false;
		}
		const int32 Width = Wrapper->GetWidth();
		const int32 Height = Wrapper->GetHeight();
		if (Width <= 0 || Height <= 0 || Raw.Num() < Width * Height * 4)
		{
			return false;
		}
		OutWidth = Width;
		OutHeight = Height;
		OutPixels.SetNumUninitialized(Width * Height);
		FMemory::Memcpy(OutPixels.GetData(), Raw.GetData(), Width * Height * 4);
		return true;
	}

	FString EvadeHudLayoutPath()
	{
		static const FString Path = []
		{
			FString Value;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2hudlayout="), Value)
				&& !FPaths::IsRelative(Value)
				&& FPaths::GetExtension(Value).Equals(TEXT("txt"), ESearchCase::IgnoreCase))
			{
				FPaths::NormalizeFilename(Value);
				return Value;
			}
			return FString();
		}();
		return Path;
	}

	struct FHudLayoutRects
	{
		FBox2D Root = FBox2D(ForceInit);
		FBox2D Card = FBox2D(ForceInit);
		FBox2D DodgeRow = FBox2D(ForceInit);
		FBox2D DodgeBar = FBox2D(ForceInit);
		FBox2D AdrenalineRow = FBox2D(ForceInit);
		FBox2D AdrenalineBar = FBox2D(ForceInit);
		FBox2D LevelRow = FBox2D(ForceInit);
		FBox2D WeaponRow = FBox2D(ForceInit);
	};

	bool ReadHudLayoutRect(const FString& Line, const TCHAR* Key, FBox2D& Out)
	{
		const FString Needle = FString(Key) + TEXT("=");
		const int32 At = Line.Find(Needle, ESearchCase::CaseSensitive);
		if (At == INDEX_NONE)
		{
			return false;
		}
		FString Value = Line.Mid(At + Needle.Len());
		int32 End = INDEX_NONE;
		if (Value.FindChar(TEXT(' '), End))
		{
			Value.LeftInline(End);
		}
		TArray<FString> Parts;
		Value.ParseIntoArray(Parts, TEXT(","), true);
		if (Parts.Num() != 4)
		{
			return false;
		}
		const double X = FCString::Atod(*Parts[0]);
		const double Y = FCString::Atod(*Parts[1]);
		const double W = FCString::Atod(*Parts[2]);
		const double H = FCString::Atod(*Parts[3]);
		if (!FMath::IsFinite(X) || !FMath::IsFinite(Y) || W <= 0.0 || H <= 0.0)
		{
			return false;
		}
		Out = FBox2D(FVector2D(X, Y), FVector2D(X + W, Y + H));
		return true;
	}

	bool ParseHudLayout(const FString& Line, FHudLayoutRects& Out)
	{
		return Line.StartsWith(TEXT("HUD LAYOUT"))
			&& ReadHudLayoutRect(Line, TEXT("root"), Out.Root)
			&& ReadHudLayoutRect(Line, TEXT("card"), Out.Card)
			&& ReadHudLayoutRect(Line, TEXT("dodgeRow"), Out.DodgeRow)
			&& ReadHudLayoutRect(Line, TEXT("dodgeBar"), Out.DodgeBar)
			&& ReadHudLayoutRect(Line, TEXT("adrenalineRow"), Out.AdrenalineRow)
			&& ReadHudLayoutRect(Line, TEXT("adrenalineBar"), Out.AdrenalineBar)
			&& ReadHudLayoutRect(Line, TEXT("levelRow"), Out.LevelRow)
			&& ReadHudLayoutRect(Line, TEXT("weaponRow"), Out.WeaponRow);
	}

	FString LoadHudLayoutLine()
	{
		TArray<FString> Lines;
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *EvadeHudLayoutPath()))
		{
			return FString();
		}
		Text.ParseIntoArrayLines(Lines, false);
		FHudLayoutRects Parsed;
		for (int32 Index = Lines.Num() - 1; Index >= 0; --Index)
		{
			if (Lines[Index].StartsWith(TEXT("HUD LAYOUT")) && ParseHudLayout(Lines[Index], Parsed))
			{
				return Lines[Index];
			}
		}
		return FString();
	}

	void ScaleHudLayoutToCapture(FHudLayoutRects& Rects, int32 Width, int32 Height)
	{
		const FVector2D RootSize = Rects.Root.GetSize();
		if (RootSize.X <= 0.0 || RootSize.Y <= 0.0 || Width <= 0 || Height <= 0)
		{
			return;
		}
		const double ScaleX = static_cast<double>(Width) / RootSize.X;
		const double ScaleY = static_cast<double>(Height) / RootSize.Y;
		const FVector2D ScaleFactor(ScaleX, ScaleY);
		const auto Scale = [&](FBox2D& Box)
		{
			Box = FBox2D(Box.Min * ScaleFactor, Box.Max * ScaleFactor);
		};
		Scale(Rects.Card);
		Scale(Rects.DodgeRow);
		Scale(Rects.DodgeBar);
		Scale(Rects.AdrenalineRow);
		Scale(Rects.AdrenalineBar);
		Scale(Rects.LevelRow);
		Scale(Rects.WeaponRow);
		Rects.Root = FBox2D(FVector2D::ZeroVector, FVector2D(Width, Height));
	}

	bool SampleAdrenalineBarCoverage(const TArray<FColor>& Pixels, int32 Width, int32 Height,
		const FBox2D& Bar, FColor& OutColor, float& OutCoverage)
	{
		OutCoverage = 0.f;
		OutColor = FColor::Black;
		if (!Bar.bIsValid || Width <= 0 || Height <= 0 || Pixels.Num() < Width * Height)
		{
			return false;
		}
		const int32 X0 = FMath::Clamp(FMath::FloorToInt(Bar.Min.X), 0, Width - 1);
		const int32 X1 = FMath::Clamp(FMath::CeilToInt(Bar.Max.X), X0 + 1, Width);
		const int32 Y0 = FMath::Clamp(FMath::FloorToInt(Bar.Min.Y), 0, Height - 1);
		const int32 Y1 = FMath::Clamp(FMath::CeilToInt(Bar.Max.Y), Y0 + 1, Height);
		const int32 Y = FMath::Clamp((Y0 + Y1) / 2, 0, Height - 1);
		const FColor Adrenaline = WS2InterfaceStyle::Adrenaline.ToFColor(true);
		int32 AdrenalineCount = 0;
		bool bHaveColor = false;
		for (int32 X = X0; X < X1; ++X)
		{
			const FColor& Pixel = Pixels[Y * Width + X];
			if (IsAdrenalinePixel(Pixel, Adrenaline))
			{
				++AdrenalineCount;
				if (!bHaveColor)
				{
					OutColor = Pixel;
					bHaveColor = true;
				}
			}
		}
		OutCoverage = static_cast<float>(AdrenalineCount) / static_cast<float>(X1 - X0);
		return true;
	}

	bool SameHudRect(const FBox2D& A, const FBox2D& B)
	{
		return A.bIsValid && B.bIsValid
			&& FMath::Abs(A.Min.X - B.Min.X) <= 0.5 && FMath::Abs(A.Min.Y - B.Min.Y) <= 0.5
			&& FMath::Abs(A.Max.X - B.Max.X) <= 0.5 && FMath::Abs(A.Max.Y - B.Max.Y) <= 0.5;
	}

	FString HudRectText(const FBox2D& Box)
	{
		if (!Box.bIsValid)
		{
			return FString(TEXT("none"));
		}
		const FVector2D Size = Box.GetSize();
		return FString::Printf(TEXT("%.1f,%.1f,%.1f,%.1f"), Box.Min.X, Box.Min.Y, Size.X, Size.Y);
	}

	bool RunCyanSelfTest(FColor& OutColor, float& OutCoverage)
	{
		constexpr int32 Width = 400;
		constexpr int32 Height = 200;
		TArray<FColor> Pixels;
		Pixels.Init(FColor(44, 85, 102), Width * Height);
		const FColor Adrenaline = WS2InterfaceStyle::Adrenaline.ToFColor(true);
		for (int32 Y = 20; Y < 30; ++Y)
		{
			for (int32 X = 200; X < 300; ++X)
			{
				Pixels[Y * Width + X] = Adrenaline;
			}
		}
		const FColor Cyan = FLinearColor(0.10f, 0.66f, 0.92f, 1.f).ToFColor(true);
		for (int32 Y = 40; Y < 43; ++Y)
		{
			for (int32 X = 0; X < 80; ++X)
			{
				Pixels[Y * Width + X] = Cyan;
			}
		}
		FColor AdrenalineSample = FColor::Black;
		FColor CyanSample = FColor::Black;
		float AdrenalineCoverage = 0.f;
		float CyanCoverage = 0.f;
		const bool bAdrenaline = SampleAdrenalineBarCoverage(Pixels, Width, Height,
			FBox2D(FVector2D(200.0, 20.0), FVector2D(300.0, 30.0)), AdrenalineSample, AdrenalineCoverage)
			&& AdrenalineCoverage >= 0.9f && IsAdrenalinePixel(AdrenalineSample, Adrenaline);
		const bool bCyan = SampleAdrenalineBarCoverage(Pixels, Width, Height,
			FBox2D(FVector2D(0.0, 40.0), FVector2D(80.0, 43.0)), CyanSample, CyanCoverage)
			&& CyanCoverage <= 0.01f;
		OutColor = CyanSample;
		OutCoverage = CyanCoverage;
		return bAdrenaline && bCyan;
	}

	bool IsOpenPoint(const AWS2Arena& Arena, const FVector2D& Point, float Radius)
	{
		FVector2D Resolved = Point;
		return !Arena.ResolveCircle(Resolved, Radius) && Arena.GetPoisonDpsAt(Point) <= 0.f
			&& Arena.GetSpeedMultiplierAt(Point) <= 1.f;
	}

	bool IsOpenLane(const AWS2Arena& Arena, const FVector2D& Start, const FVector2D& Direction,
		float Radius, int32 Samples)
	{
		for (int32 Index = 0; Index <= Samples; ++Index)
		{
			if (!IsOpenPoint(Arena, Start + Direction * (Index * 8.0), Radius))
			{
				return false;
			}
		}
		return true;
	}

	bool FindLane(const AWS2Arena& Arena, float PlayerRadius, float RunnerRadius,
		FVector2D& Start, FVector2D& Direction, FVector2D& RunnerAt)
	{
		const FVector2D Extent = Arena.GetExtent();
		const FVector2D Axes[] = {FVector2D(0.0, 1.0), FVector2D(0.0, -1.0),
			FVector2D(1.0, 0.0), FVector2D(-1.0, 0.0)};
		for (const double Y : {0.50, 0.34, 0.66, 0.22, 0.78})
		{
			for (const double X : {0.50, 0.66, 0.34, 0.79, 0.21})
			{
				const FVector2D Candidate(X * Extent.X, Y * Extent.Y);
				for (const FVector2D& Axis : Axes)
				{
					const FVector2D TowardPlayer(Axis.Y, -Axis.X);
					const FVector2D Enemy = Candidate - TowardPlayer * (PlayerRadius + RunnerRadius + 6.0);
					if (IsOpenLane(Arena, Candidate, Axis, PlayerRadius + 8.f, RunnerRadius > 0.f ? 20 : 36)
						&& (RunnerRadius <= 0.f
							|| IsOpenLane(Arena, Enemy, TowardPlayer, RunnerRadius + 6.f, 10)))
					{
						Start = Candidate;
						Direction = Axis;
						RunnerAt = Enemy;
						return true;
					}
				}
			}
		}
		return false;
	}

	bool AddWall(AWS2Arena& Arena, FProgress& Proof, float Radius, float KeepClear)
	{
		const FVector2D Across(-Proof.Side.Y, Proof.Side.X);
		const FVector2D Near = Proof.First.Start + Proof.Side * (Radius + KeepClear);
		const FVector2D A = Near + Across * 80.0;
		const FVector2D B = Near - Across * 80.0 + Proof.Side * 2.0;
		Proof.Wall.Min = FVector2D(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y));
		Proof.Wall.Max = FVector2D(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y));
		Proof.WallIndex = Arena.Blocks.Add(Proof.Wall);
		FVector2D Probe = Proof.First.Start + Proof.Side * (KeepClear + 1.0);
		return Arena.ResolveCircle(Probe, Radius)
			&& Probe.Equals(Proof.First.Start + Proof.Side * KeepClear, 0.025);
	}

	bool RemoveWall(AWS2Arena& Arena, FProgress& Proof)
	{
		if (Proof.WallIndex == INDEX_NONE)
		{
			return true;
		}
		if (!Arena.Blocks.IsValidIndex(Proof.WallIndex))
		{
			return false;
		}
		const AWS2Arena::FBlock& Wall = Arena.Blocks[Proof.WallIndex];
		if (Wall.Min != Proof.Wall.Min || Wall.Max != Proof.Wall.Max
			|| Wall.Visual || Wall.MovingWall != INDEX_NONE || Wall.bCover)
		{
			return false;
		}
		Arena.Blocks.RemoveAt(Proof.WallIndex, 1, EAllowShrinking::No);
		Proof.WallIndex = INDEX_NONE;
		return true;
	}

	double CueMargin(const FWS2MeleeCue& Cue, const FVector2D& At, float Radius)
	{
		const FVector2D Along = Cue.End - Cue.Start;
		if (Along.IsNearlyZero())
		{
			return 0.0;
		}
		const double T = FMath::Clamp(FVector2D::DotProduct(At - Cue.Start, Along) / Along.SizeSquared(), 0.0, 1.0);
		return FVector2D::Distance(At, Cue.Start + Along * T) - Cue.HalfWidth - Radius;
	}

	void ObserveTravel(FTravel& Travel, const FVector2D& At, const FVector2D& Along,
		bool bActive, float Cooldown, float Now)
	{
		const FVector2D Offset = At - Travel.Start;
		Travel.Distance = FVector2D::DotProduct(Offset, Along);
		Travel.Lateral = FMath::Max(Travel.Lateral,
			(Offset - Along * Travel.Distance).Size());
		Travel.InitialCooldown = FMath::Max(Travel.InitialCooldown, Cooldown);
		Travel.bSawActive |= bActive;
		if (bActive)
		{
			Travel.Duration = Now - Travel.PressedAt;
		}
	}
}

namespace WS2EvadeProof
{
	static bool bPassedResultPublished = false;

	static void ExitProof(int32 ExitCode)
	{
		GLog->Flush();
		FPlatformMisc::RequestExitWithStatus(true, ExitCode);
	}

	bool IsEnabled()
	{
		static const bool bEnabled = []
		{
			int32 Request = 0;
			return FParse::Value(FCommandLine::Get(), TEXT("ws2evadeproof="), Request) && Request == 1;
		}();
		return bEnabled;
	}

	bool HasPassedResult()
	{
		return bPassedResultPublished;
	}

	void ExitWithResult(bool bPass)
	{
		bPassedResultPublished = bPass;
		ExitProof(bPass ? 0 : 1);
	}

	void ExitUnresolved()
	{
		EvadeProofTrace(FString::Printf(
			TEXT("EVADE PROOF RESULT mode=%s case=none result=FAIL reason=proof_unresolved"),
			IsEvadeHudCapture() ? TEXT("hud") : TEXT("headless")));
		ExitProof(1);
	}

	bool ExitIfUnresolved()
	{
		if (!IsEnabled() || HasPassedResult())
		{
			return false;
		}
		ExitUnresolved();
		return true;
	}
}

void AWS2PlayerPawn::StepEvadeProof(float Dt)
{
	if (!WS2EvadeProof::IsEnabled() || !HasAuthority() || GetNetMode() != NM_Standalone || !IsLocallyControlled())
	{
		return;
	}

	AWS2GameMode* Mode = GetWorld()->GetAuthGameMode<AWS2GameMode>();
	AWS2Arena* Arena = Mode ? Mode->GetArena() : nullptr;
	AWS2Crowd* Crowd = Mode ? Mode->GetCrowd() : nullptr;
	UWS2WaveDirector* Director = Mode ? Mode->GetDirector() : nullptr;
	if (!Arena || !Crowd || !Director || !Mode->IsRunStarted() || !Director->IsWaveActive())
	{
		return;
	}

	static FProgress Proof;
	if (Proof.Owner.Get() != this)
	{
		Proof = FProgress{};
		Proof.Owner = this;
	}
	InputVector = FVector2D::ZeroVector;
	if (Proof.bFinished)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (IsEvadeHudCapture() && !Proof.bLayoutFileCleared)
	{
		// Drop any previous run's rectangles before this run's captures.
		if (!EvadeHudLayoutPath().IsEmpty())
		{
			IFileManager::Get().Delete(*EvadeHudLayoutPath(), false, true, true);
		}
		Proof.bLayoutFileCleared = true;
	}
	if (IsEvadeHudCapture() && !Proof.bWarmupDashDone)
	{
		Proof.StableFrames = Dt < 0.10f ? Proof.StableFrames + 1 : 0;
	}
	const ECase Case = EvadeProofCases[Proof.CaseIndex];
	const TCHAR* Name = CaseNames[Proof.CaseIndex];
	const bool bRunner = Case == ECase::RunnerHold || Case == ECase::RunnerEscape;
	const bool bActive = IsEvading();
	const float Cooldown = GetEvadeCooldownLeft();
	const FVector2D At = GetArenaPos();
	auto AdvanceOrExit = [&](bool bPass)
	{
		if (!bPass || ++Proof.CaseIndex == UE_ARRAY_COUNT(EvadeProofCases))
		{
			EvadeProofTrace(FString::Printf(TEXT("EVADE PROOF SUMMARY cases=%d result=%s"),
				Proof.CaseIndex, bPass ? TEXT("PASS") : TEXT("FAIL")));
			Proof.bFinished = true;
			WS2EvadeProof::ExitWithResult(bPass);
			return;
		}
		Proof.First = FTravel{};
		Proof.Rearmed = FTravel{};
		Proof.Cue = FWS2MeleeCue{};
		Proof.RepeatCooldown = 0.f;
		Proof.bBlockedDuringEvade = false;
		Proof.bLateHit = false;
		Proof.bVulnerableAfterEvade = false;
		Proof.bSecondHit = false;
		Proof.bSurgeExpired = false;
		Proof.bRecovered = false;
		Proof.FirstHitAt = Proof.FirstSurge = Proof.SecondSurge = Proof.SurgeAfterDash = 0.f;
		Proof.FirstShotAt = Proof.SecondShotAt = Proof.ThirdShotAt = 0.f;
		Proof.RestingDeadline = 0.f;
		Proof.bFirstShotTaken = Proof.bSecondShotTaken = Proof.bThirdShotTaken = false;
		Proof.bFirstShotActive = false;
		Proof.bShotFilesVerified = false;
		Proof.bHudColorVerified = false;
		Proof.bHudBarVerified = false;
		Proof.bRestingLayoutMeasured = false;
		Proof.bRestingLayoutVerified = false;
		Proof.bCyanRejected = false;
		Proof.HudFillColor = FColor::Black;
		Proof.HudCoverage1 = 0.f;
		Proof.HudFillColor2 = FColor::Black;
		Proof.HudCoverage2 = 0.f;
		Proof.HudRestingCoverage = 0.f;
		Proof.bLayoutFileCleared = false;
		Proof.SurgeLayoutLine.Reset();
		Proof.RestingLayoutLine.Reset();
		Proof.bHudLayoutAvailable = false;
		Proof.HudCaptureWidth = 0;
		Proof.HudCaptureHeight = 0;
		Proof.HudPeak = Proof.HudFirstSurge = Proof.HudSecondSurge = Proof.HudRestingSurge = -1.f;
		Proof.SurgeDodgeTop = Proof.SurgeAdrenalineTop = Proof.SurgeLevelTop = Proof.SurgeWeaponTop = INDEX_NONE;
		Proof.RestingDodgeTop = Proof.RestingAdrenalineTop = Proof.RestingLevelTop = Proof.RestingWeaponTop = INDEX_NONE;
		AdrenalineUntil = 0.f;
		Proof.ReadyAt = Now + 0.08f;
		Proof.Stage = EEvadeStage::Setup;
		Proof.bCaseShotPending = false;
		Proof.bCaseShotTaken = false;
		Proof.bCaseShotPass = false;
		Proof.CaseShotReason.Reset();
		Proof.CaseShotPath.Reset();
		Proof.CaseShotRequestedAt = 0.f;
	};
	auto Finish = [&](bool bPass, const TCHAR* Reason)
	{
		const bool bClearedWall = RemoveWall(*Arena, Proof);
		bPass &= bClearedWall;
		EvadeProofTrace(FString::Printf(TEXT("EVADE PROOF RESULT mode=%s case=%s result=%s reason=%s distance=%.3f lateral=%.3f ")
			TEXT("active=%d duration=%.4f initialCooldown=%.4f repeatCooldown=%.4f recovered=%d recoveredDistance=%.3f ")
			TEXT("serial=%d finalMargin=%.3f hp=%.3f blocked=%d late=%d vulnerable=%d second=%d expired=%d ")
			TEXT("surgeFirst=%.2f surgeRepeat=%.2f surgeAfter=%.2f surgeNow=%.2f"),
			IsEvadeHudCapture() ? TEXT("hud") : TEXT("headless"),
			Name, bPass ? TEXT("PASS") : TEXT("FAIL"), bClearedWall ? Reason : TEXT("wall_changed"),
			Proof.First.Distance, Proof.First.Lateral, Proof.First.bSawActive ? 1 : 0, Proof.First.Duration,
			Proof.First.InitialCooldown, Proof.RepeatCooldown, Proof.bRecovered ? 1 : 0, Proof.Rearmed.Distance,
			Proof.Cue.Serial, CueMargin(Proof.Cue, At, GetRadius()), Hp,
			Proof.bBlockedDuringEvade ? 1 : 0, Proof.bLateHit ? 1 : 0, Proof.bVulnerableAfterEvade ? 1 : 0,
			Proof.bSecondHit ? 1 : 0, Proof.bSurgeExpired ? 1 : 0,
			Proof.FirstSurge, Proof.SecondSurge, Proof.SurgeAfterDash, GetAdrenalineSecondsLeft()));
		if (IsEvadeHudCapture() && Case == ECase::Open)
		{
			EvadeProofTrace(FString::Printf(TEXT("EVADE HUD SUMMARY cases=1 result=%s reason=%s firstActive=%d hudPeak=%.2f hudFirst=%.2f ")
				TEXT("hudSecond=%.2f shots=%d/%d/%d files=%d layout=%s color=%s bar=%s resting=%s ")
				TEXT("rows=%d/%d/%d/%d>%d/%d/%d/%d fillRGB=%d,%d,%d fillRGB2=%d,%d,%d coverage=%.3f/%.3f restingCoverage=%.3f cyanRejected=%d"),
				bPass ? TEXT("PASS") : TEXT("FAIL"), Reason, Proof.bFirstShotActive ? 1 : 0,
				Proof.HudPeak, Proof.HudFirstSurge,
				Proof.HudSecondSurge, Proof.bFirstShotTaken ? 1 : 0, Proof.bSecondShotTaken ? 1 : 0,
				Proof.bThirdShotTaken ? 1 : 0,
				Proof.bShotFilesVerified ? 1 : 0,
				Proof.bHudLayoutAvailable ? TEXT("PASS") : TEXT("FAIL"),
				Proof.bHudColorVerified ? TEXT("PASS") : TEXT("FAIL"),
				Proof.bHudBarVerified ? TEXT("PASS") : TEXT("FAIL"),
				Proof.bRestingLayoutVerified ? TEXT("PASS") : TEXT("FAIL"),
				Proof.SurgeDodgeTop, Proof.SurgeAdrenalineTop, Proof.SurgeLevelTop, Proof.SurgeWeaponTop,
				Proof.RestingDodgeTop, Proof.RestingAdrenalineTop, Proof.RestingLevelTop, Proof.RestingWeaponTop,
				Proof.HudFillColor.R, Proof.HudFillColor.G, Proof.HudFillColor.B,
				Proof.HudFillColor2.R, Proof.HudFillColor2.G, Proof.HudFillColor2.B,
				Proof.HudCoverage1, Proof.HudCoverage2, Proof.HudRestingCoverage,
				Proof.bCyanRejected ? 1 : 0));
			if (IsCaseShotEnabled())
			{
				AdvanceOrExit(bPass);
				return;
			}
			Proof.bFinished = true;
			WS2EvadeProof::ExitWithResult(bPass);
			return;
		}
		if (IsCaseShotEnabled() && !Proof.bCaseShotTaken)
		{
			const FString Suffix = FString::Printf(TEXT("case_%s"), Name);
			Proof.CaseShotPath = EvadeHudShotPath(*Suffix);
			if (!Proof.CaseShotPath.IsEmpty())
			{
#if WITH_EDITOR
				// The runner cases can trigger a new material shader. Finish it so
				// the evidence image cannot contain the "Preparing Shaders" overlay.
				if (GShaderCompilingManager)
				{
					GShaderCompilingManager->FinishAllCompilation();
				}
#endif
				IFileManager::Get().MakeDirectory(*FPaths::GetPath(Proof.CaseShotPath), true);
				FScreenshotRequest::RequestScreenshot(Proof.CaseShotPath, true, false);
				Proof.bCaseShotTaken = true;
				Proof.bCaseShotPending = true;
				Proof.bCaseShotPass = bPass;
				Proof.CaseShotReason = Reason;
				Proof.CaseShotRequestedAt = GetWorld()->GetTimeSeconds();
				EvadeProofTrace(FString::Printf(TEXT("EVADE CASE SHOT request case=%s file=%s result=%s reason=%s"),
					Name, *Proof.CaseShotPath, bPass ? TEXT("PASS") : TEXT("FAIL"), Reason));
				return;
			}
		}
		if (bRunner)
		{
			Crowd->ClearAll();
		}
		AdvanceOrExit(bPass);
	};
	auto PressEvadeAlongLane = [&]
	{
		const FVector2D Axes = AWS2ArenaCamera::WorldToScreenMovement(Proof.Side);
		MoveRight(static_cast<float>(Axes.X));
		MoveForward(static_cast<float>(Axes.Y));
		RequestEvade();
	};
	auto Press = [&](FTravel& Travel)
	{
		Travel.PressedAt = Now;
		PressEvadeAlongLane();
	};
	if (Proof.bCaseShotPending)
	{
		const bool bFileReady = !FScreenshotRequest::IsScreenshotRequested()
			&& IFileManager::Get().FileExists(*Proof.CaseShotPath);
		if (!bFileReady)
		{
			if (Now - Proof.CaseShotRequestedAt > 8.f)
			{
				EvadeProofTrace(FString::Printf(TEXT("EVADE CASE SHOT case=%s result=FAIL reason=capture_timeout file=%s"),
					Name, *Proof.CaseShotPath));
				Proof.bCaseShotPending = false;
				AdvanceOrExit(false);
			}
			return;
		}
		const int64 Bytes = IFileManager::Get().FileSize(*Proof.CaseShotPath);
		EvadeProofTrace(FString::Printf(TEXT("EVADE CASE SHOT case=%s file=%s bytes=%lld result=%s reason=%s"),
			Name, *Proof.CaseShotPath, static_cast<long long>(Bytes),
			Proof.bCaseShotPass ? TEXT("PASS") : TEXT("FAIL"), *Proof.CaseShotReason));
		Proof.bCaseShotPending = false;
		if (bRunner)
		{
			Crowd->ClearAll();
		}
		AdvanceOrExit(Proof.bCaseShotPass);
		return;
	}
	if (!Proof.bInitialized)
	{
		if (bDown || bInvulnerable || MaxHp < EvadeProofStartingHealth || DodgePct != 0.f || HpRegen != 0.f || Armor != 0.f)
		{
			Finish(false, TEXT("requires_vulnerable_player"));
			return;
		}
		Director->SetComponentTickEnabled(false);
		Crowd->ClearAll();
		TInlineComponentArray<UWS2WeaponComponent*> FixtureWeapons(this);
		for (UWS2WeaponComponent* WeaponComponent : FixtureWeapons)
		{
			WeaponComponent->SetComponentTickEnabled(false);
		}
		Proof.bInitialized = true;
		Proof.ReadyAt = Now + 0.25f;
		if (IsEvadeHudCapture())
		{
			Proof.StableFrames = 0;
			IFileManager::Get().Delete(*EvadeHudShotPath(TEXT("first")), false, true, true);
			IFileManager::Get().Delete(*EvadeHudShotPath(TEXT("second")), false, true, true);
			IFileManager::Get().Delete(*EvadeHudShotPath(TEXT("expiry")), false, true, true);
		}
	}

	if (Proof.Stage == EEvadeStage::Setup)
	{
		if (Now < Proof.ReadyAt || bActive || Cooldown > KINDA_SMALL_NUMBER)
		{
			return;
		}
		if (IsEvadeHudCapture() && !Proof.bWarmupDashDone
			&& (GFrameCounter < 30 || Proof.StableFrames < 20))
		{
			return;
		}
		const WS2::FEnemyDef* Runner = bRunner ? WS2::FDatabase::Get().FindEnemy(TEXT("runner")) : nullptr;
		if (bRunner && !Runner)
		{
			Finish(false, TEXT("missing_runner"));
			return;
		}
		if (bRunner)
		{
			// Resolve through the same source multiplier as ApplyContactDamage.
			Proof.RunnerDamage = Runner->Dmg * AWS2PlayerPawn::IncomingDamageMultiplier(EWS2IncomingDamage::EnemyMelee);
		}
		if (Case == ECase::RunnerEscape)
		{
			Proof.First.Start = Proof.RunnerPlayerAt;
			if (!IsOpenLane(*Arena, Proof.First.Start, Proof.Side, GetRadius(), 20)
				|| !IsOpenPoint(*Arena, Proof.RunnerAt, Runner->Radius))
			{
				Finish(false, TEXT("runner_pair_lane_changed"));
				return;
			}
		}
		else if (!FindLane(*Arena, GetRadius(), Runner ? Runner->Radius : 0.f,
			Proof.First.Start, Proof.Side, Proof.RunnerAt))
		{
			Finish(false, TEXT("no_clear_lane"));
			return;
		}
		const FVector2D World = Arena->ArenaToWorld(Proof.First.Start);
		SetActorLocation(FVector(World, GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		Hp = EvadeProofStartingHealth;
		Proof.StartedAt = Now;
		const FVector2D RunnerAt = bRunner ? Proof.RunnerAt : FVector2D::ZeroVector;
		EvadeProofTrace(FString::Printf(TEXT("EVADE PROOF START case=%s at=%.4f px=%.3f py=%.3f ex=%.3f ey=%.3f"),
			Name, Now, Proof.First.Start.X, Proof.First.Start.Y, RunnerAt.X, RunnerAt.Y));
		if (bRunner)
		{
			Proof.RunnerPlayerAt = Proof.First.Start;
			if (Crowd->SpawnEnemy(*Runner, RunnerAt, false, true) == INDEX_NONE || Crowd->GetAliveCount() != 1)
			{
				Finish(false, TEXT("runner_spawn_failed"));
				return;
			}
			Proof.Stage = EEvadeStage::RunnerCue;
			return;
		}
		if (IsEvadeHudCapture() && !Proof.bWarmupDashDone)
		{
			// Draw the evade trail once before the measured dash so the first
			// rendered use cannot stall the capture out of the i-frame window.
			Proof.bWarmupDashDone = true;
			Proof.WarmupUntil = Now + 2.0f;
			EvadeProofTrace(FString::Printf(TEXT("EVADE HUD WARMUP frames=%lld stable=%d now=%.2f"),
				static_cast<long long>(GFrameCounter), Proof.StableFrames, Now));
			PressEvadeAlongLane();
			return;
		}
		if (IsEvadeHudCapture() && Now < Proof.WarmupUntil)
		{
			return;
		}
		if ((Case == ECase::WallClip || Case == ECase::Blocked)
			&& !AddWall(*Arena, Proof, GetRadius(), Case == ECase::WallClip ? ClipDistance : BlockedDistance))
		{
			Finish(false, TEXT("wall_fixture_changed"));
			return;
		}
		Press(Proof.First);
		Proof.Stage = EEvadeStage::Traverse;
		return;
	}

	const float ProofTimeout = IsEvadeHudCapture() ? 6.f : (Case == ECase::Open ? 4.f : 3.f);
	if (Now - Proof.StartedAt > ProofTimeout || bDown || bInvulnerable || Mode->IsShopOpen())
	{
		Finish(false, TEXT("timeout_or_state_changed"));
		return;
	}

	if (Proof.Stage == EEvadeStage::RunnerCue)
	{
		for (const FWS2MeleeCue& Cue : Crowd->GetMeleeCues())
		{
			if (Cue.Kind != EWS2MeleeKind::Runner)
			{
				continue;
			}
			Proof.Cue = Cue;
			const double InitialMargin = CueMargin(Cue, At, GetRadius());
			const float Lead = Cue.ResolveAt - Now;
			const double FinalMargin = CueMargin(Cue, At + Proof.Side * FullDistance, GetRadius());
			EvadeProofTrace(FString::Printf(TEXT("EVADE PROOF CUE case=%s serial=%d lead=%.4f due=%.4f ")
				TEXT("width=%.3f initialMargin=%.3f"), Name, Cue.Serial, Lead, Cue.ResolveAt, Cue.HalfWidth, InitialMargin));
			if (InitialMargin > 0.0 || FinalMargin <= 16.0 || Lead < 0.20f || Hp != EvadeProofStartingHealth)
			{
				Finish(false, TEXT("unsafe_runner_comparison"));
				return;
			}
			if (Case == ECase::RunnerEscape)
			{
				Press(Proof.First);
			}
			Proof.Stage = EEvadeStage::RunnerImpact;
			break;
		}
		return;
	}

	if (Proof.Stage == EEvadeStage::RunnerImpact)
	{
		ObserveTravel(Proof.First, At, Proof.Side, bActive, Cooldown, Now);
		if (Now >= Proof.Cue.ResolveAt + 0.10f)
		{
			const bool bEscape = Case == ECase::RunnerEscape;
			const bool bPass = Crowd->GetAliveCount() == 1 && !bActive && Proof.First.Lateral <= 0.5
				&& Proof.First.bSawActive == bEscape
				&& FMath::IsNearlyEqual(Proof.First.Distance, bEscape ? double(FullDistance) : 0.0, double(DistanceTolerance))
				&& FMath::IsNearlyEqual(Hp, bEscape ? EvadeProofStartingHealth : EvadeProofStartingHealth - Proof.RunnerDamage, 0.025f)
				&& (bEscape ? CueMargin(Proof.Cue, At, GetRadius()) > 16.0 : CueMargin(Proof.Cue, At, GetRadius()) <= 0.0);
			Finish(bPass, bEscape ? TEXT("escaped_runner_capsule") : TEXT("held_in_runner_capsule"));
		}
		return;
	}

	if (Proof.Stage == EEvadeStage::RepeatPress)
	{
		const bool bReady = !bActive && Cooldown > 1.f && Cooldown < Proof.RepeatCooldown
			&& (At - Proof.RepeatAt).Size() <= 430.0 * (1.0 + SpeedPct / 100.0) * Dt + 0.5;
		if (!bReady)
		{
			Finish(false, TEXT("repeat_bypassed_cooldown"));
			return;
		}
		Proof.Stage = EEvadeStage::Recharge;
		return;
	}

	if (Proof.Stage == EEvadeStage::Recharge)
	{
		if (Cooldown <= KINDA_SMALL_NUMBER)
		{
			Proof.Rearmed.Start = At;
			Press(Proof.Rearmed);
			Proof.Stage = EEvadeStage::Rearmed;
		}
		return;
	}

	const bool bRearmed = Proof.Stage == EEvadeStage::Rearmed;
	FTravel& Travel = bRearmed ? Proof.Rearmed : Proof.First;
	ObserveTravel(Travel, At, Proof.Side, bActive, Cooldown, Now);
	const double ExpectedDistance = Case == ECase::WallClip ? ClipDistance
		: Case == ECase::Blocked ? BlockedDistance : FullDistance;
	if (Travel.Distance > ExpectedDistance + (Case == ECase::Blocked ? 0.1 : DistanceTolerance)
		|| Travel.Distance < -0.05 || Travel.Lateral > 0.5)
	{
		Finish(false, TEXT("movement_passed_sweep"));
		return;
	}
	if (Case == ECase::Open && bActive && !Proof.bBlockedDuringEvade)
	{
		ApplyContactDamage(Exposure);
		Proof.bBlockedDuringEvade = FMath::IsNearlyEqual(Hp, EvadeProofStartingHealth, 0.025f);
		if (!Proof.bBlockedDuringEvade)
		{
			Finish(false, TEXT("damage_leaked_through_evade"));
			return;
		}
		Proof.FirstHitAt = Now;
		Proof.FirstSurge = GetAdrenalineSecondsLeft();
		if (Proof.FirstSurge < 2.2f || Proof.FirstSurge > WS2EvadeFeel::AdrenalineSeconds() + 0.01f)
		{
			Finish(false, TEXT("surge_start_out_of_range"));
			return;
		}
		// The HUD refreshes in the controller tick. Wait a few frames so the
		// Adrenalin card and its countdown are on screen for the capture.
		Proof.FirstShotAt = Now + 0.06f;
		// The second frame lands near expiry so the urgent label and countdown
		// are visible while the Adrenaline bar is still shrinking.
		Proof.SecondShotAt = Now + WS2EvadeFeel::AdrenalineSeconds() - 0.35f;
	}
	if (Case == ECase::Open && bActive && Proof.bBlockedDuringEvade && !Proof.bSecondHit
		&& Now - Proof.FirstHitAt >= 0.04f)
	{
		// A second contact in the same dash must stay blocked without resetting
		// or stacking the surge. The remaining time has to fall with the clock.
		ApplyContactDamage(Exposure);
		Proof.bSecondHit = true;
		Proof.SecondSurge = GetAdrenalineSecondsLeft();
		if (!FMath::IsNearlyEqual(Hp, EvadeProofStartingHealth, 0.025f))
		{
			Finish(false, TEXT("second_hit_damaged_through_evade"));
			return;
		}
		if (Proof.SecondSurge <= 0.f || Proof.SecondSurge >= Proof.FirstSurge - 0.005f)
		{
			Finish(false, TEXT("surge_stacked_or_reset_on_second_hit"));
			return;
		}
	}
	if (Case == ECase::Open && Proof.bBlockedDuringEvade)
	{
		auto CurrentHudSurge = [&]() -> float
		{
			const AWS2PlayerController* Controller = Cast<AWS2PlayerController>(GetController());
			return Controller ? Controller->GetHudAdrenalineSecondsLeft() : -1.f;
		};
		auto RequestHudShot = [&](const TCHAR* Suffix, bool& bTaken, int32 Index)
		{
			const FString Path = EvadeHudShotPath(Suffix);
			if (Path.IsEmpty() || bTaken || FScreenshotRequest::IsScreenshotRequested())
			{
				return;
			}
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
			FScreenshotRequest::RequestScreenshot(Path, true, false);
			bTaken = true;
			if (Index == 1)
			{
				Proof.bFirstShotActive = bActive;
				Proof.SurgeLayoutLine = LoadHudLayoutLine();
			}
			else if (Index == 3)
			{
				Proof.HudRestingSurge = CurrentHudSurge();
				Proof.RestingLayoutLine = LoadHudLayoutLine();
			}
			EvadeProofTrace(FString::Printf(TEXT("EVADE HUD SHOT index=%d file=%s surge=%.2f hud=%.2f active=%d cooldown=%.2f hp=%.2f"),
				Index, *Path, GetAdrenalineSecondsLeft(), CurrentHudSurge(), bActive ? 1 : 0, Cooldown, Hp));
		};
		if (Proof.FirstShotAt > 0.f && Now >= Proof.FirstShotAt)
		{
			RequestHudShot(TEXT("first"), Proof.bFirstShotTaken, 1);
		}
		if (Proof.SecondShotAt > 0.f && Now >= Proof.SecondShotAt)
		{
			RequestHudShot(TEXT("second"), Proof.bSecondShotTaken, 2);
		}
		const float RestingHudSurge = CurrentHudSurge();
		if (Proof.ThirdShotAt > 0.f && Now >= Proof.ThirdShotAt
			&& RestingHudSurge >= 0.f && RestingHudSurge <= KINDA_SMALL_NUMBER)
		{
			RequestHudShot(TEXT("expiry"), Proof.bThirdShotTaken, 3);
		}
		const float HudNow = CurrentHudSurge();
		Proof.HudPeak = FMath::Max(Proof.HudPeak, HudNow);
		if (Proof.bFirstShotTaken && Proof.HudFirstSurge < 0.f && HudNow > 0.f)
		{
			Proof.HudFirstSurge = HudNow;
		}
		if (Proof.bSecondShotTaken && Proof.HudSecondSurge < 0.f && HudNow > 0.f)
		{
			Proof.HudSecondSurge = HudNow;
		}
		if (Proof.bFirstShotTaken && Proof.bSecondShotTaken && !Proof.bShotFilesVerified
			&& !FScreenshotRequest::IsScreenshotRequested())
		{
			const int64 FirstBytes = IFileManager::Get().FileSize(*EvadeHudShotPath(TEXT("first")));
			const int64 SecondBytes = IFileManager::Get().FileSize(*EvadeHudShotPath(TEXT("second")));
			if (FirstBytes > 0 && SecondBytes > 0)
			{
				Proof.bShotFilesVerified = true;
				TArray<FColor> Pixels;
				TArray<FColor> Pixels2;
				int32 Width = 0;
				int32 Height = 0;
				int32 Width2 = 0;
				int32 Height2 = 0;
				FColor FillColor = FColor::Black;
				FColor FillColor2 = FColor::Black;
				float Coverage1 = 0.f;
				float Coverage2 = 0.f;
				const bool bLoaded1 = LoadBgraPng(EvadeHudShotPath(TEXT("first")), Pixels, Width, Height);
				const bool bLoaded2 = LoadBgraPng(EvadeHudShotPath(TEXT("second")), Pixels2, Width2, Height2);
				if (Proof.SurgeLayoutLine.IsEmpty())
				{
					Proof.SurgeLayoutLine = LoadHudLayoutLine();
				}
				FHudLayoutRects SurgeLayout;
				FHudLayoutRects CountdownLayout;
				Proof.bHudLayoutAvailable = ParseHudLayout(Proof.SurgeLayoutLine, SurgeLayout)
					&& ParseHudLayout(Proof.SurgeLayoutLine, CountdownLayout);
				if (bLoaded1)
				{
					ScaleHudLayoutToCapture(SurgeLayout, Width, Height);
					Proof.HudCaptureWidth = Width;
					Proof.HudCaptureHeight = Height;
				}
				if (bLoaded2)
				{
					ScaleHudLayoutToCapture(CountdownLayout, Width2, Height2);
				}
				Proof.bHudLayoutAvailable = bLoaded1 && bLoaded2 && Proof.bHudLayoutAvailable;
				if (Proof.bHudLayoutAvailable)
				{
					Proof.SurgeDodgeTop = FMath::RoundToInt(SurgeLayout.DodgeRow.Min.Y);
					Proof.SurgeAdrenalineTop = FMath::RoundToInt(SurgeLayout.AdrenalineRow.Min.Y);
					Proof.SurgeLevelTop = FMath::RoundToInt(SurgeLayout.LevelRow.Min.Y);
					Proof.SurgeWeaponTop = FMath::RoundToInt(SurgeLayout.WeaponRow.Min.Y);
				}
				const FColor Adrenaline = WS2InterfaceStyle::Adrenaline.ToFColor(true);
				const bool bFill1 = Proof.bHudLayoutAvailable
					&& SampleAdrenalineBarCoverage(Pixels, Width, Height, SurgeLayout.AdrenalineBar, FillColor, Coverage1);
				const bool bFill2 = Proof.bHudLayoutAvailable
					&& SampleAdrenalineBarCoverage(Pixels2, Width2, Height2, CountdownLayout.AdrenalineBar, FillColor2, Coverage2);
				FColor CyanFill = FColor::Black;
				float CyanCoverage = 0.f;
				Proof.bCyanRejected = RunCyanSelfTest(CyanFill, CyanCoverage);
				Proof.bHudColorVerified = Proof.bCyanRejected
					&& bFill1 && IsAdrenalinePixel(FillColor, Adrenaline)
					&& bFill2 && IsAdrenalinePixel(FillColor2, Adrenaline);
				Proof.HudFillColor = FillColor;
				Proof.HudCoverage1 = Coverage1;
				Proof.HudFillColor2 = FillColor2;
				Proof.HudCoverage2 = Coverage2;
				EvadeProofTrace(FString::Printf(TEXT("EVADE HUD FILES firstBytes=%lld secondBytes=%lld layoutLine=%d"),
					static_cast<long long>(FirstBytes), static_cast<long long>(SecondBytes),
					Proof.SurgeLayoutLine.IsEmpty() ? 0 : 1));
				EvadeProofTrace(FString::Printf(TEXT("EVADE HUD LAYOUT result=%s card=%s dodgeRow=%s dodgeBar=%s ")
					TEXT("adrenalineRow=%s adrenalineBar=%s levelRow=%s weaponRow=%s"),
					Proof.bHudLayoutAvailable ? TEXT("PASS") : TEXT("FAIL"),
					*HudRectText(SurgeLayout.Card), *HudRectText(SurgeLayout.DodgeRow),
					*HudRectText(SurgeLayout.DodgeBar), *HudRectText(SurgeLayout.AdrenalineRow),
					*HudRectText(SurgeLayout.AdrenalineBar), *HudRectText(SurgeLayout.LevelRow),
					*HudRectText(SurgeLayout.WeaponRow)));
				EvadeProofTrace(FString::Printf(TEXT("EVADE HUD COLOR NEGATIVE cyanRejected=%d fillRGB=%d,%d,%d coverage=%.3f"),
					Proof.bCyanRejected ? 1 : 0, CyanFill.R, CyanFill.G, CyanFill.B, CyanCoverage));
				EvadeProofTrace(FString::Printf(TEXT("EVADE HUD COLOR result=%s fillRGB=%d,%d,%d coverage=%.3f fillRGB2=%d,%d,%d coverage2=%.3f"),
					Proof.bHudColorVerified ? TEXT("PASS") : TEXT("FAIL"),
					FillColor.R, FillColor.G, FillColor.B, Coverage1,
					FillColor2.R, FillColor2.G, FillColor2.B, Coverage2));
				// The second capture is near expiry. The Adrenaline fill must shrink with
				// the countdown and in the same proportion, so a wrong timer cannot
				// pass just by becoming shorter.
				const float WidthRatio = Coverage1 > 0.f ? Coverage2 / Coverage1 : 0.f;
				const float TimeRatio = Proof.HudFirstSurge > 0.f
					? Proof.HudSecondSurge / Proof.HudFirstSurge : 0.f;
				Proof.bHudBarVerified = bFill1 && bFill2 && Coverage2 + 0.05f < Coverage1
					&& FMath::Abs(WidthRatio - TimeRatio) <= 0.06f;
				EvadeProofTrace(FString::Printf(TEXT("EVADE HUD ADRENALIN BAR result=%s firstCoverage=%.3f secondCoverage=%.3f ")
					TEXT("widthRatio=%.3f timeRatio=%.3f"),
					Proof.bHudBarVerified ? TEXT("PASS") : TEXT("FAIL"), Coverage1, Coverage2,
					WidthRatio, TimeRatio));
			}
		}
		// Third capture: the surge is over. The Adrenalin row must keep its slot,
		// the bar must be empty, and the LEVEL and weapon rows must not move.
		if (Proof.bThirdShotTaken && !Proof.bRestingLayoutMeasured
			&& !FScreenshotRequest::IsScreenshotRequested())
		{
			const FString RestingPath = EvadeHudShotPath(TEXT("expiry"));
			const int64 RestingBytes = RestingPath.IsEmpty() ? 0 : IFileManager::Get().FileSize(*RestingPath);
			if (RestingBytes > 0)
			{
				Proof.bRestingLayoutMeasured = true;
				TArray<FColor> RestingPixels;
				int32 RestingWidth = 0;
				int32 RestingHeight = 0;
				if (Proof.RestingLayoutLine.IsEmpty())
				{
					Proof.RestingLayoutLine = LoadHudLayoutLine();
				}
				FHudLayoutRects SurgeAnchors;
				FHudLayoutRects RestingAnchors;
				const bool bLoaded = LoadBgraPng(RestingPath, RestingPixels, RestingWidth, RestingHeight);
				const bool bSurgeLayout = ParseHudLayout(Proof.SurgeLayoutLine, SurgeAnchors);
				const bool bRestingLayout = ParseHudLayout(Proof.RestingLayoutLine, RestingAnchors);
				if (bLoaded && bSurgeLayout && bRestingLayout)
				{
					ScaleHudLayoutToCapture(SurgeAnchors, RestingWidth, RestingHeight);
					ScaleHudLayoutToCapture(RestingAnchors, RestingWidth, RestingHeight);
				}
				const bool bSameSize = RestingWidth == Proof.HudCaptureWidth
					&& RestingHeight == Proof.HudCaptureHeight;
				const bool bSameCard = SameHudRect(SurgeAnchors.Card, RestingAnchors.Card);
				const bool bSameDodgeRow = SameHudRect(SurgeAnchors.DodgeRow, RestingAnchors.DodgeRow);
				const bool bSameDodgeBar = SameHudRect(SurgeAnchors.DodgeBar, RestingAnchors.DodgeBar);
				const bool bSameAdrenalineRow = SameHudRect(SurgeAnchors.AdrenalineRow, RestingAnchors.AdrenalineRow);
				const bool bSameAdrenalineBar = SameHudRect(SurgeAnchors.AdrenalineBar, RestingAnchors.AdrenalineBar);
				const bool bSameLevelRow = SameHudRect(SurgeAnchors.LevelRow, RestingAnchors.LevelRow);
				const bool bSameWeaponRow = SameHudRect(SurgeAnchors.WeaponRow, RestingAnchors.WeaponRow);
				FColor RestingColor = FColor::Black;
				float RestingCoverage = 0.f;
				const bool bSampled = bLoaded && bRestingLayout
					&& SampleAdrenalineBarCoverage(RestingPixels, RestingWidth, RestingHeight,
						RestingAnchors.AdrenalineBar, RestingColor, RestingCoverage);
				const bool bRestingBarEmpty = bSampled && RestingCoverage <= 0.01f;
				Proof.HudRestingCoverage = RestingCoverage;
				Proof.bRestingLayoutVerified = bLoaded && bSurgeLayout && bRestingLayout && bSameSize
					&& bSameCard && bSameDodgeRow && bSameDodgeBar && bSameAdrenalineRow
					&& bSameAdrenalineBar && bSameLevelRow && bSameWeaponRow && bRestingBarEmpty
					&& Proof.HudRestingSurge >= 0.f && Proof.HudRestingSurge <= KINDA_SMALL_NUMBER;
				Proof.SurgeDodgeTop = bSurgeLayout ? FMath::RoundToInt(SurgeAnchors.DodgeRow.Min.Y) : INDEX_NONE;
				Proof.SurgeAdrenalineTop = bSurgeLayout ? FMath::RoundToInt(SurgeAnchors.AdrenalineRow.Min.Y) : INDEX_NONE;
				Proof.SurgeLevelTop = bSurgeLayout ? FMath::RoundToInt(SurgeAnchors.LevelRow.Min.Y) : INDEX_NONE;
				Proof.SurgeWeaponTop = bSurgeLayout ? FMath::RoundToInt(SurgeAnchors.WeaponRow.Min.Y) : INDEX_NONE;
				Proof.RestingDodgeTop = bRestingLayout ? FMath::RoundToInt(RestingAnchors.DodgeRow.Min.Y) : INDEX_NONE;
				Proof.RestingAdrenalineTop = bRestingLayout ? FMath::RoundToInt(RestingAnchors.AdrenalineRow.Min.Y) : INDEX_NONE;
				Proof.RestingLevelTop = bRestingLayout ? FMath::RoundToInt(RestingAnchors.LevelRow.Min.Y) : INDEX_NONE;
				Proof.RestingWeaponTop = bRestingLayout ? FMath::RoundToInt(RestingAnchors.WeaponRow.Min.Y) : INDEX_NONE;
				const auto Shift = [](int32 Active, int32 Resting)
				{
					return Active >= 0 && Resting >= 0 ? FMath::Abs(Active - Resting) : 999;
				};
				const int32 DodgeShift = Shift(Proof.SurgeDodgeTop, Proof.RestingDodgeTop);
				const int32 AdrenalineShift = Shift(Proof.SurgeAdrenalineTop, Proof.RestingAdrenalineTop);
				const int32 LevelShift = Shift(Proof.SurgeLevelTop, Proof.RestingLevelTop);
				const int32 WeaponShift = Shift(Proof.SurgeWeaponTop, Proof.RestingWeaponTop);
				EvadeProofTrace(FString::Printf(TEXT("EVADE HUD EXPIRY fileBytes=%lld hud=%.2f adrenaline=%.3f result=%s layout=%d"),
					static_cast<long long>(RestingBytes), Proof.HudRestingSurge, RestingCoverage,
					Proof.bRestingLayoutVerified ? TEXT("PASS") : TEXT("FAIL"),
					Proof.RestingLayoutLine.IsEmpty() ? 0 : 1));
				EvadeProofTrace(FString::Printf(TEXT("EVADE HUD ANCHORS resting card=%s dodgeRow=%s dodgeBar=%s ")
					TEXT("adrenalineRow=%s adrenalineBar=%s levelRow=%s weaponRow=%s"),
					*HudRectText(RestingAnchors.Card), *HudRectText(RestingAnchors.DodgeRow),
					*HudRectText(RestingAnchors.DodgeBar), *HudRectText(RestingAnchors.AdrenalineRow),
					*HudRectText(RestingAnchors.AdrenalineBar), *HudRectText(RestingAnchors.LevelRow),
					*HudRectText(RestingAnchors.WeaponRow)));
				EvadeProofTrace(FString::Printf(TEXT("EVADE HUD ROW LAYOUT surge dodge=%d adrenalin=%d level=%d weapon=%d ")
					TEXT("resting dodge=%d adrenalin=%d level=%d weapon=%d shift=%d/%d/%d/%d result=%s"),
					Proof.SurgeDodgeTop, Proof.SurgeAdrenalineTop, Proof.SurgeLevelTop, Proof.SurgeWeaponTop,
					Proof.RestingDodgeTop, Proof.RestingAdrenalineTop, Proof.RestingLevelTop, Proof.RestingWeaponTop,
					DodgeShift, AdrenalineShift, LevelShift, WeaponShift,
					Proof.bRestingLayoutVerified ? TEXT("PASS") : TEXT("FAIL")));
			}
		}
	}
	if (Case == ECase::Open && bActive && Proof.bSecondHit && !Proof.bLateHit
		&& Now - Travel.PressedAt >= 0.15f)
	{
		// The dash is still moving (0.18 s), but the 0.14 s i-frame is over.
		// A hit here must land, proving the real window rather than a full-dash shield.
		ApplyContactDamage(Exposure);
		Proof.bLateHit = FMath::IsNearlyEqual(Hp, EvadeProofStartingHealth - Exposure, 0.025f);
		if (!Proof.bLateHit)
		{
			Finish(false, TEXT("late_hit_blocked_inside_evade"));
			return;
		}
	}
	if (bActive || Proof.bFinished || Now - Travel.PressedAt < 0.24f)
	{
		return;
	}
	if (Case == ECase::Open && !Proof.bVulnerableAfterEvade)
	{
		if (!Proof.bLateHit)
		{
			Finish(false, TEXT("late_hit_missed_before_dash_end"));
			return;
		}
		// The i-frame is over. A contact after the step must land on top of the
		// late in-dash hit, proving damage resumes for the whole post-dash window.
		ApplyContactDamage(Exposure);
		Proof.bVulnerableAfterEvade = FMath::IsNearlyEqual(Hp, EvadeProofStartingHealth - 2.f * Exposure, 0.025f);
		if (!Proof.bVulnerableAfterEvade)
		{
			Finish(false, TEXT("damage_rejected_after_evade"));
			return;
		}
		Proof.SurgeAfterDash = GetAdrenalineSecondsLeft();
		if (Proof.SurgeAfterDash < 2.0f || Proof.SurgeAfterDash > 2.45f)
		{
			Finish(false, TEXT("surge_after_dash_out_of_range"));
			return;
		}
	}
	if (Case == ECase::Open && !Proof.bSurgeExpired)
	{
		if (GetAdrenalineSecondsLeft() > KINDA_SMALL_NUMBER)
		{
			return;
		}
		Proof.bSurgeExpired = true;
		Proof.ThirdShotAt = Now + 0.10f;
		Proof.RestingDeadline = Now + 4.f;
	}
	if (Case == ECase::Blocked)
	{
		Finish(!Travel.bSawActive && Travel.InitialCooldown <= KINDA_SMALL_NUMBER && Hp == EvadeProofStartingHealth,
			TEXT("insufficient_clearance"));
		return;
	}
	if (!Travel.bSawActive || !FMath::IsNearlyEqual(Travel.Distance, ExpectedDistance, double(DistanceTolerance)))
	{
		Finish(false, TEXT("wrong_traverse"));
		return;
	}
	if (bRearmed)
	{
		Proof.bRecovered = true;
		Finish(Hp == EvadeProofStartingHealth, TEXT("repeat_rejected_then_rearmed"));
		return;
	}
	if (Case == ECase::Cooldown)
	{
		Proof.RepeatAt = At;
		Proof.RepeatCooldown = Cooldown;
		PressEvadeAlongLane();
		Proof.Stage = EEvadeStage::RepeatPress;
		return;
	}
	if (IsEvadeHudCapture() && Case == ECase::Open && !Proof.bRestingLayoutVerified)
	{
		if (Proof.bRestingLayoutMeasured)
		{
			Finish(false, Proof.bHudLayoutAvailable ? TEXT("hud_resting_layout_unverified") : TEXT("hud_layout_missing"));
			return;
		}
		if (Proof.RestingDeadline > 0.f && Now > Proof.RestingDeadline)
		{
			Finish(false, TEXT("hud_resting_capture_timeout"));
			return;
		}
		return;
	}
	bool bPass = Hp == EvadeProofStartingHealth;
	if (Case == ECase::Open)
	{
		bPass = Proof.bBlockedDuringEvade && Proof.bLateHit && Proof.bVulnerableAfterEvade
			&& Proof.bSecondHit && Proof.bSurgeExpired
			&& Proof.FirstSurge >= 2.2f && Proof.FirstSurge <= WS2EvadeFeel::AdrenalineSeconds() + 0.01f
			&& Proof.SecondSurge > 0.f && Proof.SecondSurge < Proof.FirstSurge - 0.005f
			&& Proof.SurgeAfterDash >= 2.0f && Proof.SurgeAfterDash <= 2.45f
			&& GetAdrenalineSecondsLeft() <= KINDA_SMALL_NUMBER
			&& Travel.InitialCooldown >= 1.53f && Travel.InitialCooldown <= 1.61f;
		if (IsEvadeHudCapture())
		{
			// A rendered capture runs below 20 fps during PSO warm-up. Press-to-finish
			// then includes input and render latency, so the 0.18 s step-time check
			// stays in the headless run. The capture checks the HUD data instead.
			bPass &= Proof.bFirstShotTaken && Proof.bSecondShotTaken && Proof.bThirdShotTaken
				&& Proof.bShotFilesVerified && Proof.bHudLayoutAvailable
				&& Proof.bHudColorVerified && Proof.bHudBarVerified
				&& Proof.bRestingLayoutVerified
				&& Proof.HudPeak >= 2.0f && Proof.HudFirstSurge >= 2.0f
				&& Proof.HudSecondSurge > 0.1f && Proof.HudSecondSurge < Proof.HudFirstSurge - 0.5f;
		}
		else
		{
			bPass &= Travel.Duration >= 0.13f && Travel.Duration <= 0.23f;
		}
	}
	const TCHAR* Reason = TEXT("thin_wall_stopped_step");
	if (Case == ECase::Open)
	{
		const bool bLayoutPass = !IsEvadeHudCapture() || Proof.bHudLayoutAvailable;
		const bool bColorPass = !IsEvadeHudCapture() || Proof.bHudColorVerified;
		const bool bBarPass = !IsEvadeHudCapture() || Proof.bHudBarVerified;
		const bool bRestingPass = !IsEvadeHudCapture() || Proof.bRestingLayoutVerified;
		Reason = !bLayoutPass ? TEXT("hud_layout_missing")
			: (!bColorPass ? TEXT("hud_fill_not_adrenaline")
				: (!bBarPass ? TEXT("hud_adrenalin_bar_not_shrinking")
					: (!bRestingPass ? TEXT("hud_resting_layout_unverified")
						: TEXT("i_frame_once_late_damage_surge_expired"))));
	}
	Finish(bPass, Reason);
}
#endif
