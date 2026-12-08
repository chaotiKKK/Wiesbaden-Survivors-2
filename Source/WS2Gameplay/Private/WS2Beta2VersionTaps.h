#pragma once

namespace WS2Beta2
{
	struct FVersionTaps
	{
		bool Press(double Now)
		{
			if (Count == 0 || Now - StartedAt > 4.0)
			{
				StartedAt = Now;
				Count = 0;
			}
			if (++Count != 5)
			{
				return false;
			}
			Count = 0;
			return true;
		}

	private:
		int Count = 0;
		double StartedAt = 0.0;
	};
}
