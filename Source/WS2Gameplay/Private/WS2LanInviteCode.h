#pragma once

#include "CoreMinimal.h"

// Short human-readable LAN invite codes. The 14-character code (XXXX-XXXX-XXXX)
// encodes IPv4, port and an 8-bit checksum in Crockford Base32, so a host can
// read it aloud or show it as QR without exposing a long URL.
namespace WS2LanInviteCode
{
	FString Encode(const FString& HostIp, int32 Port);
	bool Decode(const FString& Code, FString& OutHostIp, int32& OutPort);
	bool LooksLikeCode(const FString& Text);
}
