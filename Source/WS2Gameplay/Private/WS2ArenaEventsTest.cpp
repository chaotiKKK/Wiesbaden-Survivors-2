#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2ArenaEvents.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ArenaEventsTest, "WS2.Wave.ArenaEvents",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ArenaEventsTest::RunTest(const FString& Parameters)
{
	using namespace WS2ArenaEvents;
	TestTrue(TEXT("Wave 1 has no event"), EventForWave(1, 12345, TEXT("kurpark")) == EWaveEvent::None);
	TestTrue(TEXT("Wave 3 (boss slot) has no event"), EventForWave(3, 12345, TEXT("kurpark")) == EWaveEvent::None);
	bool bSawEvent = false;
	for (int32 Wave = 2; Wave <= 18; Wave += 2)
	{
		const EWaveEvent Event = EventForWave(Wave, 12345, TEXT("kurpark"));
		TestTrue(TEXT("Even waves carry one of the four events"), Event >= EWaveEvent::EliteAlarm && Event <= EWaveEvent::Blutmond);
		TestTrue(TEXT("Event is deterministic"), EventForWave(Wave, 12345, TEXT("kurpark")) == Event);
		TestTrue(TEXT("Event summary is not empty"), !EventSummary(Event).IsEmpty());
		bSawEvent = true;
	}
	TestTrue(TEXT("Events exist"), bSawEvent);

	const FEventModifiers Elite = EventModifiers(EWaveEvent::EliteAlarm);
	TestTrue(TEXT("Elite alarm adds a pack"), Elite.bElitePack);
	TestEqual(TEXT("Gold rush doubles materials"), EventModifiers(EWaveEvent::Goldrausch).MaterialMul, 2.f);
	TestTrue(TEXT("Storm speeds enemies up"), EventModifiers(EWaveEvent::Sturm).EnemySpeedMul > 1.1f);
	const FEventModifiers Blood = EventModifiers(EWaveEvent::Blutmond);
	TestTrue(TEXT("Blood moon raises damage and xp"), Blood.EnemyDamageMul > 1.f && Blood.XpMul > 1.f);
	TestEqual(TEXT("No event keeps values"), EventModifiers(EWaveEvent::None).EnemyDamageMul, 1.f);

	TestTrue(TEXT("Elite alarm forces elite pattern"), PatternForWave(4, 7, TEXT("labor"), EWaveEvent::EliteAlarm) == EWavePattern::Elite);
	TestTrue(TEXT("Pattern is deterministic"), PatternForWave(6, 7, TEXT("labor"), EWaveEvent::None) == PatternForWave(6, 7, TEXT("labor"), EWaveEvent::None));
	TestTrue(TEXT("Swarm pattern boosts swarm enemies"), PatternWeightMultiplier(EWavePattern::Swarm, TEXT("runner")) > 2.f);
	TestTrue(TEXT("Ranged pattern boosts shooters"), PatternWeightMultiplier(EWavePattern::Ranged, TEXT("shooter")) > 2.f);
	TestTrue(TEXT("Heavy pattern boosts tanks"), PatternWeightMultiplier(EWavePattern::Heavy, TEXT("tank")) > 2.f);
	TestTrue(TEXT("Elite pattern boosts elites"), PatternWeightMultiplier(EWavePattern::Elite, TEXT("juggernaut")) > 2.f);
	TestEqual(TEXT("Mixed keeps base weights"), PatternWeightMultiplier(EWavePattern::Mixed, TEXT("runner")), 1.f);
	TestTrue(TEXT("Off-pattern enemies stay available"), PatternWeightMultiplier(EWavePattern::Ranged, TEXT("tank")) >= 0.7f);

	TArray<FString> Pack;
	ElitePackIds(Pack);
	TestTrue(TEXT("Elite pack has three enemies"), Pack.Num() == 3);
	TestTrue(TEXT("Elite pack contains an elite"), Pack.Contains(TEXT("elite")));

	float Hp = 1.f, Dmg = 1.f, Spd = 1.f;
	ApplyEliteAffix(0, Hp, Dmg, Spd);
	TestTrue(TEXT("Robust raises only health"), Hp > 1.4f && Dmg == 1.f && Spd == 1.f);
	Hp = Dmg = Spd = 1.f;
	ApplyEliteAffix(1, Hp, Dmg, Spd);
	TestTrue(TEXT("Flink raises speed and damage"), Spd > 1.2f && Dmg > 1.f && Hp == 1.f);
	Hp = Dmg = Spd = 1.f;
	ApplyEliteAffix(2, Hp, Dmg, Spd);
	TestTrue(TEXT("Brutal raises only damage"), Dmg > 1.3f && Hp == 1.f && Spd == 1.f);
	TestEqual(TEXT("Affix is deterministic"), EliteAffixFor(7, 3), EliteAffixFor(7, 3));
	TestTrue(TEXT("Elite class covers all elite models"),
		IsEliteClass(TEXT("elite")) && IsEliteClass(TEXT("juggernaut")) && IsEliteClass(TEXT("mirror"))
		&& IsEliteClass(TEXT("vampire")) && !IsEliteClass(TEXT("runner")));
	return true;
}
#endif
