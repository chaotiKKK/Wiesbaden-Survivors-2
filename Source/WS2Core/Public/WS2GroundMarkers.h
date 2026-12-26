#pragma once

#include "CoreMinimal.h"

/**
 * Single palette for every ground and target marker: status rings, Bresche
 * pressure, role signs, elite/enemy/boss markers, co-op ground signals,
 * upgrade bursts, flow callout accents and boss signature accents.
 *
 * No entry uses a yellow, gold or amber tone. Marker source files must read
 * their colours from this table instead of keeping local colour literals, so
 * a yellow marker cannot slip back in from another file. The automation
 * tests WS2.Visual.GroundMarkers.NoYellowAmber and Tools/test_marker_palette
 * enforce the palette and scan the marker sources for yellow/amber literals.
 */
namespace WS2GroundMarkers
{
	enum class EColor : uint8
	{
		// Status rings, sparks and glyphs: index order matches WS2StatusGlyphs::EStatus
		// (Poison, Burn, Slow, Mark, Stun, Brittle).
		StatusPoisonRing,
		StatusPoisonSpark,
		StatusPoisonGlyph,
		StatusBurnRing,
		StatusBurnSpark,
		StatusBurnGlyph,
		StatusSlowRing,
		StatusSlowSpark,
		StatusSlowGlyph,
		StatusMarkRing,
		StatusMarkSpark,
		StatusMarkGlyph,
		StatusStunRing,
		StatusStunSpark,
		StatusStunGlyph,
		StatusBrittleRing,
		StatusBrittleSpark,
		StatusBrittleGlyph,
		// Role signs of the five special enemy roles.
		RoleShooter,
		RoleSpitter,
		RoleMortar,
		RoleHealer,
		RoleSummoner,
		// Bresche pressure gauge: dark track, cool-white fill, pale gain pulse.
		BrescheTrack,
		BrescheFill,
		BreschePulse,
		// Boss shield wall layers.
		BossShieldDark,
		BossShieldMid,
		BossShieldLight,
		BossShieldSpark,
		// Combat readability marker styles.
		EliteAura,
		EliteAuraAlert,
		EliteAuraOutline,
		EnemyAttack,
		EnemyAttackAlert,
		EnemyAttackOutline,
		BossAttack,
		BossAttackAlert,
		BossAttackOutline,
		// Reference colours for the readability contrast tests.
		RefFloor,
		RefHazardPoison,
		RefHazardSpeed,
		RefProjectile,
		RefProjectileFriendly,
		// Cool-white core shared by shot, mortar and danger markers.
		CoreWhite,
		// Flow aura and HUD callout accents per stage.
		FlowStage1,
		FlowStage2,
		FlowStage3,
		// Weapon upgrade tiers and fallback fusion accent.
		UpgradeTier1,
		UpgradeTier2,
		UpgradeTier3,
		UpgradeTier4,
		UpgradeTier5,
		UpgradeFusionFallback,
		// Co-op signal accents (one per EKind) and the four party slot colours.
		CoopDown,
		CoopRevive,
		CoopReady,
		CoopSlap,
		CoopAbility,
		CoopZugabeReady,
		CoopZugabe,
		CoopEvade,
		CoopSlot1,
		CoopSlot2,
		CoopSlot3,
		CoopSlot4,
		// Boss signature accents.
		BossSigKurhaus,
		BossSigNerobahn,
		BossSigKochbrunnen,
		BossSigRogueki,
		BossSigBergbahn,
		BossSigSirenkollektiv,
		BossSigThermalquelle,
		BossSigMarktturm,
		Count
	};

	WS2CORE_API const FLinearColor& Color(EColor Entry);
	/** Status palette accessors; StatusIndex follows WS2StatusGlyphs::EStatus. */
	WS2CORE_API FLinearColor StatusRing(int32 StatusIndex);
	WS2CORE_API FLinearColor StatusSpark(int32 StatusIndex);
	WS2CORE_API FLinearColor StatusGlyph(int32 StatusIndex);

	/**
	 * True when the colour falls in the yellow/gold/amber hue band used by
	 * the marker tests. Values are treated as RGB inputs (linear values for
	 * FLinearColor, byte/255 for FColor).
	 */
	WS2CORE_API bool IsYellowAmber(const FLinearColor& Value);
}
