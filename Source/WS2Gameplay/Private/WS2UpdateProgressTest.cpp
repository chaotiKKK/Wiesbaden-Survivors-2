#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2UpdateProgress.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpdateProgressTest, "WS2.Update.DownloadProgress",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpdateProgressTest::RunTest(const FString& Parameters)
{
    using WS2UpdateProgress::Fraction;
    TestFalse(TEXT("zero total is indeterminate"), Fraction(10, 0).IsSet());
    TestFalse(TEXT("negative total is indeterminate"), Fraction(10, -1).IsSet());
    TestEqual(TEXT("initial transfer is zero"), Fraction(0, 100).Get(1.f), 0.f);
    TestEqual(TEXT("half of known total is half"), Fraction(50, 100).Get(0.f), 0.5f);
    TestEqual(TEXT("download waits at 99 percent for verification"), Fraction(100, 100).Get(0.f), 0.99f);
    TestEqual(TEXT("overflow input remains bounded"), Fraction(MAX_uint64, 100).Get(0.f), 0.99f);
    return true;
}
#endif
