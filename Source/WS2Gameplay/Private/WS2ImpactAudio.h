#pragma once

#include "WS2Audio.h"
#include "WS2WeaponVisualTypes.h"

namespace WS2Audio::Detail
{
	constexpr int32 WeaponHitCueCount = 48;

	constexpr bool IsWeaponHitCue(ESfx Cue)
	{
		return Cue >= ESfx::HitWeaponPistol && Cue <= ESfx::HitWeaponPetraRuestungsbrecher;
	}

	/** 1-based weapons.json index -> dedicated per-weapon contact cue. */
	constexpr ESfx WeaponHitCue(int32 PaletteKey)
	{
		return PaletteKey >= 1 && PaletteKey <= WeaponHitCueCount
			? static_cast<ESfx>(static_cast<int32>(ESfx::HitWeaponPistol) + PaletteKey - 1)
			: ESfx::Hit;
	}

	constexpr ESfx WeaponContactCue(EWS2WeaponStyle Style, EWS2ProjectileSilhouette Silhouette = EWS2ProjectileSilhouette::Family,
		int32 WeaponPaletteKey = 0)
	{
		if (WeaponPaletteKey >= 1 && WeaponPaletteKey <= WeaponHitCueCount)
		{
			return WeaponHitCue(WeaponPaletteKey);
		}
		switch (Style)
		{
		case EWS2WeaponStyle::Brass:
			return Silhouette == EWS2ProjectileSilhouette::Chaingun ? ESfx::HitHeavy : ESfx::Hit;
		case EWS2WeaponStyle::Scatter:
			return ESfx::HitHeavy;
		case EWS2WeaponStyle::Slug:
			return ESfx::HitSlug;
		case EWS2WeaponStyle::Water:
			return ESfx::HitWater;
		case EWS2WeaponStyle::Sonic:
			return ESfx::HitSonic;
		case EWS2WeaponStyle::Notes:
			return ESfx::HitNotes;
		case EWS2WeaponStyle::Directive:
			return ESfx::HitDirective;
		case EWS2WeaponStyle::Steel:
			return ESfx::HitMelee;
		case EWS2WeaponStyle::Storm:
			return ESfx::HitElectric;
		case EWS2WeaponStyle::Rail:
			return ESfx::HitRail;
		case EWS2WeaponStyle::Plasma:
			return ESfx::HitPlasma;
		case EWS2WeaponStyle::Ember:
			return ESfx::HitEmber;
		case EWS2WeaponStyle::Frost:
			return ESfx::HitFrost;
		case EWS2WeaponStyle::Toxin:
			return ESfx::HitToxin;
		case EWS2WeaponStyle::Gravity:
			return ESfx::HitGravity;
		default:
			return ESfx::Hit;
		}
	}

	constexpr bool IsStyledHitCue(ESfx Cue)
	{
		return Cue == ESfx::HitHeavy || Cue == ESfx::HitMelee || Cue == ESfx::HitElectric
			|| (Cue >= ESfx::HitSlug && Cue <= ESfx::HitGravity)
			|| IsWeaponHitCue(Cue);
	}

	// All normal contact sounds share the same playback cadence.
	constexpr ESfx HitCadenceCue(ESfx Cue)
	{
		return IsStyledHitCue(Cue) ? ESfx::Hit : Cue;
	}

	/**
	 * Legacy playback keeps every styled and per-weapon hit clip intact; only
	 * blocked and critical contacts still collapse to the plain hit.
	 */
	constexpr ESfx LegacyPlaybackCue(ESfx Cue)
	{
		return (Cue == ESfx::HitBlocked || Cue == ESfx::HitCritical) ? ESfx::Hit : Cue;
	}
}
