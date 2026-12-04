#pragma once

#include "CoreMinimal.h"

namespace WS2HeroHandPose
{
	inline constexpr int32 AtlasWidth = 3094;
	inline constexpr int32 FrameCount = 44;
	int32 TextureRow(int32 LogicalFrame);
	FVector LocalHand(int32 LogicalFrame, const FVector& Extent);
	const TOptional<FVector2D>& ProofDirection();
}
