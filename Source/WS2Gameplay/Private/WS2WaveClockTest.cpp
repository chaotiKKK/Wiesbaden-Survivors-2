#include "WS2RunState.h"
#include "WS2Crowd.h"
#include "Engine/World.h"
#include "WS2Arena.h"
#include "WS2Data.h"
#include "WS2PlayerPawn.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WaveClockTest, "WS2.HUD.WaveClock.Modes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WaveClockTest::RunTest(const FString& Parameters)
{
	using WS2::WaveClock::Resolve;
	const auto Mode = [](const FWS2WaveClock& Clock)
	{
		return static_cast<uint8>(Clock.Mode);
	};

	// A pending countdown owns the frame before the wave; it is not a timed wave.
	const FWS2WaveClock Countdown = Resolve(false, true, false, 0, 0.f, true, 3.4f);
	TestEqual(TEXT("A pending wave shows the countdown"), Mode(Countdown),
		static_cast<uint8>(EWS2WaveClockMode::Countdown));
	TestEqual(TEXT("The countdown carries its seconds"), Countdown.Seconds, 3.4f);
	TestFalse(TEXT("A pending countdown is not a timed wave"), Countdown.bTimedWave);

	// A living boss replaces the countdown even if one is still pending.
	const FWS2WaveClock CountdownBoss = Resolve(true, false, true, 1, 0.f, true, 0.2f);
	TestEqual(TEXT("A living boss wins over a pending countdown"), Mode(CountdownBoss),
		static_cast<uint8>(EWS2WaveClockMode::Boss));
	TestEqual(TEXT("The boss clock keeps its phase while the countdown is pending"), CountdownBoss.BossPhase, 1);
	TestEqual(TEXT("A boss fight carries no wave seconds"), CountdownBoss.Seconds, 0.f);
	TestFalse(TEXT("A boss fight is not a timed wave"), CountdownBoss.bTimedWave);

	// The living boss owns the clock for as long as it fights; the 90 s value
	// from the director's fallback timer must not leak into the display.
	const FWS2WaveClock Boss = Resolve(true, false, true, 2, 89.6f, false, 0.f);
	TestEqual(TEXT("A living boss replaces the wave countdown"), Mode(Boss),
		static_cast<uint8>(EWS2WaveClockMode::Boss));
	TestEqual(TEXT("The boss clock carries the phase"), Boss.BossPhase, 2);
	TestEqual(TEXT("The boss clock drops the director's remaining wave time"), Boss.Seconds, 0.f);
	TestFalse(TEXT("A living boss withholds the running-wave permission"), Boss.bTimedWave);

	// The director can already say its clock does not close the wave before the
	// crowd registers the boss; that frame must still not count down.
	const FWS2WaveClock BossBeforeCrowd = Resolve(true, false, false, 0, 89.6f, false, 0.f);
	TestEqual(TEXT("A director boss wave shows the boss clock before the crowd sees it"), Mode(BossBeforeCrowd),
		static_cast<uint8>(EWS2WaveClockMode::Boss));
	TestEqual(TEXT("A director boss wave keeps no stale seconds"), BossBeforeCrowd.Seconds, 0.f);
	TestFalse(TEXT("A director boss wave withholds the running-wave permission"), BossBeforeCrowd.bTimedWave);

	// A boss the director did not spawn (warning fixture) still owns the display.
	const FWS2WaveClock FixtureBoss = Resolve(true, true, true, 2, 12.f, false, 0.f);
	TestEqual(TEXT("A living fixture boss replaces the timed clock"), Mode(FixtureBoss),
		static_cast<uint8>(EWS2WaveClockMode::Boss));
	TestFalse(TEXT("A living fixture boss withholds the running-wave permission"), FixtureBoss.bTimedWave);
	TestEqual(TEXT("A living fixture boss keeps no stale seconds"), FixtureBoss.Seconds, 0.f);

	// A regular wave keeps its remaining time and owns the permission to show it.
	const FWS2WaveClock Timed = Resolve(true, true, false, 0, 42.3f, false, 0.f);
	TestEqual(TEXT("A regular wave shows the time left"), Mode(Timed),
		static_cast<uint8>(EWS2WaveClockMode::Timed));
	TestEqual(TEXT("The timed clock carries the remaining seconds"), Timed.Seconds, 42.3f);
	TestTrue(TEXT("A regular wave grants the running-wave permission"), Timed.bTimedWave);

	// Nothing runs between runs.
	const FWS2WaveClock Hidden = Resolve(false, true, false, 0, 12.f, false, 0.f);
	TestEqual(TEXT("An inactive run hides the clock"), Mode(Hidden),
		static_cast<uint8>(EWS2WaveClockMode::Hidden));
	TestFalse(TEXT("An inactive run withholds the running-wave permission"), Hidden.bTimedWave);

	// Guard rails: negative input clamps at zero.
	const FWS2WaveClock Clamped = Resolve(true, true, false, 0, -5.f, false, 0.f);
	TestEqual(TEXT("Negative wave time clamps to zero"), Clamped.Seconds, 0.f);

	// The HUD text is the player-visible face of the same clock.
	const auto Hud = [](const FWS2WaveClock& Clock, int32 Wave, bool bShopOpen, bool bWaveActive,
		bool bLevelUp, bool bMobileLayout, int32 AliveEnemies)
	{
		return WS2::WaveClock::FormatHud(Clock, Wave, bShopOpen, bWaveActive, bLevelUp, bMobileLayout, AliveEnemies);
	};

	// Elite separation (1.1.23): an elite must not produce the boss clock.
	// Inputs mirror GameMode: bBossAlive=false, BossPhase=0, director timed.
	const FWS2WaveClock EliteTimed = Resolve(true, true, false, 0, 42.3f, false, 0.f);
	TestEqual(TEXT("An elite keeps the timed clock"), Mode(EliteTimed),
		static_cast<uint8>(EWS2WaveClockMode::Timed));
	TestTrue(TEXT("An elite wave keeps the running-wave permission"), EliteTimed.bTimedWave);
	TestEqual(TEXT("An elite wave keeps its seconds"), EliteTimed.Seconds, 42.3f);
	TestEqual(TEXT("An elite wave has no boss phase"), EliteTimed.BossPhase, 0);
	TestEqual(TEXT("Elite HUD shows seconds, not boss text"), Hud(EliteTimed, 1, false, true, false, false, 7),
		FString(TEXT("43 s  |  7 Gegner aktiv")));
	TestFalse(TEXT("Elite HUD never says boss fight"),
		Hud(EliteTimed, 1, false, true, false, false, 7).Contains(TEXT("BOSSKAMPF")));
	// Explicit regression guard: boss input still yields boss mode.
	TestEqual(TEXT("A named boss still yields boss mode"), Mode(Boss),
		static_cast<uint8>(EWS2WaveClockMode::Boss));
	TestEqual(TEXT("The HUD names the boss phase"), Hud(Boss, 1, false, true, false, false, 0),
		FString(TEXT("BOSSKAMPF · PHASE 2")));
	TestEqual(TEXT("The HUD names a boss fight without a phase"), Hud(BossBeforeCrowd, 1, false, true, false, false, 0),
		FString(TEXT("BOSSKAMPF")));
	TestFalse(TEXT("A boss fight never renders zero seconds"),
		Hud(Boss, 1, false, true, false, false, 0).Contains(TEXT("0 s")));
	TestFalse(TEXT("A director boss wave never renders zero seconds"),
		Hud(BossBeforeCrowd, 1, false, true, false, false, 0).Contains(TEXT("0 s")));
	TestFalse(TEXT("A fixture boss never renders zero seconds"),
		Hud(FixtureBoss, 1, false, true, false, false, 0).Contains(TEXT("0 s")));
	TestEqual(TEXT("The HUD counts down in whole seconds"), Hud(Countdown, 1, false, false, false, false, 0),
		FString(TEXT("Start in 4 s")));
	TestEqual(TEXT("The HUD shows timed seconds and enemies"),
		Hud(Timed, 1, false, true, false, false, 7), FString(TEXT("43 s  |  7 Gegner aktiv")));
	TestEqual(TEXT("The mobile HUD shows timed seconds"), Hud(Timed, 1, false, true, false, true, 7),
		FString(TEXT("43 s")));
	TestEqual(TEXT("The HUD names the merchant preparation"), Hud(Timed, 2, true, false, false, false, 0),
		FString(TEXT("Vorbereitung auf Welle 3")));
	TestEqual(TEXT("The HUD names a mobile level-up"), Hud(Timed, 1, true, false, true, true, 0),
		FString(TEXT("Stufenaufstieg")));
	TestEqual(TEXT("The HUD hides an inactive clock"), Hud(Hidden, 1, false, false, false, false, 0),
		FString());

	// Even a malformed copy cannot leak seconds without the permission.
	FWS2WaveClock StaleSeconds;
	StaleSeconds.Mode = EWS2WaveClockMode::Timed;
	StaleSeconds.Seconds = 0.f;
	TestEqual(TEXT("Timed text requires the running-wave permission"),
		Hud(StaleSeconds, 1, false, true, false, false, 0), FString());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossEliteEdgeTest, "WS2.Combat.BossEliteEdge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossEliteEdgeTest::RunTest(const FString& Parameters)
{
	// Regression for d5d78a2: the edge flag must follow the named boss only.
	// Sequence elite -> boss (elite still alive) must report kind boss, and
	// boss-only ticks must not look like a fresh start every tick.
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Player = World->SpawnActor<AWS2PlayerPawn>(FVector(0, 0, 0), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd) || !TestNotNull(TEXT("player"), Player))
	{
		World->DestroyWorld(false);
		return false;
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!Db.EnsureLoaded())
	{
		AddError(TEXT("Could not load the game database"));
		World->DestroyWorld(false);
		return false;
	}
	const WS2::FEnemyDef* Elite = Db.FindEnemy(TEXT("elite"));
	const WS2::FBossDef* Boss = Db.FindBoss(TEXT("bergbahn"));
	const WS2::FArenaDef* ArenaDef = Db.FindArena(TEXT("kurpark"));
	if (!TestNotNull(TEXT("elite data"), Elite) || !TestNotNull(TEXT("boss data"), Boss) || !TestNotNull(TEXT("arena data"), ArenaDef))
	{
		World->DestroyWorld(false);
		return false;
	}
	Arena->Configure(*ArenaDef);
	Crowd->Init(Arena, Player, nullptr);
	const int32 EliteSlot = Crowd->SpawnEnemy(*Elite, Arena->GetCenter(), true);
	TestTrue(TEXT("elite spawned"), Crowd->GetEnemies().IsValidIndex(EliteSlot));
	FString Name;
	FVector2D Pos = FVector2D::ZeroVector;
	float Hp = 0.f;
	FString Kind;
	TestTrue(TEXT("elite is the framing target"), Crowd->GetBossInfo(Name, Pos, Hp, Kind));
	TestEqual(TEXT("framing kind is elite"), Kind, FString(TEXT("elite")));
	const int32 BossSlot = Crowd->SpawnBoss(*Boss, Arena->GetCenter(), 1.f, true, 1.f);
	TestTrue(TEXT("boss spawned while elite lives"), Crowd->GetEnemies().IsValidIndex(BossSlot));
	TestTrue(TEXT("boss is the framing target"), Crowd->GetBossInfo(Name, Pos, Hp, Kind));
	TestEqual(TEXT("framing kind switches to boss while elite lives"), Kind, FString(TEXT("boss")));
	TestEqual(TEXT("framing name switches to the boss"), Name, Boss->Name);

	// GameMode edges use FWS2BossEdgeTracker with separate memory.
	// Sound: named boss only. Photo: first target only, timer runs out.
	FWS2BossEdgeTracker Edge;
	Edge.Observe(false, false, false);
	TestFalse(TEXT("no target: no sound"), Edge.bSound);
	TestFalse(TEXT("no target: no photo arm"), Edge.bArmed);
	Edge.Observe(true, false, false);
	TestFalse(TEXT("elite stays: no boss sound"), Edge.bSound);
	TestTrue(TEXT("elite first: photo armed"), Edge.bArmed);
	TestEqual(TEXT("photo timer is 1.4"), Edge.ShotTimer, 1.4f);
	Edge.Observe(true, false, false);
	TestFalse(TEXT("elite second tick: no boss sound"), Edge.bSound);
	TestFalse(TEXT("elite second tick: photo not re-armed"), Edge.bArmed);
	TestEqual(TEXT("photo timer not reset on elite tick"), Edge.ShotTimer, 1.4f);
	TestFalse(TEXT("photo not due before timer drain"), Edge.TickTimer(0.7f));
	TestFalse(TEXT("photo still not taken"), Edge.bShotTaken);
	Edge.Observe(true, true, false);
	TestTrue(TEXT("elite to boss: boss sound fires"), Edge.bSound);
	TestFalse(TEXT("elite to boss: photo not re-armed"), Edge.bArmed);
	Edge.Observe(true, true, false);
	TestFalse(TEXT("boss stays: sound once only"), Edge.bSound);
	TestTrue(TEXT("timer runs out once"), Edge.TickTimer(0.7f));
	TestTrue(TEXT("photo taken after drain"), Edge.bShotTaken);
	TestFalse(TEXT("photo fires once only"), Edge.TickTimer(0.7f));
	Edge.Observe(true, true, false);
	TestFalse(TEXT("taken photo never re-arms"), Edge.bArmed);
	// Boss-first case: photo arms for a boss, sound fires once.
	FWS2BossEdgeTracker BossFirst;
	BossFirst.Observe(true, true, false);
	TestTrue(TEXT("boss first: sound fires"), BossFirst.bSound);
	TestTrue(TEXT("boss first: photo armed"), BossFirst.bArmed);
	BossFirst.Observe(true, true, false);
	TestFalse(TEXT("boss first second tick: no sound"), BossFirst.bSound);
	TestFalse(TEXT("boss first second tick: no re-arm"), BossFirst.bArmed);
	TestFalse(TEXT("boss first: timer not due at 1.3"), BossFirst.TickTimer(1.3f));
	TestTrue(TEXT("boss first: timer due after 1.4"), BossFirst.TickTimer(0.11f));
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CatchUpTelegraphFeedbackTest, "WS2.HUD.CatchUpTelegraph.Feedback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CatchUpTelegraphFeedbackTest::RunTest(const FString& Parameters)
{
	using namespace WS2SpawnTelegraphVisual;
	TestTrue(TEXT("Only the catch-up source is marked as catch-up"),
		IsCatchUp(EWS2SpawnTelegraphSource::WaveBeatCatchUp));
	TestFalse(TEXT("A normal wave beat keeps the normal mark"), IsCatchUp(EWS2SpawnTelegraphSource::WaveBeat));
	TestFalse(TEXT("A summoner telegraph keeps the normal mark"), IsCatchUp(EWS2SpawnTelegraphSource::Summoner));
	TestFalse(TEXT("A boss-add telegraph keeps the normal mark"), IsCatchUp(EWS2SpawnTelegraphSource::BossAdd));

	const float NormalRadius = PatchRadius(70.f, 0.4f, false);
	const float CatchUpRadius = PatchRadius(70.f, 0.4f, true);
	TestTrue(TEXT("Catch-up floor mark is 25-30 percent larger"),
		CatchUpRadius >= NormalRadius * 1.25f && CatchUpRadius <= NormalRadius * 1.30f);
	for (const float Radius : {48.f, 70.f, 86.f})
	{
		TestTrue(TEXT("Catch-up hatch stripes are twice as thick as normal stripes"),
			FMath::IsNearlyEqual(StripeWidth(Radius, true), StripeWidth(Radius, false) * 2.f, 0.001f));
	}
	TestTrue(TEXT("Catch-up afterglow ring lasts 0.35-0.45 seconds"),
		CatchUpAfterglowSeconds >= 0.35f && CatchUpAfterglowSeconds <= 0.45f);
	TestEqual(TEXT("Catch-up ring is an eight-segment frame"), CatchUpRingSegments, 8);
	TestTrue(TEXT("Catch-up ring expands after the spawn"),
		AfterglowRadius(70.f, 1.f) > AfterglowRadius(70.f, 0.f));
	TestEqual(TEXT("The HUD names the closing block"),
		FString(CatchUpTimerLabel()), FString(TEXT("SCHLUSSBLOCK \u00B7 LETZTE GEGNER")));
	// One warning lead shared by the director, the crowd queue and the HUD.
	TestTrue(TEXT("Wave beats warn for 0.64 s"),
		FMath::IsNearlyEqual(WaveBeatLeadSeconds, 0.64f, 0.0001f));
	TestTrue(TEXT("Catch-up beats warn for 0.24 s"),
		FMath::IsNearlyEqual(CatchUpLeadSeconds, 0.24f, 0.0001f));
	TestTrue(TEXT("Summoner and boss adds warn for 0.64 s"),
		FMath::IsNearlyEqual(CrowdLeadSeconds, 0.64f, 0.0001f));
	TestTrue(TEXT("The filling centre grows toward the spawn"),
		CoreRadius(50.f, 1.f) > CoreRadius(50.f, 0.f) && CoreRadius(50.f, 1.f) < 50.f);
	TestEqual(TEXT("The HUD shows the exact spawn countdown"),
		FormatSpawnWarning(3, 0.44f, false), FString(TEXT("VORWARNUNG \u00B7 3 GEGNER \u00B7 0.4 s")));
	TestEqual(TEXT("The HUD names the catch-up countdown"),
		FormatSpawnWarning(6, 0.2f, true), FString(TEXT("SCHLUSSBLOCK \u00B7 6 GEGNER \u00B7 0.2 s")));
	TestTrue(TEXT("No warning line without announced enemies"),
		FormatSpawnWarning(0, 0.5f, false).IsEmpty());
	FWS2RunState State;
	TestFalse(TEXT("The HUD closing-block flag starts off"), State.bCatchUpPulseActive);
	TestEqual(TEXT("No incoming spawns at run start"), State.IncomingSpawns, 0);
	return true;
}
#endif
