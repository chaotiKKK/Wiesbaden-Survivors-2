#pragma once

#include "CoreMinimal.h"
#include "WS2BossAbilities.h"
#include "WS2RunState.h"

/**
 * One shared danger language for every enemy attack. The table below is the
 * single source for shape, pattern, colour, label and sound cue of each hazard.
 * Enemy attacks use the green EnemyAttack family, boss attacks use the magenta
 * BossAttack family; status rings, Bresche and elite auras keep their own
 * colours and shapes from the shared WS2GroundMarkers palette.
 */
namespace WS2Danger
{
	enum class EKind : uint8
	{
		MeleeRunner,
		MeleeWalker,
		RangedBolt,
		RangedSpitter,
		RangedBurst,
		Mortar,
		Exploder,
		BossRing,
		BossFan,
		BossCross,
		BossScatter,
		BossCharge,
		BossBulwark,
		BossMend,
		BossBlink,
		BossRally,
		Count
	};

	enum class EShape : uint8
	{
		CapsuleRunner,
		CapsuleWalker,
		LaneArrow,
		LaneDots,
		BurstSpokes,
		MortarRing,
		BlastTicks,
		BossRing,
		BossFan,
		BossCross,
		BossScatter,
		BossChargeLane,
		BulwarkAura,
		MendRing,
		BlinkTarget,
		RallyRing,
		Count
	};

	enum class EPattern : uint8
	{
		RunnerChevron,
		WalkerTwinBars,
		BoltArrow,
		SpitterDots,
		BurstSpokes,
		MortarSegments,
		ExploderTicks,
		RingDashes,
		FanWedges,
		CrossHatch,
		ScatterDiamonds,
		ChargeChevrons,
		BulwarkShield,
		MendPlus,
		BlinkTargetRing,
		RallyChevrons,
		Count
	};

	struct FStyle
	{
		EKind Kind = EKind::MeleeRunner;
		EShape Shape = EShape::CapsuleRunner;
		EPattern Pattern = EPattern::RunnerChevron;
		bool bBoss = false;
		FLinearColor Color = FLinearColor::White;
		FLinearColor AlertColor = FLinearColor::White;
		FLinearColor Outline = FLinearColor::Black;
		const TCHAR* CueName = TEXT("");
		const TCHAR* Label = TEXT("");
	};

	inline constexpr int32 KindCount = static_cast<int32>(EKind::Count);

	/** Visual damping when "Weniger Blitze" is active; never zero. */
	inline constexpr float ReduceFlashGlowScale = 0.55f;
	inline constexpr float ReduceFlashCoreScale = 0.82f;
	inline constexpr float ReduceFlashPulseScale = 0.35f;

	/** Visual wind-up window before a boss ability resolves; gameplay timing is unchanged. */
	inline constexpr float BossAbilityWindup = 0.65f;
	/** Exploder warning starts at this distance to a standing player. */
	inline constexpr float ExploderWarnRadius = 190.f;
	/** Must match DamageArea radius of the exploder detonation. */
	inline constexpr float ExploderBlastRadius = 120.f;
	/** Projected face heights: ground danger shapes sit above status/Bresche/elite layers. */
	inline constexpr float DangerGroundFaceZ = 186.f;
	inline constexpr float DangerAbilityFaceZ = 196.f;
	inline constexpr float DangerBeaconFaceZ = 164.f;
	/** Bright projectile core relative to the shot body (before ReduceFlash scaling). */
	inline constexpr float ShotCoreScale = 0.40f;

	WS2CORE_API const FStyle& Style(EKind Kind);
	WS2CORE_API bool IsValidKind(EKind Kind);
	WS2CORE_API bool IsValidCode(uint8 Code);
	WS2CORE_API bool Decode(uint8 Code, EKind& OutKind);

	inline uint8 Encode(EKind Kind)
	{
		return static_cast<uint8>(static_cast<uint8>(Kind) + 1u);
	}

	inline const TCHAR* CueName(EKind Kind)
	{
		return Style(Kind).CueName;
	}

	inline const TCHAR* Label(EKind Kind)
	{
		return Style(Kind).Label;
	}

	WS2CORE_API EKind ForBossWarning(EWS2BossWarningStyle WarningStyle);
	WS2CORE_API EKind ForBossAbility(WS2BossAbilities::EAbility Ability);

	/** Single mapping from enemy attack variants to their danger kind. */
	inline EKind ForMelee(bool bRunner)
	{
		return bRunner ? EKind::MeleeRunner : EKind::MeleeWalker;
	}

	inline EKind ForShooter(bool bSpitter, bool bBurst)
	{
		return bBurst ? EKind::RangedBurst : (bSpitter ? EKind::RangedSpitter : EKind::RangedBolt);
	}

	/** Boss attacks always mark the ground; non-boss attacks only with the option on. */
	inline bool ShowsGroundMarker(EKind Kind, bool bEnemyDangerMarkers)
	{
		return Style(Kind).bBoss || bEnemyDangerMarkers;
	}

	WS2CORE_API float GlowScale(bool bReduceFlash);
	WS2CORE_API float CoreScale(bool bReduceFlash);
	WS2CORE_API float PulseScale(bool bReduceFlash);
}
