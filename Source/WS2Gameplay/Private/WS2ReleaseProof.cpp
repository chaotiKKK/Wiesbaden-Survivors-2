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
	if (Mode != TEXT("boss") && Mode != TEXT("summoner") && Mode != TEXT("status") && Mode != TEXT("bossability"))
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

	if (Mode == TEXT("status"))
	{
		struct FStatusProof
		{
			bool bSetup = false;
			bool bShot = false;
			bool bQuit = false;
			double FirstSeenReal = 0.0;
			double ShotAtReal = 0.0;
			int32 Spawned = 0;
		};
		static FStatusProof Proof;
		const double RealNow = FPlatformTime::Seconds();
		if (Proof.FirstSeenReal == 0.0)
		{
			Proof.FirstSeenReal = RealNow;
		}
		// Let the map settle and the first wave finish starting before the
		// fixture replaces it with five held enemies.
		if (!Proof.bSetup && RealNow < Proof.FirstSeenReal + 7.0)
		{
			return;
		}
		if (!Proof.bSetup)
		{
			FString ShotPath;
			if (!FParse::Value(FCommandLine::Get(), TEXT("ws2statusglyphshot="), ShotPath) || ShotPath.IsEmpty())
			{
				TraceReleaseProof(TEXT("STATUS PROOF FAIL reason=missing_shot_path"));
				return;
			}
			const WS2::FEnemyDef* Tank = WS2::FDatabase::Get().FindEnemy(TEXT("tank"));
			if (!Tank)
			{
				TraceReleaseProof(TEXT("STATUS PROOF FAIL reason=missing_tank_def"));
				return;
			}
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
			static const TCHAR* StatusNames[5] = { TEXT("poison"), TEXT("burn"), TEXT("slow"), TEXT("mark"), TEXT("stun") };
			// Screen-space layout of the top-down camera: arena +X points up and
			// arena +Y points right. Keep every enemy clear of the top-center
			// objective card and the corner HUD panels.
			static const FVector2D ScreenOffsets[5] = {
				FVector2D(14.4f, -222.6f), FVector2D(-140.8f, -215.1f), FVector2D(-140.8f, -77.9f),
				FVector2D(-140.8f, 103.9f), FVector2D(36.1f, 244.8f) };
			for (int32 Type = 0; Type < 5; ++Type)
			{
				FVector2D SpawnPos = Anchor + ScreenOffsets[Type];
				SpawnPos = Arena->ClampToBounds(SpawnPos, Tank->Radius);
				Arena->ResolveCircle(SpawnPos, Tank->Radius);
				const int32 Slot = SpawnEnemy(*Tank, SpawnPos, false, true);
				if (!Enemies.IsValidIndex(Slot))
				{
					TraceReleaseProof(FString::Printf(TEXT("STATUS PROOF FAIL reason=spawn_failed type=%s"), StatusNames[Type]));
					return;
				}
				FEnemy& Enemy = Enemies[Slot];
				Enemy.MaxHp = 100000.f;
				Enemy.Hp = 100000.f;
				Enemy.Speed = 0.f;
				Enemy.AbilityTimer = 999.f;
				Enemy.FireTimer = 999.f;
				Enemy.MeleeReadyAt = 999.f;
				Enemy.BurnTime = 0.f;
				Enemy.BurnDps = 0.f;
				Enemy.BurnStyle = EWS2WeaponStyle::Count;
				Enemy.SlowTime = 0.f;
				Enemy.SlowStrength = 0.f;
				Enemy.AbilityMarkTime = 0.f;
				Enemy.AbilityStunTime = 0.f;
				Enemy.ShockTime = 0.f;
				switch (Type)
				{
				case 0: Enemy.BurnTime = 999.f; Enemy.BurnStyle = EWS2WeaponStyle::Toxin; break;
				case 1: Enemy.BurnTime = 999.f; Enemy.BurnStyle = EWS2WeaponStyle::Ember; break;
				case 2: Enemy.SlowTime = 999.f; Enemy.SlowStrength = 0.35f; break;
				case 3: Enemy.AbilityMarkTime = 999.f; Enemy.AbilityMarkBonus = 0.2f; break;
				case 4: Enemy.AbilityStunTime = 999.f; break;
				default: break;
				}
				uint8 Flags = 0;
				if (Enemy.BurnTime > 0.f)
				{
					Flags |= Enemy.BurnStyle == EWS2WeaponStyle::Toxin ? 1u : 2u;
				}
				if (Enemy.SlowTime > 0.f) { Flags |= 1u << 2; }
				if (Enemy.AbilityMarkTime > 0.f) { Flags |= 1u << 3; }
				if (Enemy.AbilityStunTime > 0.f || Enemy.ShockTime > 0.f) { Flags |= 1u << 4; }
				TraceReleaseProof(FString::Printf(
					TEXT("STATUS PROOF ENEMY type=%s slot=%d pos=(%.1f,%.1f) radius=%.1f flags=%u"),
					StatusNames[Type], Slot, Enemy.Pos.X, Enemy.Pos.Y, Enemy.Radius, static_cast<uint32>(Flags)));
				++Proof.Spawned;
			}
			TraceReleaseProof(FString::Printf(TEXT("STATUS PROOF SETUP result=%s spawned=%d anchor=(%.1f,%.1f)"),
				Proof.Spawned == 5 ? TEXT("PASS") : TEXT("FAIL"), Proof.Spawned, Anchor.X, Anchor.Y));
			return;
		}
		if (!Proof.bShot && Proof.Spawned == 5 && RealNow >= Proof.FirstSeenReal + 8.2)
		{
			FString ShotPath;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2statusglyphshot="), ShotPath) && !ShotPath.IsEmpty())
			{
				ShotPath = FPaths::ConvertRelativePathToFull(ShotPath);
				IFileManager::Get().MakeDirectory(*FPaths::GetPath(ShotPath), true);
				FScreenshotRequest::RequestScreenshot(ShotPath, true, false);
				Proof.bShot = true;
				Proof.ShotAtReal = RealNow;
				TraceReleaseProof(FString::Printf(TEXT("STATUS PROOF SHOT path=%s"), *ShotPath));
			}
			return;
		}
		if (Proof.bShot && !Proof.bQuit && RealNow >= Proof.ShotAtReal + 1.5 && !FScreenshotRequest::IsScreenshotRequested())
		{
			Proof.bQuit = true;
			TraceReleaseProof(TEXT("STATUS PROOF DONE"));
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
		return;
	}

	if (Mode == TEXT("bossability"))
	{
		struct FBossAbilityProof
		{
			bool bSetup = false;
			int32 Stage = 0;
			int32 Slot = INDEX_NONE;
			int32 Fails = 0;
			double FirstSeenReal = 0.0;
			double At = 0.0;
			double DoneAt = 0.0;
			uint16 SerialBefore = 0;
			float PctBeforePulse = 0.f;
			double CastReal = 0.0;
			FString ProofDir;
		};
		static FBossAbilityProof Proof;
		const double RealNow = FPlatformTime::Seconds();
		if (Proof.FirstSeenReal == 0.0)
		{
			Proof.FirstSeenReal = RealNow;
			if (!FParse::Value(FCommandLine::Get(), TEXT("ws2proofdir="), Proof.ProofDir) || Proof.ProofDir.IsEmpty())
			{
				TraceReleaseProof(TEXT("BOSS ABILITY PROOF FAIL reason=missing_proof_dir"));
				Proof.Stage = 99;
				Proof.DoneAt = RealNow + 0.5;
			}
			else
			{
				Proof.ProofDir = FPaths::ConvertRelativePathToFull(Proof.ProofDir);
			}
		}
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 99 && RealNow >= Proof.DoneAt)
			{
				Proof.Stage = 100;
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		if (!Proof.bSetup)
		{
			if (RealNow < Proof.FirstSeenReal + 7.0)
			{
				return;
			}
			const WS2::FBossDef* BulwarkBoss = WS2::FDatabase::Get().FindBoss(TEXT("kurhaus"));
			if (!BulwarkBoss)
			{
				TraceReleaseProof(TEXT("BOSS ABILITY PROOF FAIL reason=missing_boss"));
				Proof.Stage = 99;
				Proof.DoneAt = RealNow + 0.5;
				return;
			}
			Proof.bSetup = true;
			Director->SetComponentTickEnabled(false);
			ClearAll();
			BossRuntimes.Reset();
			FVector2D Anchor = Target->GetArenaPos();
			if (!FindReleaseProofAnchor(*Arena, 300.f, Anchor))
			{
				Anchor = Target->GetArenaPos();
			}
			Anchor = Arena->ClampToBounds(Anchor, Target->GetRadius());
			Arena->ResolveCircle(Anchor, Target->GetRadius());
			MoveProofPawnTo(*Arena, *Target, Anchor);
			FVector2D SpawnPos = Anchor + FVector2D(-90.f, 0.f);
			Arena->ResolveCircle(SpawnPos, FMath::Max(140.f, BulwarkBoss->Radius * 1.6f));
			Proof.Slot = SpawnBoss(*BulwarkBoss, SpawnPos, 1.f, true, 1.f);
			if (!Enemies.IsValidIndex(Proof.Slot))
			{
				TraceReleaseProof(TEXT("BOSS ABILITY PROOF FAIL reason=spawn_failed"));
				Proof.Stage = 99;
				Proof.DoneAt = RealNow + 0.5;
				return;
			}
			FEnemy& Enemy = Enemies[Proof.Slot];
			Enemy.Speed = 0.f;
			Enemy.FireTimer = 999.f;
			Enemy.BossAbilityTimer = 999.f;
			TraceReleaseProof(FString::Printf(
				TEXT("BOSS ABILITY PROOF SETUP result=PASS slot=%d anchor=(%.1f,%.1f) boss=(%.1f,%.1f) bossId=%s shield=%.1f maxShield=%.1f dir=%s"),
				Proof.Slot, Anchor.X, Anchor.Y, SpawnPos.X, SpawnPos.Y, *BulwarkBoss->Id, Enemy.Shield, Enemy.MaxShield, *Proof.ProofDir));
			Proof.Stage = 1;
			Proof.At = RealNow + 0.90;
			return;
		}
		if (!Enemies.IsValidIndex(Proof.Slot))
		{
			TraceReleaseProof(TEXT("BOSS ABILITY PROOF FAIL reason=boss_lost"));
			Proof.Stage = 99;
			Proof.DoneAt = RealNow + 0.5;
			return;
		}
		const auto RequestShot = [&](const TCHAR* FileName)
		{
			const FString Path = FPaths::Combine(Proof.ProofDir, FileName);
			IFileManager::Get().MakeDirectory(*Proof.ProofDir, true);
			FScreenshotRequest::RequestScreenshot(Path, true, false);
			TraceReleaseProof(FString::Printf(TEXT("BOSS ABILITY PROOF SHOT file=%s path=%s"), FileName, *Path));
		};
		const auto LayerCount = [this](int32 Index) -> int32
		{
			return BossShieldLayers.IsValidIndex(Index) && BossShieldLayers[Index] ? BossShieldLayers[Index]->GetInstanceCount() : -1;
		};
		const AWS2GameState* Net = World->GetGameState<AWS2GameState>();
		const bool bShotBusy = FScreenshotRequest::IsScreenshotRequested();
		FEnemy& Enemy = Enemies[Proof.Slot];
		switch (Proof.Stage)
		{
		case 1:
			if (RealNow < Proof.At || bShotBusy)
			{
				return;
			}
			{
				const bool bActive = Enemy.Shield > 0.f && Net && Net->bBossAlive &&
					Net->BossAbilityName == TEXT("SCHILDWALL") && !Net->BossAbilityEffect.IsEmpty() &&
					Net->BossShieldPct > 0.f && Net->Toast.Contains(TEXT("SCHILDWALL")) &&
					Net->Toast.Contains(TEXT("Schild absorbiert"));
				if (!bActive) ++Proof.Fails;
				TraceReleaseProof(FString::Printf(
					TEXT("BOSS ABILITY PROOF ACTIVE result=%s boss=%s ability=%s shieldPct=%.2f toast=\"%s\" effect=\"%s\" shield=%.1f maxShield=%.1f ring=%d fill=%d pulse=%d sparks=%d"),
					bActive ? TEXT("PASS") : TEXT("FAIL"), Net ? *Net->BossName : TEXT(""), Net ? *Net->BossAbilityName : TEXT(""),
					Net ? Net->BossShieldPct : 0.f, Net ? *Net->Toast : TEXT(""), Net ? *Net->BossAbilityEffect : TEXT(""),
					Enemy.Shield, Enemy.MaxShield, LayerCount(0), LayerCount(1), LayerCount(2), LayerCount(3)));
			}
			RequestShot(TEXT("bossability_active.png"));
			Proof.At = RealNow + 0.50;
			Proof.Stage = 2;
			return;
		case 2:
			if (RealNow < Proof.At || bShotBusy)
			{
				return;
			}
			Proof.PctBeforePulse = Net ? Net->BossShieldPct : 0.f;
			Proof.SerialBefore = Enemy.ShieldPulseSerial;
			Enemy.BossAbilityTimer = 0.f;
			Enemy.FireTimer = 999.f;
			Enemy.BossAttack.Reset();
			Enemy.ActiveBossCharge.Reset();
			Proof.Stage = 3;
			Proof.CastReal = 0.0;
			return;
		case 3:
			if (Enemy.ShieldPulseSerial == Proof.SerialBefore)
			{
				if (RealNow > Proof.FirstSeenReal + 25.0)
				{
					++Proof.Fails;
					TraceReleaseProof(TEXT("BOSS ABILITY PROOF PULSE FAIL reason=no_cast"));
					Proof.Stage = 99;
					Proof.DoneAt = RealNow + 0.5;
				}
				return;
			}
			if (Proof.CastReal == 0.0)
			{
				Proof.CastReal = RealNow;
			}
			if (RealNow < Proof.CastReal + 0.16 || bShotBusy)
			{
				return;
			}
			{
				const bool bPulseOk = Net && Net->BossShieldPct > Proof.PctBeforePulse &&
					Net->Toast.Contains(TEXT("SCHILDWALL")) && Net->Toast.Contains(TEXT("Schild absorbiert")) &&
					Net->Toast.Contains(TEXT("Puls +6 %")) && LayerCount(2) > 0;
				if (!bPulseOk) ++Proof.Fails;
				TraceReleaseProof(FString::Printf(
					TEXT("BOSS ABILITY PROOF PULSE result=%s pulseSerial=%d shieldPct=%.2f beforePct=%.2f toast=\"%s\" shield=%.1f maxShield=%.1f ring=%d fill=%d pulse=%d sparks=%d"),
					bPulseOk ? TEXT("PASS") : TEXT("FAIL"), static_cast<int32>(Enemy.ShieldPulseSerial),
					Net ? Net->BossShieldPct : 0.f, Proof.PctBeforePulse, Net ? *Net->Toast : TEXT(""),
					Enemy.Shield, Enemy.MaxShield, LayerCount(0), LayerCount(1), LayerCount(2), LayerCount(3)));
			}
			RequestShot(TEXT("bossability_pulse.png"));
			Proof.At = RealNow + 0.50;
			Proof.Stage = 4;
			return;
		case 4:
			if (RealNow < Proof.At || bShotBusy)
			{
				return;
			}
			{
				Proof.SerialBefore = Enemy.ShieldBreakSerial;
				Enemy.BossAbilityTimer = 999.f;
				Enemy.FireTimer = 999.f;
				Enemy.BossAttack.Reset();
				Enemy.ActiveBossCharge.Reset();
				const float BreakDamage = Enemy.Shield + 1.f;
				DamageEnemy(Proof.Slot, BreakDamage, false, FVector2D::ZeroVector, 0.f, FString(),
					0.f, 0.f, 0.f, 0.f, true, EWS2WeaponStyle::Brass, nullptr, nullptr, false, FString(), 0.f);
			}
			Proof.CastReal = RealNow;
			Proof.Stage = 5;
			return;
		case 5:
			if (RealNow < Proof.CastReal + 0.20 || bShotBusy)
			{
				return;
			}
			{
				const bool bEndOk = Enemy.Shield <= 0.001f && Enemy.ShieldBreakSerial > Proof.SerialBefore &&
					Net && Net->BossShieldPct <= 0.001f && LayerCount(1) == 0 && LayerCount(2) > 0;
				if (!bEndOk) ++Proof.Fails;
				TraceReleaseProof(FString::Printf(
					TEXT("BOSS ABILITY PROOF END result=%s breakSerial=%d shield=%.2f shieldPct=%.2f ability=%s toast=\"%s\" ring=%d fill=%d pulse=%d sparks=%d"),
					bEndOk ? TEXT("PASS") : TEXT("FAIL"), static_cast<int32>(Enemy.ShieldBreakSerial), Enemy.Shield,
					Net ? Net->BossShieldPct : 0.f, Net ? *Net->BossAbilityName : TEXT(""), Net ? *Net->Toast : TEXT(""),
					LayerCount(0), LayerCount(1), LayerCount(2), LayerCount(3)));
			}
			RequestShot(TEXT("bossability_end.png"));
			Proof.At = RealNow + 0.50;
			Proof.Stage = 6;
			return;
		case 6:
			if (RealNow < Proof.At || bShotBusy)
			{
				return;
			}
			TraceReleaseProof(FString::Printf(TEXT("BOSS ABILITY PROOF RESULT result=%s fails=%d"),
				Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails));
			Proof.Stage = 99;
			Proof.DoneAt = RealNow + 0.45;
			return;
		default:
			return;
		}
	}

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
