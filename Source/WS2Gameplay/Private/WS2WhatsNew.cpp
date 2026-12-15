#include "WS2WhatsNew.h"

#include "Misc/ConfigCacheIni.h"

namespace
{
	struct FVersionNotes
	{
		const TCHAR* Version;
		const TCHAR* Lines[4];
	};

	// Small table on purpose: a new release adds one entry and the title screen
	// shows it once on every installation until the player confirms it.
	constexpr FVersionNotes Notes[] = {
		{
			TEXT("1.1.27"),
			{
				TEXT("FPS-Anzeige mit Mittel über 2 Sekunden."),
				TEXT("Effektdichte: VOLL, REDUZIERT oder MINIMAL."),
				TEXT("Haptik auf Android: Schaden, Ausweichen, Fähigkeit, Stufenaufstieg."),
				TEXT("Automatische Prüfung für Mündung und Löschwasser."),
			}
		},
	};

	constexpr TCHAR UpdateSection[] = TEXT("WS2.Update");
	constexpr TCHAR SeenVersionKey[] = TEXT("SeenVersion");
}

TArray<FString> WS2WhatsNew::LinesFor(const FString& Version)
{
	TArray<FString> Result;
	for (const FVersionNotes& Entry : Notes)
	{
		if (Version.Equals(Entry.Version, ESearchCase::IgnoreCase))
		{
			for (const TCHAR* Line : Entry.Lines)
			{
				Result.Add(Line);
			}
			break;
		}
	}
	return Result;
}

bool WS2WhatsNew::HasNotes(const FString& Version)
{
	return !LinesFor(Version).IsEmpty();
}

FText WS2WhatsNew::Heading(const FString& Version)
{
	return FText::FromString(FString::Printf(TEXT("Was ist neu in %s"), *Version));
}

bool WS2WhatsNew::TitleButtonOpensDialog(const FString& Version)
{
	return HasNotes(Version);
}

bool WS2WhatsNew::ShouldShow(const FString& RunningVersion, const FString& SeenVersion)
{
	return !RunningVersion.IsEmpty() && HasNotes(RunningVersion)
		&& !SeenVersion.Equals(RunningVersion, ESearchCase::IgnoreCase);
}

FString WS2WhatsNew::SeenVersion()
{
	FString Value;
	if (GConfig)
	{
		GConfig->GetString(UpdateSection, SeenVersionKey, Value, GGameUserSettingsIni);
	}
	return Value;
}

void WS2WhatsNew::MarkSeen(const FString& Version)
{
	if (GConfig)
	{
		GConfig->SetString(UpdateSection, SeenVersionKey, *Version, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}
