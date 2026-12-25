#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2AudioPalette.h"
#include "WS2AudioMix.h"
#include "WS2CombatFeel.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2Hud.h"
#include "WS2ImpactAudio.h"
#include "WS2RunState.h"
#include "WS2WeaponFusion.h"
#include "WS2WeaponVisualProfile.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WeaponHitFeedbackStylesTest, "WS2.Combat.Feedback.WeaponStyles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WeaponHitFeedbackStylesTest::RunTest(const FString& Parameters)
{
	using namespace WS2Audio;
	using Detail::WeaponContactCue;
	using Detail::IsStyledHitCue;

	TArray<ESfx> Cues;
	TArray<FLinearColor> Colors;
	TArray<int32> Patterns;
	for (int32 RawStyle = 0; RawStyle < static_cast<int32>(EWS2WeaponStyle::Count); ++RawStyle)
	{
		const EWS2WeaponStyle Style = static_cast<EWS2WeaponStyle>(RawStyle);
		const ESfx Cue = WeaponContactCue(Style);
		TestFalse(TEXT("each weapon style owns a distinct hit sound"), Cues.Contains(Cue));
		Cues.Add(Cue);
		if (RawStyle != 0)
		{
			TestTrue(TEXT("styled hit cues keep their own clip but share the hit cadence"),
				Detail::IsStyledHitCue(Cue) && Detail::HitCadenceCue(Cue) == ESfx::Hit);
		}

		const FLinearColor Color = WS2WeaponVisual::HitFeedbackColor(Style);
		const FLinearColor Hsv = Color.LinearRGBToHSV();
		TestTrue(TEXT("hit marker color is saturated, bright and opaque"),
			Hsv.G >= 0.79f && Hsv.B >= 0.71f && FMath::IsNearlyEqual(Color.A, 1.f));
		TestFalse(TEXT("each weapon style owns a distinct hit marker color"), Colors.Contains(Color));
		Colors.Add(Color);

		const int32 Pattern = AWS2Crowd::HitFeedbackPattern(Style);
		TestEqual(TEXT("weapon style maps to its own impact bar pattern"), Pattern, RawStyle);
		Patterns.Add(Pattern);

		const float Pulse = AWS2Crowd::HitFeedbackPulseScale(Style, false);
		TestTrue(TEXT("normal hit reaction pulses the enemy body"), Pulse > 0.f && Pulse < 0.28f);
		TestTrue(TEXT("critical hits keep the strong fixed pulse"),
			FMath::IsNearlyEqual(AWS2Crowd::HitFeedbackPulseScale(Style, true), 0.28f));
	}
	TestEqual(TEXT("all fifteen weapon styles have separate hit cues"), Cues.Num(), 15);
	TestEqual(TEXT("all fifteen weapon styles have separate hit colors"), Colors.Num(), 15);
	TestTrue(TEXT("heavy slug reaction exceeds the light water reaction"),
		AWS2Crowd::HitFeedbackPulseScale(EWS2WeaponStyle::Slug, false)
			> AWS2Crowd::HitFeedbackPulseScale(EWS2WeaponStyle::Water, false));
	TestTrue(TEXT("generic explosion pattern exists for unprofiled hits"),
		AWS2Crowd::HitFeedbackPattern(EWS2WeaponStyle::Count) == 0);
	TestEqual(TEXT("generic fallback still maps to the shared hit cadence"),
		Detail::HitCadenceCue(WeaponContactCue(EWS2WeaponStyle::Count)), ESfx::Hit);

	if (TestTrue(TEXT("game weapon data is available"), WS2::FDatabase::Get().EnsureLoaded()))
	{
		TArray<FLinearColor> WeaponColors;
		for (const WS2::FWeaponDef& Weapon : WS2::FDatabase::Get().Weapons)
		{
			const int32 PaletteKey = WS2WeaponVisual::PaletteIndex(Weapon.Id);
			TestTrue(*FString::Printf(TEXT("%s has a stable palette key"), *Weapon.Id), PaletteKey > 0);
			const FString Element = Weapon.Tiers.Num() > 0 ? Weapon.Tiers[0].Element : FString();
			const EWS2WeaponStyle WeaponStyle = WS2WeaponVisual::StyleFor(Weapon.Id, Weapon.Kind, Element);
			const FLinearColor WeaponColor = WS2WeaponVisual::HitFeedbackColor(WeaponStyle, PaletteKey);
			const FLinearColor Hsv = WeaponColor.LinearRGBToHSV();
			TestTrue(*FString::Printf(TEXT("%s keeps a saturated bright marker colour"), *Weapon.Id),
				Hsv.G >= 0.79f && Hsv.B >= 0.71f && FMath::IsNearlyEqual(WeaponColor.A, 1.f));
			TestFalse(*FString::Printf(TEXT("%s owns a distinct hit marker colour"), *Weapon.Id),
				WeaponColors.Contains(WeaponColor));
			WeaponColors.Add(WeaponColor);
			const float StylePulse = AWS2Crowd::HitFeedbackPulseScale(WeaponStyle, false);
			const float WeaponPulse = AWS2Crowd::HitFeedbackPulseScale(WeaponStyle, false, PaletteKey);
			TestTrue(*FString::Printf(TEXT("%s keeps a readable reaction pulse"), *Weapon.Id),
				WeaponPulse > 0.f && WeaponPulse < 0.28f && !FMath::IsNearlyEqual(WeaponPulse, StylePulse));
		}
		TestEqual(TEXT("every weapon in the database has its own hit colour"),
			WeaponColors.Num(), WS2::FDatabase::Get().Weapons.Num());
		TestEqual(TEXT("weapon variant colours cover all 48 weapons"), WeaponColors.Num(), 48);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2DamageNumberBudgetTest, "WS2.Combat.DamageNumbers.Budget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2DamageNumberBudgetTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("the crowd keeps a hard cap on live damage numbers"), AWS2Crowd::MaxDamageNumberCount, 48);
	TestEqual(TEXT("the HUD paints only the newest damage numbers"), WS2HudStyle::DamageNumberDrawLimit(), 28);
	TestTrue(TEXT("the HUD limit is below the crowd cap"),
		WS2HudStyle::DamageNumberDrawLimit() < AWS2Crowd::MaxDamageNumberCount);

	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (TestNotNull(TEXT("damage number test world"), World))
	{
		AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
		if (TestNotNull(TEXT("damage number crowd"), Crowd))
		{
			for (int32 Index = 0; Index < 60; ++Index)
			{
				Crowd->MulticastDamageNumber_Implementation(
					FVector(100.0 + Index * 200.0, 100.0, 0.0), 5.f, false, 10.f);
			}
			TestEqual(TEXT("live damage numbers stop at the crowd cap"), Crowd->GetDamageNumbers().Num(), 48);
			const float Newest = Crowd->GetDamageNumbers().Last().Amount;
			Crowd->MulticastDamageNumber_Implementation(
				FVector(100.0 + 59 * 200.0, 100.0, 0.0), 7.f, false, 10.f);
			TestEqual(TEXT("rapid hits in the same spot do not exceed the cap"), Crowd->GetDamageNumbers().Num(), 48);
			TestEqual(TEXT("rapid hits in the same spot bundle into one growing number"),
				Crowd->GetDamageNumbers().Last().Amount, Newest + 7.f);
		}
		World->DestroyWorld(false);
	}
	FWS2ShopOffer First;
	First.Id = TEXT("ranged");
	First.PriorPicks = 0;
	FWS2ShopOffer Second = First;
	Second.PriorPicks = 3;
	TestFalse(TEXT("offer equality notices the prior pick count used for card grading"), First == Second);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LevelOfferGuideTest, "WS2.UI.Shop.LevelOfferGuide",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LevelOfferGuideTest::RunTest(const FString& Parameters)
{
	using namespace WS2HudStyle;
	TestTrue(TEXT("game weapon data is available"), WS2::FDatabase::Get().EnsureLoaded());
	TArray<FWS2ShopWeaponSlot> Slots;
	FWS2ShopWeaponSlot Primary;
	Primary.WeaponId = TEXT("giftblick");
	Primary.Tier = 0;
	Slots.Add(Primary);

	const FLevelOfferGuide Ranged = EvaluateLevelOffer(TEXT("ranged"), 0, {}, Slots);
	TestFalse(TEXT("a ranged stat strengthens a ranged weapon"), Ranged.bWeak);
	TestTrue(TEXT("strong card names the weapon it strengthens"), Ranged.Tag.StartsWith(TEXT("ST\u00c4RKT ")));
	TestTrue(TEXT("strong card names the primary weapon"), Ranged.Tag.Contains(TEXT("GIFTBLICK")));

	const FLevelOfferGuide Melee = EvaluateLevelOffer(TEXT("melee"), 0, {}, Slots);
	TestTrue(TEXT("a melee stat on a ranged build is clearly weak"), Melee.bWeak);
	TestTrue(TEXT("weak card says it brings little now"), Melee.Tag.StartsWith(TEXT("BRINGT JETZT WENIG")));

	const FLevelOfferGuide Repeat = EvaluateLevelOffer(TEXT("ranged"), 3, {}, Slots);
	TestTrue(TEXT("a stat picked three times is downgraded"), Repeat.bWeak);
	TestTrue(TEXT("repeat downgrade explains itself"), Repeat.Tag.Contains(TEXT("oft gew\u00e4hlt")));

	const FLevelOfferGuide Defense = EvaluateLevelOffer(TEXT("armor"), 0, {}, Slots);
	TestFalse(TEXT("defense rounds out any build"), Defense.bWeak);
	TestEqual(TEXT("defense card explains its role"), Defense.Tag, FString(TEXT("SICHERT DEINEN BUILD")));

	FWS2FusionRecipeView Near;
	Near.Id = TEXT("dampfstoss");
	Near.Name = TEXT("Dampfstoss");
	Near.BaseId = TEXT("giftblick");
	Near.bHasBase = true;
	Near.bNearlyReady = true;
	Near.Progress = 1;
	Near.Total = 2;
	TArray<FWS2FusionRecipeView> Recipes = { Near };
	const FLevelOfferGuide WithFusion = EvaluateLevelOffer(TEXT("ranged"), 0, Recipes, Slots);
	TestFalse(TEXT("fusion near keeps a card strong"), WithFusion.bWeak);
	TestTrue(TEXT("strong card points to the fusion in reach"),
		WithFusion.Tag.Contains(TEXT("FUSION NAH: DAMPFSTOSS")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2FusionPreviewStatesTest, "WS2.Mutator.WeaponFusion.PreviewStates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2FusionPreviewStatesTest::RunTest(const FString& Parameters)
{
	using namespace WS2WeaponFusion;
	TestTrue(TEXT("game weapon data is available"), WS2::FDatabase::Get().EnsureLoaded());
	const auto FindView = [](const TArray<FWS2FusionRecipeView>& Views, const TCHAR* Id) -> const FWS2FusionRecipeView*
	{
		return Views.FindByPredicate([Id](const FWS2FusionRecipeView& View) { return View.Id == Id; });
	};

	TArray<FSlot> Empty;
	const TArray<FWS2FusionRecipeView> NoBase = DescribeRecipes(Empty);
	for (const FWS2FusionRecipeView& View : NoBase)
	{
		TestFalse(TEXT("without the base no recipe is nearly ready"), View.bHasBase || View.bNearlyReady);
	}

	TArray<FSlot> DartOnly;
	FSlot& Dart = DartOnly.AddDefaulted_GetRef();
	Dart.Base.Id = TEXT("dart");
	Dart.Base.Tier = 0;
	const TArray<FWS2FusionRecipeView> DartViews = DescribeRecipes(DartOnly);
	const FWS2FusionRecipeView* Glut = FindView(DartViews, TEXT("dart_glut"));
	const FWS2FusionRecipeView* Thermo = FindView(DartViews, TEXT("dart_thermoschock"));
	TestTrue(TEXT("owned dart is the base of its recipes"), Glut && Thermo && Glut->bHasBase && Thermo->bHasBase);
	if (Glut && Thermo)
	{
		TestTrue(TEXT("single partner recipe is one pick away"), Glut->bNearlyReady && !Glut->bReady && !Glut->bActive);
		TestEqual(TEXT("nearly ready status names the state"), Glut->Status, FString(TEXT("GLEICH SO WEIT")));
		TestFalse(TEXT("missing partner remains visible"), Glut->Missing.IsEmpty());
		TestEqual(TEXT("two partner recipe still needs both picks"), Thermo->Progress, 0);
		TestFalse(TEXT("two missing partners are not nearly ready"), Thermo->bNearlyReady);
		TestEqual(TEXT("open recipe reads as collecting"), Thermo->Status, FString(TEXT("SAMMELN")));
	}

	TArray<FSlot> DartAndFlamer;
	DartAndFlamer.Add(Dart);
	FSlot& Flamer = DartAndFlamer.AddDefaulted_GetRef();
	Flamer.Base.Id = TEXT("flamer");
	Flamer.Base.Tier = 0;
	const TArray<FWS2FusionRecipeView> ReadyViews = DescribeRecipes(DartAndFlamer);
	const FWS2FusionRecipeView* ReadyGlut = FindView(ReadyViews, TEXT("dart_glut"));
	const FWS2FusionRecipeView* NearThermo = FindView(ReadyViews, TEXT("dart_thermoschock"));
	if (TestTrue(TEXT("dart and flamer views resolve"), ReadyGlut && NearThermo))
	{
		TestTrue(TEXT("complete partner turns the recipe ready"), ReadyGlut->bReady && !ReadyGlut->bNearlyReady);
		TestEqual(TEXT("ready recipe names its status"), ReadyGlut->Status, FString(TEXT("BEREIT")));
		TestTrue(TEXT("two partner recipe with one partner owned is one pick away"),
			NearThermo->bHasBase && NearThermo->bNearlyReady && !NearThermo->bReady);
		TestEqual(TEXT("nearly ready thermo shows progress"), NearThermo->Progress, 1);
		TestEqual(TEXT("nearly ready thermo shows target total"), NearThermo->Total, 2);
		TestEqual(TEXT("nearly ready thermo names its status"), NearThermo->Status, FString(TEXT("GLEICH SO WEIT")));
		TestEqual(TEXT("exactly one partner is missing"), NearThermo->Missing, FString(TEXT("Frostkanone")));
	}

	TArray<FSlot> FusedDart;
	FSlot& Active = FusedDart.AddDefaulted_GetRef();
	Active.Base.Id = TEXT("dart");
	Active.Base.Tier = 0;
	FWS2FusionIngredient Donor;
	Donor.Id = TEXT("flamer");
	Donor.Tier = 0;
	Active.Donors.Add(Donor);
	const TArray<FWS2FusionRecipeView> ActiveViews = DescribeRecipes(FusedDart);
	const FWS2FusionRecipeView* ActiveGlut = FindView(ActiveViews, TEXT("dart_glut"));
	if (TestNotNull(TEXT("fused dart still resolves its recipe"), ActiveGlut))
	{
		TestTrue(TEXT("fused donors mark the recipe active"), ActiveGlut->bActive && ActiveGlut->bReady);
		TestEqual(TEXT("active recipe names its status"), ActiveGlut->Status, FString(TEXT("AKTIV")));
		TestFalse(TEXT("an active recipe is no longer just nearly ready"), ActiveGlut->bNearlyReady);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2MobileFusionLineTest, "WS2.UI.Shop.MobileFusionLine",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2MobileFusionLineTest::RunTest(const FString& Parameters)
{
	using namespace WS2WeaponFusion;
	TestTrue(TEXT("game weapon data is available"), WS2::FDatabase::Get().EnsureLoaded());
	const auto FindView = [](const TArray<FWS2FusionRecipeView>& Views, const TCHAR* Id) -> const FWS2FusionRecipeView*
	{
		return Views.FindByPredicate([Id](const FWS2FusionRecipeView& View) { return View.Id == Id; });
	};

	TArray<FSlot> DartOnly;
	FSlot& Dart = DartOnly.AddDefaulted_GetRef();
	Dart.Base.Id = TEXT("dart");
	Dart.Base.Tier = 0;
	const TArray<FWS2FusionRecipeView> CollectingViews = DescribeRecipes(DartOnly);
	const FWS2FusionRecipeView* Thermo = FindView(CollectingViews, TEXT("dart_thermoschock"));
	if (TestNotNull(TEXT("normal collecting Thermoschock recipe resolves"), Thermo))
	{
		TestEqual(TEXT("producer marks the normal recipe as SAMMELN"), Thermo->Status, FString(TEXT("SAMMELN")));
		TestFalse(TEXT("normal collecting recipe is not nearly ready"), Thermo->bNearlyReady);
		const FString Line = WS2HudStyle::MobileFusionRecipeLine(*Thermo);
		TestTrue(TEXT("collecting mobile line keeps recipe name, status and progress"),
			Line.Contains(TEXT("REZEPT · Thermoschock-Darts · SAMMELN 0/2")));
		TestTrue(TEXT("collecting mobile line names every missing partner"),
			Line.Contains(TEXT("Fehlt: Feuerwehrflammer, Frostkanone")));
		TestFalse(TEXT("collecting mobile line uses only the collecting wording"),
			Line.Contains(TEXT("Fehlt nur noch: ")));
		TestTrue(TEXT("collecting mobile line stays shorter than the proven old formula line"),
			Line.Len() <= 88);
	}

	TArray<FSlot> DartAndFlamer = DartOnly;
	FSlot& Flamer = DartAndFlamer.AddDefaulted_GetRef();
	Flamer.Base.Id = TEXT("flamer");
	Flamer.Base.Tier = 0;
	const TArray<FWS2FusionRecipeView> NearViews = DescribeRecipes(DartAndFlamer);
	const FWS2FusionRecipeView* NearThermo = FindView(NearViews, TEXT("dart_thermoschock"));
	if (TestNotNull(TEXT("nearly ready Thermoschock recipe resolves"), NearThermo))
	{
		TestTrue(TEXT("producer marks one missing partner as nearly ready"),
			NearThermo->bNearlyReady && !NearThermo->bReady);
		const FString Line = WS2HudStyle::MobileFusionRecipeLine(*NearThermo);
		TestTrue(TEXT("nearly ready mobile line keeps status and progress"),
			Line.Contains(TEXT("GLEICH SO WEIT 1/2")));
		TestTrue(TEXT("nearly ready mobile line names the last missing partner"),
			Line.Contains(TEXT("Fehlt nur noch: Frostkanone")));
		TestFalse(TEXT("nearly ready line uses only the nearly wording"),
			Line.Contains(TEXT(" · Fehlt: ")));
		TestTrue(TEXT("nearly ready mobile line stays inside the phone row budget"), Line.Len() <= 88);
	}
	const FWS2FusionRecipeView* ReadyGlut = FindView(NearViews, TEXT("dart_glut"));
	if (TestNotNull(TEXT("ready fusion recipe resolves"), ReadyGlut))
	{
		TestTrue(TEXT("producer marks the complete recipe ready"), ReadyGlut->bReady);
		const FString Line = WS2HudStyle::MobileFusionRecipeLine(*ReadyGlut);
		TestTrue(TEXT("ready mobile line shows the target formula"), Line.Contains(ReadyGlut->Formula));
		TestFalse(TEXT("ready mobile line does not ask for a missing partner"),
			Line.Contains(TEXT("Fehlt")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CombatReadabilityMarkersTest, "WS2.Visual.CombatReadability.Markers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CombatReadabilityMarkersTest::RunTest(const FString& Parameters)
{
	using namespace WS2CombatReadability;
	const EMarker Markers[] = { EMarker::EliteAura, EMarker::EnemyAttack, EMarker::BossAttack };
	const EMarker References[] = {
		EMarker::Floor, EMarker::HazardPoison, EMarker::HazardSpeed,
		EMarker::Projectile, EMarker::ProjectileFriendly, EMarker::StatusStun, EMarker::StatusBresche
	};
	const auto RgbDistance = [](const FLinearColor& A, const FLinearColor& B)
	{
		return FMath::Sqrt(FMath::Square(A.R - B.R) + FMath::Square(A.G - B.G) + FMath::Square(A.B - B.B));
	};
	const auto Luma = [](const FLinearColor& C) { return 0.2126f * C.R + 0.7152f * C.G + 0.0722f * C.B; };
	const float FloorLuma = Luma(MarkerStyle(EMarker::Floor).Color);

	TArray<WS2CombatReadability::EMotion> Motions;
	TArray<WS2CombatReadability::EContour> Contours;
	TArray<FLinearColor> MarkerColors;
	for (const EMarker Marker : Markers)
	{
		const FCombatMarkerStyle& Style = MarkerStyle(Marker);
		TestTrue(TEXT("marker colour is bright enough against the floor"),
			RgbDistance(Style.Color, MarkerStyle(EMarker::Floor).Color) >= 0.40f
			&& Luma(Style.Color) - FloorLuma >= 0.20f);
		TestTrue(TEXT("marker has a dark contour for phone readability"),
			Style.Outline.R < 0.12f && Style.Outline.G < 0.12f && Style.Outline.B < 0.12f);
		for (const EMarker Reference : References)
		{
			const FCombatMarkerStyle& Ref = MarkerStyle(Reference);
			TestTrue(*FString::Printf(TEXT("marker %d separates from reference %d"), static_cast<int32>(Marker), static_cast<int32>(Reference)),
				RgbDistance(Style.Color, Ref.Color) >= 0.30f && RgbDistance(Style.AlertColor, Ref.Color) >= 0.30f);
		}
		for (const FLinearColor& Other : MarkerColors)
		{
			TestTrue(TEXT("elite, enemy and boss markers never share a colour"),
				RgbDistance(Style.Color, Other) >= 0.30f);
		}
		MarkerColors.Add(Style.Color);
		TestTrue(TEXT("marker owns a non-static motion rule"), Style.Motion != WS2CombatReadability::EMotion::Static);
		TestTrue(TEXT("marker owns a non-flat contour rule"), Style.Contour != EContour::Flat);
		TestFalse(TEXT("elite, enemy and boss motions are distinct"), Motions.Contains(Style.Motion));
		TestFalse(TEXT("elite, enemy and boss contours are distinct"), Contours.Contains(Style.Contour));
		Motions.Add(Style.Motion);
		Contours.Add(Style.Contour);
		TestEqual(TEXT("marker stays at full intensity without ReduceFlash"), IntensityScale(Marker, false), 1.f);
		const float Reduced = IntensityScale(Marker, true);
		TestTrue(TEXT("ReduceFlash lowers marker pulse/glow but keeps it visible"),
			Reduced > 0.30f && Reduced < 1.f);
	}
	TestEqual(TEXT("elite aura rotates and pulses"), MarkerStyle(EMarker::EliteAura).Motion, WS2CombatReadability::EMotion::RotatePulse);
	TestEqual(TEXT("elite aura uses a double outline with nodes"), MarkerStyle(EMarker::EliteAura).Contour, EContour::DoubleOutlineNodes);
	TestEqual(TEXT("enemy attacks sweep with a wide dark outline"), MarkerStyle(EMarker::EnemyAttack).Motion, WS2CombatReadability::EMotion::SweepProgress);
	TestEqual(TEXT("enemy attack contour is a wide dark outline"), MarkerStyle(EMarker::EnemyAttack).Contour, EContour::WideDarkOutline);
	TestEqual(TEXT("boss warnings pulse as dashes"), MarkerStyle(EMarker::BossAttack).Motion, WS2CombatReadability::EMotion::DashedPulse);
	TestEqual(TEXT("boss warning contour is a dark dashed outline"), MarkerStyle(EMarker::BossAttack).Contour, EContour::DashedDarkOutline);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WeaponSignatureTest, "WS2.Combat.Feedback.WeaponSignatures",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WeaponSignatureTest::RunTest(const FString& Parameters)
{
	using namespace WS2Audio;
	using Detail::WeaponContactCue;
	using Detail::WeaponHitCue;
	using Detail::LegacyPlaybackCue;
	using Detail::HitCadenceCue;
	using Detail::IsWeaponHitCue;
	using Detail::IsStyledHitCue;

	TestTrue(TEXT("game weapon data is available"), WS2::FDatabase::Get().EnsureLoaded());
	const TArray<WS2::FWeaponDef>& Weapons = WS2::FDatabase::Get().Weapons;
	TestEqual(TEXT("weapons.json provides all 48 weapons"), Weapons.Num(), 48);

	TArray<FString> Signatures;
	TArray<ESfx> WeaponCues;
	TArray<FString> TraceNames;
	TArray<FLinearColor> WeaponColors;
	TArray<int32> GeometryAll;
	TArray<TArray<int16>> Clips;
	for (int32 Index = 0; Index < Weapons.Num(); ++Index)
	{
		const WS2::FWeaponDef& Weapon = Weapons[Index];
		const int32 PaletteKey = WS2WeaponVisual::PaletteIndex(Weapon.Id);
		TestEqual(*FString::Printf(TEXT("%s keeps its weapons.json palette key"), *Weapon.Id), PaletteKey, Index + 1);
		const FString Element = Weapon.Tiers.Num() > 0 ? Weapon.Tiers[0].Element : FString();
		const EWS2WeaponStyle Style = WS2WeaponVisual::StyleFor(Weapon.Id, Weapon.Kind, Element);
		const ESfx Cue = WeaponContactCue(Style, EWS2ProjectileSilhouette::Family, PaletteKey);
		TestEqual(*FString::Printf(TEXT("%s maps to its dedicated weapon hit cue"), *Weapon.Id), Cue, WeaponHitCue(PaletteKey));
		TestTrue(*FString::Printf(TEXT("%s uses a dedicated weapon hit cue, not the shared hit"), *Weapon.Id),
			IsWeaponHitCue(Cue) && IsStyledHitCue(Cue) && Cue != ESfx::Hit);
		TestEqual(*FString::Printf(TEXT("%s legacy playback keeps its weapon cue"), *Weapon.Id), LegacyPlaybackCue(Cue), Cue);
		TestEqual(*FString::Printf(TEXT("%s weapon cue shares only the playback cadence"), *Weapon.Id), HitCadenceCue(Cue), ESfx::Hit);

		TArray<int16> Clip;
		Palette::Generate(Cue, 0, Clip);
		TestTrue(*FString::Printf(TEXT("%s has a short audible contact clip"), *Weapon.Id),
			!Clip.IsEmpty() && Clip.Num() <= FMath::RoundToInt(0.112f * Palette::SampleRate));
		TestFalse(*FString::Printf(TEXT("%s cannot reuse another weapon's contact clip"), *Weapon.Id), Clips.Contains(Clip));
		Clips.Add(MoveTemp(Clip));

		const FLinearColor Color = WS2WeaponVisual::HitFeedbackColor(Style, PaletteKey);
		TestFalse(*FString::Printf(TEXT("%s marker colour is unique"), *Weapon.Id), WeaponColors.Contains(Color));
		const float Pulse = AWS2Crowd::HitFeedbackPulseScale(Style, false, PaletteKey);
		const float CritPulse = AWS2Crowd::HitFeedbackPulseScale(Style, true, PaletteKey);
		const int32 Geometry = AWS2Crowd::HitFeedbackGeometryVariant(PaletteKey);
		TestTrue(*FString::Printf(TEXT("%s keeps a valid pulse and crit pulse"), *Weapon.Id),
			Pulse > 0.f && Pulse < 0.28f && FMath::IsNearlyEqual(CritPulse, 0.28f));
		TestTrue(*FString::Printf(TEXT("%s owns a per-weapon geometry variant"), *Weapon.Id), Geometry > 0);
		TestFalse(*FString::Printf(TEXT("%s geometry variant is unique"), *Weapon.Id), GeometryAll.Contains(Geometry));
		GeometryAll.Add(Geometry);

		const FString TraceName(Detail::CueName(Cue));
		TestTrue(*FString::Printf(TEXT("%s has a dedicated trace name"), *Weapon.Id),
			!TraceName.IsEmpty() && TraceName != TEXT("unknown"));
		TestFalse(*FString::Printf(TEXT("%s trace name is unique"), *Weapon.Id), TraceNames.Contains(TraceName));
		TraceNames.Add(TraceName);
		const FString Signature = FString::Printf(TEXT("%d|%.6f,%.6f,%.6f,%.6f|%.6f|%d"),
			static_cast<int32>(Cue), Color.R, Color.G, Color.B, Color.A, Pulse, Geometry);
		TestFalse(*FString::Printf(TEXT("%s has a unique cue/colour/pulse/geometry signature"), *Weapon.Id),
			Signatures.Contains(Signature));
		Signatures.Add(Signature);
		TestFalse(*FString::Printf(TEXT("%s cue is unique"), *Weapon.Id), WeaponCues.Contains(Cue));
		WeaponCues.Add(Cue);
		WeaponColors.Add(Color);
	}
	TestEqual(TEXT("all 48 signature tuples are unique"), Signatures.Num(), 48);
	TestEqual(TEXT("all 48 weapon cues are unique"), WeaponCues.Num(), 48);
	TestEqual(TEXT("all 48 weapon colours are unique"), WeaponColors.Num(), 48);
	TestEqual(TEXT("all 48 weapon geometry variants are unique"), GeometryAll.Num(), 48);
	TestEqual(TEXT("legacy blocked hits still collapse to the plain hit"), LegacyPlaybackCue(ESfx::HitBlocked), ESfx::Hit);
	TestEqual(TEXT("legacy critical hits still collapse to the plain hit"), LegacyPlaybackCue(ESfx::HitCritical), ESfx::Hit);
	TestEqual(TEXT("legacy plain hit stays the plain hit"), LegacyPlaybackCue(ESfx::Hit), ESfx::Hit);
	return true;
}
#endif
