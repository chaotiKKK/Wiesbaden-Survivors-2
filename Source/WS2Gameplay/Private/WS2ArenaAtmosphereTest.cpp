#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/DemoNetDriver.h"
#include "Engine/NetDriver.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "UObject/UnrealType.h"
#include "WS2Arena.h"
#include "WS2ArenaAtmosphere.h"
#include "WS2ArenaRules.h"
#include "WS2ArenaProgression.h"
#include "WS2Audio.h"
#include "WS2AudioMix.h"
#include "WS2AudioPalette.h"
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
#include "WS2Mastery.h"
#include "WS2PlayerState.h"
#include "WS2SaveGame.h"

struct FWS2ArenaAtmosphereTestAccess
{
	static void PrepareMode(AWS2GameMode& Mode, AWS2GameState* Net, AWS2Crowd* Crowd, AWS2Arena* Arena,
		AWS2PlayerPawn* Pawn, AWS2PlayerController* PC)
	{
		Mode.NetState = Net;
		Mode.Crowd = Crowd;
		Mode.Arena = Arena;
		Mode.PlayerPawn = Pawn;
		Mode.PlayerPawns = { Pawn };
		Mode.ControllerPawns.Add(PC, Pawn);
		Mode.bWorldReady = true;
		Mode.Director = NewObject<UWS2WaveDirector>(&Mode);
		Mode.AddInstanceComponent(Mode.Director);
		Mode.State.Materials = Mode.StartingMaterials;
	}
	static void SetArenaId(AWS2GameMode& Mode, const FString& Id, const FString& Name)
	{
		Mode.ArenaId = Id;
		Mode.State.ArenaName = Name;
	}
	static void AdvanceState(AWS2GameMode& Mode, float DeltaSeconds) { Mode.UpdateState(DeltaSeconds); }
	static void UpdateNetState(AWS2GameMode& Mode) { Mode.UpdateNetState(); }
	static void BuildAtmosphere(AWS2Arena& Arena) { Arena.BuildAtmosphere(); }
	static void AnimateAtmosphere(AWS2Arena& Arena, double Seconds) { Arena.AnimateAtmosphere(Seconds); }
	static UInstancedStaticMeshComponent* RimClouds(AWS2Arena& Arena) { return Arena.RimClouds; }
	static UInstancedStaticMeshComponent* CloudShadows(AWS2Arena& Arena) { return Arena.CloudShadows; }
	static void BindPlayer(AWS2GameMode& Mode, AWS2GameState* Net, AWS2PlayerPawn* Pawn, AWS2PlayerController* PC)
	{
		Mode.NetState = Net;
		Mode.PlayerPawn = Pawn;
		Mode.PlayerPawns = { Pawn };
		Mode.ControllerPawns.Add(PC, Pawn);
	}
	static void SpawnWorld(AWS2GameMode& Mode) { Mode.SpawnWorld(); }
	static int32 StartingMaterials(const AWS2GameMode& Mode) { return Mode.StartingMaterials; }
	static int32 ThreatTier(const AWS2GameMode& Mode) { return Mode.ThreatTier; }
	static void SetProfile(AWS2GameMode& Mode, UWS2SaveGame* InProfile) { Mode.Profile = InProfile; }
	static void SetSkipProfileStorage(AWS2GameMode& Mode, bool bSkip) { Mode.bSkipProfileStorage = bSkip; }
	static void SuppressVictoryReportWrite(AWS2GameMode& Mode) { Mode.bVictoryReportWritten = true; }
	static void SetOutcome(AWS2GameMode& Mode, EWS2RunOutcome Outcome) { Mode.State.Outcome = Outcome; }
	static void SetMaterials(AWS2GameMode& Mode, int32 Value) { Mode.State.Materials = Value; }
	static int32 PersonalRevision(AWS2GameMode& Mode, AWS2PlayerPawn* Buyer)
	{
		const auto* Personal = Mode.PersonalShops.Find(Buyer);
		return Personal ? Personal->Revision : -1;
	}
	static int32 PersonalMerchantRerolls(AWS2GameMode& Mode, AWS2PlayerPawn* Buyer)
	{
		const auto* Personal = Mode.PersonalShops.Find(Buyer);
		return Personal ? Personal->MerchantRerolls : -1;
	}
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
	static void RememberVisibilityOccluder(AWS2Arena& Arena, UStaticMeshComponent& Mesh, int32 BlockIndex)
	{
		Arena.RememberVisibilityOccluder(Mesh, BlockIndex);
	}
	static int32 VisibilityOccluderCount(AWS2Arena& Arena) { return Arena.VisibilityOccluders.Num(); }
	static void ApplyVisibilityOccluders(AWS2Arena& Arena, const FVector& View, TConstArrayView<FBox> Subjects, float DeltaSeconds)
	{
		Arena.ApplyVisibilityOccluders(View, Subjects, true, DeltaSeconds);
	}
	static void ClearOccluderHold(AWS2Arena& Arena)
	{
		for (AWS2Arena::FCityRoofSightline& Occluder : Arena.VisibilityOccluders)
		{
			Occluder.OpenUntil = 0.0;
		}
	}
	static float OccluderOpen(AWS2Arena& Arena)
	{
		return Arena.VisibilityOccluders.IsEmpty() ? -1.f : Arena.VisibilityOccluders[0].Open;
	}
};

namespace
{
	bool MoodNear(float A, float B, float Tolerance = 0.002f)
	{
		return FMath::Abs(A - B) <= Tolerance;
	}

	bool MoodColorNear(const FLinearColor& A, const FLinearColor& B, float Tolerance = 0.01f)
	{
		return MoodNear(A.R, B.R, Tolerance) && MoodNear(A.G, B.G, Tolerance)
			&& MoodNear(A.B, B.B, Tolerance) && MoodNear(A.A, B.A, Tolerance);
	}

	FLinearColor ParseArenaHex(const FString& Hex)
	{
		FString Value = Hex.TrimStartAndEnd();
		if (Value.StartsWith(TEXT("#")))
		{
			Value = Value.RightChop(1);
		}
		if (Value.Len() >= 6)
		{
			return FLinearColor(FParse::HexNumber(*Value.Mid(0, 2)) / 255.f,
				FParse::HexNumber(*Value.Mid(2, 2)) / 255.f,
				FParse::HexNumber(*Value.Mid(4, 2)) / 255.f, 1.f);
		}
		return FLinearColor::White;
	}

	bool HasNetProperty(const UClass* Class, const TCHAR* Name)
	{
		const FProperty* Property = Class ? Class->FindPropertyByName(FName(Name)) : nullptr;
		return Property && Property->HasAnyPropertyFlags(CPF_Net);
	}

	struct FMoodReduceFlashGuard
	{
		bool bOriginal = WS2InterfaceStyle::ReduceFlashEnabled();
		~FMoodReduceFlashGuard() { WS2InterfaceStyle::SetReduceFlashEnabled(bOriginal); }
	};

	struct FMoodLowVisionGuard
	{
		bool bOriginal = WS2InterfaceStyle::LowVisionEnabled();
		~FMoodLowVisionGuard() { WS2InterfaceStyle::SetLowVisionEnabled(bOriginal); }
	};

	struct FMoodWorldCleanup
	{
		UWorld* World = nullptr;
		~FMoodWorldCleanup()
		{
			if (World)
			{
				World->DestroyWorld(false);
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWSArenaAtmosphereCatalogTest, "WS2.Visual.ArenaAtmosphere.CatalogAndAudio",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWSArenaAtmosphereCatalogTest::RunTest(const FString&)
{
	using namespace WS2ArenaAtmosphere;
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loads"), Db.EnsureLoaded()))
	{
		return false;
	}
	FString Error;
	TestTrue(TEXT("arena mood table validates"), Validate(&Error));
	if (!Error.IsEmpty())
	{
		AddError(Error);
	}
	TestEqual(TEXT("one mood for each arena"), MoodCount, Db.Arenas.Num());
	TArray<FString> Lines;
	for (const WS2::FArenaDef& Arena : Db.Arenas)
	{
		const FMood* Mood = Find(Arena.Id);
		if (!TestNotNull(*FString::Printf(TEXT("mood exists for %s"), *Arena.Id), Mood))
		{
			continue;
		}
		TestEqual(TEXT("mood slot matches arena lookup"), IndexFor(Arena.Id), Mood->Slot);
		TestTrue(TEXT("mood label is not empty"), FString(Mood->Label).Len() >= 3);
		TestTrue(TEXT("mood tagline is not empty"), FString(Mood->Tagline).Len() >= 8);
		TestTrue(TEXT("mood accent matches arena data accent"),
			MoodColorNear(Mood->Accent, ParseArenaHex(Arena.Accent), 0.004f));
		const FString Line = BuildMoodLine(Arena.Id);
		TestTrue(TEXT("mood line names label and tagline"),
			Line.Contains(Mood->Label) && Line.Contains(Mood->Tagline) && Line.Contains(TEXT(" · ")));
		TestTrue(TEXT("mood line is distinct"), !Lines.Contains(Line));
		Lines.Add(Line);
		const FString Title = BuildIntroTitle(Arena.Name, *Mood);
		TestTrue(TEXT("intro title names arena and mood"), Title.Contains(Arena.Name) && Title.Contains(Mood->Label));

		if (!Mood->bCue)
		{
			TestFalse(TEXT("plain arena has no intro cue"), HasCue(Mood->Slot));
			TestTrue(TEXT("plain arena has no cue name"), Mood->CueName[0] == 0);
			continue;
		}
		TestTrue(TEXT("mood cue has the arena prefix"),
			FString(Mood->CueName).StartsWith(TEXT("arena_mood_")));
		const WS2Audio::ESfx Cue = WS2Audio::ArenaMoodCue(Mood->Slot);
		TestTrue(TEXT("cue slot maps to an arena mood cue"), WS2Audio::IsArenaMoodCue(Cue));
		TestEqual(TEXT("cue trace name matches the table"),
			FString(WS2Audio::Detail::CueName(Cue)), FString(Mood->CueName));
		TArray<TArray<int16>> Takes;
		for (int32 Variation = 0; Variation < WS2Audio::Palette::VariationCount; ++Variation)
		{
			TArray<int16> Clip;
			WS2Audio::Palette::Generate(Cue, Variation, Clip);
			int32 Peak = 0;
			for (const int16 Sample : Clip)
			{
				Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Sample)));
			}
			TestTrue(TEXT("arena mood take has samples and a short length"),
				!Clip.IsEmpty() && Clip.Num() <= WS2Audio::Palette::SampleRate
				&& Peak >= 512);
			TestFalse(TEXT("arena mood takes are distinct"), Takes.Contains(Clip));
			Takes.Add(MoveTemp(Clip));
		}
	}
	TestTrue(TEXT("unknown arena id yields no mood"), Find(TEXT("unbekannt")) == nullptr);
	TestEqual(TEXT("fallback uses the first arena"), FString(FindOrFallback(TEXT("unbekannt")).ArenaId), FString(TEXT("kurpark")));
	TestTrue(TEXT("empty mood line for unknown arena"), BuildMoodLine(TEXT("unbekannt")).IsEmpty());

	// Lobby selection line uses the same helper as the party menu.
	const TArray<FString> LobbyIds = { TEXT("kurpark"), TEXT("labor"), TEXT("neroberg") };
	for (int32 LobbyIndex = 0; LobbyIndex < LobbyIds.Num(); ++LobbyIndex)
	{
		TestEqual(TEXT("lobby mood line matches the selected arena"),
			BuildLobbyMoodLine(LobbyIds, LobbyIndex), BuildMoodLine(LobbyIds[LobbyIndex]));
	}
	TestTrue(TEXT("lobby mood line changes with the selection"),
		BuildLobbyMoodLine(LobbyIds, 0) != BuildLobbyMoodLine(LobbyIds, 1));
	TestTrue(TEXT("lobby mood line is empty for an unknown id"),
		BuildLobbyMoodLine({ TEXT("unbekannt") }, 0).IsEmpty());
	TestTrue(TEXT("lobby mood line is empty out of range"), BuildLobbyMoodLine(LobbyIds, 99).IsEmpty());

	// Fade envelope: fades in, holds, fades out; reduced flash caps the alpha.
	const float Duration = 4.6f;
	TestTrue(TEXT("mid card is fully opaque"), MoodNear(IntroOpacity(Duration * 0.5f, Duration, false), 1.f));
	TestTrue(TEXT("card fades in"), IntroOpacity(Duration - 0.12f, Duration, false) > 0.1f
		&& IntroOpacity(Duration - 0.12f, Duration, false) < 0.9f);
	TestTrue(TEXT("card fades out"), IntroOpacity(0.2f, Duration, false) > 0.1f
		&& IntroOpacity(0.2f, Duration, false) < 0.9f);
	TestTrue(TEXT("ended card is transparent"), IntroOpacity(0.f, Duration, false) <= 0.f);
	const float ReducedAlpha = IntroOpacity(Duration * 0.5f, Duration, true);
	TestTrue(TEXT("reduced flash caps the intro card alpha"),
		ReducedAlpha > 0.5f && ReducedAlpha <= ReduceFlashIntroAlpha + 0.001f && ReducedAlpha < 1.f);

	// Replication and RPC contract.
	for (const TCHAR* Field : { TEXT("ArenaMoodLabel"), TEXT("ArenaMoodTagline"), TEXT("ArenaMoodColor"),
		TEXT("ArenaIntroTime"), TEXT("ArenaIntroDuration") })
	{
		TestTrue(*FString::Printf(TEXT("game state replicates %s"), Field),
			HasNetProperty(AWS2GameState::StaticClass(), Field));
	}
	AWS2GameState::StaticClass()->SetUpRuntimeReplicationData();
	TArray<FLifetimeProperty> RepProps;
	if (const AWS2GameState* StateDefaults = GetDefault<AWS2GameState>())
	{
		StateDefaults->GetLifetimeReplicatedProps(RepProps);
	}
	for (const TCHAR* Field : { TEXT("ArenaMoodLabel"), TEXT("ArenaMoodTagline"), TEXT("ArenaMoodColor"),
		TEXT("ArenaIntroTime"), TEXT("ArenaIntroDuration") })
	{
		const FProperty* ReplicatedField = AWS2GameState::StaticClass()->FindPropertyByName(FName(Field));
		const bool bRegistered = ReplicatedField != nullptr && RepProps.ContainsByPredicate(
			[ReplicatedField](const FLifetimeProperty& Prop)
			{
				return Prop.RepIndex == ReplicatedField->RepIndex;
			});
		TestTrue(*FString::Printf(TEXT("game state lifetime props include %s"), Field), bRegistered);
	}
	const UFunction* IntroRpc = AWS2GameState::StaticClass()->FindFunctionByName(TEXT("MulticastArenaIntro"));
	TestTrue(TEXT("arena intro RPC exists"), IntroRpc != nullptr);
	if (IntroRpc)
	{
		TestTrue(TEXT("arena intro RPC is a reliable multicast"),
#if WITH_EDITOR
			IntroRpc->HasMetaData(TEXT("NetMulticast")) ||
#endif
			((IntroRpc->FunctionFlags & FUNC_NetMulticast) != 0));
		TestTrue(TEXT("arena intro RPC is reliable"), (IntroRpc->FunctionFlags & FUNC_NetReliable) != 0);
	}
	FWS2RunState DefaultState;
	TestTrue(TEXT("run state starts without an arena intro"),
		DefaultState.ArenaMoodLabel.IsEmpty() && DefaultState.ArenaIntroTime <= 0.f);
	return true;
}

namespace
{
	struct FRuleArenaWorld
	{
		UWorld* World = nullptr;
		AWS2GameMode* Mode = nullptr;
		AWS2GameState* Net = nullptr;
		AWS2PlayerController* PC = nullptr;
		AWS2PlayerPawn* Pawn = nullptr;

		~FRuleArenaWorld()
		{
			if (World)
			{
				World->DestroyWorld(false);
			}
		}
	};

	// Builds a GameMode world for one arena through the real SpawnWorld path.
	bool SetupRuleArenaWorld(FRuleArenaWorld& Out, const FString& ArenaId)
	{
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		const WS2::FArenaDef* Def = Db.EnsureLoaded() ? Db.FindArena(ArenaId) : nullptr;
		if (!Def)
		{
			return false;
		}
		Out.World = UWorld::CreateWorld(EWorldType::Game, false);
		if (!Out.World)
		{
			return false;
		}
		Out.World->SetGameInstance(NewObject<UGameInstance>(GetTransientPackage()));
		Out.World->GetWorldSettings()->DefaultGameMode = AWS2GameMode::StaticClass();
		Out.World->SetGameMode(FURL());
		Out.Mode = Out.World->GetAuthGameMode<AWS2GameMode>();
		if (!Out.Mode)
		{
			return false;
		}
		FWS2ArenaAtmosphereTestAccess::SetArenaId(*Out.Mode, Def->Id, Def->Name);
		FWS2ArenaAtmosphereTestAccess::SpawnWorld(*Out.Mode);
		if (!Out.Mode->GetArena())
		{
			return false;
		}
		Out.Net = Out.World->SpawnActor<AWS2GameState>();
		Out.PC = Out.World->SpawnActor<AWS2PlayerController>();
		AWS2PlayerState* PlayerState = Out.World->SpawnActor<AWS2PlayerState>();
		Out.Pawn = Out.World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator);
		if (!Out.Net || !Out.PC || !PlayerState || !Out.Pawn)
		{
			return false;
		}
		PlayerState->Slot = 0;
		Out.PC->SetPlayerState(PlayerState);
		Out.World->SetGameState(Out.Net);
		FWS2ArenaAtmosphereTestAccess::BindPlayer(*Out.Mode, Out.Net, Out.Pawn, Out.PC);
		FWS2ArenaAtmosphereTestAccess::DisableAutoFire(*Out.Pawn);
		Out.PC->Possess(Out.Pawn);
		Out.Pawn->HeroId = TEXT("leonidas");
		Out.Pawn->SelectedHeroId = TEXT("leonidas");
		Out.Pawn->ApplyHeroStats(TEXT("leonidas"));
		FWS2ArenaAtmosphereTestAccess::BuildVisual(*Out.Pawn);
		FWS2ArenaAtmosphereTestAccess::UpdateNetState(*Out.Mode);
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWSArenaAtmosphereRuntimeTest, "WS2.Visual.ArenaAtmosphere.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWSArenaAtmosphereRuntimeTest::RunTest(const FString&)
{
	using namespace WS2ArenaAtmosphere;
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loads"), Db.EnsureLoaded()))
	{
		return false;
	}
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	FMoodWorldCleanup WorldCleanup{ World };
	UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
	World->SetGameInstance(GameInstance);
	World->GetWorldSettings()->DefaultGameMode = AWS2GameMode::StaticClass();
	World->SetGameMode(FURL());
	AWS2GameMode* Mode = World->GetAuthGameMode<AWS2GameMode>();
	AWS2GameState* Net = World->SpawnActor<AWS2GameState>();
	AWS2PlayerController* PC = World->SpawnActor<AWS2PlayerController>();
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator);
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	AWS2Crowd* Crowd = World->SpawnActor<AWS2Crowd>();
	const WS2::FArenaDef* Chosen = Db.FindArena(TEXT("warmerdamm"));
	if (!TestTrue(TEXT("runtime actors and arena data exist"), Mode && Net && PC && Pawn && Arena && Crowd && Chosen))
	{
		return false;
	}
	World->SetGameState(Net);
	Arena->Configure(*Chosen);
	Arena->Blocks.Reset();
	Crowd->Init(Arena, Pawn, Mode);
	FWS2ArenaAtmosphereTestAccess::DisableAutoFire(*Pawn);
	PC->Possess(Pawn);
	Pawn->HeroId = TEXT("leonidas");
	Pawn->SelectedHeroId = TEXT("leonidas");
	Pawn->ApplyHeroStats(TEXT("leonidas"));
	FWS2ArenaAtmosphereTestAccess::BuildVisual(*Pawn);
	FWS2ArenaAtmosphereTestAccess::PrepareMode(*Mode, Net, Crowd, Arena, Pawn, PC);
	FWS2ArenaAtmosphereTestAccess::SetArenaId(*Mode, Chosen->Id, Chosen->Name);

	// Real StartRun path: identity, intro timer and audio RPC.
	Mode->StartRun();
	if (!TestTrue(TEXT("run starts"), Mode->IsRunStarted()))
	{
		return false;
	}
	const FMood& ChosenMood = FindOrFallback(Chosen->Id);
	TestEqual(TEXT("start sets the arena mood label"), Mode->GetState().ArenaMoodLabel, FString(ChosenMood.Label));
	TestEqual(TEXT("start sets the arena mood tagline"), Mode->GetState().ArenaMoodTagline, FString(ChosenMood.Tagline));
	TestTrue(TEXT("start sets the arena mood accent"),
		MoodColorNear(Mode->GetState().ArenaMoodColor, ChosenMood.Accent));
	TestTrue(TEXT("start arms the arena intro card"),
		MoodNear(Mode->GetState().ArenaIntroTime, ChosenMood.IntroDuration)
		&& MoodNear(Mode->GetState().ArenaIntroDuration, ChosenMood.IntroDuration));
	FWS2ArenaAtmosphereTestAccess::UpdateNetState(*Mode);
	TestEqual(TEXT("net state carries the mood label"), Net->ArenaMoodLabel, FString(ChosenMood.Label));
	TestEqual(TEXT("net state carries the mood tagline"), Net->ArenaMoodTagline, FString(ChosenMood.Tagline));
	TestTrue(TEXT("net state carries the accent"), MoodColorNear(Net->ArenaMoodColor, ChosenMood.Accent));
	TestTrue(TEXT("net state carries the intro timer"),
		MoodNear(Net->ArenaIntroTime, ChosenMood.IntroDuration) && MoodNear(Net->ArenaIntroDuration, ChosenMood.IntroDuration));

	// The real multicast entry point runs locally and ignores invalid slots.
	Net->MulticastArenaIntro(ChosenMood.Slot);
	Net->MulticastArenaIntro(-1);
	Net->MulticastArenaIntro(WS2ArenaAtmosphere::MoodCount);
	TestTrue(TEXT("intro RPC keeps the run state"), !Mode->HasFinishedRun());

	// Dedicated server world: the real RPC path must return early and stay mute.
	if (GEngine && TestNotNull(TEXT("game engine available for dedicated check"), GEngine))
	{
		FWorldContext* Ctx = GEngine->GetWorldContextFromWorld(World);
		bool bCreatedContext = false;
		if (!Ctx)
		{
			Ctx = &GEngine->CreateNewWorldContext(EWorldType::Game);
			Ctx->SetCurrentWorld(World);
			bCreatedContext = true;
		}
		const bool bWasDedicated = Ctx->RunAsDedicated;
		Ctx->RunAsDedicated = true;
		UNetDriver* Driver = NewObject<UDemoNetDriver>(World);
		Driver->World = World;
		World->SetNetDriver(Driver);
		TestTrue(TEXT("dedicated test world reports NM_DedicatedServer"),
			World->GetNetMode() == NM_DedicatedServer);
		Net->MulticastArenaIntro(ChosenMood.Slot);
		TestTrue(TEXT("dedicated server intro call keeps the run state"), !Mode->HasFinishedRun());
		World->SetNetDriver(nullptr);
		Ctx->RunAsDedicated = bWasDedicated;
		if (bCreatedContext)
		{
			GEngine->DestroyWorldContext(World);
		}
	}

	FWS2RunState HudState;
	Net->BuildHudState(0, HudState);
	TestEqual(TEXT("HUD state carries the mood label"), HudState.ArenaMoodLabel, FString(ChosenMood.Label));
	TestEqual(TEXT("HUD state carries the mood tagline"), HudState.ArenaMoodTagline, FString(ChosenMood.Tagline));
	TestTrue(TEXT("HUD state carries the intro timer"), HudState.ArenaIntroTime > 0.f);

	// Real UpdateState timer drains the intro card; no reset before it ends.
	FWS2ArenaAtmosphereTestAccess::AdvanceState(*Mode, 0.75f);
	TestTrue(TEXT("state timer counts the intro down"),
		MoodNear(Mode->GetState().ArenaIntroTime, ChosenMood.IntroDuration - 0.75f));
	FWS2ArenaAtmosphereTestAccess::UpdateNetState(*Mode);
	TestTrue(TEXT("net intro timer counts down too"),
		MoodNear(Net->ArenaIntroTime, ChosenMood.IntroDuration - 0.75f));
	FWS2ArenaAtmosphereTestAccess::AdvanceState(*Mode, ChosenMood.IntroDuration);
	TestTrue(TEXT("intro timer ends at zero"), Mode->GetState().ArenaIntroTime <= 0.f);

	// HUD wave-card label and run-start card across layouts.
	{
		FMoodReduceFlashGuard FlashGuard;
		FMoodLowVisionGuard VisionGuard;
		WS2InterfaceStyle::SetReduceFlashEnabled(false);
		WS2InterfaceStyle::SetLowVisionEnabled(false);
		HudState.ArenaIntroTime = HudState.ArenaIntroDuration * 0.5f;
		TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>(HudState);
		TSharedRef<SWS2Hud> DesktopHud = SNew(SWS2Hud).State(Model).MobileLayout(false);
		TSharedRef<SWS2Hud> MobileHud = SNew(SWS2Hud).State(Model).MobileLayout(true);
		TestTrue(TEXT("desktop intro card is visible"), DesktopHud->IsArenaIntroVisible());
		TestTrue(TEXT("touch intro card is visible"), MobileHud->IsArenaIntroVisible());
		TestTrue(TEXT("intro title names arena and mood"),
			DesktopHud->GetArenaIntroTitleForTest().Contains(Chosen->Name)
			&& DesktopHud->GetArenaIntroTitleForTest().Contains(ChosenMood.Label));
		TestEqual(TEXT("intro subline is the tagline"), DesktopHud->GetArenaIntroSublineForTest(), FString(ChosenMood.Tagline));
		TestTrue(TEXT("intro colour uses the arena accent"),
			MoodColorNear(DesktopHud->GetArenaIntroColorForTest(), FLinearColor(ChosenMood.Accent.R, ChosenMood.Accent.G,
				ChosenMood.Accent.B, 1.f)));
		TestEqual(TEXT("wave card shows the mood label"), DesktopHud->GetArenaMoodLineForTest(), FString(ChosenMood.Label));
		TestTrue(TEXT("wave card mood colour uses the accent"),
			MoodColorNear(DesktopHud->GetArenaMoodColorForTest(), FLinearColor(ChosenMood.Accent.R,
				ChosenMood.Accent.G, ChosenMood.Accent.B, 1.f)));

		WS2InterfaceStyle::SetReduceFlashEnabled(true);
		TSharedRef<SWS2Hud> ReducedHud = SNew(SWS2Hud).State(Model).MobileLayout(false);
		const float ReducedAlpha = ReducedHud->GetArenaIntroColorForTest().A;
		TestTrue(TEXT("reduced flash keeps the intro card but caps its alpha"),
			ReducedHud->IsArenaIntroVisible() && ReducedAlpha > 0.5f && ReducedAlpha <= ReduceFlashIntroAlpha + 0.001f);
		WS2InterfaceStyle::SetReduceFlashEnabled(false);
		WS2InterfaceStyle::SetLowVisionEnabled(true);
		TSharedRef<SWS2Hud> LowVisionHud = SNew(SWS2Hud).State(Model).MobileLayout(false);
		TestTrue(TEXT("low vision keeps the intro card and mood label"),
			LowVisionHud->IsArenaIntroVisible() && LowVisionHud->GetArenaMoodLineForTest() == ChosenMood.Label);
		WS2InterfaceStyle::SetLowVisionEnabled(false);
		Model->ArenaIntroTime = 0.f;
		TSharedRef<SWS2Hud> ExpiredHud = SNew(SWS2Hud).State(Model).MobileLayout(false);
		TestFalse(TEXT("expired intro card hides"), ExpiredHud->IsArenaIntroVisible());
		TestEqual(TEXT("mood label stays in the wave card after the intro"), ExpiredHud->GetArenaMoodLineForTest(),
			FString(ChosenMood.Label));
		Model->ArenaIntroTime = Model->ArenaIntroDuration * 0.5f;
		Model->bShopOpen = true;
		TSharedRef<SWS2Hud> ShopHud = SNew(SWS2Hud).State(Model).MobileLayout(false);
		TestFalse(TEXT("intro card hides in the shop"), ShopHud->IsArenaIntroVisible());
		Model->bShopOpen = false;
		Model->Outcome = EWS2RunOutcome::Defeat;
		TSharedRef<SWS2Hud> ResultHud = SNew(SWS2Hud).State(Model).MobileLayout(false);
		TestFalse(TEXT("intro card hides on the result screen"), ResultHud->IsArenaIntroVisible());
	}

	// World layer through the real BuildAtmosphere path: static arenas, no motes.
	for (const WS2::FArenaDef& Def : Db.Arenas)
	{
		const FMood* Mood = Find(Def.Id);
		if (!Mood)
		{
			continue;
		}
		AWS2Arena* MoodArena = World->SpawnActor<AWS2Arena>();
		if (!TestNotNull(*FString::Printf(TEXT("mood arena %s spawned"), *Def.Id), MoodArena))
		{
			continue;
		}
		MoodArena->Configure(Def);
		const int32 BlocksBefore = MoodArena->Blocks.Num();
		const FString ModsBefore = MoodArena->GetModSummary();
		FWS2ArenaAtmosphereTestAccess::BuildAtmosphere(*MoodArena);
		TestEqual(TEXT("mood layer leaves arena blocks unchanged"), MoodArena->Blocks.Num(), BlocksBefore);
		TestEqual(TEXT("mood layer leaves hazard summary unchanged"), MoodArena->GetModSummary(), ModsBefore);
		const bool bPlain = Def.Theme == TEXT("schlicht");
		TestEqual(TEXT("plain arena uses the plain theme"), bPlain, Def.Id == TEXT("proberaum"));
		const bool bShouldHaveClouds = !bPlain && Def.Id != TEXT("labor");
		TestEqual(TEXT("cloud layers follow the arena rule"),
			FWS2ArenaAtmosphereTestAccess::RimClouds(*MoodArena) != nullptr, bShouldHaveClouds);
		if (bShouldHaveClouds)
		{
			TestEqual(TEXT("haze cloud layer has three bands"),
				FWS2ArenaAtmosphereTestAccess::RimClouds(*MoodArena)->GetInstanceCount(), 3);
			TestEqual(TEXT("shadow cloud layer has three bands"),
				FWS2ArenaAtmosphereTestAccess::CloudShadows(*MoodArena)->GetInstanceCount(), 3);
		}
		FWS2ArenaAtmosphereTestAccess::AnimateAtmosphere(*MoodArena, 10.0);
		World->DestroyActor(MoodArena);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ArenaRulesCatalogTest, "WS2.Arena.Rules.Catalog",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ArenaRulesCatalogTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loads"), Db.EnsureLoaded()))
	{
		return false;
	}
	FString Error;
	TestTrue(TEXT("arena rule table validates"), WS2ArenaRules::Validate(&Error));
	if (!Error.IsEmpty())
	{
		AddError(Error);
	}
	TestEqual(TEXT("one rule for each arena"), WS2ArenaRules::RuleCount, Db.Arenas.Num());
	TArray<FString> Lines;
	for (const WS2::FArenaDef& Arena : Db.Arenas)
	{
		const WS2ArenaRules::FRule* Rule = WS2ArenaRules::Find(Arena.Id);
		if (!TestNotNull(*FString::Printf(TEXT("rule exists for %s"), *Arena.Id), Rule))
		{
			continue;
		}
		TestTrue(TEXT("rule name is readable"), FString(Rule->Name).Len() >= 3);
		TestTrue(TEXT("rule description is readable"), FString(Rule->Desc).Len() >= 6);
		const FString Line = WS2ArenaRules::BuildRuleLine(Arena.Id);
		TestTrue(TEXT("rule line names rule and effect"),
			Line.StartsWith(TEXT("SONDERREGEL · ")) && Line.Contains(Rule->Name) && Line.Contains(Rule->Desc));
		TestFalse(TEXT("rule line is distinct"), Lines.Contains(Line));
		Lines.Add(Line);
		const FString CardText = WS2ArenaRules::BuildRuleCardText(Line);
		TArray<FString> CardLines;
		CardText.ParseIntoArrayLines(CardLines);
		TestEqual(*FString::Printf(TEXT("%s card text has two lines"), *Arena.Id), CardLines.Num(), 2);
		if (CardLines.Num() == 2)
		{
			TestEqual(*FString::Printf(TEXT("%s card line 1 names the rule"), *Arena.Id), CardLines[0],
				FString::Printf(TEXT("SONDERREGEL · %s"), Rule->Name));
			TestEqual(*FString::Printf(TEXT("%s card line 2 is the effect"), *Arena.Id), CardLines[1],
				FString(Rule->Desc));
		}
	}
	TestEqual(TEXT("rule card text without a separator stays unchanged"),
		WS2ArenaRules::BuildRuleCardText(TEXT("OHNE TRENNER")), FString(TEXT("OHNE TRENNER")));
	TestTrue(TEXT("empty rule card text stays empty"), WS2ArenaRules::BuildRuleCardText(FString()).IsEmpty());
	TestTrue(TEXT("unknown arena has no rule"), WS2ArenaRules::Find(TEXT("unbekannt")) == nullptr);
	TestTrue(TEXT("unknown arena has an empty rule line"), WS2ArenaRules::BuildRuleLine(TEXT("unbekannt")).IsEmpty());
	TestTrue(TEXT("unknown arena falls back to a neutral rule"),
		WS2ArenaRules::FindOrNone(TEXT("unbekannt")).StartMaterials == 0
		&& FMath::IsNearlyEqual(WS2ArenaRules::FindOrNone(TEXT("unbekannt")).EnemyHpMul, 1.f));

	const WS2ArenaRules::FRule* Kurpark = WS2ArenaRules::Find(TEXT("kurpark"));
	TestTrue(TEXT("kurpark rule grants start materials"),
		Kurpark && Kurpark->StartMaterials == 8 && Kurpark->FreeRerolls == 0);
	const WS2ArenaRules::FRule* Innenstadt = WS2ArenaRules::Find(TEXT("innenstadt"));
	TestTrue(TEXT("innenstadt rule grants a free reroll"), Innenstadt && Innenstadt->FreeRerolls == 1);
	const WS2ArenaRules::FRule* Neroberg = WS2ArenaRules::Find(TEXT("neroberg"));
	TestTrue(TEXT("neroberg rule raises enemy health"), Neroberg && Neroberg->EnemyHpMul > 1.f);
	const WS2ArenaRules::FRule* Rheinufer = WS2ArenaRules::Find(TEXT("rheinufer"));
	TestTrue(TEXT("rheinufer rule slows enemies"), Rheinufer && Rheinufer->EnemySpeedMul < 1.f);

	const TArray<FString> LobbyIds = { TEXT("kurpark"), TEXT("rheinufer"), TEXT("proberaum") };
	for (int32 Index = 0; Index < LobbyIds.Num(); ++Index)
	{
		TestEqual(TEXT("lobby rule line matches the selected arena"),
			WS2ArenaRules::BuildLobbyRuleLine(LobbyIds, Index), WS2ArenaRules::BuildRuleLine(LobbyIds[Index]));
	}
	TestTrue(TEXT("lobby rule line changes with the selection"),
		WS2ArenaRules::BuildLobbyRuleLine(LobbyIds, 0) != WS2ArenaRules::BuildLobbyRuleLine(LobbyIds, 1));
	TestTrue(TEXT("lobby rule line is empty out of range"), WS2ArenaRules::BuildLobbyRuleLine(LobbyIds, 99).IsEmpty());

	const WS2::FArenaDef* Plain = Db.FindArena(TEXT("proberaum"));
	if (TestNotNull(TEXT("plain arena data exists"), Plain))
	{
		TestEqual(TEXT("plain arena uses the plain theme"), Plain->Theme, FString(TEXT("schlicht")));
		TestEqual(TEXT("plain arena has no buildings"), Plain->Buildings, 0);
		TestEqual(TEXT("plain arena has no cover"), Plain->Cover, 0);
		TestEqual(TEXT("plain arena has no poison"), Plain->Poison, 0);
		TestEqual(TEXT("plain arena has no speed fields"), Plain->SpeedField, 0);
		TestEqual(TEXT("plain arena has no moving walls"), Plain->MovingWalls, 0);
		TestFalse(TEXT("plain arena text does not promise a grid"), Plain->Desc.Contains(TEXT("Raster"))
			|| Plain->Desc.Contains(TEXT("Linien")));
		TestTrue(TEXT("plain arena text promises only ground and border"), Plain->Desc.Contains(TEXT("Nur Boden")));
		const WS2ArenaAtmosphere::FMood* PlainMood = WS2ArenaAtmosphere::Find(TEXT("proberaum"));
		if (TestNotNull(TEXT("plain arena mood exists"), PlainMood))
		{
			TestFalse(TEXT("plain arena tagline does not promise a grid"),
				FString(PlainMood->Tagline).Contains(TEXT("Raster"))
				|| FString(PlainMood->Tagline).Contains(TEXT("Linien")));
		}
	}
	// One helper applies the rule to run state: line, materials and rerolls.
	{
		FWS2RunState Applied;
		Applied.Materials = 59;
		Applied.FreeRerolls = 3;
		const WS2ArenaRules::FRule& AppliedRule = WS2ArenaRules::ApplyToRunState(Applied, TEXT("kurpark"), 46, true, true);
		TestEqual(TEXT("rule helper returns the arena rule"), FString(AppliedRule.Name), FString(TEXT("Brunnenpause")));
		TestEqual(TEXT("rule helper sets line and start materials"),
			Applied.ArenaRuleLine, WS2ArenaRules::BuildRuleLine(TEXT("kurpark")));
		TestEqual(TEXT("rule helper adds the material bonus"), Applied.Materials, 46 + 8);
		TestEqual(TEXT("rule helper resets free rerolls"), Applied.FreeRerolls, 0);
		const WS2ArenaRules::FRule& RerollRule = WS2ArenaRules::ApplyToRunState(Applied, TEXT("innenstadt"), 46, false, true);
		TestEqual(TEXT("rule helper applies the reroll arena"), FString(RerollRule.Name), FString(TEXT("Ladenöffnung")));
		TestEqual(TEXT("rule helper keeps materials when not requested"), Applied.Materials, 46 + 8);
		TestEqual(TEXT("rule helper sets one free reroll"), Applied.FreeRerolls, 1);
		TestEqual(TEXT("rule helper start material lookup matches"),
			WS2ArenaRules::StartMaterialsFor(TEXT("warmerdamm"), 46), 58);
	}
	const WS2::FArenaDef* Default = WS2ArenaProgression::SelectArena(Db, 0);
	TestTrue(TEXT("fresh profile still starts in kurpark"), Default && Default->Id == TEXT("kurpark"));
	TArray<const WS2::FArenaDef*> Unlocked;
	WS2ArenaProgression::CollectUnlockedArenas(Db, 0, Unlocked);
	TestTrue(TEXT("plain arena is unlocked from the start"),
		Unlocked.ContainsByPredicate([](const WS2::FArenaDef* Arena) { return Arena && Arena->Id == TEXT("proberaum"); }));

	// HUD carries the rule line in the intro card and on the wave card. Both
	// cards show the rule name and its effect on two lines.
	TSharedPtr<FWS2RunState> State = MakeShared<FWS2RunState>();
	State->ArenaRuleLine = WS2ArenaRules::BuildRuleLine(TEXT("kurpark"));
	const FString ExpectedRuleText = WS2ArenaRules::BuildRuleCardText(State->ArenaRuleLine);
	TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(State).MobileLayout(false);
	TestEqual(TEXT("HUD shows the arena rule line"), Hud->GetArenaIntroRuleForTest(), ExpectedRuleText);
	TestEqual(TEXT("HUD wave card shows the arena rule line"), Hud->GetArenaRuleLineForTest(), ExpectedRuleText);
	TestEqual(TEXT("rule line splits name and effect into exactly two lines"),
		ExpectedRuleText, FString(TEXT("SONDERREGEL · Brunnenpause\n+8 Startmaterialien")));
	TSharedRef<SWS2Hud> MobileRuleHud = SNew(SWS2Hud).State(State).MobileLayout(true);
	TestEqual(TEXT("touch intro card shows the arena rule line"), MobileRuleHud->GetArenaIntroRuleForTest(), ExpectedRuleText);
	TestEqual(TEXT("touch wave card shows the arena rule line"), MobileRuleHud->GetArenaRuleLineForTest(), ExpectedRuleText);
	State->ArenaRuleLine.Reset();
	TestTrue(TEXT("HUD hides an empty rule line"),
		Hud->GetArenaIntroRuleForTest().IsEmpty() && Hud->GetArenaRuleLineForTest().IsEmpty());
	TestTrue(TEXT("touch HUD hides an empty rule line"),
		MobileRuleHud->GetArenaIntroRuleForTest().IsEmpty() && MobileRuleHud->GetArenaRuleLineForTest().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ArenaRulesRuntimeTest, "WS2.Arena.Rules.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ArenaRulesRuntimeTest::RunTest(const FString&)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loads"), Db.EnsureLoaded()))
	{
		return false;
	}

	// 1. Material bonus, rule line, replication and restart: warmerdamm (+12).
	{
		FRuleArenaWorld Fixture;
		if (!TestTrue(TEXT("warmerdamm world starts"), SetupRuleArenaWorld(Fixture, TEXT("warmerdamm"))))
		{
			return false;
		}
		const WS2ArenaRules::FRule* ExpectedRule = WS2ArenaRules::Find(TEXT("warmerdamm"));
		if (!TestNotNull(TEXT("warmerdamm rule exists"), ExpectedRule))
		{
			return false;
		}
		FWS2ArenaAtmosphereTestAccess::SetProfile(*Fixture.Mode, NewObject<UWS2SaveGame>(Fixture.Mode));
		FWS2ArenaAtmosphereTestAccess::SetSkipProfileStorage(*Fixture.Mode, true);
		FWS2ArenaAtmosphereTestAccess::SuppressVictoryReportWrite(*Fixture.Mode);
		Fixture.Mode->StartRun();
		if (!TestTrue(TEXT("warmerdamm run starts"), Fixture.Mode->IsRunStarted()))
		{
			return false;
		}
		const FWS2RunState& Started = Fixture.Mode->GetState();
		const int32 BaseMaterials = FWS2ArenaAtmosphereTestAccess::StartingMaterials(*Fixture.Mode);
		TestEqual(TEXT("warmerdamm starts with the increased material balance"), Started.Materials,
			BaseMaterials + ExpectedRule->StartMaterials);
		TestEqual(TEXT("warmerdamm starts with the rule line"), Started.ArenaRuleLine,
			WS2ArenaRules::BuildRuleLine(*ExpectedRule));
		TestTrue(TEXT("warmerdamm rule line names the rule"),
			Started.ArenaRuleLine.Contains(FString(ExpectedRule->Name)));
		FWS2ArenaAtmosphereTestAccess::UpdateNetState(*Fixture.Mode);
		TestEqual(TEXT("warmerdamm rule line reaches the replicated game state"),
			Fixture.Net->ArenaRuleLine, Started.ArenaRuleLine);
		TestEqual(TEXT("warmerdamm start materials reach the replicated game state"),
			Fixture.Net->Materials, Started.Materials);

		// RestartFinishedRun keeps the rule line, the rule name and the start-material bonus.
		FWS2ArenaAtmosphereTestAccess::SetOutcome(*Fixture.Mode, EWS2RunOutcome::Defeat);
		const int32 OldSerial = Started.RunSerial;
		Fixture.Mode->RestartFinishedRun();
		const FWS2RunState& Restarted = Fixture.Mode->GetState();
		TestTrue(TEXT("warmerdamm restart starts a fresh run"), Fixture.Mode->IsRunStarted()
			&& Restarted.Outcome == EWS2RunOutcome::InProgress && Restarted.RunSerial != OldSerial);
		TestEqual(TEXT("warmerdamm restart keeps the rule line"), Restarted.ArenaRuleLine,
			WS2ArenaRules::BuildRuleLine(*ExpectedRule));
		TestTrue(TEXT("warmerdamm restart keeps the rule name"),
			Restarted.ArenaRuleLine.Contains(FString(ExpectedRule->Name)));
		TestEqual(TEXT("warmerdamm restart keeps the material bonus"), Restarted.Materials,
			BaseMaterials + ExpectedRule->StartMaterials);
		FWS2ArenaAtmosphereTestAccess::UpdateNetState(*Fixture.Mode);
		TestEqual(TEXT("restarted game state carries the rule line"), Fixture.Net->ArenaRuleLine,
			Restarted.ArenaRuleLine);
		TestEqual(TEXT("restarted game state carries the material bonus"), Fixture.Net->Materials,
			Restarted.Materials);
	}

	// 2. Free reroll: innenstadt grants one reroll that works without material cost.
	{
		FRuleArenaWorld Fixture;
		if (!TestTrue(TEXT("innenstadt world starts"), SetupRuleArenaWorld(Fixture, TEXT("innenstadt"))))
		{
			return false;
		}
		FWS2ArenaAtmosphereTestAccess::SetProfile(*Fixture.Mode, NewObject<UWS2SaveGame>(Fixture.Mode));
		FWS2ArenaAtmosphereTestAccess::SetSkipProfileStorage(*Fixture.Mode, true);
		Fixture.Mode->StartRun();
		if (!TestTrue(TEXT("innenstadt run starts"), Fixture.Mode->IsRunStarted()))
		{
			return false;
		}
		const FWS2RunState& Started = Fixture.Mode->GetState();
		TestEqual(TEXT("innenstadt starts with one free reroll"), Started.FreeRerolls, 1);
		TestEqual(TEXT("innenstadt rule line is applied"), Started.ArenaRuleLine,
			WS2ArenaRules::BuildRuleLine(TEXT("innenstadt")));
		Fixture.Mode->OpenShop(false);
		if (!TestTrue(TEXT("innenstadt shop opens"), Fixture.Mode->IsShopOpen()))
		{
			return false;
		}
		const int32 RevisionBefore = FWS2ArenaAtmosphereTestAccess::PersonalRevision(*Fixture.Mode, Fixture.Pawn);
		if (!TestTrue(TEXT("innenstadt personal shop exists"), RevisionBefore >= 0))
		{
			return false;
		}
		const int32 Cost = FWS2RunState::ShopRerollCost(Started.Wave, 0);
		const int32 LowBalance = FMath::Max(0, Cost - 1);
		FWS2ArenaAtmosphereTestAccess::SetMaterials(*Fixture.Mode, LowBalance);
		Fixture.Mode->RerollShop(RevisionBefore, Fixture.Pawn);
		TestEqual(TEXT("free reroll consumes no materials"), Fixture.Mode->GetState().Materials, LowBalance);
		TestEqual(TEXT("free reroll decrements the free reroll counter"), Fixture.Mode->GetState().FreeRerolls, 0);
		TestEqual(TEXT("free reroll refills the merchant"),
			FWS2ArenaAtmosphereTestAccess::PersonalMerchantRerolls(*Fixture.Mode, Fixture.Pawn), 1);
		const int32 RevisionAfter = FWS2ArenaAtmosphereTestAccess::PersonalRevision(*Fixture.Mode, Fixture.Pawn);
		TestTrue(TEXT("free reroll changes the shop revision"), RevisionAfter != RevisionBefore);
		// With no free reroll left the same low balance cannot pay for another reroll.
		Fixture.Mode->RerollShop(RevisionAfter, Fixture.Pawn);
		TestEqual(TEXT("reroll without materials is refused"), Fixture.Mode->GetState().Materials, LowBalance);
		TestEqual(TEXT("refused reroll keeps the merchant reroll count"),
			FWS2ArenaAtmosphereTestAccess::PersonalMerchantRerolls(*Fixture.Mode, Fixture.Pawn), 1);
		TestEqual(TEXT("refused reroll keeps the shop revision"),
			FWS2ArenaAtmosphereTestAccess::PersonalRevision(*Fixture.Mode, Fixture.Pawn), RevisionAfter);
	}

	// 3. Enemy multipliers reach the live wave director for hp and speed arenas.
	const auto CheckThreatRule = [this](const FString& ArenaId, float ExpectedHpMul, float ExpectedSpeedMul)
	{
		FRuleArenaWorld Fixture;
		const FString Prefix = FString::Printf(TEXT("%s "), *ArenaId);
		if (!TestTrue(*(Prefix + TEXT("world starts")), SetupRuleArenaWorld(Fixture, ArenaId)))
		{
			return;
		}
		FWS2ArenaAtmosphereTestAccess::SetProfile(*Fixture.Mode, NewObject<UWS2SaveGame>(Fixture.Mode));
		FWS2ArenaAtmosphereTestAccess::SetSkipProfileStorage(*Fixture.Mode, true);
		Fixture.Mode->StartRun();
		if (!TestTrue(*(Prefix + TEXT("run starts")), Fixture.Mode->IsRunStarted()))
		{
			return;
		}
		UWS2WaveDirector* Director = Fixture.Mode->GetDirector();
		if (!TestNotNull(*(Prefix + TEXT("director exists")), Director))
		{
			return;
		}
		const WS2Mastery::FThreatModifiers Base = WS2Mastery::ThreatModifiers(
			FWS2ArenaAtmosphereTestAccess::ThreatTier(*Fixture.Mode));
		TestTrue(*(Prefix + TEXT("health multiplier is applied")),
			FMath::IsNearlyEqual(Director->GetThreatHealthMul(), Base.EnemyHp * ExpectedHpMul, 0.001f));
		TestTrue(*(Prefix + TEXT("damage multiplier stays unchanged")),
			FMath::IsNearlyEqual(Director->GetThreatDamageMul(), Base.EnemyDamage, 0.001f));
		TestTrue(*(Prefix + TEXT("speed multiplier is applied")),
			FMath::IsNearlyEqual(Director->GetThreatSpeedMul(), Base.EnemySpeed * ExpectedSpeedMul, 0.001f));
		TestEqual(*(Prefix + TEXT("rule line is applied")), Fixture.Mode->GetState().ArenaRuleLine,
			WS2ArenaRules::BuildRuleLine(ArenaId));
		TestEqual(*(Prefix + TEXT("rule starts without material bonus")),
			Fixture.Mode->GetState().Materials, FWS2ArenaAtmosphereTestAccess::StartingMaterials(*Fixture.Mode));
	};
	CheckThreatRule(TEXT("neroberg"), 1.10f, 1.f);
	CheckThreatRule(TEXT("labor"), 1.f, 1.06f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ArenaOccluderRuntimeTest, "WS2.Arena.Sightlines.OccluderRuntime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ArenaOccluderRuntimeTest::RunTest(const FString& Parameters)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!TestNotNull(TEXT("cube mesh loads"), Cube))
	{
		return false;
	}
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	FMoodWorldCleanup WorldCleanup{ World };
	World->SetGameInstance(NewObject<UGameInstance>(GetTransientPackage()));
	AWS2Arena* Arena = World->SpawnActor<AWS2Arena>();
	if (!TestNotNull(TEXT("arena spawns"), Arena))
	{
		return false;
	}
	UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Arena);
	Mesh->SetStaticMesh(Cube);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetupAttachment(Arena->GetRootComponent());
	Mesh->SetRelativeLocation(FVector(0.0, 0.0, 200.0));
	Mesh->SetRelativeScale3D(FVector(2.0, 2.0, 4.0));
	Mesh->RegisterComponent();
	FWS2ArenaAtmosphereTestAccess::RememberVisibilityOccluder(*Arena, *Mesh, 7);
	TestEqual(TEXT("tall runtime mesh registers as a visibility occluder"),
		FWS2ArenaAtmosphereTestAccess::VisibilityOccluderCount(*Arena), 1);
	const FBox Subject(FVector(-44.0, -44.0, 0.0), FVector(44.0, 44.0, 100.0));
	const FVector View(0.0, 0.0, 1000.0);
	TArray<FBox> Subjects;
	Subjects.Add(Subject);
	FWS2ArenaAtmosphereTestAccess::ApplyVisibilityOccluders(*Arena, View, Subjects, 0.08f);
	TestTrue(TEXT("runtime occluder opens fully for a blocking sightline"),
		FMath::IsNearlyEqual(FWS2ArenaAtmosphereTestAccess::OccluderOpen(*Arena), 1.f, 0.001f));
	const double LoweredScaleZ = Mesh->GetRelativeScale3D().Z;
	TestTrue(TEXT("runtime occluder mesh Z scale lowers from 4.0 to the cutaway height"),
		LoweredScaleZ > 0.15 && LoweredScaleZ < 0.25);
	FWS2ArenaAtmosphereTestAccess::ClearOccluderHold(*Arena);
	TArray<FBox> SideSubjects;
	SideSubjects.Add(FBox(FVector(956.0, -44.0, 0.0), FVector(1044.0, 44.0, 100.0)));
	// The runtime clamps one update step to 0.10 s, so three steps close the 0.22 s restore.
	FWS2ArenaAtmosphereTestAccess::ApplyVisibilityOccluders(*Arena, View, SideSubjects, 0.10f);
	FWS2ArenaAtmosphereTestAccess::ApplyVisibilityOccluders(*Arena, View, SideSubjects, 0.10f);
	FWS2ArenaAtmosphereTestAccess::ApplyVisibilityOccluders(*Arena, View, SideSubjects, 0.02f);
	TestTrue(TEXT("runtime occluder closes again without a blocking sightline"),
		FMath::IsNearlyZero(FWS2ArenaAtmosphereTestAccess::OccluderOpen(*Arena), 0.001f));
	TestTrue(TEXT("runtime occluder mesh restores its full Z scale"),
		FMath::IsNearlyEqual(Mesh->GetRelativeScale3D().Z, 4.0, 0.001));
	return true;
}
#endif
