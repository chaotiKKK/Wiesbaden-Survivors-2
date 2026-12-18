#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "WS2Diagnostics.h"
#include "WS2DailyShare.h"
#include "Misc/FileHelper.h"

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

	// Real export file: compact report with all expected sections and profile data.
	FWS2DiagnosticsExportRequest Request;
	Request.Snapshot = AutoOff;
	Request.Snapshot.Fps = 59.75f;
	Request.Snapshot.FrameMs = 16.74f;
	Request.Snapshot.QualityLabel = TEXT("HOCH");
	Request.Snapshot.bAutoQuality = true;
	Request.Snapshot.Device = TEXT("Windows · Test-CPU");
	Request.Snapshot.SessionStartUtc = TEXT("2026-12-18 12:00 UTC");
	Request.Snapshot.LastCrashUtc = TEXT("2026-12-17 09:00 UTC");
	Request.bHasProfile = true;
	Request.Profile.BestWave = 17;
	Request.Profile.BestKills = 420;
	Request.Profile.Runs = 9;
	Request.Profile.TotalKills = 4100;
	Request.Profile.BestArena = TEXT("kurpark");
	Request.Profile.bArenaCleared = true;
	Request.Profile.BestEndlessWave = 23;
	Request.Profile.BestEndlessKills = 810;
	Request.Profile.DailyDateKey = TEXT("2026-12-18");
	Request.Profile.DailyBestWave = 6;
	Request.Profile.DailyBestKills = 88;
	Request.Profile.DailyBestScore = WS2RunModes::DailyScore(6, 88);
	Request.Profile.SelectedThreatTier = 1;
	Request.Profile.HeroMasteryXp.Add(TEXT("Leonidas"), 753);
	Request.Profile.ArenaMedals.Add(TEXT("kurpark"), 2);
	Request.Version = TEXT("1.1.44-test");
	Request.Platform = TEXT("TestPlatform");
	Request.BuildConfig = TEXT("Automation");
	Request.CurrentRun = TEXT("Modus=TÄGLICHE HERAUSFORDERUNG · Seed 1323782819 · Welle 6");
	Request.UtcNow = FDateTime(2026, 12, 18, 12, 34, 56);
	Request.bUseLogTextOverride = true;
	Request.LogTextOverride = TEXT("Log line one: WAVE 1 clear\nLog line two: DAILY SHARE COPY result=PASS");
	FString ExportPath;
	FString ExportMessage;
	FString ExportError;
	const FString ExportDir = Dir / TEXT("Export");
	TestTrue(TEXT("Diagnostics export writes a real file"),
		WS2Diagnostics::ExportPackageFile(Request, ExportDir, ExportPath, ExportMessage, &ExportError));
	TestTrue(TEXT("Export error is empty on success"), ExportError.IsEmpty());
	TestTrue(TEXT("Export path exists on disk"), IFileManager::Get().FileExists(*ExportPath));
	TestTrue(TEXT("Export message names the path and bytes"), ExportMessage.Contains(ExportPath) && ExportMessage.Contains(TEXT("Bytes")) && ExportMessage.Contains(TEXT("Diagnose gespeichert")));
	TestTrue(TEXT("Export filename is timestamped"), FPaths::GetCleanFilename(ExportPath) == TEXT("Diagnosebericht_20261218-123456.txt"));
	const int64 FileBytes = IFileManager::Get().FileSize(*ExportPath);
	TestTrue(TEXT("Export file is not empty"), FileBytes > 400);
	FString Exported;
	TestTrue(TEXT("Export file reads back"), FFileHelper::LoadFileToString(Exported, *ExportPath));
	TestTrue(TEXT("Export starts with the format tag"), Exported.StartsWith(TEXT("WS2-DIAGNOSE-1")));
	TestTrue(TEXT("System section exists"), Exported.Contains(TEXT("[SYSTEM]")));
	TestTrue(TEXT("Session section exists"), Exported.Contains(TEXT("[SITZUNG]")));
	TestTrue(TEXT("Profile section exists"), Exported.Contains(TEXT("[PROFIL]")));
	TestTrue(TEXT("Log section exists"), Exported.Contains(TEXT("[LOG]")));
	TestTrue(TEXT("Export carries version"), Exported.Contains(TEXT("Version=1.1.44-test")));
	TestTrue(TEXT("Export carries platform"), Exported.Contains(TEXT("Plattform=TestPlatform")));
	TestTrue(TEXT("Export carries the session marker"), Exported.Contains(TEXT("Sitzungsmarker=SessionState.txt")) && Exported.Contains(TEXT("SitzungGestartet=2026-12-18 12:00 UTC")));
	TestTrue(TEXT("Export carries the last crash"), Exported.Contains(TEXT("LetzterAbsturz=2026-12-17 09:00 UTC")));
	TestTrue(TEXT("Export carries progress values"), Exported.Contains(TEXT("BesteWelle=17")) && Exported.Contains(TEXT("Runden=9")) && Exported.Contains(TEXT("TagesBestpunkte=6000880")));
	TestTrue(TEXT("Export carries mastery and medals"), Exported.Contains(TEXT("MeisterschaftXp=Leonidas:753")) && Exported.Contains(TEXT("ArenaMedaillen=kurpark:2")));
	TestTrue(TEXT("Export carries real log content"), Exported.Contains(TEXT("Log line one: WAVE 1 clear")) && Exported.Contains(TEXT("DAILY SHARE COPY result=PASS")));
	TestTrue(TEXT("Export message byte count matches disk"), ExportMessage.Contains(FString::Printf(TEXT("%lld Bytes"), FileBytes)));
	// Second export in the same second must not overwrite the first file.
	FString SecondPath;
	FString SecondMessage;
	TestTrue(TEXT("Second export writes another file"), WS2Diagnostics::ExportPackageFile(Request, ExportDir, SecondPath, SecondMessage));
	TestTrue(TEXT("Second export uses a suffix"), SecondPath != ExportPath && SecondPath.EndsWith(TEXT("Diagnosebericht_20261218-123456-2.txt")));
	IFileManager::Get().DeleteDirectory(*Dir, false, true);
	return true;
}
#endif
