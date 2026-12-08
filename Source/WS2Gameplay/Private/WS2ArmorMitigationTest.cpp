#include "Misc/AutomationTest.h"
#include "WS2Crowd.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ArmorMitigationTest, "WS2.Combat.Armor.Mitigation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ArmorMitigationTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("A 6-damage starter hit deals 2.4 against 12 armor"), FMath::IsNearlyEqual(AWS2Crowd::MitigateEnemyDamage(6.f, 12.f, 0.f), 2.4f, 0.001f));
	TestTrue(TEXT("Unarmored hits keep their full damage"), FMath::IsNearlyEqual(AWS2Crowd::MitigateEnemyDamage(6.f, 0.f, 0.f), 6.f, 0.001f));
	TestTrue(TEXT("Half armor pierce halves the armor contribution"), FMath::IsNearlyEqual(AWS2Crowd::MitigateEnemyDamage(6.f, 12.f, 0.5f), 4.2f, 0.001f));
	TestTrue(TEXT("Armor pierce is capped at ninety percent"), FMath::IsNearlyEqual(AWS2Crowd::MitigateEnemyDamage(6.f, 12.f, 1.f), 5.64f, 0.001f));
	TestTrue(TEXT("Zero damage stays zero"), FMath::IsNearlyEqual(AWS2Crowd::MitigateEnemyDamage(0.f, 12.f, 0.f), 0.f, 0.001f));
	return true;
}
#endif
