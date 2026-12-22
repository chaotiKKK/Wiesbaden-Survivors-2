#pragma once

#include "CoreMinimal.h"
#include "WS2ArenaEvents.h"

/**
 * Rules for the first "Sofort spürbar" expansion stage:
 * flow meter, arena kills, elite bounty, wave contracts/preview,
 * build bar labels and the death coach. Pure functions so gameplay,
 * HUD text and automation tests share one source.
 */
namespace WS2StageOne
{
	// ------------------------------------------------------------------ Flow
	constexpr int32 MaxFlowStage = 3;
	constexpr float FlowWindowSeconds = 2.5f;

	constexpr int32 FlowThresholds[MaxFlowStage] = { 4, 9, 15 };

	inline int32 FlowThresholdForStage(int32 Stage)
	{
		return FlowThresholds[FMath::Clamp(Stage, 1, MaxFlowStage) - 1];
	}

	inline int32 FlowStageForKills(int32 ChainKills)
	{
		const int32 Kills = FMath::Max(0, ChainKills);
		if (Kills >= FlowThresholds[2]) return 3;
		if (Kills >= FlowThresholds[1]) return 2;
		if (Kills >= FlowThresholds[0]) return 1;
		return 0;
	}

	inline float FlowProgressForKills(int32 ChainKills)
	{
		const int32 Kills = FMath::Max(0, ChainKills);
		if (Kills >= FlowThresholds[2]) return 1.f;
		if (Kills >= FlowThresholds[1])
		{
			return static_cast<float>(Kills - FlowThresholds[1]) / static_cast<float>(FlowThresholds[2] - FlowThresholds[1]);
		}
		if (Kills >= FlowThresholds[0])
		{
			return static_cast<float>(Kills - FlowThresholds[0]) / static_cast<float>(FlowThresholds[1] - FlowThresholds[0]);
		}
		return static_cast<float>(Kills) / static_cast<float>(FlowThresholds[0]);
	}

	struct FFlowState
	{
		int32 ChainKills = 0;
		int32 Stage = 0;
		float Progress = 0.f;
		double LastKillAt = -1000.0;
	};

	inline void NormalizeFlow(FFlowState& Flow)
	{
		Flow.ChainKills = FMath::Max(0, Flow.ChainKills);
		Flow.Stage = FlowStageForKills(Flow.ChainKills);
		Flow.Progress = Flow.Stage >= MaxFlowStage ? 1.f : FMath::Clamp(FlowProgressForKills(Flow.ChainKills), 0.f, 1.f);
	}

	/** Flow is never permanent: a quiet window drops the whole chain and a ready Zugabe. */
	inline bool FlowExpireIfStale(FFlowState& Flow, double Now)
	{
		if (Flow.ChainKills <= 0 && Flow.Stage <= 0)
		{
			return false;
		}
		if (Now < Flow.LastKillAt || Now - Flow.LastKillAt > static_cast<double>(FlowWindowSeconds))
		{
			Flow = FFlowState();
			return true;
		}
		return false;
	}

	inline int32 FlowWeightForKill(bool bElite, bool bBoss)
	{
		return bBoss ? 5 : (bElite ? 3 : 1);
	}

	/** Adds one fast kill and returns the stage reached afterwards (0..3). */
	inline int32 FlowRegisterKill(FFlowState& Flow, double Now, int32 Weight = 1)
	{
		FlowExpireIfStale(Flow, Now);
		Flow.ChainKills += FMath::Max(1, Weight);
		Flow.LastKillAt = Now;
		NormalizeFlow(Flow);
		return Flow.Stage;
	}

	inline bool FlowZugabeReady(const FFlowState& Flow)
	{
		return Flow.Stage >= MaxFlowStage;
	}

	/** Spends a full meter; the next hero ability then costs no cooldown. */
	inline bool FlowConsumeZugabe(FFlowState& Flow)
	{
		if (Flow.Stage < MaxFlowStage)
		{
			return false;
		}
		Flow = FFlowState();
		return true;
	}

	inline FString FlowLabel(int32 Stage)
	{
		if (Stage >= MaxFlowStage) return FString(TEXT("ZUGABE BEREIT"));
		return FString::Printf(TEXT("STUFE %d/%d"), FMath::Clamp(Stage, 0, MaxFlowStage - 1), MaxFlowStage);
	}

	// --------------------------------------------------------------- Bounty
	constexpr float BountyWindowSeconds = 32.f;

	inline int32 BountyMaterialReward(int32 Wave)
	{
		return (FMath::Abs(Wave) % 2) == 1 ? 18 : 0;
	}

	inline int32 BountyFreeRerollReward(int32 Wave)
	{
		return (FMath::Abs(Wave) % 2) == 0 ? 1 : 0;
	}

	inline FString BountyRewardText(int32 Wave)
	{
		const int32 Material = BountyMaterialReward(Wave);
		const int32 FreeRerolls = BountyFreeRerollReward(Wave);
		if (Material > 0)
		{
			return FString::Printf(TEXT("+%d Material"), Material);
		}
		if (FreeRerolls > 0)
		{
			return FString::Printf(TEXT("+%d Gratis-Reroll"), FreeRerolls);
		}
		return FString(TEXT("Belohnung"));
	}

	struct FBountyReward
	{
		bool bAwarded = false;
		int32 Material = 0;
		int32 FreeRerolls = 0;
	};

	inline bool IsBountyKillInTime(float SecondsLeft)
	{
		return SecondsLeft > 0.f;
	}

	/** Bounty pays only for a player kill of the marked elite inside the timer. */
	inline FBountyReward AwardBounty(bool bSpawned, bool bPlayerKill, bool bArenaHazard,
		bool bStillActive, float SecondsLeft, int32 Wave)
	{
		FBountyReward Reward;
		if (!bSpawned || !bStillActive || !bPlayerKill || bArenaHazard || !IsBountyKillInTime(SecondsLeft))
		{
			return Reward;
		}
		Reward.bAwarded = true;
		Reward.Material = BountyMaterialReward(Wave);
		Reward.FreeRerolls = BountyFreeRerollReward(Wave);
		return Reward;
	}

	// ------------------------------------------------------------ Contracts
	enum class EWaveContract : uint8
	{
		None = 0,
		Untouched = 1,
		BountyHunter = 2
	};

	inline bool IsValidContractChoice(uint8 Choice)
	{
		return Choice == static_cast<uint8>(EWaveContract::Untouched)
			|| Choice == static_cast<uint8>(EWaveContract::BountyHunter);
	}

	inline FString ContractName(EWaveContract Contract)
	{
		switch (Contract)
		{
		case EWaveContract::Untouched: return FString(TEXT("OHNE TREFFER"));
		case EWaveContract::BountyHunter: return FString(TEXT("KOPFGELDJAGD"));
		default: return FString(TEXT("KEIN AUFTRAG"));
		}
	}

	inline FString ContractDescription(EWaveContract Contract)
	{
		switch (Contract)
		{
		case EWaveContract::Untouched: return FString(TEXT("Kein Spieler verliert LP in dieser Welle."));
		case EWaveContract::BountyHunter: return FString(TEXT("Besiege die markierte Elite vor Ablauf ihrer Zeit."));
		default: return FString();
		}
	}

	inline int32 ContractRewardMaterial(EWaveContract Contract)
	{
		return Contract == EWaveContract::Untouched ? 20 : 0;
	}

	inline int32 ContractRewardFreeRerolls(EWaveContract Contract)
	{
		return Contract == EWaveContract::BountyHunter ? 1 : 0;
	}

	inline FString ContractRewardText(EWaveContract Contract)
	{
		switch (Contract)
		{
		case EWaveContract::Untouched: return FString(TEXT("+20 Material"));
		case EWaveContract::BountyHunter: return FString(TEXT("+1 Gratis-Reroll"));
		default: return FString();
		}
	}

	struct FContractOutcome
	{
		bool bFulfilled = false;
		int32 Material = 0;
		int32 FreeRerolls = 0;
	};

	inline FContractOutcome EvaluateWaveContract(EWaveContract Contract, bool bTookDamage, bool bBountyKilledInTime)
	{
		FContractOutcome Outcome;
		if (Contract == EWaveContract::Untouched && !bTookDamage)
		{
			Outcome.bFulfilled = true;
		}
		else if (Contract == EWaveContract::BountyHunter && bBountyKilledInTime)
		{
			Outcome.bFulfilled = true;
		}
		if (Outcome.bFulfilled)
		{
			Outcome.Material = ContractRewardMaterial(Contract);
			Outcome.FreeRerolls = ContractRewardFreeRerolls(Contract);
		}
		return Outcome;
	}

	// -------------------------------------------------------------- Preview
	struct FWavePreview
	{
		int32 Wave = 0;
		bool bBossWave = false;
		WS2ArenaEvents::EWaveEvent Event = WS2ArenaEvents::EWaveEvent::None;
		WS2ArenaEvents::EWavePattern Pattern = WS2ArenaEvents::EWavePattern::Mixed;
	};

	inline FString PreviewHeadline(const FWavePreview& Preview)
	{
		if (Preview.Wave <= 0)
		{
			return FString();
		}
		if (Preview.bBossWave)
		{
			return FString::Printf(TEXT("WELLE %d · BOSSWELLE"), Preview.Wave);
		}
		const TCHAR* Pattern = WS2ArenaEvents::PatternName(Preview.Pattern);
		if (Preview.Event != WS2ArenaEvents::EWaveEvent::None)
		{
			return FString::Printf(TEXT("WELLE %d · %s · %s"), Preview.Wave, Pattern, WS2ArenaEvents::EventName(Preview.Event));
		}
		return FString::Printf(TEXT("WELLE %d · %s"), Preview.Wave, Pattern);
	}

	inline FString PreviewDetail(const FWavePreview& Preview)
	{
		if (Preview.Wave <= 0)
		{
			return FString();
		}
		if (Preview.bBossWave)
		{
			return FString(TEXT("Bosskampf: Der Boss beendet die Welle, sobald er fällt."));
		}
		if (Preview.Event != WS2ArenaEvents::EWaveEvent::None)
		{
			const FString EventText = WS2ArenaEvents::EventSummary(Preview.Event);
			if (Preview.Pattern != WS2ArenaEvents::EWavePattern::Mixed)
			{
				return EventText + TEXT(" ") + WS2ArenaEvents::PatternSummary(Preview.Pattern);
			}
			return EventText;
		}
		return WS2ArenaEvents::PatternSummary(Preview.Pattern);
	}

	// ---------------------------------------------------------- Arena kills
	constexpr int32 ArenaKillBonusXp = 15;
	constexpr int32 ArenaKillBonusMaterial = 4;

	inline FString ArenaKillToast()
	{
		return FString::Printf(TEXT("ARENA-KILL! +%d EP · +%d MATERIAL"), ArenaKillBonusXp, ArenaKillBonusMaterial);
	}

	// ----------------------------------------------------------- Death coach
	inline const TCHAR* DamageKindLabel(uint8 Kind)
	{
		switch (Kind)
		{
		case 0: return TEXT("Schaden");
		case 1: return TEXT("Berührung");
		case 2: return TEXT("Nahkampf");
		case 3: return TEXT("Geschoss");
		case 4: return TEXT("Boss-Vorstoß");
		case 5: return TEXT("Gift");
		default: return TEXT("Schaden");
		}
	}

	inline FString FormatDeathCauseLine(const FString& SourceName, const FString& AttackName,
		float Damage, uint8 Kind)
	{
		const FString Source = SourceName.IsEmpty() ? FString(DamageKindLabel(Kind)) : SourceName;
		const FString Attack = AttackName.IsEmpty() ? FString(DamageKindLabel(Kind)) : AttackName;
		const float Clamped = FMath::Max(0.f, Damage);
		const int32 Rounded = Clamped > 0.f ? FMath::Max(1, FMath::RoundToInt(Clamped)) : 0;
		return FString::Printf(TEXT("%s · %s · %d Schaden"), *Source, *Attack, Rounded);
	}

	inline FString DeathCoachTip(const FString& SourceName, const FString& AttackName, uint8 Kind)
	{
		const FString Source = (SourceName + TEXT(" ") + AttackName).ToLower();
		if (Kind == 5 || Source.Contains(TEXT("gift")))
		{
			return FString(TEXT("Giftflächen nicht betreten: bleib in Bewegung und kämpfe am freien Rand."));
		}
		if (Source.Contains(TEXT("wand")) || Source.Contains(TEXT("mauer")))
		{
			return FString(TEXT("Bewegte Wände quetschen dich: lies die Laufbahn und weiche quer weg."));
		}
		if (Kind == 4 || Source.Contains(TEXT("boss")) || Source.Contains(TEXT("vorstoß")))
		{
			return FString(TEXT("Boss-Angriffe haben eine Vorwarnung: weiche erst kurz vor dem Treffer aus."));
		}
		if (Source.Contains(TEXT("mörser")) || Source.Contains(TEXT("mortar")))
		{
			return FString(TEXT("Mörser zielen auf deine Position: verlass die Markierung, sobald sie erscheint."));
		}
		if (Source.Contains(TEXT("panzer")) || Source.Contains(TEXT("schild")) || Source.Contains(TEXT("juggernaut"))
			|| Source.Contains(TEXT("koloss")))
		{
			return FString(TEXT("Gepanzerte Gegner brauchen Rüstungsbruch oder Feuer: halte Abstand und fokussiere sie."));
		}
		if (Source.Contains(TEXT("explod")) || Source.Contains(TEXT("bomber")))
		{
			return FString(TEXT("Explosive Gegner im Nahkampf meiden und aus der Ferne töten."));
		}
		if (Kind == 3 || Source.Contains(TEXT("schütz")) || Source.Contains(TEXT("spitter")) || Source.Contains(TEXT("siren")))
		{
			return FString(TEXT("Fernkämpfer zuerst ausschalten und Deckung zwischen den Salven nutzen."));
		}
		if (Kind == 2 || Source.Contains(TEXT("läufer")) || Source.Contains(TEXT("runner")) || Source.Contains(TEXT("walker")))
		{
			return FString(TEXT("Nahkampf-Treffer: weiche kurz vor dem Aufprall aus – perfektes Ausweichen gibt Zeitlupe."));
		}
		if (Kind == 1)
		{
			return FString(TEXT("Bleib in Bewegung und lass Gegner nicht an dich heran; Ausweichen gibt kurz Schutz."));
		}
		return FString(TEXT("Kurz vor dem Treffer ausweichen: perfektes Ausweichen gibt Zeitlupe und 20 % Abklingzeit zurück."));
	}

	struct FDeathCoach
	{
		FString CauseLine;
		FString Tip;
	};

	inline FDeathCoach MakeDeathCoach(const FString& SourceName, const FString& AttackName,
		float Damage, uint8 Kind)
	{
		FDeathCoach Coach;
		Coach.CauseLine = FormatDeathCauseLine(SourceName, AttackName, Damage, Kind);
		Coach.Tip = DeathCoachTip(SourceName, AttackName, Kind);
		return Coach;
	}

	// --------------------------------------------------------- Build / text
	inline FString FormatSecondsGerman(float Seconds)
	{
		const int32 Tenths = FMath::CeilToInt(FMath::Max(0.f, Seconds) * 10.f);
		return FString::Printf(TEXT("%d,%d s"), Tenths / 10, Tenths % 10);
	}

	inline FString FormatBuffChip(const FString& Label, float SecondsLeft)
	{
		return FString::Printf(TEXT("%s %s"), *Label, *FormatSecondsGerman(SecondsLeft));
	}

	inline FString WeaponClassLabel(const FString& InClass)
	{
		const FString Class = InClass.ToLower();
		if (Class == TEXT("medical")) return TEXT("MEDIZIN");
		if (Class == TEXT("elemental")) return TEXT("ELEMENTAR");
		if (Class == TEXT("support")) return TEXT("UNTERSTÜTZUNG");
		if (Class == TEXT("gun")) return TEXT("SCHUSSWAFFEN");
		if (Class == TEXT("precise")) return TEXT("PRÄZISION");
		if (Class == TEXT("primitive")) return TEXT("URZEIT");
		if (Class == TEXT("blunt")) return TEXT("STUMPF");
		if (Class == TEXT("ballistic")) return TEXT("BALLISTIK");
		if (Class == TEXT("melee")) return TEXT("NAHKAMPF");
		if (Class == TEXT("heavy")) return TEXT("SCHWER");
		if (Class == TEXT("tech")) return TEXT("TECHNIK");
		if (Class == TEXT("occult")) return TEXT("OKKULT");
		if (Class == TEXT("explosive")) return TEXT("EXPLOSIV");
		return InClass.ToUpper();
	}

	// --------------------------------------------------------------- Build bar
	/** Threshold caption; the protected space keeps the two words together. */
	inline FString SynergyThresholdLabel()
	{
		return FString(TEXT("NÄCHSTE\u00A0STUFE"));
	}

	/** State row without the threshold; the HUD renders both as separate rows. */
	inline FString SynergyStateLabel(const FString& ClassLabel, int32 Count, int32 Required, bool bActive)
	{
		return bActive
			? FString::Printf(TEXT("AKTIV · %s %d/%d"), *ClassLabel, Count, Required)
			: FString::Printf(TEXT("%s %d/%d"), *ClassLabel, Count, Required);
	}

	/** Splits a reward hint into short semantic rows: lead and one row per bonus. */
	inline void SynergyHintLines(const FString& Hint, TArray<FString>& OutLines)
	{
		OutLines.Reset();
		FString Rest = Hint.TrimStartAndEnd();
		if (Rest.IsEmpty())
		{
			return;
		}
		int32 Colon = INDEX_NONE;
		if (Rest.FindChar(TEXT(':'), Colon))
		{
			const FString Lead = Rest.Left(Colon + 1).TrimStartAndEnd();
			if (!Lead.IsEmpty())
			{
				OutLines.Add(Lead);
			}
			Rest = Rest.Mid(Colon + 1).TrimStartAndEnd();
		}
		while (!Rest.IsEmpty())
		{
			// Separators use a comma followed by a space; decimal commas
			// such as "+2,5% Tempo" stay inside their row.
			const int32 Comma = Rest.Find(TEXT(", "), ESearchCase::IgnoreCase, ESearchDir::FromStart);
			if (Comma != INDEX_NONE)
			{
				const FString Part = Rest.Left(Comma).TrimStartAndEnd();
				if (!Part.IsEmpty())
				{
					OutLines.Add(Part);
				}
				Rest = Rest.Mid(Comma + 2).TrimStartAndEnd();
			}
			else
			{
				OutLines.Add(Rest);
				Rest.Reset();
			}
		}
	}
}
