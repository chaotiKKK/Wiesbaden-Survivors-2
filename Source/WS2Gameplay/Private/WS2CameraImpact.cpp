#include "WS2CameraImpact.h"

#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool WS2CameraImpact::TraceEnabled()
{
	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2cameraimpacttrace"));
	return bTrace;
}

const TCHAR* WS2CameraImpact::Role(const UWorld& World)
{
	switch (World.GetNetMode())
	{
	case NM_Client: return TEXT("client");
	case NM_Standalone: return TEXT("solo");
	default: return TEXT("host");
	}
}

const WS2CameraImpact::FProfile& WS2CameraImpact::Profile(EWS2CameraImpactKind Kind)
{
	static constexpr FProfile Profiles[] = {
		{TEXT("none"),      0.f,  0.f,   0.f,  0.f},
		{TEXT("kill"),      2.f,  0.f,   0.11f, 520.f},
		{TEXT("elite-hit"), 4.f,  0.20f, 0.14f, 680.f},
		{TEXT("critical"),  6.5f, 0.23f, 0.16f, 720.f},
		{TEXT("ability"),   9.f,  0.30f, 0.21f, 900.f},
		{TEXT("elite-down"),15.f, 0.56f, 0.25f, 1150.f},
		{TEXT("boss-down"), 24.f, 0.88f, 0.34f, 1700.f},
	};
	static_assert(UE_ARRAY_COUNT(Profiles) == static_cast<int32>(EWS2CameraImpactKind::BossDown) + 1);
	const int32 Index = static_cast<int32>(Kind);
	return Profiles[Index < UE_ARRAY_COUNT(Profiles) ? Index : 0];
}

float WS2CameraImpact::DistanceScale(float Distance, const FProfile& Impact)
{
	if (Impact.Range <= 0.f)
	{
		return 0.f;
	}
	const float FullRange = Impact.Range * 0.32f;
	const float Edge = FMath::Clamp((Distance - FullRange) / (Impact.Range - FullRange), 0.f, 1.f);
	return 1.f - Edge * Edge * (3.f - 2.f * Edge);
}
