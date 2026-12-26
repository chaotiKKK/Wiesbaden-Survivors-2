#include "WS2Crowd.h"
#include "WS2GroundBars.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2DangerLanguage.h"
#include "WS2GameState.h"
#include "WS2GroundMarkers.h"
#include "WS2InterfaceStyle.h"
#include "WS2PlayerPawn.h"

namespace
{
	constexpr double DangerGroundZ = 10.0;
	constexpr double DangerBarDepth = 1.5;

	struct FDangerProjection
	{
		FVector Camera = FVector::ZeroVector;

		double FaceFactor(double FaceZ) const
		{
			return Camera.Z > FaceZ + 16.0 && FMath::Abs(Camera.Z - DangerGroundZ) > 1.0
				? (Camera.Z - FaceZ) / (Camera.Z - DangerGroundZ) : 1.0;
		}

		FVector2D Project(const FVector2D& World, double FaceZ) const
		{
			const double Factor = FaceFactor(FaceZ);
			const FVector2D View(Camera.X, Camera.Y);
			return View + (World - View) * Factor;
		}

		void AddBar(TArray<FTransform>& Out, const FVector2D& From, const FVector2D& To,
			double Width, double FaceZ, bool bOverlapJoints = false) const
		{
			const FVector2D Delta = To - From;
			const double Length = Delta.Size();
			if (Length <= UE_SMALL_NUMBER || Width <= UE_SMALL_NUMBER || !FMath::IsFinite(Length))
			{
				return;
			}
			const double Factor = FaceFactor(FaceZ);
			const FVector2D Center = Project((From + To) * 0.5, FaceZ);
			const double Angle = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
			const double Joint = bOverlapJoints ? FMath::Min(Width * 0.35, 1.8) : 0.0;
			Out.Emplace(FRotator(0.0, Angle, 0.0),
				FVector(Center.X, Center.Y, FaceZ),
				FVector((Length + Joint) * Factor, Width * Factor, DangerBarDepth) * 0.01);
		}
	};

	FVector2D RadialPoint(const FVector2D& Center, double Radius, double Angle)
	{
		return Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
	}

	void AddDiamond(TArray<FTransform>& Out, const FDangerProjection& Projection, const FVector2D& Center,
		double Radius, double Width, double FaceZ)
	{
		FVector2D Corners[4];
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Corners[Index] = RadialPoint(Center, Radius, UE_PI * 0.5 + Index * UE_PI * 0.5);
		}
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Projection.AddBar(Out, Corners[Index], Corners[(Index + 1) % 4], Width, FaceZ, true);
		}
	}

	void AddPlus(TArray<FTransform>& Out, const FDangerProjection& Projection, const FVector2D& Center,
		double Radius, double Width, double FaceZ)
	{
		Projection.AddBar(Out, Center + FVector2D(-Radius, 0.0), Center + FVector2D(Radius, 0.0), Width, FaceZ, false);
		Projection.AddBar(Out, Center + FVector2D(0.0, -Radius), Center + FVector2D(0.0, Radius), Width, FaceZ, false);
	}

	void AddDashedRing(TArray<FTransform>& Out, const FDangerProjection& Projection, const FVector2D& Center,
		double Radius, double Width, double FaceZ, int32 DashCount, double Fill, double StartAngle = 0.0)
	{
		if (DashCount <= 0 || Radius <= 0.0)
		{
			return;
		}
		const double Step = 2.0 * UE_PI / DashCount;
		for (int32 Index = 0; Index < DashCount; ++Index)
		{
			const double A0 = StartAngle + Index * Step;
			const double A1 = A0 + Step * FMath::Clamp(Fill, 0.1, 0.95);
			Projection.AddBar(Out, RadialPoint(Center, Radius, A0), RadialPoint(Center, Radius, A1), Width, FaceZ, false);
		}
	}

	void AddDashedLine(TArray<FTransform>& Out, const FDangerProjection& Projection, const FVector2D& From,
		const FVector2D& To, double Width, double FaceZ, int32 DashCount, double Fill)
	{
		const FVector2D Delta = To - From;
		const double Length = Delta.Size();
		if (Length <= UE_SMALL_NUMBER || DashCount <= 0)
		{
			return;
		}
		for (int32 Index = 0; Index < DashCount; ++Index)
		{
			const double T0 = (Index + (1.0 - Fill) * 0.5) / DashCount;
			const double T1 = (Index + 1.0 - (1.0 - Fill) * 0.5) / DashCount;
			Projection.AddBar(Out, From + Delta * T0, From + Delta * T1, Width, FaceZ, false);
		}
	}

	void AddChevron(TArray<FTransform>& Outline, TArray<FTransform>& Tint, const FDangerProjection& Projection,
		const FVector2D& Tip, const FVector2D& Direction, double Size, double Width, double FaceZ)
	{
		const FVector2D Dir = Direction.GetSafeNormal();
		if (Dir.IsNearlyZero())
		{
			return;
		}
		const FVector2D Side(-Dir.Y, Dir.X);
		const FVector2D Rear = Tip - Dir * Size;
		const FVector2D Wing = Side * (Size * 0.62);
		Projection.AddBar(Outline, Rear + Wing, Tip, Width + 2.8, FaceZ - 1.2, false);
		Projection.AddBar(Outline, Rear - Wing, Tip, Width + 2.8, FaceZ - 1.2, false);
		Projection.AddBar(Tint, Rear + Wing, Tip, Width, FaceZ + 0.4, false);
		Projection.AddBar(Tint, Rear - Wing, Tip, Width, FaceZ + 0.4, false);
	}

	UInstancedStaticMeshComponent* CreateDangerMesh(AActor& Owner, USceneComponent* Root, UStaticMesh* Cube,
		UMaterialInterface* Material, const TCHAR* Name, const FLinearColor& Color)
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

	void FlushDangerMesh(UInstancedStaticMeshComponent* Mesh, const TArray<FTransform>& Transforms)
	{
		// Update existing instances in place instead of clearing the layer each frame.
		WS2GroundBars::FlushMesh(Mesh, Transforms);
	}
}

void AWS2Crowd::InitDangerMeshes()
{
	if (GetNetMode() == NM_DedicatedServer || !DangerMeshes.IsEmpty())
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
	if (!Cube || !Material)
	{
		return;
	}
	using namespace WS2Danger;
	const FStyle& EnemyStyle = Style(EKind::MeleeRunner);
	const FStyle& BossStyle = Style(EKind::BossRing);
	const TCHAR* Names[] = {
		TEXT("DangerEnemyOutline"), TEXT("DangerEnemyBase"), TEXT("DangerEnemyAlert"),
		TEXT("DangerBossOutline"), TEXT("DangerBossBase"), TEXT("DangerBossAlert"), TEXT("DangerCore")
	};
	const FLinearColor Colors[] = {
		EnemyStyle.Outline, EnemyStyle.Color, EnemyStyle.AlertColor,
		BossStyle.Outline, BossStyle.Color, BossStyle.AlertColor,
		WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoreWhite)
	};
	for (int32 Layer = 0; Layer < UE_ARRAY_COUNT(Colors); ++Layer)
	{
		DangerMeshes.Add(CreateDangerMesh(*this, Root, Cube, Material, Names[Layer], Colors[Layer]));
	}
}

void AWS2Crowd::PlayDangerSfx(WS2Danger::EKind Kind, const FVector& WorldLocation)
{
	if (!HasAuthority() || !WS2Danger::IsValidKind(Kind))
	{
		return;
	}
	MulticastPlaySfx(static_cast<uint8>(WS2Audio::DangerCue(Kind)), WorldLocation);
}

void AWS2Crowd::EmitDangerCue(WS2Danger::EKind Kind, const FVector2D& Origin, const FVector2D& Target,
	float Radius, float Duration)
{
	if (!HasAuthority() || !Arena || !WS2Danger::IsValidKind(Kind) || Duration <= 0.f)
	{
		return;
	}
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	const FVector2D OriginWorld = Arena->ArenaToWorld(Origin);
	const FVector2D TargetWorld = Arena->ArenaToWorld(Target);
	FWS2DangerCue& Cue = DangerCues.AddDefaulted_GetRef();
	Cue.Serial = ++NextDangerCueSerial;
	Cue.Kind = WS2Danger::Encode(Kind);
	Cue.Origin = FVector(OriginWorld.X, OriginWorld.Y, 0.0);
	Cue.Target = FVector(TargetWorld.X, TargetWorld.Y, 0.0);
	Cue.Radius = Radius;
	Cue.StartedAt = static_cast<float>(Now);
	Cue.EndsAt = static_cast<float>(Now + Duration);
	ForceNetUpdate();
}

void AWS2Crowd::UpdateEnemyDangerStates(double Now)
{
	using namespace WS2Danger;
	const WS2::FDatabase& Database = WS2::FDatabase::Get();
	for (int32 EnemySlot = 0; EnemySlot < Enemies.Num(); ++EnemySlot)
	{
		FEnemy& Enemy = Enemies[EnemySlot];
		Enemy.DangerKind = 0;
		Enemy.DangerProgress = 0;
		if (!Enemy.bAlive)
		{
			continue;
		}
		EKind Kind = EKind::Count;
		float Progress = 0.f;
		if (Enemy.bBoss)
		{
			if (Enemy.BossAttack.IsValid())
			{
				const FWS2BossWarning& Warning = Enemy.BossAttack->Warning;
				Kind = ForBossWarning(Warning.Style);
				const double Span = static_cast<double>(Warning.ImpactTime) - Warning.StartTime;
				Progress = Span > 0.0 ? static_cast<float>((Now - Warning.StartTime) / Span) : 0.f;
			}
			else if (Enemy.ActiveBossCharge.IsValid())
			{
				Kind = ForBossWarning(Enemy.ActiveBossCharge->Warning.Style);
				Progress = 1.f;
			}
			// The ability wind-up always emits its own pre-cast ground shape and
			// sound, even when a warning or charge currently owns the primary glow.
			if (Enemy.BossAbilityTimer > 0.f && Enemy.BossAbilityTimer <= BossAbilityWindup
				&& Database.Bosses.IsValidIndex(Enemy.BossIndex))
			{
				const WS2::FBossDef& Boss = Database.Bosses[Enemy.BossIndex];
				if (Boss.Phases.IsValidIndex(Enemy.Phase))
				{
					const WS2BossAbilities::EAbility Ability = WS2BossAbilities::Parse(Boss.Phases[Enemy.Phase].Ability);
					if (WS2BossAbilities::IsSupported(Ability))
					{
						const EKind AbilityKind = ForBossAbility(Ability);
						const float AbilityProgress = 1.f - FMath::Clamp(Enemy.BossAbilityTimer / BossAbilityWindup, 0.f, 1.f);
						if (Kind == EKind::Count)
						{
							Kind = AbilityKind;
							Progress = AbilityProgress;
						}
						if (!Enemy.bBossAbilityAnnounced && Arena)
						{
							Enemy.bBossAbilityAnnounced = true;
							const FVector2D World = Arena->ArenaToWorld(Enemy.Pos);
							PlayDangerSfx(AbilityKind, FVector(World.X, World.Y, 0.0));
							FVector2D PreviewTarget = Enemy.Pos;
							float PreviewRadius = Enemy.Radius + 54.f;
							const int32 PhaseIndex = FMath::Clamp(Enemy.Phase, 0, 2);
							switch (Ability)
							{
							case WS2BossAbilities::EAbility::Bulwark:
								PreviewRadius = Enemy.Radius + 54.f;
								break;
							case WS2BossAbilities::EAbility::Mend:
								PreviewRadius = WS2BossAbilities::MendRadius;
								break;
							case WS2BossAbilities::EAbility::Blink:
							{
								const float Distance = WS2BossAbilities::BlinkDistance(PhaseIndex);
								const AWS2PlayerPawn* Nearest = NearestPlayer(Enemy.Pos);
								const FVector2D PlayerPos = Nearest ? Nearest->GetArenaPos() : Enemy.Pos;
								const int32 Side = (EnemySlot & 1) ? -1 : 1;
								for (int32 CandidateIndex = 0; CandidateIndex < WS2BossAbilities::BlinkCandidateCount; ++CandidateIndex)
								{
									FVector2D Candidate = WS2BossAbilities::BlinkTarget(PlayerPos, Enemy.Pos, Distance, Side, CandidateIndex);
									Arena->ResolveCircle(Candidate, Enemy.Radius);
									if (WS2BossAbilities::IsSafeBlinkLanding(Candidate, PlayerPos, Distance)
										&& FVector2D::DistSquared(Candidate, Enemy.Pos) >= FMath::Square(4.f))
									{
										PreviewTarget = Candidate;
										break;
									}
								}
								PreviewRadius = 56.f;
								break;
							}
							case WS2BossAbilities::EAbility::Rally:
								PreviewRadius = WS2BossAbilities::RallyRadius;
								break;
							default:
								break;
							}
							const float PreviewDuration = FMath::Max(0.35f, Enemy.BossAbilityTimer + 0.08f);
							EmitDangerCue(AbilityKind, Enemy.Pos, PreviewTarget, PreviewRadius, PreviewDuration);
						}
					}
				}
			}
		}
		else
		{
			if (Enemy.MeleeSerial != 0)
			{
				if (const FWS2MeleeCue* Cue = MeleeCues.FindByPredicate(
					[Serial = Enemy.MeleeSerial](const FWS2MeleeCue& Row) { return Row.Serial == Serial; }))
				{
					Kind = ForMelee(Cue->Kind == EWS2MeleeKind::Runner);
					const double Span = static_cast<double>(Cue->ResolveAt) - Cue->StartedAt;
					Progress = Span > 0.0 ? static_cast<float>((Now - Cue->StartedAt) / Span) : 0.f;
				}
			}
			if (Kind == EKind::Count && Enemy.ShooterSerial != 0)
			{
				if (const FWS2ShooterCue* Cue = ShooterCues.FindByPredicate(
					[Serial = Enemy.ShooterSerial](const FWS2ShooterCue& Row) { return Row.Serial == Serial; }))
				{
					Kind = ForShooter(Cue->bSpitter, Cue->BurstCount > 0);
					const double Span = static_cast<double>(Cue->FireAt) - Cue->StartedAt;
					Progress = Span > 0.0 ? static_cast<float>((Now - Cue->StartedAt) / Span) : 0.f;
				}
			}
			if (Kind == EKind::Count && Enemy.MortarSerial != 0)
			{
				if (const FWS2MortarCue* Cue = MortarCues.FindByPredicate(
					[Serial = Enemy.MortarSerial](const FWS2MortarCue& Row) { return Row.Serial == Serial; }))
				{
					Kind = EKind::Mortar;
					const double Span = FMath::Max(Cue->LaunchAt - Cue->StartedAt, 0.001);
					Progress = static_cast<float>((Now - Cue->StartedAt) / Span);
				}
			}
			if (Kind == EKind::Count && Database.Enemies.IsValidIndex(Enemy.DefIndex)
				&& Database.EnemyByIndex(Enemy.DefIndex).AI == TEXT("exploder"))
			{
				float Nearest = TNumericLimits<float>::Max();
				for (const AWS2PlayerPawn* Pawn : Players)
				{
					if (IsValid(Pawn) && !Pawn->bDown)
					{
						Nearest = FMath::Min(Nearest, static_cast<float>(FVector2D::Distance(Pawn->GetArenaPos(), Enemy.Pos)));
					}
				}
				if (Nearest <= ExploderWarnRadius)
				{
					Kind = EKind::Exploder;
					Progress = 1.f - FMath::Clamp((Nearest - 24.f) / (ExploderWarnRadius - 24.f), 0.f, 1.f);
					if (!Enemy.bExploderAnnounced && Arena)
					{
						Enemy.bExploderAnnounced = true;
						const FVector2D World = Arena->ArenaToWorld(Enemy.Pos);
						PlayDangerSfx(Kind, FVector(World.X, World.Y, 0.0));
					}
				}
			}
		}
		if (IsValidKind(Kind))
		{
			Enemy.DangerKind = Encode(Kind);
			Enemy.DangerProgress = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(FMath::Clamp(Progress, 0.f, 1.f) * 255.f), 1, 255));
		}
	}
}

void AWS2Crowd::GetDangerMarkers(TArray<FWS2DangerMarker>& OutMarkers) const
{
	using namespace WS2Danger;
	OutMarkers.Reset();
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const AWS2GameState* State = World->GetGameState<AWS2GameState>();
	if (!HasAuthority() && (!State || !State->bRunStarted))
	{
		return;
	}
	const double Now = HasAuthority() ? World->GetTimeSeconds()
		: (State ? State->GetServerWorldTimeSeconds() : 0.0);
	const FVector2D Extent = Arena ? Arena->GetExtent()
		: State && State->bRunStarted ? State->ArenaExtent : FVector2D::ZeroVector;
	if (Extent.X <= 0.0 || Extent.Y <= 0.0)
	{
		return;
	}
	const FVector2D Offset = Extent * 0.5;
	const auto ToWorld = [this, &Offset](const FVector2D& ArenaPos) -> FVector
	{
		if (Arena)
		{
			const FVector2D WorldPos = Arena->ArenaToWorld(ArenaPos);
			return FVector(WorldPos.X, WorldPos.Y, 0.0);
		}
		return FVector(ArenaPos.X - Offset.X, ArenaPos.Y - Offset.Y, 0.0);
	};
	const auto Add = [&OutMarkers](const FVector& WorldPos, EKind Kind, float Progress)
	{
		if (!IsValidKind(Kind))
		{
			return;
		}
		FWS2DangerMarker& Marker = OutMarkers.AddDefaulted_GetRef();
		Marker.WorldLocation = WorldPos;
		Marker.Kind = Encode(Kind);
		Marker.Progress = FMath::Clamp(Progress, 0.f, 1.f);
	};
	const bool bEnemyDangerMarkers = WS2InterfaceStyle::EnemyDangerMarkersEnabled();
	// The calm default keeps non-boss attacks unmarked; the option restores
	// their wind-up markers without touching boss telegraphs.
	if (bEnemyDangerMarkers)
	{
		for (const FWS2MeleeCue& Cue : MeleeCues)
		{
			if (Cue.Serial > 0 && Cue.ResolveAt > Now && Cue.ResolveAt > Cue.StartedAt)
			{
				Add(ToWorld(Cue.Start), ForMelee(Cue.Kind == EWS2MeleeKind::Runner),
					static_cast<float>((Now - Cue.StartedAt) / (Cue.ResolveAt - Cue.StartedAt)));
			}
		}
		for (const FWS2ShooterCue& Cue : ShooterCues)
		{
			if (Cue.Serial > 0 && Cue.FireAt > Now && Cue.FireAt > Cue.StartedAt)
			{
				const EKind Kind = ForShooter(Cue.bSpitter, Cue.BurstCount > 0);
				Add(ToWorld(Cue.Start), Kind, static_cast<float>((Now - Cue.StartedAt) / (Cue.FireAt - Cue.StartedAt)));
			}
		}
		for (const FWS2MortarCue& Cue : MortarCues)
		{
			if (Cue.Serial > 0 && !Cue.bImpacted && Cue.ImpactAt > Now && Cue.ImpactAt > Cue.StartedAt)
			{
				Add(ToWorld(Cue.Target), EKind::Mortar,
					static_cast<float>((Now - Cue.StartedAt) / FMath::Max(Cue.ImpactAt - Cue.StartedAt, 0.001)));
			}
		}
	}
	for (const FWS2DangerCue& Cue : DangerCues)
	{
		EKind Kind = EKind::Count;
		if (Cue.Serial <= 0 || Now < Cue.StartedAt || Now >= Cue.EndsAt || !Decode(Cue.Kind, Kind)
			|| !ShowsGroundMarker(Kind, bEnemyDangerMarkers))
		{
			continue;
		}
		const FVector MarkerPos = (!Cue.Target.IsNearlyZero() && !Cue.Target.Equals(Cue.Origin, 2.0)) ? Cue.Target : Cue.Origin;
		Add(MarkerPos, Kind, static_cast<float>((Now - Cue.StartedAt) / FMath::Max(Cue.EndsAt - Cue.StartedAt, 0.001)));
	}
	if (State)
	{
		// Boss attack telegraphs also warn at their impact endpoints when the
		// attack reaches past the visible area while the boss itself is visible.
		for (const FWS2BossWarning& Warning : State->BossWarnings)
		{
			if (Warning.Serial <= 0 || Warning.Ends.IsEmpty() || Warning.ImpactTime <= Warning.StartTime
				|| Now < Warning.StartTime || Now >= Warning.ImpactTime)
			{
				continue;
			}
			const EKind Kind = ForBossWarning(Warning.Style);
			const float Progress = static_cast<float>((Now - Warning.StartTime) / (Warning.ImpactTime - Warning.StartTime));
			Add(Warning.Origin, Kind, Progress);
			FVector Furthest = Warning.Origin;
			double Best = 1.0;
			for (const FVector& End : Warning.Ends)
			{
				const double Distance = FVector::DistSquared2D(Warning.Origin, End);
				if (Distance > Best)
				{
					Best = Distance;
					Furthest = End;
				}
			}
			if (Best > 1.0)
			{
				Add(Furthest, Kind, Progress);
			}
		}
	}
	if (HasAuthority())
	{
		for (const FEnemy& Enemy : Enemies)
		{
			EKind Kind = EKind::Count;
			if (Enemy.bAlive && Enemy.DangerKind && Decode(Enemy.DangerKind, Kind)
				&& (Style(Kind).bBoss || (bEnemyDangerMarkers && Kind == EKind::Exploder)))
			{
				Add(ToWorld(Enemy.Pos), Kind, Enemy.DangerProgress / 255.f);
			}
		}
	}
	else
	{
		for (const FWS2NetEnemy& Row : NetEnemies.Rows)
		{
			EKind Kind = EKind::Count;
			if (Row.DangerKind && Decode(Row.DangerKind, Kind)
				&& (Style(Kind).bBoss || (bEnemyDangerMarkers && Kind == EKind::Exploder)))
			{
				Add(Row.WorldPos, Kind, Row.DangerProgress / 255.f);
			}
		}
	}
}

void AWS2Crowd::RenderDangerLanguage()
{
	using namespace WS2Danger;
	if (DangerMeshes.Num() != 7)
	{
		return;
	}
	TArray<FTransform> EnemyOutline, EnemyBase, EnemyAlert;
	TArray<FTransform> BossOutline, BossBase, BossAlert, Core;
	UWorld* World = GetWorld();
	const AWS2GameState* State = World ? World->GetGameState<AWS2GameState>() : nullptr;
	const bool bCombatView = HasAuthority() || (State && State->bRunStarted && !State->bShopOpen
		&& State->Outcome == EWS2RunOutcome::InProgress);
	if (bCombatView && World)
	{
		const double Now = HasAuthority() ? World->GetTimeSeconds()
			: (State ? State->GetServerWorldTimeSeconds() : 0.0);
		const FDangerProjection Projection{ GetCueProjectionOrigin() };
		const bool bReduceFlash = WS2InterfaceStyle::ReduceFlashEnabled();
		const bool bEnemyDangerMarkers = WS2InterfaceStyle::EnemyDangerMarkersEnabled();
		const double PulseAmp = PulseScale(bReduceFlash);
		const double CoreAmp = CoreScale(bReduceFlash);

		const auto AddExploderBlast = [&](const FVector2D& Center, float Progress)
		{
			const double Radius = ExploderBlastRadius;
			const double FaceZ = DangerGroundFaceZ;
			const double Beat = 1.0 + 0.10 * PulseAmp * (0.5 + 0.5 * FMath::Sin(static_cast<float>(Now) * 12.f));
			AddDashedRing(EnemyOutline, Projection, Center, Radius * Beat, 6.0, FaceZ - 1.8, 24, 0.70);
			AddDashedRing(EnemyBase, Projection, Center, Radius * Beat, 4.0, FaceZ + 0.4, 24, 0.70);
			AddDashedRing(EnemyOutline, Projection, Center, Radius * 0.58 * Beat, 4.2, FaceZ - 1.0, 12, 0.55, 0.21);
			AddDashedRing(EnemyAlert, Projection, Center, Radius * 0.58 * Beat, 2.7, FaceZ + 1.0, 12, 0.55, 0.21);
			for (int32 Index = 0; Index < 8; ++Index)
			{
				const double Angle = Index * UE_TWO_PI / 8.0 + 0.2;
				const FVector2D A = RadialPoint(Center, Radius * 0.66, Angle);
				const FVector2D B = RadialPoint(Center, Radius * 0.86, Angle);
				Projection.AddBar(EnemyOutline, A, B, 4.8, FaceZ - 1.0, false);
				Projection.AddBar(EnemyAlert, A, B, 2.6, FaceZ + 0.8, false);
			}
			AddPlus(EnemyOutline, Projection, Center, 17.0, 5.6, FaceZ - 0.8);
			AddPlus(EnemyAlert, Projection, Center, 17.0, 3.2, FaceZ + 1.0);
			AddDiamond(Core, Projection, Center, (6.0 + 2.0 * Progress) * (0.85 + 0.15 * CoreAmp), 2.4, FaceZ + 2.0);
		};

		const auto AddBeacon = [&](const FVector& WorldPos, float EnemyRadius, uint8 Code, float Progress)
		{
			EKind Kind = EKind::Count;
			if (!Decode(Code, Kind) || !IsValidKind(Kind))
			{
				return;
			}
			const FStyle& KindStyle = Style(Kind);
			TArray<FTransform>& Outline = KindStyle.bBoss ? BossOutline : EnemyOutline;
			TArray<FTransform>& Base = KindStyle.bBoss ? BossBase : EnemyBase;
			TArray<FTransform>& Alert = KindStyle.bBoss ? BossAlert : EnemyAlert;
			const FVector2D Center(WorldPos.X, WorldPos.Y);
			const float Phase = static_cast<float>(Center.X * 0.011 + Center.Y * 0.007);
			const double Pulse = 0.5 + 0.5 * FMath::Sin(static_cast<float>(Now) * 13.f + Phase);
			const double Grow = 1.0 + 0.24 * (0.35 + 0.65 * FMath::Clamp(Progress, 0.f, 1.f));
			const double Beat = 1.0 + 0.16 * PulseAmp * Pulse;
			const double BaseRadius = FMath::Max(17.0, EnemyRadius * 0.90 + 5.0) * Grow * Beat;
			AddDiamond(Outline, Projection, Center, BaseRadius * 1.22, 4.8, DangerBeaconFaceZ - 1.4);
			AddDiamond(Base, Projection, Center, BaseRadius, 3.4, DangerBeaconFaceZ + 0.4);
			AddDiamond(Alert, Projection, Center, BaseRadius * 0.58, 2.4, DangerBeaconFaceZ + 2.0);
			const int32 Ticks = 2 + (static_cast<int32>(KindStyle.Pattern) % 3);
			for (int32 Index = 0; Index < Ticks; ++Index)
			{
				const double Angle = UE_TWO_PI * Index / Ticks + static_cast<int32>(KindStyle.Pattern) * 0.31;
				const FVector2D A = RadialPoint(Center, BaseRadius * 1.40, Angle);
				const FVector2D B = RadialPoint(Center, BaseRadius * 1.76, Angle);
				Projection.AddBar(Outline, A, B, 4.4, DangerBeaconFaceZ - 1.0, false);
				Projection.AddBar(Alert, A, B, 2.5, DangerBeaconFaceZ + 1.0, false);
			}
			if (KindStyle.bBoss)
			{
				// Boss beacons get an outer broken halo so they read differently
				// from enemy diamonds and from status rings.
				const double HaloAngle = static_cast<int32>(KindStyle.Pattern) * 0.21;
				AddDashedRing(Outline, Projection, Center, BaseRadius * 1.95, 4.2, DangerBeaconFaceZ - 1.2, 8, 0.55, HaloAngle);
				AddDashedRing(Alert, Projection, Center, BaseRadius * 1.95, 2.2, DangerBeaconFaceZ + 0.9, 8, 0.55, HaloAngle);
			}
			if (Kind == EKind::Exploder)
			{
				AddExploderBlast(Center, Progress);
			}
		};

		if (HasAuthority())
		{
			if (Arena)
			{
				for (const FEnemy& Enemy : Enemies)
				{
					EKind Kind = EKind::Count;
					if (Enemy.bAlive && Enemy.DangerKind != 0 && Decode(Enemy.DangerKind, Kind)
						&& ShowsGroundMarker(Kind, bEnemyDangerMarkers))
					{
						const FVector2D WorldPos = Arena->ArenaToWorld(Enemy.Pos);
						AddBeacon(FVector(WorldPos.X, WorldPos.Y, 0.0), Enemy.Radius, Enemy.DangerKind, Enemy.DangerProgress / 255.f);
					}
				}
			}
		}
		else
		{
			for (const FWS2NetEnemy& Row : NetEnemies.Rows)
			{
				EKind Kind = EKind::Count;
				if (Row.DangerKind != 0 && Decode(Row.DangerKind, Kind)
					&& ShowsGroundMarker(Kind, bEnemyDangerMarkers))
				{
					AddBeacon(Row.WorldPos, Row.Radius, Row.DangerKind, Row.DangerProgress / 255.f);
				}
			}
		}

		const double AbilityFaceZ = DangerAbilityFaceZ;
		for (const FWS2DangerCue& Cue : DangerCues)
		{
			EKind Kind = EKind::Count;
			if (Cue.Serial <= 0 || Cue.EndsAt <= Cue.StartedAt || Now < Cue.StartedAt || Now >= Cue.EndsAt
				|| !Decode(Cue.Kind, Kind) || !IsValidKind(Kind) || !Style(Kind).bBoss)
			{
				continue;
			}
			const FVector2D Origin(Cue.Origin.X, Cue.Origin.Y);
			const FVector2D Target(Cue.Target.X, Cue.Target.Y);
			const double Progress = FMath::Clamp((Now - Cue.StartedAt) / (Cue.EndsAt - Cue.StartedAt), 0.0, 1.0);
			const double Pulse = 0.5 + 0.5 * FMath::Sin(static_cast<float>(Now) * 10.5f + Cue.Serial * 0.73f);
			const double Width = 1.0 + 0.14 * PulseAmp * Pulse;
			const double Radius = FMath::Max(40.0, static_cast<double>(Cue.Radius));
			const auto AddRingPair = [&](const FVector2D& Center, double RingRadius, double RingWidth,
				int32 DashCount, double Fill, double StartAngle)
			{
				AddDashedRing(BossOutline, Projection, Center, RingRadius, RingWidth + 3.0, AbilityFaceZ - 1.4, DashCount, Fill, StartAngle);
				AddDashedRing(BossBase, Projection, Center, RingRadius, RingWidth, AbilityFaceZ + 0.4, DashCount, Fill, StartAngle);
			};
			switch (Kind)
			{
			case EKind::BossBulwark:
				AddRingPair(Origin, Radius, 4.6 * Width, 20, 0.70, 0.0);
				AddRingPair(Origin, Radius * 0.68, 3.0, 12, 0.60, 0.16);
				for (int32 Index = 0; Index < 6; ++Index)
				{
					const double Angle = UE_TWO_PI * Index / 6.0 + 0.2;
					const FVector2D Center = RadialPoint(Origin, Radius, Angle);
					const FVector2D Tangent(-FMath::Sin(Angle), FMath::Cos(Angle));
					const FVector2D A = Center - Tangent * (Radius * 0.16);
					const FVector2D B = Center + Tangent * (Radius * 0.16);
					Projection.AddBar(BossOutline, A, B, 7.8, AbilityFaceZ - 0.8, false);
					Projection.AddBar(BossAlert, A, B, 4.8 * Width, AbilityFaceZ + 1.2, false);
				}
				AddDiamond(BossAlert, Projection, Origin, 18.0, 3.6, AbilityFaceZ + 1.6);
				break;
			case EKind::BossMend:
				AddRingPair(Origin, Radius, 4.8 * Width, 28, 0.72, 0.0);
				AddRingPair(Origin, Radius * 0.60, 3.2, 14, 0.64, 0.12);
				for (int32 Index = 0; Index < 4; ++Index)
				{
					const double Angle = UE_TWO_PI * Index / 4.0;
					const FVector2D Center = RadialPoint(Origin, Radius * 0.82, Angle);
					AddPlus(BossOutline, Projection, Center, 15.0, 6.0, AbilityFaceZ - 0.8);
					AddPlus(BossAlert, Projection, Center, 15.0, 3.6, AbilityFaceZ + 1.2);
				}
				AddPlus(BossOutline, Projection, Origin, 24.0, 7.6, AbilityFaceZ - 0.8);
				AddPlus(BossAlert, Projection, Origin, 24.0, 4.4, AbilityFaceZ + 1.2);
				AddPlus(Core, Projection, Origin, 10.0, 2.8, AbilityFaceZ + 2.0);
				break;
			case EKind::BossBlink:
			{
				const FVector2D Delta = Target - Origin;
				const double Length = Delta.Size();
				if (Length > 1.0)
				{
					const FVector2D Dir = Delta / Length;
					AddDashedLine(BossOutline, Projection, Origin, Target, 7.2, AbilityFaceZ - 1.2, 10, 0.56);
					AddDashedLine(BossBase, Projection, Origin, Target, 4.4, AbilityFaceZ + 0.4, 10, 0.56);
					for (int32 Index = 1; Index <= 3; ++Index)
					{
						const FVector2D Tip = Origin + Delta * (Index / 4.0);
						AddChevron(BossOutline, BossAlert, Projection, Tip, Dir, 20.0, 3.2 * Width, AbilityFaceZ + 1.0);
					}
				}
				AddDashedRing(BossOutline, Projection, Origin, Radius * 0.72, 5.6, AbilityFaceZ - 1.2, 12, 0.58);
				AddDashedRing(BossBase, Projection, Origin, Radius * 0.72, 3.4, AbilityFaceZ + 0.4, 12, 0.58);
				AddDashedRing(BossOutline, Projection, Target, Radius, 6.4, AbilityFaceZ - 1.2, 16, 0.72);
				AddDashedRing(BossBase, Projection, Target, Radius, 4.2, AbilityFaceZ + 0.4, 16, 0.72);
				AddDashedRing(BossAlert, Projection, Target, Radius * 0.50, 3.0, AbilityFaceZ + 1.2, 10, 0.62, 0.15);
				for (int32 Index = 0; Index < 4; ++Index)
				{
					const double Angle = UE_TWO_PI * Index / 4.0 + UE_PI * 0.25;
					const FVector2D A = RadialPoint(Target, Radius * 0.86, Angle);
					const FVector2D B = RadialPoint(Target, Radius * 1.24, Angle);
					Projection.AddBar(BossOutline, A, B, 5.0, AbilityFaceZ - 0.8, false);
					Projection.AddBar(BossAlert, A, B, 2.8, AbilityFaceZ + 1.2, false);
				}
				AddDiamond(Core, Projection, Target, 10.0, 2.8, AbilityFaceZ + 2.0);
				break;
			}
			case EKind::BossRally:
				AddRingPair(Origin, Radius, 4.8 * Width, 32, 0.66, 0.0);
				AddRingPair(Origin, Radius * 0.54, 3.2, 16, 0.56, 0.19);
				for (int32 Index = 0; Index < 16; ++Index)
				{
					const double Angle = UE_TWO_PI * Index / 16.0 + UE_PI * 0.5;
					const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
					const FVector2D Tip = RadialPoint(Origin, Radius, Angle);
					AddChevron(BossOutline, BossAlert, Projection, Tip, Dir, FMath::Max(26.0, Radius * 0.075),
						3.4 * Width, AbilityFaceZ + 1.0);
				}
				AddDiamond(BossAlert, Projection, Origin, 20.0, 3.8, AbilityFaceZ + 1.6);
				AddDiamond(Core, Projection, Origin, 9.0, 2.6, AbilityFaceZ + 2.2);
				break;
			default:
				AddRingPair(Origin, Radius, 4.6 * Width, 24, 0.70, 0.0);
				break;
			}
		}

		// Distinct ground-projected telegraphs for the five boss attack styles.
		// They use the replicated warning plan, so host and clients see the same pattern.
		const double WarningFaceZ = DangerGroundFaceZ + 6.0;
		if (State)
		{
			for (const FWS2BossWarning& Warning : State->BossWarnings)
			{
				if (Warning.Serial <= 0 || Warning.Ends.IsEmpty() || Warning.ImpactTime <= Warning.StartTime
					|| Now < Warning.StartTime || Now >= Warning.ImpactTime)
				{
					continue;
				}
				const EKind Kind = ForBossWarning(Warning.Style);
				const double WarningProgress = FMath::Clamp(
					(Now - Warning.StartTime) / (Warning.ImpactTime - Warning.StartTime), 0.0, 1.0);
				const double Pulse = 0.5 + 0.5 * FMath::Sin(static_cast<float>(Now) * 10.5f + Warning.Serial * 0.61f);
				const double Width = (1.0 + 0.14 * PulseAmp * Pulse) * (0.9 + 0.2 * WarningProgress);
				const FVector2D Origin(Warning.Origin.X, Warning.Origin.Y);
				TArray<FVector2D, TInlineAllocator<16>> Ends;
				double MaxLength = 0.0;
				for (int32 Index = 0; Index < Warning.Ends.Num() && Ends.Num() < 16; ++Index)
				{
					const FVector2D End(Warning.Ends[Index].X, Warning.Ends[Index].Y);
					MaxLength = FMath::Max(MaxLength, FVector2D::Distance(Origin, End));
					Ends.Add(End);
				}
				const auto AddWarningRing = [&](const FVector2D& Center, double Radius, double RingWidth,
					int32 Dashes, double Fill, double StartAngle)
				{
					AddDashedRing(BossOutline, Projection, Center, Radius, RingWidth + 3.0, WarningFaceZ - 1.4, Dashes, Fill, StartAngle);
					AddDashedRing(BossBase, Projection, Center, Radius, RingWidth, WarningFaceZ + 0.4, Dashes, Fill, StartAngle);
				};
				switch (Kind)
				{
				case EKind::BossRing:
				{
					const double Radius = FMath::Clamp(MaxLength, 180.0, 620.0);
					AddWarningRing(Origin, Radius * 0.92, 4.2 * Width, 28, 0.62, 0.0);
					AddWarningRing(Origin, Radius * 0.50, 2.8, 14, 0.56, 0.15);
					for (int32 Index = 0; Index < 8; ++Index)
					{
						const double Angle = UE_TWO_PI * Index / 8.0;
						const FVector2D A = RadialPoint(Origin, Radius * 0.92, Angle);
						const FVector2D B = RadialPoint(Origin, Radius * 1.06, Angle);
						Projection.AddBar(BossOutline, A, B, 5.4, WarningFaceZ - 1.0, false);
						Projection.AddBar(BossAlert, A, B, 3.0, WarningFaceZ + 0.9, false);
					}
					break;
				}
				case EKind::BossFan:
				{
					struct FWarningRay
					{
						double Angle = 0.0;
						FVector2D Dir = FVector2D(1.0, 0.0);
					};
					TArray<FWarningRay, TInlineAllocator<16>> Rays;
					for (const FVector2D& End : Ends)
					{
						const FVector2D Delta = End - Origin;
						if (Delta.SizeSquared() > 1.0)
						{
							Rays.Add({ FMath::Atan2(Delta.Y, Delta.X), Delta.GetSafeNormal() });
						}
					}
					Rays.Sort([](const FWarningRay& A, const FWarningRay& B) { return A.Angle < B.Angle; });
					if (!Rays.IsEmpty())
					{
						const double Radius = FMath::Clamp(MaxLength, 160.0, 620.0);
						for (const FWarningRay& Ray : Rays)
						{
							const FVector2D A = Origin + Ray.Dir * (Radius * 0.30);
							const FVector2D B = Origin + Ray.Dir * (Radius * 0.86);
							AddDashedLine(BossOutline, Projection, A, B, 5.2, WarningFaceZ - 1.0, 4, 0.62);
							AddDashedLine(BossBase, Projection, A, B, 3.0, WarningFaceZ + 0.5, 4, 0.62);
						}
						for (int32 Arc = 0; Arc < 2; ++Arc)
						{
							const double ArcRadius = Radius * (Arc == 0 ? 0.86 : 0.56);
							TArray<FTransform>& Layer = Arc == 0 ? BossBase : BossAlert;
							for (int32 Index = 0; Index + 1 < Rays.Num(); ++Index)
							{
								const FVector2D A = Origin + Rays[Index].Dir * ArcRadius;
								const FVector2D B = Origin + Rays[Index + 1].Dir * ArcRadius;
								Projection.AddBar(BossOutline, A, B, Arc == 0 ? 6.2 : 4.4, WarningFaceZ - 1.0, false);
								Projection.AddBar(Layer, A, B, Arc == 0 ? 3.8 : 2.6, WarningFaceZ + 0.6, false);
							}
						}
					}
					break;
				}
				case EKind::BossCross:
				{
					for (const FVector2D& End : Ends)
					{
						const FVector2D Delta = End - Origin;
						const double Length = Delta.Size();
						if (Length <= 1.0)
						{
							continue;
						}
						const FVector2D Dir = Delta / Length;
						const FVector2D Tip = Origin + Dir * FMath::Clamp(Length, 140.0, 700.0);
						AddDashedLine(BossOutline, Projection, Origin, Tip, 6.4, WarningFaceZ - 1.0, 12, 0.55);
						AddDashedLine(BossBase, Projection, Origin, Tip, 3.8, WarningFaceZ + 0.5, 12, 0.55);
						AddChevron(BossOutline, BossAlert, Projection, Tip, Dir, 22.0, 2.8, WarningFaceZ + 1.0);
					}
					AddDiamond(BossOutline, Projection, Origin, 30.0, 5.4, WarningFaceZ - 0.8);
					AddDiamond(BossAlert, Projection, Origin, 20.0, 3.2, WarningFaceZ + 1.0);
					break;
				}
				case EKind::BossScatter:
				{
					const int32 Count = FMath::Min(Ends.Num(), 12);
					for (int32 Index = 0; Index < Count; ++Index)
					{
						const FVector2D Delta = Ends[Index] - Origin;
						const FVector2D Center = Origin + Delta * 0.72;
						const double Size = FMath::Clamp(Delta.Size() * 0.045, 18.0, 30.0);
						AddDiamond(BossOutline, Projection, Center, Size + 3.0, 4.6, WarningFaceZ - 0.8);
						AddDiamond(BossAlert, Projection, Center, Size, 2.8, WarningFaceZ + 0.8);
						AddDiamond(BossBase, Projection, Center, Size * 0.42, 2.0, WarningFaceZ + 1.4);
					}
					break;
				}
				case EKind::BossCharge:
				{
					const FVector2D Delta = Ends[0] - Origin;
					const double Length = Delta.Size();
					if (Length > 1.0)
					{
						const FVector2D Dir = Delta / Length;
						const FVector2D Side(-Dir.Y, Dir.X);
						const double HalfWidth = FMath::Max(static_cast<double>(Warning.HalfWidth), 24.0);
						const int32 RailDashes = FMath::Max(4, FMath::RoundToInt(Length / 46.0));
						const FVector2D LeftA = Origin + Side * HalfWidth;
						const FVector2D LeftB = Origin + Delta + Side * HalfWidth;
						const FVector2D RightA = Origin - Side * HalfWidth;
						const FVector2D RightB = Origin + Delta - Side * HalfWidth;
						AddDashedLine(BossOutline, Projection, LeftA, LeftB, 7.0, WarningFaceZ - 1.2, RailDashes, 0.62);
						AddDashedLine(BossBase, Projection, LeftA, LeftB, 4.2, WarningFaceZ + 0.4, RailDashes, 0.62);
						AddDashedLine(BossOutline, Projection, RightA, RightB, 7.0, WarningFaceZ - 1.2, RailDashes, 0.62);
						AddDashedLine(BossBase, Projection, RightA, RightB, 4.2, WarningFaceZ + 0.4, RailDashes, 0.62);
						const int32 Chevrons = FMath::Clamp(FMath::RoundToInt(Length / 110.0), 2, 8);
						for (int32 Index = 0; Index < Chevrons; ++Index)
						{
							const double T = (Index + 0.7) / (Chevrons + 0.4);
							AddChevron(BossOutline, BossAlert, Projection, Origin + Delta * T, Dir, 24.0, 3.0 * Width, WarningFaceZ + 1.0);
						}
					}
					break;
				}
				default:
					break;
				}
			}
		}
	}

	FlushDangerMesh(DangerMeshes[0], EnemyOutline);
	FlushDangerMesh(DangerMeshes[1], EnemyBase);
	FlushDangerMesh(DangerMeshes[2], EnemyAlert);
	FlushDangerMesh(DangerMeshes[3], BossOutline);
	FlushDangerMesh(DangerMeshes[4], BossBase);
	FlushDangerMesh(DangerMeshes[5], BossAlert);
	FlushDangerMesh(DangerMeshes[6], Core);
}
