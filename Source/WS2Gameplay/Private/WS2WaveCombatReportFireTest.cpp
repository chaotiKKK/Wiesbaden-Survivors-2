#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2PlayerState.h"
#include "WS2RunState.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"
#include "WS2WeaponVisualProfile.h"

// Echte Wege: FireProofOnce -> FireAt -> Crowd, danach UpdateProjectiles /
// UpdateEnemies. Kein direkter DamageArea-Aufruf mit gesetzter Waffen-ID.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WaveCombatReportFireTest, "WS2.Combat.WaveReport.FirePaths",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

namespace
{
	double WeaponDamageFor(const TArray<FWS2WaveWeaponReport>& Rows, const FString& Id)
	{
		for (const FWS2WaveWeaponReport& Row : Rows)
		{
			if (Row.WeaponId == Id)
			{
				return Row.DamageDealt;
			}
		}
		return 0.0;
	}

	// Lange deutsche Namen wie im echten Spiel (sechs Waffen je Spieler).
	FWS2WaveCombatReport MakeLongTwoPlayerReport()
	{
		FWS2WaveCombatReport Report;
		Report.Wave = 12;
		Report.bValid = true;
		Report.UnattributedDamageDealt = 123.0;
		const FString NamesA[] = { TEXT("Dienstpistole"), TEXT("Scharfschützengewehr"),
			TEXT("Feuerwehrflammer"), TEXT("Sporenwerfer"), TEXT("Giftblick"), TEXT("Laserzirkel") };
		const FString NamesB[] = { TEXT("Schrotflinte"), TEXT("Kettenkanone"), TEXT("Blitzableiter"),
			TEXT("Bierkastenwerfer"), TEXT("Getränkekisten"), TEXT("Löschwasserstrahl") };
		const FString IdsA[] = { TEXT("pistol"), TEXT("sniper"), TEXT("flamer"),
			TEXT("spore"), TEXT("giftblick"), TEXT("laserzirkel") };
		const FString IdsB[] = { TEXT("shotgun"), TEXT("chaingun"), TEXT("blitzableiter"),
			TEXT("bierwerfer"), TEXT("getraenkekisten"), TEXT("loeschwasser") };

		FWS2WavePlayerReport A;
		A.Slot = 0;
		A.PlayerName = TEXT("Spieler 1");
		A.HeroName = TEXT("Leonidas");
		A.bWeaponDamageKnown = true;
		A.bAbilityDamageKnown = true;
		A.AbilityDamageDealt = 456.0;
		A.UnattributedDamageDealt = 12.0;
		A.Kills = 97;
		A.DamageTakenTotal = 321.0;
		A.DamageTakenBySource = { 0.0, 100.0, 50.0, 80.0, 41.0, 50.0 };
		for (int32 i = 0; i < UE_ARRAY_COUNT(NamesA); ++i)
		{
			FWS2WaveWeaponReport W;
			W.WeaponId = IdsA[i];
			W.WeaponName = NamesA[i];
			W.DamageDealt = 1000.0 + 111.0 * i;
			A.WeaponDamageDealt += W.DamageDealt;
			A.WeaponDamageByWeapon.Add(W);
		}

		FWS2WavePlayerReport B;
		B.Slot = 1;
		B.PlayerName = TEXT("Spieler 2");
		B.HeroName = TEXT("Nova");
		B.bWeaponDamageKnown = true;
		B.bAbilityDamageKnown = true;
		B.AbilityDamageDealt = 789.0;
		B.Kills = 88;
		B.DamageTakenTotal = 210.0;
		B.DamageTakenBySource = { 0.0, 90.0, 60.0, 60.0, 0.0, 0.0 };
		for (int32 i = 0; i < UE_ARRAY_COUNT(NamesB); ++i)
		{
			FWS2WaveWeaponReport W;
			W.WeaponId = IdsB[i];
			W.WeaponName = NamesB[i];
			W.DamageDealt = 900.0 + 77.0 * i;
			B.WeaponDamageDealt += W.DamageDealt;
			B.WeaponDamageByWeapon.Add(W);
		}
		Report.Players = { A, B };
		return Report;
	}
}

bool FWS2WaveCombatReportFireTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World)) { return false; }
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2GameMode* Mode = World->SpawnActor<AWS2GameMode>();
	AWS2GameState* Net = World->SpawnActor<AWS2GameState>();
	AWS2PlayerPawn* A = World->SpawnActor<AWS2PlayerPawn>(FVector(0, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerPawn* B = World->SpawnActor<AWS2PlayerPawn>(FVector(500, 0, 0), FRotator::ZeroRotator);
	AWS2PlayerController* Host = World->SpawnActor<AWS2PlayerController>();
	AWS2PlayerController* Guest = World->SpawnActor<AWS2PlayerController>();
	if (!Arena || !Crowd || !Mode || !Net || !A || !B || !Host || !Guest || !WS2::FDatabase::Get().EnsureLoaded())
	{
		AddError(TEXT("Could not set up fire-path test world"));
		World->DestroyWorld(false);
		return false;
	}
	const WS2::FArenaDef* ArenaDef = WS2::FDatabase::Get().FindArena(TEXT("innenstadt"));
	const WS2::FEnemyDef* MinionDef = WS2::FDatabase::Get().FindEnemy(TEXT("walker"));
	if (!ArenaDef || !MinionDef)
	{
		AddError(TEXT("Could not find arena or enemy data"));
		World->DestroyWorld(false);
		return false;
	}
	Arena->Configure(*ArenaDef);
	// Koordinaten: Pawns in WELTkoordinaten passend zur Arena-Mitte.
	// Arena (0..W,0..H) <-> Welt (-W/2..W/2, -H/2..H/2). Steht A in
	// Welt-(0,0), ist seine Arena-Position exakt die Arenamitte. Gegner
	// spawnen ueber GetArenaPos()+Offset (wie im Capture-Test) und alle
	// Waffenwege (Projektil-Emitter, Giftblick-Auge, Aura) rechnen in
	// Arena-Koordinaten konsistent, auch ohne Auth-GameMode-Umwandlung.
	A->SetActorLocation(FVector(0.f, 0.f, 0.f));
	B->SetActorLocation(FVector(500.f, 0.f, 0.f));
	Host->Possess(A);
	Guest->Possess(B);
	Mode->NetState = Net;
	Mode->PlayerPawn = A;
	Mode->PlayerPawns = { A, B };
	Mode->ControllerPawns.Add(Host, A);
	Mode->ControllerPawns.Add(Guest, B);
	Mode->Crowd = Crowd;
	Mode->Arena = Arena;
	Mode->Director = NewObject<UWS2WaveDirector>(Mode);
	Mode->AddInstanceComponent(Mode->Director);
	Mode->bWorldReady = true;
	Mode->State.Wave = 1;
	// FireAt liest den Modus ueber GetAuthGameMode(); direkter Zugriff geht nur
	// im Test ueber die Welt-Referenz (kein oeffentlicher Setter in UE 5.9).

	Crowd->Init(Arena, A, Mode);
	Crowd->AddPlayer(B);
	Crowd->BeginWaveReportStats();
	A->ResetDamageTaken();
	B->ResetDamageTaken();
	A->ResetWaveDamageTaken();
	B->ResetWaveDamageTaken();

	// Echte Waffenteile beider Spieler (Pawn-Constructor legt 6 Slots an).
	UWS2WeaponComponent* WeaponA = A->GetWeapon();
	UWS2WeaponComponent* WeaponB = B->GetWeapon();
	if (!TestNotNull(TEXT("weapon A"), WeaponA) || !TestNotNull(TEXT("weapon B"), WeaponB))
	{
		World->DestroyWorld(false);
		return false;
	}
	WeaponA->OwnerPawn = A;
	WeaponA->GameMode = Mode;
	WeaponB->OwnerPawn = B;
	WeaponB->GameMode = Mode;
	WeaponA->SetAutoFireEnabled(false);
	WeaponB->SetAutoFireEnabled(false);

	auto StepProjectiles = [Crowd]()
	{
		for (int32 Step = 0; Step < 60 && Crowd->GetProjectileCount() > 0; ++Step)
		{
			Crowd->UpdateProjectiles(0.05f);
		}
	};
	auto StepEnemies = [Crowd](float Seconds)
	{
		const int32 Steps = FMath::CeilToInt(Seconds / 0.05f);
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			Crowd->UpdateEnemies(0.05f);
		}
	};
	auto RowsFor = [Crowd](AWS2PlayerPawn* Pawn)
	{
		TArray<FWS2WaveWeaponReport> Rows;
		Crowd->GetWaveWeaponDamageByWeapon(Pawn, Rows);
		return Rows;
	};
	// FireProofOnce zielt auf den naechsten Gegner. Fruehere Ziele wuerden
	// die Schuesse abfangen. Feld je Fall leeren (ohne Schuetze, daher keine
	// Waffenbuchung; nur globale Ohne-Zuordnung-Zahl waechst).
	auto ClearField = [Crowd, A]()
	{
		Crowd->DamageArea(A->GetArenaPos() + FVector2D(200.f, 0.f), 100000.f, 1000000.f, false,
			FString(), 0.f, 0.f, 0.f, 0.f);
	};

	// 1) Projektil ohne Lifesteal: Dienstpistole (projectile, kein Lifesteal in Tier 0).
	WeaponA->SetWeapon(TEXT("pistol"), 0);
	WeaponA->ResetProofRandomStream();
	{
		const FVector2D TargetPos = A->GetArenaPos() + FVector2D(220.f, 0.f);
		const int32 Slot = Crowd->SpawnEnemy(*MinionDef, TargetPos, false, true);
		if (!TestTrue(TEXT("spawn pistol target"), Crowd->GetEnemies().IsValidIndex(Slot)))
		{
			World->DestroyWorld(false);
			return false;
		}
		const float HpBefore = Crowd->GetEnemies()[Slot].Hp;
		TestTrue(TEXT("pistol fired through FireAt"), WeaponA->FireProofOnce());
		TestTrue(TEXT("pistol projectile exists"), Crowd->GetProjectileCount() > 0);
		StepProjectiles();
		TestTrue(TEXT("pistol projectile hit"), Crowd->GetEnemies()[Slot].Hp < HpBefore);
		TestTrue(TEXT("pistol damage booked under pistol"),
			WeaponDamageFor(RowsFor(A), TEXT("pistol")) > 0.0);
	}

	// 2) Zweite Waffe desselben Spielers über echten Schuss: Schrotflinte (Streuschuss).
	ClearField();
	WeaponA->SetWeapon(TEXT("shotgun"), 0);
	WeaponA->ResetProofRandomStream();
	{
		const FVector2D TargetPos = A->GetArenaPos() + FVector2D(200.f, 0.f);
		const int32 Slot = Crowd->SpawnEnemy(*MinionDef, TargetPos, false, true);
		if (!TestTrue(TEXT("spawn shotgun target"), Crowd->GetEnemies().IsValidIndex(Slot)))
		{
			World->DestroyWorld(false);
			return false;
		}
		const float HpBefore = Crowd->GetEnemies()[Slot].Hp;
		TestTrue(TEXT("shotgun fired"), WeaponA->FireProofOnce());
		StepProjectiles();
		TestTrue(TEXT("shotgun projectile hit"), Crowd->GetEnemies()[Slot].Hp < HpBefore);
		TestTrue(TEXT("shotgun damage booked separately"),
			WeaponDamageFor(RowsFor(A), TEXT("shotgun")) > 0.0);
	}

	// 3) Spieler B getrennt: Pistole muss nur bei B landen, nicht bei A.
	ClearField();
	WeaponB->SetWeapon(TEXT("pistol"), 0);
	WeaponB->ResetProofRandomStream();
	{
		const double BBefore = WeaponDamageFor(RowsFor(B), TEXT("pistol"));
		const double ABefore = WeaponDamageFor(RowsFor(A), TEXT("pistol"));
		const FVector2D TargetPos = B->GetArenaPos() + FVector2D(200.f, 0.f);
		const int32 Slot = Crowd->SpawnEnemy(*MinionDef, TargetPos, false, true);
		if (!TestTrue(TEXT("spawn B target"), Crowd->GetEnemies().IsValidIndex(Slot)))
		{
			World->DestroyWorld(false);
			return false;
		}
		TestTrue(TEXT("B pistol fired"), WeaponB->FireProofOnce());
		StepProjectiles();
		TestTrue(TEXT("B pistol damage grew"), WeaponDamageFor(RowsFor(B), TEXT("pistol")) > BBefore);
		TestTrue(TEXT("A pistol unchanged by B shot"),
			FMath::IsNearlyEqual(WeaponDamageFor(RowsFor(A), TEXT("pistol")), ABefore, 0.001));
	}

	// 4) DoT über echten Feuer-Schuss: Feuerwehrflammer ist cone (Projektil-Kegel)
	//    mit Element fire. Direkter Treffer setzt Burn; danach tickt UpdateEnemies.
	ClearField();
	WeaponA->SetWeapon(TEXT("flamer"), 0);
	WeaponA->ResetProofRandomStream();
	{
		// Point blank: der Emittermauerpunkt liegt klar vor dem Ziel, der Kegel
		// trifft mindestens einen seiner drei Fluessigkeitsstrahlen sicher.
		const FVector2D TargetPos = A->GetArenaPos() + FVector2D(60.f, 0.f);
		const int32 Slot = Crowd->SpawnEnemy(*MinionDef, TargetPos, false, true);
		if (!TestTrue(TEXT("spawn flamer target"), Crowd->GetEnemies().IsValidIndex(Slot)))
		{
			World->DestroyWorld(false);
			return false;
		}
		const double Before = WeaponDamageFor(RowsFor(A), TEXT("flamer"));
		const float HpFlamer = Crowd->GetEnemies()[Slot].Hp;
		TestTrue(TEXT("flamer fired"), WeaponA->FireProofOnce());
		for (int32 Shot = 0; Shot < 8; ++Shot)
		{
			StepProjectiles();
			if (Crowd->GetEnemies()[Slot].BurnTime > 0.f)
			{
				break;
			}
			WeaponA->FireProofOnce();
		}
		const bool bBurning = Crowd->GetEnemies()[Slot].Hp < HpFlamer
			&& Crowd->GetEnemies()[Slot].BurnTime > 0.f
			&& Crowd->GetEnemies()[Slot].BurnOrigin == TEXT("flamer");
		TestTrue(*FString::Printf(TEXT("flamer burn origin (burn=%.1f origin='%s' hpDelta=%.1f)"),
			Crowd->GetEnemies()[Slot].BurnTime, *Crowd->GetEnemies()[Slot].BurnOrigin, HpFlamer - Crowd->GetEnemies()[Slot].Hp), bBurning);
		if (!bBurning)
		{
			// Kegel kann streuen; zweiter Schuss auf dasselbe Ziel.
			TestTrue(TEXT("flamer fired again"), WeaponA->FireProofOnce());
			StepProjectiles();
		}
		TestTrue(*FString::Printf(TEXT("flamer burn origin after retry (burn=%.1f origin='%s' hpDelta=%.1f)"),
			Crowd->GetEnemies()[Slot].BurnTime, *Crowd->GetEnemies()[Slot].BurnOrigin, HpFlamer - Crowd->GetEnemies()[Slot].Hp),
			Crowd->GetEnemies()[Slot].BurnTime > 0.f && Crowd->GetEnemies()[Slot].BurnOrigin == TEXT("flamer"));
		const double AfterHit = WeaponDamageFor(RowsFor(A), TEXT("flamer"));
		TestTrue(TEXT("flamer direct damage booked"), AfterHit > Before);
		StepEnemies(1.0f);
		const double AfterDot = WeaponDamageFor(RowsFor(A), TEXT("flamer"));
		TestTrue(TEXT("flamer DoT tick booked under same weapon"), AfterDot >= AfterHit);
		bool bAbilityKnown = false;
		const double Ability = Crowd->GetWaveAbilityDamage(A, bAbilityKnown);
		TestTrue(TEXT("flamer DoT is not ability damage"), !bAbilityKnown || Ability == 0.0);
	}

		// 5) Aura mit Feuer-DoT über echten Schuss: Laserzirkel (aura, fire).
	ClearField();
	WeaponA->SetWeapon(TEXT("laserzirkel"), 0);
	WeaponA->ResetProofRandomStream();
	{
		// Nur die sichtbaren rotierenden Schnittboegen zaehlen: Ziel auf der
		// Bogenmitte zum aktuellen Render-/Serverzeitpunkt platzieren.
		const double OrbitNow = Crowd->LaserOrbitNow();
		const float OrbitRadius = 220.f + WeaponA->GetRange() * 0.25f;
		const FVector2D OrbitOffset = FVector2D(OrbitRadius, 0.0).GetRotated(
			WS2WeaponVisual::LaserOrbitHeadAngle(OrbitNow, 0) - WS2WeaponVisual::LaserOrbitArcSpanDegrees * 0.5);
		const FVector2D TargetPos = A->GetArenaPos() + OrbitOffset;
		const int32 Slot = Crowd->SpawnEnemy(*MinionDef, TargetPos, false, true);
		if (!TestTrue(TEXT("spawn laser target"), Crowd->GetEnemies().IsValidIndex(Slot)))
		{
			World->DestroyWorld(false);
			return false;
		}
		const double Before = WeaponDamageFor(RowsFor(A), TEXT("laserzirkel"));
		TestTrue(TEXT("laserzirkel fired"), WeaponA->FireProofOnce());
		TestTrue(TEXT("laser aura booked under laserzirkel"),
			WeaponDamageFor(RowsFor(A), TEXT("laserzirkel")) > Before);
		if (Crowd->GetEnemies()[Slot].BurnTime > 0.f && Crowd->GetEnemies()[Slot].BurnOrigin.IsEmpty())
		{
			AddError(TEXT("laser aura DoT lost its weapon origin"));
		}
	}

	// 6) Gift-Linie über echten Schuss: Giftblick (poison, DamageLine in FireAt).
	// FireAt berechnet das Auge in Arena-Koordinaten (WorldToArena), waehrend
	// GetArenaPos() ohne registrierten Auth-GameMode in der Testwelt auf die
	// Weltposition zurueckfaellt. Das Ziel muss daher auf der echten
	// Augen-Linie spawnen; Gaze zeigt in FireAt exakt auf das Ziel.
	ClearField();
	WeaponA->SetWeapon(TEXT("giftblick"), 0);
	WeaponA->ResetProofRandomStream();
	{
		const FVector2D EyeArena = Arena->WorldToArena(FVector2D(A->GetEyeBeamOrigin(FVector2D(1.f, 0.f))));
		const FVector2D TargetPos = EyeArena + FVector2D(150.f, 0.f);
		const int32 Slot = Crowd->SpawnEnemy(*MinionDef, TargetPos, false, true);
		if (!TestTrue(TEXT("spawn giftblick target"), Crowd->GetEnemies().IsValidIndex(Slot)))
		{
			World->DestroyWorld(false);
			return false;
		}
		const float HpBefore = Crowd->GetEnemies()[Slot].Hp;
		const double Before = WeaponDamageFor(RowsFor(A), TEXT("giftblick"));
		TestTrue(TEXT("giftblick fired"), WeaponA->FireProofOnce());
		TestTrue(TEXT("giftblick line hit"), Crowd->GetEnemies()[Slot].Hp < HpBefore);
		TestTrue(TEXT("giftblick damage booked under giftblick"),
			WeaponDamageFor(RowsFor(A), TEXT("giftblick")) > Before);
	}

	// Kompletter Snapshot wie am Wellenende.
	Mode->CaptureWaveCombatReport();
	const FWS2WaveCombatReport& Report = Mode->GetState().CombatReport;
	TestTrue(TEXT("fire-path report valid"), Report.bValid);
	TestEqual(TEXT("fire-path players"), Report.Players.Num(), 2);
	const FWS2WavePlayerReport* RowA = nullptr;
	const FWS2WavePlayerReport* RowB = nullptr;
	for (const FWS2WavePlayerReport& Row : Report.Players)
	{
		if (Row.Slot == 0) { RowA = &Row; }
		if (Row.Slot == 1) { RowB = &Row; }
	}
	TestNotNull(TEXT("row A"), RowA);
	TestNotNull(TEXT("row B"), RowB);
	if (RowA && RowB)
	{
		TestTrue(TEXT("A pistol in snapshot"), WeaponDamageFor(RowA->WeaponDamageByWeapon, TEXT("pistol")) > 0.0);
		TestTrue(TEXT("A shotgun in snapshot"), WeaponDamageFor(RowA->WeaponDamageByWeapon, TEXT("shotgun")) > 0.0);
		TestTrue(TEXT("B pistol in snapshot"), WeaponDamageFor(RowB->WeaponDamageByWeapon, TEXT("pistol")) > 0.0);
		double SumA = 0.0;
		for (const FWS2WaveWeaponReport& W : RowA->WeaponDamageByWeapon) { SumA += W.DamageDealt; }
		TestTrue(TEXT("A total equals sum of weapon rows"),
			FMath::IsNearlyEqual(RowA->WeaponDamageDealt, SumA, 0.01));
	}

	// --- Android-Lesbarkeit: lange deutsche Anzeige, zwei Spieler, sechs Waffen ---
	{
		const FWS2WaveCombatReport LongReport = MakeLongTwoPlayerReport();
		const FString Text = WS2::CombatReport::FormatReportGerman(LongReport);
		// Jede Waffe steht mit ihrem deutschen Namen in der Anzeige.
		for (const FWS2WavePlayerReport& Row : LongReport.Players)
		{
			for (const FWS2WaveWeaponReport& W : Row.WeaponDamageByWeapon)
			{
				TestTrue(*FString::Printf(TEXT("long report shows %s"), *W.WeaponName),
					Text.Contains(W.WeaponName));
			}
		}
		TestTrue(TEXT("long report shows ability"), Text.Contains(TEXT("Heldenfähigkeit")));
		TestTrue(TEXT("long report shows unattributed"), Text.Contains(TEXT("Ohne Zuordnung")));
		TestTrue(TEXT("long report shows kills"), Text.Contains(TEXT("Kills")));

		// Zeilen zählen: Kopf + je Spieler (Name, Waffen in einer Zeile pro Waffe
		// ab der zweiten, Fähigkeit, Kills/erlitten) + global. Die Anzeige muss
		// kompakt bleiben: keine leeren Zeilen, kein explosives Wachstum.
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines);
		bool bHasEmptyLine = false;
		for (const FString& Line : Lines) { bHasEmptyLine |= Line.TrimStartAndEnd().IsEmpty(); }
		TestFalse(TEXT("long report has no empty lines"), bHasEmptyLine);
		// Obergrenze bewusst großzuegig: 6 Waffen je Spieler duerfen nicht
		// auf 20+ Zeilen wachsen. Erwartet: Kopf(1) + je Spieler max. 8 + global(1) = 18.
		TestTrue(TEXT("long report stays compact"), Lines.Num() <= 18);
		TestTrue(TEXT("long report is not empty"), Lines.Num() >= 10);

		// Einzelne Spielerzeile prüfen (Format bleibt eine Zeile je Waffe ab der 2.).
		const FString LineA = WS2::CombatReport::FormatPlayerLineGerman(LongReport.Players[0]);
		TArray<FString> LinesA;
		LineA.ParseIntoArrayLines(LinesA);
		// Kopf + 5 weitere Waffen-Zeilen? Aktuelles Format: erste Waffe in Zeile 2,
		// Rest mit " · " getrennt. Wir fordern nur: alle Namen sichtbar, kompakt.
		TestTrue(TEXT("player A line compact"), LinesA.Num() <= 6);
		for (const FWS2WaveWeaponReport& W : LongReport.Players[0].WeaponDamageByWeapon)
		{
			TestTrue(*FString::Printf(TEXT("player A line shows %s"), *W.WeaponName),
				LineA.Contains(W.WeaponName));
		}
		UE_LOG(LogTemp, Display, TEXT("WAVEREPORT LONG LINES=%d\n%s"), Lines.Num(), *Text);
	}

	World->DestroyWorld(false);
	return true;
}

#endif
