#include "Misc/AutomationTest.h"

#include "WS2AutoQuality.h"
#include "WS2Benchmark.h"
#include "WS2EffectDensitySettings.h"
#include "WS2VideoOptions.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	struct FAutoQualityIniFixture
	{
		FString OriginalIni = GGameUserSettingsIni;
		FString TempIni;

		FAutoQualityIniFixture()
		{
			TempIni = FConfigCacheIni::NormalizeConfigIniPath(FPaths::CreateTempFilename(
				*FPaths::ProjectSavedDir(), TEXT("WS2AutoQuality-"), TEXT(".ini")));
			GConfig->Add(TempIni, FConfigFile());
			GGameUserSettingsIni = TempIni;
		}

		~FAutoQualityIniFixture()
		{
			GGameUserSettingsIni = OriginalIni;
			GConfig->UnloadFile(TempIni);
			IFileManager::Get().Delete(*TempIni, false, true);
			WS2AutoQuality::ReloadForTest();
			WS2EffectDensity::ReloadForTest();
		}
	};

	struct FAutoQualityUserSettingsSnapshot
	{
		UGameUserSettings* User = nullptr;
		int32 Groups[11] = {};
		float RenderScale = 1.f;
		bool bCaptured = false;

		void Capture()
		{
			User = GEngine ? GEngine->GetGameUserSettings() : nullptr;
			if (!User)
			{
				return;
			}
			bCaptured = true;
			Groups[0] = User->GetViewDistanceQuality();
			Groups[1] = User->GetAntiAliasingQuality();
			Groups[2] = User->GetShadowQuality();
			Groups[3] = User->GetGlobalIlluminationQuality();
			Groups[4] = User->GetReflectionQuality();
			Groups[5] = User->GetPostProcessingQuality();
			Groups[6] = User->GetTextureQuality();
			Groups[7] = User->GetVisualEffectQuality();
			Groups[8] = User->GetFoliageQuality();
			Groups[9] = User->GetShadingQuality();
			Groups[10] = User->GetLandscapeQuality();
			RenderScale = User->GetResolutionScaleNormalized();
		}

		void Restore() const
		{
			if (!bCaptured || !User)
			{
				return;
			}
			User->SetViewDistanceQuality(Groups[0]);
			User->SetAntiAliasingQuality(Groups[1]);
			User->SetShadowQuality(Groups[2]);
			User->SetGlobalIlluminationQuality(Groups[3]);
			User->SetReflectionQuality(Groups[4]);
			User->SetPostProcessingQuality(Groups[5]);
			User->SetTextureQuality(Groups[6]);
			User->SetVisualEffectQuality(Groups[7]);
			User->SetFoliageQuality(Groups[8]);
			User->SetShadingQuality(Groups[9]);
			User->SetLandscapeQuality(Groups[10]);
			User->SetResolutionScaleNormalized(RenderScale);
			User->ApplySettings(false);
			User->SaveSettings();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2OptionsAutoQualityTest, "WS2.Options.AutoQuality",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2OptionsAutoQualityTest::RunTest(const FString& Parameters)
{
	FAutoQualityIniFixture IniFixture;
	FAutoQualityUserSettingsSnapshot UserSnapshot;
	UserSnapshot.Capture();

	const bool bOriginalAuto = WS2AutoQuality::Enabled();
	const WS2EffectDensity::ELevel OriginalDensity = WS2EffectDensity::Current();

	// Controller policy: warmup, one-second window and a downgrade at 20 fps.
	{
		WS2AutoQuality::FController SlowController(2);
		int32 Decisions = 0;
		WS2AutoQuality::FDecision LastDecision;
		for (int32 Frame = 0; Frame < 45; ++Frame)
		{
			const WS2AutoQuality::FDecision Decision = SlowController.Observe(0.05);
			TestFalse(TEXT("warmup and partial window keep the tier"), Decision.bChanged);
		}
		TestEqual(TEXT("tier stays during warmup and partial window"), SlowController.Tier(), 2);
		for (int32 Frame = 0; Frame < 30; ++Frame)
		{
			const WS2AutoQuality::FDecision Decision = SlowController.Observe(0.05);
			if (Decision.bChanged)
			{
				++Decisions;
				LastDecision = Decision;
			}
		}
		TestEqual(TEXT("one downgrade in a slow second after warmup"), Decisions, 1);
		TestEqual(TEXT("slow tier drops by one"), LastDecision.Tier, 1);
		TestEqual(TEXT("slow reason is logged"), FString(LastDecision.Reason), FString(TEXT("slow")));
		TestTrue(TEXT("average frame time is reported"), LastDecision.AverageFrameMs > 45.0);
		TestEqual(TEXT("controller tier follows the decision"), SlowController.Tier(), 1);
		// Cooldown: fast frames directly after a change must not raise the tier.
		for (int32 Frame = 0; Frame < 20; ++Frame)
		{
			TestFalse(TEXT("cooldown blocks a second change"), SlowController.Observe(0.01).bChanged);
		}
		TestEqual(TEXT("cooldown keeps the tier"), SlowController.Tier(), 1);
	}

	// Hitch rule: mostly fast frames with one long frame drop the tier with reason "hitch".
	{
		WS2AutoQuality::FController HitchController(2);
		int32 Decisions = 0;
		WS2AutoQuality::FDecision LastDecision;
		for (int32 Frame = 0; Frame < 300; ++Frame)
		{
			const WS2AutoQuality::FDecision Decision = HitchController.Observe(Frame == 250 ? 0.060 : 0.010);
			if (Decision.bChanged)
			{
				++Decisions;
				LastDecision = Decision;
			}
		}
		TestEqual(TEXT("one hitch causes one downgrade"), Decisions, 1);
		TestEqual(TEXT("hitch drops one tier"), LastDecision.Tier, 1);
		TestEqual(TEXT("hitch reason is logged"), FString(LastDecision.Reason), FString(TEXT("hitch")));
		TestTrue(TEXT("worst frame time is reported"), LastDecision.WorstFrameMs >= 59.0);
		TestTrue(TEXT("average stays fast"), LastDecision.AverageFrameMs < 12.0);
	}

	TestEqual(TEXT("tier 0 resolution is 55 percent"), WS2VideoOptions::AutoQualityResolutionPercent(0), 55);
	TestEqual(TEXT("tier 1 resolution is 70 percent"), WS2VideoOptions::AutoQualityResolutionPercent(1), 70);
	TestEqual(TEXT("tier 2 resolution is 85 percent"), WS2VideoOptions::AutoQualityResolutionPercent(2), 85);
	TestEqual(TEXT("tier 3 resolution is 100 percent"), WS2VideoOptions::AutoQualityResolutionPercent(3), 100);

	// Hysteresis: 14 ms (71 fps) is above target but below the upgrade headroom.
	{
		WS2AutoQuality::FController SteadyController(1);
		bool bRaisedOnSteady = false;
		for (int32 Frame = 0; Frame < 500; ++Frame)
		{
			if (SteadyController.Observe(0.014).bChanged)
			{
				bRaisedOnSteady = true;
			}
		}
		TestFalse(TEXT("steady 71 fps does not raise the tier"), bRaisedOnSteady);
		TestEqual(TEXT("steady 71 fps keeps the tier"), SteadyController.Tier(), 1);

		WS2AutoQuality::FController FastController(1);
		WS2AutoQuality::FDecision UpgradeDecision;
		for (int32 Frame = 0; Frame < 400; ++Frame)
		{
			const WS2AutoQuality::FDecision Decision = FastController.Observe(0.010);
			if (Decision.bChanged)
			{
				UpgradeDecision = Decision;
			}
		}
		TestEqual(TEXT("fast frames raise the tier"), FastController.Tier(), 2);
		TestEqual(TEXT("upgrade reports the new tier"), UpgradeDecision.Tier, 2);
		TestEqual(TEXT("fast reason is logged"), FString(UpgradeDecision.Reason), FString(TEXT("fast")));
	}

	// Bounds and determinism.
	{
		WS2AutoQuality::FController LowController(0);
		WS2AutoQuality::FController HighController(3);
		WS2AutoQuality::FController TwinA(2);
		WS2AutoQuality::FController TwinB(2);
		bool bLowChanged = false;
		bool bHighChanged = false;
		bool bTwinDiffers = false;
		for (int32 Frame = 0; Frame < 300; ++Frame)
		{
			bLowChanged |= LowController.Observe(0.05).bChanged;
			bHighChanged |= HighController.Observe(0.005).bChanged;
			const WS2AutoQuality::FDecision A = TwinA.Observe(0.02);
			const WS2AutoQuality::FDecision B = TwinB.Observe(0.02);
			bTwinDiffers |= A.bChanged != B.bChanged || A.Tier != B.Tier;
		}
		TestFalse(TEXT("lowest tier does not drop below zero"), bLowChanged);
		TestFalse(TEXT("highest tier does not rise above three"), bHighChanged);
		TestEqual(TEXT("lowest tier stays zero"), LowController.Tier(), 0);
		TestEqual(TEXT("highest tier stays three"), HighController.Tier(), 3);
		TestFalse(TEXT("same input gives the same decisions"), bTwinDiffers);
		TestTrue(TEXT("invalid delta is ignored"), !TwinA.Observe(0.0).bChanged);
	}

	// Persistence and toggle under the isolated ini.
	WS2AutoQuality::Reset();
	TestTrue(TEXT("default is on"), WS2AutoQuality::Enabled());
	TestEqual(TEXT("on label"), FString(WS2AutoQuality::Label()), FString(TEXT("AN")));
	TestFalse(TEXT("toggle turns auto quality off"), WS2AutoQuality::Toggle());
	TestFalse(TEXT("off is live"), WS2AutoQuality::Enabled());
	TestEqual(TEXT("off label"), FString(WS2AutoQuality::Label()), FString(TEXT("AUS")));
	GConfig->UnloadFile(IniFixture.TempIni);
	bool bSavedAuto = true;
	TestTrue(TEXT("auto quality flag saved"), GConfig->GetBool(TEXT("WS2.Graphics"), TEXT("AutoQuality"), bSavedAuto, IniFixture.TempIni));
	TestFalse(TEXT("saved auto quality is off"), bSavedAuto);
	TestTrue(TEXT("toggle turns auto quality on"), WS2AutoQuality::Toggle());
	WS2AutoQuality::Reset();
	TestTrue(TEXT("auto quality is on after reset"), WS2AutoQuality::Enabled());

	// Direct effect density selection and automatic tier mapping.
	WS2EffectDensity::SetLevel(WS2EffectDensity::ELevel::Minimal);
	TestEqual(TEXT("set level minimal"), FString(WS2EffectDensity::Label()), FString(TEXT("MINIMAL")));
	WS2EffectDensity::SetLevel(WS2EffectDensity::ELevel::Reduced);
	TestEqual(TEXT("set level reduced"), FString(WS2EffectDensity::Label()), FString(TEXT("REDUZIERT")));
	WS2EffectDensity::SetLevel(WS2EffectDensity::ELevel::Full);
	TestEqual(TEXT("set level full"), FString(WS2EffectDensity::Label()), FString(TEXT("VOLL")));

	if (UserSnapshot.User)
	{
		UserSnapshot.User->SetResolutionScaleNormalized(.70f);
		UserSnapshot.User->ApplySettings(false);
		UserSnapshot.User->SaveSettings();
		WS2VideoOptions::ApplyAutoQualityTier(0);
		TestEqual(TEXT("tier 0 selects low quality"), WS2VideoOptions::QualityLevel(), 0);
		TestEqual(TEXT("tier 0 selects minimal effects"), FString(WS2EffectDensity::Label()), FString(TEXT("MINIMAL")));
		TestEqual(TEXT("auto tier preserves render scale"), WS2VideoOptions::ResolutionScalePercent(), 70);
		WS2VideoOptions::ApplyAutoQualityTier(1);
		TestEqual(TEXT("tier 1 selects medium quality"), WS2VideoOptions::QualityLevel(), 1);
		TestEqual(TEXT("tier 1 selects reduced effects"), FString(WS2EffectDensity::Label()), FString(TEXT("REDUZIERT")));
		WS2VideoOptions::ApplyAutoQualityTier(2);
		TestEqual(TEXT("tier 2 selects high quality"), WS2VideoOptions::QualityLevel(), 2);
		TestEqual(TEXT("tier 2 selects full effects"), FString(WS2EffectDensity::Label()), FString(TEXT("VOLL")));
		WS2VideoOptions::ApplyAutoQualityTier(3);
		TestEqual(TEXT("tier 3 selects epic quality"), WS2VideoOptions::QualityLevel(), 3);
		TestEqual(TEXT("tier 3 keeps full effects"), FString(WS2EffectDensity::Label()), FString(TEXT("VOLL")));
		WS2VideoOptions::ApplyAutoQualityTier(99);
		TestEqual(TEXT("out of range tier clamps to epic"), WS2VideoOptions::QualityLevel(), 3);
	}

	UserSnapshot.Restore();
	WS2EffectDensity::SetLevel(OriginalDensity);
	WS2AutoQuality::SetEnabled(bOriginalAuto);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BenchmarkPolicyTest, "WS2.Benchmark.Policy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BenchmarkPolicyTest::RunTest(const FString& Parameters)
{
	TArray<float> EmptyFrames;
	EmptyFrames.Add(0.f);
	EmptyFrames.Add(-5.f);
	const WS2Benchmark::FFrameStats EmptyStats = WS2Benchmark::ComputeStats(EmptyFrames);
	TestEqual(TEXT("invalid frames do not count"), EmptyStats.Frames, 0);
	TestEqual(TEXT("empty frames average zero"), EmptyStats.AvgFps, 0.f);
	TestFalse(TEXT("empty stats do not meet target"), WS2Benchmark::MeetsTarget(EmptyStats));

	TArray<float> SlowFrames = { 20.f, 20.f, 20.f };
	const WS2Benchmark::FFrameStats SlowStats = WS2Benchmark::ComputeStats(SlowFrames);
	TestEqual(TEXT("slow frame count"), SlowStats.Frames, 3);
	TestEqual(TEXT("50 fps average"), FMath::RoundToInt(SlowStats.AvgFps), 50);
	TestEqual(TEXT("slow p95"), SlowStats.P95FrameMs, 20.f);
	TestEqual(TEXT("slow minimum fps"), FMath::RoundToInt(SlowStats.MinFps), 50);
	TestFalse(TEXT("50 fps misses 60 fps target"), WS2Benchmark::MeetsTarget(SlowStats));
	TestTrue(TEXT("20 ms meets 50 fps target"), WS2Benchmark::MeetsTarget(SlowStats, 50.f));

	TArray<float> MixedFrames = { 50.f, 10.f, 30.f, 20.f, 40.f };
	const WS2Benchmark::FFrameStats MixedStats = WS2Benchmark::ComputeStats(MixedFrames);
	TestEqual(TEXT("mixed frame count"), MixedStats.Frames, 5);
	TestEqual(TEXT("mixed average frame time"), FMath::RoundToInt(MixedStats.AvgFrameMs), 30);
	TestEqual(TEXT("mixed p95 is the slowest frame"), MixedStats.P95FrameMs, 50.f);
	TestEqual(TEXT("mixed minimum fps is the slowest frame"), FMath::RoundToInt(MixedStats.MinFps), 20);
	TestFalse(TEXT("mixed average misses 60 fps"), WS2Benchmark::MeetsTarget(MixedStats));

	WS2Benchmark::FFrameStats FastStats;
	FastStats.Frames = 100;
	FastStats.AvgFps = 75.f;

	TArray<WS2Benchmark::FStageResult> StageList;
	for (int32 Tier = 0; Tier <= 3; ++Tier)
	{
		WS2Benchmark::FStageResult Stage;
		Stage.Tier = Tier;
		Stage.Stats.Frames = 60;
		Stage.Stats.AvgFps = Tier <= 2 ? 72.f : 45.f;
		StageList.Add(Stage);
	}
	TestEqual(TEXT("highest passing tier wins"), WS2Benchmark::RecommendTier(StageList), 2);

	for (WS2Benchmark::FStageResult& Stage : StageList)
	{
		Stage.Stats.AvgFps = 30.f;
	}
	TestEqual(TEXT("no passing tier recommends zero"), WS2Benchmark::RecommendTier(StageList), 0);

	for (WS2Benchmark::FStageResult& Stage : StageList)
	{
		Stage.Stats.AvgFps = Stage.Tier == 0 ? 45.f : 70.f;
	}
	TestEqual(TEXT("top passing tier wins"), WS2Benchmark::RecommendTier(StageList), 3);

	TArray<WS2Benchmark::FStageResult> EmptyStages;
	TestEqual(TEXT("empty stage list recommends zero"), WS2Benchmark::RecommendTier(EmptyStages), 0);

	TArray<WS2Benchmark::FStageResult> JsonStages;
	WS2Benchmark::FStageResult JsonStage;
	JsonStage.Tier = 2;
	JsonStage.Stats = SlowStats;
	JsonStages.Add(JsonStage);
	const FString JsonText = WS2Benchmark::BuildJson(TEXT("kurpark"), 300, 4.f, 60.f, JsonStages, 0,
		TEXT("Test CPU"), TEXT("Test GPU"), TEXT("note"));
	TestTrue(TEXT("json starts as object"), JsonText.StartsWith(TEXT("{")));
	TestTrue(TEXT("json names the arena"), JsonText.Contains(TEXT("\"arena\": \"kurpark\"")));
	TestTrue(TEXT("json names the enemy count"), JsonText.Contains(TEXT("\"enemies\": 300")));
	TestTrue(TEXT("json reports the target"), JsonText.Contains(TEXT("\"targetFps\": 60.0")));
	TestTrue(TEXT("json reports the recommended tier"), JsonText.Contains(TEXT("\"recommendedTier\": 0")));
	TestTrue(TEXT("json marks a missed target"), JsonText.Contains(TEXT("\"meetsTarget\": false")));
	TestTrue(TEXT("json includes cpu and gpu"), JsonText.Contains(TEXT("\"cpu\": \"Test CPU\"")) && JsonText.Contains(TEXT("\"gpu\": \"Test GPU\"")));
	TestTrue(TEXT("json closes the object"), JsonText.EndsWith(TEXT("}\n")));

	return true;
}

#endif
