#include "WS2RunDamage.h"

namespace
{
	FString ShareText(double Share)
	{
		if (!(Share > 0.0) || !FMath::IsFinite(Share))
		{
			return TEXT("0 %");
		}
		if (Share < 0.5)
		{
			return TEXT("<1 %");
		}
		return FString::Printf(TEXT("%d %%"), FMath::RoundToInt32(Share));
	}
}

WS2RunDamage::FSummary WS2RunDamage::Build(const TArray<FWS2WaveWeaponReport>& Weapons, double AbilityDamage,
	double UnattributedDamage, int32 InMaxVisible)
{
	FSummary Out;

	struct FSource
	{
		FString Label;
		double Damage = 0.0;
	};
	TArray<FSource> Sources;
	const auto AddSource = [&Sources](const FString& RawLabel, double Amount)
	{
		if (!(Amount > 0.0) || !FMath::IsFinite(Amount))
		{
			return;
		}
		const FString Label = RawLabel.TrimStartAndEnd();
		if (Label.IsEmpty())
		{
			return;
		}
		for (FSource& Existing : Sources)
		{
			if (Existing.Label.Equals(Label, ESearchCase::CaseSensitive))
			{
				Existing.Damage += Amount;
				return;
			}
		}
		FSource& Added = Sources.AddDefaulted_GetRef();
		Added.Label = Label;
		Added.Damage = Amount;
	};

	for (const FWS2WaveWeaponReport& Row : Weapons)
	{
		// A row without name and id cannot be labelled and never counts.
		if (Row.WeaponName.IsEmpty() && Row.WeaponId.IsEmpty())
		{
			continue;
		}
		AddSource(Row.WeaponName.IsEmpty() ? Row.WeaponId : Row.WeaponName, Row.DamageDealt);
	}
	AddSource(AbilityLabel, AbilityDamage);
	AddSource(UnattributedLabel, UnattributedDamage);

	Sources.Sort([](const FSource& A, const FSource& B)
	{
		return A.Damage == B.Damage ? A.Label < B.Label : A.Damage > B.Damage;
	});

	for (const FSource& Source : Sources)
	{
		Out.Total += Source.Damage;
	}
	if (Sources.IsEmpty() || !(Out.Total > 0.0) || !FMath::IsFinite(Out.Total))
	{
		return Out;
	}
	Out.SourceCount = Sources.Num();

	const int32 MaxVisible = FMath::Max(1, InMaxVisible);
	const int32 Visible = FMath::Min(Out.SourceCount, MaxVisible);
	Out.Lines.Reserve(Visible + (Out.SourceCount > Visible ? 1 : 0));
	for (int32 Index = 0; Index < Visible; ++Index)
	{
		FLine& Line = Out.Lines.AddDefaulted_GetRef();
		Line.Label = Sources[Index].Label;
		Line.Damage = Sources[Index].Damage;
		Line.Share = Sources[Index].Damage / Out.Total * 100.0;
	}
	if (Out.SourceCount > Visible)
	{
		double Hidden = 0.0;
		for (int32 Index = Visible; Index < Out.SourceCount; ++Index)
		{
			Hidden += Sources[Index].Damage;
		}
		Out.HiddenCount = Out.SourceCount - Visible;
		Out.HiddenDamage = Hidden;
		Out.HiddenShare = Hidden / Out.Total * 100.0;
		FLine& Line = Out.Lines.AddDefaulted_GetRef();
		Line.Label = FString::Printf(TEXT("Weitere Quellen (%d)"), Out.HiddenCount);
		Line.Damage = Hidden;
		Line.Share = Out.HiddenShare;
		Line.bAggregate = true;
	}
	return Out;
}

FString WS2RunDamage::FormatLine(const FLine& InLine)
{
	return FString::Printf(TEXT("%s · %.0f Schaden · %s"), *InLine.Label, InLine.Damage, *ShareText(InLine.Share));
}

FString WS2RunDamage::PanelHeading()
{
	return FString(TEXT("SCHADEN JE QUELLE"));
}
