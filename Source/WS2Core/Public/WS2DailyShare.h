#pragma once

#include "CoreMinimal.h"
#include "WS2RunModes.h"

/**
 * Shareable daily challenge result card.
 *
 * Canonical code (one line, copyable into any chat):
 *   WS2-DAILY-1|date=YYYY-MM-DD|seed=123|score=1000000|wave=1|kills=10|level=2|materials=46
 *
 * All functions are pure and shared by the HUD, the automation tests and the
 * headless proofs. Parsing accepts surrounding text on the same line, extra
 * whitespace, different key order and case-insensitive keys, but validates
 * date, seed, score and stat ranges so corrupted or foreign codes fail with a
 * readable reason.
 */
namespace WS2DailyShare
{
	inline const TCHAR* FormatTag() { return TEXT("WS2-DAILY-1"); }
	inline constexpr int32 MaxWave = 999;
	inline constexpr int32 MaxKills = 999999;
	inline constexpr int32 MaxLevel = 999;
	inline constexpr int32 MaxMaterials = 999999999;
	inline constexpr int32 MaxSeed = 0x7fffffff;

	struct FCard
	{
		FString DateKey;
		int32 Seed = 0;
		int32 Score = 0;
		int32 Wave = 0;
		int32 Kills = 0;
		int32 Level = 1;
		int32 Materials = 0;
	};

	/** German grouped number, e.g. 20005120 -> "20.005.120". */
	inline FString FormatNumber(int32 Value)
	{
		const bool bNegative = Value < 0;
		const int64 Magnitude = FMath::Abs(static_cast<int64>(Value));
		const FString Digits = FString::Printf(TEXT("%lld"), Magnitude);
		FString Out;
		Out.Reserve(Digits.Len() + Digits.Len() / 3 + 1);
		for (int32 Index = 0; Index < Digits.Len(); ++Index)
		{
			if (Index > 0 && ((Digits.Len() - Index) % 3) == 0)
			{
				Out.AppendChar(TEXT('.'));
			}
			Out.AppendChar(Digits[Index]);
		}
		return bNegative ? FString(TEXT("-")) + Out : Out;
	}

	inline FCard MakeCard(const FString& DateKey, int32 Seed, int32 Wave, int32 Kills, int32 Level, int32 Materials)
	{
		FCard Card;
		Card.DateKey = DateKey;
		Card.Seed = Seed;
		Card.Wave = FMath::Max(0, Wave);
		Card.Kills = FMath::Max(0, Kills);
		Card.Level = FMath::Max(1, Level);
		Card.Materials = FMath::Max(0, Materials);
		Card.Score = WS2RunModes::DailyScore(Card.Wave, Card.Kills);
		return Card;
	}

	/** Exact line the result panel shows and the copy button places on the clipboard. */
	inline FString Format(const FCard& Card)
	{
		return FString::Printf(TEXT("%s|date=%s|seed=%d|score=%d|wave=%d|kills=%d|level=%d|materials=%d"),
			FormatTag(), *Card.DateKey, Card.Seed, Card.Score, Card.Wave, Card.Kills, Card.Level, Card.Materials);
	}

	/** "Heute: X / Bestwert: Y" as required in the daily result and challenge view. */
	inline FString TodayBestLine(int32 TodayScore, int32 BestScore)
	{
		return FString::Printf(TEXT("Heute: %s / Bestwert: %s"),
			*FormatNumber(FMath::Max(0, TodayScore)), *FormatNumber(FMath::Max(0, BestScore)));
	}

	inline bool ParseDateKey(const FString& DateKey, int32& OutYear, int32& OutMonth, int32& OutDay)
	{
		if (DateKey.Len() != 10 || DateKey[4] != TEXT('-') || DateKey[7] != TEXT('-'))
		{
			return false;
		}
		const auto Digit = [&DateKey](int32 Index)
		{
			return DateKey[Index] >= TEXT('0') && DateKey[Index] <= TEXT('9');
		};
		for (const int32 Index : { 0, 1, 2, 3, 5, 6, 8, 9 })
		{
			if (!Digit(Index))
			{
				return false;
			}
		}
		OutYear = (DateKey[0] - TEXT('0')) * 1000 + (DateKey[1] - TEXT('0')) * 100
			+ (DateKey[2] - TEXT('0')) * 10 + (DateKey[3] - TEXT('0'));
		OutMonth = (DateKey[5] - TEXT('0')) * 10 + (DateKey[6] - TEXT('0'));
		OutDay = (DateKey[8] - TEXT('0')) * 10 + (DateKey[9] - TEXT('0'));
		if (OutYear < 2000 || OutYear > 2100 || OutMonth < 1 || OutMonth > 12 || OutDay < 1)
		{
			return false;
		}
		static const int32 MonthDays[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
		const bool bLeap = (OutYear % 4 == 0 && OutYear % 100 != 0) || OutYear % 400 == 0;
		const int32 MaxDay = MonthDays[OutMonth - 1] + (OutMonth == 2 && bLeap ? 1 : 0);
		return OutDay <= MaxDay;
	}

	inline FString DateKeyFor(const FDateTime& UtcDay)
	{
		return WS2RunModes::DailyDateKey(UtcDay);
	}

	inline bool ParseUnsignedInt(const FString& Raw, int32 MaxValue, int32& OutValue)
	{
		const FString Text = Raw.TrimStartAndEnd();
		if (Text.IsEmpty() || Text.Len() > 10)
		{
			return false;
		}
		int64 Value = 0;
		for (const TCHAR Character : Text)
		{
			if (Character < TEXT('0') || Character > TEXT('9'))
			{
				return false;
			}
			Value = Value * 10 + static_cast<int64>(Character - TEXT('0'));
			if (Value > MaxValue)
			{
				return false;
			}
		}
		OutValue = static_cast<int32>(Value);
		return true;
	}

	struct FParseResult
	{
		bool bOk = false;
		FCard Card;
		FString Error;
	};

	inline FString NormalizeKey(const FString& Raw)
	{
		FString Key = Raw.TrimStartAndEnd().ToLower();
		if (Key == TEXT("datum")) Key = TEXT("date");
		else if (Key == TEXT("punkte")) Key = TEXT("score");
		else if (Key == TEXT("welle")) Key = TEXT("wave");
		else if (Key == TEXT("material")) Key = TEXT("materials");
		return Key;
	}

	inline FParseResult Parse(const FString& Input)
	{
		FParseResult Result;
		FString Clean = Input;
		Clean.TrimStartAndEndInline();
		if (Clean.Len() > 0 && Clean[0] == 0xFEFF)
		{
			Clean = Clean.Mid(1);
		}
		const int32 TagIndex = Clean.Find(FormatTag(), ESearchCase::IgnoreCase);
		if (TagIndex == INDEX_NONE)
		{
			Result.Error = TEXT("Format nicht erkannt (Präfix WS2-DAILY-1 fehlt).");
			return Result;
		}
		int32 Cursor = TagIndex + FCString::Strlen(FormatTag());
		if (Cursor < Clean.Len() && Clean[Cursor] != TEXT('|') && Clean[Cursor] != TEXT('\n') && Clean[Cursor] != TEXT('\r'))
		{
			if (!FChar::IsWhitespace(Clean[Cursor]))
			{
				Result.Error = TEXT("Format nicht erkannt (Zeichen direkt nach WS2-DAILY-1).");
				return Result;
			}
			while (Cursor < Clean.Len() && FChar::IsWhitespace(Clean[Cursor]) && Clean[Cursor] != TEXT('\n') && Clean[Cursor] != TEXT('\r'))
			{
				++Cursor;
			}
			if (Cursor >= Clean.Len() || Clean[Cursor] != TEXT('|'))
			{
				Result.Error = TEXT("Unvollständiger Code: Felder fehlen.");
				return Result;
			}
		}
		FString Rest = Cursor < Clean.Len() && Clean[Cursor] == TEXT('|') ? Clean.Mid(Cursor + 1) : FString();
		int32 NewlineIndex = INDEX_NONE;
		if (Rest.FindChar(TEXT('\n'), NewlineIndex))
		{
			Rest = Rest.Left(NewlineIndex);
		}
		Rest.ReplaceInline(TEXT("\r"), TEXT(""));
		Rest.TrimStartAndEndInline();
		if (Rest.IsEmpty())
		{
			Result.Error = TEXT("Unvollständiger Code: Felder fehlen.");
			return Result;
		}

		TMap<FString, FString> Fields;
		TArray<FString> Parts;
		Rest.ParseIntoArray(Parts, TEXT("|"), false);
		for (const FString& Part : Parts)
		{
			FString Key;
			FString Value;
			if (!Part.Split(TEXT("="), &Key, &Value))
			{
				Result.Error = TEXT("Ungültiger Abschnitt im Code (erwartet Schlüssel=Wert).");
				return Result;
			}
			Key = NormalizeKey(Key);
			Value.TrimStartAndEndInline();
			if (Key.IsEmpty())
			{
				Result.Error = TEXT("Leerer Feldname im Code.");
				return Result;
			}
			if (const FString* Existing = Fields.Find(Key))
			{
				if (!Existing->Equals(Value, ESearchCase::IgnoreCase))
				{
					Result.Error = FString::Printf(TEXT("Feld \"%s\" ist doppelt mit verschiedenem Wert."), *Key);
					return Result;
				}
				continue;
			}
			Fields.Add(Key, Value);
		}

		const auto Missing = [&Result, &Fields](const TCHAR* Key)
		{
			if (!Fields.Contains(Key))
			{
				Result.Error = FString::Printf(TEXT("Feld \"%s\" fehlt."), Key);
				return true;
			}
			return false;
		};
		for (const TCHAR* Key : { TEXT("date"), TEXT("seed"), TEXT("score"), TEXT("wave"), TEXT("kills"), TEXT("level") })
		{
			if (Missing(Key))
			{
				return Result;
			}
		}

		FString DateText = Fields.FindChecked(TEXT("date"));
		DateText.ReplaceInline(TEXT("/"), TEXT("-"));
		int32 Year = 0;
		int32 Month = 0;
		int32 Day = 0;
		if (!ParseDateKey(DateText, Year, Month, Day))
		{
			Result.Error = TEXT("Datum ungültig (erwartet JJJJ-MM-TT).");
			return Result;
		}

		int32 Seed = 0;
		if (!ParseUnsignedInt(Fields.FindChecked(TEXT("seed")), MaxSeed, Seed) || Seed <= 0)
		{
			Result.Error = TEXT("Seed ungültig.");
			return Result;
		}
		const int32 ExpectedSeed = WS2RunModes::DailySeedForDate(FDateTime(Year, Month, Day, 0, 0, 0));
		if (Seed != ExpectedSeed)
		{
			Result.Error = TEXT("Seed passt nicht zum Datum.");
			return Result;
		}

		int32 Wave = 0;
		if (!ParseUnsignedInt(Fields.FindChecked(TEXT("wave")), MaxWave, Wave))
		{
			Result.Error = TEXT("Welle ungültig (0-999).");
			return Result;
		}
		int32 Kills = 0;
		if (!ParseUnsignedInt(Fields.FindChecked(TEXT("kills")), MaxKills, Kills))
		{
			Result.Error = TEXT("Kills ungültig.");
			return Result;
		}
		int32 Level = 0;
		if (!ParseUnsignedInt(Fields.FindChecked(TEXT("level")), MaxLevel, Level) || Level < 1)
		{
			Result.Error = TEXT("Level ungültig (1-999).");
			return Result;
		}
		int32 Materials = 0;
		if (const FString* MaterialsText = Fields.Find(TEXT("materials")))
		{
			if (!ParseUnsignedInt(*MaterialsText, MaxMaterials, Materials))
			{
				Result.Error = TEXT("Material ungültig.");
				return Result;
			}
		}
		int32 Score = 0;
		if (!ParseUnsignedInt(Fields.FindChecked(TEXT("score")), 2000000000, Score))
		{
			Result.Error = TEXT("Punktzahl ungültig.");
			return Result;
		}
		const int32 ExpectedScore = WS2RunModes::DailyScore(Wave, Kills);
		if (Score != ExpectedScore)
		{
			Result.Error = TEXT("Punktzahl passt nicht zu Welle und Kills.");
			return Result;
		}

		Result.Card.DateKey = FString::Printf(TEXT("%04d-%02d-%02d"), Year, Month, Day);
		Result.Card.Seed = Seed;
		Result.Card.Score = Score;
		Result.Card.Wave = Wave;
		Result.Card.Kills = Kills;
		Result.Card.Level = Level;
		Result.Card.Materials = Materials;
		Result.bOk = true;
		return Result;
	}

	/** Human-readable comparison between a friend's card and the own card. */
	inline FString CompareText(const FCard& FriendCard, const FCard& OwnCard)
	{
		if (FriendCard.DateKey != OwnCard.DateKey)
		{
			return FString::Printf(TEXT("Vergleich nicht möglich: Freundescode vom %s, dein Tageslauf vom %s. Tageskarten gelten nur für denselben Tag."),
				*FriendCard.DateKey, *OwnCard.DateKey);
		}
		FString Verdict;
		if (OwnCard.Score > FriendCard.Score)
		{
			Verdict = FString::Printf(TEXT("Du führst um %s Punkte."), *FormatNumber(OwnCard.Score - FriendCard.Score));
		}
		else if (FriendCard.Score > OwnCard.Score)
		{
			Verdict = FString::Printf(TEXT("Freund führt um %s Punkte."), *FormatNumber(FriendCard.Score - OwnCard.Score));
		}
		else
		{
			Verdict = TEXT("Gleichstand.");
		}
		return FString::Printf(TEXT("Vergleich %s: Du %s · Freund %s · %s\nDein Lauf: Welle %d · %d Kills · Level %d · Freund: Welle %d · %d Kills · Level %d"),
			*OwnCard.DateKey, *FormatNumber(OwnCard.Score), *FormatNumber(FriendCard.Score), *Verdict,
			OwnCard.Wave, OwnCard.Kills, OwnCard.Level, FriendCard.Wave, FriendCard.Kills, FriendCard.Level);
	}
}
