#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Mastery.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MasteryTest, "WS2.Progression.MasteryAndThreat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MasteryTest::RunTest(const FString& Parameters)
{
	using namespace WS2Mastery;
	const FThreatModifiers Normal = ThreatModifiers(0);
	TestEqual(TEXT("Normal keeps enemy values"), Normal.EnemyHp, 1.f);
	TestTrue(TEXT("Hard is stronger"), ThreatModifiers(1).EnemyHp > Normal.EnemyHp);
	TestTrue(TEXT("Nightmare is stronger than hard"), ThreatModifiers(2).EnemyDamage > ThreatModifiers(1).EnemyDamage);
	TestTrue(TEXT("Master gives most xp"), ThreatModifiers(3).XpBonus > ThreatModifiers(2).XpBonus);
	TestEqual(TEXT("Threat option round trip"), ParseThreatOption(ThreatOption(2)), 2);
	TestEqual(TEXT("German threat name parses"), ParseThreatOption(TEXT("Albtraum")), 2);
	TestEqual(TEXT("Numeric threat parses"), ParseThreatOption(TEXT("3")), 3);
	TestEqual(TEXT("Unknown falls back to normal"), ParseThreatOption(TEXT("x")), 0);

	TestEqual(TEXT("Level starts at 1"), MasteryLevelForXp(0), 1);
	TestEqual(TEXT("450 XP stays level 1"), MasteryLevelForXp(450), 1);
	TestEqual(TEXT("500 XP reaches level 2"), MasteryLevelForXp(500), 2);
	TestEqual(TEXT("XP into level resets"), MasteryXpIntoLevel(620), 120);
	TestEqual(TEXT("Level 1 title"), FString(MasteryTitle(1)), FString(TEXT("Neuling")));
	TestEqual(TEXT("Level 3 title"), FString(MasteryTitle(3)), FString(TEXT("Kämpfer")));
	TestEqual(TEXT("Level 6 title"), FString(MasteryTitle(6)), FString(TEXT("Veteran")));
	TestEqual(TEXT("Level 12 title"), FString(MasteryTitle(12)), FString(TEXT("Meister")));
	TestEqual(TEXT("Level 18 title"), FString(MasteryTitle(18)), FString(TEXT("Legende")));
	TestEqual(TEXT("Mastery level caps"), MasteryLevelForXp(999999), MaxMasteryLevel);

	TestEqual(TEXT("Normal clear gives bronze"), MedalForClear(0), 1);
	TestEqual(TEXT("Nightmare clear gives gold"), MedalForClear(2), 3);
	TestEqual(TEXT("Medal name gold"), FString(MedalName(3)), FString(TEXT("Gold")));
	TMap<FString, int32> Medals;
	Medals.Add(TEXT("kurpark"), 3);
	Medals.Add(TEXT("innenstadt"), 1);
	TestEqual(TEXT("Medals add up"), TotalMedals(Medals), 4);
	TestEqual(TEXT("No medals unlock normal only"), UnlockedThreatTier(0), 0);
	TestEqual(TEXT("One medal unlocks hard"), UnlockedThreatTier(1), 1);
	TestEqual(TEXT("Three medals unlock nightmare"), UnlockedThreatTier(3), 2);
	TestEqual(TEXT("Five medals unlock master"), UnlockedThreatTier(5), 3);

	TestEqual(TEXT("Defeat gives only kill xp"), XpGainForRun(40, false, 2), 40);
	TestEqual(TEXT("Hard victory bonus"), XpGainForRun(40, true, 1), 40 + 150);
	TestEqual(TEXT("Master victory bonus"), XpGainForRun(40, true, 3), 40 + 250);
	const FString Summary = FormatHeroMastery(TEXT("Leonidas"), 620);
	TestTrue(TEXT("Mastery summary shows level and title"), Summary.Contains(TEXT("Meisterschaft 2 (Neuling)")) && Summary.Contains(TEXT("120/500 XP")));
	return true;
}
#endif
