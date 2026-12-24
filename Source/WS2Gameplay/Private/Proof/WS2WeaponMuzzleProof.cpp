#include "WS2WeaponMuzzleProof.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"
#include "WS2WeaponVisualProfile.h"
#include "WS2WeaponVisualTypes.h"

namespace
{
	const TCHAR* const MuzzleProofRingLoadout[6] = {
		TEXT("loeschwasser"), TEXT("loeschwasser"), TEXT("pistol"), TEXT("shotgun"), TEXT("sniper"), TEXT("chaingun")
	};
	const TCHAR* const MuzzleProofChainIds[3] = {
		TEXT("blitzableiter"), TEXT("tesla"), TEXT("leg_neroberg")
	};

	struct FMuzzleProofFusedRecipe
	{
		const TCHAR* Recipe;
		const TCHAR* Base;
		const TCHAR* DonorA;
		const TCHAR* DonorB;
		EWS2WeaponStyle Style;
	};
	// Mirrors Content/Data/fusion_recipes.json; each fused mesh has its own
	// imported barrel tip, so all five recipes need their own muzzle check.
	const FMuzzleProofFusedRecipe MuzzleProofFused[] = {
		{TEXT("dart_thermoschock"), TEXT("dart"), TEXT("flamer"), TEXT("frost"), EWS2WeaponStyle::Ember},
		{TEXT("dart_glut"), TEXT("dart"), TEXT("flamer"), nullptr, EWS2WeaponStyle::Ember},
		{TEXT("dart_frost"), TEXT("dart"), TEXT("frost"), nullptr, EWS2WeaponStyle::Frost},
		{TEXT("wasser_tesla"), TEXT("loeschwasser"), TEXT("tesla"), nullptr, EWS2WeaponStyle::Storm},
		{TEXT("schrot_frost"), TEXT("shotgun"), TEXT("frost"), nullptr, EWS2WeaponStyle::Frost},
	};

	FVector MuzzleProofFxWorld(const FWS2WeaponFx& Fx)
	{
		return FVector(Fx.Start.X, Fx.Start.Y, Fx.StartHeight);
	}

	struct FMuzzleProofMeshTip
	{
		bool bValid = false;
		bool bForward = false;
		FVector LocalMuzzle = FVector::ZeroVector;
		FVector TipWorld = FVector::ZeroVector;
		FVector MuzzleWorld = FVector::ZeroVector;
		FVector BoxMin = FVector::ZeroVector;
		FVector BoxMax = FVector::ZeroVector;
		float AxisError = 0.f;
	};

	FMuzzleProofMeshTip MuzzleProofMeasureTip(const UStaticMeshComponent* Comp, const FString& Id, EWS2WeaponStyle Style)
	{
		FMuzzleProofMeshTip Out;
		const UStaticMesh* Mesh = Comp ? Comp->GetStaticMesh() : nullptr;
		if (!Comp || !Mesh)
		{
			return Out;
		}
		const FBox Box = Mesh->GetBoundingBox();
		if (!Box.IsValid)
		{
			return Out;
		}
		const FVector Size = Box.GetSize();
		int32 Axis = 0;
		if (Size.Y > Size[Axis]) Axis = 1;
		if (Size.Z > Size[Axis]) Axis = 2;
		Out.bForward = Axis == 0;
		Out.LocalMuzzle = WS2WeaponVisual::MuzzleLocal(Id, Style);
		Out.BoxMin = Box.Min;
		Out.BoxMax = Box.Max;
		// The model's front end at barrel height: furthest mesh point forward.
		FVector TipLocal = Out.LocalMuzzle;
		TipLocal[Axis] = Box.Max[Axis];
		const FTransform Transform = Comp->GetComponentTransform();
		Out.TipWorld = Transform.TransformPosition(TipLocal);
		Out.MuzzleWorld = Transform.TransformPosition(Out.LocalMuzzle);
		Out.AxisError = static_cast<float>(Out.LocalMuzzle[Axis] - Box.Max[Axis]);
		Out.bValid = true;
		return Out;
	}

	TOptional<FVector> MuzzleProofBoxTip(const UStaticMeshComponent* Comp)
	{
		const UStaticMesh* Mesh = Comp ? Comp->GetStaticMesh() : nullptr;
		if (!Mesh)
		{
			return {};
		}
		const FBox Box = Mesh->GetBoundingBox();
		if (!Box.IsValid)
		{
			return {};
		}
		const FVector Size = Box.GetSize();
		int32 Axis = 0;
		if (Size.Y > Size[Axis]) Axis = 1;
		if (Size.Z > Size[Axis]) Axis = 2;
		FVector Local = FVector::ZeroVector;
		Local[Axis] = Box.Max[Axis];
		return Comp->GetComponentTransform().TransformPosition(Local);
	}

	FString MuzzleProofKindName(EWS2WeaponFxKind Kind)
	{
		const UEnum* Enum = StaticEnum<EWS2WeaponFxKind>();
		return Enum ? Enum->GetNameStringByValue(static_cast<int64>(Kind)) : FString(TEXT("?"));
	}
}

void FWS2WeaponMuzzleProof::LogLine(const FString& Line)
{
	LogLines.Add(Line);
	WS2PackageTrace::Write(Line);
	if (!LogFile.IsEmpty())
	{
		FFileHelper::SaveStringArrayToFile(LogLines, *LogFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
}

bool FWS2WeaponMuzzleProof::ShotSettled(float RealTime, float TimeoutSeconds)
{
	if (PendingShot.IsEmpty())
	{
		return true;
	}
	if (!FScreenshotRequest::IsScreenshotRequested() && IFileManager::Get().FileExists(*PendingShot)
		&& IFileManager::Get().FileSize(*PendingShot) > 0)
	{
		++ShotsVerified;
		PendingShot.Reset();
		ShotDeadline = -1.f;
		return true;
	}
	if (ShotDeadline < 0.f)
	{
		ShotDeadline = RealTime + TimeoutSeconds;
	}
	if (RealTime >= ShotDeadline)
	{
		LogLine(FString::Printf(TEXT("MUZZLE PROOF SHOT missing=%s real=%.3f"), *PendingShot, RealTime));
		PendingShot.Reset();
		ShotDeadline = -1.f;
		return true;
	}
	return false;
}

void FWS2WeaponMuzzleProof::RequestShot(const FString& Name)
{
	if (ShotDir.IsEmpty())
	{
		return;
	}
	const FString Path = FPaths::Combine(ShotDir, Name + TEXT(".png"));
	IFileManager::Get().MakeDirectory(*ShotDir, true);
	if (IFileManager::Get().FileExists(*Path))
	{
		IFileManager::Get().Delete(*Path);
	}
	FScreenshotRequest::RequestScreenshot(Path, false, false);
	PendingShot = Path;
	ShotDeadline = -1.f;
	++ShotsRequested;
	LogLine(FString::Printf(TEXT("MUZZLE PROOF SHOT name=%s requested=%d"), *Name, FScreenshotRequest::IsScreenshotRequested() ? 1 : 0));
}

void FWS2WeaponMuzzleProof::SyncCloseUp(AWS2GameMode& GameMode, const FVector& Focus, const FVector& Offset)
{
	UWorld* World = GameMode.GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}
	// The player controller restores the arena camera in its own tick. Pause
	// that tick for the proof so the inspection camera stays active.
	if (!bPcTickPaused)
	{
		bPcTickPaused = true;
		bPcTickWasEnabled = PC->IsActorTickEnabled();
		PC->SetActorTickEnabled(false);
	}
	if (!CloseUp.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		CloseUp = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
		if (CloseUp.IsValid() && CloseUp->GetCameraComponent())
		{
			CloseUp->GetCameraComponent()->SetFieldOfView(42.f);
		}
	}
	if (!CloseUp.IsValid())
	{
		return;
	}
	const FVector Location = Focus + Offset;
	CloseUp->SetActorLocationAndRotation(Location, (Focus - Location).Rotation());
	if (PC->GetViewTarget() != CloseUp.Get())
	{
		PC->SetViewTarget(CloseUp.Get());
	}
}

void FWS2WeaponMuzzleProof::RestoreView(AWS2GameMode& GameMode)
{
	UWorld* World = GameMode.GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (PC)
	{
		if (GameMode.GetArenaCamera())
		{
			PC->SetViewTarget(GameMode.GetArenaCamera());
		}
		if (bPcTickPaused)
		{
			PC->SetActorTickEnabled(bPcTickWasEnabled);
			bPcTickPaused = false;
		}
	}
}

bool FWS2WeaponMuzzleProof::AdvanceWeapon(AWS2GameMode& GameMode)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
	if (!Pawn || !Pawn->Weapons.IsValidIndex(0) || !Pawn->Weapons[0])
	{
		return false;
	}
	while (++WeaponCursor < Db.Weapons.Num())
	{
		const WS2::FWeaponDef& Def = Db.Weapons[WeaponCursor];
		if (Def.Tiers.IsEmpty())
		{
			continue;
		}
		UWS2WeaponComponent* Slot = Pawn->Weapons[0];
		// The previous weapon leaves its slot: its living stream cannot follow it.
		if (AWS2Crowd* Crowd = GameMode.GetCrowd())
		{
			Crowd->ActiveWeaponFx.RemoveAll([Pawn](const FWS2WeaponFx& Fx)
			{
				return Fx.WaterHoseSeconds > 0.f && Fx.WaterHoseOwner == Pawn;
			});
		}
		Slot->SetAutoFireEnabled(false);
		Slot->SetWeapon(Def.Id, 0);
		Slot->SetAutoFireEnabled(false);
		// A proof switch is a real loadout change: clear the previous shot so
		// the held model is not hidden by the old dart/crate release window.
		Pawn->WeaponFireView.WeaponId = FName(*Def.Id);
		Pawn->WeaponFireView.WeaponSlot = 0;
		Pawn->WeaponFireView.FiredAt = -1.f;
		Pawn->WeaponFireView.bDartWindup = false;
		Pawn->RefreshWeaponLoadout();
		Pawn->UpdateWeaponPresentation();
		return true;
	}
	return false;
}

void FWS2WeaponMuzzleProof::LogRing(AWS2GameMode& GameMode, const TCHAR* Tag)
{
	AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
	if (!Pawn)
	{
		return;
	}
	const FVector PawnLoc = Pawn->GetActorLocation();
	for (int32 S = 0; S < Pawn->CarriedWeapons.Num(); ++S)
	{
		const UStaticMeshComponent* Carry = Pawn->CarriedWeapons[S];
		const FName Id = Pawn->CarriedWeaponIds.IsValidIndex(S) ? Pawn->CarriedWeaponIds[S] : NAME_None;
		const FVector Loc = Carry ? Carry->GetComponentLocation() : FVector::ZeroVector;
		const FVector Scale = Carry ? Carry->GetComponentScale() : FVector::ZeroVector;
		const FVector Rel = Loc - PawnLoc;
		const bool bHidden = !Carry || Carry->bHiddenInGame;
		LogLine(FString::Printf(
			TEXT("MUZZLE PROOF RING tag=%s comp=CarriedWeapon%d slot=%d id=%s hidden=%d world=(%.3f,%.3f,%.3f) rel=(%.3f,%.3f,%.3f) radius=%.3f height=%.3f scale=(%.3f,%.3f,%.3f) mesh=%s"),
			Tag, S, S, *Id.ToString(), bHidden ? 1 : 0, Loc.X, Loc.Y, Loc.Z, Rel.X, Rel.Y, Rel.Z,
			FVector2D(Rel.X, Rel.Y).Size(), Rel.Z, Scale.X, Scale.Y, Scale.Z,
			Carry && Carry->GetStaticMesh() ? *Carry->GetStaticMesh()->GetPathName() : TEXT("none")));
	}
	const UStaticMeshComponent* Held = Pawn->HeldWeapon;
	const FVector Loc = Held ? Held->GetComponentLocation() : FVector::ZeroVector;
	const FVector Scale = Held ? Held->GetComponentScale() : FVector::ZeroVector;
	const FVector Rel = Loc - PawnLoc;
	LogLine(FString::Printf(
		TEXT("MUZZLE PROOF RING tag=%s comp=HeldWeapon slot=%d id=%s hidden=%d world=(%.3f,%.3f,%.3f) rel=(%.3f,%.3f,%.3f) radius=%.3f height=%.3f scale=(%.3f,%.3f,%.3f) mesh=%s presented=%s fire_slot=%d pawn_z=%.3f"),
		Tag, Pawn->ResolveWeaponSlot(Pawn->GetPresentedWeaponId(), Pawn->WeaponFireView.WeaponSlot),
		*Pawn->GetPresentedWeaponId(), Held && Held->bHiddenInGame ? 1 : 0, Loc.X, Loc.Y, Loc.Z,
		Rel.X, Rel.Y, Rel.Z, FVector2D(Rel.X, Rel.Y).Size(), Rel.Z, Scale.X, Scale.Y, Scale.Z,
		Held && Held->GetStaticMesh() ? *Held->GetStaticMesh()->GetPathName() : TEXT("none"),
		*Pawn->GetPresentedWeaponId(), Pawn->WeaponFireView.WeaponSlot, PawnLoc.Z));
}

void FWS2WeaponMuzzleProof::LogStreams(AWS2GameMode& GameMode, const TCHAR* Tag)
{
	AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
	AWS2Crowd* Crowd = GameMode.GetCrowd();
	if (!Pawn || !Crowd)
	{
		return;
	}
	int32 Count = 0;
	for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
	{
		if (Fx.WaterHoseSeconds > 0.f && Fx.WaterHoseOwner == Pawn)
		{
			++Count;
		}
	}
	LogLine(FString::Printf(TEXT("MUZZLE PROOF STREAM COUNT tag=%s count=%d total_fx=%d"), Tag, Count, Crowd->ActiveWeaponFx.Num()));
	int32 Seen = 0;
	for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
	{
		if (Fx.WaterHoseSeconds <= 0.f || Fx.WaterHoseOwner != Pawn)
		{
			continue;
		}
		++Seen;
		const FString Id = Fx.WaterHoseId.IsNone() ? FString(TEXT("loeschwasser")) : Fx.WaterHoseId.ToString();
		const TOptional<FVector> Rendered = Pawn->GetRenderedWeaponEmitter(Id, EWS2WeaponStyle::Water, Fx.WaterHoseSlot);
		const UStaticMeshComponent* Comp = Pawn->GetRenderedWeaponComponent(Id, Fx.WaterHoseSlot);
		const FMuzzleProofMeshTip Tip = MuzzleProofMeasureTip(Comp, Id, EWS2WeaponStyle::Water);
		const FVector Start = MuzzleProofFxWorld(Fx);
		FString Line = FString::Printf(
			TEXT("MUZZLE PROOF STREAM tag=%s n=%d slot=%d id=%s start=(%.3f,%.3f,%.3f) end=(%.3f,%.3f) started_at=%.3f hose_seconds=%.3f hose_sample_at=%.3f previous_start=(%.3f,%.3f) comp=%s"),
			Tag, Seen, Fx.WaterHoseSlot, *Id, Start.X, Start.Y, Start.Z, Fx.End.X, Fx.End.Y,
			Fx.StartedAt, Fx.WaterHoseSeconds, Fx.HoseSampleAt, Fx.PreviousHoseStart.X, Fx.PreviousHoseStart.Y,
			Comp ? *Comp->GetName() : TEXT("none"));
		if (Rendered.IsSet())
		{
			Line += FString::Printf(TEXT(" rendered=(%.3f,%.3f,%.3f) start_rendered_delta=%.4f"),
				Rendered->X, Rendered->Y, Rendered->Z, FVector::Dist(Start, Rendered.GetValue()));
		}
		else
		{
			Line += TEXT(" rendered=none");
		}
		if (Tip.bValid)
		{
			Line += FString::Printf(TEXT(" mesh_tip=(%.3f,%.3f,%.3f) start_tip_delta=%.4f rendered_tip_delta=%.4f local_muzzle=(%.3f,%.3f,%.3f) box_max=(%.3f,%.3f,%.3f) axis_error=%.4f"),
				Tip.TipWorld.X, Tip.TipWorld.Y, Tip.TipWorld.Z, FVector::Dist(Start, Tip.TipWorld),
				Rendered.IsSet() ? FVector::Dist(Rendered.GetValue(), Tip.TipWorld) : -1.f,
				Tip.LocalMuzzle.X, Tip.LocalMuzzle.Y, Tip.LocalMuzzle.Z,
				Tip.BoxMax.X, Tip.BoxMax.Y, Tip.BoxMax.Z, Tip.AxisError);
		}
		else
		{
			Line += TEXT(" mesh_tip=none");
		}
		LogLine(Line);
	}
}

void FWS2WeaponMuzzleProof::CaptureWeapon(AWS2GameMode& GameMode)
{
	AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
	AWS2Crowd* Crowd = GameMode.GetCrowd();
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!Pawn || !Crowd || !Db.Weapons.IsValidIndex(WeaponCursor))
	{
		return;
	}
	const WS2::FWeaponDef& Def = Db.Weapons[WeaponCursor];
	const EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(Def.Id, Def.Kind, Def.GetTier(0).Element);
	const int32 Slot = 0;
	const TOptional<FVector> Rendered = Pawn->GetRenderedWeaponEmitter(Def.Id, Style, Slot);
	const FVector Emitter = Pawn->GetWeaponEmitterWorld(Def.Id, FVector2D(1.f, 0.f), Style, Slot);
	const UStaticMeshComponent* Comp = Pawn->GetRenderedWeaponComponent(Def.Id, Slot);
	const FMuzzleProofMeshTip Tip = MuzzleProofMeasureTip(Comp, Def.Id, Style);
	UMaterialInterface* HeldMat = Pawn->HeldWeapon ? Pawn->HeldWeapon->GetMaterial(0) : nullptr;
	FLinearColor HeldColor = FLinearColor::White;
	if (UMaterialInstanceDynamic* HeldMid = Cast<UMaterialInstanceDynamic>(HeldMat))
	{
		HeldColor = HeldMid->K2_GetVectorParameterValue(TEXT("Color"));
	}
	const FWS2WeaponFx* Flash = nullptr;
	const FWS2WeaponFx* Stream = nullptr;
	const FVector PawnLoc = Pawn->GetActorLocation();
	FString Cues;
	for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
	{
		if (Fx.StartedAt < FireGameTime - 0.02f)
		{
			continue;
		}
		if (Fx.Kind == EWS2WeaponFxKind::Muzzle && Fx.Style == Style)
		{
			if (!Flash || Fx.StartedAt >= Flash->StartedAt)
			{
				Flash = &Fx;
			}
		}
		if (Fx.Kind == EWS2WeaponFxKind::Impact || Fx.Kind == EWS2WeaponFxKind::Deflect
			|| Fx.Kind == EWS2WeaponFxKind::CoverSpark || Fx.Kind == EWS2WeaponFxKind::CoverSplash)
		{
			continue;
		}
		if (Fx.WaterHoseSeconds > 0.f && Fx.WaterHoseOwner == Pawn && Fx.WaterHoseSlot == Slot)
		{
			Stream = &Fx;
		}
		const FVector CueWorld = MuzzleProofFxWorld(Fx);
		Cues += FString::Printf(TEXT("%s@(%.2f,%.2f,%.2f);"), *MuzzleProofKindName(Fx.Kind), CueWorld.X, CueWorld.Y, CueWorld.Z);
	}
	FString Line = FString::Printf(
		TEXT("MUZZLE PROOF WEAPON idx=%d id=%s kind=%s style=%d fired=%d presented=%s comp=%s hidden=%d mesh=%s held_mat=%s held_color=(%.3f,%.3f,%.3f) rendered_set=%d rendered=(%.3f,%.3f,%.3f) emitter=(%.3f,%.3f,%.3f) emitter_rendered_delta=%.4f fire_emitter=(%.3f,%.3f,%.3f) fire_rendered_delta=%.4f zero_emitter=%d local_muzzle=(%.3f,%.3f,%.3f) box_min=(%.3f,%.3f,%.3f) box_max=(%.3f,%.3f,%.3f) forward=%d axis_error=%.4f tip_world=(%.3f,%.3f,%.3f) fire_tip_delta=%.4f pawn=(%.3f,%.3f,%.3f)"),
		WeaponCursor, *Def.Id, *Def.Kind, static_cast<int32>(Style), bFiredThisWeapon ? 1 : 0,
		*Pawn->GetPresentedWeaponId(), Comp ? *Comp->GetName() : TEXT("none"), Comp ? (Comp->bHiddenInGame ? 1 : 0) : -1,
		Comp && Comp->GetStaticMesh() ? *Comp->GetStaticMesh()->GetPathName() : TEXT("none"),
		HeldMat ? *HeldMat->GetPathName() : TEXT("none"), HeldColor.R, HeldColor.G, HeldColor.B,
		Rendered.IsSet() ? 1 : 0,
		Rendered.IsSet() ? Rendered->X : 0.0, Rendered.IsSet() ? Rendered->Y : 0.0, Rendered.IsSet() ? Rendered->Z : 0.0,
		Emitter.X, Emitter.Y, Emitter.Z,
		Rendered.IsSet() ? FVector::Dist(Emitter, Rendered.GetValue()) : -1.0,
		FireEmitter.X, FireEmitter.Y, FireEmitter.Z,
		FireRendered.IsSet() ? FVector::Dist(FireEmitter, FireRendered.GetValue()) : -1.0,
		Tip.bValid && Tip.LocalMuzzle.IsNearlyZero() ? 1 : 0,
		Tip.LocalMuzzle.X, Tip.LocalMuzzle.Y, Tip.LocalMuzzle.Z,
		Tip.BoxMin.X, Tip.BoxMin.Y, Tip.BoxMin.Z,
		Tip.BoxMax.X, Tip.BoxMax.Y, Tip.BoxMax.Z,
		Tip.bForward ? 1 : 0, Tip.AxisError,
		Tip.bValid ? Tip.TipWorld.X : 0.0, Tip.bValid ? Tip.TipWorld.Y : 0.0, Tip.bValid ? Tip.TipWorld.Z : 0.0,
		Tip.bValid ? FVector::Dist(FireEmitter, Tip.TipWorld) : -1.0,
		PawnLoc.X, PawnLoc.Y, PawnLoc.Z);
	Line += FString::Printf(TEXT(" cues=%s"), Cues.IsEmpty() ? TEXT("none") : *Cues);
	if (Flash)
	{
		const FVector FlashWorld = MuzzleProofFxWorld(*Flash);
		Line += FString::Printf(TEXT(" flash=1 flash_world=(%.3f,%.3f,%.3f) flash_fire_emitter_delta=%.4f flash_live_emitter_delta=%.4f"),
			FlashWorld.X, FlashWorld.Y, FlashWorld.Z, FVector::Dist(FlashWorld, FireEmitter),
			FVector::Dist(FlashWorld, Emitter));
	}
	else
	{
		Line += TEXT(" flash=0");
	}
	if (Stream)
	{
		const FVector StreamStart = MuzzleProofFxWorld(*Stream);
		Line += FString::Printf(TEXT(" stream=1 stream_start=(%.3f,%.3f,%.3f) stream_fire_emitter_delta=%.4f stream_tip_delta=%.4f stream_slot=%d stream_started_at=%.3f"),
			StreamStart.X, StreamStart.Y, StreamStart.Z, FVector::Dist(StreamStart, FireEmitter),
			Tip.bValid ? FVector::Dist(StreamStart, Tip.TipWorld) : -1.0, Stream->WaterHoseSlot, Stream->StartedAt);
	}
	else
	{
		Line += TEXT(" stream=0");
	}
	LogLine(Line);
}

void FWS2WeaponMuzzleProof::LogChain(AWS2GameMode& GameMode, const TCHAR* Id)
{
	AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
	AWS2Crowd* Crowd = GameMode.GetCrowd();
	const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(Id);
	if (!Pawn || !Crowd || !Def)
	{
		return;
	}
	const EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(Def->Id, Def->Kind, Def->GetTier(0).Element);
	const TOptional<FVector> LiveRendered = Pawn->GetRenderedWeaponEmitter(Id, Style, 0);
	const FVector LiveEmitter = Pawn->GetWeaponEmitterWorld(Id, FVector2D(1.f, 0.f), Style, 0);
	const UStaticMeshComponent* Comp = Pawn->GetRenderedWeaponComponent(Id, 0);
	const FMuzzleProofMeshTip Tip = MuzzleProofMeasureTip(Comp, Id, Style);
	// Draw order of ActiveWeaponFx is emit order, so Links[0] is the spark
	// that leaves the barrel; the following links jump enemy to enemy.
	TArray<const FWS2WeaponFx*> Links;
	TArray<FString> OtherCues;
	const FWS2WeaponFx* MuzzleFlash = nullptr;
	for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
	{
		if (Fx.StartedAt < FireGameTime - 0.02f)
		{
			continue;
		}
		if (Fx.Kind == EWS2WeaponFxKind::Link && Fx.Style == Style)
		{
			Links.Add(&Fx);
			continue;
		}
		if (Fx.Kind == EWS2WeaponFxKind::Muzzle && Fx.Style == Style)
		{
			if (!MuzzleFlash || Fx.StartedAt >= MuzzleFlash->StartedAt)
			{
				MuzzleFlash = &Fx;
			}
		}
		const FVector Cue = MuzzleProofFxWorld(Fx);
		OtherCues.Add(FString::Printf(TEXT("%s@(%.2f,%.2f,%.2f)"), *MuzzleProofKindName(Fx.Kind), Cue.X, Cue.Y, Cue.Z));
	}
	int32 Alive = 0;
	for (const AWS2Crowd::FEnemy& Enemy : Crowd->Enemies)
	{
		if (Enemy.bAlive)
		{
			++Alive;
		}
	}
	FString Line = FString::Printf(
		TEXT("MUZZLE PROOF CHAIN id=%s style=%d fired=%d links=%d enemies_alive=%d muzzle_cue=(%.3f,%.3f,%.3f) fire_rendered_set=%d fire_rendered=(%.3f,%.3f,%.3f) cue_fire_rendered_delta=%.4f live_rendered_set=%d live_rendered=(%.3f,%.3f,%.3f) live_emitter=(%.3f,%.3f,%.3f) tip_world=(%.3f,%.3f,%.3f) cue_tip_delta=%.4f live_tip_delta=%.4f"),
		Id, static_cast<int32>(Style), bFiredThisWeapon ? 1 : 0, Links.Num(), Alive,
		FireEmitter.X, FireEmitter.Y, FireEmitter.Z,
		FireRendered.IsSet() ? 1 : 0,
		FireRendered.IsSet() ? FireRendered->X : 0.0, FireRendered.IsSet() ? FireRendered->Y : 0.0,
		FireRendered.IsSet() ? FireRendered->Z : 0.0,
		FireRendered.IsSet() ? FVector::Dist(FireEmitter, FireRendered.GetValue()) : -1.0,
		LiveRendered.IsSet() ? 1 : 0,
		LiveRendered.IsSet() ? LiveRendered->X : 0.0, LiveRendered.IsSet() ? LiveRendered->Y : 0.0,
		LiveRendered.IsSet() ? LiveRendered->Z : 0.0,
		LiveEmitter.X, LiveEmitter.Y, LiveEmitter.Z,
		Tip.bValid ? Tip.TipWorld.X : 0.0, Tip.bValid ? Tip.TipWorld.Y : 0.0, Tip.bValid ? Tip.TipWorld.Z : 0.0,
		Tip.bValid ? FVector::Dist(FireEmitter, Tip.TipWorld) : -1.0,
		Tip.bValid ? FVector::Dist(LiveEmitter, Tip.TipWorld) : -1.0);
	for (int32 Index = 0; Index < Links.Num(); ++Index)
	{
		const FWS2WeaponFx& Fx = *Links[Index];
		const FVector Start = MuzzleProofFxWorld(Fx);
		Line += FString::Printf(
			TEXT(" link%d_visible_start=(%.3f,%.3f,%.3f) link%d_muzzle_delta=%.4f link%d_fire_rendered_delta=%.4f link%d_tip_delta=%.4f link%d_end=(%.3f,%.3f)"),
			Index, Start.X, Start.Y, Start.Z,
			Index, FVector::Dist(Start, FireEmitter),
			Index, FireRendered.IsSet() ? FVector::Dist(Start, FireRendered.GetValue()) : -1.0,
			Index, Tip.bValid ? FVector::Dist(Start, Tip.TipWorld) : -1.0,
			Index, Fx.End.X, Fx.End.Y);
	}
	if (MuzzleFlash)
	{
		const FVector FlashWorld = MuzzleProofFxWorld(*MuzzleFlash);
		Line += FString::Printf(TEXT(" muzzle_fx=1 muzzle_flash=(%.3f,%.3f,%.3f) flash_muzzle_delta=%.4f flash_tip_delta=%.4f"),
			FlashWorld.X, FlashWorld.Y, FlashWorld.Z, FVector::Dist(FlashWorld, FireEmitter),
			Tip.bValid ? FVector::Dist(FlashWorld, Tip.TipWorld) : -1.f);
	}
	else
	{
		Line += TEXT(" muzzle_fx=0");
	}
	Line += FString::Printf(TEXT(" other=%s"), OtherCues.IsEmpty() ? TEXT("none") : *FString::Join(OtherCues, TEXT(";")));
	LogLine(Line);
}

void FWS2WeaponMuzzleProof::LogFused(AWS2GameMode& GameMode, const TCHAR* RecipeId, const TCHAR* BaseId)
{
	AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
	AWS2Crowd* Crowd = GameMode.GetCrowd();
	if (!Pawn || !Crowd)
	{
		return;
	}
	const FMuzzleProofFusedRecipe& Recipe = MuzzleProofFused[FMath::Clamp(FusedCursor, 0,
		static_cast<int32>(UE_ARRAY_COUNT(MuzzleProofFused)) - 1)];
	const TOptional<FVector> LiveRendered = Pawn->GetRenderedWeaponEmitter(BaseId, Recipe.Style, 0);
	const FVector LiveEmitter = Pawn->GetWeaponEmitterWorld(BaseId, FVector2D(1.f, 0.f), Recipe.Style, 0);
	const UStaticMeshComponent* Comp = Pawn->GetRenderedWeaponComponent(BaseId, 0);
	FMuzzleProofMeshTip Tip = MuzzleProofMeasureTip(Comp, BaseId, Recipe.Style);
	// Fused meshes have no authored muzzle local: their tip is the furthest
	// point of the imported bounding box along its longest local axis.
	if (const TOptional<FVector> BoxTip = MuzzleProofBoxTip(Comp))
	{
		Tip.TipWorld = BoxTip.GetValue();
		Tip.AxisError = 0.f;
		Tip.bValid = true;
	}
	const FWS2WeaponFx* Flash = nullptr;
	const FWS2WeaponFx* Stream = nullptr;
	for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
	{
		if (Fx.StartedAt < FireGameTime - 0.02f)
		{
			continue;
		}
		if (Fx.Kind == EWS2WeaponFxKind::Muzzle && Fx.Style == Recipe.Style)
		{
			if (!Flash || Fx.StartedAt >= Flash->StartedAt)
			{
				Flash = &Fx;
			}
		}
		if (Fx.WaterHoseSeconds > 0.f && Fx.WaterHoseOwner == Pawn && Fx.WaterHoseSlot == 0)
		{
			Stream = &Fx;
		}
	}
	FString Line = FString::Printf(
		TEXT("MUZZLE PROOF FUSED recipe=%s base=%s style=%d fired=%d mesh=%s comp=%s rendered_set=%d rendered=(%.3f,%.3f,%.3f) emitter=(%.3f,%.3f,%.3f) emitter_rendered_delta=%.4f fire_emitter=(%.3f,%.3f,%.3f) 		fire_rendered_set=%d fire_rendered=(%.3f,%.3f,%.3f) fire_rendered_delta=%.4f fire_tip_set=%d fire_tip=(%.3f,%.3f,%.3f) fire_emitter_tip_delta=%.4f tip_world=(%.3f,%.3f,%.3f) fire_tip_delta=%.4f rendered_tip_delta=%.4f"),
		RecipeId, BaseId, static_cast<int32>(Recipe.Style), bFiredThisWeapon ? 1 : 0,
		Comp && Comp->GetStaticMesh() ? *Comp->GetStaticMesh()->GetPathName() : TEXT("none"),
		Comp ? *Comp->GetName() : TEXT("none"),
		LiveRendered.IsSet() ? 1 : 0,
		LiveRendered.IsSet() ? LiveRendered->X : 0.0, LiveRendered.IsSet() ? LiveRendered->Y : 0.0,
		LiveRendered.IsSet() ? LiveRendered->Z : 0.0,
		LiveEmitter.X, LiveEmitter.Y, LiveEmitter.Z,
		LiveRendered.IsSet() ? FVector::Dist(LiveEmitter, LiveRendered.GetValue()) : -1.0,
		FireEmitter.X, FireEmitter.Y, FireEmitter.Z,
		FireRendered.IsSet() ? 1 : 0,
		FireRendered.IsSet() ? FireRendered->X : 0.0, FireRendered.IsSet() ? FireRendered->Y : 0.0,
		FireRendered.IsSet() ? FireRendered->Z : 0.0,
		FireRendered.IsSet() ? FVector::Dist(FireEmitter, FireRendered.GetValue()) : -1.0,
		FireTip.IsSet() ? 1 : 0,
		FireTip.IsSet() ? FireTip->X : 0.0, FireTip.IsSet() ? FireTip->Y : 0.0, FireTip.IsSet() ? FireTip->Z : 0.0,
		FireTip.IsSet() ? FVector::Dist(FireEmitter, FireTip.GetValue()) : -1.0,
		Tip.bValid ? Tip.TipWorld.X : 0.0, Tip.bValid ? Tip.TipWorld.Y : 0.0, Tip.bValid ? Tip.TipWorld.Z : 0.0,
		Tip.bValid ? FVector::Dist(FireEmitter, Tip.TipWorld) : -1.0,
		Tip.bValid && LiveRendered.IsSet() ? FVector::Dist(LiveRendered.GetValue(), Tip.TipWorld) : -1.0);
	if (Flash)
	{
		const FVector FlashWorld = MuzzleProofFxWorld(*Flash);
		Line += FString::Printf(TEXT(" flash=1 flash_fire_emitter_delta=%.4f flash_tip_delta=%.4f"),
			FVector::Dist(FlashWorld, FireEmitter), Tip.bValid ? FVector::Dist(FlashWorld, Tip.TipWorld) : -1.0);
	}
	else
	{
		Line += TEXT(" flash=0");
	}
	if (Stream)
	{
		const FVector StreamStart = MuzzleProofFxWorld(*Stream);
		Line += FString::Printf(TEXT(" stream=1 stream_start=(%.3f,%.3f,%.3f) stream_tip_delta=%.4f stream_slot=%d"),
			StreamStart.X, StreamStart.Y, StreamStart.Z,
			Tip.bValid ? FVector::Dist(StreamStart, Tip.TipWorld) : -1.0, Stream->WaterHoseSlot);
	}
	else
	{
		Line += TEXT(" stream=0");
	}
	LogLine(Line);
}

void FWS2WeaponMuzzleProof::LogAbility(AWS2GameMode& GameMode)
{
	AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
	AWS2Crowd* Crowd = GameMode.GetCrowd();
	if (!Pawn || !Crowd)
	{
		return;
	}
	const FWS2WeaponFx* Stream = nullptr;
	for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
	{
		if (Fx.WaterHoseSeconds > 0.f && Fx.WaterHoseOwner == Pawn && Fx.WaterHoseSlot == INDEX_NONE)
		{
			Stream = &Fx;
		}
	}
	// The pressure ability sprays the hose held in the hand, not a ring slot.
	const TOptional<FVector> Rendered = Pawn->GetRenderedWeaponEmitter(TEXT("loeschwasser"),
		EWS2WeaponStyle::Water, INDEX_NONE);
	const FVector Emitter = Pawn->GetWeaponEmitterWorld(TEXT("loeschwasser"), FVector2D(1.f, 0.f),
		EWS2WeaponStyle::Water, INDEX_NONE);
	const UStaticMeshComponent* Comp = Pawn->GetRenderedWeaponComponent(TEXT("loeschwasser"), INDEX_NONE);
	const FMuzzleProofMeshTip Tip = MuzzleProofMeasureTip(Comp, TEXT("loeschwasser"), EWS2WeaponStyle::Water);
	FString Line = FString::Printf(
		TEXT("MUZZLE PROOF ABILITY stream=%d emitter=(%.3f,%.3f,%.3f) rendered_set=%d rendered=(%.3f,%.3f,%.3f) emitter_rendered_delta=%.4f tip_world=(%.3f,%.3f,%.3f) emitter_tip_delta=%.4f rendered_tip_delta=%.4f"),
		Stream ? 1 : 0, Emitter.X, Emitter.Y, Emitter.Z,
		Rendered.IsSet() ? 1 : 0, Rendered.IsSet() ? Rendered->X : 0.0, Rendered.IsSet() ? Rendered->Y : 0.0,
		Rendered.IsSet() ? Rendered->Z : 0.0,
		Rendered.IsSet() ? FVector::Dist(Emitter, Rendered.GetValue()) : -1.0,
		Tip.bValid ? Tip.TipWorld.X : 0.0, Tip.bValid ? Tip.TipWorld.Y : 0.0, Tip.bValid ? Tip.TipWorld.Z : 0.0,
		Tip.bValid ? FVector::Dist(Emitter, Tip.TipWorld) : -1.0,
		Tip.bValid && Rendered.IsSet() ? FVector::Dist(Rendered.GetValue(), Tip.TipWorld) : -1.0);
	if (Stream)
	{
		const FVector Start = MuzzleProofFxWorld(*Stream);
		Line += FString::Printf(TEXT(" stream_start=(%.3f,%.3f,%.3f) stream_emitter_delta=%.4f stream_tip_delta=%.4f end=(%.3f,%.3f)"),
			Start.X, Start.Y, Start.Z, FVector::Dist(Start, Emitter),
			Tip.bValid ? FVector::Dist(Start, Tip.TipWorld) : -1.0, Stream->End.X, Stream->End.Y);
	}
	FString Cues;
	for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
	{
		if (Fx.StartedAt >= FireGameTime - 0.02f && Fx.WaterHoseSlot != INDEX_NONE)
		{
			Cues += FString::Printf(TEXT("%s@(%.2f,%.2f);"), *MuzzleProofKindName(Fx.Kind), Fx.Start.X, Fx.Start.Y);
		}
	}
	Line += FString::Printf(TEXT(" other=%s"), Cues.IsEmpty() ? TEXT("none") : *Cues);
	LogLine(Line);
}

void FWS2WeaponMuzzleProof::SampleLive(AWS2GameMode& GameMode, float RealTime, const TCHAR* Tag)
{
	AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
	AWS2Crowd* Crowd = GameMode.GetCrowd();
	if (!Pawn || !Crowd)
	{
		return;
	}
	int32 Streams = 0;
	int32 Alive = 0;
	float WorstStart = 0.f;
	float WorstTip = 0.f;
	FString Detail;
	for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
	{
		if (Fx.WaterHoseSeconds <= 0.f || Fx.WaterHoseOwner != Pawn)
		{
			continue;
		}
		++Streams;
		const FString Id = Fx.WaterHoseId.IsNone() ? FString(TEXT("loeschwasser")) : Fx.WaterHoseId.ToString();
		const TOptional<FVector> Rendered = Pawn->GetRenderedWeaponEmitter(Id, EWS2WeaponStyle::Water, Fx.WaterHoseSlot);
		const UStaticMeshComponent* Comp = Pawn->GetRenderedWeaponComponent(Id, Fx.WaterHoseSlot);
		const FMuzzleProofMeshTip Tip = MuzzleProofMeasureTip(Comp, Id, EWS2WeaponStyle::Water);
		const FVector Start = MuzzleProofFxWorld(Fx);
		const float StartDelta = Rendered.IsSet() ? FVector::Dist(Start, Rendered.GetValue()) : -1.f;
		const float TipDelta = Rendered.IsSet() && Tip.bValid ? FVector::Dist(Rendered.GetValue(), Tip.TipWorld) : -1.f;
		if (StartDelta > WorstStart)
		{
			WorstStart = StartDelta;
		}
		if (TipDelta > WorstTip)
		{
			WorstTip = TipDelta;
		}
		Detail += FString::Printf(TEXT(" slot=%d id=%s start_delta=%.3f tip_delta=%.3f"),
			Fx.WaterHoseSlot, *Id, StartDelta, TipDelta);
	}
	for (const AWS2Crowd::FEnemy& Enemy : Crowd->Enemies)
	{
		Alive += Enemy.bAlive ? 1 : 0;
	}
	++LiveSamples;
	LiveMaxStreams = FMath::Max(LiveMaxStreams, Streams);
	LiveMaxStartDelta = FMath::Max(LiveMaxStartDelta, WorstStart);
	LiveMaxTipDelta = FMath::Max(LiveMaxTipDelta, WorstTip);
	LogLine(FString::Printf(
		TEXT("MUZZLE PROOF LIVE tag=%s sample=%d t=%.2f streams=%d alive=%d switched=%d start_delta=%.3f tip_delta=%.3f%s"),
		Tag, LiveSamples, RealTime, Streams, Alive, bLiveSlotSwitched ? 1 : 0,
		WorstStart, WorstTip, *Detail));
}

void FWS2WeaponMuzzleProof::Tick(AWS2GameMode& GameMode, float RealTime)
{
	if (!bRequested || bFinished)
	{
		return;
	}
	UWorld* World = GameMode.GetWorld();
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();

	// Keep every slot quiet: only this proof pulls the trigger.
	if (AWS2PlayerPawn* Quiet = GameMode.PlayerPawn)
	{
		// The live phase drives the normal auto-fire; earlier stages keep every
		// slot quiet so only this proof pulls the trigger.
		if (Stage < 35)
		{
			for (UWS2WeaponComponent* Slot : Quiet->Weapons)
			{
				if (Slot)
				{
					Slot->SetAutoFireEnabled(false);
				}
			}
		}
		Quiet->bInvulnerable = true;
	}
	if (!World)
	{
		return;
	}

	switch (Stage)
	{
	case 0:
	{
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		AWS2Crowd* Crowd = GameMode.GetCrowd();
		if (!GameMode.bRunStarted || !Pawn || !Crowd || Pawn->Weapons.Num() < 6)
		{
			return;
		}
		StartedReal = RealTime;
		OutDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2"), TEXT("MuzzleProof"));
		ShotDir = FPaths::Combine(OutDir, TEXT("shots"));
		IFileManager::Get().MakeDirectory(*ShotDir, true);
		LogFile = FPaths::Combine(OutDir, TEXT("muzzle_proof.log"));
		LogLines.Reset();
		LogLine(FString::Printf(TEXT("MUZZLE PROOF START real=%.3f arena=%s hero=%s world=%d weapons=%d"),
			RealTime, *GameMode.ArenaId, *Pawn->HeroId, World ? 1 : 0, Db.Weapons.Num()));
		if (UWS2WaveDirector* Director = GameMode.GetDirector())
		{
			// Keep the arena quiet so each shot and screenshot shows the weapon
			// itself, not a crowd of enemies.
			Director->SetComponentTickEnabled(false);
		}
		Crowd->ClearAll();
		// Clean two-hose loadout: only the two water hoses.
		for (int32 S = 0; S < Pawn->Weapons.Num(); ++S)
		{
			if (UWS2WeaponComponent* Slot = Pawn->Weapons[S])
			{
				Slot->ClearWeapon();
				Slot->SetAutoFireEnabled(false);
				if (S < 2)
				{
					Slot->SetWeapon(TEXT("loeschwasser"), 0);
					Slot->SetAutoFireEnabled(false);
				}
			}
		}
		Pawn->AimDir = FVector2D(1.f, 0.f);
		Pawn->RefreshWeaponLoadout();
		Pawn->UpdateWeaponPresentation();
		Stage = 1;
		// The packaged Shipping viewport needs a moment to present its first
		// frame; earlier close-up requests came back as black screenshots.
		WaitUntil = RealTime + 2.20f;
		break;
	}
	case 1:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		AWS2Crowd* Crowd = GameMode.GetCrowd();
		if (!Pawn || !Crowd)
		{
			Stage = 10;
			return;
		}
		Crowd->ClearAll();
		// FireProofOnce locks onto a live target since 1.1.35; keep one harmless
		// stationary dummy in range for the single-shot and ring checks.
		const WS2::FEnemyDef* DummyDef = nullptr;
		for (const WS2::FEnemyDef& Candidate : Db.Enemies)
		{
			if (Candidate.Id == TEXT("walker"))
			{
				DummyDef = &Candidate;
				break;
			}
		}
		if (!DummyDef && Db.Enemies.Num() > 0)
		{
			DummyDef = &Db.Enemies[0];
		}
		FString DummyInfo = TEXT("none");
		if (DummyDef)
		{
			const FVector2D From = Pawn->GetArenaPos();
			const FVector2D DummyPos = From + FVector2D(160.0, 0.0);
			const int32 DummySlot = Crowd->SpawnEnemy(*DummyDef, DummyPos, false, true, 100000.f);
			if (Crowd->Enemies.IsValidIndex(DummySlot))
			{
				AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[DummySlot];
				Enemy.Pos = DummyPos;
				Enemy.Vel = FVector2D::ZeroVector;
				Enemy.Hp = Enemy.MaxHp;
				Enemy.Speed = 0.f;
				Enemy.Damage = 0.f;
				Enemy.DamageScale = 0.f;
				Enemy.Armor = 0.f;
				Enemy.FireTimer = 1e6f;
				Enemy.AbilityTimer = 1e6f;
				Enemy.ChargeCooldown = 1e6f;
				Enemy.MeleeReadyAt = 1e9f;
				Enemy.Shield = 0.f;
				Enemy.MaxShield = 0.f;
				Enemy.bTelegraphedShooter = false;
				Enemy.bSpitter = false;
				Enemy.bMortar = false;
				DummyInfo = FString::Printf(TEXT("(%.2f,%.2f)"), DummyPos.X, DummyPos.Y);
			}
		}
		LogRing(GameMode, TEXT("hose-pair"));
		LogLine(FString::Printf(TEXT("MUZZLE PROOF DUMMY id=%s pos=%s"),
			DummyDef ? *DummyDef->Id : TEXT("none"), *DummyInfo));
		const FVector P = Pawn->GetActorLocation();
		SyncCloseUp(GameMode, P + FVector(60.0, 45.0, 50.0), FVector(0.0, -120.0, 340.0));
		Stage = 11;
		WaitUntil = RealTime + 0.10f;
		break;
	}
	case 11:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		RequestShot(TEXT("hoses-pair-ring"));
		Stage = 12;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 12:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 2.0f))
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		if (!Pawn || !Pawn->Weapons.IsValidIndex(1))
		{
			Stage = 10;
			return;
		}
		FireGameTime = World->GetTimeSeconds();
		const bool bA = Pawn->Weapons[0]->FireProofOnce();
		const bool bB = Pawn->Weapons[1]->FireProofOnce();
		LogLine(FString::Printf(TEXT("MUZZLE PROOF HOSE FIRE pulse=1 slot0=%d slot1=%d game_time=%.3f real=%.3f"),
			bA ? 1 : 0, bB ? 1 : 0, FireGameTime, RealTime));
		Stage = 13;
		WaitUntil = RealTime + 0.07f;
		break;
	}
	case 13:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		LogStreams(GameMode, TEXT("pulse1"));
		Stage = 14;
		WaitUntil = RealTime + 0.10f;
		break;
	}
	case 14:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		RequestShot(TEXT("hoses-two-streams"));
		Stage = 15;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 15:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 2.0f))
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		if (!Pawn || !Pawn->Weapons.IsValidIndex(1))
		{
			Stage = 10;
			return;
		}
		FireGameTime = World->GetTimeSeconds();
		const bool bA = Pawn->Weapons[0]->FireProofOnce();
		const bool bB = Pawn->Weapons[1]->FireProofOnce();
		LogLine(FString::Printf(TEXT("MUZZLE PROOF HOSE FIRE pulse=2 slot0=%d slot1=%d game_time=%.3f real=%.3f"),
			bA ? 1 : 0, bB ? 1 : 0, FireGameTime, RealTime));
		Stage = 16;
		WaitUntil = RealTime + 0.07f;
		break;
	}
	case 16:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		LogStreams(GameMode, TEXT("pulse2"));
		RequestShot(TEXT("hoses-second-pulse"));
		Stage = 17;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 17:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 2.0f))
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		if (!Pawn || Pawn->Weapons.Num() < 6)
		{
			Stage = 10;
			return;
		}
		for (int32 S = 0; S < 6; ++S)
		{
			if (UWS2WeaponComponent* Slot = Pawn->Weapons[S])
			{
				Slot->SetAutoFireEnabled(false);
				Slot->ClearWeapon();
				Slot->SetWeapon(MuzzleProofRingLoadout[S], 0);
				Slot->SetAutoFireEnabled(false);
			}
		}
		Pawn->RefreshWeaponLoadout();
		Pawn->UpdateWeaponPresentation();
		Stage = 18;
		WaitUntil = RealTime + 0.30f;
		break;
	}
	case 18:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		if (!Pawn)
		{
			Stage = 10;
			return;
		}
		LogRing(GameMode, TEXT("ring-loadout"));
		const FVector P = Pawn->GetActorLocation();
		SyncCloseUp(GameMode, P + FVector(5.0, 5.0, 55.0), FVector(-45.0, -100.0, 400.0));
		Stage = 19;
		WaitUntil = RealTime + 0.10f;
		break;
	}
	case 19:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		RequestShot(TEXT("ring-loadout"));
		Stage = 20;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 20:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 2.0f))
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		if (!Pawn)
		{
			Stage = 10;
			return;
		}
		// Solo loadout: only the fired weapon is drawn, so every close-up shows
		// exactly one weapon, its muzzle and its effect.
		for (int32 S = 1; S < Pawn->Weapons.Num(); ++S)
		{
			if (UWS2WeaponComponent* Slot = Pawn->Weapons[S])
			{
				Slot->ClearWeapon();
				Slot->SetAutoFireEnabled(false);
			}
		}
		Pawn->RefreshWeaponLoadout();
		Pawn->UpdateWeaponPresentation();
		WeaponCursor = -1;
		if (!AdvanceWeapon(GameMode))
		{
			Stage = 10;
			return;
		}
		// Thrown props are hidden for a few frames after release. Capture the
		// held model before the throw so dart and crate also have a model proof.
		if (Db.Weapons.IsValidIndex(WeaponCursor))
		{
			const WS2::FWeaponDef& Def = Db.Weapons[WeaponCursor];
			if (Def.Id == TEXT("dart") || Def.Id == TEXT("getraenkekisten"))
			{
				FString SafeId = Def.Id;
				SafeId.ReplaceInline(TEXT("/"), TEXT("_"));
				PendingShotName = FString::Printf(TEXT("weapon-%02d-%s-held"), WeaponCursor, *SafeId);
				Stage = 5;
				WaitUntil = RealTime + 0.16f;
				break;
			}
		}
		Stage = 7;
		WaitUntil = RealTime + 0.16f;
		break;
	}
	case 5:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		if (!Pawn)
		{
			Stage = 10;
			return;
		}
		const FVector P = Pawn->GetActorLocation();
		SyncCloseUp(GameMode, P + FVector(60.0, 45.0, 50.0), FVector(0.0, -105.0, 330.0));
		RequestShot(PendingShotName.IsEmpty() ? TEXT("weapon-held") : *PendingShotName);
		PendingShotName.Reset();
		Stage = 51;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 51:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 2.0f))
		{
			return;
		}
		Stage = 7;
		WaitUntil = RealTime + 0.16f;
		break;
	}
	case 7:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		if (!Pawn || !Pawn->Weapons.IsValidIndex(0))
		{
			Stage = 10;
			return;
		}
		FireGameTime = World->GetTimeSeconds();
		FireReal = RealTime;
		bFiredThisWeapon = Pawn->Weapons[0]->FireProofOnce();
		// Read the emitter right after the shot: FireAt turned the weapon to the
		// shot direction before it emitted flash, projectile and stream.
		if (Db.Weapons.IsValidIndex(WeaponCursor))
		{
			const WS2::FWeaponDef& Def = Db.Weapons[WeaponCursor];
			const EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(Def.Id, Def.Kind, Def.GetTier(0).Element);
			FireRendered = Pawn->GetRenderedWeaponEmitter(Def.Id, Style, 0);
			FireEmitter = Pawn->GetWeaponEmitterWorld(Def.Id, FVector2D(1.f, 0.f), Style, 0);
		}
		// Switch the camera in the firing frame so the screenshot is taken while
		// the short muzzle flash (0.105 s) is still alive.
		SyncCloseUp(GameMode, FVector(FireEmitter.X + 40.0, FireEmitter.Y, 55.0), FVector(0.0, -105.0, 330.0));
		Stage = 8;
		WaitUntil = RealTime + 0.012f;
		break;
	}
	case 8:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		CaptureWeapon(GameMode);
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		WS2::FDatabase& Weapons = WS2::FDatabase::Get();
		if (Pawn && Weapons.Weapons.IsValidIndex(WeaponCursor))
		{
			const WS2::FWeaponDef& Def = Weapons.Weapons[WeaponCursor];
			FString SafeId = Def.Id;
			SafeId.ReplaceInline(TEXT("/"), TEXT("_"));
			PendingShotName = FString::Printf(TEXT("weapon-%02d-%s"), WeaponCursor, *SafeId);
		}
		RequestShot(PendingShotName.IsEmpty() ? TEXT("weapon") : *PendingShotName);
		PendingShotName.Reset();
		Stage = 9;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 81:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		RequestShot(PendingShotName.IsEmpty() ? TEXT("weapon") : *PendingShotName);
		PendingShotName.Reset();
		Stage = 9;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 9:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 3.0f))
		{
			return;
		}
		if (AdvanceWeapon(GameMode))
		{
			if (Db.Weapons.IsValidIndex(WeaponCursor))
			{
				const WS2::FWeaponDef& Def = Db.Weapons[WeaponCursor];
				if (Def.Id == TEXT("dart") || Def.Id == TEXT("getraenkekisten"))
				{
					FString SafeId = Def.Id;
					SafeId.ReplaceInline(TEXT("/"), TEXT("_"));
					PendingShotName = FString::Printf(TEXT("weapon-%02d-%s-held"), WeaponCursor, *SafeId);
					Stage = 5;
					WaitUntil = RealTime + 0.16f;
					break;
				}
			}
			Stage = 7;
			WaitUntil = RealTime + 0.16f;
		}
		else
		{
			Stage = 21;
			WaitUntil = RealTime + 0.05f;
		}
		break;
	}
	case 21:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		if (!Pawn || Pawn->Weapons.Num() < 6)
		{
			Stage = 10;
			return;
		}
		for (int32 S = 0; S < 6; ++S)
		{
			if (UWS2WeaponComponent* Slot = Pawn->Weapons[S])
			{
				Slot->SetAutoFireEnabled(false);
				Slot->ClearWeapon();
				Slot->SetWeapon(MuzzleProofRingLoadout[S], 0);
				Slot->SetAutoFireEnabled(false);
			}
		}
		Pawn->RefreshWeaponLoadout();
		Pawn->UpdateWeaponPresentation();
		// Back to the real gameplay camera for the final evidence shot.
		RestoreView(GameMode);
		Stage = 22;
		WaitUntil = RealTime + 0.45f;
		break;
	}
	case 22:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		if (!Pawn || !Pawn->Weapons.IsValidIndex(1))
		{
			Stage = 10;
			return;
		}
		FireGameTime = World->GetTimeSeconds();
		const bool bA = Pawn->Weapons[0]->FireProofOnce();
		const bool bB = Pawn->Weapons[1]->FireProofOnce();
		LogLine(FString::Printf(TEXT("MUZZLE PROOF HOSE FIRE pulse=ingame slot0=%d slot1=%d game_time=%.3f real=%.3f"),
			bA ? 1 : 0, bB ? 1 : 0, FireGameTime, RealTime));
		Stage = 23;
		WaitUntil = RealTime + 0.10f;
		break;
	}
	case 23:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		LogStreams(GameMode, TEXT("ingame"));
		RequestShot(TEXT("ingame-hoses-pair"));
		Stage = 24;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 24:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 2.0f))
		{
			return;
		}
		Stage = 25;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 25:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		AWS2Crowd* Crowd = GameMode.GetCrowd();
		AWS2Arena* Arena = GameMode.GetArena();
		WS2::FDatabase& Weapons = WS2::FDatabase::Get();
		if (!Pawn || !Crowd || !Arena || Pawn->Weapons.Num() < 6)
		{
			Stage = 10;
			return;
		}
		++ChainCursor;
		if (ChainCursor >= UE_ARRAY_COUNT(MuzzleProofChainIds))
		{
			Stage = 10;
			return;
		}
		for (int32 S = 0; S < 6; ++S)
		{
			if (UWS2WeaponComponent* Slot = Pawn->Weapons[S])
			{
				Slot->SetAutoFireEnabled(false);
				Slot->ClearWeapon();
				if (S == 0)
				{
					Slot->SetWeapon(MuzzleProofChainIds[ChainCursor], 0);
					Slot->SetAutoFireEnabled(false);
				}
			}
		}
		Pawn->AimDir = FVector2D(1.f, 0.f);
		Pawn->RefreshWeaponLoadout();
		Pawn->UpdateWeaponPresentation();
		Crowd->ClearAll();
		const WS2::FEnemyDef* DummyDef = nullptr;
		for (const WS2::FEnemyDef& Candidate : Weapons.Enemies)
		{
			if (Candidate.Id == TEXT("walker"))
			{
				DummyDef = &Candidate;
				break;
			}
		}
		if (!DummyDef && Weapons.Enemies.Num() > 0)
		{
			DummyDef = &Weapons.Enemies[0];
		}
		const FVector2D From = Pawn->GetArenaPos();
		const FVector2D Extent = Arena->GetExtent();
		// A zig-zag of stationary, harmless test targets: every chain jump has
		// one clear nearest next target well inside the chain range.
		const FVector2D Offsets[] = {
			FVector2D(96.0, 20.0), FVector2D(160.0, -16.0), FVector2D(222.0, 24.0),
			FVector2D(286.0, -14.0), FVector2D(348.0, 22.0), FVector2D(410.0, -18.0)
		};
		int32 Spawned = 0;
		if (DummyDef)
		{
			for (const FVector2D& Offset : Offsets)
			{
				const FVector2D Pos = From + Offset;
				if (Pos.X < 30.0 || Pos.Y < 30.0 || Pos.X > Extent.X - 30.0 || Pos.Y > Extent.Y - 30.0)
				{
					continue;
				}
				const int32 Slot = Crowd->SpawnEnemy(*DummyDef, Pos, false, /*bResolvedPosition=*/true, 100000.f);
				if (Crowd->Enemies.IsValidIndex(Slot))
				{
					AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[Slot];
					Enemy.Pos = Pos;
					Enemy.Vel = FVector2D::ZeroVector;
					Enemy.Hp = Enemy.MaxHp;
					Enemy.Speed = 0.f;
					Enemy.Damage = 0.f;
					Enemy.DamageScale = 0.f;
					Enemy.Armor = 0.f;
					Enemy.FireTimer = 1e6f;
					Enemy.AbilityTimer = 1e6f;
					Enemy.ChargeCooldown = 1e6f;
					Enemy.MeleeReadyAt = 1e9f;
					Enemy.Shield = 0.f;
					Enemy.MaxShield = 0.f;
					Enemy.bTelegraphedShooter = false;
					Enemy.bSpitter = false;
					Enemy.bMortar = false;
					++Spawned;
				}
			}
		}
		// Steep view from the player side: weapon, muzzle, first spark and every
		// hit target stay in frame at once.
		SyncCloseUp(GameMode, Pawn->GetActorLocation() + FVector(200.0, 14.0, 22.0), FVector(0.0, -150.0, 600.0));
		LogLine(FString::Printf(TEXT("MUZZLE PROOF CHAIN SETUP n=%d id=%s targets=%d from=(%.2f,%.2f)"),
			ChainCursor, MuzzleProofChainIds[ChainCursor], Spawned, From.X, From.Y));
		Stage = 26;
		WaitUntil = RealTime + 0.30f;
		break;
	}
	case 26:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(MuzzleProofChainIds[ChainCursor]);
		if (!Pawn || !Pawn->Weapons.IsValidIndex(0) || !Def)
		{
			Stage = 10;
			return;
		}
		const EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(Def->Id, Def->Kind, Def->GetTier(0).Element);
		FireGameTime = World->GetTimeSeconds();
		FireReal = RealTime;
		bFiredThisWeapon = Pawn->Weapons[0]->FireProofOnce();
		// The muzzle cue is the anchor FireAt hands to DamageChain.
		FireRendered = Pawn->GetRenderedWeaponEmitter(Def->Id, Style, 0);
		FireEmitter = Pawn->GetWeaponEmitterWorld(Def->Id, FVector2D(1.f, 0.f), Style, 0);
		PendingShotName = FString::Printf(TEXT("chain-%s"), MuzzleProofChainIds[ChainCursor]);
		Stage = 27;
		WaitUntil = RealTime + 0.04f;
		break;
	}
	case 27:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		LogChain(GameMode, MuzzleProofChainIds[ChainCursor]);
		RequestShot(PendingShotName.IsEmpty() ? TEXT("chain") : *PendingShotName);
		PendingShotName.Reset();
		Stage = 28;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 28:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 1.5f))
		{
			return;
		}
		if (ChainCursor + 1 < static_cast<int32>(UE_ARRAY_COUNT(MuzzleProofChainIds)))
		{
			Stage = 25;
			WaitUntil = RealTime + 0.05f;
		}
		else
		{
			Stage = 30;
			WaitUntil = RealTime + 0.05f;
		}
		break;
	}
	case 30:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		AWS2Crowd* Crowd = GameMode.GetCrowd();
		AWS2Arena* Arena = GameMode.GetArena();
		WS2::FDatabase& Weapons = WS2::FDatabase::Get();
		if (!Pawn || !Crowd || !Arena || Pawn->Weapons.Num() < 6)
		{
			Stage = 10;
			return;
		}
		++FusedCursor;
		if (FusedCursor >= static_cast<int32>(UE_ARRAY_COUNT(MuzzleProofFused)))
		{
			Stage = 33;
			WaitUntil = RealTime + 0.05f;
			return;
		}
		const FMuzzleProofFusedRecipe& Recipe = MuzzleProofFused[FusedCursor];
		Crowd->ClearAll();
		for (int32 S = 0; S < 6; ++S)
		{
			if (UWS2WeaponComponent* Slot = Pawn->Weapons[S])
			{
				Slot->SetAutoFireEnabled(false);
				Slot->ClearWeapon();
			}
		}
		UWS2WeaponComponent* Slot = Pawn->Weapons[0];
		Slot->SetWeapon(Recipe.Base, 0);
		TArray<FWS2FusionIngredient> Donors;
		FWS2FusionIngredient First;
		First.Id = Recipe.DonorA;
		First.Tier = 0;
		Donors.Add(First);
		if (Recipe.DonorB)
		{
			FWS2FusionIngredient Second;
			Second.Id = Recipe.DonorB;
			Second.Tier = 0;
			Donors.Add(Second);
		}
		Slot->SetFusionDonors(Donors);
		Slot->SetAutoFireEnabled(false);
		Pawn->AimDir = FVector2D(1.f, 0.f);
		Pawn->WeaponFireView.Direction = FVector2D(1.f, 0.f);
		Pawn->RefreshWeaponLoadout();
		Pawn->UpdateWeaponPresentation();
		const WS2::FEnemyDef* DummyDef = nullptr;
		for (const WS2::FEnemyDef& Candidate : Weapons.Enemies)
		{
			if (Candidate.Id == TEXT("walker"))
			{
				DummyDef = &Candidate;
				break;
			}
		}
		const FVector2D From = Pawn->GetArenaPos();
		if (DummyDef)
		{
			const int32 DummySlot = Crowd->SpawnEnemy(*DummyDef, From + FVector2D(160.0, 0.0), false, true, 100000.f);
			if (Crowd->Enemies.IsValidIndex(DummySlot))
			{
				AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[DummySlot];
				Enemy.Pos = From + FVector2D(160.0, 0.0);
				Enemy.Vel = FVector2D::ZeroVector;
				Enemy.Hp = Enemy.MaxHp;
				Enemy.Speed = 0.f;
				Enemy.Damage = 0.f;
				Enemy.DamageScale = 0.f;
				Enemy.Armor = 0.f;
				Enemy.FireTimer = 1e6f;
				Enemy.AbilityTimer = 1e6f;
				Enemy.ChargeCooldown = 1e6f;
				Enemy.MeleeReadyAt = 1e9f;
				Enemy.bTelegraphedShooter = false;
				Enemy.bSpitter = false;
				Enemy.bMortar = false;
			}
		}
		SyncCloseUp(GameMode, Pawn->GetActorLocation() + FVector(90.0, 0.0, 55.0), FVector(0.0, -145.0, 540.0));
		LogLine(FString::Printf(TEXT("MUZZLE PROOF FUSED SETUP recipe=%s base=%s donors=%d targets=%d"),
			Recipe.Recipe, Recipe.Base, Donors.Num(), DummyDef ? 1 : 0));
		bFusedHeldShot = false;
		Stage = 31;
		WaitUntil = RealTime + 0.30f;
		break;
	}
	case 41:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 2.0f))
		{
			return;
		}
		Stage = 31;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 31:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		if (!Pawn || !Pawn->Weapons.IsValidIndex(0) || !Pawn->Weapons[0]
			|| FusedCursor < 0 || FusedCursor >= static_cast<int32>(UE_ARRAY_COUNT(MuzzleProofFused)))
		{
			Stage = 10;
			return;
		}
		const FMuzzleProofFusedRecipe& Recipe = MuzzleProofFused[FusedCursor];
		if (!bFusedHeldShot)
		{
			// Capture the held fused mesh before firing. Dart recipes hide the
			// held mesh during the 44 ms throw, so the fired shot alone cannot
			// show their imported mesh.
			bFusedHeldShot = true;
			RequestShot(FString::Printf(TEXT("fused-held-%s"), Recipe.Recipe));
			Stage = 41;
			WaitUntil = RealTime + 0.10f;
			break;
		}
		FireGameTime = World->GetTimeSeconds();
		FireReal = RealTime;
		bFiredThisWeapon = Pawn->Weapons[0]->FireProofOnce();
		FireRendered = Pawn->GetRenderedWeaponEmitter(Recipe.Base, Recipe.Style, 0);
		FireEmitter = Pawn->GetWeaponEmitterWorld(Recipe.Base, FVector2D(1.f, 0.f), Recipe.Style, 0);
		FireTip = MuzzleProofBoxTip(Pawn->GetRenderedWeaponComponent(Recipe.Base, 0));
		PendingShotName = FString::Printf(TEXT("fused-%s"), Recipe.Recipe);
		Stage = 32;
		WaitUntil = RealTime + 0.04f;
		break;
	}
	case 32:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		if (FusedCursor < 0 || FusedCursor >= static_cast<int32>(UE_ARRAY_COUNT(MuzzleProofFused)))
		{
			Stage = 10;
			return;
		}
		const FMuzzleProofFusedRecipe& Recipe = MuzzleProofFused[FusedCursor];
		LogFused(GameMode, Recipe.Recipe, Recipe.Base);
		RequestShot(PendingShotName.IsEmpty() ? TEXT("fused") : *PendingShotName);
		PendingShotName.Reset();
		Stage = 38;
		WaitUntil = RealTime + 0.03f;
		break;
	}
	case 38:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 2.0f))
		{
			return;
		}
		Stage = 30;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 33:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		AWS2Crowd* Crowd = GameMode.GetCrowd();
		AWS2Arena* Arena = GameMode.GetArena();
		WS2::FDatabase& Weapons = WS2::FDatabase::Get();
		if (!Pawn || !Crowd || !Arena || Pawn->Weapons.Num() < 6)
		{
			Stage = 10;
			return;
		}
		Crowd->ClearAll();
		for (int32 S = 0; S < 6; ++S)
		{
			if (UWS2WeaponComponent* Slot = Pawn->Weapons[S])
			{
				Slot->SetAutoFireEnabled(false);
				Slot->ClearWeapon();
			}
		}
		Pawn->Weapons[0]->SetWeapon(TEXT("loeschwasser"), 0);
		Pawn->Weapons[0]->SetAutoFireEnabled(false);
		Pawn->AimDir = FVector2D(1.f, 0.f);
		Pawn->WeaponFireView.Direction = FVector2D(1.f, 0.f);
		Pawn->RefreshWeaponLoadout();
		// The ability sprays the hose in the hand; present it exactly as the
		// ability cast does before asking for the pressure stream.
		Pawn->PlayWeaponAttack(TEXT("loeschwasser"), FVector2D(1.f, 0.f), EWS2WeaponStyle::Water, 0);
		Pawn->UpdateWeaponPresentation();
		Pawn->AbilityEmitterRadius = 280.f;
		const WS2::FEnemyDef* DummyDef = nullptr;
		for (const WS2::FEnemyDef& Candidate : Weapons.Enemies)
		{
			if (Candidate.Id == TEXT("walker"))
			{
				DummyDef = &Candidate;
				break;
			}
		}
		const FVector2D From = Pawn->GetArenaPos();
		if (DummyDef)
		{
			const int32 DummySlot = Crowd->SpawnEnemy(*DummyDef, From + FVector2D(170.0, 0.0), false, true, 100000.f);
			if (Crowd->Enemies.IsValidIndex(DummySlot))
			{
				AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[DummySlot];
				Enemy.Pos = From + FVector2D(170.0, 0.0);
				Enemy.Vel = FVector2D::ZeroVector;
				Enemy.Hp = Enemy.MaxHp;
				Enemy.Speed = 0.f;
				Enemy.Damage = 0.f;
				Enemy.DamageScale = 0.f;
				Enemy.Armor = 0.f;
				Enemy.FireTimer = 1e6f;
				Enemy.AbilityTimer = 1e6f;
				Enemy.ChargeCooldown = 1e6f;
				Enemy.MeleeReadyAt = 1e9f;
				Enemy.bTelegraphedShooter = false;
				Enemy.bSpitter = false;
				Enemy.bMortar = false;
			}
		}
		SyncCloseUp(GameMode, Pawn->GetActorLocation() + FVector(110.0, 0.0, 55.0), FVector(0.0, -150.0, 560.0));
		FireGameTime = World->GetTimeSeconds();
		const int32 Hits = Pawn->ApplyWaterAbilityPressure(*Crowd, *Arena);
		LogLine(FString::Printf(TEXT("MUZZLE PROOF ABILITY FIRE hits=%d game_time=%.3f real=%.3f"),
			Hits, FireGameTime, RealTime));
		Stage = 34;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 34:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		LogAbility(GameMode);
		RequestShot(TEXT("ability-water-stream"));
		Stage = 39;
		WaitUntil = RealTime + 0.03f;
		break;
	}
	case 39:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 2.0f))
		{
			return;
		}
		Stage = 35;
		WaitUntil = RealTime + 0.05f;
		break;
	}
	case 35:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		AWS2Crowd* Crowd = GameMode.GetCrowd();
		AWS2Arena* Arena = GameMode.GetArena();
		WS2::FDatabase& Weapons = WS2::FDatabase::Get();
		if (!Pawn || !Crowd || !Arena || Pawn->Weapons.Num() < 6)
		{
			Stage = 10;
			return;
		}
		if (UWS2WaveDirector* Director = GameMode.GetDirector())
		{
			// Real wave flow resumes for the live phase.
			Director->SetComponentTickEnabled(true);
		}
		Crowd->ClearAll();
		for (int32 S = 0; S < 6; ++S)
		{
			if (UWS2WeaponComponent* Slot = Pawn->Weapons[S])
			{
				Slot->SetAutoFireEnabled(false);
				Slot->ClearWeapon();
				if (S < 2)
				{
					Slot->SetWeapon(TEXT("loeschwasser"), 0);
					Slot->SetAutoFireEnabled(true);
				}
			}
		}
		Pawn->AimDir = FVector2D(1.f, 0.f);
		Pawn->WeaponFireView.Direction = FVector2D(1.f, 0.f);
		Pawn->RefreshWeaponLoadout();
		Pawn->UpdateWeaponPresentation();
		RestoreView(GameMode);
		const WS2::FEnemyDef* DummyDef = nullptr;
		for (const WS2::FEnemyDef& Candidate : Weapons.Enemies)
		{
			if (Candidate.Id == TEXT("walker"))
			{
				DummyDef = &Candidate;
				break;
			}
		}
		int32 Targets = 0;
		if (DummyDef)
		{
			const FVector2D From = Pawn->GetArenaPos();
			const FVector2D Offsets[] = {FVector2D(120.0, 0.0), FVector2D(180.0, 20.0),
				FVector2D(240.0, -16.0), FVector2D(300.0, 12.0)};
			for (const FVector2D& Offset : Offsets)
			{
				const int32 DummySlot = Crowd->SpawnEnemy(*DummyDef, From + Offset, false, true, 100000.f);
				if (Crowd->Enemies.IsValidIndex(DummySlot))
				{
					AWS2Crowd::FEnemy& Enemy = Crowd->Enemies[DummySlot];
					Enemy.Pos = From + Offset;
					Enemy.Vel = FVector2D::ZeroVector;
					Enemy.Hp = Enemy.MaxHp;
					Enemy.Speed = 0.f;
					Enemy.Damage = 0.f;
					Enemy.DamageScale = 0.f;
					Enemy.Armor = 0.f;
					Enemy.FireTimer = 1e6f;
					Enemy.AbilityTimer = 1e6f;
					Enemy.ChargeCooldown = 1e6f;
					Enemy.MeleeReadyAt = 1e9f;
					Enemy.bTelegraphedShooter = false;
					Enemy.bSpitter = false;
					Enemy.bMortar = false;
					++Targets;
				}
			}
		}
		LiveStartedAt = RealTime;
		LiveSamples = 0;
		LiveMaxStreams = 0;
		LiveMaxStartDelta = 0.f;
		LiveMaxTipDelta = 0.f;
		bLiveSlotSwitched = false;
		LogLine(FString::Printf(TEXT("MUZZLE PROOF LIVE START autofire=2 targets=%d wave=%d"), Targets,
			GameMode.GetDirector() ? GameMode.GetDirector()->GetWave() : 0));
		Stage = 36;
		WaitUntil = RealTime + 1.0f;
		break;
	}
	case 36:
	{
		if (RealTime < WaitUntil)
		{
			return;
		}
		AWS2PlayerPawn* Pawn = GameMode.PlayerPawn;
		if (!Pawn || !Pawn->Weapons.IsValidIndex(1))
		{
			Stage = 10;
			return;
		}
		if (!bLiveSlotSwitched && RealTime - LiveStartedAt >= 3.6f)
		{
			bLiveSlotSwitched = true;
			UWS2WeaponComponent* Switch = Pawn->Weapons[1];
			Switch->SetAutoFireEnabled(false);
			Switch->ClearWeapon();
			Switch->SetWeapon(TEXT("pistol"), 0);
			Switch->SetAutoFireEnabled(true);
			Pawn->RefreshWeaponLoadout();
			Pawn->UpdateWeaponPresentation();
			LogLine(FString::Printf(TEXT("MUZZLE PROOF LIVE SWITCH slot=1 from=loeschwasser to=pistol real=%.3f"), RealTime));
			// The switch frame still carries the old loeschwasser stream for slot 1 in
			// ActiveWeaponFx while slot 1 already has the pistol. Sampling here would
			// record the previous weapon's start frame, not the new loadout's start.
			// Skip this frame and sample the switched loadout after 0.05 s.
			WaitUntil = RealTime + 0.05f;
			break;
		}
		SampleLive(GameMode, RealTime, TEXT("run"));
		if (LiveSamples == 1)
		{
			RequestShot(TEXT("live-two-hoses"));
			Stage = 37;
			WaitUntil = RealTime + 0.03f;
			break;
		}
		if (RealTime - LiveStartedAt >= 7.6f)
		{
			LogLine(FString::Printf(
				TEXT("MUZZLE PROOF LIVE RESULT samples=%d max_streams=%d max_start_delta=%.3f max_tip_delta=%.3f switched=%d"),
				LiveSamples, LiveMaxStreams, LiveMaxStartDelta, LiveMaxTipDelta, bLiveSlotSwitched ? 1 : 0));
			Stage = 10;
			break;
		}
		WaitUntil = RealTime + 0.65f;
		break;
	}
	case 37:
	{
		if (RealTime < WaitUntil || !ShotSettled(RealTime, 2.0f))
		{
			return;
		}
		Stage = 36;
		WaitUntil = RealTime + 0.60f;
		break;
	}
	case 10:
	{
		if (AWS2Crowd* Crowd = GameMode.GetCrowd())
		{
			Crowd->ClearAll();
		}
		RestoreView(GameMode);
		LogLine(FString::Printf(
			TEXT("MUZZLE PROOF RESULT weapons=%d chains=%d fused=%d shots_requested=%d shots_verified=%d live_samples=%d live_max_streams=%d live_max_start_delta=%.3f live_max_tip_delta=%.3f real=%.3f"),
			Db.Weapons.Num(), FMath::Max(0, ChainCursor + 1),
			FMath::Min(FusedCursor + 1, static_cast<int32>(UE_ARRAY_COUNT(MuzzleProofFused))),
			ShotsRequested, ShotsVerified, LiveSamples, LiveMaxStreams, LiveMaxStartDelta, LiveMaxTipDelta,
			RealTime - StartedReal));
		bFinished = true;
		FPlatformMisc::RequestExit(false);
		break;
	}
	default:
		break;
	}
}
