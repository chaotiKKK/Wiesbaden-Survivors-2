#pragma once

#include "CoreMinimal.h"

namespace WS2LanChat
{
	inline constexpr int32 MaxTextLength = 160;
	inline constexpr double SendInterval = 0.45;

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
}
