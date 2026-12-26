#include "WS2Crowd.h"

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"

namespace
{
	bool FindSharedImpactPosition(const AWS2Arena& Arena, const FVector2D& Host, const FVector2D& Client,
		float Radius, const FVector2D* Avoid, FVector2D& Position)
	{
		const FVector2D Middle = (Host + Client) * 0.5;
		const double PawnGap = FMath::Max(54.0, Radius + 28.0);
		const double SearchRadii[] = {80.0, 128.0, 176.0, 224.0, 272.0, 320.0};
		for (const double Distance : SearchRadii)
		{
			for (int32 Heading = 0; Heading < 12; ++Heading)
			{
				const double Angle = Heading * UE_PI / 6.0;
				FVector2D Candidate = Middle + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Distance;
				const double HostDistance = FVector2D::Distance(Host, Candidate);
				const double ClientDistance = FVector2D::Distance(Client, Candidate);
				if (FMath::Min(HostDistance, ClientDistance) >= PawnGap
					&& FMath::Max(HostDistance, ClientDistance) <= 460.0
					&& (!Avoid || FVector2D::Distance(*Avoid, Candidate) >= 70.0)
					&& !Arena.ResolveCircle(Candidate, Radius + 5.0f)
					&& Arena.GetPoisonDpsAt(Candidate) <= 0.f)
				{
					Position = Candidate;
					return true;
				}
			}
		}
		return false;
	}
}

void AWS2Crowd::TickCameraImpactProof(float ElapsedSeconds)
{
	static const bool bRequested = []()
	{
		int32 Enabled = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2cameraimpactproof="), Enabled) && Enabled > 0;
	}();
	if (!bRequested || !HasAuthority() || !Arena || !GameMode || CameraImpactProofCasesDone >= 2)
	{
		return;
	}

	const bool bBoss = CameraImpactProofCasesDone == 1;
	const float TriggerTime = bBoss ? 4.65f : 1.15f;
	const TArray<AWS2PlayerPawn*>& Pawns = GameMode->GetPlayerPawns();
	if (ElapsedSeconds < TriggerTime || Pawns.Num() < 2 || !IsValid(Pawns[0]) || !IsValid(Pawns[1]))
	{
		return;
	}

	const TCHAR* Kind = bBoss ? TEXT("boss-down") : TEXT("elite-down");

	const WS2::FDatabase& Data = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Runner = Data.FindEnemy(TEXT("runner"));
	const WS2::FBossDef* Boss = bBoss ? Data.FindBoss(TEXT("thermalquelle")) : nullptr;
	if (!Runner || (bBoss && !Boss))
	{
		++CameraImpactProofCasesDone;
		WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT PROOF ERROR kind=%s reason=missing_definition"), Kind));
		return;
	}

	// Boss debug path only: bring the two debug pawns within reach of each other at the arena centre.
	// The shared-spot search needs both pawns within 460 units; the pawns can start far apart.
	if (bBoss && FVector2D::Distance(Pawns[0]->GetArenaPos(), Pawns[1]->GetArenaPos()) > 300.0)
	{
		const FVector2D Center = Arena->GetCenter();
		const FVector2D Offset(120.0, 0.0);
		Pawns[0]->SetActorLocation(FVector(Arena->ArenaToWorld(Center - Offset), 42.0), false, nullptr, ETeleportType::TeleportPhysics);
		Pawns[1]->SetActorLocation(FVector(Arena->ArenaToWorld(Center + Offset), 42.0), false, nullptr, ETeleportType::TeleportPhysics);
	}

	const FVector2D Host = Pawns[0]->GetArenaPos();
	const FVector2D Client = Pawns[1]->GetArenaPos();
	FVector2D StrongPosition;
	if (!FindSharedImpactPosition(*Arena, Host, Client, bBoss ? Boss->Radius : Runner->Radius, nullptr, StrongPosition))
	{
		// Wait for a free spot; give up after 12 s and count the case as done so the run ends.
		if (ElapsedSeconds < TriggerTime + 12.0f)
		{
			return;
		}
		++CameraImpactProofCasesDone;
		WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT PROOF ERROR kind=%s reason=no_shared_space"), Kind));
		return;
	}
	++CameraImpactProofCasesDone;
	const int32 Strong = bBoss ? SpawnBoss(*Boss, StrongPosition, 1.f) : SpawnEnemy(*Runner, StrongPosition, true, true);
	if (!Enemies.IsValidIndex(Strong))
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT PROOF ERROR kind=%s reason=strong_spawn"), Kind));
		return;
	}

	// The production boss spawner may also depenetrate against nearby enemies.
	StrongPosition = Enemies[Strong].Pos;
	FVector2D WeakPosition;
	if (!FindSharedImpactPosition(*Arena, Host, Client, Runner->Radius, &StrongPosition, WeakPosition))
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT PROOF ERROR kind=%s reason=no_weak_space"), Kind));
		return;
	}
	const int32 Weak = SpawnEnemy(*Runner, WeakPosition, false, true);
	if (!Enemies.IsValidIndex(Weak))
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT PROOF ERROR kind=%s reason=weak_spawn"), Kind));
		return;
	}

	const FVector2D WorldOrigin = Arena->ArenaToWorld(StrongPosition);
	const FVector2D WeakOrigin = Arena->ArenaToWorld(Enemies[Weak].Pos);
	WS2PackageTrace::Write(FString::Printf(
		TEXT("CAMERA IMPACT FIXTURE kind=%s origin=(%.1f,%.1f) weak=(%.1f,%.1f)"),
		Kind, WorldOrigin.X, WorldOrigin.Y, WeakOrigin.X, WeakOrigin.Y));
	// Boss debug path only: the phase floor keeps a boss above its next threshold, so start the
	// defeat from its last phase. The kill still goes through ordinary damage and defeat arbitration.
	if (bBoss && Enemies.IsValidIndex(Strong))
	{
		Enemies[Strong].Phase = Boss->Phases.Num() - 1;
	}
	// Generate both effects through ordinary damage and defeat arbitration.
	DamageEnemy(Strong, 100000.f, false, FVector2D::ZeroVector, 0.f);
	DamageEnemy(Weak, 100000.f, false, FVector2D::ZeroVector, 0.f);
}

// Evidence fixture for the two kinds the default fixture does not produce:
//   -ws2cameraimpactkind=kill      one ordinary runner defeated (EWS2CameraImpactKind::Kill)
//   -ws2cameraimpactkind=elitehit  one elite runner hit but not defeated (EliteHit)
// Runs once, after the default cases, and only with -ws2cameraimpactproof=<n>.
void AWS2Crowd::TickCameraImpactKindProof(float ElapsedSeconds)
{
	static const FString Kind = []()
	{
		FString Value;
		FParse::Value(FCommandLine::Get(), TEXT("ws2cameraimpactkind="), Value);
		if (!Value.Equals(TEXT("kill"), ESearchCase::IgnoreCase) && !Value.Equals(TEXT("elitehit"), ESearchCase::IgnoreCase))
		{
			return FString();
		}
		return Value;
	}();
	static bool bDone = false;
	if (Kind.IsEmpty() || bDone || !HasAuthority() || !Arena || !GameMode)
	{
		return;
	}
	if (ElapsedSeconds < 1.15f)
	{
		return;
	}

	const bool bKill = Kind.Equals(TEXT("kill"), ESearchCase::IgnoreCase);
	const bool bEliteHit = !bKill;
	const TCHAR* Label = bKill ? TEXT("kill") : TEXT("elite-hit");

	const TArray<AWS2PlayerPawn*>& Pawns = GameMode->GetPlayerPawns();
	if (Pawns.Num() < 1 || !IsValid(Pawns[0]))
	{
		return;
	}

	const WS2::FDatabase& Data = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Runner = Data.FindEnemy(TEXT("runner"));
	if (!Runner)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT KIND PROOF ERROR kind=%s reason=missing_definition"), Label));
		return;
	}

	const FVector2D Host = Pawns[0]->GetArenaPos();
	const FVector2D Client = Pawns.Num() > 1 && IsValid(Pawns[1]) ? Pawns[1]->GetArenaPos() : Host;
	FVector2D Position;
	if (!FindSharedImpactPosition(*Arena, Host, Client, Runner->Radius, nullptr, Position))
	{
		if (ElapsedSeconds < 12.0f)
		{
			return;
		}
		bDone = true;
		WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT KIND PROOF ERROR kind=%s reason=no_shared_space"), Label));
		return;
	}
	bDone = true;
	const int32 Index = SpawnEnemy(*Runner, Position, bEliteHit, true);
	if (!Enemies.IsValidIndex(Index))
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT KIND PROOF ERROR kind=%s reason=spawn"), Label));
		return;
	}

	WS2PackageTrace::Write(FString::Printf(
		TEXT("CAMERA IMPACT KIND FIXTURE kind=%s origin=(%.1f,%.1f)"),
		Label, Position.X, Position.Y));
	// Kill: lethal damage through ordinary defeat arbitration. Elite-hit: a small non-lethal hit.
	DamageEnemy(Index, bKill ? 100000.f : 1.f, false, FVector2D::ZeroVector, 0.f);
}
