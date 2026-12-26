#include "WS2EnemyRoleMarker.h"

#include "WS2Data.h"
#include "WS2GroundMarkers.h"

namespace
{
	EWS2EnemyRoleMarker RoleForIdNoCache(const FString& EnemyId)
	{
		if (EnemyId.Equals(TEXT("shooter"), ESearchCase::IgnoreCase))
		{
			return EWS2EnemyRoleMarker::Shooter;
		}
		if (EnemyId.Equals(TEXT("spitter"), ESearchCase::IgnoreCase))
		{
			return EWS2EnemyRoleMarker::Spitter;
		}
		if (EnemyId.Equals(TEXT("mortar"), ESearchCase::IgnoreCase))
		{
			return EWS2EnemyRoleMarker::Mortar;
		}
		if (EnemyId.Equals(TEXT("healer"), ESearchCase::IgnoreCase))
		{
			return EWS2EnemyRoleMarker::Healer;
		}
		if (EnemyId.Equals(TEXT("summoner"), ESearchCase::IgnoreCase))
		{
			return EWS2EnemyRoleMarker::Summoner;
		}
		return EWS2EnemyRoleMarker::None;
	}
}

EWS2EnemyRoleMarker WS2EnemyRoleMarker::ForId(const FString& EnemyId)
{
	return RoleForIdNoCache(EnemyId);
}

EWS2EnemyRoleMarker WS2EnemyRoleMarker::ForDefIndex(int32 DefIndex)
{
	static TArray<EWS2EnemyRoleMarker> Cache;
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	const TArray<WS2::FEnemyDef>& Enemies = Db.Enemies;
	if (Cache.Num() != Enemies.Num())
	{
		Cache.Reset(Enemies.Num());
		for (const WS2::FEnemyDef& Def : Enemies)
		{
			Cache.Add(RoleForIdNoCache(Def.Id));
		}
	}
	return Enemies.IsValidIndex(DefIndex) && Cache.IsValidIndex(DefIndex)
		? Cache[DefIndex] : EWS2EnemyRoleMarker::None;
}

FLinearColor WS2EnemyRoleMarker::Color(EWS2EnemyRoleMarker Role)
{
	using WS2GroundMarkers::EColor;
	switch (Role)
	{
	case EWS2EnemyRoleMarker::Shooter: return WS2GroundMarkers::Color(EColor::RoleShooter);
	case EWS2EnemyRoleMarker::Spitter: return WS2GroundMarkers::Color(EColor::RoleSpitter);
	case EWS2EnemyRoleMarker::Mortar: return WS2GroundMarkers::Color(EColor::RoleMortar);
	case EWS2EnemyRoleMarker::Healer: return WS2GroundMarkers::Color(EColor::RoleHealer);
	case EWS2EnemyRoleMarker::Summoner: return WS2GroundMarkers::Color(EColor::RoleSummoner);
	default: return FLinearColor::White;
	}
}

const TCHAR* WS2EnemyRoleMarker::Label(EWS2EnemyRoleMarker Role)
{
	switch (Role)
	{
	case EWS2EnemyRoleMarker::Shooter: return TEXT("SCHÜTZE");
	case EWS2EnemyRoleMarker::Spitter: return TEXT("SPUCKER");
	case EWS2EnemyRoleMarker::Mortar: return TEXT("MÖRSER");
	case EWS2EnemyRoleMarker::Healer: return TEXT("HEILER");
	case EWS2EnemyRoleMarker::Summoner: return TEXT("BESCHWÖRER");
	default: return TEXT("");
	}
}

int32 WS2EnemyRoleMarker::Priority(EWS2EnemyRoleMarker Role)
{
	return Role == EWS2EnemyRoleMarker::None ? 0 : 1;
}

void WS2EnemyRoleMarker::BuildBars(EWS2EnemyRoleMarker Role, float Radius, double Spin, TArray<FBar>& OutBars,
	float MinClearRadius)
{
	OutBars.Reset();
	if (Role == EWS2EnemyRoleMarker::None || Role == EWS2EnemyRoleMarker::Count)
	{
		return;
	}
	const double Body = FMath::Max(0.0, static_cast<double>(Radius));
	// The rendered body is larger than the collision radius (up to the saucer's
	// 35 cm). The status ring and its outer glyphs live outside the collision
	// radius too, so the role sign must start beyond both to stay readable.
	const double BodyClear = FMath::Max(Body * 2.0, 35.0);
	const double StatusRadius = FMath::Max(24.0, Body * 1.9 + 4.0);
	const double StatusThick = FMath::Clamp(Body * 0.20, 3.4, 6.5);
	const double StatusClear = StatusRadius + StatusThick * 0.5;
	const double Clear = FMath::Max(FMath::Max(BodyClear, StatusClear) + 5.0,
		static_cast<double>(FMath::Max(0.f, MinClearRadius)));
	const double BarThick = 3.8;
	const auto Place = [&](double AngleDeg, double RadiusAt, double TangentShift, bool bTangential,
		double Length, double Width)
	{
		const double A = FMath::DegreesToRadians(AngleDeg) + Spin;
		const FVector2D Dir(FMath::Cos(A), FMath::Sin(A));
		const FVector2D Tan(-FMath::Sin(A), FMath::Cos(A));
		FBar& Bar = OutBars.AddDefaulted_GetRef();
		Bar.Offset = Dir * RadiusAt + Tan * TangentShift;
		Bar.Yaw = FMath::RadiansToDegrees(A) + (bTangential ? 90.0 : 0.0);
		Bar.Length = Length;
		Bar.Width = Width;
	};
	switch (Role)
	{
	case EWS2EnemyRoleMarker::Shooter:
	{
		// Crosshair: four radial ticks whose inner ends start at the clear ring.
		const double Length = 12.0;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Place(Index * 90.0, Clear + Length * 0.5, 0.0, false, Length, BarThick);
		}
		break;
	}
	case EWS2EnemyRoleMarker::Spitter:
	{
		// Three pale-green bars: a triangle-like broken ring outside the body.
		const double Ring = Clear + BarThick * 0.5 + 1.0;
		const double Length = FMath::Clamp(Ring * 0.95, 20.0, 48.0);
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Place(Index * 120.0 + 30.0, Ring, 0.0, true, Length, BarThick);
		}
		break;
	}
	case EWS2EnemyRoleMarker::Mortar:
	{
		// Four L-shaped corner brackets: a square around the enemy. The inner
		// arm starts at the clear ring, the corner sits one side further out.
		const double Side = FMath::Clamp(Clear * 0.34, 12.0, 22.0);
		const double Corner = Clear + Side;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const double Angle = 45.0 + Index * 90.0;
			Place(Angle, Corner, -Side * 0.5, true, Side, BarThick);
			Place(Angle, Corner - Side * 0.5, 0.0, false, Side, BarThick);
		}
		break;
	}
	case EWS2EnemyRoleMarker::Healer:
		// Four teal diamonds around the ring.
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const double Size = 9.0;
			Place(45.0 + Index * 90.0, Clear + Size * 0.5, 0.0, false, Size, Size);
		}
		break;
	case EWS2EnemyRoleMarker::Summoner:
		// Six violet dots: a full hexagon of small squares.
		for (int32 Index = 0; Index < 6; ++Index)
		{
			const double Size = 6.4;
			Place(Index * 60.0, Clear + Size * 0.5, 0.0, false, Size, Size);
		}
		break;
	default:
		break;
	}
}
