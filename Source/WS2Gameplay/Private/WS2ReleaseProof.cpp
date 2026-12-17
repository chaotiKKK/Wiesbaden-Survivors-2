#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2ReleaseProof, Log, All);

namespace
{
	void TraceReleaseProof(const FString& Line)
	{
		UE_LOG(LogWS2ReleaseProof, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	}

	const FString& ReleaseProofMode()
	{
		static const FString Mode = []()
		{
			FString Value;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2proof="), Value))
			{
				return Value;
			}
			return FString();
		}();
		return Mode;
	}

	void MoveProofPawnTo(AWS2Arena& Arena, AWS2PlayerPawn& Pawn, const FVector2D& ArenaPos)
	{
		const FVector2D World = Arena.ArenaToWorld(ArenaPos);
		Pawn.SetActorLocation(FVector(World.X, World.Y, 42.f), false, nullptr, ETeleportType::TeleportPhysics);
	}

	bool FindReleaseProofAnchor(const AWS2Arena& Arena, float Radius, FVector2D& Out)
	{
		const FVector2D Extent = Arena.GetExtent();
		for (const double Y : {0.0, 0.08, -0.08, 0.16, -0.16, 0.24, -0.24})
		{
			for (const double X : {0.0, 0.08, -0.08, 0.16, -0.16, 0.24, -0.24})
			{
				const FVector2D At = Extent * FVector2D(0.5 + X, 0.5 + Y);
				FVector2D Resolved = At;
				if (!Arena.ResolveCircle(Resolved, Radius) && Arena.GetPoisonDpsAt(At) <= 0.f)
				{
					Out = At;
					return true;
				}
			}
		}
		return false;
	}
}

void AWS2Crowd::StepReleaseProof()
{
	const FString& Mode = ReleaseProofMode();
	if (Mode != TEXT("boss") && Mode != TEXT("summoner"))
	{
		return;
	}
	UWorld* World = GetWorld();
	AWS2GameMode* Game = Cast<AWS2GameMode>(World ? World->GetAuthGameMode() : nullptr);
	if (!World || !Game || !Arena || GetNetMode() != NM_Standalone || !Game->IsRunStarted())
	{
		return;
	}
	const AWS2GameState* NetState = World->GetGameState<AWS2GameState>();
	UWS2WaveDirector* Director = Game->GetDirector();
	if (!NetState || !Director || !Director->IsWaveActive())
	{
		return;
	}
	AWS2PlayerPawn* Target = Game->GetPlayerPawn();
	if (!IsValid(Target))
	{
		return;
	}
	const double Now = World->GetTimeSeconds();

	if (Mode == TEXT("summoner"))
	{
		struct FSummonerProof
		{
			bool bSetup = false;
			int32 Slot = INDEX_NONE;
			FString PendingShot;
		};
		static FSummonerProof Proof;
		static double FirstSeenReal = 0.0;
		if (FirstSeenReal == 0.0)
		{
			FirstSeenReal = FPlatformTime::Seconds();
		}
		if (!Proof.bSetup && FPlatformTime::Seconds() < FirstSeenReal + 8.0)
		{
			// Let the studio splash finish so all telegraph frames show the game.
			return;
		}
		if (!Proof.bSetup)
		{
			Proof.bSetup = true;
			Director->SetComponentTickEnabled(false);
			ClearAll();
			BossRuntimes.Reset();
			FVector2D Anchor = Target->GetArenaPos();
			if (!FindReleaseProofAnchor(*Arena, 260.f, Anchor))
			{
				Anchor = Target->GetArenaPos();
			}
			Anchor = Arena->ClampToBounds(Anchor, Target->GetRadius());
			Arena->ResolveCircle(Anchor, Target->GetRadius());
			MoveProofPawnTo(*Arena, *Target, Anchor);
			const WS2::FEnemyDef* Summoner = WS2::FDatabase::Get().FindEnemy(TEXT("summoner"));
			if (!Summoner)
			{
				TraceReleaseProof(TEXT("SUMMONER PROOF result=FAIL reason=missing_def"));
				return;
			}
			FVector2D SpawnPos = Anchor + FVector2D(40.f, 210.f);
			Arena->ResolveCircle(SpawnPos, Summoner->Radius);
			Proof.Slot = SpawnEnemy(*Summoner, SpawnPos, false, true);
			if (!Enemies.IsValidIndex(Proof.Slot))
			{
				TraceReleaseProof(TEXT("SUMMONER PROOF result=FAIL reason=spawn_failed"));
				return;
			}
			FEnemy& Enemy = Enemies[Proof.Slot];
			// Keep the caster alive and in place so its real cast is captured on
			// screen; the cast itself still runs through UpdateEnemyProfile and
			// QueueTelegraphedSpawn.
			Enemy.MaxHp = 100000.f;
			Enemy.Hp = 100000.f;
			Enemy.Speed = 0.f;
			Enemy.AbilityTimer = 0.f;
			TraceReleaseProof(FString::Printf(
				TEXT("SUMMONER PROOF SETUP result=PASS slot=%d anchor=(%.1f,%.1f) summoner=(%.1f,%.1f) radius=%.1f"),
				Proof.Slot, Anchor.X, Anchor.Y, SpawnPos.X, SpawnPos.Y, Enemy.Radius));
		}
		return;
	}

	// Boss visual proof: every boss of the database is spawned alone in the
	// same clean arena, with idle frames, a charging frame and the live mesh
	// transform, material style and windup logged for each one.
	struct FBossVisualProof
	{
		bool bSetup = false;
		int32 BossIndex = 0;
		int32 Stage = 0;
		int32 Slot = INDEX_NONE;
		double At = 0.0;
		double DoneAt = 0.0;
		FVector2D Anchor = FVector2D::ZeroVector;
		int32 LoggedFrames = 0;
	};
	static FBossVisualProof Proof;
	const TArray<WS2::FBossDef>& Bosses = WS2::FDatabase::Get().Bosses;
	const FString ShotDir = []()
	{
		FString Value;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2proofdir="), Value) && !Value.IsEmpty())
		{
			return FPaths::ConvertRelativePathToFull(Value);
		}
		return FString();
	}();
	if (ShotDir.IsEmpty())
	{
		return;
	}
	auto FindBossMesh = [&](int32 BossIndex) -> UInstancedStaticMeshComponent*
	{
		const int32* MeshIndex = BossToMesh.Find(BossIndex);
		return MeshIndex && BossMeshes.IsValidIndex(*MeshIndex) ? BossMeshes[*MeshIndex] : nullptr;
	};
	auto ReadBossTransform = [&](int32 BossIndex, FTransform& Out) -> bool
	{
		UInstancedStaticMeshComponent* EnemyMesh = FindBossMesh(BossIndex);
		return EnemyMesh && EnemyMesh->GetInstanceCount() > 0 && EnemyMesh->GetInstanceTransform(0, Out, true);
	};
	auto LogBossFrame = [&](const TCHAR* Frame, const TCHAR* Path, int32 BossIndex, int32 Slot, double CaptureAt) -> bool
	{
		if (!Bosses.IsValidIndex(BossIndex) || !Enemies.IsValidIndex(Slot))
		{
			return false;
		}
		const WS2::FBossDef& Def = Bosses[BossIndex];
		UInstancedStaticMeshComponent* EnemyMesh = FindBossMesh(BossIndex);
		FTransform Body;
		if (!EnemyMesh || !ReadBossTransform(BossIndex, Body))
		{
			return false;
		}
		const bool bPainted = PaintedBossMeshes.Contains(BossIndex);
		const bool bTextured = BossSurfaceMIDs.Contains(BossIndex);
		const TCHAR* Style = bPainted ? TEXT("authored") : (bTextured ? TEXT("textured") : TEXT("legacy"));
		const FEnemy& Enemy = Enemies[Slot];
		const FVector2D WorldPos = Arena->ArenaToWorld(Enemy.Pos);
		const float Windup = bPainted || bTextured || Enemy.bBoss ? GetBossWindup(WorldPos, Enemy.Radius) : 0.f;
		const FString MeshName = GetNameSafe(EnemyMesh->GetStaticMesh());
		FString BaseTexPath;
		FString GlowTexPath;
		bool bBaseLoaded = false;
		bool bGlowLoaded = false;
		if (bTextured && MeshName.StartsWith(TEXT("SM_Boss_")))
		{
			const FString Key = MeshName.RightChop(8);
			BaseTexPath = FString::Printf(TEXT("/Game/Art/Bosses/Textures/T_Boss_%s_Base.T_Boss_%s_Base"), *Key, *Key);
			GlowTexPath = FString::Printf(TEXT("/Game/Art/Bosses/Textures/T_Boss_%s_Glow.T_Boss_%s_Glow"), *Key, *Key);
			bBaseLoaded = LoadObject<UTexture2D>(nullptr, *BaseTexPath) != nullptr;
			bGlowLoaded = LoadObject<UTexture2D>(nullptr, *GlowTexPath) != nullptr;
		}
		const FRotator Rot = Body.Rotator();
		const FVector Scale = Body.GetScale3D();
		const FVector Loc = Body.GetLocation();
		const FString Line = FString::Printf(
			TEXT("BOSS PROOF FRAME boss=%s phase=1 frame=%s path=%s style=%s windup=%.3f charge=%.3f paintedCustom=%d mesh=%s material=%s meshMaterial=%s baseTex=%s baseLoaded=%d glowTex=%s glowLoaded=%d loc=(%.2f,%.2f,%.2f) rot=(%.2f,%.2f,%.2f) scale=(%.4f,%.4f,%.4f) at=%.3f"),
			*Def.Id, Frame, Path, Style, Windup, FMath::Clamp(Windup, 0.f, 1.f), bPainted ? 1 : 0,
			*MeshName, *GetNameSafe(EnemyMesh->GetMaterial(0)), *GetPathNameSafe(EnemyMesh->GetMaterial(0)),
			*BaseTexPath, bBaseLoaded ? 1 : 0, *GlowTexPath, bGlowLoaded ? 1 : 0,
			Loc.X, Loc.Y, Loc.Z, Rot.Pitch, Rot.Yaw, Rot.Roll, Scale.X, Scale.Y, Scale.Z, CaptureAt);
		TraceReleaseProof(Line);
		++Proof.LoggedFrames;
		return true;
	};
	auto RequestShot = [&](const FString& Name) -> FString
	{
		const FString Path = FPaths::Combine(ShotDir, FString::Printf(TEXT("boss_%s.png"), *Name));
		IFileManager::Get().MakeDirectory(*ShotDir, true);
		FScreenshotRequest::RequestScreenshot(Path, true, false);
		return Path;
	};

	if (!Proof.bSetup)
	{
		Proof.bSetup = true;
		Director->SetComponentTickEnabled(false);
		ClearAll();
		BossRuntimes.Reset();
		FVector2D Anchor = Target->GetArenaPos();
		if (!FindReleaseProofAnchor(*Arena, 280.f, Anchor))
		{
			Anchor = Target->GetArenaPos();
		}
		Anchor = Arena->ClampToBounds(Anchor, Target->GetRadius());
		Arena->ResolveCircle(Anchor, Target->GetRadius());
		MoveProofPawnTo(*Arena, *Target, Anchor);
		Proof.Anchor = Anchor;
		Proof.At = Now + 0.35;
		TraceReleaseProof(FString::Printf(TEXT("BOSS PROOF START bosses=%d anchor=(%.1f,%.1f) dir=%s"), Bosses.Num(),
			Anchor.X, Anchor.Y, *ShotDir));
		return;
	}

	if (Proof.Stage >= 99)
	{
		if (Now >= Proof.DoneAt && !FScreenshotRequest::IsScreenshotRequested())
		{
			TraceReleaseProof(FString::Printf(TEXT("BOSS PROOF DONE bosses=%d frames=%d"), Bosses.Num(), Proof.LoggedFrames));
			Proof.Stage = 100;
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
		return;
	}
	if (Proof.Stage == 100 || !Bosses.IsValidIndex(Proof.BossIndex))
	{
		return;
	}
	const WS2::FBossDef& Def = Bosses[Proof.BossIndex];
	const FString SafeId = Def.Id.ToLower();
	const bool bShotBusy = FScreenshotRequest::IsScreenshotRequested();
	switch (Proof.Stage)
	{
	case 0:
		if (Now >= Proof.At && !bShotBusy)
		{
			ClearAll();
			BossRuntimes.Reset();
			FVector2D SpawnPos = Proof.Anchor + FVector2D(-70.f, 150.f);
			Arena->ResolveCircle(SpawnPos, FMath::Max(140.f, Def.Radius * 1.6f));
			Proof.Slot = SpawnBoss(Def, SpawnPos, 1.f);
			if (!Enemies.IsValidIndex(Proof.Slot))
			{
				TraceReleaseProof(FString::Printf(TEXT("BOSS PROOF FAIL boss=%s reason=spawn_failed"), *Def.Id));
				Proof.Stage = 99;
				Proof.DoneAt = Now + 0.5;
				return;
			}
			TraceReleaseProof(FString::Printf(TEXT("BOSS PROOF SPAWN boss=%s slot=%d at=(%.1f,%.1f) hp=%.0f radius=%.1f phases=%d"),
				*Def.Id, Proof.Slot, SpawnPos.X, SpawnPos.Y, Enemies[Proof.Slot].MaxHp, Enemies[Proof.Slot].Radius, Def.Phases.Num()));
			// The first spawn of a session warms the render path; give it a
			// little longer so the first idle frame shows the boss reliably.
			Proof.At = Now + (Proof.BossIndex == 0 ? 0.9 : 0.28);
			Proof.Stage = 1;
		}
		return;
	case 1:
		if (Now >= Proof.At && !bShotBusy)
		{
			const FEnemy& Enemy = Enemies[Proof.Slot];
			const float Windup = GetBossWindup(Arena->ArenaToWorld(Enemy.Pos), Enemy.Radius);
			if (Windup >= 0.02f)
			{
				return;
			}
			const FString Path = RequestShot(SafeId + TEXT("_idle_a"));
			LogBossFrame(TEXT("idle_a"), *Path, Proof.BossIndex, Proof.Slot, Now);
			Proof.At = Now + 0.42;
			Proof.Stage = 2;
		}
		return;
	case 2:
		if (Now >= Proof.At && !bShotBusy)
		{
			const FEnemy& Enemy = Enemies[Proof.Slot];
			const float Windup = GetBossWindup(Arena->ArenaToWorld(Enemy.Pos), Enemy.Radius);
			if (Windup >= 0.02f)
			{
				return;
			}
			const FString Path = RequestShot(SafeId + TEXT("_idle_b"));
			LogBossFrame(TEXT("idle_b"), *Path, Proof.BossIndex, Proof.Slot, Now);
			Proof.Stage = 3;
		}
		return;
	case 3:
		if (!bShotBusy)
		{
			const FEnemy& Enemy = Enemies[Proof.Slot];
			const float Windup = GetBossWindup(Arena->ArenaToWorld(Enemy.Pos), Enemy.Radius);
			if (Windup >= 0.30f)
			{
				const FString Path = RequestShot(SafeId + TEXT("_charge"));
				LogBossFrame(TEXT("charge"), *Path, Proof.BossIndex, Proof.Slot, Now);
				Proof.At = Now + 0.42;
				Proof.Stage = 4;
			}
		}
		return;
	case 4:
		if (Now >= Proof.At && !bShotBusy)
		{
			++Proof.BossIndex;
			Proof.Slot = INDEX_NONE;
			Proof.At = Now + 0.18;
			Proof.Stage = Proof.BossIndex >= Bosses.Num() ? 99 : 0;
			if (Proof.BossIndex >= Bosses.Num())
			{
				Proof.DoneAt = Now + 0.55;
			}
		}
		return;
	default:
		return;
	}
}
