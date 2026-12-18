#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponVisualProfile.h"

/**
 * LaserOrbit arc geometry and sustained-owner behaviour.
 *
 * Geometry (verified by hand, 480 deg/s, 43 deg span, radius 250,
 * point radius 28 -> body tolerance asin(28/250) = 6.43 deg):
 *   t=0       heads 0/180,   arms [-49.43, 6.43] and [130.57, 186.43]
 *   t=0.1     heads 48/228,  arms [-1.43, 54.43] and [178.57, 234.43]
 *   t=0.1875  heads 90/270,  arms [40.57, 96.43] and [220.57, 276.43]
 *   t=0.375   heads 180/0,   arms [130.57, 186.43] and [310.57, 360/6.43]
 *   t=0.625   heads 300/120, arms [250.57, 306.43] and [70.57, 126.43]
 *   t=0.75    heads 360=0/180 (wraparound), same arms as t=0.
 * All cases stay far from the tolerance edges except the explicit 0 deg at
 * t=0.1 case, which documents the body-tolerance hit.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2LaserOrbitDamageTest, "WS2.Combat.LaserOrbit.ArcDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2LaserOrbitDamageTest::RunTest(const FString& Parameters)
{
	using namespace WS2WeaponVisual;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* First = World->SpawnActor<AWS2PlayerPawn>();
	AWS2PlayerPawn* Second = World->SpawnActor<AWS2PlayerPawn>();
	WS2::FDatabase& Database = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Walker = Database.EnsureLoaded() ? Database.FindEnemy(TEXT("walker")) : nullptr;
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd)
		|| !TestNotNull(TEXT("first owner"), First) || !TestNotNull(TEXT("second owner"), Second)
		|| !TestNotNull(TEXT("walker definition"), Walker))
	{
		World->DestroyWorld(false);
		return false;
	}

	Crowd->Init(Arena, First, nullptr);
	Crowd->AddPlayer(Second);
	const float Radius = 250.f;
	const auto At = [](double Degrees, double RingRadius = 250.0)
	{
		const double Radians = FMath::DegreesToRadians(Degrees);
		return FVector2D(RingRadius * FMath::Cos(Radians), RingRadius * FMath::Sin(Radians));
	};
	const double PointR = 28.0;
	const double Tol = FMath::RadiansToDegrees(FMath::Asin(PointR / Radius));

	// ---- Geometry: several phases, wraparound, unambiguous in/out ----
	struct FCase { double T; double Angle; bool bInside; const TCHAR* Label; };
	const FCase Cases[] = {
		{0.0, 0.0, true, TEXT("t0 head 0")},
		{0.0, -20.0, true, TEXT("t0 inside first span")},
		{0.0, 180.0, true, TEXT("t0 head 180")},
		{0.0, 160.0, true, TEXT("t0 inside second span")},
		{0.0, -60.0, false, TEXT("t0 past first span tail")},
		{0.0, 90.0, false, TEXT("t0 between arms")},
		{0.0, -90.0, false, TEXT("t0 after second arm")},
		{0.0, 10.0, false, TEXT("t0 just past head beyond tolerance")},
		{0.1, 48.0, true, TEXT("t0.1 head 48")},
		{0.1, 26.0, true, TEXT("t0.1 middle of first span")},
		{0.1, 0.0, true, TEXT("t0.1 zero inside by body tolerance")},
		{0.1, 90.0, false, TEXT("t0.1 ninety outside")},
		{0.1, 208.0, true, TEXT("t0.1 inside second span")},
		{0.1, 270.0, false, TEXT("t0.1 after second span")},
		{0.1875, 90.0, true, TEXT("t0.1875 head 90")},
		{0.1875, 60.0, true, TEXT("t0.1875 inside first span")},
		{0.1875, 270.0, true, TEXT("t0.1875 head 270")},
		{0.1875, 240.0, true, TEXT("t0.1875 inside second span")},
		{0.1875, 30.0, false, TEXT("t0.1875 before first span")},
		{0.1875, 0.0, false, TEXT("t0.1875 zero outside")},
		{0.375, 180.0, true, TEXT("t0.375 head 180")},
		{0.375, 150.0, true, TEXT("t0.375 inside first span")},
		{0.375, 0.0, true, TEXT("t0.375 head zero (second arm)")},
		{0.375, 330.0, true, TEXT("t0.375 inside wrapped second span")},
		{0.375, 90.0, false, TEXT("t0.375 between arms")},
		{0.625, 300.0, true, TEXT("t0.625 head 300")},
		{0.625, 280.0, true, TEXT("t0.625 inside first span")},
		{0.625, 120.0, true, TEXT("t0.625 head 120")},
		{0.625, 100.0, true, TEXT("t0.625 inside second span")},
		{0.625, 180.0, false, TEXT("t0.625 between arms")},
		{0.625, 0.0, false, TEXT("t0.625 zero outside")},
		{0.75, 0.0, true, TEXT("t0.75 wraparound head zero")},
		{0.75, 340.0, true, TEXT("t0.75 inside wrapped span")},
		{0.75, 320.0, true, TEXT("t0.75 inside wrapped span tail")},
		{0.75, 180.0, true, TEXT("t0.75 head 180")},
		{0.75, 90.0, false, TEXT("t0.75 between arms")},
	};
	for (const FCase& Case : Cases)
	{
		const bool bOn = IsOnLaserOrbitArc(FVector2D::ZeroVector, At(Case.Angle), Radius, PointR, Case.T);
		TestTrue(FString::Printf(TEXT("%s (t=%.4f tol=%.2f)"), Case.Label, Case.T, Tol), bOn == Case.bInside);
	}
	// Radius band (t=0, angle 0 is on a head).
	TestFalse(TEXT("inside radius band misses"), IsOnLaserOrbitArc(FVector2D::ZeroVector, At(0.0, 180.0), Radius, PointR, 0.0));
	TestFalse(TEXT("outside radius band misses"), IsOnLaserOrbitArc(FVector2D::ZeroVector, At(0.0, 300.0), Radius, PointR, 0.0));
	TestTrue(TEXT("body touching the ring counts"), IsOnLaserOrbitArc(FVector2D::ZeroVector, At(0.0, 278.0), Radius, PointR, 0.0));
	// Closed-form sweep bridge values (tolerance asin(14/250)=3.210243 deg, span 43).
	TestTrue(TEXT("sweep zero-length on-arc"), FMath::IsNearlyEqual(
		LaserOrbitSweepFraction(0.0, 14.0, 250.0, 0.0, 0.0), 1.0, 0.0001));
	TestTrue(TEXT("sweep zero-length off-arc"), FMath::IsNearlyEqual(
		LaserOrbitSweepFraction(90.0, 14.0, 250.0, 0.0, 0.0), 0.0, 0.0001));
	TestTrue(TEXT("sweep half-turn fraction"), FMath::IsNearlyEqual(
		LaserOrbitSweepFraction(45.0, 14.0, 250.0, 0.0, 0.375), 0.2745583, 0.0001));
	TestTrue(TEXT("sweep crossing fraction"), FMath::IsNearlyEqual(
		LaserOrbitSweepFraction(45.0, 14.0, 250.0, 0.0, 0.1), 0.1293801, 0.0001));
	TestTrue(TEXT("sweep outside band is zero"), FMath::IsNearlyEqual(
		LaserOrbitArcSweepFraction(FVector2D::ZeroVector, FVector2D(100.0, 0.0), 250.0, 14.0, 0.0, 0.375), 0.0, 0.0001));

	// ---- Two owners, shooter credit, movement, downed owner, owned FX ----
	const double FixedNow = 0.0;
	Crowd->ClearAll();
	First->SetActorLocation(FVector(0.0, 0.0, 0.0));
	Second->SetActorLocation(FVector(4000.0, 0.0, 0.0));
	Crowd->Init(Arena, First, nullptr);
	Crowd->AddPlayer(Second);
	const FVector2D FirstArena = First->GetArenaPos();
	const FVector2D SecondArena = Second->GetArenaPos();
	const int32 FirstHit = Crowd->SpawnEnemy(*Walker, FirstArena + At(0.0), false, true);
	const int32 SecondMiss = Crowd->SpawnEnemy(*Walker, SecondArena + At(90.0), false, true);
	const int32 SecondHit = Crowd->SpawnEnemy(*Walker, SecondArena + At(180.0), false, true);
	if (!TestTrue(TEXT("sustained targets spawned"),
		Crowd->Enemies.IsValidIndex(FirstHit) && Crowd->Enemies.IsValidIndex(SecondMiss)
		&& Crowd->Enemies.IsValidIndex(SecondHit)))
	{
		World->DestroyWorld(false);
		return false;
	}
	const auto HpAt = [Crowd](int32 Slot) { return Crowd->Enemies[Slot].Hp; };
	for (const int32 Slot : {FirstHit, SecondMiss, SecondHit})
	{
		Crowd->Enemies[Slot].Hp = 1000.f;
		Crowd->Enemies[Slot].MaxHp = 1000.f;
	}
	const float Slice = 5.f;
	const int32 FirstSustainHits = Crowd->SustainLaserOrbit(*First, Radius, Slice, false, FString(),
		0.f, 0.f, 0.f, 0.f, 0.04f, 0.f, nullptr, First, FixedNow, 0.f, TEXT("laserzirkel"));
	TestEqual(TEXT("first owner hits only its own on-arc enemy"), FirstSustainHits, 1);
	TestTrue(TEXT("first owner enemy damaged"), FMath::IsNearlyEqual(HpAt(FirstHit), 1000.f - Slice, 0.01f));
	TestTrue(TEXT("second owner miss target untouched by first"), FMath::IsNearlyEqual(HpAt(SecondMiss), 1000.f, 0.01f));
	TestTrue(TEXT("second owner hit target untouched by first"), FMath::IsNearlyEqual(HpAt(SecondHit), 1000.f, 0.01f));
	TestEqual(TEXT("one owned orbit state for first owner"), Crowd->LaserOrbitStates.Num(), 1);
	TestTrue(TEXT("first owner orbit state stores first pawn"),
		Crowd->LaserOrbitStates[0].Owner.Get() == First && Crowd->LaserOrbitStates[0].Shooter.Get() == First);

	const int32 SecondSustainHits = Crowd->SustainLaserOrbit(*Second, Radius, Slice, false, TEXT("fire"),
		0.f, 7.f, 0.f, 0.f, 0.04f, 0.f, nullptr, First, FixedNow, 0.f, TEXT("laserzirkel"));
	TestEqual(TEXT("second owner hits only its own on-arc enemy"), SecondSustainHits, 1);
	TestTrue(TEXT("second owner enemy damaged"), FMath::IsNearlyEqual(HpAt(SecondHit), 1000.f - Slice, 0.01f));
	TestTrue(TEXT("second owner off-arc enemy still untouched"), FMath::IsNearlyEqual(HpAt(SecondMiss), 1000.f, 0.01f));
	TestTrue(TEXT("second owner state stores distinct shooter"),
		Crowd->LaserOrbitStates.Num() == 2 && Crowd->LaserOrbitStates[1].Owner.Get() == Second
		&& Crowd->LaserOrbitStates[1].Shooter.Get() == First);
	TestTrue(TEXT("sustained fire credits the shooter, not the owner"),
		Crowd->Enemies[SecondHit].BurnShooter.Get() == First);
	TestEqual(TEXT("sustained fire keeps the weapon origin"), Crowd->Enemies[SecondHit].BurnOrigin, FString(TEXT("laserzirkel")));

	const float SecondHitMid = HpAt(SecondHit);
	TestEqual(TEXT("step hits second ring again"), Crowd->StepLaserOrbitCheck(*Second, FixedNow), 1);
	TestTrue(TEXT("step damaged second enemy again"), FMath::IsNearlyEqual(HpAt(SecondHit), SecondHitMid - Slice, 0.01f));
	TestTrue(TEXT("step still credits the stored shooter"), Crowd->Enemies[SecondHit].BurnShooter.Get() == First);

	// One owned replicated orbit effect per pawn, following the owner and sized to the aura radius.
	int32 FirstOrbitFx = 0;
	int32 SecondOrbitFx = 0;
	for (const FWS2WeaponFx& Fx : Crowd->ActiveWeaponFx)
	{
		if (Fx.Kind == EWS2WeaponFxKind::LaserOrbit && Fx.LaserOrbitOwner.Get() == First) ++FirstOrbitFx;
		if (Fx.Kind == EWS2WeaponFxKind::LaserOrbit && Fx.LaserOrbitOwner.Get() == Second) ++SecondOrbitFx;
	}
	TestEqual(TEXT("one owned orbit effect for first owner"), FirstOrbitFx, 1);
	TestEqual(TEXT("one owned orbit effect for second owner"), SecondOrbitFx, 1);
	const FWS2WeaponFx* FirstFx = Crowd->ActiveWeaponFx.FindByPredicate([First](const FWS2WeaponFx& Fx)
	{
		return Fx.Kind == EWS2WeaponFxKind::LaserOrbit && Fx.LaserOrbitOwner.Get() == First;
	});
	TestTrue(TEXT("owned orbit effect uses the aura radius and refresh window"),
		FirstFx && FMath::IsNearlyEqual(FirstFx->Size, Radius) && FirstFx->Aperture > 0.15f
		&& FMath::IsNearlyEqual(WS2WeaponVisual::Lifetime(*FirstFx), FMath::Max(0.27f, FirstFx->Aperture)));

	// Downed owner: no sustain, no step damage.
	Second->bDown = true;
	const float SecondHitHpBefore = HpAt(SecondHit);
	TestEqual(TEXT("downed owner sustain is a no-op"), Crowd->SustainLaserOrbit(*Second, Radius, Slice,
		false, FString(), 0.f, 0.f, 0.f, 0.f, 0.04f, 0.f, nullptr, Second, FixedNow, 0.f, TEXT("laserzirkel")), 0);
	TestEqual(TEXT("downed owner step is a no-op"), Crowd->StepLaserOrbitCheck(*Second, FixedNow), 0);
	TestTrue(TEXT("downed owner deals no further damage"), FMath::IsNearlyEqual(HpAt(SecondHit), SecondHitHpBefore, 0.01f));
	Second->bDown = false;

	// Moving First moves the centre; the old ring is no longer damaged.
	First->SetActorLocation(FVector(1000.0, 0.0, 0.0));
	const FVector2D MovedArena = First->GetArenaPos();
	const int32 MovedHit = Crowd->SpawnEnemy(*Walker, MovedArena + At(0.0), false, true);
	TestTrue(TEXT("moved-ring target spawned"), Crowd->Enemies.IsValidIndex(MovedHit));
	if (Crowd->Enemies.IsValidIndex(MovedHit))
	{
		Crowd->Enemies[MovedHit].Hp = 1000.f;
		Crowd->Enemies[MovedHit].MaxHp = 1000.f;
		const float MovedHpBefore = HpAt(MovedHit);
		const float FirstHitHpBeforeMove = HpAt(FirstHit);
		const int32 MovedHits = Crowd->StepLaserOrbitCheck(*First, FixedNow);
		TestEqual(TEXT("moved owner hits only the new-ring enemy"), MovedHits, 1);
		TestTrue(TEXT("moved owner damaged the new-ring enemy"), HpAt(MovedHit) < MovedHpBefore);
		TestTrue(TEXT("moved owner no longer hits the old-ring enemy"), FMath::IsNearlyEqual(HpAt(FirstHit), FirstHitHpBeforeMove, 0.01f));
	}

	// Pruning removes expired states and their owned effect.
	Crowd->PruneLaserOrbitStates(100.0);
	TestEqual(TEXT("expired orbit states pruned"), Crowd->LaserOrbitStates.Num(), 0);
	TestFalse(TEXT("expired orbit effects removed"), Crowd->ActiveWeaponFx.ContainsByPredicate([](const FWS2WeaponFx& Fx)
	{
		return Fx.Kind == EWS2WeaponFxKind::LaserOrbit;
	}));

	// ---- Framerate independence (sweep), feedback, lifesteal, hitch cap ----
	Crowd->ClearAll();
	First->SetActorLocation(FVector(0.0, 0.0, 0.0));
	Second->SetActorLocation(FVector(4000.0, 0.0, 0.0));
	Crowd->Init(Arena, First, nullptr);
	Crowd->AddPlayer(Second);
	const FVector2D CenterA = First->GetArenaPos();
	const int32 SweepTarget = Crowd->SpawnEnemy(*Walker, CenterA + At(45.0), false, true);
	if (!TestTrue(TEXT("sweep target spawned"), Crowd->Enemies.IsValidIndex(SweepTarget)))
	{
		World->DestroyWorld(false);
		return false;
	}
	Crowd->Enemies[SweepTarget].Hp = 1000.f;
	Crowd->Enemies[SweepTarget].MaxHp = 1000.f;
	First->MaxHp = 1000.f;
	First->Hp = 10.f;
	Second->MaxHp = 1000.f;
	Second->Hp = 10.f;

	// Instant slice at t=0: bearing 45 is off-arc, so 0 hits; LastCheckAt=0 opens the sweep.
	TestEqual(TEXT("sweep sustain instant misses off-arc target"), Crowd->SustainLaserOrbit(*First, Radius, 5.f,
		false, TEXT("fire"), 0.f, 7.f, 0.f, 0.f, 0.04f, 100.f, nullptr, Second, 0.0, 10.f, TEXT("laserzirkel")), 0);
	const float SweepHp0 = HpAt(SweepTarget);
	const int32 FeedbackHits = Crowd->StepLaserOrbitCheck(*First, 0.1);
	TestEqual(TEXT("crossing sweep hits exactly once"), FeedbackHits, 1);
	TestTrue(TEXT("crossing sweep sets hit feedback"), Crowd->Enemies[SweepTarget].HitFeedbackTime > 0.f);
	TestTrue(TEXT("tick step credits stored shooter"), Crowd->Enemies[SweepTarget].BurnShooter.Get() == Second);
	const float CrossingDamage = SweepHp0 - HpAt(SweepTarget);
	TestTrue(TEXT("crossing damage matches swept on-time"), FMath::IsNearlyEqual(CrossingDamage, 1.617251f, 0.02f));
	// Lifesteal from this later slice only: 10 % to the shooter (Second), never the orbit owner First.
	TestTrue(TEXT("lifesteal heals shooter for later slice"), FMath::IsNearlyEqual(Second->Hp, 10.1617251f, 0.02f));
	TestTrue(TEXT("lifesteal does not heal orbit owner"), FMath::IsNearlyEqual(First->Hp, 10.f, 0.001f));

	// Fine steps integrate the same window as one long step.
	Crowd->ClearAll();
	First->SetActorLocation(FVector(0.0, 0.0, 0.0));
	Crowd->Init(Arena, First, nullptr);
	Crowd->AddPlayer(Second);
	const int32 FineTarget = Crowd->SpawnEnemy(*Walker, First->GetArenaPos() + At(45.0), false, true);
	const int32 CoarseSlot = Crowd->SpawnEnemy(*Walker, Second->GetArenaPos() + At(45.0), false, true);
	if (!TestTrue(TEXT("framerate targets spawned"),
		Crowd->Enemies.IsValidIndex(FineTarget) && Crowd->Enemies.IsValidIndex(CoarseSlot)))
	{
		World->DestroyWorld(false);
		return false;
	}
	for (const int32 Slot : {FineTarget, CoarseSlot})
	{
		Crowd->Enemies[Slot].Hp = 1000.f;
		Crowd->Enemies[Slot].MaxHp = 1000.f;
	}
	Crowd->SustainLaserOrbit(*First, Radius, 5.f, false, FString(), 0.f, 0.f, 0.f, 0.f, 0.04f, 100.f, nullptr, First, 0.0, 0.f, TEXT("laserzirkel"));
	Crowd->SustainLaserOrbit(*Second, Radius, 5.f, false, FString(), 0.f, 0.f, 0.f, 0.f, 0.04f, 100.f, nullptr, Second, 0.0, 0.f, TEXT("laserzirkel"));
	const float FineStartHp = HpAt(FineTarget);
	const float CoarseStartHp = HpAt(CoarseSlot);
	for (int32 Step = 1; Step <= 7; ++Step)
	{
		Crowd->StepLaserOrbitCheck(*First, Step * 0.05);
	}
	Crowd->StepLaserOrbitCheck(*First, 0.375);
	Crowd->StepLaserOrbitCheck(*Second, 0.375);
	const float FineTotal = FineStartHp - HpAt(FineTarget);
	const float CoarseTotal = CoarseStartHp - HpAt(CoarseSlot);
	const float ExpectedTurn = static_cast<float>(LaserOrbitSweepFraction(45.0, 14.0, 250.0, 0.0, 0.375) * 0.375 / 0.04 * 5.0);
	TestTrue(TEXT("one long step equals fine steps"), FMath::IsNearlyEqual(FineTotal, CoarseTotal, 0.02f));
	TestTrue(TEXT("swept total matches closed form"), FMath::IsNearlyEqual(FineTotal, ExpectedTurn, 0.05f));

	// Hitch cap: two 0.4 s capped windows around t=2.0 instead of replaying the full gap.
	Crowd->ClearAll();
	First->SetActorLocation(FVector(0.0, 0.0, 0.0));
	Crowd->Init(Arena, First, nullptr);
	const int32 CapTarget = Crowd->SpawnEnemy(*Walker, First->GetArenaPos() + At(45.0), false, true);
	if (!TestTrue(TEXT("hitch target spawned"), Crowd->Enemies.IsValidIndex(CapTarget)))
	{
		World->DestroyWorld(false);
		return false;
	}
	Crowd->Enemies[CapTarget].Hp = 1000.f;
	Crowd->Enemies[CapTarget].MaxHp = 1000.f;
	Crowd->SustainLaserOrbit(*First, Radius, 5.f, false, FString(), 0.f, 0.f, 0.f, 0.f, 0.04f, 100.f, nullptr, First, 1.2, 0.f, TEXT("laserzirkel"));
	const float CapStartHp = HpAt(CapTarget);
	Crowd->StepLaserOrbitCheck(*First, 1.6);
	Crowd->StepLaserOrbitCheck(*First, 2.0);
	const float CapTotal = CapStartHp - HpAt(CapTarget);
	TestTrue(TEXT("capped hitch windows match closed form"), FMath::IsNearlyEqual(CapTotal, 30.482087f, 0.08f));
	TestTrue(TEXT("uncapped hitch would exceed cap"), CapTotal < 69.09f * 0.5f);

	World->DestroyWorld(false);
	return true;
}

#endif
