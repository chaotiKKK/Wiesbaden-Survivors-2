#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2HeroGridNavigation.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2HeroGridNavigationTest, "WS2.UI.HeroGrid.ControllerNavigation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2HeroGridNavigationTest::RunTest(const FString& Parameters)
{
	TArray<TSharedPtr<SButton>> Choices;
	for (int32 Index = 0; Index < 8; ++Index) { Choices.Add(SNew(SButton)); }
	const TSharedPtr<SButton> Confirm = SNew(SButton);
	WS2HeroGridNavigation::Configure(Choices, 3, Confirm);
	const auto Target = [&Choices](int32 Index, EUINavigation Direction) -> const SWidget*
	{
		const TSharedPtr<FNavigationMetaData> Navigation = Choices[Index]->GetMetaData<FNavigationMetaData>();
		return Navigation.IsValid() ? Navigation->GetFocusRecipient(Direction).Pin().Get() : nullptr;
	};
	TestTrue(TEXT("right reaches adjacent character"), Target(0, EUINavigation::Right) == Choices[1].Get());
	TestTrue(TEXT("down reaches the next row"), Target(1, EUINavigation::Down) == Choices[4].Get());
	TestTrue(TEXT("incomplete final row selects a real card"), Target(5, EUINavigation::Down) == Choices[7].Get());
	TestTrue(TEXT("last row reaches confirmation"), Target(7, EUINavigation::Down) == Confirm.Get());
	TestTrue(TEXT("up returns to previous row"), Target(7, EUINavigation::Up) == Choices[4].Get());
	const TSharedPtr<FNavigationMetaData> ConfirmNavigation = Confirm->GetMetaData<FNavigationMetaData>();
	TestTrue(TEXT("confirmation can return to character grid"), ConfirmNavigation.IsValid()
		&& ConfirmNavigation->GetFocusRecipient(EUINavigation::Up).Pin().Get() == Choices[7].Get());
	return true;
}
#endif
