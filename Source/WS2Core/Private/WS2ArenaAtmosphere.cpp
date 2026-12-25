#include "WS2ArenaAtmosphere.h"

namespace WS2ArenaAtmosphere
{
	namespace
	{
		// Direct RGB/255 values, matching the accent hex strings in arenas.json
		// and the arena's own ground tint conversion.
		const FMood Moods[MoodCount] = {
			// Kurpark: morning mist over lawn and fountains.
			{
				TEXT("kurpark"), TEXT("Brunnennebel"), TEXT("Morgennebel über Rasen und Brunnen"),
				TEXT("arena_mood_kurpark"), 0,
				FLinearColor(0.365f, 1.000f, 0.608f, 1.f),
				FLinearColor(0.34f, 0.52f, 0.38f, 1.f), FLinearColor(0.035f, 0.070f, 0.050f, 1.f),
				0.50f, 4.6f
			},
			// Innenstadt: warm light between old facades.
			{
				TEXT("innenstadt"), TEXT("Fassadenlicht"), TEXT("Warmes Licht zwischen Gründerzeitfassaden"),
				TEXT("arena_mood_innenstadt"), 1,
				FLinearColor(1.000f, 0.886f, 0.478f, 1.f),
				FLinearColor(0.46f, 0.36f, 0.24f, 1.f), FLinearColor(0.065f, 0.045f, 0.045f, 1.f),
				0.44f, 4.6f
			},
			// Schlachthof: steam and red halls.
			{
				TEXT("schlachthof"), TEXT("Kesseldampf"), TEXT("Dampf, Glut und rote Hallen"),
				TEXT("arena_mood_schlachthof"), 2,
				FLinearColor(1.000f, 0.416f, 0.239f, 1.f),
				FLinearColor(0.40f, 0.22f, 0.16f, 1.f), FLinearColor(0.085f, 0.030f, 0.028f, 1.f),
				0.58f, 4.6f
			},
			// Labor: cold chambers and flickering tubes.
			{
				TEXT("labor"), TEXT("Röhrenflackern"), TEXT("Kalte Schleusen und flackernde Röhren"),
				TEXT("arena_mood_labor"), 3,
				FLinearColor(0.627f, 0.420f, 1.000f, 1.f),
				FLinearColor(0.24f, 0.22f, 0.38f, 1.f), FLinearColor(0.045f, 0.040f, 0.070f, 1.f),
				0.40f, 4.6f
			},
			// Rheinufer: pale mist layers from the water.
			{
				TEXT("rheinufer"), TEXT("Uferwind"), TEXT("Salzige Gischt und ferne Kräne"),
				TEXT("arena_mood_rheinufer"), 4,
				FLinearColor(0.224f, 0.902f, 1.000f, 1.f),
				FLinearColor(0.26f, 0.44f, 0.54f, 1.f), FLinearColor(0.025f, 0.055f, 0.085f, 1.f),
				0.60f, 4.6f
			},
			// Warmer Damm: golden light over the promenade.
			{
				TEXT("warmerdamm"), TEXT("Abendgold"), TEXT("Goldenes Licht über der Promenade"),
				TEXT("arena_mood_warmerdamm"), 5,
				FLinearColor(1.000f, 0.824f, 0.243f, 1.f),
				FLinearColor(0.52f, 0.38f, 0.32f, 1.f), FLinearColor(0.060f, 0.045f, 0.075f, 1.f),
				0.48f, 4.6f
			},
			// Neroberg: rose light over the misty height.
			{
				TEXT("neroberg"), TEXT("Rosenwind"), TEXT("Rosenblüten über dunstiger Höhe"),
				TEXT("arena_mood_neroberg"), 6,
				FLinearColor(1.000f, 0.180f, 0.533f, 1.f),
				FLinearColor(0.42f, 0.28f, 0.38f, 1.f), FLinearColor(0.070f, 0.035f, 0.065f, 1.f),
				0.52f, 4.6f
			},
			// Proberaum: the plain arena. Clean ground, no haze, no cue.
			{
				TEXT("proberaum"), TEXT("Klarer Boden"), TEXT("Nur Boden und Rand – nichts bewegt sich"),
				TEXT(""), 7,
				FLinearColor(0.498f, 0.831f, 1.000f, 1.f),
				FLinearColor(0.46f, 0.52f, 0.58f, 1.f), FLinearColor(0.060f, 0.070f, 0.090f, 1.f),
				0.40f, 4.6f, false
			}
		};
	}

	bool Validate(FString* OutError)
	{
		const auto Fail = [OutError](const FString& Message)
		{
			if (OutError)
			{
				*OutError = Message;
			}
			return false;
		};
		for (int32 Index = 0; Index < MoodCount; ++Index)
		{
			const FMood& Entry = Moods[Index];
			if (!Entry.ArenaId[0] || !Entry.Label[0] || !Entry.Tagline[0] || (Entry.bCue && !Entry.CueName[0]))
			{
				return Fail(FString::Printf(TEXT("empty arena mood text at %d"), Index));
			}
			if (Entry.Slot != Index)
			{
				return Fail(FString::Printf(TEXT("slot mismatch at %d"), Index));
			}
			if (Entry.bCue && FCString::Strncmp(Entry.CueName, TEXT("arena_mood_"), 11) != 0)
			{
				return Fail(FString::Printf(TEXT("cue name prefix mismatch at %d"), Index));
			}
			if (Entry.IntroDuration < 3.f || Entry.IntroDuration > 6.f
				|| Entry.HazeDensity < 0.2f || Entry.HazeDensity > 0.8f)
			{
				return Fail(FString::Printf(TEXT("numeric range out of bounds at %d"), Index));
			}
			if (Entry.Accent.A < 0.99f || Entry.Accent.GetLuminance() < 0.2f)
			{
				return Fail(FString::Printf(TEXT("accent colour too dim or transparent at %d"), Index));
			}
			if (Entry.HazeColor.A < 0.99f || Entry.ShadowColor.A < 0.99f
				|| Entry.HazeColor.GetLuminance() <= Entry.ShadowColor.GetLuminance() + 0.05f)
			{
				return Fail(FString::Printf(TEXT("haze/shadow colours invalid at %d"), Index));
			}
			for (int32 Other = 0; Other < Index; ++Other)
			{
				const FMood& Prev = Moods[Other];
				if (FCString::Strcmp(Entry.ArenaId, Prev.ArenaId) == 0
					|| FCString::Strcmp(Entry.Label, Prev.Label) == 0
					|| FCString::Strcmp(Entry.Tagline, Prev.Tagline) == 0
					|| (Entry.bCue && Prev.bCue && FCString::Strcmp(Entry.CueName, Prev.CueName) == 0))
				{
					return Fail(FString::Printf(TEXT("duplicate arena mood entry at %d"), Index));
				}
				const FLinearColor AccentDiff = Entry.Accent - Prev.Accent;
				if (FMath::Abs(AccentDiff.R) + FMath::Abs(AccentDiff.G) + FMath::Abs(AccentDiff.B) < 0.15f)
				{
					return Fail(FString::Printf(TEXT("arena accents too close at %d/%d"), Index, Other));
				}
			}
		}
		if (OutError)
		{
			OutError->Reset();
		}
		return true;
	}

	const FMood* Find(const FString& ArenaId)
	{
		for (const FMood& Mood : Moods)
		{
			if (ArenaId == Mood.ArenaId)
			{
				return &Mood;
			}
		}
		return nullptr;
	}

	const FMood& FindOrFallback(const FString& ArenaId)
	{
		if (const FMood* Mood = Find(ArenaId))
		{
			return *Mood;
		}
		return Moods[0];
	}

	int32 IndexFor(const FString& ArenaId)
	{
		for (int32 Index = 0; Index < MoodCount; ++Index)
		{
			if (ArenaId == Moods[Index].ArenaId)
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	bool HasCue(int32 Slot)
	{
		return Slot >= 0 && Slot < MoodCount && Moods[Slot].bCue;
	}

	FString BuildMoodLine(const FMood& Mood)
	{
		return FString::Printf(TEXT("%s · %s"), Mood.Label, Mood.Tagline);
	}

	FString BuildMoodLine(const FString& ArenaId)
	{
		if (const FMood* Mood = Find(ArenaId))
		{
			return BuildMoodLine(*Mood);
		}
		return FString();
	}

	FString BuildIntroTitle(const FString& ArenaName, const FString& MoodLabel)
	{
		if (ArenaName.IsEmpty())
		{
			return MoodLabel;
		}
		if (MoodLabel.IsEmpty())
		{
			return ArenaName;
		}
		return FString::Printf(TEXT("%s · %s"), *ArenaName, *MoodLabel);
	}

	FString BuildIntroTitle(const FString& ArenaName, const FMood& Mood)
	{
		return BuildIntroTitle(ArenaName, FString(Mood.Label));
	}

	FString BuildLobbyMoodLine(const TArray<FString>& ArenaIds, int32 ArenaIndex)
	{
		return ArenaIds.IsValidIndex(ArenaIndex) ? BuildMoodLine(ArenaIds[ArenaIndex]) : FString();
	}

	float IntroOpacity(float TimeLeft, float Duration, bool bReduceFlash)
	{
		if (TimeLeft <= 0.f || Duration <= 0.f)
		{
			return 0.f;
		}
		const float ClampedLeft = FMath::Min(TimeLeft, Duration);
		const float Age = Duration - ClampedLeft;
		const float FadeIn = FMath::Clamp(Age / 0.35f, 0.f, 1.f);
		const float FadeOut = FMath::Clamp(ClampedLeft / 0.65f, 0.f, 1.f);
		const float Alpha = FMath::Min(FadeIn, FadeOut);
		return FMath::Clamp(Alpha * (bReduceFlash ? ReduceFlashIntroAlpha : 1.f), 0.f, 1.f);
	}
}
