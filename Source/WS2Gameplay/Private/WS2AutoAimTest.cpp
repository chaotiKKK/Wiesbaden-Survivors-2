#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "UObject/UnrealType.h"
#include "Misc/AutomationTest.h"
#include "WS2Arena.h"
#include "WS2AutoAim.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2PlayerPawn.h"
#include "WS2WeaponComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2AutoAimTest, "WS2.Combat.AutoAim",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

namespace
{
	void SetAutoAimGameModeObjectProperty(AWS2GameMode* Mode, const TCHAR* Name, UObject* Value)
	{
		if (FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Mode->GetClass(), FName(Name)))
		{
			Property->SetObjectPropertyValue_InContainer(Mode, Value);
		}
	}
}

bool FWS2AutoAimTest::RunTest(const FString& Parameters)
{
	using namespace WS2AutoAim;

	const auto MakeCandidate = [](int32 Index, float Distance, bool bElite = false, bool bBoss = false,
		float Hp = 100.f, float MaxHp = 100.f, float ExtraBonus = 0.f)
	{
		FWS2AutoAimCandidate Candidate;
		Candidate.Index = Index;
		Candidate.Life = static_cast<uint64>(Index + 1);
		Candidate.Distance = Distance;
		Candidate.Hp = Hp;
		Candidate.MaxHp = MaxHp;
		Candidate.ExtraBonus = ExtraBonus;
		Candidate.bElite = bElite;
		Candidate.bBoss = bBoss;
		return Candidate;
	};
	const auto SelectFresh = [this](const TArray<FWS2AutoAimCandidate>& Candidates, const TCHAR* Label, int32 ExpectedIndex)
	{
		FWS2AutoAimState State;
		const FWS2AutoAimSelection Selection = Select(Candidates, State, 0.0);
		TestTrue(Label, Candidates.IsValidIndex(Selection.CandidateIndex)
			&& Candidates[Selection.CandidateIndex].Index == ExpectedIndex);
		return State;
	};

	// Priority bonuses: boss 120 px, elite 80 px, under 25 % HP 40 px.
	{
		TArray<FWS2AutoAimCandidate> Candidates;
		Candidates.Add(MakeCandidate(0, 200.f));
		Candidates.Add(MakeCandidate(1, 260.f, true, false));
		SelectFresh(Candidates, TEXT("elite wins inside the value window"), 1);
	}
	{
		TArray<FWS2AutoAimCandidate> Candidates;
		Candidates.Add(MakeCandidate(0, 200.f));
		Candidates.Add(MakeCandidate(1, 250.f, true, false));
		Candidates.Add(MakeCandidate(2, 280.f, false, true));
		SelectFresh(Candidates, TEXT("boss wins over elite inside the value window"), 2);
	}
	{
		TArray<FWS2AutoAimCandidate> Candidates;
		Candidates.Add(MakeCandidate(0, 180.f));
		Candidates.Add(MakeCandidate(2, 200.f, false, false, 24.f, 100.f));
		SelectFresh(Candidates, TEXT("enemy below 25 % HP is preferred"), 2);
	}
	{
		TArray<FWS2AutoAimCandidate> Candidates;
		Candidates.Add(MakeCandidate(0, 180.f));
		Candidates.Add(MakeCandidate(2, 200.f, false, false, 25.f, 100.f));
		SelectFresh(Candidates, TEXT("exactly 25 % HP gets no low-HP bonus"), 0);
	}
	{
		TArray<FWS2AutoAimCandidate> Candidates;
		Candidates.Add(MakeCandidate(0, 300.f));
		Candidates.Add(MakeCandidate(1, 300.f, false, false, 10.f, 100.f));
		SelectFresh(Candidates, TEXT("equal value keeps the low-HP bonus"), 1);
	}
	TestTrue(TEXT("priority weights are fixed"),
		FMath::IsNearlyEqual(BossPriorityPx, 120.f) && FMath::IsNearlyEqual(ElitePriorityPx, 80.f)
		&& FMath::IsNearlyEqual(LowHpPriorityPx, 40.f) && FMath::IsNearlyEqual(LowHpFraction, 0.25f));

	// Hysteresis: 15 % value advantage and 0.15 s minimum interval.
	{
		TArray<FWS2AutoAimCandidate> Candidates;
		Candidates.Add(MakeCandidate(0, 460.f));
		FWS2AutoAimState State = SelectFresh(Candidates, TEXT("initial target acquired"), 0);
		TestEqual(TEXT("initial acquisition records the switch time"), State.LastSwitchAt, 0.0);
		Candidates.Add(MakeCandidate(1, 360.f));
		FWS2AutoAimSelection Selection = Select(Candidates, State, 1.0);
		TestTrue(TEXT("less than 15 % better does not switch even after the interval"),
			Candidates[Selection.CandidateIndex].Index == 0);

		Candidates[1].Distance = 330.f; // current value 400, threshold 340
		Selection = Select(Candidates, State, 0.10);
		TestTrue(TEXT("better target waits for the 0.15 s switch interval"),
			Candidates[Selection.CandidateIndex].Index == 0);
		Selection = Select(Candidates, State, 0.151);
		TestTrue(TEXT("clearly better target switches after 0.15 s"),
			Candidates[Selection.CandidateIndex].Index == 1 && Selection.bSwitched);
		TestEqual(TEXT("switch updates the switch time"), State.LastSwitchAt, 0.151);
	}
	{
		TArray<FWS2AutoAimCandidate> Candidates;
		Candidates.Add(MakeCandidate(0, 300.f));
		FWS2AutoAimState State = SelectFresh(Candidates, TEXT("current target before invalidation"), 0);
		TArray<FWS2AutoAimCandidate> Next;
		Next.Add(MakeCandidate(1, 400.f));
		const FWS2AutoAimSelection Selection = Select(Next, State, 0.01);
		TestTrue(TEXT("dead or hidden current target is replaced immediately"),
			Next.IsValidIndex(Selection.CandidateIndex) && Next[Selection.CandidateIndex].Index == 1
			&& State.TargetIndex == 1);
	}

	// One salvo holds the target until the lock ends.
	{
		TArray<FWS2AutoAimCandidate> Candidates;
		Candidates.Add(MakeCandidate(0, 300.f));
		FWS2AutoAimState State = SelectFresh(Candidates, TEXT("salvo starts on target 0"), 0);
		State.LockForSalvo(0.0, SalvoLockSeconds);
		Candidates.Add(MakeCandidate(1, 10.f));
		FWS2AutoAimSelection Selection = Select(Candidates, State, 0.10);
		TestTrue(TEXT("a salvo keeps its target even for a much closer enemy"),
			Candidates[Selection.CandidateIndex].Index == 0);
		Selection = Select(Candidates, State, 0.25);
		TestTrue(TEXT("after the salvo lock a better target can be picked"),
			Candidates[Selection.CandidateIndex].Index == 1);
	}

	// World checks: line of sight blocks selection and firing.
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World)) return false;
	AWS2GameState* Net = World->SpawnActor<AWS2GameState>();
	if (!TestNotNull(TEXT("game state"), Net))
	{
		World->DestroyWorld(false);
		return false;
	}
	World->SetGameState(Net);
	UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
	World->SetGameInstance(GameInstance);
	World->GetWorldSettings()->DefaultGameMode = AWS2GameMode::StaticClass();
	World->SetGameMode(FURL());
	AWS2GameMode* Mode = World->GetAuthGameMode<AWS2GameMode>();
	if (!TestNotNull(TEXT("game mode"), Mode))
	{
		World->DestroyWorld(false);
		return false;
	}
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>();
	SetAutoAimGameModeObjectProperty(Mode, TEXT("Arena"), Arena);
	SetAutoAimGameModeObjectProperty(Mode, TEXT("Crowd"), Crowd);
	WS2::FDatabase& Database = WS2::FDatabase::Get();
	const WS2::FEnemyDef* Walker = Database.EnsureLoaded() ? Database.FindEnemy(TEXT("walker")) : nullptr;
	if (!TestNotNull(TEXT("arena"), Arena) || !TestNotNull(TEXT("crowd"), Crowd)
		|| !TestNotNull(TEXT("game mode"), Mode) || !TestNotNull(TEXT("pawn"), Pawn)
		|| !TestNotNull(TEXT("walker definition"), Walker))
	{
		World->DestroyWorld(false);
		return false;
	}
	TestTrue(TEXT("game mode uses the test arena and crowd"), Mode->GetArena() == Arena && Mode->GetCrowd() == Crowd);
	Arena->Blocks.Reset();
	Crowd->Init(Arena, Pawn, Mode);
	const FVector2D Center = Arena->GetCenter();
	Pawn->SetActorLocation(FVector(Arena->ArenaToWorld(Center), 42.0));
	const FVector2D From = Pawn->GetArenaPos();
	AWS2Arena::FBlock Wall;
	Wall.Min = From + FVector2D(120.0, -80.0);
	Wall.Max = From + FVector2D(150.0, 80.0);
	Arena->Blocks.Add(Wall);
	const int32 BlockedSlot = Crowd->SpawnEnemy(*Walker, From + FVector2D(300.0, 0.0), false, true);
	if (!TestTrue(TEXT("blocked enemy spawned"), Crowd->GetEnemies().IsValidIndex(BlockedSlot)))
	{
		World->DestroyWorld(false);
		return false;
	}
	FWS2AutoAimState WorldState;
	FVector2D AimPoint = FVector2D::ZeroVector;
	TestFalse(TEXT("an enemy behind cover is not targeted"),
		Crowd->FindAutoAimTarget(From, 470.f, 9.f, false, WorldState, AimPoint, nullptr, 0.0));

	UWS2WeaponComponent* Weapon = NewObject<UWS2WeaponComponent>(Pawn);
	Weapon->OwnerPawn = Pawn;
	Weapon->GameMode = Mode;
	Weapon->SetWeapon(TEXT("pistol"), 0);
	TestFalse(TEXT("no shot without line of sight"), Weapon->FireProofOnce());
	TestEqual(TEXT("a blocked shot spawns no projectile"), Crowd->GetProjectileCount(), 0);

	const int32 VisibleSlot = Crowd->SpawnEnemy(*Walker, From + FVector2D(0.0, 220.0), false, true);
	if (!TestTrue(TEXT("visible enemy spawned"), Crowd->GetEnemies().IsValidIndex(VisibleSlot)))
	{
		World->DestroyWorld(false);
		return false;
	}
	TestTrue(TEXT("the visible enemy is selected when the nearer one is behind cover"),
		Crowd->FindAutoAimTarget(From, 470.f, 9.f, false, WorldState, AimPoint, nullptr, 0.1)
		&& AimPoint.Equals(Crowd->GetEnemies()[VisibleSlot].Pos, 0.01));
	TestTrue(TEXT("a visible target fires a shot"), Weapon->FireProofOnce());
	TestTrue(TEXT("the visible shot spawns a projectile"), Crowd->GetProjectileCount() > 0);

	World->DestroyWorld(false);
	return true;
}
#endif
