#pragma once

#include "CoreMinimal.h"
#include "Types/NavigationMetaData.h"
#include "Widgets/Input/SButton.h"

namespace WS2HeroGridNavigation
{
	/** Explicit neighbours remain reachable even when clipped by the scroll box. */
	inline void Configure(const TArray<TSharedPtr<SButton>>& Choices, int32 Columns,
		const TSharedPtr<SButton>& Confirm)
	{
		if (Choices.IsEmpty() || Columns <= 0 || !Confirm.IsValid()) { return; }
		const int32 Last = Choices.Num() - 1;
		for (int32 Index = 0; Index <= Last; ++Index)
		{
			if (!Choices[Index].IsValid()) { continue; }
			const TSharedRef<FNavigationMetaData> Navigation = MakeShared<FNavigationMetaData>();
			if (Index % Columns > 0)
			{
				Navigation->SetNavigationExplicit(EUINavigation::Left, Choices[Index - 1]);
			}
			if (Index % Columns < Columns - 1 && Index < Last)
			{
				Navigation->SetNavigationExplicit(EUINavigation::Right, Choices[Index + 1]);
			}
			if (Index >= Columns)
			{
				Navigation->SetNavigationExplicit(EUINavigation::Up, Choices[Index - Columns]);
			}
			const bool bHasNextRow = Index / Columns < Last / Columns;
			Navigation->SetNavigationExplicit(EUINavigation::Down,
				bHasNextRow ? Choices[FMath::Min(Index + Columns, Last)] : Confirm);
			Choices[Index]->AddMetadata(Navigation);
		}
		const TSharedRef<FNavigationMetaData> ConfirmNavigation = MakeShared<FNavigationMetaData>();
		ConfirmNavigation->SetNavigationExplicit(EUINavigation::Up, Choices[Last]);
		Confirm->AddMetadata(ConfirmNavigation);
	}
}
