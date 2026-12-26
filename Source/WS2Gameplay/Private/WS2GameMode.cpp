#include "WS2GameMode.h"
#include "WS2ProofCompat.h"
#include "WS2LanLobbyRules.h"
#include "WS2Mastery.h"
#include "WS2RunProgress.h"
#include "WS2RunReport.h"
#include "WS2ArenaProgression.h"
#include "WS2ArenaEvents.h"
#include "WS2ArenaAtmosphere.h"
#include "WS2ArenaRules.h"
#include "WS2BossAbilities.h"

#include "WS2AutoQuality.h"
#include "WS2Benchmark.h"
#include "WS2CombatFeel.h"
#include "WS2EvadeFeel.h"
#include "WS2EffectDensitySettings.h"
#include "WS2MusicSubsystem.h"
#include "WS2VideoOptions.h"
#include "WS2CoopSignals.h"
#include "WS2UpgradeFeel.h"
#include "WS2Haptics.h"
#include "WS2PerfRecorder.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RHIGlobals.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2CameraImpact.h"
#include "WS2PackageTrace.h"
#include "WS2Audio.h"
#include "WS2Crowd.h"
#include "WS2WaveCadence.h"
#include "WS2EvadePath.h"
#include "WS2EvadeProof.h"
#include "WS2GameState.h"
#include "WS2BrandmauerScreen.h"
#include "WS2LanReconnectClientSubsystem.h"
#include "WS2MerchantDraw.h"
#include "WS2Progression.h"
#include "WS2WeaponFusion.h"
#include "WS2PlayerController.h"
#include "WS2LanChatRules.h"
#include "WS2PlayerPawn.h"
#include "WS2Henry.h"
#include "WS2PlayerState.h"
#include "WS2ProjectileCover.h"
#include "WS2SaveGame.h"
#include "WS2ProfileBackup.h"
#include "WS2Diagnostics.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2, Log, All);

bool AWS2GameMode::IsNetVerifyRequested()
{
	int32 Value = 0;
	return FParse::Value(FCommandLine::Get(), TEXT("ws2netverify="), Value) && Value > 0;
}

static TAutoConsoleVariable<int32> CVarPerfMode(
	TEXT("ws2.PerfMode"), 0, TEXT("Spawn a performance horde immediately (0=off, 1=on)."));
static TAutoConsoleVariable<int32> CVarPerfCount(
	TEXT("ws2.PerfCount"), 300, TEXT("Enemy count used by ws2.PerfMode."));
static TAutoConsoleVariable<int32> CVarInvulnerable(
	TEXT("ws2.Invulnerable"), 0, TEXT("Benchmark/dev switch: player ignores contact damage."));
static TAutoConsoleVariable<int32> CVarAutoQuit(
	TEXT("ws2.AutoQuitSeconds"), 0, TEXT("Quit the run after N seconds (0=off)."));
static TAutoConsoleVariable<int32> CVarAutoShot(
	TEXT("ws2.ShotSeconds"), 8, TEXT("Take a screenshot after N seconds (0=off)."));
static TAutoConsoleVariable<int32> CVarAutoShot2(
	TEXT("ws2.ShotSeconds2"), 0, TEXT("Take a second (boss) screenshot after N seconds (0=off)."));
static TAutoConsoleVariable<int32> CVarPerfLog(
	TEXT("ws2.PerfLogSeconds"), 5, TEXT("Emit performance telemetry every N seconds (0=off)."));
static TAutoConsoleVariable<int32> CVarElite(
	TEXT("ws2.Elite"), 0, TEXT("Spawn the slice elite immediately (0=off, 1=on)."));
static TAutoConsoleVariable<FString> CVarArena(
	TEXT("ws2.Arena"), TEXT("kurpark"), TEXT("Arena id to load."));

namespace
{
	FString EscapeJson(const FString& Value)
	{
		FString Out = Value;
		Out.ReplaceInline(TEXT("\\"), TEXT("\\\\"));
		Out.ReplaceInline(TEXT("\""), TEXT("\\\""));
		Out.ReplaceInline(TEXT("\n"), TEXT("\\n"));
		Out.ReplaceInline(TEXT("\r"), TEXT(""));
		return Out;
	}

	// The level-up board and the amount of every card live in WS2Progression; this
	// wrapper only supplies the buyer's pick history and current stat values.
	TArray<FWS2ShopOffer> DrawLevelRewardOffers(const WS2::FDatabase& Db, int32 Wave, int32 Seed,
		const AWS2PlayerPawn* Buyer)
	{
		const auto PriorPicks = [Buyer](const FString& Id) { return Buyer ? Buyer->GetStatPickCount(Id) : 0; };
		const auto CurrentValue = [Buyer](const FString& Id) { return Buyer ? Buyer->GetStatValue(Id) : 0.f; };
		return WS2::Progression::LevelOffers(Db, Wave, Seed, PriorPicks, CurrentValue);
	}

	void ApplyArenaMoodState(FWS2RunState& State, const WS2ArenaAtmosphere::FMood& Mood, bool bArmIntro)
	{
		State.ArenaMoodLabel = Mood.Label;
		State.ArenaMoodTagline = Mood.Tagline;
		State.ArenaMoodColor = Mood.Accent;
		State.ArenaIntroDuration = Mood.IntroDuration;
		if (bArmIntro)
		{
			State.ArenaIntroTime = Mood.IntroDuration;
		}
	}
}

AWS2GameMode::AWS2GameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PlayerControllerClass = AWS2PlayerController::StaticClass();
	PlayerStateClass = AWS2PlayerState::StaticClass();
	GameStateClass = AWS2GameState::StaticClass();
	bPauseable = true;
	DefaultPawnClass = nullptr; // the slice spawns and possesses its pawn explicitly
}

void AWS2GameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	StartupOptions = Options;
	WS2_PROOF_VALUE("ws2campaignproofweapon=", CampaignProofWeapon);
	WS2_PROOF_VALUE("ws2campaignproofweapontier=", CampaignProofWeaponTier);
	bCampaignProofFixedLoadout = WS2_PROOF_FLAG("ws2campaignprooffixed");
	bCampaignProofScaling = WS2_PROOF_FLAG("ws2campaignproofscaling");
	bCampaignProofDeterministic = WS2_PROOF_FLAG("ws2campaignproofdeterministic");
	if (bCampaignProofDeterministic)
	{
		float ProofFixedHz = 60.f;
		WS2_PROOF_VALUE("ws2campaignprooffixedhz=", ProofFixedHz);
		FApp::SetFixedDeltaTime(1.0 / FMath::Clamp(ProofFixedHz, 20.f, 120.f));
		FApp::SetUseFixedTimeStep(true);
	}
	bBrandmauer = UGameplayStatics::ParseOption(Options, TEXT("ws2theme")) == TEXT("brandmauer");
	bWeaponFusionEnabled = UGameplayStatics::ParseOption(Options, TEXT("ws2fusion")) == TEXT("1")
		|| FParse::Param(FCommandLine::Get(), TEXT("ws2fusion"));
	{
		FString ModeOption = UGameplayStatics::ParseOption(Options, TEXT("ws2mode"));
		FString CommandMode;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2runmode="), CommandMode) && !CommandMode.IsEmpty())
		{
			ModeOption = CommandMode;
		}
		RunMode = WS2RunModes::ParseModeOption(ModeOption);
		{
			FString ThreatOption = UGameplayStatics::ParseOption(Options, TEXT("ws2threat"));
			FString CommandThreat;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2threat="), CommandThreat) && !CommandThreat.IsEmpty())
			{
				ThreatOption = CommandThreat;
			}
			ThreatTier = WS2Mastery::ParseThreatOption(ThreatOption);
		}
		RunDateKey.Reset();
		RunSeed = 0;
		int32 SeedOption = 0;
		bool bOptionSeed = FParse::Value(FCommandLine::Get(), TEXT("ws2runseed="), SeedOption);
		if (!bOptionSeed)
		{
			const FString SeedText = UGameplayStatics::ParseOption(Options, TEXT("ws2seed"));
			if (SeedText.IsNumeric())
			{
				SeedOption = FCString::Atoi(*SeedText);
				bOptionSeed = true;
			}
		}
		if (RunMode == EWS2RunMode::Daily)
		{
			const FDateTime UtcNow = FDateTime::UtcNow();
			RunDateKey = WS2RunModes::DailyDateKey(UtcNow);
			RunSeed = bOptionSeed ? SeedOption : WS2RunModes::DailySeedForDate(UtcNow);
		}
		else if (RunMode == EWS2RunMode::Endless)
		{
			RunSeed = bOptionSeed ? SeedOption : WS2RunModes::FreshEndlessSeed();
		}
		if (RunSeed < 0) RunSeed = -RunSeed;
	}

	const FString AutoOption = UGameplayStatics::ParseOption(Options, TEXT("autostart"));
	bAutostart = AutoOption == TEXT("1") || AutoOption.Equals(TEXT("true"), ESearchCase::IgnoreCase);
	const FString ArenaOption = UGameplayStatics::ParseOption(Options, TEXT("arena"));
	if (!ArenaOption.IsEmpty())
	{
		ArenaId = ArenaOption;
	}
	const FString HeroOption = UGameplayStatics::ParseOption(Options, TEXT("hero"));
	if (!HeroOption.IsEmpty())
	{
		RequestedHeroId = HeroOption;
	}
}

void AWS2GameMode::InitGameState()
{
	Super::InitGameState();
	if (AWS2GameState* SessionState = GetGameState<AWS2GameState>())
	{
		SessionState->bBrandmauer = bBrandmauer;
		SessionState->bWeaponFusionEnabled = bWeaponFusionEnabled;
		SessionState->RunMode = RunMode;
		SessionState->RunSeed = RunSeed;
		SessionState->DailyDateKey = RunDateKey;
	}
}

void AWS2GameMode::StartPlay()
{
	WS2Diagnostics::BeginSession(FDateTime::UtcNow());
	Super::StartPlay();

	HudState = MakeShared<FWS2RunState>();
	FrameSamples.Reserve(65536);
	SetFrameTag(TEXT("startup"));

	// Headless perf runs: -ws2perf=300 spawns the horde before the first frame
	// (ExecCmds arrive too late, after the map's StartPlay).
	FParse::Value(FCommandLine::Get(), TEXT("ws2perf="), PerfRequest);
	FParse::Value(FCommandLine::Get(), TEXT("ws2invuln="), InvulnRequest);
	{
		int32 BenchmarkRequest = 0;
		bBenchmark = FParse::Param(FCommandLine::Get(), TEXT("ws2benchmark"))
			|| (FParse::Value(FCommandLine::Get(), TEXT("ws2benchmark="), BenchmarkRequest) && BenchmarkRequest > 0);
		if (bBenchmark)
		{
			float SecondsValue = 4.f;
			FParse::Value(FCommandLine::Get(), TEXT("ws2benchmarkseconds="), SecondsValue);
			BenchmarkSeconds = FMath::Clamp(FMath::RoundToInt(SecondsValue), 1, 20);
			int32 EnemiesValue = 300;
			FParse::Value(FCommandLine::Get(), TEXT("ws2benchmarkenemies="), EnemiesValue);
			BenchmarkEnemies = FMath::Clamp(EnemiesValue, 20, 1200);
			if (PerfRequest <= 0)
			{
				PerfRequest = BenchmarkEnemies;
			}
			bNoScreenshots = true;
			InvulnRequest = FMath::Max(InvulnRequest, 1);
		}
	}
	FParse::Value(FCommandLine::Get(), TEXT("ws2auto="), AutoRequest);
	FParse::Value(FCommandLine::Get(), TEXT("ws2abilityautocast="), AbilityAutoCastAt);
	FParse::Value(FCommandLine::Get(), TEXT("ws2quit="), QuitRequest);
	FParse::Value(FCommandLine::Get(), TEXT("ws2shot="), ShotRequest);
	bNoScreenshots = ShotRequest < 0;
	FParse::Value(FCommandLine::Get(), TEXT("ws2elite="), EliteRequest);
	FParse::Value(FCommandLine::Get(), TEXT("ws2noboss="), NoBossRequest);
	FParse::Value(FCommandLine::Get(), TEXT("ws2alltypes="), AllTypesRequest);
	WS2_PROOF_VALUE("ws2bossproof=", BossProofRequest);
	FParse::Value(FCommandLine::Get(), TEXT("ws2arms="), ArmsRequest);
	FParse::Value(FCommandLine::Get(), TEXT("ws2items="), ItemsRequest);
	FParse::Value(FCommandLine::Get(), TEXT("ws2netverify="), NetVerifyRequest);
	bNetVerify = IsNetVerifyRequested() || NetVerifyRequest > 0;
	{
		int32 RequirePeer = 0;
		FString OutcomeProofMode;
		WS2_PROOF_VALUE("ws2runoutcomeproof=", OutcomeProofMode);
		const bool bOutcomeProofNeedsPeer = OutcomeProofMode == TEXT("coop") || OutcomeProofMode == TEXT("final");
		bRequirePeerBeforeRun = (bNetVerify || bOutcomeProofNeedsPeer)
			&& FParse::Value(FCommandLine::Get(), TEXT("ws2requirepeer="), RequirePeer) && RequirePeer > 0;
	}
	int32 FullRunRequest = 0;
	FParse::Value(FCommandLine::Get(), TEXT("ws2full="), FullRunRequest);
	bForceFullRun = FullRunRequest > 0;
	int32 WeaponAudioProofRequest = 0;
	WS2_PROOF_VALUE("ws2weaponaudioproof=", WeaponAudioProofRequest);
	WeaponAudioProofTakes = GetNetMode() == NM_Standalone ? FMath::Clamp(WeaponAudioProofRequest, 0, 3) : 0;
	int32 WeaponProjectileProofRequest = 0;
	WS2_PROOF_VALUE("ws2projectileproof=", WeaponProjectileProofRequest);
	bWeaponProjectileProof = GetNetMode() == NM_Standalone && WeaponProjectileProofRequest > 0;
	if (bWeaponProjectileProof)
	{
		WS2_PROOF_VALUE("ws2projectileproofdir=", WeaponProjectileProofDir);
		if (WeaponProjectileProofDir.IsEmpty())
		{
			WeaponProjectileProofDir = FPaths::Combine(FPaths::ProjectSavedDir(), WS2_PROOF_TEXT(TEXT("WS2/ProjectileProof"), TEXT("")));
		}
	}
	int32 MuzzleProofRequest = 0;
	WS2_PROOF_VALUE("ws2muzzleproof=", MuzzleProofRequest);
	MuzzleProof.bRequested = (GetNetMode() == NM_Standalone || GetNetMode() == NM_ListenServer)
		&& MuzzleProofRequest > 0;
#if !UE_BUILD_SHIPPING
	int32 ReloadProofRequest = 0;
	WS2_PROOF_VALUE("ws2reloadproof=", ReloadProofRequest);
	bReloadProof = GetNetMode() == NM_Standalone && ReloadProofRequest > 0;
	int32 WeaponRateProofRequest = 0;
	WS2_PROOF_VALUE("ws2weaponrateproof=", WeaponRateProofRequest);
	WeaponRateProof.bRequested = GetNetMode() == NM_Standalone && WeaponRateProofRequest > 0;
#else
	bReloadProof = false;
	WeaponRateProof.bRequested = false;
#endif
	FParse::Value(FCommandLine::Get(), TEXT("ws2shotname="), ScreenshotName);
	FParse::Value(FCommandLine::Get(), TEXT("ws2arena="), ArenaId);
	if (ArenaId.IsEmpty())
	{
		ArenaId = CVarArena.GetValueOnGameThread();
	}
	if (ArenaId.IsEmpty())
	{
		ArenaId = TEXT("kurpark");
	}
	FString CommandLineHero;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2hero="), CommandLineHero) && !CommandLineHero.IsEmpty())
	{
		RequestedHeroId = CommandLineHero;
	}
	bProofMode = AutoRequest > 0 || QuitRequest > 0 || AllTypesRequest > 0 || BossProofRequest > 0 ||
		ArmsRequest > 0 || ItemsRequest > 0 || bNetVerify || IsWeaponAudioProofActive() || bReloadProof ||
		bWeaponProjectileProof || WeaponRateProof.bRequested || MuzzleProof.bRequested || bBenchmark;
	if (bBenchmark)
	{
		// Keep the wave clock and the normal run length while benchmarking;
		// the run ends through the benchmark itself, never through CommitProfile.
		bForceFullRun = true;
		bBenchmarkOriginalAuto = WS2AutoQuality::Enabled();
		BenchmarkOriginalQuality = WS2VideoOptions::QualityLevel();
		BenchmarkOriginalDensity = static_cast<int32>(WS2EffectDensity::Current());
		if (const UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr)
		{
			BenchmarkOriginalRenderScale = User->GetResolutionScaleNormalized();
			BenchmarkOriginalQualityGroups = {
				User->GetViewDistanceQuality(), User->GetAntiAliasingQuality(), User->GetShadowQuality(),
				User->GetGlobalIlluminationQuality(), User->GetReflectionQuality(), User->GetPostProcessingQuality(),
				User->GetTextureQuality(), User->GetVisualEffectQuality(), User->GetFoliageQuality(),
				User->GetShadingQuality(), User->GetLandscapeQuality()
			};
		}
		WS2AutoQuality::SetEnabled(false);
	}
	int32 DiscoveryRequest = 0;
	bWaitForDiscovery =
		FParse::Value(FCommandLine::Get(), TEXT("ws2discover="), DiscoveryRequest) && DiscoveryRequest > 0;

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!Db.EnsureLoaded())
	{
		UE_LOG(LogWS2, Error, TEXT("WS2 database failed to load: %s"), *Db.LastError);
		return;
	}
	if (UGameplayStatics::ParseOption(StartupOptions, TEXT("ws2hostcontinue")) == TEXT("1") && GetNetMode() == NM_Standalone)
	{
		if (UWS2LanReconnectClientSubsystem* Reconnect = GetGameInstance()->GetSubsystem<UWS2LanReconnectClientSubsystem>())
		{
			PendingSoloCheckpoint = Reconnect->TakeLanContinuation();
		}
		bLanContinuationRun = PendingSoloCheckpoint != nullptr;
		bAutostart = bLanContinuationRun;
		bBrandmauer = PendingSoloCheckpoint && PendingSoloCheckpoint->bBrandmauer;
		bWeaponFusionEnabled = PendingSoloCheckpoint && PendingSoloCheckpoint->bWeaponFusionEnabled;
		if (PendingSoloCheckpoint)
		{
			ArenaId = PendingSoloCheckpoint->ArenaId;
			RequestedHeroId = PendingSoloCheckpoint->HeroId;
		}
	}
	else if (UGameplayStatics::ParseOption(StartupOptions, TEXT("ws2resume")) == TEXT("1") && GetNetMode() == NM_Standalone)
	{
		PendingSoloCheckpoint = CanUseSoloCheckpoint() ? LoadValidSoloCheckpoint(bBrandmauer) : nullptr;
		if (PendingSoloCheckpoint)
		{
			ArenaId = PendingSoloCheckpoint->ArenaId;
			RequestedHeroId = PendingSoloCheckpoint->HeroId;
			bAutostart = true;
			bWeaponFusionEnabled = PendingSoloCheckpoint->bWeaponFusionEnabled;
		}
		else
		{
			bAutostart = false;
			WS2PackageTrace::Write(TEXT("SOLO CHECKPOINT resume unavailable"));
		}
	}

	ShopPoolWeapons = Db.Weapons.Num();
	ShopPoolStats = Db.Stats.Num();
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		ShopPoolTiers += Weapon.Tiers.Num();
	}
	ShopPoolItems = Db.Items.Num();
	LoadProfile();

	SpawnWorld();
	SetFrameTag(TEXT("gameplay"));

	NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	if (NetState)
	{
		NetState->ArenaId = ArenaId;
		NetState->bBrandmauer = bBrandmauer;
		NetState->bWeaponFusionEnabled = bWeaponFusionEnabled;
		NetState->RunMode = RunMode;
		NetState->RunSeed = RunSeed;
		NetState->DailyDateKey = RunDateKey;
		NetState->ArenaName = State.ArenaName;
		NetState->ArenaExtent = Arena ? Arena->GetExtent() : FVector2D(1900.f, 1500.f);
		NetState->ArenaMods = State.ArenaMods;
		NetState->Materials = State.Materials;
		NetState->bRunStarted = false;
	}

	// The local player normally logs in before StartPlay. Spawn any controller
	// that is already waiting now that arena and crowd exist.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		EnsurePlayerForController(It->Get());
	}

	if ((bAutostart || (bProofMode && !bWaitForDiscovery)) && PlayerPawns.Num() > 0
		&& !(bRequirePeerBeforeRun && PlayerPawns.Num() < 2))
	{
		StartRun();
	}
}

void AWS2GameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	if (!NewPlayer)
	{
		return;
	}

	UE_LOG(LogWS2, Display, TEXT("POSTLOGIN %s local=%d"),
		*NewPlayer->GetName(), NewPlayer->IsLocalController() ? 1 : 0);
	WS2PackageTrace::Write(FString::Printf(TEXT("POSTLOGIN %s local=%d worldReady=%d players=%d"),
		*NewPlayer->GetName(), NewPlayer->IsLocalController() ? 1 : 0, bWorldReady ? 1 : 0, PlayerPawns.Num()));
	if (double* ClaimDeadline = PendingLanReconnectClaims.Find(TWeakObjectPtr<APlayerController>(NewPlayer)))
	{
		if (AWS2PlayerController* WS2Controller = Cast<AWS2PlayerController>(NewPlayer))
		{
			if (HasActiveLanReconnectRun())
			{
				*ClaimDeadline = FPlatformTime::Seconds() + 8.0;
				WS2Controller->ClientRequestReconnectClaim(SoloRunId);
			}
			else ResolveLanReconnectAsFresh(WS2Controller, TEXT("no_active_match"));
		}
	}
	else if (bWorldReady)
	{
		EnsurePlayerForController(NewPlayer);
	}
	// Late-join / reconnect: replay in-memory chat history to the new client.
	// No persistence beyond the session; history lives only in controller memory.
	if (AWS2PlayerController* NewWS2 = Cast<AWS2PlayerController>(NewPlayer))
	{
		AWS2PlayerController* HostController = nullptr;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			AWS2PlayerController* Candidate = Cast<AWS2PlayerController>(It->Get());
			if (Candidate && Candidate != NewWS2 && Candidate->HasAuthority() && Candidate->IsLocalController())
			{
				HostController = Candidate;
				break;
			}
		}
		if (HostController)
		{
			HostController->ReplayLanChatTo(NewWS2);
		}
	}

	if ((bAutostart || (bProofMode && !bWaitForDiscovery)) && !bRunStarted
		&& !(bRequirePeerBeforeRun && PlayerPawns.Num() < 2))
	{
		StartRun();
	}
}

void AWS2GameMode::Logout(AController* Exiting)
{
	APlayerController* PC = Cast<APlayerController>(Exiting);
	if (PC)
	{
		ActiveLanReconnectCredentials.Remove(TWeakObjectPtr<APlayerController>(PC));
		PendingLanReconnectClaims.Remove(TWeakObjectPtr<APlayerController>(PC));
		TWeakObjectPtr<AWS2PlayerPawn> WeakPawn = ControllerPawns.FindRef(PC);
		AWS2PlayerPawn* Pawn = WeakPawn.Get();
		if (Pawn)
		{
			PersonalMaterialBalances.Remove(TWeakObjectPtr<const AWS2PlayerPawn>(Pawn));
			RewardQueue.Remove(TWeakObjectPtr<AWS2PlayerPawn>(Pawn));
			PersonalShops.Remove(Pawn);
			PlayerPawns.Remove(Pawn);
			PlayerRespawnTimers.Remove(Pawn);
			DestroyHenryFor(Pawn);
			if (Crowd)
			{
				Crowd->RemovePlayer(Pawn);
			}
			if (PlayerPawn == Pawn)
		{
				PlayerPawn = PlayerPawns.Num() > 0 ? PlayerPawns[0] : nullptr;
			}
			Pawn->Destroy();
		}
		ControllerPawns.Remove(PC);
		// A client that leaves through QuitGame can lose its pawn before this
		// callback runs, which used to leave a destroyed pawn on the authority
		// roster and crashed the host a few frames later.
		PruneInvalidPlayerPawns();
		if (Crowd)
		{
			Crowd->PrunePlayers();
		}
		UE_LOG(LogWS2, Display, TEXT("LOGOUT %s pawn=%d players=%d"),
			*PC->GetName(), Pawn ? 1 : 0, PlayerPawns.Num());
		WS2PackageTrace::Write(FString::Printf(TEXT("LOGOUT %s pawn=%d players=%d"),
			*PC->GetName(), Pawn ? 1 : 0, PlayerPawns.Num()));
		if (bRunStarted && !HasFinishedRun() && !PlayerPawns.IsEmpty() && !HasStandingPlayers())
		{
			FinishRun(EWS2RunOutcome::Defeat);
		}
	}
	Super::Logout(Exiting);
}

void AWS2GameMode::PruneInvalidPlayerPawns()
{
	const int32 Before = PlayerPawns.Num();
	PlayerPawns.RemoveAll([](AWS2PlayerPawn* Candidate) { return !IsValid(Candidate); });
	if (!IsValid(PlayerPawn))
	{
		PlayerPawn = PlayerPawns.Num() > 0 ? PlayerPawns[0] : nullptr;
		if (Camera)
		{
			Camera->SetTargetPlayer(PlayerPawn);
		}
	}
	if (PlayerPawns.Num() != Before)
	{
		for (auto It = PersonalMaterialBalances.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid()) It.RemoveCurrent();
		}
		UE_LOG(LogWS2, Display, TEXT("PRUNE player pawns %d -> %d"), Before, PlayerPawns.Num());
		WS2PackageTrace::Write(FString::Printf(TEXT("PRUNE player pawns %d -> %d"), Before, PlayerPawns.Num()));
	}
}

void AWS2GameMode::EnsurePlayerForController(APlayerController* Controller)
{
	if (!Controller || !Arena || !bWorldReady || PendingLanReconnectClaims.Contains(TWeakObjectPtr<APlayerController>(Controller)))
	{
		return;
	}
	if (const TWeakObjectPtr<AWS2PlayerPawn>* Existing = ControllerPawns.Find(Controller))
	{
		if (Existing->IsValid())
		{
			return;
		}
	}

	AWS2PlayerState* PS = Controller->GetPlayerState<AWS2PlayerState>();
	if (PS && PS->IsOnlyASpectator()) return;
	const int32 Slot = NextPlayerSlot++;
	if (PS)
	{
		PS->Slot = Slot;
	}

	// A join option or a command line can name any figure. The authority is the
	// only place that knows the real mode, so every selection passes the mode
	// gate here before a pawn exists with that id.
	FString HeroId = HeroForSlot(Slot);
	if (PS && !PS->JoinHeroId.IsEmpty())
	{
		HeroId = ResolveHeroForMode(PS->JoinHeroId, Slot, TEXT("join"));
	}
	if (Slot == 0 && !RequestedHeroId.IsEmpty())
	{
		HeroId = ResolveHeroForMode(RequestedHeroId, Slot, TEXT("request"));
	}
	SpawnPlayerForController(Controller, Slot, HeroId);
}

bool AWS2GameMode::ChooseBrandmauerLobbyHero(APlayerController* Controller, const FString& HeroId)
{
	if (!WS2LanLobbyRules::CanChooseBrandmauerHero(HasAuthority(), bBrandmauer, bRunStarted,
		HasFinishedRun(), bWorldReady, HeroId)) return false;
	AWS2PlayerState* PS = Controller ? Controller->GetPlayerState<AWS2PlayerState>() : nullptr;
	const TWeakObjectPtr<AWS2PlayerPawn>* Registered = Controller ? ControllerPawns.Find(Controller) : nullptr;
	AWS2PlayerPawn* Pawn = Registered ? Registered->Get() : nullptr;
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FHeroDef* Hero = Db.EnsureLoaded() ? Db.FindHero(HeroId) : nullptr;
	if (!PS || PS->IsOnlyASpectator() || !IsValid(Pawn) || Controller->GetPawn() != Pawn || !Hero) return false;
	if (Pawn->HeroId == Hero->Id) return true;
	Pawn->ApplyLobbyHero(Hero->Id);
	PS->HeroId = Hero->Id;
	PS->JoinHeroId = Hero->Id;
	PS->HeroName = Hero->Name;
	// A different loadout must be explicitly confirmed again before starting.
	PS->bLobbyReady = false;
	PS->ForceNetUpdate();
	if (Pawn == PlayerPawn) State.HeroName = Hero->Name;
	UpdateNetState();
	return true;
}

void AWS2GameMode::SpawnPlayerForController(APlayerController* Controller, int32 Slot, const FString& HeroId)
{
	// Second gate: a caller that builds its own id (resume, proof, future code)
	// can never spawn a figure outside the running mode either.
	const FString GuardedHeroId = ResolveHeroForMode(HeroId, Slot, TEXT("spawn"));
	AWS2PlayerState* PS = Controller->GetPlayerState<AWS2PlayerState>();
	const WS2::FHeroDef* Hero = WS2::FDatabase::Get().FindHero(GuardedHeroId);
	if (PS && Hero)
	{
		PS->HeroId = Hero->Id;
		PS->HeroName = Hero->Name;
	}

	const FVector Location = SpawnLocationForSlot(Slot);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = Controller;
	AWS2PlayerPawn* Pawn = GetWorld()->SpawnActorDeferred<AWS2PlayerPawn>(
		AWS2PlayerPawn::StaticClass(), FTransform(FRotator::ZeroRotator, Location),
		Controller, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Pawn)
	{
		return;
	}
	Pawn->SelectedHeroId = GuardedHeroId;
	Pawn->FinishSpawning(FTransform(FRotator::ZeroRotator, Location));
	Controller->Possess(Pawn);
	if (!IsValid(Pawn) || Controller->GetPawn() != Pawn || Pawn->GetController() != Controller)
	{
		if (IsValid(Pawn)) Pawn->Destroy();
		return;
	}

	ControllerPawns.Add(Controller, Pawn);
	PlayerPawns.AddUnique(Pawn);
	AddMerchantParticipant(Pawn);
	if (!PlayerPawn)
	{
		PlayerPawn = Pawn;
		State.HeroName = Hero ? Hero->Name : TEXT("Leonidas");
	}
	if (Crowd)
	{
		Crowd->AddPlayer(Pawn);
	}
	if (Camera)
	{
		Camera->SetTargetPlayer(PlayerPawn);
		if (Controller->IsLocalController())
		{
			Controller->SetViewTarget(Camera);
		}
	}

	UE_LOG(LogWS2, Display, TEXT("PLAYER JOIN slot=%d name=%s hero=%s pawn=%s"),
		Slot, *Controller->GetName(), *GuardedHeroId, *Pawn->GetName());
	WS2PackageTrace::Write(FString::Printf(TEXT("PLAYER JOIN slot=%d name=%s hero=%s pawn=%s players=%d mod=%d"),
		Slot, *Controller->GetName(), *GuardedHeroId, *Pawn->GetName(), PlayerPawns.Num(), bBrandmauer ? 1 : 0));
	IssueLanReconnectCredential(Controller);
	SpawnHenryForPlayer(Pawn);
}

void AWS2GameMode::SpawnHenryForPlayer(AWS2PlayerPawn* Pawn)
{
	if (FParse::Param(FCommandLine::Get(), TEXT("ws2nohenry")))
	{
		return;
	}
	if (!HasAuthority() || !Pawn || !bRunStarted || HasFinishedRun()
		|| (Pawn->HeroId != TEXT("jasmin") && Pawn->SelectedHeroId != TEXT("jasmin")))
	{
		return;
	}
	Henrys.RemoveAll([](const TObjectPtr<AWS2Henry>& Existing) { return !IsValid(Existing); });
	for (const TObjectPtr<AWS2Henry>& Existing : Henrys)
	{
		if (IsValid(Existing) && Existing->GetOwner() == Pawn)
		{
			return;
		}
	}

	FActorSpawnParameters Params;
	Params.Owner = Pawn;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Location = Pawn->GetActorLocation() + FVector(-40.f, 0.f, 0.f);
	if (AWS2Henry* Henry = GetWorld()->SpawnActor<AWS2Henry>(AWS2Henry::StaticClass(), Location, FRotator::ZeroRotator, Params))
	{
		Henrys.Add(Henry);
		WS2PackageTrace::Write(FString::Printf(TEXT("HENRY SPAWN owner=%s hero=%s selected=%s"),
			*Pawn->GetName(), *Pawn->HeroId, *Pawn->SelectedHeroId));
	}
}

void AWS2GameMode::DestroyHenrys()
{
	for (const TObjectPtr<AWS2Henry>& Henry : Henrys)
	{
		if (IsValid(Henry))
		{
			Henry->Destroy();
		}
	}
	Henrys.Empty();
}

void AWS2GameMode::DestroyHenryFor(AWS2PlayerPawn* Pawn)
{
	for (int32 Index = Henrys.Num() - 1; Index >= 0; --Index)
	{
		if (!IsValid(Henrys[Index]))
		{
			Henrys.RemoveAt(Index);
			continue;
		}
		if (Henrys[Index]->GetOwner() == Pawn)
		{
			Henrys[Index]->Destroy();
			Henrys.RemoveAt(Index);
		}
	}
}

void AWS2GameMode::StartRun()
{
	if (bRunStarted || !Director || !bWorldReady || PlayerPawns.Num() == 0)
	{
		return;
	}
	DestroyHenrys();
	const UWS2SoloCheckpoint* Resume = PendingSoloCheckpoint.Get();
	if (Resume && ((!bLanContinuationRun && !CanUseSoloCheckpoint()) || PlayerPawns.Num() != 1 || !IsValid(PlayerPawn) || !Arena
		|| PlayerPawn->HeroId != Resume->HeroId || Arena->GetDef().Id != Resume->ArenaId))
	{
		WS2PackageTrace::Write(TEXT("SOLO CHECKPOINT resume aborted before start"));
		return;
	}
	RewardQueue.Reset();
	PersonalShops.Reset();
	ShopReservations.Reset();
	State.CoopSignalKind = INDEX_NONE;
	State.CoopSignalSlot = INDEX_NONE;
	State.CoopSignalSubject.Reset();
	State.CoopSignalDetail.Reset();
	State.CoopSignalTime = 0.f;
	State.CoopSignalDuration = 0.f;
	State.ArenaIntroTime = 0.f;
	State.ArenaIntroDuration = 0.f;
	// This can be a new match in the existing world after defeat or victory.
	// Retire any parked pawns and tickets before opening its new economy.
	TickLanReconnect(FPlatformTime::Seconds());
	PersonalMaterialBalances.Reset();
	BossRewardSeen.Reset(); BossWaveClearedSeen.Reset(); bShopOpenedForWave = false; ShopForWave = 0;
	bBountySpawned = false; bBountyActive = false; BountyWave = 0; BountyDeadline = 0.0; BountyEnemyName.Reset();
	bContractTookDamage = false; bContractBonusPaid = false; ContractChoiceWave = 0;
	SlowMoUntil = 0.0; SlowMoScale = 1.f;
	State.SelectedWaveContract = 0; State.ActiveWaveContract = 0;
	// Single helper applies the arena rule to the run state. A resumed checkpoint keeps its materials and rerolls.
	WS2ArenaRules::ApplyToRunState(State, ArenaId, StartingMaterials, !Resume, !Resume);
	if (Resume)
	{
		State.FreeRerolls = FMath::Max(0, Resume->FreeRerolls);
	}
	State.bWavePreviewValid = false; State.PreviewWave = 0; State.bPreviewBossWave = false;
	State.PreviewEvent = 0; State.PreviewPattern = 0; State.PreviewHeadline.Reset(); State.PreviewDetail.Reset();
	State.WavesCleared = 0;
	State.WaveTarget = 0;
	State.RunBestWaveBefore = 0;
	State.RunSummaryXpGain = 0;
	State.RunSummaryMedal = 0;
	State.bRunSummaryNewBest = false;
	State.bRunSummaryProfileApplied = false;
	State.RunUnlockedArenas.Reset();
	State.RunReportSummary.Reset();
	State.RunReportPath.Reset();
	State.bRunReportAvailable = false;
	RunStartedAt = FPlatformTime::Seconds();
	RunMaterialsEarned = RunMaterialsSpent = RunMaterialsRefunded = RunReportRerolls = 0;
	RunReportPurchases.Reset();
	RunReportFusions.Reset();
	RunReportData = FWS2RunReportData();
	RunReportText.Reset();
	RunReportFilePath.Reset();
	bRunReportAvailable = false;
	State.bBountyActive = false; State.BountySecondsLeft = 0.f; State.BountyRewardText.Reset(); State.BountyEnemyName.Reset();
	State.bPersonalMaterials = GetNetMode() != NM_Standalone || PlayerPawns.Num() > 1;
	if (State.bPersonalMaterials)
	{
		for (const AWS2PlayerPawn* Pawn : PlayerPawns)
		{
			if (IsValid(Pawn)) PersonalMaterialBalances.Add(TWeakObjectPtr<const AWS2PlayerPawn>(Pawn),
				WS2ArenaRules::StartMaterialsFor(ArenaId, StartingMaterials));
		}
		SyncMaterialView();
	}
	PendingLevelUps = 0;
	SoloRunId = Resume ? Resume->RunId : FGuid::NewGuid();
	if (!Resume)
	{
		State.Level = 1;
		State.Xp = 0;
		State.XpNext = WS2::Progression::NextLevelXp(1);
		// Endless and Daily use a deterministic run id so merchant draws repeat
		// from the same seed. Standard keeps a fresh merchant draw.
		if (RunMode != EWS2RunMode::Standard && RunSeed != 0)
		{
			SoloRunId = FGuid(0x5753324D, 0x6F646552, static_cast<uint32>(RunSeed), static_cast<uint32>(~RunSeed));
			FMath::RandInit(RunSeed);
		}
		// An explicit strategy-proof seed gives the same merchant sequence;
		// without it a run keeps a fresh merchant draw like normal play.
		int32 ProofRunSeed = 0;
		if (WS2_PROOF_VALUE("ws2campaignproofrunseed=", ProofRunSeed))
		{
			SoloRunId = FGuid(0x57533232, 0x42616C61, 0x6E636550, static_cast<uint32>(ProofRunSeed));
			// Dodge rolls use the global RNG; seed it so a proof seed is repeatable.
			FMath::RandInit(ProofRunSeed);
		}
	}
	bRunStarted = true;
	State.RunSerial = ++RunSerial;
	if (RunMode != EWS2RunMode::Standard)
	{
		const FString Marker = FString::Printf(TEXT("RUN MODE mode=%s seed=%d date=%s hero=%s arena=%s"),
			WS2RunModes::ModeOption(RunMode), RunSeed, RunDateKey.IsEmpty() ? TEXT("-") : *RunDateKey, *State.HeroName, *ArenaId);
		UE_LOG(LogWS2, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
	}
	// Always log the effective tier: the campaign matrix verifies that each
	// requested hero, arena and threat tier reached the run, including NORMAL.
	{
		const WS2Mastery::FThreatModifiers ThreatMods = WS2Mastery::ThreatModifiers(ThreatTier);
		const FString Marker = FString::Printf(TEXT("RUN THREAT tier=%d name=%s hp=%.2f dmg=%.2f speed=%.2f xp=+%.0f%% material=+%d%%"),
			ThreatTier, WS2Mastery::ThreatName(ThreatTier), ThreatMods.EnemyHp, ThreatMods.EnemyDamage, ThreatMods.EnemySpeed,
			ThreatMods.XpBonus * 100.f, ThreatMods.MaterialBonusPercent);
		UE_LOG(LogWS2, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
	}
	for (AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		SpawnHenryForPlayer(Pawn);
	}
	for (const auto& Entry : ControllerPawns)
	{
		IssueLanReconnectCredential(Entry.Key);
	}
	bProfileCommitted = false;
	bVictoryReportWritten = false;
	FirstStepsMoved = 0.f;
	bFirstStepsHasLastPos = false;
	FirstStepsMovePawn = nullptr;
	RefreshFirstStepsState();
	WaveEventXpMul = 1.f;
	WaveEventMaterialMul = 1.f;
	State.CombatReport = FWS2WaveCombatReport();
	if (NetState)
	{
		NetState->WaveCombatReport = FWS2WaveCombatReport();
	}
	if (Crowd)
	{
		Crowd->BeginWaveReportStats();
	}
	for (AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		if (IsValid(Pawn))
		{
			Pawn->ResetWaveDamageTaken();
		}
	}
	if (NetState)
	{
		NetState->bRunStarted = true;
	}
	{
		// Run-start atmosphere card and its one local sound per arena.
		const WS2ArenaAtmosphere::FMood& Mood = WS2ArenaAtmosphere::FindOrFallback(ArenaId);
		ApplyArenaMoodState(State, Mood, true);
		if (NetState)
		{
			NetState->MulticastArenaIntro(Mood.Slot);
		}
	}

	const float BossHpScale = BossProofRequest > 0 ? 0.001f : 1.f;
	const float ProofBossHp = BossProofRequest > 0 ? 600.f : 0.f;
	int32 StatCombatProof = 0;
	if (Crowd && IsValid(PlayerPawn) && GetNetMode() == NM_Standalone &&
		WS2_PROOF_VALUE("ws2statcombatproof=", StatCombatProof) && StatCombatProof > 0)
	{
		Crowd->RunStatCombatProof(PlayerPawn);
	}
	if (!IsWeaponAudioProofActive() && !UWS2MusicSubsystem::IsFixtureRequested(GetWorld()))
	{
		if (Resume)
		{
			RestoreSoloCheckpoint(*Resume);
		}
		Director->StartSlice(AllTypesRequest > 0, BossHpScale, ProofBossHp,
			bProofMode && !bForceFullRun && RunMode == EWS2RunMode::Standard, ShouldSpawnBoss(), Resume,
			RunMode == EWS2RunMode::Endless);
		State.WaveTarget = Director->GetMaxWave() > 0 ? Director->GetMaxWave() : WS2RunProgress::DefaultWaveTarget(RunMode);
		if (Resume)
		{
			PendingSoloCheckpoint = nullptr;
			StartManualWaveCountdown(false);
			State.Status = bLanContinuationRun ? TEXT("LAN-RUNDE SOLO FORTGESETZT") : TEXT("SPIELSTAND GELADEN");
			if (bLanContinuationRun)
			{
				AddToast(TEXT("Host hat die Partie verlassen. Die Runde geht solo weiter."));
				WS2PackageTrace::Write(FString::Printf(TEXT("LAN HOST CONTINUATION resumed wave=%d materials=%d"),
					State.Wave + 1, State.Materials));
			}
			UpdateState(0.f);
			UpdateNetState();
			return;
		}
	}
	int32 AbilityProof = 0;
	if (IsValid(PlayerPawn) && GetNetMode() == NM_Standalone &&
		WS2_PROOF_VALUE("ws2abilityproof=", AbilityProof) && AbilityProof > 0)
	{
		PlayerPawn->RunHeroAbilityProof(*this);
	}

	// The proof passes run after the roster exists so every weapon tier has a
	// target and every item is applied to the real pawn.
	if (ArmsRequest > 0)
	{
		RunWeaponMatrix();
	}
	if (ItemsRequest > 0)
	{
		ApplyAllItems();
	}

	if ((EliteRequest > 0 || CVarElite.GetValueOnGameThread() > 0) && Crowd && PlayerPawn)
	{
		if (const WS2::FEnemyDef* BossDef = WS2::FDatabase::Get().FindEnemy(TEXT("juggernaut")))
		{
			const FVector2D PlayerPos = PlayerPawn->GetArenaPos();
			FVector2D BossPos = PlayerPos + FVector2D(0.f, -520.f);
			Arena->ResolveCircle(BossPos, BossDef->Radius * 2.4f);
			Crowd->SpawnEnemy(*BossDef, BossPos, true);
		}
	}

	if (PerfRequest > 0 || CVarPerfMode.GetValueOnGameThread() > 0)
	{
		const int32 Count = PerfRequest > 0 ? PerfRequest : CVarPerfCount.GetValueOnGameThread();
		Director->SpawnPerfHorde(Count);
	}

	if (State.WaveTarget <= 0)
	{
		State.WaveTarget = WS2RunProgress::DefaultWaveTarget(RunMode);
	}
	State.Status = bBenchmark ? TEXT("BENCHMARK RUN") : bProofMode ? WS2_PROOF_TEXT(TEXT("PROOF RUN"), TEXT("")) : TEXT("WELLE 1");
	UE_LOG(LogWS2, Display, TEXT("RUN START players=%d full=%d arena=%s hero=%s"),
		PlayerPawns.Num(), IsFullRun() ? 1 : 0, *ArenaId, *State.HeroName);
	WS2PackageTrace::Write(FString::Printf(TEXT("RUN START players=%d full=%d arena=%s hero=%s run=%s serial=%d"),
		PlayerPawns.Num(), IsFullRun() ? 1 : 0, *ArenaId, *State.HeroName, *SoloRunId.ToString(), State.RunSerial));
}

FString AWS2GameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId,
	const FString& Options, const FString& Portal)
{
	const FString Error = Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
	if (Error.IsEmpty() && NewPlayerController)
	{
		const FString Requested = UGameplayStatics::ParseOption(Options, TEXT("hero"));
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		Db.EnsureLoaded();
		if (AWS2PlayerState* PS = NewPlayerController->GetPlayerState<AWS2PlayerState>())
		{
			if (GetNetMode() == NM_ListenServer && !NewPlayerController->IsLocalController()
				&& Cast<AWS2PlayerController>(NewPlayerController)
				&& UGameplayStatics::ParseOption(Options, TEXT("ws2reconnect")) == TEXT("1"))
			{
				PS->Slot = INDEX_NONE;
				PendingLanReconnectClaims.Add(TWeakObjectPtr<APlayerController>(NewPlayerController), 0.0);
			}
			// The join option is client input. Only a figure of the host's own
			// mode is accepted here; everything else falls back to that roster,
			// which keeps a menu join into a themed host (and the reverse) valid.
			if (!Requested.IsEmpty() && WS2::HeroMode::Allows(Db, Requested, bBrandmauer))
			{
				PS->JoinHeroId = Db.FindHero(Requested)->Id;
			}
			else if (!Requested.IsEmpty())
			{
				const FString Line = FString::Printf(
					TEXT("HERO GATE source=join-option mod=%d requested=%s accepted=0"),
					bBrandmauer ? 1 : 0, *Requested);
				UE_LOG(LogWS2, Display, TEXT("%s"), *Line);
				WS2PackageTrace::Write(Line);
			}
		}
	}
	return Error;
}

AWS2PlayerPawn* AWS2GameMode::GetPlayerPawnFor(APlayerController* Controller) const
{
	if (const TWeakObjectPtr<AWS2PlayerPawn>* Found = ControllerPawns.Find(Controller))
	{
		return Found->Get();
	}
	return nullptr;
}

FString AWS2GameMode::HeroForSlot(int32 Slot) const
{
	// Joining guests receive a free slot from the run's own roster. A normal
	// LAN game must not hand out a mod hero, and the themed run must not hand
	// out a shipping hero; WS2::HeroMode owns that rule for every path.
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	return WS2::HeroMode::Resolve(Db, FString(), bBrandmauer, Slot);
}

FString AWS2GameMode::ResolveHeroForMode(const FString& RequestedId, int32 Slot, const TCHAR* Source) const
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!Db.EnsureLoaded())
	{
		return RequestedId.IsEmpty() ? FString(TEXT("leonidas")) : RequestedId;
	}
	const FString Resolved = WS2::HeroMode::Resolve(Db, RequestedId, bBrandmauer, Slot);
	if (!RequestedId.IsEmpty() && Resolved != RequestedId)
	{
		const FString Line = FString::Printf(
			TEXT("HERO GATE source=%s slot=%d mod=%d requested=%s resolved=%s allowed=%d"),
			Source, Slot, bBrandmauer ? 1 : 0, *RequestedId, *Resolved,
			WS2::HeroMode::Allows(Db, RequestedId, bBrandmauer) ? 1 : 0);
		UE_LOG(LogWS2, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	}
	return Resolved;
}

FVector AWS2GameMode::SpawnLocationForSlot(int32 Slot) const
{
	FVector2D Pos = Arena ? Arena->GetCenter() : FVector2D(950.f, 750.f);
	if (Arena)
	{
		const float Angle = Slot * PI * 0.5f + PI * 0.25f;
		Pos += FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * 110.f;
		Arena->ResolveCircle(Pos, 40.f);
		const FVector2D World = Arena->ArenaToWorld(Pos);
		return FVector(World.X, World.Y, 42.f);
	}
	return FVector(Pos.X, Pos.Y, 42.f);
}

void AWS2GameMode::SpawnWorld()
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FArenaDef* ArenaDef = Db.FindArena(ArenaId);
	if (!ArenaDef && Db.Arenas.Num() > 0)
	{
		ArenaDef = &Db.Arenas[0];
	}
	if (!ArenaDef)
	{
		UE_LOG(LogWS2, Error, TEXT("No arena data available for '%s'."), *ArenaId);
		return;
	}
	ArenaId = ArenaDef->Id;

	const FTransform Identity = FTransform::Identity;
	Arena = GetWorld()->SpawnActorDeferred<AWS2Arena>(AWS2Arena::StaticClass(), Identity);
	if (bBrandmauer)
	{
		Arena->EnableBrandmauerDressing();
	}
	Arena->Configure(*ArenaDef);
	Arena->FinishSpawning(Identity);

	Crowd = GetWorld()->SpawnActorDeferred<AWS2Crowd>(AWS2Crowd::StaticClass(), Identity);
	if (Crowd)
	{
		Crowd->ConfigureBrandmauer(bBrandmauer, bBrandmauer && WS2Brandmauer::UseEnemySkins());
		Crowd->FinishSpawning(Identity);
	}
	Camera = GetWorld()->SpawnActor<AWS2ArenaCamera>(AWS2ArenaCamera::StaticClass(), FVector(0.f, 0.f, 3200.f), FRotator(-89.5f, 0.f, 0.f));

	// Lighting: the blockout materials carry emissive, but lit materials and the
	// imported meshes still need a key light and some ambient.
	ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(),
		FVector(0.f, 0.f, 3000.f), FRotator(-52.f, 38.f, 0.f));
	if (Sun)
	{
		Sun->SetMobility(EComponentMobility::Movable);
		if (UDirectionalLightComponent* LightComponent = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
		{
			LightComponent->SetIntensity(8.f);
			LightComponent->SetLightColor(FLinearColor(1.f, 0.94f, 0.86f));
		}
	}

	ASkyLight* Sky = GetWorld()->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (Sky)
	{
		if (USkyLightComponent* SkyComponent = Sky->GetLightComponent())
		{
			SkyComponent->SetIntensity(2.f);
			SkyComponent->SetLightColor(FLinearColor(0.35f, 0.45f, 0.62f));
			SkyComponent->bLowerHemisphereIsBlack = false;
			SkyComponent->RecaptureSky();
		}
	}

	if (Crowd)
	{
		Crowd->Init(Arena, nullptr, this);
	}
	if (Camera)
	{
		Camera->SetArena(Arena);
		Camera->SetArenaExtent(Arena ? Arena->GetExtent() : FVector2D(1900.f, 1500.f));
	}

	// Single helper applies the arena rule to the run state (rule line and start materials).
	const WS2ArenaRules::FRule& Rule = WS2ArenaRules::ApplyToRunState(State, ArenaDef->Id, StartingMaterials, true, false);
	Director = NewObject<UWS2WaveDirector>(this, TEXT("WaveDirector"));
	AddInstanceComponent(Director);
	Director->RegisterComponent();
	{
		const WS2Mastery::FThreatModifiers ThreatMods = WS2Mastery::ThreatModifiers(ThreatTier);
		Director->SetThreatModifiers(ThreatMods.EnemyHp * Rule.EnemyHpMul,
			ThreatMods.EnemyDamage, ThreatMods.EnemySpeed * Rule.EnemySpeedMul);
	}

	State.ArenaName = ArenaDef->Name;
	State.ArenaMods = Arena ? Arena->GetModSummary() : FString();
	{
		const WS2ArenaAtmosphere::FMood& Mood = WS2ArenaAtmosphere::FindOrFallback(ArenaDef->Id);
		ApplyArenaMoodState(State, Mood, false);
	}
	State.HeroName = TEXT("Leonidas");

	if (ScreenshotName.IsEmpty())
	{
		ScreenshotName = FString::Printf(TEXT("WS2_%s"), *ArenaId);
	}
	bWorldReady = true;

	UE_LOG(LogWS2, Display,
		WS2_PROOF_TEXT(TEXT("WS2 arena up: arena=%s name=%s extent=%.0fx%.0f kit=%s mods[%s] waiting for players bossproof=%d alltypes=%d arms=%d items=%d"), TEXT("%s%s%.0f%.0f%s%s%d%d%d%d")),
		*ArenaDef->Id, *ArenaDef->Name, ArenaDef->W, ArenaDef->H,
		Arena ? *Arena->GetKitName() : TEXT("-"), *State.ArenaMods,
		BossProofRequest, AllTypesRequest, ArmsRequest, ItemsRequest);
	UE_LOG(LogWS2, Display, TEXT("SHOP POOL weapons=%d tiers=%d items=%d stats=%d elements=%d arenas=%d bosses=%d enemies=%d"),
		ShopPoolWeapons, ShopPoolTiers, ShopPoolItems, ShopPoolStats, Db.Elements.Num(), Db.Arenas.Num(),
		Db.Bosses.Num(), Db.Enemies.Num());
}

void AWS2GameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	PruneInvalidPlayerPawns();
	PruneIntermissionPlayers();
	if (bRequirePeerBeforeRun && !bRunStarted && PlayerPawns.Num() >= 2
		&& (bAutostart || (bProofMode && !bWaitForDiscovery)))
	{
		StartRun();
	}
	if (bPendingOutcomeCleanup)
	{
		bPendingOutcomeCleanup = false;
		if (Crowd)
		{
			Crowd->ClearAll();
		}
		if (!bProofMode)
		{
			WriteVictoryReport();
		}
	}

	if (!bClockStarted)
	{
		bClockStarted = true;
		RealStartTime = FPlatformTime::Seconds();
		LastRealSeconds = 0.f;
#if !UE_BUILD_SHIPPING
		if (WS2FrameProbe::IsEnabled())
		{
			WS2FrameProbe::TakeTimings();
			FrameProbeSamples.Reserve(16384);
		}
#endif
		NextLogAt = 3.f;
		NextShotAt = bNoScreenshots ? 0.f
			: (ShotRequest > 0 ? static_cast<float>(ShotRequest)
				: static_cast<float>(FMath::Max(0, CVarAutoShot.GetValueOnGameThread())));
	}

	const float RealTime = FPlatformTime::Seconds() - RealStartTime;
	const float RealDelta = FMath::Max(0.0001f, RealTime - LastRealSeconds);
	LastRealSeconds = RealTime;

	// Keep the actual frame clock independent of gameplay time dilation and of
	// the five-second FPS buckets. The per-frame tag turns a hitch into a named
	// event instead of an unexplained minimum.
	const double Now = FPlatformTime::Seconds();
	TickLanReconnect(Now);
	if (LastFrameClock > 0.0)
	{
		FFrameSample Sample;
		Sample.Time = RealTime;
		Sample.Ms = static_cast<float>((Now - LastFrameClock) * 1000.0);
		Sample.Tag = CurrentFrameTag;
		FrameSamples.Add(Sample);
		WS2PerfRecorder::RecordFrame(Now, Sample.Ms, State.Wave, Crowd ? Crowd->GetAliveCount() : 0,
			bShopOpen, bLevelUpShop, bRunStarted, HasFinishedRun());
#if !UE_BUILD_SHIPPING
		if (WS2FrameProbe::IsEnabled())
		{
			FrameProbeSamples.Add({ RealTime, Sample.Ms, Crowd ? Crowd->GetAliveCount() : 0, WS2FrameProbe::TakeTimings() });
			if (FrameProbeSamples.Num() > 65536)
			{
				FrameProbeSamples.RemoveAt(0, 8192, EAllowShrinking::No);
			}
		}
#endif
		if (FrameSamples.Num() > 65536)
		{
			FrameSamples.RemoveAt(0, 8192, EAllowShrinking::No);
		}
	}
	LastFrameClock = Now;

	UpdateState(DeltaSeconds);
	UpdateNetState();

	if (HitStopUntil > 0.0 && (Now >= HitStopUntil || HasFinishedRun() || bShopOpen))
	{
		const bool bSlowMoActive = SlowMoUntil > Now && !HasFinishedRun() && !bShopOpen;
		UGameplayStatics::SetGlobalTimeDilation(this, bSlowMoActive ? SlowMoScale : 1.f);
		HitStopUntil = 0.0;
		ActiveHitStopSeconds = 0.f;
		if (WS2CameraImpact::TraceEnabled())
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("HIT STOP END elapsed=%.4f dilation=%.2f"),
				Now - HitStopStartedAt, UGameplayStatics::GetGlobalTimeDilation(this)));
		}
	}
	if (SlowMoUntil > 0.0 && (Now >= SlowMoUntil || HasFinishedRun() || bShopOpen))
	{
		SlowMoUntil = 0.0;
		if (HitStopUntil <= Now)
		{
			UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
		}
		WS2PackageTrace::Write(TEXT("SLOWMO END"));
	}

	if (Crowd)
	{
		RequestHitStop(Crowd->ConsumeHitStop());
		const FWS2PendingCameraImpact Impact = Crowd->ConsumeCameraImpact();
		QueueCameraImpact(Impact.ArenaPosition, Impact.Kind, Impact.ShooterPlayerId);
	}
	FlushCameraImpact(Now);

	if (BossWaveClearAt > 0.0 && Now >= BossWaveClearAt)
	{
		BossWaveClearAt = 0.0;
		CompleteWaveClear();
		if (WS2CameraImpact::TraceEnabled())
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT BOSS TRANSITION wave=%d target=%s"),
				State.Wave, bShopOpen ? TEXT("shop") : TEXT("outcome")));
		}
	}

	// Proof mode makes each outstanding choice on behalf of its owner. The
	// mobile state proof holds the shop open across all captured states.
	static const bool bHoldShopForMobileStateProof = WS2_PROOF_FLAG("ws2mobileuistatehold");
	if (bShopOpen && bProofMode && !bHoldShopForMobileStateProof)
	{
		ShopTimer -= DeltaSeconds;
		if (ShopTimer <= 0.f)
		{
			const bool bWasLevelUp = bLevelUpShop;
			const TArray<AWS2PlayerPawn*> ProofPlayers = PlayerPawns;
			for (AWS2PlayerPawn* Pawn : ProofPlayers)
			{
				FPersonalShop* Personal = PersonalShops.Find(Pawn);
				if (!Personal || Personal->bDone) continue;
				const int32 Revision = Personal->Revision;
				for (int32 Index = 0; Index < Personal->Offers.Num(); ++Index)
				{
					if (Personal->Offers[Index].bAvailable && Personal->Offers[Index].Cost <= GetMaterialBalance(Pawn)
						&& PickShop(Index, Pawn, Revision)) break;
				}
				// The last reward can open the next round and invalidate sessions.
				if (bWasLevelUp && (!bLevelUpShop || !PersonalShops.Contains(Pawn))) break;
			}
			if (!bWasLevelUp) { bShopOpen = false; ShopTimer = 0.f; }
			else if (bLevelUpShop && ShopTimer <= 0.f) ShopTimer = 0.1f;
		}
	}

	if (WaveClearTimer > 0.f && !bShopOpen)
	{
		WaveClearTimer -= DeltaSeconds;
		if (WaveClearTimer <= 0.f && Director && !HasFinishedRun())
		{
			Director->StartWave(Director->GetWave() + 1);
		}
	}

	if (NextWaveStartsAt > 0.0 && Director && !HasFinishedRun())
	{
		const double WorldNow = GetWorld()->GetTimeSeconds();
		if (WorldNow >= NextWaveStartsAt)
		{
			NextWaveStartsAt = 0.0;
			const int32 NextWave = Director->GetWave() + 1;
			WS2PackageTrace::Write(FString::Printf(TEXT("WAVE START RESUME run=%d wave=%d now=%.3f"),
				RunSerial, NextWave, WorldNow));
			Director->StartWave(NextWave);
		}
	}

	BossShotTimer = BossEdge.ShotTimer;
	if (BossEdge.TickTimer(DeltaSeconds))
	{
		bBossShotTaken = BossEdge.bShotTaken;
		const FString BossShot = ScreenshotName + TEXT("_boss");
#if !UE_BUILD_SHIPPING
		WS2FrameProbe::RecordScreenshotRequest();
#endif
		FScreenshotRequest::RequestScreenshot(BossShot, true, false);
		UE_LOG(LogWS2, Display, TEXT("WS2 boss screenshot requested: %s (boss=%s hp=%.0f%% phase=%d)"),
			*BossShot, *State.BossName, State.BossHpPct * 100.f, State.BossPhase);
	}
	BossShotTimer = BossEdge.ShotTimer;

	if (State.Outcome == EWS2RunOutcome::Victory && SliceTimer > 0.f)
	{
		SliceTimer -= DeltaSeconds;
		if (SliceTimer <= 0.f)
		{
			WriteVictoryReport();
			// A netverify run ends through its own COMPLETE line after the window
			// elapses; the slice-end quit would otherwise cut long LAN windows
			// (for example two devices) short before the proof is written.
			if ((AutoRequest > 0 || QuitRequest > 0) && !bNetVerify)
			{
#if !UE_BUILD_SHIPPING
				if (WS2EvadeProof::ExitIfUnresolved())
				{
					return;
				}
#endif
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
		}
	}

	const double WorldNow = GetWorld()->GetTimeSeconds();
	for (auto It = PlayerRespawnTimers.CreateIterator(); It; ++It)
	{
		AWS2PlayerPawn* Downed = It.Key();
		if (!IsValid(Downed))
		{
			It.RemoveCurrent();
			continue;
		}
		if (WorldNow >= It.Value())
		{
			const AWS2PlayerState* PS = Downed->GetController() ? Downed->GetController()->GetPlayerState<AWS2PlayerState>() : nullptr;
			Downed->ReviveAt(SpawnLocationForSlot(PS ? PS->Slot : 0));
			ShowCoopSignal(WS2CoopSignals::EKind::Revive, Downed);
			if (NetState)
			{
				NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::Revive), Downed->GetActorLocation());
			}
			WS2PackageTrace::Write(FString::Printf(TEXT("RUN PLAYER REVIVED run=%d slot=%d"), RunSerial, PS ? PS->Slot : 0));
			It.RemoveCurrent();
		}
	}

	// FPS statistics (real time, unaffected by hit-stop dilation).
	++StatsFrames;
	StatsAccum += RealDelta;
	if (RealTime > 2.f)
	{
		State.MinFps = FMath::Min(State.MinFps, 1.f / RealDelta);
	}

	const int32 PerfLogSeconds = CVarPerfLog.GetValueOnGameThread();
	if (PerfLogSeconds > 0 && RealTime >= NextLogAt)
	{
		const float AvgFps = StatsFrames / FMath::Max(0.001f, StatsAccum);
		State.AvgFps = AvgFps;
		LogPerformance(RealTime);
		StatsFrames = 0;
		StatsAccum = 0.f;
		NextLogAt += static_cast<float>(PerfLogSeconds);
	}

#if !UE_BUILD_SHIPPING
	TickWeaponAudioProof(RealTime);
#endif
	TickProfileTransferProof(RealTime);
#if !UE_BUILD_SHIPPING
	TickWeaponProjectileProof(RealTime);
	TickReloadProof(RealTime);
	WeaponRateProof.Tick(*this, RealTime);
	MuzzleProof.Tick(*this, RealTime);
	TickShopIntermissionProof();
	TickCampaignProof();
	TickRunOutcomeProof();
#endif
	TickBenchmark(RealTime);
	CheckAutomation(RealTime);
	NetVerifyTick(RealTime);
}

void AWS2GameMode::SpawnNetVerifyTargets()
{
	if (!Crowd || !Arena)
	{
		return;
	}
	const WS2::FEnemyDef* Runner = WS2::FDatabase::Get().FindEnemy(TEXT("runner"));
	if (!Runner)
	{
		return;
	}
	for (int32 Index = 0; Index < PlayerPawns.Num(); ++Index)
	{
		AWS2PlayerPawn* Pawn = PlayerPawns[Index];
		if (!IsValid(Pawn))
		{
			continue;
		}
		const FVector2D Dir = Index == 0 ? FVector2D(-1.f, 0.f) : FVector2D(1.f, 0.f);
		FVector2D Pos = Pawn->GetArenaPos() + Dir * 850.f;
		Arena->ResolveCircle(Pos, 30.f);
		const int32 EnemyIndex = Crowd->SpawnEnemy(*Runner, Pos);
		UE_LOG(LogWS2, Display, TEXT("NETVERIFY SERVER TARGET pawn=%s slot=%d enemy=%d pos=%.0f,%.0f hp=%.0f"),
			*Pawn->GetName(), Index, EnemyIndex, Pos.X, Pos.Y, Runner->Hp);
	}

	int32 ShooterProof = 0;
	if (!WS2_PROOF_VALUE("ws2shooternetproof=", ShooterProof) || ShooterProof <= 0
		|| PlayerPawns.Num() < 2 || !IsValid(PlayerPawns[1]))
	{
		return;
	}
	const WS2::FEnemyDef* Shooter = WS2::FDatabase::Get().FindEnemy(TEXT("shooter"));
	if (!Shooter)
	{
		return;
	}
	const FVector2D PlayerAt = PlayerPawns[1]->GetArenaPos();
	for (int32 Index = 0; Index < 8; ++Index)
	{
		const double Angle = Index * UE_PI / 4.0;
		const FVector2D Direction(FMath::Cos(Angle), FMath::Sin(Angle));
		const double Clear = WS2EvadePath::ClearDistance(*Arena, PlayerAt, Direction, 540.0, Shooter->Radius * 1.5f);
		if (Clear >= 405.0)
		{
			const FVector2D At = PlayerAt + Direction * (Clear - 2.0);
			const int32 EnemyIndex = Crowd->SpawnEnemy(*Shooter, At, true, true);
			WS2PackageTrace::Write(FString::Printf(TEXT("SHOOTER NET FIXTURE enemy=%d distance=%.2f"), EnemyIndex, Clear - 2.0));
			break;
		}
	}
}

void AWS2GameMode::NotifyNetVerifyPickup(AWS2PlayerPawn* Collector, int32 Amount, int32 CollectorTotal)
{
	if (!bNetVerify)
	{
		return;
	}

	const AController* Controller = Collector ? Collector->GetController() : nullptr;
	const AWS2PlayerState* CollectorState = Controller ? Controller->GetPlayerState<AWS2PlayerState>() : nullptr;
	const FString Marker = FString::Printf(
		TEXT("NETVERIFY SERVER PICKUP collected by=%s amount=%d materials=%d playerId=%d slot=%d collectorCumulative=%d"),
		Collector ? *Collector->GetName() : TEXT("none"), Amount, State.Materials,
		CollectorState ? CollectorState->GetPlayerId() : -1, CollectorState ? CollectorState->Slot : -1, CollectorTotal);
	UE_LOG(LogWS2, Display, TEXT("%s"), *Marker);
	WS2PackageTrace::Write(Marker);
}

void AWS2GameMode::NetVerifyTick(float RealTime)
{
	if (!bNetVerify || !bRunStarted || !Crowd || !Director || !Arena)
	{
		return;
	}
	// A friend can join after the host already started. Add that late player to
	// the authoritative pawn list before the coop verification begins.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		EnsurePlayerForController(It->Get());
	}
	if (PlayerPawns.Num() < 2)
	{
		static bool bLoggedWait = false;
		if (!bLoggedWait)
		{
			bLoggedWait = true;
			WS2PackageTrace::Write(FString::Printf(TEXT("NETVERIFY SERVER WAIT players=%d"), PlayerPawns.Num()));
		}
		return;
	}
	if (NetVerifyStart < 0.f)
	{
		NetVerifyStart = RealTime;
		NetVerifySpawnTime = RealTime;
		for (AWS2PlayerPawn* Pawn : PlayerPawns)
		{
			if (IsValid(Pawn))
			{
				Pawn->bInvulnerable = true;
			}
		}
		UE_LOG(LogWS2, Display, TEXT("NETVERIFY SERVER START players=%d arena=%s"), PlayerPawns.Num(), *ArenaId);
		WS2PackageTrace::Write(FString::Printf(TEXT("NETVERIFY SERVER START players=%d arena=%s"), PlayerPawns.Num(), *ArenaId));
		return;
	}

	const float T = RealTime - NetVerifyStart;
	if (!bNetVerifySpawned && T >= 0.6f)
	{
		bNetVerifySpawned = true;
		Crowd->ClearAll();
		SpawnNetVerifyTargets();
	}
#if !UE_BUILD_SHIPPING
	Crowd->TickCameraImpactProof(T);
	Crowd->TickCameraImpactKindProof(T);
#endif

	if (bNetVerifySpawned && !bNetVerifyPickupSpawned && T >= 3.0f && PlayerPawns.Num() > 1 && IsValid(PlayerPawns[1]))
	{
		bNetVerifyPickupSpawned = true;
		const FVector2D PickupPos = PlayerPawns[1]->GetArenaPos() + FVector2D(220.f, 0.f);
		Crowd->SpawnPickupAt(PickupPos, 7);
		UE_LOG(LogWS2, Display, TEXT("NETVERIFY SERVER PICKUP spawned pos=%.0f,%.0f amount=7"), PickupPos.X, PickupPos.Y);
	}

	if (bNetVerifySpawned && !bNetVerifyReserveSpawned && T >= 3.8f)
	{
		bNetVerifyReserveSpawned = true;
		const WS2::FEnemyDef* Tank = WS2::FDatabase::Get().FindEnemy(TEXT("tank"));
		if (Tank)
		{
			for (int32 Index = 0; Index < PlayerPawns.Num(); ++Index)
			{
				AWS2PlayerPawn* Pawn = PlayerPawns[Index];
				if (!IsValid(Pawn))
				{
					continue;
				}
				const FVector2D Dir = Index == 0 ? FVector2D(-1.f, 0.f) : FVector2D(1.f, 0.f);
				FVector2D Pos = Pawn->GetArenaPos() + Dir * 420.f;
				Arena->ResolveCircle(Pos, Tank->Radius * 1.5f);
				const int32 EnemyIndex = Crowd->SpawnEnemy(*Tank, Pos);
				UE_LOG(LogWS2, Display, TEXT("NETVERIFY SERVER RESERVE pawn=%s slot=%d enemy=%d pos=%.0f,%.0f hp=%.0f"),
					*Pawn->GetName(), Index, EnemyIndex, Pos.X, Pos.Y, Tank->Hp);
			}
		}
	}

	if (bNetVerifySpawned && !bNetVerifyWaveShifted && T >= 6.5f)
	{
		bNetVerifyWaveShifted = true;
		const int32 PreviousWave = Director->GetWave();
		Director->StartWave(2);
		UE_LOG(LogWS2, Display, TEXT("NETVERIFY SERVER WAVE SHIFT %d -> 2"), PreviousWave);
		WS2PackageTrace::Write(FString::Printf(TEXT("NETVERIFY SERVER WAVE SHIFT %d -> 2"), PreviousWave));
	}
}

void AWS2GameMode::UpdateState(float DeltaSeconds)
{
	UpdateGuidedFirstSteps();
	if (Crowd)
	{
		TArray<AWS2Crowd::FBossAbilityAnnouncement> Announcements;
		Crowd->DrainBossAbilityAnnouncements(Announcements);
		for (const AWS2Crowd::FBossAbilityAnnouncement& Event : Announcements)
		{
			const FString Line = WS2BossAbilities::ToastText(Event.Ability, Event.bPhaseStart);
			if (!Line.IsEmpty())
			{
				AddToast(Line, 3.2f);
				WS2PackageTrace::Write(FString::Printf(
					TEXT("BOSS ABILITY TOAST phaseStart=%d ability=%s phase=%d text=%s"),
					Event.bPhaseStart ? 1 : 0, WS2BossAbilities::Key(Event.Ability), Event.PhaseIndex + 1, *Line));
			}
		}
	}
	if (PlayerPawn)
	{
		PlayerPawn->bInvulnerable = InvulnRequest > 0 || CVarInvulnerable.GetValueOnGameThread() > 0;
		State.Hp = PlayerPawn->Hp;
		State.MaxHp = PlayerPawn->MaxHp;
		State.bPlayerDown = PlayerPawn->bDown;

	}
	// The intermission is safe for every pawn until the next wave actually starts.
	if (Arena && !HasFinishedRun() && !IsManualWaveBreak())
	{
		for (AWS2PlayerPawn* Pawn : PlayerPawns)
		{
			if (!IsValid(Pawn) || Pawn->bInvulnerable)
			{
				continue;
			}
			const float Dps = Arena->GetPoisonDpsAt(Pawn->GetArenaPos());
			if (Dps > 0.f && !Pawn->IsProtectedFromPoison())
			{
				Pawn->ApplyContactDamage(Dps * DeltaSeconds, EWS2IncomingDamage::Poison, FVector2D::ZeroVector, TEXT("Giftfläche"), TEXT("Gift"));
			}
		}
	}
	if (Crowd && Arena && Director && Director->IsWaveActive() && !HasFinishedRun())
	{
		Crowd->ApplyArenaHazardDamage(*Arena, DeltaSeconds);
	}
	if (Crowd)
	{
		State.AliveEnemies = Crowd->GetAliveCount();
		State.Projectiles = Crowd->GetProjectileCount();
		State.PeakEnemies = FMath::Max(State.PeakEnemies, Crowd->GetPeakEnemies());
	}
	if (Director)
	{
		State.Wave = Director->GetWave();
		State.WaveTimeLeft = Director->GetWaveTimeLeft();
		State.WaveDuration = Director->GetWaveDuration();
		State.bWaveActive = Director->IsWaveActive();
	}
	UpdateWavePreview();
	if (bBountyActive && bRunStarted && !HasFinishedRun() && Director && Director->IsWaveActive())
	{
		const double NowSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		State.BountySecondsLeft = FMath::Max(0.f, static_cast<float>(BountyDeadline - NowSec));
		if (State.BountySecondsLeft <= 0.f)
		{
			ExpireBounty(true);
		}
	}
	State.bBountyActive = bBountyActive;
	State.BountyEnemyName = bBountyActive ? BountyEnemyName : FString();
	State.BountyRewardText = bBountyActive ? WS2StageOne::BountyRewardText(BountyWave) : FString();
	if (!bBountyActive)
	{
		State.BountySecondsLeft = 0.f;
	}
	// ArenaMods is fixed once at arena setup (GetModSummary allocates a string);
	// do not rebuild it on every frame.

	// Both local cameras frame the boss in world space.
	if (Crowd)
	{
		FString BossName;
		FVector2D BossWorld = FVector2D::ZeroVector;
		float BossHp = 0.f;
		FString BossKind;
		const bool bFramingTarget = Crowd->GetBossInfo(BossName, BossWorld, BossHp, BossKind);
		const bool bNamedBoss = bFramingTarget && BossKind == TEXT("boss");
		State.bBossAlive = bNamedBoss;
		State.bEliteAlive = bFramingTarget && BossKind == TEXT("elite");
		State.BossName = bFramingTarget ? BossName : FString();
		State.BossSignatureName.Reset();
		State.BossHpPct = BossHp;
		State.BossPhase = bNamedBoss ? Crowd->GetActiveBossPhase() + 1 : 0;
		State.BossTask.Reset();
		State.BossCounter.Reset();
		State.BossAbilityName.Reset();
		State.BossAbilityEffect.Reset();
		State.BossShieldPct = 0.f;
		State.BossArenaName.Reset();
		State.BossArenaEffect.Reset();
		State.BossArenaCode.Reset();
		if (bNamedBoss)
		{
			State.BossSignatureName = Crowd->GetActiveBossSignatureName();
			Crowd->GetActiveBossTask(State.BossTask, State.BossCounter);
			{
				FString AbilityKey, AbilityName, AbilityEffect;
				float ShieldPct = 0.f;
				if (Crowd->GetActiveBossAbility(AbilityKey, AbilityName, AbilityEffect, ShieldPct))
				{
					State.BossAbilityName = AbilityName;
					State.BossAbilityEffect = AbilityEffect;
					State.BossShieldPct = ShieldPct;
				}
			}
			FString ArenaState, ArenaLabel, AddAIRole;
			if (Crowd->GetActiveBossArenaInfo(ArenaState, ArenaLabel, AddAIRole))
			{
				State.BossArenaName = ArenaLabel;
				State.BossArenaCode = ArenaState;
				State.BossArenaEffect = ArenaState == TEXT("burn") ? TEXT("Brennender Boden: ständiger Schaden, bleib in Bewegung")
					: ArenaState == TEXT("pull") ? TEXT("Sog zur Bossmitte: arbeite gegen den Zug an")
					: ArenaState == TEXT("slow") ? TEXT("Schwerkraftfeld: du bist langsamer, Adds schneller")
					: ArenaState == TEXT("overdrive") ? TEXT("Überlastung: Boss feuert schneller und härter")
					: FString();
			}
			if (NetState) { NetState->BossAddAI = AddAIRole; }
		}
		if (NetState)
		{
			NetState->BossArenaState = bNamedBoss && !State.BossArenaCode.IsEmpty() ? FName(*State.BossArenaCode) : NAME_None;
			NetState->BossArenaName = State.BossArenaName;
			NetState->BossSignatureName = State.BossSignatureName;
			if (!bNamedBoss) { NetState->BossAddAI.Reset(); }
		}
		if (Camera)
		{
			Camera->SetBossTarget(bFramingTarget, BossWorld, BossHp, bNamedBoss);
			// Sound and photo keep separate edge memory. The sound follows
			// the named boss only. The photo follows the first framing
			// target (elite or boss) and is armed once. See FWS2BossEdgeTracker.
			BossEdge.Observe(bFramingTarget, bNamedBoss, bNoScreenshots);
			bBossWasAlive = BossEdge.bBossWasAlive;
			bBossShotTaken = BossEdge.bShotTaken;
			BossShotTimer = BossEdge.ShotTimer;
			if (BossEdge.bSound && NetState)
			{
				NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::Boss), FVector(BossWorld.X, BossWorld.Y, 0.f));
			}
		}
	}

	PublishWaveClock();

	// Fusion recipe descriptions allocate strings and scan the weapon list. The
	// HUD only shows them while the shop is open, so keep them out of the hot
	// combat frame.
	if (bShopOpen)
	{
		State.FusionRecipes = PlayerPawn ? PlayerPawn->DescribeFusionRecipes() : TArray<FWS2FusionRecipeView>();
		State.DiscoveredFusions = Profile ? Profile->DiscoveredFusions : TArray<FString>();
	}
	State.bShopOpen = bShopOpen;
	State.bWeaponFusionEnabled = bWeaponFusionEnabled;
	State.bLevelUp = bLevelUpShop;
	if (bShopOpen || State.ShopOffers.Num() != ShopOffers.Num())
	{
		State.ShopOffers = ShopOffers;
	}
	State.ShopHint.Reset();
	if (bShopOpen && !bLevelUpShop && IsValid(PlayerPawn))
	{
		State.ShopHint = PlayerPawn->GetWeaponSynergyHint();
		if (!PlayerPawn->HasFreeWeaponSlot())
		{
			if (!State.ShopHint.IsEmpty()) State.ShopHint += TEXT("\n");
			State.ShopHint += TEXT("Waffenplätze belegt. Aufwertungen bleiben möglich.");
		}
	}
	if (State.ToastTime > 0.f)
	{
		State.ToastTime = FMath::Max(0.f, State.ToastTime - DeltaSeconds);
	}
	if (State.UpgradeBannerTime > 0.f)
	{
		State.UpgradeBannerTime = FMath::Max(0.f, State.UpgradeBannerTime - DeltaSeconds);
	}
	if (State.CoopSignalTime > 0.f)
	{
		State.CoopSignalTime = FMath::Max(0.f, State.CoopSignalTime - DeltaSeconds);
	}
	if (State.ArenaIntroTime > 0.f)
	{
		State.ArenaIntroTime = FMath::Max(0.f, State.ArenaIntroTime - DeltaSeconds);
	}
	// The controller builds its HUD state from the replicated GameState; this
	// local copy is not read during play, so no full struct copy every frame.
}

void AWS2GameMode::PublishWaveClock()
{
	// The replicated wave clock: pending countdown, regular wave or living boss.
	// The director owns whether its clock closes the wave; Resolve folds in a
	// living boss, so bTimedWave is the HUD's only permission to show the
	// running wave's seconds. The HUD, the WAVE CLOCK trace and the proofs read
	// this one value. UpdateNetState calls the publisher again so a countdown
	// opened later in the frame can never travel next to a stale clock;
	// identical values are not traced twice.
	const bool bClockCountdown = NextWaveStartsAt > 0.0;
	const bool bDirectorTimedWave = Director && Director->IsTimedWave();
	const double ClockNow = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	State.Clock = WS2::WaveClock::Resolve(State.bWaveActive, bDirectorTimedWave, State.bBossAlive,
		State.BossPhase, State.WaveTimeLeft, bClockCountdown,
		bClockCountdown ? static_cast<float>(FMath::Max(0.0, NextWaveStartsAt - ClockNow)) : 0.f);
	if (static_cast<uint8>(State.Clock.Mode) != LastTracedClockMode ||
		State.Wave != LastTracedClockWave || State.Clock.BossPhase != LastTracedClockBossPhase)
	{
		static const TCHAR* ClockNames[] = { TEXT("hidden"), TEXT("countdown"), TEXT("timed"), TEXT("boss") };
		const int32 ClockIndex = FMath::Clamp(static_cast<int32>(State.Clock.Mode), 0, 3);
		WS2PackageTrace::Write(FString::Printf(TEXT("WAVE CLOCK mode=%s seconds=%.2f wave=%d bossPhase=%d timed=%d boss=%d directorTimed=%d"),
			ClockNames[ClockIndex], State.Clock.Seconds, State.Wave, State.Clock.BossPhase,
			State.Clock.bTimedWave ? 1 : 0, State.bBossAlive ? 1 : 0, bDirectorTimedWave ? 1 : 0));
		LastTracedClockMode = static_cast<uint8>(State.Clock.Mode);
		LastTracedClockWave = State.Wave;
		LastTracedClockBossPhase = State.Clock.BossPhase;
	}
}

void AWS2GameMode::UpdateNetState()
{
	SyncMaterialView();
	if (!NetState)
	{
		NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
		if (!NetState)
		{
			return;
		}
	}

	NetState->bRunStarted = bRunStarted;
	NetState->bWeaponFusionEnabled = bWeaponFusionEnabled;
	const bool bOutcomeChanged = NetState->Outcome != State.Outcome || NetState->RunSerial != RunSerial;
	NetState->Outcome = State.Outcome;
	NetState->RunSerial = RunSerial;
	NetState->Wave = State.Wave;
	NetState->WavesCleared = State.WavesCleared;
	NetState->WaveTarget = State.WaveTarget;
	PublishWaveClock();
	NetState->WaveTimeLeft = State.WaveTimeLeft;
	NetState->WaveClock = State.Clock;
	NetState->WaveDuration = State.WaveDuration;
	NetState->bWaveActive = State.bWaveActive;
	const bool bCatchUpPulseActive = Director && Director->IsWaveActive() && Director->IsCatchUpPulseActive();
	if (NetState->bCatchUpPulseActive != bCatchUpPulseActive)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("WAVE CATCHUP PULSE wave=%d active=%d"),
			State.Wave, bCatchUpPulseActive ? 1 : 0));
	}
	NetState->bCatchUpPulseActive = bCatchUpPulseActive;
	NetState->Kills = State.Kills;
	NetState->Materials = State.Materials;
	NetState->bPersonalMaterials = State.bPersonalMaterials;
	NetState->AliveEnemies = State.AliveEnemies;
	NetState->PeakEnemies = State.PeakEnemies;
	NetState->Projectiles = State.Projectiles;
	NetState->PickupsOnFloor = Crowd ? Crowd->GetPickupCount() : 0;
	NetState->AvgFps = State.AvgFps;
	NetState->bBossAlive = State.bBossAlive;
	NetState->bEliteAlive = State.bEliteAlive;
	NetState->BossName = State.BossName;
	NetState->BossSignatureName = State.BossSignatureName;
	NetState->BossHpPct = State.BossHpPct;
	NetState->BossPhase = State.BossPhase;
	NetState->BossTask = State.BossTask;
	NetState->BossCounter = State.BossCounter;
	NetState->BossAbilityName = State.BossAbilityName;
	NetState->BossAbilityEffect = State.BossAbilityEffect;
	NetState->BossShieldPct = State.BossShieldPct;
	NetState->BossArenaName = State.BossArenaName;
	NetState->ArenaName = State.ArenaName;
	NetState->ArenaMods = State.ArenaMods;
	NetState->ArenaExtent = Arena ? Arena->GetExtent() : FVector2D(1900.f, 1500.f);
	NetState->ArenaMoodLabel = State.ArenaMoodLabel;
	NetState->ArenaMoodTagline = State.ArenaMoodTagline;
	NetState->ArenaRuleLine = State.ArenaRuleLine;
	NetState->ArenaMoodColor = State.ArenaMoodColor;
	NetState->ArenaIntroTime = State.ArenaIntroTime;
	NetState->ArenaIntroDuration = State.ArenaIntroDuration;
	NetState->Status = State.Status;
	NetState->Toast = State.Toast;
	NetState->ToastTime = State.ToastTime;
	NetState->UpgradeBannerText = State.UpgradeBannerText;
	NetState->UpgradeBannerSubline = State.UpgradeBannerSubline;
	NetState->UpgradeBannerColor = State.UpgradeBannerColor;
	NetState->UpgradeBannerPips = State.UpgradeBannerPips;
	NetState->UpgradeBannerTime = State.UpgradeBannerTime;
	NetState->UpgradeBannerDuration = State.UpgradeBannerDuration;
	NetState->CoopSignalKind = State.CoopSignalKind;
	NetState->CoopSignalSlot = State.CoopSignalSlot;
	NetState->CoopSignalSubject = State.CoopSignalSubject;
	NetState->CoopSignalDetail = State.CoopSignalDetail;
	NetState->CoopSignalTime = State.CoopSignalTime;
	NetState->CoopSignalDuration = State.CoopSignalDuration;
	NetState->bShopOpen = bShopOpen;
	NetState->bLevelUp = bLevelUpShop;
	NetState->NextWaveStartsAt = NextWaveStartsAt;
	NetState->BestWave = Profile ? Profile->BestWave : 0;
	NetState->RunBestWaveBefore = State.RunBestWaveBefore;
	NetState->RunSummaryXpGain = State.RunSummaryXpGain;
	NetState->RunSummaryMedal = State.RunSummaryMedal;
	NetState->bRunSummaryNewBest = State.bRunSummaryNewBest;
	NetState->bRunSummaryProfileApplied = State.bRunSummaryProfileApplied;
	NetState->BestKills = Profile ? Profile->BestKills : 0;
	NetState->TotalRuns = Profile ? Profile->Runs : 0;
	NetState->RunMode = RunMode;
	NetState->RunSeed = RunSeed;
	NetState->DailyDateKey = RunDateKey;
	NetState->BestEndlessWave = Profile ? Profile->BestEndlessWave : 0;
	const bool bDailyBestToday = Profile && Profile->DailyDateKey == RunDateKey;
	NetState->DailyBestWave = bDailyBestToday ? Profile->DailyBestWave : 0;
	NetState->DailyBestKills = bDailyBestToday ? Profile->DailyBestKills : 0;
	NetState->DailyBestScore = bDailyBestToday ? Profile->DailyBestScore : 0;
	NetState->ShopOffers = ShopOffers;
	NetState->bWavePreviewValid = State.bWavePreviewValid;
	NetState->PreviewWave = State.PreviewWave;
	NetState->bPreviewBossWave = State.bPreviewBossWave;
	NetState->PreviewEvent = State.PreviewEvent;
	NetState->PreviewPattern = State.PreviewPattern;
	NetState->SelectedWaveContract = State.SelectedWaveContract;
	NetState->ActiveWaveContract = State.ActiveWaveContract;
	NetState->bBountyActive = State.bBountyActive;
	NetState->BountySecondsLeft = State.BountySecondsLeft;
	NetState->BountyRewardText = State.BountyRewardText;
	NetState->BountyEnemyName = State.BountyEnemyName;
	NetState->FreeRerolls = State.FreeRerolls;
	int32 MaxFlowStage = 0;
	for (const AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		if (IsValid(Pawn))
		{
			MaxFlowStage = FMath::Max(MaxFlowStage, Pawn->GetFlowStage());
		}
	}
	NetState->FlowStage = MaxFlowStage;

	if (Crowd)
	{
		FString BossName;
		FVector2D BossWorld = FVector2D::ZeroVector;
		float BossHp = 0.f;
		Crowd->GetBossInfo(BossName, BossWorld, BossHp);
		NetState->BossWorldPos = BossWorld;
	}

	TArray<FWS2CoopPlayer> Rows;
	Rows.Reserve(PlayerPawns.Num());
	for (int32 Index = 0; Index < PlayerPawns.Num(); ++Index)
	{
		AWS2PlayerPawn* Pawn = PlayerPawns[Index];
		if (!IsValid(Pawn))
		{
			continue;
		}
		AWS2PlayerState* PS = Pawn->GetController() ? Pawn->GetController()->GetPlayerState<AWS2PlayerState>() : nullptr;
		FWS2CoopPlayer Row;
		Row.Slot = PS ? PS->Slot : Index;
		Row.MaterialBalance = GetMaterialBalance(Pawn);
		Row.PlayerName = PS ? PS->GetPlayerName() : FString::Printf(TEXT("Spieler %d"), Index + 1);
		Row.HeroId = PS ? PS->HeroId : Pawn->SelectedHeroId;
		Row.HeroName = PS && !PS->HeroName.IsEmpty() ? PS->HeroName : Pawn->SelectedHeroId;
		if (Row.HeroName.IsEmpty())
		{
			Row.HeroName = Pawn->GetHeroName();
		}
		Row.WeaponName = Pawn->GetWeaponDisplayName();
		Row.PrimaryWeaponTier = Pawn->GetPrimaryWeaponTier();
		Row.PrimaryFusionName = Pawn->GetPrimaryFusionName();
		Row.PrimaryFusionGains = Pawn->GetPrimaryFusionGains();
		const FWS2SecondaryWeaponHud Secondary = Pawn->GetSecondaryWeaponHud();
		Row.SecondaryWeaponName = Secondary.Name;
		Row.SecondaryWeaponId = Secondary.Id;
		Row.SecondaryWeaponTier = Secondary.Tier;
		Row.SecondaryFusionName = Secondary.FusionName;
		Row.SecondaryCooldownLeft = Secondary.CooldownLeft;
		Row.SecondaryCooldownLength = Secondary.CooldownLength;
		Row.bSecondaryWeaponReady = Secondary.bReady;
		FWS2WaveWeaponReport RunBestWeapon;
		if (Crowd && Crowd->GetRunBestWeapon(Pawn, RunBestWeapon))
		{
			Row.RunBestWeaponName = RunBestWeapon.WeaponName;
			Row.RunBestWeaponDamage = RunBestWeapon.DamageDealt;
		}
		// Full run damage breakdown only after the outcome: during the run it
		// would resend every tick and nothing displays it before the result.
		if (Crowd && State.Outcome != EWS2RunOutcome::InProgress)
		{
			Crowd->GetRunWeaponDamageByWeapon(Pawn, Row.RunWeaponDamageByWeapon);
			Row.RunAbilityDamage = Crowd->GetRunAbilityDamage(Pawn);
			Row.RunUnattributedDamage = Crowd->GetRunUnattributedDamageForPlayer(Pawn);
		}
		Row.Hp = Pawn->Hp;
		Row.MaxHp = Pawn->MaxHp;
		Row.WorldPos = Pawn->GetActorLocation();
		Row.bZugabeReady = Pawn->IsFlowZugabeReady();
		Row.Level = State.Level;
		Row.Xp = State.Xp;
		Row.XpNext = State.XpNext;
		Row.Kills = State.Kills;
		Row.bDown = Pawn->bDown;
		Row.ReviveAt = PlayerRespawnTimers.FindRef(Pawn);
		if (bShopOpen)
		{
			const FPersonalShop* Personal = PersonalShops.Find(Pawn);
			Row.bShopDone = !Personal || Personal->bDone;
			Row.bShopWeaponSlotsFull = !bLevelUpShop && !Pawn->HasFreeWeaponSlot();
			if (!bLevelUpShop && !Row.bShopDone)
			{
				Row.ShopSynergyHint = Pawn->GetWeaponSynergyHint();
				Row.ShopWeaponSlots.Reserve(FWS2ShopWeaponSlot::Count);
				for (int32 Slot = 0; Slot < FWS2ShopWeaponSlot::Count; ++Slot)
				{
					Row.ShopWeaponSlots.Add(Pawn->DescribeShopWeaponSlot(Slot));
				}
				Row.FusionRecipes = Pawn->DescribeFusionRecipes();
			}
			Row.PersonalShopOffers = Personal ? Personal->Offers : ShopOffers;
			Row.ShopOfferRevision = Personal ? Personal->Revision : State.ShopRevision;
			Row.ShopRerolls = Personal ? Personal->ShopRerolls : 0;
			const int32 Count = FMath::Min(Row.PersonalShopOffers.Num(), FWS2CoopPlayer::ShopWeaponMaskCapacity);
			for (int32 OfferIndex = 0; OfferIndex < Count; ++OfferIndex)
			{
				FWS2ShopOffer& Offer = Row.PersonalShopOffers[OfferIndex];
				if (Offer.Kind != TEXT("weapon")) continue;
				const EWS2WeaponPurchaseBlock Block = Pawn->GetWeaponPurchaseBlock(Offer.Id, Offer.Tier);
				if (Block == EWS2WeaponPurchaseBlock::AlreadyEquipped)
				{
					Row.ShopBlockedWeaponMask |= static_cast<uint8>(1u << OfferIndex);
				}
				else if (Block != EWS2WeaponPurchaseBlock::None)
				{
					Offer.bAvailable = false;
					if (Block == EWS2WeaponPurchaseBlock::SlotsFull) Offer.Effect = TEXT("Waffenplätze belegt.");
				}
			}
		}
		Rows.Add(Row);
	}
	NetState->Players = Rows;
	if (bOutcomeChanged)
	{
		NetState->ForceNetUpdate();
	}
}

void AWS2GameMode::BuildLevelRewardOffers()
{
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const int32 Seed = State.Wave * 31 + State.Level * 7 + RerollCount * 101 + PendingLevelUps * 53
		+ WS2RunModes::SeedSalt(RunSeed);
	ShopOffers = DrawLevelRewardOffers(Db, State.Wave, Seed, PlayerPawn);
}

void AWS2GameMode::RefreshPersonalOffers(AWS2PlayerPawn* Buyer, FPersonalShop& Personal, bool bBumpRevision)
{
	// One owner for stale-proof shop cards: seeding, rerolling, reserving, buying,
	// fusing, recycling and partner gifts all refresh through this function.
	if (bBumpRevision)
	{
		Personal.Revision = ++ShopRevisionCounter;
	}
	const bool bHasBuyer = IsValid(Buyer);
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	for (FWS2ShopOffer& Offer : Personal.Offers)
	{
		if (bBumpRevision)
		{
			Offer.Revision = Personal.Revision;
		}
		if (!bHasBuyer)
		{
			continue;
		}
		if (Offer.Kind == TEXT("weapon"))
		{
			Offer.CurrentWeaponTier = Buyer->GetOwnedWeaponTier(Offer.Id);
		}
		WS2::Progression::FillOfferCompare(Db, *Buyer, Offer);
	}
}

void AWS2GameMode::SetPersonalOffers(AWS2PlayerPawn* Buyer, FPersonalShop& Personal, TArray<FWS2ShopOffer> Offers)
{
	Personal.Offers = MoveTemp(Offers);
	RefreshPersonalOffers(Buyer, Personal, true);
	TrackShopOffers(Personal.Offers);
}

void AWS2GameMode::SetPersonalOffers(FPersonalShop& Personal, TArray<FWS2ShopOffer> Offers)
{
	SetPersonalOffers(nullptr, Personal, MoveTemp(Offers));
}

void AWS2GameMode::RefillMerchant(AWS2PlayerPawn* Pawn, FPersonalShop& Personal)
{
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FHeroDef* Hero = Db.FindHero(Pawn->HeroId);
	const WS2::FWeaponDef* Starter = Hero ? Db.FindWeapon(Hero->StartWeapon) : nullptr;
	const WS2::FHeroSynergyDef* Synergy = Hero && Hero->Synergy.IsConfigured() ? &Hero->Synergy : nullptr;
	WS2MerchantDraw::FOfferBias Bias;
	if (Synergy && Pawn->GetWeaponSynergyCount() < Synergy->RequiredCount)
	{
		Bias.SynergyClass = Synergy->WeaponClass;
	}
	Bias.Luck = Pawn->Luck;
	Bias.MaterialBudget = GetMaterialBalance(Pawn);
	Bias.HeroId = Pawn->HeroId;
	const AController* Controller = Pawn->GetController();
	const AWS2PlayerState* PlayerState = Controller ? Controller->GetPlayerState<AWS2PlayerState>() : nullptr;
	const int32 Slot = PlayerState && PlayerState->Slot >= 0 ? PlayerState->Slot : PlayerPawns.IndexOfByKey(Pawn);
	TArray<FWS2ShopOffer> Offers = WS2MerchantDraw::Draw(Db, SoloRunId, FMath::Max(1, State.Wave), Slot,
		Personal.MerchantRerolls, Starter, [Pawn](const WS2::FWeaponDef& Weapon, int32 Tier)
	{
		return Pawn->CanBuyWeapon(Weapon.Id, Tier);
	}, [Pawn](const WS2::FWeaponDef& Weapon)
	{
		return Pawn->GetOwnedWeaponTier(Weapon.Id);
	}, Bias);
	if (const TMap<int32, FWS2ShopOffer>* Reservations = ShopReservations.Find(Pawn); Reservations && !Reservations->IsEmpty())
	{
		Offers.RemoveAll([Reservations](const FWS2ShopOffer& Offer)
		{
			for (const auto& Entry : *Reservations)
			{
				if (Entry.Value.Kind == Offer.Kind && Entry.Value.Id == Offer.Id) return true;
			}
			return false;
		});
		for (int32 Index = 0; Index < WS2::MerchantOfferCount && Index <= Offers.Num(); ++Index)
		{
			if (const FWS2ShopOffer* Reserved = Reservations->Find(Index))
			{
				FWS2ShopOffer& Restored = Offers.Insert_GetRef(*Reserved, Index);
				if (Restored.Kind == TEXT("weapon")) Restored.CurrentWeaponTier = Pawn->GetOwnedWeaponTier(Restored.Id);
			}
		}
		Offers.SetNum(FMath::Min(Offers.Num(), WS2::MerchantOfferCount));
	}
	if (Synergy)
	{
		for (FWS2ShopOffer& Offer : Offers)
		{
			const WS2::FWeaponDef* Def = Offer.Kind == TEXT("weapon") ? Db.FindWeapon(Offer.Id) : nullptr;
			Offer.bSynergyWeapon = Def && Def->Classes.Contains(Synergy->WeaponClass);
		}
	}
	SetPersonalOffers(Pawn, Personal, MoveTemp(Offers));
}

bool AWS2GameMode::IsLanIntermissionProof() const
{
	static const bool bRequested = []()
	{
		int32 Value = 0;
		return WS2_PROOF_VALUE("ws2intermissionlan=", Value) && Value > 0;
	}();
	return bRequested;
}

void AWS2GameMode::InitializeShopSessions()
{
	if (IsLanIntermissionProof())
	{
		// A late guest joins with zero materials. The LAN proof only needs a
		// deterministic purchase, so grant the documented starting budget.
		for (AWS2PlayerPawn* Pawn : PlayerPawns)
		{
			if (!IsValid(Pawn)) continue;
			int32& Balance = MutableMaterialBalance(Pawn);
			if (Balance < 80)
			{
				Balance = 80;
				WS2PackageTrace::Write(FString::Printf(WS2_PROOF_TEXT(TEXT("SHOP LAN PROOF BUDGET player=%s materials=%d"), TEXT("%s%d")),
					*Pawn->GetName(), Balance));
			}
		}
		SyncMaterialView();
	}
	PersonalShops.Reset();
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const int32 LevelSeed = State.Wave * 31 + State.Level * 7 + RerollCount * 101 + PendingLevelUps * 53
		+ WS2RunModes::SeedSalt(RunSeed);
	for (AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		if (!IsValid(Pawn) || (bLevelUpShop && !RewardQueue.Needs(TWeakObjectPtr<AWS2PlayerPawn>(Pawn)))) continue;
		FPersonalShop& Personal = PersonalShops.Add(Pawn);
		if (bLevelUpShop)
		{
			// Same seed for everyone, so the same stat is offered, but the amount
			// uses the buyer's own pick history and ceilings. A guest is not bound
			// to the host's decay, and a maxed stat is only skipped for its owner.
			SetPersonalOffers(Pawn, Personal, DrawLevelRewardOffers(Db, State.Wave, LevelSeed, Pawn));
		}
		else
		{
			RefillMerchant(Pawn, Personal);
		}
	}
	SyncHostShopView();
}

void AWS2GameMode::AddMerchantParticipant(AWS2PlayerPawn* Pawn)
{
	// Joining during a level reward never grants old levels. During an open
	// merchant phase the newcomer receives an independent, fully stocked shop
	// and participates in the same ready-or-disconnect rule as everyone else.
	if (!bShopOpen || bLevelUpShop || !IsValid(Pawn) || PersonalShops.Contains(Pawn)) return;
	if (IsLanIntermissionProof())
	{
		int32& Balance = MutableMaterialBalance(Pawn);
		if (Balance < 80)
		{
			Balance = 80;
			WS2PackageTrace::Write(FString::Printf(WS2_PROOF_TEXT(TEXT("SHOP LAN PROOF BUDGET player=%s materials=%d"), TEXT("%s%d")),
				*Pawn->GetName(), Balance));
			SyncMaterialView();
		}
	}
	FPersonalShop& Personal = PersonalShops.Add(Pawn);
	RefillMerchant(Pawn, Personal);
	SyncHostShopView();
}

void AWS2GameMode::SyncHostShopView()
{
	const FPersonalShop* Personal = PersonalShops.Find(PlayerPawn);
	if (!Personal && !PersonalShops.IsEmpty()) Personal = &PersonalShops.CreateConstIterator().Value();
	if (Personal)
	{
		ShopOffers = Personal->Offers;
		State.ShopRevision = Personal->Revision;
	}
}

void AWS2GameMode::AdvanceRewardRound()
{
	if (!bShopOpen || !bLevelUpShop || !RewardQueue.Advance()) return;
	PendingLevelUps = FMath::Max(0, PendingLevelUps - 1);
	OpenShop(PendingLevelUps > 0);
}

void AWS2GameMode::PruneIntermissionPlayers()
{
	RewardQueue.RemoveIf([](const TWeakObjectPtr<AWS2PlayerPawn>& Pawn) { return !Pawn.IsValid(); });
	for (auto It = PersonalShops.CreateIterator(); It; ++It)
	{
		if (!IsValid(It.Key()) || !PlayerPawns.Contains(It.Key())) It.RemoveCurrent();
	}
	for (auto It = ShopReservations.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid()) It.RemoveCurrent();
	}
	if (!bShopOpen || PlayerPawns.IsEmpty()) return;
	// The LAN intermission proof drives only the guest. Finish the host's own
	// merchant choice so the two-player shop deterministically reaches its
	// countdown; the guest still holds, buys and verifies the clock.
	if (IsLanIntermissionProof() && !bLevelUpShop && PlayerPawns.Num() == 2 && IsValid(PlayerPawn))
	{
		if (FPersonalShop* HostShop = PersonalShops.Find(PlayerPawn))
		{
			HostShop->bDone = true;
		}
	}
	if (bLevelUpShop)
	{
		if (IsLanIntermissionProof() && IsValid(PlayerPawn))
		{
			if (FPersonalShop* HostShop = PersonalShops.Find(PlayerPawn))
			{
				if (!HostShop->bDone)
				{
					const int32 HostRevision = HostShop->Revision;
					for (int32 Index = 0; Index < HostShop->Offers.Num(); ++Index)
					{
						if (HostShop->Offers[Index].bAvailable &&
							PickShop(Index, PlayerPawn, HostRevision))
						{
							WS2PackageTrace::Write(FString::Printf(
								WS2_PROOF_TEXT(TEXT("SHOP LAN PROOF REWARD wave=%d revision=%d pick=%d pending=%d"), TEXT("%d%d%d%d")),
								State.Wave, HostRevision, Index, PendingLevelUps));
							break;
						}
					}
				}
			}
		}
		AdvanceRewardRound();
		return;
	}
	bool bAllDone = true;
	for (const auto& Entry : PersonalShops) if (!Entry.Value.bDone) { bAllDone = false; break; }
	if (bAllDone)
	{
		bShopOpen = false;
		if (!bProofMode) StartManualWaveCountdown();
	}
}

void AWS2GameMode::TrackShopOffers(const TArray<FWS2ShopOffer>& Offers)
{
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	for (const FWS2ShopOffer& Offer : Offers)
	{
		if (Offer.Kind == TEXT("weapon"))
		{
			OfferedWeaponIds.Add(Offer.Id);
			OfferedTiers.Add(FString::Printf(TEXT("%s@T%d"), *Offer.Id, Offer.Tier + 1));
			if (const WS2::FWeaponDef* Weapon = Db.FindWeapon(Offer.Id))
			{
				if (Weapon->Tiers.IsValidIndex(Offer.Tier) && !Weapon->Tiers[Offer.Tier].Element.IsEmpty())
				{
					OfferedElements.Add(Weapon->Tiers[Offer.Tier].Element);
				}
			}
		}
		else if (Offer.Kind == TEXT("item"))
		{
			OfferedItemIds.Add(Offer.Id);
		}
		else
		{
			OfferedStatIds.Add(Offer.Id);
		}
	}
}

FString AWS2GameMode::DescribeOffersJson(const TArray<FWS2ShopOffer>& Offers) const
{
	FString Out;
	for (int32 i = 0; i < Offers.Num(); ++i)
	{
		const FWS2ShopOffer& Offer = Offers[i];
		FString Token;
		if (Offer.Kind == TEXT("weapon"))
		{
			Token = FString::Printf(TEXT("weapon:%s@T%d"), *Offer.Id, Offer.Tier + 1);
		}
		else if (Offer.Kind == TEXT("item"))
		{
			Token = FString::Printf(TEXT("item:%s"), *Offer.Id);
		}
		else
		{
			Token = FString::Printf(TEXT("stat:%s"), *Offer.Id);
		}
		if (i > 0)
		{
			Out += TEXT(", ");
		}
		Out += FString::Printf(TEXT("\"%s\""), *EscapeJson(Token));
	}
	return Out;
}

#if !UE_BUILD_SHIPPING
bool AWS2GameMode::OpenProofLevelUpShop(AWS2PlayerPawn* Buyer)
{
	if (!bRunStarted || HasFinishedRun() || !bShopOpen || bLevelUpShop || !IsValid(Buyer) || !PlayerPawns.Contains(Buyer))
	{
		return false;
	}
	const int32 Needed = FMath::Max(1, State.XpNext - State.Xp);
	AddKill(Needed);
	if (!RewardQueue.Needs(TWeakObjectPtr<AWS2PlayerPawn>(Buyer)))
	{
		AddKill(Needed * 2);
	}
	if (!RewardQueue.Needs(TWeakObjectPtr<AWS2PlayerPawn>(Buyer)))
	{
		return false;
	}
	OpenShop(true);
	return bShopOpen && bLevelUpShop;
}

bool AWS2GameMode::GrantProofFusionPartner(AWS2PlayerPawn* Buyer)
{
	if (!bWeaponFusionEnabled || !bShopOpen || bLevelUpShop || HasFinishedRun() || !IsValid(Buyer)
		|| !PlayerPawns.Contains(Buyer))
	{
		return false;
	}
	if (Buyer->GetOwnedWeaponTier(TEXT("tesla")) < 0 && !Buyer->AddOrUpgradeWeapon(TEXT("tesla"), 0))
	{
		return false;
	}
	if (FPersonalShop* Personal = PersonalShops.Find(Buyer))
	{
		RefreshPersonalOffers(Buyer, *Personal, false);
	}
	SyncHostShopView();
	return true;
}

bool AWS2GameMode::ApplyProofFusionPartnerOffers(AWS2PlayerPawn* Buyer)
{
	if (!bWeaponFusionEnabled || !bShopOpen || bLevelUpShop || HasFinishedRun() || !IsValid(Buyer)
		|| !PlayerPawns.Contains(Buyer))
	{
		return false;
	}
	FPersonalShop* Personal = PersonalShops.Find(Buyer);
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FWeaponDef* Tesla = Db.FindWeapon(TEXT("tesla"));
	const WS2::FWeaponDef* Loeschwasser = Db.FindWeapon(TEXT("loeschwasser"));
	const WS2::FItemDef* SimpleA = Db.FindItem(TEXT("kaffee"));
	const WS2::FItemDef* SimpleB = Db.FindItem(TEXT("sirene"));
	if (!Personal || !Tesla || !Loeschwasser || !SimpleA || !SimpleB)
	{
		return false;
	}
	if (!ProofSavedShopOffers.Contains(Buyer))
	{
		ProofSavedShopOffers.Add(Buyer, Personal->Offers);
	}
	const auto MakeWeapon = [](const WS2::FWeaponDef& Weapon, int32 Tier, int32 Cost)
	{
		FWS2ShopOffer Offer;
		Offer.Kind = TEXT("weapon");
		Offer.Id = Weapon.Id;
		Offer.Label = Weapon.Name;
		Offer.Tier = Tier;
		Offer.Cost = Cost;
		return Offer;
	};
	const auto MakeItem = [](const WS2::FItemDef& Item)
	{
		FWS2ShopOffer Offer;
		Offer.Kind = TEXT("item");
		Offer.Id = Item.Id;
		Offer.Label = Item.Name;
		Offer.Cost = WS2::Progression::ItemPriceAtWave(Item.Price, 1);
		return Offer;
	};
	TArray<FWS2ShopOffer> Offers;
	Offers.Reserve(4);
	// Tesla is the ready partner for the held fire hose; the hose tier-up is the
	// same partner recipe but still misses Tesla. Both are real offer cards.
	Offers.Add(MakeWeapon(*Tesla, 0, 25));
	Offers.Add(MakeWeapon(*Loeschwasser, 1, 14));
	Offers.Add(MakeItem(*SimpleA));
	Offers.Add(MakeItem(*SimpleB));
	MutableMaterialBalance(Buyer) = FMath::Max(GetMaterialBalance(Buyer), 60);
	SyncMaterialView();
	SetPersonalOffers(Buyer, *Personal, MoveTemp(Offers));
	SyncHostShopView();
	ShopTimer = 1e9f;
	UE_LOG(LogWS2, Display, TEXT("FUSION OFFER PROOF SETUP buyer=%s offers=tesla,loeschwasser+1,kaffee,sirene heldHose=%d heldTesla=%d"),
		*Buyer->GetName(), Buyer->GetOwnedWeaponTier(TEXT("loeschwasser")), Buyer->GetOwnedWeaponTier(TEXT("tesla")));
	return true;
}

bool AWS2GameMode::RestoreProofShopOffers(AWS2PlayerPawn* Buyer)
{
	FPersonalShop* Personal = PersonalShops.Find(Buyer);
	TArray<FWS2ShopOffer>* Saved = ProofSavedShopOffers.Find(Buyer);
	if (!Personal || !Saved)
	{
		return false;
	}
	Personal->Offers = MoveTemp(*Saved);
	ProofSavedShopOffers.Remove(Buyer);
	RefreshPersonalOffers(Buyer, *Personal, false);
	SyncHostShopView();
	ShopTimer = 1e9f;
	return true;
}

bool AWS2GameMode::ApplyProofShopRows(AWS2PlayerPawn* Buyer, bool bTall)
{
	if (!bRunStarted || HasFinishedRun() || !IsValid(Buyer) || !PlayerPawns.Contains(Buyer))
	{
		return false;
	}
	if (!bShopOpen)
	{
		OpenShop(false);
	}
	if (!bShopOpen || bLevelUpShop)
	{
		return false;
	}
	FPersonalShop* Personal = PersonalShops.Find(Buyer);
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FItemDef* Target = Db.FindItem(TEXT("halbgott"));
	const WS2::FItemDef* SimpleA = Db.FindItem(TEXT("kaffee"));
	const WS2::FItemDef* SimpleB = Db.FindItem(TEXT("bollwerkplatte"));
	const WS2::FItemDef* SimpleC = Db.FindItem(TEXT("sirene"));
	if (!Personal || !Target || !SimpleA || !SimpleB || !SimpleC)
	{
		return false;
	}
	const auto MakeOffer = [this](const WS2::FItemDef& Item)
	{
		FWS2ShopOffer Offer;
		Offer.Kind = TEXT("item");
		Offer.Id = Item.Id;
		Offer.Label = Item.Name;
		Offer.Cost = WS2::Progression::ItemPriceAtWave(Item.Price, FMath::Max(1, State.Wave));
		return Offer;
	};
	TArray<FWS2ShopOffer> Offers;
	Offers.Reserve(4);
	Offers.Add(MakeOffer(*Target));
	Offers.Add(MakeOffer(*SimpleA));
	Offers.Add(MakeOffer(*SimpleB));
	Offers.Add(MakeOffer(*SimpleC));
	MutableMaterialBalance(Buyer) = FMath::Max(GetMaterialBalance(Buyer), 999);
	SyncMaterialView();
	SetPersonalOffers(Buyer, *Personal, MoveTemp(Offers));
	FWS2ShopOffer& TargetOffer = Personal->Offers[0];
	if (TargetOffer.Compare.Num() > 4)
	{
		TargetOffer.Compare.SetNum(4);
	}
	if (bTall)
	{
		const auto AddExtraRow = [&TargetOffer](const TCHAR* Label, const TCHAR* Unit, float Before, float After)
		{
			FWS2OfferCompareRow& Row = TargetOffer.Compare.AddDefaulted_GetRef();
			Row.Label = Label;
			Row.Unit = Unit;
			Row.Before = Before;
			Row.After = After;
			Row.bHasBefore = true;
			Row.bUnchanged = FMath::IsNearlyEqual(Before, After, 0.01f);
		};
		AddExtraRow(TEXT("Angriffstempo"), TEXT("%"), 10.f, 16.f);
		AddExtraRow(TEXT("Rüstung"), TEXT(""), 4.f, 6.f);
		AddExtraRow(TEXT("Reichweite"), TEXT("%"), 15.f, 20.f);
		AddExtraRow(TEXT("Lebensraub"), TEXT("%"), 0.f, 2.f);
	}
	for (int32 Index = 1; Index < Personal->Offers.Num(); ++Index)
	{
		if (Personal->Offers[Index].Compare.Num() > 4)
		{
			Personal->Offers[Index].Compare.SetNum(4);
		}
	}
	SyncHostShopView();
	ShopTimer = 1e9f;
	UE_LOG(LogWS2, Display, TEXT("SHOP ROWS PROOF SETUP buyer=%s tall=%d offers=%d targetRows=%d costs=%d,%d,%d,%d materials=%d"),
		*Buyer->GetName(), bTall ? 1 : 0, Personal->Offers.Num(), Personal->Offers[0].Compare.Num(),
		Personal->Offers[0].Cost, Personal->Offers[1].Cost, Personal->Offers[2].Cost, Personal->Offers[3].Cost,
		GetMaterialBalance(Buyer));
	return true;
}
#endif

void AWS2GameMode::OpenShop(bool bLevelUp)
{
	// The fire-rate proof needs an uninterrupted cadence window. Keep the
	// pending level-ups for after the measurement instead of opening the shop.
	if (WeaponRateProof.IsMeasuring())
	{
		return;
	}
	++CurrentMerchantPhase;
	SetFrameTag(bLevelUp ? TEXT("levelup-shop") : TEXT("shop-open"));
	bShopOpen = true;
	bLevelUpShop = bLevelUp;
	if (!bLevelUp)
	{
		TryCompleteFirstStep(WS2FirstSteps::EStep::Shop, PlayerPawn);
	}
	ShopOffers.Reset(3);
	ShopRevisionCounter = FMath::Max(ShopRevisionCounter, State.ShopRevision);
	if (!bPoolLogged)
	{
		bPoolLogged = true;
		UE_LOG(LogWS2, Display, TEXT("SHOP POOL READY weapons=%d tiers=%d items=%d stats=%d elements=%d"),
			ShopPoolWeapons, ShopPoolTiers, ShopPoolItems, ShopPoolStats, WS2::FDatabase::Get().Elements.Num());
	}
	if (bLevelUp) BuildLevelRewardOffers();
	InitializeShopSessions();
	ShopTimer = !bProofMode ? 0.f : (AutoRequest > 0 ? 1.4f : 9.f);
	State.Status.Reset();
	State.Toast.Reset();
	State.ToastTime = 0.f;
	State.UpgradeBannerText.Reset();
	State.UpgradeBannerSubline.Reset();
	State.UpgradeBannerTime = 0.f;
	State.UpgradeBannerDuration = 0.f;
	State.CoopSignalKind = INDEX_NONE;
	State.CoopSignalSlot = INDEX_NONE;
	State.CoopSignalSubject.Reset();
	State.CoopSignalDetail.Reset();
	State.CoopSignalTime = 0.f;
	State.CoopSignalDuration = 0.f;
	if (NetState)
	{
		NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::Shop), FVector::ZeroVector);
	}

	FShopEvent Event;
	Event.Wave = State.Wave;
	Event.Level = State.Level;
	Event.bLevelUp = bLevelUp;
	Event.OffersJson = DescribeOffersJson(ShopOffers);
	ShopEvents.Add(Event);
	if (bLevelUp)
	{
		++LevelUpShops;
	}

	FString Labels;
	for (const FWS2ShopOffer& Offer : ShopOffers)
	{
		Labels += FString::Printf(TEXT("[%s | %s] "), *Offer.Kind, *Offer.Label);
	}
	UE_LOG(LogWS2, Display, TEXT("SHOP open wave=%d rerolls=%d offers=%s auto=%d"),
		State.Wave, RerollCount, *Labels, AutoRequest > 0 ? 1 : 0);
	if (!bProofMode)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("SHOP intermission wave=%d revision=%d materials=%d"),
			State.Wave, State.ShopRevision, State.Materials));
	}

	if (GetNetMode() == NM_ListenServer && !bProofMode && ShopEvents.Num() == 1 &&
		PlayerPawns.Num() == 2 && IsValid(PlayerPawn) &&
		WS2_PROOF_FLAG("ws2shopownedproof"))
	{
		const int32 Choice = ShopOffers.IndexOfByPredicate([](const FWS2ShopOffer& Offer)
		{
			return Offer.Kind == TEXT("weapon");
		});
		AWS2PlayerPawn* Guest = PlayerPawns[0] == PlayerPawn ? PlayerPawns[1] : PlayerPawns[0];
		if (Choice != INDEX_NONE && IsValid(Guest))
		{
			const FWS2ShopOffer& Offer = ShopOffers[Choice];
			if (PlayerPawn->CanBuyWeapon(Offer.Id, Offer.Tier))
			{
				PlayerPawn->AddOrUpgradeWeapon(Offer.Id, Offer.Tier);
			}
			const int32 Before = State.Materials;
			WS2PackageTrace::Write(FString::Printf(
				WS2_PROOF_TEXT(TEXT("SHOP OWNED PROOF SETUP wave=%d choice=%d id=%s tier=%d revision=%d hostCanBuy=%d guestCanBuy=%d materials=%d"), TEXT("%d%d%s%d%d%d%d%d")),
				State.Wave, Choice, *Offer.Id, Offer.Tier, State.ShopRevision,
				PlayerPawn->CanBuyWeapon(Offer.Id, Offer.Tier) ? 1 : 0,
				Guest->CanBuyWeapon(Offer.Id, Offer.Tier) ? 1 : 0, Before));
			const bool bApplied = PickShop(Choice, PlayerPawn, State.ShopRevision);
			WS2PackageTrace::Write(FString::Printf(
				WS2_PROOF_TEXT(TEXT("SHOP OWNED PROOF DENIAL applied=%d open=%d before=%d after=%d"), TEXT("%d%d%d%d")),
				bApplied ? 1 : 0, bShopOpen ? 1 : 0, Before, State.Materials));
		}
	}

	int32 ShopFundsProof = 0;
	if (GetNetMode() == NM_Standalone && ShopEvents.Num() == 1 &&
		WS2_PROOF_VALUE("ws2shopfundsproof=", ShopFundsProof) && ShopFundsProof > 0)
	{
		const int32 Choice = ShopOffers.IndexOfByPredicate([](const FWS2ShopOffer& Offer) { return Offer.Cost > 0; });
		if (Choice != INDEX_NONE)
		{
			State.Materials = 0;
			const FString Marker = FString::Printf(WS2_PROOF_TEXT(TEXT("SHOP FUNDS PROOF setup choice=%d materials=%d cost=%d offers=%d"), TEXT("%d%d%d%d")),
				Choice, State.Materials, ShopOffers[Choice].Cost, ShopOffers.Num());
			UE_LOG(LogWS2, Display, TEXT("%s"), *Marker);
			WS2PackageTrace::Write(Marker);
			PickShop(Choice, PlayerPawn, State.ShopRevision);

			const FWS2ShopOffer& Offer = ShopOffers[Choice];
			if (IsValid(PlayerPawn) && Offer.Kind == TEXT("weapon")
				&& PlayerPawn->AddOrUpgradeWeapon(Offer.Id, Offer.Tier))
			{
				const int32 TestBalance = Offer.Cost + 25;
				State.Materials = TestBalance;
				const bool bApplied = PickShop(Choice, PlayerPawn, State.ShopRevision);
				const FString OwnedMarker = FString::Printf(
					WS2_PROOF_TEXT(TEXT("SHOP OWNED PROOF applied=%d open=%d before=%d after=%d tier=%d"), TEXT("%d%d%d%d%d")),
					bApplied ? 1 : 0, bShopOpen ? 1 : 0, TestBalance, State.Materials, Offer.Tier);
				UE_LOG(LogWS2, Display, TEXT("%s"), *OwnedMarker);
				WS2PackageTrace::Write(OwnedMarker);
				State.Materials = 0;
			}
		}
	}

	int32 StatShopProof = 0;
	if (bLevelUp && LevelUpShops == 1 && GetNetMode() == NM_Standalone &&
		WS2_PROOF_VALUE("ws2statproof=", StatShopProof) && StatShopProof > 0)
	{
		RunStatShopProof();
	}
}

void AWS2GameMode::RunStatShopProof()
{
	const auto Write = [](const FString& Marker)
	{
		UE_LOG(LogWS2, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
	};
	const FPersonalShop* Personal = PersonalShops.Find(PlayerPawn);
	if (!bShopOpen || !bLevelUpShop || !IsValid(PlayerPawn) || PlayerPawns.Num() != 1 ||
		!Personal || Personal->bDone || Personal->Revision <= 0 || Personal->Offers.Num() != 3 ||
		PendingLevelUps <= 0 || !RewardQueue.Needs(TWeakObjectPtr<AWS2PlayerPawn>(PlayerPawn)))
	{
		Write(WS2_PROOF_TEXT(TEXT("SHOP STAT PROOF RESULT result=FAIL reason=no_personal_reward"), TEXT("")));
		return;
	}
	const int32 Revision = Personal->Revision;
	TSet<FString> OfferIds;
	for (const FWS2ShopOffer& Card : Personal->Offers)
	{
		if (Card.Kind != TEXT("stat") || Card.Id.IsEmpty() || OfferIds.Contains(Card.Id) ||
			!Card.bAvailable || Card.Cost != 0 || Card.Revision != Revision ||
			!FMath::IsFinite(Card.Amount) || Card.Amount <= 0.f)
		{
			Write(WS2_PROOF_TEXT(TEXT("SHOP STAT PROOF RESULT result=FAIL reason=invalid_personal_offer"), TEXT("")));
			return;
		}
		OfferIds.Add(Card.Id);
	}

	constexpr int32 Choice = 0;
	const FWS2ShopOffer Offer = Personal->Offers[Choice];
	const int32 BeforeMaterials = State.Materials;
	const int32 BeforePending = PendingLevelUps;
	const float BeforeValue = PlayerPawn->GetStatValue(Offer.Id);
	const bool bStaleApplied = PickShop(Choice, PlayerPawn, Revision - 1);
	const bool bMissingBuyerApplied = PickShop(Choice, nullptr, Revision);
	const bool bGuardsHeld = !bStaleApplied && !bMissingBuyerApplied && bShopOpen && bLevelUpShop &&
		PendingLevelUps == BeforePending && State.Materials == BeforeMaterials &&
		FMath::IsNearlyEqual(PlayerPawn->GetStatValue(Offer.Id), BeforeValue);
	Write(FString::Printf(TEXT("SHOP STAT GUARD stale=%d missingBuyer=%d open=%d before=%d after=%d"),
		bStaleApplied ? 1 : 0, bMissingBuyerApplied ? 1 : 0, bShopOpen ? 1 : 0, BeforeMaterials, State.Materials));
	if (!bGuardsHeld)
	{
		Write(WS2_PROOF_TEXT(TEXT("SHOP STAT PROOF RESULT result=FAIL reason=invalid_request_changed_reward"), TEXT("")));
		return;
	}

	// Taking the only player's reward creates a new phase and invalidates Personal.
	const bool bApplied = PickShop(Choice, PlayerPawn, Revision);
	const float AfterValue = PlayerPawn->GetStatValue(Offer.Id);
	const bool bReplayApplied = PickShop(Choice, PlayerPawn, Revision);
	const FPersonalShop* Next = PersonalShops.Find(PlayerPawn);
	const bool bAdvanced = bShopOpen && PendingLevelUps == BeforePending - 1 &&
		bLevelUpShop == (PendingLevelUps > 0) && Next && !Next->bDone && Next->Revision > Revision;
	const bool bPass = bApplied && !bReplayApplied && bAdvanced && State.Materials == BeforeMaterials &&
		FMath::IsNearlyEqual(AfterValue, BeforeValue + Offer.Amount) &&
		FMath::IsNearlyEqual(PlayerPawn->GetStatValue(Offer.Id), AfterValue);
	Write(FString::Printf(WS2_PROOF_TEXT(TEXT("SHOP STAT PROOF id=%s amount=%.2f cost=%d applied=%d before=%d after=%d pawnBefore=%.2f pawnAfter=%.2f replay=%d advanced=%d"), TEXT("%s%.2f%d%d%d%d%.2f%.2f%d%d")),
		*Offer.Id, Offer.Amount, Offer.Cost, bApplied ? 1 : 0, BeforeMaterials, State.Materials,
		BeforeValue, AfterValue, bReplayApplied ? 1 : 0, bAdvanced ? 1 : 0));
	Write(FString::Printf(WS2_PROOF_TEXT(TEXT("SHOP STAT PROOF RESULT result=%s reason=%s"), TEXT("%s%s")),
		bPass ? TEXT("PASS") : TEXT("FAIL"), bPass ? TEXT("personal_reward_once") : TEXT("reward_outcome_mismatch")));
}

void AWS2GameMode::RerollShop(int32 ExpectedRevision, AWS2PlayerPawn* Buyer)
{
	Buyer = Buyer ? Buyer : PlayerPawn;
	FPersonalShop* Personal = PersonalShops.Find(Buyer);
	if (!bShopOpen || bLevelUpShop || !IsValid(Buyer) || !PlayerPawns.Contains(Buyer)
		|| !Personal || Personal->bDone || ExpectedRevision != Personal->Revision)
	{
		return;
	}
	const TMap<int32, FWS2ShopOffer>* Reservations = ShopReservations.Find(Buyer);
	if (Reservations && Reservations->Num() == WS2::MerchantOfferCount) return;
	const int32 Cost = FWS2RunState::ShopRerollCost(State.Wave, Personal->ShopRerolls);
	int32& Balance = MutableMaterialBalance(Buyer);
	const bool bFreeReroll = State.FreeRerolls > 0;
	if (!bFreeReroll && Balance < Cost)
	{
		UE_LOG(LogWS2, Display, TEXT("REROLL skipped: %d mats < %d"), Balance, Cost);
		return;
	}
	if (bFreeReroll)
	{
		--State.FreeRerolls;
	}
	else
	{
		Balance -= Cost;
		RunMaterialsSpent = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(RunMaterialsSpent) + Cost, MAX_int32));
		++Personal->ShopRerolls;
	}
	SyncMaterialView();
	++RerollCount;
	++RunReportRerolls;
	++Personal->MerchantRerolls;
	RefillMerchant(Buyer, *Personal);
	SyncHostShopView();
	if (ShopEvents.Num() > 0)
	{
		FShopEvent& Event = ShopEvents.Last();
		const FString Rerolled = DescribeOffersJson(Personal->Offers);
		if (!Event.OffersJson.IsEmpty() && !Rerolled.IsEmpty())
		{
			Event.OffersJson += TEXT(", ");
		}
		Event.OffersJson += Rerolled;
	}
	if (bProofMode)
	{
		ShopTimer = FMath::Max(ShopTimer, 0.6f);
	}
	State.Status = bFreeReroll
		? FString::Printf(TEXT("NEUE ANGEBOTE %d  (GRATIS-REROLL)"), RerollCount)
		: FString::Printf(TEXT("NEUE ANGEBOTE %d  (-%d)"), RerollCount, Cost);
	WS2PackageTrace::Write(FString::Printf(TEXT("REROLL %d mode=%s cost=%d freererollsLeft=%d wave=%d"),
		RerollCount, bFreeReroll ? TEXT("free") : TEXT("paid"), bFreeReroll ? 0 : Cost, State.FreeRerolls, State.Wave));
	UE_LOG(LogWS2, Display, TEXT("REROLL %d bought for %d mats free=%d (wave=%d offers=%d)"),
		RerollCount, bFreeReroll ? 0 : Cost, bFreeReroll ? 1 : 0, State.Wave, ShopOffers.Num());
}

bool AWS2GameMode::ToggleShopReservation(int32 Index, AWS2PlayerPawn* Buyer, int32 ExpectedRevision)
{
	FPersonalShop* Personal = PersonalShops.Find(Buyer);
	if (!bShopOpen || bLevelUpShop || !IsValid(Buyer) || !PlayerPawns.Contains(Buyer) || !Personal || Personal->bDone
		|| ExpectedRevision != Personal->Revision || !Personal->Offers.IsValidIndex(Index)) return false;

	FWS2ShopOffer& Offer = Personal->Offers[Index];
	if (!Offer.bAvailable || (Offer.Kind != TEXT("item") && Offer.Kind != TEXT("weapon"))) return false;
	Offer.bReserved = !Offer.bReserved;
	TMap<int32, FWS2ShopOffer>& Reservations = ShopReservations.FindOrAdd(Buyer);
	if (Offer.bReserved) Reservations.Add(Index, Offer);
	else if (Reservations.Remove(Index) > 0 && Reservations.IsEmpty()) ShopReservations.Remove(Buyer);

	RefreshPersonalOffers(Buyer, *Personal, true);
	SyncHostShopView();
	return true;
}

bool AWS2GameMode::FuseShopWeapons(int32 Target, int32 Source, AWS2PlayerPawn* Buyer, int32 ExpectedRevision)
{
	if (!bWeaponFusionEnabled || !bShopOpen || bLevelUpShop || HasFinishedRun() || !IsValid(Buyer)
		|| Buyer->bDown || !PlayerPawns.Contains(Buyer)) return false;
	FPersonalShop* Personal = PersonalShops.Find(Buyer);
	if (!Personal || Personal->bDone || ExpectedRevision != Personal->Revision) return false;
	if (!Buyer->FuseWeaponSlots(Target, Source)) return false;
	if (Buyer == PlayerPawn)
	{
		TryCompleteFirstStep(WS2FirstSteps::EStep::Fuse, Buyer);
	}
	RefreshPersonalOffers(Buyer, *Personal, true);
	SyncHostShopView();
	const FWS2ShopWeaponSlot FusedView = Buyer->DescribeShopWeaponSlot(Target);
	{
		FWS2RunReportFusion& Fusion = RunReportFusions.AddDefaulted_GetRef();
		Fusion.Name = !FusedView.RecipeName.IsEmpty() ? FusedView.RecipeName : FusedView.Label;
		Fusion.Detail = !FusedView.RecipeName.IsEmpty() ? FusedView.Label : FString();
	}
	const FString FusionRecipeId = Buyer->GetFusionRecipeIdForSlot(Target);
	AWS2PlayerController* BuyerController = Cast<AWS2PlayerController>(Buyer->GetController());
	// Fusion collection: a real recipe built by a player is stored in that player's profile.
	// Guests keep their own profile on their own machine, so the host sends them the id.
	if (!FusionRecipeId.IsEmpty())
	{
		if (BuyerController && BuyerController->GetNetConnection() && !BuyerController->IsLocalController())
		{
			BuyerController->ClientRecordFusionDiscovery(FusionRecipeId);
		}
		else if (Profile && WS2WeaponFusion::RecordDiscoveredRecipe(Profile->DiscoveredFusions, FusionRecipeId))
		{
			PersistProfile();
			State.DiscoveredFusions = Profile->DiscoveredFusions;
			const FString CollectionMarker = FString::Printf(TEXT("FUSION COLLECTION id=%s discovered=%d/%d"),
				*FusionRecipeId, WS2WeaponFusion::CountDiscoveredRecipes(Profile->DiscoveredFusions),
				WS2WeaponFusion::Recipes().Num());
			UE_LOG(LogWS2, Display, TEXT("%s"), *CollectionMarker);
			WS2PackageTrace::Write(CollectionMarker);
		}
	}
	const FString FusionHeadline = WS2UpgradeFeel::BuildFusionHeadline(FusionRecipeId, FusedView.RecipeName);
	FString FusionSubline = WS2UpgradeFeel::BuildFusionSubline(FusedView.Label, FusedView.Tier);
	if (!FusedView.FusionGains.IsEmpty())
	{
		FusionSubline += TEXT("\n") + FusedView.FusionGains;
	}
	const FLinearColor FusionAccent = WS2UpgradeFeel::AccentForEvent(true, FusedView.Tier, FusionRecipeId);
	ShowUpgradeBanner(FusionHeadline, FusionSubline, FusionAccent, FMath::Max(0, FusedView.Tier) + 1, 2.6f);
	AddToast(WS2UpgradeFeel::BuildFusionToast(FusedView.RecipeName, FusedView.Label), 2.6f);
	if (Crowd)
	{
		Crowd->EmitWeaponUpgradeCue(true, FusedView.Tier, FusionRecipeId, Buyer->GetActorLocation());
	}
	AWS2GameState* FusionBroadcastState = NetState ? NetState
		: (GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr);
	if (FusionBroadcastState)
	{
		FusionBroadcastState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::FusionComplete), Buyer->GetActorLocation());
	}
	if (BuyerController)
	{
		BuyerController->ClientHaptic(static_cast<uint8>(WS2Haptics::EEvent::Fusion));
	}
	WS2PackageTrace::Write(FString::Printf(TEXT("SHOP fusion target=%d source=%d revision=%d"), Target, Source, Personal->Revision));
	return true;
}

bool AWS2GameMode::RecycleShopWeapon(int32 Slot, AWS2PlayerPawn* Buyer, int32 ExpectedRevision)
{
	if (!bShopOpen || bLevelUpShop || HasFinishedRun() || !IsValid(Buyer) || !PlayerPawns.Contains(Buyer)) return false;
	FPersonalShop* Personal = PersonalShops.Find(Buyer);
	if (!Personal || Personal->bDone || ExpectedRevision != Personal->Revision) return false;

	const FWS2ShopWeaponSlot Equipped = Buyer->DescribeShopWeaponSlot(Slot);
	int32& Balance = MutableMaterialBalance(Buyer);
	if (Equipped.Refund <= 0 || Balance > MAX_int32 - Equipped.Refund || !Buyer->RecycleSecondaryWeapon(Slot)) return false;

	Balance += Equipped.Refund;
	RunMaterialsRefunded = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(RunMaterialsRefunded) + Equipped.Refund, MAX_int32));
	SyncMaterialView();
	RefreshPersonalOffers(Buyer, *Personal, true);
	SyncHostShopView();
	AddToast(FString::Printf(TEXT("%s zerlegt · +%d Material"), *Equipped.Label, Equipped.Refund));
	WS2PackageTrace::Write(FString::Printf(TEXT("SHOP weapon recycled slot=%d tier=%d refund=%d revision=%d"),
		Slot, Equipped.Tier, Equipped.Refund, Personal->Revision));
	return true;
}

void AWS2GameMode::SkipShop(int32 ExpectedRevision, AWS2PlayerPawn* Buyer)
{
	Buyer = Buyer ? Buyer : PlayerPawn;
	FPersonalShop* Personal = PersonalShops.Find(Buyer);
	if (!IsManualShopIntermission() || bLevelUpShop || !IsValid(Buyer) || !PlayerPawns.Contains(Buyer)
		|| !Personal || Personal->bDone || ExpectedRevision != Personal->Revision) return;
	Personal->bDone = true;
	WS2PackageTrace::Write(FString::Printf(TEXT("SHOP player ready wave=%d revision=%d"), State.Wave, ExpectedRevision));
	ShowCoopSignal(WS2CoopSignals::EKind::Ready, Buyer);
	PruneIntermissionPlayers();
}

bool AWS2GameMode::CanUseSoloCheckpoint() const
{
	float FastWaveScale = 0.f;
	FParse::Value(FCommandLine::Get(), TEXT("ws2fast="), FastWaveScale);
	return GetNetMode() == NM_Standalone && !bLanContinuationRun && !UGameplayStatics::HasOption(StartupOptions, TEXT("listen"))
		&& !bProofMode && PerfRequest <= 0 && InvulnRequest <= 0
		&& EliteRequest <= 0 && NoBossRequest <= 0 && CVarPerfMode.GetValueOnGameThread() <= 0
		&& CVarInvulnerable.GetValueOnGameThread() <= 0 && CVarElite.GetValueOnGameThread() <= 0
		&& !UWS2MusicSubsystem::IsFixtureRequested(GetWorld()) && FastWaveScale <= 0.f;
}

void AWS2GameMode::StartManualWaveCountdown(bool bSaveCheckpoint)
{
	constexpr double LeadInSeconds = 1.5;
	if (bSaveCheckpoint)
	{
		SaveSoloCheckpoint();
	}
	NextWaveStartsAt = GetWorld()->GetTimeSeconds() + LeadInSeconds;
	WS2PackageTrace::Write(FString::Printf(TEXT("WAVE START PREP run=%d wave=%d seconds=%.3f deadline=%.3f"),
		RunSerial, State.Wave + 1, LeadInSeconds, NextWaveStartsAt));
}

bool AWS2GameMode::PickShop(int32 Index, AWS2PlayerPawn* Buyer, int32 ExpectedRevision)
{
	FPersonalShop* Personal = PersonalShops.Find(Buyer);
	if (!bShopOpen || !IsValid(Buyer) || !PlayerPawns.Contains(Buyer) || !Personal || Personal->bDone
		|| ExpectedRevision != Personal->Revision || !Personal->Offers.IsValidIndex(Index)
		|| (bLevelUpShop && !RewardQueue.Needs(TWeakObjectPtr<AWS2PlayerPawn>(Buyer))))
	{
		return false;
	}

	const FWS2ShopOffer Offer = Personal->Offers[Index];
	if (Offer.Cost < 0 || (bLevelUpShop && (Offer.Kind != TEXT("stat") || Offer.Cost != 0))
		|| (!bLevelUpShop && Offer.Kind != TEXT("weapon") && Offer.Kind != TEXT("item"))) return false;
	if (!Offer.bAvailable)
	{
		AddToast(TEXT("STATWERT NOCH NICHT VERFUEGBAR"), 2.f);
		return false;
	}
	const APlayerController* Controller = Buyer->GetController<APlayerController>();
	const AWS2PlayerState* PlayerState = Controller ? Controller->GetPlayerState<AWS2PlayerState>() : nullptr;
	int32& Balance = MutableMaterialBalance(Buyer);
	const EWS2WeaponPurchaseBlock WeaponBlock = Offer.Kind == TEXT("weapon")
		? Buyer->GetWeaponPurchaseBlock(Offer.Id, Offer.Tier) : EWS2WeaponPurchaseBlock::None;
	if (WeaponBlock != EWS2WeaponPurchaseBlock::None)
	{
		const bool bFull = WeaponBlock == EWS2WeaponPurchaseBlock::SlotsFull;
		const bool bOwned = WeaponBlock == EWS2WeaponPurchaseBlock::AlreadyEquipped;
		AddToast(bFull ? TEXT("WAFFENPLÄTZE BELEGT") : (bOwned ? TEXT("BEREITS AUSGERÜSTET") : TEXT("ANGEBOT NICHT VERFÜGBAR")), 2.f);
		const TCHAR* Reason = bFull ? TEXT("weapon_slots_full") : (bOwned ? TEXT("already_equipped") : TEXT("invalid_weapon"));
		const FString Marker = FString::Printf(
			TEXT("SHOP pick denied reason=%s index=%d id=%s tier=%d revision=%d buyerSlot=%d materials=%d"),
			Reason, Index, *Offer.Id, Offer.Tier, ExpectedRevision, PlayerState ? PlayerState->Slot : INDEX_NONE, Balance);
		UE_LOG(LogWS2, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
		return false;
	}
	if (Balance < Offer.Cost)
	{
		AddToast(TEXT("NICHT GENUG MATERIAL"), 2.f);
		const FString Marker = FString::Printf(TEXT("SHOP pick denied index=%d cost=%d materials=%d"),
			Index, Offer.Cost, Balance);
		UE_LOG(LogWS2, Display, TEXT("%s"), *Marker);
		WS2PackageTrace::Write(Marker);
		return false;
	}

	SetFrameTag(TEXT("shop-pick"));
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	FString Applied = Offer.Id;
	const float MaxHpBefore = Buyer->MaxHp;
	const float HostMaxHpBefore = IsValid(PlayerPawn) ? PlayerPawn->MaxHp : 0.f;

	if (Offer.Kind == TEXT("weapon"))
	{
		const int32 OldTier = Buyer->GetOwnedWeaponTier(Offer.Id);
		const UWS2WeaponComponent* Equipped = Buyer->AddOrUpgradeWeapon(Offer.Id, Offer.Tier);
		if (!Equipped || Equipped->GetWeaponId() != Offer.Id || Equipped->GetTier() != Offer.Tier)
		{
			AddToast(TEXT("ANGEBOT NICHT VERFUEGBAR"), 2.f);
			return false;
		}
		const int32 NewTier = Equipped->GetTier();
		const FString BannerText = WS2UpgradeFeel::BuildTierHeadline(Offer.Label, OldTier, NewTier);
		const FString BannerSubline = WS2UpgradeFeel::TierTransition(OldTier, NewTier);
		const FLinearColor BannerColor = WS2UpgradeFeel::AccentForEvent(false, NewTier, FString());
		ShowUpgradeBanner(BannerText, BannerSubline, BannerColor, NewTier + 1, 2.2f);
		if (Crowd)
		{
			Crowd->EmitWeaponUpgradeCue(false, NewTier, FString(), Buyer->GetActorLocation());
		}
		AWS2GameState* BroadcastState = NetState ? NetState
			: (GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr);
		if (BroadcastState)
		{
			BroadcastState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::WeaponTierUp), Buyer->GetActorLocation());
		}
		if (AWS2PlayerController* BuyerController = Cast<AWS2PlayerController>(Buyer->GetController()))
		{
			BuyerController->ClientHaptic(static_cast<uint8>(WS2Haptics::EEvent::WeaponUpgrade));
		}
		Applied = FString::Printf(TEXT("%s T%d"), *Offer.Id, Offer.Tier + 1);
	}
	else if (Offer.Kind == TEXT("item"))
	{
		const WS2::FItemDef* Item = Db.FindItem(Offer.Id);
		if (!Item)
		{
			return false;
		}
		// A stat already at its ceiling would cost material and give nothing.
		if (!Item->Stats.IsEmpty() && Buyer->ApplyItemStats(Item->Stats) == 0)
		{
			AddToast(TEXT("AM MAXIMUM"), 2.f);
			return false;
		}
		++ItemsApplied;
		Applied = FString::Printf(TEXT("item:%s"), *Offer.Id);
	}
	else if (Offer.Kind == TEXT("stat"))
	{
		if (!Buyer->ApplyStat(Offer.Id, Offer.Amount))
		{
			return false;
		}
		// The next card of this stat is worth less (WS2Progression::PickAmount).
		Buyer->NoteStatPick(Offer.Id);
	}
	else
	{
		return false;
	}

	Balance -= Offer.Cost;
	{
		FWS2RunReportPurchase& Purchase = RunReportPurchases.AddDefaulted_GetRef();
		Purchase.Label = Offer.Label;
		Purchase.Kind = Offer.Kind;
		Purchase.Tier = Offer.Kind == TEXT("weapon") ? Offer.Tier + 1 : 0;
		Purchase.Cost = Offer.Cost;
		Purchase.Wave = State.Wave;
		if (Offer.Cost > 0)
		{
			RunMaterialsSpent = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(RunMaterialsSpent) + Offer.Cost, MAX_int32));
		}
	}
	SyncMaterialView();
	if (bLevelUpShop)
	{
		RewardQueue.Choose(TWeakObjectPtr<AWS2PlayerPawn>(Buyer));
		Personal->bDone = true;
	}
	else
	{
		// Consume only this buyer's card and invalidate duplicate/stale RPCs.
		Personal->Offers[Index].bAvailable = false;
		Personal->Offers[Index].bReserved = false;
		if (TMap<int32, FWS2ShopOffer>* Reservations = ShopReservations.Find(Buyer))
		{
			if (Reservations->Remove(Index) > 0 && Reservations->IsEmpty()) ShopReservations.Remove(Buyer);
		}
	}
	// Stats changed: revision, weapon tiers and comparison rows refresh through one path.
	RefreshPersonalOffers(Buyer, *Personal, !bLevelUpShop);
	SyncHostShopView();
	State.Status.Reset();
	if (bProofMode)
	{
		AddToast(Offer.Label, 2.f);
	}
	else
	{
		const FString Price = Offer.Cost > 0 ? FString::Printf(TEXT("−%d Material"), Offer.Cost) : TEXT("kostenlos");
		const FString BuyerName = PlayerPawns.Num() > 1 && PlayerState && PlayerState->Slot >= 0
			? FString::Printf(TEXT("%s (Spieler %d)"), *Buyer->GetHeroName(), PlayerState->Slot + 1)
			: Buyer->GetHeroName();
		const FString PurchaseName = Offer.Kind == TEXT("weapon")
			? FString::Printf(TEXT("%s, Stufe %d"), *Offer.Label, Offer.Tier + 1)
			: Offer.Label;
		AddToast(FString::Printf(TEXT("%s · %s · %s"), *BuyerName, *PurchaseName, *Price), 2.4f);
	}
	ShopPicks += Applied + TEXT(";");
	if (ShopEvents.Num() > 0)
	{
		ShopEvents.Last().Pick = Applied;
	}

	const FString Marker = FString::Printf(
		TEXT("SHOP pick=[%d] kind=%s id=%s tier=%d cost=%d (level=%d dmg=+%.0f%% speed=+%.0f%% items=%d) materials=%d buyerSlot=%d"),
		Index, *Offer.Kind, *Offer.Id, Offer.Tier, Offer.Cost, State.Level,
		Buyer->DamagePct, Buyer->AttackSpeedPct, ItemsApplied, Balance, PlayerState ? PlayerState->Slot : INDEX_NONE);
	UE_LOG(LogWS2, Display, TEXT("%s"), *Marker);
	WS2PackageTrace::Write(Marker);

	if (bNetVerify && Offer.Kind == TEXT("stat"))
	{
		const FString StatMarker = FString::Printf(
			TEXT("NETVERIFY STAT BUY id=%s slot=%d playerId=%d revision=%d cost=%d materials=%d->%d hpMax=%.2f->%.2f hostMax=%.2f->%.2f"),
			*Offer.Id, PlayerState ? PlayerState->Slot : INDEX_NONE, PlayerState ? PlayerState->GetPlayerId() : INDEX_NONE,
			State.ShopRevision, Offer.Cost, Balance + Offer.Cost, Balance, MaxHpBefore, Buyer->MaxHp,
			HostMaxHpBefore, IsValid(PlayerPawn) ? PlayerPawn->MaxHp : 0.f);
		WS2PackageTrace::Write(StatMarker);
	}

	if (bLevelUpShop) AdvanceRewardRound();
	return true;
}

void AWS2GameMode::RunWeaponMatrix()
{
	SetFrameTag(TEXT("weapon-matrix"));
	if (!PlayerPawn)
	{
		UE_LOG(LogWS2, Error, TEXT("WEAPON MATRIX skipped: no player pawn"));
		return;
	}
	UWS2WeaponComponent* Weapon = PlayerPawn->GetWeapon();
	if (!Weapon)
	{
		UE_LOG(LogWS2, Error, TEXT("WEAPON MATRIX skipped: no weapon component"));
		return;
	}

	WS2::FDatabase& Db = WS2::FDatabase::Get();
	TMap<FString, int32> KindCounts;
	FString Rows;
	int32 Expected = 0;
	int32 Fired = 0;
	for (const WS2::FWeaponDef& Def : Db.Weapons)
	{
		for (int32 TierIndex = 0; TierIndex < Def.Tiers.Num(); ++TierIndex)
		{
			++Expected;
			Weapon->SetWeapon(Def.Id, TierIndex);
			const bool bFired = Weapon->FireProofOnce();
			if (bFired)
			{
				++Fired;
				++WeaponTiersFired;
			}
			KindCounts.FindOrAdd(Def.Kind)++;
			const FString Behavior = Weapon->GetLastBehavior();
			Rows += FString::Printf(
				TEXT("    { \"weapon\": \"%s\", \"tier\": %d, \"kind\": \"%s\", \"fired\": %s, \"behavior\": \"%s\" }%s\n"),
				*EscapeJson(Def.Id), TierIndex + 1, *EscapeJson(Def.Kind),
				bFired ? TEXT("true") : TEXT("false"), *EscapeJson(Behavior),
				(Expected == Db.NumWeaponTiers()) ? TEXT("") : TEXT(","));
		}
	}

	FString KindJson;
	for (const TPair<FString, int32>& Entry : KindCounts)
	{
		KindJson += FString::Printf(TEXT("\"%s\": %d, "), *Entry.Key, Entry.Value);
	}
	KindJson.RemoveFromEnd(TEXT(", "));

	const FString Dir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2"));
	IFileManager::Get().MakeDirectory(*Dir, true);
	const FString Json = FString::Printf(
		TEXT("{\n  \"expected\": %d,\n  \"fired\": %d,\n  \"kinds\": { %s },\n  \"rows\": [\n%s  ]\n}\n"),
		Expected, Fired, *KindJson, *Rows);
	FFileHelper::SaveStringToFile(Json, *FPaths::Combine(Dir, TEXT("weapon_matrix.json")));

	UE_LOG(LogWS2, Display, TEXT("WEAPON MATRIX fired=%d/%d kinds=%s -> Saved/WS2/weapon_matrix.json"),
		Fired, Expected, *KindJson);

	// Roster proof: every archetype is spawned at the start and must also leave a
	// kill counter behind. One real area-damage pass clears the ring through the
	// same damage/death path the weapons use (no counter is written by hand).
	if (AllTypesRequest > 0 && Crowd && PlayerPawn)
	{
		const int32 Cleared = Crowd->DamageArea(PlayerPawn->GetArenaPos(), 6000.f, 100000.f, false,
			FString(), 0.f, 0.f, 0.f, 1.f);
		UE_LOG(LogWS2, Display, WS2_PROOF_TEXT(TEXT("ROSTER PROOF cleared=%d bodies via area damage"), TEXT("%d")), Cleared);
	}

	Weapon->SetWeapon(TEXT("pistol"), 0);
	State.WeaponName = Weapon->GetDisplayName();
	SetFrameTag(TEXT("after-weapon-matrix"));
}

void AWS2GameMode::ApplyAllItems()
{
	if (!PlayerPawn)
	{
		return;
	}
	SetFrameTag(TEXT("items"));
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	for (const WS2::FItemDef& Item : Db.Items)
	{
		PlayerPawn->ApplyItemStats(Item.Stats);
		++ItemsApplied;
	}
	UE_LOG(LogWS2, Display, TEXT("ITEM POOL applied=%d items to pawn (stats=%d elements=%d)"),
		ItemsApplied, ShopPoolStats, Db.Elements.Num());
}

void AWS2GameMode::LogPerformance(float RealTime)
{
	const FString Dir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2"));
	IFileManager::Get().MakeDirectory(*Dir, true);

	const FString Json = FString::Printf(
		TEXT("{\n  \"t\": %.1f,\n  \"arena\": \"%s\",\n  \"avgFps\": %.2f,\n  \"minFps\": %.2f,\n  \"aliveEnemies\": %d,\n  \"peakEnemies\": %d,\n  \"projectiles\": %d,\n  \"wave\": %d,\n  \"mods\": \"%s\",\n  \"cpu\": \"%s\",\n  \"gpu\": \"%s\"\n}\n"),
		RealTime, *EscapeJson(ArenaId), State.AvgFps, State.MinFps, State.AliveEnemies, State.PeakEnemies,
		State.Projectiles, State.Wave, *EscapeJson(State.ArenaMods),
		*FPlatformMisc::GetCPUBrand(), *FPlatformMisc::GetPrimaryGPUBrand());

	FFileHelper::SaveStringToFile(Json, *FPaths::Combine(Dir, TEXT("Perf.json")));
	UE_LOG(LogWS2, Display, TEXT("WS2 PERF t=%.1fs arena=%s avg=%.1ffps min=%.1ffps enemies=%d peak=%d projectiles=%d wave=%d"),
		RealTime, *ArenaId, State.AvgFps, State.MinFps, State.AliveEnemies, State.PeakEnemies, State.Projectiles, State.Wave);
	if (Crowd)
	{
		UE_LOG(LogWS2, Display, TEXT("WS2 RENDER %s"), *Crowd->RenderDiag());
		UE_LOG(LogWS2, Display, TEXT("WS2 SEPARATION pairs=%d worstOverlap=%.2f fires=%d hits=%d kills=%d"),
			Crowd->GetOverlapPairs(), Crowd->GetWorstOverlap(), Crowd->GetProjectileFires(),
			Crowd->GetProjectileHits(), Crowd->GetKillCount());
		const FString Gunplay = Crowd->GunplayDiag();
		UE_LOG(LogWS2, Display, TEXT("WS2 GUNPLAY %s"), *Gunplay);
		WS2PackageTrace::Write(FString::Printf(TEXT("WS2 GUNPLAY %s"), *Gunplay));
	}
}

void AWS2GameMode::TickProfileTransferProof(float RealTime)
{
	static const int32 Mode = []()
	{
		FString Value;
		if (!FParse::Value(FCommandLine::Get(), TEXT("ws2profiletransfer="), Value))
		{
			return 0;
		}
		if (Value.Equals(TEXT("export"), ESearchCase::IgnoreCase)) return 1;
		if (Value.Equals(TEXT("import"), ESearchCase::IgnoreCase)) return 2;
		return 0;
	}();
	static bool bDone = false;
	static double StartReal = 0.0;
	if (Mode == 0 || bDone || !bRunStarted)
	{
		return;
	}
	const double RealNow = FPlatformTime::Seconds();
	if (StartReal == 0.0)
	{
		StartReal = RealNow;
		return;
	}
	if (RealNow < StartReal + 1.5)
	{
		return;
	}
	bDone = true;
	FString Message;
	bool bOk = false;
	FWS2ProfileSnapshot Snapshot;
	if (Mode == 1)
	{
		bOk = ExportProfileBackup(Message);
		if (bOk)
		{
			FString Error;
			bOk = WS2ProfileBackup::ImportSnapshotFromFile(WS2ProfileBackup::DefaultExportPath(), Snapshot, Error);
			if (!bOk)
			{
				Message += TEXT(" | readback: ") + Error;
			}
		}
	}
	else
	{
		bOk = ImportProfileBackup(Message);
		if (UWS2SaveGame* Stored = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("WS2Profile"), 0)))
		{
			Snapshot = FWS2ProfileSnapshot::FromSaveGame(*Stored);
		}
		else
		{
			bOk = false;
			Message += TEXT(" | reload: slot missing");
		}
	}
	int32 MasterySum = 0;
	for (const TPair<FString, int32>& Entry : Snapshot.HeroMasteryXp)
	{
		MasterySum += Entry.Value;
	}
	int32 MedalSum = 0;
	for (const TPair<FString, int32>& Entry : Snapshot.ArenaMedals)
	{
		MedalSum += Entry.Value;
	}
	int32 AppliedThreat = Snapshot.SelectedThreatTier;
	if (Mode == 2 && GConfig)
	{
		GConfig->GetInt(TEXT("WS2.Game"), TEXT("ThreatTier"), AppliedThreat, GGameUserSettingsIni);
		bOk = bOk && AppliedThreat == Snapshot.SelectedThreatTier;
	}
	const FString Line = FString::Printf(
		TEXT("PROFILE TRANSFER mode=%s result=%s message=\"%s\" path=%s bestWave=%d bestKills=%d runs=%d totalKills=%d arena=%s masteryXp=%d medals=%d threat=%d appliedThreat=%d"),
		Mode == 1 ? TEXT("export") : TEXT("import"), bOk ? TEXT("PASS") : TEXT("FAIL"), *Message,
		*WS2ProfileBackup::DefaultExportPath(), Snapshot.BestWave, Snapshot.BestKills, Snapshot.Runs, Snapshot.TotalKills,
		*Snapshot.BestArena, MasterySum, MedalSum, Snapshot.SelectedThreatTier, AppliedThreat);
	UE_LOG(LogWS2, Display, TEXT("%s"), *Line);
	WS2PackageTrace::Write(Line);
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}

void AWS2GameMode::TickBenchmark(float RealTime)
{
	if (!bBenchmark || bBenchmarkFinished || !bRunStarted)
	{
		return;
	}
	constexpr double SettleSeconds = 0.5;
	if (BenchmarkStage < 0)
	{
		// Freeze the wave director so only the dense benchmark horde stays alive.
		if (Director)
		{
			Director->SetComponentTickEnabled(false);
		}
		BenchmarkStage = 0;
		BenchmarkStageStartedAt = RealTime;
		BenchmarkStageFrames.Reset();
		WS2VideoOptions::ApplyAutoQualityTier(BenchmarkStage);
		if (Crowd)
		{
			Crowd->ClearAll();
		}
		if (Director)
		{
			Director->SpawnPerfHorde(BenchmarkEnemies);
		}
		UE_LOG(LogWS2, Display, TEXT("WS2 BENCHMARK STAGE START tier=%d quality=%s density=%s enemies=%d seconds=%d"),
			BenchmarkStage, WS2VideoOptions::QualityLabel(WS2AutoQuality::QualityLevelForTier(BenchmarkStage)),
			WS2EffectDensity::Label(), BenchmarkEnemies, BenchmarkSeconds);
		return;
	}

	const double StageElapsed = RealTime - BenchmarkStageStartedAt;
	if (StageElapsed >= SettleSeconds && !FrameSamples.IsEmpty())
	{
		const float Ms = FrameSamples.Last().Ms;
		if (FMath::IsFinite(Ms) && Ms > 0.f)
		{
			BenchmarkStageFrames.Add(Ms);
		}
	}
	if (StageElapsed < SettleSeconds + BenchmarkSeconds)
	{
		return;
	}

	WS2Benchmark::FStageResult Result;
	Result.Tier = BenchmarkStage;
	Result.Stats = WS2Benchmark::ComputeStats(BenchmarkStageFrames);
	BenchmarkStages.Add(Result);
			UE_LOG(LogWS2, Display, TEXT("WS2 BENCHMARK STAGE DONE tier=%d avgFps=%.2f p95Ms=%.2f minFps=%.2f frames=%d meetsTarget=%d swarmAgents=%d swarmSteerUpdates=%d"),
			Result.Tier, Result.Stats.AvgFps, Result.Stats.P95FrameMs, Result.Stats.MinFps, Result.Stats.Frames,
			WS2Benchmark::MeetsTarget(Result.Stats, WS2AutoQuality::TargetFps) ? 1 : 0,
			Crowd ? Crowd->GetSwarmAgentCount() : 0, Crowd ? Crowd->GetSwarmSteerUpdates() : 0);

	++BenchmarkStage;
	if (BenchmarkStage < WS2AutoQuality::TierCount)
	{
		BenchmarkStageStartedAt = RealTime;
		BenchmarkStageFrames.Reset();
		WS2VideoOptions::ApplyAutoQualityTier(BenchmarkStage);
		if (Crowd)
		{
			Crowd->ClearAll();
		}
		if (Director)
		{
			Director->SpawnPerfHorde(BenchmarkEnemies);
		}
		UE_LOG(LogWS2, Display, TEXT("WS2 BENCHMARK STAGE START tier=%d quality=%s density=%s enemies=%d seconds=%d"),
			BenchmarkStage, WS2VideoOptions::QualityLabel(WS2AutoQuality::QualityLevelForTier(BenchmarkStage)),
			WS2EffectDensity::Label(), BenchmarkEnemies, BenchmarkSeconds);
		return;
	}

	const int32 RecommendedTier = WS2Benchmark::RecommendTier(BenchmarkStages, WS2AutoQuality::TargetFps);
	const FString Note = TEXT("Real frame times of the local process while a dense horde is active. A -nullrhi run measures CPU and game thread only, not GPU rendering.");
	FString BenchmarkGpu(GRHIAdapterName);
	BenchmarkGpu.TrimStartAndEndInline();
	if (BenchmarkGpu.IsEmpty())
	{
		BenchmarkGpu = FPlatformMisc::GetPrimaryGPUBrand();
	}
	const FString Json = WS2Benchmark::BuildJson(ArenaId, BenchmarkEnemies, static_cast<float>(BenchmarkSeconds),
		WS2AutoQuality::TargetFps, BenchmarkStages, RecommendedTier, FPlatformMisc::GetCPUBrand(),
		BenchmarkGpu, Note);
	const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2"));
	IFileManager::Get().MakeDirectory(*Directory, true);
	if (!FFileHelper::SaveStringToFile(Json, *FPaths::Combine(Directory, TEXT("benchmark.json")),
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogWS2, Warning, TEXT("Could not write benchmark.json in %s"), *Directory);
	}
	UE_LOG(LogWS2, Display, TEXT("WS2 BENCHMARK COMPLETE recommendedTier=%d targetFps=%.0f stages=%d -> Saved/WS2/benchmark.json"),
		RecommendedTier, WS2AutoQuality::TargetFps, BenchmarkStages.Num());

	if (UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		if (BenchmarkOriginalQualityGroups.Num() == 11)
		{
			User->SetViewDistanceQuality(BenchmarkOriginalQualityGroups[0]);
			User->SetAntiAliasingQuality(BenchmarkOriginalQualityGroups[1]);
			User->SetShadowQuality(BenchmarkOriginalQualityGroups[2]);
			User->SetGlobalIlluminationQuality(BenchmarkOriginalQualityGroups[3]);
			User->SetReflectionQuality(BenchmarkOriginalQualityGroups[4]);
			User->SetPostProcessingQuality(BenchmarkOriginalQualityGroups[5]);
			User->SetTextureQuality(BenchmarkOriginalQualityGroups[6]);
			User->SetVisualEffectQuality(BenchmarkOriginalQualityGroups[7]);
			User->SetFoliageQuality(BenchmarkOriginalQualityGroups[8]);
			User->SetShadingQuality(BenchmarkOriginalQualityGroups[9]);
			User->SetLandscapeQuality(BenchmarkOriginalQualityGroups[10]);
		}
		User->SetResolutionScaleNormalized(BenchmarkOriginalRenderScale);
		User->ApplySettings(false);
		User->SaveSettings();
	}
	WS2EffectDensity::SetLevel(static_cast<WS2EffectDensity::ELevel>(FMath::Clamp(BenchmarkOriginalDensity, 0, 2)));
	WS2AutoQuality::SetEnabled(bBenchmarkOriginalAuto);
	bBenchmarkFinished = true;
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}

void AWS2GameMode::CheckAutomation(float RealTime)
{
	if (!bAbilityAutoCastDone && AbilityAutoCastAt >= 0.f && RealTime >= AbilityAutoCastAt &&
		GetNetMode() == NM_Standalone && IsValid(PlayerPawn) && Director && Director->IsWaveActive() && !bShopOpen)
	{
		bAbilityAutoCastDone = true;
		PlayerPawn->RequestHeroAbility();
	}
	static const bool bAutoZugabeProof = []()
	{
		int32 Value = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2autozugabe="), Value) && Value > 0;
	}();
	if (bAutoZugabeProof && GetNetMode() == NM_Standalone && IsValid(PlayerPawn) && Director
		&& Director->IsWaveActive() && !bShopOpen && PlayerPawn->IsFlowZugabeReady())
	{
		PlayerPawn->RequestHeroAbility();
	}
	const int32 ShotAt = bNoScreenshots ? 0 : (ShotRequest > 0 ? ShotRequest : CVarAutoShot.GetValueOnGameThread());
	if (!bShotTaken && ShotAt > 0 && RealTime >= static_cast<float>(ShotAt))
	{
		bShotTaken = true;
#if !UE_BUILD_SHIPPING
		WS2FrameProbe::RecordScreenshotRequest();
#endif
		FScreenshotRequest::RequestScreenshot(ScreenshotName, true, false);
		if (ArenaId == TEXT("innenstadt") && Camera && PlayerPawn &&
			FParse::Param(FCommandLine::Get(), TEXT("ws2citytrace")))
		{
			int32 Width = 0;
			int32 Height = 0;
			if (APlayerController* Local = GetWorld()->GetFirstPlayerController())
			{
				Local->GetViewportSize(Width, Height);
			}
			const FVector PawnPos = PlayerPawn->GetActorLocation();
			const FVector View = Camera->GetActorLocation();
			WS2PackageTrace::Write(FString::Printf(
				TEXT("CITY SHOT role=%s arena=innenstadt at=%d viewport=%dx%d pawn=(%.1f,%.1f) camera=(%.1f,%.1f,%.1f) alive=%d"),
				GetNetMode() == NM_Standalone ? TEXT("solo") : TEXT("host"), ShotAt, Width, Height,
				PawnPos.X, PawnPos.Y, View.X, View.Y, View.Z, Crowd ? Crowd->GetAliveCount() : 0));
		}
		UE_LOG(LogWS2, Display, TEXT("WS2 screenshot requested: %s at %.1fs (arena=%s)"),
			*ScreenshotName, RealTime, *ArenaId);
	}

	const int32 Shot2At = CVarAutoShot2.GetValueOnGameThread();
	if (!bShot2Taken && Shot2At > 0 && RealTime >= static_cast<float>(Shot2At))
	{
		bShot2Taken = true;
		const FString BossShot = ScreenshotName + TEXT("_boss");
#if !UE_BUILD_SHIPPING
		WS2FrameProbe::RecordScreenshotRequest();
#endif
		FScreenshotRequest::RequestScreenshot(BossShot, true, false);
		UE_LOG(LogWS2, Display, TEXT("WS2 boss screenshot requested: %s at %.1fs (boss alive=%s)"),
			*BossShot, RealTime, State.bBossAlive ? TEXT("yes") : TEXT("no"));
	}

	const int32 QuitAt = QuitRequest > 0 ? QuitRequest : CVarAutoQuit.GetValueOnGameThread();
	if (QuitAt > 0 && RealTime >= static_cast<float>(QuitAt))
	{
#if !UE_BUILD_SHIPPING
		WriteFrameProbe();
#endif
		UE_LOG(LogWS2, Display, TEXT("WS2 auto-quit at %.1fs (avg %.1f fps, peak %d enemies)"),
			RealTime, State.AvgFps, State.PeakEnemies);
#if !UE_BUILD_SHIPPING
		if (WS2EvadeProof::ExitIfUnresolved())
		{
			return;
		}
#endif
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	}
}

void AWS2GameMode::AddKill(int32 Xp)
{
	if (HasFinishedRun())
	{
		return;
	}
	++State.Kills;
	const float XpMul = (1.f + WS2Mastery::ThreatModifiers(ThreatTier).XpBonus) * WaveEventXpMul;
	State.Xp += FMath::Max(1, FMath::RoundToInt(Xp * XpMul));

	while (State.Xp >= State.XpNext)
	{
		State.Xp -= State.XpNext;
		++State.Level;
		State.XpNext = WS2::Progression::NextLevelXp(State.Level);
		for (AWS2PlayerPawn* Pawn : PlayerPawns)
		{
			if (IsValid(Pawn))
			{
				// The late-dodge proof may keep level-up stats but never heals:
				// healing would mask wave-3 damage. Weapon trials use the same
				// deterministic curve, so every weapon sees the same level budget.
				if (bCampaignProofScaling)
				{
					Pawn->ApplyStat(TEXT("maxHp"), 6.f);
					Pawn->ApplyStat(TEXT("dmgP"), 1.f);
				}
				else if (!bCampaignProofFixedLoadout)
				{
					// Keep the progression caps and reduced healing from the current balance.
					Pawn->ApplyStat(TEXT("maxHp"), 6.f);
					Pawn->Heal(8.f);
					Pawn->ApplyStat(TEXT("dmgP"), 1.f);
				}
			}
		}
		std::vector<TWeakObjectPtr<AWS2PlayerPawn>> Eligible;
		for (AWS2PlayerPawn* Pawn : PlayerPawns)
		{
			if (IsValid(Pawn)) Eligible.emplace_back(Pawn);
		}
		RewardQueue.AddLevel(std::move(Eligible));
		++PendingLevelUps;
		++LevelUpCount;
		SetFrameTag(TEXT("levelup"));
		UE_LOG(LogWS2, Display, TEXT("LEVELUP level=%d xpNext=%d (hp +6, dmg +1%%)"), State.Level, State.XpNext);
		if (NetState)
		{
			NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::LevelUp), FVector::ZeroVector);
		}
		AddToast(FString::Printf(TEXT("LEVEL %d  -  +6 LP  +1%% SCHADEN"), State.Level), 2.f);
	}
}

void AWS2GameMode::AddBossKill(const FString& BossId, int32 Material, int32 Xp)
{
	if (HasFinishedRun() || !HasAuthority())
	{
		return;
	}
	const FString RewardKey = FString::Printf(TEXT("w%d:%s"), State.Wave, *BossId);
	if (BossRewardSeen.Contains(RewardKey)) return;
	BossRewardSeen.Add(RewardKey);

	const int32 Before = State.Materials;
	const int32 LevelBefore = State.Level;
	AddMaterials(Material);
	AddKill(Xp);
	const int32 Award = State.Materials - Before;
	if (Award > 0)
	{
		const FString Bonus = FString::Printf(TEXT("+%d MATERIAL · BOSSBONUS"), Award);
		const FString Message = State.Level > LevelBefore
			? FString::Printf(TEXT("%s  ·  %s"), *State.Toast, *Bonus)
			: Bonus;
		AddToast(Message, 2.4f);
	}
	WS2PackageTrace::Write(FString::Printf(
		TEXT("BOSS REWARD wave=%d id=%s material=%d before=%d after=%d xp=%d run=%s serial=%d time=%.3f"),
		State.Wave, *BossId, Award, Before, State.Materials, Xp, *SoloRunId.ToString(), State.RunSerial,
		GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0));
}

int32 AWS2GameMode::GetMaterialBalance(const AWS2PlayerPawn* Pawn) const
{
	return State.bPersonalMaterials ? PersonalMaterialBalances.FindRef(TWeakObjectPtr<const AWS2PlayerPawn>(Pawn)) : State.Materials;
}

int32& AWS2GameMode::MutableMaterialBalance(AWS2PlayerPawn* Pawn)
{
	return State.bPersonalMaterials ? PersonalMaterialBalances.FindOrAdd(TWeakObjectPtr<const AWS2PlayerPawn>(Pawn)) : State.Materials;
}

void AWS2GameMode::SyncMaterialView()
{
	if (State.bPersonalMaterials) State.Materials = GetMaterialBalance(PlayerPawn);
}

int32 AWS2GameMode::GetMaterialPayoutCapacity() const
{
	if (!State.bPersonalMaterials) return MAX_int32 - FMath::Max(0, State.Materials);
	int32 LowestBalance = MAX_int32;
	for (const AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		if (IsValid(Pawn)) LowestBalance = FMath::Min(LowestBalance, GetMaterialBalance(Pawn));
	}
	return MAX_int32 - LowestBalance;
}

void AWS2GameMode::AddMaterials(int32 Amount)
{
	if (Amount <= 0 || HasFinishedRun()) return;
	RunMaterialsEarned = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(RunMaterialsEarned) + Amount, MAX_int32));
	if (!State.bPersonalMaterials)
	{
		State.Materials = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(State.Materials) + Amount, MAX_int32));
		return;
	}
	for (AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		if (!IsValid(Pawn)) continue;
		// A connection entering mid-run has no starting credit. The first team
		// pickup after joining opens that pawn's account like any later payout.
		int32& Balance = MutableMaterialBalance(Pawn);
		Balance = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(Balance) + Amount, MAX_int32));
	}
	SyncMaterialView();
}

bool AWS2GameMode::MakeLanContinuation(AWS2PlayerController*& Recipient, TArray<uint8>& Bytes) const
{
	if (GetNetMode() != NM_ListenServer || !bRunStarted || HasFinishedRun() || !Director || PlayerPawns.Num() != 2)
	{
		return false;
	}
	for (AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		if (!IsValid(Pawn))
		{
			continue;
		}
		AWS2PlayerController* Guest = Cast<AWS2PlayerController>(Pawn->GetController());
		if (!Guest || Guest->IsLocalController() || !Guest->GetNetConnection())
		{
			continue;
		}
		UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
		Save->Version = bWeaponFusionEnabled ? UWS2SoloCheckpoint::CurrentVersion : 1;
		Save->Generation = 1;
		Save->bLanContinuation = true;
		Save->bBrandmauer = bBrandmauer;
		Save->bWeaponFusionEnabled = bWeaponFusionEnabled;
		Save->RunId = SoloRunId;
		Save->ArenaId = ArenaId;
		Save->HeroId = Pawn->HeroId;
		const int32 Wave = Director->GetWave();
		Save->NextWave = Director->IsWaveActive() ? Wave : FMath::Min(Wave + 1, Director->GetMaxWave());
		Save->Materials = GetMaterialBalance(Pawn);
		Save->Kills = State.Kills;
		Save->Level = State.Level;
		Save->Xp = State.Xp;
		Save->XpNext = State.XpNext;
		Save->Rerolls = RerollCount;
		Save->FreeRerolls = State.FreeRerolls;
		Save->ShopRevision = State.ShopRevision;
		Save->ItemsApplied = ItemsApplied;
		Save->LevelUpShops = LevelUpShops;
		Save->PeakEnemies = State.PeakEnemies;
		Save->ShopPicks = ShopPicks;
		Save->RosterRng = Director->GetRosterRandomState();
		Save->PlacementRng = Director->GetPlacementRandomState();
		Pawn->CaptureSoloCheckpoint(Save->Pawn);
		Save->Pawn.Hp = FMath::Clamp(Save->Pawn.Hp, 1.f, Save->Pawn.Stats.FindRef(TEXT("maxHp")));
		Bytes = Save->SerializeLanContinuation();
		Recipient = !Bytes.IsEmpty() ? Guest : nullptr;
		return Recipient != nullptr;
	}
	return false;
}

void AWS2GameMode::TryShopSlap(AWS2PlayerPawn* Sender)
{
	if (!bShopOpen || bLevelUpShop || HasFinishedRun() || !IsValid(Sender) || Sender->bDown || !Arena)
	{
		return;
	}
	FPersonalShop* SenderShop = PersonalShops.Find(Sender);
	const double Now = GetWorld()->GetTimeSeconds();
	constexpr double CooldownSeconds = 0.82;
	if (!SenderShop || !SenderShop->bDone || Now - SenderShop->LastSlapAt < CooldownSeconds)
	{
		return;
	}

	const FVector2D From = Sender->GetArenaPos();
	double Closest = FMath::Square(145.0);
	AWS2PlayerController* Recipient = nullptr;
	AWS2PlayerPawn* TargetPawn = nullptr;
	for (auto& Entry : PersonalShops)
	{
		AWS2PlayerPawn* Pawn = Entry.Key;
		FPersonalShop& Shop = Entry.Value;
		if (Pawn == Sender || Shop.bDone || Now - Shop.LastSlapAt < CooldownSeconds || !IsValid(Pawn) || Pawn->bDown)
		{
			continue;
		}
		const FVector2D To = Pawn->GetArenaPos();
		const double Distance = FVector2D::DistSquared(From, To);
		WS2ProjectileCover::FHit Block;
		AWS2PlayerController* Controller = Cast<AWS2PlayerController>(Pawn->GetController());
		if (Controller && Distance < Closest && !WS2ProjectileCover::FirstContact(From, To, 0.0, Arena->Blocks, Block))
		{
			Recipient = Controller;
			TargetPawn = Pawn;
			Closest = Distance;
		}
	}
	if (Recipient)
	{
		SenderShop->LastSlapAt = Now;
		PersonalShops.FindChecked(Recipient->GetPawn<AWS2PlayerPawn>()).LastSlapAt = Now;
		Recipient->ClientPlayShopSlap();
		ShowCoopSignal(WS2CoopSignals::EKind::Slap, Sender,
			TargetPawn ? TargetPawn->GetHeroName() : FString(), ResolvePlayerSlot(TargetPawn));
	}
}

void AWS2GameMode::PersistProfile()
{
	if (!Profile)
	{
		return;
	}
#if WITH_DEV_AUTOMATION_TESTS
	if (bSkipProfileStorage)
	{
		return;
	}
#endif
	UGameplayStatics::SaveGameToSlot(Profile, TEXT("WS2Profile"), 0);
}

void AWS2GameMode::PersistFirstStepsProfile()
{
	PersistProfile();
}

void AWS2GameMode::RefreshFirstStepsState()
{
	State.bGuidedFirstStepsActive = IsGuidedFirstStepsActive();
	State.FirstStepsMask = Profile ? Profile->FirstStepsMask : 0;
	State.DiscoveredFusions = Profile ? Profile->DiscoveredFusions : TArray<FString>();
}

bool AWS2GameMode::IsGuidedFirstStepsActive() const
{
	if (bProofMode || !bRunStarted || HasFinishedRun() || !Profile)
	{
		return false;
	}
	return WS2FirstSteps::IsEligible(Profile->FirstStepsMask, Profile->bFirstStepsDone,
		Profile->Runs, Profile->BestWave, Profile->FirstStepsVersion);
}

bool AWS2GameMode::TryCompleteFirstStep(WS2FirstSteps::EStep Step, const AWS2PlayerPawn* Actor)
{
	if (!IsGuidedFirstStepsActive())
	{
		return false;
	}
	if (Actor && Actor != PlayerPawn)
	{
		return false;
	}
	const int32 Before = Profile->FirstStepsMask;
	if (WS2FirstSteps::CurrentStep(Before) != Step)
	{
		return false;
	}
	const int32 After = WS2FirstSteps::Advance(Before, Step);
	if (After == Before)
	{
		return false;
	}
	Profile->FirstStepsMask = After;
	Profile->FirstStepsVersion = 1;
	if (WS2FirstSteps::IsAllCompleted(After))
	{
		Profile->bFirstStepsDone = true;
	}
	PersistFirstStepsProfile();
	RefreshFirstStepsState();
	const FString Marker = FString::Printf(TEXT("FIRST STEPS step=%s mask=%d done=%d"),
		WS2FirstSteps::StepKey(Step), After, Profile->bFirstStepsDone ? 1 : 0);
	UE_LOG(LogWS2, Display, TEXT("%s"), *Marker);
	WS2PackageTrace::Write(Marker);
	if (Step == WS2FirstSteps::EStep::Move)
	{
		FirstStepsMoved = 0.f;
		bFirstStepsHasLastPos = false;
		FirstStepsMovePawn = nullptr;
	}
	return true;
}

void AWS2GameMode::SkipGuidedFirstSteps()
{
	if (!Profile || !IsGuidedFirstStepsActive())
	{
		return;
	}
	Profile->bFirstStepsDone = true;
	Profile->FirstStepsVersion = 1;
	PersistFirstStepsProfile();
	FirstStepsMoved = 0.f;
	bFirstStepsHasLastPos = false;
	FirstStepsMovePawn = nullptr;
	RefreshFirstStepsState();
	const FString Marker = FString::Printf(TEXT("FIRST STEPS skipped mask=%d"), Profile->FirstStepsMask);
	UE_LOG(LogWS2, Display, TEXT("%s"), *Marker);
	WS2PackageTrace::Write(Marker);
}

void AWS2GameMode::UpdateGuidedFirstSteps()
{
	if (!IsGuidedFirstStepsActive())
	{
		FirstStepsMoved = 0.f;
		bFirstStepsHasLastPos = false;
		FirstStepsMovePawn = nullptr;
		RefreshFirstStepsState();
		return;
	}
	if (WS2FirstSteps::CurrentStep(Profile->FirstStepsMask) != WS2FirstSteps::EStep::Move
		|| !IsValid(PlayerPawn) || PlayerPawn->bDown || bShopOpen)
	{
		bFirstStepsHasLastPos = false;
		RefreshFirstStepsState();
		return;
	}
	if (bFirstStepsHasLastPos && FirstStepsMovePawn.Get() == PlayerPawn)
	{
		const FVector Pos = PlayerPawn->GetActorLocation();
		const FVector Delta = Pos - FirstStepsLastPos;
		FirstStepsMoved += FVector2D(Delta.X, Delta.Y).Size();
		FirstStepsLastPos = Pos;
		if (FirstStepsMoved >= WS2FirstSteps::MoveDistanceThreshold)
		{
			FirstStepsMoved = 0.f;
			bFirstStepsHasLastPos = false;
			TryCompleteFirstStep(WS2FirstSteps::EStep::Move, PlayerPawn);
		}
	}
	else
	{
		FirstStepsMovePawn = PlayerPawn;
		FirstStepsLastPos = PlayerPawn->GetActorLocation();
		bFirstStepsHasLastPos = true;
	}
	RefreshFirstStepsState();
}

void AWS2GameMode::CollectMaterials(AWS2PlayerPawn* Collector, int32 Amount, TOptional<FVector> WorldOrigin)
{
	if (Amount <= 0 || HasFinishedRun())
	{
		return;
	}

	if (WaveEventMaterialMul > 1.f)
	{
		Amount = FMath::Max(Amount, FMath::RoundToInt(Amount * WaveEventMaterialMul));
	}
	if (ThreatTier > 0)
	{
		Amount = FMath::Max(Amount, FMath::RoundToInt(Amount * (1.f + 0.01f * WS2Mastery::ThreatModifiers(ThreatTier).MaterialBonusPercent)));
	}
	const int32 Before = State.Materials;
	AddMaterials(Amount);
	static const bool bTraceRewards = FParse::Param(FCommandLine::Get(), TEXT("ws2bossrewardtrace"));
	if (bTraceRewards)
	{
		WS2PackageTrace::Write(FString::Printf(
			TEXT("MATERIAL PICKUP amount=%d before=%d after=%d"), Amount, Before, State.Materials));
	}
	AWS2PlayerController* Controller = Collector ? Collector->GetController<AWS2PlayerController>() : nullptr;
	const int32 CollectorTotal = Controller ? Controller->RecordMaterialPickup(Amount, WorldOrigin) : 0;
	if (Collector && Collector == PlayerPawn)
	{
		TryCompleteFirstStep(WS2FirstSteps::EStep::Collect, Collector);
	}
	NotifyNetVerifyPickup(Collector, Amount, CollectorTotal);
}

void AWS2GameMode::OnWaveCleared(bool bBossDefeated)
{
	if (HasFinishedRun())
	{
		return;
	}
	if (BossWaveClearedSeen.Contains(State.Wave)) return;
	BossWaveClearedSeen.Add(State.Wave);
	State.WavesCleared = FMath::Max(State.WavesCleared, State.Wave);
	CaptureWaveCombatReport();
	State.Status = FString::Printf(TEXT("WELLE %d GESCHAFFT"), State.Wave);
	UE_LOG(LogWS2, Display, TEXT("WAVE %d clear: kills=%d level=%d mats=%d hp=%.0f"),
		State.Wave, State.Kills, State.Level, State.Materials, State.Hp);
	ExpireBounty(false);
	const FString ContractNotice = EvaluateWaveContractOnClear();

	if (bBossDefeated)
	{
		if (!ContractNotice.IsEmpty()) AddToast(ContractNotice, 2.6f);
		// Let the defeat impulse play before the shop or result covers the arena.
		const float Duration = WS2CameraImpact::Profile(EWS2CameraImpactKind::BossDown).Duration;
		// Deterministic proof runs must not let wall-clock jitter shift the shop
		// opening and with it the next wave's start time.
		BossWaveClearAt = (bCampaignProofDeterministic && GetWorld()
			? GetWorld()->GetTimeSeconds() : FPlatformTime::Seconds()) + Duration + 0.05;
		if (WS2CameraImpact::TraceEnabled())
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT BOSS CLEAR wave=%d"), State.Wave));
		}
		return;
	}
	CompleteWaveClear();
	if (!ContractNotice.IsEmpty() && State.Outcome == EWS2RunOutcome::InProgress && bShopOpen)
	{
		AddToast(ContractNotice, 2.8f);
	}
}

void AWS2GameMode::CompleteWaveClear()
{
	if (bShopOpen || HasFinishedRun()) return;
	if (bShopOpenedForWave && ShopForWave == State.Wave) return;
	bShopOpenedForWave = true; ShopForWave = State.Wave;

	const int32 MaxWave = Director ? Director->GetMaxWave() : UWS2WaveDirector::SliceWaves;
	if (RunMode != EWS2RunMode::Endless && State.Wave >= MaxWave)
	{
		OnSliceComplete();
		return;
	}

	// Harvest belongs to the player who earned it, including in LAN co-op.
	for (AWS2PlayerPawn* Pawn : PlayerPawns)
	{
		if (!IsValid(Pawn) || Pawn->Harvest < 1.f || !FMath::IsFinite(Pawn->Harvest)) continue;
		int32& Balance = MutableMaterialBalance(Pawn);
		const double Total = static_cast<double>(Balance) + FMath::FloorToDouble(Pawn->Harvest);
		Balance = static_cast<int32>(FMath::Min(Total, static_cast<double>(MAX_int32)));
	}
	SyncMaterialView();
	if (bCampaignProofFixedLoadout)
	{
		// Weapon trials use one authored loadout for all three waves. Skip both
		// the merchant and the level-up reward so no shop or stat roll leaks in.
		PendingLevelUps = 0;
		RewardQueue.Reset();
		StartManualWaveCountdown(false);
		return;
	}
	// The LAN proof targets the merchant and the clock. Late-join economy,
	// level-up shops and guest-ready semantics are out of scope here; both
	// processes must reach the same merchant shop deterministically.
	const bool bLanProof = IsLanIntermissionProof();
	if (bLanProof)
	{
		PendingLevelUps = 0;
		RewardQueue.Reset();
	}
	OpenShop(bLanProof ? false : PendingLevelUps > 0);
	if (bProofMode)
	{
		WaveClearTimer = bForceFullRun ? 0.4f : (AutoRequest > 0 ? 2.4f : 4.5f);
	}
}

void AWS2GameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	WS2PerfRecorder::FlushBlocking();
	WS2Diagnostics::MarkCleanExit();
	Super::EndPlay(EndPlayReason);
}

void AWS2GameMode::OnSliceComplete()
{
	FinishRun(HasStandingPlayers() ? EWS2RunOutcome::Victory : EWS2RunOutcome::Defeat);
}

void AWS2GameMode::LoadProfile()
{
	Profile = UGameplayStatics::DoesSaveGameExist(TEXT("WS2Profile"), 0)
		? Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("WS2Profile"), 0))
		: nullptr;
	if (!Profile)
	{
		if (UGameplayStatics::DoesSaveGameExist(TEXT("WS2Profile"), 0))
		{
			// The main slot exists but did not load: try the newest local backup.
			Profile = WS2ProfileBackup::LoadNewestBackup();
			if (Profile)
			{
				UE_LOG(LogWS2, Warning, TEXT("PROFILE main slot damaged; restored newest backup"));
			}
		}
	}
	if (!Profile)
	{
		Profile = Cast<UWS2SaveGame>(UGameplayStatics::CreateSaveGameObject(UWS2SaveGame::StaticClass()));
	}
	if (Profile && Profile->DailyBestScore <= 0 && Profile->DailyBestWave > 0)
	{
		// Old saves only kept wave and kills of the daily best; derive the score once.
		Profile->DailyBestScore = WS2RunModes::DailyScore(Profile->DailyBestWave, Profile->DailyBestKills);
	}
	if (Profile)
	{
		// Profiles from before the guided first minutes count as experienced.
		WS2FirstSteps::NormalizeLegacy(Profile->FirstStepsVersion, Profile->Runs, Profile->BestWave, Profile->bFirstStepsDone);
	}
	UE_LOG(LogWS2, Display, TEXT("PROFILE loaded: bestWave=%d bestKills=%d runs=%d totalKills=%d endlessBestWave=%d dailyDate=%s dailyBestWave=%d dailyBestScore=%d dailyBestKills=%d"),
		Profile ? Profile->BestWave : 0, Profile ? Profile->BestKills : 0,
		Profile ? Profile->Runs : 0, Profile ? Profile->TotalKills : 0,
		Profile ? Profile->BestEndlessWave : 0, Profile && !Profile->DailyDateKey.IsEmpty() ? *Profile->DailyDateKey : TEXT("-"),
		Profile ? Profile->DailyBestWave : 0, Profile ? Profile->DailyBestScore : 0, Profile ? Profile->DailyBestKills : 0);
}

void AWS2GameMode::CommitProfile()
{

	if (!Profile || bProfileCommitted || !IsFullRun())
	{
		return;
	}
	bProfileCommitted = true;
	const int32 BestWaveBefore = Profile->BestWave;
	const int32 BestBeforeForMode = RunMode == EWS2RunMode::Endless ? Profile->BestEndlessWave
		: (RunMode == EWS2RunMode::Daily ? Profile->DailyBestWave : Profile->BestWave);
	const int32 MedalBefore = ArenaId.IsEmpty() ? 0 : Profile->ArenaMedals.FindRef(ArenaId);
	++Profile->Runs;
	Profile->TotalKills += State.Kills;
	bool bNewBest = false;
	if (RunMode == EWS2RunMode::Endless)
	{
		bNewBest = WS2RunModes::UpdateBestResult(State.Wave, State.Kills, Profile->BestEndlessWave, Profile->BestEndlessKills).bImproved;
	}
	else if (RunMode == EWS2RunMode::Daily)
	{
		bNewBest = WS2RunModes::UpdateDailyBestResult(RunDateKey, State.Wave, State.Kills,
			Profile->DailyDateKey, Profile->DailyBestWave, Profile->DailyBestKills, Profile->DailyBestScore).bImproved;
	}
	else
	{
		bNewBest = WS2RunModes::UpdateBestResult(State.Wave, State.Kills, Profile->BestWave, Profile->BestKills).bImproved;
		if (bNewBest)
		{
			Profile->BestArena = ArenaId;
		}
		Profile->bArenaCleared |= State.Outcome == EWS2RunOutcome::Victory;
	}
	const bool bVictory = State.Outcome == EWS2RunOutcome::Victory;
	const int32 MasteryGain = WS2Mastery::XpGainForRun(State.Kills, bVictory, ThreatTier);
	int32& MasteryXp = Profile->HeroMasteryXp.FindOrAdd(State.HeroName);
	MasteryXp += MasteryGain;
	int32 MedalAfter = MedalBefore;
	if (RunMode == EWS2RunMode::Standard && bVictory && !ArenaId.IsEmpty())
	{
		int32& Medal = Profile->ArenaMedals.FindOrAdd(ArenaId);
		Medal = FMath::Max(Medal, WS2Mastery::MedalForClear(ThreatTier));
		MedalAfter = Medal;
	}
	Profile->SelectedThreatTier = FMath::Clamp(ThreatTier, 0, WS2Mastery::MaxThreatTier);
	State.RunBestWaveBefore = BestWaveBefore;
	State.bRunSummaryProfileApplied = true;
	State.RunSummaryXpGain = MasteryGain;
	State.bRunSummaryNewBest = bNewBest;
	// Only a new or upgraded medal belongs in the completion line; a lower
	// re-clear never claims the older higher medal as this run's reward.
	State.RunSummaryMedal = MedalAfter > MedalBefore ? MedalAfter : 0;
	const int32 BestAfterForMode = RunMode == EWS2RunMode::Endless ? Profile->BestEndlessWave
		: (RunMode == EWS2RunMode::Daily ? Profile->DailyBestWave : Profile->BestWave);
	RunReportData.ProfileLevelBefore = WS2ArenaProgression::ProfileLevel(BestBeforeForMode);
	RunReportData.ProfileLevelAfter = WS2ArenaProgression::ProfileLevel(BestAfterForMode);
	RunReportData.BestWaveBefore = BestBeforeForMode;
	RunReportData.BestWaveAfter = BestAfterForMode;
	RunReportData.MasteryXpGain = MasteryGain;
	RunReportData.bNewBest = bNewBest;
	RunReportData.Medal = State.RunSummaryMedal;
	RunReportData.bProfileApplied = true;
	RunReportData.UnlockedArenas.Reset();
	if (RunMode == EWS2RunMode::Standard && bNewBest)
	{
		TArray<const WS2::FArenaDef*> Before;
		TArray<const WS2::FArenaDef*> After;
		WS2ArenaProgression::CollectUnlockedArenas(WS2::FDatabase::Get(), BestBeforeForMode, Before);
		WS2ArenaProgression::CollectUnlockedArenas(WS2::FDatabase::Get(), BestAfterForMode, After);
		for (const WS2::FArenaDef* UnlockedArena : After)
		{
			if (!UnlockedArena || Before.Contains(UnlockedArena))
			{
				continue;
			}
			if (!RunReportData.UnlockedArenas.IsEmpty())
			{
				RunReportData.UnlockedArenas += TEXT(", ");
			}
			RunReportData.UnlockedArenas += UnlockedArena->Name;
		}
	}
	bool bBackedUp = false;
	FString BackupSlot;
#if WITH_DEV_AUTOMATION_TESTS
	if (!bSkipProfileStorage)
#endif
	{
		UGameplayStatics::SaveGameToSlot(Profile, TEXT("WS2Profile"), 0);
		bBackedUp = WS2ProfileBackup::SaveBackup(Profile, FDateTime::UtcNow(), &BackupSlot);
	}
	UE_LOG(LogWS2, Display, TEXT("PROFILE saved: mode=%d seed=%d bestWave=%d bestKills=%d runs=%d endlessBestWave=%d dailyDate=%s dailyBestWave=%d dailyBestScore=%d dailyBestKills=%d backup=%s threat=%d mastery=%s masteryXp=%d medals=%d"),
		static_cast<int32>(RunMode), RunSeed, Profile->BestWave, Profile->BestKills, Profile->Runs,
		Profile->BestEndlessWave, Profile->DailyDateKey.IsEmpty() ? TEXT("-") : *Profile->DailyDateKey, Profile->DailyBestWave,
		Profile->DailyBestScore, Profile->DailyBestKills,
		bBackedUp ? *BackupSlot : TEXT("failed"), ThreatTier, *State.HeroName, MasteryXp,
		WS2Mastery::TotalMedals(Profile->ArenaMedals));
}

void AWS2GameMode::ReloadProfileFromDisk()
{
	LoadProfile();
}

bool AWS2GameMode::CreateProfileBackupNow(FString& OutMessage)
{
	UWS2SaveGame* Stored = Profile;
	if (!Stored && UGameplayStatics::DoesSaveGameExist(TEXT("WS2Profile"), 0))
	{
		Stored = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("WS2Profile"), 0));
	}
	if (!Stored)
	{
		OutMessage = TEXT("Kein Spielstand vorhanden.");
		return false;
	}
	FString Slot;
	if (!WS2ProfileBackup::SaveBackup(Stored, FDateTime::UtcNow(), &Slot))
	{
		OutMessage = TEXT("Sicherung fehlgeschlagen.");
		return false;
	}
	OutMessage = FString::Printf(TEXT("Sicherung erstellt: %s"), *Slot);
	UE_LOG(LogWS2, Display, TEXT("PROFILE backup manual slot=%s"), *Slot);
	return true;
}

bool AWS2GameMode::ExportProfileBackup(FString& OutMessage)
{
	const bool bOk = WS2ProfileBackup::ExportStoredProfile(OutMessage);
	UE_LOG(LogWS2, Display, TEXT("PROFILE export ok=%d message=%s"), bOk ? 1 : 0, *OutMessage);
	return bOk;
}

bool AWS2GameMode::ImportProfileBackup(FString& OutMessage)
{
	const bool bOk = WS2ProfileBackup::ImportStoredProfile(OutMessage);
	if (bOk)
	{
		LoadProfile();
		const int32 ImportedThreat = Profile ? FMath::Clamp(Profile->SelectedThreatTier, 0, WS2Mastery::MaxThreatTier) : 0;
		if (GConfig)
		{
			GConfig->SetInt(TEXT("WS2.Game"), TEXT("ThreatTier"), ImportedThreat, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}
	UE_LOG(LogWS2, Display, TEXT("PROFILE import ok=%d message=%s"), bOk ? 1 : 0, *OutMessage);
	return bOk;
}



void AWS2GameMode::GetReportPawns(TArray<AWS2PlayerPawn*>& OutPawns) const
{
    OutPawns.Reset();
    for (AWS2PlayerPawn* Pawn : PlayerPawns)
    {
        if (IsValid(Pawn)) OutPawns.AddUnique(Pawn);
    }
    TArray<TPair<int32, AWS2PlayerPawn*>> Parked;
    for (const TPair<FString, FParkedLanPlayer>& Entry : ParkedLanReconnectPlayers)
    {
        if (AWS2PlayerPawn* Pawn = Entry.Value.Pawn.Get())
        {
            if (IsValid(Pawn)) Parked.Add(TPair<int32, AWS2PlayerPawn*>(Entry.Value.Slot, Pawn));
        }
    }
    Parked.Sort([](const TPair<int32, AWS2PlayerPawn*>& A, const TPair<int32, AWS2PlayerPawn*>& B) { return A.Key < B.Key; });
    for (const TPair<int32, AWS2PlayerPawn*>& Entry : Parked) { OutPawns.AddUnique(Entry.Value); }
}

void AWS2GameMode::CaptureWaveCombatReport()
{
	// Serverautoritativer Snapshot der eben beendeten Welle. Er schreibt nur
	// den replizierten Bericht und blockiert weder Shop noch Belohnungen.
	FWS2WaveCombatReport Report;
	Report.Wave = State.Wave;
	Report.RunSerial = RunSerial;
	Report.bValid = true;

	const int32 SourceCount = static_cast<int32>(EWS2IncomingDamage::Count);
	TArray<AWS2PlayerPawn*> ReportPawns;
	GetReportPawns(ReportPawns);
	for (int32 Index = 0; Index < ReportPawns.Num(); ++Index)
	{
		AWS2PlayerPawn* Pawn = ReportPawns[Index];
		if (!IsValid(Pawn))
		{
			continue;
		}
		AWS2PlayerState* PS = Pawn->GetController() ? Pawn->GetController()->GetPlayerState<AWS2PlayerState>() : nullptr;
		FWS2WavePlayerReport Row;
		Row.Slot = PS ? PS->Slot : Index;
		if (!PS || Row.Slot == INDEX_NONE)
		{
			for (const TPair<FString, FParkedLanPlayer>& SeatEntry : ParkedLanReconnectPlayers)
			{
				if (SeatEntry.Value.Pawn.Get() == Pawn) { Row.Slot = SeatEntry.Value.Slot; break; }
			}
		}
		Row.PlayerName = PS && !PS->GetPlayerName().IsEmpty()
			? PS->GetPlayerName()
			: FString::Printf(TEXT("Spieler %d"), Row.Slot + 1);
		Row.HeroName = PS && !PS->HeroName.IsEmpty() ? PS->HeroName : Pawn->GetHeroName();
		if (Row.HeroName.IsEmpty())
		{
			Row.HeroName = Pawn->SelectedHeroId;
		}
		if (Crowd)
		{
			Crowd->GetWaveReportStats(Pawn, Row.WeaponDamageDealt, Row.bWeaponDamageKnown, Row.Kills);
			Crowd->GetWaveWeaponDamageByWeapon(Pawn, Row.WeaponDamageByWeapon);
			Row.AbilityDamageDealt = Crowd->GetWaveAbilityDamage(Pawn, Row.bAbilityDamageKnown);
			Row.UnattributedDamageDealt = Crowd->GetWaveUnattributedDamageForPlayer(Pawn);
			Report.UnattributedDamageDealt = Crowd->GetWaveUnattributedDamage();
		}
		else
		{
			Row.bWeaponDamageKnown = false;
			Row.WeaponDamageDealt = 0.0;
			Row.Kills = 0;
		}
		Row.DamageTakenBySource.SetNum(SourceCount);
		double TotalTaken = 0.0;
		for (int32 KindIndex = 0; KindIndex < SourceCount; ++KindIndex)
		{
			const double Taken = Pawn->GetWaveDamageTakenByKind(static_cast<EWS2IncomingDamage>(KindIndex));
			Row.DamageTakenBySource[KindIndex] = Taken;
			TotalTaken += Taken;
		}
		Row.DamageTakenTotal = TotalTaken;
		Report.Players.Add(Row);
	}

	State.CombatReport = Report;
	if (NetState)
	{
		NetState->WaveCombatReport = Report;
	}
	if (HudState.IsValid())
	{
		HudState->CombatReport = Report;
	}
	UE_LOG(LogWS2, Display, TEXT("WAVE REPORT wave=%d players=%d"),
		Report.Wave, Report.Players.Num());
	WS2PackageTrace::Write(FString::Printf(TEXT("WAVE REPORT wave=%d players=%d text=%s"),
		Report.Wave, Report.Players.Num(),
		*WS2::CombatReport::FormatReportGerman(Report)));
}

void AWS2GameMode::OnWaveStarted(int32 Wave, float Duration)
{
	if (Wave == 2 && ShopIntermissionProofOpenedAt >= 0.0)
	{
		++ShopIntermissionProofWaveTwoStarts;
	}
	State.Wave = Wave;
	if (Crowd)
	{
		Crowd->BeginWaveReportStats();
	}
	TArray<AWS2PlayerPawn*> ReportPawns;
	GetReportPawns(ReportPawns);
	for (AWS2PlayerPawn* Pawn : ReportPawns)
	{
		if (Pawn) Pawn->ResetWaveDamageTaken();
	}
	State.WaveDuration = Duration;
	State.WaveTimeLeft = Duration;
	bContractTookDamage = false;
	bContractBonusPaid = false;
	State.ActiveWaveContract = (Wave == ContractChoiceWave && WS2StageOne::IsValidContractChoice(State.SelectedWaveContract))
		? State.SelectedWaveContract : 0;
	State.SelectedWaveContract = 0;
	ContractChoiceWave = 0;
	State.bWavePreviewValid = false;
	State.Wave = Wave;
	ExpireBounty(false);
	State.WaveTimeLeft = Duration;
	State.Status = FString::Printf(TEXT("WELLE %d"), Wave);
	{
		const WS2ArenaEvents::EWaveEvent WaveEvent = Director ? Director->GetActiveWaveEvent() : WS2ArenaEvents::EWaveEvent::None;
		const WS2ArenaEvents::FEventModifiers EventMods = WS2ArenaEvents::EventModifiers(WaveEvent);
		WaveEventXpMul = EventMods.XpMul;
		WaveEventMaterialMul = EventMods.MaterialMul;
		if (WaveEvent != WS2ArenaEvents::EWaveEvent::None)
		{
			State.Status = FString::Printf(TEXT("WELLE %d · %s"), Wave, WS2ArenaEvents::EventName(WaveEvent));
			AddToast(WS2ArenaEvents::EventSummary(WaveEvent), 4.f);
		}
	}
	if (bBrandmauer)
	{
		const TCHAR* Briefing = WS2Brandmauer::BriefingForWave(Wave);
		if (*Briefing)
		{
			AddToast(Briefing, 4.f);
		}
	}
	UE_LOG(LogWS2, Display, TEXT("WAVE %d start: %.0fs duration"), Wave, Duration);
	if (NetState)
	{
		NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::Wave), FVector::ZeroVector);
	}
}

void AWS2GameMode::AddToast(const FString& Text, float Seconds)
{
	State.Toast = Text;
	State.ToastTime = FMath::Max(0.4f, Seconds);
}

void AWS2GameMode::ShowUpgradeBanner(const FString& Text, const FString& Subline, const FLinearColor& Color,
	int32 Pips, float Seconds)
{
	State.UpgradeBannerText = Text;
	State.UpgradeBannerSubline = Subline;
	State.UpgradeBannerColor = Color;
	State.UpgradeBannerPips = Pips;
	State.UpgradeBannerDuration = FMath::Max(0.4f, Seconds);
	State.UpgradeBannerTime = State.UpgradeBannerDuration;
}

int32 AWS2GameMode::ResolvePlayerSlot(const AWS2PlayerPawn* Pawn) const
{
	if (!IsValid(Pawn))
	{
		return INDEX_NONE;
	}
	if (const AController* Controller = Pawn->GetController())
	{
		if (const AWS2PlayerState* PS = Controller->GetPlayerState<AWS2PlayerState>())
		{
			return PS->Slot;
		}
	}
	const int32 Index = PlayerPawns.IndexOfByKey(Pawn);
	return Index != INDEX_NONE ? Index : 0;
}

void AWS2GameMode::ShowCoopSignal(WS2CoopSignals::EKind Kind, const AWS2PlayerPawn* Pawn, const FString& Detail,
	int32 TargetSlot)
{
	if (!WS2CoopSignals::IsValidKind(Kind) || !IsValid(Pawn))
	{
		return;
	}
	const WS2CoopSignals::FStyle& SignalStyle = WS2CoopSignals::Style(Kind);
	const int32 Slot = ResolvePlayerSlot(Pawn);
	State.CoopSignalKind = static_cast<int32>(Kind);
	State.CoopSignalSlot = Slot;
	State.CoopSignalSubject = Pawn->GetHeroName();
	State.CoopSignalDetail = Detail;
	State.CoopSignalDuration = SignalStyle.Duration;
	State.CoopSignalTime = SignalStyle.Duration;
	const FVector Origin = Pawn->GetActorLocation();
	WS2PackageTrace::Write(FString::Printf(TEXT("COOP SIGNAL kind=%s slot=%d target=%d hero=%s detail=%s"),
		SignalStyle.Id, Slot, TargetSlot, *State.CoopSignalSubject, *Detail));
	if (Crowd)
	{
		Crowd->EmitCoopSignalCue(Kind, Slot, Origin);
	}
	if (NetState)
	{
		NetState->MulticastCoopSignal(static_cast<uint8>(Kind), Slot, TargetSlot, Origin);
	}
}

void AWS2GameMode::WriteVictoryReport()
{
	if (State.Outcome != EWS2RunOutcome::Victory || bVictoryReportWritten)
	{
		return;
	}
	bVictoryReportWritten = true;
	UE_LOG(LogWS2, Display, TEXT("SLICE RUN END: waves=%d kills=%d fires=%d hits=%d peak=%d avg=%.1ffps min=%.1ffps"),
		State.Wave, State.Kills, Crowd ? Crowd->GetProjectileFires() : 0,
		Crowd ? Crowd->GetProjectileHits() : 0, State.PeakEnemies, State.AvgFps, State.MinFps);
	WriteSliceResult();
	WriteArenaResult();
}

void AWS2GameMode::WriteSliceResult()
{
	const FString Dir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2"));
	IFileManager::Get().MakeDirectory(*Dir, true);

	const FString Json = FString::Printf(
		TEXT("{\n  \"arena\": \"%s\",\n  \"wavesCompleted\": %d,\n  \"sliceComplete\": %s,\n  \"kills\": %d,\n  \"projectilesFired\": %d,\n  \"projectileHits\": %d,\n  \"peakEnemies\": %d,\n  \"avgFps\": %.2f,\n  \"minFps\": %.2f,\n  \"overlapPairs\": %d,\n  \"worstOverlap\": %.2f,\n  \"camera\": { \"dollyBands\": %d, \"bossFrames\": %d, \"shakes\": %d, \"punches\": %d, \"hitStops\": %d },\n  \"shopPicks\": \"%s\",\n  \"rerolls\": %d,\n  \"itemsApplied\": %d,\n  \"weaponTiersFired\": %d,\n  \"shopPool\": { \"weapons\": %d, \"tiers\": %d, \"items\": %d, \"stats\": %d },\n  \"cpu\": \"%s\",\n  \"gpu\": \"%s\"\n}\n"),
		*EscapeJson(ArenaId), State.Wave, State.Outcome == EWS2RunOutcome::Victory ? TEXT("true") : TEXT("false"), State.Kills,
		Crowd ? Crowd->GetProjectileFires() : 0, Crowd ? Crowd->GetProjectileHits() : 0,
		State.PeakEnemies, State.AvgFps, State.MinFps,
		Crowd ? Crowd->GetOverlapPairs() : 0, Crowd ? Crowd->GetWorstOverlap() : 0.f,
		Camera ? Camera->GetDollyBands() : 0, Camera ? Camera->GetBossFrames() : 0,
		Camera ? Camera->GetShakeCount() : 0, Camera ? Camera->GetPunchCount() : 0, HitStopCount,
		*EscapeJson(ShopPicks), RerollCount, ItemsApplied, WeaponTiersFired,
		ShopPoolWeapons, ShopPoolTiers, ShopPoolItems, ShopPoolStats,
		*FPlatformMisc::GetCPUBrand(), *FPlatformMisc::GetPrimaryGPUBrand());

	FFileHelper::SaveStringToFile(Json, *FPaths::Combine(Dir, TEXT("slice_result.json")));
	UE_LOG(LogWS2, Display, TEXT("Slice result written to Saved/WS2/slice_result.json"));
}

FString AWS2GameMode::BuildFrameStatsJson(float& OutP99Fps, float& OutWorstWindowFps,
	float& OutStartupMaxMs, float& OutSustainedMaxMs, bool& bOutPass) const
{
	constexpr float WarmupSeconds = 2.f;
	constexpr float BudgetMs = 1000.f / 60.f;

	TArray<float> SustainedMs;
	TArray<FFrameSample> Startup;
	SustainedMs.Reserve(FrameSamples.Num());
	for (const FFrameSample& Sample : FrameSamples)
	{
		if (Sample.Time < WarmupSeconds)
		{
			Startup.Add(Sample);
		}
		else
		{
			SustainedMs.Add(Sample.Ms);
		}
	}

	auto Percentile = [](const TArray<float>& Sorted, float Fraction)
	{
		if (Sorted.Num() == 0)
		{
			return 0.f;
		}
		const int32 Index = FMath::Clamp(FMath::FloorToInt(Fraction * Sorted.Num()), 0, Sorted.Num() - 1);
		return Sorted[Index];
	};

	TArray<float> SortedSustained = SustainedMs;
	SortedSustained.Sort();
	float SustainedSum = 0.f;
	int32 OverBudget = 0;
	for (const float Ms : SustainedMs)
	{
		SustainedSum += Ms;
		if (Ms > BudgetMs) ++OverBudget;
	}
	const float AvgFps = SustainedSum > 0.f ? SustainedMs.Num() * 1000.f / SustainedSum : 0.f;
	const float P50 = Percentile(SortedSustained, 0.50f);
	const float P95 = Percentile(SortedSustained, 0.95f);
	const float P99 = Percentile(SortedSustained, 0.99f);
	const float P999 = Percentile(SortedSustained, 0.999f);
	const float SustainedMax = SortedSustained.Num() > 0 ? SortedSustained.Last() : 0.f;
	OutP99Fps = P99 > 0.f ? 1000.f / P99 : 0.f;
	OutSustainedMaxMs = SustainedMax;

	// One-second windows make a sustained drop visible, while a single compile or
	// allocation hitch only moves the p99 and is listed by name below.
	float WorstWindowFps = 0.f;
	float WorstWindowStart = 0.f;
	int32 Windows = 0;
	int32 WindowsBelow60 = 0;
	for (int32 i = 0; i < FrameSamples.Num(); ++i)
	{
		if (FrameSamples[i].Time < WarmupSeconds)
		{
			continue;
		}
		const float Start = FrameSamples[i].Time;
		int32 End = i;
		while (End < FrameSamples.Num() && FrameSamples[End].Time < Start + 1.f)
		{
			++End;
		}
		const int32 Count = End - i;
		const float Span = FrameSamples[End - 1].Time - Start;
		if (Count < 2 || Span < 0.9f)
		{
			// Do not turn the short tail after the last wave into a fake 2 fps window.
			continue;
		}
		const float Fps = static_cast<float>(Count) / Span;
		++Windows;
		if (WorstWindowFps <= 0.f || Fps < WorstWindowFps)
		{
			WorstWindowFps = Fps;
			WorstWindowStart = Start;
		}
		if (Fps < 60.f) ++WindowsBelow60;
	}
	OutWorstWindowFps = WorstWindowFps;

	float StartupMax = 0.f;
	for (const FFrameSample& Sample : Startup)
	{
		StartupMax = FMath::Max(StartupMax, Sample.Ms);
	}
	OutStartupMaxMs = StartupMax;

	TArray<FFrameSample> Hitches = FrameSamples;
	Hitches.Sort([](const FFrameSample& A, const FFrameSample& B) { return A.Ms > B.Ms; });

	FString StartupHitchRows;
	int32 StartupHitchCount = 0;
	for (const FFrameSample& Sample : Hitches)
	{
		if (Sample.Time >= WarmupSeconds)
		{
			continue;
		}
		if (StartupHitchCount > 0) StartupHitchRows += TEXT(",\n");
		StartupHitchRows += FString::Printf(
			TEXT("    { \"t\": %.3f, \"ms\": %.2f, \"fps\": %.1f, \"tag\": \"%s\" }"),
			Sample.Time, Sample.Ms, Sample.Ms > 0.f ? 1000.f / Sample.Ms : 0.f, *EscapeJson(Sample.Tag));
		if (++StartupHitchCount >= 6) break;
	}

	FString HitchRows;
	int32 HitchCount = 0;
	for (const FFrameSample& Sample : Hitches)
	{
		if (Sample.Ms <= BudgetMs) break;
		if (HitchCount > 0) HitchRows += TEXT(",\n");
		HitchRows += FString::Printf(
			TEXT("    { \"t\": %.3f, \"ms\": %.2f, \"fps\": %.1f, \"startup\": %s, \"tag\": \"%s\" }"),
			Sample.Time, Sample.Ms, Sample.Ms > 0.f ? 1000.f / Sample.Ms : 0.f,
			Sample.Time < WarmupSeconds ? TEXT("true") : TEXT("false"), *EscapeJson(Sample.Tag));
		if (++HitchCount >= 12) break;
	}

	// Coarse histogram: a wide tail with a tiny frame count is a hitch, not a
	// sustained frame-rate problem.
	const float Buckets[] = { 16.667f, 20.f, 25.f, 33.333f, 50.f, 100.f };
	int32 Histogram[7] = { 0, 0, 0, 0, 0, 0, 0 };
	for (const FFrameSample& Sample : FrameSamples)
	{
		int32 Bucket = 0;
		while (Bucket < 6 && Sample.Ms > Buckets[Bucket]) ++Bucket;
		++Histogram[Bucket];
	}

	bOutPass = SustainedMs.Num() > 0 && OutP99Fps >= 60.f && WorstWindowFps >= 60.f;
	return FString::Printf(
		TEXT("{\n    \"samples\": %d,\n    \"warmupSeconds\": %.1f,\n    \"budgetFps\": 60,\n    \"budgetMs\": %.3f,\n    \"startup\": { \"samples\": %d, \"maxMs\": %.2f },\n    \"sustained\": { \"samples\": %d, \"avgFps\": %.2f, \"p50Fps\": %.2f, \"p95Fps\": %.2f, \"p99Fps\": %.2f, \"p99_9Fps\": %.2f, \"maxMs\": %.2f, \"overBudgetFrames\": %d, \"overBudgetPct\": %.3f, \"windows1s\": %d, \"worstWindowFps\": %.2f, \"worstWindowStart\": %.2f, \"windowsBelow60\": %d, \"passes\": %s },\n    \"histogramMs\": [%d, %d, %d, %d, %d, %d, %d],\n    \"startupHitches\": [\n%s\n    ],\n    \"topHitches\": [\n%s\n    ]\n  }"),
		FrameSamples.Num(), WarmupSeconds, BudgetMs, Startup.Num(), StartupMax,
		SustainedMs.Num(), AvgFps, P50 > 0.f ? 1000.f / P50 : 0.f, P95 > 0.f ? 1000.f / P95 : 0.f,
		OutP99Fps, P999 > 0.f ? 1000.f / P999 : 0.f, SustainedMax, OverBudget,
		SustainedMs.Num() > 0 ? 100.f * OverBudget / SustainedMs.Num() : 0.f, Windows, WorstWindowFps,
		WorstWindowStart, WindowsBelow60, bOutPass ? TEXT("true") : TEXT("false"),
		Histogram[0], Histogram[1], Histogram[2], Histogram[3], Histogram[4], Histogram[5], Histogram[6],
		StartupHitchRows.IsEmpty() ? TEXT("") : *StartupHitchRows,
		HitchRows.IsEmpty() ? TEXT("") : *HitchRows);
}

FString AWS2GameMode::BuildLevelUpsJson() const
{
	FString Rows;
	for (int32 i = 0; i < ShopEvents.Num(); ++i)
	{
		const FShopEvent& Event = ShopEvents[i];
		Rows += FString::Printf(
			TEXT("    { \"wave\": %d, \"level\": %d, \"levelUp\": %s, \"offers\": [%s], \"pick\": \"%s\" }%s\n"),
			Event.Wave, Event.Level, Event.bLevelUp ? TEXT("true") : TEXT("false"),
			*Event.OffersJson, *EscapeJson(Event.Pick), (i + 1 < ShopEvents.Num()) ? TEXT(",") : TEXT(""));
	}
	return FString::Printf(
		TEXT("{ \"count\": %d, \"finalLevel\": %d, \"levelUpShops\": %d, \"shopOpens\": %d, \"pendingAtEnd\": %d, \"events\": [\n%s    ] }"),
		LevelUpCount, State.Level, LevelUpShops, ShopEvents.Num(), PendingLevelUps, *Rows);
}

FString AWS2GameMode::BuildShopPoolProofJson() const
{
	const WS2::FDatabase& Db = WS2::FDatabase::Get();

	// Catalog counts come from the data, never from a fixed expectation.
	// General offers: empty Bias.HeroId (no hero weapons).
	// Hero offers: one sweep per distinct RequiredHero in the data.
	TArray<FString> HeroIds;
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		if (!Weapon.RequiredHero.IsEmpty() && !HeroIds.Contains(Weapon.RequiredHero))
		{
			HeroIds.Add(Weapon.RequiredHero);
		}
	}
	TArray<FString> SweepHeroIds = HeroIds;
	SweepHeroIds.Insert(FString(), 0);

	TSet<FString> ReachWeapons;
	TSet<FString> ReachTiers;
	TSet<FString> ReachItems;
	TSet<FString> ReachElements;
	TSet<FString> ReachGeneralWeapons;
	TSet<FString> ReachGeneralTiers;
	TMap<FString, TSet<FString>> ReachHeroWeapons;
	TMap<FString, TSet<FString>> ReachHeroTiers;
	for (const FString& HeroId : SweepHeroIds)
	{
		WS2MerchantDraw::FOfferBias Bias;
		Bias.HeroId = HeroId;
		TSet<FString>& HeroWeapons = ReachHeroWeapons.FindOrAdd(HeroId);
		TSet<FString>& HeroTiers = ReachHeroTiers.FindOrAdd(HeroId);
		for (uint32 Sample = 1; Sample <= 64; ++Sample)
		{
			const FGuid RunId(Sample, 0x9E3779B9u, 0x85EBCA6Bu, Sample ^ 0xC2B2AE35u);
			for (int32 Wave = 1; Wave <= 20; ++Wave)
			{
				for (int32 Reroll = 0; Reroll < 4; ++Reroll)
				{
					const TArray<FWS2ShopOffer> Offers = WS2MerchantDraw::Draw(Db, RunId, Wave, 0, Reroll, nullptr,
						[](const WS2::FWeaponDef&, int32) { return true; }, [](const WS2::FWeaponDef&) { return INDEX_NONE; }, Bias);
					for (const FWS2ShopOffer& Offer : Offers)
					{
						if (Offer.Kind == TEXT("item"))
						{
							if (HeroId.IsEmpty()) ReachItems.Add(Offer.Id);
						}
						else if (const WS2::FWeaponDef* Weapon = Db.FindWeapon(Offer.Id))
						{
							const FString TierKey = FString::Printf(TEXT("%s@T%d"), *Offer.Id, Offer.Tier + 1);
							ReachWeapons.Add(Offer.Id);
							ReachTiers.Add(TierKey);
							HeroWeapons.Add(Offer.Id);
							HeroTiers.Add(TierKey);
							if (HeroId.IsEmpty())
							{
								ReachGeneralWeapons.Add(Offer.Id);
								ReachGeneralTiers.Add(TierKey);
							}
							if (!Weapon->Tiers[Offer.Tier].Element.IsEmpty())
							{
								ReachElements.Add(Weapon->Tiers[Offer.Tier].Element);
							}
						}
					}
				}
			}
		}
	}
	// Level offers: sweep many seeds; only stats with an offer can appear.
	TSet<FString> ReachStats;
	for (int32 Level = 1; Level <= 256; ++Level)
	{
		for (const FWS2ShopOffer& Offer : DrawLevelRewardOffers(Db, 1, 31 + Level * 7 + 53, nullptr))
		{
			ReachStats.Add(Offer.Id);
		}
	}

	int32 CatalogWeapons = 0;
	int32 CatalogTiers = 0;
	int32 CatalogGeneralWeapons = 0;
	int32 CatalogGeneralTiers = 0;
	TMap<FString, int32> CatalogHeroWeapons;
	TMap<FString, int32> CatalogHeroTiers;
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		++CatalogWeapons;
		CatalogTiers += Weapon.Tiers.Num();
		if (Weapon.RequiredHero.IsEmpty())
		{
			++CatalogGeneralWeapons;
			CatalogGeneralTiers += Weapon.Tiers.Num();
		}
		else
		{
			CatalogHeroWeapons.Add(Weapon.RequiredHero, CatalogHeroWeapons.FindRef(Weapon.RequiredHero) + 1);
			CatalogHeroTiers.Add(Weapon.RequiredHero, CatalogHeroTiers.FindRef(Weapon.RequiredHero) + Weapon.Tiers.Num());
		}
	}
	int32 CatalogOfferableStats = 0;
	for (const WS2::FStatDef& Stat : Db.Stats)
	{
		if (Stat.OfferAmount > 0.f && !Stat.OfferEffect.IsEmpty()) ++CatalogOfferableStats;
	}

	const bool bGeneralOk = ReachGeneralWeapons.Num() == CatalogGeneralWeapons
		&& ReachGeneralTiers.Num() == CatalogGeneralTiers;
	bool bHeroOk = true;
	FString HeroDetail;
	for (const FString& HeroId : HeroIds)
	{
		// Reachable for this hero = general pool + this hero's own weapons.
		const int32 ExpectWeapons = CatalogGeneralWeapons + CatalogHeroWeapons.FindRef(HeroId);
		const int32 ExpectTiers = CatalogGeneralTiers + CatalogHeroTiers.FindRef(HeroId);
		const int32 GotWeapons = ReachHeroWeapons.FindRef(HeroId).Num();
		const int32 GotTiers = ReachHeroTiers.FindRef(HeroId).Num();
		const bool bOk = GotWeapons == ExpectWeapons && GotTiers == ExpectTiers;
		bHeroOk = bHeroOk && bOk;
		HeroDetail += FString::Printf(TEXT("%s%s:%d/%d,%d/%d"), HeroDetail.IsEmpty() ? TEXT("") : TEXT(";"),
			*HeroId, GotWeapons, ExpectWeapons, GotTiers, ExpectTiers);
	}
	const bool bCatalogOk = CatalogWeapons == Db.Weapons.Num() && CatalogTiers == Db.NumWeaponTiers()
		&& Db.Items.Num() > 0 && Db.Stats.Num() > 0 && Db.Elements.Num() > 0;
	const bool bStatsOk = ReachStats.Num() == CatalogOfferableStats
		&& ReachItems.Num() == Db.Items.Num() && ReachElements.Num() == Db.Elements.Num();
	const bool bComplete = bCatalogOk && bGeneralOk && bHeroOk && bStatsOk;

	FString HeroJson;
	for (int32 Index = 0; Index < HeroIds.Num(); ++Index)
	{
		const FString& HeroId = HeroIds[Index];
		HeroJson += FString::Printf(TEXT("%s    \"%s\": { \"weapons\": %d, \"catalog\": %d, \"tiers\": %d, \"catalogTiers\": %d }"),
			Index > 0 ? TEXT(",\n") : TEXT(""), *EscapeJson(HeroId),
			ReachHeroWeapons.FindRef(HeroId).Num(), CatalogGeneralWeapons + CatalogHeroWeapons.FindRef(HeroId),
			ReachHeroTiers.FindRef(HeroId).Num(), CatalogGeneralTiers + CatalogHeroTiers.FindRef(HeroId));
	}

	return FString::Printf(
		TEXT("{ \"weapons\": %d, \"tiers\": %d, \"items\": %d, \"stats\": %d, \"elements\": %d,\n")
		TEXT("  \"catalog\": { \"weapons\": %d, \"tiers\": %d, \"generalWeapons\": %d, \"generalTiers\": %d, \"offerableStats\": %d, \"items\": %d, \"statsTotal\": %d, \"elements\": %d },\n")
		TEXT("  \"complete\": %s,\n")
		TEXT("  \"offerable\": { \"weapons\": %d, \"tiers\": %d, \"items\": %d, \"stats\": %d, \"elements\": %d },\n")
		TEXT("  \"offerableGeneral\": { \"weapons\": %d, \"tiers\": %d, \"catalogWeapons\": %d, \"catalogTiers\": %d, \"pass\": %s },\n")
		TEXT("  \"offerableByHero\": {\n%s\n  },\n")
		TEXT("  \"offerableHeroDetail\": \"%s\",\n")
		TEXT("  \"offerableMethod\": \"Data-derived: 64 run IDs, waves 1-20, rerolls 0-3, empty hero (general) plus one sweep per requiredHero; level offers over 256 seeds; only stats with offerAmount/offerEffect count as offerable\",\n")
		TEXT("  \"fullPoolOfferable\": %s,\n")
		TEXT("  \"offeredInRun\": { \"weapons\": %d, \"tiers\": %d, \"items\": %d, \"stats\": %d, \"elements\": %d } }"),
		Db.Weapons.Num(), Db.NumWeaponTiers(), Db.Items.Num(), Db.Stats.Num(), Db.Elements.Num(),
		CatalogWeapons, CatalogTiers, CatalogGeneralWeapons, CatalogGeneralTiers, CatalogOfferableStats,
		Db.Items.Num(), Db.Stats.Num(), Db.Elements.Num(),
		bComplete ? TEXT("true") : TEXT("false"),
		ReachWeapons.Num(), ReachTiers.Num(), ReachItems.Num(), ReachStats.Num(), ReachElements.Num(),
		ReachGeneralWeapons.Num(), ReachGeneralTiers.Num(), CatalogGeneralWeapons, CatalogGeneralTiers,
		bGeneralOk ? TEXT("true") : TEXT("false"),
		*HeroJson, *EscapeJson(HeroDetail),
		bComplete ? TEXT("true") : TEXT("false"),
		OfferedWeaponIds.Num(), OfferedTiers.Num(), OfferedItemIds.Num(), OfferedStatIds.Num(), OfferedElements.Num());
}

void AWS2GameMode::WriteArenaResult()
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	const FString Dir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2"));
	IFileManager::Get().MakeDirectory(*Dir, true);

	FString SpawnRows;
	FString KillRows;
	int32 SpawnTypes = 0;
	int32 KillTypes = 0;
	int32 SpawnTotal = 0;
	int32 KillTotal = 0;
	if (Crowd)
	{
		const TArray<int32>& Spawns = Crowd->GetEnemySpawnCounts();
		const TArray<int32>& Kills = Crowd->GetEnemyKillCounts();
		for (int32 i = 0; i < Db.Enemies.Num(); ++i)
		{
			const int32 Spawned = Spawns.IsValidIndex(i) ? Spawns[i] : 0;
			const int32 Killed = Kills.IsValidIndex(i) ? Kills[i] : 0;
			SpawnTotal += Spawned;
			KillTotal += Killed;
			if (Spawned > 0) ++SpawnTypes;
			if (Killed > 0) ++KillTypes;
			const FString Comma = (i == Db.Enemies.Num() - 1) ? TEXT("") : TEXT(",");
			SpawnRows += FString::Printf(TEXT("    { \"id\": \"%s\", \"spawn\": %d, \"kill\": %d }%s\n"),
				*EscapeJson(Db.Enemies[i].Id), Spawned, Killed, *Comma);
			KillRows += FString::Printf(TEXT("    \"%s\": %d%s\n"), *EscapeJson(Db.Enemies[i].Id), Killed, *Comma);
		}
	}

	FString BossRows;
	int32 BossCount = 0;
	int32 PhasesReached = 0;
	if (Crowd)
	{
		const TArray<AWS2Crowd::FBossRuntime>& Runtimes = Crowd->GetBossRuntimes();
		for (int32 i = 0; i < Runtimes.Num(); ++i)
		{
			const AWS2Crowd::FBossRuntime& Runtime = Runtimes[i];
			const WS2::FBossDef* Boss = Db.Bosses.IsValidIndex(Runtime.BossDefIndex) ? &Db.Bosses[Runtime.BossDefIndex] : nullptr;
			++BossCount;
			PhasesReached += Runtime.PhaseReached.Num();
			FString PhaseList;
			for (int32 p = 0; p < Runtime.PhaseReached.Num(); ++p)
			{
				PhaseList += FString::Printf(TEXT("%d%s"), Runtime.PhaseReached[p],
					p + 1 < Runtime.PhaseReached.Num() ? TEXT(",") : TEXT(""));
			}
			FString PatternList;
			for (int32 p = 0; p < Runtime.PhasePatterns.Num(); ++p)
			{
				PatternList += Runtime.PhasePatterns[p];
				if (p + 1 < Runtime.PhasePatterns.Num()) PatternList += TEXT(",");
			}
			FString AbilityList;
			for (int32 p = 0; p < Runtime.PhaseAbilities.Num(); ++p)
			{
				AbilityList += WS2BossAbilities::Key(Runtime.PhaseAbilities[p]);
				if (p + 1 < Runtime.PhaseAbilities.Num()) AbilityList += TEXT(",");
			}
			BossRows += FString::Printf(
				TEXT("    { \"id\": \"%s\", \"name\": \"%s\", \"defeated\": %s, \"phase\": %d, \"phases\": [%s], \"patterns\": \"%s\", \"abilities\": \"%s\", \"attacks\": %d, \"abilityCasts\": %d, \"hp\": %.1f, \"maxHp\": %.1f }%s\n"),
				Boss ? *EscapeJson(Boss->Id) : TEXT("unknown"),
				Boss ? *EscapeJson(Boss->Name) : TEXT("unknown"),
				Runtime.bDefeated ? TEXT("true") : TEXT("false"), Runtime.Phase,
				*PhaseList, *EscapeJson(PatternList), *EscapeJson(AbilityList), Runtime.Attacks,
				Runtime.AbilityCasts, Runtime.Hp, Runtime.MaxHp,
				(i == Runtimes.Num() - 1) ? TEXT("") : TEXT(","));
		}
	}

	FString ArenaMods = State.ArenaMods;
	float P99Fps = 0.f, WorstWindowFps = 0.f, StartupMaxMs = 0.f, SustainedMaxMs = 0.f;
	bool bFrameBudgetPass = false;
	const FString FrameStats = BuildFrameStatsJson(P99Fps, WorstWindowFps, StartupMaxMs, SustainedMaxMs, bFrameBudgetPass);
	const FString LevelUpsJson = BuildLevelUpsJson();
	const FString ShopPoolJson = BuildShopPoolProofJson();
	const FString Json = FString::Printf(
		TEXT("{\n  \"arena\": \"%s\",\n  \"arenaName\": \"%s\",\n  \"kit\": \"%s\",\n  \"mods\": \"%s\",\n  \"complete\": %s,\n  \"waves\": %d,\n  \"maxWaves\": %d,\n  \"kills\": %d,\n  \"killsTotal\": %d,\n  \"spawnsTotal\": %d,\n  \"spawnTypes\": %d,\n  \"killTypes\": %d,\n  \"enemySpawns\": [\n%s  ],\n  \"enemyKills\": {\n%s  },\n  \"bosses\": [\n%s  ],\n  \"bossCount\": %d,\n  \"bossPhaseEntries\": %d,\n  \"weaponTiersFired\": %d,\n  \"itemsApplied\": %d,\n  \"rerolls\": %d,\n  \"shopPicks\": \"%s\",\n  \"overlapPairs\": %d,\n  \"worstOverlap\": %.2f,\n  		\"peakEnemies\": %d,\n  \"avgFps\": %.2f,\n  \"minFps\": %.2f,\n  \"p99Fps\": %.2f,\n  \"worstWindowFps\": %.2f,\n  \"startupMaxFrameMs\": %.2f,\n  \"sustainedMaxFrameMs\": %.2f,\n  \"frameBudgetPass\": %s,\n  \"frameStats\": %s,\n  \"levelUps\": %s,\n  \"shopPool\": %s,\n  \"screenshot\": \"%s\",\n  \"cpu\": \"%s\",\n  \"gpu\": \"%s\"\n}\n"),
		*EscapeJson(ArenaId), *EscapeJson(State.ArenaName), Arena ? *EscapeJson(Arena->GetKitName()) : TEXT("-"),
		*EscapeJson(ArenaMods), State.Outcome == EWS2RunOutcome::Victory ? TEXT("true") : TEXT("false"), State.Wave,
		Director ? Director->GetMaxWave() : 0, State.Kills, KillTotal, SpawnTotal, SpawnTypes, KillTypes,
		*SpawnRows, *KillRows, *BossRows, BossCount, PhasesReached, WeaponTiersFired, ItemsApplied,
		RerollCount, *EscapeJson(ShopPicks), Crowd ? Crowd->GetOverlapPairs() : 0,
		Crowd ? Crowd->GetWorstOverlap() : 0.f, State.PeakEnemies, State.AvgFps, State.MinFps,
		P99Fps, WorstWindowFps, StartupMaxMs, SustainedMaxMs, bFrameBudgetPass ? TEXT("true") : TEXT("false"),
		*FrameStats, *LevelUpsJson, *ShopPoolJson,
		*EscapeJson(ScreenshotName), *FPlatformMisc::GetCPUBrand(), *FPlatformMisc::GetPrimaryGPUBrand());

	const FString Path = FPaths::Combine(Dir, FString::Printf(TEXT("arena_%s.json"), *ArenaId));
	FFileHelper::SaveStringToFile(Json, *Path);
	UE_LOG(LogWS2, Display, TEXT("ARENA RESULT written: %s (spawns=%d kills=%d bosses=%d phases=%d tiers=%d items=%d)"),
		*Path, SpawnTotal, KillTotal, BossCount, PhasesReached, WeaponTiersFired, ItemsApplied);
	UE_LOG(LogWS2, Display, WS2_PROOF_TEXT(TEXT("LEVEL-UP PROOF: levelUps=%d finalLevel=%d levelUpShops=%d pool(weapons=%d tiers=%d items=%d stats=%d elements=%d)"), TEXT("%d%d%d%d%d%d%d%d")),
		LevelUpCount, State.Level, LevelUpShops, ShopPoolWeapons, ShopPoolTiers, ShopPoolItems, ShopPoolStats,
		WS2::FDatabase::Get().Elements.Num());
}

void AWS2GameMode::QueueCameraImpact(const FVector2D& ArenaPosition, EWS2CameraImpactKind Kind, int32 ShooterPlayerId)
{
	PendingCameraImpact.Offer(Kind, ArenaPosition, ShooterPlayerId);
}

void AWS2GameMode::FlushCameraImpact(double Now)
{
	const FWS2PendingCameraImpact Candidate = PendingCameraImpact;
	PendingCameraImpact = {};
	if (!Arena || !NetState || !bRunStarted || bShopOpen || Candidate.Kind == EWS2CameraImpactKind::None ||
		(HasFinishedRun() && Candidate.Kind != EWS2CameraImpactKind::BossDown) ||
		(Now - LastCameraImpactAt < 0.12 && Candidate.Kind <= LastCameraImpactKind))
	{
		return;
	}

	LastCameraImpactAt = Now;
	LastCameraImpactKind = Candidate.Kind;
	const FVector2D WorldOrigin = Arena->ArenaToWorld(Candidate.ArenaPosition);
	FWS2CameraImpact Packet;
	Packet.WorldOrigin = FVector(FMath::RoundToDouble(WorldOrigin.X * 10.0) * 0.1,
		FMath::RoundToDouble(WorldOrigin.Y * 10.0) * 0.1, 0.0);
	Packet.Kind = Candidate.Kind;
	Packet.ShooterPlayerId = Candidate.ShooterPlayerId;
	Packet.Sequence = ++CameraImpactSequence;
	Packet.RunSerial = RunSerial;
	Packet.ServerTime = NetState->GetServerWorldTimeSeconds();
	if (WS2CameraImpact::TraceEnabled())
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("CAMERA IMPACT SEND id=%d kind=%s origin=(%.1f,%.1f) dilation=%.2f"),
			Packet.Sequence, WS2CameraImpact::Profile(Packet.Kind).Name, Packet.WorldOrigin.X,
			Packet.WorldOrigin.Y, UGameplayStatics::GetGlobalTimeDilation(this)));
	}
	NetState->MulticastCameraImpact(Packet);
}

void AWS2GameMode::RequestPerfectEvadeSlowMo()
{
	if (GetNetMode() != NM_Standalone || !bRunStarted || bShopOpen || HasFinishedRun() || bCampaignProofDeterministic)
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	SlowMoScale = WS2EvadeFeel::SlowMoScale();
	SlowMoUntil = FMath::Max(SlowMoUntil, Now + static_cast<double>(WS2EvadeFeel::SlowMoSeconds()));
	if (HitStopUntil <= Now)
	{
		UGameplayStatics::SetGlobalTimeDilation(this, SlowMoScale);
	}
	++PerfectSlowMoCount;
	WS2PackageTrace::Write(FString::Printf(TEXT("SLOWMO START seconds=%.2f scale=%.2f count=%d"),
		WS2EvadeFeel::SlowMoSeconds(), SlowMoScale, PerfectSlowMoCount));
}

void AWS2GameMode::UpdateWavePreview()
{
	const bool bHadPreview = State.bWavePreviewValid;
	const int32 OldPreviewWave = State.PreviewWave;
	State.bWavePreviewValid = false;
	State.PreviewWave = 0;
	State.bPreviewBossWave = false;
	State.PreviewEvent = 0;
	State.PreviewPattern = 0;
	State.PreviewHeadline.Reset();
	State.PreviewDetail.Reset();
	if (!bRunStarted || HasFinishedRun() || !Director || Director->IsWaveActive())
	{
		return;
	}
#if !UE_BUILD_SHIPPING
	// Verification-only override for the preview-card proof: force one real
	// preview state without waiting for its wave. Format: wave:pattern:event:boss.
	struct FProofPreviewOverride
	{
		bool bValid = false;
		int32 Wave = 0;
		int32 Pattern = 0;
		int32 Event = 0;
		int32 Boss = 0;
	};
	static const FProofPreviewOverride ProofPreview = []()
	{
		FProofPreviewOverride Out;
		FString Value;
		if (!WS2_PROOF_VALUE("ws2proofpreview=", Value))
		{
			return Out;
		}
		TArray<FString> Parts;
		Value.ParseIntoArray(Parts, TEXT(":"), false);
		if (Parts.Num() == 4)
		{
			Out.Wave = FCString::Atoi(*Parts[0]);
			Out.Pattern = FCString::Atoi(*Parts[1]);
			Out.Event = FCString::Atoi(*Parts[2]);
			Out.Boss = FCString::Atoi(*Parts[3]);
			Out.bValid = Out.Wave > 0;
		}
		return Out;
	}();
	if (ProofPreview.bValid)
	{
		WS2StageOne::FWavePreview Preview;
		Preview.Wave = ProofPreview.Wave;
		Preview.bBossWave = ProofPreview.Boss != 0;
		Preview.Event = static_cast<WS2ArenaEvents::EWaveEvent>(FMath::Clamp(ProofPreview.Event, 0, 4));
		Preview.Pattern = static_cast<WS2ArenaEvents::EWavePattern>(FMath::Clamp(ProofPreview.Pattern, 0, 4));
		State.bWavePreviewValid = true;
		State.PreviewWave = Preview.Wave;
		State.bPreviewBossWave = Preview.bBossWave;
		State.PreviewEvent = static_cast<uint8>(Preview.Event);
		State.PreviewPattern = static_cast<uint8>(Preview.Pattern);
		State.PreviewHeadline = WS2StageOne::PreviewHeadline(Preview);
		State.PreviewDetail = WS2StageOne::PreviewDetail(Preview);
		if (!bHadPreview || OldPreviewWave != Preview.Wave)
		{
			WS2PackageTrace::Write(FString::Printf(WS2_PROOF_TEXT(TEXT("WAVE PREVIEW PROOF wave=%d boss=%d event=%s pattern=%s headline=%s"), TEXT("%d%d%s%s%s")),
				Preview.Wave, Preview.bBossWave ? 1 : 0, WS2ArenaEvents::EventKey(Preview.Event),
				WS2ArenaEvents::PatternName(Preview.Pattern), *State.PreviewHeadline));
		}
		return;
	}
#endif
	const int32 NextWave = Director->GetWave() + 1;
	if (NextWave < 1 || NextWave > Director->GetMaxWave())
	{
		return;
	}
	WS2ArenaEvents::EWaveEvent Event = WS2ArenaEvents::EWaveEvent::None;
	WS2ArenaEvents::EWavePattern Pattern = WS2ArenaEvents::EWavePattern::Mixed;
	bool bBossWave = false;
	Director->PreviewWave(NextWave, Event, Pattern, bBossWave);
	WS2StageOne::FWavePreview Preview;
	Preview.Wave = NextWave;
	Preview.bBossWave = bBossWave;
	Preview.Event = Event;
	Preview.Pattern = Pattern;
	State.bWavePreviewValid = true;
	State.PreviewWave = NextWave;
	State.bPreviewBossWave = bBossWave;
	State.PreviewEvent = static_cast<uint8>(Event);
	State.PreviewPattern = static_cast<uint8>(Pattern);
	State.PreviewHeadline = WS2StageOne::PreviewHeadline(Preview);
	State.PreviewDetail = WS2StageOne::PreviewDetail(Preview);
	if (!bHadPreview || OldPreviewWave != NextWave)
	{
		if (ContractChoiceWave != NextWave)
		{
			State.SelectedWaveContract = 0;
		}
		WS2PackageTrace::Write(FString::Printf(TEXT("WAVE PREVIEW wave=%d boss=%d event=%s pattern=%s headline=%s"),
			NextWave, bBossWave ? 1 : 0, WS2ArenaEvents::EventKey(Event), WS2ArenaEvents::PatternName(Pattern), *State.PreviewHeadline));
	}
	static const int32 AutoContractProof = []()
	{
		int32 Value = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2autocontract="), Value) ? Value : 0;
	}();
	if (AutoContractProof > 0 && State.SelectedWaveContract == 0 && ContractChoiceWave != NextWave
		&& PlayerPawns.Num() > 0 && IsValid(PlayerPawns[0]))
	{
		const uint8 Choice = static_cast<uint8>(WS2StageOne::EWaveContract::Untouched);
		SelectWaveContract(PlayerPawns[0], Choice, NextWave);
	}
}

void AWS2GameMode::SpawnBountyElite(int32 InWave)
{
	if (!Crowd || !Arena)
	{
		return;
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	if (Db.Enemies.IsEmpty())
	{
		return;
	}
	TArray<int32> Candidates;
	for (int32 Index = 0; Index < Db.Enemies.Num(); ++Index)
	{
		const WS2::FEnemyDef& Def = Db.Enemies[Index];
		if (WS2ArenaEvents::IsEliteClass(Def.Id) && Def.Radius > 0.f && Def.Hp > 0.f)
		{
			Candidates.Add(Index);
		}
	}
	if (Candidates.IsEmpty())
	{
		for (int32 Index = 0; Index < Db.Enemies.Num(); ++Index)
		{
			const WS2::FEnemyDef& Def = Db.Enemies[Index];
			if (Def.Radius > 0.f && Def.Hp > 0.f)
			{
				Candidates.Add(Index);
			}
		}
	}
	if (Candidates.IsEmpty())
	{
		return;
	}
	const uint64 Seed = static_cast<uint64>(FCrc::StrCrc32(*FString::Printf(TEXT("bounty:%d:%d:%s"), RunSeed, InWave, *ArenaId))) ^ 0x9E3779B97F4A7C15ull;
	FWS2Rng Rng(Seed);
	const WS2::FEnemyDef& Def = Db.Enemies[Candidates[Rng.RangeI(0, Candidates.Num() - 1)]];
	FVector2D Pos = Arena->GetRandomOpenPoint(Rng, Def.Radius * 1.4f + 36.f);
	if (const AWS2PlayerPawn* Primary = IsValid(PlayerPawn) ? PlayerPawn : (PlayerPawns.Num() > 0 ? PlayerPawns[0] : nullptr))
	{
		for (int32 Try = 0; Try < 10 && FVector2D::Distance(Pos, Primary->GetArenaPos()) < 360.f; ++Try)
		{
			Pos = Arena->GetRandomOpenPoint(Rng, Def.Radius * 1.4f + 36.f);
		}
	}
	const int32 PartySize = FMath::Clamp(PlayerPawns.Num(), 1, 4);
	const int32 ExtraWaves = RunMode == EWS2RunMode::Endless ? FMath::Max(0, InWave - 20) : 0;
	const WS2ArenaEvents::FEventModifiers EventMods = WS2ArenaEvents::EventModifiers(Director ? Director->GetActiveWaveEvent() : WS2ArenaEvents::EWaveEvent::None);
	const WS2Mastery::FThreatModifiers Threat = WS2Mastery::ThreatModifiers(ThreatTier);
	float HealthScale = WS2::WaveCadence::EnemyHealthScaleFor(Def.Hp, InWave, PartySize) * (1.f + 0.06f * ExtraWaves) * Threat.EnemyHp;
	float DamageScale = WS2::WaveCadence::EnemyDamageScale(InWave, PartySize) * (1.f + 0.025f * ExtraWaves) * Threat.EnemyDamage * EventMods.EnemyDamageMul;
	float SpeedScale = WS2::WaveCadence::EnemySpeedScale(InWave) * (1.f + FMath::Min(0.25f, 0.005f * ExtraWaves)) * Threat.EnemySpeed * EventMods.EnemySpeedMul;
	const int32 Affix = WS2ArenaEvents::EliteAffixFor(InWave, 97);
	WS2ArenaEvents::ApplyEliteAffix(Affix, HealthScale, DamageScale, SpeedScale);
	const int32 Slot = Crowd->SpawnEnemy(Def, Pos, true, false, HealthScale, DamageScale, SpeedScale, true);
	if (Slot == INDEX_NONE)
	{
		return;
	}
	const double NowSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	const float Window = FMath::Min(WS2StageOne::BountyWindowSeconds, FMath::Max(6.f, Director ? Director->GetWaveDuration() : WS2StageOne::BountyWindowSeconds));
	bBountySpawned = true;
	bBountyActive = true;
	BountyWave = InWave;
	BountyEnemyName = Def.Name;
	BountyDeadline = NowSec + Window;
	State.bBountyActive = true;
	State.BountyEnemyName = BountyEnemyName;
	State.BountyRewardText = WS2StageOne::BountyRewardText(InWave);
	State.BountySecondsLeft = Window;
	WS2PackageTrace::Write(FString::Printf(TEXT("BOUNTY SPAWN wave=%d enemy=%s affix=%s reward=%s window=%.1f slot=%d pos=%.0f,%.0f"),
		InWave, *Def.Id, WS2ArenaEvents::EliteAffixName(Affix), *State.BountyRewardText, Window, Slot, Pos.X, Pos.Y));
	if (NetState)
	{
		NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::BountySpawn), FVector::ZeroVector);
	}
}

void AWS2GameMode::ExpireBounty(bool bShowToast)
{
	const bool bWasActive = bBountyActive;
	bBountyActive = false;
	bBountySpawned = false;
	State.bBountyActive = false;
	State.BountySecondsLeft = 0.f;
	if (Crowd)
	{
		Crowd->ClearBountyMarkers();
	}
	if (bWasActive)
	{
		if (bShowToast && !HasFinishedRun())
		{
			AddToast(TEXT("KOPFGELD VERPASST"), 1.8f);
			if (NetState)
			{
				NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::BountyMiss), FVector::ZeroVector);
			}
		}
		WS2PackageTrace::Write(FString::Printf(TEXT("BOUNTY EXPIRE wave=%d enemy=%s"), BountyWave, *BountyEnemyName));
	}
}

bool AWS2GameMode::SelectWaveContract(AWS2PlayerPawn* Chooser, uint8 Contract, int32 ExpectedPreviewWave)
{
	if (!bRunStarted || HasFinishedRun() || !Director || !IsValid(Chooser) || !PlayerPawns.Contains(Chooser))
	{
		return false;
	}
	if (Director->IsWaveActive() || !State.bWavePreviewValid || State.PreviewWave < 1)
	{
		return false;
	}
	if (ExpectedPreviewWave > 0 && ExpectedPreviewWave != State.PreviewWave)
	{
		return false;
	}
	if (!WS2StageOne::IsValidContractChoice(Contract))
	{
		return false;
	}
	if (ContractChoiceWave == State.PreviewWave && State.SelectedWaveContract != 0)
	{
		return State.SelectedWaveContract == Contract;
	}
	State.SelectedWaveContract = Contract;
	ContractChoiceWave = State.PreviewWave;
	const auto Choice = static_cast<WS2StageOne::EWaveContract>(Contract);
	AddToast(FString::Printf(TEXT("AUFTRAG · %s · %s"), *WS2StageOne::ContractName(Choice), *WS2StageOne::ContractRewardText(Choice)), 2.6f);
	WS2PackageTrace::Write(FString::Printf(TEXT("CONTRACT CHOOSE wave=%d contract=%s reward=%s"),
		State.PreviewWave, *WS2StageOne::ContractName(Choice), *WS2StageOne::ContractRewardText(Choice)));
	if (NetState)
	{
		NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::ContractChosen), FVector::ZeroVector);
		NetState->ForceNetUpdate();
	}
	return true;
}

void AWS2GameMode::NotifyPlayerDamaged(AWS2PlayerPawn* DamagedPawn)
{
	if (!bRunStarted || HasFinishedRun() || !IsValid(DamagedPawn))
	{
		return;
	}
	if (State.ActiveWaveContract != static_cast<uint8>(WS2StageOne::EWaveContract::Untouched) || bContractTookDamage)
	{
		return;
	}
	if (Director && !Director->IsWaveActive())
	{
		return;
	}
	bContractTookDamage = true;
	AddToast(TEXT("AUFTRAG GESCHEITERT · OHNE TREFFER"), 2.0f);
	if (NetState)
	{
		NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::ContractFailed), FVector::ZeroVector);
	}
	WS2PackageTrace::Write(FString::Printf(TEXT("CONTRACT FAILED wave=%d contract=untouched"), State.Wave));
}

void AWS2GameMode::OnEnemyKilled(const FString& EnemyId, const FString& EnemyName, bool bElite, bool bBoss, bool bBounty,
	int32 Xp, const FVector2D& ArenaPosition, AWS2PlayerPawn* Shooter, bool bArenaHazard, const FString& HazardName)
{
	if (!bRunStarted || HasFinishedRun())
	{
		return;
	}
	const double NowSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	TArray<FString> Messages;
	if (IsValid(Shooter) && !bArenaHazard)
	{
		Shooter->RegisterFlowKill(bElite, bBoss);
	}
	bool bBountyKilledInTime = false;
	bool bBountyFailedNow = false;
	bool bContractPaidNow = false;
	if (bBounty)
	{
		if (bBountyActive && bBountySpawned && !bArenaHazard)
		{
			const float SecondsLeft = static_cast<float>(BountyDeadline - NowSec);
			const WS2StageOne::FBountyReward Reward = WS2StageOne::AwardBounty(bBountySpawned, IsValid(Shooter) != 0, bArenaHazard, bBountyActive, SecondsLeft, BountyWave);
			bBountyKilledInTime = Reward.bAwarded;
			if (Reward.bAwarded)
			{
				if (Reward.Material > 0) AddMaterials(Reward.Material);
				State.FreeRerolls += Reward.FreeRerolls;
				Messages.Add(FString::Printf(TEXT("KOPFGELD · %s"), *WS2StageOne::BountyRewardText(BountyWave)));
				WS2PackageTrace::Write(FString::Printf(TEXT("BOUNTY KILL wave=%d enemy=%s material=%d freererolls=%d secondsLeft=%.2f"),
					BountyWave, *EnemyId, Reward.Material, Reward.FreeRerolls, SecondsLeft));
			}
		}
		if (!bBountyKilledInTime)
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("BOUNTY FAILED wave=%d enemy=%s hazard=%d"), BountyWave, *EnemyId, bArenaHazard ? 1 : 0));
			if (!bArenaHazard)
			{
				Messages.Add(TEXT("KOPFGELD VERPASST"));
				bBountyFailedNow = bBountyActive && bBountySpawned;
			}
		}
		bBountyActive = false;
		bBountySpawned = false;
		State.BountySecondsLeft = 0.f;
		if (Crowd) Crowd->ClearBountyMarkers();
	}
	if (bArenaHazard && !bBoss)
	{
		AddKill(WS2StageOne::ArenaKillBonusXp);
		AddMaterials(WS2StageOne::ArenaKillBonusMaterial);
		Messages.Insert(WS2StageOne::ArenaKillToast(), 0);
		WS2PackageTrace::Write(FString::Printf(TEXT("ARENA KILL enemy=%s hazard=%s xp=%d material=%d pos=%.0f,%.0f"),
			*EnemyId, *HazardName, WS2StageOne::ArenaKillBonusXp, WS2StageOne::ArenaKillBonusMaterial, ArenaPosition.X, ArenaPosition.Y));
	}
	const WS2StageOne::EWaveContract ActiveContract = static_cast<WS2StageOne::EWaveContract>(State.ActiveWaveContract);
	if (!Messages.IsEmpty())
	{
		AddToast(FString::Join(Messages, TEXT(" · ")), 2.8f);
	}
	if (NetState)
	{
		const WS2Audio::ESfx Cue = WS2Audio::KillHighlightCue(bContractPaidNow, bBountyKilledInTime, bArenaHazard && !bBoss, bBountyFailedNow);
		if (Cue != WS2Audio::ESfx::Kill)
		{
			NetState->MulticastSfx(static_cast<uint8>(Cue), FVector::ZeroVector);
		}
	}
}

FString AWS2GameMode::AddContractReward(const WS2StageOne::FContractOutcome& Outcome, WS2StageOne::EWaveContract Contract)
{
	if (!Outcome.bFulfilled)
	{
		return FString();
	}
	if (Outcome.Material > 0) AddMaterials(Outcome.Material);
	if (Outcome.FreeRerolls > 0) State.FreeRerolls += Outcome.FreeRerolls;
	return FString::Printf(TEXT("AUFTRAG · %s · %s"), *WS2StageOne::ContractName(Contract), *WS2StageOne::ContractRewardText(Contract));
}

FString AWS2GameMode::EvaluateWaveContractOnClear()
{
	const WS2StageOne::EWaveContract Contract = static_cast<WS2StageOne::EWaveContract>(State.ActiveWaveContract);
	if (Contract == WS2StageOne::EWaveContract::None)
	{
		State.ActiveWaveContract = 0;
		return FString();
	}
	FString Notice;
	if (!bContractBonusPaid)
	{
		const WS2StageOne::FContractOutcome Outcome = WS2StageOne::EvaluateWaveContract(Contract, bContractTookDamage, false);
		if (Outcome.bFulfilled)
		{
			Notice = AddContractReward(Outcome, Contract);
			if (NetState)
			{
				NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::ContractFulfilled), FVector::ZeroVector);
			}
			WS2PackageTrace::Write(FString::Printf(TEXT("CONTRACT CLEAR FULFILLED wave=%d contract=%s material=%d freererolls=%d"),
				State.Wave, *WS2StageOne::ContractName(Contract), Outcome.Material, Outcome.FreeRerolls));
		}
		else
		{
			Notice = FString::Printf(TEXT("AUFTRAG GESCHEITERT · %s"), *WS2StageOne::ContractName(Contract));
			// "Untouched" already plays its failure cue at the hit; only contracts
			// that fail at wave clear announce it here.
			const bool bFailureAlreadyCued = Contract == WS2StageOne::EWaveContract::Untouched && bContractTookDamage;
			if (NetState && !bFailureAlreadyCued)
			{
				NetState->MulticastSfx(static_cast<uint8>(WS2Audio::ESfx::ContractFailed), FVector::ZeroVector);
			}
			WS2PackageTrace::Write(FString::Printf(TEXT("CONTRACT CLEAR FAILED wave=%d contract=%s tookDamage=%d"),
				State.Wave, *WS2StageOne::ContractName(Contract), bContractTookDamage ? 1 : 0));
		}
		bContractBonusPaid = true;
	}
	State.ActiveWaveContract = 0;
	return Notice;
}

void AWS2GameMode::RequestHitStop(float Seconds)
{
	if (GetNetMode() != NM_Standalone || !bRunStarted || bShopOpen || HasFinishedRun() || Seconds <= 0.f)
	{
		return;
	}
	// A deterministic proof run must not depend on wall-clock hit-stop timing.
	if (bCampaignProofDeterministic)
	{
		return;
	}
	// The fire-rate proof measures weapon cadence; a hit-stop would pause the
	// clock mid-measurement and stretch the recorded intervals.
	if (WeaponRateProof.IsMeasuring())
	{
		return;
	}
#if !PLATFORM_ANDROID
	// On phones the global 15 % slowdown reads as a stalled frame, and the
	// Bresche pulse arrives at the same moment. Keep the camera kick and the
	// sound, but keep the simulation running at full speed.
	const double Now = FPlatformTime::Seconds();
	if (!WS2CombatFeel::AcceptHitStop(Now, HitStopUntil, ActiveHitStopSeconds, NextHitStopAt, Seconds))
	{
		return;
	}
	// One stop at a time, with a cooldown. A dense wave kills on almost every
	// frame; chaining those requests would leave the world at 15 % speed.
	NextHitStopAt = Now + WS2CombatFeel::HitStopCooldownSeconds(Seconds);
	if (HitStopUntil == 0.0)
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 0.15f);
		HitStopStartedAt = Now;
		++HitStopCount;
		UE_LOG(LogWS2, Display, TEXT("CAMERA hit-stop %.2fs (total %d)"), Seconds, HitStopCount);
		if (WS2CameraImpact::TraceEnabled())
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("HIT STOP START requested=%.4f dilation=%.2f"),
				Seconds, UGameplayStatics::GetGlobalTimeDilation(this)));
		}
	}
	HitStopUntil = Now + Seconds;
	ActiveHitStopSeconds = Seconds;
#endif
}
