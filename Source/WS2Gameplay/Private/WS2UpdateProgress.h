#pragma once
#include "CoreMinimal.h"

namespace WS2UpdateProgress
{
    // Unknown totals deliberately yield an unset value: Slate renders a marquee.
    // Leave the final percent for verification so transfer completion is not
    // misrepresented as a verified, installable package.
    inline TOptional<float> Fraction(uint64 Received, int64 Total)
    {
        if (Total <= 0) return TOptional<float>();
        return static_cast<float>(FMath::Clamp(static_cast<double>(Received) / static_cast<double>(Total), 0.0, 0.99));
    }
}
