#include "WS2Diagnostics.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProperties.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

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

	FString MarkerPath(const FString& StateDir)
	{
		const FString Dir = StateDir.IsEmpty() ? WS2Diagnostics::DefaultStateDir() : StateDir;
		return Dir / TEXT("SessionState.txt");
	}

	FString CrashPath(const FString& StateDir)
	{
		const FString Dir = StateDir.IsEmpty() ? WS2Diagnostics::DefaultStateDir() : StateDir;
		return Dir / TEXT("LastCrash.txt");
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
}

FString WS2Diagnostics::DefaultStateDir()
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
			*CrashPath(StateDir), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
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
	if (!FFileHelper::LoadFileToString(Text, *CrashPath(StateDir)))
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
