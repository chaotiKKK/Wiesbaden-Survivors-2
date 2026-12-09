#pragma once

#include "CoreMinimal.h"

namespace WS2ImpactMotion
{
	float Scale();
	const TCHAR* Label();
	void Cycle();
	/** Back to full camera effects; ignored while a test switch overrides it. */
	void Reset();
	bool IsOverridden();
}
