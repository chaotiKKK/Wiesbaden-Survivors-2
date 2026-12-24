#include "WS2GameMode.h"

#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2EnemyMelee.h"
#include "WS2EvadePath.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

namespace
{
	constexpr double MeleeReactionSeconds = 0.12;
	constexpr double MeleeEscapeWindowSeconds = 0.10;
	constexpr double PreferredEvadeTravel = 110.0;
	constexpr double MinimumEvadeTravel = 60.0;

	void WriteWeaponStats(const AWS2Crowd* Crowd, const AWS2PlayerPawn* Pawn, const TCHAR* Stage)
	{
		if (!Crowd || !Pawn)
		{
			return;
		}
		const UWS2WeaponComponent* Weapon = Pawn->GetWeapon();
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF WEAPON STATS stage=%s weapon=%s tier=%d %s"),
			Stage, Weapon ? *Weapon->GetWeaponId() : TEXT("none"), Weapon ? Weapon->GetTier() : -1,
			*Crowd->WeaponProofDiag()));
	}

	struct FCampaignEvade
	{
		const FWS2MeleeCue* Cue = nullptr;
		FVector2D Heading = FVector2D::ZeroVector;
		double ClearTravel = 0.0;
	};

	FCampaignEvade ChooseMeleeEvade(const AWS2Arena& Arena, const AWS2Crowd& Crowd,
		const AWS2PlayerController& Controller, const FVector2D& At, double Radius,
		const FVector2D& TravelIntent, double Now, bool bAllowHeadlessCues)
	{
		FCampaignEvade Evade;
		int32 Width = 0;
		int32 Height = 0;
		Controller.GetViewportSize(Width, Height);
		const bool bHasViewport = Width > 0 && Height > 0;
		for (const FWS2MeleeCue& Cue : Crowd.GetMeleeCues())
		{
			if (Now - Cue.StartedAt < MeleeReactionSeconds || Cue.ResolveAt - Now < MeleeEscapeWindowSeconds ||
				(Evade.Cue && Cue.ResolveAt >= Evade.Cue->ResolveAt) ||
				!WS2EnemyMelee::Contains(Cue.Start, Cue.End, Cue.HalfWidth, At, Radius))
			{
				continue;
			}

			// The rendered outline is raised along the viewing ray from the ground
			// capsule. The headless melee kite has no viewport, so it reads the
			// cue rectangles directly instead of skipping every attack.
			if (!bHasViewport)
			{
				if (!bAllowHeadlessCues)
				{
					continue;
				}
			}
			else
			{
				const FVector2D Center = Arena.ArenaToWorld((Cue.Start + Cue.End) * 0.5);
				FVector2D Screen;
				if (!Controller.ProjectWorldLocationToScreen(FVector(Center.X, Center.Y, 10.0), Screen) ||
					Screen.X < 0.0 || Screen.Y < 0.0 || Screen.X >= Width || Screen.Y >= Height)
				{
					continue;
				}
			}
			if (!WS2EnemyMelee::IsClear(Arena, Cue.Start, At))
			{
				continue;
			}

			const FVector2D Along = (Cue.End - Cue.Start).GetSafeNormal();
			const FVector2D Across(-Along.Y, Along.X);
			const FVector2D Preferred = FVector2D::DotProduct(Across, TravelIntent) >= 0.0 ? Across : -Across;
			const FVector2D Directions[] = {Preferred, -Preferred};
			FCampaignEvade Exit;
			for (const FVector2D& Direction : Directions)
			{
				const double Clear = WS2EvadePath::ClearDistance(Arena, At, Direction, PreferredEvadeTravel, Radius);
				if (Clear >= MinimumEvadeTravel && Clear > Exit.ClearTravel &&
					!WS2EnemyMelee::Contains(Cue.Start, Cue.End, Cue.HalfWidth, At + Direction * MinimumEvadeTravel, Radius))
				{
					Exit = {&Cue, Direction, Clear};
				}
			}
			if (Exit.Cue)
			{
				Evade = Exit;
			}
		}
		return Evade;
	}

	FVector2D ChooseRangedKiteDirection(const AWS2Arena& Arena, const AWS2Crowd& Crowd,
		const FVector2D& At, double Radius, const FVector2D& Preferred, const FVector2D& Center,
		const FVector2D* TargetBias = nullptr, double OrbitRadius = 330.0)
	{
		constexpr double Probe = 260.0;
		constexpr double Step = 140.0;
		const TArray<AWS2Crowd::FEnemy>& Enemies = Crowd.GetEnemies();
		FVector2D Radial = (At - Center).GetSafeNormal();
		if (Radial.IsNearlyZero())
		{
			Radial = FVector2D(1.0, 0.0);
		}
		const FVector2D Tangent(-Radial.Y, Radial.X);
		const double RadiusNow = FVector2D::Distance(At, Center);
		const double Push = FMath::Clamp((RadiusNow - OrbitRadius) / 160.0, -1.0, 1.0);
		const FVector2D Base = (Tangent - Radial * Push * 0.9).GetSafeNormal();
		FVector2D Best = Base;
		double BestScore = -1e30;
		constexpr int32 DirectionCount = 24;
		for (int32 Index = 0; Index < DirectionCount; ++Index)
		{
			const double Angle = 2.0 * PI * Index / DirectionCount;
			const FVector2D Direction(FMath::Cos(Angle), FMath::Sin(Angle));
			const double Clear = WS2EvadePath::ClearDistance(Arena, At, Direction, Probe, Radius);
			if (Clear < 60.0)
			{
				continue;
			}
			const FVector2D Next = At + Direction * FMath::Min(Clear, Step);
			const FVector2D Mid = At + Direction * FMath::Min(Clear, 240.0);
			double Nearest = 1e9;
			double Pressure = 0.0;
			double MidPressure = 0.0;
			for (const AWS2Crowd::FEnemy& Enemy : Enemies)
			{
				if (!Enemy.bAlive)
				{
					continue;
				}
				const double Gap = FVector2D::Distance(Next, Enemy.Pos) - Enemy.Radius - Radius;
				Nearest = FMath::Min(Nearest, Gap);
				if (Gap < 150.0)
				{
					const double Urgency = (150.0 - FMath::Max(0.0, Gap)) / 150.0;
					Pressure += Urgency * Urgency;
				}
				const double MidGap = FVector2D::Distance(Mid, Enemy.Pos) - Enemy.Radius - Radius;
				if (MidGap < 150.0)
				{
					const double Urgency = (150.0 - FMath::Max(0.0, MidGap)) / 150.0;
					MidPressure += Urgency * Urgency;
				}
			}
			if (Nearest > 1e8)
			{
				Nearest = 220.0;
			}
			double Score = FVector2D::DotProduct(Direction, Base) * (TargetBias ? 20.0 : 150.0)
				+ FMath::Min(Clear, Probe) / Probe * 40.0
				+ FMath::Min(Nearest, 220.0) * 0.7
				- Pressure * 300.0 - MidPressure * 220.0
				+ FVector2D::DotProduct(Direction, Preferred) * 30.0;
			if (TargetBias)
			{
				const FVector2D ToTarget = (*TargetBias - At).GetSafeNormal();
				Score += FVector2D::DotProduct(Direction, ToTarget) * 650.0;
			}
			const double NextRadius = FVector2D::Distance(Next, Center);
			if (NextRadius > OrbitRadius + 140.0)
			{
				Score -= (NextRadius - OrbitRadius - 140.0) * 10.0;
			}
			const double InnerRadius = FMath::Max(100.0, OrbitRadius * 0.72);
			if (NextRadius < InnerRadius)
			{
				Score -= (InnerRadius - NextRadius) * 8.0;
			}
			if (Score > BestScore)
			{
				BestScore = Score;
				Best = Direction;
			}
		}
		return Best;
	}

	bool FindProofShieldSource(const AWS2Crowd& Crowd, const FVector2D& At, double MaxDistance,
		FVector2D& OutPosition)
	{
		double BestDistSq = FMath::Square(MaxDistance);
		bool bFound = false;
		const WS2::FDatabase& Db = WS2::FDatabase::Get();
		for (const AWS2Crowd::FEnemy& Enemy : Crowd.GetEnemies())
		{
			if (!Enemy.bAlive || Enemy.bBoss || !Db.Enemies.IsValidIndex(Enemy.DefIndex))
			{
				continue;
			}
			const FString& AI = Db.EnemyByIndex(Enemy.DefIndex).AI;
			if (AI != TEXT("shielded") && AI != TEXT("aura"))
			{
				continue;
			}
			const double DistSq = FVector2D::DistSquared(At, Enemy.Pos);
			if (DistSq <= BestDistSq)
			{
				BestDistSq = DistSq;
				OutPosition = Enemy.Pos;
				bFound = true;
			}
		}
		return bFound;
	}

	// Proof-only melee kiting: circle the arena at the orbit radius, but steer
	// around enemy clusters and walls instead of running a fixed circle. The
	// bot keeps enemies near the melee edge while staying out of contact range.
	// A preferred point lets the bot leave the ring briefly to remove a shield
	// source; the preferred target itself does not count as a threat.
	FVector2D ChooseMeleeKiteDirection(const AWS2Arena& Arena, const AWS2Crowd& Crowd,
		const FVector2D& At, double Radius, double OrbitRadius, const FVector2D& Center,
		const FVector2D* PreferPoint = nullptr)
	{
		constexpr double Probe = 280.0;
		const TArray<AWS2Crowd::FEnemy>& Enemies = Crowd.GetEnemies();
		FVector2D Radial = (At - Center).GetSafeNormal();
		if (Radial.IsNearlyZero())
		{
			Radial = FVector2D(1.0, 0.0);
		}
		const FVector2D Tangent(-Radial.Y, Radial.X);
		const double RadiusNow = FVector2D::Distance(At, Center);
		const double Push = FMath::Clamp((RadiusNow - OrbitRadius) / 150.0, -1.0, 1.0);
		const FVector2D OrbitBase = (Tangent - Radial * Push * 0.75).GetSafeNormal();
		const bool bHasPrefer = PreferPoint != nullptr;
		const FVector2D ToPrefer = bHasPrefer ? (*PreferPoint - At) : FVector2D::ZeroVector;
		const double PreferDist = ToPrefer.Size();
		const bool bChasePrefer = bHasPrefer && PreferDist > 95.0;
		const FVector2D PreferDir = PreferDist > 1.0 ? ToPrefer / PreferDist : FVector2D::ZeroVector;
		const FVector2D Base = bChasePrefer ? (PreferDir + Tangent * 0.10).GetSafeNormal() : OrbitBase;
		double NearestGap = 1e9;
		FVector2D NearestPos = FVector2D::ZeroVector;
		for (const AWS2Crowd::FEnemy& Enemy : Enemies)
		{
			if (!Enemy.bAlive || Enemy.bBoss)
			{
				continue;
			}
			const double Gap = FVector2D::Distance(At, Enemy.Pos) - Enemy.Radius - Radius;
			if (Gap < NearestGap)
			{
				NearestGap = Gap;
				NearestPos = Enemy.Pos;
			}
		}
		// When nothing is in reach yet, drift toward the nearest target so waves
		// clear quickly; the pressure terms below still steer away from contact.
		const FVector2D Engage = !bHasPrefer && NearestGap > 150.0 && NearestGap < 1e8
			? (NearestPos - At).GetSafeNormal() : FVector2D::ZeroVector;
		FVector2D Best = Base;
		double BestScore = -1e30;
		constexpr int32 DirectionCount = 32;
		for (int32 Index = 0; Index < DirectionCount; ++Index)
		{
			const double Angle = 2.0 * PI * Index / DirectionCount;
			const FVector2D Direction(FMath::Cos(Angle), FMath::Sin(Angle));
			const double Clear = WS2EvadePath::ClearDistance(Arena, At, Direction, Probe, Radius);
			if (Clear < 45.0)
			{
				continue;
			}
			const double Step = FMath::Min(Clear, 120.0);
			const double Far = FMath::Min(Clear, 230.0);
			const double NearDist = FMath::Min(Clear, 55.0);
			const FVector2D NearPoint = At + Direction * NearDist;
			const FVector2D NextPoint = At + Direction * Step;
			const FVector2D FarPoint = At + Direction * Far;
			double Pressure = 0.0;
			double FarPressure = 0.0;
			double Contact = 0.0;
			for (const AWS2Crowd::FEnemy& Enemy : Enemies)
			{
				if (!Enemy.bAlive || (Enemy.bBoss && !bHasPrefer))
				{
					continue;
				}
				if (bHasPrefer && !Enemy.bBoss && FVector2D::DistSquared(Enemy.Pos, *PreferPoint) < 1.0)
				{
					continue;
				}
				const double HitRadius = Enemy.Radius + Radius;
				const double NearGap = FVector2D::Distance(NearPoint, Enemy.Pos) - HitRadius;
				if (NearGap < 28.0)
				{
					const double Urgency = (28.0 - FMath::Max(0.0, NearGap)) / 28.0;
					Contact += Urgency * Urgency;
				}
				const double NextGap = FVector2D::Distance(NextPoint, Enemy.Pos) - HitRadius;
				if (NextGap < 135.0)
				{
					const double Urgency = (135.0 - FMath::Max(0.0, NextGap)) / 135.0;
					Pressure += Urgency * Urgency;
				}
				if (NextGap < 42.0)
				{
					const double Urgency = (42.0 - FMath::Max(0.0, NextGap)) / 42.0;
					Contact += Urgency * Urgency;
				}
				const double FarGap = FVector2D::Distance(FarPoint, Enemy.Pos) - HitRadius;
				if (FarGap < 125.0)
				{
					const double Urgency = (125.0 - FMath::Max(0.0, FarGap)) / 125.0;
					FarPressure += Urgency * Urgency;
				}
			}
			double Score = FVector2D::DotProduct(Direction, Base) * 125.0
				+ FMath::Min(Clear, Probe) / Probe * 50.0
				- Pressure * 360.0 - FarPressure * 230.0 - Contact * 1200.0;
			if (!Engage.IsNearlyZero())
			{
				Score += FVector2D::DotProduct(Direction, Engage) * 55.0;
			}
			if (bChasePrefer)
			{
				Score += FVector2D::DotProduct(Direction, PreferDir) * 180.0;
			}
			if (Clear < 100.0)
			{
				Score -= (100.0 - Clear) * 12.0;
			}
			const double NextRadius = FVector2D::Distance(NextPoint, Center);
			const double OuterSlack = bHasPrefer ? 520.0 : 180.0;
			if (NextRadius > OrbitRadius + OuterSlack)
			{
				Score -= (NextRadius - OrbitRadius - OuterSlack) * (bHasPrefer ? 8.0 : 12.0);
			}
			const double InnerRadius = FMath::Max(90.0, OrbitRadius * 0.5);
			if (NextRadius < InnerRadius)
			{
				Score -= (InnerRadius - NextRadius) * 8.0;
			}
			if (Score > BestScore)
			{
				BestScore = Score;
				Best = Direction;
			}
		}
		return Best;
	}

	bool FindBossSafeLane(const AWS2Arena& Arena, const AWS2GameState* GameState, double Now,
		const FVector2D& At, bool bRanged, double RangedRadius, double FanRadius, FVector2D& OutOrigin,
		FVector2D& OutDirection, double& OutGap, double& OutStartTime, int32& OutSerial, double& OutRadius,
		double& OutRotationRate)
	{
		if (!GameState)
		{
			return false;
		}
		const FWS2BossWarning* Active = nullptr;
		for (const FWS2BossWarning& Warning : GameState->BossWarnings)
		{
			if (Warning.Style != EWS2BossWarningStyle::Charge && Warning.Ends.Num() >= 3 &&
				Now >= Warning.StartTime && Now < Warning.ImpactTime &&
				(!Active || Warning.ImpactTime < Active->ImpactTime))
			{
				Active = &Warning;
			}
		}
		if (!Active)
		{
			return false;
		}
		const FVector2D Origin = Arena.WorldToArena(FVector2D(Active->Origin.X, Active->Origin.Y));
		TArray<double> Angles;
		Angles.Reserve(Active->Ends.Num());
		for (const FVector& End : Active->Ends)
		{
			const FVector2D EndArena = Arena.WorldToArena(FVector2D(End.X, End.Y));
			const FVector2D Direction = EndArena - Origin;
			if (Direction.SizeSquared() > 1.0)
			{
				Angles.Add(FMath::Atan2(Direction.Y, Direction.X));
			}
		}
		if (Angles.Num() < 3)
		{
			return false;
		}
		Angles.Sort();
		double BestGap = -1.0;
		double BestStart = 0.0;
		double BestEnd = 0.0;
		for (int32 Index = 0; Index < Angles.Num(); ++Index)
		{
			const double First = Angles[Index];
			const double Second = Index + 1 < Angles.Num() ? Angles[Index + 1] : Angles[0] + 2.0 * PI;
			const double Gap = Second - First;
			if (Gap > BestGap)
			{
				BestGap = Gap;
				BestStart = First;
				BestEnd = Second;
			}
		}
		const double HalfGap = FMath::Min(BestGap * 0.5, static_cast<double>(PI) * 0.5);
		const double Center = BestStart + BestGap * 0.5;
		const FVector2D Extent = Arena.GetExtent();
		const double BoundMargin = 70.0 + 34.0 + 8.0;
		const auto RayLimit = [&Extent, BoundMargin](const FVector2D& From, const FVector2D& Dir, double Limit)
		{
			double Best = Limit;
			if (Dir.X > 1e-4)
			{
				Best = FMath::Min(Best, (Extent.X - BoundMargin - From.X) / Dir.X);
			}
			else if (Dir.X < -1e-4)
			{
				Best = FMath::Min(Best, (BoundMargin - From.X) / Dir.X);
			}
			if (Dir.Y > 1e-4)
			{
				Best = FMath::Min(Best, (Extent.Y - BoundMargin - From.Y) / Dir.Y);
			}
			else if (Dir.Y < -1e-4)
			{
				Best = FMath::Min(Best, (BoundMargin - From.Y) / Dir.Y);
			}
			return Best;
		};
		const auto PickAngle = [&](double Radius, double& OutLow, double& OutHigh)
		{
			// Stay in the largest ray gap. With a wide fan the nearest safe edge is
			// enough; with a ring the gap midpoint is the only clean line.
			const double Margin = FMath::Asin(FMath::Clamp(55.0 / Radius, 0.0, 0.95));
			OutLow = BestStart + Margin;
			OutHigh = BestEnd - Margin;
			if (OutHigh <= OutLow)
			{
				return Center;
			}
			const double PlayerAngle = FMath::Atan2(At.Y - Origin.Y, At.X - Origin.X);
			double Delta = PlayerAngle - Center;
			while (Delta > PI)
			{
				Delta -= 2.0 * PI;
			}
			while (Delta < -PI)
			{
				Delta += 2.0 * PI;
			}
			return FMath::Clamp(Center + Delta, OutLow, OutHigh);
		};
		// A wide fan is escaped sideways; a closer ring leaves enough time to
		// clear the edge ray before the volley fires.
		double Radius = bRanged ? (Active->Style == EWS2BossWarningStyle::Fan ? FanRadius : RangedRadius)
			: FMath::Clamp(52.0 / FMath::Max(0.05, FMath::Sin(HalfGap)), 150.0, 180.0);
		double Low = 0.0;
		double High = 0.0;
		double Chosen = PickAngle(Radius, Low, High);
		FVector2D Dir(FMath::Cos(Chosen), FMath::Sin(Chosen));
		const double Available = RayLimit(Origin, Dir, Radius);
		if (Available < Radius)
		{
			Radius = FMath::Max(110.0, Available);
			Chosen = PickAngle(Radius, Low, High);
			Dir = FVector2D(FMath::Cos(Chosen), FMath::Sin(Chosen));
			Radius = FMath::Min(Radius, FMath::Max(110.0, RayLimit(Origin, Dir, Radius)));
		}
		OutOrigin = Origin;
		OutDirection = Dir;
		OutGap = BestGap;
		OutStartTime = Active->StartTime;
		OutSerial = Active->Serial;
		OutRadius = Radius;
		OutRotationRate = Active->Style == EWS2BossWarningStyle::Cross ? 0.5 : 1.0;
		return true;
	}

	bool CampaignProofDebug()
	{
		static const bool bEnabled = FParse::Param(FCommandLine::Get(), TEXT("ws2proofdebug"));
		return bEnabled;
	}

	FString CampaignProofStrategy()
	{
		static const FString Value = []()
		{
			FString Parsed;
			FParse::Value(FCommandLine::Get(), TEXT("ws2campaignproofstrategy="), Parsed);
			Parsed = Parsed.ToLower();
			if (Parsed != TEXT("melee") && Parsed != TEXT("ranged") && Parsed != TEXT("defense"))
			{
				return FString(TEXT("mixed"));
			}
			return Parsed;
		}();
		return Value;
	}

	bool IsStrategyWeaponAllowed(const FString& Strategy, const FString& WeaponId)
	{
		if (Strategy != TEXT("melee") && Strategy != TEXT("ranged"))
		{
			return true;
		}
		const WS2::FWeaponDef* Def = WS2::FDatabase::Get().FindWeapon(WeaponId);
		if (!Def)
		{
			return false;
		}
		if (Strategy == TEXT("melee"))
		{
			return Def->Kind == TEXT("melee");
		}
		return Def->Kind == TEXT("projectile") || Def->Kind == TEXT("hitscan") || Def->Kind == TEXT("chain") ||
			Def->Kind == TEXT("cone") || Def->Kind == TEXT("stream");
	}

	int32 CardPriority(const FWS2ShopOffer& Offer, bool bNeedsSustain, const FString& Strategy)
	{
		const auto IsDefensive = [&Offer]()
		{
			return Offer.Id == TEXT("hpRegen") || Offer.Id == TEXT("lifesteal") || Offer.Id == TEXT("armor");
		};
		if (Offer.Kind == TEXT("weapon"))
		{
			return 300 + 15 * Offer.Tier;
		}
		if (Offer.Kind == TEXT("item"))
		{
			const WS2::FItemDef* Item = WS2::FDatabase::Get().FindItem(Offer.Id);
			if (!Item)
			{
				return 100;
			}
			const auto Stat = [Item](const TCHAR* Key)
			{
				const float* Value = Item->Stats.Find(Key);
				return Value ? *Value : 0.f;
			};
			float Score = 200.f;
			if (Strategy == TEXT("melee"))
			{
				Score += Stat(TEXT("armor")) * 22.f + Stat(TEXT("maxHp")) * 1.4f + Stat(TEXT("hpRegen")) * 30.f +
					Stat(TEXT("dodge")) * 7.f + Stat(TEXT("lifesteal")) * 9.f + Stat(TEXT("melee")) * 5.f +
					Stat(TEXT("speed")) * 2.f + Stat(TEXT("dmgP")) * 2.f + Stat(TEXT("atkSpd")) * 2.f +
					Stat(TEXT("knock")) * 0.5f;
				if (Stat(TEXT("maxHp")) < 0.f) Score -= 80.f;
				if (Stat(TEXT("speed")) < 0.f) Score -= 40.f;
				if (Stat(TEXT("armor")) < 0.f) Score -= 80.f;
				if (Stat(TEXT("lifesteal")) < 0.f) Score -= 60.f;
			}
			else if (Strategy == TEXT("ranged"))
			{
				Score += Stat(TEXT("armor")) * 14.f + Stat(TEXT("maxHp")) * 1.1f + Stat(TEXT("hpRegen")) * 24.f +
					Stat(TEXT("dodge")) * 7.f + Stat(TEXT("ranged")) * 5.f + Stat(TEXT("dmgP")) * 2.5f +
					Stat(TEXT("atkSpd")) * 2.5f + Stat(TEXT("crit")) * 2.f + Stat(TEXT("range")) * 2.f +
					Stat(TEXT("pierce")) * 25.f + Stat(TEXT("bounce")) * 18.f + Stat(TEXT("speed")) * 1.5f;
				if (Stat(TEXT("maxHp")) < 0.f) Score -= 60.f;
				if (Stat(TEXT("speed")) < 0.f) Score -= 30.f;
				if (Stat(TEXT("armor")) < 0.f) Score -= 60.f;
				if (Stat(TEXT("hpRegen")) < 0.f) Score -= 60.f;
			}
			if (Stat(TEXT("maxHp")) < 0.f || Stat(TEXT("speed")) < 0.f || Stat(TEXT("armor")) < 0.f ||
				Stat(TEXT("lifesteal")) < 0.f || Stat(TEXT("hpRegen")) < 0.f)
			{
				return 0;
			}
			if (bNeedsSustain)
			{
				Score += Stat(TEXT("armor")) * 10.f + Stat(TEXT("maxHp")) * 0.8f + Stat(TEXT("hpRegen")) * 20.f +
					Stat(TEXT("dodge")) * 4.f + Stat(TEXT("lifesteal")) * 6.f;
			}
			return Score >= 260.f ? FMath::RoundToInt(Score) : 0;
		}
		if (Offer.Kind == TEXT("stat"))
		{
			if (Strategy == TEXT("melee"))
			{
				if (IsDefensive()) return bNeedsSustain ? 400 : 240;
				if (Offer.Id == TEXT("melee")) return 280;
				if (Offer.Id == TEXT("dmgP")) return 250;
				if (Offer.Id == TEXT("dodge")) return 230;
				if (Offer.Id == TEXT("maxHp") || Offer.Id == TEXT("atkSpd")) return 220;
				if (Offer.Id == TEXT("speed")) return 200;
				if (Offer.Id == TEXT("crit") || Offer.Id == TEXT("critDmg")) return 150;
				return 100;
			}
			if (Strategy == TEXT("ranged"))
			{
				if (IsDefensive()) return bNeedsSustain ? 400 : 240;
				if (Offer.Id == TEXT("ranged")) return 280;
				if (Offer.Id == TEXT("dmgP")) return 250;
				if (Offer.Id == TEXT("dodge")) return 220;
				if (Offer.Id == TEXT("maxHp") || Offer.Id == TEXT("atkSpd")) return 220;
				if (Offer.Id == TEXT("speed")) return 200;
				if (Offer.Id == TEXT("crit") || Offer.Id == TEXT("critDmg") || Offer.Id == TEXT("elem")) return 190;
				return 100;
			}
			if (Strategy == TEXT("defense"))
			{
				if (IsDefensive()) return 420;
				if (Offer.Id == TEXT("maxHp")) return 320;
				if (Offer.Id == TEXT("dodge")) return 300;
				if (Offer.Id == TEXT("speed")) return 240;
				if (Offer.Id == TEXT("dmgP") || Offer.Id == TEXT("atkSpd")) return 160;
				return 120;
			}
			if (IsDefensive())
			{
				return bNeedsSustain ? 400 : 170;
			}
			if (Offer.Id == TEXT("dmgP") || Offer.Id == TEXT("atkSpd"))
			{
				return 160;
			}
		}
		return Strategy == TEXT("defense") && Offer.Kind == TEXT("item") ? 220 : 100;
	}
}

void AWS2GameMode::TickCampaignProof()
{
	static const bool bRequested = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignproof"));
	static const int32 LastWave = [] {
		int32 Value = 0;
		FParse::Value(FCommandLine::Get(), TEXT("ws2campaignproofwaves="), Value);
		return FMath::Max(0, Value);
	}();
	static bool bCompleteLogged = false;
	if (bRequested && bRunStarted && HasFinishedRun())
	{
		if (LastWave > 0 && Director && Director->GetWave() >= LastWave && !bCompleteLogged)
		{
			bCompleteLogged = true;
			const double Now = GetWorld()->GetTimeSeconds();
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF WAVE END wave=%d time=%.3f hp=%.2f maxhp=%.2f damage=%.2f"),
				Director->GetWave(), Now, PlayerPawn ? PlayerPawn->Hp : 0.f, PlayerPawn ? PlayerPawn->MaxHp : 0.f,
				PlayerPawn ? PlayerPawn->GetTotalDamageTaken() - CampaignProofDamageAtWaveStart : 0.f));
			WriteWeaponStats(Crowd, PlayerPawn, TEXT("COMPLETE"));
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF COMPLETE wave=%d hp=%.2f time=%.3f"),
				Director->GetWave(), PlayerPawn ? PlayerPawn->Hp : 0.f, Now));
		}
		WriteWeaponStats(Crowd, PlayerPawn, TEXT("END"));
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF END wave=%d hp=%.2f time=%.3f"),
			Director ? Director->GetWave() : 0, PlayerPawn ? PlayerPawn->Hp : 0.f,
			GetWorld()->GetTimeSeconds()));
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		return;
	}
	if (!bRequested || GetNetMode() != NM_Standalone || bProofMode || !bRunStarted ||
		HasFinishedRun() || !Director || !Arena || !IsValid(PlayerPawn) || PlayerPawn->bDown)
	{
		return;
	}

	AWS2PlayerController* Controller = PlayerPawn->GetController<AWS2PlayerController>();
	if (!Controller || !Controller->IsLocalController())
	{
		return;
	}
	// Proof harness: during a boss wave, aim at the boss. On the final tower the
	// melee bot clears the shielded adds first so they cannot shield the boss.
	bool bProofClearAdds = false;
	float ProofAddThreatRange = 0.f;
	if (Crowd && Crowd->HasBossAlive())
	{
		if (CampaignProofStrategy() == TEXT("ranged"))
		{
			bProofClearAdds = true;
			ProofAddThreatRange = 72.f;
		}
		else if (CampaignProofStrategy() == TEXT("melee"))
		{
			FString FocusBossId;
			if (Crowd->GetProofBossDefId(FocusBossId) && FocusBossId == TEXT("marktturm"))
			{
				bProofClearAdds = true;
				ProofAddThreatRange = 72.f;
			}
		}
	}
	PlayerPawn->SetProofBossFocus(Crowd && Crowd->HasBossAlive(), bProofClearAdds, ProofAddThreatRange);
	if (!Crowd || !Crowd->HasBossAlive())
	{
		CampaignProofRingLatched = false;
		CampaignProofRingSerial = -1;
	}

	if (!bCampaignProofLoadoutApplied)
	{
		bCampaignProofLoadoutApplied = true;
		if (UWS2WeaponComponent* Primary = PlayerPawn->GetWeapon())
		{
			if (!CampaignProofWeapon.IsEmpty())
			{
				int32 Tier = CampaignProofWeaponTier;
				if (Tier < 0 && Primary->GetDef())
				{
					Tier = Primary->GetDef()->Tiers.Num() - 1;
				}
				Primary->SetWeapon(CampaignProofWeapon, FMath::Max(0, Tier));
			}
		}
		if (UWS2WeaponComponent* Primary = PlayerPawn->GetWeapon())
		{
			Primary->ResetProofRandomStream();
		}
		if (Crowd)
		{
			Crowd->ResetWeaponProofStats();
			Crowd->ResetProofRandomStream();
		}
		CampaignProofMovementEpoch = GetWorld()->GetTimeSeconds();
		CampaignProofRangedHeading = FVector2D::ZeroVector;
		CampaignProofRingLatched = false;
		CampaignProofRingSerial = -1;
		CampaignProofRingAngle = 0.0;
		CampaignProofRingAnchorTime = 0.0;
		CampaignProofRingRadius = 150.0;
		CampaignProofRingRate = 0.0;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF LOADOUT weapon=%s tier=%d fixed=%d deterministic=%d strategy=%s"),
			PlayerPawn->GetWeapon() ? *PlayerPawn->GetWeapon()->GetWeaponId() : TEXT("none"),
			PlayerPawn->GetWeapon() ? PlayerPawn->GetWeapon()->GetTier() : -1,
			bCampaignProofFixedLoadout ? 1 : 0, bCampaignProofDeterministic ? 1 : 0, *CampaignProofStrategy()));
	}

	static const bool bMove = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignproofmove"));
	static const bool bEvade = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignproofevade"));
	static const bool bFire = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignprooffire"));
	static const bool bNoBuy = FParse::Param(FCommandLine::Get(), TEXT("ws2campaignproofnobuy"));
	// The melee proof uses the kite path by default. The previous orbit logic
	// stays available as an explicit comparison switch; ranged never uses it.
	static const bool bLegacyOrbit = FParse::Param(FCommandLine::Get(), TEXT("ws2prooflegacyorbit"));
	static const bool bForceMeleeKite = FParse::Param(FCommandLine::Get(), TEXT("ws2proofmeleekite"));
	const bool bMeleeKite = CampaignProofStrategy() == TEXT("melee") && (bForceMeleeKite || !bLegacyOrbit);
	static const double EvadeDelay = [] {
		double Value = 0.0;
		FParse::Value(FCommandLine::Get(), TEXT("ws2campaignproofevadedelay="), Value);
		return FMath::Clamp(Value, 0.0, 1.5);
	}();
	if (bCampaignProofDeterministic)
	{
		static const double ProofFixedHz = [] {
			double Value = 60.0;
			FParse::Value(FCommandLine::Get(), TEXT("ws2campaignprooffixedhz="), Value);
			return FMath::Clamp(Value, 20.0, 120.0);
		}();
		FApp::SetFixedDeltaTime(1.0 / ProofFixedHz);
		FApp::SetUseFixedTimeStep(true);
	}
	const double Now = GetWorld()->GetTimeSeconds();

	const int32 CurrentWave = Director->GetWave();
	if (CampaignProofObservedWave != CurrentWave)
	{
		if (CampaignProofObservedWave > 0)
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF WAVE END wave=%d time=%.3f hp=%.2f maxhp=%.2f damage=%.2f"),
				CampaignProofObservedWave, Now, PlayerPawn->Hp, PlayerPawn->MaxHp,
				PlayerPawn->GetTotalDamageTaken() - CampaignProofDamageAtWaveStart));
			WriteWeaponStats(Crowd, PlayerPawn, TEXT("WAVE_END"));
		}
		CampaignProofObservedWave = CurrentWave;
		CampaignProofDamageAtWaveStart = PlayerPawn->GetTotalDamageTaken();
	}
	if (CurrentWave > 0 && Director->IsWaveActive() && CampaignProofWaveStartLogged != CurrentWave)
	{
		CampaignProofWaveStartLogged = CurrentWave;
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF WAVE START wave=%d time=%.3f hp=%.2f maxhp=%.2f"),
			CurrentWave, Now, PlayerPawn->Hp, PlayerPawn->MaxHp));
	}

	if (LastWave > 0 && Director->GetWave() >= LastWave && !Director->IsWaveActive())
	{
		if (!bCompleteLogged)
		{
			bCompleteLogged = true;
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF WAVE END wave=%d time=%.3f hp=%.2f maxhp=%.2f damage=%.2f"),
				CurrentWave, Now, PlayerPawn->Hp, PlayerPawn->MaxHp,
				PlayerPawn->GetTotalDamageTaken() - CampaignProofDamageAtWaveStart));
			WriteWeaponStats(Crowd, PlayerPawn, TEXT("COMPLETE"));
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF COMPLETE wave=%d hp=%.2f time=%.3f"),
				CurrentWave, PlayerPawn->Hp, Now));
		}
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		return;
	}
	if (!bCampaignProofAnnounced)
	{
		bCampaignProofAnnounced = true;
		if (CampaignProofDebug())
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF TIME useFixed=%d fixed=%.5f delta=%.5f worldDelta=%.5f"),
				FApp::UseFixedTimeStep() ? 1 : 0, FApp::GetFixedDeltaTime(), FApp::GetDeltaTime(),
				GetWorld()->GetDeltaSeconds()));
		}
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF START arena=%s wave=%d move=%d invulnerable=%d nobuy=%d delay=%.2f last=%d hp=%.2f time=%.3f"),
			*Arena->GetDef().Id, Director->GetWave(), bMove ? 1 : 0,
			PlayerPawn->bInvulnerable ? 1 : 0, bNoBuy ? 1 : 0, EvadeDelay, LastWave,
			PlayerPawn->Hp, Now));
		if (bMove && bEvade)
		{
			WS2PackageTrace::Write(TEXT("CAMPAIGN PROOF CONTROL evade=visible_melee"));
		}
		if (bFire)
		{
			WS2PackageTrace::Write(TEXT("CAMPAIGN PROOF CONTROL fire=proof_once"));
		}
	}

	if (IsValid(Crowd) && Crowd->HasBossAlive())
	{
		static double LastBossLog = -1.0;
		if (CampaignProofDebug() && Now - LastBossLog >= 1.0)
		{
			LastBossLog = Now;
			FString BossId, BossName, BossKind;
			FVector2D BossWorld = FVector2D::ZeroVector;
			FVector2D BossAt = FVector2D::ZeroVector;
			float BossHpPct = 0.f;
			Crowd->GetProofBossDefId(BossId);
			Crowd->GetBossInfo(BossName, BossWorld, BossHpPct, BossKind);
			Crowd->FindAliveBossInReach(PlayerPawn->GetArenaPos(), 100000.f, BossAt);
			FVector2D ReachAt = FVector2D::ZeroVector;
			const bool bReach135 = Crowd->FindAliveBossInReach(PlayerPawn->GetArenaPos(), 135.f, ReachAt);
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF BOSS wave=%d time=%.3f id=%s hpPct=%.4f dist=%.1f focus=%d reach135=%d"),
				CurrentWave, Now, *BossId, BossHpPct,
				FVector2D::Distance(PlayerPawn->GetArenaPos(), BossAt), PlayerPawn->IsProofBossFocus() ? 1 : 0,
				bReach135 ? 1 : 0));
		}
	}

	if (!bShopOpen)
	{
		if (bFire)
		{
			// Proof control: fire the real weapon, projectile and effect code at a
			// readable cadence. FireProofOnce bypasses only the input gate.
			static double LastProofFireAt = -1.0;
			static int32 ProofFireCount = 0;
			if (Now - LastProofFireAt >= 0.35)
			{
				LastProofFireAt = Now;
				if (UWS2WeaponComponent* ProofWeapon = PlayerPawn->GetWeapon())
				{
					if (ProofWeapon->FireProofOnce())
					{
						++ProofFireCount;
						if (ProofFireCount <= 3 || ProofFireCount % 20 == 0)
						{
							WS2PackageTrace::Write(FString::Printf(
								TEXT("CAMPAIGN PROOF FIRE count=%d weapon=%s tier=%d time=%.3f"),
								ProofFireCount, *ProofWeapon->GetWeaponId(), ProofWeapon->GetTier(), Now));
						}
					}
				}
			}
		}
		if (bMove)
		{
			// Follow the open centre of the promenade through the same axes as player input.
			static const double OrbitAngular = [] {
				double Value = 0.92;
				FParse::Value(FCommandLine::Get(), TEXT("ws2prooforbitang="), Value);
				return FMath::Clamp(Value, 0.2, 3.0);
			}();
			static const double OrbitRadiusSetting = [] {
				double Value = 182.0;
				FParse::Value(FCommandLine::Get(), TEXT("ws2prooforbitradius="), Value);
				return FMath::Clamp(Value, 60.0, 500.0);
			}();
			static const double BossOrbitAngular = [] {
				double Value = -1.0;
				FParse::Value(FCommandLine::Get(), TEXT("ws2proofbossorbitang="), Value);
				return Value > 0.0 ? FMath::Clamp(Value, 0.2, 3.0) : -1.0;
			}();
			const bool bRangedStrategy = CampaignProofStrategy() == TEXT("ranged");
			const bool bBossAlive = IsValid(Crowd) && Crowd->HasBossAlive();
			const bool bMeleeBoss = CampaignProofStrategy() == TEXT("melee") && bBossAlive;
			FVector2D OrbitCenter = Arena->GetCenter();
			FVector2D BossPos = FVector2D::ZeroVector;
			const bool bHaveBossPos = bBossAlive && Crowd->FindAliveBossInReach(OrbitCenter, 100000.f, BossPos);
			FVector2D ShieldAddPos = FVector2D::ZeroVector;
			const bool bHasShieldAdd = bMeleeBoss && bHaveBossPos && bMeleeKite &&
				FindProofShieldSource(*Crowd, PlayerPawn->GetArenaPos(), 640.0, ShieldAddPos);
			if (bMeleeBoss && bHaveBossPos)
			{
				OrbitCenter = BossPos;
			}
			const double ActiveOrbitAngular = bMeleeBoss && BossOrbitAngular > 0.0 ? BossOrbitAngular : OrbitAngular;
			const double Angle = (Now - (CampaignProofMovementEpoch >= 0.0 ? CampaignProofMovementEpoch : 0.0)) * ActiveOrbitAngular;
			const double OrbitRadius = bMeleeBoss ? 150.0 : OrbitRadiusSetting;
			FVector2D Target = OrbitCenter + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * OrbitRadius;
			bool bBossRingLane = false;
			bool bBossSafeLane = false;
			bool bBossWarningActive = false;
			if (bBossAlive)
			{
				FVector2D SafeOrigin;
				FVector2D SafeDirection;
				double SafeGap = 0.0;
				double SafeStartTime = Now;
				int32 SafeSerial = -1;
				double SafeRadius = 150.0;
				double SafeRotationRate = 0.0;
				const AWS2GameState* SafeState = GetWorld()->GetGameState<AWS2GameState>();
				const FVector2D CurrentAt = PlayerPawn->GetArenaPos();
				FString ActiveBossId;
				Crowd->GetProofBossDefId(ActiveBossId);
				// The final tower summons its shield ring outside 236 units. Stay
				// inside that ring so the boss stays in the firing line.
				const double RangedSafeRadius = ActiveBossId == TEXT("marktturm") ? 170.0
					: (ActiveBossId == TEXT("sirenkollektiv") ? 150.0 : 330.0);
				double FanRadius = RangedSafeRadius;
				if (ActiveBossId == TEXT("sirenkollektiv"))
				{
					FanRadius = 150.0;
				}
				else if (ActiveBossId != TEXT("marktturm"))
				{
					const bool bPullArena = SafeState && SafeState->BossArenaState.ToString() == TEXT("pull");
					FanRadius = bPullArena ? 330.0 : 260.0;
				}
				const bool bActiveSafe = FindBossSafeLane(*Arena, SafeState, Now, CurrentAt, bRangedStrategy, RangedSafeRadius,
					FanRadius, SafeOrigin, SafeDirection, SafeGap, SafeStartTime, SafeSerial, SafeRadius, SafeRotationRate);
				if (bActiveSafe)
				{
					// The final tower summons its shield adds on the side facing the
					// player. Holding the last safe angle keeps them inside melee reach.
					if (ActiveBossId == TEXT("marktturm") && !bRangedStrategy)
					{
						SafeRotationRate = 0.0;
					}
					if (CampaignProofRingSerial != SafeSerial)
					{
						CampaignProofRingSerial = SafeSerial;
						CampaignProofRingAngle = FMath::Atan2(SafeDirection.Y, SafeDirection.X);
						CampaignProofRingAnchorTime = SafeStartTime;
						CampaignProofRingRadius = SafeRadius;
						CampaignProofRingRate = SafeRotationRate;
						CampaignProofRingLatched = true;
					}
					OrbitCenter = SafeOrigin;
					const FVector2D Dir(FMath::Cos(CampaignProofRingAngle), FMath::Sin(CampaignProofRingAngle));
					Target = OrbitCenter + Dir * CampaignProofRingRadius;
					bBossRingLane = true;
					bBossSafeLane = true;
					bBossWarningActive = true;
				}
				else if (CampaignProofRingLatched)
				{
					if (bRangedStrategy && bHaveBossPos)
					{
						OrbitCenter = BossPos;
					}
					const double Tracked = CampaignProofRingAngle + (Now - CampaignProofRingAnchorTime) * CampaignProofRingRate;
					const FVector2D Dir(FMath::Cos(Tracked), FMath::Sin(Tracked));
					Target = OrbitCenter + Dir * CampaignProofRingRadius;
					bBossSafeLane = true;
				}
				else
				{
					if (ActiveBossId == TEXT("sirenkollektiv"))
					{
						if (bRangedStrategy && bHaveBossPos)
						{
							OrbitCenter = BossPos;
						}
						const double Predicted = static_cast<double>(Crowd->GetProofElapsedTime());
						const FVector2D Dir(FMath::Cos(Predicted), FMath::Sin(Predicted));
						double Radius = bRangedStrategy ? 330.0 : 180.0;
						const FVector2D Extent = Arena->GetExtent();
						const double BoundMargin = 70.0 + 34.0 + 8.0;
						if (Dir.X > 1e-4) Radius = FMath::Min(Radius, (Extent.X - BoundMargin - OrbitCenter.X) / Dir.X);
						else if (Dir.X < -1e-4) Radius = FMath::Min(Radius, (BoundMargin - OrbitCenter.X) / Dir.X);
						if (Dir.Y > 1e-4) Radius = FMath::Min(Radius, (Extent.Y - BoundMargin - OrbitCenter.Y) / Dir.Y);
						else if (Dir.Y < -1e-4) Radius = FMath::Min(Radius, (BoundMargin - OrbitCenter.Y) / Dir.Y);
						Radius = FMath::Max(110.0, Radius);
						Target = OrbitCenter + Dir * Radius;
						bBossSafeLane = true;
					}
				}
			}
			Arena->ResolveCircle(Target, PlayerPawn->GetRadius() + 10.f);
			const FVector2D At = PlayerPawn->GetArenaPos();
			FVector2D Intent = (Target - At).GetClampedToMaxSize(64.0) / 64.0;
			if (!bBossWarningActive && bHasShieldAdd && bMeleeBoss && bMeleeKite &&
				IsValid(Crowd) && Director->IsWaveActive())
			{
				// Between boss warnings the melee bot steps out of the ring to kill
				// the shield source before it can shield the boss again. During a
				// live warning it stays on the safe lane above.
				Intent = ChooseMeleeKiteDirection(*Arena, *Crowd, At,
					PlayerPawn->GetRadius() + 10.0, 150.0, BossPos, &ShieldAddPos);
			}
			else if (bRangedStrategy && IsValid(Crowd) && Director->IsWaveActive())
			{
				const FVector2D Radial = (At - OrbitCenter).GetSafeNormal();
				const FVector2D Tangent = Radial.IsNearlyZero() ? FVector2D(1.0, 0.0) : FVector2D(-Radial.Y, Radial.X);
				const FVector2D Preferred = CampaignProofRangedHeading.IsNearlyZero() ? Tangent : CampaignProofRangedHeading;
				const FVector2D* TargetBias = bBossSafeLane ? &Target : nullptr;
				const double KiteOrbitRadius = bBossSafeLane ? CampaignProofRingRadius : 330.0;
				FVector2D Kite = ChooseRangedKiteDirection(*Arena, *Crowd, At, PlayerPawn->GetRadius(), Preferred, OrbitCenter, TargetBias, KiteOrbitRadius);
				// While a warning is live, go straight to the safe lane. Enemy
				// pressure must not slow the escape from the marked rays.
				if (bBossWarningActive)
				{
					const FVector2D Direct = (Target - At).GetSafeNormal();
					if (!Direct.IsNearlyZero())
					{
						Kite = Direct;
					}
				}
				static double LastKiteLog = -1.0;
				if (CampaignProofDebug() && Now - LastKiteLog >= 0.5)
				{
					LastKiteLog = Now;
					double NearestGap = 1e9;
					int32 Close = 0;
					for (const AWS2Crowd::FEnemy& Enemy : Crowd->GetEnemies())
					{
						if (Enemy.bAlive)
						{
							const double Gap = FVector2D::Distance(At, Enemy.Pos) - Enemy.Radius - PlayerPawn->GetRadius();
							NearestGap = FMath::Min(NearestGap, Gap);
							Close += Gap < 140.0 ? 1 : 0;
						}
					}
					WS2PackageTrace::Write(FString::Printf(
						TEXT("CAMPAIGN PROOF KITE wave=%d time=%.3f x=%.1f y=%.1f gap=%.1f close=%d hp=%.1f dx=%.2f dy=%.2f bossSafe=%d tx=%.1f ty=%.1f"),
						Director->GetWave(), Now, At.X, At.Y, NearestGap > 1e8 ? -1.0 : NearestGap, Close,
						PlayerPawn->Hp, Kite.X, Kite.Y, bBossSafeLane ? 1 : 0, Target.X, Target.Y));
				}
				CampaignProofRangedHeading = Kite;
				Intent = Kite;
			}
			else if (bMeleeKite && CampaignProofStrategy() == TEXT("melee") && !bBossAlive &&
				IsValid(Crowd) && Director->IsWaveActive())
			{
				const FVector2D Kite = ChooseMeleeKiteDirection(*Arena, *Crowd, At,
					PlayerPawn->GetRadius() + 10.0, OrbitRadiusSetting, Arena->GetCenter());
				static double LastMeleeKiteLog = -1.0;
				if (CampaignProofDebug() && Now - LastMeleeKiteLog >= 0.5)
				{
					LastMeleeKiteLog = Now;
					double NearestGap = 1e9;
					int32 Close = 0;
					for (const AWS2Crowd::FEnemy& Enemy : Crowd->GetEnemies())
					{
						if (Enemy.bAlive)
						{
							const double Gap = FVector2D::Distance(At, Enemy.Pos) - Enemy.Radius - PlayerPawn->GetRadius();
							NearestGap = FMath::Min(NearestGap, Gap);
							Close += Gap < 60.0 ? 1 : 0;
						}
					}
					WS2PackageTrace::Write(FString::Printf(
						TEXT("CAMPAIGN PROOF MELEE KITE wave=%d time=%.3f x=%.1f y=%.1f gap=%.1f close=%d hp=%.1f dx=%.2f dy=%.2f"),
						Director->GetWave(), Now, At.X, At.Y, NearestGap > 1e8 ? -1.0 : NearestGap, Close,
						PlayerPawn->Hp, Kite.X, Kite.Y));
				}
				Intent = Kite;
			}
			FCampaignEvade Evade;
			const int32 Wave = Director->GetWave();

			// A late input fires at its due time even if the melee attack has
			// already resolved. The hit lands, then the dash still starts.
			if (CampaignProofPendingEvadeSerial >= 0 && Now >= CampaignProofPendingEvadeAt)
			{
				Controller->RequestEvade();
				WS2PackageTrace::Write(FString::Printf(
					TEXT("CAMPAIGN PROOF EVADE INPUT wave=%d serial=%d kind=%d clear=0.00 dx=%.3f dy=%.3f hp=%.2f time=%.3f remaining=%.3f late=1"),
					Wave, CampaignProofPendingEvadeSerial, CampaignProofPendingEvadeKind,
					CampaignProofPendingEvadeHeading.X, CampaignProofPendingEvadeHeading.Y,
					PlayerPawn->Hp, Now, CampaignProofPendingEvadeResolveAt - Now));
				CampaignProofPendingEvadeSerial = -1;
				CampaignProofPendingEvadeAt = -1.0;
			}

			if (bEvade && !bBossRingLane && CampaignProofPendingEvadeSerial < 0 && IsValid(Crowd) && Director->IsWaveActive() &&
				!PlayerPawn->IsEvading() && PlayerPawn->GetEvadeCooldownLeft() <= 0.f)
			{
				Evade = ChooseMeleeEvade(*Arena, *Crowd, *Controller, At, PlayerPawn->GetRadius(), Intent, Now, bMeleeKite);
				if (Evade.Cue)
				{
					Intent = Evade.Heading;
					if (CampaignProofDangerWave != Wave)
					{
						CampaignProofDangerWave = Wave;
						int32 SafePaths = 0;
						for (int32 Index = 0; Index < 16; ++Index)
						{
							const double SampleAngle = 2.0 * PI * Index / 16.0;
							const FVector2D Direction(FMath::Cos(SampleAngle), FMath::Sin(SampleAngle));
							const double Clear = WS2EvadePath::ClearDistance(*Arena, At, Direction,
								PreferredEvadeTravel, PlayerPawn->GetRadius());
							if (Clear >= MinimumEvadeTravel && !WS2EnemyMelee::Contains(
								Evade.Cue->Start, Evade.Cue->End, Evade.Cue->HalfWidth,
								At + Direction * MinimumEvadeTravel, PlayerPawn->GetRadius()))
							{
								++SafePaths;
							}
						}
						WS2PackageTrace::Write(FString::Printf(
							TEXT("CAMPAIGN PROOF DANGER wave=%d time=%.3f serial=%d kind=%d remaining=%.3f safe_paths=%d chosen_clear=%.2f hp=%.2f"),
							Wave, Now, Evade.Cue->Serial, static_cast<int32>(Evade.Cue->Kind),
							Evade.Cue->ResolveAt - Now, SafePaths, Evade.ClearTravel, PlayerPawn->Hp));
					}
					if (EvadeDelay <= 0.0)
					{
						Controller->RequestEvade();
						WS2PackageTrace::Write(FString::Printf(
							TEXT("CAMPAIGN PROOF EVADE INPUT wave=%d serial=%d kind=%d clear=%.2f dx=%.3f dy=%.3f hp=%.2f time=%.3f remaining=%.3f late=0"),
							Wave, Evade.Cue->Serial, static_cast<int32>(Evade.Cue->Kind), Evade.ClearTravel,
							Evade.Heading.X, Evade.Heading.Y, PlayerPawn->Hp, Now, Evade.Cue->ResolveAt - Now));
					}
					else
					{
						CampaignProofPendingEvadeSerial = Evade.Cue->Serial;
						CampaignProofPendingEvadeKind = static_cast<int32>(Evade.Cue->Kind);
						CampaignProofPendingEvadeAt = Now + EvadeDelay;
						CampaignProofPendingEvadeResolveAt = Evade.Cue->ResolveAt;
						CampaignProofPendingEvadeHeading = Evade.Heading;
					}
				}
			}
			const FVector2D Screen = AWS2ArenaCamera::WorldToScreenMovement(Intent);
			PlayerPawn->MoveForward(static_cast<float>(Screen.Y));
			PlayerPawn->MoveRight(static_cast<float>(Screen.X));
		}
		return;
	}

	if (CampaignProofShopRevision != State.ShopRevision)
	{
		CampaignProofShopRevision = State.ShopRevision;
		CampaignProofShopOpenedAt = Now;
	}
	constexpr double ShopReadingTime = 0.6;
	if (CampaignProofShopOpenedAt < 0.0 || Now - CampaignProofShopOpenedAt < ShopReadingTime)
	{
		return;
	}
	CampaignProofShopOpenedAt = -1.0;

	const int32 Wave = Director->GetWave();
	const bool bNeedsSustain = PlayerPawn->Hp < PlayerPawn->MaxHp * 0.6f;
	const bool bReward = bLevelUpShop;
	// The balance comparison keeps the starter loadout: paid offers are skipped.
	// Free level-up rewards still resolve, otherwise the next wave blocks.
	// Retain the campaign probe's one paid purchase per intermission. The
	// merchant now stays open after buying, so confirm readiness separately.
		TArray<int32, TInlineAllocator<4>> Tried;
	while (bShopOpen && State.ShopRevision == CampaignProofShopRevision)
	{
		const int32 Before = State.Materials;
		const int32 PendingBefore = PendingLevelUps;
		int32 Choice = INDEX_NONE;
		int32 BestScore = MIN_int32;
		for (int32 Index = 0; Index < ShopOffers.Num(); ++Index)
		{
			const FWS2ShopOffer& Offer = ShopOffers[Index];
			const FString Strategy = CampaignProofStrategy();
			if ((bNoBuy && !bReward) ||
				!Offer.bAvailable || Offer.Revision != CampaignProofShopRevision || Offer.Cost < 0 ||
				Offer.Cost > Before || Tried.Contains(Index) ||
				(Offer.Kind == TEXT("weapon") &&
					(!PlayerPawn->CanBuyWeapon(Offer.Id, Offer.Tier) ||
						(!bReward && !IsStrategyWeaponAllowed(Strategy, Offer.Id)))))
			{
				continue;
			}

			const int32 Score = CardPriority(Offer, bNeedsSustain, Strategy);
			if (Score <= 0)
			{
				continue;
			}
			if (Score > BestScore)
			{
				Choice = Index;
				BestScore = Score;
			}
		}

		const FWS2ShopOffer* Offer = ShopOffers.IsValidIndex(Choice) ? &ShopOffers[Choice] : nullptr;
		const int32 Cost = Offer ? Offer->Cost : 0;
		if (bReward && !Offer)
		{
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CAMPAIGN PROOF SHOP FAIL wave=%d revision=%d reason=no_usable_reward"), Wave, CampaignProofShopRevision));
			return;
		}
		const TCHAR* Action = bReward ? TEXT("reward") : (Offer ? TEXT("buy") : TEXT("skip"));
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF SHOP wave=%d revision=%d action=%s index=%d kind=%s id=%s cost=%d before=%d hp=%.2f time=%.3f"),
			Wave, CampaignProofShopRevision, Action, Choice, Offer ? *Offer->Kind : TEXT("none"),
			Offer ? *Offer->Id : TEXT("none"), Cost, Before, PlayerPawn->Hp, Now));
		if (Offer)
		{
			Controller->PickShop(Choice);
		}
		else
		{
			Controller->SkipShop();
		}

		bool bApplied = false;
		if (bReward)
		{
			bApplied = bShopOpen && Cost == 0 && State.Materials == Before && PendingLevelUps == PendingBefore - 1 &&
				State.ShopRevision > CampaignProofShopRevision && bLevelUpShop == (PendingLevelUps > 0) && NextWaveStartsAt <= 0.0;
		}
		else if (Choice != INDEX_NONE)
		{
			bApplied = bShopOpen && !bLevelUpShop && Cost > 0 && State.Materials == Before - Cost &&
				State.ShopRevision > CampaignProofShopRevision && ShopOffers.IsValidIndex(Choice) &&
				!ShopOffers[Choice].bAvailable && NextWaveStartsAt <= 0.0;
		}
		else
		{
			bApplied = !bShopOpen && State.Materials == Before && NextWaveStartsAt > Now;
		}
		WS2PackageTrace::Write(FString::Printf(
			TEXT("CAMPAIGN PROOF RECEIPT wave=%d revision=%d action=%s result=%s cost=%d before=%d after=%d hp=%.2f time=%.3f next=%.3f"),
			Wave, CampaignProofShopRevision, Action, bApplied ? TEXT("applied") : TEXT("rejected"),
			Cost, Before, State.Materials, PlayerPawn->Hp, Now, NextWaveStartsAt));
		if (bApplied || !bShopOpen || Choice == INDEX_NONE || State.Materials != Before || NextWaveStartsAt > Now)
		{
			return;
		}
		Tried.Add(Choice);
	}
}
