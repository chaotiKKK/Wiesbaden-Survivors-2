#pragma once

#include "CoreMinimal.h"
#include "Types/NavigationMetaData.h"
#include "Widgets/Input/SButton.h"

namespace WS2HeroGridNavigation
{
	/** Explicit neighbours remain reachable even when clipped by the scroll box. */
	inline void Configure(const TArray<TSharedPtr<SButton>>& Choices, int32 GridColumnCount,
		const TSharedPtr<SButton>& Confirm)
	{
		if (Choices.IsEmpty() || GridColumnCount <= 0 || !Confirm.IsValid()) { return; }
		const int32 Last = Choices.Num() - 1;
		for (int32 Index = 0; Index <= Last; ++Index)
		{
			if (!Choices[Index].IsValid()) { continue; }
			const TSharedRef<FNavigationMetaData> Navigation = MakeShared<FNavigationMetaData>();
			if (Index % GridColumnCount > 0)
			{
				Navigation->SetNavigationExplicit(EUINavigation::Left, Choices[Index - 1]);
			}
			if (Index % GridColumnCount < GridColumnCount - 1 && Index < Last)
			{
				Navigation->SetNavigationExplicit(EUINavigation::Right, Choices[Index + 1]);
			}
			if (Index >= GridColumnCount)
			{
				Navigation->SetNavigationExplicit(EUINavigation::Up, Choices[Index - GridColumnCount]);
			}
			const bool bHasNextRow = Index / GridColumnCount < Last / GridColumnCount;
			Navigation->SetNavigationExplicit(EUINavigation::Down,
				bHasNextRow ? Choices[FMath::Min(Index + GridColumnCount, Last)] : Confirm);
			Choices[Index]->AddMetadata(Navigation);
		}
		const TSharedRef<FNavigationMetaData> ConfirmNavigation = MakeShared<FNavigationMetaData>();
		ConfirmNavigation->SetNavigationExplicit(EUINavigation::Up, Choices[Last]);
		Confirm->AddMetadata(ConfirmNavigation);
	}
}
