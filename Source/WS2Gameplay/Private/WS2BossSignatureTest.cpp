#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2AudioMix.h"
#include "WS2AudioPalette.h"
#include "WS2BossSignatures.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameState.h"
#include "WS2PlayerPawn.h"
#include "WS2RunState.h"

struct FWS2BossSignatureTestAccess
{
	static TArray<AWS2Crowd::FEnemy>& Enemies(AWS2Crowd& Crowd) { return Crowd.Enemies; }
	static TArray<FWS2NetEnemy>& NetRows(AWS2Crowd& Crowd) { return Crowd.NetEnemies.Rows; }
	static void UpdateBoss(AWS2Crowd& Crowd, AWS2Crowd::FEnemy& Enemy, int32 Slot, float Dt, const FVector2D& PlayerPos)
	{
		Crowd.UpdateBoss(Enemy, Slot, Dt, PlayerPos);
	}
	static void UpdateEnemies(AWS2Crowd& Crowd, float Dt) { Crowd.UpdateEnemies(Dt); }
	static void UpdateNetSnapshot(AWS2Crowd& Crowd) { Crowd.UpdateNetSnapshot(); }
	static void SetElapsed(AWS2Crowd& Crowd, float Time) { Crowd.ElapsedTime = Time; }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossSignatureCatalogTest, "WS2.Visual.BossSignatures.CatalogAndAudio",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossSignatureCatalogTest::RunTest(const FString& Parameters)
{
	using namespace WS2BossSignatures;
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loaded"), Db.EnsureLoaded()))
	{
		return false;
	}
	FString ValidationError;
	TestTrue(*FString::Printf(TEXT("signature table validates: %s"), *ValidationError),
		Validate(&ValidationError) && ValidationError.IsEmpty());
	TestEqual(TEXT("every boss has a signature"), Db.Bosses.Num(), SignatureCount);

	TSet<uint8> Motions;
	TSet<uint8> Emblems;
	TSet<FString> CueNames;
	TArray<TArray<int16>> Takes;
	for (int32 Index = 0; Index < SignatureCount; ++Index)
	{
		const FSignature& Signature = At(Index);
		TestFalse(TEXT("motion is registered once"), Motions.Contains(static_cast<uint8>(Signature.Motion)));
		Motions.Add(static_cast<uint8>(Signature.Motion));
		TestFalse(TEXT("emblem is registered once"), Emblems.Contains(static_cast<uint8>(Signature.Emblem)));
		Emblems.Add(static_cast<uint8>(Signature.Emblem));

		const WS2Audio::ESfx Sfx = WS2Audio::BossSignatureCue(Signature.CueSlot);
		TestTrue(TEXT("cue slot maps to a boss signature cue"), WS2Audio::IsBossSignatureCue(Sfx));
		TestFalse(TEXT("boss signature cue is not a danger cue"), WS2Audio::IsDangerCue(Sfx));
		const FString TraceName(WS2Audio::Detail::CueName(Sfx));
		TestEqual(TEXT("audio trace name matches the signature table"), TraceName, FString(Signature.CueName));
		TestTrue(TEXT("audio trace name identifies a boss signature"), TraceName.StartsWith(TEXT("boss_sig_")));
		TestFalse(TEXT("audio trace name is unique"), CueNames.Contains(TraceName));
		CueNames.Add(TraceName);

		for (int32 Variation = 0; Variation < WS2Audio::Palette::VariationCount; ++Variation)
		{
			TArray<int16> Pcm;
			WS2Audio::Palette::Generate(Sfx, Variation, Pcm);
			int32 Peak = 0;
			for (const int16 Sample : Pcm)
			{
				Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Sample)));
			}
			TestTrue(*FString::Printf(TEXT("%s take %d is audible"), *TraceName, Variation), !Pcm.IsEmpty() && Peak >= 512);
			TestTrue(*FString::Printf(TEXT("%s take %d is a short one-shot"), *TraceName, Variation),
				static_cast<float>(Pcm.Num()) / WS2Audio::Palette::SampleRate <= 0.7f);
			TestFalse(*FString::Printf(TEXT("%s take %d is distinct from every other boss signature take"), *TraceName, Variation),
				Takes.Contains(Pcm));
			Takes.Add(MoveTemp(Pcm));
		}
	}
	TestEqual(TEXT("all eight motions are used"), Motions.Num(), SignatureCount);
	TestEqual(TEXT("all eight emblems are used"), Emblems.Num(), SignatureCount);

	// Movement curves: the pure direction function must differ for every pair
	// of bosses while keeping unit speed (same speed magnitude, new shape).
	for (int32 A = 0; A < SignatureCount; ++A)
	{
		for (int32 B = A + 1; B < SignatureCount; ++B)
		{
			float MaxGap = 0.f;
			for (int32 Sample = 0; Sample < 32; ++Sample)
			{
				const double Time = Sample * 0.11;
				const FVector2D DirA = MoveDirection(At(A), FVector2D(1.0, 0.0), Time);
				const FVector2D DirB = MoveDirection(At(B), FVector2D(1.0, 0.0), Time);
				TestTrue(TEXT("move direction keeps unit speed"), FMath::IsNearlyEqual(static_cast<float>(DirA.Size()), 1.f, 0.001f)
					&& FMath::IsNearlyEqual(static_cast<float>(DirB.Size()), 1.f, 0.001f));
				MaxGap = FMath::Max(MaxGap, FMath::Abs(static_cast<float>(DirA.Y - DirB.Y)));
			}
			TestTrue(*FString::Printf(TEXT("%s and %s follow different lateral patterns"),
				At(A).Id, At(B).Id), MaxGap > 0.05f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossSignatureRuntimeTest, "WS2.Visual.BossSignatures.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossSignatureRuntimeTest::RunTest(const FString& Parameters)
{
	using namespace WS2BossSignatures;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Player = World->SpawnActor<AWS2PlayerPawn>();
	AWS2GameState* NetState = World->SpawnActor<AWS2GameState>();
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd) ||
		!TestNotNull(TEXT("player"), Player) || !TestNotNull(TEXT("game state"), NetState))
	{
		World->DestroyWorld(false);
		return false;
	}
	World->SetGameState(NetState);
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loaded"), Db.EnsureLoaded()))
	{
		World->DestroyWorld(false);
		return false;
	}
	Arena->Blocks.Reset();
	const FVector2D Center = Arena->GetCenter();
	const FVector2D PlayerArena = Center + FVector2D(300.f, 0.f);
	Player->SetActorLocation(FVector(PlayerArena.X, PlayerArena.Y, 42.f));
	Player->MaxHp = 100000.f;
	Player->Hp = 100000.f;
	Player->bDown = false;
	Player->bInvulnerable = true;
	Crowd->Init(Arena, Player, nullptr);

	for (int32 BossIndex = 0; BossIndex < Db.Bosses.Num(); ++BossIndex)
	{
		const WS2::FBossDef& Def = Db.Bosses[BossIndex];
		const FSignature* Signature = ForBossIndex(BossIndex);
		if (!TestNotNull(*FString::Printf(TEXT("signature for %s"), *Def.Id), Signature))
		{
			continue;
		}

		// --- Real spawn path: signature arrival cue, replicated snapshot identity and HUD name. ---
		Crowd->ResetForRun();
		const FVector2D Start = Center + FVector2D(-250.f, 0.f);
		const int32 Slot = Crowd->SpawnBoss(Def, Start, 1.f, true, 1.f, -1.f);
		if (!TestTrue(*FString::Printf(TEXT("%s spawned"), *Def.Id),
			FWS2BossSignatureTestAccess::Enemies(*Crowd).IsValidIndex(Slot)))
		{
			continue;
		}
		TArray<AWS2Crowd::FEnemy>& Enemies = FWS2BossSignatureTestAccess::Enemies(*Crowd);
		AWS2Crowd::FEnemy& Boss = Enemies[Slot];
		TestEqual(TEXT("boss identity is preserved"), Boss.BossIndex, BossIndex);
		TestTrue(TEXT("boss flag is set"), Boss.bBoss);
		TestTrue(TEXT("base stats stay on the database values"),
			FMath::IsNearlyEqual(Boss.MaxHp, Def.Hp, 0.1f) && FMath::IsNearlyEqual(Boss.Speed, Def.Speed, 0.01f) &&
			FMath::IsNearlyEqual(Boss.Radius, Def.Radius, 0.01f) && FMath::IsNearlyEqual(Boss.Damage, Def.Dmg, 0.01f));

		const TConstArrayView<FWS2BossSignatureCue> SpawnCues = Crowd->GetBossSignatureCues();
		TestEqual(TEXT("spawn emits exactly one signature arrival cue"), SpawnCues.Num(), 1);
		if (SpawnCues.Num() == 1)
		{
			const FWS2BossSignatureCue& Cue = SpawnCues[0];
			TestEqual(TEXT("arrival cue names the boss"), static_cast<int32>(Cue.BossIndex), BossIndex);
			TestEqual(TEXT("arrival cue is an intro"), static_cast<int32>(Cue.Kind), 0);
			TestEqual(TEXT("arrival cue starts in phase zero"), static_cast<int32>(Cue.Phase), 0);
			TestTrue(TEXT("arrival cue has a serial"), Cue.Serial > 0);
			TestTrue(TEXT("arrival cue lasts for the signature intro"), Cue.EndsAt > Cue.StartedAt);
			const FVector2D CueWorld = Arena->ArenaToWorld(Start);
			TestTrue(TEXT("arrival cue sits at the boss origin"),
				FVector::Dist2D(Cue.Origin, FVector(CueWorld.X, CueWorld.Y, 0.f)) <= 0.1f);
		}
		TestEqual(TEXT("HUD reads the active boss signature name"), Crowd->GetActiveBossSignatureName(), FString(Signature->Name));

		FWS2BossSignatureTestAccess::UpdateNetSnapshot(*Crowd);
		const FWS2NetEnemy* Row = FWS2BossSignatureTestAccess::NetRows(*Crowd).FindByPredicate(
			[Life = Boss.Life](const FWS2NetEnemy& Candidate) { return Candidate.Life == Life; });
		if (TestNotNull(TEXT("boss row reaches the co-op snapshot"), Row))
		{
			TestTrue(TEXT("co-op row marks a boss"), Row->bBoss);
			TestEqual(TEXT("co-op row carries the boss index for signature rendering"), Row->BossIndex, BossIndex);
		}
		NetState->bBossAlive = true;
		NetState->BossName = Def.Name;
		NetState->BossSignatureName = Crowd->GetActiveBossSignatureName();
		FWS2RunState HudState;
		NetState->BuildHudState(0, HudState);
		TestEqual(TEXT("replicated state carries the signature name to the HUD"), HudState.BossSignatureName, FString(Signature->Name));

		// --- Real phase-change path: UpdateBoss emits a second, phase-specific pulse. ---
		TestTrue(TEXT("boss has a second phase"), Def.Phases.Num() >= 2);
		if (Def.Phases.Num() >= 2)
		{
			Boss.BossAttack.Reset();
			Boss.ActiveBossCharge.Reset();
			Boss.Hp = Boss.MaxHp * FMath::Max(Def.Phases[1].At - 0.02f, 0.01f);
			FWS2BossSignatureTestAccess::UpdateBoss(*Crowd, Boss, Slot, 0.01f, PlayerArena);
			TestTrue(TEXT("boss crossed into phase two"), Boss.Phase >= 1);
			const TConstArrayView<FWS2BossSignatureCue> PhaseCues = Crowd->GetBossSignatureCues();
			TestEqual(TEXT("phase change adds one signature cue"), PhaseCues.Num(), 2);
			if (PhaseCues.Num() >= 2)
			{
				const FWS2BossSignatureCue& Cue = PhaseCues.Last();
				TestEqual(TEXT("phase cue names the boss"), static_cast<int32>(Cue.BossIndex), BossIndex);
				TestEqual(TEXT("phase cue is a phase pulse"), static_cast<int32>(Cue.Kind), 1);
				TestEqual(TEXT("phase cue carries the new phase"), static_cast<int32>(Cue.Phase), Boss.Phase);
				TestTrue(TEXT("phase cue is newer than the intro"), Cue.Serial > SpawnCues[0].Serial);
				TestTrue(TEXT("phase cue lasts for the signature phase pulse"), Cue.EndsAt > Cue.StartedAt);
			}
		}

		// --- Real movement path: UpdateEnemies steers with the signature direction. ---
		Crowd->ResetForRun();
		Player->SetActorLocation(FVector(PlayerArena.X, PlayerArena.Y, 42.f));
		const int32 MoveSlot = Crowd->SpawnBoss(Def, Start, 1.f, true, 1.f, -1.f);
		if (!TestTrue(*FString::Printf(TEXT("%s movement slot"), *Def.Id),
			FWS2BossSignatureTestAccess::Enemies(*Crowd).IsValidIndex(MoveSlot)))
		{
			continue;
		}
		Enemies = FWS2BossSignatureTestAccess::Enemies(*Crowd);
		AWS2Crowd::FEnemy& Mover = Enemies[MoveSlot];
		Mover.FireTimer = 1000.f;
		Mover.BossAbilityTimer = 1000.f;
		Mover.BossAttack.Reset();
		Mover.ActiveBossCharge.Reset();
		const float SampleTime = 0.37f + BossIndex * 0.01f; // one shared time window, tiny stagger per boss
		FWS2BossSignatureTestAccess::SetElapsed(*Crowd, SampleTime);
		const float Dt = 0.05f;
		const FVector2D Before = Mover.Pos;
		const float SpeedBefore = Mover.Speed;
		FWS2BossSignatureTestAccess::UpdateEnemies(*Crowd, Dt);
		const FVector2D Delta = Mover.Pos - Before;
		const FVector2D ChaseDir = (PlayerArena - Before).GetSafeNormal();
		const FVector2D ExpectedDir = MoveDirection(*Signature, ChaseDir, SampleTime);
		const float ArenaSpeedMul = Def.Phases.IsValidIndex(0) && Def.Phases[0].ArenaState == TEXT("overdrive") ? 0.82f : 0.65f;
		const float ExpectedStep = SpeedBefore * ArenaSpeedMul * Dt;
		TestTrue(*FString::Printf(TEXT("%s moves with its signature direction"), *Def.Id),
			!Delta.IsNearlyZero() && Delta.GetSafeNormal().Equals(ExpectedDir, 0.01f));
		TestTrue(*FString::Printf(TEXT("%s keeps the unchanged boss speed"), *Def.Id),
			FMath::Abs(static_cast<float>(Delta.Size()) - ExpectedStep) <= 0.12f);
		TestTrue(TEXT("movement does not change the database speed"), FMath::IsNearlyEqual(Mover.Speed, Def.Speed, 0.01f));

		// ClearAll resets signature cues and the HUD name.
		Crowd->ClearAll();
		TestTrue(TEXT("clearing the run removes signature cues"), Crowd->GetBossSignatureCues().IsEmpty());
		TestTrue(TEXT("clearing the run empties the HUD signature name"), Crowd->GetActiveBossSignatureName().IsEmpty());
	}

	World->DestroyWorld(false);
	return true;
}
#endif
