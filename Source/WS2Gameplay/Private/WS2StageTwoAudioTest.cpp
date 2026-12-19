#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Audio.h"
#include "WS2AudioMix.h"
#include "WS2AudioPalette.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2StageTwoCuesTest, "WS2.Audio.StageTwo.CuePalette",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2StageTwoCuesTest::RunTest(const FString& Parameters)
{
	using namespace WS2Audio;
	const ESfx Cues[] = {
		ESfx::FlowStageUp, ESfx::ZugabeReady, ESfx::ZugabeSpent,
		ESfx::ContractChosen, ESfx::ContractFulfilled, ESfx::ContractFailed,
		ESfx::BountySpawn, ESfx::BountyKill, ESfx::BountyMiss,
		ESfx::ArenaKill, ESfx::BrescheBreak, ESfx::BrescheShatter};
	const TCHAR* Names[] = {
		TEXT("flow_stage_up"), TEXT("zugabe_ready"), TEXT("zugabe_spent"),
		TEXT("contract_chosen"), TEXT("contract_fulfilled"), TEXT("contract_failed"),
		TEXT("bounty_spawn"), TEXT("bounty_kill"), TEXT("bounty_miss"),
		TEXT("arena_kill"), TEXT("bresche_break"), TEXT("bresche_shatter")};
	static_assert(UE_ARRAY_COUNT(Cues) == UE_ARRAY_COUNT(Names), TEXT("cue/name table mismatch"));
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Cues)); ++Index)
	{
		const ESfx Cue = Cues[Index];
		TestEqual(*FString::Printf(TEXT("cue %d trace name"), Index), FString(Detail::CueName(Cue)), FString(Names[Index]));
		TestFalse(*FString::Printf(TEXT("cue %d is not a weapon shot cadence"), Index), Detail::IsWeaponCue(Cue));
		TArray<TArray<int16>> Takes;
		for (int32 Variation = 0; Variation < Palette::VariationCount; ++Variation)
		{
			TArray<int16> Pcm;
			Palette::Generate(Cue, Variation, Pcm);
			int32 Peak = 0;
			for (const int16 Sample : Pcm)
			{
				Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Sample)));
			}
			TestTrue(*FString::Printf(TEXT("cue %d take %d has audible samples"), Index, Variation), !Pcm.IsEmpty() && Peak >= 512);
			TestTrue(*FString::Printf(TEXT("cue %d take %d stays under 0.7 s"), Index, Variation),
				static_cast<float>(Pcm.Num()) / Palette::SampleRate <= 0.7f);
			TestFalse(*FString::Printf(TEXT("cue %d take %d is distinct"), Index, Variation), Takes.Contains(Pcm));
			Takes.Add(MoveTemp(Pcm));
		}
	}

	TestTrue(TEXT("contract fulfilled outranks every other kill highlight"), KillHighlightCue(true, true, true, true) == ESfx::ContractFulfilled);
	TestTrue(TEXT("bounty kill is second"), KillHighlightCue(false, true, true, true) == ESfx::BountyKill);
	TestTrue(TEXT("arena kill is third"), KillHighlightCue(false, false, true, true) == ESfx::ArenaKill);
	TestTrue(TEXT("bounty miss is fourth"), KillHighlightCue(false, false, false, true) == ESfx::BountyMiss);
	TestTrue(TEXT("no highlight falls back to the regular kill cue"), KillHighlightCue(false, false, false, false) == ESfx::Kill);
	return true;
}
#endif
