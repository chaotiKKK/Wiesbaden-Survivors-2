#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WS2StageThreeAudio.h"

namespace
{
	double Stage3TestRms(const TArray<int16>& Pcm, int32 Channel, int32 Channels)
	{
		double Sum = 0.0;
		int32 Count = 0;
		for (int32 Index = Channel; Index < Pcm.Num(); Index += Channels)
		{
			const double Value = Pcm[Index];
			Sum += Value * Value;
			++Count;
		}
		return Count > 0 ? FMath::Sqrt(Sum / Count) : 0.0;
	}

	int32 Stage3TestPeak(const TArray<int16>& Pcm)
	{
		int32 Peak = 0;
		for (const int16 Sample : Pcm)
		{
			Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Sample)));
		}
		return Peak;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2StageThreeAudioTest, "WS2.Audio.StageThree.ProceduralLayer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2StageThreeAudioTest::RunTest(const FString& Parameters)
{
	using namespace WS2StageThreeAudio;
	static_assert(CueCount == 12, TEXT("expected twelve stage-three cues"));
	const TCHAR* ExpectedNames[] = {
		TEXT("footstep_thud"), TEXT("stride_rustle"), TEXT("gear_rattle"), TEXT("dash_whoosh"),
		TEXT("player_hit"), TEXT("weapon_raise"), TEXT("weapon_action"), TEXT("enemy_chitter"),
		TEXT("enemy_swing"), TEXT("wave_clear"), TEXT("heartbeat"), TEXT("timer_tick")};
	TSet<FString> UniqueNames;
	for (int32 CueIndex = 0; CueIndex < CueCount; ++CueIndex)
	{
		const ECue Cue = static_cast<ECue>(CueIndex);
		const FString Name(CueName(Cue));
		TestEqual(*FString::Printf(TEXT("cue %d trace name"), CueIndex), Name, FString(ExpectedNames[CueIndex]));
		TestFalse(*FString::Printf(TEXT("cue %d name is unique"), CueIndex), UniqueNames.Contains(Name));
		UniqueNames.Add(Name);

		TArray<TArray<int16>> Takes;
		for (int32 Variation = 0; Variation < VariationCount; ++Variation)
		{
			TArray<int16> Pcm;
			Generate(Cue, Variation, Pcm);
			const int32 Peak = Stage3TestPeak(Pcm);
			const double Rms = Stage3TestRms(Pcm, 0, 1);
			TestTrue(*FString::Printf(TEXT("cue %d take %d is audible"), CueIndex, Variation), !Pcm.IsEmpty() && Peak >= 1600);
			TestTrue(*FString::Printf(TEXT("cue %d take %d has body"), CueIndex, Variation), Rms >= 200.0);
			TestTrue(*FString::Printf(TEXT("cue %d take %d is short one-shot"), CueIndex, Variation),
				static_cast<float>(Pcm.Num()) / SampleRate <= 0.70f);
			TestTrue(*FString::Printf(TEXT("cue %d take %d stays bounded"), CueIndex, Variation), Peak <= 32767);
			TestFalse(*FString::Printf(TEXT("cue %d take %d differs from earlier takes"), CueIndex, Variation), Takes.Contains(Pcm));
			Takes.Add(MoveTemp(Pcm));
		}
		TArray<int16> Wrapped;
		Generate(Cue, VariationCount, Wrapped);
		TestTrue(*FString::Printf(TEXT("cue %d wraps variation index"), CueIndex), Takes.Num() > 0 && Wrapped == Takes[0]);
	}

	// Ambience bed: stereo, bounded, periodic, seamless and reactive.
	constexpr int32 Rate = SampleRate;
	TArray<int16> Calm;
	GenerateAmbience(Calm, Rate, 0.f, 0.f, 0.f);
	TArray<int16> Combat;
	GenerateAmbience(Combat, Rate, 1.f, 0.f, 0.f);
	TArray<int16> Boss;
	GenerateAmbience(Boss, Rate, 0.f, 1.f, 0.f);
	TArray<int16> Interior;
	GenerateAmbience(Interior, Rate, 0.f, 0.f, 1.f);
	TestEqual(TEXT("ambience is stereo interleaved"), Calm.Num(), Rate * 2);
	const double CalmRms = Stage3TestRms(Calm, 0, 2);
	const double CombatRms = Stage3TestRms(Combat, 0, 2);
	const double BossRms = Stage3TestRms(Boss, 0, 2);
	const double InteriorRms = Stage3TestRms(Interior, 0, 2);
	TestTrue(TEXT("calm ambience is audible"), CalmRms > 200.0);
	TestTrue(TEXT("combat pressure adds energy"), CombatRms > CalmRms * 1.08);
	TestTrue(TEXT("boss pressure adds energy"), BossRms > CalmRms * 1.08);
	TestTrue(TEXT("interior shop/pause ducks the park bed"), InteriorRms < CalmRms * 0.85);
	TestTrue(TEXT("ambience stays under full scale"), Stage3TestPeak(Calm) < 32767
		&& Stage3TestPeak(Combat) < 32767 && Stage3TestPeak(Boss) < 32767);
	double ChannelGap = 0.0;
	for (int32 Frame = 0; Frame < Rate; ++Frame)
	{
		ChannelGap += FMath::Abs(static_cast<double>(Calm[Frame * 2]) - static_cast<double>(Calm[Frame * 2 + 1]));
	}
	ChannelGap /= Rate;
	TestTrue(TEXT("ambience has a wide stereo field"), ChannelGap > 300.0);

	TArray<int16> Seam;
	GenerateAmbience(Seam, 128, 0.4f, 0.2f, 0.f, UWS2AtmosphereWave::LoopFrames - 64);
	int32 LargestDelta = 0;
	for (int32 Frame = 1; Frame < 128; ++Frame)
	{
		for (int32 Channel = 0; Channel < 2; ++Channel)
		{
			LargestDelta = FMath::Max(LargestDelta, FMath::Abs(static_cast<int32>(Seam[Frame * 2 + Channel])
				- static_cast<int32>(Seam[(Frame - 1) * 2 + Channel])));
		}
	}
	int32 SeamDelta = 0;
	for (int32 Channel = 0; Channel < 2; ++Channel)
	{
		SeamDelta = FMath::Max(SeamDelta, FMath::Abs(static_cast<int32>(Seam[64 * 2 + Channel])
			- static_cast<int32>(Seam[63 * 2 + Channel])));
	}
	TestTrue(TEXT("the eight second ambience loop wraps without a click"), SeamDelta <= LargestDelta + 64);

	TArray<int16> PeriodA;
	TArray<int16> PeriodB;
	GenerateAmbience(PeriodA, 256, 0.5f, 0.25f, 0.f, 137);
	GenerateAmbience(PeriodB, 256, 0.5f, 0.25f, 0.f, 137 + UWS2AtmosphereWave::LoopFrames);
	TestTrue(TEXT("ambience is exactly periodic over its loop"), PeriodA == PeriodB);

	// Pure trigger rules.
	TestTrue(TEXT("sample footsteps lower the synthetic thud layer"), FootstepThudGain(false) > FootstepThudGain(true));
	TestTrue(TEXT("the synthetic footstep layer is still audible next to samples"), FootstepThudGain(true) >= 0.10f);
	TestTrue(TEXT("no heartbeat above the low-health threshold"), FMath::IsNearlyZero(HeartbeatInterval(0.5f)));
	TestTrue(TEXT("no heartbeat at the threshold"), FMath::IsNearlyZero(HeartbeatInterval(0.35f)));
	TestTrue(TEXT("heartbeat speeds up as health drops"),
		HeartbeatInterval(0.12f) < HeartbeatInterval(0.28f));
	TestTrue(TEXT("heartbeat stays in a readable range"),
		HeartbeatInterval(0.30f) >= 0.36f && HeartbeatInterval(0.30f) <= 0.62f);
	TestTrue(TEXT("heartbeat clamps at zero health"), HeartbeatInterval(0.f) <= 0.f);

	TestTrue(TEXT("a new final second ticks once"), ShouldPlayTimerTick(5, -1));
	TestFalse(TEXT("the same second does not tick twice"), ShouldPlayTimerTick(5, 5));
	TestFalse(TEXT("zero seconds never ticks"), ShouldPlayTimerTick(0, -1));
	TestFalse(TEXT("more than five seconds stays quiet"), ShouldPlayTimerTick(6, -1));
	TestTrue(TEXT("each final second ticks"), ShouldPlayTimerTick(1, 2));

	TestFalse(TEXT("wave clear never fires before tracking starts"), ShouldPlayWaveClear(false, true, false, true, true));
	TestTrue(TEXT("wave clear fires when an active wave ends in a running match"),
		ShouldPlayWaveClear(true, true, false, true, true));
	TestFalse(TEXT("wave start is not a wave clear"), ShouldPlayWaveClear(true, false, true, true, true));
	TestFalse(TEXT("a finished run does not play wave clear"), ShouldPlayWaveClear(true, true, false, false, true));
	TestFalse(TEXT("a lobby does not play wave clear"), ShouldPlayWaveClear(true, true, false, true, false));

	const FCombatBed Lobby = CombatBedTargets(9, true, true, 100.f, false, false, false);
	TestTrue(TEXT("lobby ducks into interior calm"), Lobby.Combat == 0.f && Lobby.Boss == 0.f && Lobby.Interior == 1.f);
	const FCombatBed Shop = CombatBedTargets(9, true, true, 100.f, true, true, false);
	TestTrue(TEXT("shop ducks into interior calm"), Shop.Combat == 0.f && Shop.Boss == 0.f && Shop.Interior == 1.f);
	const FCombatBed Pause = CombatBedTargets(9, true, true, 100.f, true, false, true);
	TestTrue(TEXT("pause ducks into interior calm"), Pause.Combat == 0.f && Pause.Boss == 0.f && Pause.Interior == 1.f);
	const FCombatBed Empty = CombatBedTargets(0, false, false, -1.f, true, false, false);
	TestTrue(TEXT("an empty wave is calm park ambience"), Empty.Combat == 0.f && Empty.Boss == 0.f && Empty.Interior == 0.f);
	const FCombatBed Dense = CombatBedTargets(13, true, true, 80.f, true, false, false);
	TestTrue(TEXT("a dense wave drives combat pressure"), Dense.Combat > 0.85f && Dense.Combat <= 1.f);
	TestTrue(TEXT("a living boss drives the boss layer"), FMath::IsNearlyEqual(Dense.Boss, 1.f));
	const FCombatBed Far = CombatBedTargets(4, false, false, 1200.f, true, false, false);
	const FCombatBed Near = CombatBedTargets(4, false, false, 100.f, true, false, false);
	TestTrue(TEXT("enemies near the hero raise combat pressure"), Near.Combat > Far.Combat + 0.20f);
	TestTrue(TEXT("pressure stays bounded on small waves"), Far.Combat >= 0.f && Near.Combat <= 1.f);
	return true;
}

#endif
