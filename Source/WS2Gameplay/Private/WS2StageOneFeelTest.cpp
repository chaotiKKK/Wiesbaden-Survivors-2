#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "WS2EvadeFeel.h"
#include "WS2StageOneFeel.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"
#include "WS2FlowFeel.h"
#include "WS2GameState.h"
#include "WS2Hud.h"
#include "WS2InterfaceStyle.h"
#include "WS2PlayerPawn.h"
#include "WS2RunState.h"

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
	TestTrue(TEXT("Preview detail with event also names the pattern effect"),
		PreviewDetail(Swarm).Contains(TEXT("SCHWARM")) && PreviewDetail(Swarm).Contains(TEXT("leichte Gegner")));

	FWavePreview RangedOnly;
	RangedOnly.Wave = 9;
	RangedOnly.Pattern = WS2ArenaEvents::EWavePattern::Ranged;
	TestTrue(TEXT("Pattern preview detail names the ranged pattern"),
		PreviewDetail(RangedOnly).Contains(TEXT("FERNKAMPF")) && PreviewDetail(RangedOnly).Contains(TEXT("Fernkämpfer")));
	TestTrue(TEXT("Pattern preview detail is not the mixed placeholder"),
		!PreviewDetail(RangedOnly).Contains(TEXT("Gemischte Welle")));
	FWavePreview SwarmOnly;
	SwarmOnly.Wave = 6;
	SwarmOnly.Pattern = WS2ArenaEvents::EWavePattern::Swarm;
	TestTrue(TEXT("Swarm preview detail names the swarm pattern"), PreviewDetail(SwarmOnly).Contains(TEXT("SCHWARM")));
	FWavePreview HeavyOnly;
	HeavyOnly.Wave = 9;
	HeavyOnly.Pattern = WS2ArenaEvents::EWavePattern::Heavy;
	TestTrue(TEXT("Heavy preview detail names the heavy pattern"), PreviewDetail(HeavyOnly).Contains(TEXT("PANZER")));
	FWavePreview EliteOnly;
	EliteOnly.Wave = 9;
	EliteOnly.Pattern = WS2ArenaEvents::EWavePattern::Elite;
	TestTrue(TEXT("Elite preview detail names the elite pattern"), PreviewDetail(EliteOnly).Contains(TEXT("ELITE")));
	FWavePreview MixedOnly;
	MixedOnly.Wave = 3;
	TestEqual(TEXT("Mixed preview detail keeps the mixed placeholder"), PreviewDetail(MixedOnly),
		FString(TEXT("Gemischte Welle ohne Sondereffekt.")));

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
	TestEqual(TEXT("Elite alarm keeps the longest combined event and pattern detail"), PreviewDetail(LongestDetail),
		FString(TEXT("ELITEALARM: Elite-Wache und Schildträger verstärken die Welle. "
			"ELITE: Elite- und Spezialgegner dominieren die Welle.")));
	TestTrue(TEXT("Longest event headline exceeds the elite alarm headline"),
		PreviewHeadline(LongestEvent).Len() > PreviewHeadline(LongestDetail).Len());
	TestTrue(TEXT("Longest event detail exceeds the boss detail"), PreviewDetail(LongestDetail).Len() > PreviewDetail(Boss).Len());
	TestTrue(TEXT("Pattern detail fits the longest event detail"),
		PreviewDetail(RangedOnly).Len() <= PreviewDetail(LongestDetail).Len()
		&& PreviewDetail(HeavyOnly).Len() <= PreviewDetail(LongestDetail).Len());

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

struct FWS2FlowFeelTestAccess
{
	static void UpdateAura(AWS2PlayerPawn& Pawn) { Pawn.UpdateFlowAura(0.016f); }
	static UInstancedStaticMeshComponent* Accent(AWS2PlayerPawn& Pawn) { return Pawn.FlowAuraAccent; }
	static UInstancedStaticMeshComponent* Outline(AWS2PlayerPawn& Pawn) { return Pawn.FlowAuraOutline; }
	static int32 AuraStage(AWS2PlayerPawn& Pawn) { return Pawn.FlowAuraStage; }
};

namespace
{
	bool FlowColorNear(const FLinearColor& A, const FLinearColor& B)
	{
		return FMath::IsNearlyEqual(A.R, B.R, 0.01f) && FMath::IsNearlyEqual(A.G, B.G, 0.01f)
			&& FMath::IsNearlyEqual(A.B, B.B, 0.01f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2FlowFeelCalloutTest, "WS2.Combat.Flow.FeelRulesAndCallout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2FlowFeelCalloutTest::RunTest(const FString& Parameters)
{
	using namespace WS2FlowFeel;
	const int32 Threshold1 = WS2StageOne::FlowThresholdForStage(1);
	const int32 Threshold3 = WS2StageOne::FlowThresholdForStage(3);

	// Magnet: bigger with every stage, never below the old fixed pull.
	TestEqual(TEXT("Stage clamps low"), ClampStage(-1), 0);
	TestEqual(TEXT("Stage clamps high"), ClampStage(7), MaxStage);
	TestTrue(TEXT("Base magnet is wider than the old fixed 280 radius"), PickupMagnetRadius(0) > 280.f);
	TestEqual(TEXT("Base magnet speed keeps the old 900 speed"), PickupMagnetSpeed(0), 900.f);
	for (int32 Stage = 0; Stage <= MaxStage; ++Stage)
	{
		if (Stage > 0)
		{
			TestTrue(TEXT("Magnet grows with each stage"),
				PickupMagnetRadius(Stage) > PickupMagnetRadius(Stage - 1)
				&& PickupMagnetSpeed(Stage) > PickupMagnetSpeed(Stage - 1));
		}
	}
	TestEqual(TEXT("Stage 0 magnet radius"), PickupMagnetRadius(0), 330.f);
	TestEqual(TEXT("Stage 3 magnet radius"), PickupMagnetRadius(3), 525.f);
	TestEqual(TEXT("Stage 3 magnet speed"), PickupMagnetSpeed(3), 1170.f);
	TestEqual(TEXT("Out-of-range stage uses the top magnet"), PickupMagnetRadius(9), PickupMagnetRadius(3));

	// World aura: dark at stage 0, three arcs, six arcs, full ring with crown pips.
	TestEqual(TEXT("Flow feel stage count shares the Flow rules"), MaxStage, WS2StageOne::MaxFlowStage);
	TestTrue(TEXT("Callout range is the stages below the top"), CalloutFirstStage == 1 && CalloutLastStage == MaxStage - 1);
	TestTrue(TEXT("Callout stages are exactly the callout range"), IsCalloutStage(CalloutFirstStage)
		&& IsCalloutStage(CalloutLastStage) && !IsCalloutStage(0) && !IsCalloutStage(MaxStage));
	TestTrue(TEXT("Callout activity is true only for a local running wave without shop or down player"),
		IsCalloutActive(true, true, true, false, false));
	TestFalse(TEXT("Shop closes the callout activity"), IsCalloutActive(true, true, true, true, false));
	TestFalse(TEXT("Down player closes the callout activity"), IsCalloutActive(true, true, true, false, true));
	TestFalse(TEXT("Inactive wave closes the callout activity"), IsCalloutActive(true, true, false, false, false));
	TestFalse(TEXT("Finished run closes the callout activity"), IsCalloutActive(true, false, true, false, false));
	TestFalse(TEXT("Non-local controller has no callout activity"), IsCalloutActive(false, true, true, false, false));
	TestFalse(TEXT("Stage 0 has no aura"), AuraStyle(0).bVisible);
	TestTrue(TEXT("Stage 1 aura is visible"), AuraStyle(1).bVisible);
	TestTrue(TEXT("Stage 1 table: three arcs of five bars with gaps"), AuraStyle(1).ArcCount == 3
		&& AuraStyle(1).SegmentsPerArc == 5 && AuraStyle(1).ArcGapRadians > 0.f && AuraStyle(1).BarWidth > 0.f);
	TestTrue(TEXT("Stage 2 table: six arcs of four bars with gaps"), AuraStyle(2).ArcCount == 6
		&& AuraStyle(2).SegmentsPerArc == 4 && AuraStyle(2).ArcGapRadians > 0.f
		&& AuraStyle(2).BarWidth > AuraStyle(1).BarWidth);
	TestTrue(TEXT("Stage 3 table: closed ring of 18 bars with four crown pips"), AuraStyle(3).ArcCount == 1
		&& AuraStyle(3).ArcGapRadians == 0.f && AuraStyle(3).SegmentsPerArc == 18 && AuraStyle(3).CrownPips == 4);
	TestTrue(TEXT("Aura table carries outline, ground and bar style"), AuraStyle(1).GroundZ > 0.0
		&& AuraStyle(1).OutlineExtraWidth > 0.f && AuraStyle(1).OutlineZDrop > 0.f
		&& AuraStyle(1).OutlineColor.A > 0.9f && AuraStyle(1).BarHeight > 0.f
		&& AuraStyle(1).RotationSpeed > 0.f && AuraStyle(1).SegmentOverlap > 0.f);
	TestTrue(TEXT("Aura table carries pip geometry"), AuraStyle(3).PipOuterOffset > AuraStyle(3).PipInnerOffset
		&& AuraStyle(3).PipInnerOffset > 0.f && AuraStyle(3).PipWidth > 0.f && AuraStyle(3).PipHeight > 0.f
		&& AuraStyle(3).PipAngleOffsetRadians > 0.f);
	// Pinned legacy look: the table refactor must keep the values players already saw.
	const FAuraStyle& Pinned1 = AuraStyle(1);
	const FAuraStyle& Pinned2 = AuraStyle(2);
	const FAuraStyle& Pinned3 = AuraStyle(3);
	TestTrue(TEXT("Pinned stage 1 look matches the previous aura"), Pinned1.Radius == 66.f && Pinned1.ArcCount == 3
		&& FMath::IsNearlyEqual(Pinned1.ArcGapRadians, 0.46f, 0.0001f) && Pinned1.SegmentsPerArc == 5
		&& FMath::IsNearlyEqual(Pinned1.BarWidth, 3.8f, 0.0001f) && FMath::IsNearlyEqual(Pinned1.PulseAmplitude, 0.04f, 0.0001f)
		&& FMath::IsNearlyEqual(Pinned1.PulseHz, 1.6f, 0.0001f) && FlowColorNear(Pinned1.Accent, FLinearColor(0.42f, 0.78f, 1.00f, 1.f)));
	TestTrue(TEXT("Pinned stage 2 look matches the previous aura"), Pinned2.Radius == 76.f && Pinned2.ArcCount == 6
		&& FMath::IsNearlyEqual(Pinned2.ArcGapRadians, 0.30f, 0.0001f) && Pinned2.SegmentsPerArc == 4
		&& FMath::IsNearlyEqual(Pinned2.BarWidth, 4.6f, 0.0001f) && FMath::IsNearlyEqual(Pinned2.PulseAmplitude, 0.07f, 0.0001f)
		&& FMath::IsNearlyEqual(Pinned2.PulseHz, 2.0f, 0.0001f) && FlowColorNear(Pinned2.Accent, FLinearColor(1.00f, 0.62f, 0.22f, 1.f)));
	TestTrue(TEXT("Pinned stage 3 look matches the previous aura"), Pinned3.Radius == 86.f && Pinned3.ArcCount == 1
		&& Pinned3.ArcGapRadians == 0.f && Pinned3.SegmentsPerArc == 18 && Pinned3.CrownPips == 4
		&& FMath::IsNearlyEqual(Pinned3.BarWidth, 5.4f, 0.0001f) && Pinned3.PipInnerOffset == 9.f && Pinned3.PipOuterOffset == 25.f
		&& FMath::IsNearlyEqual(Pinned3.PipWidth, 5.f, 0.0001f) && FMath::IsNearlyEqual(Pinned3.PipZ, 0.03f, 0.0001f)
		&& FMath::IsNearlyEqual(Pinned3.PipHeight, 0.10f, 0.0001f) && FMath::IsNearlyEqual(Pinned3.PipAngleOffsetRadians, PI * 0.25f, 0.0001f)
		&& FMath::IsNearlyEqual(Pinned3.PulseAmplitude, 0.14f, 0.0001f) && FMath::IsNearlyEqual(Pinned3.PulseHz, 2.4f, 0.0001f)
		&& FlowColorNear(Pinned3.Accent, FLinearColor(1.00f, 0.86f, 0.36f, 1.f)));
	TestTrue(TEXT("Pinned shared aura outline and ground values match the previous look"),
		Pinned1.GroundZ == 8.2 && Pinned1.BarHeight == 0.035f && Pinned1.SegmentOverlap == 0.08f
		&& Pinned1.OutlineExtraWidth == 2.4f && Pinned1.OutlineZDrop == 0.04f && Pinned1.RotationSpeed == 0.35f
		&& Pinned1.OutlineColor.Equals(FLinearColor(0.015f, 0.02f, 0.03f, 1.f)) && Pinned2.OutlineColor.Equals(Pinned1.OutlineColor)
		&& Pinned3.OutlineColor.Equals(Pinned1.OutlineColor) && Pinned2.GroundZ == Pinned1.GroundZ && Pinned3.GroundZ == Pinned1.GroundZ);
	TestTrue(TEXT("Aura radius grows with the stage"),
		AuraStyle(1).Radius < AuraStyle(2).Radius && AuraStyle(2).Radius < AuraStyle(3).Radius);
	TestTrue(TEXT("Aura colours differ per stage"),
		!FlowColorNear(AuraStyle(1).Accent, AuraStyle(2).Accent)
		&& !FlowColorNear(AuraStyle(2).Accent, AuraStyle(3).Accent));
	TestEqual(TEXT("Stage 0 pulse is neutral"), AuraPulse(1.23, 0, false), 1.f);
	float MinPulse = 10.f;
	float MaxPulse = 0.f;
	float MinReduced = 10.f;
	float MaxReduced = 0.f;
	for (int32 Sample = 0; Sample < 200; ++Sample)
	{
		const double At = Sample * 0.011;
		const float Pulse = AuraPulse(At, 3, false);
		const float Reduced = AuraPulse(At, 3, true);
		MinPulse = FMath::Min(MinPulse, Pulse);
		MaxPulse = FMath::Max(MaxPulse, Pulse);
		MinReduced = FMath::Min(MinReduced, Reduced);
		MaxReduced = FMath::Max(MaxReduced, Reduced);
	}
	TestTrue(TEXT("Aura pulse stays inside its amplitude"),
		MinPulse >= 1.f - AuraStyle(3).PulseAmplitude - 0.001f && MaxPulse <= 1.f + AuraStyle(3).PulseAmplitude + 0.001f);
	TestTrue(TEXT("Aura pulse moves"), MaxPulse - MinPulse > 0.1f);
	TestTrue(TEXT("Reduced Flash calms the aura pulse"),
		(MaxReduced - MinReduced) > 0.f && (MaxReduced - MinReduced) < (MaxPulse - MinPulse) * 0.5f);

	// Callout text and fades.
	TestFalse(TEXT("Stage 0 has no callout"), BuildCallout(0, 0).bShow);
	const FCallout One = BuildCallout(1, Threshold1);
	const FCallout Two = BuildCallout(2, Threshold3 - 5);
	TestTrue(TEXT("Stage 1 callout is shown"), One.bShow);
	TestEqual(TEXT("Stage 1 headline"), One.Text, FString(TEXT("IM FLUSS · STUFE 1/3")));
	TestEqual(TEXT("Stage 1 subline counts to Zugabe"), One.Subline,
		FString::Printf(TEXT("Kette %d · noch %d bis ZUGABE"), Threshold1, Threshold3 - Threshold1));
	TestEqual(TEXT("Stage 2 headline"), Two.Text, FString(TEXT("IM FLUSS · STUFE 2/3")));
	TestEqual(TEXT("Stage 2 subline counts to Zugabe"), Two.Subline, FString(TEXT("Kette 10 · noch 5 bis ZUGABE")));
	TestTrue(TEXT("Stage callout uses the aura colour"), FlowColorNear(One.Accent, AuraStyle(1).Accent) && FlowColorNear(Two.Accent, AuraStyle(2).Accent));
	TestEqual(TEXT("Callout lasts the short banner duration"), One.Duration, CalloutSeconds);
	TestFalse(TEXT("Stage 3 leaves the callout to the Zugabe banner"), BuildCallout(3, Threshold3).bShow);
	TestFalse(TEXT("Stage 3 ignores an oversized chain"), BuildCallout(3, 99).bShow);
	TestEqual(TEXT("Expired callout is invisible"), CalloutAlpha(0.f, CalloutSeconds, false), 0.f);
	TestEqual(TEXT("Finished callout is invisible"), CalloutAlpha(CalloutSeconds, CalloutSeconds, false), 0.f);
	TestEqual(TEXT("Callout is fully visible in the middle"), CalloutAlpha(CalloutSeconds * 0.5f, CalloutSeconds, false), CalloutOpacity);
	TestEqual(TEXT("Reduced Flash keeps the callout dimmer"), CalloutAlpha(CalloutSeconds * 0.5f, CalloutSeconds, true), CalloutReduceFlashOpacity);
	TestTrue(TEXT("Callout fades in"), CalloutAlpha(CalloutSeconds - 0.06f, CalloutSeconds, false) < CalloutOpacity * 0.7f);
	TestTrue(TEXT("Callout fades out"), CalloutAlpha(0.1f, CalloutSeconds, false) < CalloutOpacity * 0.4f);

	// State machine: one callout per stage-up, cleared on expiry, stage 3, drop, inactivity.
	FCalloutState State;
	AdvanceCallout(State, 0, 0, 0.016f, true);
	TestTrue(TEXT("Stage 0 keeps the callout empty"), State.Text.IsEmpty());
	AdvanceCallout(State, 1, Threshold1, 0.016f, true);
	TestEqual(TEXT("Stage-up opens the callout"), State.Text, One.Text);
	TestTrue(TEXT("Stage-up starts the full timer"), State.Remaining > CalloutSeconds - 0.05f);
	const float AfterStageUp = State.Remaining;
	AdvanceCallout(State, 1, Threshold1 + 1, 0.1f, true);
	TestTrue(TEXT("Staying in the stage does not restart the callout"), State.Remaining < AfterStageUp);
	AdvanceCallout(State, 2, Threshold3 - 5, 0.016f, true);
	TestEqual(TEXT("Next stage-up replaces the callout"), State.Text, Two.Text);
	TestTrue(TEXT("Next stage-up restarts the timer"), State.Remaining > CalloutSeconds - 0.05f);
	AdvanceCallout(State, 2, 11, 0.5f, true);
	TestFalse(TEXT("Callout stays while the timer runs"), State.Text.IsEmpty());
	AdvanceCallout(State, 2, 11, 1.0f, true);
	TestTrue(TEXT("Callout clears after its duration"), State.Text.IsEmpty() && State.Subline.IsEmpty() && State.Remaining == 0.f);
	AdvanceCallout(State, 3, Threshold3, 0.016f, true);
	TestTrue(TEXT("Stage 3 keeps the HUD clear for the Zugabe banner"), State.Text.IsEmpty());
	FCalloutState Jump;
	AdvanceCallout(Jump, 3, Threshold3, 0.016f, true);
	TestTrue(TEXT("Direct jump to stage 3 shows no stale callout"), Jump.Text.IsEmpty());
	FCalloutState Dropped;
	AdvanceCallout(Dropped, 1, Threshold1, 0.016f, true);
	AdvanceCallout(Dropped, 0, 0, 0.016f, true);
	TestTrue(TEXT("Stage drop clears the callout"), Dropped.Text.IsEmpty());
	FCalloutState DropOne;
	AdvanceCallout(DropOne, 2, Threshold3 - 5, 0.016f, true);
	AdvanceCallout(DropOne, 1, Threshold1, 0.016f, true);
	TestTrue(TEXT("Drop from stage 2 to 1 clears the stale stage text"), DropOne.Text.IsEmpty() && DropOne.LastStage == 1);
	const FProperty* ChainProperty = FindFProperty<FProperty>(AWS2PlayerPawn::StaticClass(), TEXT("FlowChainKills"));
	TestTrue(TEXT("Chain kills replicate so LAN clients show the real chain"),
		ChainProperty && ChainProperty->HasAnyPropertyFlags(CPF_Net));
	FCalloutState Inactive;
	AdvanceCallout(Inactive, 1, Threshold1, 0.016f, true);
	AdvanceCallout(Inactive, 1, Threshold1, 0.016f, false);
	TestTrue(TEXT("Shop, down phase or outcome clears the callout"), Inactive.Text.IsEmpty() && Inactive.Remaining == 0.f);
	AdvanceCallout(Inactive, 1, Threshold1, 0.016f, true);
	TestTrue(TEXT("Returning at the same stage does not repeat the callout"), Inactive.Text.IsEmpty());
	AdvanceCallout(Inactive, 2, Threshold3 - 5, 0.016f, true);
	TestTrue(TEXT("The next stage-up after a pause shows the callout again"), !Inactive.Text.IsEmpty());
	FCalloutState Rerun;
	AdvanceCallout(Rerun, 1, Threshold1, 0.016f, true);
	Rerun = FCalloutState();
	TestTrue(TEXT("New run resets the callout state"), Rerun.Text.IsEmpty() && Rerun.LastStage == 0 && Rerun.Remaining == 0.f);

	// HUD model renders the callout on desktop and touch and hides it outside combat.
	{
		const bool bWasReduceFlash = WS2InterfaceStyle::ReduceFlashEnabled();
		WS2InterfaceStyle::SetReduceFlashEnabled(false);
		FWS2RunState Model;
		Model.Outcome = EWS2RunOutcome::InProgress;
		Model.bWaveActive = true;
		Model.FlowStage = 1;
		Model.FlowCalloutText = One.Text;
		Model.FlowCalloutSubline = One.Subline;
		Model.FlowCalloutColor = One.Accent;
		Model.FlowCalloutDuration = CalloutSeconds;
		Model.FlowCalloutTime = CalloutSeconds * 0.5f;
		TSharedPtr<FWS2RunState> DesktopModel = MakeShared<FWS2RunState>(Model);
		TSharedPtr<FWS2RunState> MobileModel = MakeShared<FWS2RunState>(Model);
		TSharedRef<SWS2Hud> DesktopHud = SNew(SWS2Hud).State(DesktopModel).MobileLayout(false);
		TSharedRef<SWS2Hud> MobileHud = SNew(SWS2Hud).State(MobileModel).MobileLayout(true);
		TestTrue(TEXT("Desktop HUD shows the flow callout"), DesktopHud->IsFlowCalloutVisible());
		TestEqual(TEXT("Desktop callout headline"), DesktopHud->GetFlowCalloutTextForTest(), One.Text);
		TestEqual(TEXT("Desktop callout subline"), DesktopHud->GetFlowCalloutSublineForTest(), One.Subline);
		TestTrue(TEXT("Callout colour matches the aura accent"), FlowColorNear(DesktopHud->GetFlowCalloutColorForTest(), One.Accent));
		TestTrue(TEXT("Callout alpha uses the full opacity"), FMath::IsNearlyEqual(DesktopHud->GetFlowCalloutColorForTest().A, CalloutOpacity, 0.01f));
		TestTrue(TEXT("Touch HUD shows the flow callout"), MobileHud->IsFlowCalloutVisible());
		TestEqual(TEXT("Touch callout headline"), MobileHud->GetFlowCalloutTextForTest(), One.Text);

		WS2InterfaceStyle::SetReduceFlashEnabled(true);
		TSharedPtr<FWS2RunState> ReducedModel = MakeShared<FWS2RunState>(Model);
		TSharedRef<SWS2Hud> ReducedHud = SNew(SWS2Hud).State(ReducedModel).MobileLayout(false);
		TestTrue(TEXT("Reduced Flash dims the callout"),
			FMath::IsNearlyEqual(ReducedHud->GetFlowCalloutColorForTest().A, CalloutReduceFlashOpacity, 0.01f));
		WS2InterfaceStyle::SetReduceFlashEnabled(bWasReduceFlash);

		// Single activity rule: the controller clears the timer through
		// IsCalloutActive; the HUD itself only reads FlowCalloutTime and never
		// re-checks shop, down or wave flags.
		FCalloutState InactiveCallout;
		AdvanceCallout(InactiveCallout, 1, Threshold1, 0.016f, true);
		AdvanceCallout(InactiveCallout, 1, Threshold1, 0.016f, false);
		TestTrue(TEXT("Inactive controller state clears the timer and text"),
			InactiveCallout.Remaining == 0.f && InactiveCallout.Text.IsEmpty());
		TSharedPtr<FWS2RunState> ClearedModel = MakeShared<FWS2RunState>(Model);
		ClearedModel->FlowCalloutTime = InactiveCallout.Remaining;
		ClearedModel->FlowCalloutText = InactiveCallout.Text;
		ClearedModel->FlowCalloutSubline = InactiveCallout.Subline;
		ClearedModel->FlowCalloutDuration = InactiveCallout.Duration;
		TSharedRef<SWS2Hud> ClearedHud = SNew(SWS2Hud).State(ClearedModel).MobileLayout(false);
		TestFalse(TEXT("Callout with a cleared timer is hidden"), ClearedHud->IsFlowCalloutVisible());
		TestEqual(TEXT("Hidden callout has no alpha"), ClearedHud->GetFlowCalloutColorForTest().A, 0.f);
		TestTrue(TEXT("Hidden callout has no text"), ClearedHud->GetFlowCalloutTextForTest().IsEmpty());
		TSharedPtr<FWS2RunState> FlaggedModel = MakeShared<FWS2RunState>(Model);
		FlaggedModel->bShopOpen = true;
		FlaggedModel->bPlayerDown = true;
		TSharedRef<SWS2Hud> FlaggedHud = SNew(SWS2Hud).State(FlaggedModel).MobileLayout(false);
		TestTrue(TEXT("HUD visibility depends only on FlowCalloutTime, not on shop or down flags"),
			FlaggedHud->IsFlowCalloutVisible());
		TSharedPtr<FWS2RunState> ExpiredModel = MakeShared<FWS2RunState>(Model);
		ExpiredModel->FlowCalloutTime = 0.f;
		TSharedRef<SWS2Hud> ExpiredHud = SNew(SWS2Hud).State(ExpiredModel).MobileLayout(false);
		TestFalse(TEXT("Expired callout is hidden even with text left"), ExpiredHud->IsFlowCalloutVisible());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2FlowFeelAuraTest, "WS2.Combat.Flow.FeelWorldAura",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2FlowFeelAuraTest::RunTest(const FString& Parameters)
{
	using namespace WS2FlowFeel;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("flow test world"), World))
	{
		return false;
	}
	struct FFlowFeelWorldCleanup
	{
		UWorld* World = nullptr;
		~FFlowFeelWorldCleanup()
		{
			if (World) { World->DestroyWorld(false); }
		}
	} Cleanup{ World };
	AWS2GameState* Net = World->SpawnActor<AWS2GameState>();
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>(FVector(1200.f, -400.f, 42.f), FRotator::ZeroRotator);
	if (!TestTrue(TEXT("flow world actors exist"), Net && Pawn))
	{
		return false;
	}
	World->SetGameState(Net);
	Net->Outcome = EWS2RunOutcome::InProgress;
	Net->bRunStarted = true;
	Net->bWaveActive = false;
	FWS2FlowFeelTestAccess::UpdateAura(*Pawn);
	TestNull(TEXT("Idle wave builds no aura meshes"), FWS2FlowFeelTestAccess::Accent(*Pawn));

	Net->bWaveActive = true;
	FWS2FlowFeelTestAccess::UpdateAura(*Pawn);
	TestNull(TEXT("Stage 0 keeps the aura hidden"), FWS2FlowFeelTestAccess::Accent(*Pawn));

	for (int32 Guard = 0; Guard < 20 && Pawn->GetFlowStage() < 1; ++Guard)
	{
		Pawn->RegisterFlowKill(false, false);
	}
	TestEqual(TEXT("Pawn reaches Flow stage 1"), Pawn->GetFlowStage(), 1);
	TestEqual(TEXT("Pawn counts the chain kills"), Pawn->GetFlowChainKills(), WS2StageOne::FlowThresholdForStage(1));
	FWS2FlowFeelTestAccess::UpdateAura(*Pawn);
	UInstancedStaticMeshComponent* Accent = FWS2FlowFeelTestAccess::Accent(*Pawn);
	UInstancedStaticMeshComponent* Outline = FWS2FlowFeelTestAccess::Outline(*Pawn);
	if (!TestTrue(TEXT("Stage 1 builds both aura layers"), Accent && Outline))
	{
		return false;
	}
	const int32 Stage1Count = Accent->GetInstanceCount();
	TestEqual(TEXT("Stage 1 draws every arc bar from the aura table"), Stage1Count,
		AuraStyle(1).ArcCount * AuraStyle(1).SegmentsPerArc);
	TestEqual(TEXT("Outline backs every accent bar"), Outline->GetInstanceCount(), Stage1Count);
	TestTrue(TEXT("Aura sits on the ground height from the aura table"),
		FMath::IsNearlyEqual(Outline->GetComponentLocation().Z, AuraStyle(1).GroundZ, 0.001));
	TestTrue(TEXT("Aura follows the pawn"), FVector::Dist2D(Outline->GetComponentLocation(), Pawn->GetActorLocation()) < 1.f);
	UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Accent->GetMaterial(0));
	TestNotNull(TEXT("Aura uses a tinted material instance"), Paint);
	if (Paint)
	{
		TestTrue(TEXT("Stage 1 aura uses the blue accent"), FlowColorNear(Paint->K2_GetVectorParameterValue(TEXT("Color")), AuraStyle(1).Accent));
	}
	UMaterialInstanceDynamic* OutlinePaint = Cast<UMaterialInstanceDynamic>(Outline->GetMaterial(0));
	TestNotNull(TEXT("Outline uses a tinted material instance"), OutlinePaint);
	if (OutlinePaint)
	{
		TestTrue(TEXT("Outline colour comes from the aura table"),
			FlowColorNear(OutlinePaint->K2_GetVectorParameterValue(TEXT("Color")), AuraStyle(1).OutlineColor));
	}
	FTransform AccentBar;
	FTransform OutlineBar;
	if (TestTrue(TEXT("Aura bars expose their transforms"),
		Accent->GetInstanceTransform(0, AccentBar, false) && Outline->GetInstanceTransform(0, OutlineBar, false)))
	{
		const FAuraStyle& Stage1 = AuraStyle(1);
		TestTrue(TEXT("Bar width comes from the aura table"),
			FMath::IsNearlyEqual(AccentBar.GetScale3D().Y * 100.0, static_cast<double>(Stage1.BarWidth), 0.01));
		TestTrue(TEXT("Outline width comes from the aura table"),
			FMath::IsNearlyEqual((OutlineBar.GetScale3D().Y - AccentBar.GetScale3D().Y) * 100.0, static_cast<double>(Stage1.OutlineExtraWidth), 0.01));
		TestTrue(TEXT("Outline Z drop comes from the aura table"),
			FMath::IsNearlyEqual(AccentBar.GetLocation().Z - OutlineBar.GetLocation().Z, static_cast<double>(Stage1.OutlineZDrop), 0.01));
		TestTrue(TEXT("Bar height comes from the aura table"),
			FMath::IsNearlyEqual(AccentBar.GetScale3D().Z, static_cast<double>(Stage1.BarHeight), 0.001));
	}

	for (int32 Guard = 0; Guard < 30 && Pawn->GetFlowStage() < 2; ++Guard)
	{
		Pawn->RegisterFlowKill(false, false);
	}
	TestEqual(TEXT("Pawn reaches Flow stage 2"), Pawn->GetFlowStage(), 2);
	FWS2FlowFeelTestAccess::UpdateAura(*Pawn);
	const int32 Stage2Count = Accent->GetInstanceCount();
	TestEqual(TEXT("Stage 2 draws every arc bar from the aura table"), Stage2Count,
		AuraStyle(2).ArcCount * AuraStyle(2).SegmentsPerArc);
	TestEqual(TEXT("Outline follows the stage 2 count"), Outline->GetInstanceCount(), Stage2Count);
	if (Paint)
	{
		TestTrue(TEXT("Stage 2 aura uses the orange accent"), FlowColorNear(Paint->K2_GetVectorParameterValue(TEXT("Color")), AuraStyle(2).Accent));
	}
	if (OutlinePaint)
	{
		TestTrue(TEXT("Stage 2 outline colour comes from the aura table"),
			FlowColorNear(OutlinePaint->K2_GetVectorParameterValue(TEXT("Color")), AuraStyle(2).OutlineColor));
	}

	Net->bShopOpen = true;
	FWS2FlowFeelTestAccess::UpdateAura(*Pawn);
	TestEqual(TEXT("Shop hides the accent layer"), Accent->GetInstanceCount(), 0);
	TestEqual(TEXT("Shop hides the outline layer"), Outline->GetInstanceCount(), 0);
	TestEqual(TEXT("Hidden aura resets its stage"), FWS2FlowFeelTestAccess::AuraStage(*Pawn), 0);
	Net->bShopOpen = false;
	FWS2FlowFeelTestAccess::UpdateAura(*Pawn);
	TestEqual(TEXT("Aura returns after the shop"), Accent->GetInstanceCount(), Stage2Count);

	Net->Outcome = EWS2RunOutcome::Defeat;
	FWS2FlowFeelTestAccess::UpdateAura(*Pawn);
	TestEqual(TEXT("Run outcome hides the aura"), Accent->GetInstanceCount(), 0);
	Net->Outcome = EWS2RunOutcome::InProgress;

	for (int32 Guard = 0; Guard < 40 && Pawn->GetFlowStage() < 3; ++Guard)
	{
		Pawn->RegisterFlowKill(false, false);
	}
	TestEqual(TEXT("Pawn reaches Flow stage 3"), Pawn->GetFlowStage(), 3);
	FWS2FlowFeelTestAccess::UpdateAura(*Pawn);
	const int32 Stage3Count = Accent->GetInstanceCount();
	TestEqual(TEXT("Stage 3 draws every ring bar and crown pip from the aura table"), Stage3Count,
		AuraStyle(3).ArcCount * AuraStyle(3).SegmentsPerArc + AuraStyle(3).CrownPips);
	TestEqual(TEXT("Outline follows the stage 3 count"), Outline->GetInstanceCount(), Stage3Count);
	FTransform PipBar;
	if (TestTrue(TEXT("Crown pip transform is available"),
		Stage3Count > AuraStyle(3).CrownPips && Accent->GetInstanceTransform(Stage3Count - 1, PipBar, false)))
	{
		TestTrue(TEXT("Crown pip width comes from the aura table"),
			FMath::IsNearlyEqual(PipBar.GetScale3D().Y * 100.0, static_cast<double>(AuraStyle(3).PipWidth), 0.01));
	}
	if (Paint)
	{
		TestTrue(TEXT("Stage 3 aura uses the gold accent"), FlowColorNear(Paint->K2_GetVectorParameterValue(TEXT("Color")), AuraStyle(3).Accent));
	}
	if (OutlinePaint)
	{
		TestTrue(TEXT("Stage 3 outline colour comes from the aura table"),
			FlowColorNear(OutlinePaint->K2_GetVectorParameterValue(TEXT("Color")), AuraStyle(3).OutlineColor));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2HudTextMemoTest, "WS2.HUD.Text.MemoizedRebuilds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2HudTextMemoTest::RunTest(const FString& Parameters)
{
	TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>();
	Model->Status = TEXT("WELLE 2");
	Model->Materials = 12;
	Model->AvgFps = 59.4f;
	Model->bBossAlive = true;
	Model->BossName = TEXT("Der Wächter");
	Model->BossSignatureName = TEXT("Bresche");
	Model->BossPhase = 2;
	Model->BossHpPct = 0.75f;
	Model->PreviewHeadline = TEXT("WELLE 3 · SCHWARM");
	Model->PreviewDetail = TEXT("SCHWARM: viele leichte Gegner.");
	Model->UpgradeBannerTime = 2.f;
	Model->UpgradeBannerSubline = TEXT("Schaden +20%");
	Model->UpgradeBannerPips = 2;
	Model->BuildBar.Buffs.Add({TEXT("ANGRIFF"), 4.21f});
	TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(Model).MobileLayout(false);

	auto TotalRebuilds = [&Hud]()
	{
		int32 Total = 0;
		for (int32 Index = 0; Index < 8; ++Index) Total += Hud->GetTextMemoRebuildCountForTest(Index);
		return Total;
	};
	auto PaintAll = [&Hud]()
	{
		Hud->GetStatusTextForTest();
		Hud->GetBossTextForTest();
		Hud->GetBuildBuffsTextForTest();
		Hud->GetFpsTextForTest();
		Hud->GetMaterialsTextForTest();
		Hud->GetUpgradeBannerDetailTextForTest();
		Hud->GetWavePreviewHeadlineTextForTest();
		Hud->GetWavePreviewDetailTextForTest();
	};

	// First paint: every text is built once and equals the painted text.
	TestEqual(TEXT("Status shows the wave line"), Hud->GetStatusTextForTest(), FString(TEXT("WELLE 2")));
	const FString Boss = Hud->GetBossTextForTest();
	TestTrue(TEXT("Boss line names boss, phase and hp"), Boss.Contains(TEXT("Der Wächter"))
		&& Boss.Contains(TEXT("PHASE 2")) && Boss.Contains(TEXT("75%")));
	TestEqual(TEXT("Buff line keeps the shown tenths"), Hud->GetBuildBuffsTextForTest(),
		FString(TEXT("BUFFS · ANGRIFF 4,3 s")));
	TestEqual(TEXT("FPS line shows whole frames"), Hud->GetFpsTextForTest(), FString(TEXT("59")));
	TestEqual(TEXT("Material line shows the count"), Hud->GetMaterialsTextForTest(), FString(TEXT("12")));
	TestTrue(TEXT("Upgrade detail shows subline and pips"),
		Hud->GetUpgradeBannerDetailTextForTest().Contains(TEXT("Schaden +20%")));
	TestEqual(TEXT("Preview headline equals the state text"), Hud->GetWavePreviewHeadlineTextForTest(), Model->PreviewHeadline);
	TestEqual(TEXT("Preview detail equals the state text"), Hud->GetWavePreviewDetailTextForTest(), Model->PreviewDetail);
	TestEqual(TEXT("First paint builds each of the eight texts once"), TotalRebuilds(), 8);

	// Repeated paints with unchanged values rebuild nothing.
	for (int32 Pass = 0; Pass < 5; ++Pass)
	{
		PaintAll();
	}
	TestEqual(TEXT("Unchanged paints rebuild no text"), TotalRebuilds(), 8);

	// Each changed value rebuilds only its own text.
	Model->Materials = 13;
	TestEqual(TEXT("Changed materials rebuild the material line"), Hud->GetMaterialsTextForTest(), FString(TEXT("13")));
	TestEqual(TEXT("Only the material line rebuilt"), TotalRebuilds(), 9);
	Model->AvgFps = 60.2f;
	TestEqual(TEXT("Changed frame rate rebuilds the FPS line"), Hud->GetFpsTextForTest(), FString(TEXT("60")));
	TestEqual(TEXT("Only the FPS line rebuilt"), TotalRebuilds(), 10);
	Model->Status = TEXT("WELLE 3");
	TestEqual(TEXT("Changed status rebuilds the status line"), Hud->GetStatusTextForTest(), FString(TEXT("WELLE 3")));
	TestEqual(TEXT("Only the status line rebuilt"), TotalRebuilds(), 11);
	Model->BossHpPct = 0.5f;
	TestTrue(TEXT("Changed boss hp rebuilds the boss line"), Hud->GetBossTextForTest().Contains(TEXT("50%")));
	TestEqual(TEXT("Only the boss line rebuilt"), TotalRebuilds(), 12);

	// Buffs rebuild only when a shown tenth changes.
	const FString BuffLine = Hud->GetBuildBuffsTextForTest();
	const int32 BuffBuilds = Hud->GetTextMemoRebuildCountForTest(2);
	Model->BuildBar.Buffs[0].SecondsLeft = 4.29f;
	TestEqual(TEXT("Same shown tenth keeps the buff line"), Hud->GetBuildBuffsTextForTest(), BuffLine);
	TestEqual(TEXT("Buff line not rebuilt for the same shown tenth"), Hud->GetTextMemoRebuildCountForTest(2), BuffBuilds);
	Model->BuildBar.Buffs[0].SecondsLeft = 4.31f;
	TestTrue(TEXT("Next shown tenth rebuilds the buff line"), Hud->GetBuildBuffsTextForTest().Contains(TEXT("4,4 s")));
	TestEqual(TEXT("Buff line rebuilt once"), Hud->GetTextMemoRebuildCountForTest(2), BuffBuilds + 1);
	Model->BuildBar.Buffs.Reset();
	TestEqual(TEXT("Empty buff list rebuilds to empty text"), Hud->GetBuildBuffsTextForTest(), FString());
	TestEqual(TEXT("Buff line rebuilt for the empty list"), Hud->GetTextMemoRebuildCountForTest(2), BuffBuilds + 2);

	// Preview texts rebuild independently.
	const int32 HeadlineBuilds = Hud->GetTextMemoRebuildCountForTest(6);
	const int32 DetailBuilds = Hud->GetTextMemoRebuildCountForTest(7);
	Model->PreviewHeadline = TEXT("WELLE 4 · FERNKAMPF");
	TestEqual(TEXT("Changed preview headline rebuilds the headline"), Hud->GetWavePreviewHeadlineTextForTest(), Model->PreviewHeadline);
	TestEqual(TEXT("Preview detail is not rebuilt with the headline"), Hud->GetTextMemoRebuildCountForTest(7), DetailBuilds);
	TestEqual(TEXT("Preview headline rebuilt once"), Hud->GetTextMemoRebuildCountForTest(6), HeadlineBuilds + 1);
	Model->PreviewDetail = TEXT("FERNKAMPF: Fernkämpfer dominieren.");
	TestEqual(TEXT("Changed preview detail rebuilds the detail"), Hud->GetWavePreviewDetailTextForTest(), Model->PreviewDetail);
	TestEqual(TEXT("Preview detail rebuilt once"), Hud->GetTextMemoRebuildCountForTest(7), DetailBuilds + 1);

	// Upgrade banner detail follows subline, pips and visibility.
	const FString UpgradeLine = Hud->GetUpgradeBannerDetailTextForTest();
	const int32 UpgradeBuilds = Hud->GetTextMemoRebuildCountForTest(5);
	Model->UpgradeBannerSubline = TEXT("Tempo +10%");
	const FString ChangedUpgrade = Hud->GetUpgradeBannerDetailTextForTest();
	TestTrue(TEXT("Changed subline rebuilds the upgrade detail"),
		ChangedUpgrade.Contains(TEXT("Tempo +10%")) && ChangedUpgrade != UpgradeLine);
	TestEqual(TEXT("Upgrade detail rebuilt once"), Hud->GetTextMemoRebuildCountForTest(5), UpgradeBuilds + 1);
	Model->UpgradeBannerTime = 0.f;
	TestEqual(TEXT("Hidden banner rebuilds to empty detail"), Hud->GetUpgradeBannerDetailTextForTest(), FString());
	TestEqual(TEXT("Upgrade detail rebuilt for hiding"), Hud->GetTextMemoRebuildCountForTest(5), UpgradeBuilds + 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2HudPanelCycleTest, "WS2.HUD.Text.PanelCyclesKeepMemoizedStrings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2HudPanelCycleTest::RunTest(const FString& Parameters)
{
	TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>();
	Model->Status = TEXT("WELLE 4");
	Model->Materials = 25;
	Model->AvgFps = 58.3f;
	Model->bBossAlive = true;
	Model->BossName = TEXT("Die Glocke");
	Model->BossSignatureName = TEXT("Sturm");
	Model->BossPhase = 1;
	Model->BossHpPct = 0.42f;
	Model->PreviewHeadline = TEXT("WELLE 5 · KESSEL");
	Model->PreviewDetail = TEXT("KESSEL: enge Gassen.");
	Model->UpgradeBannerTime = 1.5f;
	Model->UpgradeBannerSubline = TEXT("Panzer +15%");
	Model->UpgradeBannerPips = 1;
	Model->BuildBar.Buffs.Add({TEXT("TEMPO"), 2.04f});
	Model->BuildBar.Buffs.Add({TEXT("PANZER"), 7.45f});

	// Order: status, boss, buffs, fps, materials, upgrade detail, preview headline, preview detail.
	const auto Paint = [](const TSharedRef<SWS2Hud>& Hud)
	{
		TArray<FString> Texts;
		Texts.Add(Hud->GetStatusTextForTest());
		Texts.Add(Hud->GetBossTextForTest());
		Texts.Add(Hud->GetBuildBuffsTextForTest());
		Texts.Add(Hud->GetFpsTextForTest());
		Texts.Add(Hud->GetMaterialsTextForTest());
		Texts.Add(Hud->GetUpgradeBannerDetailTextForTest());
		Texts.Add(Hud->GetWavePreviewHeadlineTextForTest());
		Texts.Add(Hud->GetWavePreviewDetailTextForTest());
		return Texts;
	};

	TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(Model).MobileLayout(false);
	const TArray<FString> Initial = Paint(Hud);

	// A brand-new HUD builds every text from scratch: its output is the ground
	// truth that the memoized HUD must match after every panel change.
	const auto ExpectFreshOutput = [this, &Hud, &Model, &Paint](const TCHAR* Step)
	{
		TSharedRef<SWS2Hud> Fresh = SNew(SWS2Hud).State(Model).MobileLayout(false);
		const TArray<FString> Expected = Paint(Fresh);
		const TArray<FString> Actual = Paint(Hud);
		TestEqual(*FString::Printf(TEXT("%s: eight texts"), Step), Actual.Num(), 8);
		for (int32 Index = 0; Index < 8 && Index < Actual.Num() && Index < Expected.Num(); ++Index)
		{
			TestEqual(*FString::Printf(TEXT("%s: memoized text %d equals a fresh build"), Step, Index),
				Actual[Index], Expected[Index]);
		}
		for (int32 Index = 0; Index < 8; ++Index)
		{
			TestEqual(*FString::Printf(TEXT("%s: fresh HUD built text %d once"), Step, Index),
				Fresh->GetTextMemoRebuildCountForTest(Index), 1);
		}
		return Actual;
	};

	ExpectFreshOutput(TEXT("Panels closed"));

	// Shop opens: the panel flag changes and the shown texts stay exactly the same.
	Model->bShopOpen = true;
	TArray<FString> Shown = ExpectFreshOutput(TEXT("Shop opened"));
	for (int32 Index = 0; Index < 8 && Index < Shown.Num() && Index < Initial.Num(); ++Index)
	{
		TestEqual(*FString::Printf(TEXT("Shop opened: text %d unchanged"), Index), Shown[Index], Initial[Index]);
	}

	// Purchases inside the open shop change visible values.
	Model->Materials = 18;
	Model->BuildBar.Buffs[0].SecondsLeft = 3.96f;
	Model->PreviewHeadline = TEXT("WELLE 5 · KESSEL · ELITE");
	Model->UpgradeBannerTime = 2.5f;
	Model->UpgradeBannerSubline = TEXT("Panzer +30%");
	Shown = ExpectFreshOutput(TEXT("Shop open, values changed"));
	TestEqual(TEXT("Shop open: materials text shows the purchase"), Shown[4], FString(TEXT("18")));
	TestTrue(TEXT("Shop open: buff line shows the new shown tenths"),
		Shown[2].Contains(TEXT("TEMPO 4,0 s")) && Shown[2].Contains(TEXT("PANZER 7,5 s")));
	TestEqual(TEXT("Shop open: preview headline shows the new wave"), Shown[6], Model->PreviewHeadline);
	TestEqual(TEXT("Shop open: unchanged status text keeps its string"), Shown[0], Initial[0]);

	// Shop closes: the current values stay in place.
	Model->bShopOpen = false;
	ExpectFreshOutput(TEXT("Shop closed"));

	// Result panel opens and closes: the texts must stay identical.
	Model->Outcome = EWS2RunOutcome::Victory;
	Shown = ExpectFreshOutput(TEXT("Result opened"));
	TestEqual(TEXT("Result open: materials text stays"), Shown[4], FString(TEXT("18")));
	TestTrue(TEXT("Result open: buff line stays"), Shown[2].Contains(TEXT("TEMPO 4,0 s")));
	Model->Outcome = EWS2RunOutcome::InProgress;
	Shown = ExpectFreshOutput(TEXT("Result closed"));
	TestEqual(TEXT("Result closed: materials text stays"), Shown[4], FString(TEXT("18")));
	TestEqual(TEXT("Result closed: preview headline stays"), Shown[6], Model->PreviewHeadline);

	// Repeated panel cycles without value changes must not rebuild any text.
	int32 BuildsBefore = 0;
	for (int32 Index = 0; Index < 8; ++Index)
	{
		BuildsBefore += Hud->GetTextMemoRebuildCountForTest(Index);
	}
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		Model->bShopOpen = true;
		Paint(Hud);
		Model->bShopOpen = false;
		Paint(Hud);
		Model->Outcome = EWS2RunOutcome::Defeat;
		Paint(Hud);
		Model->Outcome = EWS2RunOutcome::InProgress;
		Paint(Hud);
	}
	int32 BuildsAfter = 0;
	for (int32 Index = 0; Index < 8; ++Index)
	{
		BuildsAfter += Hud->GetTextMemoRebuildCountForTest(Index);
	}
	TestEqual(TEXT("Panel cycles alone rebuild no text"), BuildsAfter, BuildsBefore);
	ExpectFreshOutput(TEXT("After panel cycles"));
	return true;
}
#endif
