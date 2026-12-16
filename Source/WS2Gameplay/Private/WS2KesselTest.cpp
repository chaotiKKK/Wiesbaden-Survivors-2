#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WS2Kessel.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2KesselGapTest, "WS2.Combat.Crowd.KesselGaps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2KesselGapTest::RunTest(const FString& Parameters)
{
	using namespace WS2Kessel;

	struct FAgent
	{
		FVector2D Pos = FVector2D::ZeroVector;
		float Radius = 12.f;
		float Speed = 130.f;
	};

	TestEqual(TEXT("Early waves open one lane"), GapCountForWave(1), 1);
	TestEqual(TEXT("Later waves open two lanes"), GapCountForWave(10), 2);
	TestTrue(TEXT("The lane turn rate is slow"), FConfig::TurnRate > 0.05f && FConfig::TurnRate < 0.25f);

	FGap Early[2];
	TestEqual(TEXT("Wave 1 reports one lane"), GetGaps(0.f, 1, Early), 1);

	FGap First[2];
	FGap Later[2];
	TestEqual(TEXT("Wave 10 reports two lanes"), GetGaps(0.f, 10, First), 2);
	TestEqual(TEXT("Wave 10 keeps two lanes later"), GetGaps(10.f, 10, Later), 2);
	const float Travel = WrapPi(Later[0].Center - First[0].Center);
	TestTrue(TEXT("The first lane moves at the slow turn rate"),
		FMath::Abs(Travel - WrapPi(10.f * FConfig::TurnRate)) < 0.001f);
	TestTrue(TEXT("The second lane stays opposite the first"),
		FMath::Abs(FMath::Abs(WrapPi(Later[1].Center - Later[0].Center)) - UE_PI) < 0.01f);

	const auto RunSimulation = [this](int32 Count, int32 Wave, float Seconds)
	{
		constexpr float Dt = 1.f / 60.f;
		constexpr float PlayerRadius = 14.f;
		constexpr float NearRadius = 520.f;
		TArray<FAgent> Agents;
		Agents.Reserve(Count);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float Angle = UE_TWO_PI * static_cast<float>(Index) / static_cast<float>(Count);
			const float Dist = 470.f + static_cast<float>((Index * 37) % 23) * 5.f;
			FAgent Agent;
			Agent.Pos = FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Dist;
			Agent.Radius = 10.f + static_cast<float>((Index * 13) % 5);
			Agent.Speed = 120.f + static_cast<float>((Index * 7) % 5) * 10.f;
			Agents.Add(Agent);
		}

		float Time = 0.f;
		const int32 Steps = FMath::RoundToInt(Seconds / Dt);
		float MaxCorrection = 0.f;
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			Time += Dt;
			for (int32 Index = 0; Index < Agents.Num(); ++Index)
			{
				FAgent& Agent = Agents[Index];
				const float Dist = Agent.Pos.Size();
				if (Dist <= 1.f)
				{
					continue;
				}
				FVector2D MoveDir = -Agent.Pos / Dist;
				const FSteering Steering = EvaluateSteering(Agent.Pos, FVector2D::ZeroVector, Time, Wave, Index);
				if (!Steering.Bias.IsNearlyZero())
				{
					MoveDir = (MoveDir + Steering.Bias).GetSafeNormal();
				}
				Agent.Pos += MoveDir * Agent.Speed * Dt;
				const float MinDist = Agent.Radius + PlayerRadius;
				const float NewDist = Agent.Pos.Size();
				if (NewDist < MinDist)
				{
					Agent.Pos = NewDist > 0.f ? Agent.Pos / NewDist * MinDist : FVector2D(MinDist, 0.f);
				}
			}

			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				for (int32 Index = 0; Index < Agents.Num(); ++Index)
				{
					for (int32 Other = Index + 1; Other < Agents.Num(); ++Other)
					{
						FVector2D Delta = Agents[Index].Pos - Agents[Other].Pos;
						const float Gap = Delta.Size();
						const float Wanted = (Agents[Index].Radius + Agents[Other].Radius) * 0.98f;
						if (Gap >= Wanted)
						{
							continue;
						}
						if (Gap < 0.01f)
						{
							Delta = FVector2D(1.f, 0.f);
						}
						Agents[Index].Pos += Delta.GetSafeNormal() * ((Wanted - Gap) * 0.5f);
						Agents[Other].Pos -= Delta.GetSafeNormal() * ((Wanted - Gap) * 0.5f);
					}
				}
			}

			const float MaxStep = FConfig::MaxExclusionSpeed * Dt;
			for (int32 Index = 0; Index < Agents.Num(); ++Index)
			{
				const FVector2D Before = Agents[Index].Pos;
				if (KeepOutOfGap(Agents[Index].Pos, FVector2D::ZeroVector, Time, Wave, Index,
					MaxStep, Agents[Index].Radius, PlayerRadius))
				{
					MaxCorrection = FMath::Max(MaxCorrection, FVector2D::Distance(Before, Agents[Index].Pos));
					const float MinDist = Agents[Index].Radius + PlayerRadius;
					const float Dist = Agents[Index].Pos.Size();
					if (Dist < MinDist)
					{
						Agents[Index].Pos = Dist > 0.f ? Agents[Index].Pos / Dist * MinDist : FVector2D(MinDist, 0.f);
					}
				}
			}
		}

		FGap Gaps[2];
		const int32 GapCount = GetGaps(Time, Wave, Gaps);
		TestEqual(TEXT("The lane count matches the wave"), GapCount, GapCountForWave(Wave));
		int32 InGap = 0;
		int32 Near = 0;
		TArray<int32> Sectors;
		Sectors.Init(0, 16);
		for (const FAgent& Agent : Agents)
		{
			const float Dist = Agent.Pos.Size();
			if (Dist <= NearRadius)
			{
				++Near;
			}
			const float Angle = FMath::Atan2(Agent.Pos.Y, Agent.Pos.X);
			bool bInsideLane = false;
			for (int32 GapIndex = 0; GapIndex < GapCount; ++GapIndex)
			{
				if (FMath::Abs(WrapPi(Angle - Gaps[GapIndex].Center)) < Gaps[GapIndex].HalfAngle - 0.0001f)
				{
					bInsideLane = true;
					break;
				}
			}
			if (bInsideLane && Dist <= FConfig::ExclusionRadius)
			{
				++InGap;
			}
			if (!bInsideLane && Dist <= NearRadius)
			{
				int32 Sector = FMath::FloorToInt((Angle + UE_PI) / UE_TWO_PI * 16.f);
				Sector = ((Sector % 16) + 16) % 16;
				++Sectors[Sector];
			}
		}
		TestEqual(TEXT("No horde body stands in an open lane"), InGap, 0);
		TestEqual(TEXT("The horde closes around the player"), Near, Count);

		int32 EmptySectors = 0;
		int32 CheckedSectors = 0;
		for (int32 Sector = 0; Sector < 16; ++Sector)
		{
			const float Angle = -UE_PI + (static_cast<float>(Sector) + 0.5f) * (UE_TWO_PI / 16.f);
			bool bGapSector = false;
			for (int32 GapIndex = 0; GapIndex < GapCount; ++GapIndex)
			{
				bGapSector |= FMath::Abs(WrapPi(Angle - Gaps[GapIndex].Center)) < Gaps[GapIndex].HalfAngle + 0.02f;
			}
			if (!bGapSector)
			{
				++CheckedSectors;
				EmptySectors += Sectors[Sector] == 0 ? 1 : 0;
			}
		}
		TestEqual(TEXT("Every part of the ring outside the lanes holds bodies"), EmptySectors, 0);
		TestTrue(TEXT("The ring has enough populated sectors"), CheckedSectors >= (GapCount == 1 ? 12 : 10));
		TestTrue(TEXT("A lane correction stays bounded"), MaxCorrection <= FConfig::MaxExclusionSpeed * Dt + 2.f);
	};

	RunSimulation(64, 3, 10.f);
	RunSimulation(96, 10, 10.f);
	return true;
}

#endif
