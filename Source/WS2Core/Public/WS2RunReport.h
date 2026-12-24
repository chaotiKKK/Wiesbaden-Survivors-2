#pragma once

#include "CoreMinimal.h"
#include "WS2RunState.h"

/** One weapon row in the run report. */
struct FWS2RunReportWeapon
{
	FString WeaponId;
	FString Name;
	double Damage = 0.0;
};

/** One shop purchase in the run report. */
struct FWS2RunReportPurchase
{
	FString Label;
	FString Kind;
	int32 Tier = 0;
	int32 Cost = 0;
	int32 Wave = 0;
};

/** One completed weapon fusion in the run report. */
struct FWS2RunReportFusion
{
	FString Name;
	FString Detail;
};

/** All values of a finished run, collected once and formatted read-only. */
struct FWS2RunReportData
{
	EWS2RunMode RunMode = EWS2RunMode::Standard;
	EWS2RunOutcome Outcome = EWS2RunOutcome::InProgress;
	FString ArenaId;
	FString ArenaName;
	FString HeroName;
	FString DailyDateKey;
	int32 RunSeed = 0;
	int32 Wave = 0;
	int32 WaveTarget = 0;
	int32 WavesCleared = 0;
	double DurationSeconds = 0.0;
	int32 Kills = 0;
	int32 Level = 1;
	FString DeathCause;
	FString DeathTip;
	bool bBrandmauer = false;

	TArray<FWS2RunReportWeapon> Weapons;
	TArray<FWS2RunReportPurchase> Purchases;
	TArray<FWS2RunReportFusion> Fusions;
	int32 Rerolls = 0;

	int32 MaterialsStart = 0;
	int32 MaterialsEarned = 0;
	int32 MaterialsSpent = 0;
	int32 MaterialsRefunded = 0;
	int32 MaterialsEnd = 0;

	int32 ProfileLevelBefore = 1;
	int32 ProfileLevelAfter = 1;
	int32 BestWaveBefore = 0;
	int32 BestWaveAfter = 0;
	int32 MasteryXpGain = 0;
	bool bNewBest = false;
	int32 Medal = 0;
	bool bProfileApplied = false;
	FString UnlockedArenas;
};

/** Pure report formatting; no engine state, no file access. */
namespace WS2RunReport
{
	WS2CORE_API FString SanitizeField(const FString& In, const FString& Fallback = TEXT("—"));
	WS2CORE_API FString ModeLabel(EWS2RunMode RunMode);
	WS2CORE_API FString OutcomeLabel(EWS2RunOutcome Outcome);
	WS2CORE_API FString FormatDuration(double Seconds);
	WS2CORE_API FString FormatText(const FWS2RunReportData& Report);
	/** Compact one-paragraph result-panel summary, wrapped by the HUD. */
	WS2CORE_API FString BuildSummary(const FWS2RunReportData& Report);
	/** Safe file name under Saved/WS2. */
	WS2CORE_API FString BuildFileName(const FWS2RunReportData& Report, const FDateTime& UtcNow, int32 RunSerial);
}
