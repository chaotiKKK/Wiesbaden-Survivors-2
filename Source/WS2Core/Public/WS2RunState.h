#pragma once

#include "CoreMinimal.h"
#include "WS2RunState.generated.h"

namespace WS2
{
	inline constexpr int32 MerchantOfferCount = 4;
}

UENUM()
enum class EWS2RunOutcome : uint8
{
	InProgress,
	Defeat,
	Victory
};

UENUM()
enum class EWS2RunMode : uint8
{
	Standard,
	Endless,
	Daily
};

UENUM()
enum class EWS2AbilityCueShape : uint8
{
	Ring,
	Cone,
	Line,
	Field,
	Burst,
	DartVolley,
	Bullseye,
	WaterJet
};

/** Timed world-space geometry owned by the casting pawn. */
USTRUCT()
struct WS2CORE_API FWS2AbilityCue
{
	GENERATED_BODY()

	UPROPERTY()
	EWS2AbilityCueShape Shape = EWS2AbilityCueShape::Ring;

	UPROPERTY()
	FVector Origin = FVector::ZeroVector;

	UPROPERTY()
	FVector Target = FVector::ZeroVector;

	UPROPERTY()
	FColor Tint = FColor::White;

	// Cone half-angle in degrees, line half-width or circular radius in world units.
	UPROPERTY()
	float Radius = 0.f;

	UPROPERTY()
	float StartTime = 0.f;

	UPROPERTY()
	float EndTime = 0.f;

	// Short comic phrase for the local HUD; empty for geometry-only cues.
	UPROPERTY()
	FString Text;
};

UENUM()
enum class EWS2BossWarningStyle : uint8
{
	Ring,
	Fan,
	Cross,
	Scatter,
	Charge
};

/** Real launch paths and impact time for one authoritative boss attack. */
USTRUCT()
struct WS2CORE_API FWS2BossWarning
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Serial = 0;

	UPROPERTY()
	int32 Phase = 0;

	UPROPERTY()
	EWS2BossWarningStyle Style = EWS2BossWarningStyle::Ring;

	UPROPERTY()
	FName Pattern;

	/** Short phase goal and counter-play hint, copied from the boss data. */
	UPROPERTY()
	FString Task;

	UPROPERTY()
	FString Counter;

	UPROPERTY()
	FVector Origin = FVector::ZeroVector;

	UPROPERTY()
	TArray<FVector> Ends;

	UPROPERTY()
	float HalfWidth = 0.f;

	UPROPERTY()
	float StartTime = 0.f;

	UPROPERTY()
	float ImpactTime = 0.f;
};

UENUM()
enum class EWS2SpawnTelegraphSource : uint8
{
	WaveBeat,
	Summoner,
	BossAdd,
	/** Closing pulse beat with the short 0.42 s lead and up to ten enemies. */
	WaveBeatCatchUp
};

/** Shared presentation values for spawn previews; gameplay timing stays in the director. */
namespace WS2SpawnTelegraphVisual
{
	// Warning lead (seconds an enemy is announced on the floor before it exists)
	// and display durations, shared by the director, the crowd queue and the
	// renderer so the HUD countdown, the filling patch and the actual spawn
	// always agree on one number. 1.10 s gives the player time to read and
	// avoid the marked spot; catch-up and summoner beats stay shorter because
	// their groups are already on screen.
	constexpr float WaveBeatLeadSeconds = 1.10f;
	constexpr float CatchUpLeadSeconds = 0.42f;
	constexpr float CrowdLeadSeconds = 0.85f;
	// A telegraph stays visible slightly before its start and after its impact so
	// a late replicated row does not flicker for one frame.
	constexpr float TelegraphPreWindowSeconds = 0.04f;
	constexpr float TelegraphPostWindowSeconds = 0.09f;
	// The floor patch is drawn wider than the raw enemy radius so it reads on
	// a phone screen and in a moving fight.
	constexpr float PatchRadiusScale = 1.24f;
	constexpr float CatchUpRadiusScale = 1.27f;
	constexpr float CatchUpStripeWidthScale = 2.0f;
	constexpr float CatchUpAfterglowSeconds = 0.42f;
	constexpr int32 CatchUpRingSegments = 8;
	constexpr float CoreStartFraction = 0.16f;
	constexpr float CoreEndFraction = 0.86f;

	inline bool IsCatchUp(EWS2SpawnTelegraphSource Source)
	{
		return Source == EWS2SpawnTelegraphSource::WaveBeatCatchUp;
	}

	inline const TCHAR* CatchUpTimerLabel()
	{
		// The closing block is the rest of the wave roster, not only melee.
		return TEXT("SCHLUSSBLOCK · LETZTE GEGNER");
	}

	/** Radius of the filling centre that counts the warning down to the spawn. */
	inline float CoreRadius(float PatchR, float Progress)
	{
		return PatchR * FMath::Lerp(CoreStartFraction, CoreEndFraction, FMath::Clamp(Progress, 0.f, 1.f));
	}

	/** Exact HUD line for the next announced spawn: count and seconds left. */
	inline FString FormatSpawnWarning(int32 Count, float SecondsLeft, bool bCatchUp)
	{
		if (Count <= 0)
		{
			return FString();
		}
		const float Seconds = FMath::Max(0.f, SecondsLeft);
		return bCatchUp
			? FString::Printf(TEXT("SCHLUSSBLOCK · %d GEGNER · %.1f s"), Count, Seconds)
			: FString::Printf(TEXT("VORWARNUNG · %d GEGNER · %.1f s"), Count, Seconds);
	}

	/** Radius of one floor patch. Normal previews keep the old 0.78-1.03 ramp. */
	inline float PatchRadius(float Radius, float Progress, bool bCatchUp)
	{
		const float R = Radius * FMath::Lerp(0.78f, 1.03f, FMath::Clamp(Progress, 0.f, 1.f))
			* PatchRadiusScale;
		return bCatchUp ? R * CatchUpRadiusScale : R;
	}

	/** Catch-up stripes use twice the thickness of the normal warning stripes. */
	inline float StripeWidth(float R, bool bCatchUp)
	{
		const float Normal = FMath::Max(6.0f, R * 0.10f);
		return bCatchUp ? Normal * 2.f : Normal;
	}

	/** Expanding octagon ring radius after the catch-up enemies have spawned. */
	inline float AfterglowRadius(float Radius, float Progress)
	{
		const float Start = Radius * 1.03f * CatchUpRadiusScale;
		return Start * FMath::Lerp(1.0f, 1.38f, FMath::Clamp(Progress, 0.f, 1.f));
	}
}

/** Short Brotato-like spawn preview: one hatched floor patch per incoming enemy. */
USTRUCT()
struct WS2CORE_API FWS2SpawnTelegraph
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Serial = 0;

	UPROPERTY()
	FVector2D WorldPos = FVector2D::ZeroVector;

	UPROPERTY()
	float Radius = 60.f;

	UPROPERTY()
	float StartTime = 0.f;

	UPROPERTY()
	float ImpactTime = 0.f;

	/** Enemy that will arrive when the hatch ends; lets clients and traces name the spawn. */
	UPROPERTY()
	FName EnemyId = NAME_None;

	/** Where the spawn comes from: regular wave beat, summoner ability or boss add. */
	UPROPERTY()
	EWS2SpawnTelegraphSource Source = EWS2SpawnTelegraphSource::WaveBeat;
};

struct FWS2AbilityHudState
{
	FString Name;
	FString Description;
	// The local pawn's active speech cue, shown as a comic bubble near the player.
	FString SpeechText;
	float CooldownLeft = 0.f;
	float CooldownTotal = 0.f;
	int32 Rank = 1;
	bool bPassive = false;
	bool bAvailable = false;
	bool bSpentThisWave = false;
};

USTRUCT()
struct WS2CORE_API FWS2ShopWeaponSlot
{
	GENERATED_BODY()

	static constexpr int32 Count = 6;

	UPROPERTY()
	FString Label;

	UPROPERTY()
	int32 Tier = INDEX_NONE;

	UPROPERTY()
	int32 Refund = 0;

	/** Number of original weapons represented by this slot (0 when empty). */
	UPROPERTY()
	int32 FusionIngredientCount = 0;

	/** Base weapon id, used by the recipe preview and shop tags. */
	UPROPERTY()
	FString WeaponId;

	/** Donor weapon ids already fused into this slot. */
	UPROPERTY()
	TArray<FString> DonorIds;

	/** Original tier of each donor, parallel to DonorIds (0 for legacy views). */
	UPROPERTY()
	TArray<int32> DonorTiers;

	/** Named recipe currently active on this slot, empty for an experiment. */
	UPROPERTY()
	FString RecipeName;

	/** What the fusion added over the unfused base row, e.g. "+20 % Schaden · +Eis". */
	UPROPERTY()
	FString FusionGains;
};

/** One fusion recipe as shown in the shop recipe list. */
USTRUCT()
struct WS2CORE_API FWS2FusionRecipeView
{
	GENERATED_BODY()

	UPROPERTY()
	FString Id;

	UPROPERTY()
	FString Name;

	UPROPERTY()
	FString Formula;

	UPROPERTY()
	FString Description;

	UPROPERTY()
	FString Status;

	UPROPERTY()
	FString Missing;

	UPROPERTY()
	FString BaseId;

	UPROPERTY()
	TArray<FString> Requires;

	UPROPERTY()
	int32 Progress = 0;

	UPROPERTY()
	int32 Total = 0;

	UPROPERTY()
	bool bReady = false;

	UPROPERTY()
	bool bActive = false;

	/** The recipe base is owned, even when partners are still missing. */
	UPROPERTY()
	bool bHasBase = false;

	/** Base owned and exactly one partner missing: the reward is one pick away. */
	UPROPERTY()
	bool bNearlyReady = false;

	/** Shop preview of the recipe gains ("+10 % Schaden · +Feuer-Effekt"), from the fusion rules. */
	UPROPERTY()
	FString PreviewGains;
};

/** One line of a shop card's "aktuell → nach dem Kauf" comparison. */
USTRUCT()
struct WS2CORE_API FWS2OfferCompareRow
{
	GENERATED_BODY()

	/** Stat or weapon value name ("Schaden", "Tempo", "Takt"). */
	UPROPERTY()
	FString Label;

	/** "%" or "s" for values shown with a unit; empty for plain numbers. */
	UPROPERTY()
	FString Unit;

	UPROPERTY()
	float Before = 0.f;

	UPROPERTY()
	float After = 0.f;

	/** False for a brand new weapon without a current value ("– → X"). */
	UPROPERTY()
	bool bHasBefore = true;

	/** The purchase changes nothing (zero gain or stat already at its ceiling). */
	UPROPERTY()
	bool bUnchanged = false;

	/** Lower is better (weapon cooldown), so a decrease is an improvement. */
	UPROPERTY()
	bool bLowerIsBetter = false;

	bool operator==(const FWS2OfferCompareRow& Other) const
	{
		return Label.Equals(Other.Label, ESearchCase::CaseSensitive)
			&& Unit.Equals(Other.Unit, ESearchCase::CaseSensitive)
			&& FMath::IsNearlyEqual(Before, Other.Before, 0.001f)
			&& FMath::IsNearlyEqual(After, Other.After, 0.001f)
			&& bHasBefore == Other.bHasBefore && bUnchanged == Other.bUnchanged
			&& bLowerIsBetter == Other.bLowerIsBetter;
	}
};

/** Authoritative shop card in the order offered to its buyer. */
USTRUCT()
struct WS2CORE_API FWS2ShopOffer
{
	GENERATED_BODY()

	UPROPERTY()
	FString Kind = TEXT("stat");

	UPROPERTY()
	FString Id;

	UPROPERTY()
	FString Label;

	UPROPERTY()
	FString Effect;

	UPROPERTY()
	float Amount = 0.f;

	/** How often this stat was already picked when the card was drawn. */
	UPROPERTY()
	int32 PriorPicks = 0;

	UPROPERTY()
	int32 Tier = 0;

	UPROPERTY()
	int32 CurrentWeaponTier = INDEX_NONE;

	UPROPERTY()
	int32 Cost = 0;

	UPROPERTY()
	int32 Revision = 0;

	UPROPERTY()
	bool bAvailable = true;

	UPROPERTY()
	bool bSynergyWeapon = false;

	UPROPERTY()
	bool bReserved = false;

	/** "Aktuell → nach dem Kauf" rows, computed with the same stat caps as ApplyStat. */
	UPROPERTY()
	TArray<FWS2OfferCompareRow> Compare;

	// Set only on the current buyer's HUD copy.
	bool bAlreadyEquipped = false;

	bool operator==(const FWS2ShopOffer& Other) const
	{
		return Kind.Equals(Other.Kind, ESearchCase::CaseSensitive)
			&& Id.Equals(Other.Id, ESearchCase::CaseSensitive)
			&& Label.Equals(Other.Label, ESearchCase::CaseSensitive)
			&& Effect.Equals(Other.Effect, ESearchCase::CaseSensitive)
			&& Amount == Other.Amount && PriorPicks == Other.PriorPicks
			&& Tier == Other.Tier && CurrentWeaponTier == Other.CurrentWeaponTier
			&& Cost == Other.Cost && Revision == Other.Revision && bAvailable == Other.bAvailable
			&& bSynergyWeapon == Other.bSynergyWeapon && bReserved == Other.bReserved
			&& Compare == Other.Compare
			&& bAlreadyEquipped == Other.bAlreadyEquipped;
	}
};

/** Which clock the HUD shows; the server owns the value. */
UENUM()
enum class EWS2WaveClockMode : uint8
{
	Hidden,
	Countdown,
	Timed,
	Boss
};

/**
 * Replicated wave clock: one source for the HUD, the trace and the proofs.
 * Mode is the display selector; bTimedWave is the only permission to show the
 * running wave's remaining seconds. It is false in a pre-wave countdown and
 * whenever a boss owns the fight, so no consumer can render stale wave
 * seconds. Resolve always emits bTimedWave == (Mode == Timed).
 */
USTRUCT()
struct WS2CORE_API FWS2WaveClock
{
	GENERATED_BODY()

	UPROPERTY()
	EWS2WaveClockMode Mode = EWS2WaveClockMode::Hidden;

	/** Seconds left in a countdown or a timed wave; always zero in boss mode. */
	UPROPERTY()
	float Seconds = 0.f;

	/** One-based boss phase while the boss clock runs, otherwise zero. */
	UPROPERTY()
	int32 BossPhase = 0;

	/** True only while the HUD may show the running wave's seconds; false in a countdown or boss fight. */
	UPROPERTY()
	bool bTimedWave = false;
};

namespace WS2::WaveClock
{
	/**
	 * Resolves the one clock HUD, trace and proofs read. bDirectorTimedWave
	 * comes verbatim from UWS2WaveDirector::IsTimedWave(); on top of that a
	 * living boss always owns its fight, so even a fixture boss the director
	 * did not spawn suppresses the countdown. The resolved bTimedWave is the
	 * only permission to render the running wave's seconds: while it is false
	 * during a live wave the clock reports boss mode with zero seconds, never a
	 * countdown that can stick at 0 s. A pending pre-wave countdown is its own
	 * display mode and keeps its own seconds.
	 */
	inline FWS2WaveClock Resolve(bool bWaveActive, bool bDirectorTimedWave, bool bBossAlive,
		int32 BossPhase, float WaveTimeLeft, bool bHasCountdown, float CountdownSeconds)
	{
		FWS2WaveClock Clock;
		Clock.bTimedWave = bWaveActive && bDirectorTimedWave && !bBossAlive;
		if (bWaveActive && !Clock.bTimedWave)
		{
			Clock.Mode = EWS2WaveClockMode::Boss;
			Clock.BossPhase = FMath::Max(0, BossPhase);
			Clock.Seconds = 0.f;
			return Clock;
		}
		if (bHasCountdown)
		{
			Clock.Mode = EWS2WaveClockMode::Countdown;
			Clock.Seconds = FMath::Max(0.f, CountdownSeconds);
			return Clock;
		}
		if (Clock.bTimedWave)
		{
			Clock.Mode = EWS2WaveClockMode::Timed;
			Clock.Seconds = FMath::Max(0.f, WaveTimeLeft);
		}
		return Clock;
	}

	/** The single HUD formatting owner; the automation test drives this directly. */
	inline FString FormatHud(const FWS2WaveClock& Clock, int32 Wave, bool bShopOpen, bool bWaveActive,
		bool bLevelUp, bool bMobileLayout, int32 AliveEnemies)
	{
		if (Clock.Mode == EWS2WaveClockMode::Boss)
		{
			return Clock.BossPhase > 0
				? FString::Printf(TEXT("BOSSKAMPF · PHASE %d"), Clock.BossPhase)
				: FString(TEXT("BOSSKAMPF"));
		}
		if (Clock.Mode == EWS2WaveClockMode::Countdown)
		{
			const int32 Seconds = FMath::CeilToInt(Clock.Seconds);
			return Seconds > 0
				? FString::Printf(TEXT("Start in %d s"), Seconds)
				: FString(TEXT("Startet …"));
		}
		if (bShopOpen && !bWaveActive)
		{
			return bMobileLayout
				? FString(bLevelUp ? TEXT("Stufenaufstieg") : TEXT("Händler"))
				: FString::Printf(TEXT("Vorbereitung auf Welle %d"), Wave + 1);
		}
		if (Clock.Mode != EWS2WaveClockMode::Timed || !Clock.bTimedWave)
		{
			return FString();
		}
		return bMobileLayout
			? FString::Printf(TEXT("%.0f s"), FMath::CeilToFloat(Clock.Seconds))
			: FString::Printf(TEXT("%.0f s  |  %d Gegner aktiv"), FMath::CeilToFloat(Clock.Seconds), AliveEnemies);
	}
}


/** Eine Waffenzeile des Wellen-Kampfberichts: tatsaechlich bestaetigter
 *  Schaden dieser ausgeruesteten Waffe bei der Ausloesung. Id und Name kommen
 *  aus FWeaponDef; unbekannte Herkunft wird nie hier gebucht. */
USTRUCT()
struct WS2CORE_API FWS2WaveWeaponReport
{
	GENERATED_BODY()

	UPROPERTY()
	FString WeaponId;
	UPROPERTY()
	FString WeaponName;
	UPROPERTY()
	double DamageDealt = 0.0;
};

/** Eine Spielerzeile des Wellen-Kampfberichts: nur zuverlässig erfasste Werte.
 *  WeaponDamageDealt enthaelt bewaffnete Treffer plus Schild-Statusabschirmung
 *  gegenueber dem rohen Eingangsbetrag vor der Ruestung? Nein: es ist der vom
 *  Server bestaetigte Betrag (entnommene HP + absorbiertes Schild), ohne
 *  Ruestungs-Milderung des Rohwerts. Ohne zuverlaessig zugeordneten Schaden
 *  bleibt WeaponDamageDealt null und bWeaponDamageKnown ist falsch.
 *  DamageTakenBySource zaehlt den nach Abschirmung durch die Schwelle
 *  (ApplyContactDamage-Gates) tatsaechlich erlittenen HP-Verlust pro
 *  EWS2IncomingDamage-Art (Index hinter dem Enum, Count weggelassen).
 *  Kills ist allein der vom Server mitfinalisierte letzte Treffer.
 *  WeaponDamageByWeapon fuehrt die Waffen-ID ab der Ausloesung; Heldenfähigkeit
 *  und unzugeordneter Schaden bleiben getrennt und werden nie als Waffenschaden
 *  ausgewiesen. */
USTRUCT()
struct WS2CORE_API FWS2WavePlayerReport
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Slot = INDEX_NONE;
	UPROPERTY()
	FString PlayerName;
	UPROPERTY()
	FString HeroName;
	UPROPERTY()
	double WeaponDamageDealt = 0.0;
	UPROPERTY()
	bool bWeaponDamageKnown = false;
	UPROPERTY()
	TArray<FWS2WaveWeaponReport> WeaponDamageByWeapon;
	UPROPERTY()
	double AbilityDamageDealt = 0.0;
	UPROPERTY()
	bool bAbilityDamageKnown = false;
	UPROPERTY()
	double UnattributedDamageDealt = 0.0;
	UPROPERTY()
	TArray<double> DamageTakenBySource;
	UPROPERTY()
	double DamageTakenTotal = 0.0;
	UPROPERTY()
	int32 Kills = 0;
};

USTRUCT()
struct WS2CORE_API FWS2WaveCombatReport
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Wave = 0;
	UPROPERTY()
	int32 RunSerial = 0;
	UPROPERTY()
	bool bValid = false;
	UPROPERTY()
	TArray<FWS2WavePlayerReport> Players;
	// Bestaetigter Schaden ohne bekannte Spielerherkunft (z. B. Exploder-Selbstauflösung, Henry ohne Besitzer). Wird nie einer Waffe zugeordnet; mit Besitzer wird er dem Spieler als ohne Zuordnung gefuehrt.
	UPROPERTY()
	double UnattributedDamageDealt = 0.0;
};

namespace WS2::CombatReport
{
	/** Deutsche Quellennamen fuer EWS2IncomingDamage (Index = Enum-Wert). */
	inline const TCHAR* IncomingSourceLabelGerman(int32 KindIndex)
	{
		switch (KindIndex)
		{
		case 0: return TEXT("unspezifiziert");
		case 1: return TEXT("Berührung");
		case 2: return TEXT("Nahkampf");
		case 3: return TEXT("Projektil");
		case 4: return TEXT("Boss-Vorstoß");
		case 5: return TEXT("Gift");
		default: return TEXT("");
		}
	}

	inline FString FormatPlayerLineGerman(const FWS2WavePlayerReport& Row)
	{
		FString Line = FString::Printf(TEXT("%s (%s)"),
			*Row.PlayerName, *Row.HeroName);
		if (Row.bWeaponDamageKnown)
		{
			bool bFirstWeapon = true;
			for (const FWS2WaveWeaponReport& Weapon : Row.WeaponDamageByWeapon)
			{
				if (Weapon.DamageDealt > 0.0)
				{
					Line += FString::Printf(TEXT("%s%s %.0f"),
						bFirstWeapon ? TEXT("\n  ") : TEXT("  ·  "),
						*Weapon.WeaponName, Weapon.DamageDealt);
					bFirstWeapon = false;
				}
			}
			if (Row.WeaponDamageByWeapon.IsEmpty())
			{
				Line += TEXT("  ·  Waffenschaden —");
			}
		}
		else
		{
			Line += TEXT("  ·  Waffenschaden —");
		}
		if (Row.bAbilityDamageKnown)
		{
			Line += FString::Printf(TEXT("\n  Heldenfähigkeit %.0f"), Row.AbilityDamageDealt);
		}
		if (Row.UnattributedDamageDealt > 0.0)
		{
			Line += FString::Printf(TEXT("\n  ohne Zuordnung %.0f"), Row.UnattributedDamageDealt);
		}
		Line += FString::Printf(TEXT("\n  ·  Kills %d"), FMath::Max(0, Row.Kills));
		if (Row.DamageTakenTotal > 0.0)
		{
			Line += FString::Printf(TEXT("  ·  erlitten %.0f"), Row.DamageTakenTotal);
			for (int32 Kind = 0; Kind < Row.DamageTakenBySource.Num(); ++Kind)
			{
				const double Taken = Row.DamageTakenBySource[Kind];
				if (Taken > 0.0)
				{
					Line += FString::Printf(TEXT(" (%s %.0f)"),
						IncomingSourceLabelGerman(Kind), Taken);
				}
			}
		}
		else
		{
			Line += TEXT("  ·  erlitten 0");
		}
		return Line;
	}

	inline FString FormatReportGerman(const FWS2WaveCombatReport& Report)
	{
		if (!Report.bValid)
		{
			return FString();
		}
		FString Text = FString::Printf(TEXT("KAMPFBERICHT  ·  Welle %d"), Report.Wave);
		for (const FWS2WavePlayerReport& Row : Report.Players)
		{
			Text += TEXT("\n") + FormatPlayerLineGerman(Row);
		}
		if (Report.UnattributedDamageDealt > 0.0)
		{
			Text += FString::Printf(TEXT("\nOhne Zuordnung %.0f"), Report.UnattributedDamageDealt);
		}
		return Text;
	}
}

/** Readiness of the first occupied secondary weapon slot for the HUD. */
struct FWS2SecondaryWeaponHud
{
	FString Name;
	FName Id = NAME_None;
	int32 Tier = INDEX_NONE;
	FName FusionRecipeId = NAME_None;
	FString FusionName;
	float CooldownLeft = 0.f;
	float CooldownLength = 0.f;
	bool bReady = false;
};

/** One active buff row in the HUD build bar. */
struct FWS2BuildBuffHud
{
	FString Label;
	float SecondsLeft = 0.f;
};

/** Build bar snapshot: hero class synergy, next threshold and running buffs. */
struct FWS2BuildBarHud
{
	FString SynergyTitle;
	/** State row only ("SCHUSSWAFFEN 0/3" or "AKTIV · ..."); threshold is its own HUD row. */
	FString SynergyState;
	/** Full reward hint; the HUD splits it into semantic rows. */
	FString SynergyHint;
	float SynergyProgress = 0.f;
	int32 SynergyCount = 0;
	int32 SynergyRequired = 0;
	bool bSynergyActive = false;
	TArray<FWS2BuildBuffHud> Buffs;

	bool HasContent() const
	{
		return !SynergyState.IsEmpty() || Buffs.Num() > 0;
	}
};

/** One player row of the co-op party panel. */
struct FWS2PartyRow
{
	int32 Slot = 0;
	FString HeroName;
	FString PlayerName;
	float Hp = 100.f;
	float MaxHp = 100.f;
	bool bDown = false;
	float ReviveSecondsLeft = 0.f;
	bool bShopDone = false;
	bool bZugabeReady = false;
	bool bLocal = false;
};

/** Snapshot both the simulation and the Slate HUD read from. */
struct FWS2RunState
{
	EWS2RunOutcome Outcome = EWS2RunOutcome::InProgress;
	int32 RunSerial = 0;
	EWS2RunMode RunMode = EWS2RunMode::Standard;
	int32 RunSeed = 0;
	FString DailyDateKey;
	int32 BestEndlessWave = 0;
	int32 DailyBestWave = 0;
	int32 DailyBestKills = 0;
	int32 DailyBestScore = 0;
	float ReviveSecondsLeft = 0.f;
	bool bCanRestartRun = false;
	float Hp = 100.f;
	float MaxHp = 100.f;
	float HpRegen = 0.f;

	int32 Wave = 1;
	float WaveTimeLeft = 0.f;
	FWS2WaveClock Clock;
	float WaveDuration = 20.f;
	bool bWaveActive = false;
	bool bCatchUpPulseActive = false;

	int32 Kills = 0;
	int32 Materials = 0;
	bool bPersonalMaterials = false;
	int32 Level = 1;
	int32 Xp = 0;
	int32 XpNext = 55;

	int32 AliveEnemies = 0;
	int32 PeakEnemies = 0;
	int32 Projectiles = 0;
	bool bBossAlive = false;
	bool bPlayerDown = false;
	// Live floor warnings: how many enemies are announced right now, the
	// exact seconds until the next one appears and whether that block is the
	// closing catch-up pulse. Filled from the replicated telegraph rows.
	int32 IncomingSpawns = 0;
	bool bIncomingSpawnsCatchUp = false;
	float NextSpawnSeconds = 0.f;

	float AvgFps = 0.f;
	float MinFps = 999.f;

	FString ArenaName = TEXT("KURPARK");
	/** Arena atmosphere identity for the wave card and the run-start card. */
	FString ArenaMoodLabel;
	FString ArenaMoodTagline;
	/** Ready-to-show rule line, e.g. "SONDERREGEL · Brunnenpause — +8 Startmaterialien". */
	FString ArenaRuleLine;
	FLinearColor ArenaMoodColor = FLinearColor::White;
	float ArenaIntroTime = 0.f;
	float ArenaIntroDuration = 0.f;
	FString WeaponName = TEXT("Dienstpistole");
	int32 PrimaryWeaponTier = INDEX_NONE;
	FString PrimaryFusionName;
	/** Gains of the fused primary weapon, empty while it is unfused. */
	FString PrimaryFusionGains;
	FName PresentedWeaponId = NAME_None;
	int32 DartRounds = INDEX_NONE;
	float DartReloadLeft = 0.f;
	FString SecondaryWeaponName;
	FName SecondaryWeaponId = NAME_None;
	int32 SecondaryWeaponTier = INDEX_NONE;
	FString SecondaryFusionName;
	float SecondaryCooldownLeft = 0.f;
	float SecondaryCooldownLength = 0.f;
	bool bSecondaryWeaponReady = false;
	FString Status = TEXT("");
	FString HeroName = TEXT("Leonidas");
	FWS2AbilityHudState Ability;
	bool bEvadeAvailable = false;
	float EvadeCooldownLeft = 0.f;
	float EvadeCooldownLength = 0.f;
	float AdrenalineSecondsLeft = 0.f;
	/** Full surge duration, so the HUD never re-reads the tuning for its bar. */
	float AdrenalineLength = 0.f;

	// Shop / level-up flow -------------------------------------------------
	bool bShopOpen = false;
	// Presentation state: the optional close third-person lens hides the
	// wave-1 tutorial card because it would cover the hero's head.
	bool bThirdPersonCamera = false;
	bool bWeaponFusionEnabled = false;
	bool bLevelUp = false;
	bool bCanSkipShop = false;
	bool bWaitingForShopPeers = false;
	int32 ShopRevision = 0;
	/** Successful rerolls in this shop; resets with every new shop. */
	int32 ShopRerolls = 0;
	TArray<FWS2ShopOffer> ShopOffers;
	TArray<FWS2ShopWeaponSlot> ShopWeaponSlots;
	TArray<FWS2FusionRecipeView> FusionRecipes;

	/** Recipe ids this machine's profile has already built (fusion collection). */
	UPROPERTY()
	TArray<FString> DiscoveredFusions;
	FString ShopHint = TEXT("");

	// Stage one feel: flow, preview, contracts, bounty, death coach, build bar.
	int32 FlowStage = 0;
	float FlowProgress = 0.f;
	int32 FlowChainKills = 0;
	bool bFlowZugabeReady = false;
	/** Short local callout on a Flow stage-up; filled per frame by the controller. */
	FString FlowCalloutText;
	FString FlowCalloutSubline;
	FLinearColor FlowCalloutColor = FLinearColor::White;
	float FlowCalloutTime = 0.f;
	float FlowCalloutDuration = 0.f;
	bool bWavePreviewValid = false;
	int32 PreviewWave = 0;
	bool bPreviewBossWave = false;
	uint8 PreviewEvent = 0;
	uint8 PreviewPattern = 0;
	FString PreviewHeadline;
	FString PreviewDetail;
	uint8 SelectedWaveContract = 0;
	uint8 ActiveWaveContract = 0;
	bool bBountyActive = false;
	float BountySecondsLeft = 0.f;
	FString BountyRewardText;
	FString BountyEnemyName;
	int32 FreeRerolls = 0;
	FString DeathCauseText;
	FString DeathTipText;
	FWS2BuildBarHud BuildBar;
	/** Base 5 + 2 x wave, +50 % per reroll in the same shop, capped at 500. */
	static int32 ShopRerollCost(int32 InWave, int32 InShopRerolls)
	{
		const double Base = 5.0 + 2.0 * FMath::Max(0, InWave);
		const double Scaled = Base * FMath::Pow(1.5, FMath::Clamp(InShopRerolls, 0, 32));
		return FMath::RoundToInt32(FMath::Clamp(Scaled, 0.0, 500.0));
	}
	int32 GetShopRerollCost() const { return ShopRerollCost(Wave, ShopRerolls); }
	FString Toast = TEXT("");
	float ToastTime = 0.f;
	// Short upgrade/fusion callout with its own accent, pips and timer.
	FString UpgradeBannerText;
	FString UpgradeBannerSubline;
	FLinearColor UpgradeBannerColor = FLinearColor::White;
	int32 UpgradeBannerPips = 0;
	float UpgradeBannerTime = 0.f;
	float UpgradeBannerDuration = 0.f;

	// Boss framing: bBossAlive means a named boss lives; bEliteAlive means the
	// slice elite (elite/juggernaut) lives. They never share one flag.
	bool bEliteAlive = false;
	bool bBossWasAlive = false;
	FString BossName = TEXT("");
	/** Own boss signature name (arrival/movement motif) for the HUD. */
	FString BossSignatureName = TEXT("");
	float BossHpPct = 0.f;
	int32 BossPhase = 0;
	FString BossTask = TEXT("");
	FString BossCounter = TEXT("");
	/** Active boss phase ability: display name, player-facing effect and shield cap fraction. */
	FString BossAbilityName = TEXT("");
	FString BossAbilityEffect = TEXT("");
	float BossShieldPct = 0.f;
	/** Active attack callout: label, seconds left and counter-play hint. */
	FString BossWarningText = TEXT("");
	FString BossWarningHint = TEXT("");
	float BossWarningSecondsLeft = 0.f;
	/** Active boss phase arena state, player-facing German name and short rule text. */
	FString BossArenaName = TEXT("");
	/** Player-facing rule text of the active arena state. */
	FString BossArenaEffect = TEXT("");
	/** Internal state code: burn, pull, slow, overdrive. */
	FString BossArenaCode = TEXT("");
	FString ArenaMods = TEXT("");

	// Co-op roster, already formatted by the replicated game state.
	TArray<FString> PartyLines;
	/** Structured party rows for the co-op panel and the shop waiting line. */
	TArray<FWS2PartyRow> PartyRows;
	// Active co-op signal: replicated raw fields and derived presentation text.
	int32 CoopSignalKind = INDEX_NONE;
	int32 CoopSignalSlot = INDEX_NONE;
	FString CoopSignalSubject;
	FString CoopSignalDetail;
	float CoopSignalTime = 0.f;
	float CoopSignalDuration = 0.f;
	FString CoopSignalText;
	FString CoopSignalSubline;
	FLinearColor CoopSignalColor = FLinearColor::White;
	bool bCoopSignalSelf = false;
	FString MetaText;

	// Optionaler Kampfbericht der letzten abgeschlossenen Welle.
	FWS2WaveCombatReport CombatReport;

	// Run progress: cleared waves, goal and completion summary.
	int32 WavesCleared = 0;
	int32 WaveTarget = 0;
	int32 RunBestWaveBefore = 0;
	int32 RunSummaryXpGain = 0;
	int32 RunSummaryMedal = 0;
	bool bRunSummaryNewBest = false;
	bool bRunSummaryProfileApplied = false;
	FString RunUnlockedArenas;

	// Ergebnisbild: Fortschritt zum naechsten Ziel und beste Waffe der Runde.
	int32 ProfileLevel = 1;
	int32 ProfileLevelBefore = 1;
	int32 BestWave = 0;
	FString NextArenaName;
	int32 NextArenaLevel = 0;
	bool bRunIsBrandmauer = false;
	FString RunBestWeaponName;
	double RunBestWeaponDamage = 0.0;

	// Ergebnisübersicht „Schaden je Quelle“: Laufweite Waffenzeilen sowie
	// Fähigkeits- und unzugeordneter Schaden des lokalen Spielers.
	TArray<FWS2WaveWeaponReport> RunDamageByWeapon;
	double RunAbilityDamage = 0.0;
	double RunUnattributedDamage = 0.0;

	// Local run report (not replicated; server/standalone and local fallback fill it).
	FString RunReportSummary;
	FString RunReportPath;
	bool bRunReportAvailable = false;

	// Guided first minutes for a fresh profile (local controller only, never replicated).
	bool bGuidedFirstStepsActive = false;
	int32 FirstStepsMask = 0;
};

/**
 * Separate edge memory for the boss start sound and the boss photo.
 * The old code at 12b1461 used one flag for the first framing target
 * (elite or named boss). It played the sound only for a named boss.
 * It armed the photo timer only on the first target appearance.
 * This helper keeps that intent after the elite/boss split:
 * - Sound: rising edge of a named boss only.
 * - Photo: rising edge of any framing target only, one timer.
 * TickTimer returns true once when the armed timer runs out.
 */
struct FWS2BossEdgeTracker
{
	bool bBossWasAlive = false;
	bool bTargetWasAlive = false;
	bool bShotTaken = false;
	float ShotTimer = -1.f;
	bool bSound = false;
	bool bArmed = false;

	void Reset()
	{
		bBossWasAlive = false;
		bTargetWasAlive = false;
		bShotTaken = false;
		ShotTimer = -1.f;
		bSound = false;
		bArmed = false;
	}

	void Observe(bool bFramingTarget, bool bNamedBoss, bool bNoScreenshots)
	{
		bSound = bNamedBoss && !bBossWasAlive;
		bArmed = false;
		if (!bNoScreenshots && bFramingTarget && !bTargetWasAlive && !bShotTaken)
		{
			ShotTimer = 1.4f;
			bArmed = true;
		}
		bBossWasAlive = bNamedBoss;
		bTargetWasAlive = bFramingTarget;
	}

	bool TickTimer(float DeltaSeconds)
	{
		if (ShotTimer <= 0.f)
		{
			return false;
		}
		ShotTimer -= DeltaSeconds;
		if (ShotTimer > 0.f || bShotTaken)
		{
			return false;
		}
		bShotTaken = true;
		return true;
	}
};
