#pragma once

#include "CoreMinimal.h"

// Minimal QR Code generator for short invite codes (byte mode, version 1-L,
// up to 17 bytes). The renderer adds the four-module quiet zone.
namespace WS2LanQr
{
	constexpr int32 Size = 21;
	constexpr int32 MaxBytes = 17;

	// Fills OutModules with the 21x21 module matrix (row-major, 1 = dark).
	bool Build(const FString& Text, uint8 OutModules[Size][Size]);
}
