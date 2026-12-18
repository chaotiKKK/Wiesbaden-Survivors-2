#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2UpdateResume.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpdateResumeTest, "WS2.Update.ResumeAndRetry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpdateResumeTest::RunTest(const FString& Parameters)
{
	using namespace WS2UpdateResume;
	TestEqual(TEXT("partial path sits next to the package"),
		PartialPath(TEXT("D:/Cache/Updates"), TEXT("Package.zip")), FString(TEXT("D:/Cache/Updates/Package.zip.part")));
	TestEqual(TEXT("range header starts at offset"), RangeHeader(4096), FString(TEXT("bytes=4096-")));

	int64 Start = -1, End = -1, Total = -1;
	TestTrue(TEXT("content range parses"), ParseContentRange(TEXT("bytes 4096-8191/8192"), Start, End, Total));
	TestEqual(TEXT("content range start"), Start, static_cast<int64>(4096));
	TestEqual(TEXT("content range end"), End, static_cast<int64>(8191));
	TestEqual(TEXT("content range total"), Total, static_cast<int64>(8192));
	TestTrue(TEXT("unknown total is accepted"), ParseContentRange(TEXT("bytes 0-9/*"), Start, End, Total));
	TestEqual(TEXT("unknown total marker"), Total, static_cast<int64>(-1));
	TestFalse(TEXT("reject wrong unit"), ParseContentRange(TEXT("items 0-9/10"), Start, End, Total));
	TestFalse(TEXT("reject reversed range"), ParseContentRange(TEXT("bytes 9-2/10"), Start, End, Total));
	TestFalse(TEXT("reject total not above end"), ParseContentRange(TEXT("bytes 0-10/10"), Start, End, Total));
	TestFalse(TEXT("reject empty header"), ParseContentRange(TEXT(""), Start, End, Total));

	TestEqual(TEXT("fresh download has no offset"), ResumeOffset(0, 100), static_cast<int64>(0));
	TestEqual(TEXT("shorter partial resumes at its size"), ResumeOffset(40, 100), static_cast<int64>(40));
	TestEqual(TEXT("full partial does not use range"), ResumeOffset(100, 100), static_cast<int64>(0));
	TestEqual(TEXT("oversized partial starts fresh"), ResumeOffset(120, 100), static_cast<int64>(0));

	TestEqual(TEXT("first retry waits 3 s"), RetryDelaySeconds(1), 3);
	TestEqual(TEXT("second retry doubles"), RetryDelaySeconds(2), 6);
	TestEqual(TEXT("third retry doubles"), RetryDelaySeconds(3), 12);
	TestEqual(TEXT("retry delay is capped"), RetryDelaySeconds(20), 30);
	TestEqual(TEXT("custom base and cap apply"), RetryDelaySeconds(4, 2, 5), 5);
	TestEqual(TEXT("no retry for attempt zero"), RetryDelaySeconds(0), 0);
	TestTrue(TEXT("first five failures may retry"), ShouldAutoRetry(4));
	TestFalse(TEXT("after five failures the user retries"), ShouldAutoRetry(5));
	TestEqual(TEXT("editor has no release root"), ReleaseRootFromProjectDir(FString()), FString());
	return true;
}
#endif
