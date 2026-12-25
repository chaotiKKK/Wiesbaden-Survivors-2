#pragma once

#include "CoreMinimal.h"
#include "WS2RunState.h"

/** Run-wide damage statistics for the result screen (weapons, hero ability, unattributed damage). */
namespace WS2RunDamage
{
	/** One displayed row of the result damage overview. */
	struct WS2CORE_API FLine
	{
		FString Label;
		double Damage = 0.0;
		/** Share of the full run damage total in percent (0..100). */
		double Share = 0.0;
		/** True for the bundled remainder row "Weitere Quellen (N)". */
		bool bAggregate = false;
	};

	struct WS2CORE_API FSummary
	{
		/** Visible rows: sorted by damage (highest first), the aggregate row last. */
		TArray<FLine> Lines;
		/** Full run damage over all counted sources, including hidden rows. */
		double Total = 0.0;
		/** Number of counted sources before limiting (weapons + ability + unattributed). */
		int32 SourceCount = 0;
		int32 HiddenCount = 0;
		double HiddenDamage = 0.0;
		double HiddenShare = 0.0;
		bool IsEmpty() const { return SourceCount <= 0 || !(Total > 0.0) || Lines.IsEmpty(); }
	};

	/** Maximum individual source rows on the result panel; the rest is bundled into one aggregate row. */
	inline constexpr int32 MaxVisibleSources = 5;

	/** German display names for non-weapon rows. */
	inline constexpr TCHAR AbilityLabel[] = TEXT("Heldenfähigkeit");
	inline constexpr TCHAR UnattributedLabel[] = TEXT("Ohne Zuordnung");

	/**
	 * Builds the sorted, limited damage overview from run-wide data:
	 * - weapon rows (confirmed run-wide damage, already per weapon id),
	 * - hero ability damage (row "Heldenfähigkeit"),
	 * - player-attributed damage without weapon origin, e.g. Henry bite (row "Ohne Zuordnung").
	 * Zero, negative and non-finite amounts are ignored. Rows with the same label are merged.
	 * Shares always refer to the full total, including hidden rows.
	 */
	WS2CORE_API FSummary Build(const TArray<FWS2WaveWeaponReport>& Weapons, double AbilityDamage,
		double UnattributedDamage, int32 InMaxVisible = MaxVisibleSources);

	/** "Label · 1234 Schaden · 45 %" (or "<1 %" for a small non-zero share). */
	WS2CORE_API FString FormatLine(const FLine& InLine);

	/** "SCHADEN JE QUELLE" panel heading. */
	WS2CORE_API FString PanelHeading();
}
