#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Hud.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ShopRankFiveTest, "WS2.UI.Shop.RankFive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ShopRankFiveTest::RunTest(const FString& Parameters)
{
	using namespace WS2HudStyle;
	const FLinearColor Five = ShopRankColor(5);
	for (int32 Rank = 0; Rank <= 4; ++Rank)
	{
		const FLinearColor Other = ShopRankColor(Rank);
		const float Distance = FMath::Abs(Five.R - Other.R) + FMath::Abs(Five.G - Other.G)
			+ FMath::Abs(Five.B - Other.B);
		TestTrue(*FString::Printf(TEXT("rank five has its own color, distinct from rank %d"), Rank), Distance > 0.15f);
	}
	TestTrue(TEXT("rank five color stays readable on the dark shop card"),
		Five.GetLuminance() > 0.35f);

	TestEqual(TEXT("new weapon card shows tier five"),
		WeaponCardKind(4, INDEX_NONE), FString(TEXT("WAFFE · STUFE 5")));
	TestEqual(TEXT("upgrade card shows tier four to five"),
		WeaponCardKind(4, 3), FString(TEXT("AUSBAU · STUFE 4 AUF 5")));
	TestEqual(TEXT("upgrade label has the same width as tier three to four"),
		WeaponCardKind(4, 3).Len(), WeaponCardKind(3, 2).Len());
	TestEqual(TEXT("new weapon label has the same width as tier four"),
		WeaponCardKind(4, INDEX_NONE).Len(), WeaponCardKind(3, INDEX_NONE).Len());
	TestEqual(TEXT("item rarity names remain unchanged"),
		FString(ShopRarityName(4)), FString(TEXT("LEGENDÄR")));
	return true;
}
#endif
