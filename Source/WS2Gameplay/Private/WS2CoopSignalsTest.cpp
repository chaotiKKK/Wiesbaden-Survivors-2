#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "WS2Arena.h"
#include "WS2Audio.h"
#include "WS2AudioMix.h"
#include "WS2AudioPalette.h"
#include "WS2CoopSignals.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2Hud.h"
#include "WS2InterfaceStyle.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2RunState.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

struct FWS2CoopSignalsTestAccess
{
	static void EnsureMeshes(AWS2Crowd& Crowd) { Crowd.InitCoopSignalMeshes(); }
	static void Render(AWS2Crowd& Crowd) { Crowd.RenderCoopSignals(); }
	static double Now(AWS2Crowd& Crowd) { return Crowd.CoopSignalNow(); }
	static TArray<FWS2CoopSignalCue>& Cues(AWS2Crowd& Crowd) { return Crowd.CoopSignalCues; }
	static TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Meshes(AWS2Crowd& Crowd)
	{
		return Crowd.CoopSignalMeshes;
	}
	static void RebuildGrid(AWS2Crowd& Crowd) { Crowd.RebuildGrid(); }
	static void DisableAutoFire(AWS2PlayerPawn& Pawn)
	{
		for (UWS2WeaponComponent* Slot : Pawn.Weapons)
		{
			if (Slot)
			{
				Slot->SetAutoFireEnabled(false);
			}
		}
	}
	static void BuildVisual(AWS2PlayerPawn& Pawn) { Pawn.BuildVisual(); }
	static void PrepareMode(AWS2GameMode& Mode, AWS2GameState* Net, AWS2Crowd* Crowd, AWS2Arena* Arena,
		AWS2PlayerPawn* A, AWS2PlayerPawn* B, AWS2PlayerController* PC0, AWS2PlayerController* PC1)
	{
		Mode.NetState = Net;
		Mode.Crowd = Crowd;
		Mode.Arena = Arena;
		Mode.PlayerPawn = A;
		Mode.PlayerPawns = { A, B };
		Mode.ControllerPawns.Add(PC0, A);
		Mode.ControllerPawns.Add(PC1, B);
		Mode.bWorldReady = true;
		Mode.Director = NewObject<UWS2WaveDirector>(&Mode);
		Mode.AddInstanceComponent(Mode.Director);
		Mode.State.Materials = Mode.StartingMaterials;
	}
	static void UpdateNetState(AWS2GameMode& Mode) { Mode.UpdateNetState(); }
	static bool TryAbility(AWS2PlayerPawn& Pawn, AWS2GameMode& Mode, bool bPassive)
	{
		return Pawn.TryHeroAbility(Mode, bPassive);
	}
	static void StartEvade(AWS2PlayerPawn& Pawn, const FVector2D& Direction) { Pawn.BeginEvade(Direction); }
};

namespace
{
	struct FCoopTestWorldCleanup
	{
		UWorld* World = nullptr;
		~FCoopTestWorldCleanup()
		{
			if (World)
			{
				World->DestroyWorld(false);
			}
		}
	};

	struct FCoopReduceFlashGuard
	{
		bool bOriginal = WS2InterfaceStyle::ReduceFlashEnabled();
		~FCoopReduceFlashGuard()
		{
			WS2InterfaceStyle::SetReduceFlashEnabled(bOriginal);
		}
	};

	struct FCoopLowVisionGuard
	{
		bool bOriginal = WS2InterfaceStyle::LowVisionEnabled();
		~FCoopLowVisionGuard()
		{
			WS2InterfaceStyle::SetLowVisionEnabled(bOriginal);
		}
	};

	bool CoopSameColor(const FLinearColor& A, const FLinearColor& B)
	{
		return A.Equals(B, 0.002f);
	}

	bool CoopHasNetProperty(const UClass* Class, const TCHAR* Name)
	{
		if (!Class)
		{
			return false;
		}
		const FProperty* Property = Class->FindPropertyByName(FName(Name));
		return Property && Property->HasAnyPropertyFlags(CPF_Net);
	}

	float CoopMaxInstanceHeight(const TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Meshes)
	{
		float MaxHeight = 0.f;
		for (const UInstancedStaticMeshComponent* Mesh : Meshes)
		{
			if (!Mesh)
			{
				continue;
			}
			const int32 Count = Mesh->GetInstanceCount();
			for (int32 Index = 0; Index < Count; ++Index)
			{
				FTransform Transform;
				if (Mesh->GetInstanceTransform(Index, Transform, true))
				{
					MaxHeight = FMath::Max(MaxHeight, static_cast<float>(Transform.GetScale3D().Z));
				}
			}
		}
		return MaxHeight;
	}

	int32 CoopTotalInstances(const TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Meshes)
	{
		int32 Total = 0;
		for (const UInstancedStaticMeshComponent* Mesh : Meshes)
		{
			Total += Mesh ? Mesh->GetInstanceCount() : 0;
		}
		return Total;
	}

	struct FCoopTestGame
	{
		UWorld* World = nullptr;
		UGameInstance* GameInstance = nullptr;
		AWS2GameMode* Mode = nullptr;
		AWS2GameState* Net = nullptr;
		AWS2PlayerController* PC0 = nullptr;
		AWS2PlayerController* PC1 = nullptr;
		AWS2PlayerPawn* A = nullptr;
		AWS2PlayerPawn* B = nullptr;
		AWS2Arena* Arena = nullptr;
		AWS2Crowd* Crowd = nullptr;

		bool Setup(const FVector2D& OffsetA, const FVector2D& OffsetB)
		{
			const WS2::FArenaDef* ArenaDef = WS2::FDatabase::Get().FindArena(TEXT("innenstadt"));
			if (!ArenaDef)
			{
				return false;
			}
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World)
			{
				return false;
			}
			GameInstance = NewObject<UGameInstance>(GetTransientPackage());
			World->SetGameInstance(GameInstance);
			World->GetWorldSettings()->DefaultGameMode = AWS2GameMode::StaticClass();
			World->SetGameMode(FURL());
			Mode = World->GetAuthGameMode<AWS2GameMode>();
			Net = World->SpawnActor<AWS2GameState>();
			PC0 = World->SpawnActor<AWS2PlayerController>();
			PC1 = World->SpawnActor<AWS2PlayerController>();
			Arena = World->SpawnActor<AWS2Arena>();
			Crowd = World->SpawnActor<AWS2Crowd>();
			if (!Mode || !Net || !PC0 || !PC1 || !Arena || !Crowd)
			{
				return false;
			}
			World->SetGameState(Net);
			Arena->Configure(*ArenaDef);
			Arena->Blocks.Reset();
			const FVector2D Center = Arena->GetCenter();
			const FVector2D WorldA = Arena->ArenaToWorld(Center + OffsetA);
			const FVector2D WorldB = Arena->ArenaToWorld(Center + OffsetB);
			A = World->SpawnActor<AWS2PlayerPawn>(FVector(WorldA.X, WorldA.Y, 42.f), FRotator::ZeroRotator);
			B = World->SpawnActor<AWS2PlayerPawn>(FVector(WorldB.X, WorldB.Y, 42.f), FRotator::ZeroRotator);
			if (!A || !B)
			{
				return false;
			}
			FWS2CoopSignalsTestAccess::DisableAutoFire(*A);
			FWS2CoopSignalsTestAccess::DisableAutoFire(*B);
			PC0->Possess(A);
			PC1->Possess(B);
			A->HeroId = TEXT("leonidas");
			A->SelectedHeroId = TEXT("leonidas");
			A->ApplyHeroStats(TEXT("leonidas"));
			FWS2CoopSignalsTestAccess::BuildVisual(*A);
			B->HeroId = TEXT("sylvia");
			B->SelectedHeroId = TEXT("sylvia");
			B->ApplyHeroStats(TEXT("sylvia"));
			FWS2CoopSignalsTestAccess::BuildVisual(*B);
			Crowd->Init(Arena, A, Mode);
			Crowd->AddPlayer(B);
			FWS2CoopSignalsTestAccess::RebuildGrid(*Crowd);
			FWS2CoopSignalsTestAccess::PrepareMode(*Mode, Net, Crowd, Arena, A, B, PC0, PC1);
			Mode->StartRun();
			if (!Mode->IsRunStarted())
			{
				return false;
			}
			A->MaxHp = 1000.f;
			A->Hp = 1000.f;
			A->bInvulnerable = true;
			B->MaxHp = 1000.f;
			B->Hp = 1000.f;
			B->bInvulnerable = true;
			return true;
		}

		~FCoopTestGame()
		{
			if (World)
			{
				World->DestroyWorld(false);
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CoopSignalsCatalogTest,
	"WS2.Feel.CoopSignals.CatalogAndAudio",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CoopSignalsCatalogTest::RunTest(const FString&)
{
	using namespace WS2CoopSignals;
	FString ValidationError;
	TestTrue(*FString::Printf(TEXT("co-op signal table validates: %s"), *ValidationError),
		WS2CoopSignals::Validate(&ValidationError) && ValidationError.IsEmpty());
	TestEqual(TEXT("eight co-op signal kinds"), KindCount, 8);
	TestEqual(TEXT("four party slots"), SlotCount, 4);
	TestTrue(TEXT("down revive delay matches the real respawn timer"), FMath::IsNearlyEqual(DownReviveSeconds, 3.2f, 0.001f));
	for (int32 Index = 0; Index < KindCount; ++Index)
	{
		const EKind Kind = static_cast<EKind>(Index);
		TestTrue(TEXT("kind is valid"), IsValidKind(Kind) && IsValidKind(Index));
		const FStyle& Entry = Style(Kind);
		TestEqual(TEXT("table order matches kind"), static_cast<int32>(Entry.Kind), Index);
		TestEqual(TEXT("cue slot matches table order"), Entry.CueSlot, Index);
		TestEqual(TEXT("emblem matches kind"), static_cast<int32>(Entry.Emblem), Index);
		TestEqual(TEXT("style lookup matches"), StyleAt(Index).Id, Entry.Id);
		TestFalse(TEXT("id is set"), FString(Entry.Id).IsEmpty());
		TestFalse(TEXT("label is set"), FString(Entry.Label).IsEmpty());
		TestFalse(TEXT("cue name is set"), FString(Entry.CueName).IsEmpty());
	}
	TestFalse(TEXT("out-of-range kind is invalid"), IsValidKind(KindCount) || IsValidKind(-1));
	for (int32 Slot = 0; Slot < SlotCount; ++Slot)
	{
		const FLinearColor Color = SlotColor(Slot);
		TestTrue(TEXT("slot colour is opaque"), Color.A > 0.99f);
		for (int32 Other = 0; Other < Slot; ++Other)
		{
			TestFalse(TEXT("slot colours differ"), CoopSameColor(Color, SlotColor(Other)));
		}
	}

	// Shared player-facing text.
	TestEqual(TEXT("teammate downed headline"), BuildHeadline(EKind::Down, TEXT("Sylvia"), false),
		FString(TEXT("SYLVIA IST AUSGESCHALTET")));
	TestEqual(TEXT("own downed headline"), BuildHeadline(EKind::Down, TEXT("Leonidas"), true),
		FString(TEXT("DU BIST AUSGESCHALTET")));
	TestEqual(TEXT("downed subline names the delay"), BuildSubline(EKind::Down, FString()),
		FString(TEXT("WIEDERBELEBUNG IN 3.2 s")));
	TestEqual(TEXT("teammate revived headline"), BuildHeadline(EKind::Revive, TEXT("Leonidas"), false),
		FString(TEXT("LEONIDAS IST WIEDER DA")));
	TestEqual(TEXT("own revived headline"), BuildHeadline(EKind::Revive, TEXT("Leonidas"), true),
		FString(TEXT("DU BIST WIEDER DA")));
	TestEqual(TEXT("teammate ready headline"), BuildHeadline(EKind::Ready, TEXT("Sylvia"), false),
		FString(TEXT("SYLVIA IST BEREIT")));
	TestEqual(TEXT("own ready headline"), BuildHeadline(EKind::Ready, TEXT("Sylvia"), true),
		FString(TEXT("DU BIST BEREIT")));
	TestEqual(TEXT("ready subline"), BuildSubline(EKind::Ready, FString()), FString(TEXT("SHOP ABGESCHLOSSEN")));
	TestEqual(TEXT("own slap headline"), BuildHeadline(EKind::Slap, TEXT("Leonidas"), true),
		FString(TEXT("DU GIBST EINE SCHELLE")));
	TestEqual(TEXT("slap subline names the target"), BuildSubline(EKind::Slap, TEXT("Sylvia")),
		FString(TEXT("AN SYLVIA")));
	TestEqual(TEXT("slap subline without target"), BuildSubline(EKind::Slap, FString()),
		FString(TEXT("SCHELLE IM SHOP")));
	TestEqual(TEXT("ability headline"), BuildHeadline(EKind::Ability, TEXT("Leonidas"), false),
		FString(TEXT("LEONIDAS SETZT FÄHIGKEIT EIN")));
	TestEqual(TEXT("ability subline names the ability"), BuildSubline(EKind::Ability, TEXT("Löschstrahl")),
		FString(TEXT("Löschstrahl")));
	TestEqual(TEXT("zugabe ready headline"), BuildHeadline(EKind::ZugabeReady, TEXT("Leonidas"), false),
		FString(TEXT("LEONIDAS: ZUGABE BEREIT")));
	TestEqual(TEXT("zugabe headline"), BuildHeadline(EKind::Zugabe, TEXT("Leonidas"), false),
		FString(TEXT("LEONIDAS ZÜNDET ZUGABE")));
	TestEqual(TEXT("own zugabe headline"), BuildHeadline(EKind::Zugabe, TEXT("Leonidas"), true),
		FString(TEXT("DU ZÜNDEST ZUGABE")));
	TestEqual(TEXT("evade headline"), BuildHeadline(EKind::Evade, TEXT("Sylvia"), false),
		FString(TEXT("SYLVIA WEICHT PERFEKT AUS")));
	TestEqual(TEXT("empty subject falls back"), BuildHeadline(EKind::Down, FString(), false),
		FString(TEXT("MITSPIELER IST AUSGESCHALTET")));
	TestEqual(TEXT("party down state shows countdown"), BuildPartyState(true, 2.4f, false, false, false),
		FString(TEXT("K. O. · 2.4 s")));
	TestEqual(TEXT("party down state without countdown"), BuildPartyState(true, 0.f, false, false, false),
		FString(TEXT("K. O.")));
	TestEqual(TEXT("party ready state"), BuildPartyState(false, 0.f, true, false, true), FString(TEXT("BEREIT")));
	TestEqual(TEXT("party shop state"), BuildPartyState(false, 0.f, false, false, true), FString(TEXT("SHOP")));
	TestEqual(TEXT("party zugabe state"), BuildPartyState(false, 0.f, false, true, false), FString(TEXT("ZUGABE")));
	TestTrue(TEXT("party state outside shop and idle is empty"),
		BuildPartyState(false, 0.f, false, false, false).IsEmpty());
	TestEqual(TEXT("down marker label"), BuildDownMarkerLabel(1.2f), FString(TEXT("K. O. · 1.2 s")));

	// Reduced flash dims pulse and banner without hiding them.
	const float FullPulse = PulseEnvelope(0.5f, 1.f, false);
	const float ReducedPulse = PulseEnvelope(0.5f, 1.f, true);
	TestTrue(TEXT("pulse peaks at half duration"), FMath::IsNearlyEqual(FullPulse, 1.f, 0.01f));
	TestTrue(TEXT("reduced pulse keeps its scaled amplitude"),
		FMath::IsNearlyEqual(ReducedPulse, ReduceFlashPulseScale, 0.01f));
	TestTrue(TEXT("pulse starts and ends at zero"),
		PulseEnvelope(0.f, 1.f, false) <= 0.001f && PulseEnvelope(1.f, 1.f, false) <= 0.001f);
	TestTrue(TEXT("full banner is opaque mid-way"), FMath::IsNearlyEqual(BannerOpacity(0.5f, 1.f, false), 1.f, 0.01f));
	const float ReducedBanner = BannerOpacity(0.5f, 1.f, true);
	TestTrue(TEXT("reduced banner is dimmer but visible"),
		FMath::IsNearlyEqual(ReducedBanner, ReduceFlashBannerScale, 0.01f) && ReducedBanner > 0.4f);
	TestTrue(TEXT("expired banner is transparent"), BannerOpacity(0.f, 1.f, false) <= 0.001f);

	// Local audio filtering: own confirmation stays, recipient skips the slap cue.
	TestFalse(TEXT("own down cue is skipped"), ShouldPlayCueForLocal(EKind::Down, 0, INDEX_NONE, 0));
	TestTrue(TEXT("teammate down cue plays"), ShouldPlayCueForLocal(EKind::Down, 0, INDEX_NONE, 1));
	TestFalse(TEXT("own revive cue is skipped"), ShouldPlayCueForLocal(EKind::Revive, 0, INDEX_NONE, 0));
	TestTrue(TEXT("own ready cue plays"), ShouldPlayCueForLocal(EKind::Ready, 0, INDEX_NONE, 0));
	TestTrue(TEXT("teammate ready cue plays"), ShouldPlayCueForLocal(EKind::Ready, 0, INDEX_NONE, 1));
	TestTrue(TEXT("slap sender confirms with a cue"), ShouldPlayCueForLocal(EKind::Slap, 0, 1, 0));
	TestFalse(TEXT("slap target skips the shared cue"), ShouldPlayCueForLocal(EKind::Slap, 0, 1, 1));
	TestTrue(TEXT("third player hears the slap cue"), ShouldPlayCueForLocal(EKind::Slap, 0, 1, 2));
	TestFalse(TEXT("own ability cue is skipped"), ShouldPlayCueForLocal(EKind::Ability, 0, INDEX_NONE, 0));
	TestFalse(TEXT("own zugabe ready cue is skipped"), ShouldPlayCueForLocal(EKind::ZugabeReady, 0, INDEX_NONE, 0));
	TestFalse(TEXT("own zugabe cue is skipped"), ShouldPlayCueForLocal(EKind::Zugabe, 0, INDEX_NONE, 0));
	TestFalse(TEXT("own evade cue is skipped"), ShouldPlayCueForLocal(EKind::Evade, 0, INDEX_NONE, 0));
	TestTrue(TEXT("unknown local slot plays shared cues"), ShouldPlayCueForLocal(EKind::Ready, 0, 1, INDEX_NONE));
	TestFalse(TEXT("invalid cue kind never plays"), ShouldPlayCueForLocal(EKind::Count, 0, INDEX_NONE, 1));

	// Eight new short distinct cues, appended after the upgrade cues.
	TArray<TArray<int16>> Takes;
	const int32 FirstCue = static_cast<int32>(WS2Audio::ESfx::CoopSignalDown);
	for (int32 Index = 0; Index < KindCount; ++Index)
	{
		const WS2Audio::ESfx Sfx = WS2Audio::CoopSignalCue(Index);
		TestEqual(TEXT("cue mapping follows table order"), static_cast<int32>(Sfx), FirstCue + Index);
		TestTrue(TEXT("cue is a co-op signal cue"), WS2Audio::IsCoopSignalCue(Sfx));
		TestFalse(TEXT("cue is not an upgrade cue"), WS2Audio::IsUpgradeCue(Sfx));
		TestFalse(TEXT("cue is not a danger cue"), WS2Audio::IsDangerCue(Sfx));
		TestFalse(TEXT("cue is not a boss signature cue"), WS2Audio::IsBossSignatureCue(Sfx));
		const FString TraceName(WS2Audio::Detail::CueName(Sfx));
		TestEqual(TEXT("trace name matches the signal table"), TraceName, FString(StyleAt(Index).CueName));
		for (int32 Variation = 0; Variation < WS2Audio::Palette::VariationCount; ++Variation)
		{
			TArray<int16> Pcm;
			WS2Audio::Palette::Generate(Sfx, Variation, Pcm);
			int32 Peak = 0;
			for (const int16 Sample : Pcm)
			{
				Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Sample)));
			}
			TestTrue(*FString::Printf(TEXT("%s take %d is audible"), *TraceName, Variation),
				!Pcm.IsEmpty() && Peak >= 512);
			TestTrue(*FString::Printf(TEXT("%s take %d is a short one-shot"), *TraceName, Variation),
				static_cast<float>(Pcm.Num()) / WS2Audio::Palette::SampleRate <= 0.7f);
			TestFalse(*FString::Printf(TEXT("%s take %d is distinct"), *TraceName, Variation), Takes.Contains(Pcm));
			Takes.Add(MoveTemp(Pcm));
		}
	}

	// Replication wiring for signals, party rows and markers.
	TestTrue(TEXT("crowd cue array is replicated"), CoopHasNetProperty(AWS2Crowd::StaticClass(), TEXT("CoopSignalCues")));
	const TCHAR* NetFields[] = {
		TEXT("CoopSignalKind"), TEXT("CoopSignalSlot"), TEXT("CoopSignalSubject"),
		TEXT("CoopSignalDetail"), TEXT("CoopSignalTime"), TEXT("CoopSignalDuration")
	};
	for (const TCHAR* Field : NetFields)
	{
		TestTrue(*FString::Printf(TEXT("game state replicates %s"), Field),
			CoopHasNetProperty(AWS2GameState::StaticClass(), Field));
	}
	TestNotNull(TEXT("co-op player row has WorldPos"),
		FWS2CoopPlayer::StaticStruct()->FindPropertyByName(TEXT("WorldPos")));
	TestNotNull(TEXT("co-op player row has bZugabeReady"),
		FWS2CoopPlayer::StaticStruct()->FindPropertyByName(TEXT("bZugabeReady")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CoopSignalsWorldCueTest,
	"WS2.Feel.CoopSignals.WorldCueAndReduceFlash",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CoopSignalsWorldCueTest::RunTest(const FString&)
{
	using namespace WS2CoopSignals;
	if (!TestTrue(TEXT("database loaded"), WS2::FDatabase::Get().EnsureLoaded()))
	{
		return false;
	}
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	FCoopTestWorldCleanup WorldCleanup{ World };
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	AWS2PlayerPawn* Player = World->SpawnActor<AWS2PlayerPawn>();
	AWS2GameState* NetState = World->SpawnActor<AWS2GameState>();
	if (!TestTrue(TEXT("actors exist"), Arena && Crowd && Player && NetState))
	{
		return false;
	}
	World->SetGameState(NetState);
	NetState->bRunStarted = true;
	FCoopReduceFlashGuard FlashGuard;
	Arena->Blocks.Reset();
	const FVector2D Center = Arena->GetCenter();
	const FVector Origin(Center.X + 140.f, Center.Y - 90.f, 0.f);
	Crowd->Init(Arena, Player, nullptr);
	FWS2CoopSignalsTestAccess::EnsureMeshes(*Crowd);
	const auto& Meshes = FWS2CoopSignalsTestAccess::Meshes(*Crowd);
	if (!TestEqual(TEXT("co-op signal meshes were created"), Meshes.Num(), 1 + KindCount + SlotCount))
	{
		return false;
	}

	Crowd->EmitCoopSignalCue(EKind::Slap, 1, Origin);
	TArray<FWS2CoopSignalCue>& Cues = FWS2CoopSignalsTestAccess::Cues(*Crowd);
	if (!TestEqual(TEXT("slap cue was queued"), Cues.Num(), 1))
	{
		return false;
	}
	TestEqual(TEXT("cue kind"), static_cast<int32>(Cues[0].Kind), static_cast<int32>(EKind::Slap));
	TestEqual(TEXT("cue slot"), static_cast<int32>(Cues[0].Slot), 1);
	TestTrue(TEXT("cue origin matches"), FVector::Dist2D(Cues[0].Origin, Origin) < 1.0);
	TestTrue(TEXT("cue ends after start"), Cues[0].EndsAt > Cues[0].StartedAt && Cues[0].Serial > 0);

	const double Now = FWS2CoopSignalsTestAccess::Now(*Crowd);
	const float Half = (Cues[0].EndsAt - Cues[0].StartedAt) * 0.5f;
	Cues[0].StartedAt = static_cast<float>(Now) - Half;
	Cues[0].EndsAt = static_cast<float>(Now) + Half;

	WS2InterfaceStyle::SetReduceFlashEnabled(false);
	FWS2CoopSignalsTestAccess::Render(*Crowd);
	const float FullHeight = CoopMaxInstanceHeight(Meshes);
	TestTrue(TEXT("cue draws instances"), CoopTotalInstances(Meshes) > 0);
	TestTrue(TEXT("cue draws upright beams"), FullHeight > 0.6f);
	TestTrue(TEXT("cue uses its own kind layer"),
		Meshes.IsValidIndex(1 + static_cast<int32>(EKind::Slap)) && Meshes[1 + static_cast<int32>(EKind::Slap)]->GetInstanceCount() > 0);
	TestTrue(TEXT("cue uses its slot layer"),
		Meshes.IsValidIndex(1 + KindCount + 1) && Meshes[1 + KindCount + 1]->GetInstanceCount() > 0);

	WS2InterfaceStyle::SetReduceFlashEnabled(true);
	FWS2CoopSignalsTestAccess::Render(*Crowd);
	const float ReducedHeight = CoopMaxInstanceHeight(Meshes);
	TestTrue(TEXT("reduced flash keeps the cue visible"), CoopTotalInstances(Meshes) > 0);
	TestTrue(TEXT("reduced flash lowers the beams"), ReducedHeight > 0.1f && ReducedHeight < FullHeight * 0.72f);

	// Persistent floor markers: slot ring for every row, down ring and Zugabe pips.
	WS2InterfaceStyle::SetReduceFlashEnabled(false);
	Cues.Reset();
	FWS2CoopPlayer ReadyRow;
	ReadyRow.Slot = 0;
	ReadyRow.WorldPos = FVector(Origin.X + 180.f, Origin.Y, 0.f);
	ReadyRow.bZugabeReady = true;
	FWS2CoopPlayer DownRow;
	DownRow.Slot = 1;
	DownRow.WorldPos = FVector(Origin.X - 180.f, Origin.Y, 0.f);
	DownRow.bDown = true;
	DownRow.ReviveAt = Now + 1.6;
	NetState->Players = { ReadyRow, DownRow };
	FWS2CoopSignalsTestAccess::Render(*Crowd);
	TestTrue(TEXT("down marker draws its accent layer"),
		Meshes[1 + static_cast<int32>(EKind::Down)]->GetInstanceCount() > 0);
	TestTrue(TEXT("zugabe marker draws its accent layer"),
		Meshes[1 + static_cast<int32>(EKind::ZugabeReady)]->GetInstanceCount() > 0);
	TestTrue(TEXT("slot 0 ring is drawn"), Meshes[1 + KindCount + 0]->GetInstanceCount() > 0);
	TestTrue(TEXT("slot 1 ring is drawn"), Meshes[1 + KindCount + 1]->GetInstanceCount() > 0);

	// Solo runs keep their visual baseline; a finished run clears every marker.
	NetState->Players = { ReadyRow };
	NetState->Outcome = EWS2RunOutcome::Defeat;
	FWS2CoopSignalsTestAccess::Render(*Crowd);
	TestEqual(TEXT("finished run clears co-op world instances"), CoopTotalInstances(Meshes), 0);
	NetState->Outcome = EWS2RunOutcome::InProgress;
	NetState->Players = { ReadyRow, DownRow };
	FWS2CoopSignalsTestAccess::Render(*Crowd);
	TestTrue(TEXT("active co-op markers return after a new active state"),
		Meshes[1 + static_cast<int32>(EKind::Down)]->GetInstanceCount() > 0);
	NetState->Players = { ReadyRow };
	FWS2CoopSignalsTestAccess::Render(*Crowd);
	TestEqual(TEXT("solo roster draws no co-op markers"), CoopTotalInstances(Meshes), 0);

	Crowd->ClearAll();
	TestTrue(TEXT("ClearAll empties replicated cues"), Crowd->GetCoopSignalCues().IsEmpty());
	TestEqual(TEXT("ClearAll empties world instances"), CoopTotalInstances(Meshes), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CoopSignalsShopTest,
	"WS2.Feel.CoopSignals.ShopPaths",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CoopSignalsShopTest::RunTest(const FString&)
{
	using namespace WS2CoopSignals;
	if (!TestTrue(TEXT("database loaded"), WS2::FDatabase::Get().EnsureLoaded()))
	{
		return false;
	}
	FCoopTestGame Game;
	if (!TestTrue(TEXT("two-player shop world starts"), Game.Setup(FVector2D(-55.f, 0.f), FVector2D(55.f, 0.f))))
	{
		return false;
	}
	AWS2GameMode* Mode = Game.Mode;
	AWS2GameState* Net = Game.Net;
	AWS2PlayerPawn* A = Game.A;
	AWS2PlayerPawn* B = Game.B;
	AWS2Crowd* Crowd = Game.Crowd;

	FWS2CoopSignalsTestAccess::UpdateNetState(*Mode);
	if (!TestEqual(TEXT("net state has two rows"), Net->Players.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("row 0 belongs to Leonidas"), Net->Players[0].HeroName, FString(TEXT("Leonidas")));
	TestEqual(TEXT("row 1 belongs to Sylvia"), Net->Players[1].HeroName, FString(TEXT("Sylvia")));
	TestTrue(TEXT("row carries the pawn world position"),
		FVector::Dist2D(Net->Players[0].WorldPos, A->GetActorLocation()) < 1.0);
	TestFalse(TEXT("row starts without Zugabe"), Net->Players[0].bZugabeReady);

	Mode->OpenShop(false);
	if (!TestTrue(TEXT("real shop is open"), Mode->IsShopOpen()))
	{
		return false;
	}

	// Real SkipShop path for player A: Ready signal and party row state.
	const int32 RevA = Mode->PersonalShops.FindChecked(A).Revision;
	Mode->SkipShop(RevA, A);
	TestEqual(TEXT("A ready signal kind"), Mode->GetState().CoopSignalKind, static_cast<int32>(EKind::Ready));
	TestEqual(TEXT("A ready signal slot"), Mode->GetState().CoopSignalSlot, 0);
	TestEqual(TEXT("A ready signal subject"), Mode->GetState().CoopSignalSubject, FString(TEXT("Leonidas")));
	TestTrue(TEXT("A ready timer runs"), Mode->GetState().CoopSignalTime > 0.f
		&& FMath::IsNearlyEqual(Mode->GetState().CoopSignalDuration, Style(EKind::Ready).Duration));
	const TConstArrayView<FWS2CoopSignalCue> ReadyCues = Crowd->GetCoopSignalCues();
	if (!TestEqual(TEXT("A ready emits one world cue"), ReadyCues.Num(), 1))
	{
		return false;
	}
	TestEqual(TEXT("ready cue kind"), static_cast<int32>(ReadyCues[0].Kind), static_cast<int32>(EKind::Ready));
	TestEqual(TEXT("ready cue slot"), static_cast<int32>(ReadyCues[0].Slot), 0);
	TestTrue(TEXT("ready cue starts at A"), FVector::Dist2D(ReadyCues[0].Origin, A->GetActorLocation()) < 1.0);

	FWS2CoopSignalsTestAccess::UpdateNetState(*Mode);
	TestEqual(TEXT("net state copies the signal kind"), Net->CoopSignalKind, static_cast<int32>(EKind::Ready));
	FWS2RunState SelfHud;
	FWS2RunState MateHud;
	Net->BuildHudState(0, SelfHud);
	Net->BuildHudState(1, MateHud);
	TestEqual(TEXT("own ready banner"), SelfHud.CoopSignalText, FString(TEXT("DU BIST BEREIT")));
	TestTrue(TEXT("own ready banner is marked self"), SelfHud.bCoopSignalSelf);
	TestEqual(TEXT("own ready subline"), SelfHud.CoopSignalSubline, FString(TEXT("SHOP ABGESCHLOSSEN")));
	TestTrue(TEXT("own ready banner uses the ready accent"), CoopSameColor(SelfHud.CoopSignalColor, Style(EKind::Ready).Accent));
	TestEqual(TEXT("teammate ready banner"), MateHud.CoopSignalText, FString(TEXT("LEONIDAS IST BEREIT")));
	TestFalse(TEXT("teammate ready banner is not self"), MateHud.bCoopSignalSelf);
	TestEqual(TEXT("party rows exist"), MateHud.PartyRows.Num(), 2);
	TestTrue(TEXT("A row is ready"), MateHud.PartyRows[0].bShopDone && !MateHud.PartyRows[0].bLocal);
	TestFalse(TEXT("B row is still shopping"), MateHud.PartyRows[1].bShopDone);
	TestTrue(TEXT("B row is local"), MateHud.PartyRows[1].bLocal);
	TestEqual(TEXT("A row state label"), BuildPartyState(MateHud.PartyRows[0].bDown, 0.f,
		MateHud.PartyRows[0].bShopDone, MateHud.PartyRows[0].bZugabeReady, MateHud.bShopOpen), FString(TEXT("BEREIT")));
	TestEqual(TEXT("B row state label"), BuildPartyState(MateHud.PartyRows[1].bDown, 0.f,
		MateHud.PartyRows[1].bShopDone, MateHud.PartyRows[1].bZugabeReady, MateHud.bShopOpen), FString(TEXT("SHOP")));

	// Real TryShopSlap path: A slaps B from ready state.
	Mode->TryShopSlap(A);
	TestEqual(TEXT("slap signal kind"), Mode->GetState().CoopSignalKind, static_cast<int32>(EKind::Slap));
	TestEqual(TEXT("slap signal slot is the sender"), Mode->GetState().CoopSignalSlot, 0);
	TestEqual(TEXT("slap detail names the target hero"), Mode->GetState().CoopSignalDetail, FString(TEXT("Sylvia")));
	const TConstArrayView<FWS2CoopSignalCue> SlapCues = Crowd->GetCoopSignalCues();
	if (!TestEqual(TEXT("slap emits a second world cue"), SlapCues.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("slap cue kind"), static_cast<int32>(SlapCues[1].Kind), static_cast<int32>(EKind::Slap));
	TestTrue(TEXT("slap cue starts at the sender"), FVector::Dist2D(SlapCues[1].Origin, A->GetActorLocation()) < 1.0);
	FWS2CoopSignalsTestAccess::UpdateNetState(*Mode);
	Net->BuildHudState(0, SelfHud);
	Net->BuildHudState(1, MateHud);
	TestEqual(TEXT("own slap banner"), SelfHud.CoopSignalText, FString(TEXT("DU GIBST EINE SCHELLE")));
	TestEqual(TEXT("own slap subline"), SelfHud.CoopSignalSubline, FString(TEXT("AN SYLVIA")));
	TestEqual(TEXT("teammate sees the slap banner"), MateHud.CoopSignalText, FString(TEXT("LEONIDAS GIBT EINE SCHELLE")));

	// HUD party panel and banner on desktop, touch and low-vision layouts.
	{
		FCoopLowVisionGuard VisionGuard;
		FCoopReduceFlashGuard HudFlashGuard;
		TSharedPtr<FWS2RunState> ReadyModel = MakeShared<FWS2RunState>(SelfHud);
		ReadyModel->CoopSignalTime = ReadyModel->CoopSignalDuration * 0.5f;
		WS2InterfaceStyle::SetReduceFlashEnabled(false);
		WS2InterfaceStyle::SetLowVisionEnabled(false);
		TSharedRef<SWS2Hud> DesktopHud = SNew(SWS2Hud).State(ReadyModel).MobileLayout(false);
		TSharedRef<SWS2Hud> MobileHud = SNew(SWS2Hud).State(ReadyModel).MobileLayout(true);
		TestTrue(TEXT("desktop HUD shows the co-op banner"), DesktopHud->IsCoopSignalBannerVisible());
		TestEqual(TEXT("desktop banner text"), DesktopHud->GetCoopSignalBannerTextForTest(), FString(TEXT("DU GIBST EINE SCHELLE")));
		TestEqual(TEXT("desktop banner subline"), DesktopHud->GetCoopSignalBannerSublineForTest(), FString(TEXT("AN SYLVIA")));
		const float FullBannerAlpha = DesktopHud->GetCoopSignalBannerColorForTest().A;
		TestTrue(TEXT("full banner colour is opaque"), FullBannerAlpha > 0.95f);
		TestTrue(TEXT("touch HUD shows the co-op banner"), MobileHud->IsCoopSignalBannerVisible());
		TestTrue(TEXT("desktop HUD shows the party panel"), DesktopHud->IsPartyPanelVisible());
		TestTrue(TEXT("touch HUD shows the party panel"), MobileHud->IsPartyPanelVisible());
		TestTrue(TEXT("party row line names the local player and state"),
			DesktopHud->GetPartyRowLineForTest(0).Contains(TEXT("DU")) && DesktopHud->GetPartyRowLineForTest(0).Contains(TEXT("BEREIT"))
				&& DesktopHud->GetPartyRowLineForTest(0).Contains(TEXT("LP")));
		TestTrue(TEXT("party row color follows the ready state"),
			CoopSameColor(DesktopHud->GetPartyRowColorForTest(0), Style(EKind::Ready).Accent));
		TestTrue(TEXT("waiting status is visible for the finished player"), DesktopHud->IsPartyStatusVisibleInWaiting());
		TestTrue(TEXT("waiting status lists both players"),
			DesktopHud->GetPartyStatusTextForTest().Contains(TEXT("Sylvia")) && DesktopHud->GetPartyStatusTextForTest().Contains(TEXT("BEREIT")));
		TestTrue(TEXT("touch waiting status stays visible"), MobileHud->IsPartyStatusVisibleInWaiting());

		WS2InterfaceStyle::SetReduceFlashEnabled(true);
		TSharedRef<SWS2Hud> ReducedHud = SNew(SWS2Hud).State(ReadyModel).MobileLayout(false);
		const float ReducedAlpha = ReducedHud->GetCoopSignalBannerColorForTest().A;
		TestTrue(TEXT("reduced flash dims the banner"), ReducedAlpha > 0.4f && ReducedAlpha < 0.9f
			&& ReducedAlpha < FullBannerAlpha);

		WS2InterfaceStyle::SetLowVisionEnabled(true);
		TSharedRef<SWS2Hud> LowVisionHud = SNew(SWS2Hud).State(ReadyModel).MobileLayout(false);
		TestTrue(TEXT("low-vision HUD keeps the party panel visible"), LowVisionHud->IsPartyPanelVisible());
		TestTrue(TEXT("low-vision HUD keeps the banner visible"), LowVisionHud->IsCoopSignalBannerVisible());
		WS2InterfaceStyle::SetLowVisionEnabled(false);
		TestTrue(TEXT("party row line shows shop state for teammate"),
			DesktopHud->GetPartyRowLineForTest(1).Contains(TEXT("Sylvia")) && DesktopHud->GetPartyRowLineForTest(1).Contains(TEXT("SHOP")));
		ReadyModel->CoopSignalTime = 0.f;
		TSharedRef<SWS2Hud> ExpiredHud = SNew(SWS2Hud).State(ReadyModel).MobileLayout(false);
		TestFalse(TEXT("expired co-op banner hides"), ExpiredHud->IsCoopSignalBannerVisible());
	}

	// Real SkipShop path for player B: second ready signal and closing shop.
	const int32 RevB = Mode->PersonalShops.FindChecked(B).Revision;
	Mode->SkipShop(RevB, B);
	TestEqual(TEXT("B ready signal kind"), Mode->GetState().CoopSignalKind, static_cast<int32>(EKind::Ready));
	TestEqual(TEXT("B ready signal slot"), Mode->GetState().CoopSignalSlot, 1);
	TestEqual(TEXT("B ready signal subject"), Mode->GetState().CoopSignalSubject, FString(TEXT("Sylvia")));
	const TConstArrayView<FWS2CoopSignalCue> BothReadyCues = Crowd->GetCoopSignalCues();
	if (!TestEqual(TEXT("B ready emits the third world cue"), BothReadyCues.Num(), 3))
	{
		return false;
	}
	TestEqual(TEXT("second ready cue slot"), static_cast<int32>(BothReadyCues[2].Slot), 1);
	FWS2CoopSignalsTestAccess::UpdateNetState(*Mode);
	Net->BuildHudState(0, SelfHud);
	TestEqual(TEXT("A sees B become ready"), SelfHud.CoopSignalText, FString(TEXT("SYLVIA IST BEREIT")));
	TestFalse(TEXT("A's view of B's ready is not self"), SelfHud.bCoopSignalSelf);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CoopSignalsCombatTest,
	"WS2.Feel.CoopSignals.CombatPaths",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CoopSignalsCombatTest::RunTest(const FString&)
{
	using namespace WS2CoopSignals;
	if (!TestTrue(TEXT("database loaded"), WS2::FDatabase::Get().EnsureLoaded()))
	{
		return false;
	}
	FCoopTestGame Game;
	if (!TestTrue(TEXT("two-player combat world starts"), Game.Setup(FVector2D(0.f, 0.f), FVector2D(120.f, 0.f))))
	{
		return false;
	}
	AWS2GameMode* Mode = Game.Mode;
	AWS2GameState* Net = Game.Net;
	AWS2PlayerPawn* A = Game.A;
	AWS2PlayerPawn* B = Game.B;
	AWS2Crowd* Crowd = Game.Crowd;
	if (!Mode->Director->IsWaveActive())
	{
		Mode->Director->StartWave(1);
	}
	if (!TestTrue(TEXT("wave is active"), Mode->Director->IsWaveActive()))
	{
		return false;
	}
	if (!TestEqual(TEXT("no co-op cue before the first action"), Crowd->GetCoopSignalCues().Num(), 0))
	{
		return false;
	}

	// Real down path through contact damage uses the shared revive delay and emits Down.
	A->bInvulnerable = false;
	A->Hp = 100.f;
	A->ApplyContactDamage(1000.f, EWS2IncomingDamage::EnemyMelee, FVector2D(1.f, 0.f), TEXT("proof"), TEXT("test"));
	if (!TestTrue(TEXT("A is downed"), A->bDown))
	{
		return false;
	}
	TestEqual(TEXT("down signal kind"), Mode->GetState().CoopSignalKind, static_cast<int32>(EKind::Down));
	TestEqual(TEXT("down signal slot"), Mode->GetState().CoopSignalSlot, 0);
	TestEqual(TEXT("down signal subject"), Mode->GetState().CoopSignalSubject, FString(TEXT("Leonidas")));
	TestTrue(TEXT("down subline uses the real revive delay"),
		Mode->GetState().CoopSignalDuration == Style(EKind::Down).Duration);
	const TConstArrayView<FWS2CoopSignalCue> DownCues = Crowd->GetCoopSignalCues();
	if (!TestEqual(TEXT("down emits one world cue"), DownCues.Num(), 1))
	{
		return false;
	}
	TestEqual(TEXT("down cue kind"), static_cast<int32>(DownCues[0].Kind), static_cast<int32>(EKind::Down));
	TestTrue(TEXT("down cue starts at the downed pawn"), FVector::Dist2D(DownCues[0].Origin, A->GetActorLocation()) < 1.0);

	FWS2CoopSignalsTestAccess::UpdateNetState(*Mode);
	TestTrue(TEXT("net row marks A down"), Net->Players[0].bDown);
	FWS2RunState MateHud;
	FWS2RunState SelfHud;
	Net->BuildHudState(1, MateHud);
	Net->BuildHudState(0, SelfHud);
	TestEqual(TEXT("party rows exist after down"), MateHud.PartyRows.Num(), 2);
	TestTrue(TEXT("party row marks the downed teammate"), MateHud.PartyRows[0].bDown);
	TestTrue(TEXT("party row carries the revive countdown"),
		MateHud.PartyRows[0].ReviveSecondsLeft > 2.9f && MateHud.PartyRows[0].ReviveSecondsLeft <= 3.2f);
	TestEqual(TEXT("teammate down banner"), MateHud.CoopSignalText, FString(TEXT("LEONIDAS IST AUSGESCHALTET")));
	TestEqual(TEXT("teammate down subline"), MateHud.CoopSignalSubline, FString(TEXT("WIEDERBELEBUNG IN 3.2 s")));
	TestEqual(TEXT("own down banner"), SelfHud.CoopSignalText, FString(TEXT("DU BIST AUSGESCHALTET")));
	TArray<FWS2CoopMarker> Markers;
	Net->GetCoopMarkers(1, Markers);
	if (!TestEqual(TEXT("downed teammate produces one marker"), Markers.Num(), 1))
	{
		return false;
	}
	TestTrue(TEXT("marker marks down state"), Markers[0].bDown && Markers[0].Slot == 0 && Markers[0].ReviveSecondsLeft > 2.9f);
	TestTrue(TEXT("marker uses the pawn world position"), FVector::Dist2D(Markers[0].WorldLocation, A->GetActorLocation()) < 1.0);
	Net->GetCoopMarkers(0, Markers);
	TestTrue(TEXT("local downed player gets no edge marker"), Markers.IsEmpty());

	// Real revive timer in GameMode Tick.
	Game.World->TimeSeconds += 3.4;
	Mode->Tick(0.016f);
	TestFalse(TEXT("A revives after the shared delay"), A->bDown);
	TestTrue(TEXT("A revives with health"), A->Hp > 0.f);
	TestEqual(TEXT("revive signal kind"), Mode->GetState().CoopSignalKind, static_cast<int32>(EKind::Revive));
	TestEqual(TEXT("revive signal slot"), Mode->GetState().CoopSignalSlot, 0);
	TestEqual(TEXT("revive signal subject"), Mode->GetState().CoopSignalSubject, FString(TEXT("Leonidas")));
	const TConstArrayView<FWS2CoopSignalCue> ReviveCues = Crowd->GetCoopSignalCues();
	if (!TestEqual(TEXT("revive emits a second world cue"), ReviveCues.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("revive cue kind"), static_cast<int32>(ReviveCues[1].Kind), static_cast<int32>(EKind::Revive));
	FWS2CoopSignalsTestAccess::UpdateNetState(*Mode);
	TestFalse(TEXT("net row clears the down state"), Net->Players[0].bDown);
	Net->BuildHudState(1, MateHud);
	TestFalse(TEXT("party row clears the down state"), MateHud.PartyRows[0].bDown);
	TestEqual(TEXT("teammate revive banner"), MateHud.CoopSignalText, FString(TEXT("LEONIDAS IST WIEDER DA")));
	Net->GetCoopMarkers(1, Markers);
	TestTrue(TEXT("revived teammate removes the edge marker"), Markers.IsEmpty());

	// Real hero ability path (normal cast and Zugabe cast) on the active wave.
	A->bInvulnerable = true;
	if (!Mode->Director->IsWaveActive())
	{
		Mode->Director->StartWave(1);
	}
	if (!TestTrue(TEXT("hero ability cast succeeds"), FWS2CoopSignalsTestAccess::TryAbility(*A, *Mode, false)))
	{
		return false;
	}
	TestEqual(TEXT("ability signal kind"), Mode->GetState().CoopSignalKind, static_cast<int32>(EKind::Ability));
	TestEqual(TEXT("ability signal detail"), Mode->GetState().CoopSignalDetail, FString(TEXT("Löschstrahl")));
	const TConstArrayView<FWS2CoopSignalCue> AbilityCues = Crowd->GetCoopSignalCues();
	if (!TestEqual(TEXT("ability emits a third world cue"), AbilityCues.Num(), 3))
	{
		return false;
	}
	TestEqual(TEXT("ability cue kind"), static_cast<int32>(AbilityCues[2].Kind), static_cast<int32>(EKind::Ability));
	FWS2CoopSignalsTestAccess::UpdateNetState(*Mode);
	Net->BuildHudState(1, MateHud);
	TestEqual(TEXT("teammate ability banner"), MateHud.CoopSignalText, FString(TEXT("LEONIDAS SETZT FÄHIGKEIT EIN")));
	TestEqual(TEXT("teammate ability subline"), MateHud.CoopSignalSubline, FString(TEXT("Löschstrahl")));

	// Real flow kills arm the Zugabe once on the rising stage.
	A->RegisterFlowKill(false, true);
	A->RegisterFlowKill(false, true);
	A->RegisterFlowKill(false, true);
	if (!TestTrue(TEXT("Zugabe is ready after three boss-weight kills"), A->IsFlowZugabeReady()))
	{
		return false;
	}
	TestEqual(TEXT("Zugabe ready signal kind"), Mode->GetState().CoopSignalKind, static_cast<int32>(EKind::ZugabeReady));
	TestEqual(TEXT("Zugabe ready signal slot"), Mode->GetState().CoopSignalSlot, 0);
	const TConstArrayView<FWS2CoopSignalCue> ZugabeReadyCues = Crowd->GetCoopSignalCues();
	if (!TestEqual(TEXT("Zugabe ready emits a fourth world cue"), ZugabeReadyCues.Num(), 4))
	{
		return false;
	}
	TestEqual(TEXT("Zugabe ready cue kind"), static_cast<int32>(ZugabeReadyCues[3].Kind), static_cast<int32>(EKind::ZugabeReady));
	A->RegisterFlowKill(false, true);
	TestEqual(TEXT("further kills do not repeat the Zugabe ready cue"), Crowd->GetCoopSignalCues().Num(), 4);
	FWS2CoopSignalsTestAccess::UpdateNetState(*Mode);
	TestTrue(TEXT("net row carries Zugabe ready"), Net->Players[0].bZugabeReady);
	Net->GetCoopMarkers(1, Markers);
	if (!TestEqual(TEXT("Zugabe ready teammate produces one marker"), Markers.Num(), 1))
	{
		return false;
	}
	TestTrue(TEXT("marker marks Zugabe ready"), Markers[0].bZugabeReady && !Markers[0].bDown && Markers[0].Slot == 0);
	Net->BuildHudState(1, MateHud);
	TestTrue(TEXT("party row carries Zugabe ready"), MateHud.PartyRows[0].bZugabeReady);
	TestEqual(TEXT("teammate Zugabe ready banner"), MateHud.CoopSignalText, FString(TEXT("LEONIDAS: ZUGABE BEREIT")));
	TestEqual(TEXT("teammate Zugabe ready subline"), MateHud.CoopSignalSubline, FString(TEXT("FÄHIGKEIT OHNE ABKLINGZEIT")));
	TestEqual(TEXT("party label shows Zugabe"), BuildPartyState(false, 0.f, false, MateHud.PartyRows[0].bZugabeReady, false),
		FString(TEXT("ZUGABE")));

	// Real Zugabe cast consumes flow and emits Zugabe.
	if (!TestTrue(TEXT("Zugabe cast succeeds"), FWS2CoopSignalsTestAccess::TryAbility(*A, *Mode, false)))
	{
		return false;
	}
	TestFalse(TEXT("Zugabe is consumed by the cast"), A->IsFlowZugabeReady());
	TestEqual(TEXT("Zugabe signal kind"), Mode->GetState().CoopSignalKind, static_cast<int32>(EKind::Zugabe));
	TestEqual(TEXT("Zugabe signal detail"), Mode->GetState().CoopSignalDetail, FString(TEXT("Löschstrahl")));
	const TConstArrayView<FWS2CoopSignalCue> ZugabeCues = Crowd->GetCoopSignalCues();
	if (!TestEqual(TEXT("Zugabe cast emits a fifth world cue"), ZugabeCues.Num(), 5))
	{
		return false;
	}
	TestEqual(TEXT("Zugabe cue kind"), static_cast<int32>(ZugabeCues[4].Kind), static_cast<int32>(EKind::Zugabe));
	FWS2CoopSignalsTestAccess::UpdateNetState(*Mode);
	TestFalse(TEXT("net row clears Zugabe ready after the cast"), Net->Players[0].bZugabeReady);
	Net->BuildHudState(0, SelfHud);
	TestEqual(TEXT("own Zugabe banner"), SelfHud.CoopSignalText, FString(TEXT("DU ZÜNDEST ZUGABE")));
	Net->BuildHudState(1, MateHud);
	TestEqual(TEXT("teammate Zugabe banner"), MateHud.CoopSignalText, FString(TEXT("LEONIDAS ZÜNDET ZUGABE")));
	Net->GetCoopMarkers(1, Markers);
	TestTrue(TEXT("consumed Zugabe removes the edge marker"), Markers.IsEmpty());

	// Real perfect-evade path: an evading hit is absorbed and emits Evade.
	Game.World->TimeSeconds += 2.0;
	A->bInvulnerable = false;
	A->Hp = 500.f;
	FWS2CoopSignalsTestAccess::StartEvade(*A, FVector2D(0.f, -1.f));
	if (!TestTrue(TEXT("evade starts"), A->IsEvading()))
	{
		return false;
	}
	const float HpBefore = A->Hp;
	A->ApplyContactDamage(10.f, EWS2IncomingDamage::EnemyMelee, FVector2D(0.f, 1.f), TEXT("proof"), TEXT("test"));
	TestTrue(TEXT("perfect evade absorbs the hit"), FMath::IsNearlyEqual(A->Hp, HpBefore) && A->GetAdrenalineSecondsLeft() > 0.f);
	TestEqual(TEXT("evade signal kind"), Mode->GetState().CoopSignalKind, static_cast<int32>(EKind::Evade));
	TestEqual(TEXT("evade signal slot"), Mode->GetState().CoopSignalSlot, 0);
	const TConstArrayView<FWS2CoopSignalCue> EvadeCues = Crowd->GetCoopSignalCues();
	if (!TestEqual(TEXT("evade emits a sixth world cue"), EvadeCues.Num(), 6))
	{
		return false;
	}
	TestEqual(TEXT("evade cue kind"), static_cast<int32>(EvadeCues[5].Kind), static_cast<int32>(EKind::Evade));
	FWS2CoopSignalsTestAccess::UpdateNetState(*Mode);
	Net->BuildHudState(0, SelfHud);
	TestEqual(TEXT("own evade banner"), SelfHud.CoopSignalText, FString(TEXT("DU WEICHST PERFEKT AUS")));
	TestEqual(TEXT("own evade subline"), SelfHud.CoopSignalSubline, FString(TEXT("SCHADEN VERMIEDEN")));
	Net->BuildHudState(1, MateHud);
	TestEqual(TEXT("teammate evade banner"), MateHud.CoopSignalText, FString(TEXT("LEONIDAS WEICHT PERFEKT AUS")));
	TestTrue(TEXT("B stays outside all party states"),
		!MateHud.PartyRows[1].bDown && !MateHud.PartyRows[1].bZugabeReady
			&& BuildPartyState(false, 0.f, false, false, false).IsEmpty());
	TestFalse(TEXT("wave run still active"), Mode->HasFinishedRun());
	return true;
}
#endif
