#if WITH_DEV_AUTOMATION_TESTS
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "WS2ImpactMotionSettings.h"
#include "WS2InterfaceStyle.h"
#include "WS2StatusGlyphs.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2StatusGlyphShapesTest, "WS2.Combat.StatusGlyphs.Shapes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2StatusGlyphShapesTest::RunTest(const FString& Parameters)
{
	using namespace WS2StatusGlyphs;
	const int32 ExpectedBars[StatusCount] = { 3, 3, 4, 2, 2, 3 };
	TSet<FString> GlyphSignatures;
	TSet<FString> SeenLabels;
	bool bGeometryValid = true;
	bool bFixedGeometry = true;
	for (int32 Index = 0; Index < StatusCount; ++Index)
	{
		const EStatus Status = static_cast<EStatus>(Index);
		const TArray<FBar> Bars = Build(Status);
		const TArray<FBar> Again = Build(Status);
		TestEqual(*FString::Printf(TEXT("%s has the expected bar count"), Label(Status)), Bars.Num(), ExpectedBars[Index]);
		GlyphSignatures.Add(FString(ShapeSignature(Status)));
		SeenLabels.Add(FString(Label(Status)));
		for (int32 BarIndex = 0; BarIndex < Bars.Num(); ++BarIndex)
		{
			const FBar& Bar = Bars[BarIndex];
			bGeometryValid &= FMath::Abs(Bar.A.X) <= 1.05 && FMath::Abs(Bar.A.Y) <= 1.05
				&& FMath::Abs(Bar.B.X) <= 1.05 && FMath::Abs(Bar.B.Y) <= 1.05;
			const double Length = (Bar.B - Bar.A).Size();
			if (Status == EStatus::Poison)
			{
				bGeometryValid &= Length > 0.05 && Length < 0.5;
			}
			else
			{
				bGeometryValid &= Length > 0.5;
			}
			if (Again.IsValidIndex(BarIndex))
			{
				bFixedGeometry &= Bar.A.Equals(Again[BarIndex].A, 1e-9) && Bar.B.Equals(Again[BarIndex].B, 1e-9);
			}
		}
	}
	TestEqual(TEXT("all six status silhouettes have distinct signatures"), GlyphSignatures.Num(), StatusCount);
	TestEqual(TEXT("all six status symbols have distinct labels"), SeenLabels.Num(), StatusCount);
	TestTrue(TEXT("glyph geometry stays inside the normalised square"), bGeometryValid);
	TestTrue(TEXT("glyph geometry is deterministic and time-independent"), bFixedGeometry);
	TestEqual(TEXT("poison uses three square pips"), FString(ShapeSignature(EStatus::Poison)), FString(TEXT("pips:3")));
	TestEqual(TEXT("burn uses a triangle"), FString(ShapeSignature(EStatus::Burn)), FString(TEXT("triangle:3")));
	TestEqual(TEXT("slow uses a square"), FString(ShapeSignature(EStatus::Slow)), FString(TEXT("square:4")));
	TestEqual(TEXT("mark uses a cross"), FString(ShapeSignature(EStatus::Mark)), FString(TEXT("cross:2")));
	TestEqual(TEXT("stun uses two parallel bars"), FString(ShapeSignature(EStatus::Stun)), FString(TEXT("equals:2")));
	TestEqual(TEXT("brittle uses a cracked wedge"), FString(ShapeSignature(EStatus::Brittle)), FString(TEXT("shard:3")));
	TestEqual(TEXT("brittle label is German"), FString(Label(EStatus::Brittle)), FString(TEXT("Brüchig")));

	// Pressure ring fill: a fixed 12-segment track around the status ring.
	TestEqual(TEXT("pressure ring uses twelve segments"), PressureRingSegments, 12);
	bool bEmptyRing = true;
	for (int32 Segment = 0; Segment < PressureRingSegments; ++Segment)
	{
		bEmptyRing &= FMath::IsNearlyEqual(PressureSegmentCoverage(0.f, Segment), 0.f, 1e-6f);
		bEmptyRing &= FMath::IsNearlyEqual(PressureSegmentCoverage(-1.f, Segment), 0.f, 1e-6f);
		bEmptyRing &= FMath::IsNearlyEqual(PressureSegmentCoverage(1.5f, Segment), 1.f, 1e-6f);
	}
	TestTrue(TEXT("empty pressure lights no segment"), bEmptyRing);
	bool bHalfRing = true;
	for (int32 Segment = 0; Segment < PressureRingSegments; ++Segment)
	{
		const float Expected = Segment < PressureRingSegments / 2 ? 1.f : 0.f;
		bHalfRing &= FMath::IsNearlyEqual(PressureSegmentCoverage(0.5f, Segment), Expected, 1e-6f);
	}
	TestTrue(TEXT("half pressure fills exactly the first six segments"), bHalfRing);
	bool bAlmostFull = true;
	float CoverageSum = 0.f;
	for (int32 Segment = 0; Segment < PressureRingSegments; ++Segment)
	{
		const float Coverage = PressureSegmentCoverage(0.95f, Segment);
		CoverageSum += Coverage;
		const float Expected = Segment < 11 ? 1.f : 0.4f;
		bAlmostFull &= FMath::IsNearlyEqual(Coverage, Expected, 1e-4f);
	}
	TestTrue(TEXT("partial last segment grows with the fill front"), bAlmostFull);
	TestTrue(TEXT("segment coverage sums to the fill fraction"), FMath::IsNearlyEqual(CoverageSum, 0.95f * PressureRingSegments, 1e-3f));
	TestTrue(TEXT("segment coverage is monotonic per segment"),
		PressureSegmentCoverage(0.7f, 8) >= PressureSegmentCoverage(0.6f, 8) && PressureSegmentCoverage(1.f, 0) == 1.f);
	TestTrue(TEXT("invalid pressure segment indices return zero"),
		PressureSegmentCoverage(0.5f, -1) == 0.f && PressureSegmentCoverage(0.5f, PressureRingSegments) == 0.f);

	// Shared ring layout: the pressure lane stays clear of the status ring at every body size.
	const float Radii[] = { 8.f, 10.f, 11.f, 13.f, 19.f, 46.f, 48.f, 50.f, 52.f, 54.f, 56.f, 58.f, 60.f };
	bool bLanesSeparate = true;
	bool bLanesPositive = true;
	bool bLayoutMatchesLegacy = true;
	for (float Radius : Radii)
	{
		const FPressureRingLayout Layout = PressureRingLayout(Radius);
		bLanesPositive &= Layout.PressureRadius > Radius && Layout.PressureThickness > 0.f
			&& Layout.StatusThickness > 0.f && Layout.Gap > 0.f;
		const float PressureOuter = Layout.PressureRadius + Layout.PressureThickness * 0.5f;
		const float StatusInner = Layout.StatusRadius - Layout.StatusThickness * 0.5f;
		bLanesSeparate &= PressureOuter <= StatusInner - Layout.Gap + 1e-3f;
		bLayoutMatchesLegacy &= FMath::IsNearlyEqual(Layout.StatusRadius, FMath::Max(24.f, Radius * 1.9f + 4.f), 1e-3f)
			&& FMath::IsNearlyEqual(Layout.StatusThickness, FMath::Clamp(Radius * 0.20f, 3.4f, 6.5f), 1e-4f);
	}
	TestTrue(TEXT("pressure lane stays clear of the status ring for all body radii"), bLanesSeparate);
	TestTrue(TEXT("pressure ring sits outside the body and keeps the status ring metrics"), bLanesPositive && bLayoutMatchesLegacy);
	TestTrue(TEXT("ring layout handles zero and negative radius"), PressureRingLayout(0.f).PressureRadius > 0.f
		&& PressureRingLayout(-5.f).PressureRadius == PressureRingLayout(0.f).PressureRadius);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ReduceFlashSettingTest, "WS2.Options.ReduceFlash",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ReduceFlashSettingTest::RunTest(const FString& Parameters)
{
	if (!TestNotNull(TEXT("config cache"), GConfig))
	{
		return false;
	}
	struct FScopedFlashFixture
	{
		FString OriginalIni = GGameUserSettingsIni;
		bool bOriginalReduceFlash = WS2InterfaceStyle::ReduceFlashEnabled();
		FString TestIni;
		FScopedFlashFixture()
		{
			TestIni = FConfigCacheIni::NormalizeConfigIniPath(FPaths::CreateTempFilename(
				*FPaths::ProjectSavedDir(), TEXT("WS2ReduceFlash-"), TEXT(".ini")));
			GConfig->Add(TestIni, FConfigFile());
			GGameUserSettingsIni = TestIni;
		}
		~FScopedFlashFixture()
		{
			WS2InterfaceStyle::SetReduceFlashEnabled(bOriginalReduceFlash);
			GGameUserSettingsIni = OriginalIni;
			GConfig->UnloadFile(TestIni);
			IFileManager::Get().Delete(*TestIni, false, true);
		}
	} Fixture;

	WS2InterfaceStyle::SetReduceFlashEnabled(false);
	TestFalse(TEXT("reduce flash starts off"), WS2InterfaceStyle::ReduceFlashEnabled());
	TestTrue(TEXT("normal flash scale is one"), FMath::IsNearlyEqual(WS2InterfaceStyle::FlashScale(), 1.f, 1e-4f));
	TestTrue(TEXT("normal flash alpha is unchanged"), FMath::IsNearlyEqual(WS2InterfaceStyle::FlashAlpha(0.43f), 0.43f, 1e-4f));

	WS2InterfaceStyle::SetReduceFlashEnabled(true);
	TestTrue(TEXT("reduce flash turns on"), WS2InterfaceStyle::ReduceFlashEnabled());
	TestTrue(TEXT("reduced flash scale is one fifth"), FMath::IsNearlyEqual(WS2InterfaceStyle::FlashScale(), 0.2f, 1e-4f));
	TestTrue(TEXT("reduced flash alpha is one fifth"), FMath::IsNearlyEqual(WS2InterfaceStyle::FlashAlpha(0.43f), 0.086f, 1e-4f));
	GConfig->Flush(false, Fixture.TestIni);
	bool bStored = false;
	TestTrue(TEXT("reduce flash is written to the settings file"),
		GConfig->GetBool(TEXT("WS2.Interface"), TEXT("ReduceFlash"), bStored, Fixture.TestIni) && bStored);

	WS2InterfaceStyle::SetReduceFlashEnabled(false);
	TestFalse(TEXT("reduce flash turns off again"), WS2InterfaceStyle::ReduceFlashEnabled());
	TestTrue(TEXT("normal flash scale returns"), FMath::IsNearlyEqual(WS2InterfaceStyle::FlashScale(), 1.f, 1e-4f));
	bStored = true;
	TestTrue(TEXT("disabled reduce flash is written to the settings file"),
		GConfig->GetBool(TEXT("WS2.Interface"), TEXT("ReduceFlash"), bStored, Fixture.TestIni) && !bStored);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CameraEffectScaleTest, "WS2.Options.CameraEffectsScale",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CameraEffectScaleTest::RunTest(const FString& Parameters)
{
	const FString Label = WS2ImpactMotion::Label();
	const float Scale = WS2ImpactMotion::Scale();
	if (Label == TEXT("KAMERAEFFEKTE VOLL"))
	{
		TestTrue(TEXT("full camera effects keep full shake scale"), FMath::IsNearlyEqual(Scale, 1.f, 1e-4f));
	}
	else if (Label == TEXT("KAMERAEFFEKTE REDUZIERT"))
	{
		TestTrue(TEXT("reduced camera effects keep 40 percent shake scale"), FMath::IsNearlyEqual(Scale, 0.4f, 1e-4f));
	}
	else if (Label == TEXT("KAMERAEFFEKTE AUS"))
	{
		TestTrue(TEXT("disabled camera effects remove all shake scale"), FMath::IsNearlyEqual(Scale, 0.f, 1e-4f));
	}
	else
	{
		TestTrue(TEXT("camera effect mode has a known label"), false);
	}
	return true;
}
#endif
