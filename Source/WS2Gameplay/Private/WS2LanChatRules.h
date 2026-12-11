#pragma once

#include "CoreMinimal.h"

namespace WS2LanChat
{
	inline constexpr int32 MaxTextLength = 160;
	inline constexpr double SendInterval = 0.45;
	/** Bounded memory: 64 lines with at most 160 characters each. */
	inline constexpr int32 HistoryLimit = 64;
	/** Player names are cut to this length before they are shown. */
	inline constexpr int32 MaxSenderLength = 24;

	struct FLine
	{
		FString Sender;
		FString Text;
		/** Local clock at arrival, "HH:MM". Empty when unknown. */
		FString Time;
	};

	inline FString CleanText(const FString& Input, int32 Limit = MaxTextLength)
	{
		FString Text;
		Text.Reserve(FMath::Min(Input.Len(), Limit));
		bool bNeedsSpace = false;
		for (int32 Index = 0; Index < Input.Len(); ++Index)
		{
			const TCHAR Char = Input[Index];
			if (FChar::IsWhitespace(Char) || Char == 0x2028 || Char == 0x2029)
			{
				bNeedsSpace = !Text.IsEmpty();
				continue;
			}
			if (FChar::IsControl(Char) || Char == 0x061C || Char == 0x200B || Char == 0x200E || Char == 0x200F
				|| (Char >= 0x202A && Char <= 0x202E) || (Char >= 0x2060 && Char <= 0x206F) || Char == 0xFEFF)
			{
				continue;
			}
			const bool bLead = Char >= 0xD800 && Char <= 0xDBFF;
			if ((Char >= 0xDC00 && Char <= 0xDFFF) || (bLead && (Index + 1 == Input.Len()
				|| Input[Index + 1] < 0xDC00 || Input[Index + 1] > 0xDFFF)))
			{
				continue;
			}
			if (Text.Len() + (bNeedsSpace ? 1 : 0) + (bLead ? 2 : 1) > Limit)
			{
				break;
			}
			if (bNeedsSpace)
			{
				Text.AppendChar(TEXT(' '));
				bNeedsSpace = false;
			}
			Text.AppendChar(Char);
			if (bLead)
			{
				Text.AppendChar(Input[++Index]);
			}
		}
		return Text;
	}

	inline bool MaySend(double Now, double LastSent)
	{
		return LastSent < 0.0 || Now >= LastSent + SendInterval;
	}

	/** Appends one line and keeps the newest HistoryLimit entries. */
	inline void Append(TArray<FLine>& History, const FString& Sender, const FString& Text, const FString& Time,
		int32 Limit = HistoryLimit)
	{
		if (Text.IsEmpty() || Limit <= 0)
		{
			return;
		}
		const int32 Excess = History.Num() - Limit + 1;
		if (Excess > 0)
		{
			History.RemoveAt(0, Excess, EAllowShrinking::No);
		}
		FLine& Line = History.AddDefaulted_GetRef();
		Line.Sender = Sender.IsEmpty() ? FString(TEXT("Spieler")) : Sender;
		Line.Text = Text;
		Line.Time = Time;
	}

	/** One readable line: "[12:31] Name: text". */
	inline FString FormatLine(const FLine& Line)
	{
		const FString Who = Line.Sender.IsEmpty() ? FString(TEXT("Spieler")) : Line.Sender;
		return Line.Time.IsEmpty()
			? FString::Printf(TEXT("%s: %s"), *Who, *Line.Text)
			: FString::Printf(TEXT("[%s] %s: %s"), *Line.Time, *Who, *Line.Text);
	}

	/** True when a client has fewer lines than the authority and needs a sync. */
	inline bool NeedsHistorySync(int32 ClientLineCount, int32 ServerLineCount)
	{
		return ClientLineCount < ServerLineCount;
	}

	/** Caps a late-join snapshot to the bounded history limit. */
	inline int32 LateJoinHistoryLimit(int32 ServerLineCount)
	{
		return FMath::Min(ServerLineCount, HistoryLimit);
	}

	inline FString FormatHistory(const TArray<FLine>& History)
	{
		TArray<FString> Lines;
		Lines.Reserve(History.Num());
		for (const FLine& Line : History)
		{
			Lines.Add(FormatLine(Line));
		}
		return FString::Join(Lines, TEXT("\n"));
	}
}
