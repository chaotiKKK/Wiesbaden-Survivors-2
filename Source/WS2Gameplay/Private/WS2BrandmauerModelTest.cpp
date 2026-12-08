#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WS2BrandmauerScreen.h"

/**
 * The mod is presentation-only, so its contract is: a visible fiction marker,
 * a kid-friendly civic explanation, and a themed arena that already exists in
 * the shipping data. The run itself is the normal game and is not tested here.
 */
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
	TestTrue(TEXT("no save slot is touched"), WS2Brandmauer::UsesBetaSaveSlot() == false);
	return true;
}

#endif
