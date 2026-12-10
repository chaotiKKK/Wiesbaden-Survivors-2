#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "WS2Crowd.h"
#include "WS2WaveCadence.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2VolleyScalingTest, "WS2.Combat.WaveEntry.VolleyScaling",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2VolleyScalingTest::RunTest(const FString& Parameters)
{
	using WS2::WaveCadence::EnemyDamageScale;
	using WS2::WaveCadence::VolleyDamage;

	// A flat volley keeps its authored base at scale 1.
	TestTrue(TEXT("Scale 1 keeps the bolt at 6"),
		FMath::IsNearlyEqual(VolleyDamage(6.f, 1.f), 6.f, 0.001f));
	TestTrue(TEXT("Scale 1 keeps the siren burst at 14"),
		FMath::IsNearlyEqual(VolleyDamage(14.f, 1.f), 14.f, 0.001f));

	// It follows the same ramp as contact damage afterwards.
	const float Wave10 = EnemyDamageScale(10, 1);
	TestTrue(TEXT("A wave 20 bolt grows beyond its flat base"),
		VolleyDamage(6.f, EnemyDamageScale(20, 1)) > 6.f);
	TestTrue(TEXT("A wave 10 siren shot grows with the wave"),
		VolleyDamage(14.f, Wave10) > 14.f);
	TestTrue(TEXT("The party ramp also lifts volleys"),
		VolleyDamage(14.f, EnemyDamageScale(10, 4)) > VolleyDamage(14.f, Wave10));

	// A single late burst shot must stay readable, not an unavoidable one-shot
	// against the 128 HP starter pool from Docs/Balance-Wellen-1-3.md.
	TestTrue(TEXT("No single late burst shot reaches a quarter of the starter pool"),
		VolleyDamage(14.f, EnemyDamageScale(20, 1)) <= 128.f * 0.25f);

	// Guard rails.
	TestTrue(TEXT("Zero flat damage stays zero"), VolleyDamage(0.f, 2.f) == 0.f);
	TestTrue(TEXT("Negative flat damage never heals"), VolleyDamage(-5.f, 2.f) == 0.f);
	TestTrue(TEXT("A missing scale never heals"), VolleyDamage(6.f, -1.f) == 0.f);

	// Armor floor: the measured zero of a 2-damage tier against 7 armor.
	TestTrue(TEXT("A low tier keeps 15 percent of its hit against tank armor"),
		FMath::IsNearlyEqual(AWS2Crowd::MitigateEnemyDamage(2.f, 7.f, 0.f), 0.3f, 0.001f));
	TestTrue(TEXT("The floor leaves the measured 6-vs-12 result unchanged"),
		FMath::IsNearlyEqual(AWS2Crowd::MitigateEnemyDamage(6.f, 12.f, 0.f), 2.4f, 0.001f));
	TestTrue(TEXT("Zero damage stays zero against armor"),
		FMath::IsNearlyEqual(AWS2Crowd::MitigateEnemyDamage(0.f, 12.f, 0.f), 0.f, 0.001f));
	return true;
}
#endif
