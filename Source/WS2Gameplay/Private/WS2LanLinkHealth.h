#pragma once

namespace WS2LanLinkHealth
{
	// UNetConnection::LastReceiveTime is measured using UNetDriver::GetElapsedTime,
	// not the current world's clock, which can differ after a map transition.
	inline bool IsReceiveStale(double DriverElapsed, double LastReceive)
	{
		return LastReceive > 0.0 && DriverElapsed - LastReceive > 12.0;
	}
}
