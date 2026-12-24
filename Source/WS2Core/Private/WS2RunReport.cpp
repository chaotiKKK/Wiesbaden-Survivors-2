#include "WS2RunReport.h"

namespace
{
	FString CleanLine(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len());
		bool bPendingSpace = false;
		for (const TCHAR Ch : In)
		{
			if (Ch == TEXT('\r') || Ch == TEXT('\n') || Ch == TEXT('\t') || FChar::IsControl(Ch))
			{
				bPendingSpace = !Out.IsEmpty();
				continue;
			}
			if (Ch == TEXT(' '))
			{
				bPendingSpace = !Out.IsEmpty();
				continue;
			}
			if (bPendingSpace)
			{
				Out.AppendChar(TEXT(' '));
				bPendingSpace = false;
			}
			Out.AppendChar(Ch);
		}
		return Out.TrimStartAndEnd();
	}

	FString SafeToken(const FString& In, const FString& Fallback)
	{
		FString Out;
		Out.Reserve(In.Len());
		for (const TCHAR Ch : In)
		{
			if ((Ch >= TEXT('a') && Ch <= TEXT('z')) || (Ch >= TEXT('A') && Ch <= TEXT('Z'))
				|| (Ch >= TEXT('0') && Ch <= TEXT('9')))
			{
				Out.AppendChar(FChar::ToLower(Ch));
			}
			else if (!Out.IsEmpty() && !Out.EndsWith(TEXT("_")))
			{
				Out.AppendChar(TEXT('_'));
			}
		}
		while (Out.EndsWith(TEXT("_")))
		{
			Out.LeftChopInline(1);
		}
		return Out.IsEmpty() ? Fallback : Out;
	}

	FString JoinWeaponLines(const TArray<FWS2RunReportWeapon>& Weapons, bool bCompact)
	{
		TArray<FString> Parts;
		for (const FWS2RunReportWeapon& Weapon : Weapons)
		{
			if (!(Weapon.Damage > 0.0))
			{
				continue;
			}
			const FString Name = WS2RunReport::SanitizeField(Weapon.Name, TEXT("Unbekannte Waffe"));
			Parts.Add(bCompact
				? FString::Printf(TEXT("%s %.0f"), *Name, Weapon.Damage)
				: FString::Printf(TEXT("%s: %.0f"), *Name, Weapon.Damage));
		}
		if (Parts.IsEmpty())
		{
			return bCompact ? FString(TEXT("—")) : FString(TEXT("  (keine Waffenschäden erfasst)"));
		}
		return FString::Join(Parts, TEXT(", "));
	}

	FString PurchaseLabel(const FWS2RunReportPurchase& Purchase)
	{
		const FString Label = WS2RunReport::SanitizeField(Purchase.Label, TEXT("Angebot"));
		if (Purchase.Kind == TEXT("weapon") && Purchase.Tier > 0)
		{
			return FString::Printf(TEXT("%s T%d"), *Label, Purchase.Tier);
		}
		return Label;
	}

	FString FusionLabel(const FWS2RunReportFusion& Fusion)
	{
		const FString Name = WS2RunReport::SanitizeField(Fusion.Name, TEXT("Fusion"));
		const FString Detail = CleanLine(Fusion.Detail);
		return Detail.IsEmpty() || Detail.Equals(Name, ESearchCase::CaseSensitive)
			? Name : FString::Printf(TEXT("%s (%s)"), *Name, *Detail);
	}
}

FString WS2RunReport::SanitizeField(const FString& In, const FString& Fallback)
{
	const FString Clean = CleanLine(In);
	return Clean.IsEmpty() ? Fallback : Clean;
}

FString WS2RunReport::ModeLabel(EWS2RunMode RunMode)
{
	switch (RunMode)
	{
	case EWS2RunMode::Endless: return TEXT("Endlos");
	case EWS2RunMode::Daily: return TEXT("Tageslauf");
	default: return TEXT("Standard");
	}
}

FString WS2RunReport::OutcomeLabel(EWS2RunOutcome Outcome)
{
	switch (Outcome)
	{
	case EWS2RunOutcome::Victory: return TEXT("Sieg");
	case EWS2RunOutcome::Defeat: return TEXT("Niederlage");
	default: return TEXT("Laufend");
	}
}

FString WS2RunReport::FormatDuration(double Seconds)
{
	const int32 Total = FMath::Max(0, FMath::RoundToInt(Seconds));
	const int32 Hours = Total / 3600;
	const int32 Minutes = (Total % 3600) / 60;
	const int32 Remaining = Total % 60;
	return Hours > 0
		? FString::Printf(TEXT("%02d:%02d:%02d"), Hours, Minutes, Remaining)
		: FString::Printf(TEXT("%02d:%02d"), Minutes, Remaining);
}

FString WS2RunReport::FormatText(const FWS2RunReportData& Report)
{
	const FString Mode = ModeLabel(Report.RunMode);
	const FString Outcome = OutcomeLabel(Report.Outcome);
	const FString Arena = SanitizeField(Report.ArenaName.IsEmpty() ? Report.ArenaId : Report.ArenaName);
	const FString Hero = SanitizeField(Report.HeroName);
	const FString Cause = SanitizeField(Report.DeathCause);
	const FString Tip = SanitizeField(Report.DeathTip);
	const int32 WaveTarget = FMath::Max(0, Report.WaveTarget);
	const int32 WavesCleared = FMath::Max(0, Report.WavesCleared);
	const FString WaveLine = WaveTarget > 0
		? FString::Printf(TEXT("%d/%d (%d geschafft)"), Report.Wave, WaveTarget, WavesCleared)
		: FString::Printf(TEXT("%d (%d geschafft)"), Report.Wave, WavesCleared);

	FString Out;
	Out += TEXT("WS2 · RUNDENBERICHT\n");
	Out += TEXT("===================\n");
	Out += FString::Printf(TEXT("Modus: %s\n"), *Mode);
	Out += FString::Printf(TEXT("Arena: %s\n"), *Arena);
	Out += FString::Printf(TEXT("Held: %s\n"), *Hero);
	Out += FString::Printf(TEXT("Ergebnis: %s\n"), *Outcome);
	Out += FString::Printf(TEXT("Welle: %s\n"), *WaveLine);
	Out += FString::Printf(TEXT("Dauer: %s\n"), *FormatDuration(Report.DurationSeconds));
	Out += FString::Printf(TEXT("Kills: %d\n"), FMath::Max(0, Report.Kills));
	Out += FString::Printf(TEXT("Level: %d\n"), FMath::Max(1, Report.Level));
	Out += FString::Printf(TEXT("Todesursache: %s\n"), *Cause);
	Out += FString::Printf(TEXT("Todeshinweis: %s\n"), *Tip);
	if (Report.RunMode == EWS2RunMode::Daily && !Report.DailyDateKey.IsEmpty())
	{
		Out += FString::Printf(TEXT("Tagesdatum: %s\n"), *SanitizeField(Report.DailyDateKey));
	}
	Out += TEXT("\nSchaden je Waffe:\n");
	if (Report.Weapons.ContainsByPredicate([](const FWS2RunReportWeapon& Weapon) { return Weapon.Damage > 0.0; }))
	{
		for (const FWS2RunReportWeapon& Weapon : Report.Weapons)
		{
			if (Weapon.Damage > 0.0)
			{
				Out += FString::Printf(TEXT("  %s: %.0f\n"),
					*SanitizeField(Weapon.Name, TEXT("Unbekannte Waffe")), Weapon.Damage);
			}
		}
	}
	else
	{
		Out += TEXT("  (keine Waffenschäden erfasst)\n");
	}

	Out += FString::Printf(TEXT("\nKäufe (%d):\n"), Report.Purchases.Num());
	if (Report.Purchases.IsEmpty())
	{
		Out += TEXT("  (keine Käufe)\n");
	}
	else
	{
		for (int32 Index = 0; Index < Report.Purchases.Num(); ++Index)
		{
			const FWS2RunReportPurchase& Purchase = Report.Purchases[Index];
			const FString Price = Purchase.Cost > 0
				? FString::Printf(TEXT("%d Material"), Purchase.Cost)
				: FString(TEXT("kostenlos"));
			Out += FString::Printf(TEXT("  %d. %s · %s · Welle %d\n"),
				Index + 1, *PurchaseLabel(Purchase), *Price, Purchase.Wave);
		}
	}
	Out += FString::Printf(TEXT("Rerolls: %d\n"), FMath::Max(0, Report.Rerolls));

	Out += FString::Printf(TEXT("\nFusionen (%d):\n"), Report.Fusions.Num());
	if (Report.Fusions.IsEmpty())
	{
		Out += TEXT("  (keine Fusionen)\n");
	}
	else
	{
		for (const FWS2RunReportFusion& Fusion : Report.Fusions)
		{
			Out += FString::Printf(TEXT("  - %s\n"), *FusionLabel(Fusion));
		}
	}

	Out += TEXT("\nMaterialbilanz:\n");
	Out += FString::Printf(TEXT("  Start: %d\n"), FMath::Max(0, Report.MaterialsStart));
	Out += FString::Printf(TEXT("  Verdient: +%d\n"), FMath::Max(0, Report.MaterialsEarned));
	Out += FString::Printf(TEXT("  Ausgegeben: -%d\n"), FMath::Max(0, Report.MaterialsSpent));
	Out += FString::Printf(TEXT("  Erstattet: +%d\n"), FMath::Max(0, Report.MaterialsRefunded));
	Out += FString::Printf(TEXT("  Übrig: %d\n"), FMath::Max(0, Report.MaterialsEnd));

	Out += TEXT("\nProfilzuwachs:\n");
	if (Report.bProfileApplied)
	{
		Out += FString::Printf(TEXT("  Profil-Level: %d -> %d\n"), Report.ProfileLevelBefore, Report.ProfileLevelAfter);
		Out += FString::Printf(TEXT("  Bestwelle: %d -> %d\n"), Report.BestWaveBefore, Report.BestWaveAfter);
		Out += FString::Printf(TEXT("  Meisterschaft: +%d XP\n"), FMath::Max(0, Report.MasteryXpGain));
		Out += FString::Printf(TEXT("  Neue Bestwelle: %s\n"), Report.bNewBest ? TEXT("ja") : TEXT("nein"));
		if (Report.Medal > 0)
		{
			Out += FString::Printf(TEXT("  Medaille: %d\n"), Report.Medal);
		}
		else
		{
			Out += TEXT("  Medaille: —\n");
		}
		Out += FString::Printf(TEXT("  Neu freigeschaltet: %s\n"), *SanitizeField(Report.UnlockedArenas));
	}
	else
	{
		Out += TEXT("  nicht aktualisiert\n");
	}
	return Out;
}

FString WS2RunReport::BuildSummary(const FWS2RunReportData& Report)
{
	const FString Arena = SanitizeField(Report.ArenaName.IsEmpty() ? Report.ArenaId : Report.ArenaName);
	const FString Hero = SanitizeField(Report.HeroName);
	const int32 WaveTarget = FMath::Max(0, Report.WaveTarget);
	const FString Wave = WaveTarget > 0
		? FString::Printf(TEXT("Welle %d/%d"), Report.Wave, WaveTarget)
		: FString::Printf(TEXT("Welle %d"), Report.Wave);
	const FString Death = SanitizeField(Report.DeathCause);

	FString Out = FString::Printf(TEXT("Bericht · %s · %s · %s · %s · %s · %s · %d Kills · Tod: %s · Schaden: %s · Käufe: %d · Fusionen: %d · Material: %d +%d -%d +%d = %d · Profil: "),
		*OutcomeLabel(Report.Outcome), *ModeLabel(Report.RunMode), *Arena, *Hero, *Wave,
		*FormatDuration(Report.DurationSeconds), FMath::Max(0, Report.Kills), *Death,
		*JoinWeaponLines(Report.Weapons, true), Report.Purchases.Num(), Report.Fusions.Num(),
		FMath::Max(0, Report.MaterialsStart), FMath::Max(0, Report.MaterialsEarned),
		FMath::Max(0, Report.MaterialsSpent), FMath::Max(0, Report.MaterialsRefunded),
		FMath::Max(0, Report.MaterialsEnd));

	if (Report.bProfileApplied)
	{
		Out += FString::Printf(TEXT("%d→%d · +%d XP · Bestwelle %d→%d"),
			Report.ProfileLevelBefore, Report.ProfileLevelAfter, FMath::Max(0, Report.MasteryXpGain),
			Report.BestWaveBefore, Report.BestWaveAfter);
		if (Report.Medal > 0)
		{
			Out += FString::Printf(TEXT(" · Medaille %d"), Report.Medal);
		}
	}
	else
	{
		Out += TEXT("nicht aktualisiert");
	}
	return Out;
}

FString WS2RunReport::BuildFileName(const FWS2RunReportData& Report, const FDateTime& UtcNow, int32 RunSerial)
{
	const TCHAR* ModeToken = Report.RunMode == EWS2RunMode::Endless ? TEXT("endless")
		: (Report.RunMode == EWS2RunMode::Daily ? TEXT("daily") : TEXT("standard"));
	const FString ArenaSource = Report.ArenaId.IsEmpty() ? Report.ArenaName : Report.ArenaId;
	const FString ArenaToken = SafeToken(ArenaSource, TEXT("arena"));
	const FString Stamp = UtcNow.ToFormattedString(TEXT("%Y%m%d-%H%M%S"));
	return FString::Printf(TEXT("RunReport_%s_%s_%s_r%d.txt"), ModeToken, *ArenaToken, *Stamp, FMath::Max(0, RunSerial));
}
