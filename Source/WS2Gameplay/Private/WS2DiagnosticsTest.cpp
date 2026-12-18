#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "WS2Diagnostics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2DiagnosticsTest, "WS2.Options.Diagnostics",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2DiagnosticsTest::RunTest(const FString& Parameters)
{
	FWS2DiagnosticsSnapshot Snapshot;
	Snapshot.Fps = 59.75f;
	Snapshot.FrameMs = 16.74f;
	Snapshot.QualityLabel = TEXT("HOCH");
	Snapshot.bAutoQuality = true;
	Snapshot.Device = TEXT("Windows · Test-CPU");
	Snapshot.SessionStartUtc = TEXT("2026-12-18 12:00 UTC");
	const FString Text = WS2Diagnostics::Format(Snapshot);
	TestTrue(TEXT("Diagnostics shows FPS with a German comma"), Text.Contains(TEXT("FPS Ø 59,8")));
	TestTrue(TEXT("Diagnostics shows frame time in ms"), Text.Contains(TEXT("Bild 16,7 ms")));
	TestTrue(TEXT("Diagnostics shows quality and auto state"), Text.Contains(TEXT("Qualität HOCH · Auto-Qualität AN")));
	TestTrue(TEXT("Diagnostics shows the device"), Text.Contains(TEXT("Gerät Windows · Test-CPU")));
	TestTrue(TEXT("Diagnostics shows the session start"), Text.Contains(TEXT("Sitzung seit 2026-12-18 12:00 UTC")));
	TestTrue(TEXT("No crash yet reads as keiner"), Text.Contains(TEXT("Letzter Absturz: keiner")));
	FWS2DiagnosticsSnapshot AutoOff = Snapshot;
	AutoOff.bAutoQuality = false;
	AutoOff.LastCrashUtc = TEXT("2026-12-17 09:00 UTC");
	TestTrue(TEXT("Auto off and a stored crash are shown"),
		WS2Diagnostics::Format(AutoOff).Contains(TEXT("Auto-Qualität AUS"))
		&& WS2Diagnostics::Format(AutoOff).Contains(TEXT("Letzter Absturz: 2026-12-17 09:00 UTC")));

	const FString Dir = FPaths::ProjectSavedDir() / TEXT("WS2/DiagnosticsAutomation");
	IFileManager::Get().DeleteDirectory(*Dir, false, true);
	WS2Diagnostics::BeginSession(FDateTime(2026, 12, 18, 10, 0, 0), Dir);
	TestEqual(TEXT("First session records its start"), WS2Diagnostics::SessionStartText(Dir), FString(TEXT("2026-12-18 10:00 UTC")));
	TestTrue(TEXT("First session has no prior crash"), WS2Diagnostics::LastCrashText(Dir).IsEmpty());
	WS2Diagnostics::MarkCleanExit(Dir);
	TestTrue(TEXT("Clean exit is not a crash"), WS2Diagnostics::LastCrashText(Dir).IsEmpty());
	// Simulate a second launch without a clean exit.
	WS2Diagnostics::BeginSession(FDateTime(2026, 12, 18, 11, 0, 0), Dir);
	TestTrue(TEXT("Second clean start still has no crash"), WS2Diagnostics::LastCrashText(Dir).IsEmpty());
	WS2Diagnostics::BeginSession(FDateTime(2026, 12, 18, 12, 0, 0), Dir);
	TestEqual(TEXT("Unclean previous session is reported as last crash"), WS2Diagnostics::LastCrashText(Dir), FString(TEXT("2026-12-18 11:00 UTC")));
	TestEqual(TEXT("New session start is updated"), WS2Diagnostics::SessionStartText(Dir), FString(TEXT("2026-12-18 12:00 UTC")));
	WS2Diagnostics::MarkCleanExit(Dir);
	IFileManager::Get().DeleteDirectory(*Dir, false, true);
	return true;
}
#endif
