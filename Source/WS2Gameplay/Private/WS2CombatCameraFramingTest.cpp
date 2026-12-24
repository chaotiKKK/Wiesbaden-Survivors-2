#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2CombatCameraFraming.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CombatCameraFramingTest, "WS2.Combat.Camera.ThreatFraming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CombatCameraFramingTest::RunTest(const FString& Parameters)
{
	using namespace WS2::CombatFraming;
	const FVector2D WarmDamm(1950.0, 1450.0);
	const double Quiet = Height(WarmDamm, 0, 0.0);
	const double Pressure = Height(WarmDamm, 70, 0.0);
	const double Crowded = Height(WarmDamm, 300, 0.0);
	const double Boss = Height(WarmDamm, 0, 1.0);
	TestTrue(TEXT("fixed Brotato camera keeps one distance across alive counts"),
		FMath::IsNearlyEqual(Quiet, Pressure, 1e-9) && FMath::IsNearlyEqual(Quiet, Crowded, 1e-9));
	TestTrue(TEXT("boss arrival does not zoom the fixed camera"),
		FMath::IsNearlyEqual(Quiet, Boss, 1e-9));
	TestTrue(TEXT("wide zoom is a smooth tactical pull-back"),
		HeightForZoom(WarmDamm, 1.0) > Quiet * 1.1
		&& FMath::IsNearlyEqual(HeightForZoom(WarmDamm, 0.5), Quiet * (1.0 + (WideZoomScale - 1.0) * 0.5), 1e-6));

	TestTrue(TEXT("gameplay view is one slightly tilted 2.5D isometric angle"),
		GameplayPitch >= 50.0 && GameplayPitch <= 65.0
		&& GameplayYaw >= 25.0 && GameplayYaw <= 40.0);
	const FVector Forward = GameplayViewForward();
	const FVector2D Up = ScreenUpAxis();
	const FVector2D Right = ScreenRightAxis();
	TestTrue(TEXT("view yaw matches the screen-up movement axis"),
		FMath::IsNearlyEqual(Up.X, Forward.X / FMath::Sqrt(Forward.X * Forward.X + Forward.Y * Forward.Y), 1e-9)
		&& FMath::IsNearlyEqual(Up.Y, Forward.Y / FMath::Sqrt(Forward.X * Forward.X + Forward.Y * Forward.Y), 1e-9));
	TestTrue(TEXT("screen up and right form an orthonormal input basis"),
		FMath::IsNearlyEqual(FVector2D::DotProduct(Up, Right), 0.0, 1e-9)
		&& FMath::IsNearlyEqual(Up.SizeSquared(), 1.0, 1e-9)
		&& FMath::IsNearlyEqual(Right.SizeSquared(), 1.0, 1e-9)
		&& Right.X < 0.0 && Right.Y > 0.0);

	const FFootprint2D Footprint = GroundFootprintOffset(Quiet, ReferenceFocusZ, ReferenceAspect, GameplayViewRotation());
	TestTrue(TEXT("ground footprint surrounds the focus and reaches further up-screen"),
		Footprint.MinOffset.X < 0.0 && Footprint.MaxOffset.X > 0.0
		&& Footprint.MinOffset.Y < 0.0 && Footprint.MaxOffset.Y > 0.0
		&& Footprint.MaxOffset.X > -Footprint.MinOffset.X
		&& Footprint.MaxOffset.Y > -Footprint.MinOffset.Y);
	const FVector2D Interior(0.0, 0.0);
	const FVector2D Centered = ClampFocusToArena(Interior, WarmDamm, Footprint);
	TestTrue(TEXT("interior keeps the player exactly centered"),
		Centered.Equals(Interior, 0.001));

	const FVector2D EdgeCorner(WarmDamm.X * 0.5, WarmDamm.Y * 0.5);
	const FVector2D ClampedCorner = ClampFocusToArena(EdgeCorner, WarmDamm, Footprint);
	TestTrue(TEXT("arena edge clamps the focus so the view stays near the border"),
		ClampedCorner.X < EdgeCorner.X && ClampedCorner.Y < EdgeCorner.Y
		&& FMath::Abs(ClampedCorner.X) <= WarmDamm.X * 0.5 && FMath::Abs(ClampedCorner.Y) <= WarmDamm.Y * 0.5);
	const FVector2D EdgeOffset = EdgeCorner - ClampedCorner;
	TestTrue(TEXT("edge-clamped player stays inside the visible footprint"),
		EdgeOffset.X >= Footprint.MinOffset.X && EdgeOffset.X <= Footprint.MaxOffset.X
		&& EdgeOffset.Y >= Footprint.MinOffset.Y && EdgeOffset.Y <= Footprint.MaxOffset.Y);
	const double SpanX = Footprint.MaxOffset.X - Footprint.MinOffset.X;
	const double SpanY = Footprint.MaxOffset.Y - Footprint.MinOffset.Y;
	TestTrue(TEXT("edge clamp limits the view overhang beyond the border"),
		ClampedCorner.X + Footprint.MaxOffset.X - WarmDamm.X * 0.5 <= SpanX * ArenaOverhangFraction + 0.001
		&& ClampedCorner.Y + Footprint.MaxOffset.Y - WarmDamm.Y * 0.5 <= SpanY * ArenaOverhangFraction + 0.001);
	FFootprint2D Oversized;
	Oversized.MinOffset = FVector2D(-400.0, -300.0);
	Oversized.MaxOffset = FVector2D(400.0, 300.0);
	const FVector2D TinyArena(500.0, 400.0);
	TestTrue(TEXT("a view larger than the arena centers the whole arena"),
		ClampFocusToArena(FVector2D(200.0, 150.0), TinyArena, Oversized).Equals(FVector2D::ZeroVector, 0.001));

	const FVector2D Forecast = EstimatedHalfView(WarmDamm, 25, false);
	TestTrue(TEXT("spawn visibility estimate stays positive in both world axes"),
		Forecast.X > 300.0 && Forecast.Y > 300.0);
	TestTrue(TEXT("boss spawn estimate stays conservative"),
		EstimatedHalfView(WarmDamm, 25, true).SizeSquared() >= Forecast.SizeSquared());
	const FVector2D ReferenceArena(1900.0, 1500.0);
	const FVector2D WiderArena(2200.0, 1700.0);
	TestTrue(TEXT("larger arenas keep the exact same distance to the player"),
		FMath::IsNearlyEqual(Height(WiderArena, 0, 0.0), Height(ReferenceArena, 0, 0.0), 1e-9));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CombatCameraPlayerCenteredCloserTest, "WS2.Combat.Camera.PlayerCenteredCloser",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CombatCameraPlayerCenteredCloserTest::RunTest(const FString& Parameters)
{
	using namespace WS2::CombatFraming;
	TestTrue(TEXT("previous framing scale matches 1.1.43"),
		FMath::IsNearlyEqual(PreviousCameraDistanceScale, 0.90, 1e-12));
	TestTrue(TEXT("calibrated closer scale is kept for the fixed isometric distance"),
		FMath::IsNearlyEqual(CameraCloserScale, 0.80, 1e-12));
	TestTrue(TEXT("distance scale is 0.72"),
		FMath::IsNearlyEqual(CameraDistanceScale, 0.72, 1e-12));
	TestTrue(TEXT("tilt compensation matches the 78 to 55 degree change"),
		FMath::IsNearlyEqual(TiltDistanceCompensation(),
			FMath::Sin(FMath::DegreesToRadians(GameplayPitch))
				/ FMath::Sin(FMath::DegreesToRadians(PreviousGameplayPitch)), 1e-12));

	const FRotator View = GameplayViewRotation();
	const FVector2D Arenas[] = {
		FVector2D(1900.0, 1500.0), FVector2D(1700.0, 1400.0), FVector2D(1750.0, 1500.0),
		FVector2D(1600.0, 1600.0), FVector2D(2100.0, 1350.0), FVector2D(1950.0, 1450.0),
		FVector2D(2200.0, 1700.0), FVector2D(2400.0, 1800.0)
	};
	const FVector2D ReferenceArena(ReferenceArenaWidth, ReferenceArenaHeight);
	const double ReferenceHeight = Height(ReferenceArena, 0, 0.0);
	const double ReferenceDistance = FocusRayDistance(ReferenceHeight, ReferenceFocusZ, View);
	// Explicit Brotato-style reference: fixed height, distance and vertical FOV
	// yield an identical on-screen player size in every arena and mode.
	TestTrue(TEXT("reference arena defines the fixed camera height"),
		FMath::IsNearlyEqual(ReferenceHeight, 1147.42, 0.05));
	TestTrue(TEXT("reference ray distance to the hero is fixed"),
		FMath::IsNearlyEqual(ReferenceDistance, 1349.47, 0.05));

	for (const FVector2D& Extent : Arenas)
	{
		// Modes differ only in rules/enemy pressure, never in camera framing.
		const double Normal = Height(Extent, 0, 0.0);
		const double Standard = Height(Extent, 30, 0.0);
		const double Crowded = Height(Extent, 300, 0.0);
		const double Boss = Height(Extent, 0, 1.0);
		const double Wide = HeightForZoom(Extent, 1.0);
		const FString Label = FString::Printf(TEXT("%.0fx%.0f"), Extent.X, Extent.Y);
		TestTrue(*FString::Printf(TEXT("%s keeps the fixed isometric height"), *Label),
			FMath::IsNearlyEqual(Normal, ReferenceHeight, 1e-9));
		TestTrue(*FString::Printf(TEXT("%s mode framing is identical"), *Label),
			FMath::IsNearlyEqual(Standard, ReferenceHeight, 1e-9)
			&& FMath::IsNearlyEqual(Crowded, ReferenceHeight, 1e-9)
			&& FMath::IsNearlyEqual(Boss, ReferenceHeight, 1e-9)
			&& FMath::IsNearlyEqual(Height(Extent, 300, 1.0), ReferenceHeight, 1e-9));
		TestTrue(*FString::Printf(TEXT("%s keeps the exact same ray distance to the player"), *Label),
			FMath::IsNearlyEqual(FocusRayDistance(Normal, ReferenceFocusZ, View), ReferenceDistance, 1e-9));
		TestTrue(*FString::Printf(TEXT("%s camera stands at the fixed world height"), *Label),
			FMath::IsNearlyEqual(CameraWorldLocation(Normal, ReferenceFocusZ, View).Z, ReferenceHeight, 1e-9));
		TestTrue(*FString::Printf(TEXT("%s wide zoom stays an explicit user pull-back"), *Label),
			FMath::IsNearlyEqual(Wide / Normal, WideZoomScale, 1e-9));
		TestTrue(*FString::Printf(TEXT("%s centre ray hits the focus at FocusZ=42"), *Label),
			(CameraWorldLocation(Normal, ReferenceFocusZ, View) + View.Vector() * FocusRayDistance(Normal, ReferenceFocusZ, View))
				.Equals(FVector(0.0, 0.0, ReferenceFocusZ), 0.01));

		const FFootprint2D Footprint = GroundFootprintOffset(Normal, ReferenceFocusZ, ReferenceAspect, View);
		TestTrue(*FString::Printf(TEXT("%s open interior keeps the hero centered"), *Label),
			ClampFocusToArena(FVector2D::ZeroVector, Extent, Footprint).Equals(FVector2D::ZeroVector, 0.001));
		const double OverhangX = (Footprint.MaxOffset.X - Footprint.MinOffset.X) * ArenaOverhangFraction;
		const double OverhangY = (Footprint.MaxOffset.Y - Footprint.MinOffset.Y) * ArenaOverhangFraction;
		const FVector2D EdgePositions[] = {
			FVector2D(0.0, 0.0),
			FVector2D(Extent.X * 0.5 - 70.0, Extent.Y * 0.5 - 70.0),
			FVector2D(-(Extent.X * 0.5 - 70.0), -(Extent.Y * 0.5 - 70.0)),
			FVector2D(Extent.X * 0.5, Extent.Y * 0.5),
			FVector2D(-Extent.X * 0.5, -Extent.Y * 0.5),
			FVector2D(Extent.X * 0.5, -Extent.Y * 0.5),
			FVector2D(-Extent.X * 0.5, Extent.Y * 0.5),
		};
		for (const FVector2D& Player : EdgePositions)
		{
			const FVector2D Clamped = ClampFocusToArena(Player, Extent, Footprint);
			const FVector2D Offset = Player - Clamped;
			const bool bInside = Offset.X >= Footprint.MinOffset.X && Offset.X <= Footprint.MaxOffset.X
				&& Offset.Y >= Footprint.MinOffset.Y && Offset.Y <= Footprint.MaxOffset.Y;
			const double LeftOverhang = FMath::Max(0.0, -Extent.X * 0.5 - (Clamped.X + Footprint.MinOffset.X));
			const double RightOverhang = FMath::Max(0.0, Clamped.X + Footprint.MaxOffset.X - Extent.X * 0.5);
			const double BottomOverhang = FMath::Max(0.0, -Extent.Y * 0.5 - (Clamped.Y + Footprint.MinOffset.Y));
			const double TopOverhang = FMath::Max(0.0, Clamped.Y + Footprint.MaxOffset.Y - Extent.Y * 0.5);
			TestTrue(*FString::Printf(TEXT("%s player at (%.0f,%.0f) stays fully in frame"), *Label, Player.X, Player.Y), bInside);
			TestTrue(*FString::Printf(TEXT("%s player at (%.0f,%.0f) limits arena overhang"), *Label, Player.X, Player.Y),
				LeftOverhang <= OverhangX + 0.001 && RightOverhang <= OverhangX + 0.001
				&& BottomOverhang <= OverhangY + 0.001 && TopOverhang <= OverhangY + 0.001);
		}
	}

	// FocusZ=42 must shift the camera ground offset by exactly FocusZ along the
	// view's horizontal axis while corner rays still drop from world Z=Height.
	const FVector Forward = View.Vector();
	const double Down = -Forward.Z;
	const FVector2D ExpectedFocusShift = FVector2D(Forward.X, Forward.Y) * ReferenceFocusZ / Down;
	const FFootprint2D AtZero = GroundFootprintOffset(ReferenceHeight, 0.0, ReferenceAspect, View);
	const FFootprint2D AtFocus = GroundFootprintOffset(ReferenceHeight, ReferenceFocusZ, ReferenceAspect, View);
	TestTrue(TEXT("footprint accounts for FocusZ=42 in both axes"),
		AtFocus.MinOffset.Equals(AtZero.MinOffset + ExpectedFocusShift, 0.001)
		&& AtFocus.MaxOffset.Equals(AtZero.MaxOffset + ExpectedFocusShift, 0.001));
	TestTrue(TEXT("focus shift with FocusZ=42 is non-trivial"),
		ExpectedFocusShift.Size() > 20.0);
	TestTrue(TEXT("compatibility proof constants stay valid"),
		ThirdPersonBlockedHeight > ThirdPersonHeight * 2.0 && TopDownMinHeight >= 900.0);
	return true;
}
#endif
