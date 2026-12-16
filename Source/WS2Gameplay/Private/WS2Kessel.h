#pragma once

#include "CoreMinimal.h"

/**
 * The horde encircles the player with one or two open lanes.
 * The lanes turn slowly around the player and stay clear of bodies.
 */
namespace WS2Kessel
{
	struct FConfig
	{
		/** Horde members start to steer around a lane before they reach the ring. */
		static constexpr float SteerRadius = 520.f;
		/** Inner part of a lane that no horde body may occupy. */
		static constexpr float ExclusionRadius = 280.f;
		/** Half width of one lane at any radius. */
		static constexpr float GapHalfAngle = 0.36f;
		/** Slow lane rotation in radians per second. */
		static constexpr float TurnRate = 0.14f;
		/** How strongly a body in a lane is guided around the player. */
		static constexpr float SteerStrength = 1.6f;
		/** Upper limit for clearing a lane, so a correction never becomes a jump. */
		static constexpr float MaxExclusionSpeed = 1200.f;
	};

	struct FGap
	{
		float Center = 0.f;
		float HalfAngle = 0.f;
	};

	struct FSteering
	{
		FVector2D Bias = FVector2D::ZeroVector;
		int32 GapIndex = INDEX_NONE;
		float Side = 0.f;
	};

	inline float WrapPi(float Angle)
	{
		Angle = FMath::Fmod(Angle + UE_PI, UE_TWO_PI);
		if (Angle < 0.f)
		{
			Angle += UE_TWO_PI;
		}
		return Angle - UE_PI;
	}

	inline bool IsHordeAI(const FString& AI)
	{
		return AI != TEXT("ranged") && AI != TEXT("mortar") && AI != TEXT("sentinel") &&
			AI != TEXT("bomber") && AI != TEXT("siren") && AI != TEXT("orbit") &&
			AI != TEXT("spiral") && AI != TEXT("weaver") && AI != TEXT("mirror") &&
			AI != TEXT("teleport") && AI != TEXT("blinker");
	}

	inline int32 GapCountForWave(int32 Wave)
	{
		return Wave <= 4 ? 1 : 2;
	}

	inline int32 GetGaps(float TimeSeconds, int32 Wave, FGap Out[2])
	{
		const int32 Count = GapCountForWave(Wave);
		const float Base = WrapPi(TimeSeconds * FConfig::TurnRate);
		Out[0] = {Base, FConfig::GapHalfAngle};
		if (Count == 2)
		{
			Out[1] = {WrapPi(Base + UE_PI), FConfig::GapHalfAngle};
		}
		return Count;
	}

	inline FSteering EvaluateSteering(const FVector2D& EnemyPos, const FVector2D& PlayerPos,
		float TimeSeconds, int32 Wave, int32 Index)
	{
		FSteering Result;
		const FVector2D Offset = EnemyPos - PlayerPos;
		const float Dist = Offset.Size();
		if (Dist <= 1.f || Dist >= FConfig::SteerRadius)
		{
			return Result;
		}

		const FVector2D Radial = Offset / Dist;
		const float Angle = FMath::Atan2(Offset.Y, Offset.X);
		FGap Gaps[2];
		const int32 GapCount = GetGaps(TimeSeconds, Wave, Gaps);
		for (int32 GapIndex = 0; GapIndex < GapCount; ++GapIndex)
		{
			const float Delta = WrapPi(Angle - Gaps[GapIndex].Center);
			if (FMath::Abs(Delta) >= Gaps[GapIndex].HalfAngle)
			{
				continue;
			}
			float Side = Delta >= 0.f ? 1.f : -1.f;
			if (FMath::Abs(Delta) < 0.0001f)
			{
				Side = (Index & 1) ? 1.f : -1.f;
			}
			const FVector2D Tangent(-Radial.Y, Radial.X);
			Result.Bias = Tangent * (Side * FConfig::SteerStrength);
			Result.GapIndex = GapIndex;
			Result.Side = Side;
			break;
		}
		return Result;
	}

	/** Moves a body out of a lane around the player. Returns true when it moved. */
	inline bool KeepOutOfGap(FVector2D& EnemyPos, const FVector2D& PlayerPos,
		float TimeSeconds, int32 Wave, int32 Index, float MaxStep, float BodyRadius, float PlayerRadius)
	{
		FVector2D Offset = EnemyPos - PlayerPos;
		const float Dist = Offset.Size();
		if (Dist <= 1.f || Dist > FConfig::ExclusionRadius)
		{
			return false;
		}

		const float Angle = FMath::Atan2(Offset.Y, Offset.X);
		FGap Gaps[2];
		const int32 GapCount = GetGaps(TimeSeconds, Wave, Gaps);
		for (int32 GapIndex = 0; GapIndex < GapCount; ++GapIndex)
		{
			const float Delta = WrapPi(Angle - Gaps[GapIndex].Center);
			if (FMath::Abs(Delta) >= Gaps[GapIndex].HalfAngle)
			{
				continue;
			}
			float Side = Delta >= 0.f ? 1.f : -1.f;
			if (FMath::Abs(Delta) < 0.0001f)
			{
				Side = (Index & 1) ? 1.f : -1.f;
			}
			const float NeedAngle = Gaps[GapIndex].HalfAngle - FMath::Abs(Delta);
			const float MaxAngle = FMath::Max(MaxStep, 0.f) / FMath::Max(Dist, 0.01f);
			const float StepAngle = FMath::Min(NeedAngle, MaxAngle);
			const float NewAngle = Angle + Side * StepAngle;
			FVector2D NewOffset(FMath::Cos(NewAngle) * Dist, FMath::Sin(NewAngle) * Dist);
			const float MinDist = BodyRadius + PlayerRadius;
			if (Dist < MinDist && !NewOffset.IsNearlyZero())
			{
				NewOffset *= MinDist / Dist;
			}
			EnemyPos = PlayerPos + NewOffset;
			return true;
		}
		return false;
	}
}
