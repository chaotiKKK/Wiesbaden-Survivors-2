#include "WS2WaveRoles.h"

#include "Math/UnrealMathUtility.h"

namespace
{
	constexpr float SwarmSeparationRadius = 130.f;
	constexpr float SwarmSeparationWeight = 1.0f;
	constexpr float SwarmCohesionWeight = 0.15f;
	constexpr float SwarmAlignmentWeight = 0.2f;
	constexpr int32 MaxSwarmNeighbors = 8;

	int32 CountPack(const TArray<WS2WaveRoles::FGroup>& Groups)
	{
		int32 Total = 0;
		for (const WS2WaveRoles::FGroup& Group : Groups)
		{
			Total += FMath::Max(1, Group.Pack);
		}
		return Total;
	}
}

namespace WS2WaveRoles
{
	ERole RoleForWave(int32 Wave)
	{
		if (Wave < RoleFirstWave)
		{
			return ERole::None;
		}
		switch ((Wave - RoleFirstWave) % 3)
		{
		case 0: return ERole::Schwarm;
		case 1: return ERole::Kessel;
		default: return ERole::Belagerung;
		}
	}

	const TCHAR* RoleKey(ERole Role)
	{
		switch (Role)
		{
		case ERole::Schwarm: return TEXT("schwarm");
		case ERole::Kessel: return TEXT("kessel");
		case ERole::Belagerung: return TEXT("belagerung");
		default: return TEXT("none");
		}
	}

	const TCHAR* RoleName(ERole Role)
	{
		switch (Role)
		{
		case ERole::Schwarm: return TEXT("SCHWARM");
		case ERole::Kessel: return TEXT("KESSEL");
		case ERole::Belagerung: return TEXT("BELAGERUNG");
		default: return TEXT("KEINE");
		}
	}

	FString RoleSummary(ERole Role)
	{
		switch (Role)
		{
		case ERole::Schwarm:
			return TEXT("SCHWARM: Leichte, schnelle Gegner in dichtem Ring mit zwei Lücken.");
		case ERole::Kessel:
			return TEXT("KESSEL: Schwere Gegner an den Flanken, Schützen im Rücken.");
		case ERole::Belagerung:
			return TEXT("BELAGERUNG: Wenige teure Gegner mit Mörsern und Spuckern.");
		default:
			return FString();
		}
	}

	bool IsSchwarmType(const FString& Id)
	{
		return Id == TEXT("runner") || Id == TEXT("swarm") || Id == TEXT("walker")
			|| Id == TEXT("exploder") || Id == TEXT("flyer") || Id == TEXT("leech")
			|| Id == TEXT("shardling");
	}

	bool IsHeavyType(const FString& Id)
	{
		return Id == TEXT("tank") || Id == TEXT("juggernaut") || Id == TEXT("shielded")
			|| Id == TEXT("shielder") || Id == TEXT("charger") || Id == TEXT("elite")
			|| Id == TEXT("sentinel");
	}

	bool IsShooterType(const FString& Id)
	{
		return Id == TEXT("shooter") || Id == TEXT("spitter") || Id == TEXT("mortar")
			|| Id == TEXT("sentinel") || Id == TEXT("siren") || Id == TEXT("spinner")
			|| Id == TEXT("bomber") || Id == TEXT("blinker");
	}

	bool IsKesselType(const FString& Id)
	{
		return IsHeavyType(Id) || IsShooterType(Id);
	}

	bool IsBelagerungType(const FString& Id)
	{
		return Id == TEXT("tank") || Id == TEXT("elite") || Id == TEXT("juggernaut")
			|| Id == TEXT("shielded") || Id == TEXT("sentinel") || Id == TEXT("mortar")
			|| Id == TEXT("spitter") || Id == TEXT("siren") || Id == TEXT("summoner")
			|| Id == TEXT("bomber");
	}

	bool IsRoleType(ERole Role, const FString& Id)
	{
		switch (Role)
		{
		case ERole::Schwarm: return IsSchwarmType(Id);
		case ERole::Kessel: return IsKesselType(Id);
		case ERole::Belagerung: return IsBelagerungType(Id);
		default: return false;
		}
	}

	bool IsCoreHordeType(const FString& Id)
	{
		return Id == TEXT("runner") || Id == TEXT("swarm") || Id == TEXT("walker");
	}

	bool IsSwarmAgentType(const FString& Id, bool bFly)
	{
		return !bFly && IsSchwarmType(Id) && Id != TEXT("shardling");
	}

	int32 RoleThreatSharePermille(ERole Role)
	{
		switch (Role)
		{
		case ERole::Schwarm: return SchwarmThreatSharePermille;
		case ERole::Kessel: return KesselThreatSharePermille;
		case ERole::Belagerung: return BelagerungThreatSharePermille;
		default: return 0;
		}
	}

	int32 RoleRangedCapPermille(ERole Role)
	{
		switch (Role)
		{
		case ERole::Schwarm: return SchwarmRangedCapPermille;
		case ERole::Kessel: return KesselRangedCapPermille;
		case ERole::Belagerung: return BelagerungRangedCapPermille;
		default: return 0;
		}
	}

	int32 ThreatOf(const WS2::FEnemyDef& Def)
	{
		const float Value = 0.5f * Def.Hp + 2.f * Def.Dmg + 3.f * Def.Armor;
		return FMath::Max(1, FMath::FloorToInt(Value + 0.5f));
	}

	FBudgetResult ApplyRoleBudget(TArray<FGroup>& Groups, int32 Wave, const WS2::FDatabase& Db,
		WS2ArenaEvents::EWavePattern Pattern, bool bPatternActive)
	{
		FBudgetResult Result;
		const ERole Role = RoleForWave(Wave);
		if (Role == ERole::None || Groups.IsEmpty() || Db.Enemies.IsEmpty())
		{
			return Result;
		}

		TArray<int32> Pool;
		Pool.Reserve(Db.Enemies.Num());
		for (int32 Index = 0; Index < Db.Enemies.Num(); ++Index)
		{
			const WS2::FEnemyDef& Enemy = Db.EnemyByIndex(Index);
			if (Enemy.MinWave <= Wave && !Enemy.Id.Contains(TEXT("shardling")))
			{
				Pool.Add(Index);
			}
		}
		if (Pool.IsEmpty())
		{
			return Result;
		}

		TArray<FGroup> Current = Groups;
		const int32 Total = CountPack(Current);
		int64 Budget = 0;
		TMap<int32, int32> GroupCounts;
		int32 RangedEntries = 0;
		int64 RoleThreat = 0;
		for (const FGroup& Group : Current)
		{
			if (!Db.Enemies.IsValidIndex(Group.DefIndex))
			{
				return Result;
			}
			const WS2::FEnemyDef& Def = Db.EnemyByIndex(Group.DefIndex);
			const int32 Pack = FMath::Max(1, Group.Pack);
			Budget += static_cast<int64>(Pack) * ThreatOf(Def);
			GroupCounts.FindOrAdd(Group.DefIndex)++;
			if (WS2ArenaEvents::IsRangedEnemy(Def.Id))
			{
				RangedEntries += Pack;
			}
			if (IsRoleType(Role, Def.Id))
			{
				RoleThreat += static_cast<int64>(Pack) * ThreatOf(Def);
			}
		}
		if (Budget <= 0 || Total <= 0)
		{
			return Result;
		}
		const int64 Band = FMath::Max<int64>(1, (Budget * ThreatBudgetBandPermille) / 1000);
		const int64 Target = (Budget * RoleThreatSharePermille(Role)) / 1000;
		int64 Spent = Budget;
		const int32 RangedCap = RoleRangedCapPermille(Role);

		for (int32 Iteration = 0; Iteration < Current.Num() * 2; ++Iteration)
		{
			if (RoleThreat >= Target)
			{
				break;
			}
			bool bFound = false;
			int32 BestIndex = INDEX_NONE;
			int32 BestDefIndex = INDEX_NONE;
			int64 BestGain = 0;
			int64 BestError = 0;
			int64 BestSpent = 0;
			bool bBestRanged = false;
			FString BestId;
			for (int32 Index = 0; Index < Current.Num(); ++Index)
			{
				const FGroup& Group = Current[Index];
				const WS2::FEnemyDef& Old = Db.EnemyByIndex(Group.DefIndex);
				if (IsRoleType(Role, Old.Id))
				{
					continue;
				}
				if (Role != ERole::Schwarm && IsCoreHordeType(Old.Id))
				{
					continue;
				}
				const int32* Count = GroupCounts.Find(Group.DefIndex);
				if (!Count || *Count <= 1)
				{
					continue;
				}
				const int32 Pack = FMath::Max(1, Group.Pack);
				const bool bOldInClass = bPatternActive && WS2ArenaEvents::IsPatternClassEnemy(Pattern, Old.Id);
				const bool bOldRanged = WS2ArenaEvents::IsRangedEnemy(Old.Id);
				const int64 OldThreat = ThreatOf(Old);
				for (const int32 CandidateIndex : Pool)
				{
					const WS2::FEnemyDef& Candidate = Db.EnemyByIndex(CandidateIndex);
					if (!IsRoleType(Role, Candidate.Id))
					{
						continue;
					}
					if (bPatternActive
						&& WS2ArenaEvents::IsPatternClassEnemy(Pattern, Candidate.Id) != bOldInClass)
					{
						continue;
					}
					if (FMath::Max(1, Candidate.Pack) != Pack)
					{
						continue;
					}
					const bool bCandidateRanged = WS2ArenaEvents::IsRangedEnemy(Candidate.Id);
					if (bCandidateRanged)
					{
						const int32 NewRanged = RangedEntries - (bOldRanged ? Pack : 0) + Pack;
						if (NewRanged * 1000 > RangedCap * Total)
						{
							continue;
						}
					}
					const int64 CandidateThreat = ThreatOf(Candidate);
					const int64 NewSpent = Spent + static_cast<int64>(Pack) * (CandidateThreat - OldThreat);
					const int64 Error = FMath::Abs(NewSpent - Budget);
					if (Error > Band)
					{
						continue;
					}
					const int64 Gain = static_cast<int64>(Pack) * CandidateThreat;
					const bool bBetter = !bFound
						|| Gain > BestGain
						|| (Gain == BestGain && (Error < BestError
							|| (Error == BestError && Candidate.Id < BestId)));
					if (bBetter)
					{
						bFound = true;
						BestIndex = Index;
						BestDefIndex = CandidateIndex;
						BestGain = Gain;
						BestError = Error;
						BestSpent = NewSpent;
						bBestRanged = bCandidateRanged;
						BestId = Candidate.Id;
					}
				}
			}
			if (!bFound)
			{
				break;
			}
			const FGroup OldGroup = Current[BestIndex];
			GroupCounts.FindOrAdd(OldGroup.DefIndex)--;
			GroupCounts.FindOrAdd(BestDefIndex)++;
			Current[BestIndex].DefIndex = BestDefIndex;
			const bool bOldRanged = WS2ArenaEvents::IsRangedEnemy(Db.EnemyByIndex(OldGroup.DefIndex).Id);
			if (bBestRanged && !bOldRanged)
			{
				RangedEntries += OldGroup.Pack;
			}
			else if (!bBestRanged && bOldRanged)
			{
				RangedEntries -= OldGroup.Pack;
			}
			Spent = BestSpent;
			RoleThreat += BestGain;
		}

		Groups = Current;
		Result.Budget = static_cast<int32>(Budget);
		Result.Spent = static_cast<int32>(Spent);
		Result.Rest = static_cast<int32>(Budget - Spent);
		for (const FGroup& Group : Groups)
		{
			const WS2::FEnemyDef& Def = Db.EnemyByIndex(Group.DefIndex);
			const int32 Pack = FMath::Max(1, Group.Pack);
			if (IsRoleType(Role, Def.Id))
			{
				Result.RoleEntries += Pack;
				Result.RoleThreat += Pack * ThreatOf(Def);
			}
		}
		Result.RoleSharePermille = static_cast<int32>((static_cast<int64>(Result.RoleThreat) * 1000) / Budget);
		return Result;
	}

	FVector2D ComputeSwarmOffset(const FVector2D& Pos, const TArray<FSwarmNeighbor>& Neighbors)
	{
		const int32 Count = FMath::Min(Neighbors.Num(), MaxSwarmNeighbors);
		if (Count < 2)
		{
			return FVector2D::ZeroVector;
		}
		FVector2D Separation = FVector2D::ZeroVector;
		FVector2D GroupPos = FVector2D::ZeroVector;
		FVector2D GroupDir = FVector2D::ZeroVector;
		int32 Valid = 0;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FSwarmNeighbor& Mate = Neighbors[Index];
			const FVector2D Delta = Pos - Mate.Pos;
			const float Distance = static_cast<float>(Delta.Size());
			const float Wanted = FMath::Max(SwarmSeparationRadius, Mate.Radius + 18.f);
			if (Distance < Wanted)
			{
				const FVector2D Direction = Distance > 0.01f ? Delta / Distance : FVector2D(1.f, 0.f);
				Separation += Direction * (1.f - Distance / Wanted);
			}
			GroupPos += Mate.Pos;
			GroupDir += Mate.Dir;
			++Valid;
		}
		if (Valid == 0)
		{
			return FVector2D::ZeroVector;
		}
		const FVector2D Center = GroupPos / static_cast<float>(Valid);
		const FVector2D Cohesion = (Center - Pos).GetSafeNormal();
		const FVector2D Alignment = (GroupDir / static_cast<float>(Valid)).GetSafeNormal();
		return Separation * SwarmSeparationWeight
			+ Cohesion * SwarmCohesionWeight
			+ Alignment * SwarmAlignmentWeight;
	}
}
