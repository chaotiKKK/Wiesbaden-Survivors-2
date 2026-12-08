#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WS2BrandmauerScreen.h"

/** Protect the historical numbers and the fictional chapter sequence. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BrandmauerModTest, "WS2.Brandmauer.Mod.Contract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BrandmauerModTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("fiction marker"), FString(WS2Brandmauer::FictionLabel()), FString(TEXT("FIKTIVES SZENARIO")));

	const FString Explainer(WS2Brandmauer::CivicExplainer());
	TestTrue(TEXT("explainer names the Landtag"), Explainer.Contains(TEXT("Landtag")));
	TestTrue(TEXT("explainer names the vote"), Explainer.Contains(TEXT("Abgeordnete")));
	TestTrue(TEXT("explainer names the head of government"), Explainer.Contains(TEXT("Regierungschef")));
	TestTrue(TEXT("explainer marks the fiction"), Explainer.Contains(TEXT("fiktiv")));
	TestTrue(TEXT("explainer protects bystanders"), Explainer.Contains(TEXT("keine Ziele")));

	TestEqual(TEXT("modded arena exists in the shipping data"), WS2Brandmauer::ModArenaId(), FString(TEXT("innenstadt")));
	TestEqual(TEXT("modded hero is a shipping hero"), WS2Brandmauer::ModHeroId(), FString(TEXT("leonidas")));
	TestEqual(TEXT("first ballot misses the threshold by one"), WS2Brandmauer::FirstBallotVotes,
		WS2Brandmauer::MajorityVotes - 1);
	TestEqual(TEXT("second ballot reaches the majority"), WS2Brandmauer::SecondBallotVotes,
		WS2Brandmauer::MajorityVotes + 2);
	TestEqual(TEXT("no chapter in the waiting lobby"), FString(WS2Brandmauer::ChapterForWave(0)), FString());
	TestEqual(TEXT("first wave opens the first chapter"), FString(WS2Brandmauer::ChapterForWave(1)),
		FString(TEXT("01  AUSZÄHLUNG")));
	TestEqual(TEXT("second wave opens the breach"), FString(WS2Brandmauer::ChapterForWave(2)),
		FString(TEXT("02  LICHTBRUCH")));
	TestEqual(TEXT("the rest of the run is the fictional aftermath"), FString(WS2Brandmauer::ChapterForWave(12)),
		FString(TEXT("03  NACHSPIEL")));
	return true;
}

#endif
