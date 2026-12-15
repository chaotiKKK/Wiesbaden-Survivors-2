#include "WS2BossPattern.h"

#include "WS2Data.h"

namespace WS2
{
	FBossAttackPattern BuildBossAttackPattern(const FBossPhase& Phase, const FVector2D& Aim, float Rotation,
		TConstArrayView<FVector2D> Scatter)
	{
		FBossAttackPattern Result;
		const FVector2D NormalAim = Aim.ContainsNaN() ? FVector2D::ZeroVector : Aim.GetSafeNormal();
		const FVector2D SafeAim = NormalAim.IsNearlyZero() ? FVector2D(1.0, 0.0) : NormalAim;
		const float PhaseRotation = FMath::IsFinite(Rotation) ? Rotation : 0.f;
		const int32 Count = FMath::Clamp(Phase.Count, 1, 40);
		const float Damage = FMath::Max(6.f, Phase.BulletDamage);
		const FString& Pattern = Phase.Pattern;

		const auto AddShot = [&](const FVector2D& Direction, float Speed, float ShotDamage, float Radius)
		{
			const FVector2D Unit = Direction.ContainsNaN() ? FVector2D::ZeroVector : Direction.GetSafeNormal();
			Result.Shots.Add({Unit.IsNearlyZero() ? SafeAim : Unit, FMath::Max(60.f, Speed), ShotDamage, Radius});
		};
		const bool bRingGap = Phase.Rule == TEXT("ringGap") || Phase.Rule == TEXT("edgeSafe");
		const bool bCrossGap = Phase.Rule == TEXT("railGap") || Phase.Rule == TEXT("laserSafe");
		const bool bStoneGap = Phase.Rule == TEXT("stoneGap");
		const auto AddRing = [&](int32 Shots, float Speed, float ShotDamage)
		{
			for (int32 Index = 0; Index < Shots; ++Index)
			{
				// One missing spoke leaves a readable safe lane instead of a full wall.
				if (bRingGap && Index == 0 && Shots > 2) continue;
				const float Angle = Index / static_cast<float>(Shots) * 2.f * PI + PhaseRotation;
				AddShot(FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)), Speed, ShotDamage, 9.f);
			}
		};

		if (Pattern == TEXT("charge"))
		{
			Result.Style = EWS2BossWarningStyle::Charge;
			Result.WarningSeconds = 0.82f;
			Result.bCharge = true;
		}
		else if (Pattern == TEXT("radial") || Pattern == TEXT("bellwave") || Pattern == TEXT("wailRings") ||
			Pattern == TEXT("geysers") || Pattern == TEXT("boilRain") || Pattern == TEXT("shockwave") ||
			Pattern == TEXT("orbitMines"))
		{
			Result.Style = EWS2BossWarningStyle::Ring;
			Result.WarningSeconds = 0.62f;
			if (Pattern == TEXT("orbitMines"))
			{
				AddRing(FMath::Max(4, Count / 2), Phase.BulletSpeed * 0.45f, Damage * 0.7f);
			}
			else
			{
				AddRing(Count, Phase.BulletSpeed, Damage);
			}
		}
		else if (Pattern == TEXT("lasergrid") || Pattern == TEXT("spireLasers") || Pattern == TEXT("rails"))
		{
			Result.Style = EWS2BossWarningStyle::Cross;
			Result.WarningSeconds = 0.72f;
			for (int32 Index = 0; Index < 4; ++Index)
			{
				// A missing beam turns the cross into a cross with one safe quadrant.
				if (bCrossGap && Index == 0) continue;
				const float Angle = Index * PI / 2.f + PhaseRotation * 0.5f;
				AddShot(FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)),
					Phase.BulletSpeed * 1.8f, Damage * 1.2f, 7.f);
			}
		}
		else if (Pattern == TEXT("stoneRain"))
		{
			Result.Style = EWS2BossWarningStyle::Scatter;
			Result.WarningSeconds = 0.74f;
			for (int32 Index = 0; Index < FMath::Min(Count, Scatter.Num()); ++Index)
			{
				if (bStoneGap && Index == 0 && Count > 2) continue;
				AddShot(Scatter[Index], Phase.BulletSpeed, Damage, 9.f);
			}
		}
		else
		{
			Result.Style = EWS2BossWarningStyle::Fan;
			Result.WarningSeconds = 0.68f;
			const bool bWideFan = Pattern == TEXT("shotgunBurst") || Pattern == TEXT("steamCone") ||
				Pattern == TEXT("crossbeams") || Pattern == TEXT("waterjet") || Pattern == TEXT("cablewhip")
				|| Phase.Rule == TEXT("wideFan");
			const float SpreadDegrees = Phase.Rule == TEXT("narrowFan") ? 24.f : (bWideFan ? 70.f : 40.f);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float Offset = Count > 1 ? (Index / static_cast<float>(Count - 1) - 0.5f) * SpreadDegrees : 0.f;
				AddShot(SafeAim.GetRotated(Offset), Phase.BulletSpeed, Damage, 10.f);
			}
		}
		return Result;
	}
}
