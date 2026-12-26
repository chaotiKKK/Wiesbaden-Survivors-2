#include "WS2GroundMarkers.h"

namespace
{
	using WS2GroundMarkers::EColor;

	// Keep in enum order. No yellow, gold or amber entry belongs in this table.
	const FLinearColor Palette[] = {
		// Poison: green ring, sparks and glyph.
		FLinearColor(0.16f, 0.90f, 0.08f, 1.f),
		FLinearColor(0.62f, 1.00f, 0.40f, 1.f),
		FLinearColor(0.66f, 1.00f, 0.52f, 1.f),
		// Burn: orange-red ring, sparks and glyph.
		FLinearColor(1.00f, 0.24f, 0.03f, 1.f),
		FLinearColor(1.00f, 0.48f, 0.30f, 1.f),
		FLinearColor(1.00f, 0.52f, 0.36f, 1.f),
		// Slow: blue ring, sparks and glyph.
		FLinearColor(0.10f, 0.50f, 1.00f, 1.f),
		FLinearColor(0.58f, 0.88f, 1.00f, 1.f),
		FLinearColor(0.62f, 0.86f, 1.00f, 1.f),
		// Mark: crimson ring, sparks and glyph.
		FLinearColor(1.00f, 0.08f, 0.24f, 1.f),
		FLinearColor(1.00f, 0.62f, 0.72f, 1.f),
		FLinearColor(1.00f, 0.56f, 0.68f, 1.f),
		// Stun: ice-cyan ring, sparks and glyph instead of the old amber ring.
		FLinearColor(0.35f, 0.90f, 1.00f, 1.f),
		FLinearColor(0.78f, 0.96f, 1.00f, 1.f),
		FLinearColor(0.86f, 0.97f, 1.00f, 1.f),
		// Brittle: pale lavender ring, sparks and glyph.
		FLinearColor(0.90f, 0.82f, 1.00f, 1.f),
		FLinearColor(0.92f, 0.90f, 1.00f, 1.f),
		FLinearColor(0.94f, 0.94f, 1.00f, 1.f),
		// Role signs.
		FLinearColor(0.48f, 0.78f, 1.00f, 1.f), // Shooter: sky blue instead of amber
		FLinearColor(0.38f, 0.95f, 0.45f, 1.f), // Spitter: clear green
		FLinearColor(1.00f, 0.32f, 0.22f, 1.f), // Mortar: orange-red
		FLinearColor(0.30f, 0.92f, 0.72f, 1.f), // Healer: teal
		FLinearColor(0.78f, 0.50f, 1.00f, 1.f), // Summoner: violet
		// Bresche pressure gauge.
		FLinearColor(0.20f, 0.24f, 0.30f, 1.f),
		FLinearColor(0.93f, 0.97f, 1.00f, 1.f), // Cool-white fill instead of amber
		FLinearColor(0.72f, 0.90f, 1.00f, 1.f),
		// Boss shield wall.
		FLinearColor(0.05f, 0.14f, 0.30f, 1.f),
		FLinearColor(0.16f, 0.72f, 1.00f, 1.f),
		FLinearColor(0.66f, 0.94f, 1.00f, 1.f),
		FLinearColor(0.86f, 0.98f, 1.00f, 1.f),
		// Combat readability marker styles.
		FLinearColor(0.68f, 0.24f, 1.00f, 1.f),
		FLinearColor(0.88f, 0.62f, 1.00f, 1.f),
		FLinearColor(0.045f, 0.012f, 0.075f, 1.f),
		FLinearColor(0.30f, 1.00f, 0.40f, 1.f), // EnemyAttack: clear green
		FLinearColor(0.65f, 1.00f, 0.72f, 1.f),
		FLinearColor(0.012f, 0.040f, 0.015f, 1.f),
		FLinearColor(1.00f, 0.12f, 0.76f, 1.f),
		FLinearColor(1.00f, 0.55f, 0.92f, 1.f),
		FLinearColor(0.045f, 0.006f, 0.032f, 1.f),
		// Reference colours for readability tests.
		FLinearColor(0.07f, 0.075f, 0.085f, 1.f),
		FLinearColor(0.16f, 0.40f, 0.12f, 1.f),
		FLinearColor(0.13f, 0.34f, 0.43f, 1.f),
		FLinearColor(1.00f, 0.28f, 0.33f, 1.f),
		FLinearColor(0.30f, 0.88f, 1.00f, 1.f),
		// Cool-white marker and shot core.
		FLinearColor(0.86f, 0.94f, 1.00f, 1.f),
		// Flow aura and callout accents per stage.
		FLinearColor(0.42f, 0.78f, 1.00f, 1.f),
		FLinearColor(0.70f, 0.46f, 1.00f, 1.f),
		FLinearColor(1.00f, 0.45f, 0.82f, 1.f),
		// Upgrade tiers and fallback fusion accent.
		FLinearColor(0.82f, 0.85f, 0.92f, 1.f),
		FLinearColor(0.42f, 0.92f, 0.62f, 1.f),
		FLinearColor(0.36f, 0.76f, 1.00f, 1.f),
		FLinearColor(0.72f, 0.45f, 1.00f, 1.f),
		FLinearColor(1.00f, 0.44f, 0.74f, 1.f),
		FLinearColor(0.78f, 0.80f, 1.00f, 1.f),
		// Co-op signal accents.
		FLinearColor(1.00f, 0.34f, 0.26f, 1.f),
		FLinearColor(0.40f, 0.95f, 0.66f, 1.f),
		FLinearColor(0.38f, 0.82f, 1.00f, 1.f),
		FLinearColor(1.00f, 0.40f, 0.56f, 1.f),
		FLinearColor(0.72f, 0.62f, 1.00f, 1.f),
		FLinearColor(0.40f, 0.95f, 0.90f, 1.f),
		FLinearColor(1.00f, 0.32f, 0.86f, 1.f),
		FLinearColor(0.78f, 0.94f, 1.00f, 1.f),
		// Co-op slot colours.
		FLinearColor(0.78f, 0.55f, 1.00f, 1.f),
		FLinearColor(0.36f, 0.84f, 1.00f, 1.f),
		FLinearColor(1.00f, 0.48f, 0.74f, 1.f),
		FLinearColor(0.52f, 0.94f, 0.56f, 1.f),
		// Boss signature accents.
		FLinearColor(0.34f, 0.55f, 1.00f, 1.f),
		FLinearColor(0.56f, 1.00f, 0.72f, 1.f),
		FLinearColor(1.00f, 0.28f, 0.36f, 1.f),
		FLinearColor(1.00f, 0.36f, 0.82f, 1.f),
		FLinearColor(0.64f, 0.92f, 1.00f, 1.f),
		FLinearColor(0.82f, 0.56f, 1.00f, 1.f),
		FLinearColor(0.38f, 1.00f, 0.90f, 1.f),
		FLinearColor(0.72f, 0.76f, 1.00f, 1.f),
	};
	static_assert(UE_ARRAY_COUNT(Palette) == static_cast<int32>(EColor::Count),
		"WS2GroundMarkers palette must match EColor order and count");
}

const FLinearColor& WS2GroundMarkers::Color(EColor Entry)
{
	const int32 Index = static_cast<int32>(Entry);
	check(Index >= 0 && Index < static_cast<int32>(EColor::Count));
	return Palette[Index];
}

namespace
{
	int32 StatusEntryIndex(int32 StatusIndex, int32 Offset)
	{
		return static_cast<int32>(WS2GroundMarkers::EColor::StatusPoisonRing)
			+ FMath::Clamp(StatusIndex, 0, 5) * 3 + Offset;
	}
}

FLinearColor WS2GroundMarkers::StatusRing(int32 StatusIndex)
{
	return Palette[StatusEntryIndex(StatusIndex, 0)];
}

FLinearColor WS2GroundMarkers::StatusSpark(int32 StatusIndex)
{
	return Palette[StatusEntryIndex(StatusIndex, 1)];
}

FLinearColor WS2GroundMarkers::StatusGlyph(int32 StatusIndex)
{
	return Palette[StatusEntryIndex(StatusIndex, 2)];
}

bool WS2GroundMarkers::IsYellowAmber(const FLinearColor& Value)
{
	const float Max = FMath::Max3(Value.R, Value.G, Value.B);
	const float Min = FMath::Min3(Value.R, Value.G, Value.B);
	const float Delta = Max - Min;
	if (Max < 0.40f || Delta <= KINDA_SMALL_NUMBER || Delta / Max < 0.25f)
	{
		return false;
	}
	float Hue;
	if (Max == Value.R)
	{
		Hue = 60.f * FMath::Fmod((Value.G - Value.B) / Delta, 6.f);
	}
	else if (Max == Value.G)
	{
		Hue = 60.f * ((Value.B - Value.R) / Delta + 2.f);
	}
	else
	{
		Hue = 60.f * ((Value.R - Value.G) / Delta + 4.f);
	}
	if (Hue < 0.f)
	{
		Hue += 360.f;
	}
	return Hue >= 18.f && Hue <= 70.f;
}
