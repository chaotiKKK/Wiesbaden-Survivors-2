#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2GameMode.h"
#include "WS2PackageTrace.h"
#include "WS2StatusGlyphs.h"

namespace
{
	bool EnemyMotionTraceEnabled()
	{
		static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2enemymotiontrace"));
		return bTrace;
	}

	constexpr int32 MaxTracedEnemyLives = 8;
}

WS2SnapshotMotion::FPose AWS2Crowd::ClientEnemyPose(const FWS2NetEnemy& Enemy) const
{
	const bool bTracksHeading = Enemy.bBoss
		? PaintedBossMeshes.Contains(Enemy.BossIndex) : FacingEnemyMeshes.Contains(Enemy.DefIndex);
	return {Enemy.WorldPos, bTracksHeading ? FRotator::DecompressAxisFromByte(Enemy.FacingYaw) : 0.0};
}

void AWS2Crowd::BeginClientEnemySnapshot()
{
	using namespace WS2SnapshotMotion;
	bClientEnemySnapshotPending = false;
	const double ArrivalAt = GetWorld()->GetTimeSeconds();
	EnemyBlendDuration = BlendDuration(PreviousEnemySampleAt, NetEnemies.SampleAt,
		PreviousEnemyArrivalAt, ArrivalAt);
	PreviousEnemySampleAt = NetEnemies.SampleAt;
	PreviousEnemyArrivalAt = ArrivalAt;
	EnemyBlendAge = 0.0;

	ClientSnapshotLives.Reset();
	EnemyBlendOrigins.Reset(NetEnemies.Rows.Num());
	for (const FWS2NetEnemy& Enemy : NetEnemies.Rows)
	{
		ClientSnapshotLives.Add(Enemy.Life);
		const FClientEnemyTrack* Track = ClientEnemyTracks.Find(Enemy.Life);
		EnemyBlendOrigins.Add(EnemyBlendOrigin(ClientEnemyPose(Enemy), Track ? &Track->Displayed : nullptr));
		// Pressure gain triggers the same short visual pulse as on the host; the
		// byte itself arrives in the existing enemy snapshot (no extra net field).
		const uint8* KnownPct = ClientBreschePct.Find(Enemy.Life);
		if (Enemy.BreschePct == 0)
		{
			ClientBreschePulseUntil.Remove(Enemy.Life);
		}
		else if (!KnownPct || Enemy.BreschePct > *KnownPct)
		{
			ClientBreschePulseUntil.Add(Enemy.Life, ArrivalAt + WS2StatusGlyphs::PressurePulseSeconds);
		}
		ClientBreschePct.Add(Enemy.Life, Enemy.BreschePct);
	}
	for (auto It = ClientBreschePct.CreateIterator(); It; ++It)
	{
		if (!ClientSnapshotLives.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}
	for (auto It = ClientBreschePulseUntil.CreateIterator(); It; ++It)
	{
		if (!ClientSnapshotLives.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}

	TArray<int32> Retired;
	for (auto& Pair : ClientEnemyMeshes)
	{
		FClientEnemyMesh& Batch = Pair.Value;
		Retired.Reset();
		for (int32 Index = Batch.Lives.Num() - 1; Index >= 0; --Index)
		{
			if (!ClientSnapshotLives.Contains(Batch.Lives[Index]))
			{
				Retired.Add(Index);
			}
		}
		if (Retired.IsEmpty())
		{
			continue;
		}
		if (Retired.Num() == Batch.Lives.Num() || !Pair.Key->RemoveInstances(Retired, true))
		{
			Pair.Key->ClearInstances();
			for (uint64 Life : Batch.Lives)
			{
				ClientEnemyTracks.Remove(Life);
			}
			Batch.Lives.Reset();
			Batch.Transforms.Reset();
			continue;
		}
		// The ISM and the CPU buffers remove the same descending indices by swapping the tail.
		for (int32 Index : Retired)
		{
			ClientEnemyTracks.Remove(Batch.Lives[Index]);
			Batch.Lives.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			Batch.Transforms.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			if (Batch.Lives.IsValidIndex(Index))
			{
				ClientEnemyTracks.FindChecked(Batch.Lives[Index]).InstanceIndex = Index;
			}
		}
	}

	for (auto It = EnemyGaits.CreateIterator(); It; ++It)
	{
		if (!ClientSnapshotLives.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}

	if (EnemyMotionTraceEnabled())
	{
		const double Now = GetWorld()->GetTimeSeconds();
		for (auto It = TracedEnemyMotionLives.CreateIterator(); It; ++It)
		{
			if (!ClientSnapshotLives.Contains(It.Key()))
			{
				WS2PackageTrace::Write(FString::Printf(
					TEXT("ENEMY MOTION LIFE frame=%llu time=%.6f snapshot=%.6f life=%llu def=%d phase=retire"),
					GFrameCounter, Now, NetEnemies.SampleAt, It.Key(), It.Value()));
				It.RemoveCurrent();
			}
		}
		WS2PackageTrace::Write(FString::Printf(TEXT("ENEMY MOTION SNAPSHOT time=%.6f snapshot=%.6f alive=%d"),
			Now, NetEnemies.SampleAt, NetEnemies.Rows.Num()));
	}
}

int32 AWS2Crowd::SubmitClientEnemyBody(UInstancedStaticMeshComponent& Mesh, const FWS2NetEnemy& Enemy,
	const FTransform& Transform, float VisualYaw)
{
	FClientEnemyMesh& Batch = ClientEnemyMeshes.FindOrAdd(&Mesh);
	FClientEnemyTrack& Track = ClientEnemyTracks.FindOrAdd(Enemy.Life);
	if (Track.InstanceIndex == INDEX_NONE)
	{
		Mesh.SetRemoveSwap();
		const int32 Index = Mesh.AddInstance(Transform, false);
		if (Index == INDEX_NONE)
		{
			ClientEnemyTracks.Remove(Enemy.Life);
			return INDEX_NONE;
		}
		Track.Mesh = &Mesh;
		Track.InstanceIndex = Index;
		Batch.Lives.Add(Enemy.Life);
		Batch.Transforms.Add(Transform);
		if (EnemyMotionTraceEnabled() && TracedEnemyMotionLives.Num() < MaxTracedEnemyLives
			&& !TracedEnemyMotionLives.Contains(Enemy.Life))
		{
			TracedEnemyMotionLives.Add(Enemy.Life, Enemy.DefIndex);
			WS2PackageTrace::Write(FString::Printf(
				TEXT("ENEMY MOTION LIFE frame=%llu time=%.6f snapshot=%.6f life=%llu def=%d phase=born"),
				GFrameCounter, GetWorld()->GetTimeSeconds(), NetEnemies.SampleAt, Enemy.Life, Enemy.DefIndex));
		}
	}
	else
	{
		FTransform& Existing = Batch.Transforms[Track.InstanceIndex];
		if (!Existing.Equals(Transform, UE_SMALL_NUMBER))
		{
			Existing = Transform;
			Batch.bTransformsDirty = true;
		}
	}
	const FVector Location = Transform.GetLocation();
	Track.Displayed = {FVector(Location.X, Location.Y, 0.0), VisualYaw};
	return Track.InstanceIndex;
}

void AWS2Crowd::RenderClientEnemies(float DeltaSeconds)
{
	using namespace WS2SnapshotMotion;
	const bool bNewSnapshot = bClientEnemySnapshotPending;
	const bool bTrace = EnemyMotionTraceEnabled();
	// A blend can end before a new body finishes its 0.25 s spawn rise. Keep
	// rendering those bodies until the rise is done, even without a new
	// snapshot, so the client never leaves a half-scaled body on screen.
	bool bSpawnSettling = false;
	if (!bNewSnapshot && GetWorld())
	{
		const double Now = GetWorld()->GetTimeSeconds();
		for (const TPair<uint64, FEnemyGaitState>& Pair : EnemyGaits)
		{
			if (Pair.Value.FirstSeenAt > 0.0 && Now - Pair.Value.FirstSeenAt < 0.25)
			{
				bSpawnSettling = true;
				break;
			}
		}
	}
	if (bNewSnapshot)
	{
		BeginClientEnemySnapshot();
	}
	else if (NetEnemies.Rows.IsEmpty() ||
		(EnemyBlendAge >= EnemyBlendDuration && !bTrace && !bSpawnSettling))
	{
		return;
	}

	BeginHitFeedbackFrame();
	// Guests draw the same party badges from the replicated snapshot; the
	// faction comes from the def index, so no extra network field is needed.
	EnsureFactionBadges();
	EnsureEnemyStatusMeshes();
	EnemyBlendAge = FMath::Min(EnemyBlendAge + DeltaSeconds, EnemyBlendDuration);
	const double Alpha = Progress(EnemyBlendAge, EnemyBlendDuration);
	const FVector Camera = GetCueProjectionOrigin();
	const bool bTraceFacing = bNewSnapshot && !bNetVerifyVisualFacingLogged && AWS2GameMode::IsNetVerifyRequested();
	uint16 FacingMask = 0;
	int32 FacingCount = 0;
	const double ClientNow = GetWorld()->GetTimeSeconds();
	for (int32 Index = 0; Index < NetEnemies.Rows.Num(); ++Index)
	{
		const FWS2NetEnemy& Enemy = NetEnemies.Rows[Index];
		const FPose Pose = Interpolate(EnemyBlendOrigins[Index], ClientEnemyPose(Enemy), Alpha);
		RenderEnemy(FVector2D(Pose.Position), Enemy.Radius, Enemy.DefIndex, Enemy.BossIndex, Enemy.bBoss,
			Enemy.Flash, Enemy.HitFeedbackHeading, Pose.Heading, Enemy.HealPose, Enemy.RangedPose, Index, Camera, &Enemy, Enemy.StatusFlags,
			Enemy.ShieldPct > 0 ? static_cast<float>(Enemy.ShieldPct) / 255.f : 0.f,
			Enemy.ShieldPulseSerial, Enemy.ShieldBreakSerial,
			Enemy.BreschePct > 0 ? WS2StatusGlyphs::DecodePressurePct(Enemy.BreschePct) : 0.f,
			WS2StatusGlyphs::PressurePulseEnvelope(static_cast<float>(ClientBreschePulseUntil.FindRef(Enemy.Life) - ClientNow)),
            Enemy.HitFeedbackStyle, Enemy.bElite, Enemy.HitFeedbackVariant);
		if (!Enemy.bBoss)
		{
			RenderFactionBadge(FVector2D(Pose.Position), Enemy.Radius, Enemy.DefIndex);
		}
		if (bTraceFacing && !Enemy.bBoss && FacingEnemyMeshes.Contains(Enemy.DefIndex))
		{
			++FacingCount;
			FacingMask |= 1 << (Enemy.FacingYaw / 16);
		}
	}
	FlushHitFeedbackMeshes();
	FlushInstanceLayers(EnemyInstanceLayers);
	for (auto& Pair : ClientEnemyMeshes)
	{
		FClientEnemyMesh& Batch = Pair.Value;
		if (Batch.bTransformsDirty && !Batch.Transforms.IsEmpty())
		{
			Pair.Key->BatchUpdateInstancesTransforms(0, Batch.Transforms, false, false, true);
			Batch.bTransformsDirty = false;
		}
	}
	if (bTraceFacing && FacingCount >= 3 && (FacingMask & (FacingMask - 1)) != 0)
	{
		bNetVerifyVisualFacingLogged = true;
		WS2PackageTrace::Write(FString::Printf(TEXT("ENEMY VISUAL NET role=client submitted=%d facingMask=%04x"),
			FacingCount, FacingMask));
	}

	if (bTrace)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		for (int32 Index = 0; Index < NetEnemies.Rows.Num(); ++Index)
		{
			const FWS2NetEnemy& Enemy = NetEnemies.Rows[Index];
			const FClientEnemyTrack* Track = ClientEnemyTracks.Find(Enemy.Life);
			FTransform Submitted;
			if (!Track || !TracedEnemyMotionLives.Contains(Enemy.Life)
				|| !Track->Mesh->GetInstanceTransform(Track->InstanceIndex, Submitted, false))
			{
				continue;
			}
			const FPose Target = ClientEnemyPose(Enemy);
			const FPose& Origin = EnemyBlendOrigins[Index];
			const FVector Shown = Submitted.GetLocation();
			const bool bTank = !Enemy.bBoss && Enemy.DefIndex == TankMeshDefIndex && FacingEnemyMeshes.Contains(Enemy.DefIndex);
			const double ShownYaw = FMath::UnwindDegrees(Submitted.Rotator().Yaw + (bTank ? 90.0 : 0.0));
			WS2PackageTrace::Write(FString::Printf(
				TEXT("ENEMY MOTION SAMPLE frame=%llu time=%.6f snapshot=%.6f life=%llu def=%d shown=(%.3f,%.3f) target=(%.3f,%.3f) from=(%.3f,%.3f) alpha=%.3f yaw=%.3f targetYaw=%.3f fromYaw=%.3f"),
				GFrameCounter, Now, NetEnemies.SampleAt, Enemy.Life, Enemy.DefIndex, Shown.X, Shown.Y,
				Target.Position.X, Target.Position.Y, Origin.Position.X, Origin.Position.Y,
				Alpha, ShownYaw, Target.Heading, Origin.Heading));
		}
	}
}
