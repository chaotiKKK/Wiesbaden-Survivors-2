#pragma once

#include "CoreMinimal.h"

namespace WS2FrameProbe
{
	enum class EScope : uint8
	{
		EnemySimulation,
		Navigation,
		EnemyOverlap,
		FriendlyShotSimulation,
		CrowdRender,
		ProjectileLayerSetup,
		WeaponEffectRender,
		EffectLayerSetup,
		TraceWrite,
		Count
	};

	constexpr int32 ScopeCount = static_cast<int32>(EScope::Count);

	struct FTimings
	{
		double Milliseconds[ScopeCount] = {};
		int32 ScreenshotRequests = 0;
	};

	struct FSample
	{
		float TimeSeconds = 0.f;
		float WallMilliseconds = 0.f;
		int32 Alive = 0;
		FTimings Timings;
	};

	bool IsEnabled();
	FTimings TakeTimings();
	void RecordScreenshotRequest();

	class FScope
	{
	public:
		explicit FScope(EScope InScope);
		~FScope();

		FScope(const FScope&) = delete;
		FScope& operator=(const FScope&) = delete;

	private:
		EScope Scope;
		double Started;
	};
}
