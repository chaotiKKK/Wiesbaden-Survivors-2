#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Data.h"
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

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("weapon data loaded"), Db.EnsureLoaded())) return false;
	const WS2::FWeaponDef* Giftblick = Db.FindWeapon(TEXT("giftblick"));
	const WS2::FWeaponDef* Shotgun = Db.FindWeapon(TEXT("shotgun"));
	if (!TestNotNull(TEXT("Giftblick catalog entry"), Giftblick)
		|| !TestNotNull(TEXT("Schrotflinte catalog entry"), Shotgun)) return false;
	TestEqual(TEXT("hero-bound secondary card is labelled ZWEITWAFFE"),
		WeaponOfferKind(*Giftblick, 0, INDEX_NONE, false), FString(TEXT("ZWEITWAFFE · STUFE 1")));
	TestEqual(TEXT("secondary upgrade keeps the AUSBAU label"),
		WeaponOfferKind(*Giftblick, 3, 2, false), FString(TEXT("AUSBAU · STUFE 3 AUF 4")));
	const FString SecondaryEffect = WeaponOfferEffect(*Giftblick, 4, INDEX_NONE);
	TestTrue(TEXT("secondary card shows damage, cooldown and poison effect"),
		SecondaryEffect.Contains(TEXT("Zweitwaffe: Schaden 23"))
		&& SecondaryEffect.Contains(TEXT("Takt 2,60 s"))
		&& SecondaryEffect.Contains(TEXT("Wirkung: Strahl"))
		&& SecondaryEffect.Contains(TEXT("Gift 14/s für 3 s")));
	const FString UpgradeEffect = WeaponOfferEffect(*Giftblick, 4, 3);
	TestTrue(TEXT("secondary upgrade compares damage and cooldown with the owned tier"),
		UpgradeEffect.Contains(TEXT("Schaden 19 → 23"))
		&& UpgradeEffect.Contains(TEXT("Takt 2,60 → 2,60 s")));
	TestEqual(TEXT("regular weapon card keeps the WAFFE label"),
		WeaponOfferKind(*Shotgun, 0, INDEX_NONE, false), FString(TEXT("WAFFE · STUFE 1")));
	TestEqual(TEXT("secondary HUD text shows readiness"),
		SecondaryWeaponStateText(TEXT("Giftblick"), 0.f, true), FString(TEXT("Giftblick · Bereit")));
	TestEqual(TEXT("secondary HUD text rounds the remaining cooldown up"),
		SecondaryWeaponStateText(TEXT("Giftblick"), 1.21f, false), FString(TEXT("Giftblick · 1,3 s")));
	TestTrue(TEXT("secondary HUD bar charges with remaining cooldown"),
		FMath::IsNearlyEqual(SecondaryWeaponCharge(1.6f, 3.2f, false), 0.5f, 0.001f)
		&& FMath::IsNearlyEqual(SecondaryWeaponCharge(0.4f, 3.2f, true), 1.f, 0.001f));
	return true;
}
#endif
