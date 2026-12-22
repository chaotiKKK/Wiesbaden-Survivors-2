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

	TestTrue(TEXT("Opening waves 2-3 and odd waves from 7 carry patterns"),
		IsPatternWave(2) && IsPatternWave(3) && IsPatternWave(7) && IsPatternWave(9) && IsPatternWave(19)
		&& !IsPatternWave(1) && !IsPatternWave(4) && !IsPatternWave(5) && !IsPatternWave(6)
		&& !IsPatternWave(8) && !IsPatternWave(20));
	TestTrue(TEXT("Only waves 2-3 are opening pattern waves"),
		IsOpeningPatternWave(2) && IsOpeningPatternWave(3)
		&& !IsOpeningPatternWave(1) && !IsOpeningPatternWave(4) && !IsOpeningPatternWave(7));
	TestTrue(TEXT("Pattern is deterministic"), PatternForWave(7, 7, TEXT("labor")) == PatternForWave(7, 7, TEXT("labor")));
	const uint32 NoEliteMask = PatternClassMaskAll & ~PatternClassBit(EWavePattern::Elite);
	TestTrue(TEXT("No available class resolves to the untouched mixed wave"),
		PatternForWave(7, 7, TEXT("labor"), 0u) == EWavePattern::Mixed);
	TestTrue(TEXT("Swarm pattern class covers runners"), IsPatternClassEnemy(EWavePattern::Swarm, TEXT("runner")));
	TestTrue(TEXT("Ranged pattern class covers shooters"), IsPatternClassEnemy(EWavePattern::Ranged, TEXT("shooter")));
	TestTrue(TEXT("Ranged pattern class excludes the support weaver"),
		!IsPatternClassEnemy(EWavePattern::Ranged, TEXT("weaver")) && !IsRangedEnemy(TEXT("weaver")));
	const TCHAR* RangedIds[] = { TEXT("shooter"), TEXT("spitter"), TEXT("mortar"), TEXT("sentinel"),
		TEXT("siren"), TEXT("bomber"), TEXT("spinner") };
	for (const TCHAR* Id : RangedIds)
	{
		TestTrue(FString::Printf(TEXT("Ranged predicate covers %s"), Id), IsRangedEnemy(Id) && !IsSupportEnemy(Id));
	}
	const TCHAR* SupportIds[] = { TEXT("healer"), TEXT("shielder"), TEXT("summoner"), TEXT("weaver") };
	for (const TCHAR* Id : SupportIds)
	{
		TestTrue(FString::Printf(TEXT("Support predicate covers %s"), Id), IsSupportEnemy(Id) && !IsRangedEnemy(Id));
	}
	TestTrue(TEXT("Ranged predicate excludes support and melee enemies"),
		!IsRangedEnemy(TEXT("weaver")) && !IsRangedEnemy(TEXT("runner")) && !IsRangedEnemy(TEXT("tank")));
	TestTrue(TEXT("Support predicate excludes ranged and melee enemies"),
		!IsSupportEnemy(TEXT("shooter")) && !IsSupportEnemy(TEXT("runner")) && !IsSupportEnemy(TEXT("tank")));
	TestTrue(TEXT("Heavy pattern class covers tanks"), IsPatternClassEnemy(EWavePattern::Heavy, TEXT("tank")));
	TestTrue(TEXT("Elite pattern class covers juggernauts"), IsPatternClassEnemy(EWavePattern::Elite, TEXT("juggernaut")));
	TestEqual(TEXT("Mixed has no pattern class share"), PatternClassSharePermille(EWavePattern::Mixed), 0);
	TestEqual(TEXT("Swarm target is 840 per mille"), PatternClassSharePermille(EWavePattern::Swarm), 840);
	TestEqual(TEXT("Ranged target is 520 per mille"), PatternClassSharePermille(EWavePattern::Ranged), 520);
	TestEqual(TEXT("Heavy target is 400 per mille"), PatternClassSharePermille(EWavePattern::Heavy), 400);
	TestEqual(TEXT("Elite target is 200 per mille"), PatternClassSharePermille(EWavePattern::Elite), 200);
	TestEqual(TEXT("Opening W2 Heavy is calibrated to 410 per mille"),
		PatternSharePermilleForWave(EWavePattern::Heavy, 2), 410);
	TestEqual(TEXT("Regular Heavy waves keep 400 per mille"),
		PatternSharePermilleForWave(EWavePattern::Heavy, 9), 400);
	TestEqual(TEXT("Opening W3 Ranged is calibrated to 518 per mille"),
		PatternSharePermilleForWave(EWavePattern::Ranged, 3), 518);
	TestEqual(TEXT("Regular Ranged waves keep 520 per mille"),
		PatternSharePermilleForWave(EWavePattern::Ranged, 9), 520);
	TestTrue(TEXT("Pattern summaries name the announced pattern"),
		PatternSummary(EWavePattern::Swarm).Contains(TEXT("SCHWARM"))
		&& PatternSummary(EWavePattern::Ranged).Contains(TEXT("FERNKAMPF"))
		&& PatternSummary(EWavePattern::Heavy).Contains(TEXT("PANZER"))
		&& PatternSummary(EWavePattern::Elite).Contains(TEXT("ELITE")));
	TestTrue(TEXT("Mixed summary stays the mixed placeholder"),
		PatternSummary(EWavePattern::Mixed).Contains(TEXT("Gemischte Welle")));
	TestTrue(TEXT("Availability helper honors class bits"),
		IsPatternAvailable(EWavePattern::Ranged, PatternClassBit(EWavePattern::Ranged))
		&& !IsPatternAvailable(EWavePattern::Mixed, PatternClassMaskAll)
		&& !IsPatternAvailable(EWavePattern::Elite, NoEliteMask));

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
