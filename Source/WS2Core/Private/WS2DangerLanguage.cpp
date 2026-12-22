#include "WS2DangerLanguage.h"

namespace WS2Danger
{
	namespace
	{
		const FLinearColor EnemyBase(0.62f, 1.00f, 0.18f, 1.f);
		const FLinearColor EnemyAlert(0.88f, 1.00f, 0.52f, 1.f);
		const FLinearColor EnemyOutline(0.024f, 0.040f, 0.006f, 1.f);
		const FLinearColor BossBase(1.00f, 0.12f, 0.76f, 1.f);
		const FLinearColor BossAlert(1.00f, 0.55f, 0.92f, 1.f);
		const FLinearColor BossOutline(0.045f, 0.006f, 0.032f, 1.f);

		const FStyle Styles[KindCount] = {
			{ EKind::MeleeRunner, EShape::CapsuleRunner, EPattern::RunnerChevron, false,
				EnemyBase, EnemyAlert, EnemyOutline, TEXT("danger_melee_runner"), TEXT("LAUFER") },
			{ EKind::MeleeWalker, EShape::CapsuleWalker, EPattern::WalkerTwinBars, false,
				EnemyBase, EnemyAlert, EnemyOutline, TEXT("danger_melee_walker"), TEXT("WUCHT") },
			{ EKind::RangedBolt, EShape::LaneArrow, EPattern::BoltArrow, false,
				EnemyBase, EnemyAlert, EnemyOutline, TEXT("danger_ranged_bolt"), TEXT("BOLZEN") },
			{ EKind::RangedSpitter, EShape::LaneDots, EPattern::SpitterDots, false,
				EnemyBase, EnemyAlert, EnemyOutline, TEXT("danger_ranged_spitter"), TEXT("SPUCKER") },
			{ EKind::RangedBurst, EShape::BurstSpokes, EPattern::BurstSpokes, false,
				EnemyBase, EnemyAlert, EnemyOutline, TEXT("danger_ranged_burst"), TEXT("SALVE") },
			{ EKind::Mortar, EShape::MortarRing, EPattern::MortarSegments, false,
				EnemyBase, EnemyAlert, EnemyOutline, TEXT("danger_mortar"), TEXT("MÖRSER") },
			{ EKind::Exploder, EShape::BlastTicks, EPattern::ExploderTicks, false,
				EnemyBase, EnemyAlert, EnemyOutline, TEXT("danger_exploder"), TEXT("ZÜNDER") },
			{ EKind::BossRing, EShape::BossRing, EPattern::RingDashes, true,
				BossBase, BossAlert, BossOutline, TEXT("danger_boss_ring"), TEXT("RING") },
			{ EKind::BossFan, EShape::BossFan, EPattern::FanWedges, true,
				BossBase, BossAlert, BossOutline, TEXT("danger_boss_fan"), TEXT("FÄCHER") },
			{ EKind::BossCross, EShape::BossCross, EPattern::CrossHatch, true,
				BossBase, BossAlert, BossOutline, TEXT("danger_boss_cross"), TEXT("KREUZ") },
			{ EKind::BossScatter, EShape::BossScatter, EPattern::ScatterDiamonds, true,
				BossBase, BossAlert, BossOutline, TEXT("danger_boss_scatter"), TEXT("STREUUNG") },
			{ EKind::BossCharge, EShape::BossChargeLane, EPattern::ChargeChevrons, true,
				BossBase, BossAlert, BossOutline, TEXT("danger_boss_charge"), TEXT("VORSTOSS") },
			{ EKind::BossBulwark, EShape::BulwarkAura, EPattern::BulwarkShield, true,
				BossBase, BossAlert, BossOutline, TEXT("danger_boss_bulwark"), TEXT("SCHILD") },
			{ EKind::BossMend, EShape::MendRing, EPattern::MendPlus, true,
				BossBase, BossAlert, BossOutline, TEXT("danger_boss_mend"), TEXT("HEILUNG") },
			{ EKind::BossBlink, EShape::BlinkTarget, EPattern::BlinkTargetRing, true,
				BossBase, BossAlert, BossOutline, TEXT("danger_boss_blink"), TEXT("SPRUNG") },
			{ EKind::BossRally, EShape::RallyRing, EPattern::RallyChevrons, true,
				BossBase, BossAlert, BossOutline, TEXT("danger_boss_rally"), TEXT("RUF") }
		};
	}

	const FStyle& Style(EKind Kind)
	{
		const int32 Index = static_cast<int32>(Kind);
		check(Index >= 0 && Index < KindCount);
		return Styles[Index];
	}

	bool IsValidKind(EKind Kind)
	{
		const int32 Index = static_cast<int32>(Kind);
		return Index >= 0 && Index < KindCount;
	}

	bool IsValidCode(uint8 Code)
	{
		return Code >= 1 && Code <= static_cast<uint8>(KindCount);
	}

	bool Decode(uint8 Code, EKind& OutKind)
	{
		if (!IsValidCode(Code))
		{
			return false;
		}
		OutKind = static_cast<EKind>(Code - 1u);
		return true;
	}

	EKind ForBossWarning(EWS2BossWarningStyle WarningStyle)
	{
		switch (WarningStyle)
		{
		case EWS2BossWarningStyle::Ring: return EKind::BossRing;
		case EWS2BossWarningStyle::Fan: return EKind::BossFan;
		case EWS2BossWarningStyle::Cross: return EKind::BossCross;
		case EWS2BossWarningStyle::Scatter: return EKind::BossScatter;
		case EWS2BossWarningStyle::Charge: return EKind::BossCharge;
		default: return EKind::BossRing;
		}
	}

	EKind ForBossAbility(WS2BossAbilities::EAbility Ability)
	{
		switch (Ability)
		{
		case WS2BossAbilities::EAbility::Bulwark: return EKind::BossBulwark;
		case WS2BossAbilities::EAbility::Mend: return EKind::BossMend;
		case WS2BossAbilities::EAbility::Blink: return EKind::BossBlink;
		case WS2BossAbilities::EAbility::Rally: return EKind::BossRally;
		default: return EKind::BossRing;
		}
	}

	float GlowScale(bool bReduceFlash)
	{
		return bReduceFlash ? ReduceFlashGlowScale : 1.f;
	}

	float CoreScale(bool bReduceFlash)
	{
		return bReduceFlash ? ReduceFlashCoreScale : 1.f;
	}

	float PulseScale(bool bReduceFlash)
	{
		return bReduceFlash ? ReduceFlashPulseScale : 1.f;
	}
}
