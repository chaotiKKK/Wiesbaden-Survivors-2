#pragma once

#include "CoreMinimal.h"

// Feather ramp for the title-stage alpha. The sharp rectangular edge of the
// capture is the rejection criterion of the previous prototype, so the ramp
// is part of the deliverable and is tested here, not eyeballed. Feather is
// the UV distance from the border at which the stage reaches full opacity;
// beyond Feather nothing changes.
namespace WS2TitleAlpha
{
	constexpr double Feather = 0.045;

	inline float FeatherOpacity(double U, double V)
	{
		const double Edge = FMath::Min(FMath::Min(U, 1.0 - U), FMath::Min(V, 1.0 - V));
		return FMath::Clamp(static_cast<float>(Edge / Feather), 0.0f, 1.0f);
	}

	// Final alpha = inverted capture opacity TIMES the feather ramp. Empty
	// sky pixels (original opacity 0) stay transparent everywhere, opaque
	// ship pixels stay opaque in the interior, and every pixel fades to
	// transparent within Feather of the border, so no rectangle edge can
	// remain visible. The watermark material implements exactly this:
	// Opacity = (1 - A) * Saturate(edge / Feather).
	inline float FeatheredAlpha(float OriginalAlpha, double U, double V)
	{
		return OriginalAlpha * FeatherOpacity(U, V);
	}
}
