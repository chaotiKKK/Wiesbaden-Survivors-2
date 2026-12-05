#pragma once

#include "WS2Audio.h"
#include "WS2WeaponVisualTypes.h"

namespace WS2Audio::Detail
{
	constexpr ESfx WeaponContactCue(EWS2WeaponStyle Style, EWS2ProjectileSilhouette Silhouette = EWS2ProjectileSilhouette::Family)
	{
		switch (Style)
		{
		case EWS2WeaponStyle::Brass:
			return Silhouette == EWS2ProjectileSilhouette::Chaingun ? ESfx::HitHeavy : ESfx::Hit;
		case EWS2WeaponStyle::Scatter:
		case EWS2WeaponStyle::Slug:
			return ESfx::HitHeavy;
		case EWS2WeaponStyle::Steel:
			return ESfx::HitMelee;
		case EWS2WeaponStyle::Storm:
		case EWS2WeaponStyle::Rail:
		case EWS2WeaponStyle::Plasma:
			return ESfx::HitElectric;
		default:
			return ESfx::Hit;
		}
	}

	constexpr bool IsStyledHitCue(ESfx Cue)
	{
		return Cue == ESfx::HitHeavy || Cue == ESfx::HitMelee || Cue == ESfx::HitElectric;
	}

	// All normal contact sounds share the same playback cadence.
	constexpr ESfx HitCadenceCue(ESfx Cue)
	{
		return IsStyledHitCue(Cue) ? ESfx::Hit : Cue;
	}
}
