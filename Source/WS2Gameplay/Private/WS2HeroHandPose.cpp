#include "WS2HeroHandPose.h"

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	// Imported Leonidas LOD0 hand poles use UV0 columns 0 and 1.
	const FVector HandRest(-31.0799961090, 3.3600202799, 66.1499919891);
	// Sums of the two pole texels, in top-origin row order of SM_Leonidas_VAT.
	// Editor PNG SHA-256: 4c0af4b8e24a2952d075d86fd514f98aa649627ebf061e7fdb1f29afbb58f683
	const FIntVector HandTexelPair[] = {
		{256, 256, 256}, {127, 364, 313}, {165, 446, 412}, {370, 472, 483},
		{185, 453, 425}, {181, 307, 273}, {446, 137, 297}, {476, 92, 374},
		{470, 116, 324}, {422, 153, 282}, {344, 201, 258}, {256, 256, 256},
		{285, 212, 256}, {316, 161, 269}, {340, 139, 282}, {350, 146, 287},
		{340, 139, 282}, {316, 161, 269}, {285, 212, 256}, {256, 282, 255},
		{234, 322, 266}, {221, 358, 286}, {215, 387, 304}, {213, 410, 311},
		{215, 387, 304}, {221, 358, 286}, {234, 322, 266}, {256, 282, 255},
		{250, 260, 256}, {247, 263, 256}, {243, 267, 256}, {243, 267, 256},
		{243, 267, 256}, {247, 263, 256}, {250, 260, 256}, {256, 256, 256},
		{260, 250, 254}, {265, 247, 254}, {267, 244, 254}, {269, 243, 254},
		{267, 244, 254}, {265, 247, 254}, {260, 250, 254}, {256, 256, 256},
	};
	static_assert(UE_ARRAY_COUNT(HandTexelPair) == WS2HeroHandPose::FrameCount);
}

int32 WS2HeroHandPose::TextureRow(int32 LogicalFrame)
{
	return FrameCount - 1 - FMath::Clamp(LogicalFrame, 0, FrameCount - 1);
}

FVector WS2HeroHandPose::LocalHand(int32 LogicalFrame, const FVector& Extent)
{
	const FIntVector Color = HandTexelPair[TextureRow(LogicalFrame)];
	// The hero VAT bakes Blender-space deltas. Unreal's imported geometry mirrors Y.
	const FVector Displacement((Color.X / 255.0 - 1.0) * Extent.X,
		(1.0 - Color.Y / 255.0) * Extent.Y,
		(Color.Z / 255.0 - 1.0) * Extent.Z);
	return HandRest + Displacement;
}

const TOptional<FVector2D>& WS2HeroHandPose::ProofDirection()
{
	static const TOptional<FVector2D> Direction = []() -> TOptional<FVector2D>
	{
		int32 Yaw = INDEX_NONE;
		if (!FParse::Value(FCommandLine::Get(), TEXT("ws2gripheading="), Yaw) || (Yaw != 0 && Yaw != 90))
		{
			return {};
		}
		return Yaw == 0 ? FVector2D(1.0, 0.0) : FVector2D(0.0, 1.0);
	}();
	return Direction;
}
