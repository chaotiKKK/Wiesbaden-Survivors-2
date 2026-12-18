#include "WS2Diagnostics.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformOutputDevices.h"
#include "HAL/PlatformProperties.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WS2RunModes.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Diagnostics, Log, All);

namespace
{
	FString Number(const float Value, int32 Decimals)
	{
		FString Text = Decimals <= 0 ? FString::Printf(TEXT("%.0f"), Value)
			: Decimals == 1 ? FString::Printf(TEXT("%.1f"), Value)
			: FString::Printf(TEXT("%.2f"), Value);
		Text.ReplaceInline(TEXT("."), TEXT(","));
		return Text;
	}

	FString FormatUtc(const FDateTime& Time)
	{
		return FString::Printf(TEXT("%04d-%02d-%02d %02d:%02d UTC"),
			Time.GetYear(), Time.GetMonth(), Time.GetDay(), Time.GetHour(), Time.GetMinute());
	}

	FString StateDirFor(const FString& StateDir)
	{
		return StateDir.IsEmpty() ? WS2Diagnostics::DefaultStateDir() : StateDir;
	}

	FString MarkerPath(const FString& StateDir)
	{
		return StateDirFor(StateDir) / TEXT("SessionState.txt");
	}

	FString CrashTextPath(const FString& StateDir)
	{
		return StateDirFor(StateDir) / TEXT("LastCrash.txt");
	}

	void ReadMarker(const FString& Path, bool& bOutRunning, FString& OutStartText)
	{
		bOutRunning = false;
		OutStartText.Reset();
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			return;
		}
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		for (const FString& Line : Lines)
		{
			FString Key;
			FString Value;
			if (!Line.Split(TEXT("="), &Key, &Value))
			{
				continue;
			}
			if (Key == TEXT("running"))
			{
				bOutRunning = FCString::Atoi(*Value) != 0;
			}
			else if (Key == TEXT("started"))
			{
				OutStartText = Value.TrimStartAndEnd();
			}
		}
	}

	FString BuildConfigLabel()
	{
#if UE_BUILD_SHIPPING
		return TEXT("Shipping");
#elif UE_BUILD_DEVELOPMENT
		return TEXT("Development");
#else
		return TEXT("Debug");
#endif
	}

	FString FormatIntMap(const TMap<FString, int32>& Map)
	{
		TArray<FString> Parts;
		for (const TPair<FString, int32>& Entry : Map)
		{
			if (!Entry.Key.IsEmpty())
			{
				Parts.Add(FString::Printf(TEXT("%s:%d"), *Entry.Key, Entry.Value));
			}
		}
		Parts.Sort();
		return Parts.IsEmpty() ? FString(TEXT("-")) : FString::Join(Parts, TEXT(","));
	}
}

FString WS2Diagnostics::DefaultStateDir()
{
	return FPaths::ProjectSavedDir() / TEXT("WS2");
}

FString WS2Diagnostics::DefaultExportDir()
{
	return FPaths::ProjectSavedDir() / TEXT("WS2");
}

FString WS2Diagnostics::DeviceSummary()
{
	const FString Os = FPlatformMisc::GetOSVersion();
	const FString Cpu = FPlatformMisc::GetCPUBrand();
	FString Device = Os.IsEmpty() ? FString(FPlatformProperties::PlatformName()) : Os;
	if (!Cpu.IsEmpty())
	{
		Device += TEXT(" · ") + Cpu;
	}
	return Device;
}

FString WS2Diagnostics::Format(const FWS2DiagnosticsSnapshot& Snapshot)
{
	const FString Device = Snapshot.Device.IsEmpty() ? FString(TEXT("unbekannt")) : Snapshot.Device;
	const FString Session = Snapshot.SessionStartUtc.IsEmpty() ? FString(TEXT("unbekannt")) : Snapshot.SessionStartUtc;
	const FString Crash = Snapshot.LastCrashUtc.IsEmpty() ? FString(TEXT("keiner")) : Snapshot.LastCrashUtc;
	return FString::Printf(
		TEXT("FPS Ø %s · Bild %s ms\nQualität %s · Auto-Qualität %s\nGerät %s\nSitzung seit %s\nLetzter Absturz: %s"),
		*Number(Snapshot.Fps, 1), *Number(Snapshot.FrameMs, 1), *Snapshot.QualityLabel,
		Snapshot.bAutoQuality ? TEXT("AN") : TEXT("AUS"), *Device, *Session, *Crash);
}

void WS2Diagnostics::BeginSession(const FDateTime& NowUtc, const FString& StateDir)
{
	const FString Path = MarkerPath(StateDir);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
	bool bWasRunning = false;
	FString PreviousStart;
	ReadMarker(Path, bWasRunning, PreviousStart);
	if (bWasRunning)
	{
		// The previous session never reached EndPlay: remember its start time.
		FFileHelper::SaveStringToFile(PreviousStart.IsEmpty() ? FString(TEXT("unbekannt")) : PreviousStart,
			*CrashTextPath(StateDir), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
	const FString StartText = FormatUtc(NowUtc);
	const FString Marker = FString::Printf(TEXT("running=1\nstarted=%s\n"), *StartText);
	FFileHelper::SaveStringToFile(Marker, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void WS2Diagnostics::MarkCleanExit(const FString& StateDir)
{
	const FString Path = MarkerPath(StateDir);
	bool bWasRunning = false;
	FString StartText;
	ReadMarker(Path, bWasRunning, StartText);
	const FString Marker = FString::Printf(TEXT("running=0\nstarted=%s\n"), StartText.IsEmpty() ? TEXT("-") : *StartText);
	FFileHelper::SaveStringToFile(Marker, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

FString WS2Diagnostics::LastCrashText(const FString& StateDir)
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *CrashTextPath(StateDir)))
	{
		return FString();
	}
	return Text.TrimStartAndEnd();
}

FString WS2Diagnostics::SessionStartText(const FString& StateDir)
{
	bool bRunning = false;
	FString Start;
	ReadMarker(MarkerPath(StateDir), bRunning, Start);
	return Start.StartsWith(TEXT("-")) ? FString() : Start;
}

FString WS2Diagnostics::CollectLogTail(int32 MaxLines, FString* OutLogPath)
{
	if (GLog)
	{
		GLog->Flush();
	}
	if (OutLogPath)
	{
		OutLogPath->Reset();
	}
	FString Text;
	FString FoundLogPath;
	TArray<FString> Candidates;
	// -abslog= and -log= carry the explicit log path on desktop and on the
	// headless proofs. GetAbsoluteLogFilename() can still point at the default
	// Saved/Logs path, so read the command line first.
	FString CommandLog;
	if (FParse::Value(FCommandLine::Get(), TEXT("abslog="), CommandLog)
		|| FParse::Value(FCommandLine::Get(), TEXT("log="), CommandLog))
	{
		CommandLog = CommandLog.TrimQuotes();
	}
	if (CommandLog.IsEmpty())
	{
		// Fallback token scan: keeps working when a launcher wraps the path or
		// appends extra switches on the same line.
		const FString CmdLine = FCommandLine::Get();
		for (const TCHAR* Prefix : { TEXT("-abslog="), TEXT("-log=") })
		{
			int32 Pos = CmdLine.Find(Prefix, ESearchCase::IgnoreCase);
			if (Pos != INDEX_NONE)
			{
				Pos += FCString::Strlen(Prefix);
				FString Rest = CmdLine.Mid(Pos);
				int32 End = INDEX_NONE;
				if (!Rest.StartsWith(TEXT("\"")) && Rest.FindChar(TEXT(' '), End))
				{
					Rest.LeftInline(End);
				}
				CommandLog = Rest.TrimQuotes().TrimStartAndEnd();
				if (!CommandLog.IsEmpty())
				{
					break;
				}
			}
		}
	}
	if (!CommandLog.IsEmpty())
	{
		Candidates.AddUnique(FPaths::ConvertRelativePathToFull(CommandLog));
	}
	const FString ActiveLog = FPlatformOutputDevices::GetAbsoluteLogFilename();
	if (!ActiveLog.IsEmpty())
	{
		Candidates.AddUnique(ActiveLog);
	}
	Candidates.AddUnique(FPaths::ProjectLogDir() / (FString(FApp::GetProjectName()) + TEXT(".log")));
	Candidates.AddUnique(FPaths::ProjectLogDir() / TEXT("WiesbadenSurvivors2.log"));
	// The active log is held open for writing by the engine. A plain reader
	// does not share write access on Windows and silently fails, so open it
	// with FILEREAD_AllowWrite before giving up.
	const auto ReadLogShared = [](const FString& Path, FString& OutText) -> bool
	{
		TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path, FILEREAD_AllowWrite | FILEREAD_Silent));
		if (!Reader.IsValid())
		{
			return false;
		}
		const int64 Size = Reader->TotalSize();
		if (Size <= 0 || Size > 32 * 1024 * 1024)
		{
			return false;
		}
		TArray<uint8> Data;
		Data.SetNumUninitialized(static_cast<int32>(Size));
		Reader->Serialize(Data.GetData(), Size);
		OutText.Reset();
		FFileHelper::BufferToString(OutText, Data.GetData(), Data.Num());
		return !OutText.IsEmpty();
	};
	for (const FString& Candidate : Candidates)
	{
		if (!Candidate.IsEmpty() && IFileManager::Get().FileExists(*Candidate)
			&& ReadLogShared(Candidate, Text))
		{
			FoundLogPath = FPaths::ConvertRelativePathToFull(Candidate);
			break;
		}
	}
	if (Text.IsEmpty())
	{
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *(FPaths::ProjectLogDir() / TEXT("*.log")), true, false);
		for (const FString& File : Files)
		{
			const FString Candidate = FPaths::ProjectLogDir() / File;
			FString CandidateText;
			if (ReadLogShared(Candidate, CandidateText))
			{
				Text = MoveTemp(CandidateText);
				FoundLogPath = FPaths::ConvertRelativePathToFull(Candidate);
				break;
			}
		}
	}
	// The engine keeps the default project log in Saved/Logs, but some
	// launchers write it to <Project>/Build or another relative folder. Scan
	// the project root depth used by the proofs when the direct paths missed.
	if (Text.IsEmpty())
	{
		TArray<FString> RootLogs;
		IFileManager::Get().FindFiles(RootLogs, *(FPaths::ProjectDir() / TEXT("*.log")), true, false);
		for (const FString& File : RootLogs)
		{
			const FString Candidate = FPaths::ProjectDir() / File;
			FString CandidateText;
			if (ReadLogShared(Candidate, CandidateText))
			{
				Text = MoveTemp(CandidateText);
				FoundLogPath = FPaths::ConvertRelativePathToFull(Candidate);
				break;
			}
		}
	}
	if (OutLogPath)
	{
		*OutLogPath = FoundLogPath;
	}
	if (Text.IsEmpty())
	{
		return FString();
	}
	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines, false);
	const int32 Keep = FMath::Clamp(MaxLines, 1, 400);
	const int32 First = FMath::Max(0, Lines.Num() - Keep);
	TArray<FString> Tail;
	Tail.Reserve(Lines.Num() - First);
	for (int32 Index = First; Index < Lines.Num(); ++Index)
	{
		Tail.Add(Lines[Index]);
	}
	FString Out = FString::Join(Tail, TEXT("\n"));
	if (Out.Len() > 20000)
	{
		Out = Out.RightChop(Out.Len() - 20000);
	}
	return Out;
}

FString WS2Diagnostics::FormatPackage(const FWS2DiagnosticsExportRequest& Request, const FString& LogText)
{
	const FWS2DiagnosticsSnapshot& Snapshot = Request.Snapshot;
	FString Version = Request.Version.IsEmpty() ? FString(FApp::GetBuildVersion()) : Request.Version;
	if (Version.IsEmpty())
	{
		Version = TEXT("unbekannt");
	}
	const FString Platform = Request.Platform.IsEmpty() ? FString(FPlatformProperties::PlatformName()) : Request.Platform;
	const FString BuildConfig = Request.BuildConfig.IsEmpty() ? BuildConfigLabel() : Request.BuildConfig;
	const FString Device = Snapshot.Device.IsEmpty() ? DeviceSummary() : Snapshot.Device;
	bool bMarkerRunning = false;
	FString MarkerStart;
	ReadMarker(MarkerPath(Request.StateDir), bMarkerRunning, MarkerStart);
	const FString SessionStart = !Snapshot.SessionStartUtc.IsEmpty() ? Snapshot.SessionStartUtc : MarkerStart;
	const FString LastCrash = !Snapshot.LastCrashUtc.IsEmpty() ? Snapshot.LastCrashUtc : LastCrashText(Request.StateDir);

	FString Out;
	Out.Reserve(2048 + LogText.Len());
	Out += TEXT("WS2-DIAGNOSE-1\n");
	Out += TEXT("Hinweis: Kompakter Diagnosebericht mit lokalen Logzeilen und Pfaden. Vor dem Weitergeben prüfen.\n");
	Out += TEXT("[SYSTEM]\n");
	Out += FString::Printf(TEXT("Version=%s\n"), *Version);
	Out += FString::Printf(TEXT("Plattform=%s\n"), *Platform);
	Out += FString::Printf(TEXT("Build=%s\n"), *BuildConfig);
	Out += FString::Printf(TEXT("Geraet=%s\n"), *Device);
	Out += FString::Printf(TEXT("ZeitUTC=%s\n"), *FormatUtc(Request.UtcNow));
	Out += TEXT("[SITZUNG]\n");
	Out += TEXT("Sitzungsmarker=SessionState.txt\n");
	Out += FString::Printf(TEXT("MarkerAktiv=%d\n"), bMarkerRunning ? 1 : 0);
	Out += FString::Printf(TEXT("SitzungGestartet=%s\n"), SessionStart.IsEmpty() ? TEXT("unbekannt") : *SessionStart);
	Out += FString::Printf(TEXT("LetzterAbsturz=%s\n"), LastCrash.IsEmpty() ? TEXT("keiner") : *LastCrash);
	Out += FString::Printf(TEXT("FPS=%s\n"), *Number(Snapshot.Fps, 1));
	Out += FString::Printf(TEXT("BildMs=%s\n"), *Number(Snapshot.FrameMs, 1));
	Out += FString::Printf(TEXT("Qualitaet=%s\n"), Snapshot.QualityLabel.IsEmpty() ? TEXT("unbekannt") : *Snapshot.QualityLabel);
	Out += FString::Printf(TEXT("AutoQualitaet=%s\n"), Snapshot.bAutoQuality ? TEXT("AN") : TEXT("AUS"));
	if (!Request.CurrentRun.IsEmpty())
	{
		Out += FString::Printf(TEXT("AktuellerLauf=%s\n"), *Request.CurrentRun);
	}
	Out += TEXT("[PROFIL]\n");
	if (Request.bHasProfile)
	{
		const FWS2ProfileSnapshot& P = Request.Profile;
		const int32 DailyScore = P.DailyBestScore > 0
			? P.DailyBestScore : WS2RunModes::DailyScore(P.DailyBestWave, P.DailyBestKills);
		Out += TEXT("Spielstand=vorhanden\n");
		Out += FString::Printf(TEXT("BesteWelle=%d\n"), P.BestWave);
		Out += FString::Printf(TEXT("BesteKills=%d\n"), P.BestKills);
		Out += FString::Printf(TEXT("Runden=%d\n"), P.Runs);
		Out += FString::Printf(TEXT("GesamtKills=%d\n"), P.TotalKills);
		Out += FString::Printf(TEXT("BesteArena=%s\n"), P.BestArena.IsEmpty() ? TEXT("-") : *P.BestArena);
		Out += FString::Printf(TEXT("ArenaGeschafft=%d\n"), P.bArenaCleared ? 1 : 0);
		Out += FString::Printf(TEXT("EndlosBestwelle=%d\n"), P.BestEndlessWave);
		Out += FString::Printf(TEXT("EndlosBestkills=%d\n"), P.BestEndlessKills);
		Out += FString::Printf(TEXT("TagesDatum=%s\n"), P.DailyDateKey.IsEmpty() ? TEXT("-") : *P.DailyDateKey);
		Out += FString::Printf(TEXT("TagesBestwelle=%d\n"), P.DailyBestWave);
		Out += FString::Printf(TEXT("TagesBestkills=%d\n"), P.DailyBestKills);
		Out += FString::Printf(TEXT("TagesBestpunkte=%d\n"), DailyScore);
		Out += FString::Printf(TEXT("Bedrohungsstufe=%d\n"), P.SelectedThreatTier);
		Out += FString::Printf(TEXT("MeisterschaftXp=%s\n"), *FormatIntMap(P.HeroMasteryXp));
		Out += FString::Printf(TEXT("ArenaMedaillen=%s\n"), *FormatIntMap(P.ArenaMedals));
	}
	else
	{
		Out += TEXT("Spielstand=nicht_vorhanden\n");
	}
	Out += TEXT("[LOG]\n");
	FString Log = LogText;
	if (Log.TrimStartAndEnd().IsEmpty())
	{
		Log = TEXT("(Keine Logzeilen verfügbar.)");
	}
	Out += Log;
	if (!Out.EndsWith(TEXT("\n")))
	{
		Out += TEXT("\n");
	}
	return Out;
}

bool WS2Diagnostics::ExportPackageFile(const FWS2DiagnosticsExportRequest& Request, const FString& OutputDir,
	FString& OutPath, FString& OutMessage, FString* OutError)
{
	OutPath.Reset();
	if (OutError)
	{
		OutError->Reset();
	}
	const auto Fail = [&](const FString& Error)
	{
		if (OutError)
		{
			*OutError = Error;
		}
		OutMessage = TEXT("Diagnose-Export fehlgeschlagen: ") + Error;
		UE_LOG(LogWS2Diagnostics, Warning, TEXT("DIAGNOSTICS EXPORT result=FAIL reason=%s"), *Error);
		return false;
	};
	FString FoundLogPath;
	const FString LogText = Request.bUseLogTextOverride
		? Request.LogTextOverride : CollectLogTail(80, &FoundLogPath);
	const FString Package = FormatPackage(Request, LogText);
	const FString Dir = OutputDir.IsEmpty() ? DefaultExportDir() : OutputDir;
	IFileManager::Get().MakeDirectory(*Dir, true);
	const FDateTime Now = Request.UtcNow;
	const FString Base = FString::Printf(TEXT("Diagnosebericht_%04d%02d%02d-%02d%02d%02d"),
		Now.GetYear(), Now.GetMonth(), Now.GetDay(), Now.GetHour(), Now.GetMinute(), Now.GetSecond());
	FString Path = Dir / (Base + TEXT(".txt"));
	for (int32 Suffix = 2; Suffix < 100 && IFileManager::Get().FileExists(*Path); ++Suffix)
	{
		Path = Dir / FString::Printf(TEXT("%s-%d.txt"), *Base, Suffix);
	}
	if (!FFileHelper::SaveStringToFile(Package, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		return Fail(TEXT("Datei konnte nicht geschrieben werden."));
	}
	const int64 Bytes = IFileManager::Get().FileSize(*Path);
	if (Bytes <= 0)
	{
		return Fail(TEXT("Datei ist leer."));
	}
	OutPath = FPaths::ConvertRelativePathToFull(Path);
	OutMessage = FString::Printf(TEXT("Diagnose gespeichert: %s · %lld Bytes · Abschnitte: SYSTEM, SITZUNG, PROFIL, LOG"),
		*OutPath, Bytes);
	UE_LOG(LogWS2Diagnostics, Display, TEXT("DIAGNOSTICS EXPORT result=PASS path=%s bytes=%lld log=%s sections=4"),
		*OutPath, Bytes, FoundLogPath.IsEmpty() ? TEXT("-") : *FoundLogPath);
	return true;
}
