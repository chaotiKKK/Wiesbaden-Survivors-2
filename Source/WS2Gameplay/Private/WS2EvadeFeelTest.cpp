#include "WS2EvadeFeel.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2EvadeFeelTest, "WS2.Combat.Evade.PerfectWindow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2EvadeFeelTest::RunTest(const FString& Parameters)
{
	using namespace WS2EvadeFeel;

	const float Window = InvulnerabilitySeconds();
	TestTrue(TEXT("The dodge has a readable invulnerability window"), Window >= 0.10f);
	TestTrue(TEXT("The dodge does not stay invulnerable after it moves"), Window < 0.18f);
	TestTrue(TEXT("A perfect dodge lasts long enough to fire back"), AdrenalineSeconds() >= 1.5f);
	TestTrue(TEXT("The surge ends before it becomes a permanent buff"), AdrenalineSeconds() <= 3.0f);
	TestTrue(TEXT("The surge is strong enough to feel"), AdrenalineAttackSpeedPct() >= 10.f);
	TestTrue(TEXT("The surge cannot replace a damage build"), AdrenalineAttackSpeedPct() <= 40.f);

	TestTrue(TEXT("The first dodge frame is invulnerable"), IsInvulnerable(10.0, 10.0));
	TestTrue(TEXT("The last counted frame stays inside the window"), IsInvulnerable(10.0, 10.0 + Window - 0.001));
	TestFalse(TEXT("The window closes exactly at its end"), IsInvulnerable(10.0, 10.0 + Window));
	TestFalse(TEXT("A dodge cannot be used before it starts"), IsInvulnerable(10.0, 9.99));
	TestFalse(TEXT("A missing dodge is not invulnerable"), IsInvulnerable(-1.0, 0.0));

	TestTrue(TEXT("The surge runs after the dodge"), HasAdrenaline(12.0, 11.9));
	TestFalse(TEXT("The surge ends exactly at its end"), HasAdrenaline(12.0, 12.0));
	TestFalse(TEXT("A cleared surge is inactive"), HasAdrenaline(0.0, 0.0));
	TestEqual(TEXT("The remaining time counts down"), RemainingSeconds(12.0, 10.25), 1.75f);
	TestEqual(TEXT("The remaining time never goes negative"), RemainingSeconds(12.0, 13.0), 0.f);
	TestTrue(TEXT("A perfect dodge slows the world briefly"), SlowMoSeconds() > 0.f && SlowMoScale() > 0.f && SlowMoScale() < 1.f);
	TestEqual(TEXT("A perfect dodge refunds 20 percent of the evade cooldown"), CooldownRefundPct(), 20.f);
	TestTrue(TEXT("A perfect dodge leaves a visible ring cue"), RingRadius() > 0.f && RingCueSeconds() > 0.f);
	return true;
}
#endif
