#include "WS2Crowd.h"

#include "Algo/AnyOf.h"
#include "Algo/Count.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2EnemyMeleeTypes.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2ShooterTypes.h"

namespace
{
	constexpr int32 MeleeCapSegments = 10;
	constexpr double GroundZ = 10.0;
	constexpr double AlertFaceZ = 128.0;
	constexpr double ReadableMeleeFaceZ = 207.0;
	constexpr double ShooterAlertFaceZ = 132.0;
	constexpr double MortarAlertFaceZ = 136.0;
	constexpr double AlertDepth = 1.5;
	constexpr double MortarImpactFlashSeconds = 0.24;
	constexpr int32 MortarCircleSegments = 36;
	using FMeleeOutline = TArray<FVector2D, TInlineAllocator<2 * (MeleeCapSegments + 1)>>;

	void BuildMeleeCapsule(const FVector2D& Start, const FVector2D& End, double Radius, FMeleeOutline& Points)
	{
		const FVector2D Spine = End - Start;
		const double Length = Spine.Size();
		const FVector2D Forward = Length > UE_SMALL_NUMBER ? Spine / Length : FVector2D(1.0, 0.0);
		const FVector2D Side(-Forward.Y, Forward.X);
		for (int32 Cap = 0; Cap < 2; ++Cap)
		{
			const double Sign = Cap == 0 ? 1.0 : -1.0;
			const FVector2D& Center = Cap == 0 ? End : Start;
			for (int32 Step = 0; Step <= MeleeCapSegments; ++Step)
			{
				const double Angle = UE_PI * Step / MeleeCapSegments;
				Points.Add(Center + (Side * FMath::Cos(Angle) + Forward * FMath::Sin(Angle)) * (Sign * Radius));
			}
		}
	}

	struct FMeleeCueProjection
	{
		FVector Camera;

		void AddBar(TArray<FTransform>& Out, const FVector2D& From, const FVector2D& To,
			double Width, double FaceHeight, bool bOverlapJoints = true) const
		{
			const FVector2D Delta = To - From;
			const double Length = Delta.Size();
			if (Length <= UE_SMALL_NUMBER)
			{
				return;
			}

			// Raise the border above the horde along the original viewing rays.
			// Its projected position and radius still match the ground capsule.
			const bool bProject = Camera.Z > AlertFaceZ + 16.0;
			const double Factor = bProject ? (Camera.Z - FaceHeight) / (Camera.Z - GroundZ) : 1.0;
			const FVector2D View(Camera.X, Camera.Y);
			const FVector2D Center = View + ((From + To) * 0.5 - View) * Factor;
			const double Angle = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
			const double JointOverlap = bOverlapJoints ? FMath::Min(Width * 0.4, 2.0) : 0.0;
			Out.Emplace(FRotator(0.0, Angle, 0.0),
				FVector(Center.X, Center.Y, FaceHeight - AlertDepth * 0.5),
				FVector((Length + JointOverlap) * Factor, Width * Factor, AlertDepth) * 0.01);
		}
	};

	bool BuildShooterLane(const FMeleeCueProjection& Projection, const FVector2D& Start, const FVector2D& End,
		double Progress, TArray<FTransform>& Outline, TArray<FTransform>& Tint)
	{
		const FVector2D Path = End - Start;
		const double Length = Path.Size();
		if (!FMath::IsFinite(Length) || Length <= UE_SMALL_NUMBER)
		{
			return false;
		}

		const FVector2D Forward = Path / Length;
		const FVector2D Across(-Forward.Y, Forward.X);
		const double Stroke = FMath::Min(FMath::Lerp(4.4, 5.4, Progress * Progress), Length * 0.20);
		const double BorderWidth = FMath::Min(Stroke + 2.4, Length * 0.38);
		const auto AddStroke = [&](const FVector2D& From, const FVector2D& To)
		{
			Projection.AddBar(Outline, From, To, BorderWidth, ShooterAlertFaceZ - 2.0, false);
			Projection.AddBar(Tint, From, To, Stroke, ShooterAlertFaceZ, false);
		};

		// The two rails and their dark edges fit within the 9 cm bolt radius.
		const FVector2D RailOffset = Across * 4.8;
		const int32 DashCount = FMath::Clamp(FMath::CeilToInt32(Length / 56.0), 1, 16);
		const double DashCell = Length / DashCount;
		for (int32 Dash = 0; Dash < DashCount; ++Dash)
		{
			const FVector2D From = Start + Forward * (DashCell * (Dash + 0.12));
			const FVector2D To = Start + Forward * (DashCell * (Dash + 0.88));
			AddStroke(From + RailOffset, To + RailOffset);
			AddStroke(From - RailOffset, To - RailOffset);
		}

		const int32 ArrowCount = FMath::Clamp(FMath::FloorToInt32(Length / 136.0), 1, 5);
		const double ArrowCell = Length / (ArrowCount + 1);
		const double ArrowDepth = FMath::Min(11.0, ArrowCell * 0.30);
		const FVector2D Wing = Across * FMath::Min(4.6, ArrowDepth * 0.66);
		for (int32 Arrow = 1; Arrow <= ArrowCount; ++Arrow)
		{
			const FVector2D Tip = Start + Forward * (ArrowCell * (Arrow + Progress * 0.24));
			const FVector2D Rear = Tip - Forward * ArrowDepth;
			AddStroke(Rear + Wing, Tip);
			AddStroke(Rear - Wing, Tip);
		}
		return true;
	}

	FVector MortarShellPosition(const FVector2D& Start, const FVector2D& Target, double Progress)
	{
		const double Height = FMath::Lerp(52.0, GroundZ, Progress) + 4.0 * 272.0 * Progress * (1.0 - Progress);
		return FVector(FMath::Lerp(Start, Target, Progress), Height);
	}

	bool UseLegacyMeleeOutline()
	{
		static const bool bLegacy = FParse::Param(FCommandLine::Get(), TEXT("ws2legacymeleeoutline"));
		return bLegacy;
	}

	bool TraceMeleeViews()
	{
		static const bool bTrace = []
		{
			int32 Flag = 0;
			return (FParse::Value(FCommandLine::Get(), TEXT("ws2meleetrace="), Flag) && Flag > 0)
				|| FParse::Param(FCommandLine::Get(), TEXT("ws2meleevisualtrace"));
		}();
		return bTrace;
	}

	const FString& MeleeDenseShotPrefix()
	{
		static const FString Prefix = []
		{
			FString Path;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2meleedenseshot="), Path) && !FPaths::IsRelative(Path))
			{
				FPaths::NormalizeFilename(Path);
				return Path;
			}
			return FString();
		}();
		return Prefix;
	}

	FString ReadCueScreenshotPath(const TCHAR* Option)
	{
		FString Target;
		if (FParse::Value(FCommandLine::Get(), Option, Target)
			&& !FPaths::IsRelative(Target) && FPaths::GetExtension(Target).Equals(TEXT("png"), ESearchCase::IgnoreCase))
		{
			FPaths::NormalizeFilename(Target);
			return Target;
		}
		return FString();
	}

	bool TraceShooterViews()
	{
		static const bool bTrace = []
		{
			int32 Flag = 0;
			return FParse::Value(FCommandLine::Get(), TEXT("ws2shootertrace="), Flag) && Flag > 0;
		}();
		return bTrace;
	}

	const TCHAR* CueRole(ENetMode Mode)
	{
		return Mode == NM_Client ? TEXT("CLIENT") : Mode == NM_ListenServer ? TEXT("HOST") : TEXT("SOLO");
	}

	bool IsWorldPointInView(const APlayerController* Controller, const FVector& Position, double Margin = 0.0)
	{
		if (!Controller || !Controller->IsLocalController())
		{
			return false;
		}
		int32 Width = 0;
		int32 Height = 0;
		FVector2D Screen;
		Controller->GetViewportSize(Width, Height);
		return Width > 0 && Height > 0 && Controller->ProjectWorldLocationToScreen(Position, Screen)
			&& Screen.X >= Margin && Screen.X < Width - Margin && Screen.Y >= Margin && Screen.Y < Height - Margin;
	}

	bool IsCueInView(const APlayerController* Controller, const FVector2D& Center)
	{
		return IsWorldPointInView(Controller, FVector(Center, GroundZ));
	}

	UInstancedStaticMeshComponent* CreateCueMesh(AActor& Owner, USceneComponent* Root,
		UStaticMesh* Cube, UMaterialInterface* Material, const TCHAR* Name, const FLinearColor& Color)
	{
		UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(&Owner, Name);
		Mesh->SetupAttachment(Root);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(Cube);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
		UMaterialInstanceDynamic* Tint = UMaterialInstanceDynamic::Create(Material, Mesh);
		Tint->SetVectorParameterValue(TEXT("Color"), Color);
		Mesh->SetMaterial(0, Tint);
		Owner.AddInstanceComponent(Mesh);
		Mesh->RegisterComponent();
		return Mesh;
	}

	void UpdateCueInstances(UInstancedStaticMeshComponent& Mesh, const TArray<FTransform>& Transforms)
	{
		const int32 Existing = Mesh.GetInstanceCount();
		if (Existing != Transforms.Num())
		{
			if (Existing > 0)
			{
				Mesh.ClearInstances();
			}
			if (!Transforms.IsEmpty())
			{
				Mesh.AddInstances(Transforms, false, false, false);
			}
		}
		else if (Existing > 0)
		{
			Mesh.BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
		}
	}
}

void AWS2Crowd::InitMeleeCueMeshes()
{
	if (GetNetMode() == NM_DedicatedServer || !MeleeCueMeshes.IsEmpty())
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
	if (!Cube || !Material)
	{
		return;
	}

	const TCHAR* Names[] = { TEXT("MeleeCueOutline"), TEXT("RunnerMeleeCue"), TEXT("WalkerMeleeCue") };
	const bool bLegacy = UseLegacyMeleeOutline();
	const FLinearColor Colors[] = {
		bLegacy ? FLinearColor(0.032f, 0.010f, 0.028f) : FLinearColor(0.018f, 0.012f, 0.024f),
		bLegacy ? FLinearColor(0.94f, 0.25f, 0.52f) : FLinearColor(1.0f, 0.30f, 0.19f),
		bLegacy ? FLinearColor(0.66f, 0.46f, 0.96f) : FLinearColor(0.64f, 0.51f, 1.0f)
	};
	for (int32 Layer = 0; Layer < UE_ARRAY_COUNT(Colors); ++Layer)
	{
		MeleeCueMeshes.Add(CreateCueMesh(*this, Root, Cube, Material, Names[Layer], Colors[Layer]));
	}
}

void AWS2Crowd::RenderMeleeCues(TConstArrayView<FWS2MeleeCue> Cues)
{
	if (MeleeCueMeshes.Num() != 3)
	{
		return;
	}

	TArray<FTransform> CueTransforms[3];
	if (!Cues.IsEmpty())
	{
		for (TArray<FTransform>& Layer : CueTransforms)
		{
			Layer.Reserve(Cues.Num() * (2 * (MeleeCapSegments + 1) + 2));
		}
	}
	const AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>();
	const FVector2D Extent = Arena ? Arena->GetExtent()
		: State && State->bRunStarted ? State->ArenaExtent : FVector2D::ZeroVector;
	const bool bCanPlace = Extent.X > 0.0 && Extent.Y > 0.0;
	const double Now = HasAuthority() ? GetWorld()->GetTimeSeconds()
		: State ? State->GetServerWorldTimeSeconds() : 0.0;
	const FVector2D Offset = Extent * 0.5;
	const FMeleeCueProjection Projection{ Cues.IsEmpty() ? FVector::ZeroVector : GetCueProjectionOrigin() };
	const bool bLegacy = UseLegacyMeleeOutline();
	const double FaceZ = !bLegacy && Projection.Camera.Z > ReadableMeleeFaceZ + 16.0
		? ReadableMeleeFaceZ : AlertFaceZ;
	const bool bTrace = TraceMeleeViews();
	static const bool bOutlineProof = FParse::Param(FCommandLine::Get(), TEXT("ws2meleeoutlineproof"));
	const FString& DenseShotPrefix = MeleeDenseShotPrefix();
	static uint8 DenseShotsTaken = 0;
	const bool bCanTakeDenseShot = DenseShotsTaken != 3 && !DenseShotPrefix.IsEmpty() && HasAuthority()
		&& GetAliveCount() >= 225 && !FScreenshotRequest::IsScreenshotRequested();
	const APlayerController* Controller = bTrace || bCanTakeDenseShot || bOutlineProof
		? GetWorld()->GetFirstPlayerController() : nullptr;
	const FWS2MeleeCue* DenseShotCue = nullptr;
	if (bTrace)
	{
		for (auto It = TracedMeleeCueSerials.CreateIterator(); It; ++It)
		{
			const int32 Serial = *It;
			if (!Algo::AnyOf(Cues, [Serial](const FWS2MeleeCue& Cue) { return Cue.Serial == Serial; }))
			{
				It.RemoveCurrent();
			}
		}
	}

	for (const FWS2MeleeCue& Cue : Cues)
	{
		const bool bRunner = Cue.Kind == EWS2MeleeKind::Runner;
		const double Duration = Cue.ResolveAt - Cue.StartedAt;
		const double Remaining = Cue.ResolveAt - Now;
		if (!bCanPlace || Cue.Serial <= 0 || Cue.HalfWidth <= 0.f || Duration <= 0.0 || Remaining <= 0.0
			|| (!bRunner && Cue.Kind != EWS2MeleeKind::Walker))
		{
			continue;
		}

		const FVector2D Start = Cue.Start - Offset;
		const FVector2D End = Cue.End - Offset;
		const double Progress = 1.0 - FMath::Clamp(Remaining / Duration, 0.0, 1.0);
		const double Stroke = bLegacy ? FMath::Lerp(3.2, 5.3, Progress * Progress)
			: FMath::Lerp(5.8, 7.4, Progress * Progress);
		const double BorderWidth = Stroke + (bLegacy ? 4.0 : 4.8);
		TArray<FTransform>& Tint = CueTransforms[bRunner ? 1 : 2];
		FMeleeOutline Outline;
		BuildMeleeCapsule(Start, End, Cue.HalfWidth, Outline);
		for (int32 Index = 0; Index < Outline.Num(); ++Index)
		{
			const FVector2D& From = Outline[Index];
			const FVector2D& To = Outline[(Index + 1) % Outline.Num()];
			Projection.AddBar(CueTransforms[0], From, To, BorderWidth, FaceZ - 2.0);
			Projection.AddBar(Tint, From, To, Stroke, FaceZ);
		}

		const FVector2D Move = End - Start;
		const FVector2D Forward = Move.GetSafeNormal();
		const FVector2D Across(-Forward.Y, Forward.X);
		const FVector2D Mark = Start + Move * FMath::Lerp(0.25, 0.9, Progress);
		const FVector2D Wing = Across * (Cue.HalfWidth * 0.48);
		const auto AddTell = [&](const FVector2D& From, const FVector2D& To, double Width)
		{
			if (!bLegacy)
			{
				Projection.AddBar(CueTransforms[0], From, To, Width + 3.2, FaceZ - 2.0);
			}
			Projection.AddBar(Tint, From, To, Width, FaceZ);
		};
		if (bRunner)
		{
			const FVector2D Tip = Mark + Forward * (Cue.HalfWidth * 0.38);
			AddTell(Mark + Wing, Tip, Stroke * 0.8);
			AddTell(Mark - Wing, Tip, Stroke * 0.8);
		}
		else
		{
			const FVector2D Rear = Mark - Forward * (Cue.HalfWidth * (bLegacy ? 0.22 : 0.27));
			AddTell(Mark - Wing, Mark + Wing, Stroke * 0.75);
			AddTell(Rear - Wing, Rear + Wing, Stroke * 0.75);
		}

		if (bOutlineProof && Controller && (Cue.Serial == 1001 || Cue.Serial == 1002))
		{
			FString Samples;
			for (const FVector2D& Point : Outline)
			{
				FVector2D Screen;
				if (Controller->ProjectWorldLocationToScreen(FVector(Point, GroundZ), Screen))
				{
					Samples.Appendf(TEXT("%s%.2f,%.2f"), Samples.IsEmpty() ? TEXT("") : TEXT(";"),
						Screen.X, Screen.Y);
				}
			}
			WS2PackageTrace::Write(FString::Printf(
				TEXT("MELEE OUTLINE PROOF kind=%s serial=%d start=%.2f,%.2f end=%.2f,%.2f radius=%.2f duration=%.3f progress=%.3f face=%.1f stroke=%.3f samples=%s"),
				bRunner ? TEXT("runner") : TEXT("walker"), Cue.Serial, Cue.Start.X, Cue.Start.Y, Cue.End.X, Cue.End.Y,
				Cue.HalfWidth, Duration, Progress, FaceZ, Stroke, *Samples));
		}

		const bool bWantTrace = bTrace && !TracedMeleeCueSerials.Contains(Cue.Serial);
		const uint8 KindBit = bRunner ? 1 : 2;
		const bool bWantDenseShot = bCanTakeDenseShot && !DenseShotCue && (DenseShotsTaken & KindBit) == 0;
		if ((bWantTrace || bWantDenseShot) && IsCueInView(Controller, (Start + End) * 0.5))
		{
			if (bWantDenseShot)
			{
				DenseShotCue = &Cue;
			}
			if (bWantTrace)
			{
				TracedMeleeCueSerials.Add(Cue.Serial);
				WS2PackageTrace::Write(FString::Printf(
					TEXT("MELEE VIEW role=%s serial=%d kind=%s start=%.2f,%.2f end=%.2f,%.2f width=%.2f ready=%.3f remaining=%.3f"),
					CueRole(GetNetMode()), Cue.Serial, bRunner ? TEXT("runner") : TEXT("walker"), Cue.Start.X, Cue.Start.Y,
					Cue.End.X, Cue.End.Y, Cue.HalfWidth, Cue.ResolveAt, Remaining));
			}
		}
	}

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(CueTransforms); ++Index)
	{
		UpdateCueInstances(*MeleeCueMeshes[Index], CueTransforms[Index]);
	}
	if (DenseShotCue && !FScreenshotRequest::IsScreenshotRequested())
	{
		const bool bRunner = DenseShotCue->Kind == EWS2MeleeKind::Runner;
		const TCHAR* Kind = bRunner ? TEXT("runner") : TEXT("walker");
		const FString Path = FString::Printf(TEXT("%s_%s.png"), *DenseShotPrefix, Kind);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
		FScreenshotRequest::RequestScreenshot(Path, true, false);
		DenseShotsTaken |= bRunner ? 1 : 2;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("MELEE DENSE SHOT role=%s serial=%d kind=%s alive=%d screenshot=%s"),
			CueRole(GetNetMode()), DenseShotCue->Serial, Kind, GetAliveCount(), *Path));
	}
}

void AWS2Crowd::InitShooterCueMeshes()
{
	if (GetNetMode() == NM_DedicatedServer || !ShooterCueMeshes.IsEmpty())
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
	if (!Cube || !Material)
	{
		return;
	}

	ShooterCueMeshes.Add(CreateCueMesh(*this, Root, Cube, Material, TEXT("ShooterCueOutline"),
		FLinearColor(0.043f, 0.020f, 0.010f)));
	ShooterCueMeshes.Add(CreateCueMesh(*this, Root, Cube, Material, TEXT("ShooterCueAmber"),
		FLinearColor(1.0f, 0.60f, 0.12f)));
	ShooterCueMeshes.Add(CreateCueMesh(*this, Root, Cube, Material, TEXT("SpitterCueLime"),
		FLinearColor(0.78f, 0.98f, 0.43f)));
}

void AWS2Crowd::RenderShooterCues(TConstArrayView<FWS2ShooterCue> Cues)
{
	if (ShooterCueMeshes.Num() != 3)
	{
		return;
	}

	TArray<FTransform> Outline;
	TArray<FTransform> Amber;
	TArray<FTransform> Lime;
	Outline.Reserve(Cues.Num() * 42);
	const int32 SpitterCount = static_cast<int32>(Algo::CountIf(Cues, [](const FWS2ShooterCue& Cue) { return Cue.bSpitter; }));
	Amber.Reserve((Cues.Num() - SpitterCount) * 42);
	Lime.Reserve(SpitterCount * 42);
	const AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>();
	const FVector2D Extent = Arena ? Arena->GetExtent()
		: State && State->bRunStarted ? State->ArenaExtent : FVector2D::ZeroVector;
	const bool bCombatView = HasAuthority() || (State && State->bRunStarted && State->bWaveActive &&
		!State->bShopOpen && State->Outcome == EWS2RunOutcome::InProgress);
	const bool bCanPlace = bCombatView && Extent.X > 0.0 && Extent.Y > 0.0;
	const double Now = HasAuthority() ? GetWorld()->GetTimeSeconds()
		: State ? State->GetServerWorldTimeSeconds() : 0.0;
	const FVector2D Offset = Extent * 0.5;
	const FMeleeCueProjection Projection{ Cues.IsEmpty() ? FVector::ZeroVector : GetCueProjectionOrigin() };
	const bool bTrace = TraceShooterViews();
	static const bool bTraceSpitter = [] {
		int32 Flag = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2spittertrace="), Flag) && Flag > 0;
	}();
	static const FString CapturePath = ReadCueScreenshotPath(TEXT("ws2shooterdenseshot="));
	static const FString SpitterCapturePath = ReadCueScreenshotPath(TEXT("ws2spittershot="));
	const bool bCanCapture = !bShooterCaptureTaken && !CapturePath.IsEmpty() && HasAuthority()
		&& GetAliveCount() >= 225 && !FScreenshotRequest::IsScreenshotRequested();
	const bool bCanCaptureSpitter = !bSpitterCaptureTaken && !SpitterCapturePath.IsEmpty()
		&& !FScreenshotRequest::IsScreenshotRequested();
	const APlayerController* Controller = bTrace || bTraceSpitter || bCanCapture || bCanCaptureSpitter
		? GetWorld()->GetFirstPlayerController() : nullptr;
	const FWS2ShooterCue* CaptureCue = nullptr;
	const FWS2ShooterCue* SpitterCaptureCue = nullptr;
	if (bTrace || bTraceSpitter)
	{
		for (auto It = TracedShooterCueSerials.CreateIterator(); It; ++It)
		{
			const int32 Serial = *It;
			if (!Algo::AnyOf(Cues, [Serial](const FWS2ShooterCue& Cue) { return Cue.Serial == Serial; }))
			{
				It.RemoveCurrent();
			}
		}
	}

	for (const FWS2ShooterCue& Cue : Cues)
	{
		const double Duration = Cue.FireAt - Cue.StartedAt;
		const double Remaining = Cue.FireAt - Now;
		if (!bCanPlace || Cue.Serial <= 0 || !(Duration > 0.0 && Remaining > 0.0))
		{
			continue;
		}
		const FVector2D Start = Cue.Start - Offset;
		const FVector2D End = Cue.End - Offset;
		const double Progress = 1.0 - FMath::Clamp(Remaining / Duration, 0.0, 1.0);
		if (!BuildShooterLane(Projection, Start, End, Progress, Outline, Cue.bSpitter ? Lime : Amber))
		{
			continue;
		}

		const bool bWantTrace = (bTrace || (Cue.bSpitter && bTraceSpitter)) && !TracedShooterCueSerials.Contains(Cue.Serial);
		const bool bWantCapture = Cue.bSpitter ? bCanCaptureSpitter && !SpitterCaptureCue : bCanCapture && !CaptureCue;
		if ((bWantTrace || bWantCapture) && IsCueInView(Controller, (Start + End) * 0.5))
		{
			if (bWantCapture)
			{
				(Cue.bSpitter ? SpitterCaptureCue : CaptureCue) = &Cue;
			}
			if (bWantTrace)
			{
				TracedShooterCueSerials.Add(Cue.Serial);
				WS2PackageTrace::Write(FString::Printf(
					TEXT("%s VIEW role=%s serial=%d start=%.2f,%.2f end=%.2f,%.2f fire=%.3f remaining=%.3f"),
					Cue.bSpitter ? TEXT("SPITTER") : TEXT("SHOOTER"), CueRole(GetNetMode()), Cue.Serial,
					Cue.Start.X, Cue.Start.Y, Cue.End.X, Cue.End.Y, Cue.FireAt, Remaining));
			}
		}
	}

	UpdateCueInstances(*ShooterCueMeshes[0], Outline);
	UpdateCueInstances(*ShooterCueMeshes[1], Amber);
	UpdateCueInstances(*ShooterCueMeshes[2], Lime);
	if (CaptureCue && !FScreenshotRequest::IsScreenshotRequested())
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(CapturePath), true);
		FScreenshotRequest::RequestScreenshot(CapturePath, true, false);
		bShooterCaptureTaken = true;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("SHOOTER DENSE SHOT role=%s serial=%d alive=%d screenshot=%s"),
			CueRole(GetNetMode()), CaptureCue->Serial, GetAliveCount(), *CapturePath));
	}
	else if (SpitterCaptureCue && !FScreenshotRequest::IsScreenshotRequested())
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(SpitterCapturePath), true);
		FScreenshotRequest::RequestScreenshot(SpitterCapturePath, true, false);
		bSpitterCaptureTaken = true;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("SPITTER SHOT role=%s serial=%d remaining=%.3f alive=%d screenshot=%s"),
			CueRole(GetNetMode()), SpitterCaptureCue->Serial, SpitterCaptureCue->FireAt - Now,
			GetAliveCount(), *SpitterCapturePath));
	}
}

void AWS2Crowd::InitMortarCueMeshes()
{
	if (GetNetMode() == NM_DedicatedServer || !MortarCueMeshes.IsEmpty())
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
	if (!Cube || !Material)
	{
		return;
	}

	UStaticMesh* ShellMesh = Sphere ? Sphere : Cube;
	MortarCueMeshes.Add(CreateCueMesh(*this, Root, Cube, Material, TEXT("MortarCircleOutline"),
		FLinearColor(0.058f, 0.020f, 0.013f)));
	MortarCueMeshes.Add(CreateCueMesh(*this, Root, Cube, Material, TEXT("MortarCircle"),
		FLinearColor(0.97f, 0.29f, 0.15f)));
	MortarCueMeshes.Add(CreateCueMesh(*this, Root, Cube, Material, TEXT("MortarFuse"),
		FLinearColor(1.0f, 0.73f, 0.40f)));
	MortarCueMeshes.Add(CreateCueMesh(*this, Root, ShellMesh, Material, TEXT("MortarShell"),
		FLinearColor(1.0f, 0.89f, 0.70f)));
	MortarCueMeshes.Add(CreateCueMesh(*this, Root, ShellMesh, Material, TEXT("MortarShellTrail"),
		FLinearColor(0.97f, 0.41f, 0.17f)));
}

void AWS2Crowd::RenderMortarCues(TConstArrayView<FWS2MortarCue> Cues)
{
	if (MortarCueMeshes.Num() != 5)
	{
		return;
	}
	TArray<FTransform> Outline;
	TArray<FTransform> Ring;
	TArray<FTransform> Fuse;
	TArray<FTransform> Shells;
	TArray<FTransform> Trail;
	Outline.Reserve(Cues.Num() * MortarCircleSegments);
	Ring.Reserve(Cues.Num() * MortarCircleSegments);
	Fuse.Reserve(Cues.Num() * MortarCircleSegments);
	Shells.Reserve(Cues.Num());
	Trail.Reserve(Cues.Num() * 3);

	const AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>();
	const FVector2D Extent = Arena ? Arena->GetExtent()
		: State && State->bRunStarted ? State->ArenaExtent : FVector2D::ZeroVector;
	const bool bCombatView = HasAuthority() || (State && State->bRunStarted && State->bWaveActive &&
		!State->bShopOpen && State->Outcome == EWS2RunOutcome::InProgress);
	const bool bCanPlace = bCombatView && Extent.X > 0.0 && Extent.Y > 0.0;
	const FVector2D Offset = Extent * 0.5;
	const double Now = HasAuthority() ? GetWorld()->GetTimeSeconds()
		: State ? State->GetServerWorldTimeSeconds() : 0.0;
	const FMeleeCueProjection Projection{ Cues.IsEmpty() ? FVector::ZeroVector : GetCueProjectionOrigin() };
	static const bool bTrace = [] {
		int32 Flag = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2mortartrace="), Flag) && Flag > 0;
	}();
	static const FString CapturePath = ReadCueScreenshotPath(TEXT("ws2mortarshot="));
	const bool bCanCapture = !bMortarCaptureTaken && !CapturePath.IsEmpty() && !FScreenshotRequest::IsScreenshotRequested();
	const APlayerController* Controller = bTrace || bCanCapture ? GetWorld()->GetFirstPlayerController() : nullptr;
	const FWS2MortarCue* CaptureCue = nullptr;
	double CaptureAltitude = 0.0;
	for (auto It = TracedMortarCueSerials.CreateIterator(); It; ++It)
	{
		const int32 Serial = *It;
		if (!Algo::AnyOf(Cues, [Serial](const FWS2MortarCue& Cue) { return Cue.Serial == Serial; }))
		{
			It.RemoveCurrent();
		}
	}

	for (const FWS2MortarCue& Cue : Cues)
	{
		const double Flight = Cue.ImpactAt - Cue.LaunchAt;
		const double Duration = Cue.ImpactAt - Cue.StartedAt;
		const double Remaining = Cue.ImpactAt - Now;
		if (!bCanPlace || Cue.Serial <= 0 || !FMath::IsFinite(Cue.Radius) || Cue.Radius <= 0.f || !FMath::IsFinite(Cue.ImpactAt)
			|| Cue.Start.ContainsNaN() || Cue.Target.ContainsNaN() || !(Flight > 0.0 && Duration > 0.0)
			|| Now < Cue.StartedAt || (Cue.bImpacted ? Remaining <= -MortarImpactFlashSeconds : Remaining <= 0.0))
		{
			continue;
		}

		const FVector2D Center = Cue.Target - Offset;
		const double Flash = Cue.bImpacted
			? FMath::Clamp(1.0 + Remaining / MortarImpactFlashSeconds, 0.0, 1.0) : 0.0;
		const double Stroke = 4.0 + Flash * 4.0;
		const auto RingPoint = [Center](double Radius, double Segment)
		{
			const double Angle = (2.0 * UE_PI * Segment / MortarCircleSegments) - UE_PI * 0.5;
			return Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
		};
		const double FuseSegments = MortarCircleSegments * FMath::Clamp(Remaining / Duration, 0.0, 1.0);
		for (int32 Segment = 0; Segment < MortarCircleSegments; ++Segment)
		{
			const FVector2D From = RingPoint(Cue.Radius, Segment);
			const FVector2D To = RingPoint(Cue.Radius, Segment + 1);
			Projection.AddBar(Outline, From, To, Stroke + 3.2, MortarAlertFaceZ - 2.0);
			Projection.AddBar(Ring, From, To, Stroke, MortarAlertFaceZ);
			if (Segment < FuseSegments)
			{
				const double FuseRadius = Cue.Radius * 0.83;
				Projection.AddBar(Fuse, RingPoint(FuseRadius, Segment),
					RingPoint(FuseRadius, FMath::Min(static_cast<double>(Segment + 1), FuseSegments)),
					2.2, MortarAlertFaceZ);
			}
		}
		if (Cue.bImpacted)
		{
			for (int32 Cardinal = 0; Cardinal < 4; ++Cardinal)
			{
				const double Segment = Cardinal * MortarCircleSegments / 4.0;
				Projection.AddBar(Fuse, RingPoint(Cue.Radius * 0.91, Segment),
					RingPoint(Cue.Radius * (1.0 + Flash * 0.22), Segment), 2.0 + 2.0 * Flash, MortarAlertFaceZ + 0.5);
			}
			continue;
		}

		const bool bWantTrace = bTrace && !TracedMortarCueSerials.Contains(Cue.Serial);
		const bool bCenterVisible = (bWantTrace || (bCanCapture && !CaptureCue)) && IsCueInView(Controller, Center);
		if (bWantTrace && bCenterVisible)
		{
			TracedMortarCueSerials.Add(Cue.Serial);
			WS2PackageTrace::Write(FString::Printf(
				TEXT("MORTAR VIEW role=%s serial=%d x=%.2f y=%.2f radius=%.2f launch=%.3f impact=%.3f remaining=%.3f"),
				CueRole(GetNetMode()), Cue.Serial, Cue.Target.X, Cue.Target.Y, Cue.Radius, Cue.LaunchAt, Cue.ImpactAt, Remaining));
		}
		if (!Cue.bLaunched || Now < Cue.LaunchAt)
		{
			continue;
		}

		const double Progress = FMath::Clamp((Now - Cue.LaunchAt) / Flight, 0.0, 1.0);
		const FVector2D Start = Cue.Start - Offset;
		const FVector Shell = MortarShellPosition(Start, Center, Progress);
		const FVector Tangent = MortarShellPosition(Start, Center, FMath::Min(Progress + 0.015, 1.0))
			- MortarShellPosition(Start, Center, FMath::Max(Progress - 0.015, 0.0));
		Shells.Emplace(Tangent.Rotation(), Shell, FVector(0.23, 0.105, 0.105));
		for (int32 Index = 1; Index <= 3; ++Index)
		{
			const double Sample = Progress - Index * 0.026;
			if (Sample >= 0.0)
			{
				Trail.Emplace(FRotator::ZeroRotator, MortarShellPosition(Start, Center, Sample),
					FVector(0.102 - Index * 0.020));
			}
		}

		if (bCanCapture && !CaptureCue && bCenterVisible && Progress >= 0.24 && Progress <= 0.78
			&& IsWorldPointInView(Controller, Shell, 12.0))
		{
			CaptureCue = &Cue;
			CaptureAltitude = Shell.Z;
		}
	}

	UpdateCueInstances(*MortarCueMeshes[0], Outline);
	UpdateCueInstances(*MortarCueMeshes[1], Ring);
	UpdateCueInstances(*MortarCueMeshes[2], Fuse);
	UpdateCueInstances(*MortarCueMeshes[3], Shells);
	UpdateCueInstances(*MortarCueMeshes[4], Trail);
	if (CaptureCue && !FScreenshotRequest::IsScreenshotRequested())
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(CapturePath), true);
		FScreenshotRequest::RequestScreenshot(CapturePath, true, false);
		bMortarCaptureTaken = true;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("MORTAR FLIGHT SHOT role=%s serial=%d x=%.2f y=%.2f radius=%.2f launch=%.3f impact=%.3f altitude=%.1f screenshot=%s"),
			CueRole(GetNetMode()), CaptureCue->Serial, CaptureCue->Target.X, CaptureCue->Target.Y, CaptureCue->Radius,
			CaptureCue->LaunchAt, CaptureCue->ImpactAt, CaptureAltitude, *CapturePath));
	}
}
