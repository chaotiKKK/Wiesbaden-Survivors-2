#include "WS2ArenaRules.h"
#include "WS2RunState.h"

namespace WS2ArenaRules
{
	namespace
	{
		constexpr TCHAR RuleLineSeparator[] = TEXT(" — ");

		const FRule Rules[RuleCount] = {
			// kurpark: calm start, a small material cushion for the first shop.
			{ TEXT("kurpark"), TEXT("Brunnenpause"), TEXT("+8 Startmaterialien"), 8, 0, 1.f, 1.f },
			// innenstadt: one free shop reroll per run.
			{ TEXT("innenstadt"), TEXT("Ladenöffnung"), TEXT("1 Gratis-Reroll pro Run"), 0, 1, 1.f, 1.f },
			// schlachthof: tougher enemies.
			{ TEXT("schlachthof"), TEXT("Kesselhitze"), TEXT("Gegner haben 8 % mehr Leben"), 0, 0, 1.08f, 1.f },
			// labor: faster enemies.
			{ TEXT("labor"), TEXT("Reagenz"), TEXT("Gegner sind 6 % schneller"), 0, 0, 1.f, 1.06f },
			// rheinufer: tailwind slows enemies a little.
			{ TEXT("rheinufer"), TEXT("Rückenwind"), TEXT("Gegner sind 4 % langsamer"), 0, 0, 1.f, 0.96f },
			// warmerdamm: extra starting materials.
			{ TEXT("warmerdamm"), TEXT("Abendgold"), TEXT("+12 Startmaterialien"), 12, 0, 1.f, 1.f },
			// neroberg: boss ground with tougher enemies.
			{ TEXT("neroberg"), TEXT("Gipfelsturm"), TEXT("Gegner haben 10 % mehr Leben"), 0, 0, 1.10f, 1.f },
			// proberaum: plain arena with one free reroll.
			{ TEXT("proberaum"), TEXT("Trockenübung"), TEXT("1 Gratis-Reroll pro Run"), 0, 1, 1.f, 1.f }
		};

		const FRule& NeutralRule()
		{
			static const FRule None;
			return None;
		}

		bool HasEffect(const FRule& Rule)
		{
			return Rule.StartMaterials != 0 || Rule.FreeRerolls != 0
				|| !FMath::IsNearlyEqual(Rule.EnemyHpMul, 1.f)
				|| !FMath::IsNearlyEqual(Rule.EnemySpeedMul, 1.f);
		}
	}

	bool Validate(FString* OutError)
	{
		const auto Fail = [OutError](const FString& Message)
		{
			if (OutError)
			{
				*OutError = Message;
			}
			return false;
		};
		for (int32 Index = 0; Index < RuleCount; ++Index)
		{
			const FRule& Rule = Rules[Index];
			if (!Rule.ArenaId[0] || !Rule.Name[0] || !Rule.Desc[0])
			{
				return Fail(FString::Printf(TEXT("empty arena rule text at %d"), Index));
			}
			if (!HasEffect(Rule))
			{
				return Fail(FString::Printf(TEXT("arena rule has no effect at %d"), Index));
			}
			if (Rule.StartMaterials < 0 || Rule.StartMaterials > 20 || Rule.FreeRerolls < 0 || Rule.FreeRerolls > 2
				|| Rule.EnemyHpMul < 0.90f || Rule.EnemyHpMul > 1.12f
				|| Rule.EnemySpeedMul < 0.90f || Rule.EnemySpeedMul > 1.12f)
			{
				return Fail(FString::Printf(TEXT("arena rule out of the small-rule band at %d"), Index));
			}
			for (int32 Other = 0; Other < Index; ++Other)
			{
				if (FCString::Strcmp(Rule.ArenaId, Rules[Other].ArenaId) == 0
					|| FCString::Strcmp(Rule.Name, Rules[Other].Name) == 0)
				{
					return Fail(FString::Printf(TEXT("duplicate arena rule at %d"), Index));
				}
			}
		}
		if (OutError)
		{
			OutError->Reset();
		}
		return true;
	}

	const FRule* Find(const FString& ArenaId)
	{
		for (const FRule& Rule : Rules)
		{
			if (ArenaId == Rule.ArenaId)
			{
				return &Rule;
			}
		}
		return nullptr;
	}

	const FRule& FindOrNone(const FString& ArenaId)
	{
		if (const FRule* Rule = Find(ArenaId))
		{
			return *Rule;
		}
		return NeutralRule();
	}

	FString BuildRuleLine(const FRule& Rule)
	{
		if (!Rule.Name[0])
		{
			return FString();
		}
		return FString::Printf(TEXT("SONDERREGEL · %s%s%s"), Rule.Name, RuleLineSeparator, Rule.Desc);
	}

	FString BuildRuleLine(const FString& ArenaId)
	{
		if (const FRule* Rule = Find(ArenaId))
		{
			return BuildRuleLine(*Rule);
		}
		return FString();
	}

	FString BuildRuleCardText(const FString& RuleLine)
	{
		FString Header;
		FString Effect;
		if (RuleLine.Split(RuleLineSeparator, &Header, &Effect) && !Header.IsEmpty() && !Effect.IsEmpty())
		{
			return Header + TEXT("\n") + Effect;
		}
		return RuleLine;
	}

	FString BuildLobbyRuleLine(const TArray<FString>& ArenaIds, int32 ArenaIndex)
	{
		return ArenaIds.IsValidIndex(ArenaIndex) ? BuildRuleLine(ArenaIds[ArenaIndex]) : FString();
	}

	int32 StartMaterialsFor(const FString& ArenaId, int32 BaseMaterials)
	{
		return BaseMaterials + FindOrNone(ArenaId).StartMaterials;
	}

	const FRule& ApplyToRunState(FWS2RunState& State, const FString& ArenaId, int32 BaseMaterials,
		bool bSetMaterials, bool bSetFreeRerolls)
	{
		const FRule& Rule = FindOrNone(ArenaId);
		State.ArenaRuleLine = BuildRuleLine(Rule);
		if (bSetMaterials)
		{
			State.Materials = StartMaterialsFor(ArenaId, BaseMaterials);
		}
		if (bSetFreeRerolls)
		{
			State.FreeRerolls = Rule.FreeRerolls;
		}
		return Rule;
	}
}
