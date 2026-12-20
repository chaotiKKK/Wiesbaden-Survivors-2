#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "WS2EvadeFeel.h"
#include "WS2StageOneFeel.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2StageOneFlowTest, "WS2.Combat.Flow.StagesAndZugabe",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2StageOneFlowTest::RunTest(const FString& Parameters)
{
	using namespace WS2StageOne;
	FFlowState Flow;
	TestEqual(TEXT("Flow starts empty"), Flow.Stage, 0);
	TestFalse(TEXT("Empty flow has no Zugabe"), FlowZugabeReady(Flow));

	double Now = 10.0;
	const int32 Threshold1 = FlowThresholdForStage(1);
	const int32 Threshold2 = FlowThresholdForStage(2);
	const int32 Threshold3 = FlowThresholdForStage(3);
	TestTrue(TEXT("Thresholds rise"), Threshold1 > 0 && Threshold2 > Threshold1 && Threshold3 > Threshold2);

	for (int32 Kill = 1; Kill < Threshold1; ++Kill)
	{
		FlowRegisterKill(Flow, Now, 1);
		Now += 0.4;
	}
	TestEqual(TEXT("Flow has not reached stage 1 before its threshold"), Flow.Stage, 0);
	TestTrue(TEXT("Progress is shown inside stage 0"), Flow.Progress > 0.f && Flow.Progress < 1.f);
	FlowRegisterKill(Flow, Now, 1);
	TestEqual(TEXT("Fast kills reach stage 1"), Flow.Stage, 1);
	Now += 0.4;

	while (Flow.ChainKills < Threshold2)
	{
		FlowRegisterKill(Flow, Now, 1);
		Now += 0.4;
	}
	TestEqual(TEXT("Fast kills reach stage 2"), Flow.Stage, 2);
	Now += 0.4;

	while (Flow.ChainKills < Threshold3)
	{
		FlowRegisterKill(Flow, Now, 1);
		Now += 0.4;
	}
	TestEqual(TEXT("Fast kills reach stage 3"), Flow.Stage, 3);
	TestTrue(TEXT("Full stage arms Zugabe"), FlowZugabeReady(Flow));
	TestEqual(TEXT("Full stage fills the bar"), Flow.Progress, 1.f);

	FFlowState Consumed = Flow;
	TestTrue(TEXT("Consuming Zugabe succeeds at stage 3"), FlowConsumeZugabe(Consumed));
	TestEqual(TEXT("Consuming Zugabe resets the stage"), Consumed.Stage, 0);
	TestFalse(TEXT("Zugabe can only be consumed once"), FlowConsumeZugabe(Consumed));

	FFlowState Stale = Flow;
	const bool bExpired = FlowExpireIfStale(Stale, Now + FlowWindowSeconds + 0.25);
	TestTrue(TEXT("A quiet window drops the flow meter"), bExpired);
	TestEqual(TEXT("Expired flow has no stage"), Stale.Stage, 0);
	TestFalse(TEXT("Expired flow cannot keep Zugabe"), FlowZugabeReady(Stale));

	FFlowState Chain = Flow;
	const int32 BeforeExpiry = Chain.Stage;
	FlowRegisterKill(Chain, Now + FlowWindowSeconds + 0.25, 1);
	TestEqual(TEXT("A late kill starts a fresh chain instead of keeping the old stage"), Chain.Stage, 0);
	TestEqual(TEXT("Fresh chain counts only the new kill"), Chain.ChainKills, 1);
	TestTrue(TEXT("Old stage is gone after the gap"), BeforeExpiry == 3 && Chain.Stage == 0);

	FFlowState EliteFlow;
	FlowRegisterKill(EliteFlow, 5.0, FlowWeightForKill(true, false));
	TestTrue(TEXT("Elite kills fill flow faster"), EliteFlow.ChainKills == 3);
	TestEqual(TEXT("One elite kill is not yet a stage"), EliteFlow.Stage, 0);
	FlowRegisterKill(EliteFlow, 5.2, FlowWeightForKill(false, true));
	TestEqual(TEXT("Elite plus boss add up to eight chain kills"), EliteFlow.ChainKills, 8);
	TestEqual(TEXT("Elite plus boss reaches stage 1"), EliteFlow.Stage, 1);
	FFlowState BossFlow;
	BossFlow.ChainKills = FlowThresholdForStage(3) - FlowWeightForKill(false, true);
	BossFlow.LastKillAt = 5.0;
	NormalizeFlow(BossFlow);
	TestEqual(TEXT("Ten chain kills are stage 2"), BossFlow.Stage, 2);
	TestEqual(TEXT("Boss kills can complete the meter"), FlowRegisterKill(BossFlow, 5.2, FlowWeightForKill(false, true)), 3);
	TestTrue(TEXT("A boss-completed meter arms Zugabe"), FlowZugabeReady(BossFlow));
	TestTrue(TEXT("Flow label names the full stage"), FlowLabel(3).Contains(TEXT("ZUGABE")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2StageOneEvadeFeelTest, "WS2.Combat.Evade.PerfectRewards",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2StageOneEvadeFeelTest::RunTest(const FString& Parameters)
{
	using namespace WS2EvadeFeel;
	TestTrue(TEXT("Perfect dodge has a short slow motion"), SlowMoSeconds() >= 0.12f && SlowMoSeconds() <= 0.60f);
	TestTrue(TEXT("Slow motion is visibly slower"), SlowMoScale() > 0.15f && SlowMoScale() < 0.85f);
	TestEqual(TEXT("Perfect dodge refunds 20 percent cooldown"), CooldownRefundPct(), 20.f);
	TestEqual(TEXT("Refund of the evade cooldown is 0.32 s"), RefundedCooldownSeconds(1.60f), 0.32f);

	const float Cooldown = 1.60f;
	const double Now = 20.0;
	TestTrue(TEXT("Ready time moves 20 percent closer"), FMath::IsNearlyEqual(ReadyAtAfterPerfectEvade(Now + Cooldown, Now, Cooldown), Now + Cooldown * 0.8, 1.e-4));
	TestTrue(TEXT("Ready time never lands before the current time"), ReadyAtAfterPerfectEvade(Now + 0.10, Now, Cooldown) >= Now);
	TestTrue(TEXT("Refund never creates a negative cooldown"), RefundedCooldownSeconds(-1.f) == 0.f);
	TestTrue(TEXT("Ring cue has a visible radius"), RingRadius() >= 40.f);
	TestTrue(TEXT("Ring cue outlives the dodge window"), RingCueSeconds() > InvulnerabilitySeconds());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2StageOneBountyTest, "WS2.Gameplay.Bounty.Conditions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2StageOneBountyTest::RunTest(const FString& Parameters)
{
	using namespace WS2StageOne;
	TestTrue(TEXT("Bounty timer is readable"), BountyWindowSeconds >= 20.f && BountyWindowSeconds <= 60.f);
	const FBountyReward Timely = AwardBounty(true, true, false, true, 10.f, 1);
	TestTrue(TEXT("Timely player kill awards the bounty"), Timely.bAwarded);
	TestTrue(TEXT("Odd wave bounty pays material"), Timely.Material > 0 && Timely.FreeRerolls == 0);
	const FBountyReward Reroll = AwardBounty(true, true, false, true, 10.f, 2);
	TestTrue(TEXT("Even wave bounty pays a free reroll"), Reroll.bAwarded && Reroll.Material == 0 && Reroll.FreeRerolls == 1);

	TestFalse(TEXT("Late kill pays nothing"), AwardBounty(true, true, false, true, 0.f, 1).bAwarded);
	TestFalse(TEXT("Kill after expiry pays nothing"), AwardBounty(true, true, false, true, -0.2f, 1).bAwarded);
	TestFalse(TEXT("No bounty spawned pays nothing"), AwardBounty(false, true, false, true, 10.f, 1).bAwarded);
	TestFalse(TEXT("Already resolved bounty cannot pay twice"), AwardBounty(true, true, false, false, 10.f, 1).bAwarded);
	TestFalse(TEXT("Arena hazard kills never pay the bounty"), AwardBounty(true, true, true, true, 10.f, 1).bAwarded);
	TestFalse(TEXT("A hazard is not a player kill"), AwardBounty(true, false, false, true, 10.f, 1).bAwarded);
	TestFalse(TEXT("Zero remaining is not in time"), IsBountyKillInTime(0.f));
	TestTrue(TEXT("Positive remaining is in time"), IsBountyKillInTime(0.1f));
	TestTrue(TEXT("Bounty reward text names material"), BountyRewardText(1).Contains(TEXT("Material")));
	TestTrue(TEXT("Bounty reward text names the free reroll"), BountyRewardText(2).Contains(TEXT("Reroll")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2StageOneContractTest, "WS2.Gameplay.Contracts.Bonus",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2StageOneContractTest::RunTest(const FString& Parameters)
{
	using namespace WS2StageOne;
	TestTrue(TEXT("Untouched contract option is valid"), IsValidContractChoice(static_cast<uint8>(EWaveContract::Untouched)));
	TestTrue(TEXT("Bounty hunter contract option is valid"), IsValidContractChoice(static_cast<uint8>(EWaveContract::BountyHunter)));
	TestFalse(TEXT("No contract is not a choice"), IsValidContractChoice(static_cast<uint8>(EWaveContract::None)));
	TestFalse(TEXT("Unknown contract choice is rejected"), IsValidContractChoice(9));

	TestTrue(TEXT("Untouched has a name, rule and reward"),
		!ContractName(EWaveContract::Untouched).IsEmpty() && !ContractDescription(EWaveContract::Untouched).IsEmpty()
		&& !ContractRewardText(EWaveContract::Untouched).IsEmpty());
	TestTrue(TEXT("Bounty hunter has a name, rule and reward"),
		!ContractName(EWaveContract::BountyHunter).IsEmpty() && !ContractDescription(EWaveContract::BountyHunter).IsEmpty()
		&& !ContractRewardText(EWaveContract::BountyHunter).IsEmpty());

	const FContractOutcome Clean = EvaluateWaveContract(EWaveContract::Untouched, false, false);
	TestTrue(TEXT("Untouched pays when nobody took damage"), Clean.bFulfilled);
	TestTrue(TEXT("Untouched bonus is material"), Clean.Material > 0 && Clean.FreeRerolls == 0);
	TestFalse(TEXT("Untouched fails after any damage"), EvaluateWaveContract(EWaveContract::Untouched, true, false).bFulfilled);
	TestEqual(TEXT("Failed contract pays no material"), EvaluateWaveContract(EWaveContract::Untouched, true, false).Material, 0);

	const FContractOutcome Hunter = EvaluateWaveContract(EWaveContract::BountyHunter, true, true);
	TestTrue(TEXT("Bounty hunter pays when the bounty died in time"), Hunter.bFulfilled);
	TestTrue(TEXT("Bounty hunter bonus is a free reroll"), Hunter.FreeRerolls == 1 && Hunter.Material == 0);
	TestFalse(TEXT("Bounty hunter fails without a timely bounty"), EvaluateWaveContract(EWaveContract::BountyHunter, false, false).bFulfilled);
	TestFalse(TEXT("No contract never pays"), EvaluateWaveContract(EWaveContract::None, false, true).bFulfilled);
	TestEqual(TEXT("No contract pays zero material"), EvaluateWaveContract(EWaveContract::None, false, true).Material, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2StageOneDeathCoachTest, "WS2.Gameplay.DeathCoach.CauseAndTip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2StageOneDeathCoachTest::RunTest(const FString& Parameters)
{
	using namespace WS2StageOne;
	const FDeathCoach Poison = MakeDeathCoach(TEXT("Giftfläche"), TEXT("Gift"), 12.f, 5);
	TestTrue(TEXT("Cause line names source, attack and damage"), Poison.CauseLine.Contains(TEXT("Giftfläche")) && Poison.CauseLine.Contains(TEXT("Gift")) && Poison.CauseLine.Contains(TEXT("12")));
	TestTrue(TEXT("Poison tip advises avoiding the pool"), Poison.Tip.Contains(TEXT("Gift")));

	const FDeathCoach Armor = MakeDeathCoach(TEXT("Panzer"), TEXT("Kontakt"), 31.f, 1);
	TestTrue(TEXT("Panzer tip mentions armor"), Armor.Tip.Contains(TEXT("Rüstung")) || Armor.Tip.Contains(TEXT("Gepanzert")));
	TestTrue(TEXT("Armor tip differs from poison tip"), Armor.Tip != Poison.Tip);

	const FDeathCoach Ranged = MakeDeathCoach(TEXT("Schütze"), TEXT("Salve"), 24.f, 3);
	TestTrue(TEXT("Ranged tip names ranged enemies"), Ranged.Tip.Contains(TEXT("Fernkämpfer")));
	TestTrue(TEXT("Ranged tip differs from contact tip"), Ranged.Tip != MakeDeathCoach(TEXT("Runner"), TEXT("Kontakt"), 9.f, 1).Tip);

	const FDeathCoach Boss = MakeDeathCoach(TEXT("Boss"), TEXT("Vorstoß"), 45.f, 4);
	TestTrue(TEXT("Boss tip mentions the warning and dodge timing"), Boss.Tip.Contains(TEXT("Vorwarnung")) || Boss.Tip.Contains(TEXT("aus")));

	const FDeathCoach Wall = MakeDeathCoach(TEXT("Bewegte Wand"), TEXT("Quetschschaden"), 60.f, 0);
	TestTrue(TEXT("Moving wall tip names the travel path"), Wall.Tip.Contains(TEXT("Wände")));
	TestTrue(TEXT("Unknown source still gets a concrete tip"), !MakeDeathCoach(TEXT(""), TEXT(""), 5.f, 0).Tip.IsEmpty());
	TestTrue(TEXT("Empty source falls back to the damage kind"), FormatDeathCauseLine(TEXT(""), TEXT(""), 7.f, 5).Contains(TEXT("Gift")));
	TestTrue(TEXT("Rounded damage appears in the cause line"), FormatDeathCauseLine(TEXT("X"), TEXT("Y"), 47.6f, 2).Contains(TEXT("48")));
	const FString Tick = FormatDeathCauseLine(TEXT("Teleporter"), TEXT("Kontakt"), 0.04f, 1);
	TestTrue(TEXT("Lethal contact tick below one still shows damage"), Tick.Contains(TEXT("1 Schaden")) && !Tick.Contains(TEXT("0 Schaden")));
	TestTrue(TEXT("Zero damage stays zero"), FormatDeathCauseLine(TEXT("X"), TEXT("Y"), 0.f, 1).Contains(TEXT("0 Schaden")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2StageOnePreviewBuildTest, "WS2.HUD.StageOne.PreviewAndBuildText",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2StageOnePreviewBuildTest::RunTest(const FString& Parameters)
{
	using namespace WS2StageOne;
	FWavePreview Swarm;
	Swarm.Wave = 6;
	Swarm.Pattern = WS2ArenaEvents::EWavePattern::Swarm;
	Swarm.Event = WS2ArenaEvents::EWaveEvent::Blutmond;
	const FString Headline = PreviewHeadline(Swarm);
	TestTrue(TEXT("Preview headline carries the wave"), Headline.Contains(TEXT("WELLE 6")));
	TestTrue(TEXT("Preview headline carries the pattern"), Headline.Contains(TEXT("SCHWARM")));
	TestTrue(TEXT("Preview headline carries the event"), Headline.Contains(TEXT("BLUTMOND")));
	TestTrue(TEXT("Preview detail carries the event summary"), PreviewDetail(Swarm).Contains(TEXT("BLUTMOND")));

	FWavePreview Boss;
	Boss.Wave = 5;
	Boss.bBossWave = true;
	TestEqual(TEXT("Boss preview names the boss wave"), PreviewHeadline(Boss), FString(TEXT("WELLE 5 · BOSSWELLE")));
	TestEqual(TEXT("Boss preview has the fixed boss detail"), PreviewDetail(Boss),
		FString(TEXT("Bosskampf: Der Boss beendet die Welle, sobald er fällt.")));

	FWavePreview LongestEvent;
	LongestEvent.Wave = 18;
	LongestEvent.Event = WS2ArenaEvents::EWaveEvent::Goldrausch;
	LongestEvent.Pattern = WS2ArenaEvents::EWavePattern::Ranged;
	TestEqual(TEXT("Longest event headline keeps wave, pattern and event"), PreviewHeadline(LongestEvent),
		FString(TEXT("WELLE 18 · FERNKAMPF · GOLDRAUSCH")));
	FWavePreview LongestDetail;
	LongestDetail.Wave = 18;
	LongestDetail.Event = WS2ArenaEvents::EWaveEvent::EliteAlarm;
	LongestDetail.Pattern = WS2ArenaEvents::EWavePattern::Elite;
	TestEqual(TEXT("Elite alarm keeps the longest event detail"), PreviewDetail(LongestDetail),
		FString(TEXT("ELITEALARM: Elite-Wache und Schildträger verstärken die Welle.")));
	TestTrue(TEXT("Longest event headline exceeds the elite alarm headline"),
		PreviewHeadline(LongestEvent).Len() > PreviewHeadline(LongestDetail).Len());
	TestTrue(TEXT("Longest event detail exceeds the boss detail"), PreviewDetail(LongestDetail).Len() > PreviewDetail(Boss).Len());

	FWavePreview Plain;
	Plain.Wave = 3;
	TestTrue(TEXT("Plain preview names wave and pattern"), PreviewHeadline(Plain).Contains(TEXT("WELLE 3")) && PreviewHeadline(Plain).Contains(TEXT("GEMISCHT")));
	TestEqual(TEXT("Empty preview has no headline"), PreviewHeadline(FWavePreview()).Len(), 0);

	TestEqual(TEXT("Buff chip formats tenths with comma"), FormatBuffChip(TEXT("ANGRIFF"), 4.21f), FString(TEXT("ANGRIFF 4,3 s")));
	TestEqual(TEXT("Weapon class label is readable"), WeaponClassLabel(TEXT("medical")), FString(TEXT("MEDIZIN")));
	TestEqual(TEXT("Gun class label is German"), WeaponClassLabel(TEXT("gun")), FString(TEXT("SCHUSSWAFFEN")));
	TestEqual(TEXT("Support class label is German"), WeaponClassLabel(TEXT("support")), FString(TEXT("UNTERSTÜTZUNG")));
	TestEqual(TEXT("Precise class label is German"), WeaponClassLabel(TEXT("precise")), FString(TEXT("PRÄZISION")));
	TestEqual(TEXT("Primitive class label is German"), WeaponClassLabel(TEXT("primitive")), FString(TEXT("URZEIT")));
	TestEqual(TEXT("Blunt class label is German"), WeaponClassLabel(TEXT("blunt")), FString(TEXT("STUMPF")));
	TestEqual(TEXT("Unknown class stays uppercase"), WeaponClassLabel(TEXT("special")), FString(TEXT("SPECIAL")));
	TestTrue(TEXT("Arena kill toast is short and names the bonus"), ArenaKillToast().Contains(TEXT("ARENA-KILL!")) && ArenaKillBonusXp > 0 && ArenaKillBonusMaterial > 0);
	TestTrue(TEXT("Flow labels show stage or Zugabe"), FlowLabel(0).Contains(TEXT("0/3")) && FlowLabel(3).Contains(TEXT("ZUGABE")));

	const FString Threshold = SynergyThresholdLabel();
	TestTrue(TEXT("Synergy threshold keeps both words together with a protected space"),
		Threshold.Contains(TEXT("NÄCHSTE\u00A0STUFE")) && !Threshold.Contains(TEXT("NÄCHSTE STUFE")));
	TestEqual(TEXT("Synergy next state has no threshold suffix"),
		SynergyStateLabel(TEXT("SCHUSSWAFFEN"), 0, 3, false), FString(TEXT("SCHUSSWAFFEN 0/3")));
	TestEqual(TEXT("Synergy active state names the activation"),
		SynergyStateLabel(TEXT("UNTERSTÜTZUNG"), 2, 2, true), FString(TEXT("AKTIV · UNTERSTÜTZUNG 2/2")));
	TArray<FString> LongHint;
	SynergyHintLines(TEXT("2× Medizin: +3 LP-Regeneration, +10% Lebensraub"), LongHint);
	TestEqual(TEXT("Synergy hint splits into lead and two bonuses"), LongHint.Num(), 3);
	if (LongHint.Num() == 3)
	{
		TestEqual(TEXT("Synergy hint lead keeps its colon"), LongHint[0], FString(TEXT("2× Medizin:")));
		TestEqual(TEXT("First bonus is its own row"), LongHint[1], FString(TEXT("+3 LP-Regeneration")));
		TestEqual(TEXT("Second bonus is its own row"), LongHint[2], FString(TEXT("+10% Lebensraub")));
	}
	TArray<FString> PlainHint;
	SynergyHintLines(TEXT("3× Unterstützung: +15 Technik"), PlainHint);
	TestEqual(TEXT("Single-bonus hint uses two rows"), PlainHint.Num(), 2);
	TArray<FString> DecimalHint;
	SynergyHintLines(TEXT("2× Schwer: +2,5% Tempo, +8% Schaden"), DecimalHint);
	TestEqual(TEXT("Decimal comma does not split a bonus row"), DecimalHint.Num(), 3);
	if (DecimalHint.Num() == 3)
	{
		TestEqual(TEXT("Decimal bonus stays intact"), DecimalHint[1], FString(TEXT("+2,5% Tempo")));
	}
	return true;
}
#endif
