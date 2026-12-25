#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2AudioMix.h"
#include "WS2AudioPalette.h"
#include "WS2CombatFeel.h"
#include "WS2Crowd.h"
#include "WS2DangerLanguage.h"
#include "WS2Data.h"
#include "WS2GameState.h"
#include "WS2ImpactAudio.h"
#include "WS2InterfaceStyle.h"
#include "WS2PlayerPawn.h"

struct FWS2DangerTestAccess
{
	static void UpdateDanger(AWS2Crowd& Crowd, double Now) { Crowd.UpdateEnemyDangerStates(Now); }
	static void AddMeleeCue(AWS2Crowd& Crowd, const FWS2MeleeCue& Cue) { Crowd.MeleeCues.Add(Cue); }
	static void AddShooterCue(AWS2Crowd& Crowd, const FWS2ShooterCue& Cue) { Crowd.ShooterCues.Add(Cue); }
	static void AddMortarCue(AWS2Crowd& Crowd, const FWS2MortarCue& Cue) { Crowd.MortarCues.Add(Cue); }
	static void ClearCues(AWS2Crowd& Crowd)
	{
		Crowd.MeleeCues.Reset();
		Crowd.ShooterCues.Reset();
		Crowd.MortarCues.Reset();
		Crowd.DangerCues.Reset();
		Crowd.MeleeCadences.Reset();
		Crowd.ShooterCadences.Reset();
	}
	static void EmitCue(AWS2Crowd& Crowd, WS2Danger::EKind Kind, const FVector2D& Origin,
		const FVector2D& Target, float Radius, float Duration)
	{
		Crowd.EmitDangerCue(Kind, Origin, Target, Radius, Duration);
	}
	static bool UpdateMelee(AWS2Crowd& Crowd, AWS2Crowd::FEnemy& Enemy, AWS2PlayerPawn* Target, float Now)
	{
		return Crowd.UpdateEnemyMelee(Enemy, Target, Now, false);
	}
	static bool UpdateShooter(AWS2Crowd& Crowd, AWS2Crowd::FEnemy& Enemy, AWS2PlayerPawn* Target, float Now)
	{
		return Crowd.UpdateEnemyShooter(Enemy, Target, Now, false);
	}
	static bool UpdateMortar(AWS2Crowd& Crowd, AWS2Crowd::FEnemy& Enemy, AWS2PlayerPawn* Target, double Now)
	{
		return Crowd.UpdateEnemyMortar(Enemy, Target, Now, false);
	}
	static void BeginBossWarning(AWS2Crowd& Crowd, AWS2Crowd::FEnemy& Enemy, const WS2::FBossDef& Def,
		const FVector2D& PlayerPos)
	{
		Crowd.BeginBossWarning(Enemy, Def, PlayerPos);
	}
	static bool TryBossAbility(AWS2Crowd& Crowd, AWS2Crowd::FEnemy& Enemy, int32 EnemySlot,
		const WS2::FBossDef& Def, const FVector2D& PlayerPos)
	{
		return Crowd.TryBossAbility(Enemy, EnemySlot, Def, PlayerPos);
	}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2DangerLanguageCatalogTest, "WS2.Visual.DangerLanguage.Catalog",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2DangerLanguageCatalogTest::RunTest(const FString& Parameters)
{
	using namespace WS2Danger;
	const WS2CombatReadability::FCombatMarkerStyle& EnemyMarker =
		WS2CombatReadability::MarkerStyle(WS2CombatReadability::EMarker::EnemyAttack);
	const WS2CombatReadability::FCombatMarkerStyle& BossMarker =
		WS2CombatReadability::MarkerStyle(WS2CombatReadability::EMarker::BossAttack);
	TArray<EShape> Shapes;
	TArray<EPattern> Patterns;
	TArray<FString> Labels;
	TArray<FString> Cues;
	int32 BossCount = 0;
	int32 EnemyCount = 0;
	for (int32 Index = 0; Index < KindCount; ++Index)
	{
		const EKind Kind = static_cast<EKind>(Index);
		TestTrue(TEXT("kind is valid"), IsValidKind(Kind));
		const FStyle& KindStyle = Style(Kind);
		TestTrue(TEXT("style keeps its kind"), KindStyle.Kind == Kind);
		TestTrue(TEXT("style has non-empty label"), !FString(KindStyle.Label).IsEmpty());
		TestTrue(TEXT("style has non-empty cue name"), !FString(KindStyle.CueName).IsEmpty());
		TestFalse(TEXT("label is unique"), Labels.Contains(FString(KindStyle.Label)));
		Labels.Add(FString(KindStyle.Label));
		TestFalse(TEXT("cue name is unique"), Cues.Contains(FString(KindStyle.CueName)));
		Cues.Add(FString(KindStyle.CueName));
		TestFalse(TEXT("shape is unique"), Shapes.Contains(KindStyle.Shape));
		Shapes.Add(KindStyle.Shape);
		TestFalse(TEXT("pattern is unique"), Patterns.Contains(KindStyle.Pattern));
		Patterns.Add(KindStyle.Pattern);
		EKind Decoded = EKind::Count;
		TestTrue(TEXT("encoded kind decodes"), Decode(Encode(Kind), Decoded));
		TestTrue(TEXT("decoded kind matches"), Decoded == Kind);
		TestFalse(TEXT("zero code is invalid"), Decode(0, Decoded));
		TestFalse(TEXT("overflow code is invalid"), Decode(static_cast<uint8>(KindCount + 1), Decoded));
		TestTrue(TEXT("outline is dark"), KindStyle.Outline.GetLuminance() < 0.12f);
		if (KindStyle.bBoss)
		{
			++BossCount;
			TestTrue(TEXT("boss colour matches BossAttack"), KindStyle.Color.Equals(BossMarker.Color, 0.002f));
			TestTrue(TEXT("boss alert matches BossAttack"), KindStyle.AlertColor.Equals(BossMarker.AlertColor, 0.002f));
		}
		else
		{
			++EnemyCount;
			TestTrue(TEXT("enemy colour matches EnemyAttack"), KindStyle.Color.Equals(EnemyMarker.Color, 0.002f));
			TestTrue(TEXT("enemy alert matches EnemyAttack"), KindStyle.AlertColor.Equals(EnemyMarker.AlertColor, 0.002f));
		}
	}
	TestEqual(TEXT("nine boss danger kinds"), BossCount, 9);
	TestEqual(TEXT("seven enemy danger kinds"), EnemyCount, 7);

	// Boss attacks always mark the ground; non-boss markers need the option.
	TestTrue(TEXT("boss kinds always mark the ground"),
		ShowsGroundMarker(EKind::BossRing, false) && ShowsGroundMarker(EKind::BossMend, false));
	TestFalse(TEXT("default keeps non-boss kinds unmarked"), ShowsGroundMarker(EKind::MeleeRunner, false));
	TestTrue(TEXT("option enables non-boss ground markers"),
		ShowsGroundMarker(EKind::MeleeRunner, true) && ShowsGroundMarker(EKind::Exploder, true));

	// Status, Bresche and elite markers stay outside both danger families.
	const FLinearColor EnemyColor = Style(EKind::MeleeRunner).Color;
	const FLinearColor BossColor = Style(EKind::BossRing).Color;
	for (const WS2CombatReadability::EMarker Marker : {
		WS2CombatReadability::EMarker::EliteAura, WS2CombatReadability::EMarker::StatusStun,
		WS2CombatReadability::EMarker::StatusBresche, WS2CombatReadability::EMarker::Floor,
		WS2CombatReadability::EMarker::HazardPoison, WS2CombatReadability::EMarker::HazardSpeed,
		WS2CombatReadability::EMarker::Projectile })
	{
		const FLinearColor Other = WS2CombatReadability::MarkerStyle(Marker).Color;
		const auto Distance = [](const FLinearColor& A, const FLinearColor& B)
		{
			return FMath::Sqrt(FMath::Square(A.R - B.R) + FMath::Square(A.G - B.G) + FMath::Square(A.B - B.B));
		};
		TestTrue(TEXT("enemy danger differs from non-attack markers"), Distance(EnemyColor, Other) > 0.25f);
		TestTrue(TEXT("boss danger differs from non-attack markers"), Distance(BossColor, Other) > 0.25f);
	}

	TArray<EKind> WarningKinds;
	for (const EWS2BossWarningStyle WarningStyle : { EWS2BossWarningStyle::Ring, EWS2BossWarningStyle::Fan,
		EWS2BossWarningStyle::Cross, EWS2BossWarningStyle::Scatter, EWS2BossWarningStyle::Charge })
	{
		const EKind Kind = ForBossWarning(WarningStyle);
		TestTrue(TEXT("warning maps to boss kind"), Style(Kind).bBoss);
		TestFalse(TEXT("warning kinds are distinct"), WarningKinds.Contains(Kind));
		WarningKinds.Add(Kind);
	}
	TArray<EKind> AbilityKinds;
	for (const WS2BossAbilities::EAbility Ability : { WS2BossAbilities::EAbility::Bulwark,
		WS2BossAbilities::EAbility::Mend, WS2BossAbilities::EAbility::Blink, WS2BossAbilities::EAbility::Rally })
	{
		const EKind Kind = ForBossAbility(Ability);
		TestTrue(TEXT("ability maps to boss kind"), Style(Kind).bBoss);
		TestFalse(TEXT("ability kinds are distinct"), AbilityKinds.Contains(Kind));
		AbilityKinds.Add(Kind);
	}
	TestEqual(TEXT("bulwark mapping"), static_cast<int32>(ForBossAbility(WS2BossAbilities::EAbility::Bulwark)), static_cast<int32>(EKind::BossBulwark));
	TestEqual(TEXT("mend mapping"), static_cast<int32>(ForBossAbility(WS2BossAbilities::EAbility::Mend)), static_cast<int32>(EKind::BossMend));
	TestEqual(TEXT("blink mapping"), static_cast<int32>(ForBossAbility(WS2BossAbilities::EAbility::Blink)), static_cast<int32>(EKind::BossBlink));
	TestEqual(TEXT("rally mapping"), static_cast<int32>(ForBossAbility(WS2BossAbilities::EAbility::Rally)), static_cast<int32>(EKind::BossRally));

	TestEqual(TEXT("glow scale full"), GlowScale(false), 1.f);
	TestTrue(TEXT("glow scale reduced but visible"), GlowScale(true) > 0.30f && GlowScale(true) < 1.f);
	TestEqual(TEXT("core scale full"), CoreScale(false), 1.f);
	TestTrue(TEXT("core scale reduced but visible"), CoreScale(true) > 0.50f && CoreScale(true) < 1.f);
	TestEqual(TEXT("pulse scale full"), PulseScale(false), 1.f);
	TestTrue(TEXT("pulse scale reduced but visible"), PulseScale(true) > 0.30f && PulseScale(true) < 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2DangerAudioLanguageTest, "WS2.Audio.DangerLanguage.Cues",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2DangerAudioLanguageTest::RunTest(const FString& Parameters)
{
	using namespace WS2Audio;
	TArray<TArray<int16>> UniqueFirstTakes;
	for (int32 Index = 0; Index < WS2Danger::KindCount; ++Index)
	{
		const WS2Danger::EKind Kind = static_cast<WS2Danger::EKind>(Index);
		const ESfx Cue = DangerCue(Kind);
		TestTrue(TEXT("cue is a danger cue"), IsDangerCue(Cue));
		TestFalse(TEXT("danger cue is not a weapon shot cue"), Detail::IsWeaponCue(Cue));
		TestFalse(TEXT("danger cue is not a weapon hit cue"), Detail::IsWeaponHitCue(Cue));
		TestFalse(TEXT("danger cue is not a boss defeat cue"), IsBossDefeatCue(Cue));
		TestEqual(TEXT("cue name matches the shared danger table"), FString(Detail::CueName(Cue)),
			FString(WS2Danger::CueName(Kind)));
		TestTrue(TEXT("cue name is not unknown"), FString(Detail::CueName(Cue)) != TEXT("unknown"));
		TArray<TArray<int16>> Takes;
		for (int32 Variation = 0; Variation < Palette::VariationCount; ++Variation)
		{
			TArray<int16> Pcm;
			Palette::Generate(Cue, Variation, Pcm);
			int32 Peak = 0;
			for (const int16 Sample : Pcm)
			{
				Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Sample)));
			}
			TestTrue(*FString::Printf(TEXT("%s take %d is audible"), WS2Danger::CueName(Kind), Variation),
				Pcm.Num() > 0 && Peak >= 512);
			TestTrue(*FString::Printf(TEXT("%s take %d is short"), WS2Danger::CueName(Kind), Variation),
				Pcm.Num() <= FMath::RoundToInt(0.75f * Palette::SampleRate));
			TestFalse(*FString::Printf(TEXT("%s take %d differs from its other takes"), WS2Danger::CueName(Kind), Variation),
				Takes.Contains(Pcm));
			if (IsEnemyDangerCue(Cue))
			{
				TestTrue(*FString::Printf(TEXT("%s take %d is clearly louder than a normal cue"), WS2Danger::CueName(Kind), Variation),
					Peak >= FMath::RoundToInt(0.70f * 32767.f));
				TestTrue(*FString::Printf(TEXT("%s take %d has a full warning length"), WS2Danger::CueName(Kind), Variation),
					Pcm.Num() >= FMath::RoundToInt(0.18f * Palette::SampleRate));
			}
			Takes.Add(MoveTemp(Pcm));
		}
		TestFalse(*FString::Printf(TEXT("%s sounds distinct from every earlier danger cue"), WS2Danger::CueName(Kind)),
			Takes.IsEmpty() || UniqueFirstTakes.Contains(Takes[0]));
		if (!Takes.IsEmpty())
		{
			UniqueFirstTakes.Add(Takes[0]);
		}
	}
	bool bEnemyCuesMatch = true;
	bool bBossCuesMatch = true;
	for (int32 Index = 0; Index < WS2Danger::KindCount; ++Index)
	{
		const WS2Danger::EKind Kind = static_cast<WS2Danger::EKind>(Index);
		const ESfx Cue = DangerCue(Kind);
		bEnemyCuesMatch &= IsEnemyDangerCue(Cue) == !WS2Danger::Style(Kind).bBoss;
		bBossCuesMatch &= IsBossDangerCue(Cue) == WS2Danger::Style(Kind).bBoss;
	}
	TestTrue(TEXT("the seven non-boss danger cues form the enemy warning family"), bEnemyCuesMatch);
	TestTrue(TEXT("the nine boss danger cues stay in the boss family"), bBossCuesMatch);
	TestEqual(TEXT("crowd playback gain stays at default with the option off"),
		CrowdSfxVolume(ESfx::DangerMeleeRunner, false), 0.42f);
	TestTrue(TEXT("enemy danger cues play louder with the option on"),
		CrowdSfxVolume(ESfx::DangerMeleeRunner, true) > 0.55f && CrowdSfxVolume(ESfx::DangerExploder, true) > 0.55f);
	TestEqual(TEXT("boss danger cues keep their playback gain with the option on"),
		CrowdSfxVolume(ESfx::DangerBossRing, true), 0.42f);
	TestEqual(TEXT("other cues keep their playback gain with the option on"),
		CrowdSfxVolume(ESfx::Shop, true), 0.42f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2DangerLanguageRuntimeTest, "WS2.Visual.DangerLanguage.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2DangerLanguageRuntimeTest::RunTest(const FString& Parameters)
{
	using WS2Danger::EKind;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Player = World->SpawnActor<AWS2PlayerPawn>();
	AWS2GameState* State = World->SpawnActor<AWS2GameState>();
	if (State)
	{
		World->SetGameState(State);
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Runner = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("runner")) : nullptr;
	const WS2::FEnemyDef* ShooterDef = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("shooter")) : nullptr;
	const WS2::FEnemyDef* SpitterDef = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("spitter")) : nullptr;
	const WS2::FEnemyDef* MortarDef = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("mortar")) : nullptr;
	const WS2::FEnemyDef* ExploderDef = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("exploder")) : nullptr;
	const WS2::FEnemyDef* SentinelDef = Db.EnsureLoaded() ? Db.FindEnemy(TEXT("sentinel")) : nullptr;
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd)
		|| !TestNotNull(TEXT("player"), Player) || !TestNotNull(TEXT("game state"), State)
		|| !TestNotNull(TEXT("runner def"), Runner)
		|| !TestNotNull(TEXT("sentinel def"), SentinelDef)
		|| !TestNotNull(TEXT("shooter def"), ShooterDef) || !TestNotNull(TEXT("spitter def"), SpitterDef)
		|| !TestNotNull(TEXT("mortar def"), MortarDef) || !TestNotNull(TEXT("exploder def"), ExploderDef))
	{
		World->DestroyWorld(false);
		return false;
	}
	Arena->Blocks.Reset();
	const FVector2D Center = Arena->GetCenter();
	const FVector2D PlayerArena = Center + FVector2D(300.f, 0.f);
	// GetArenaPos() falls back to the pawn position in a standalone test world.
	Player->SetActorLocation(FVector(PlayerArena.X, PlayerArena.Y, 42.f));
	Player->MaxHp = 1000.f;
	Player->Hp = 1000.f;
	Player->bInvulnerable = true;
	Crowd->Init(Arena, Player, nullptr);
	const double Now = World->GetTimeSeconds();
	struct FDangerOptionGuard
	{
		bool bOriginal = WS2InterfaceStyle::EnemyDangerMarkersEnabled();
		~FDangerOptionGuard() { WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(bOriginal); }
	} DangerOptionGuard;
	WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(false);

	const FVector2D EnemyArena = Center + FVector2D(0.f, 0.f);
	const int32 RunnerSlot = Crowd->SpawnEnemy(*Runner, EnemyArena, false, true);
	if (!TestTrue(TEXT("runner spawned"), Crowd->Enemies.IsValidIndex(RunnerSlot)))
	{
		World->DestroyWorld(false);
		return false;
	}
	AWS2Crowd::FEnemy& RunnerEnemy = Crowd->Enemies[RunnerSlot];

	// Melee runner wind-up: state, snapshot and off-screen marker.
	FWS2MeleeCue Melee;
	Melee.Serial = 101;
	Melee.Kind = EWS2MeleeKind::Runner;
	Melee.Start = EnemyArena;
	Melee.End = EnemyArena + FVector2D(80.f, 0.f);
	Melee.HalfWidth = 22.f;
	Melee.StartedAt = static_cast<float>(Now - 0.1);
	Melee.ResolveAt = static_cast<float>(Now + 0.1);
	FWS2DangerTestAccess::AddMeleeCue(*Crowd, Melee);
	RunnerEnemy.MeleeSerial = 101;
	RunnerEnemy.MeleeKind = EWS2MeleeKind::Runner;
	FWS2DangerTestAccess::UpdateDanger(*Crowd, Now);
	TestEqual(TEXT("runner glow encoded"), static_cast<int32>(RunnerEnemy.DangerKind),
		static_cast<int32>(WS2Danger::Encode(EKind::MeleeRunner)));
	TestTrue(TEXT("runner progress is half-way"), RunnerEnemy.DangerProgress >= 100 && RunnerEnemy.DangerProgress <= 160);
	Crowd->UpdateNetSnapshot();
	const FWS2NetEnemy* RunnerRow = Crowd->NetEnemies.Rows.FindByPredicate(
		[Life = RunnerEnemy.Life](const FWS2NetEnemy& Row) { return Row.Life == Life; });
	if (TestNotNull(TEXT("runner row replicated"), RunnerRow))
	{
		TestEqual(TEXT("snapshot carries danger kind"), static_cast<int32>(RunnerRow->DangerKind), static_cast<int32>(RunnerEnemy.DangerKind));
		TestEqual(TEXT("snapshot carries danger progress"), static_cast<int32>(RunnerRow->DangerProgress), static_cast<int32>(RunnerEnemy.DangerProgress));
		TestEqual(TEXT("status flags stay separate"), static_cast<int32>(RunnerRow->StatusFlags), 0);
	}
	TArray<FWS2DangerMarker> Markers;
	Crowd->GetDangerMarkers(Markers);
	TestFalse(TEXT("default: non-boss melee does not mark the ground or markers"), Markers.ContainsByPredicate([](const FWS2DangerMarker& Marker)
		{ return Marker.Kind == WS2Danger::Encode(EKind::MeleeRunner); }));
	WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(true);
	Crowd->GetDangerMarkers(Markers);
	TestTrue(TEXT("option on: melee wind-up marks the ground again"), Markers.ContainsByPredicate([](const FWS2DangerMarker& Marker)
		{ return Marker.Kind == WS2Danger::Encode(EKind::MeleeRunner); }));
	WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(false);

	// Shooter wind-ups map to bolt, spitter and burst.
	FWS2DangerTestAccess::ClearCues(*Crowd);
	RunnerEnemy.MeleeSerial = 0;
	const int32 ShooterSlot = Crowd->SpawnEnemy(*ShooterDef, Center + FVector2D(0.f, 120.f), false, true);
	if (TestTrue(TEXT("shooter spawned"), Crowd->Enemies.IsValidIndex(ShooterSlot)))
	{
		AWS2Crowd::FEnemy& Shooter = Crowd->Enemies[ShooterSlot];
		FWS2ShooterCue Shot;
		Shot.Serial = 102;
		Shot.Start = Shooter.Pos;
		Shot.End = Shooter.Pos + FVector2D(120.f, 0.f);
		Shot.StartedAt = static_cast<float>(Now - 0.1);
		Shot.FireAt = static_cast<float>(Now + 0.1);
		FWS2DangerTestAccess::AddShooterCue(*Crowd, Shot);
		Shooter.ShooterSerial = 102;
		FWS2DangerTestAccess::UpdateDanger(*Crowd, Now);
		TestEqual(TEXT("bolt wind-up kind"), static_cast<int32>(Shooter.DangerKind),
			static_cast<int32>(WS2Danger::Encode(EKind::RangedBolt)));
		FWS2DangerTestAccess::ClearCues(*Crowd);
		Shot.Serial = 103;
		Shot.bSpitter = true;
		Shot.BurstCount = 0;
		FWS2DangerTestAccess::AddShooterCue(*Crowd, Shot);
		Shooter.ShooterSerial = 103;
		FWS2DangerTestAccess::UpdateDanger(*Crowd, Now);
		TestEqual(TEXT("spitter wind-up kind"), static_cast<int32>(Shooter.DangerKind),
			static_cast<int32>(WS2Danger::Encode(EKind::RangedSpitter)));
		FWS2DangerTestAccess::ClearCues(*Crowd);
		Shot.Serial = 104;
		Shot.bSpitter = false;
		Shot.BurstCount = 8;
		FWS2DangerTestAccess::AddShooterCue(*Crowd, Shot);
		Shooter.ShooterSerial = 104;
		FWS2DangerTestAccess::UpdateDanger(*Crowd, Now);
		TestEqual(TEXT("burst wind-up kind"), static_cast<int32>(Shooter.DangerKind),
			static_cast<int32>(WS2Danger::Encode(EKind::RangedBurst)));
		WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(true);
		Crowd->GetDangerMarkers(Markers);
		TestTrue(TEXT("option on: shooter wind-up marks the ground again"), Markers.ContainsByPredicate([](const FWS2DangerMarker& Marker)
			{ return Marker.Kind == WS2Danger::Encode(EKind::RangedBurst); }));
		WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(false);
		Shooter.ShooterSerial = 0;
	}

	// Mortar wind-up and its ground target marker.
	FWS2DangerTestAccess::ClearCues(*Crowd);
	const int32 MortarSlot = Crowd->SpawnEnemy(*MortarDef, Center + FVector2D(-120.f, 120.f), false, true);
	if (TestTrue(TEXT("mortar spawned"), Crowd->Enemies.IsValidIndex(MortarSlot)))
	{
		AWS2Crowd::FEnemy& Mortar = Crowd->Enemies[MortarSlot];
		FWS2MortarCue Cue;
		Cue.Serial = 105;
		Cue.Start = Mortar.Pos;
		Cue.Target = PlayerArena;
		Cue.StartedAt = Now - 0.2;
		Cue.LaunchAt = Now + 0.2;
		Cue.ImpactAt = Now + 1.2;
		Cue.Radius = 74.f;
		FWS2DangerTestAccess::AddMortarCue(*Crowd, Cue);
		Mortar.MortarSerial = 105;
		FWS2DangerTestAccess::UpdateDanger(*Crowd, Now);
		TestEqual(TEXT("mortar wind-up kind"), static_cast<int32>(Mortar.DangerKind),
			static_cast<int32>(WS2Danger::Encode(EKind::Mortar)));
		Crowd->GetDangerMarkers(Markers);
		TestFalse(TEXT("default: non-boss mortar does not mark a ground target"), Markers.ContainsByPredicate([](const FWS2DangerMarker& Marker)
			{ return Marker.Kind == WS2Danger::Encode(EKind::Mortar); }));
		WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(true);
		Crowd->GetDangerMarkers(Markers);
		TestTrue(TEXT("option on: mortar wind-up marks the target ground again"), Markers.ContainsByPredicate([](const FWS2DangerMarker& Marker)
			{ return Marker.Kind == WS2Danger::Encode(EKind::Mortar); }));
		WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(false);
		Mortar.MortarSerial = 0;
	}

	// Exploder warning triggers before contact and is visible in markers.
	FWS2DangerTestAccess::ClearCues(*Crowd);
	const int32 ExploderSlot = Crowd->SpawnEnemy(*ExploderDef, Player->GetArenaPos() + FVector2D(150.f, 0.f), false, true);
	if (TestTrue(TEXT("exploder spawned"), Crowd->Enemies.IsValidIndex(ExploderSlot)))
	{
		AWS2Crowd::FEnemy& Exploder = Crowd->Enemies[ExploderSlot];
		FWS2DangerTestAccess::UpdateDanger(*Crowd, Now);
		TestEqual(TEXT("exploder pre-warning kind"), static_cast<int32>(Exploder.DangerKind),
			static_cast<int32>(WS2Danger::Encode(EKind::Exploder)));
		TestTrue(TEXT("exploder warning announced once"), Exploder.bExploderAnnounced);
		Crowd->GetDangerMarkers(Markers);
		TestFalse(TEXT("default: exploder does not draw a ground blast marker"), Markers.ContainsByPredicate([](const FWS2DangerMarker& Marker)
			{ return Marker.Kind == WS2Danger::Encode(EKind::Exploder); }));
		WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(true);
		Crowd->GetDangerMarkers(Markers);
		TestTrue(TEXT("option on: exploder pre-warning marks the blast area again"), Markers.ContainsByPredicate([](const FWS2DangerMarker& Marker)
			{ return Marker.Kind == WS2Danger::Encode(EKind::Exploder); }));
		WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(false);
	}

	// Boss ability cue replicates into the cue list and marker list.
	FWS2DangerTestAccess::EmitCue(*Crowd, EKind::BossMend, Center, Center, 340.f, 0.95f);
	TestEqual(TEXT("boss ability danger cue emitted"), Crowd->GetDangerCues().Num(), 1);
	if (!Crowd->GetDangerCues().IsEmpty())
	{
		TestEqual(TEXT("boss ability cue carries encoded kind"), static_cast<int32>(Crowd->GetDangerCues()[0].Kind),
			static_cast<int32>(WS2Danger::Encode(EKind::BossMend)));
	}
	Crowd->GetDangerMarkers(Markers);
	TestTrue(TEXT("danger markers include boss mend"), Markers.ContainsByPredicate([](const FWS2DangerMarker& Marker)
		{ return Marker.Kind == WS2Danger::Encode(EKind::BossMend); }));
	TestFalse(TEXT("only boss kinds reach the shared marker list"), Markers.ContainsByPredicate([](const FWS2DangerMarker& Marker)
		{ WS2Danger::EKind Kind = WS2Danger::EKind::Count; return !WS2Danger::Decode(Marker.Kind, Kind) || !WS2Danger::Style(Kind).bBoss; }));

	// --- Real trigger paths: the systems must emit cues themselves, not only test fixtures ---
	// Melee wind-up from UpdateEnemyMelee.
	FWS2DangerTestAccess::ClearCues(*Crowd);
	RunnerEnemy.MeleeSerial = 0;
	RunnerEnemy.MeleeKind = EWS2MeleeKind::Runner;
	RunnerEnemy.MeleeReadyAt = 0.f;
	RunnerEnemy.Pos = PlayerArena + FVector2D(-18.f, 0.f);
	TestTrue(TEXT("real melee wind-up starts"), FWS2DangerTestAccess::UpdateMelee(*Crowd, RunnerEnemy, Player, static_cast<float>(Now)));
	TestTrue(TEXT("real melee created serial"), RunnerEnemy.MeleeSerial != 0);
	FWS2DangerTestAccess::UpdateDanger(*Crowd, Now);
	TestEqual(TEXT("real melee glow kind"), static_cast<int32>(RunnerEnemy.DangerKind),
		static_cast<int32>(WS2Danger::Encode(EKind::MeleeRunner)));
	RunnerEnemy.MeleeSerial = 0;

	// Shooter, spitter and burst wind-ups from UpdateEnemyShooter.
	for (int32 Variant = 0; Variant < 3; ++Variant)
	{
		FWS2DangerTestAccess::ClearCues(*Crowd);
		const WS2::FEnemyDef* ShotDef = Variant == 2 ? SentinelDef : (Variant == 1 ? SpitterDef : ShooterDef);
		const FVector2D ShotPos = PlayerArena + FVector2D(-150.f, 20.f * Variant);
		const int32 ShotSlot = Crowd->SpawnEnemy(*ShotDef, ShotPos, false, true);
		if (TestTrue(TEXT("real shooter spawned"), Crowd->Enemies.IsValidIndex(ShotSlot)))
		{
			AWS2Crowd::FEnemy& ShotEnemy = Crowd->Enemies[ShotSlot];
			ShotEnemy.FireTimer = 0.f;
			ShotEnemy.ShooterSerial = 0;
			const float ShotNow = static_cast<float>(Now + 1.0 + Variant * 0.6);
			TestTrue(TEXT("real shooter wind-up starts"), FWS2DangerTestAccess::UpdateShooter(*Crowd, ShotEnemy, Player, ShotNow));
			TestTrue(TEXT("real shooter created serial"), ShotEnemy.ShooterSerial != 0);
			FWS2DangerTestAccess::UpdateDanger(*Crowd, ShotNow);
			const EKind Wanted = Variant == 2 ? EKind::RangedBurst : (Variant == 1 ? EKind::RangedSpitter : EKind::RangedBolt);
			TestEqual(TEXT("real shooter glow kind"), static_cast<int32>(ShotEnemy.DangerKind),
				static_cast<int32>(WS2Danger::Encode(Wanted)));
		}
	}

	// Mortar wind-up from UpdateEnemyMortar.
	FWS2DangerTestAccess::ClearCues(*Crowd);
	const int32 RealMortarSlot = Crowd->SpawnEnemy(*MortarDef, PlayerArena + FVector2D(-160.f, 80.f), false, true);
	if (TestTrue(TEXT("real mortar spawned"), Crowd->Enemies.IsValidIndex(RealMortarSlot)))
	{
		AWS2Crowd::FEnemy& RealMortar = Crowd->Enemies[RealMortarSlot];
		RealMortar.FireTimer = 0.f;
		RealMortar.MortarSerial = 0;
		const double MortarNow = Now + 3.0;
		TestTrue(TEXT("real mortar wind-up starts"), FWS2DangerTestAccess::UpdateMortar(*Crowd, RealMortar, Player, MortarNow));
		TestTrue(TEXT("real mortar created serial"), RealMortar.MortarSerial != 0);
		FWS2DangerTestAccess::UpdateDanger(*Crowd, MortarNow);
		TestEqual(TEXT("real mortar glow kind"), static_cast<int32>(RealMortar.DangerKind),
			static_cast<int32>(WS2Danger::Encode(EKind::Mortar)));
	}

	// Boss warnings cover all five styles through BeginBossWarning.
	const WS2::FBossDef* Kurhaus = Db.Bosses.FindByPredicate([](const WS2::FBossDef& Def) { return Def.Id == TEXT("kurhaus"); });
	const WS2::FBossDef* Nerobahn = Db.Bosses.FindByPredicate([](const WS2::FBossDef& Def) { return Def.Id == TEXT("nerobahn"); });
	if (TestNotNull(TEXT("kurhaus def"), Kurhaus) && TestNotNull(TEXT("nerobahn def"), Nerobahn))
	{
		const int32 BossSlot = Crowd->SpawnBoss(*Kurhaus, Center, 1.f, true, 1.f, -1.f);
		if (TestTrue(TEXT("boss spawned"), Crowd->Enemies.IsValidIndex(BossSlot)) && TestNotNull(TEXT("game state exists"), World->GetGameState<AWS2GameState>()))
		{
			AWS2Crowd::FEnemy& Boss = Crowd->Enemies[BossSlot];
			AWS2GameState* RunState = World->GetGameState<AWS2GameState>();
			FWS2DangerTestAccess::ClearCues(*Crowd);
			RunState->BossWarnings.Reset();
			TArray<EWS2BossWarningStyle> SeenStyles;
			for (const WS2::FBossDef& Def : Db.Bosses)
			{
				for (int32 PhaseIndex = 0; PhaseIndex < Def.Phases.Num(); ++PhaseIndex)
				{
					Boss.BossIndex = Db.Bosses.IndexOfByPredicate([&Def](const WS2::FBossDef& Row) { return Row.Id == Def.Id; });
					Boss.Phase = PhaseIndex;
					Boss.BossAbilityTimer = 0.f;
					Boss.BossAttack.Reset();
					Boss.ActiveBossCharge.Reset();
					FWS2DangerTestAccess::BeginBossWarning(*Crowd, Boss, Def, PlayerArena);
					if (TestTrue(TEXT("real boss warning started"), Boss.BossAttack.IsValid()))
					{
						const EWS2BossWarningStyle Style = Boss.BossAttack->Warning.Style;
						FWS2DangerTestAccess::UpdateDanger(*Crowd, Now);
						TestEqual(TEXT("real boss warning glow kind"), static_cast<int32>(Boss.DangerKind),
							static_cast<int32>(WS2Danger::Encode(WS2Danger::ForBossWarning(Style))));
						SeenStyles.AddUnique(Style);
					}
				}
			}
			TestEqual(TEXT("real boss warnings cover five styles"), SeenStyles.Num(), 5);
			TestFalse(TEXT("boss warnings reach the replicated state list"), RunState->BossWarnings.IsEmpty());
			TArray<FWS2DangerMarker> WarningMarkers;
			Crowd->GetDangerMarkers(WarningMarkers);
			for (const EWS2BossWarningStyle Style : SeenStyles)
			{
				const uint8 Code = WS2Danger::Encode(WS2Danger::ForBossWarning(Style));
				TestTrue(TEXT("boss warning markers carry every style"), WarningMarkers.ContainsByPredicate(
					[Code](const FWS2DangerMarker& Marker) { return Marker.Kind == Code; }));
			}
			RunState->BossWarnings.Reset();
			Boss.BossAttack.Reset();
			Boss.ActiveBossCharge.Reset();

			// Boss abilities emit a pre-cast ground shape plus a post-cast impact shape.
			const WS2BossAbilities::EAbility Wanted[4] = {
				WS2BossAbilities::EAbility::Bulwark, WS2BossAbilities::EAbility::Mend,
				WS2BossAbilities::EAbility::Blink, WS2BossAbilities::EAbility::Rally };
			const WS2::FBossDef* AbilityDefs[4] = { Kurhaus, Nerobahn, Kurhaus, Kurhaus };
			const int32 AbilityPhases[4] = { 0, 1, 2, 1 };
			for (int32 Index = 0; Index < 4; ++Index)
			{
				FWS2DangerTestAccess::ClearCues(*Crowd);
				const int32 AbilitySlot = Crowd->SpawnBoss(*AbilityDefs[Index], Center, 1.f, true, 1.f, -1.f);
				if (!TestTrue(TEXT("ability boss spawned"), Crowd->Enemies.IsValidIndex(AbilitySlot)))
				{
					continue;
				}
				AWS2Crowd::FEnemy& AbilityBoss = Crowd->Enemies[AbilitySlot];
				AbilityBoss.Phase = AbilityPhases[Index];
				AbilityBoss.BossAttack.Reset();
				AbilityBoss.ActiveBossCharge.Reset();
				AbilityBoss.BossAbilityTimer = WS2Danger::BossAbilityWindup * 0.5f;
				AbilityBoss.bBossAbilityAnnounced = false;
				FWS2DangerTestAccess::UpdateDanger(*Crowd, Now);
				const uint8 Code = WS2Danger::Encode(WS2Danger::ForBossAbility(Wanted[Index]));
				TestEqual(TEXT("boss ability wind-up glow kind"), static_cast<int32>(AbilityBoss.DangerKind), static_cast<int32>(Code));
				TestEqual(TEXT("boss ability pre-cast ground cue emitted"), Crowd->GetDangerCues().Num(), 1);
				if (!Crowd->GetDangerCues().IsEmpty())
				{
					const FWS2DangerCue& Preview = Crowd->GetDangerCues()[0];
					TestEqual(TEXT("pre-cast cue carries ability kind"), static_cast<int32>(Preview.Kind), static_cast<int32>(Code));
					TestTrue(TEXT("pre-cast cue is active before cast"), Preview.EndsAt > Preview.StartedAt);
					if (Wanted[Index] == WS2BossAbilities::EAbility::Blink)
					{
						TestTrue(TEXT("blink pre-cast marks a landing preview"), FVector::Dist2D(Preview.Target, Preview.Origin) > 4.f);
					}
				}
				AbilityBoss.BossAbilityTimer = 0.f;
				TestTrue(TEXT("boss ability resolves"), FWS2DangerTestAccess::TryBossAbility(*Crowd, AbilityBoss, AbilitySlot, *AbilityDefs[Index], PlayerArena));
				TestTrue(TEXT("boss ability post-cast ground cue emitted"), Crowd->GetDangerCues().Num() >= 2);
			}
		}
	}

	World->DestroyWorld(false);
	return true;
}
#endif
