#include "WS2RunProgress.h"

#include "WS2Mastery.h"

namespace WS2RunProgress
{
	namespace
	{
		int32 EffectiveTarget(int32 WaveTarget, EWS2RunMode RunMode)
		{
			if (RunMode == EWS2RunMode::Endless)
			{
				return 0;
			}
			return WaveTarget > 0 ? WaveTarget : DefaultFullWaves;
		}
	}

	int32 DefaultWaveTarget(EWS2RunMode RunMode)
	{
		return RunMode == EWS2RunMode::Endless ? DefaultEndlessWaves : DefaultFullWaves;
	}

	int32 NextBossWave(int32 WavesCleared, int32 WaveTarget, EWS2RunMode RunMode)
	{
		const int32 Cleared = FMath::Max(0, WavesCleared);
		if (RunMode == EWS2RunMode::Endless)
		{
			return (Cleared / BossEveryNWaves + 1) * BossEveryNWaves;
		}
		const int32 Target = EffectiveTarget(WaveTarget, RunMode);
		if (Cleared >= Target)
		{
			return 0;
		}
		const int32 Next = (Cleared / BossEveryNWaves + 1) * BossEveryNWaves;
		return FMath::Min(Next, Target);
	}

	float ProgressFraction(int32 WavesCleared, int32 WaveTarget, EWS2RunMode RunMode, EWS2RunOutcome Outcome)
	{
		if (RunMode == EWS2RunMode::Endless)
		{
			const float Cleared = static_cast<float>(FMath::Max(0, WavesCleared));
			return Cleared / (Cleared + static_cast<float>(BossEveryNWaves));
		}
		if (Outcome == EWS2RunOutcome::Victory)
		{
			return 1.f;
		}
		const int32 Target = EffectiveTarget(WaveTarget, RunMode);
		return FMath::Clamp(WavesCleared / static_cast<float>(FMath::Max(1, Target)), 0.f, 1.f);
	}

	FString BuildTrackLine(int32 WavesCleared, int32 WaveTarget, EWS2RunMode RunMode,
		EWS2RunOutcome Outcome, bool bCompact)
	{
		if (RunMode == EWS2RunMode::Endless)
		{
			const int32 Cleared = FMath::Max(0, WavesCleared);
			const int32 NextBoss = NextBossWave(Cleared, WaveTarget, RunMode);
			if (bCompact)
			{
				return FString::Printf(TEXT("Endlos %d · Boss %d"), Cleared, NextBoss);
			}
			return FString::Printf(TEXT("ENDLOS · %d Wellen · Nächster Boss: Welle %d"), Cleared, NextBoss);
		}

		const int32 Target = EffectiveTarget(WaveTarget, RunMode);
		const int32 Cleared = FMath::Clamp(WavesCleared, 0, Target);
		const int32 NextBoss = NextBossWave(Cleared, Target, RunMode);
		const bool bFinished = Outcome == EWS2RunOutcome::Victory || Cleared >= Target;
		if (bCompact)
		{
			return bFinished
				? FString::Printf(TEXT("%d/%d · Arena geschafft"), Cleared, Target)
				: FString::Printf(TEXT("%d/%d · Boss %d"), Cleared, Target, NextBoss);
		}

		const TCHAR* Prefix = RunMode == EWS2RunMode::Daily ? TEXT("TAGESLAUF") : TEXT("WELLEN");
		if (bFinished)
		{
			return FString::Printf(TEXT("%s %d/%d · Arena abgeschlossen"), Prefix, Cleared, Target);
		}
		if (Outcome == EWS2RunOutcome::InProgress && WavesCleared >= Target - 1)
		{
			return FString::Printf(TEXT("%s %d/%d · Letzte Welle: Arena-Abschluss"), Prefix, Cleared, Target);
		}
		return FString::Printf(TEXT("%s %d/%d · Nächster Boss: Welle %d"), Prefix, Cleared, Target, NextBoss);
	}

	FString BuildCompletionLine(const FCompletionInput& Input)
	{
		FString Text;
		if (Input.RunMode == EWS2RunMode::Endless)
		{
			Text = FString::Printf(TEXT("Fortschritt · %d Wellen"), FMath::Max(0, Input.WavesCleared));
		}
		else
		{
			const int32 Target = EffectiveTarget(Input.WaveTarget, Input.RunMode);
			const int32 Cleared = FMath::Clamp(Input.WavesCleared, 0, Target);
			Text = FString::Printf(TEXT("Fortschritt · %d/%d Wellen"), Cleared, Target);
		}

		const auto Append = [&Text](const FString& Part)
		{
			if (Part.IsEmpty())
			{
				return;
			}
			if (!Text.IsEmpty())
			{
				Text += TEXT(" · ");
			}
			Text += Part;
		};
		if (Input.bProfileApplied)
		{
			if (Input.ProfileLevelAfter != Input.ProfileLevelBefore)
			{
				Append(FString::Printf(TEXT("Profil-Level %d auf %d"), Input.ProfileLevelBefore, Input.ProfileLevelAfter));
			}
			if (Input.MasteryXpGain > 0)
			{
				Append(FString::Printf(TEXT("+%d Meisterschaft"), Input.MasteryXpGain));
			}
			if (Input.bNewBest)
			{
				Append(Input.RunMode == EWS2RunMode::Daily
					? FString(TEXT("Neuer Tagesrekord")) : FString(TEXT("Neue Bestwelle")));
			}
			if (!Input.bBrandmauer && !Input.UnlockedArenas.IsEmpty())
			{
				Append(FString::Printf(TEXT("Neu freigeschaltet: %s"), *Input.UnlockedArenas));
			}
			if (Input.Medal > 0)
			{
				Append(FString::Printf(TEXT("Arena-Medaille: %s"), WS2Mastery::MedalName(Input.Medal)));
			}
		}
		return Text;
	}
}
