#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2CombatDepth.h"
#include "WS2Data.h"
#include "WS2StatusGlyphs.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CombatBrescheTest, "WS2.Combat.Bresche.BreakAndShatter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CombatBrescheTest::RunTest(const FString& Parameters)
{
	using namespace WS2CombatDepth;
	const float Runner = BrescheThreshold(24.f, false, false);
	TestTrue(TEXT("runner threshold uses 32 percent of max hp"), FMath::IsNearlyEqual(Runner, 7.68f, 0.01f));
	TestTrue(TEXT("tiny target threshold uses the floor of six"), FMath::IsNearlyEqual(BrescheThreshold(8.f, false, false), 6.f, 0.01f));
	const float Tank = BrescheThreshold(200.f, false, false);
	const float Elite = BrescheThreshold(200.f, true, false);
	const float Boss = BrescheThreshold(200.f, true, true);
	TestTrue(TEXT("elite needs more pressure than a normal target"), Elite > Tank);
	TestTrue(TEXT("boss needs more pressure than an elite"), Boss > Elite);
	TestTrue(TEXT("capped boss threshold is 528"), FMath::IsNearlyEqual(BrescheThreshold(10000.f, true, true), 528.f, 0.01f));
	TestTrue(TEXT("crit adds more pressure than a normal hit"), PressureForHit(20.f, true) > PressureForHit(20.f, false));
	TestTrue(TEXT("damage multiplier is one while guard holds"), FMath::IsNearlyEqual(DamageMultiplierFor(false), 1.f));
	TestTrue(TEXT("brittle raises damage by thirty percent"), FMath::IsNearlyEqual(DamageMultiplierFor(true), 1.30f));

	FBrescheState State;
	InitBresche(State, 40.f);
	TestTrue(TEXT("threshold is stored"), FMath::IsNearlyEqual(State.Threshold, 40.f));
	TestFalse(TEXT("an empty guard is not brittle"), State.IsBrittle());
	TestFalse(TEXT("first normal hit does not break"), AddPressure(State, 20.f, false));
	TestTrue(TEXT("half pressure is tracked"), FMath::IsNearlyEqual(State.Pressure, 20.f, 1e-4f));
	TestTrue(TEXT("second hit breaks the guard"), AddPressure(State, 20.f, false));
	TestTrue(TEXT("broken guard is brittle"), State.IsBrittle());
	TestTrue(TEXT("brittle window lasts four seconds"), FMath::IsNearlyEqual(State.BrittleTime, 4.f));
	TestTrue(TEXT("pressure resets on break"), FMath::IsNearlyEqual(State.Pressure, 0.f));
	TestFalse(TEXT("hits during brittle add no pressure"), AddPressure(State, 50.f, true));
	TestTrue(TEXT("tick reports the end of the brittle window"), TickBresche(State, 4.f));
	TestFalse(TEXT("guard is no longer brittle"), State.IsBrittle());
	TestTrue(TEXT("rebreak lockout is armed"), FMath::IsNearlyEqual(State.Lockout, RebreakLockoutSeconds));
	TestFalse(TEXT("hits during lockout do not build pressure"), AddPressure(State, 100.f, true));
	TickBresche(State, RebreakLockoutSeconds);
	TestTrue(TEXT("lockout expired after two seconds"), State.Lockout <= 0.f);
	TestFalse(TEXT("pressure builds again after lockout"), AddPressure(State, 15.f, false));
	TestTrue(TEXT("held pressure fits"), FMath::IsNearlyEqual(State.Pressure, 15.f));

	// Decay: no pressure loss inside the grace window, then 50 % of threshold per second.
	InitBresche(State, 40.f);
	TestFalse(TEXT("opening hit is stored"), AddPressure(State, 30.f, false));
	TickBresche(State, 2.4f);
	TestTrue(TEXT("pressure holds inside the grace window"), FMath::IsNearlyEqual(State.Pressure, 30.f, 0.01f));
	TickBresche(State, 0.6f);
	TestTrue(TEXT("pressure decays after the grace window"), State.Pressure < 30.f && State.Pressure > 0.f);

	// Crit pressure: 20 * 1.2 = 24, so a 16 follow-up breaks a 40 threshold.
	InitBresche(State, 40.f);
	TestFalse(TEXT("crit build-up alone does not break"), AddPressure(State, 20.f, true));
	TestTrue(TEXT("crit plus follow-up breaks earlier"), AddPressure(State, 16.f, false));

	// Shatter splash: 35 % of the neighbour threshold (14 of 40) per brittle kill.
	InitBresche(State, 40.f);
	TestFalse(TEXT("opening hit before a shatter"), AddPressure(State, 20.f, false));
	TestFalse(TEXT("one splash from 20 pressure does not break"), AddShatterPressure(State));
	TestTrue(TEXT("pressure includes the splash share"), FMath::IsNearlyEqual(State.Pressure, 20.f + 40.f * ShatterPressureShare, 0.01f));
	TestTrue(TEXT("second splash breaks"), AddShatterPressure(State));
	TestTrue(TEXT("splashed neighbour turns brittle"), State.IsBrittle());

	FBrescheState Empty;
	TestFalse(TEXT("a target without threshold ignores pressure"), AddPressure(Empty, 100.f, true));
	TestFalse(TEXT("zero damage adds no pressure"), AddPressure(State, 0.f, true));

	// Visible pressure fill: fraction, snapshot byte and short gain pulse.
	FBrescheState Display;
	InitBresche(Display, 40.f);
	TestTrue(TEXT("empty guard shows no pressure fill"), FMath::IsNearlyEqual(PressureFraction(Display), 0.f, 1e-5f));
	TestFalse(TEXT("quarter hit holds the guard"), AddPressure(Display, 10.f, false));
	TestTrue(TEXT("quarter pressure fills a quarter ring"), FMath::IsNearlyEqual(PressureFraction(Display), 0.25f, 1e-4f));
	TestEqual(TEXT("quarter pressure encodes to 64 of 255"), static_cast<int32>(WS2StatusGlyphs::EncodePressurePct(0.25f)), 64);
	TestTrue(TEXT("encoding is monotonic and full pressure is 255"),
		WS2StatusGlyphs::EncodePressurePct(0.5f) > WS2StatusGlyphs::EncodePressurePct(0.25f)
		&& WS2StatusGlyphs::EncodePressurePct(1.f) == 255);
	TestTrue(TEXT("small positive pressure never encodes as empty"), WS2StatusGlyphs::EncodePressurePct(0.001f) == 1);
	TestTrue(TEXT("zero pressure encodes as empty"), WS2StatusGlyphs::EncodePressurePct(0.f) == 0);
	TestTrue(TEXT("decode matches encode in the middle"),
		FMath::IsNearlyEqual(WS2StatusGlyphs::DecodePressurePct(WS2StatusGlyphs::EncodePressurePct(0.5f)), 0.5f, 0.01f));
	TestTrue(TEXT("full pressure breaches the guard"), AddPressure(Display, 30.f, false) && Display.IsBrittle());
	TestTrue(TEXT("brittle guard hides the pressure ring"), FMath::IsNearlyEqual(PressureFraction(Display), 0.f, 1e-5f));
	TestTrue(TEXT("brittle pressure encodes as empty"),
		WS2StatusGlyphs::EncodePressurePct(PressureFraction(Display)) == 0);
	float Pulse = WS2StatusGlyphs::PressurePulseSeconds;
	TestTrue(TEXT("gain pulse starts at full strength"),
		FMath::IsNearlyEqual(WS2StatusGlyphs::PressurePulseEnvelope(Pulse), 1.f, 1e-4f));
	WS2StatusGlyphs::TickPressurePulse(Pulse, WS2StatusGlyphs::PressurePulseSeconds * 0.5f);
	TestTrue(TEXT("gain pulse decays over its short lifetime"),
		WS2StatusGlyphs::PressurePulseEnvelope(Pulse) < 0.51f && WS2StatusGlyphs::PressurePulseEnvelope(Pulse) > 0.f);
	WS2StatusGlyphs::TickPressurePulse(Pulse, WS2StatusGlyphs::PressurePulseSeconds);
	TestTrue(TEXT("gain pulse ends at zero"),
		FMath::IsNearlyEqual(WS2StatusGlyphs::PressurePulseEnvelope(Pulse), 0.f, 1e-5f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BrescheWeakThresholdTest, "WS2.Combat.Bresche.WeakThresholds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BrescheWeakThresholdTest::RunTest(const FString& Parameters)
{
	using namespace WS2CombatDepth;
	WS2::FDatabase& Database = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Database.EnsureLoaded()))
	{
		return false;
	}
	// Balance decision 19.12.2026: weak enemies must break before the lethal
	// hit, not on it. With the former floor of 14, swarm (18 HP) needed 78 % of
	// its HP as pressure: three typical 30 % hits left only 10 % HP at the
	// break, so the brittle window was gone before it started. The floor of 6
	// keeps all four weak targets near the 32 % curve: two 30 % hits break the
	// guard and 40 % HP remain for the amplified follow-up.
	const float TypicalHitShare = 0.30f;
	const float MinRemainingShare = 0.40f;
	const TCHAR* WeakIds[] = { TEXT("swarm"), TEXT("runner"), TEXT("flyer"), TEXT("exploder") };
	for (const TCHAR* Id : WeakIds)
	{
		const WS2::FEnemyDef* Def = Database.FindEnemy(Id);
		if (!TestNotNull(*FString::Printf(TEXT("%s definition exists"), Id), Def))
		{
			return false;
		}
		const float Threshold = BrescheThreshold(Def->Hp, false, false);
		TestTrue(*FString::Printf(TEXT("%s threshold stays near 32 percent of max hp"), Id),
			Threshold <= Def->Hp * 0.35f);
		TestTrue(*FString::Printf(TEXT("%s threshold respects the base fraction or floor"), Id),
			Threshold >= Def->Hp * BrescheBaseFraction - 0.01f);
		FBrescheState State;
		InitBresche(State, Threshold);
		const float Hit = Def->Hp * TypicalHitShare;
		float RemainingHp = Def->Hp;
		float HpAtBreak = 0.f;
		int32 Hits = 0;
		while (Hits < 20)
		{
			++Hits;
			RemainingHp = FMath::Max(0.f, RemainingHp - Hit);
			if (AddPressure(State, Hit, false))
			{
				HpAtBreak = RemainingHp;
				break;
			}
			if (RemainingHp <= 0.f)
			{
				break;
			}
		}
		TestTrue(*FString::Printf(TEXT("%s breaks before the lethal hit"), Id),
			State.IsBrittle() && HpAtBreak > 0.f);
		TestEqual(*FString::Printf(TEXT("%s breaks on the second typical hit"), Id), Hits, 2);
		TestTrue(*FString::Printf(TEXT("%s keeps at least 40 percent hp for the brittle window"), Id),
			HpAtBreak >= Def->Hp * MinRemainingShare - 0.01f);
		TestTrue(*FString::Printf(TEXT("%s takes amplified damage while brittle"), Id),
			FMath::IsNearlyEqual(DamageMultiplierFor(State.IsBrittle()), BrittleDamageMultiplier, 1e-4f));
		TestTrue(*FString::Printf(TEXT("%s hides the pressure ring while brittle"), Id),
			FMath::IsNearlyEqual(PressureFraction(State), 0.f, 1e-5f));
	}
	TestTrue(TEXT("tiny target falls back to the floor of six"),
		FMath::IsNearlyEqual(BrescheThreshold(8.f, false, false), BrescheMinThreshold, 0.01f));
	return true;
}
#endif
