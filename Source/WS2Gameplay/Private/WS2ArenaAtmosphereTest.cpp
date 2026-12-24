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
	static void AnimateMood(AWS2Arena& Arena, double Seconds) { Arena.AnimateArenaMood(Seconds); }
	static UInstancedStaticMeshComponent* MoodMotes(AWS2Arena& Arena) { return Arena.MoodMotes; }
	static UInstancedStaticMeshComponent* RimClouds(AWS2Arena& Arena) { return Arena.RimClouds; }
	static UInstancedStaticMeshComponent* CloudShadows(AWS2Arena& Arena) { return Arena.CloudShadows; }
	static int32 MoodTransformCount(AWS2Arena& Arena) { return Arena.MoodTransforms.Num(); }
	static FTransform MoodTransform(AWS2Arena& Arena, int32 Index)
	{
		FTransform Out = FTransform::Identity;
		if (Arena.MoodMotes && Index >= 0 && Index < Arena.MoodMotes->GetInstanceCount())
		{
			Arena.MoodMotes->GetInstanceTransform(Index, Out, false);
		}
		return Out;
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

	int32 MoodDifferingTransforms(AWS2Arena& Arena, const TArray<FTransform>& Before)
	{
		int32 Count = 0;
		const int32 Total = FMath::Min(Before.Num(), FWS2ArenaAtmosphereTestAccess::MoodTransformCount(Arena));
		for (int32 Index = 0; Index < Total; ++Index)
		{
			const FTransform& After = FWS2ArenaAtmosphereTestAccess::MoodTransform(Arena, Index);
			if (!Before[Index].GetLocation().Equals(After.GetLocation(), 0.01)
				|| !Before[Index].GetScale3D().Equals(After.GetScale3D(), 0.0001))
			{
				++Count;
			}
		}
		return Count;
	}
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
	TArray<FLinearColor> Motifs;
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
		TestTrue(TEXT("mood cue has the arena prefix"),
			FString(Mood->CueName).StartsWith(TEXT("arena_mood_")));
		TestTrue(TEXT("mood motif key is readable"), FString(MotifKey(Mood->Motif)).Len() >= 3);
		TestTrue(TEXT("mood accent matches arena data accent"),
			MoodColorNear(Mood->Accent, ParseArenaHex(Arena.Accent), 0.004f));
		const FString Line = BuildMoodLine(Arena.Id);
		TestTrue(TEXT("mood line names label and tagline"),
			Line.Contains(Mood->Label) && Line.Contains(Mood->Tagline) && Line.Contains(TEXT(" · ")));
		TestTrue(TEXT("mood line is distinct"), !Lines.Contains(Line));
		Lines.Add(Line);
		TestTrue(TEXT("mood motif colour is distinct"), !Motifs.ContainsByPredicate(
			[Mood](const FLinearColor& Other) { return MoodColorNear(Other, Mood->MotifColor, 0.05f); }));
		Motifs.Add(Mood->MotifColor);
		const FString Title = BuildIntroTitle(Arena.Name, *Mood);
		TestTrue(TEXT("intro title names arena and mood"), Title.Contains(Arena.Name) && Title.Contains(Mood->Label));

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

	// World layer and clouds through the real BuildAtmosphere/AnimateAtmosphere path.
	TArray<FTransform> ChosenAtTen;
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
		UInstancedStaticMeshComponent* Motes = FWS2ArenaAtmosphereTestAccess::MoodMotes(*MoodArena);
		if (!TestNotNull(*FString::Printf(TEXT("%s builds its mood layer"), *Def.Id), Motes))
		{
			continue;
		}
		TestEqual(TEXT("mote instance count matches the table"), Motes->GetInstanceCount(), Mood->MoteCount);
		TestEqual(TEXT("mote transform buffer matches the table"),
			FWS2ArenaAtmosphereTestAccess::MoodTransformCount(*MoodArena), Mood->MoteCount);
		TestTrue(TEXT("mood motes have no collision"), Motes->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
		TestFalse(TEXT("mood motes cast no shadow"), Motes->CastShadow);
		TestFalse(TEXT("mood motes never affect navigation"), Motes->CanEverAffectNavigation());
		const bool bShouldHaveClouds = Def.Id != TEXT("labor");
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
		const FTransform First = FWS2ArenaAtmosphereTestAccess::MoodTransform(*MoodArena, 0);
		TArray<FTransform> AtTen;
		for (int32 Index = 0; Index < Mood->MoteCount; ++Index)
		{
			AtTen.Add(FWS2ArenaAtmosphereTestAccess::MoodTransform(*MoodArena, Index));
			const FVector Pos = AtTen.Last().GetLocation();
			TestTrue(TEXT("mote stays around the arena"),
				FMath::Abs(Pos.X) <= Def.W * 0.5f + Mood->DriftReach + 100.f
				&& FMath::Abs(Pos.Y) <= Def.H * 0.5f + Mood->DriftReach + 100.f
				&& Pos.Z > 0.f && Pos.Z < 220.f);
			TestTrue(TEXT("mote keeps a visible positive size"),
				AtTen.Last().GetScale3D().X > 0.01f && AtTen.Last().GetScale3D().Z > 0.01f);
		}
		FWS2ArenaAtmosphereTestAccess::AnimateAtmosphere(*MoodArena, 10.7);
		TestTrue(TEXT("motes move over time"), MoodDifferingTransforms(*MoodArena, AtTen) > 0);
		TestEqual(TEXT("animation keeps every instance"), Motes->GetInstanceCount(), Mood->MoteCount);

		// Reduced flash tones the flicker down without removing any mote.
		TArray<FTransform> FullAtEleven;
		FWS2ArenaAtmosphereTestAccess::AnimateMood(*MoodArena, 11.0);
		for (int32 Index = 0; Index < Mood->MoteCount; ++Index)
		{
			FullAtEleven.Add(FWS2ArenaAtmosphereTestAccess::MoodTransform(*MoodArena, Index));
		}
		FMoodReduceFlashGuard FlashGuard;
		WS2InterfaceStyle::SetReduceFlashEnabled(true);
		FWS2ArenaAtmosphereTestAccess::AnimateMood(*MoodArena, 11.0);
		const bool bHasReduceVariation = Mood->Motif == WS2ArenaAtmosphere::EMotif::SteamEmbers
			|| Mood->Motif == WS2ArenaAtmosphere::EMotif::LabSparks
			|| Mood->Motif == WS2ArenaAtmosphere::EMotif::EveningGold;
		const int32 ReduceDelta = MoodDifferingTransforms(*MoodArena, FullAtEleven);
		if (bHasReduceVariation)
		{
			TestTrue(TEXT("reduced flash tones the flicker or drift down for this motif"), ReduceDelta > 0);
		}
		else
		{
			TestEqual(TEXT("calm motifs are not altered by reduced flash"), ReduceDelta, 0);
		}
		TestEqual(TEXT("reduced flash keeps all motes visible"), Motes->GetInstanceCount(), Mood->MoteCount);
		WS2InterfaceStyle::SetReduceFlashEnabled(false);

		if (Def.Id == TEXT("warmerdamm"))
		{
			FWS2ArenaAtmosphereTestAccess::AnimateAtmosphere(*MoodArena, 10.0);
			ChosenAtTen = AtTen;
			TestTrue(TEXT("chosen arena mote starts above ground"), First.GetLocation().Z > 0.f);
		}
		World->DestroyActor(MoodArena);
	}

	// Distinct arenas do not share the same world layer.
	AWS2Arena* OtherArena = World->SpawnActor<AWS2Arena>();
	if (OtherArena)
	{
		const WS2::FArenaDef* OtherDef = Db.FindArena(TEXT("labor"));
		if (TestNotNull(TEXT("labor data exists"), OtherDef))
		{
			OtherArena->Configure(*OtherDef);
			FWS2ArenaAtmosphereTestAccess::BuildAtmosphere(*OtherArena);
			FWS2ArenaAtmosphereTestAccess::AnimateAtmosphere(*OtherArena, 10.0);
			const FMood& OtherMood = FindOrFallback(OtherDef->Id);
			TestTrue(TEXT("another arena uses its own mote count"),
				FWS2ArenaAtmosphereTestAccess::MoodMotes(*OtherArena)
				&& FWS2ArenaAtmosphereTestAccess::MoodMotes(*OtherArena)->GetInstanceCount() == OtherMood.MoteCount);
			TestFalse(TEXT("another arena moves its motes differently"),
				ChosenAtTen.IsEmpty()
				|| FWS2ArenaAtmosphereTestAccess::MoodTransform(*OtherArena, 0).GetLocation()
					.Equals(ChosenAtTen[0].GetLocation(), 0.01));
		}
	}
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
