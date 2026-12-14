#pragma once

namespace WS2WeaponCadence
{
	// A negative result is the fraction of this frame past contact. Only a
	// shot in this frame may spend it. Idle time never banks another shot.
	inline float Advance(float Remaining, float DeltaTime)
	{
		if (Remaining <= 0.f) return 0.f;
		const float Next = Remaining - DeltaTime;
		if (Next > 0.000001f) return Next;
		return DeltaTime <= 0.05f && Next < 0.f ? Next : 0.f;
	}

	inline float AfterShot(float Remaining, float Interval)
	{
		// If a full interval was missed, restart cleanly instead of bursting.
		return Remaining < 0.f && Remaining > -Interval ? Interval + Remaining : Interval;
	}

	inline float Windup(float Remaining, float FullWindup)
	{
		// If the next throw is already scheduled, overlap its preparation
		// with the end of the interval. From rest, show the full windup.
		return Remaining > 0.f && Remaining < FullWindup ? Remaining : FullWindup;
	}
}
