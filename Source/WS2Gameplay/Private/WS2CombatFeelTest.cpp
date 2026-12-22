#include "WS2CombatFeel.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CombatFeelTest, "WS2.Combat.Feel.HurtAndImpact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CombatFeelTest::RunTest(const FString& Parameters)
{
	using namespace WS2CombatFeel;

	const float CritStop = HitStopSeconds(EHitWeight::Critical);
	const float KillStop = HitStopSeconds(EHitWeight::Kill);
	const float EliteStop = HitStopSeconds(EHitWeight::EliteKill);
	const float BossStop = HitStopSeconds(EHitWeight::BossKill);

	TestTrue(TEXT("A critical hit stops the clock briefly"), CritStop > 0.f);
	TestTrue(TEXT("A kill lands harder than a critical hit"), KillStop > CritStop);
	TestTrue(TEXT("An elite collapse lands harder than an ordinary kill"), EliteStop > KillStop);
	TestTrue(TEXT("The boss collapse is the heaviest stop"), BossStop > EliteStop);
	TestTrue(TEXT("Every weighted stop ends inside a quarter second"), BossStop <= 0.25f);

	// A dense wave kills on almost every frame. The budget must let the clock
	// recover instead of chaining 45 ms stops forever.
	double ActiveUntil = 0.0;
	double ActiveSeconds = 0.0;
	double NextAllowedAt = 0.0;
	double FrozenSeconds = 0.0;
	constexpr double Window = 2.0;
	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		const double Now = Frame / 60.0;
		if (AcceptHitStop(Now, ActiveUntil, ActiveSeconds, NextAllowedAt, KillStop))
		{
			FrozenSeconds += KillStop;
			ActiveUntil = Now + KillStop;
			ActiveSeconds = KillStop;
			NextAllowedAt = Now + HitStopCooldownSeconds(KillStop);
		}
	}
	TestTrue(TEXT("Kill chains freeze less than a third of the wall time"), FrozenSeconds <= 0.30 * Window);
	TestTrue(TEXT("The last stop ends before the window closes"), ActiveUntil <= Window);
	TestTrue(TEXT("The clock accepts a new hit right after the window"),
		AcceptHitStop(Window + 0.02, ActiveUntil, ActiveSeconds, NextAllowedAt, KillStop));
	TestTrue(TEXT("The cooldown clearly outlasts the stop it follows"),
		HitStopCooldownSeconds(KillStop) > 0.15);
	TestTrue(TEXT("Even the boss cooldown stays short"),
		HitStopCooldownSeconds(BossStop) <= 0.32);
	TestFalse(TEXT("A stop never starts while an equal one runs"),
		AcceptHitStop(1.02, 1.045, KillStop, 1.0, KillStop));
	TestFalse(TEXT("A stop respects the cooldown of the stop before it"),
		AcceptHitStop(1.03, 1.065, KillStop, 1.18, KillStop));

	// A crit-heavy build must not eat the kill feedback: the heavier event wins.
	TestTrue(TEXT("A kill cuts a running critical stop short"),
		AcceptHitStop(1.02, 1.035, CritStop, 1.16, KillStop));
	TestTrue(TEXT("An elite collapse cuts a running kill short"),
		AcceptHitStop(1.02, 1.045, KillStop, 1.18, EliteStop));
	TestTrue(TEXT("The boss cuts a running elite stop short"),
		AcceptHitStop(1.02, 1.12, EliteStop, 1.30, BossStop));
	TestFalse(TEXT("A zero-length stop is ignored"),
		AcceptHitStop(1.0, 0.0, 0.0, 0.0, 0.f));

	TestTrue(TEXT("A fresh hit kicks the camera"), HurtShakeStrength(1.f, 0.0) > 0.9f);
	TestTrue(TEXT("The kick fades with the flash"), HurtShakeStrength(1.f, 0.2) < HurtShakeStrength(1.f, 0.05));
	TestEqual(TEXT("The kick ends with its window"), HurtShakeStrength(1.f, 0.34), 0.f);

	const FHurtView Fresh = HurtFeedback(1.f, 0.0, 1.f, 0.0);
	TestTrue(TEXT("A fresh hit tints the screen"), Fresh.TintAlpha > 0.2f);
	const FHurtView Late = HurtFeedback(1.f, 0.4, 1.f, 0.0);
	TestTrue(TEXT("The flash has faded before half a second"), Late.TintAlpha < Fresh.TintAlpha * 0.1f);
	TestTrue(TEXT("An old cue no longer tints"), HurtFeedback(1.f, 0.5, 1.f, 0.0).TintAlpha < 0.01f);
	TestEqual(TEXT("Full health has no heartbeat"), HurtFeedback(0.f, 0.0, 1.f, 0.0).Pulse, 0.f);

	const FHurtView Warning = HurtFeedback(0.f, 1.0, 0.2f, 0.21);
	const FHurtView Critical = HurtFeedback(0.f, 1.0, 0.05f, 0.21);
	TestTrue(TEXT("Low health pulses"), Warning.Pulse > 0.f);
	TestTrue(TEXT("Critical health pulses harder"), Critical.Pulse > Warning.Pulse);
	TestTrue(TEXT("The heartbeat never exceeds one"), Critical.Pulse <= 1.f);

	const FHurtView PoisonAtLowHealth = HurtFeedback(1.f, 5.0, 0.15f, 0.21);
	TestTrue(TEXT("Low health still beats after a poison hit"), PoisonAtLowHealth.Pulse > 0.f);
	TestEqual(TEXT("Low health keeps the danger red instead of the poison tint"), PoisonAtLowHealth.TintAlpha, 0.f);

	const FHurtView NoHealth = HurtFeedback(0.f, 1.0, 0.f, 0.21);
	TestEqual(TEXT("A downed player hands the pulse over to the result screen"), NoHealth.Pulse, 0.f);

	const FDefeatFlashBudget NormalKill = DefeatFlashBudget(false, false);
	const FDefeatFlashBudget EliteKill = DefeatFlashBudget(false, true);
	const FDefeatFlashBudget CalmKill = DefeatFlashBudget(true, false);
	const FDefeatFlashBudget CalmElite = DefeatFlashBudget(true, true);
	TestTrue(TEXT("Weniger Blitzen dims the bright core and rim"),
		CalmKill.BurstAlphaScale < NormalKill.BurstAlphaScale && CalmKill.BurstAlphaScale > 0.f);
	TestTrue(TEXT("Weniger Blitzen keeps a visible ground splash"),
		CalmKill.SplashAlphaScale > 0.f && CalmKill.SplashAlphaScale < NormalKill.SplashAlphaScale);
	TestTrue(TEXT("Weniger Blitzen thins dust plumes"), CalmKill.DustAlphaScale < NormalKill.DustAlphaScale);
	TestTrue(TEXT("Weniger Blitzen reduces plumes, pop sparks and trail sparks"),
		CalmKill.MaxPlumes < NormalKill.MaxPlumes && CalmKill.MaxPlumes >= 1 &&
		CalmKill.MaxPopSparks < NormalKill.MaxPopSparks && CalmKill.MaxPopSparks >= 2 &&
		CalmKill.MaxTrailSparks < NormalKill.MaxTrailSparks && CalmKill.MaxTrailSparks >= 1);
	TestTrue(TEXT("Elite kills keep the larger budget in both modes"),
		EliteKill.MaxPlumes >= NormalKill.MaxPlumes && EliteKill.MaxPopSparks >= NormalKill.MaxPopSparks &&
		CalmElite.MaxPlumes >= CalmKill.MaxPlumes && CalmElite.MaxPopSparks >= CalmKill.MaxPopSparks);
	TestTrue(TEXT("A normal kill keeps the full burst"), NormalKill.BurstAlphaScale == 1.f
		&& NormalKill.SplashAlphaScale == 1.f && NormalKill.DustAlphaScale == 1.f
		&& NormalKill.MaxTrailSparks == EliteKill.MaxTrailSparks);
	return true;
}
#endif
