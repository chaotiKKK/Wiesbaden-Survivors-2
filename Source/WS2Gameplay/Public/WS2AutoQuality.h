#pragma once

#include "CoreMinimal.h"

/**
 * Automatic quality control for dense waves.
 *
 * The controller observes real frame times and moves between four quality
 * tiers. A tier maps to one engine quality level and one effect density:
 *   0 = low + minimal effects
 *   1 = medium + reduced effects
 *   2 = high + full effects
 *   3 = epic + full effects
 * The player can switch the automatic off in the options. The choice persists
 * under [WS2.Graphics] AutoQuality (default on).
 */
namespace WS2AutoQuality
{
	constexpr int32 MinTier = 0;
	constexpr int32 MaxTier = 3;
	constexpr int32 TierCount = 4;
	constexpr float TargetFps = 60.f;
	constexpr float TargetFrameMs = 1000.f / 60.f;
	constexpr double WarmupSeconds = 2.0;
	constexpr double WindowSeconds = 1.0;
	constexpr double CooldownSeconds = 3.0;
	/** A sustained average above this frame time lowers the tier once. */
	constexpr double DowngradeFrameMs = static_cast<double>(TargetFrameMs) * 1.12;
	/** Headroom needed before the tier rises again; prevents up/down flapping. */
	constexpr double UpgradeFrameMs = static_cast<double>(TargetFrameMs) * 0.72;
	/** A single frame above this is a visible hitch even when the average is fine. */
	constexpr double HitchFrameMs = static_cast<double>(TargetFrameMs) * 2.6;

	/** Engine quality level (0..3) for a tier. */
	int32 QualityLevelForTier(int32 Tier);
	/** Short option state: "AN" or "AUS". */
	const TCHAR* Label();
	bool Enabled();
	void SetEnabled(bool bEnable);
	bool Toggle();
	/** Back to default on; saved and ignored while a command line override is active. */
	void Reset();
	bool IsOverridden();

	struct FDecision
	{
		int32 Tier = 2;
		bool bChanged = false;
		double AverageFrameMs = 0.0;
		double WorstFrameMs = 0.0;
		const TCHAR* Reason = TEXT("");
	};

	class FController
	{
	public:
		FController();
		explicit FController(int32 InTier);
		void Reset(int32 InTier);
		/** Feeds one real frame delta in seconds; returns a tier change when the policy decides. */
		FDecision Observe(double DeltaSeconds);
		int32 Tier() const { return CurrentTier; }
		double LastAverageFrameMs() const { return AverageFrameMs; }

	private:
		int32 CurrentTier = 2;
		double Elapsed = 0.0;
		double WindowElapsed = 0.0;
		double WindowMs = 0.0;
		double WorstFrameMs = 0.0;
		int32 WindowFrames = 0;
		double Cooldown = 0.0;
		double AverageFrameMs = 0.0;
	};

#if WITH_DEV_AUTOMATION_TESTS
	void ReloadForTest();
#endif
}
