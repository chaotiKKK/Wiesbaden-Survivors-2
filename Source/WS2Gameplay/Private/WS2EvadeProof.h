#pragma once

#include "CoreMinimal.h"

namespace WS2EvadeProof
{
	/** True when the evade proof is enabled on the command line. */
	bool IsEnabled();
	/** True only after a passing proof result was published. */
	bool HasPassedResult();
	/** Publishes the proof result and ends the process with code 0 or 1. */
	void ExitWithResult(bool bPass);
	/** Ends a proof run that has no passing result with code 1. */
	void ExitUnresolved();
	/** Runs ExitUnresolved when the proof is enabled and no pass is published. */
	bool ExitIfUnresolved();
}
