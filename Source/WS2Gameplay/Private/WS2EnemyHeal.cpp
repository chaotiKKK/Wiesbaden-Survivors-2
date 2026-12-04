#include "WS2Crowd.h"

#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"

bool AWS2Crowd::HealEnemiesNear(const FVector2D& Center, float Radius, float Amount)
{
	struct FHealLink
	{
		FVector2D Position;
		double DistanceSquared;
		bool bBoss;
	};
	TArray<FHealLink, TInlineAllocator<WS2EnemyHeal::MaxRecipients>> Links;
	int32 Healed = 0;
	double Total = 0.0;
	for (FEnemy& Enemy : Enemies)
	{
		if (!Enemy.bAlive)
		{
			continue;
		}
		const double DistanceSquared = FVector2D::DistSquared(Center, Enemy.Pos);
		if (DistanceSquared > FMath::Square(static_cast<double>(Radius + Enemy.Radius)))
		{
			continue;
		}

		const float PreviousHp = Enemy.Hp;
		Enemy.Hp = FMath::Min(Enemy.MaxHp, Enemy.Hp + Amount);
		if (Enemy.Hp <= PreviousHp)
		{
			continue;
		}
		++Healed;
		Total += Enemy.Hp - PreviousHp;

		// Self-healing uses the source mark. Keep boss links first and favor the nearest other recipients.
		if (DistanceSquared <= FMath::Square(0.5))
		{
			continue;
		}
		const int32 InsertAt = Links.IndexOfByPredicate([&Enemy, DistanceSquared](const FHealLink& Link)
		{
			return Enemy.bBoss != Link.bBoss ? Enemy.bBoss : DistanceSquared < Link.DistanceSquared;
		});
		if (InsertAt != INDEX_NONE || Links.Num() < WS2EnemyHeal::MaxRecipients)
		{
			if (Links.Num() == WS2EnemyHeal::MaxRecipients)
			{
				Links.Pop(EAllowShrinking::No);
			}
			Links.Insert(FHealLink{Enemy.Pos, DistanceSquared, Enemy.bBoss}, InsertAt == INDEX_NONE ? Links.Num() : InsertAt);
		}
	}

	if (Healed == 0 || !Arena)
	{
		return false;
	}

	const auto WorldAnchor = [this](const FVector2D& Position)
	{
		const FVector2D World = Arena->ArenaToWorld(Position);
		return FVector(World.X, World.Y, 12.0);
	};
	if (HealCues.Num() >= WS2EnemyHeal::MaxCues)
	{
		HealCues.RemoveAt(0, 1, EAllowShrinking::No);
	}
	FWS2EnemyHealCue& Cue = HealCues.AddDefaulted_GetRef();
	Cue.Serial = ++NextHealCueSerial;
	Cue.Source = WorldAnchor(Center);
	Cue.StartedAt = GetWorld()->GetTimeSeconds();
	for (const FHealLink& Link : Links)
	{
		Cue.Recipients.Add(WorldAnchor(Link.Position));
	}
	ForceNetUpdate();

	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2healtrace"));
	if (bTrace)
	{
		FString Endpoints;
		for (const FVector& End : Cue.Recipients)
		{
			if (!Endpoints.IsEmpty())
			{
				Endpoints += TEXT("|");
			}
			Endpoints += FString::Printf(TEXT("%.1f,%.1f,%.1f"), End.X, End.Y, End.Z);
		}
		const TCHAR* RoleName = GetNetMode() == NM_ListenServer ? TEXT("host") : TEXT("solo");
		WS2PackageTrace::Write(FString::Printf(
			TEXT("HEAL PULSE role=%s serial=%d healed=%d total=%.3f links=%d budget=%d source=(%.1f,%.1f,%.1f) endpoints=%s"),
			RoleName, Cue.Serial, Healed, Total, Cue.Recipients.Num(), WS2EnemyHeal::MaxRecipients,
			Cue.Source.X, Cue.Source.Y, Cue.Source.Z, Endpoints.IsEmpty() ? TEXT("-") : *Endpoints));
	}
	return true;
}
