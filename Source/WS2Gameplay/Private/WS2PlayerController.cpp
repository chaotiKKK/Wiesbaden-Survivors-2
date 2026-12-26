#include "WS2PlayerController.h"
#include "WS2ProofCompat.h"
#include "WS2RunReport.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SScaleBox.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "WS2FocusPause.h"
#include "WS2MusicSubsystem.h"
#include "WS2MenuAudio.h"
#include "WS2UpdateService.h"
#include "WS2ArenaProgression.h"
#include "WS2ArenaAtmosphere.h"
#include "WS2ArenaRules.h"
#include "WS2AutoQuality.h"
#include "WS2VideoOptions.h"
#include "WS2EffectDensitySettings.h"
#include "WS2FrameRateMeter.h"
#include "WS2Haptics.h"
#include "WS2FlowFeel.h"
#include "WS2StageOneFeel.h"
#include "WS2CombatFeel.h"
#include "WS2DangerLanguage.h"
#include "WS2GroundMarkers.h"
#include "WS2WhatsNew.h"
#include "WS2ImpactMotionSettings.h"
#include "WS2Audio.h"

#include "Common/UdpSocketBuilder.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Containers/StringConv.h"
#include "Containers/Ticker.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"
#include "Sockets.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/LocalPlayer.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "WS2LanLinkHealth.h"
#include "GameFramework/InputSettings.h"
#include "GameFramework/TouchInterface.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "IPAddress.h"
#include "Kismet/GameplayStatics.h"
#include "Math/Box2D.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Net/UnrealNetwork.h"
#include "SceneView.h"
#include "HAL/FileManager.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif
#include "SocketSubsystem.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "SWS2FocusButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SInputKeySelector.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "WS2ArenaCamera.h"
#include "WS2BrandmauerScreen.h"
#include "WS2CameraInputProof.h"
#include "WS2CombatCameraFraming.h"
#include "WS2CoopSignals.h"
#include "WS2EnemyRoleMarker.h"
#include "WS2Crowd.h"
#include "WS2Dart.h"
#include "WS2EvadeFeel.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2HeroPreview.h"
#include "WS2HeroGridNavigation.h"
#include "WS2Hud.h"
#include "WS2HudLayout.h"
#include "WS2InterfaceStyle.h"
#include "WS2LanInviteCode.h"
#include "WS2LanLobbyRules.h"
#include "WS2LanLobbyNetProof.h"
#include "WS2ProfileBackup.h"
#include "WS2Mastery.h"
#include "WS2Diagnostics.h"
#include "WS2RunModes.h"
#include "Misc/App.h"
#include "WS2LanQr.h"
#include "WS2LobbyMiniGame.h"
#include "WS2PlayMode.h"
#include "WS2LanReconnectClientSubsystem.h"
#include "WS2RelaySubsystem.h"
#include "WS2NetRelay.h"
#include "WS2ShopIndependentNetProof.h"
#include "WS2Settings.h"
#include "WS2Arena.h"
#include "WS2PlayerPawn.h"
#include "WS2PlayerState.h"
#include "WS2Progression.h"
#include "WS2PackageTrace.h"
#include "WS2SaveGame.h"
#include "WS2WeaponFusion.h"
#include "WS2TitleMenu.h"
#include "WS2TouchControls.h"
#include "WS2WaveDirector.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogWS2Net, Log, All);

namespace
{
	bool WeaponFusionPreference()
	{
		bool bEnabled = false;
		if (GConfig) GConfig->GetBool(TEXT("WS2.Gameplay"), TEXT("WeaponFusion"), bEnabled, GGameUserSettingsIni);
		return bEnabled;
	}

	void ToggleWeaponFusionPreference()
	{
		if (!GConfig) return;
		GConfig->SetBool(TEXT("WS2.Gameplay"), TEXT("WeaponFusion"), !WeaponFusionPreference(), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	int32 SelectedThreatTier()
	{
		int32 Tier = 0;
		if (GConfig) GConfig->GetInt(TEXT("WS2.Game"), TEXT("ThreatTier"), Tier, GGameUserSettingsIni);
		return FMath::Clamp(Tier, 0, WS2Mastery::MaxThreatTier);
	}

	void SetSelectedThreatTier(int32 Tier)
	{
		if (!GConfig) return;
		GConfig->SetInt(TEXT("WS2.Game"), TEXT("ThreatTier"), FMath::Clamp(Tier, 0, WS2Mastery::MaxThreatTier), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	FString StoredMasterySummary(int32& OutMedals, int32& OutUnlocked)
	{
		OutMedals = 0;
		OutUnlocked = 0;
		UWS2SaveGame* StoredProfile = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("WS2Profile"), 0));
		if (!StoredProfile)
		{
			return TEXT("Meisterschaft: noch keine XP");
		}
		OutMedals = WS2Mastery::TotalMedals(StoredProfile->ArenaMedals);
		OutUnlocked = WS2Mastery::UnlockedThreatTier(OutMedals);
		const FString* BestHero = nullptr;
		int32 BestXp = -1;
		for (const TPair<FString, int32>& Entry : StoredProfile->HeroMasteryXp)
		{
			if (Entry.Value > BestXp) { BestXp = Entry.Value; BestHero = &Entry.Key; }
		}
		return BestHero
			? FString::Printf(TEXT("Meisterschaft: %s"), *WS2Mastery::FormatHeroMastery(*BestHero, BestXp))
			: FString(TEXT("Meisterschaft: noch keine XP"));
	}

	FString ConfiguredRelayServer()
	{
		FString CommandRelay;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2relay="), CommandRelay) && !CommandRelay.TrimStartAndEnd().IsEmpty())
		{
			return CommandRelay.TrimStartAndEnd();
		}
		FString Stored;
		if (GConfig) GConfig->GetString(TEXT("WS2.Network"), TEXT("RelayServer"), Stored, GGameUserSettingsIni);
		return Stored.TrimStartAndEnd();
	}

	void StoreRelayServer(const FString& Value)
	{
		if (!GConfig) return;
		FString Clean = Value.TrimStartAndEnd();
		if (Clean.Len() > 120) Clean.LeftInline(120);
		GConfig->SetString(TEXT("WS2.Network"), TEXT("RelayServer"), *Clean, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	FString ConfiguredRelayPublicServer()
	{
		FString CommandPublic;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2relaypublic="), CommandPublic) && !CommandPublic.TrimStartAndEnd().IsEmpty())
		{
			return CommandPublic.TrimStartAndEnd();
		}
		FString Stored;
		if (GConfig) GConfig->GetString(TEXT("WS2.Network"), TEXT("RelayPublicServer"), Stored, GGameUserSettingsIni);
		return Stored.TrimStartAndEnd();
	}

	void StoreRelayPublicServer(const FString& Value)
	{
		if (!GConfig) return;
		FString Clean = Value.TrimStartAndEnd();
		if (Clean.Len() > 120) Clean.LeftInline(120);
		GConfig->SetString(TEXT("WS2.Network"), TEXT("RelayPublicServer"), *Clean, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	FString ConfiguredStandardRelayServer()
	{
		FString CommandStandard;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2standardrelay="), CommandStandard))
		{
			CommandStandard = CommandStandard.TrimStartAndEnd();
			if (!CommandStandard.IsEmpty())
			{
				return CommandStandard;
			}
		}
		return WS2NetRelay::StandardRelayEndpoint();
	}

	// Effective relay configuration: empty fields select the standard relay,
	// an explicit own relay wins, and invalid explicit values fail loudly.
	WS2NetRelay::FRelaySettings ResolveConfiguredRelay()
	{
		return WS2NetRelay::ResolveRelaySettings(ConfiguredRelayServer(), ConfiguredRelayPublicServer(), ConfiguredStandardRelayServer());
	}

	// Connection endpoint for relay host/join: RELAY-SERVER if valid, otherwise
	// RELAY ÖFFENTLICH (so a single public address still works for both roles).
	FString ConfiguredRelayConnectionServer()
	{
		return ResolveConfiguredRelay().ConnectionServer;
	}

	int32 RelayHostProxyPort()
	{
		int32 Port = 7776;
		FParse::Value(FCommandLine::Get(), TEXT("ws2relayport="), Port);
		return FMath::Clamp(Port, 1024, 65535);
	}

	constexpr int32 RelayFirstLocalPort = 7791;

	FString DescribeThreatProgress(int32 Current, int32 Unlocked, const FString& MasteryLine, int32 MedalCount)
	{
		const WS2Mastery::FThreatModifiers Mods = WS2Mastery::ThreatModifiers(Current);
		FString Text = FString::Printf(
			TEXT("Gewählt: %s (Gegner-LP x%.2f, Schaden x%.2f, Tempo x%.2f, XP +%.0f%%, Material +%d%%). Freigeschaltet bis: %s (%d Medaillen)."),
			WS2Mastery::ThreatName(Current), Mods.EnemyHp, Mods.EnemyDamage, Mods.EnemySpeed,
			Mods.XpBonus * 100.f, Mods.MaterialBonusPercent, WS2Mastery::ThreatName(Unlocked), MedalCount);
		Text += TEXT("\n") + MasteryLine;
		if (Unlocked < WS2Mastery::MaxThreatTier)
		{
			Text += TEXT("\nWeitere Stufen: 1 Medaille schaltet SCHWER frei, 3 Medaillen ALBTRAUM, 5 Medaillen MEISTER. Medaillen gibt es für Arena-Siege im Standardmodus (Bronze/Silber/Gold je Bedrohungsstufe).");
		}
		return Text;
	}
	bool IsBeta2ProfileUnlocked()
	{
		bool bUnlocked = false;
		return WS2::IsBeta2Build() && GConfig
			&& GConfig->GetBool(TEXT("WS2.Beta2"), TEXT("Unlocked"), bUnlocked, GGameUserSettingsIni) && bUnlocked;
	}

	FSimpleDelegate MenuAction(AWS2PlayerController* Controller, void (AWS2PlayerController::*Action)(),
		WS2MenuAudio::ECue Cue = WS2MenuAudio::ECue::Confirm)
	{
		return FSimpleDelegate::CreateWeakLambda(Controller, [Controller, Action, Cue]
		{
			WS2MenuAudio::Play(Controller->GetWorld(), Cue);
			(Controller->*Action)();
		});
	}

	constexpr float StudioIntroSeconds = 3.5f;
	bool GStudioIntroShown = false;
	FString GPendingManualLanTarget;
#if !UE_BUILD_SHIPPING
	bool GWS2UiTestLoadPending = false;
	bool GWS2UiTestWaitingForRun = false;
	int32 GWS2UiTestResumeIndex = INDEX_NONE;
	bool GWS2UiTestReturnScheduled = false;

	bool SeedUiTestCheckpoint()
	{
		const FString SavedDir = FPaths::ProjectSavedDir();
		FString Suffix;
		if (!FParse::Value(FCommandLine::Get(), TEXT("saveddirsuffix="), Suffix)
			|| !Suffix.StartsWith(TEXT("ws2uitest")) || !SavedDir.Contains(TEXT("Saved_ws2uitest")))
		{
			UE_LOG(LogTemp, Error, TEXT("WS2 UITEST SEED refused saveddir=%s suffix=%s"), *SavedDir, *Suffix);
			return false;
		}
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		const WS2::FArenaDef* Arena = Db.EnsureLoaded() ? Db.FindArena(TEXT("kurpark")) : nullptr;
		const WS2::FHeroDef* Hero = Db.FindHero(TEXT("leonidas"));
		const AWS2PlayerPawn* Defaults = GetDefault<AWS2PlayerPawn>();
		if (!Arena || !Hero || !Defaults)
		{
			UE_LOG(LogTemp, Error, TEXT("WS2 UITEST SEED failed reason=missing-data arena=%d hero=%d defaults=%d"),
				Arena ? 1 : 0, Hero ? 1 : 0, Defaults ? 1 : 0);
			return false;
		}
		// Start from a clean isolated slot. The path guard above prevents this
		// from ever touching the real Saved/SaveGames directory.
		UGameplayStatics::DeleteGameInSlot(TEXT("WS2SoloRun"), 0);
		UGameplayStatics::DeleteGameInSlot(TEXT("WS2SoloRunBackup"), 0);
		UWS2SoloCheckpoint* Save = NewObject<UWS2SoloCheckpoint>();
		Save->Version = UWS2SoloCheckpoint::CurrentVersion;
		Save->Generation = 1;
		Save->bBrandmauer = false;
		Save->bWeaponFusionEnabled = false;
		Save->RunId = FGuid::NewGuid();
		Save->ArenaId = TEXT("kurpark");
		Save->HeroId = TEXT("leonidas");
		Save->NextWave = 2;
		Save->Materials = 0;
		Save->Kills = 0;
		Save->Level = 1;
		Save->Xp = 0;
		Save->XpNext = WS2::Progression::NextLevelXp(1);
		Save->Rerolls = 0;
		Save->ShopRevision = 0;
		Save->ItemsApplied = 0;
		Save->LevelUpShops = 0;
		Save->PeakEnemies = 0;
		Save->RosterRng = 1;
		Save->PlacementRng = 1;
		Defaults->CaptureSoloCheckpoint(Save->Pawn);
		const float MaxHp = FMath::Max(1.f, Save->Pawn.Stats.FindRef(TEXT("maxHp")));
		Save->Pawn.Hp = MaxHp;
		Save->Pawn.ArenaPosition = FVector2D(Arena->W * 0.5f, Arena->H * 0.5f);
		Save->Pawn.AimDirection = FVector2D(1.0, 0.0);
		Save->Pawn.AbilityCooldownLeft = 0.f;
		Save->Pawn.AbilityCooldownLength = 0.f;
		Save->Pawn.AbilityLastEmergencyWave = INDEX_NONE;
		Save->Pawn.EvadeCooldownLeft = 0.f;
		Save->Pawn.Weapons.Reset();
		Save->Pawn.Weapons.SetNum(6);
		for (FWS2SoloWeaponCheckpoint& Slot : Save->Pawn.Weapons)
		{
			Slot.Rng = 1;
		}
		FWS2SoloWeaponCheckpoint& Starter = Save->Pawn.Weapons[0];
		Starter.Id = TEXT("loeschwasser");
		Starter.Tier = 0;
		Starter.Cooldown = 0.f;
		Starter.DartRoundsRemaining = INDEX_NONE;
		const bool bValid = Save->IsValidForCurrentData();
		const bool bSaved = bValid && UGameplayStatics::SaveGameToSlot(Save, TEXT("WS2SoloRun"), 0);
		const FString SavePath = FPaths::ConvertRelativePathToFull(FPaths::Combine(SavedDir, TEXT("SaveGames/WS2SoloRun.sav")));
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST SEED valid=%d saved=%d path=%s stats=%d maxHp=%.1f weapons=%d"),
			bValid ? 1 : 0, bSaved ? 1 : 0, *SavePath, Save->Pawn.Stats.Num(), MaxHp, Save->Pawn.Weapons.Num());
		return bSaved;
	}
#endif

	FText CombatKeyLabel(const FKey& Key)
	{
		static const TPair<FKey, const TCHAR*> Labels[] = {
			{ EKeys::LeftShift, TEXT("Umschalt L") }, { EKeys::SpaceBar, TEXT("Leertaste") },
			{ EKeys::Gamepad_FaceButton_Top, TEXT("Pad oben") }, { EKeys::Gamepad_FaceButton_Left, TEXT("Pad links") },
			{ EKeys::Gamepad_LeftShoulder, TEXT("Schulter L") }, { EKeys::Gamepad_RightShoulder, TEXT("Schulter R") },
			{ EKeys::Gamepad_LeftTrigger, TEXT("Trigger L") }, { EKeys::Gamepad_RightTrigger, TEXT("Trigger R") },
			{ EKeys::Gamepad_LeftThumbstick, TEXT("Stick L") }, { EKeys::Gamepad_RightThumbstick, TEXT("Stick R") }
		};
		for (const TPair<FKey, const TCHAR*>& Label : Labels)
		{
			if (Key == Label.Key)
			{
				return FText::FromString(Label.Value);
			}
		}
		return Key.GetDisplayName(false);
	}

	FString HeroDifficultyLabel(const FString& HeroId)
	{
		static const TMap<FString, int32> Ranks = {
			{TEXT("leonidas"), 1}, {TEXT("sylvia"), 2}, {TEXT("ulrike"), 3},
			{TEXT("jasmin"), 4}, {TEXT("sebbo"), 5},
			// Mod figures: the defender is forgiving, the runner is precise.
			{TEXT("brandmauer_afd"), 2}, {TEXT("brandmauer_cdu"), 3}
		};
		const int32* Rank = Ranks.Find(HeroId);
		if (!Rank)
		{
			return TEXT("Weitere Figur");
		}
		static const TCHAR* const Bands[] = { TEXT(""), TEXT("Einsteiger"), TEXT("Leicht"),
			TEXT("Mittel"), TEXT("Anspruchsvoll"), TEXT("Experte") };
		return FString::Printf(TEXT("Stufe %d · %s"), *Rank, Bands[FMath::Clamp(*Rank, 1, 5)]);
	}

	FString HeroCombatStyle(const WS2::FWeaponDef* Weapon)
	{
		if (!Weapon)
		{
			return TEXT("—");
		}
		if (Weapon->Kind == TEXT("melee"))
		{
			return TEXT("Nahkampf");
		}
		if (Weapon->Kind == TEXT("projectile") || Weapon->Kind == TEXT("hitscan") || Weapon->Kind == TEXT("beam")
			|| Weapon->Kind == TEXT("chain") || Weapon->Kind == TEXT("aura"))
		{
			return TEXT("Fernkampf");
		}
		return TEXT("—");
	}

	const WS2::FHeroDef* FindStandalonePreviewHero(ENetMode NetMode)
	{
		FString HeroId;
		if (NetMode != NM_Standalone || !FParse::Value(FCommandLine::Get(), TEXT("ws2heropreview="), HeroId) || HeroId.IsEmpty())
		{
			return nullptr;
		}
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		return Db.EnsureLoaded() ? Db.FindHero(HeroId) : nullptr;
	}

	bool UseMobileTouchLayout()
	{
		return WS2Touch::IsTouchLayoutRequested();
	}

	bool IsAbilityCueActive(const FWS2AbilityCue& Cue, double ServerTime)
	{
		return Cue.EndTime > Cue.StartTime && ServerTime >= Cue.StartTime && ServerTime < Cue.EndTime;
	}

	bool IsBossWarningActive(const FWS2BossWarning& Warning, double ServerTime)
	{
		return Warning.Serial > 0 && !Warning.Ends.IsEmpty() && Warning.ImpactTime > Warning.StartTime &&
			ServerTime >= Warning.StartTime && ServerTime < Warning.ImpactTime;
	}

	bool HasOnScreenPoint(const FWS2AbilityScreenPath& Path)
	{
		return Path.Points.ContainsByPredicate([](const FVector2f& Point) {
			return FMath::IsWithinInclusive(Point.X, 0.f, 1.f) && FMath::IsWithinInclusive(Point.Y, 0.f, 1.f);
		});
	}

	namespace BossWarningScreen
	{
		constexpr int32 ChevronPointCount = 3;

		bool SupportsIngress(EWS2BossWarningStyle Style)
		{
			return Style == EWS2BossWarningStyle::Ring || Style == EWS2BossWarningStyle::Scatter;
		}

		bool ContainsPoint(const FBox2D& View, const FVector2D& Point)
		{
			return FMath::IsWithinInclusive(Point.X, View.Min.X, View.Max.X) &&
				FMath::IsWithinInclusive(Point.Y, View.Min.Y, View.Max.Y);
		}

		bool ClipSegment(const FVector2D& From, const FVector2D& To, const FBox2D& View,
			FVector2D& Entry, FVector2D& Exit)
		{
			const FVector2D Delta = To - From;
			if (From.ContainsNaN() || To.ContainsNaN() || Delta.IsNearlyZero())
			{
				return false;
			}

			double StartFraction = 0.0;
			double EndFraction = 1.0;
			for (int32 Axis = 0; Axis < 2; ++Axis)
			{
				if (FMath::IsNearlyZero(Delta[Axis]))
				{
					if (!FMath::IsWithinInclusive(From[Axis], View.Min[Axis], View.Max[Axis]))
					{
						return false;
					}
					continue;
				}

				double Near = (View.Min[Axis] - From[Axis]) / Delta[Axis];
				double Far = (View.Max[Axis] - From[Axis]) / Delta[Axis];
				if (Near > Far)
				{
					Swap(Near, Far);
				}
				StartFraction = FMath::Max(StartFraction, Near);
				EndFraction = FMath::Min(EndFraction, Far);
				if (EndFraction <= StartFraction)
				{
					return false;
				}
			}

			Entry = From + Delta * StartFraction;
			Exit = From + Delta * EndFraction;
			return true;
		}

		bool SegmentOverlaps(const FVector2D& From, const FVector2D& To, const FBox2D& View)
		{
			FVector2D Entry, Exit;
			return ClipSegment(From, To, View, Entry, Exit);
		}

		struct FIngressChevron
		{
			FVector2D Left;
			FVector2D Tip;
			FVector2D Right;
			double DistanceSquared = 0.0;
		};

		bool PlaceIngressChevron(const FVector2D& From, const FVector2D& To, const FBox2D& View,
			const FVector2D& Player, double Unit, FIngressChevron& Arrow)
		{
			// Leave room for both wings at corners and for the HUD stroke around the shape.
			const FVector2D Inset(24.0 * Unit, 24.0 * Unit);
			const FBox2D SafeView(View.Min + Inset, View.Max - Inset);
			if (ContainsPoint(View, From) || SafeView.Min.X >= SafeView.Max.X || SafeView.Min.Y >= SafeView.Max.Y)
			{
				return false;
			}

			FVector2D Entry, Exit;
			if (!ClipSegment(From, To, SafeView, Entry, Exit))
			{
				return false;
			}
			const FVector2D Inward = Exit - Entry;
			const double Length = Inward.Size();
			if (Length < 9.0 * Unit)
			{
				return false;
			}

			const FVector2D Forward = Inward / Length;
			const FVector2D Wing = FVector2D(-Forward.Y, Forward.X) * (7.0 * Unit);
			Arrow.Left = Entry + Wing;
			Arrow.Right = Entry - Wing;
			Arrow.Tip = Entry + Forward * FMath::Min(Length, 16.0 * Unit);
			const FVector2D Nearest = FMath::ClosestPointOnSegment2D(Player, Entry, Exit);
			Arrow.DistanceSquared = (Player - Nearest).SizeSquared();
			return true;
		}
	}

	namespace OffscreenIndicators
	{
		struct FEdgeArrow
		{
			FVector2D Tip = FVector2D::ZeroVector;
			FVector2D Left = FVector2D::ZeroVector;
			FVector2D Right = FVector2D::ZeroVector;
			FVector2D LabelAnchor = FVector2D::ZeroVector;
		};

		struct FPlacedEdgeArrow
		{
			FVector2D Tip = FVector2D::ZeroVector;
			FBox2D LabelBox = FBox2D(ForceInit);
			bool bHasLabel = false;
		};

		// Fallback band below the top HUD stack (wave card, boss ability bar and
		// boss warning card). Live play uses the measured HUD stack height; this
		// value only bridges frames before the HUD has laid out.
		inline constexpr double BossTopSafeFraction = WS2::CombatFraming::BossHudTopSafeFraction;
		// The tall boss mesh can reach into the HUD band while its ground anchor
		// is still inside the guide viewport; only anchors in this top fraction
		// of the screen need the live silhouette check.
		inline constexpr double BossGuideSilhouetteBandFraction = 0.35;

		/**
		 * Places a clamped screen-edge arrow for an off-screen target. Targets inside
		 * the viewport get no arrow; corners clamp to the inset frame with the tip
		 * pointing outward along the target direction.
		 */
		bool PlaceEdgeArrow(const FVector2D& Target, const FBox2D& View, double Unit, FEdgeArrow& Out)
		{
			if (View.Min.X >= View.Max.X || View.Min.Y >= View.Max.Y || Target.ContainsNaN())
			{
				return false;
			}
			if (FMath::IsWithinInclusive(Target.X, View.Min.X, View.Max.X)
				&& FMath::IsWithinInclusive(Target.Y, View.Min.Y, View.Max.Y))
			{
				return false;
			}
			const FVector2D Center = (View.Min + View.Max) * 0.5;
			const FVector2D Half = (View.Max - View.Min) * 0.5;
			const double SideInset = FMath::Min(42.0 * Unit, FMath::Min(Half.X, Half.Y) * 0.5);
			// The bottom edge carries the status row and control hint; keep the
			// arrowheads and their labels above that strip instead of on top of it.
			const double BottomInset = FMath::Min(112.0 * Unit, FMath::Min(Half.X, Half.Y) * 0.75);
			const FVector2D SafeMin(View.Min.X + SideInset, View.Min.Y + SideInset);
			const FVector2D SafeMax(View.Max.X - SideInset, View.Max.Y - BottomInset);
			if (SafeMin.X >= SafeMax.X || SafeMin.Y >= SafeMax.Y)
			{
				return false;
			}
			FVector2D Dir = (Target - Center).GetSafeNormal();
			if (Dir.IsNearlyZero())
			{
				Dir = FVector2D(0.0, 1.0);
			}
			double Scale = TNumericLimits<double>::Max();
			if (FMath::Abs(Dir.X) > UE_SMALL_NUMBER)
			{
				const double BoundX = Dir.X > 0.0 ? SafeMax.X : SafeMin.X;
				Scale = FMath::Min(Scale, (BoundX - Center.X) / Dir.X);
			}
			if (FMath::Abs(Dir.Y) > UE_SMALL_NUMBER)
			{
				const double BoundY = Dir.Y > 0.0 ? SafeMax.Y : SafeMin.Y;
				Scale = FMath::Min(Scale, (BoundY - Center.Y) / Dir.Y);
			}
			if (Scale == TNumericLimits<double>::Max() || Scale <= 0.0)
			{
				return false;
			}
			Out.Tip = Center + Dir * Scale;
			const FVector2D Base = Out.Tip - Dir * (18.0 * Unit);
			const FVector2D Side(-Dir.Y, Dir.X);
			Out.Left = Base + Side * (9.0 * Unit);
			Out.Right = Base - Side * (9.0 * Unit);
			Out.LabelAnchor = Center + Dir * FMath::Max(0.0, Scale - (34.0 * Unit));
			return true;
		}

		/** Estimated label box used to keep edge-arrow labels apart before Slate paints them. */
		FBox2D EdgeArrowLabelBox(const FEdgeArrow& Arrow, const FString& Label, double Unit)
		{
			if (Label.IsEmpty())
			{
				return FBox2D(ForceInit);
			}
			// Bold HUD caps run wider than a plain glyph grid; overestimate so the
			// painted labels keep a visible gap instead of touching on the edge.
			const double Height = 30.0 * Unit;
			const double Width = FMath::Max(26.0 * Unit, Label.Len() * 18.5 * Unit + 12.0 * Unit);
			const FVector2D Anchor = Arrow.LabelAnchor;
			return FBox2D(FVector2D(Anchor.X - Width * 0.5, Anchor.Y - Height), FVector2D(Anchor.X + Width * 0.5, Anchor.Y));
		}

		/** Moves an already placed edge arrow along its edge without changing its direction. */
		bool ShiftEdgeArrowOnEdge(const FEdgeArrow& Base, const FBox2D& View, double Unit, double Along, FEdgeArrow& Out)
		{
			const FVector2D Half = (View.Max - View.Min) * 0.5;
			const double SideInset = FMath::Min(42.0 * Unit, FMath::Min(Half.X, Half.Y) * 0.5);
			const double BottomInset = FMath::Min(112.0 * Unit, FMath::Min(Half.X, Half.Y) * 0.75);
			const double Epsilon = 1.5;
			int32 Edge = INDEX_NONE;
			if (FMath::Abs(Base.Tip.Y - (View.Max.Y - BottomInset)) <= Epsilon) Edge = 1;
			else if (FMath::Abs(Base.Tip.Y - (View.Min.Y + SideInset)) <= Epsilon) Edge = 0;
			else if (FMath::Abs(Base.Tip.X - (View.Max.X - SideInset)) <= Epsilon) Edge = 3;
			else if (FMath::Abs(Base.Tip.X - (View.Min.X + SideInset)) <= Epsilon) Edge = 2;
			if (Edge == INDEX_NONE)
			{
				return false;
			}
			const FVector2D Delta = (Edge <= 1) ? FVector2D(Along, 0.0) : FVector2D(0.0, Along);
			Out = Base;
			Out.Tip += Delta;
			Out.Left += Delta;
			Out.Right += Delta;
			Out.LabelAnchor += Delta;
			const double EdgeMargin = 26.0 * Unit;
			if (Edge <= 1)
			{
				return Out.Tip.X >= View.Min.X + EdgeMargin && Out.Tip.X <= View.Max.X - EdgeMargin;
			}
			return Out.Tip.Y >= View.Min.Y + EdgeMargin && Out.Tip.Y <= View.Max.Y - EdgeMargin;
		}

		/**
		 * Keeps arrowheads and labels apart by sliding an arrow along its screen edge
		 * until its label box no longer overlaps a neighbour. Returns false when no
		 * free slot exists so a lower-priority arrow is dropped instead of stacked.
		 */
		bool ResolveEdgeArrowSlot(const FEdgeArrow& Base, const FBox2D& View, double Unit, const FString& Label,
			TArray<FPlacedEdgeArrow>& Placed, FEdgeArrow& Out)
		{
			const double Step = 6.0 * Unit;
			const int32 MaxSteps = 200;
			const double Pad = 6.0 * Unit;
			const double TipGap = 26.0 * Unit;
			const double TipHalf = 12.0 * Unit;
			const double ViewMargin = 5.0 * Unit;
			const auto Overlap = [](const FBox2D& A, const FBox2D& B)
			{
				return A.Min.X <= B.Max.X && A.Max.X >= B.Min.X && A.Min.Y <= B.Max.Y && A.Max.Y >= B.Min.Y;
			};
			const auto Try = [&](double Along, FEdgeArrow& Candidate) -> bool
			{
				if (!ShiftEdgeArrowOnEdge(Base, View, Unit, Along, Candidate))
				{
					return false;
				}
				const FBox2D CandidateBox = EdgeArrowLabelBox(Candidate, Label, Unit);
				if (Label.IsEmpty()
					&& (Candidate.Tip.X < View.Min.X + TipHalf || Candidate.Tip.X > View.Max.X - TipHalf
						|| Candidate.Tip.Y < View.Min.Y + TipHalf || Candidate.Tip.Y > View.Max.Y - TipHalf))
				{
					return false;
				}
				if (!Label.IsEmpty()
					&& (CandidateBox.Min.X < View.Min.X + ViewMargin || CandidateBox.Max.X > View.Max.X - ViewMargin
						|| CandidateBox.Min.Y < View.Min.Y + ViewMargin || CandidateBox.Max.Y > View.Max.Y - ViewMargin))
				{
					return false;
				}
				const FBox2D Inflated(CandidateBox.Min - FVector2D(Pad, Pad), CandidateBox.Max + FVector2D(Pad, Pad));
				for (const FPlacedEdgeArrow& Other : Placed)
				{
					if ((Other.Tip - Candidate.Tip).SizeSquared() < TipGap * TipGap)
					{
						return false;
					}
					if (Other.bHasLabel && !Label.IsEmpty() && Overlap(Inflated, Other.LabelBox))
					{
						return false;
					}
					if (Other.bHasLabel && Label.IsEmpty()
						&& Candidate.Tip.X >= Other.LabelBox.Min.X - TipHalf && Candidate.Tip.X <= Other.LabelBox.Max.X + TipHalf
						&& Candidate.Tip.Y >= Other.LabelBox.Min.Y - TipHalf && Candidate.Tip.Y <= Other.LabelBox.Max.Y + TipHalf)
					{
						return false;
					}
					if (!Label.IsEmpty())
					{
						const FBox2D OtherTipBox(Other.Tip - FVector2D(TipHalf, TipHalf), Other.Tip + FVector2D(TipHalf, TipHalf));
						if (Overlap(Inflated, OtherTipBox))
						{
							return false;
						}
					}
				}
				return true;
			};
			if (Try(0.0, Out))
			{
				FPlacedEdgeArrow& Record = Placed.AddDefaulted_GetRef();
				Record.Tip = Out.Tip;
				Record.bHasLabel = !Label.IsEmpty();
				Record.LabelBox = EdgeArrowLabelBox(Out, Label, Unit);
				return true;
			}
			for (int32 StepIndex = 1; StepIndex <= MaxSteps; ++StepIndex)
			{
				const double Distance = StepIndex * Step;
				if (Try(Distance, Out))
				{
					FPlacedEdgeArrow& Record = Placed.AddDefaulted_GetRef();
					Record.Tip = Out.Tip;
					Record.bHasLabel = !Label.IsEmpty();
					Record.LabelBox = EdgeArrowLabelBox(Out, Label, Unit);
					return true;
				}
				if (Try(-Distance, Out))
				{
					FPlacedEdgeArrow& Record = Placed.AddDefaulted_GetRef();
					Record.Tip = Out.Tip;
					Record.bHasLabel = !Label.IsEmpty();
					Record.LabelBox = EdgeArrowLabelBox(Out, Label, Unit);
					return true;
				}
			}
			return false;
		}

		/** Boss guide arrows follow the tall silhouette when it reaches into the HUD band. */
		FVector2D BossGuideArrowTarget(const FVector2D& AnchorScreen, const FVector2D& SilhouetteTopScreen,
			bool bHasSilhouetteTop, const FBox2D& View)
		{
			return bHasSilhouetteTop && SilhouetteTopScreen.Y < View.Min.Y ? SilhouetteTopScreen : AnchorScreen;
		}
	}

	void BuildBossWarningWorldPaths(const FWS2BossWarning& Warning,
		TFunctionRef<void(TConstArrayView<FVector>, bool, const FVector*)> AddPath)
	{
		const auto Ray = [&](const FVector& From, const FVector& End)
		{
			const FVector Points[] = { From, End };
			AddPath(MakeArrayView(Points), false, nullptr);
		};

		if (Warning.Style == EWS2BossWarningStyle::Charge)
		{
			const FVector End = Warning.Ends[0];
			const FVector Delta = End - Warning.Origin;
			const FVector Forward = Delta.GetSafeNormal2D();
			if (Forward.IsNearlyZero())
			{
				return;
			}
			const FVector Side = FVector(-Forward.Y, Forward.X, 0.0) * Warning.HalfWidth;
			Ray(Warning.Origin + Side, End + Side);
			Ray(Warning.Origin - Side, End - Side);
			constexpr int32 CapSegments = 8;
			for (const bool bEnd : { false, true })
			{
				TArray<FVector, TInlineAllocator<CapSegments + 1>> Cap;
				const FVector Center = bEnd ? End : Warning.Origin;
				const FVector Outward = Forward * (bEnd ? Warning.HalfWidth : -Warning.HalfWidth);
				for (int32 Step = 0; Step <= CapSegments; ++Step)
				{
					const double Angle = PI * Step / CapSegments;
					Cap.Add(Center + Side * FMath::Cos(Angle) + Outward * FMath::Sin(Angle));
				}
				AddPath(Cap, false, nullptr);
			}
			const double ArrowLength = FMath::Min(Delta.Size2D() * 0.12, Warning.HalfWidth * 0.65);
			for (const double Fraction : { 0.46, 0.78 })
			{
				const FVector Tip = Warning.Origin + Delta * Fraction;
				const FVector Base = Tip - Forward * ArrowLength;
				const FVector Chevron[] = { Base + Side * 0.52, Tip, Base - Side * 0.52 };
				AddPath(MakeArrayView(Chevron), true, nullptr);
			}
			return;
		}

		if (Warning.Style == EWS2BossWarningStyle::Cross)
		{
			for (const FVector& End : Warning.Ends)
			{
				Ray(Warning.Origin, End);
			}
			return;
		}

		const bool bFan = Warning.Style == EWS2BossWarningStyle::Fan;
		if (bFan)
		{
			Ray(Warning.Origin, Warning.Ends[0]);
			if (Warning.Ends.Num() > 1)
			{
				Ray(Warning.Origin, Warning.Ends.Last());
			}
		}

		// Every radial or scattered shot gets a mark so an omitted ray cannot
		// look like a gap. Only a fan's interior highlights are abbreviated.
		const int32 Marks = bFan ? FMath::Min(Warning.Ends.Num(), 7) : Warning.Ends.Num();
		const bool bScatter = Warning.Style == EWS2BossWarningStyle::Scatter;
		const bool bHasIngress = BossWarningScreen::SupportsIngress(Warning.Style);
		for (int32 Index = 0; Index < Marks; ++Index)
		{
			const int32 RayIndex = Index * Warning.Ends.Num() / Marks;
			const FVector Delta = Warning.Ends[RayIndex] - Warning.Origin;
			const double Length = Delta.Size2D();
			if (Length <= UE_KINDA_SMALL_NUMBER)
			{
				continue;
			}
			const double Offset = bScatter ? 90.0 + 31.0 * (RayIndex % 3) : 116.0;
			const double Start = FMath::Min(Length * 0.55, Offset);
			const double MarkEnd = FMath::Min(Length, Start + FMath::Clamp(Length * 0.15, 24.0, 64.0));
			const FVector Points[] = { Warning.Origin + Delta * (Start / Length),
				Warning.Origin + Delta * (MarkEnd / Length) };
			AddPath(MakeArrayView(Points), true, bHasIngress ? &Warning.Ends[RayIndex] : nullptr);
		}
	}

	bool GDirectLanJoinAttempted = false;
	bool GTestLinkStarted = false;
	bool GTestPauseStarted = false;
	bool GTestFocusPauseStarted = false;
	// A client that loses its LAN host is returned to the default map as a
	// standalone world by the engine. Remember the networked session so that
	// world can leave with a clear marker (proof mode) or tell the player
	// instead of silently turning the co-op session into a solo run.
	double GLastNetClientAt = 0.0;
	// While a restarted host is being looked for, the client keeps scanning via
	// UDP 7779 instead of quitting. The deadline and the scan counter make the
	// retry bounded and observable in the trace.
	double GReconnectDeadline = 0.0;
	double GReconnectStartedAt = 0.0;
	int32 GReconnectScans = 0;

	class FWS2PackageTrace : public FOutputDevice
	{
	public:
		explicit FWS2PackageTrace(const FString& InPath) : Path(InPath) {}

		virtual void Serialize(const TCHAR* Message, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			const FString Line(Message);
			if (Line.Contains(TEXT("NETVERIFY")) || Line.Contains(TEXT("LOBBY MENU")) ||
				Line.Contains(TEXT("procedural SFX")) || Line.Contains(TEXT("PLAYER JOIN")) ||
				Line.Contains(TEXT("Error")) || Line.Contains(TEXT("Fatal")))
			{
				FString Out = Line;
				Out.Append(LINE_TERMINATOR);
				FFileHelper::SaveStringToFile(Out, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
					&IFileManager::Get(), EFileWrite::FILEWRITE_Append);
			}
		}

	private:
		FString Path;
	};

	TUniquePtr<FWS2PackageTrace> GPackageTrace;

	void EnsurePackageTrace()
	{
		if (GPackageTrace.IsValid())
		{
			return;
		}
		FString TracePath;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2trace="), TracePath) && !TracePath.IsEmpty())
		{
			GPackageTrace = MakeUnique<FWS2PackageTrace>(TracePath);
			GLog->AddOutputDevice(GPackageTrace.Get());
		}
	}

	void TraceNet(const FString& Line)
	{
		WS2PackageTrace::Write(Line);
	}

	bool IsLoopbackIp(const FString& Address)
	{
		return Address.StartsWith(TEXT("127.")) || Address == TEXT("localhost") || Address == TEXT("::1");
	}

	const FString& DirectLanJoinAddress()
	{
		static const FString Address = []
		{
			FString Value;
			if (!FParse::Value(FCommandLine::Get(), TEXT("ws2join="), Value))
			{
				return FString();
			}

			const FString Trimmed = Value.TrimStartAndEnd();
			FString InviteHost;
			int32 InvitePort = 0;
			if (WS2LanInviteCode::Decode(Trimmed, InviteHost, InvitePort))
			{
				return Trimmed;
			}
			FIPv4Address Parsed;
			if (!FIPv4Address::Parse(Value, Parsed) || Parsed.ToString() != Value
				|| Parsed.A == 0 || Parsed.A == 127 || Parsed.A >= 224 || (Parsed.A == 169 && Parsed.B == 254))
			{
				UE_LOG(LogWS2Net, Warning, TEXT("ws2join requires a routable IPv4 address or invite code"));
				return FString();
			}
			return Value;
		}();
		return Address;
	}

	FString NormalizeIp(FString Address)
	{
		Address = Address.TrimStartAndEnd();
		int32 ScopeIndex = INDEX_NONE;
		if (Address.FindChar(TEXT('%'), ScopeIndex))
		{
			Address.LeftInline(ScopeIndex);
		}
		int32 PortIndex = INDEX_NONE;
		if (Address.FindChar(TEXT(':'), PortIndex))
		{
			Address.LeftInline(PortIndex);
		}
		return Address;
	}

	FString ExplicitLanAddress()
	{
		FString Address;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2lanip="), Address))
		{
			Address = NormalizeIp(Address);
			if (!Address.IsEmpty() && Address != TEXT("0.0.0.0"))
			{
				return Address;
			}
		}
		if (FParse::Value(FCommandLine::Get(), TEXT("multihome="), Address))
		{
			Address = NormalizeIp(Address);
			if (!Address.IsEmpty() && Address != TEXT("0.0.0.0"))
			{
				return Address;
			}
		}
		return FString();
	}

	FString LocalLanAddress()
	{
		const FString Explicit = ExplicitLanAddress();
		if (!Explicit.IsEmpty())
		{
			return Explicit;
		}

		ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
		if (!SocketSubsystem)
		{
			return TEXT("127.0.0.1");
		}

		// GetLocalHostAddr() reports the loopback adapter on some Windows setups, so
		// walk the real adapters and take the first routable IPv4 address instead.
		TArray<TSharedPtr<FInternetAddr>> Adapters;
		SocketSubsystem->GetLocalAdapterAddresses(Adapters);
		for (const TSharedPtr<FInternetAddr>& Adapter : Adapters)
		{
			if (!Adapter.IsValid())
			{
				continue;
			}
			FString Text = Adapter->ToString(false);
			int32 ScopeIndex = INDEX_NONE;
			if (Text.FindChar(TEXT('%'), ScopeIndex))
			{
				Text.LeftInline(ScopeIndex);
			}
			if (Text.IsEmpty() || !Text.Contains(TEXT(".")) || Text.Contains(TEXT(":"))
				|| Text.StartsWith(TEXT("127.")) || Text.StartsWith(TEXT("169.254.")))
			{
				continue;
			}
			return Text;
		}

		bool bCanBindAll = false;
		const TSharedRef<FInternetAddr> Address = SocketSubsystem->GetLocalHostAddr(*GLog, bCanBindAll);
		FString Fallback = Address->ToString(false);
		int32 ScopeIndex = INDEX_NONE;
		if (Fallback.FindChar(TEXT('%'), ScopeIndex))
		{
			Fallback.LeftInline(ScopeIndex);
		}
		return Fallback.IsEmpty() ? FString(TEXT("127.0.0.1")) : Fallback;
	}

	struct FWS2LobbyModel
	{
		TArray<FString> HeroIds;
		TArray<FString> HeroNames;
					TArray<FString> ArenaIds;
			TArray<FString> ArenaNames;
			FString ArenaProgress;
			int32 HeroIndex = 0;
		int32 ArenaIndex = 0;
		/** 0 = singleplayer, 1 = multiplayer. See WS2PlayMode. */
		int32 Mode = 0;
		bool bHeroConfirmed = false;
		TWeakPtr<SButton> HeroFocus;
		TArray<TWeakPtr<SButton>> HeroChoices;
		TWeakPtr<SButton> ModeFocus;
		TWeakPtr<SButton> HostFocus;
		FString Address = TEXT("127.0.0.1:7777");
		FString Message;
		FString RelayServer;
		FString RelayPublicServer;
		FString RelayStatus;
		FString LocalInviteCode;
		FString LocalAddress;
		bool bLanDiscovering = false;
		TArray<WS2LanLobbyRules::FLanHost> LanHosts;
	};

	TWeakPtr<FWS2LobbyModel> GCurrentLobby;

	void RefreshLobbyRelayStatus(UWorld* World, const TSharedPtr<FWS2LobbyModel>& Lobby)
	{
		if (!Lobby.IsValid())
		{
			return;
		}
		const WS2NetRelay::FRelaySettings Settings = ResolveConfiguredRelay();
		UWS2RelaySubsystem* Relay = World && World->GetGameInstance()
			? World->GetGameInstance()->GetSubsystem<UWS2RelaySubsystem>() : nullptr;
		Lobby->RelayStatus = Relay
			? Relay->GetStatusText(Settings.bValid, Settings.ConnectionServer, Settings.PublicServer, Settings.bStandard)
			: (Settings.bStandard
				? WS2NetRelay::FormatStandardStatusLine(Settings.PublicServer, TEXT("Standard-Relay voreingestellt · LAN/eigener Relay als Rückfall"))
				: WS2NetRelay::FormatStatusLine(Settings.bValid ? Settings.PublicServer : FString(), FString()));
	}

	constexpr int32 LanGamePort = 7777;

	void LocalLanInviteEndpoint(FString& OutAddress, int32& OutPort)
	{
		OutAddress = LocalLanAddress();
		OutPort = LanGamePort;
#if !UE_BUILD_SHIPPING
		if (WS2LanLobbyNetProof::IsRequested())
		{
			FString BindAddress;
			int32 ProofPort = 0;
			if (FParse::Value(FCommandLine::Get(), TEXT("multihome="), BindAddress) && BindAddress == TEXT("127.0.0.1")
				&& FParse::Value(FCommandLine::Get(), TEXT("Port="), ProofPort) && ProofPort > 0 && ProofPort <= 65535)
			{
				OutAddress = TEXT("127.0.0.1");
				OutPort = ProofPort;
			}
		}
#endif
	}
	constexpr int32 LanDiscoveryPort = 7779;
	const TCHAR* LanDiscoveryRequest = TEXT("WS2_DISCOVER_V1");
	const TCHAR* LanDiscoveryReply = TEXT("WS2_HOST_V1");

	class FWS2LanBeacon
	{
	public:
		FWS2LanBeacon(const FString& InHostIp, int32 InGamePort, const FString& InArena)
			: HostIp(InHostIp), GamePort(InGamePort), Arena(InArena)
		{
		}

		~FWS2LanBeacon()
		{
			Stop();
		}

		bool Start()
		{
			ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
			if (!SocketSubsystem)
			{
				return false;
			}

			FIPv4Address BindAddress(0, 0, 0, 0);
#if !PLATFORM_ANDROID
			if (!HostIp.IsEmpty() && !IsLoopbackIp(HostIp))
			{
				FIPv4Address Parsed;
				if (FIPv4Address::Parse(HostIp, Parsed))
				{
					BindAddress = Parsed;
				}
			}
#endif

			Socket = FUdpSocketBuilder(TEXT("WS2LanBeacon"))
				.AsNonBlocking()
				.BoundToAddress(BindAddress)
				.BoundToPort(LanDiscoveryPort)
				.WithReceiveBufferSize(64 * 1024)
				.Build();
			if (!Socket)
			{
				return false;
			}
			Socket->SetBroadcast(true);
			BroadcastAddress = SocketSubsystem->CreateInternetAddr();
			BroadcastAddress->SetIp(0xFFFFFFFF);
			BroadcastAddress->SetPort(LanDiscoveryPort);
			NextAnnounce = 0.0;
			return true;
		}

		void Stop()
		{
			if (!Socket)
			{
				return;
			}
			Socket->Close();
			if (ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
			{
				SocketSubsystem->DestroySocket(Socket);
			}
			Socket = nullptr;
		}

		void Tick()
		{
			const double Now = FPlatformTime::Seconds();
			if (!Socket)
			{
				// A restarted host can race the old process' 7779 socket. Keep
				// retrying instead of hiding behind a beacon that never answers.
				if (Now >= NextStartAttempt)
				{
					NextStartAttempt = Now + 1.0;
					if (Start())
					{
						WS2PackageTrace::Write(FString::Printf(
							TEXT("LAN ADVERTISE ip=%s gamePort=%d discoveryPort=%d arena=%s started=1 retry=1"),
							*HostIp, GamePort, LanDiscoveryPort, *Arena));
					}
				}
				return;
			}
			// Announce even without a discovery request. A scanner whose own
			// broadcast never reaches this host (or whose reply is dropped on
			// Wi-Fi) still learns the restarted host's new address.
			if (Now >= NextAnnounce)
			{
				NextAnnounce = Now + 2.0;
				Announce();
			}
			ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
			if (!SocketSubsystem)
			{
				return;
			}

			uint8 Buffer[512];
			int32 BytesRead = 0;
			const TSharedRef<FInternetAddr> Sender = SocketSubsystem->CreateInternetAddr();
			while (Socket->RecvFrom(Buffer, sizeof(Buffer), BytesRead, *Sender))
			{
				if (BytesRead <= 0)
				{
					continue;
				}
				const int32 Copy = FMath::Min(BytesRead, static_cast<int32>(sizeof(Buffer)) - 1);
				Buffer[Copy] = 0;
				const FString Request = FString(ANSI_TO_TCHAR(reinterpret_cast<const ANSICHAR*>(Buffer)));
				if (!Request.StartsWith(LanDiscoveryRequest))
				{
					continue;
				}

				const FString Reply = ReplyMessage();
				FTCHARToUTF8 Converter(*Reply);
				int32 Sent = 0;
				Socket->SendTo(reinterpret_cast<const uint8*>(Converter.Get()), Converter.Length(), Sent, *Sender);
			}
		}

	private:
		FString ReplyMessage() const
		{
			return FString::Printf(TEXT("%s %s %d %s"), LanDiscoveryReply, *HostIp, GamePort, *Arena);
		}

		void Announce()
		{
			if (!Socket || !BroadcastAddress.IsValid())
			{
				return;
			}
			const FString Reply = ReplyMessage();
			FTCHARToUTF8 Converter(*Reply);
			int32 Sent = 0;
			Socket->SendTo(reinterpret_cast<const uint8*>(Converter.Get()), Converter.Length(), Sent, *BroadcastAddress);
		}

		FSocket* Socket = nullptr;
		TSharedPtr<FInternetAddr> BroadcastAddress;
		FString HostIp;
		int32 GamePort = LanGamePort;
		FString Arena;
		double NextAnnounce = 0.0;
		double NextStartAttempt = 0.0;
	};

	class FWS2LanDiscovery
	{
	public:
		using FFound = TFunction<void(const FString& HostIp, int32 Port, const FString& Arena)>;
		using FTimeout = TFunction<void()>;

		FWS2LanDiscovery(const FString& InLocalIp, double InWindow, bool bInStopOnFirst, FFound InOnFound, FTimeout InOnTimeout)
			: LocalIp(InLocalIp), Window(InWindow), OnFound(MoveTemp(InOnFound)), OnTimeout(MoveTemp(InOnTimeout)),
			  bStopOnFirst(bInStopOnFirst)
		{
		}

		~FWS2LanDiscovery()
		{
			Stop();
		}

		bool Start()
		{
			ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
			if (!SocketSubsystem)
			{
				return false;
			}

			FIPv4Address BindAddress(0, 0, 0, 0);
			if (!LocalIp.IsEmpty() && !IsLoopbackIp(LocalIp))
			{
				FIPv4Address Parsed;
				if (FIPv4Address::Parse(LocalIp, Parsed))
				{
					BindAddress = Parsed;
				}
			}

			auto BuildSocket = [](const FIPv4Address& Address)
			{
				return FUdpSocketBuilder(TEXT("WS2LanDiscovery"))
					.AsNonBlocking()
					.BoundToAddress(Address)
					.BoundToPort(0)
					.WithReceiveBufferSize(64 * 1024)
					.Build();
			};

			Socket = BuildSocket(BindAddress);
			if (!Socket && BindAddress != FIPv4Address(0, 0, 0, 0))
			{
				Socket = BuildSocket(FIPv4Address(0, 0, 0, 0));
			}
			if (!Socket)
			{
				return false;
			}
			Socket->SetBroadcast(true);

			BroadcastAddress = SocketSubsystem->CreateInternetAddr();
			BroadcastAddress->SetIp(0xFFFFFFFF);
			BroadcastAddress->SetPort(LanDiscoveryPort);
			StartedAt = FPlatformTime::Seconds();
			NextSend = StartedAt;
			SendRequest();
			return true;
		}

		void Stop()
		{
			bFinished = true;
			if (!Socket)
			{
				return;
			}
			Socket->Close();
			if (ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
			{
				SocketSubsystem->DestroySocket(Socket);
			}
			Socket = nullptr;
		}

		void Tick()
		{
			if (!Socket || bFinished)
			{
				return;
			}

			const double Now = FPlatformTime::Seconds();
			if (Now - StartedAt > Window)
			{
				Finish(false);
				return;
			}
			if (Now >= NextSend)
			{
				SendRequest();
				NextSend = Now + 0.5;
			}

			ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
			if (!SocketSubsystem)
			{
				Finish(false);
				return;
			}

			uint8 Buffer[512];
			int32 BytesRead = 0;
			const TSharedRef<FInternetAddr> Sender = SocketSubsystem->CreateInternetAddr();
			while (Socket->RecvFrom(Buffer, sizeof(Buffer), BytesRead, *Sender))
			{
				if (BytesRead <= 0)
				{
					continue;
				}
				const int32 Copy = FMath::Min(BytesRead, static_cast<int32>(sizeof(Buffer)) - 1);
				Buffer[Copy] = 0;
				const FString Reply = FString(ANSI_TO_TCHAR(reinterpret_cast<const ANSICHAR*>(Buffer)));
				FString HostIp;
				int32 Port = 0;
				FString Arena;
				if (!WS2LanLobbyRules::ParseDiscoveryReply(Reply, HostIp, Port, Arena) || IsLoopbackIp(HostIp))
				{
					continue;
				}
				const FString Endpoint = FString::Printf(TEXT("%s:%d"), *HostIp, Port);
				if (SeenHosts.Contains(Endpoint))
				{
					continue;
				}
				SeenHosts.Add(Endpoint);
				if (bStopOnFirst)
				{
					bFinished = true;
					Stop();
				}
				if (OnFound)
				{
					OnFound(HostIp, Port, Arena);
				}
				if (bStopOnFirst)
				{
					return;
				}
			}
		}

		bool IsFinished() const
		{
			return bFinished;
		}

	private:
		void SendRequest()
		{
			if (!Socket || !BroadcastAddress.IsValid())
			{
				return;
			}
			FTCHARToUTF8 Converter(LanDiscoveryRequest);
			int32 Sent = 0;
			Socket->SendTo(reinterpret_cast<const uint8*>(Converter.Get()), Converter.Length(), Sent, *BroadcastAddress);
		}

		void Finish(bool bFound)
		{
			bFinished = true;
			Stop();
			if (!bFound && OnTimeout)
			{
				OnTimeout();
			}
		}

		FSocket* Socket = nullptr;
		TSharedPtr<FInternetAddr> BroadcastAddress;
		FString LocalIp;
		double Window = 20.0;
		FFound OnFound;
		FTimeout OnTimeout;
		double StartedAt = 0.0;
		double NextSend = 0.0;
		TSet<FString> SeenHosts;
		bool bStopOnFirst = false;
		bool bFinished = false;
	};

	TSharedPtr<FWS2LanBeacon> GLanBeacon;
	TSharedPtr<FWS2LanDiscovery> GLanDiscovery;

	void StartLanBeacon(const FString& Arena)
	{
		GLanBeacon.Reset();
		const FString HostIp = LocalLanAddress();
		GLanBeacon = MakeShared<FWS2LanBeacon>(HostIp, LanGamePort, Arena);
		const bool bStarted = GLanBeacon->Start();
		WS2PackageTrace::Write(FString::Printf(
			TEXT("LAN ADVERTISE ip=%s gamePort=%d discoveryPort=%d arena=%s started=%d"),
						*HostIp, LanGamePort, LanDiscoveryPort, *Arena, bStarted ? 1 : 0));
	// Keep a failed beacon: TickLanBeacon retries the bind once a second, so a
	// restarted host still becomes discoverable after a transient bind failure.
}

	void TickLanBeacon()
	{
		if (GLanBeacon.IsValid())
		{
			GLanBeacon->Tick();
		}
	}

	void StopLanDiscovery()
	{
		if (GLanDiscovery.IsValid())
		{
			GLanDiscovery->Stop();
			GLanDiscovery.Reset();
		}
		if (const TSharedPtr<FWS2LobbyModel> Lobby = GCurrentLobby.Pin())
		{
			Lobby->bLanDiscovering = false;
		}
	}

	void StopLanBeacon()
	{
		if (GLanBeacon.IsValid())
		{
			GLanBeacon->Stop();
			GLanBeacon.Reset();
		}
	}

	void TickLanDiscovery()
	{
		if (!GLanDiscovery.IsValid())
		{
			return;
		}
		GLanDiscovery->Tick();
		if (GLanDiscovery->IsFinished())
		{
			GLanDiscovery.Reset();
		}
	}

	class SWS2LiveReadout : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2LiveReadout) : _FontSize(16.f) {}
			SLATE_ARGUMENT(float, FontSize)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			ChildSlot
			[
				SAssignNew(ValueText, STextBlock)
				.Text(FText::FromString(WS2FrameRateMeter::Line()))
				.Font(WS2InterfaceStyle::Font(InArgs._FontSize, false))
				.ColorAndOpacity(WS2InterfaceStyle::Muted)
			];
			RegisterActiveTimer(0.25f, FWidgetActiveTimerDelegate::CreateSP(this, &SWS2LiveReadout::Refresh));
		}

	private:
		EActiveTimerReturnType Refresh(double, float)
		{
			if (ValueText.IsValid())
			{
				ValueText->SetText(FText::FromString(WS2FrameRateMeter::Line()));
			}
			return EActiveTimerReturnType::Continue;
		}

		TSharedPtr<STextBlock> ValueText;
	};

	TSharedRef<SWidget> MakeMusicToggle(UWorld* World, bool bLargeTouchTarget = false)
	{
		return SNew(SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.HAlign(HAlign_Center)
			.ContentPadding(bLargeTouchTarget ? FMargin(24.f, 18.f) : FMargin(4.f, 2.f))
			.AccessibleText(TAttribute<FText>::CreateLambda([]()
			{
				return FText::FromString(UWS2MusicSubsystem::IsMusicEnabled()
					? TEXT("Musik ist an. Musik ausschalten") : TEXT("Musik ist aus. Musik einschalten"));
			}))
			.OnClicked_Lambda([AudioWorld = TWeakObjectPtr<UWorld>(World)]()
			{
				WS2MenuAudio::Play(AudioWorld.Get(), WS2MenuAudio::ECue::Select);
				UWS2MusicSubsystem::SetMusicEnabled(!UWS2MusicSubsystem::IsMusicEnabled());
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text_Lambda([]()
				{
					return FText::FromString(UWS2MusicSubsystem::IsMusicEnabled() ? TEXT("MUSIK AN") : TEXT("MUSIK AUS"));
				})
				.Font_Lambda([bLargeTouchTarget] { return WS2InterfaceStyle::Font(bLargeTouchTarget ? 28.f : 15.f); })
			];
	}

	TSharedRef<SWidget> MakeImpactMotionControl(UWorld* World, bool bLargeTouchTarget = false)
	{
		return SNew(SBox)
			.MinDesiredWidth(bLargeTouchTarget ? 360.f : 176.f)
			[
				SNew(SWS2FocusButton)
					.ButtonStyle(&WS2InterfaceStyle::Button())
				.HAlign(HAlign_Center)
				.ContentPadding(bLargeTouchTarget ? FMargin(24.f, 18.f) : FMargin(4.f, 2.f))
				.AccessibleText(TAttribute<FText>::CreateLambda([]() { return FText::FromString(WS2ImpactMotion::Label()); }))
				.IsEnabled_Lambda([]() { return !WS2ImpactMotion::IsOverridden(); })
				.OnClicked_Lambda([AudioWorld = TWeakObjectPtr<UWorld>(World)]()
				{
					WS2MenuAudio::Play(AudioWorld.Get(), WS2MenuAudio::ECue::Select);
					WS2ImpactMotion::Cycle();
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text_Lambda([]() { return FText::FromString(WS2ImpactMotion::Label()); })
					.Font_Lambda([bLargeTouchTarget] { return WS2InterfaceStyle::Font(bLargeTouchTarget ? 28.f : 15.f); })
				]
			];
	}

	TSharedRef<SWidget> SettingsHeading(const TCHAR* Label, bool bTouch)
	{
		return SNew(STextBlock).Text(FText::FromString(Label)).Justification(ETextJustify::Center)
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 35.f : 22.f); })
			.ColorAndOpacity(WS2InterfaceStyle::Accent);
	}

	/** One titled panel per topic, so the page reads as sections and not as a list. */
	TSharedRef<SWidget> SettingsCard(const TCHAR* Title, const TSharedRef<SWidget>& Body, bool bTouch)
	{
		return SNew(SBorder)
			.BorderImage(WS2InterfaceStyle::Card())
			.Padding(bTouch ? FMargin(26.f, 20.f) : FMargin(18.f, 14.f, 18.f, 12.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 10.f)
				[ SettingsHeading(Title, bTouch) ]
				+ SVerticalBox::Slot().AutoHeight()
				[ Body ]
			];
	}

	const FSliderStyle& VolumeSliderStyle(bool bTouch)
	{
		const auto MakeStyle = [](float Handle, float Track)
		{
			const FSlateRoundedBoxBrush Bar(FLinearColor(.20f, .40f, .48f), Track * .5f, FVector2D(40.f, Track));
			const FSlateRoundedBoxBrush Knob(FLinearColor(.52f, .92f, .96f), Handle * .5f,
				FLinearColor(.07f, .27f, .36f), 1.75f, FVector2D(Handle, Handle));
			const FSlateRoundedBoxBrush Hover(FLinearColor(.76f, 1.f, .98f), Handle * .5f,
				FLinearColor(.15f, .44f, .55f), 1.75f, FVector2D(Handle, Handle));
			return FSliderStyle().SetNormalBarImage(Bar).SetHoveredBarImage(Bar).SetDisabledBarImage(Bar)
				.SetNormalThumbImage(Knob).SetHoveredThumbImage(Hover).SetDisabledThumbImage(Knob).SetBarThickness(Track);
		};
		static const FSliderStyle Touch = MakeStyle(38.f, 11.f);
		static const FSliderStyle Desktop = MakeStyle(22.f, 6.f);
		return bTouch ? Touch : Desktop;
	}

	TSharedRef<SWidget> MakeVolumeRow(UWorld* World, const TCHAR* Label, WS2Settings::EVolume Channel, bool bTouch)
	{
		const FText Caption = FText::FromString(Label);
		const FString LabelText(Label);
		const float TextSize = bTouch ? 30.f : 16.f;
		const TSharedRef<double> LastSoundAt = MakeShared<double>(-1.0);
		const TWeakObjectPtr<UWorld> AudioWorld(World);
		return SNew(SBox).MinDesiredHeight(bTouch ? 86.f : 40.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(bTouch ? 270.f : 144.f)
					[
						SNew(STextBlock).Text(Caption)
						.Font_Lambda([TextSize] { return WS2InterfaceStyle::Font(TextSize); })
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(15.f, 0.f)
				[
					SNew(SSlider)
					.Style(&VolumeSliderStyle(bTouch))
					.AccessibleText(TAttribute<FText>::CreateLambda([LabelText, Channel]()
					{
						return FText::FromString(FString::Printf(TEXT("%s, %d Prozent"), *LabelText,
							FMath::RoundToInt(100.f * WS2Settings::Level(Channel))));
					}))
					.Value_Lambda([Channel] { return WS2Settings::Level(Channel); })
					.StepSize(0.05f)
					.OnValueChanged_Lambda([Channel, AudioWorld, LastSoundAt](float Level)
					{
						const float Previous = WS2Settings::Level(Channel);
						WS2Settings::SetLevel(Channel, Level);
						if (WS2Settings::Level(Channel) != Previous)
						{
							WS2Settings::Save();
						}
						const double Now = FPlatformTime::Seconds();
						if (WS2Settings::Level(Channel) != Previous && (*LastSoundAt < 0.0 || Now - *LastSoundAt >= 0.15))
						{
							if (Channel == WS2Settings::EVolume::Music)
							{
								WS2MenuAudio::PlayWithGain(AudioWorld.Get(), WS2MenuAudio::ECue::Reward,
									WS2Settings::MusicGain() * 0.75f);
							}
							else
							{
								WS2MenuAudio::Play(AudioWorld.Get(), WS2MenuAudio::ECue::Select);
							}
							*LastSoundAt = Now;
						}
					})
					.OnMouseCaptureEnd(FSimpleDelegate::CreateStatic(&WS2Settings::Save))
					.OnControllerCaptureEnd(FSimpleDelegate::CreateStatic(&WS2Settings::Save))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(bTouch ? 180.f : 83.f)
					[
						SNew(STextBlock)
						.Text_Lambda([Channel]
						{
							return FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt(100.f * WS2Settings::Level(Channel))));
						})
						.Font_Lambda([TextSize] { return WS2InterfaceStyle::Font(TextSize); })
						.Justification(ETextJustify::Right)
					]
				]
			];
	}

	const TCHAR* ColorVisionLabel(EColorVisionDeficiency Mode)
	{
		switch (Mode)
		{
		case EColorVisionDeficiency::Protanope: return TEXT("Rot-Sehschwäche");
		case EColorVisionDeficiency::Deuteranope: return TEXT("Grün-Sehschwäche");
		case EColorVisionDeficiency::Tritanope: return TEXT("Blau-Sehschwäche");
		default: return TEXT("Standard");
		}
	}

	TSharedRef<SWidget> MakeSettingControl(UWorld* World, TAttribute<FText> Text, FSimpleDelegate OnActivate, bool bTouch,
		TAttribute<bool> Enabled = TAttribute<bool>(true))
	{
		return SNew(SWS2FocusButton).ButtonStyle(&WS2InterfaceStyle::Button()).HAlign(HAlign_Fill)
			.ContentPadding(bTouch ? FMargin(26.f, 30.f) : FMargin(12.f, 10.f))
			.IsEnabled(Enabled)
			.AccessibleText(Text)
			.OnClicked_Lambda([OnActivate, AudioWorld = TWeakObjectPtr<UWorld>(World)]
			{
				WS2MenuAudio::Play(AudioWorld.Get(), WS2MenuAudio::ECue::Select);
				OnActivate.ExecuteIfBound();
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(Text)
				.Justification(ETextJustify::Center)
				.AutoWrapText(true)
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 30.f : 16.f); })
			];
	}

#if PLATFORM_WINDOWS
	TSharedRef<SWidget> MakeDisplayModeControl(UWorld* World, bool bTouch)
	{
		return SNew(SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.HAlign(HAlign_Center)
			.IsEnabled_Lambda([] { return GEngine && GEngine->GetGameUserSettings(); })
			.OnClicked_Lambda([AudioWorld = TWeakObjectPtr<UWorld>(World)]()
			{
				WS2MenuAudio::Play(AudioWorld.Get(), WS2MenuAudio::ECue::Select);
				if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
				{
					const EWindowMode::Type Mode = Settings->GetFullscreenMode() == EWindowMode::Windowed
						? EWindowMode::WindowedFullscreen : EWindowMode::Windowed;
					Settings->SetFullscreenMode(Mode);
					Settings->ApplyResolutionSettings(false);
					Settings->ConfirmVideoMode();
					Settings->SaveSettings();
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text_Lambda([]()
				{
					const UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
					return FText::FromString(Settings && Settings->GetFullscreenMode() != EWindowMode::Windowed
						? TEXT("ANZEIGE: VOLLBILD") : TEXT("ANZEIGE: FENSTER"));
				})
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 29.f : 15.f); })
			];
	}

	TSharedRef<SWidget> MakeVSyncControl(UWorld* World, bool bTouch)
	{
		return MakeSettingControl(World,
			TAttribute<FText>::CreateLambda([]()
			{
				const UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
				return FText::FromString(FString::Printf(TEXT("V-Sync  ·  %s"),
					Settings && Settings->IsVSyncEnabled() ? TEXT("AN") : TEXT("AUS")));
			}),
			FSimpleDelegate::CreateLambda([]()
			{
				WS2VideoOptions::ToggleVSync();
			}), bTouch);
	}

	TSharedRef<SWidget> MakeFrameLimitControl(UWorld* World, bool bTouch)
	{
		return MakeSettingControl(World,
			TAttribute<FText>::CreateLambda([]()
			{
				const UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
				const float Limit = Settings ? Settings->GetFrameRateLimit() : 0.f;
				return FText::FromString(Limit <= 0.f
					? TEXT("Bildrate  ·  UNBEGRENZT")
					: FString::Printf(TEXT("Bildrate  ·  %d FPS"), FMath::RoundToInt(Limit)));
			}),
			FSimpleDelegate::CreateLambda([]()
			{
				WS2VideoOptions::CycleFrameLimit();
			}), bTouch);
	}
#endif

	// Graphics options that work on Windows and Android alike. Every click
	// applies and saves through WS2VideoOptions, so the next start reads it.
	TSharedRef<SWidget> MakeQualityControl(UWorld* World, bool bTouch)
	{
		return MakeSettingControl(World,
			TAttribute<FText>::CreateLambda([]()
			{
				const UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr;
				const int32 Level = User ? WS2VideoOptions::QualityLevel(User) : 2;
				return FText::FromString(FString::Printf(TEXT("Qualität  ·  %s"), WS2VideoOptions::QualityLabel(Level)));
			}),
			FSimpleDelegate::CreateLambda([]() { WS2VideoOptions::CycleQuality(); }), bTouch);
	}

	TSharedRef<SWidget> MakeResolutionScaleControl(UWorld* World, bool bTouch)
	{
		return MakeSettingControl(World,
			TAttribute<FText>::CreateLambda([]()
			{
				return FText::FromString(FString::Printf(TEXT("Render-Skalierung  ·  %d %%"),
					WS2VideoOptions::ResolutionScalePercent()));
			}),
			FSimpleDelegate::CreateLambda([]() { WS2VideoOptions::CycleResolutionScale(); }), bTouch);
	}

	TSharedRef<SWidget> MakePixelFilterControl(UWorld* World, bool bTouch)
	{
		return MakeSettingControl(World,
			TAttribute<FText>::CreateLambda([]()
			{
				return FText::FromString(FString::Printf(TEXT("Pixelfilter  ·  %s"),
					WS2VideoOptions::IsPixelFilterEnabled() ? TEXT("AN") : TEXT("AUS")));
			}),
			FSimpleDelegate::CreateLambda([]() { WS2VideoOptions::TogglePixelFilter(); }), bTouch);
	}

	TSharedRef<SWidget> MakeEffectDensityControl(UWorld* World, bool bTouch)
	{
		return MakeSettingControl(World,
			TAttribute<FText>::CreateLambda([]()
			{
				return FText::FromString(FString::Printf(TEXT("Effektdichte  ·  %s"), WS2EffectDensity::Label()));
			}),
			FSimpleDelegate::CreateLambda([]() { WS2EffectDensity::Cycle(); }), bTouch);
	}

	TSharedRef<SWidget> MakeAutoQualityControl(UWorld* World, bool bTouch)
	{
		return MakeSettingControl(World,
			TAttribute<FText>::CreateLambda([]()
			{
				return FText::FromString(FString::Printf(TEXT("Auto-Qualität  ·  %s"),
					WS2AutoQuality::Enabled() ? TEXT("AN · ZIEL 60 FPS") : TEXT("AUS")));
			}),
			FSimpleDelegate::CreateLambda([]() { WS2AutoQuality::Toggle(); }), bTouch);
	}

	// Portrait regions from the existing title illustration. A monogram is used
	// for characters not depicted in that artwork; it never pretends that a
	// different person's picture is the selected hero.
	struct FHeroCardPortraits
	{
		TStrongObjectPtr<UTexture2D> Texture;
		TMap<FString, TUniquePtr<FSlateImageBrush>> Brushes;

		FHeroCardPortraits()
		{
			Texture.Reset(FImageUtils::ImportFileAsTexture2D(FPaths::Combine(
				FPaths::ProjectContentDir(), TEXT("Data/BirthdaySkyline_Marleen.png"))));
			if (!Texture.IsValid()) { return; }
			auto Add = [this](const TCHAR* Id, float X1, float Y1, float X2, float Y2)
			{
				TUniquePtr<FSlateImageBrush> Brush = MakeUnique<FSlateImageBrush>(Texture.Get(), FVector2D(64.f, 64.f));
				Brush->SetUVRegion(FBox2D(FVector2D(X1 / 1670.f, Y1 / 941.f), FVector2D(X2 / 1670.f, Y2 / 941.f)));
				Brushes.Add(Id, MoveTemp(Brush));
			};
			Add(TEXT("leonidas"), 1228, 460, 1370, 605);
			Add(TEXT("sylvia"), 1430, 367, 1560, 500);
			Add(TEXT("sebbo"), 1000, 390, 1130, 522);
			Add(TEXT("ulrike"), 1200, 245, 1330, 378);
			Add(TEXT("jasmin"), 505, 465, 630, 592);
			Add(TEXT("marleen"), 705, 395, 830, 522);
		}

		const FSlateBrush* Find(const FString& Id) const
		{
			const TUniquePtr<FSlateImageBrush>* Brush = Brushes.Find(Id);
			return Brush ? Brush->Get() : nullptr;
		}
	};

	TSharedRef<SWidget> MakeLobbyMenu(UWorld* World, const TSharedPtr<FWS2LobbyModel>& Lobby, WS2PlayMode::EMode Mode,
		TFunction<void()> OnSolo, TFunction<void()> OnHost, TFunction<void()> OnRelayHost, TFunction<void(const FString&)> OnJoin,
		TFunction<void()> OnDiscover, FSimpleDelegate OnBack, TSharedPtr<SButton>& InitialFocus)
	{
		Lobby->Mode = Mode == WS2PlayMode::EMode::Multiplayer ? 1 : 0;
		const FLinearColor Accent = WS2InterfaceStyle::Accent;
		const FLinearColor Muted = WS2InterfaceStyle::Muted;
		const FLinearColor Value(0.94f, 0.97f, 1.f, 1.f);
		const bool bTouch = UseMobileTouchLayout();
		const FMargin ButtonPadding = bTouch ? FMargin(24.f, 28.f) : FMargin(13.f, 9.f);
		const float HelperSize = bTouch ? 26.f : 16.f;
		const float ButtonSize = bTouch ? 34.f : 18.f;
		// At 135% text scale a label and a text field no longer fit on one touch
		// row. Touch stacks them; desktop keeps the compact row.
		const auto MakeAdaptiveField = [bTouch, HelperSize, Muted](const FString& Label, TSharedRef<SWidget> Input) -> TSharedRef<SWidget>
		{
			if (bTouch)
			{
				return SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(Label))
						.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false); })
						.ColorAndOpacity(Muted)
						.AutoWrapText(true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
					[
						Input
					];
			}
			return SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(STextBlock).Text(FText::FromString(Label))
					.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false); })
					.ColorAndOpacity(Muted)
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					Input
				];
		};
		const auto MakeRelayServerInput = [Lobby, bTouch, ButtonSize, AudioWorld = TWeakObjectPtr<UWorld>(World)]() -> TSharedRef<SWidget>
		{
			return SNew(SEditableTextBox)
				.Text_Lambda([Lobby]() { return FText::FromString(Lobby->RelayServer); })
				.OnTextChanged_Lambda([Lobby, AudioWorld](const FText& Text)
				{
					Lobby->RelayServer = Text.ToString().TrimStartAndEnd();
					StoreRelayServer(Lobby->RelayServer);
					RefreshLobbyRelayStatus(AudioWorld.Get(), Lobby);
				})
				.HintText(FText::FromString(bTouch ? TEXT("leer = Standard-Relay") : TEXT("leer = Standard-Relay · eigener: host:port, z.B. 127.0.0.1:7780")))
				.Font(WS2InterfaceStyle::Font(ButtonSize, false, false))
				.Padding(bTouch ? FMargin(14.f, 10.f) : FMargin(4.f));
		};
		const auto MakeRelayPublicInput = [Lobby, bTouch, ButtonSize, AudioWorld = TWeakObjectPtr<UWorld>(World)]() -> TSharedRef<SWidget>
		{
			return SNew(SEditableTextBox)
				.Text_Lambda([Lobby]() { return FText::FromString(Lobby->RelayPublicServer); })
				.OnTextChanged_Lambda([Lobby, AudioWorld](const FText& Text)
				{
					Lobby->RelayPublicServer = Text.ToString().TrimStartAndEnd();
					StoreRelayPublicServer(Lobby->RelayPublicServer);
					RefreshLobbyRelayStatus(AudioWorld.Get(), Lobby);
				})
				.HintText(FText::FromString(bTouch ? TEXT("leer = wie RELAY-SERVER") : TEXT("öffentlich für Link, z.B. 203.0.113.5:26950 (leer = wie RELAY-SERVER)")))
				.Font(WS2InterfaceStyle::Font(ButtonSize, false, false))
				.Padding(bTouch ? FMargin(14.f, 10.f) : FMargin(4.f));
		};
		const auto MakeStandardRelayButton = [Lobby, ButtonSize, ButtonPadding, AudioWorld = TWeakObjectPtr<UWorld>(World)]() -> TSharedRef<SWidget>
		{
			return SNew(SWS2FocusButton)
				.ButtonStyle(&WS2InterfaceStyle::Button())
				.HAlign(HAlign_Center)
				.ContentPadding(ButtonPadding)
				.AccessibleText(FText::FromString(TEXT("Standard-Relay verwenden und eigene Relay-Felder leeren")))
				.OnClicked_Lambda([Lobby, AudioWorld]()
				{
					Lobby->RelayServer.Reset();
					Lobby->RelayPublicServer.Reset();
					StoreRelayServer(FString());
					StoreRelayPublicServer(FString());
					WS2MenuAudio::Play(AudioWorld.Get(), WS2MenuAudio::ECue::Select);
					RefreshLobbyRelayStatus(AudioWorld.Get(), Lobby);
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("STANDARD-RELAY VERWENDEN")))
					.Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
				];
		};
		const auto MakeAddressInput = [Lobby, bTouch, ButtonSize]() -> TSharedRef<SWidget>
		{
			return SNew(SEditableTextBox)
				.Text_Lambda([Lobby]() { return FText::FromString(Lobby->Address); })
				.OnTextChanged_Lambda([Lobby](const FText& Text) { Lobby->Address = Text.ToString(); })
				.HintText(FText::FromString(bTouch ? TEXT("Code, IP oder Relay-Link") : TEXT("Einladungscode, IP:Port oder Relay-Code")))
				.Font(WS2InterfaceStyle::Font(ButtonSize, false, false))
				.Padding(bTouch ? FMargin(18.f, 16.f) : FMargin(4.f));
		};
		const auto MakeJoinButton = [Lobby, OnJoin, ButtonSize, ButtonPadding]() -> TSharedRef<SWidget>
		{
			return SNew(SWS2FocusButton)
				.ButtonStyle(&WS2InterfaceStyle::Button())
				.HAlign(HAlign_Center)
				.ContentPadding(ButtonPadding)
				.AccessibleText(FText::FromString(TEXT("Mit Einladungscode oder Adresse verbinden")))
				.OnClicked_Lambda([Lobby, OnJoin]() { OnJoin(Lobby->Address); return FReply::Handled(); })
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("VERBINDEN")))
					.Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
				];
		};
		const auto MakeLanSearchButton = [Lobby, OnDiscover, ButtonSize, ButtonPadding]() -> TSharedRef<SWidget>
		{
			return SNew(SWS2FocusButton)
				.ButtonStyle(&WS2InterfaceStyle::Button())
				.HAlign(HAlign_Center)
				.ContentPadding(ButtonPadding)
				.IsEnabled_Lambda([Lobby]() { return !Lobby->bLanDiscovering; })
				.AccessibleText(TAttribute<FText>::CreateLambda([Lobby]()
				{
					return FText::FromString(Lobby->bLanDiscovering ? TEXT("LAN-Suche läuft") : TEXT("Im LAN nach Runden suchen"));
				}))
				.OnClicked_Lambda([OnDiscover]() { OnDiscover(); return FReply::Handled(); })
				[
					SNew(STextBlock)
					.Text_Lambda([Lobby]() { return FText::FromString(WS2LanLobbyRules::LanSearchButtonLabel(Lobby->bLanDiscovering)); })
					.Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
				];
		};
		FString ProjectVersion;
		GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), ProjectVersion, GGameIni);

		const TSharedRef<SUniformGridPanel> HeroGrid = SNew(SUniformGridPanel)
			.SlotPadding(bTouch ? FMargin(6.f) : FMargin(3.f));
		// Desktop shows the full roster; touch uses pages of two rows so each
		// portrait and hit target stays usable without shrinking the entire UI.
		const int32 Columns = 5;
		const int32 PageSize = bTouch ? 10 : FMath::Max(1, Lobby->HeroIds.Num());
		const int32 PageCount = FMath::Max(1, FMath::DivideAndRoundUp(Lobby->HeroIds.Num(), PageSize));
		const TSharedRef<int32> HeroPage = MakeShared<int32>(Lobby->HeroIndex / PageSize);
		TSharedPtr<SButton> PreviousHeroPage;
		TSharedPtr<SButton> NextHeroPage;
		TArray<TSharedPtr<SButton>> HeroChoices;
		Lobby->HeroChoices.Reset();
		for (int32 Index = 0; Index < Lobby->HeroIds.Num(); ++Index)
		{
			const WS2::FHeroDef* Hero = WS2::FDatabase::Get().FindHero(Lobby->HeroIds[Index]);
			const FString Name = Hero ? Hero->Name : Lobby->HeroIds[Index];
			const float CardNameSize = bTouch ? 24.f : 15.f;
			const float PortraitSize = bTouch ? 70.f : 44.f;
			static FHeroCardPortraits Portraits;
			const FSlateBrush* Portrait = Portraits.Find(Lobby->HeroIds[Index]);
			const FString Initial = Name.IsEmpty() ? TEXT("?") : Name.Left(1).ToUpper();
			const TSharedRef<SWidget> PortraitWidget = Portrait
				? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Portrait))
				: StaticCastSharedRef<SWidget>(SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(0.06f, 0.18f, 0.22f, 1.f))
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[ SNew(STextBlock).Text(FText::FromString(Initial))
						.Font_Lambda([CardNameSize] { return WS2InterfaceStyle::Font(CardNameSize); }).ColorAndOpacity(Accent) ]);
			TSharedPtr<SButton> Choice;
			HeroGrid->AddSlot((Index % PageSize) % Columns, (Index % PageSize) / Columns)
			[
				SNew(SBorder)
				.Visibility_Lambda([HeroPage, Index, PageSize]
				{
					return Index / PageSize == *HeroPage ? EVisibility::Visible : EVisibility::Collapsed;
				})
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor_Lambda([Lobby, Index]() -> FSlateColor
				{
					return Lobby->HeroIndex == Index
						? FLinearColor(0.93f, 0.80f, 0.56f, 1.f) : FLinearColor::Transparent;
				})
				.Padding(3.f)
				[
				SAssignNew(Choice, SWS2FocusButton)
				.ButtonStyle(&WS2InterfaceStyle::Button())
				.ContentPadding(bTouch ? FMargin(5.f, 8.f) : FMargin(4.f, 4.f))
				.HAlign(HAlign_Fill)
				.OnClicked_Lambda([Lobby, Index, AudioWorld = TWeakObjectPtr<UWorld>(World)]()
				{
					Lobby->HeroIndex = Index;
					if (Lobby->HeroChoices.IsValidIndex(Index)) { Lobby->HeroFocus = Lobby->HeroChoices[Index]; }
					WS2MenuAudio::Play(AudioWorld.Get(), WS2MenuAudio::ECue::Select);
					return FReply::Handled();
				})
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ SNew(SBox).WidthOverride(PortraitSize).HeightOverride(PortraitSize)[ PortraitWidget ] ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
					[
						SNew(SScaleBox).Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
						.HAlign(HAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(Name))
							.Font_Lambda([CardNameSize] { return WS2InterfaceStyle::Font(CardNameSize); })
							.ColorAndOpacity(Value)
						]
					]
				]
				]
			];
			HeroChoices.Add(Choice);
			Lobby->HeroChoices.Add(Choice);
			if (Index == Lobby->HeroIndex)
			{
				InitialFocus = Choice;
				Lobby->HeroFocus = Choice;
			}
		}
					TSharedPtr<SButton> ModeButton;



		TSharedPtr<SButton> HostFocus;
		TSharedPtr<SButton> ConfirmFocus;
		const TSharedRef<SWidget> Preview =
			SNew(SBorder)
			.BorderImage(WS2InterfaceStyle::Panel())
			.Padding(bTouch ? 6.f : 3.f)
			[
				SNew(SWS2HeroPreview)
				.World(World)
				.TouchLayout(bTouch)
				.HeroId_Lambda([Lobby]() -> FString
				{
					return Lobby->HeroIds.IsValidIndex(Lobby->HeroIndex) ? Lobby->HeroIds[Lobby->HeroIndex] : FString();
				})
			];

		const auto ResolveHostArena = [](const FString& ArenaId) -> FString
		{
			if (ArenaId.IsEmpty())
			{
				return FString(TEXT("Wiesbaden"));
			}
			WS2::FDatabase& HostDb = WS2::FDatabase::Get();
			if (const WS2::FArenaDef* Arena = HostDb.FindArena(ArenaId))
			{
				return Arena->Name;
			}
			return ArenaId;
		};
		const auto MakeHostRow = [Lobby, OnJoin, ButtonSize, ButtonPadding, ResolveHostArena](int32 Index) -> TSharedRef<SWidget>
		{
			return SNew(SWS2FocusButton)
				.ButtonStyle(&WS2InterfaceStyle::Button())
				.HAlign(HAlign_Fill)
				.ContentPadding(ButtonPadding)
				.Visibility_Lambda([Lobby, Index]()
				{
					return Lobby->LanHosts.IsValidIndex(Index) ? EVisibility::Visible : EVisibility::Collapsed;
				})
				.AccessibleText(TAttribute<FText>::CreateLambda([Lobby, Index, ResolveHostArena]()
				{
					if (!Lobby->LanHosts.IsValidIndex(Index))
					{
						return FText::GetEmpty();
					}
					const WS2LanLobbyRules::FLanHost& Host = Lobby->LanHosts[Index];
					return FText::FromString(WS2LanLobbyRules::FormatLanHostAccessibleLabel(Host.Address, ResolveHostArena(Host.Arena)));
				}))
				.OnClicked_Lambda([Lobby, OnJoin, Index]()
				{
					if (Lobby->LanHosts.IsValidIndex(Index))
					{
						Lobby->Address = Lobby->LanHosts[Index].Address;
						OnJoin(Lobby->Address);
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text_Lambda([Lobby, Index, ResolveHostArena]()
					{
						if (!Lobby->LanHosts.IsValidIndex(Index))
						{
							return FText::GetEmpty();
						}
						const WS2LanLobbyRules::FLanHost& Host = Lobby->LanHosts[Index];
						return FText::FromString(WS2LanLobbyRules::FormatLanHostLabel(Host.Address, ResolveHostArena(Host.Arena)));
					})
					.Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
				];
		};
		const TSharedRef<SUniformGridPanel> HostGrid = SNew(SUniformGridPanel)
			.SlotPadding(FMargin(3.f));
		for (int32 Index = 0; Index < WS2LanLobbyRules::MaxLanHosts; ++Index)
		{
			HostGrid->AddSlot(0, Index)
			[
				MakeHostRow(Index)
			];
		}
		const TSharedRef<SVerticalBox> HostListBox = SNew(SVerticalBox)
			.Visibility_Lambda([Lobby]() { return Lobby->LanHosts.Num() > 0 ? EVisibility::Visible : EVisibility::Collapsed; })
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 2.f)
			[
				SNew(STextBlock)
				.Text_Lambda([Lobby]() { return FText::FromString(WS2LanLobbyRules::FormatLanHostHeading(Lobby->LanHosts.Num())); })
				.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize); })
				.ColorAndOpacity(Muted)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				HostGrid
			];

		const TSharedRef<SWidget> Form =
			SNew(SBox)
			.WidthOverride(bTouch ? 930.f : 620.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Justification(ETextJustify::Center)
					.Text(FText::FromString(TEXT("SPIELFIGUR")))
					.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize); })
					.ColorAndOpacity(Accent)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 8.f)
				[
					SNew(STextBlock)
					.Text_Lambda([Lobby]()
					{
						return Lobby->HeroNames.IsValidIndex(Lobby->HeroIndex)
							? FText::FromString(Lobby->HeroNames[Lobby->HeroIndex]) : FText::GetEmpty();
					})
					.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 42.f : 29.f); })
					.ColorAndOpacity(Value)
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
				[
					SNew(STextBlock)
					.Visibility_Lambda([Lobby] { return Lobby->bHeroConfirmed ? EVisibility::Collapsed : EVisibility::Visible; })
					.Text(FText::FromString(TEXT("Figur antippen oder auswählen · Vorschau durch Ziehen drehen")))
					.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false); })
					.ColorAndOpacity(Muted)
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox)
					.Visibility_Lambda([Lobby] { return Lobby->bHeroConfirmed ? EVisibility::Collapsed : EVisibility::Visible; })
					[ HeroGrid ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f, 0.f, 0.f)
				[
					SNew(SHorizontalBox)
					.Visibility_Lambda([Lobby, PageCount] { return !Lobby->bHeroConfirmed && PageCount > 1 ? EVisibility::Visible : EVisibility::Collapsed; })
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 4.f, 0.f)
					[
						SAssignNew(PreviousHeroPage, SWS2FocusButton).ButtonStyle(&WS2InterfaceStyle::Button()).HAlign(HAlign_Center)
						.ContentPadding(bTouch ? FMargin(12.f, 14.f) : FMargin(8.f, 6.f))
						.AccessibleText(FText::FromString(TEXT("Vorherige Figurenseite")))
						.IsEnabled_Lambda([HeroPage] { return *HeroPage > 0; })
						.OnClicked_Lambda([Lobby, HeroPage, PageSize]()
						{
							*HeroPage = FMath::Max(0, *HeroPage - 1);
							Lobby->HeroIndex = *HeroPage * PageSize;
							if (Lobby->HeroChoices.IsValidIndex(Lobby->HeroIndex))
							{
								Lobby->HeroFocus = Lobby->HeroChoices[Lobby->HeroIndex];
								if (TSharedPtr<SButton> Focus = Lobby->HeroFocus.Pin()) { FSlateApplication::Get().SetKeyboardFocus(Focus); }
							}
							return FReply::Handled();
						})
						[ SNew(STextBlock).Text(FText::FromString(TEXT("< ZURÜCK"))).Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize); }) ]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(4.f, 0.f, 0.f, 0.f)
					[
						SAssignNew(NextHeroPage, SWS2FocusButton).ButtonStyle(&WS2InterfaceStyle::Button()).HAlign(HAlign_Center)
						.ContentPadding(bTouch ? FMargin(12.f, 14.f) : FMargin(8.f, 6.f))
						.AccessibleText(FText::FromString(TEXT("Nächste Figurenseite")))
						.IsEnabled_Lambda([HeroPage, PageCount] { return *HeroPage + 1 < PageCount; })
						.OnClicked_Lambda([Lobby, HeroPage, PageSize, PageCount]()
						{
							*HeroPage = FMath::Min(PageCount - 1, *HeroPage + 1);
							Lobby->HeroIndex = *HeroPage * PageSize;
							if (Lobby->HeroChoices.IsValidIndex(Lobby->HeroIndex))
							{
								Lobby->HeroFocus = Lobby->HeroChoices[Lobby->HeroIndex];
								if (TSharedPtr<SButton> Focus = Lobby->HeroFocus.Pin()) { FSlateApplication::Get().SetKeyboardFocus(Focus); }
							}
							return FReply::Handled();
						})
						[ SNew(STextBlock).Text(FText::FromString(TEXT("MEHR FIGUREN >"))).Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize); }) ]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 9.f, 0.f, 0.f)
				[
					SNew(STextBlock)
					.Text_Lambda([Lobby]()
					{
						const WS2::FDatabase& Db = WS2::FDatabase::Get();
						const WS2::FHeroDef* Hero = Lobby->HeroIds.IsValidIndex(Lobby->HeroIndex)
							? Db.FindHero(Lobby->HeroIds[Lobby->HeroIndex]) : nullptr;
						if (!Hero)
						{
							return FText::GetEmpty();
						}
						const WS2::FWeaponDef* Weapon = Db.FindWeapon(Hero->StartWeapon.IsEmpty() ? TEXT("pistol") : Hero->StartWeapon);
						FString Details = FString::Printf(TEXT("%s · %s\nStartwaffe: %s · Fähigkeit: %s"),
							*Hero->Role, *HeroCombatStyle(Weapon), Weapon ? *Weapon->Name : TEXT("—"),
							Hero->Ability.Name.IsEmpty() ? TEXT("—") : *Hero->Ability.Name);
						if (!Hero->Ability.Description.IsEmpty()) { Details += TEXT("\n") + Hero->Ability.Description; }
						if (Lobby->Mode == 1 && !Hero->Synergy.Description.IsEmpty()) { Details += FString::Printf(TEXT("\nTeam-Bonus: %s"), *Hero->Synergy.Description); }
						Details += FString::Printf(TEXT("\nSchwierigkeit: %s"), *HeroDifficultyLabel(Hero->Id));
						struct FStatLabel { const TCHAR* Key; const TCHAR* Label; };
						const FStatLabel Labels[] = {{TEXT("maxHp"), TEXT("Leben")}, {TEXT("armor"), TEXT("Rüstung")},
							{TEXT("dodge"), TEXT("Ausweichen")}, {TEXT("range"), TEXT("Reichweite")},
							{TEXT("ranged"), TEXT("Fernkampf")}, {TEXT("melee"), TEXT("Nahkampf")},
							{TEXT("speed"), TEXT("Tempo")}, {TEXT("dmgP"), TEXT("Schaden")},
							{TEXT("luck"), TEXT("Glück")}, {TEXT("atkSpd"), TEXT("Angriffstempo")},
							{TEXT("crit"), TEXT("Kritisch")}, {TEXT("hpRegen"), TEXT("Regeneration")},
							{TEXT("eng"), TEXT("Technik")}, {TEXT("lifesteal"), TEXT("Lebensraub")},
							{TEXT("harvest"), TEXT("Ernte")}, {TEXT("expSize"), TEXT("Explosionsgröße")}};
						TArray<FString> StatParts;
						for (const FStatLabel& Label : Labels)
						{
							if (const float* Amount = Hero->Stats.Find(Label.Key); Amount && *Amount != 0.f)
							{
								StatParts.Add(FString::Printf(TEXT("%s %+.0f"), Label.Label, *Amount));
							}
						}
						if (!StatParts.IsEmpty()) { Details += TEXT("\nWerte: ") + FString::Join(StatParts, TEXT(" · ")); }
						return FText::FromString(Details);
					})
					.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false); })
					.ColorAndOpacity(Muted)
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
				[
				SNew(SHorizontalBox)
					.Visibility_Lambda([Lobby] { return Lobby->bHeroConfirmed ? EVisibility::Collapsed : EVisibility::Visible; })
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)
					[
						SAssignNew(ConfirmFocus, SWS2FocusButton)
						.IsEnabled_Lambda([Lobby] { return Lobby->HeroIds.IsValidIndex(Lobby->HeroIndex); })
						.ButtonStyle(&WS2InterfaceStyle::Button())
						.ContentPadding(ButtonPadding)
						.AccessibleText(FText::FromString(TEXT("Figur bestätigen")))
						.HAlign(HAlign_Center)
						.OnClicked_Lambda([Lobby, AudioWorld = TWeakObjectPtr<UWorld>(World)]()
						{
							Lobby->bHeroConfirmed = true;
							WS2MenuAudio::Play(AudioWorld.Get(), WS2MenuAudio::ECue::Confirm);
							const TSharedPtr<SButton> Focus = Lobby->Mode == 1 ? Lobby->HostFocus.Pin() : Lobby->ModeFocus.Pin();
							if (Focus.IsValid()) { FSlateApplication::Get().SetKeyboardFocus(Focus); }
							return FReply::Handled();
						})
						[
							SNew(SScaleBox).Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
							.HAlign(HAlign_Center).VAlign(VAlign_Center)
							[
								SNew(SBox).Padding(FMargin(2.f, 0.f))
								[
									SNew(STextBlock).Text(FText::FromString(TEXT("FIGUR BESTÄTIGEN"))).Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
								]
							]
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6.f, 0.f, 0.f, 0.f)
					[
						SNew(SWS2FocusButton).ButtonStyle(&WS2InterfaceStyle::Button()).HAlign(HAlign_Center)
						.ContentPadding(ButtonPadding)
						.OnClicked_Lambda([OnBack]() { OnBack.ExecuteIfBound(); return FReply::Handled(); })
						[
							SNew(SScaleBox).Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
							.HAlign(HAlign_Center).VAlign(VAlign_Center)
							[
								SNew(SBox).Padding(FMargin(2.f, 0.f))
								[
									SNew(STextBlock).Text(FText::FromString(TEXT("ZUM TITELMENÜ"))).Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
								]
							]
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SVerticalBox)
					.Visibility_Lambda([Lobby] { return Lobby->bHeroConfirmed ? EVisibility::Visible : EVisibility::Collapsed; })
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
					[
						SNew(SWS2FocusButton)
						.ButtonStyle(&WS2InterfaceStyle::Button())
						.ContentPadding(ButtonPadding)
						.OnClicked_Lambda([Lobby]()
						{
							Lobby->bHeroConfirmed = false;
							if (TSharedPtr<SButton> Focus = Lobby->HeroFocus.Pin()) { FSlateApplication::Get().SetKeyboardFocus(Focus); }
							return FReply::Handled();
						})
						[ SNew(STextBlock).Text(FText::FromString(TEXT("FIGUR ÄNDERN"))).Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); }) ]
					]
									+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 4.f, 16.f, 4.f)
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("ARENA")))
								.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false); })
								.ColorAndOpacity(Muted)
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).HAlign(HAlign_Right)
							[
								SNew(SWS2FocusButton)
								.ButtonStyle(&WS2InterfaceStyle::Button())
								.ContentPadding(bTouch ? FMargin(14.f, 10.f) : FMargin(8.f, 5.f))
								.IsEnabled_Lambda([Lobby]() { return Lobby->ArenaNames.Num() > 1; })
								.OnClicked_Lambda([Lobby, AudioWorld = TWeakObjectPtr<UWorld>(World)]()
								{
									if (Lobby->ArenaNames.Num() > 1)
									{
										Lobby->ArenaIndex = WS2ArenaProgression::NextArenaIndex(Lobby->ArenaIndex, Lobby->ArenaNames.Num());
										WS2MenuAudio::Play(AudioWorld.Get(), WS2MenuAudio::ECue::Select);
									}
									return FReply::Handled();
								})
								[
									SNew(STextBlock)
									.Text_Lambda([Lobby]()
									{
										return FText::FromString(Lobby->ArenaNames.IsValidIndex(Lobby->ArenaIndex)
											? Lobby->ArenaNames[Lobby->ArenaIndex] : FString(TEXT("-")));
									})
									.Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
									.ColorAndOpacity(Value)
									.Justification(ETextJustify::Right)
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Text_Lambda([Lobby]()
							{
								return FText::FromString(WS2ArenaAtmosphere::BuildLobbyMoodLine(
									Lobby->ArenaIds, Lobby->ArenaIndex));
							})
							.Visibility_Lambda([Lobby]()
							{
								return WS2ArenaAtmosphere::BuildLobbyMoodLine(Lobby->ArenaIds, Lobby->ArenaIndex).IsEmpty()
									? EVisibility::Collapsed : EVisibility::HitTestInvisible;
							})
							.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false, false); })
							.ColorAndOpacity(Accent)
							.AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Text_Lambda([Lobby]()
							{
								return FText::FromString(WS2ArenaRules::BuildLobbyRuleLine(
									Lobby->ArenaIds, Lobby->ArenaIndex));
							})
							.Visibility_Lambda([Lobby]()
							{
								return WS2ArenaRules::BuildLobbyRuleLine(Lobby->ArenaIds, Lobby->ArenaIndex).IsEmpty()
									? EVisibility::Collapsed : EVisibility::HitTestInvisible;
							})
							.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false, false); })
							.ColorAndOpacity(Value)
							.AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Text_Lambda([Lobby]() { return FText::FromString(Lobby->ArenaProgress); })
							.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false, false); })
							.ColorAndOpacity(Muted)
							.AutoWrapText(true)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 22.f, 0.f, 4.f)
					[
						SNew(STextBlock).Justification(ETextJustify::Center)
						.Text(FText::FromString(TEXT("SPIELMODUS")))
						.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize); })
						.ColorAndOpacity(Muted)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Justification(ETextJustify::Center)
						.Text_Lambda([Lobby]()
						{
							return FText::FromString(WS2PlayMode::Heading(Lobby->Mode == 0
								? WS2PlayMode::EMode::Solo : WS2PlayMode::EMode::Multiplayer));
						})
						.Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
						.ColorAndOpacity(Accent)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
					[
						SNew(STextBlock)
						.Text_Lambda([Lobby]()
						{
							return FText::FromString(WS2PlayMode::Hint(Lobby->Mode == 0
								? WS2PlayMode::EMode::Solo : WS2PlayMode::EMode::Multiplayer));
						})
						.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false, false); })
						.ColorAndOpacity(Muted)
						.Justification(ETextJustify::Center)
						.AutoWrapText(true)
					]

				// Singleplayer: one clear action and no network controls.
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
				[
					SNew(SBox)
					.Visibility_Lambda([Lobby]() { return Lobby->Mode == 0 ? EVisibility::Visible : EVisibility::Collapsed; })
					[
						SAssignNew(ModeButton, SWS2FocusButton)
						.ButtonStyle(&WS2InterfaceStyle::Button())
						.HAlign(HAlign_Center)
						.VAlign(VAlign_Center)
						.ContentPadding(ButtonPadding)
						.AccessibleText(FText::FromString(WS2PlayMode::StartLabel(WS2PlayMode::EMode::Solo)))
						.OnClicked_Lambda([OnSolo]() { OnSolo(); return FReply::Handled(); })
						[
							SNew(STextBlock)
							.Text(FText::FromString(WS2PlayMode::StartLabel(WS2PlayMode::EMode::Solo)))
							.Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
						]
					]
				]
				// Multiplayer: host, search and join, all with the same touch size.
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
				[
					SNew(SBox)
					.Visibility_Lambda([Lobby]() { return Lobby->Mode == 1 ? EVisibility::Visible : EVisibility::Collapsed; })
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SAssignNew(HostFocus, SWS2FocusButton)
							.ButtonStyle(&WS2InterfaceStyle::Button())
							.HAlign(HAlign_Center)
							.VAlign(VAlign_Center)
							.ContentPadding(ButtonPadding)
							.AccessibleText(FText::FromString(WS2PlayMode::StartLabel(WS2PlayMode::EMode::Multiplayer)))
							.OnClicked_Lambda([OnHost]() { OnHost(); return FReply::Handled(); })
							[
								SNew(STextBlock)
								.Text(FText::FromString(WS2PlayMode::StartLabel(WS2PlayMode::EMode::Multiplayer)))
								.Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
						[
							SNew(SWS2FocusButton)
							.ButtonStyle(&WS2InterfaceStyle::Button())
							.HAlign(HAlign_Center)
							.VAlign(VAlign_Center)
							.ContentPadding(ButtonPadding)
							.AccessibleText(FText::FromString(TEXT("Internet-Partie über Relay eröffnen")))
							.OnClicked_Lambda([OnRelayHost]() { OnRelayHost(); return FReply::Handled(); })
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("INTERNET-PARTIE ÜBER RELAY")))
								.Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
						[
							MakeAdaptiveField(TEXT("RELAY-SERVER"), MakeRelayServerInput())
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
						[
							MakeAdaptiveField(TEXT("RELAY ÖFFENTLICH"), MakeRelayPublicInput())
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
						[
							SNew(SBox).HAlign(HAlign_Center)
							[
								MakeStandardRelayButton()
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Text_Lambda([Lobby]() { return FText::FromString(Lobby->RelayStatus); })
							.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false, false); })
							.ColorAndOpacity(Muted)
							.AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 16.f, 0.f, 6.f)
						[
							SNew(STextBlock).Justification(ETextJustify::Center)
							.Text(FText::FromString(TEXT("EINLADUNGSCODE, IP, RELAY-CODE/-LINK ODER LAN-SUCHE")))
							.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize); })
							.ColorAndOpacity(Muted)
							.AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							bTouch
							? StaticCastSharedRef<SWidget>(SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight()[ MakeAddressInput() ]
								+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f).HAlign(HAlign_Center)
								[
									SNew(SHorizontalBox)
									+ SHorizontalBox::Slot().AutoWidth()[ MakeJoinButton() ]
									+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f, 0.f, 0.f)[ MakeLanSearchButton() ]
								])
							: StaticCastSharedRef<SWidget>(SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)[ MakeAddressInput() ]
								+ SHorizontalBox::Slot().AutoWidth()[ MakeJoinButton() ]
								+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f, 0.f, 0.f)[ MakeLanSearchButton() ])
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f)
						[
							HostListBox
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
						[
							SNew(STextBlock)
							.Text_Lambda([Lobby]() { return FText::FromString(WS2LanLobbyRules::FormatLocalLanHint(Lobby->LocalInviteCode, Lobby->LocalAddress)); })
							.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false); })
							.ColorAndOpacity(Muted)
							.Justification(ETextJustify::Center)
							.AutoWrapText(true)
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 22.f, 0.f, 0.f)
				[
					SNew(STextBlock).Justification(ETextJustify::Center)
					.Text_Lambda([Lobby]() { return FText::FromString(Lobby->Message); })
					.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false); })
					.ColorAndOpacity(Muted)
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 0.f)
				[
					SNew(SWS2FocusButton)
						.ButtonStyle(&WS2InterfaceStyle::Button())
					.ContentPadding(ButtonPadding)
					.OnClicked_Lambda([OnBack]() { OnBack.ExecuteIfBound(); return FReply::Handled(); })
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("ZUM TITELMENÜ")))
						.Font_Lambda([ButtonSize] { return WS2InterfaceStyle::Font(ButtonSize); })
					]
				]
				]
			];
		Lobby->ModeFocus = ModeButton;
		Lobby->HostFocus = HostFocus;
		if (PageCount > 1 && NextHeroPage.IsValid() && PreviousHeroPage.IsValid())
		{
			for (int32 Page = 0; Page < PageCount; ++Page)
			{
				TArray<TSharedPtr<SButton>> PageChoices;
				for (int32 Index = Page * PageSize; Index < FMath::Min((Page + 1) * PageSize, HeroChoices.Num()); ++Index)
				{
					PageChoices.Add(HeroChoices[Index]);
				}
				// The lowest row reaches an enabled paging button with a gamepad;
				// on the final page this is the previous-page button.
				WS2HeroGridNavigation::Configure(PageChoices, Columns, Page + 1 < PageCount ? NextHeroPage : PreviousHeroPage);
			}
		}
		else { WS2HeroGridNavigation::Configure(HeroChoices, Columns, ConfirmFocus); }

		if (Lobby->bHeroConfirmed && Mode == WS2PlayMode::EMode::Multiplayer && HostFocus.IsValid())
		{
			InitialFocus = HostFocus;
		}

		const TSharedRef<SWidget> Content = SNew(SSafeZone)
		[
			SNew(SScrollBox)
			.ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll)
			.NavigationDestination(EDescendantScrollDestination::IntoView)
			.NavigationScrollPadding(bTouch ? 24.f : 16.f)
			+ SScrollBox::Slot().HAlign(HAlign_Center)
			[
				SNew(SBox)
				.WidthOverride(bTouch ? 1420.f : 1080.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Justification(ETextJustify::Center)
						.Text_Lambda([Lobby]() { return FText::FromString(Lobby->Mode == 0 ? TEXT("EINZELSPIELER") : TEXT("PARTIE EINRICHTEN")); })
						.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 46.f : 42.f); })
						.ColorAndOpacity(Accent)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, bTouch ? 12.f : 26.f)
					[
						SNew(STextBlock).Justification(ETextJustify::Center)
						.Text_Lambda([Lobby, ProjectVersion]()
						{
							return FText::FromString(Lobby->Mode == 0
								? FString::Printf(TEXT("VERSION %s  ·  FIGUR UND ARENA WÄHLEN"), *ProjectVersion)
								: FString::Printf(TEXT("VERSION %s  -  ONLINE / LAN KOOP  -  2 BIS 4 SPIELER"), *ProjectVersion));
						})
						.Font_Lambda([HelperSize] { return WS2InterfaceStyle::Font(HelperSize, false); })
						.ColorAndOpacity(Muted)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SWrapBox)
						.UseAllottedSize(true)
						.PreferredSize(bTouch ? 1420.f : 1080.f)
						.InnerSlotPadding(FVector2D(bTouch ? 22.0 : 28.0, 20.0))
						.HAlign(HAlign_Center)
						+ SWrapBox::Slot().VAlign(VAlign_Top)
						[ Preview ]
						+ SWrapBox::Slot().VAlign(VAlign_Top).FillEmptySpace(true)
						[
							SNew(SBorder).BorderImage(WS2InterfaceStyle::Panel())
							.Padding(bTouch ? FMargin(42.f, 30.f) : FMargin(16.f, 14.f))
							[ Form ]
						]
					]
				]
			]
		];

		const TSharedRef<SWidget> LobbyScreen = SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.008f, 0.030f, 0.056f, 0.97f))
				.Padding(bTouch ? FMargin(18.f, 12.f) : FMargin(72.f, 48.f))
				[ Content ]
			];
		return WS2TitleMenu::WithBackNavigation(LobbyScreen, FSimpleDelegate::CreateLambda([Lobby, OnBack]()
		{
			if (Lobby->bHeroConfirmed)
			{
				Lobby->bHeroConfirmed = false;
				if (TSharedPtr<SButton> Focus = Lobby->HeroFocus.Pin()) { FSlateApplication::Get().SetKeyboardFocus(Focus); }
			}
			else { OnBack.ExecuteIfBound(); }
		}));
	}
}

AWS2PlayerController::AWS2PlayerController()
{
	bShouldPerformFullTickWhenPaused = true;
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
}

void AWS2PlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AWS2PlayerController, MaterialPickupReceipt, COND_OwnerOnly);
}

int32 AWS2PlayerController::RecordMaterialPickup(int32 Amount, TOptional<FVector> WorldOrigin)
{
	if (!HasAuthority() || Amount <= 0)
	{
		return MaterialPickupReceipt.Total;
	}

	MaterialPickupReceipt.Total += Amount;
	MaterialPickupReceipt.bHasWorldOrigin = WorldOrigin.IsSet();
	MaterialPickupReceipt.WorldOrigin = WorldOrigin.Get(FVector::ZeroVector);
	if (IsLocalController())
	{
		OnRep_MaterialPickupReceipt();
	}
	return MaterialPickupReceipt.Total;
}

void AWS2PlayerController::OnRep_MaterialPickupReceipt()
{
	const int32 Amount = MaterialPickupReceipt.Total - LastMaterialPickupTotal;
	LastMaterialPickupTotal = MaterialPickupReceipt.Total;
	if (Amount <= 0)
	{
		return;
	}

	constexpr double ReceiptSeconds = 1.0;
	const double Now = FPlatformTime::Seconds();
	MaterialPickupBatch = (Now < MaterialPickupUntil ? MaterialPickupBatch : 0) + Amount;
	MaterialPickupText = FText::AsCultureInvariant(FString::Printf(TEXT("+%d"), MaterialPickupBatch));
	MaterialPickupUntil = Now + ReceiptSeconds;
	const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	if (HudWidget.IsValid() && MaterialPickupReceipt.bHasWorldOrigin && NetState && NetState->bRunStarted
		&& !NetState->bShopOpen && !HasRunOutcome() && !PauseWidget.IsValid() && !bMenuVisible)
	{
		TOptional<FVector2D> Position = ProjectHudPosition(MaterialPickupReceipt.WorldOrigin);
		if (!Position.IsSet())
		{
			Position = GetLocalPlayerMarkerPosition();
		}
		if (Position.IsSet())
		{
			HudWidget->AddMaterialFlight(Position.GetValue(), Amount);
		}
	}

	static const bool bLootProof = []
	{
		int32 Value = 0;
		return WS2_PROOF_VALUE("ws2lootproof=", Value) && Value > 0;
	}();
	if (bLootProof)
	{
		const AWS2PlayerState* CollectorState = GetPlayerState<AWS2PlayerState>();
		const FString Marker = FString::Printf(
			TEXT("MATERIAL RECEIPT role=%s playerId=%d amount=%d cumulative=%d slot=%d batch=%d"),
			HasAuthority() ? TEXT("authority") : TEXT("client"), CollectorState ? CollectorState->GetPlayerId() : -1,
			Amount, MaterialPickupReceipt.Total, CollectorState ? CollectorState->Slot : -1, MaterialPickupBatch);
		UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
		TraceNet(Marker);
	}
}

void AWS2PlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController())
	{
#if PLATFORM_ANDROID
		// Android receives no game-thread ticks while suspended: the app event
		// manager runs the background callback before the suspension and the
		// foreground callback when the activity is active again.
		AppBackgroundDelegateHandle = FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(
			this, &AWS2PlayerController::HandleAppBackgrounded);
		AppForegroundDelegateHandle = FCoreDelegates::ApplicationHasEnteredForegroundDelegate.AddUObject(
			this, &AWS2PlayerController::HandleAppForegrounded);
#endif
		WS2Settings::ApplyColorVision();
		WS2VideoOptions::ApplySavedPixelFilter();
		if (UWS2UpdateService* Updates = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWS2UpdateService>() : nullptr)
		{
			Updates->EnsureStarted(RunningVersion());
		}
#if !UE_BUILD_SHIPPING
		ScheduleUpdateSeams();
#endif
	}
	EnsurePackageTrace();
	if (GPackageTrace.IsValid())
	{
#if PLATFORM_WINDOWS
		const TCHAR* Executable = FPlatformProcess::ExecutablePath();
#else
		// Android reports the executable name and has no ExecutablePath implementation.
		const TCHAR* Executable = FPlatformProcess::ExecutableName(false);
#endif
		TraceNet(FString::Printf(TEXT("TRACE HEADER package=%s exe=%s"), *FPaths::ProjectDir(), Executable));
	}
	TraceNet(TEXT("NETVERIFY TRACE START"));

	SetInputMode(FInputModeGameOnly());
	RefreshHudState();
	FString BrandmauerObs;
	if (IsLocalController() && FParse::Value(FCommandLine::Get(), TEXT("ws2brandmauerobs="), BrandmauerObs)
		&& !BrandmauerObs.IsEmpty())
	{
		ShowBrandmauerObs(BrandmauerObs);
		return;
	}
	if (IsLocalController() && GetNetMode() == NM_Standalone && WS2Brandmauer::RequestLevel() > 0)
	{
		if (WS2Brandmauer::RequestLevel() >= 2)
		{
			if (!WS2Brandmauer::HasStartedRun())
			{
				// -ws2brandmauer=2: skip the title and start the real themed run
				// directly. The static guard stops this from looping after OpenLevel.
				WS2Brandmauer::MarkRunStarted();
				bSelectedBrandmauer = true;
				StartSolo(WS2Brandmauer::ModHeroId(), WS2Brandmauer::ModArenaId());
				return;
			}
		}
		else if (!WS2Brandmauer::HasStartedRun())
		{
			ShowBrandmauer();
			return;
		}
	}
	if (IsLocalController() && FindStandalonePreviewHero(GetNetMode()))
	{
		ShowMenu();
		return;
	}

	FString CommandLineHero;
	FParse::Value(FCommandLine::Get(), TEXT("ws2hero="), CommandLineHero);
	// A mod figure is not a normal loadout. It needs the mod start, which fixes
	// the arena and the themed roster; otherwise fall back to the default hero.
	if (!CommandLineHero.IsEmpty() && WS2Brandmauer::IsModHero(CommandLineHero) && !bSelectedBrandmauer)
	{
		CommandLineHero = TEXT("leonidas");
	}
	bNetVerify = AWS2GameMode::IsNetVerifyRequested();
	FString RunOutcomeProofMode;
	bRunOutcomeProof = IsLocalController() &&
		WS2_PROOF_VALUE("ws2runoutcomeproof=", RunOutcomeProofMode) && !RunOutcomeProofMode.IsEmpty();
#if !UE_BUILD_SHIPPING
	FParse::Value(FCommandLine::Get(), TEXT("ws2coopverdict="), CoopVerdictOverride);
	CoopVerdictOverride = CoopVerdictOverride.ToLower();
#endif
	if (IsLocalController() && FParse::Value(FCommandLine::Get(), TEXT("ws2runoutcomeshot="), RunOutcomeScreenshotName))
	{
		if (FPaths::IsRelative(RunOutcomeScreenshotName))
		{
			UE_LOG(LogWS2Net, Warning, TEXT("ws2runoutcomeshot requires an absolute screenshot path"));
			RunOutcomeScreenshotName.Reset();
		}
		else
		{
			FPaths::NormalizeFilename(RunOutcomeScreenshotName);
		}
	}
	if (IsLocalController() && FParse::Value(FCommandLine::Get(), TEXT("ws2runprogressshot="), RunProgressScreenshotName))
	{
		if (FPaths::IsRelative(RunProgressScreenshotName))
		{
			UE_LOG(LogWS2Net, Warning, TEXT("ws2runprogressshot requires an absolute screenshot path"));
			RunProgressScreenshotName.Reset();
		}
		else
		{
			FPaths::NormalizeFilename(RunProgressScreenshotName);
			FParse::Value(FCommandLine::Get(), TEXT("ws2runprogresswave="), RunProgressScreenshotWave);
			RunProgressScreenshotWave = FMath::Clamp(RunProgressScreenshotWave, 1, 1000);
		}
	}
	int32 AbilityNetProof = 0;
	bNetAbilityProof = bNetVerify && GetNetMode() == NM_Client &&
		WS2_PROOF_VALUE("ws2abilitynetproof=", AbilityNetProof) && AbilityNetProof > 0;
	if (bNetAbilityProof)
	{
		NetAbilityProofHero = CommandLineHero;
	}
	if (IsLocalController() && FParse::Value(FCommandLine::Get(), TEXT("ws2abilityshots="), AbilityScreenshotName)
		&& !AbilityScreenshotName.IsEmpty())
	{
		if (FPaths::IsRelative(AbilityScreenshotName))
		{
			UE_LOG(LogWS2Net, Warning, TEXT("ws2abilityshots requires an absolute screenshot path"));
			AbilityScreenshotName.Reset();
		}
		else
		{
			FPaths::NormalizeFilename(AbilityScreenshotName);
		}
	}
	if (IsLocalController() && FParse::Value(FCommandLine::Get(), TEXT("ws2damageshot="), DamageScreenshotName)
		&& !DamageScreenshotName.IsEmpty())
	{
		if (FPaths::IsRelative(DamageScreenshotName) || !FPaths::GetExtension(DamageScreenshotName).Equals(TEXT("png"), ESearchCase::IgnoreCase))
		{
			UE_LOG(LogWS2Net, Warning, TEXT("ws2damageshot requires an absolute PNG path"));
			DamageScreenshotName.Reset();
		}
		else
		{
			FPaths::NormalizeFilename(DamageScreenshotName);
		}
	}
	if (IsLocalController())
	{
		int32 BossWarningTrace = 0;
		bBossWarningTrace = FParse::Value(FCommandLine::Get(), TEXT("ws2bosswarningtrace="), BossWarningTrace)
			&& BossWarningTrace > 0;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2bosswarningshot="), BossWarningScreenshotName)
			&& !BossWarningScreenshotName.IsEmpty())
		{
			if (FPaths::IsRelative(BossWarningScreenshotName))
			{
				UE_LOG(LogWS2Net, Warning, TEXT("ws2bosswarningshot requires an absolute screenshot path"));
				BossWarningScreenshotName.Reset();
			}
			else
			{
				FPaths::NormalizeFilename(BossWarningScreenshotName);
				FString Pattern;
				if (FParse::Value(FCommandLine::Get(), TEXT("ws2bosswarningpattern="), Pattern) && !Pattern.IsEmpty())
				{
					BossWarningShotPattern = FName(*Pattern);
				}
			}
		}
	}
	if (IsLocalController() && FParse::Value(FCommandLine::Get(), TEXT("ws2locatorshot="), LocatorScreenshotName))
	{
		if (FPaths::IsRelative(LocatorScreenshotName))
		{
			UE_LOG(LogWS2Net, Warning, TEXT("ws2locatorshot requires an absolute screenshot path"));
			LocatorScreenshotName.Reset();
		}
		else
		{
			FPaths::NormalizeFilename(LocatorScreenshotName);
			FParse::Value(FCommandLine::Get(), TEXT("ws2locatorminenemies="), LocatorMinEnemies);
			LocatorMinEnemies = FMath::Max(0, LocatorMinEnemies);
			UE_LOG(LogWS2Net, Display, TEXT("LOCATOR CONFIG netmode=%d pawn=%s screenshot=%s"),
				GetNetMode(), *GetNameSafe(GetPawn()), *LocatorScreenshotName);
		}
	}
	int32 ShopProofRequest = 0;
	bShopProofRequested = IsLocalController() && WS2_PROOF_VALUE("ws2shopproof=", ShopProofRequest) && ShopProofRequest > 0;
	int32 NetStatRequest = 0;
	bNetStatProof = IsLocalController() && !HasAuthority() && bNetVerify &&
		WS2_PROOF_VALUE("ws2netstatproof=", NetStatRequest) && NetStatRequest > 0;
	if (bShopProofRequested && WS2_PROOF_VALUE("ws2shopshots=", ShopProofScreenshotName) &&
		!ShopProofScreenshotName.IsEmpty())
	{
		if (FPaths::IsRelative(ShopProofScreenshotName))
		{
			UE_LOG(LogWS2Net, Warning, TEXT("ws2shopshots requires an absolute screenshot path"));
			ShopProofScreenshotName.Reset();
		}
		else
		{
			FPaths::NormalizeFilename(ShopProofScreenshotName);
		}
	}

	if (FParse::Value(FCommandLine::Get(), TEXT("ws2netwindow="), NetVerifyWindow))
	{
		// A two-player proof needs more than the movement window: waves have to
		// advance and at least one level-up has to replicate. -ws2netwindow=<s>
		// keeps the deterministic netverify sequence but stretches its end.
		NetVerifyWindow = FMath::Clamp(NetVerifyWindow, 5.f, 600.f);
	}
	int32 RequirePeer = 0;
	bNetVerifyRequirePeer = FParse::Value(FCommandLine::Get(), TEXT("ws2requirepeer="), RequirePeer) && RequirePeer > 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2jointimeout="), NetVerifyJoinTimeout))
	{
		NetVerifyJoinTimeout = FMath::Clamp(NetVerifyJoinTimeout, 5.f, 900.f);
	}
	TraceNet(FString::Printf(TEXT("TRACE PC pid=%d auth=%d netmode=%d netverify=%d window=%.1f pawn=%s"),
		FPlatformProcess::GetCurrentProcessId(), HasAuthority() ? 1 : 0, GetNetMode(), bNetVerify ? 1 : 0,
		NetVerifyWindow, GetPawn() ? *GetPawn()->GetName() : TEXT("none")));
	int32 PauseVerifyRequest = 0;
	bPauseVerify = FParse::Value(FCommandLine::Get(), TEXT("ws2pausetest="), PauseVerifyRequest) && PauseVerifyRequest > 0;
	bFocusPauseProof = IsLocalController() && WS2_PROOF_FLAG("ws2focuspauseproof");
	if (bFocusPauseProof)
	{
		// The proof window is offscreen and has no reliable focus; the proof
		// drives the background and foreground state explicitly.
		WS2FocusPause::SetForegroundOverrideForProof(1);
	}
	if (IsLocalController() && GetNetMode() == NM_Client)
	{
		GPendingManualLanTarget.Reset();
	}

	if (const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr)
	{
		if (NetState->bRunStarted)
		{
			ShowHud(HudState);
			return;
		}
	}
	const FString& DirectJoin = DirectLanJoinAddress();
	int32 AutoDiscover = 0;
	int32 StartupProof = 0;
	int32 StartupCoopProof = 0;
	const UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient();
	const bool bCanRejoin = IsLocalController() && GetNetMode() == NM_Standalone && Reconnect && !Reconnect->GetAddress().IsEmpty();
	// A fresh LAN/relay host or guest arrives here after travel. Showing the
	// title menu first would stop the relay host/join proxy that carries this
	// very connection (ShowTitleMenu stops both), so networked arrivals go
	// straight to the lobby; the waiting lobby replaces it on the next tick.
	const bool bNetworkLobbyArrival = GetNetMode() == NM_ListenServer || GetNetMode() == NM_Client;
	const bool bShowLobbyDirectly = bCanRejoin || !DirectJoin.IsEmpty() || bNetVerify || bPauseVerify || bFocusPauseProof || bRunOutcomeProof
		|| bNetworkLobbyArrival
		|| WS2_PROOF_FLAG("ws2lobbyproof")
		|| WS2_PROOF_FLAG("ws2lanshotproof")
		|| WS2_PROOF_FLAG("ws2relaylobbyproof")
		|| GLastNetClientAt > 0.0 || GReconnectDeadline > 0.0
		|| !GPendingManualLanTarget.IsEmpty()
		|| (FParse::Value(FCommandLine::Get(), TEXT("ws2discover="), AutoDiscover) && AutoDiscover > 0)
		|| (WS2_PROOF_VALUE("ws2shoptestsolo=", StartupProof) && StartupProof > 0)
		|| (WS2_PROOF_VALUE("ws2intermissionlan=", StartupCoopProof) && StartupCoopProof > 0)
		|| (WS2_PROOF_VALUE("ws2wavecadencecoopproof=", StartupCoopProof) && StartupCoopProof > 0);
	if (IsLocalController())
	{
		if (bShowLobbyDirectly)
		{
			ShowMenu();
		}
		else if (!GStudioIntroShown && GetNetMode() == NM_Standalone
			&& !WS2_PROOF_FLAG("ws2optionsproof")
			&& !WS2_PROOF_FLAG("ws2controlproof"))
		{
			ShowStudioIntro();
		}
		else
		{
			ShowTitleMenu();
		}
#if !UE_BUILD_SHIPPING
		if (WS2_PROOF_FLAG("ws2optionsproof"))
		{
			ShowOptionsMenu();
		}
		else if (WS2_PROOF_FLAG("ws2controlproof"))
		{
			ShowControlsMenu();
		}
#endif
	}

	if (IsLocalController() && GetNetMode() == NM_Standalone && !GDirectLanJoinAttempted && !DirectJoin.IsEmpty())
	{
		GDirectLanJoinAttempted = true;
		JoinLan(DirectJoin, CommandLineHero.IsEmpty() ? FString(TEXT("david")) : CommandLineHero);
		return;
	}

	int32 ShopLanProof = 0;
	WS2_PROOF_VALUE("ws2intermissionlan=", ShopLanProof);
	int32 CadenceLanProof = 0;
	WS2_PROOF_VALUE("ws2wavecadencecoopproof=", CadenceLanProof);
	if ((bNetVerify || ShopLanProof > 0 || CadenceLanProof > 0 || bRunOutcomeProof
		|| WS2_PROOF_FLAG("ws2relayhostproof")
		|| WS2_PROOF_FLAG("ws2doveproof")
		|| FParse::Param(FCommandLine::Get(), TEXT("ws2muzzlelan"))
		|| WS2_PROOF_FLAG("ws2lanshotproof")
#if !UE_BUILD_SHIPPING
		|| WS2LanLobbyNetProof::IsRequested()
#endif
		) && !GTestLinkStarted)
	{
		int32 TestHost = 0;
		FString TestJoin;
		if (HasAuthority() && WS2_PROOF_FLAG("ws2relayhostproof"))
		{
			GTestLinkStarted = true;
			FString TestArena = TEXT("kurpark");
			FParse::Value(FCommandLine::Get(), TEXT("ws2arena="), TestArena);
			HostRelay(TEXT("david"), TestArena);
		}
		else if (HasAuthority() && FParse::Value(FCommandLine::Get(), TEXT("ws2testhost="), TestHost) && TestHost > 0)
		{
			GTestLinkStarted = true;
			// The automated host can exercise any arena; product hosting still
			// uses the lobby's arena choice.
			FString TestArena = TEXT("kurpark");
			FParse::Value(FCommandLine::Get(), TEXT("ws2arena="), TestArena);
			HostLan(TEXT("david"), TestArena);
		}
		else if (FParse::Value(FCommandLine::Get(), TEXT("ws2testjoin="), TestJoin) && !TestJoin.IsEmpty())
		{
			GTestLinkStarted = true;
			JoinLan(TestJoin, CommandLineHero.IsEmpty() ? FString(TEXT("david")) : CommandLineHero);
		}
	}
	int32 ShopSoloProof = 0;
	WS2_PROOF_VALUE("ws2shoptestsolo=", ShopSoloProof);
	const bool bOutcomeSoloProof = RunOutcomeProofMode == TEXT("solo") || RunOutcomeProofMode == TEXT("victory");
	if (IsLocalController() && HasAuthority() && !GTestLinkStarted && (ShopSoloProof > 0 || bOutcomeSoloProof))
	{
		GTestLinkStarted = true;
		FString Arena = TEXT("warmerdamm");
		FParse::Value(FCommandLine::Get(), TEXT("ws2arena="), Arena);
		StartSolo(CommandLineHero.IsEmpty() ? FString(TEXT("david")) : CommandLineHero, Arena);
	}
	if (bPauseVerify && !GTestPauseStarted)
	{
		GTestPauseStarted = true;
		StartSolo(TEXT("leonidas"), TEXT("kurpark"));
	}
	if (bFocusPauseProof && !GTestFocusPauseStarted)
	{
		GTestFocusPauseStarted = true;
		StartSolo(TEXT("leonidas"), TEXT("kurpark"));
	}
}

void AWS2PlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::Gamepad_FaceButton_Top, IE_Pressed, this,
			&AWS2PlayerController::RequestShopSlap).bConsumeInput = false;
		// Windows mouse shortcut for the same shop action; controller keys stay.
		InputComponent->BindKey(WS2Touch::SlapMouseKey(), IE_Pressed, this,
			&AWS2PlayerController::RequestShopSlap).bConsumeInput = false;
		InputComponent->BindKey(EKeys::Gamepad_FaceButton_Right, IE_Pressed, this, &AWS2PlayerController::CancelShopOrLeaveRun);
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AWS2PlayerController::EscapeOrPause);
#if PLATFORM_ANDROID
		InputComponent->BindKey(EKeys::Android_Back, IE_Pressed, this, &AWS2PlayerController::EscapeOrPause);
#endif
		InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &AWS2PlayerController::TogglePause);
		InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &AWS2PlayerController::RestartFinishedRun);
		InputComponent->BindKey(EKeys::Gamepad_FaceButton_Bottom, IE_Pressed, this, &AWS2PlayerController::RestartFinishedRun);
		InputComponent->BindKey(EKeys::RightShift, IE_Pressed, this, &AWS2PlayerController::RequestEvade);
		using EBinding = WS2Settings::EBinding;
		ConfiguredActionIndices.Init(INDEX_NONE, static_cast<int32>(EBinding::Count));
		const auto Bind = [this](EBinding Binding, void (AWS2PlayerController::*Handler)())
		{
			ConfiguredActionIndices[static_cast<int32>(Binding)] = InputComponent->KeyBindings.Num();
			InputComponent->BindKey(WS2Settings::Key(Binding), IE_Pressed, this, Handler);
		};
		Bind(EBinding::Fire, &AWS2PlayerController::RequestFire);
		Bind(EBinding::Evade, &AWS2PlayerController::RequestEvade);
		Bind(EBinding::Ability, &AWS2PlayerController::RequestAbility);
		Bind(EBinding::Chat, &AWS2PlayerController::OpenLanChat);
		Bind(EBinding::ShopSlap, &AWS2PlayerController::RequestShopSlap);
		InputComponent->KeyBindings[ConfiguredActionIndices[static_cast<int32>(EBinding::ShopSlap)]].bConsumeInput = false;
		Bind(EBinding::ShopOne, &AWS2PlayerController::PickShopOne);
		Bind(EBinding::ShopTwo, &AWS2PlayerController::PickShopTwo);
		Bind(EBinding::ShopThree, &AWS2PlayerController::PickShopThree);
		Bind(EBinding::ShopFour, &AWS2PlayerController::PickShopFour);
		Bind(EBinding::ShopReroll, &AWS2PlayerController::RerollShop);
		Bind(EBinding::ShopSkip, &AWS2PlayerController::SkipShop);
		Bind(EBinding::Pause, &AWS2PlayerController::EscapeOrPause);
		Bind(EBinding::CameraToggle, &AWS2PlayerController::ToggleCameraMode);
		InputComponent->KeyBindings[ConfiguredActionIndices[static_cast<int32>(EBinding::Pause)]].bExecuteWhenPaused = true;
		Bind(EBinding::PadEvade, &AWS2PlayerController::RequestEvade);
		Bind(EBinding::PadAbility, &AWS2PlayerController::RequestAbility);
		RefreshConfiguredKeys();
	}
}

void AWS2PlayerController::RefreshConfiguredKeys()
{
	using EBinding = WS2Settings::EBinding;
	if (InputComponent)
	{
		for (int32 Index = 0; Index < ConfiguredActionIndices.Num(); ++Index)
		{
			const int32 KeyIndex = ConfiguredActionIndices[Index];
			if (InputComponent->KeyBindings.IsValidIndex(KeyIndex))
			{
				InputComponent->KeyBindings[KeyIndex].Chord = FInputChord(WS2Settings::Key(static_cast<EBinding>(Index)));
			}
		}
	}
	if (!PlayerInput)
	{
		return;
	}
	WS2Settings::ApplyMovementKeys(*PlayerInput, AppliedMovementKeys);
}

void AWS2PlayerController::TickAutoQuality(float DeltaSeconds)
{
	static const bool bBenchmarkRun = FParse::Param(FCommandLine::Get(), TEXT("ws2benchmark"));
	if (bBenchmarkRun)
	{
		return;
	}
	if (!WS2AutoQuality::Enabled())
	{
		if (bAutoQualityInitialized)
		{
			WS2VideoOptions::RestoreUserResolutionScale();
		}
		bAutoQualityInitialized = false;
		return;
	}
	const int32 CurrentQuality = WS2VideoOptions::QualityLevel();
	if (!bAutoQualityInitialized)
	{
		AutoQualityController.Reset(CurrentQuality >= 0 ? CurrentQuality : 2);
		bAutoQualityInitialized = true;
		WS2VideoOptions::ApplyAutoQualityResolution(AutoQualityController.Tier());
	}
	else if (CurrentQuality >= 0 && CurrentQuality != AutoQualityController.Tier())
	{
		// A manual quality choice restarts the measuring window at that tier.
		AutoQualityController.Reset(CurrentQuality);
		WS2VideoOptions::ApplyAutoQualityResolution(CurrentQuality);
	}
	const WS2AutoQuality::FDecision Decision = AutoQualityController.Observe(DeltaSeconds);
	if (Decision.bChanged)
	{
		WS2VideoOptions::ApplyAutoQualityTier(Decision.Tier);
		UE_LOG(LogWS2Net, Display, TEXT("AUTOQUALITY tier=%d reason=%s avgMs=%.2f quality=%s density=%s"),
			Decision.Tier, Decision.Reason, Decision.AverageFrameMs,
			WS2VideoOptions::QualityLabel(WS2VideoOptions::QualityLevel()), WS2EffectDensity::Label());
	}
}

void AWS2PlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (IsLocalController())
	{
		WS2FrameRateMeter::Sample();
		WS2Haptics::SetPaused(bMenuVisible || PauseWidget.IsValid() || HasRunOutcome() || bLanChatOpen
			|| (GetWorld() && GetWorld()->IsPaused()));
	}

	EnsureLocalView();
#if !UE_BUILD_SHIPPING
	WS2CameraInputProof::Tick(*this, DeltaSeconds);
	TickReleaseProof();
	UpdateDangerMarkerProof();
#endif
	ApplyTouchMovement();
	RefreshHudState();
	if (IsLocalController() && AbilityInput.IsPending() && GetWorld())
	{
		const bool bCanCast = HudState.IsValid() && HudState->bWaveActive && !HudState->bPlayerDown && !HudState->bShopOpen
			&& HudState->Ability.bAvailable && !HudState->Ability.bPassive
			&& !bMenuVisible && !PauseWidget.IsValid() && !HasRunOutcome() && !bLanChatOpen;
		const float CooldownLeft = HudState.IsValid() ? HudState->Ability.CooldownLeft : 1.f;
		if (AbilityInput.Consume(CooldownLeft, GetWorld()->GetTimeSeconds(), bCanCast))
		{
			if (AWS2PlayerPawn* LocalPawn = GetPawn<AWS2PlayerPawn>())
			{
				LocalPawn->RequestHeroAbility();
			}
		}
	}
	if (IsLocalController())
	{
		const bool bHudLevelUp = HudState.IsValid() && HudState->bLevelUp;
		if (bHudLevelUp && !bLastHudLevelUp)
		{
			WS2Haptics::Trigger(WS2Haptics::EEvent::LevelUp);
		}
		bLastHudLevelUp = bHudLevelUp;
	}
	if (HasAuthority())
	{
		TickLanBeacon();
	}
	TickLanDiscovery();
	TickRelaySession(DeltaSeconds);
	UpdateHostLoss();
	TickFocusPause();

	const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	if (IsLocalController() && !bMenuVisible && !PauseWidget.IsValid() && !HasRunOutcome() && !bLanChatOpen
		&& NetState && NetState->bRunStarted && GetWorld() && !GetWorld()->IsPaused())
	{
		TickAutoQuality(DeltaSeconds);
	}
#if !UE_BUILD_SHIPPING
	if (GWS2UiTestWaitingForRun && !GWS2UiTestReturnScheduled && IsLocalController()
		&& GetNetMode() == NM_Standalone && NetState && NetState->bRunStarted
		&& FParse::Param(FCommandLine::Get(), TEXT("ws2uitest")))
	{
		GWS2UiTestReturnScheduled = true;
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST LOAD run started wave=%d"), NetState->Wave);
		GetWorldTimerManager().SetTimer(UiTestTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			GWS2UiTestReturnScheduled = false;
			GWS2UiTestWaitingForRun = false;
			ReturnToTitle();
		}), 0.75f, false);
	}
#endif
	if (IsLocalController() && !bLanWaitingLobbyShown && GetNetMode() != NM_Standalone &&
		NetState && !NetState->bRunStarted && !bNetVerify)
	{
		bLanWaitingLobbyShown = true;
		ShowLanWaitingLobby();
	}
	if (NetState && NetState->bRunStarted && bMenuVisible)
	{
		CloseLanChat();
		HideMenu();
	}
	if (IsLocalController() && NetState && NetState->bRunStarted && NetState->bBrandmauer &&
		!bMenuVisible && !BrandmauerBadge.IsValid() && GEngine && GEngine->GameViewport)
	{
		const TWeakObjectPtr<AWS2PlayerController> WeakThis(this);
		BrandmauerBadge = WS2Brandmauer::MakeRunBadge(TAttribute<int32>::CreateLambda([WeakThis]
		{
			const AWS2PlayerController* PC = WeakThis.Get();
			return PC && PC->HudState.IsValid() ? PC->HudState->Wave : 0;
		}));
		GEngine->GameViewport->AddViewportWidgetContent(BrandmauerBadge.ToSharedRef(), 12);
	}
#if !UE_BUILD_SHIPPING
	UpdateLanLobbyNetProof(NetState);
	WS2ShopIndependentNetProof::Tick(*this, NetState);
#endif
	static const int32 CadenceViewWave = []
	{
		int32 CoopProof = 0;
		int32 Wave = 0;
		if (WS2_PROOF_VALUE("ws2wavecadencecoopproof=", CoopProof) && CoopProof > 0)
		{
			WS2_PROOF_VALUE("ws2wavecadenceproof=", Wave);
		}
		return Wave;
	}();
	static const int32 CadenceViewPlayers = []
	{
		int32 CoopProof = 0;
		return WS2_PROOF_VALUE("ws2wavecadencecoopproof=", CoopProof) && CoopProof > 0
			? FMath::Max(2, CoopProof) : 2;
	}();
	// The first wave and the proof target are the two states worth a client
	// trace; ordinary wave changes stay out of the production log.
	static int32 LastLoggedRunWave = 0;
	const bool bLogRunState = NetState && NetState->bRunStarted &&
		(NetState->Wave == 1 || (CadenceViewWave > 0 && NetState->Wave == CadenceViewWave));
	if (bLogRunState && NetState->Wave != LastLoggedRunWave)
	{
		LastLoggedRunWave = NetState->Wave;
		UE_LOG(LogWS2Net, Display, TEXT("CLIENT RUN state: wave=%d players=%d enemies=%d boss=%s"),
			NetState->Wave, NetState->NumPlayers(), NetState->AliveEnemies, *NetState->BossName);
	}
	if (CadenceViewWave > 0 && !bLoggedCadenceWaveView && IsLocalController() && GetNetMode() == NM_Client &&
		NetState && NetState->bRunStarted && NetState->bWaveActive && NetState->Wave == CadenceViewWave &&
		NetState->NumPlayers() == CadenceViewPlayers)
	{
		bLoggedCadenceWaveView = true;
		TraceNet(FString::Printf(TEXT("WAVE CADENCE VIEW role=CLIENT wave=%d players=%d"),
			CadenceViewWave, CadenceViewPlayers));
	}
	if (!bMenuVisible && !bHudCreated)
	{
		ShowHud(HudState);
	}
	UpdateHudCapture();
	UpdateDamageNumberCapture();
	if (IsLocalController() && HudWidget.IsValid() && GetWorld())
	{
		const TActorIterator<AWS2Crowd> It(GetWorld());
		if (It && It->GetDamageNumberRevision() != LastHudDamageNumberRevision)
		{
			LastHudDamageNumberRevision = It->GetDamageNumberRevision();
			HudWidget->NotifyDamageNumber();
		}
	}
	// A new incoming-damage cue drives the screen wash; direction stays with the
	// projected damage arc. Only the local pawn produces cues, so co-op partners
	// never flash their team-mate's screen.
	if (IsLocalController() && HudWidget.IsValid())
	{
		if (const AWS2PlayerPawn* LocalPawn = GetPawn<AWS2PlayerPawn>())
		{
			const FWS2PlayerDamageCue& Cue = LocalPawn->GetDamageCue();
			if (Cue.Sequence != LastHurtHudSequence)
			{
				LastHurtHudSequence = Cue.Sequence;
				if (Cue.Severity > 0.f)
				{
					WS2Haptics::Trigger(WS2Haptics::EEvent::Damage);
					// The projected damage arc already owns direction and source colour;
					// the wash only adds weight in the same colour.
					FLinearColor Tint(0.86f, 0.06f, 0.05f);
					switch (Cue.Kind)
					{
					case EWS2IncomingDamage::Poison:
						Tint = FLinearColor(0.16f, 0.62f, 0.18f);
						break;
					case EWS2IncomingDamage::Projectile:
						Tint = WS2GroundMarkers::Color(WS2GroundMarkers::EColor::RefProjectile);
						break;
					case EWS2IncomingDamage::BossCharge:
						Tint = FLinearColor(0.95f, 0.10f, 0.55f);
						break;
					case EWS2IncomingDamage::EnemyMelee:
						Tint = FLinearColor(0.95f, 0.22f, 0.16f);
						break;
					default:
						break;
					}
					HudWidget->PlayHurtFlash(Cue.Severity, Tint);
				}
			}
		}
	}
	UpdateHudOverlayInput();
#if !UE_BUILD_SHIPPING
	if (IsLocalController() && FSlateApplication::IsInitialized())
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("ws2menutest")))
		{
			TickMenuUiTest();
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("ws2shopclicktest")))
		{
			TickShopUiTest(NetState);
		}
	}
#endif
	UpdateLanChat(NetState);
	UpdateMobileTouchControls(NetState);
	UpdateRunOutcomeProof(NetState);
#if !UE_BUILD_SHIPPING
	UpdateShopIntermissionNetProof(NetState);
#endif
	UpdateNetVerify(DeltaSeconds);
	UpdatePauseVerify();
	UpdateFocusPauseProof();
	if (!LocatorScreenshotName.IsEmpty())
	{
		CaptureLocalPlayerMarker(NetState);
	}
	if (bShopProofRequested)
	{
		CaptureShopProof();
	}
	if (bNetStatProof)
	{
		UpdateNetStatProof();
	}
	if (bNetAbilityProof)
	{
		UpdateNetAbilityProof(NetState);
	}
	if (!AbilityScreenshotName.IsEmpty())
	{
		CaptureLocalAbilityCue(NetState);
	}
	if (!DamageScreenshotName.IsEmpty())
	{
		CaptureLocalDamageCue(NetState);
	}
	if (bBossWarningTrace || !BossWarningScreenshotName.IsEmpty())
	{
		UpdateBossWarningProof(NetState);
	}
	CaptureDartAbility(NetState);
}

void AWS2PlayerController::UpdateNetAbilityProof(const AWS2GameState* NetState)
{
	const AWS2PlayerPawn* LocalPawn = GetPawn<AWS2PlayerPawn>();
	const AWS2PlayerState* PS = GetPlayerState<AWS2PlayerState>();
	if (!IsLocalController() || !IsValid(LocalPawn) || !PS || PS->Slot != 1 || bMenuVisible || !HudWidget.IsValid() ||
		!HudState.IsValid() || !NetState || !NetState->bRunStarted || !NetState->bWaveActive ||
		NetState->bShopOpen || NetState->Wave != 1 || NetState->NumPlayers() < 2 ||
		(!NetAbilityProofHero.IsEmpty() && LocalPawn->HeroId != NetAbilityProofHero))
	{
		return;
	}

	const FWS2AbilityHudState& Ability = HudState->Ability;
	if (!bNetAbilityProofInputSent)
	{
		if (Ability.bAvailable && !Ability.bPassive && Ability.CooldownLeft <= KINDA_SMALL_NUMBER && !LocalPawn->bDown)
		{
			bNetAbilityProofInputSent = true;
			const FString Marker = FString::Printf(TEXT("ABILITY NET INPUT role=client playerId=%d"), PS->GetPlayerId());
			UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
			TraceNet(Marker);
			SendVerifyKey(EKeys::Q, true);
			SendVerifyKey(EKeys::Q, false);
		}
		return;
	}

	if (Ability.CooldownLeft > KINDA_SMALL_NUMBER &&
		IsAbilityCueActive(LocalPawn->GetHeroAbilityCue(), NetState->GetServerWorldTimeSeconds()))
	{
		bNetAbilityProof = false;
		const FString Marker = FString::Printf(TEXT("ABILITY NET HUD role=client playerId=%d name=%s cooldown=%.3f cue=1"),
			PS->GetPlayerId(), *Ability.Name, Ability.CooldownLeft);
		UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
		TraceNet(Marker);
	}
}

void AWS2PlayerController::UpdateNetStatProof()
{
	const AWS2PlayerPawn* LocalPawn = GetPawn<AWS2PlayerPawn>();
	const AWS2PlayerState* PS = GetPlayerState<AWS2PlayerState>();
	if (!LocalPawn || !PS || !HudState.IsValid())
	{
		return;
	}
	if (NetStatProofRevision > 0)
	{
		if (FMath::IsNearlyEqual(LocalPawn->MaxHp - NetStatProofMaxHp, 10.f))
		{
			TraceNet(FString::Printf(TEXT("NETVERIFY CLIENT STAT REPLICATED slot=%d playerId=%d revision=%d hpMax=%.2f->%.2f"),
				PS->Slot, PS->GetPlayerId(), NetStatProofRevision, NetStatProofMaxHp, LocalPawn->MaxHp));
			bNetStatProof = false;
		}
		return;
	}
	if (!HudState->bShopOpen || !HudState->bLevelUp || HudState->ShopRevision <= 0 ||
		!HudState->ShopOffers.IsValidIndex(2) || FScreenshotRequest::IsScreenshotRequested())
	{
		return;
	}
	const FWS2ShopOffer& Offer = HudState->ShopOffers[2];
	if (Offer.Kind == TEXT("stat") && Offer.Id == TEXT("maxHp") && Offer.bAvailable && Offer.Cost <= HudState->Materials)
	{
		NetStatProofRevision = Offer.Revision;
		NetStatProofMaxHp = LocalPawn->MaxHp;
		TraceNet(FString::Printf(TEXT("NETVERIFY CLIENT STAT REQUEST id=%s slot=%d playerId=%d revision=%d cost=%d hpMax=%.2f"),
			*Offer.Id, PS->Slot, PS->GetPlayerId(), NetStatProofRevision, Offer.Cost, NetStatProofMaxHp));
		SendVerifyKey(EKeys::Three, true);
		SendVerifyKey(EKeys::Three, false);
	}
}

float AWS2PlayerController::GetHudAdrenalineSecondsLeft() const
{
	return HudState.IsValid() ? HudState->AdrenalineSecondsLeft : 0.f;
}

void AWS2PlayerController::RefreshHudState()
{
	if (!HudState.IsValid())
	{
		HudState = MakeShared<FWS2RunState>();
	}

	const int32 PreviousRun = HudState->RunSerial;
	const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	if (NetState)
	{
		const AWS2PlayerState* PS = GetPlayerState<AWS2PlayerState>();
		NetState->BuildHudState(PS ? PS->Slot : INDEX_NONE, *HudState);
	}
	else if (const AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		*HudState = GameMode->GetState();
	}
	if (PreviousRun > 0 && HudState->RunSerial > PreviousRun)
	{
		MaterialPickupUntil = 0.0;
		MaterialPickupBatch = 0;
		FlowCallout = WS2FlowFeel::FCalloutState();
		SecondaryReadyCue.Reset();
		if (HudWidget.IsValid())
		{
			HudWidget->ClearMaterialFlights();
		}
	}
	const AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
	if (NetState && GameMode)
	{
		const FWS2RunState& ModeState = GameMode->GetState();
		HudState->RunReportSummary = ModeState.RunReportSummary;
		HudState->RunReportPath = ModeState.RunReportPath;
		HudState->bRunReportAvailable = ModeState.bRunReportAvailable;
		// The guided first minutes are local to this machine's profile; remote
		// guests keep the replicated value (inactive).
		HudState->bGuidedFirstStepsActive = ModeState.bGuidedFirstStepsActive;
		HudState->FirstStepsMask = ModeState.FirstStepsMask;
		if (const UWS2SaveGame* LocalProfile = GameMode->GetProfile())
		{
			HudState->DiscoveredFusions = LocalProfile->DiscoveredFusions;
		}
	}
	else if (NetState && HasRunOutcome())
	{
		// Remote guest: no server GameMode here and no new network fields; build
		// the compact report from the values the result panel already has.
		FWS2RunReportData ClientReport;
		ClientReport.RunMode = HudState->RunMode;
		ClientReport.Outcome = HudState->Outcome;
		ClientReport.ArenaName = HudState->ArenaName;
		ClientReport.HeroName = HudState->HeroName;
		ClientReport.DailyDateKey = HudState->DailyDateKey;
		ClientReport.RunSeed = HudState->RunSeed;
		ClientReport.Wave = HudState->Wave;
		ClientReport.WaveTarget = HudState->WaveTarget;
		ClientReport.WavesCleared = HudState->WavesCleared;
		ClientReport.Kills = HudState->Kills;
		ClientReport.Level = HudState->Level;
		ClientReport.DeathCause = HudState->DeathCauseText;
		ClientReport.DeathTip = HudState->DeathTipText;
		ClientReport.MaterialsEnd = HudState->Materials;
		for (const FWS2WaveWeaponReport& Row : HudState->RunDamageByWeapon)
		{
			if (!(Row.DamageDealt > 0.0))
			{
				continue;
			}
			FWS2RunReportWeapon Weapon;
			Weapon.WeaponId = Row.WeaponId;
			Weapon.Name = Row.WeaponName.IsEmpty() ? Row.WeaponId : Row.WeaponName;
			Weapon.Damage = Row.DamageDealt;
			ClientReport.Weapons.Add(Weapon);
		}
		// Fallback when no run breakdown is available (older rows/summaries).
		if (ClientReport.Weapons.IsEmpty() && HudState->RunBestWeaponDamage > 0.0)
		{
			FWS2RunReportWeapon Weapon;
			Weapon.Name = HudState->RunBestWeaponName;
			Weapon.Damage = HudState->RunBestWeaponDamage;
			ClientReport.Weapons.Add(Weapon);
		}
		ClientReport.ProfileLevelBefore = HudState->ProfileLevelBefore;
		ClientReport.ProfileLevelAfter = HudState->ProfileLevel;
		ClientReport.BestWaveBefore = HudState->RunBestWaveBefore;
		ClientReport.BestWaveAfter = HudState->BestWave;
		ClientReport.MasteryXpGain = HudState->RunSummaryXpGain;
		ClientReport.bNewBest = HudState->bRunSummaryNewBest;
		ClientReport.Medal = HudState->RunSummaryMedal;
		ClientReport.bProfileApplied = HudState->bRunSummaryProfileApplied;
		ClientReport.UnlockedArenas = HudState->RunUnlockedArenas;
		ClientReport.bBrandmauer = HudState->bRunIsBrandmauer;
		HudState->RunReportSummary = WS2RunReport::BuildSummary(ClientReport);
		HudState->RunReportPath.Reset();
		HudState->bRunReportAvailable = !HudState->RunReportSummary.IsEmpty();
	}
	if (NetState && !GameMode)
	{
		// Remote guest: the fusion collection lives in this machine's own profile.
		if (CollectionCacheRun != HudState->RunSerial
			|| (HudState->bShopOpen && CollectionCacheRevision != HudState->ShopRevision))
		{
			CollectionCacheRun = HudState->RunSerial;
			CollectionCacheRevision = HudState->ShopRevision;
			CollectionCacheIds.Reset();
			if (const UWS2SaveGame* StoredProfile = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("WS2Profile"), 0)))
			{
				CollectionCacheIds = StoredProfile->DiscoveredFusions;
			}
		}
		HudState->DiscoveredFusions = CollectionCacheIds;
	}
	HudState->bCanSkipShop = HudState->bCanSkipShop && IsLocalController() && !HasRunOutcome();
	// The unified isometric 2.5D camera never covers the hero like the old
	// third-person lens, so the wave-1 hint stays visible in every mode.
	HudState->bThirdPersonCamera = false;
	if (bMobileUiProofForceWaiting && HudState->bShopOpen)
	{
		// Verification-only: render the co-op wait screen (title, hint and the
		// touch slap button) while the merchant shop is open.
		HudState->bWaitingForShopPeers = true;
		HudState->bLevelUp = false;
		HudState->bCanSkipShop = false;
		HudState->ShopWeaponSlots.Reset();
		HudState->FusionRecipes.Reset();
		HudState->ShopHint = TEXT("Geh zum Mitspieler. Y (Tastatur/Gamepad), Mittlere Maustaste oder Touch-Y gibt eine Schelle.");
		for (FWS2ShopOffer& Offer : HudState->ShopOffers)
		{
			Offer.bAvailable = false;
			Offer.bReserved = false;
		}
	}
	HudState->bCanRestartRun = IsLocalController() && GameMode && HasRunOutcome() && !bLeavingFinishedRun;
	HudState->Ability = {};
	HudState->PresentedWeaponId = NAME_None;
	HudState->DartRounds = INDEX_NONE;
	HudState->DartReloadLeft = 0.f;
	HudState->bEvadeAvailable = false;
	HudState->EvadeCooldownLeft = 0.f;
	HudState->EvadeCooldownLength = 0.f;
	HudState->AdrenalineSecondsLeft = 0.f;
	HudState->AdrenalineLength = 0.f;
	HudState->FlowStage = 0;
	HudState->FlowProgress = 0.f;
	HudState->bFlowZugabeReady = false;
	HudState->BuildBar = FWS2BuildBarHud();
	HudState->DeathCauseText.Reset();
	HudState->DeathTipText.Reset();
	if (const AWS2PlayerPawn* LocalPawn = IsLocalController() ? GetPawn<AWS2PlayerPawn>() : nullptr)
	{
		HudState->Ability = LocalPawn->GetHeroAbilityHud();
		HudState->PresentedWeaponId = FName(*LocalPawn->GetPresentedWeaponId());
		HudState->DartRounds = LocalPawn->GetDartRoundsRemaining();
		HudState->DartReloadLeft = LocalPawn->GetDartReloadSecondsLeft();
		const FWS2SecondaryWeaponHud Secondary = LocalPawn->GetSecondaryWeaponHud();
		if (Secondary.Tier != INDEX_NONE)
		{
			HudState->SecondaryWeaponName = Secondary.Name;
			HudState->SecondaryWeaponId = Secondary.Id;
			HudState->SecondaryWeaponTier = Secondary.Tier;
			HudState->SecondaryCooldownLeft = Secondary.CooldownLeft;
			HudState->SecondaryCooldownLength = Secondary.CooldownLength;
			HudState->bSecondaryWeaponReady = Secondary.bReady;
		}
		HudState->bEvadeAvailable = NetState && NetState->bRunStarted && NetState->bWaveActive &&
			!NetState->bShopOpen && NetState->Outcome == EWS2RunOutcome::InProgress && !LocalPawn->bDown;
		HudState->EvadeCooldownLeft = LocalPawn->GetEvadeCooldownLeft();
		HudState->EvadeCooldownLength = AWS2PlayerPawn::EvadeCooldown;
		HudState->AdrenalineSecondsLeft = LocalPawn->GetAdrenalineSecondsLeft();
		HudState->AdrenalineLength = WS2EvadeFeel::AdrenalineSeconds();
		HudState->FlowStage = LocalPawn->GetFlowStage();
		HudState->FlowProgress = LocalPawn->GetFlowProgress();
		HudState->FlowChainKills = LocalPawn->GetFlowChainKills();
		HudState->bFlowZugabeReady = LocalPawn->IsFlowZugabeReady();
		HudState->BuildBar = LocalPawn->GetBuildBarHud();
		if (!LocalPawn->GetDeathSourceName().IsEmpty() || !LocalPawn->GetDeathAttackName().IsEmpty() || LocalPawn->GetDeathDamage() > 0.f)
		{
			const WS2StageOne::FDeathCoach Coach = WS2StageOne::MakeDeathCoach(LocalPawn->GetDeathSourceName(),
				LocalPawn->GetDeathAttackName(), LocalPawn->GetDeathDamage(), LocalPawn->GetDeathDamageKind());
			HudState->DeathCauseText = Coach.CauseLine;
			HudState->DeathTipText = Coach.Tip;
		}
	}
	const bool bFlowCalloutActive = WS2FlowFeel::IsCalloutActive(IsLocalController(),
		HudState->Outcome == EWS2RunOutcome::InProgress, HudState->bWaveActive, HudState->bShopOpen, HudState->bPlayerDown);
	// HUD callouts run on real time like the Slate banners: hitstop and proof
	// time dilation must not stretch or freeze the fade.
	const float FlowDeltaSeconds = FMath::Clamp(static_cast<float>(FApp::GetDeltaTime()), 0.f, 0.25f);
	WS2FlowFeel::AdvanceCallout(FlowCallout, HudState->FlowStage, HudState->FlowChainKills,
		FlowDeltaSeconds, bFlowCalloutActive);
	HudState->FlowCalloutText = FlowCallout.Text;
	HudState->FlowCalloutSubline = FlowCallout.Subline;
	HudState->FlowCalloutColor = FlowCallout.Accent;
	HudState->FlowCalloutTime = FlowCallout.Remaining;
	HudState->FlowCalloutDuration = FlowCallout.Duration;
	if (IsLocalController())
	{
		const bool bActiveWave = HudState->Outcome == EWS2RunOutcome::InProgress && HudState->bWaveActive
			&& !HudState->bShopOpen && !HudState->bPlayerDown;
		const bool bHasSecondary = HudState->SecondaryWeaponTier != INDEX_NONE;
		const bool bSecondaryReady = bHasSecondary && HudState->bSecondaryWeaponReady;
		if (!bActiveWave)
		{
			SecondaryReadyCue.Reset();
		}
		else if (SecondaryReadyCue.Update(bHasSecondary, bSecondaryReady))
		{
			WS2Audio::Play(GetWorld(), WS2Audio::ESfx::SecondaryReady, FVector::ZeroVector, 0.5f);
		}
	}
#if !UE_BUILD_SHIPPING
	// Verification-only HUD state: show every bar so one capture can check its color.
	static const bool bAllBarsProof = FParse::Param(FCommandLine::Get(), TEXT("ws2hudallbars"));
	if (bAllBarsProof)
	{
		HudState->DartRounds = WS2Dart::MagazineSize;
		HudState->DartReloadLeft = 0.f;
		HudState->bBossAlive = true;
		HudState->BossName = TEXT("HUD-FARBPRÜFUNG");
		HudState->BossHpPct = 0.60f;
		HudState->BossPhase = 1;
	}
#endif
}

void AWS2PlayerController::UpdateHudCapture()
{
#if !UE_BUILD_SHIPPING
	// Verification-only: one full-viewport capture after the HUD has painted.
	// The all-bars and mobile layout switches are separate so the same path
	// captures every combination at any resolution.
	static const FString CapturePath = []()
	{
		FString Value;
		if (!FParse::Value(FCommandLine::Get(), TEXT("ws2hudshot="), Value) || Value.IsEmpty())
		{
			return FString();
		}
		return FPaths::ConvertRelativePathToFull(Value);
	}();
	if (CapturePath.IsEmpty() || bHudCaptureRequested || !HudWidget.IsValid() || !HudState.IsValid()
		|| !HudState->bWaveActive || HudState->bShopOpen || HudState->bPlayerDown || HasRunOutcome())
	{
		return;
	}
	// Wait for the first performance sample. Before it, the FPS row shows the
	// pre-sample zero and the capture is not a truthful HUD picture.
	if (HudState->AvgFps < 1.f)
	{
		HudCaptureFirstSampleAt = -1.0;
		HudCaptureReadyAt = -1.0;
		return;
	}
	const double Now = FPlatformTime::Seconds();
	if (HudCaptureFirstSampleAt < 0.0)
	{
		HudCaptureFirstSampleAt = Now;
	}
	// Wait for the second 5 s performance bucket. The first bucket still
	// includes the shader warm-up hitch, so it is not a settled FPS value.
	if (Now - HudCaptureFirstSampleAt < 5.5)
	{
		return;
	}
#if WITH_EDITOR
	// Finish any shader warm-up before the capture. The engine draws its
	// "Preparing Shaders" progress over the viewport while compilation runs.
	if (!bHudCaptureShadersFinished)
	{
		if (GShaderCompilingManager)
		{
			GShaderCompilingManager->FinishAllCompilation();
		}
		bHudCaptureShadersFinished = true;
	}
#endif
	if (HudCaptureReadyAt < 0.0)
	{
		HudCaptureReadyAt = FPlatformTime::Seconds();
	}
	// Let the HUD repaint with the live FPS value and the shader overlay clear.
	if (FPlatformTime::Seconds() - HudCaptureReadyAt < 0.5 || FScreenshotRequest::IsScreenshotRequested())
	{
		return;
	}
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(CapturePath), true);
	FScreenshotRequest::RequestScreenshot(CapturePath, true, false);
	bHudCaptureRequested = true;
	const FIntPoint ViewportSize = GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport
		? GEngine->GameViewport->Viewport->GetSizeXY() : FIntPoint(0, 0);
	UE_LOG(LogWS2Net, Display, TEXT("HUD CAPTURE file=%s viewport=%dx%d wave=%d fps=%.0f allbars=%d mobile=%d"),
		*CapturePath, ViewportSize.X, ViewportSize.Y, HudState->Wave, HudState->AvgFps,
		FParse::Param(FCommandLine::Get(), TEXT("ws2hudallbars")) ? 1 : 0,
		WS2_PROOF_FLAG("ws2mobilehudproof") ? 1 : 0);
#endif
}

void AWS2PlayerController::UpdateDamageNumberCapture()
{
#if !UE_BUILD_SHIPPING
	static const FString CapturePath = []()
	{
		FString Value;
		if (!FParse::Value(FCommandLine::Get(), TEXT("ws2damagenumbershot="), Value) || Value.IsEmpty())
		{
			return FString();
		}
		return FPaths::ConvertRelativePathToFull(Value);
	}();
	if (CapturePath.IsEmpty() || bDamageNumberCaptureRequested || !HudWidget.IsValid() || !HudState.IsValid()
		|| HudState->bShopOpen || HasRunOutcome() || FScreenshotRequest::IsScreenshotRequested())
	{
		return;
	}
	TArray<FWS2DamageNumberView> Active;
	GatherDamageNumbers(Active);
	int32 NormalCount = 0;
	int32 CritCount = 0;
	float MaxNormalAge = 0.f;
	float MaxCritAge = 0.f;
	for (const FWS2DamageNumberView& Number : Active)
	{
		if (Number.Age > 0.42f)
		{
			continue;
		}
		if (Number.bCrit)
		{
			++CritCount;
			MaxCritAge = FMath::Max(MaxCritAge, Number.Age);
		}
		else
		{
			++NormalCount;
			MaxNormalAge = FMath::Max(MaxNormalAge, Number.Age);
		}
	}
	if (NormalCount < 1 || CritCount < 1)
	{
		return;
	}
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(CapturePath), true);
	FScreenshotRequest::RequestScreenshot(CapturePath, true, false);
	bDamageNumberCaptureRequested = true;
	UE_LOG(LogWS2Net, Display, TEXT("DAMAGE NUMBER CAPTURE file=%s normal=%d crit=%d normalAge=%.2f critAge=%.2f"),
		*CapturePath, NormalCount, CritCount, MaxNormalAge, MaxCritAge);
#endif
}

void AWS2PlayerController::SaveCopyRunReport(FString& OutFeedback)
{
	FString ReportText;
	FString ReportPath;
	bool bSaved = false;
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		if (!GameMode->HasRunReport())
		{
			OutFeedback = TEXT("Kein Rundenbericht vorhanden.");
			return;
		}
		bSaved = GameMode->SaveRunReportFile(ReportPath, ReportText);
	}
	else if (HudState.IsValid() && HasRunOutcome())
	{
		FWS2RunReportData ClientReport;
		ClientReport.RunMode = HudState->RunMode;
		ClientReport.Outcome = HudState->Outcome;
		ClientReport.ArenaName = HudState->ArenaName;
		ClientReport.HeroName = HudState->HeroName;
		ClientReport.DailyDateKey = HudState->DailyDateKey;
		ClientReport.RunSeed = HudState->RunSeed;
		ClientReport.Wave = HudState->Wave;
		ClientReport.WaveTarget = HudState->WaveTarget;
		ClientReport.WavesCleared = HudState->WavesCleared;
		ClientReport.Kills = HudState->Kills;
		ClientReport.Level = HudState->Level;
		ClientReport.DeathCause = HudState->DeathCauseText;
		ClientReport.DeathTip = HudState->DeathTipText;
		ClientReport.MaterialsEnd = HudState->Materials;
		for (const FWS2WaveWeaponReport& Row : HudState->RunDamageByWeapon)
		{
			if (!(Row.DamageDealt > 0.0))
			{
				continue;
			}
			FWS2RunReportWeapon Weapon;
			Weapon.WeaponId = Row.WeaponId;
			Weapon.Name = Row.WeaponName.IsEmpty() ? Row.WeaponId : Row.WeaponName;
			Weapon.Damage = Row.DamageDealt;
			ClientReport.Weapons.Add(Weapon);
		}
		// Fallback when no run breakdown is available (older rows/summaries).
		if (ClientReport.Weapons.IsEmpty() && HudState->RunBestWeaponDamage > 0.0)
		{
			FWS2RunReportWeapon Weapon;
			Weapon.Name = HudState->RunBestWeaponName;
			Weapon.Damage = HudState->RunBestWeaponDamage;
			ClientReport.Weapons.Add(Weapon);
		}
		ClientReport.ProfileLevelBefore = HudState->ProfileLevelBefore;
		ClientReport.ProfileLevelAfter = HudState->ProfileLevel;
		ClientReport.BestWaveBefore = HudState->RunBestWaveBefore;
		ClientReport.BestWaveAfter = HudState->BestWave;
		ClientReport.MasteryXpGain = HudState->RunSummaryXpGain;
		ClientReport.bNewBest = HudState->bRunSummaryNewBest;
		ClientReport.Medal = HudState->RunSummaryMedal;
		ClientReport.bProfileApplied = HudState->bRunSummaryProfileApplied;
		ClientReport.UnlockedArenas = HudState->RunUnlockedArenas;
		ClientReport.bBrandmauer = HudState->bRunIsBrandmauer;
		ReportText = WS2RunReport::FormatText(ClientReport);
		const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WS2"));
		IFileManager::Get().MakeDirectory(*Directory, true);
		ReportPath = FPaths::Combine(Directory, WS2RunReport::BuildFileName(ClientReport, FDateTime::UtcNow(), HudState->RunSerial));
		bSaved = FFileHelper::SaveStringToFile(ReportText, *ReportPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
	if (ReportText.IsEmpty())
	{
		OutFeedback = TEXT("Kein Rundenbericht vorhanden.");
		return;
	}
	FPlatformApplicationMisc::ClipboardCopy(*ReportText);
	OutFeedback = bSaved
		? FString::Printf(TEXT("Bericht gespeichert und kopiert: %s"), *ReportPath)
		: FString(TEXT("Bericht kopiert (Datei konnte nicht gespeichert werden)."));
}

void AWS2PlayerController::ShowHud(const TSharedPtr<FWS2RunState>& InState)
{
	if (InState.IsValid())
	{
		HudState = InState;
	}
	if (!IsLocalController() || !HudState.IsValid() || bHudCreated || bMenuVisible || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	bool bMobileHud = UseMobileTouchLayout();
#if !UE_BUILD_SHIPPING
	bMobileHud = bMobileHud || WS2_PROOF_FLAG("ws2mobilehudproof");
#endif
	HudWidget = SNew(SWS2Hud)
		.Visibility(bMobileHud ? EVisibility::SelfHitTestInvisible : EVisibility::Visible)
		.MobileLayout(bMobileHud)
		.State(HudState)
		.LocalPlayerMarker_UObject(this, &AWS2PlayerController::GetLocalPlayerMarkerPosition)
		.LocalPlayerHead_UObject(this, &AWS2PlayerController::GetLocalPlayerHeadPosition)
		.MaterialPickup_UObject(this, &AWS2PlayerController::GetMaterialPickupText)
		.AbilityShortcut_Lambda([]
		{
			using EBinding = WS2Settings::EBinding;
			return FText::Format(FText::FromString(TEXT("{0} / {1}")), CombatKeyLabel(WS2Settings::Key(EBinding::Ability)),
				CombatKeyLabel(WS2Settings::Key(EBinding::PadAbility)));
		})
		.EvadeShortcut_Lambda([]
		{
			using EBinding = WS2Settings::EBinding;
			return FText::Format(FText::FromString(TEXT("{0} / {1}")), CombatKeyLabel(WS2Settings::Key(EBinding::Evade)),
				CombatKeyLabel(WS2Settings::Key(EBinding::PadEvade)));
		})
		.MovementShortcut_Lambda([]
		{
			using EBinding = WS2Settings::EBinding;
			return FText::Format(FText::FromString(TEXT("{0} {1} {2} {3}")),
				WS2Settings::Key(EBinding::MoveUp).GetDisplayName(false), WS2Settings::Key(EBinding::MoveLeft).GetDisplayName(false),
				WS2Settings::Key(EBinding::MoveDown).GetDisplayName(false), WS2Settings::Key(EBinding::MoveRight).GetDisplayName(false));
		})
		.OnPickShop_UObject(this, &AWS2PlayerController::PickShop)
		.OnRecycleShopWeapon_UObject(this, &AWS2PlayerController::RecycleShopWeapon)
		.OnFuseShopWeapons_UObject(this, &AWS2PlayerController::FuseShopWeapons)
		.OnRerollShop_UObject(this, &AWS2PlayerController::RerollShop)
		.OnChooseWaveContract_UObject(this, &AWS2PlayerController::ChooseWaveContract)
		.OnToggleShopReservation_UObject(this, &AWS2PlayerController::ToggleShopReservation)
		.OnSkipShop_UObject(this, &AWS2PlayerController::SkipShop)
		.OnSkipFirstSteps_UObject(this, &AWS2PlayerController::SkipFirstSteps)
		.OnRestartRun_UObject(this, &AWS2PlayerController::RestartFinishedRun)
		.OnLeaveRun_UObject(this, &AWS2PlayerController::LeaveFinishedRun)
		.OnSaveCopyRunReport_UObject(this, &AWS2PlayerController::SaveCopyRunReport)
		.GatherAbilityPaths_UObject(this, &AWS2PlayerController::GatherAbilityCuePaths)
		.GatherDamageNumbers_UObject(this, &AWS2PlayerController::GatherDamageNumbers);
	GEngine->GameViewport->AddViewportWidgetContent(HudWidget.ToSharedRef(), 10);
	bHudCreated = true;
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		GameMode->SetFrameTag(TEXT("hud-rebuild"));
	}
}

void AWS2PlayerController::UpdateHudOverlayInput()
{
	if (!IsLocalController() || bMenuVisible || PauseWidget.IsValid() || bLanChatOpen)
	{
		return;
	}
	const bool bOverlayOpen = HasRunOutcome() || (HudState.IsValid() && HudState->bShopOpen);
	if (bOverlayOpen && HudWidget.IsValid() && GetLocalPlayer() && FSlateApplication::IsInitialized())
	{
		const int32 UserIndex = FSlateApplication::Get().GetUserIndexForController(GetLocalPlayer()->GetControllerId());
		if (UserIndex >= 0)
		{
			HudWidget->UpdateOverlayFocus(UserIndex);
		}
	}
	if (bHudOverlayHasInput == bOverlayOpen)
	{
		return;
	}
	bHudOverlayHasInput = bOverlayOpen;
	bShowMouseCursor = bOverlayOpen;
	if (bOverlayOpen)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}

void AWS2PlayerController::ReleaseMobileTouchControls()
{
	const bool bHadControls = MobileTouchWidget.IsValid() || MobileTouchActive.IsSet() || bTouchDroveMove;
	if (!bHadControls)
	{
		return;
	}
	if (MobileTouchWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(MobileTouchWidget.ToSharedRef());
	}
	MobileTouchWidget.Reset();
	MobileTouchShopMode.Reset();
	TouchHold.Clear();
	bTouchDroveMove = false;
	if (AWS2PlayerPawn* TouchPawn = GetPawn<AWS2PlayerPawn>())
	{
		TouchPawn->SetTouchMovement(FVector2D::ZeroVector);
	}
#if PLATFORM_ANDROID
	// Hiding alone leaves the virtual joystick ticking with its captured pointer.
	ActivateTouchInterface(nullptr);
#endif
	MobileTouchActive.Reset();
}

void AWS2PlayerController::CreateTouchInterface()
{
#if PLATFORM_ANDROID
	// Client restart can recreate the engine interface independently of the HUD.
	if (UseMobileTouchLayout() && (!MobileTouchActive.IsSet() || !MobileTouchActive.GetValue()))
	{
		return;
	}
#endif
	Super::CreateTouchInterface();
}

void AWS2PlayerController::UpdateMobileTouchControls(const AWS2GameState* NetState)
{
	if (!IsLocalController() || !UseMobileTouchLayout() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	const bool bShowRunMenu = NetState && NetState->bRunStarted && !bMenuVisible
		&& !NetState->bShopOpen && !PauseWidget.IsValid() && !HasRunOutcome();
	if (!bTouchLayoutLoaded)
	{
		TouchLayout = WS2Touch::Load();
		bTouchLayoutLoaded = true;
	}
	if (HudWidget.IsValid())
	{
		// The HUD clears its top-left card and top-right stack from the active touch profile.
		const bool bLowVision = WS2InterfaceStyle::LowVisionEnabled();
		const int32 EffectiveTouchSize = WS2Touch::EffectiveSizePercent(TouchLayout.SizePercent, bLowVision);
		const WS2Touch::FOverlayMetrics TouchMetrics = WS2Touch::MeasureOverlay(TouchLayout, bLowVision, EffectiveTouchSize);
		WS2HudLayout::FMobileTouchHudParams TouchHud;
		TouchHud.bActive = TouchLayout.bEnabled;
		TouchHud.bLeftHanded = TouchLayout.bLeftHanded;
		TouchHud.bOneHand = TouchLayout.bOneHand;
		TouchHud.Cell = TouchMetrics.Cell;
		TouchHud.Face = TouchMetrics.Face;
		TouchHud.Margin = TouchMetrics.Margin;
		TouchHud.DPadOffsetX = TouchLayout.DPadOffsetX * 0.01f * TouchMetrics.Cell;
		TouchHud.DPadOffsetY = TouchLayout.DPadOffsetY * 0.01f * TouchMetrics.Cell;
		TouchHud.FaceOffsetX = TouchLayout.FaceOffsetX * 0.01f * TouchMetrics.Face;
		TouchHud.FaceOffsetY = TouchLayout.FaceOffsetY * 0.01f * TouchMetrics.Face;
		TouchHud.MenuBottom = TouchLayout.bLeftHanded ? 18.f : (WS2Touch::BottomEdgeInset + 3.f * TouchMetrics.Face + 12.f);
		TouchHud.MenuHeight = bLowVision ? 70.f : 83.f;
		// Waiting for peers shows the large Y on the right; the card stack already keeps 14 to the edge.
		TouchHud.ShopSlapReserve = FMath::Max(0.f, TouchMetrics.Margin + TouchMetrics.ShopCell + 10.f - 14.f);
		HudWidget->SetMobileTouchHudParams(TouchHud);
	}
	if (bShowRunMenu && !MobileMenuWidget.IsValid())
	{
		if (!bTouchLayoutLoaded)
		{
			TouchLayout = WS2Touch::Load();
			bTouchLayoutLoaded = true;
		}
		// Keep the run menu above the bottom-right touch button cluster so the
		// top-right area stays free for the wave and enemy cards.
		float MenuBottomPadding = 18.f;
		if (!TouchLayout.bLeftHanded)
		{
			const int32 EffectiveTouchSize = WS2Touch::EffectiveSizePercent(TouchLayout.SizePercent,
				WS2InterfaceStyle::LowVisionEnabled());
			const WS2Touch::FOverlayMetrics MenuMetrics = WS2Touch::MeasureOverlay(TouchLayout,
				WS2InterfaceStyle::LowVisionEnabled(), EffectiveTouchSize);
			MenuBottomPadding = WS2Touch::BottomEdgeInset + 3.f * MenuMetrics.Face + 12.f;
		}
		MobileMenuWidget = SNew(SSafeZone)
			.Visibility(EVisibility::SelfHitTestInvisible)
			[
				SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom)
				.Padding(FMargin(18.f, 0.f, 18.f, MenuBottomPadding))
				[
					SNew(SBox).MinDesiredWidth(184.f).MinDesiredHeight(WS2InterfaceStyle::LowVisionEnabled() ? 70.f : 83.f)
					[
						SNew(SWS2FocusButton)
							.ButtonStyle(&WS2InterfaceStyle::Button()).HAlign(HAlign_Center).VAlign(VAlign_Center)
						.TouchMethod(EButtonTouchMethod::Down)
						.AccessibleText(FText::FromString(TEXT("Spielmenü öffnen")))
						.OnClicked_Lambda([this] { TogglePause(); return FReply::Handled(); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("Menü")))
							.Font_Lambda([] { return WS2InterfaceStyle::Font(31.f); })
						]
					]
				]
			];
		GEngine->GameViewport->AddViewportWidgetContent(MobileMenuWidget.ToSharedRef(), 26);
	}
	else if (!bShowRunMenu && MobileMenuWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(MobileMenuWidget.ToSharedRef());
		MobileMenuWidget.Reset();
	}
	const bool bRunActive = NetState && NetState->bRunStarted && GetPawn<AWS2PlayerPawn>() && HudWidget.IsValid()
		&& !bMenuVisible && !PauseWidget.IsValid() && !HasRunOutcome() && !bLanChatOpen;
	if (!bRunActive)
	{
		ReleaseMobileTouchControls();
		return;
	}

	if (!bTouchLayoutLoaded)
	{
		TouchLayout = WS2Touch::Load();
		bTouchLayoutLoaded = true;
	}
	if (!TouchLayout.bEnabled)
	{
		ReleaseMobileTouchControls();
		return;
	}

	const bool bShopMode = NetState->bShopOpen;
	if (bShopMode)
	{
		// The run clusters disappear when the shop opens; do not leave a finger
		// state behind that would keep walking.
		TouchHold.Clear();
		ApplyTouchMovement();
	}
#if PLATFORM_ANDROID
	// Keep the movement stick, but only while the shop is closed. The shop uses
	// its own large Y button instead of the stick.
	const bool bStickActive = !bShopMode;
	if (!MobileTouchActive.IsSet() || MobileTouchActive.GetValue() != bStickActive)
	{
		MobileTouchActive = bStickActive;
		if (bStickActive)
		{
			if (!MobileTouchInterface)
			{
				const FSoftObjectPath DefaultInterface = GetDefault<UInputSettings>()->DefaultTouchInterface;
				UTouchInterface* Template = Cast<UTouchInterface>(DefaultInterface.TryLoad());
				if (Template && !Template->Controls.IsEmpty())
				{
					// Reuse the cooked engine touch textures and keep only the movement control.
					MobileTouchInterface = DuplicateObject<UTouchInterface>(Template, this);
					MobileTouchInterface->Controls.SetNum(1);
					FTouchInputControl& Stick = MobileTouchInterface->Controls[0];
					Stick.MainInputKey = EKeys::Gamepad_LeftX;
					Stick.AltInputKey = EKeys::Gamepad_LeftY;
					Stick.Center = FVector2D(0.15, 0.77);
					Stick.bTreatAsButton = false;
					MobileTouchInterface->bPreventRecenter = true;
					MobileTouchInterface->ActivationDelay = 0.f;
					MobileTouchInterface->StartupDelay = 0.f;
					MobileTouchInterface->ActiveOpacity = 0.78f;
					MobileTouchInterface->InactiveOpacity = 0.32f;
				}
				else
				{
					UE_LOG(LogWS2Net, Error, TEXT("Android movement touch interface unavailable: %s"), *DefaultInterface.ToString());
				}
			}
			if (MobileTouchInterface)
			{
				ActivateTouchInterface(MobileTouchInterface);
			}
		}
		else
		{
			ActivateTouchInterface(nullptr);
		}
	}
#else
	(void)bShopMode;
#endif

	if (!MobileTouchWidget.IsValid() || !MobileTouchShopMode.IsSet() || MobileTouchShopMode.GetValue() != bShopMode)
	{
		if (MobileTouchWidget.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(MobileTouchWidget.ToSharedRef());
			MobileTouchWidget.Reset();
		}
		MobileTouchShopMode = bShopMode;
		WS2Touch::FHandlers Handlers;
		Handlers.OnAction = [this](WS2Touch::EAction Action, bool bPressed)
		{
			if (bPressed)
			{
				WS2Touch::PlayHaptic(TouchLayout);
			}
			HandleTouchAction(Action, bPressed);
		};
		Handlers.IsEnabled = [this](WS2Touch::EAction Action)
		{
			return IsTouchActionEnabled(Action);
		};
		Handlers.IsShopMode = [bShopMode]() { return bShopMode; };
		MobileTouchWidget = WS2Touch::MakeOverlay(TouchLayout, Handlers);
		GEngine->GameViewport->AddViewportWidgetContent(MobileTouchWidget.ToSharedRef(), 15);
	}
}

void AWS2PlayerController::RebuildMobileTouchControls()
{
	if (MobileTouchWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(MobileTouchWidget.ToSharedRef());
	}
	MobileTouchWidget.Reset();
	MobileTouchShopMode.Reset();
	TouchHold.Clear();
	bTouchDroveMove = false;
	TouchLayout = WS2Touch::Load();
	bTouchLayoutLoaded = true;
}

void AWS2PlayerController::HandleTouchAction(WS2Touch::EAction Action, bool bPressed)
{
	using E = WS2Touch::EAction;
	if (WS2Touch::IsMoveAction(Action))
	{
		if (bPressed)
		{
			TouchHold.Press(Action);
		}
		else
		{
			TouchHold.Release(Action);
		}
		ApplyTouchMovement();
		return;
	}
	if (!bPressed || !IsTouchActionEnabled(Action))
	{
		return;
	}
	switch (Action)
	{
	case E::Fire:       RequestFire(); break;
	case E::Ability:    RequestAbility(); break;
	case E::Evade:      RequestEvade(); break;
	case E::Slap:       RequestShopSlap(); break;
	case E::ShopReroll: RerollShop(); break;
	case E::ShopSkip:   SkipShop(); break;
	case E::ShopClose:  CancelShopOrLeaveRun(); break;
	case E::Pause:      TogglePause(); break;
	default:            break;
	}
}

bool AWS2PlayerController::IsTouchActionEnabled(WS2Touch::EAction Action) const
{
	using E = WS2Touch::EAction;
	if (bMenuVisible || PauseWidget.IsValid() || bLanChatOpen || HasRunOutcome())
	{
		return false;
	}
	switch (Action)
	{
	case E::Slap:
		return HudState.IsValid() && WS2Touch::SlapGate(HudState->bShopOpen,
			HudState->bWaitingForShopPeers, HudState->bLevelUp, false, false);
	case E::ShopReroll:
	case E::ShopSkip:
	case E::ShopClose:
		return HudState.IsValid() && HudState->bShopOpen;
	case E::Ability:
		return HudState.IsValid() && HudState->bWaveActive && !HudState->bPlayerDown
			&& HudState->Ability.bAvailable && !HudState->Ability.bPassive
			&& HudState->Ability.CooldownLeft <= FWS2AbilityInput::BufferSeconds + KINDA_SMALL_NUMBER;
	case E::Evade:
		return HudState.IsValid() && HudState->bEvadeAvailable
			&& HudState->EvadeCooldownLeft <= FWS2EvadeInput::BufferSeconds + KINDA_SMALL_NUMBER;
	default:
		return true;
	}
}

void AWS2PlayerController::ApplyTouchMovement()
{
	const bool bBlocked = !IsLocalController() || bMenuVisible || PauseWidget.IsValid()
		|| bLanChatOpen || HasRunOutcome();
	if (bBlocked)
	{
		TouchHold.Clear();
	}
	AWS2PlayerPawn* TouchPawn = GetPawn<AWS2PlayerPawn>();
	const FVector2D Axis = bBlocked ? FVector2D::ZeroVector : TouchHold.MoveAxis();
	if (!Axis.IsNearlyZero())
	{
		if (TouchPawn)
		{
			TouchPawn->SetTouchMovement(Axis);
			bTouchDroveMove = true;
		}
		return;
	}
	// One zero frame is enough to hand control back to the stick and keyboard.
	if (bTouchDroveMove && TouchPawn)
	{
		TouchPawn->SetTouchMovement(FVector2D::ZeroVector);
	}
	bTouchDroveMove = false;
}

bool AWS2PlayerController::HasRunOutcome() const
{
	return HudState.IsValid() && HudState->Outcome != EWS2RunOutcome::InProgress;
}

void AWS2PlayerController::RestartFinishedRun()
{
	if (!HasAuthority() || !IsLocalController() || !HasRunOutcome() || bLeavingFinishedRun)
	{
		return;
	}
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		GameMode->RestartFinishedRun();
	}
}

void AWS2PlayerController::LeaveFinishedRun()
{
	if (HasRunOutcome())
	{
		ReturnToTitle();
	}
}

void AWS2PlayerController::ReturnToTitle()
{
	BeginLocalDeparture(false);
}

void AWS2PlayerController::BeginLocalDeparture(bool bQuitGame)
{
	if (!IsLocalController() || bLeavingFinishedRun)
	{
		return;
	}
	bLeavingFinishedRun = true;
	bQuitOnDeparture = bQuitGame;
	if (UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient())
	{
		Reconnect->Clear();
	}
	if (PauseWidget.IsValid())
	{
		HidePause();
	}
	StopLanDiscovery();
	if (HasAuthority())
	{
		StopLanBeacon();
	}
	GLastNetClientAt = 0.0;
	GReconnectDeadline = 0.0;
	if (GetNetMode() == NM_Client && HasLiveServerLink())
	{
		bLanDeparturePending = true;
		GetWorldTimerManager().SetTimer(LanDepartureTimer, this, &AWS2PlayerController::FinishLocalDeparture, 0.75f, false);
		ServerAbandonReconnect();
		return;
	}
	if (GetNetMode() == NM_ListenServer)
	{
		AWS2GameMode* GameMode = GetWorld()->GetAuthGameMode<AWS2GameMode>();
		AWS2PlayerController* Guest = nullptr;
		TArray<uint8> Bytes;
		if (GameMode && GameMode->MakeLanContinuation(Guest, Bytes))
		{
			Guest->OutgoingLanContinuation = FGuid::NewGuid();
			Guest->ClientReceiveLanContinuation(Guest->OutgoingLanContinuation, Bytes);
			GetWorldTimerManager().SetTimer(LanDepartureTimer, this, &AWS2PlayerController::FinishLocalDeparture, 2.5f, false);
			WS2PackageTrace::Write(TEXT("LAN HOST CONTINUATION sent"));
			return;
		}
	}
	FinishLocalDeparture();
}

void AWS2PlayerController::FinishLocalDeparture()
{
	bLanDeparturePending = false;
	GetWorldTimerManager().ClearTimer(LanDepartureTimer);
	if (bQuitOnDeparture)
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	}
	else
	{
		UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Maps/L_Arena")), true);
	}
}

UWS2LanReconnectClientSubsystem* AWS2PlayerController::GetLanReconnectClient() const
{
	UWorld* World = GetWorld();
	UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UWS2LanReconnectClientSubsystem>() : nullptr;
}

UWS2RelaySubsystem* AWS2PlayerController::GetRelaySubsystem() const
{
	UWorld* World = GetWorld();
	UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UWS2RelaySubsystem>() : nullptr;
}

void AWS2PlayerController::ClientReceiveLanContinuation_Implementation(FGuid TransferId, const TArray<uint8>& Bytes)
{
	if (GetNetMode() != NM_Client || !IsLocalController() || bLeavingFinishedRun || !TransferId.IsValid())
	{
		return;
	}
	UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient();
	UWS2SoloCheckpoint* Save = UWS2SoloCheckpoint::ReadLanContinuation(Bytes);
	if (!Reconnect || !Save)
	{
		return;
	}
	Reconnect->Clear();
	Reconnect->HoldLanContinuation(Save);
	bLeavingFinishedRun = true;
	ServerAcknowledgeLanContinuation(TransferId);
	GetWorldTimerManager().SetTimer(LanContinuationTimer, this, &AWS2PlayerController::ContinueLanAsSolo, 0.24f, false);
	WS2PackageTrace::Write(TEXT("LAN HOST CONTINUATION accepted"));
}

void AWS2PlayerController::ServerAcknowledgeLanContinuation_Implementation(FGuid TransferId)
{
	if (!TransferId.IsValid() || TransferId != OutgoingLanContinuation || GetNetMode() != NM_ListenServer)
	{
		return;
	}
	OutgoingLanContinuation.Invalidate();
	AWS2PlayerController* Host = Cast<AWS2PlayerController>(GetWorld()->GetFirstPlayerController());
	if (Host && Host->IsLocalController() && Host->bLeavingFinishedRun)
	{
		Host->GetWorldTimerManager().SetTimer(Host->LanDepartureTimer, Host, &AWS2PlayerController::FinishLocalDeparture, 0.85f, false);
		WS2PackageTrace::Write(TEXT("LAN HOST CONTINUATION acknowledged"));
	}
}

void AWS2PlayerController::ContinueLanAsSolo()
{
	UGameplayStatics::OpenLevel(this, FName(TEXT("L_Arena")), true, TEXT("ws2hostcontinue=1"));
}

void AWS2PlayerController::ClientAcknowledgeReconnectAbandon_Implementation()
{
	if (bLanDeparturePending)
	{
		FinishLocalDeparture();
	}
}

void AWS2PlayerController::ClientReceiveReconnectCredential_Implementation(FGuid RunId, const FString& Token)
{
	if (GetNetMode() == NM_Client && IsLocalController() && !bNetVerify && !bLeavingFinishedRun)
	{
		if (UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient())
		{
			Reconnect->Remember(GetNetConnection(), RunId, Token);
		}
	}
}

void AWS2PlayerController::ClientRequestReconnectClaim_Implementation(FGuid RunId)
{
	if (GetNetMode() != NM_Client || !IsLocalController() || bLeavingFinishedRun)
	{
		return;
	}
	const UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient();
	const FString* Token = Reconnect ? Reconnect->GetClaimToken(GetNetConnection(), RunId) : nullptr;
	ServerClaimReconnect(Token ? RunId : FGuid(), Token ? *Token : FString());
}

void AWS2PlayerController::ClientReconnectClaimResult_Implementation(bool bRestored)
{
	if (GetNetMode() == NM_Client && IsLocalController() && !bLeavingFinishedRun)
	{
		UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient();
		if (Reconnect && Reconnect->CompleteAttempt(bRestored))
		{
			TraceNet(bRestored ? TEXT("LAN SESSION RESUME result=restored") : TEXT("LAN SESSION RESUME result=fresh"));
		}
	}
}

void AWS2PlayerController::ToggleCameraMode()
{
	if (!IsLocalController())
	{
		return;
	}
	AWS2ArenaCamera* Camera = LocalCamera.Get();
	if (!Camera)
	{
		Camera = Cast<AWS2ArenaCamera>(GetViewTarget());
	}
	if (!Camera)
	{
		return;
	}
	// Brotato camera: fixed distance, the old zoom key is intentionally inert.
	Camera->SetWideZoom(false);
	WS2Settings::SetWideCameraZoom(false);
	UE_LOG(LogWS2Net, Display, TEXT("CAMERA fixed zoom=off"));
}

void AWS2PlayerController::EscapeOrPause()
{
	if (HasRunOutcome() && !bPausedByMe)
	{
		LeaveFinishedRun();
		return;
	}
	TogglePause();
}

void AWS2PlayerController::CancelShopOrLeaveRun()
{
	if (HasRunOutcome())
	{
		LeaveFinishedRun();
	}
	else if (HudWidget.IsValid())
	{
		HudWidget->CloseShopInventory();
	}
}

void AWS2PlayerController::RequestShopSlap()
{
	if (IsLocalController() && !bMenuVisible && !PauseWidget.IsValid() && HudState.IsValid()
		&& HudState->bShopOpen && !HudState->bLevelUp && HudState->bWaitingForShopPeers)
	{
		ServerRequestShopSlap();
	}
}

void AWS2PlayerController::ServerRequestShopSlap_Implementation()
{
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		GameMode->TryShopSlap(GetPawn<AWS2PlayerPawn>());
	}
}

void AWS2PlayerController::ClientPlayShopSlap_Implementation()
{
	if (WS2_PROOF_FLAG("ws2shopslapproof"))
	{
		WS2PackageTrace::Write(TEXT("SHOP SLAP accepted by recipient"));
	}
	if (HudWidget.IsValid())
	{
		HudWidget->PlayShopSlapFlash();
	}
	if (const APawn* LocalPawn = GetPawn())
	{
		WS2Audio::Play(GetWorld(), WS2Audio::ESfx::HitMelee, LocalPawn->GetActorLocation(), 0.65f);
	}
}

bool AWS2PlayerController::RefreshHiddenCaptureHud()
{
	if (FSlateApplication::IsInitialized() && FSlateApplication::Get().IsRenderingOffScreen() && GEngine && GEngine->GameViewport)
	{
		// Hidden-window Slate can retain its HUD construction values after travel.
		GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
		HudWidget.Reset();
		bHudCreated = false;
		ShowHud(HudState);
	}
	return HudWidget.IsValid();
}

void AWS2PlayerController::CaptureShopProof()
{
	static const bool bCaptureMerchant = WS2_PROOF_FLAG("ws2shopmerchantproof");
	if (!HudWidget.IsValid() || !HudState.IsValid() || !HudState->bShopOpen || HudState->bLevelUp == bCaptureMerchant ||
		HudState->ShopOffers.IsEmpty())
	{
		return;
	}

	if (!ShopProofScreenshotName.IsEmpty() && (FScreenshotRequest::IsScreenshotRequested() || !RefreshHiddenCaptureHud()))
	{
		return;
	}

	const FString Summary = HudWidget->GetShopProofSummary();
	if (Summary.IsEmpty())
	{
		return;
	}

	bShopProofRequested = false;
	UE_LOG(LogWS2Net, Display, TEXT("%s"), *Summary);
	TraceNet(Summary);

	if (!ShopProofScreenshotName.IsEmpty())
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(ShopProofScreenshotName), true);
		const FString Marker = FString::Printf(TEXT("SHOP HUD SHOT REQUEST screenshot=%s"), *ShopProofScreenshotName);
		UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
		TraceNet(Marker);
		FScreenshotRequest::RequestScreenshot(ShopProofScreenshotName, true, false);
	}
}

void AWS2PlayerController::UpdateRunOutcomeProof(const AWS2GameState* NetState)
{
	if ((!bRunOutcomeProof && RunOutcomeScreenshotName.IsEmpty() && RunProgressScreenshotName.IsEmpty()) || !IsLocalController() || !NetState ||
		!NetState->bRunStarted || !HudState.IsValid() || HudState->RunSerial <= 0)
	{
		return;
	}
	const TCHAR* RoleName = GetNetMode() == NM_Client ? TEXT("CLIENT") : (GetNetMode() == NM_ListenServer ? TEXT("HOST") : TEXT("SOLO"));
	const EWS2RunOutcome Outcome = HudState->Outcome;
	const TCHAR* OutcomeName = Outcome == EWS2RunOutcome::Defeat ? TEXT("defeat") :
		(Outcome == EWS2RunOutcome::Victory ? TEXT("victory") : TEXT("in_progress"));
	if (LastTracedRunSerial != HudState->RunSerial || LastTracedRunOutcome != Outcome)
	{
		LastTracedRunSerial = HudState->RunSerial;
		LastTracedRunOutcome = Outcome;
		const FString Marker = FString::Printf(TEXT("RUN OUTCOME VIEW role=%s run=%d outcome=%s wave=%d players=%d materials=%d"),
			RoleName, HudState->RunSerial, OutcomeName, HudState->Wave, NetState->NumPlayers(), HudState->Materials);
		UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
		TraceNet(Marker);
	}

	if (HudState->WaveTarget > 0 && HudWidget.IsValid())
	{
		FString TrackText, ResultTrackText, SummaryText;
		float ProgressFraction = 0.f;
#if !UE_BUILD_SHIPPING
		TrackText = HudWidget->GetRunProgressTextForTest();
		ResultTrackText = HudWidget->GetResultProgressTextForTest();
		SummaryText = HudWidget->GetResultSummaryTextForTest();
		ProgressFraction = HudWidget->GetRunProgressFractionForTest();
#endif
		const FString Signature = FString::Printf(TEXT("run=%d outcome=%s wave=%d cleared=%d target=%d bestBefore=%d best=%d levelBefore=%d level=%d xp=%d newBest=%d applied=%d medal=%d unlocked=%s | %s | %s | %s"),
			HudState->RunSerial, OutcomeName, HudState->Wave, HudState->WavesCleared, HudState->WaveTarget,
			HudState->RunBestWaveBefore, HudState->BestWave, HudState->ProfileLevelBefore, HudState->ProfileLevel,
			HudState->RunSummaryXpGain, HudState->bRunSummaryNewBest ? 1 : 0, HudState->bRunSummaryProfileApplied ? 1 : 0,
			HudState->RunSummaryMedal, *HudState->RunUnlockedArenas, *TrackText, *ResultTrackText, *SummaryText);
		if (LastTracedProgressSignature != Signature)
		{
			LastTracedProgressSignature = Signature;
			const FString Marker = FString::Printf(TEXT("RUN PROGRESS VIEW role=%s run=%d outcome=%s wave=%d cleared=%d target=%d fraction=%.3f bestBefore=%d best=%d levelBefore=%d level=%d xp=%d newBest=%d applied=%d medal=%d unlocked=[%s] track=[%s] resultTrack=[%s] summary=[%s]"),
				RoleName, HudState->RunSerial, OutcomeName, HudState->Wave, HudState->WavesCleared, HudState->WaveTarget,
				ProgressFraction, HudState->RunBestWaveBefore, HudState->BestWave, HudState->ProfileLevelBefore,
				HudState->ProfileLevel, HudState->RunSummaryXpGain, HudState->bRunSummaryNewBest ? 1 : 0,
				HudState->bRunSummaryProfileApplied ? 1 : 0, HudState->RunSummaryMedal, *HudState->RunUnlockedArenas,
				*TrackText, *ResultTrackText, *SummaryText);
			UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
			TraceNet(Marker);
		}
#if !UE_BUILD_SHIPPING
		if (GetNetMode() == NM_Client && bRunOutcomeProof && Outcome == EWS2RunOutcome::Victory &&
			LastCoopClientProofRun != HudState->RunSerial)
		{
			LastCoopClientProofRun = HudState->RunSerial;
			const FString ProgressDisplay = HudWidget->GetResultProgressDisplayTextForTest();
			const FString SummaryDisplay = HudWidget->GetResultSummaryDisplayTextForTest();
			const bool bClientOk = HudState->Wave == 20 && HudState->WavesCleared == 20 && HudState->WaveTarget == 20 &&
				HudState->bRunSummaryProfileApplied && HudState->bRunSummaryNewBest && HudState->RunBestWaveBefore == 0 &&
				HudState->BestWave == 20 && HudState->RunSummaryXpGain > 0 && HudState->RunSummaryMedal > 0 &&
				HudState->ProfileLevel > HudState->ProfileLevelBefore && !HudState->RunUnlockedArenas.IsEmpty() &&
				ResultTrackText.Contains(TEXT("20/20")) && SummaryText.Contains(TEXT("20/20")) &&
				SummaryText.Contains(TEXT("Profil-Level")) && SummaryText.Contains(TEXT("Arena-Medaille")) &&
				!ProgressDisplay.IsEmpty() && !SummaryDisplay.IsEmpty();
			const bool bSuppressVerdict = CoopVerdictOverride == TEXT("suppress");
			const bool bForcedFail = CoopVerdictOverride == TEXT("fail");
			const bool bForcedMismatch = CoopVerdictOverride == TEXT("mismatch");
			const bool bSendPass = bClientOk && !bForcedFail;
			const TCHAR* VerdictResult = bSuppressVerdict ? TEXT("SUPPRESSED") : (bSendPass ? TEXT("PASS") : TEXT("FAIL"));
			const FString SentSummaryDisplay = bForcedMismatch ? SummaryDisplay + TEXT(" [forced mismatch]") : SummaryDisplay;
			const FString LoggedProgressDisplay = ProgressDisplay.Replace(TEXT("\n"), TEXT("\\n"));
			const FString LoggedSummaryDisplay = SummaryDisplay.Replace(TEXT("\n"), TEXT("\\n"));
			const FString Marker = FString::Printf(WS2_PROOF_TEXT(TEXT("RUN COOP PROOF CLIENT result=%s clientOk=%d sent=%d override=[%s] run=%d outcome=victory wave=%d cleared=%d target=%d bestBefore=%d best=%d levelBefore=%d level=%d xp=%d newBest=%d applied=%d medal=%d fraction=%.3f unlocked=[%s] track=[%s] resultTrack=[%s] summary=[%s] progressDisplay=[%s] summaryDisplay=[%s]"), TEXT("%s%d%d%s%d%d%d%d%d%d%d%d%d%d%d%d%.3f%s%s%s%s%s%s")),
				VerdictResult, bClientOk ? 1 : 0, bSuppressVerdict ? 0 : 1, *CoopVerdictOverride, HudState->RunSerial, HudState->Wave, HudState->WavesCleared,
				HudState->WaveTarget, HudState->RunBestWaveBefore, HudState->BestWave, HudState->ProfileLevelBefore,
				HudState->ProfileLevel, HudState->RunSummaryXpGain, HudState->bRunSummaryNewBest ? 1 : 0,
				HudState->bRunSummaryProfileApplied ? 1 : 0, HudState->RunSummaryMedal, ProgressFraction,
				*HudState->RunUnlockedArenas, *TrackText, *ResultTrackText, *SummaryText,
				*LoggedProgressDisplay, *LoggedSummaryDisplay);
			UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
			TraceNet(Marker);
			if (!bSuppressVerdict)
			{
				ServerSubmitCoopProofVerdict(HudState->RunSerial, bSendPass, HudState->Wave, HudState->WavesCleared,
					HudState->WaveTarget, HudState->RunBestWaveBefore, HudState->BestWave, HudState->ProfileLevelBefore,
					HudState->ProfileLevel, HudState->RunSummaryXpGain, HudState->bRunSummaryNewBest,
					HudState->bRunSummaryProfileApplied, HudState->RunSummaryMedal, ProgressFraction, TrackText,
					ResultTrackText, SummaryText, ProgressDisplay, SentSummaryDisplay);
			}
		}
#endif
		if (!RunProgressScreenshotName.IsEmpty() && Outcome == EWS2RunOutcome::InProgress &&
			HudState->WavesCleared == RunProgressScreenshotWave && !FScreenshotRequest::IsScreenshotRequested() &&
			RefreshHiddenCaptureHud())
		{
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(RunProgressScreenshotName), true);
			const FString Marker = FString::Printf(TEXT("RUN PROGRESS SHOT role=%s run=%d wave=%d cleared=%d target=%d screenshot=%s"),
				RoleName, HudState->RunSerial, HudState->Wave, HudState->WavesCleared, HudState->WaveTarget, *RunProgressScreenshotName);
			UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
			TraceNet(Marker);
			FScreenshotRequest::RequestScreenshot(RunProgressScreenshotName, true, false);
			RunProgressScreenshotName.Reset();
		}
	}

	const bool bRevivePending = Outcome == EWS2RunOutcome::InProgress && HudState->bPlayerDown && HudState->ReviveSecondsLeft > 0.f;
	if (bLastTracedRevivePending != bRevivePending)
	{
		bLastTracedRevivePending = bRevivePending;
		const FString Marker = FString::Printf(TEXT("RUN REVIVE VIEW role=%s run=%d pending=%d wave=%d players=%d"),
			RoleName, HudState->RunSerial, bRevivePending ? 1 : 0, HudState->Wave, NetState->NumPlayers());
		UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
		TraceNet(Marker);
	}

	static int32 DelayRunSerial = -1;
	static double DelaySince = 0.0;
	static int32 ScrollAppliedSerial = -1;
	static bool bScrollSettling = false;
	static double ScrollSettledAt = 0.0;
	if (RunOutcomeScreenshotName.IsEmpty() || Outcome == EWS2RunOutcome::InProgress || !HudWidget.IsValid() ||
		FScreenshotRequest::IsScreenshotRequested() || (!bScrollSettling && !RefreshHiddenCaptureHud()))
	{
		if (!RunOutcomeScreenshotName.IsEmpty() && Outcome != EWS2RunOutcome::InProgress && bRunOutcomeProof)
		{
			UE_LOG(LogWS2Net, Display, TEXT("RUN OUTCOME SHOT WAIT outcome=%s name=%d hud=%d requested=%d menu=%d created=%d"),
				OutcomeName, RunOutcomeScreenshotName.IsEmpty() ? 0 : 1, HudWidget.IsValid() ? 1 : 0,
				FScreenshotRequest::IsScreenshotRequested() ? 1 : 0, bMenuVisible ? 1 : 0, bHudCreated ? 1 : 0);
		}
		return;
	}
	// Dev capture helpers: -ws2runoutcomeshotdelay=<seconds> lets Slate settle the
	// result panel before the shot; -ws2runoutcomescroll=1|2 scrolls the touch
	// result panel to the damage breakdown or to the end. The offscreen capture
	// helper rebuilds the HUD every tick, so after applying the scroll the HUD is
	// left untouched for a few frames until Slate has applied the scroll offset.
	{
		float ShotDelay = 0.f;
		FParse::Value(FCommandLine::Get(), TEXT("ws2runoutcomeshotdelay="), ShotDelay);
		int32 ScrollMode = 0;
		FParse::Value(FCommandLine::Get(), TEXT("ws2runoutcomescroll="), ScrollMode);
		(void)ScrollMode;
		const double NowReal = FPlatformTime::Seconds();
		if (bScrollSettling)
		{
			if (NowReal - ScrollSettledAt < 0.5)
			{
				return;
			}
			bScrollSettling = false;
		}
		else
		{
			if (DelayRunSerial != HudState->RunSerial)
			{
				DelayRunSerial = HudState->RunSerial;
				DelaySince = NowReal;
				return;
			}
#if !UE_BUILD_SHIPPING
			if (ScrollMode != 0 && ScrollAppliedSerial != HudState->RunSerial
				&& NowReal - DelaySince >= ShotDelay * 0.5)
			{
				ScrollAppliedSerial = HudState->RunSerial;
				bool bScrolled = false;
				if (HudWidget.IsValid())
				{
					if (const TSharedPtr<SScrollBox> ResultScroll = HudWidget->GetResultScrollWidgetForTest())
					{
						if (ScrollMode == 2)
						{
							ResultScroll->ScrollToEnd();
							bScrolled = true;
						}
						else if (const TSharedPtr<STextBlock> Heading = HudWidget->GetResultDamageBreakdownHeadingWidgetForTest())
						{
							ResultScroll->ScrollDescendantIntoView(Heading, false, EDescendantScrollDestination::TopOrLeft, 12.f);
							bScrolled = true;
						}
					}
				}
				if (bScrolled)
				{
					bScrollSettling = true;
					ScrollSettledAt = NowReal;
					return;
				}
			}
#endif
			if (NowReal - DelaySince < ShotDelay)
			{
				return;
			}
		}
	}
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(RunOutcomeScreenshotName), true);
	const FString Marker = FString::Printf(TEXT("RUN OUTCOME SHOT role=%s run=%d outcome=%s screenshot=%s"),
		RoleName, HudState->RunSerial, OutcomeName, *RunOutcomeScreenshotName);
	UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
	TraceNet(Marker);
	FScreenshotRequest::RequestScreenshot(RunOutcomeScreenshotName, true, false);
	RunOutcomeScreenshotName.Reset();
}

FText AWS2PlayerController::GetMaterialPickupText() const
{
	return MaterialPickupUntil > 0.0 && FPlatformTime::Seconds() < MaterialPickupUntil
		? MaterialPickupText : FText::GetEmpty();
}

void AWS2PlayerController::GatherDamageNumbers(TArray<FWS2DamageNumberView>& Out) const
{
	if (!IsLocalController() || !GetWorld() || bMenuVisible || PauseWidget.IsValid() || HasRunOutcome()
		|| !HudState.IsValid() || HudState->bShopOpen)
	{
		return;
	}
	int32 Width = 0;
	int32 Height = 0;
	GetViewportSize(Width, Height);
	if (Width <= 0 || Height <= 0)
	{
		return;
	}
	const AWS2Crowd* Crowd = nullptr;
	const TActorIterator<AWS2Crowd> It(GetWorld());
	if (It)
	{
		Crowd = *It;
	}
	if (!Crowd)
	{
		return;
	}
	constexpr double Lifetime = 0.78;
	const double Now = FPlatformTime::Seconds();
	for (const AWS2Crowd::FDamageNumber& Number : Crowd->GetDamageNumbers())
	{
		const double Age = Now - Number.StartedAt;
		if (Age < 0.0 || Age >= Lifetime)
		{
			continue;
		}
		FVector2D ScreenPosition;
		if (!ProjectWorldLocationToScreen(Number.WorldLocation, ScreenPosition) || ScreenPosition.ContainsNaN()
			|| !FMath::IsWithinInclusive(ScreenPosition.X, 0.0, static_cast<double>(Width))
			|| !FMath::IsWithinInclusive(ScreenPosition.Y, 0.0, static_cast<double>(Height)))
		{
			continue;
		}
		FWS2DamageNumberView& View = Out.AddDefaulted_GetRef();
		View.ViewportPosition = FVector2D(ScreenPosition.X / Width, ScreenPosition.Y / Height);
		View.Amount = Number.Amount;
		View.Radius = Number.Radius;
		View.Age = static_cast<float>(Age);
		View.bCrit = Number.bCrit;
		View.Hits = Number.Hits;
	}
}

TOptional<FVector2D> AWS2PlayerController::GetLocalPlayerMarkerPosition() const
{
	const APawn* LocalPawn = GetPawn();
	const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	if (!IsValid(LocalPawn) || !NetState || !NetState->bRunStarted || NetState->bShopOpen || HasRunOutcome() || PauseWidget.IsValid())
	{
		return {};
	}

	return ProjectHudPosition(LocalPawn->GetActorLocation());
}

TOptional<FVector2D> AWS2PlayerController::GetLocalPlayerHeadPosition() const
{
	const APawn* LocalPawn = GetPawn();
	const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	if (!IsValid(LocalPawn) || !NetState || !NetState->bRunStarted || NetState->bShopOpen || HasRunOutcome() || PauseWidget.IsValid())
	{
		return {};
	}

	FVector Origin, Extent;
	LocalPawn->GetActorBounds(false, Origin, Extent);
	const FVector Location = LocalPawn->GetActorLocation();
	return ProjectHudPosition(FVector(Location.X, Location.Y, Origin.Z + Extent.Z + 16.0));
}

TOptional<FVector2D> AWS2PlayerController::ProjectHudPosition(const FVector& WorldPosition) const
{
	int32 Width = 0;
	int32 Height = 0;
	GetViewportSize(Width, Height);
	FVector2D ScreenPosition;
	if (Width <= 0 || Height <= 0 || !ProjectWorldLocationToScreen(WorldPosition, ScreenPosition) ||
		!FMath::IsWithinInclusive(ScreenPosition.X, 0.0, static_cast<double>(Width)) ||
		!FMath::IsWithinInclusive(ScreenPosition.Y, 0.0, static_cast<double>(Height)))
	{
		return {};
	}
	return FVector2D(ScreenPosition.X / Width, ScreenPosition.Y / Height);
}

bool AWS2PlayerController::AppendLocalDamageCuePaths(const AWS2GameState& NetState, TArray<FWS2AbilityScreenPath>& Paths) const
{
	AWS2PlayerPawn* LocalPawn = GetPawn<AWS2PlayerPawn>();
	const UWorld* World = GetWorld();
	if (!IsLocalController() || !IsValid(LocalPawn) || !World || World->IsPaused() || bMenuVisible || PauseWidget.IsValid() ||
		!NetState.bRunStarted || !NetState.bWaveActive || NetState.bShopOpen || HasRunOutcome() || LocalPawn->bDown)
	{
		return false;
	}

	constexpr double CueDuration = 0.55;
	const FWS2PlayerDamageCue& Cue = LocalPawn->GetDamageCue();
	const double Age = World->GetTimeSeconds() - Cue.ReceivedAt;
	if (Cue.Sequence == 0 || Age < 0.0 || Age >= CueDuration)
	{
		return false;
	}

	int32 Width = 0;
	int32 Height = 0;
	GetViewportSize(Width, Height);
	const FVector Anchor = LocalPawn->GetActorLocation();
	FVector2D Center;
	if (Width <= 0 || Height <= 0 || !ProjectWorldLocationToScreen(Anchor, Center) ||
		!FMath::IsWithinInclusive(Center.X, 0.0, static_cast<double>(Width)) ||
		!FMath::IsWithinInclusive(Center.Y, 0.0, static_cast<double>(Height)))
	{
		return false;
	}

	FVector2D Direction = FVector2D::ZeroVector;
	FVector2D Source;
	const bool bPoison = Cue.Kind == EWS2IncomingDamage::Poison;
	if (!bPoison && !Cue.TowardSource.IsNearlyZero() && ProjectWorldLocationToScreen(
		Anchor + FVector(Cue.TowardSource.X, Cue.TowardSource.Y, 0.0) * 64.0, Source))
	{
		Direction = (Source - Center).GetSafeNormal();
	}
	const bool bDirectional = !Direction.IsNearlyZero();
	const double Phase = Age / CueDuration;
	const float Severity = FMath::Clamp(Cue.Severity, 0.f, 1.f);
	const float Opacity = (0.82f + 0.18f * Severity) * static_cast<float>(1.0 - FMath::SmoothStep(0.35, 1.0, Phase));
	const double Scale = FMath::Clamp(Height / 900.0, 0.85, 1.5);
	const double Radius = (36.0 + 4.0 * Severity + 6.0 * Phase) * Scale;
	FLinearColor Tint = bPoison ? WS2GroundMarkers::Color(WS2GroundMarkers::EColor::StatusPoisonSpark)
		: WS2GroundMarkers::Color(WS2GroundMarkers::EColor::RefProjectile);
	Tint.A = Opacity;

	const int32 FirstPath = Paths.Num();
	const auto AddPath = [&](TConstArrayView<FVector2D> Points)
	{
		FWS2AbilityScreenPath Path;
		Path.Tint = Tint;
		Path.Points.Reserve(Points.Num());
		for (const FVector2D& Point : Points)
		{
			Path.Points.Emplace(static_cast<float>((Center.X + Point.X) / Width),
				static_cast<float>((Center.Y + Point.Y) / Height));
		}
		// bLocal identifies a hero ability or evade in the existing capture proof.
		if (HasOnScreenPoint(Path))
		{
			Paths.Add(MoveTemp(Path));
		}
	};
	const auto AddArc = [&](double Angle, double HalfSpan)
	{
		constexpr int32 Segments = 12;
		TArray<FVector2D, TInlineAllocator<Segments + 1>> Points;
		for (int32 Step = 0; Step <= Segments; ++Step)
		{
			const double Theta = Angle + HalfSpan * (2.0 * Step / Segments - 1.0);
			Points.Emplace(FMath::Cos(Theta) * Radius, FMath::Sin(Theta) * Radius);
		}
		AddPath(Points);
	};

	if (bDirectional)
	{
		AddArc(FMath::Atan2(Direction.Y, Direction.X), 0.54);
		const FVector2D Side(-Direction.Y, Direction.X);
		const FVector2D Base = Direction * (Radius + 5.0 * Scale);
		const FVector2D Chevron[] = { Base + Side * (6.0 * Scale), Direction * (Radius + 11.0 * Scale),
			Base - Side * (6.0 * Scale) };
		AddPath(MakeArrayView(Chevron));
	}
	else
	{
		AddArc(0.0, 0.75);
		AddArc(PI, 0.75);
	}

	const int32 VisiblePaths = Paths.Num() - FirstPath;
	static const bool bTraceDamage = [] {
		int32 TraceDamage = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2damagetrace="), TraceDamage) && TraceDamage > 0;
	}();
	if (bTraceDamage && VisiblePaths > 0 && (LastDamageViewPawn.Get() != LocalPawn || LastDamageViewSequence != Cue.Sequence))
	{
		LastDamageViewPawn = LocalPawn;
		LastDamageViewSequence = Cue.Sequence;
		const TCHAR* TraceRole = GetNetMode() == NM_Client ? TEXT("CLIENT") : GetNetMode() == NM_ListenServer ? TEXT("HOST") : TEXT("SOLO");
		TraceNet(FString::Printf(TEXT("PLAYER DAMAGE VIEW role=%s wave=%d serial=%d kind=%d directional=%d paths=%d alpha=%.3f x=%.1f y=%.1f dirX=%.3f dirY=%.3f"),
			TraceRole, NetState.Wave, Cue.Sequence, static_cast<int32>(Cue.Kind), bDirectional ? 1 : 0, VisiblePaths,
			Opacity, Center.X, Center.Y, Direction.X, Direction.Y));
	}
	return bDirectional && VisiblePaths > 0;
}

void AWS2PlayerController::AppendLocalBladePath(const AWS2PlayerPawn& LocalPawn, TArray<FWS2AbilityScreenPath>& Paths) const
{
	FVector GripWorld;
	FVector TipWorld;
	float Opacity;
	bool bSaw;
	if (!LocalPawn.GetActiveBladeEdge(GripWorld, TipWorld, Opacity, bSaw))
	{
		return;
	}
	const TOptional<FVector2D> Grip = ProjectHudPosition(GripWorld);
	const TOptional<FVector2D> Tip = ProjectHudPosition(TipWorld);
	if (!Grip.IsSet() || !Tip.IsSet())
	{
		return;
	}

	int32 Width = 0;
	int32 Height = 0;
	GetViewportSize(Width, Height);
	const FVector2D Pixels(Width, Height);
	const FVector2D Delta = (Tip.GetValue() - Grip.GetValue()) * Pixels;
	const double Length = Delta.Size();
	if (Length < 4.0)
	{
		return;
	}
	const double Unit = FMath::Clamp(Height / 900.0, 0.85, 1.5);
	const FVector2D Side(Delta.Y / Length, -Delta.X / Length);
	const auto Edge = [&](double Along, double Across)
	{
		return FVector2f(Grip.GetValue() + (Delta * Along + Side * Across * Unit) / Pixels);
	};

	// A thin keyline over world effects keeps the cutting edge visible.
	// Its ends follow the rendered weapon, without enlarging the hit arc.
	FWS2AbilityScreenPath& EdgePath = Paths.AddDefaulted_GetRef();
	if (bSaw)
	{
		EdgePath.Tint = WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoreWhite);
		EdgePath.Tint.A = Opacity;
		EdgePath.Points = { Edge(0.34, 3.8), Edge(0.84, 3.8), Edge(0.96, 2.8), Edge(1.0, 0.0),
			Edge(0.95, -2.6), Edge(0.84, -3.2), Edge(0.44, -3.2) };
	}
	else
	{
		EdgePath.Tint = WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopEvade);
		EdgePath.Tint.A = Opacity;
		EdgePath.Points = { Edge(0.30, 2.6), Edge(0.75, 2.6), Edge(1.0, 0.0), Edge(0.56, -1.9) };
	}

	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2bladevisibilitytrace"));
	if (bTrace)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("BLADE EDGE id=%s start=(%.1f,%.1f) tip=(%.1f,%.1f) opacity=%.2f"),
			bSaw ? TEXT("kettensaege") : TEXT("knife"), Grip.GetValue().X * Width, Grip.GetValue().Y * Height,
			Tip.GetValue().X * Width, Tip.GetValue().Y * Height, Opacity));
	}
}

void AWS2PlayerController::GatherAbilityCuePaths(TArray<FWS2AbilityScreenPath>& Paths, EWS2AbilityPathLayer PathLayer) const
{
	UWorld* World = GetWorld();
	const AWS2GameState* NetState = World ? World->GetGameState<AWS2GameState>() : nullptr;
	const AWS2PlayerPawn* LocalPawn = GetPawn<AWS2PlayerPawn>();
	if (!NetState || !NetState->bRunStarted || World->IsPaused() || bMenuVisible || HasRunOutcome() || !IsValid(LocalPawn))
	{
		return;
	}

	if (PathLayer == EWS2AbilityPathLayer::LocalBlade)
	{
		if (!NetState->bShopOpen && !PauseWidget.IsValid())
		{
			AppendLocalBladePath(*LocalPawn, Paths);
		}
		return;
	}

	const bool bDrawWorld = PathLayer != EWS2AbilityPathLayer::ScreenEdge;
	const bool bDrawIngress = PathLayer != EWS2AbilityPathLayer::World;
	if (bDrawWorld)
	{
		AppendLocalDamageCuePaths(*NetState, Paths);
	}
	const double ServerTime = NetState->GetServerWorldTimeSeconds();
	TArray<const FWS2AbilityCue*, TInlineAllocator<4>> ActiveCues;
	if (bDrawWorld && NetState->bWaveActive && !NetState->bShopOpen)
	{
		for (TActorIterator<AWS2PlayerPawn> It(World); It; ++It)
		{
			const FWS2AbilityCue& Cue = It->GetHeroAbilityCue();
			if (IsAbilityCueActive(Cue, ServerTime))
			{
				ActiveCues.Add(&Cue);
			}
			const FWS2AbilityCue& Evade = It->GetEvadeCue();
			if (IsAbilityCueActive(Evade, ServerTime))
			{
				ActiveCues.Add(&Evade);
			}
		}
	}
	const bool bHasBossWarning = NetState->BossWarnings.ContainsByPredicate([ServerTime, bDrawWorld](const FWS2BossWarning& Warning) {
		return (bDrawWorld || BossWarningScreen::SupportsIngress(Warning.Style)) && IsBossWarningActive(Warning, ServerTime);
	});
	const bool bDrawOffscreen = PathLayer == EWS2AbilityPathLayer::ScreenEdge
		|| PathLayer == EWS2AbilityPathLayer::All;
	TArray<FWS2ThreatMarker> ThreatMarkers;
	TArray<FWS2DangerMarker> DangerMarkers;
	TArray<FWS2CoopMarker> CoopMarkers;
	const AWS2Crowd* Crowd = nullptr;
	if (bDrawOffscreen)
	{
		const AWS2PlayerState* LocalState = GetPlayerState<AWS2PlayerState>();
		NetState->GetCoopMarkers(LocalState ? LocalState->Slot : INDEX_NONE, CoopMarkers);
		CoopMarkers.RemoveAll([](const FWS2CoopMarker& Marker) { return !Marker.bDown; });
		TActorIterator<AWS2Crowd> CrowdIt(World);
		if (CrowdIt)
		{
			Crowd = *CrowdIt;
			CrowdIt->GetThreatMarkers(ThreatMarkers);
			CrowdIt->GetDangerMarkers(DangerMarkers);
		}
	}
	if (ActiveCues.IsEmpty() && !bHasBossWarning && ThreatMarkers.IsEmpty() && DangerMarkers.IsEmpty() && CoopMarkers.IsEmpty())
	{
		return;
	}

	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	UGameViewportClient* ViewportClient = World->GetGameViewport();
	FViewport* Viewport = ViewportClient ? ViewportClient->GetGameViewport() : nullptr;
	FSceneViewProjectionData Projection;
	if (!LocalPlayer || !Viewport || !LocalPlayer->GetProjectionData(Viewport, Projection))
	{
		return;
	}
	const FIntPoint Size = Viewport->GetSizeXY();
	if (Size.X <= 0 || Size.Y <= 0)
	{
		return;
	}
	const FIntRect ViewRect = Projection.GetConstrainedViewRect();
	const FMatrix ViewProjection = Projection.ComputeViewProjectionMatrix();
	const FVector2D PixelSize(Size.X, Size.Y);
	const FBox2D PixelView(FVector2D(ViewRect.Min.X, ViewRect.Min.Y), FVector2D(ViewRect.Max.X, ViewRect.Max.Y));
	const FBox2D NormalizedView(PixelView.Min / PixelSize, PixelView.Max / PixelSize);
	const auto Normalize = [&PixelSize](const FVector2D& Screen)
	{
		return FVector2f(Screen / PixelSize);
	};
	const double Unit = FMath::Clamp(Size.Y / 900.0, 0.85, 1.5);
	const FWS2AbilityCue* LocalCue = &LocalPawn->GetHeroAbilityCue();
	const FWS2AbilityCue* LocalEvade = &LocalPawn->GetEvadeCue();
	const auto AddProjectedPath = [&](TConstArrayView<FVector> WorldPoints, const FLinearColor& Tint,
		bool bAccent, bool bLocal, int32 BossSerial, bool bRequireVisible = false) -> bool
	{
		if (!bDrawWorld)
		{
			FVector2D From, To;
			return WorldPoints.Num() == 2
				&& FSceneView::ProjectWorldToScreen(WorldPoints[0], ViewRect, ViewProjection, From)
				&& FSceneView::ProjectWorldToScreen(WorldPoints[1], ViewRect, ViewProjection, To)
				&& BossWarningScreen::SegmentOverlaps(From, To, PixelView);
		}
		FWS2AbilityScreenPath Path;
		Path.Points.Reserve(WorldPoints.Num());
		Path.Tint = Tint;
		Path.bAccent = bAccent;
		Path.bLocal = bLocal;
		Path.BossSerial = BossSerial;
		for (const FVector& Point : WorldPoints)
		{
			FVector2D Screen;
			if (!FSceneView::ProjectWorldToScreen(Point, ViewRect, ViewProjection, Screen))
			{
				return false;
			}
			Path.Points.Add(Normalize(Screen));
		}
		if (BossSerial > 0 || bRequireVisible)
		{
			bool bVisible = false;
			for (int32 Index = 1; Index < Path.Points.Num() && !bVisible; ++Index)
			{
				bVisible = BossWarningScreen::SegmentOverlaps(FVector2D(Path.Points[Index - 1]),
					FVector2D(Path.Points[Index]), NormalizedView);
			}
			if (!bVisible)
			{
				return false;
			}
		}
		Paths.Add(MoveTemp(Path));
		return true;
	};

	for (const FWS2AbilityCue* ActiveCue : ActiveCues)
	{
		const FWS2AbilityCue& Cue = *ActiveCue;
		const double Phase = (ServerTime - Cue.StartTime) / (Cue.EndTime - Cue.StartTime);
		FLinearColor Tint = FLinearColor::FromSRGBColor(Cue.Tint);
		Tint.A *= static_cast<float>(FMath::Clamp((1.0 - Phase) * 5.0, 0.0, 1.0));

		auto AddPath = [&](TConstArrayView<FVector> WorldPoints, bool bAccent)
		{
			AddProjectedPath(WorldPoints, Tint, bAccent, ActiveCue == LocalCue || ActiveCue == LocalEvade, 0);
		};

		auto AddArc = [&](double Radius, double Begin, double Span, bool bSector, bool bAccent)
		{
			constexpr int32 Segments = 32;
			TArray<FVector, TInlineAllocator<Segments + 3>> Points;
			if (bSector)
			{
				Points.Add(Cue.Origin);
			}
			for (int32 Step = 0; Step <= Segments; ++Step)
			{
				const double Angle = Begin + Span * Step / Segments;
				Points.Add(Cue.Origin + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.0));
			}
			if (bSector)
			{
				Points.Add(Cue.Origin);
			}
			AddPath(Points, bAccent);
		};

		if (Cue.Shape == EWS2AbilityCueShape::DartVolley)
		{
			FVector2D Start, Target;
			if (!FSceneView::ProjectWorldToScreen(Cue.Origin, ViewRect, ViewProjection, Start)
				|| !FSceneView::ProjectWorldToScreen(Cue.Target, ViewRect, ViewProjection, Target))
			{
				continue;
			}

			const FVector2D TravelDirection = (Target - Start).GetSafeNormal();
			const FVector2D Ahead = TravelDirection.IsNearlyZero() ? FVector2D(0.0, -1.0) : TravelDirection;
			const FVector2D Side(-Ahead.Y, Ahead.X);
			const double Travel = FMath::Clamp(Phase, 0.0, 1.0);
			const double Spread = FMath::Sin(Travel * UE_DOUBLE_PI * 0.5) * 55.0 * Unit;
			const FLinearColor Fletching(0.96f, 0.12f, 0.20f, 1.f);
			const FLinearColor Shaft(1.f, 0.75f, 0.36f, 1.f);
			const auto DartStroke = [&](TConstArrayView<FVector2D> Pixels, const FLinearColor& Color, bool bAccent)
			{
				FWS2AbilityScreenPath& Stroke = Paths.AddDefaulted_GetRef();
				Stroke.Tint = Color;
				Stroke.bAccent = bAccent;
				for (const FVector2D& Pixel : Pixels)
				{
					Stroke.Points.Add(Normalize(Pixel));
				}
			};
			for (int32 Index = 0; Index < WS2Dart::MagazineSize; ++Index)
			{
				const double Lane = 2.0 * Index / (WS2Dart::MagazineSize - 1) - 1.0;
				const FVector2D Tip = FMath::Lerp(Start, Target, Travel) + Side * Lane * Spread;
				const FVector2D Tail = Tip - Ahead * (17.0 * Unit);
				const FVector2D ShaftPoints[] = { Tail, Tip };
				const FVector2D FlightPoints[] = { Tail + Side * (3.4 * Unit),
					Tail + Ahead * (5.0 * Unit), Tail - Side * (3.4 * Unit) };
				DartStroke(MakeArrayView(ShaftPoints), Shaft, false);
				DartStroke(MakeArrayView(FlightPoints), Fletching, false);
			}
		}
		else if (Cue.Shape == EWS2AbilityCueShape::Bullseye)
		{
			const int32 OuterRingIndex = Paths.Num();
			AddArc(Cue.Radius, 0.0, UE_TWO_PI, false, false);
			FBox2D RingBounds(ForceInit);
			if (Paths.IsValidIndex(OuterRingIndex))
			{
				for (const FVector2f& Point : Paths[OuterRingIndex].Points)
				{
					RingBounds += FVector2D(Point);
				}
			}
			AddArc(Cue.Radius * 0.67, 0.0, UE_TWO_PI, false, true);
			AddArc(Cue.Radius * 0.27, 0.0, UE_TWO_PI, false, false);
			FVector2D Anchor;
			if (FSceneView::ProjectWorldToScreen(Cue.Origin, ViewRect, ViewProjection, Anchor)
				&& BossWarningScreen::ContainsPoint(PixelView, Anchor))
			{
				const double MarginX = FMath::Min(61.0 * Unit, PixelView.GetSize().X * 0.5);
				Anchor.X = FMath::Clamp(Anchor.X, PixelView.Min.X + MarginX, PixelView.Max.X - MarginX);
				Anchor.Y = FMath::Max(PixelView.Min.Y + 29.0 * Unit, Anchor.Y - (22.0 + 14.0 * Phase) * Unit);
				FWS2AbilityScreenPath& Word = Paths.AddDefaulted_GetRef();
				Word.Label = TEXT("BULLSEYE");
				Word.Tint = WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoreWhite);
				Word.Tint.A = Tint.A;
				Word.LabelSubjectBounds = RingBounds;
				Word.Points.Add(Normalize(Anchor));
			}
		}
		else if (Cue.Shape == EWS2AbilityCueShape::Cone)
		{
			const FVector Delta = Cue.Target - Cue.Origin;
			const double Center = FMath::Atan2(Delta.Y, Delta.X);
			const double HalfAngle = FMath::DegreesToRadians(static_cast<double>(Cue.Radius));
			AddArc(Delta.Size2D(), Center - HalfAngle, 2.0 * HalfAngle, true, false);
		}
		else if (Cue.Shape == EWS2AbilityCueShape::Line)
		{
			const FVector Delta = Cue.Target - Cue.Origin;
			const FVector Side = FVector(-Delta.Y, Delta.X, 0.0).GetSafeNormal() * Cue.Radius;
			const FVector Points[] = { Cue.Origin + Side, Cue.Target + Side, Cue.Target - Side,
				Cue.Origin - Side, Cue.Origin + Side };
			AddPath(MakeArrayView(Points), false);
		}
		else if (Cue.Radius > 0.f && Cue.Shape != EWS2AbilityCueShape::WaterJet)
		{
			AddArc(Cue.Radius, 0.0, 2.0 * PI, false, false);
			if (Cue.Shape == EWS2AbilityCueShape::Field || Cue.Shape == EWS2AbilityCueShape::Burst)
			{
				const double InnerScale = Cue.Shape == EWS2AbilityCueShape::Field
					? 0.78 + 0.06 * FMath::Sin(Phase * 4.0 * PI)
					: FMath::Lerp(0.30, 0.92, Phase);
				AddArc(Cue.Radius * InnerScale, 0.0, 2.0 * PI, false, true);
			}
		}
	}

	FVector2D PlayerScreen;
	if (bHasBossWarning && bDrawIngress
		&& !FSceneView::ProjectWorldToScreen(LocalPawn->GetActorLocation(), ViewRect, ViewProjection, PlayerScreen))
	{
		PlayerScreen = PixelView.GetCenter();
	}
	for (const FWS2BossWarning& Warning : NetState->BossWarnings)
	{
		if (!IsBossWarningActive(Warning, ServerTime))
		{
			continue;
		}
		const float Phase = static_cast<float>((ServerTime - Warning.StartTime) / (Warning.ImpactTime - Warning.StartTime));
		const WS2CombatReadability::FCombatMarkerStyle& BossStyle =
			WS2CombatReadability::MarkerStyle(WS2CombatReadability::EMarker::BossAttack);
		FLinearColor BossBase = BossStyle.Color;
		BossBase.A = 0.84f;
		FLinearColor BossAlert = BossStyle.AlertColor;
		BossAlert.A = 1.f;
		const float PulseScale = WS2CombatReadability::IntensityScale(
			WS2CombatReadability::EMarker::BossAttack, WS2InterfaceStyle::ReduceFlashEnabled());
		const float Pulse = 0.5f + 0.5f * FMath::Sin(static_cast<float>(ServerTime) * 8.5f);
		const float Blend = FMath::Clamp(Phase * 0.84f + (Pulse - 0.5f) * 0.30f * PulseScale + 0.08f, 0.f, 1.f);
		const FLinearColor Tint = FMath::Lerp(BossBase, BossAlert, Blend);
		using BossWarningScreen::FIngressChevron;
		TArray<FIngressChevron, TInlineAllocator<16>> Ingress;
		FVector2D BossScreen;
		const bool bOffscreen = bDrawIngress && BossWarningScreen::SupportsIngress(Warning.Style) &&
			FSceneView::ProjectWorldToScreen(Warning.Origin, ViewRect, ViewProjection, BossScreen) &&
			!BossWarningScreen::ContainsPoint(PixelView, BossScreen);
		if (!bDrawWorld && !bOffscreen)
		{
			continue;
		}
		BuildBossWarningWorldPaths(Warning, [&](TConstArrayView<FVector> WorldPoints, bool bAccent, const FVector* RayEnd)
		{
			if (AddProjectedPath(WorldPoints, Tint, bAccent, false, Warning.Serial) || !bOffscreen || !RayEnd)
			{
				return;
			}
			FVector2D EndScreen;
			FIngressChevron Arrow;
			if (FSceneView::ProjectWorldToScreen(*RayEnd, ViewRect, ViewProjection, EndScreen) &&
				BossWarningScreen::PlaceIngressChevron(BossScreen, EndScreen, PixelView, PlayerScreen, Unit, Arrow))
			{
				Ingress.Add(Arrow);
			}
		});

		// Prefer lanes near the local player. Keep the outlines distinct when nearby rays converge.
		Ingress.StableSort([](const FIngressChevron& A, const FIngressChevron& B)
		{
			return A.DistanceSquared < B.DistanceSquared;
		});
		constexpr int32 MaxIngress = 3;
		TArray<FVector2D, TInlineAllocator<MaxIngress>> DrawnTips;
		for (const FIngressChevron& Arrow : Ingress)
		{
			if (DrawnTips.ContainsByPredicate([&](const FVector2D& Tip)
				{ return (Tip - Arrow.Tip).SizeSquared() < FMath::Square(16.0 * Unit); }))
			{
				continue;
			}

			FWS2AbilityScreenPath Path;
			Path.Tint = Tint;
			Path.bAccent = true;
			Path.BossSerial = Warning.Serial;
			Path.Points = { Normalize(Arrow.Left), Normalize(Arrow.Tip), Normalize(Arrow.Right) };
			Paths.Add(MoveTemp(Path));
			DrawnTips.Add(Arrow.Tip);
			if (DrawnTips.Num() == MaxIngress)
			{
				break;
			}
		}
	}
	if (bDrawOffscreen && (!ThreatMarkers.IsEmpty() || !DangerMarkers.IsEmpty()))
	{
		const auto ProjectMarker = [&](const FVector& WorldPos, FVector2D& OutScreen) -> bool
		{
			if (FSceneView::ProjectWorldToScreen(WorldPos, ViewRect, ViewProjection, OutScreen) && !OutScreen.ContainsNaN())
			{
				return true;
			}
			const FVector4 Clip = ViewProjection.TransformFVector4(FVector4(WorldPos, 1.0));
			if (FMath::Abs(Clip.W) < 1.0e-4 || Clip.ContainsNaN())
			{
				return false;
			}
			FVector2D Ndc(Clip.X / Clip.W, Clip.Y / Clip.W);
			if (Clip.W < 0.0)
			{
				Ndc = -Ndc;
			}
			const FVector2D Center = PixelView.GetCenter();
			const FVector2D ViewSize = PixelView.GetSize();
			OutScreen = Center + FVector2D(Ndc.X, -Ndc.Y) * ViewSize * 0.5;
			if ((OutScreen - Center).SizeSquared() < 1.0)
			{
				OutScreen = Center + FVector2D(0.0, ViewSize.Y);
			}
			return !OutScreen.ContainsNaN();
		};
		constexpr int32 MaxArrows = 8;
		TArray<FVector2D, TInlineAllocator<MaxArrows>> DrawnArrowTips;
		TArray<FVector2D, TInlineAllocator<MaxArrows>> DrawnArrowBaseTips;
		TArray<OffscreenIndicators::FPlacedEdgeArrow> PlacedArrows;
		PlacedArrows.Reserve(MaxArrows + 6);
		int32 ArrowsDrawn = 0;
		// Downed teammates get a slot-coloured edge arrow with the revive countdown.
		int32 CoopArrowsDrawn = 0;
		for (const FWS2CoopMarker& Marker : CoopMarkers)
		{
			if (CoopArrowsDrawn >= 4)
			{
				break;
			}
			FVector2D Screen;
			if (!ProjectMarker(Marker.WorldLocation, Screen))
			{
				continue;
			}
			if (FMath::IsWithinInclusive(Screen.X, PixelView.Min.X, PixelView.Max.X)
				&& FMath::IsWithinInclusive(Screen.Y, PixelView.Min.Y, PixelView.Max.Y))
			{
				continue;
			}
			OffscreenIndicators::FEdgeArrow CoopBase;
			if (!OffscreenIndicators::PlaceEdgeArrow(Screen, PixelView, Unit, CoopBase))
			{
				continue;
			}
			const FString CoopText = WS2CoopSignals::BuildDownMarkerLabel(Marker.ReviveSecondsLeft);
			OffscreenIndicators::FEdgeArrow CoopArrow;
			if (!OffscreenIndicators::ResolveEdgeArrowSlot(CoopBase, PixelView, Unit, CoopText, PlacedArrows, CoopArrow))
			{
				continue;
			}
			FLinearColor CoopTint = WS2CoopSignals::SlotColor(Marker.Slot);
			CoopTint.A = 0.98f;
			FWS2AbilityScreenPath& CoopPath = Paths.AddDefaulted_GetRef();
			CoopPath.Tint = CoopTint;
			CoopPath.Points = { Normalize(CoopArrow.Left), Normalize(CoopArrow.Tip), Normalize(CoopArrow.Right) };
			FWS2AbilityScreenPath& CoopLabel = Paths.AddDefaulted_GetRef();
			CoopLabel.Label = CoopText;
			CoopLabel.Tint = CoopTint;
			CoopLabel.Points.Add(Normalize(CoopArrow.LabelAnchor));
			++CoopArrowsDrawn;
			DrawnArrowTips.Add(CoopArrow.Tip);
			DrawnArrowBaseTips.Add(CoopBase.Tip);
		}
		for (const FWS2ThreatMarker& Marker : ThreatMarkers)
		{
			if (DrawnArrowTips.Num() == MaxArrows)
			{
				break;
			}
			FVector2D Screen;
			if (!ProjectMarker(Marker.WorldLocation, Screen))
			{
				continue;
			}
			// A boss guide arrow always lives below the top HUD stack, so it never
			// covers the wave card or ability bars and stays readable for far bosses.
			FBox2D ArrowView = PixelView;
			FVector2D ArrowTarget = Screen;
			if (Marker.bBoss)
			{
				const double ViewHeight = PixelView.Max.Y - PixelView.Min.Y;
				ArrowView.Min.Y += ViewHeight * GetBossHudSafeTopFraction();
				// The tall boss mesh rises above its ground anchor. While the anchor
				// is still inside the guide viewport but near the top band, check the
				// live silhouette top so the arrow appears before the HUD covers it.
				if (Crowd && Marker.BossDefIndex != INDEX_NONE && Screen.Y >= ArrowView.Min.Y
					&& Screen.Y < ArrowView.Min.Y + ViewHeight * OffscreenIndicators::BossGuideSilhouetteBandFraction)
				{
					FTransform BossTransform = FTransform::Identity;
					const TArray<FVector>* LocalPoints = nullptr;
					if (Crowd->GetBossVisualSilhouette(Marker.BossDefIndex, BossTransform, LocalPoints) && LocalPoints)
					{
						double TopY = TNumericLimits<double>::Max();
						FVector2D TopScreen = Screen;
						for (const FVector& LocalPoint : *LocalPoints)
						{
							FVector2D PointScreen = FVector2D::ZeroVector;
							if (ProjectMarker(BossTransform.TransformPosition(LocalPoint), PointScreen) && PointScreen.Y < TopY)
							{
								TopY = PointScreen.Y;
								TopScreen = PointScreen;
							}
						}
						ArrowTarget = OffscreenIndicators::BossGuideArrowTarget(Screen, TopScreen,
							TopY < TNumericLimits<double>::Max(), ArrowView);
					}
				}
			}
			OffscreenIndicators::FEdgeArrow BaseArrow;
			if (!OffscreenIndicators::PlaceEdgeArrow(ArrowTarget, ArrowView, Unit, BaseArrow))
			{
				continue;
			}
			if (DrawnArrowBaseTips.ContainsByPredicate([&](const FVector2D& Tip)
				{ return (Tip - BaseArrow.Tip).SizeSquared() < FMath::Square(24.0 * Unit); }))
			{
				continue;
			}
			const EWS2EnemyRoleMarker EnemyRole = Marker.RoleMarker > 0
				&& Marker.RoleMarker < static_cast<uint8>(EWS2EnemyRoleMarker::Count)
				? static_cast<EWS2EnemyRoleMarker>(Marker.RoleMarker) : EWS2EnemyRoleMarker::None;
			const FString ThreatLabel = Marker.bBoss ? TEXT("BOSS")
				: (EnemyRole != EWS2EnemyRoleMarker::None ? WS2EnemyRoleMarker::Label(EnemyRole) : FString());
			OffscreenIndicators::FEdgeArrow Arrow;
			if (!OffscreenIndicators::ResolveEdgeArrowSlot(BaseArrow, ArrowView, Unit, ThreatLabel, PlacedArrows, Arrow))
			{
				continue;
			}
			FLinearColor Tint;
			if (Marker.bBoss)
			{
				Tint = WS2CombatReadability::MarkerStyle(WS2CombatReadability::EMarker::BossAttack).Color;
				Tint.A = 0.96f;
			}
			else if (EnemyRole != EWS2EnemyRoleMarker::None)
			{
				Tint = WS2EnemyRoleMarker::Color(EnemyRole);
				Tint.A = 0.96f;
			}
			else
			{
				Tint = WS2CombatReadability::MarkerStyle(WS2CombatReadability::EMarker::EnemyAttack).Color;
				Tint.A = 0.90f;
			}
			FWS2AbilityScreenPath& ArrowPath = Paths.AddDefaulted_GetRef();
			ArrowPath.Tint = Tint;
			ArrowPath.bBossGuideArrow = Marker.bBoss;
			ArrowPath.Points = { Normalize(Arrow.Left), Normalize(Arrow.Tip), Normalize(Arrow.Right) };
			if (!ThreatLabel.IsEmpty())
			{
				FWS2AbilityScreenPath& LabelPath = Paths.AddDefaulted_GetRef();
				LabelPath.Label = ThreatLabel;
				LabelPath.Tint = Tint;
				LabelPath.Points.Add(Normalize(Arrow.LabelAnchor));
			}
			++ArrowsDrawn;
			DrawnArrowTips.Add(Arrow.Tip);
			DrawnArrowBaseTips.Add(BaseArrow.Tip);
		}
		// Danger arrows: one labelled, patterned edge arrow for every attack
		// wind-up whose attacker or impact area lies outside the visible area.
		int32 DangerArrowsDrawn = 0;
		constexpr int32 MaxDangerArrows = 6;
		TArray<FVector2D, TInlineAllocator<MaxDangerArrows>> DrawnDangerBaseTips;
		for (const FWS2DangerMarker& Marker : DangerMarkers)
		{
			if (DangerArrowsDrawn >= MaxDangerArrows)
			{
				break;
			}
			WS2Danger::EKind DangerKind = WS2Danger::EKind::Count;
			if (!WS2Danger::Decode(Marker.Kind, DangerKind) || !WS2Danger::IsValidKind(DangerKind))
			{
				continue;
			}
			FVector2D Screen;
			if (!ProjectMarker(Marker.WorldLocation, Screen))
			{
				continue;
			}
			if (FMath::IsWithinInclusive(Screen.X, PixelView.Min.X, PixelView.Max.X)
				&& FMath::IsWithinInclusive(Screen.Y, PixelView.Min.Y, PixelView.Max.Y))
			{
				continue;
			}
			OffscreenIndicators::FEdgeArrow DangerBase;
			if (!OffscreenIndicators::PlaceEdgeArrow(Screen, PixelView, Unit, DangerBase))
			{
				continue;
			}
			const WS2Danger::FStyle& DangerStyle = WS2Danger::Style(DangerKind);
			if (DrawnDangerBaseTips.ContainsByPredicate([&](const FVector2D& Tip)
				{ return (Tip - DangerBase.Tip).SizeSquared() < FMath::Square(20.0 * Unit); }))
			{
				continue;
			}
			// A boss already has its magenta guide arrow at the same edge tip;
			// keep one arrow there instead of stacking two labels.
			if (DangerStyle.bBoss && DrawnArrowBaseTips.ContainsByPredicate([&](const FVector2D& Tip)
				{ return (Tip - DangerBase.Tip).SizeSquared() < FMath::Square(24.0 * Unit); }))
			{
				continue;
			}
			OffscreenIndicators::FEdgeArrow DangerArrow;
			if (!OffscreenIndicators::ResolveEdgeArrowSlot(DangerBase, PixelView, Unit, DangerStyle.Label, PlacedArrows, DangerArrow))
			{
				continue;
			}
			FLinearColor DangerTint = DangerStyle.AlertColor;
			DangerTint.A = 0.98f;
			FWS2AbilityScreenPath& DangerPath = Paths.AddDefaulted_GetRef();
			DangerPath.Tint = DangerTint;
			DangerPath.DangerKind = WS2Danger::Encode(DangerKind);
			DangerPath.DangerPattern = static_cast<int32>(DangerStyle.Pattern);
			DangerPath.Points = { Normalize(DangerArrow.Left), Normalize(DangerArrow.Tip), Normalize(DangerArrow.Right) };
			FWS2AbilityScreenPath& DangerLabel = Paths.AddDefaulted_GetRef();
			DangerLabel.Label = DangerStyle.Label;
			DangerLabel.Tint = DangerTint;
			DangerLabel.DangerKind = DangerPath.DangerKind;
			DangerLabel.DangerPattern = DangerPath.DangerPattern;
			DangerLabel.Points.Add(Normalize(DangerArrow.LabelAnchor));
			++DangerArrowsDrawn;
			DrawnDangerBaseTips.Add(DangerBase.Tip);
			DrawnArrowBaseTips.Add(DangerBase.Tip);
		}
		int32 TraceOffscreen = 0;
		static const bool bTraceOffscreen = FParse::Value(FCommandLine::Get(), TEXT("ws2offscreentrace="), TraceOffscreen) && TraceOffscreen != 0;
		if (bTraceOffscreen)
		{
			static int32 LastArrows = -1;
			if (ArrowsDrawn != LastArrows)
			{
				LastArrows = ArrowsDrawn;
				WS2PackageTrace::Write(FString::Printf(TEXT("OFFSCREEN ARROWS count=%d threats=%d"),
					ArrowsDrawn, ThreatMarkers.Num()));
			}
			static int32 LastDangerArrows = -1;
			if (DangerArrowsDrawn != LastDangerArrows)
			{
				LastDangerArrows = DangerArrowsDrawn;
				WS2PackageTrace::Write(FString::Printf(TEXT("OFFSCREEN DANGER arrows=%d markers=%d"),
					DangerArrowsDrawn, DangerMarkers.Num()));
			}
		}
	}
}

float AWS2PlayerController::GetTopHudStackBottomFraction() const
{
	if (HudWidget.IsValid())
	{
		const float Fraction = HudWidget->GetTopHudStackBottomFraction();
		if (FMath::IsFinite(Fraction) && Fraction > 0.f && Fraction < 0.90f)
		{
			return Fraction;
		}
	}
	return 0.f;
}

float AWS2PlayerController::GetBossHudSafeTopFraction() const
{
	const double StackBottom = GetTopHudStackBottomFraction();
	if (StackBottom <= 0.0)
	{
		return static_cast<float>(OffscreenIndicators::BossTopSafeFraction);
	}
	return static_cast<float>(FMath::Clamp(StackBottom + WS2::CombatFraming::BossHudStackMarginFraction, 0.06, 0.75));
}

bool AWS2PlayerController::GetBossThreatArrowScreenBounds(FBox2D& OutPixelBounds, int32& OutLabelCount) const
{
	OutPixelBounds = FBox2D(ForceInit);
	OutLabelCount = 0;
	const UWorld* World = GetWorld();
	const UGameViewportClient* ViewportClient = World ? World->GetGameViewport() : nullptr;
	const FViewport* Viewport = ViewportClient ? ViewportClient->GetGameViewport() : nullptr;
	if (!Viewport)
	{
		return false;
	}
	const FIntPoint Size = Viewport->GetSizeXY();
	if (Size.X <= 0 || Size.Y <= 0)
	{
		return false;
	}
	TArray<FWS2AbilityScreenPath> Paths;
	GatherAbilityCuePaths(Paths, EWS2AbilityPathLayer::ScreenEdge);
	bool bHasPoint = false;
	for (const FWS2AbilityScreenPath& Path : Paths)
	{
		const bool bBossLabel = Path.Label == TEXT("BOSS");
		if (!bBossLabel && !Path.bBossGuideArrow)
		{
			continue;
		}
		if (bBossLabel)
		{
			++OutLabelCount;
		}
		for (const FVector2f& Point : Path.Points)
		{
			const FVector2D Pixel(Point.X * Size.X, Point.Y * Size.Y);
			OutPixelBounds.Min.X = bHasPoint ? FMath::Min(OutPixelBounds.Min.X, Pixel.X) : Pixel.X;
			OutPixelBounds.Min.Y = bHasPoint ? FMath::Min(OutPixelBounds.Min.Y, Pixel.Y) : Pixel.Y;
			OutPixelBounds.Max.X = bHasPoint ? FMath::Max(OutPixelBounds.Max.X, Pixel.X) : Pixel.X;
			OutPixelBounds.Max.Y = bHasPoint ? FMath::Max(OutPixelBounds.Max.Y, Pixel.Y) : Pixel.Y;
			bHasPoint = true;
		}
	}
	return OutLabelCount > 0 && bHasPoint;
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2OffscreenIndicatorTest, "WS2.Hud.OffscreenIndicators",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2OffscreenIndicatorTest::RunTest(const FString& Parameters)
{
	using namespace OffscreenIndicators;
	const FBox2D View(FVector2D(0.0, 0.0), FVector2D(1280.0, 720.0));
	FEdgeArrow Arrow;
	TestFalse(TEXT("An on-screen target gets no arrow"),
		PlaceEdgeArrow(FVector2D(640.0, 360.0), View, 1.0, Arrow));
	TestFalse(TEXT("A target just inside the edge gets no arrow"),
		PlaceEdgeArrow(FVector2D(5.0, 360.0), View, 1.0, Arrow));
	TestTrue(TEXT("A target beyond the left edge gets an arrow"),
		PlaceEdgeArrow(FVector2D(-300.0, 360.0), View, 1.0, Arrow));
	TestTrue(TEXT("The left arrow points left and stays inside the inset"),
		Arrow.Tip.X < 640.0 && Arrow.Tip.X >= 40.0 && FMath::Abs(Arrow.Left.Y - 360.0) > 1.0
		&& FMath::Abs(Arrow.Right.Y - 360.0) > 1.0);
	TestTrue(TEXT("A corner target clamps inside the view"),
		PlaceEdgeArrow(FVector2D(-500.0, -500.0), View, 1.0, Arrow) &&
		Arrow.Tip.X >= 30.0 && Arrow.Tip.Y >= 30.0 && Arrow.Tip.X <= 1250.0 && Arrow.Tip.Y <= 690.0 &&
		Arrow.Tip.X < 640.0 && Arrow.Tip.Y < 360.0);
	TestTrue(TEXT("A target below the view gets an arrow pointing down"),
		PlaceEdgeArrow(FVector2D(640.0, 1400.0), View, 1.0, Arrow) && Arrow.Tip.Y > 360.0 && Arrow.Tip.Y < 720.0);
	TestTrue(TEXT("The bottom arrow clears the status and control strip"),
		Arrow.Tip.Y <= View.Max.Y - 60.0 && EdgeArrowLabelBox(Arrow, TEXT("HEILER"), 1.0).Max.Y < View.Max.Y - 50.0);
	// Several special enemies in the same off-screen direction must not stack
	// their labels or arrowheads on the edge.
	{
		TArray<FPlacedEdgeArrow> Placed;
		FEdgeArrow First, Second, Third;
		const auto PlaceClear = [&](const FVector2D& Target, const TCHAR* Label, FEdgeArrow& Out)
		{
			FEdgeArrow Base;
			return PlaceEdgeArrow(Target, View, 1.0, Base)
				&& ResolveEdgeArrowSlot(Base, View, 1.0, Label, Placed, Out);
		};
		TestTrue(TEXT("first special arrow gets the default slot"),
			PlaceClear(FVector2D(640.0, 1400.0), TEXT("SCHÜTZE"), First));
		TestTrue(TEXT("second special arrow slides to a free slot"),
			PlaceClear(FVector2D(650.0, 1400.0), TEXT("HEILER"), Second));
		TestTrue(TEXT("third special arrow slides to a free slot"),
			PlaceClear(FVector2D(660.0, 1400.0), TEXT("BESCHWÖRER"), Third));
		const FBox2D FirstBox = EdgeArrowLabelBox(First, TEXT("SCHÜTZE"), 1.0);
		const FBox2D SecondBox = EdgeArrowLabelBox(Second, TEXT("HEILER"), 1.0);
		const FBox2D ThirdBox = EdgeArrowLabelBox(Third, TEXT("BESCHWÖRER"), 1.0);
		const auto Overlap = [](const FBox2D& A, const FBox2D& B)
		{
			return A.Min.X <= B.Max.X && A.Max.X >= B.Min.X && A.Min.Y <= B.Max.Y && A.Max.Y >= B.Min.Y;
		};
		TestFalse(TEXT("special arrow labels do not overlap"),
			Overlap(FirstBox, SecondBox) || Overlap(FirstBox, ThirdBox) || Overlap(SecondBox, ThirdBox));
		TestTrue(TEXT("special arrow tips stay apart"),
			FVector2D::Distance(First.Tip, Second.Tip) >= 24.0
			&& FVector2D::Distance(First.Tip, Third.Tip) >= 24.0
			&& FVector2D::Distance(Second.Tip, Third.Tip) >= 24.0);
		TestTrue(TEXT("shifted labels stay inside the view"),
			FirstBox.Min.X >= View.Min.X && FirstBox.Max.X <= View.Max.X
			&& SecondBox.Min.X >= View.Min.X && SecondBox.Max.X <= View.Max.X
			&& ThirdBox.Min.X >= View.Min.X && ThirdBox.Max.X <= View.Max.X);
	}
	// A boss hidden under the top HUD stack still needs a guide arrow below it.
	const double SafeTop = View.Min.Y + (View.Max.Y - View.Min.Y) * BossTopSafeFraction;
	const FBox2D BossVisibleView(FVector2D(View.Min.X, SafeTop), View.Max);
	TestTrue(TEXT("A boss hidden under the top HUD stack gets an arrow below the HUD"),
		PlaceEdgeArrow(FVector2D(640.0, 90.0), BossVisibleView, 1.0, Arrow) &&
		Arrow.Tip.Y >= SafeTop && Arrow.Tip.Y < 360.0);
	TestTrue(TEXT("A far boss above the screen gets its arrow below the top HUD stack"),
		PlaceEdgeArrow(FVector2D(640.0, -400.0), BossVisibleView, 1.0, Arrow) &&
		Arrow.Tip.Y >= SafeTop && Arrow.Tip.Y < 360.0);
	TestFalse(TEXT("A boss framed below the top HUD stack keeps its arrow hidden"),
		PlaceEdgeArrow(FVector2D(640.0, 300.0), BossVisibleView, 1.0, Arrow));
	// A tall boss silhouette in the HUD band still needs its guide arrow while the
	// ground anchor is inside the safe viewport.
	const FVector2D BossAnchorVisible(640.0, SafeTop + 110.0);
	const FVector2D BossSilhouetteHidden(640.0, SafeTop - 40.0);
	const FVector2D BossSilhouetteVisible(640.0, SafeTop + 60.0);
	TestTrue(TEXT("A boss silhouette in the HUD band moves the guide target above the HUD"),
		FVector2D::Distance(OffscreenIndicators::BossGuideArrowTarget(BossAnchorVisible, BossSilhouetteHidden, true, BossVisibleView), BossSilhouetteHidden) < 1.0);
	TestTrue(TEXT("A boss silhouette below the HUD band keeps the anchor target"),
		FVector2D::Distance(OffscreenIndicators::BossGuideArrowTarget(BossAnchorVisible, BossSilhouetteVisible, true, BossVisibleView), BossAnchorVisible) < 1.0);
	TestTrue(TEXT("A missing boss silhouette keeps the anchor target"),
		FVector2D::Distance(OffscreenIndicators::BossGuideArrowTarget(BossAnchorVisible, BossSilhouetteHidden, false, BossVisibleView), BossAnchorVisible) < 1.0);
	// A far boss arrow must stay below the HUD band and above the player in every format.
	const FVector2D Formats[] = { FVector2D(1280.0, 720.0), FVector2D(1920.0, 1080.0),
		FVector2D(1024.0, 768.0), FVector2D(2560.0, 1080.0) };
	for (const FVector2D& Format : Formats)
	{
		const FBox2D FormatView(FVector2D::ZeroVector, Format);
		const double FormatSafeTop = Format.Y * BossTopSafeFraction;
		const FBox2D BossVisible(FVector2D(0.0, FormatSafeTop), Format);
		const double FormatUnit = FMath::Clamp(Format.Y / 900.0, 0.85, 1.5);
		const bool bPlaced = PlaceEdgeArrow(FVector2D(Format.X * 0.5, -400.0), BossVisible, FormatUnit, Arrow);
		TestTrue(TEXT("a far boss arrow sits below the HUD band and above the player in every format"),
			bPlaced && Arrow.Tip.Y >= FormatSafeTop && Arrow.Tip.Y < Format.Y * 0.5 &&
			Arrow.LabelAnchor.Y < Format.Y * 0.5 && Arrow.Tip.X > 0.0 && Arrow.Tip.X < Format.X);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BossWarningIngressTest, "WS2.Boss.Warning.ViewportIngress",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BossWarningIngressTest::RunTest(const FString& Parameters)
{
	using namespace BossWarningScreen;
	const FBox2D View(FVector2D(0.0, 0.0), FVector2D(640.0, 480.0));
	FIngressChevron Arrow;
	TestTrue(TEXT("A lane crosses the viewport even with both endpoints outside"),
		SegmentOverlaps(FVector2D(-70.0, 180.0), FVector2D(710.0, 180.0), View));
	TestFalse(TEXT("A parallel lane outside the viewport is invisible"),
		SegmentOverlaps(FVector2D(-70.0, -20.0), FVector2D(710.0, -20.0), View));
	TestFalse(TEXT("A single corner touch has no visible segment"),
		SegmentOverlaps(FVector2D(-20.0, 20.0), FVector2D(20.0, -20.0), View));
	TestTrue(TEXT("A crossing from the left has an inward pointing chevron"),
		PlaceIngressChevron(FVector2D(-70.0, 180.0), FVector2D(710.0, 180.0), View,
			FVector2D(320.0, 180.0), 1.0, Arrow) &&
		Arrow.Tip.X > Arrow.Left.X && Arrow.Tip.X > Arrow.Right.X && FMath::IsNearlyZero(Arrow.DistanceSquared));
	TestTrue(TEXT("A diagonal entry retains the stroke margin at both edges"),
		PlaceIngressChevron(FVector2D(-40.0, -40.0), FVector2D(250.0, 250.0), View,
			FVector2D(320.0, 180.0), 1.0, Arrow) &&
		Arrow.Left.X > 12.0 && Arrow.Left.Y > 12.0 && Arrow.Right.X > 12.0 && Arrow.Right.Y > 12.0);
	TestFalse(TEXT("A source inside the viewport keeps its ordinary warning"),
		PlaceIngressChevron(FVector2D(100.0, 180.0), FVector2D(710.0, 180.0), View,
			FVector2D(320.0, 180.0), 1.0, Arrow));
	TestFalse(TEXT("A lane that stays in the margin cannot place a readable chevron"),
		PlaceIngressChevron(FVector2D(-70.0, 12.0), FVector2D(710.0, 12.0), View,
			FVector2D(320.0, 180.0), 1.0, Arrow));

	return true;
}
#endif

void AWS2PlayerController::CaptureDartAbility(const AWS2GameState* NetState)
{
	static const FString Stem = []
	{
		FString Value;
		FParse::Value(FCommandLine::Get(), TEXT("ws2dartshots="), Value);
		return FPaths::IsRelative(Value) ? FString() : Value;
	}();
	if (Stem.IsEmpty() || (bDartFlightCaptured && bBullseyeCaptured) || !NetState || !IsLocalController()
		|| bMenuVisible || NetState->bShopOpen || FScreenshotRequest::IsScreenshotRequested())
	{
		return;
	}

	const double Now = NetState->GetServerWorldTimeSeconds();
	for (TActorIterator<AWS2PlayerPawn> It(GetWorld()); It; ++It)
	{
		const FWS2AbilityCue& Cue = It->GetHeroAbilityCue();
		if (!IsAbilityCueActive(Cue, Now))
		{
			continue;
		}
		const double Age = Now - Cue.StartTime;
		const bool bFlight = Cue.Shape == EWS2AbilityCueShape::DartVolley && !bDartFlightCaptured
			&& Age >= WS2Dart::VolleyFlightSeconds * 0.45;
		const bool bImpact = Cue.Shape == EWS2AbilityCueShape::Bullseye && !bBullseyeCaptured && Age >= 0.06;
		if (!bFlight && !bImpact)
		{
			continue;
		}
		bDartFlightCaptured |= bFlight;
		bBullseyeCaptured |= bImpact;
		const FString Filename = Stem + (bFlight ? TEXT("_flug.png") : TEXT("_bullseye.png"));
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename), true);
		FScreenshotRequest::RequestScreenshot(Filename, true, false);
		const TCHAR* CaptureRole = GetNetMode() == NM_Client ? TEXT("CLIENT")
			: GetNetMode() == NM_ListenServer ? TEXT("HOST") : TEXT("SOLO");
		WS2PackageTrace::Write(FString::Printf(
			TEXT("DART VISUAL SHOT phase=%s role=%s count=%d alive=%d t=%.3f screenshot=%s"),
			bFlight ? TEXT("flight") : TEXT("bullseye"), CaptureRole, WS2Dart::MagazineSize,
			NetState->AliveEnemies, Now, *Filename));
		return;
	}
}

void AWS2PlayerController::CaptureLocalDamageCue(const AWS2GameState* NetState)
{
	const AWS2PlayerPawn* LocalPawn = GetPawn<AWS2PlayerPawn>();
	if (!NetState || !IsValid(LocalPawn) || !HudWidget.IsValid() || !HudState.IsValid() || FScreenshotRequest::IsScreenshotRequested())
	{
		return;
	}
	const FWS2PlayerDamageCue& Cue = LocalPawn->GetDamageCue();
	if (Cue.Kind != EWS2IncomingDamage::EnemyMelee && Cue.Kind != EWS2IncomingDamage::Projectile)
	{
		return;
	}
	TArray<FWS2AbilityScreenPath> Paths;
	if (!AppendLocalDamageCuePaths(*NetState, Paths) || Paths[0].Tint.A < 0.55f || !RefreshHiddenCaptureHud())
	{
		return;
	}
	const TCHAR* TraceRole = GetNetMode() == NM_Client ? TEXT("CLIENT") : GetNetMode() == NM_ListenServer ? TEXT("HOST") : TEXT("SOLO");
	TraceNet(FString::Printf(TEXT("PLAYER DAMAGE SHOT role=%s wave=%d serial=%d kind=%d alpha=%.3f screenshot=%s"),
		TraceRole, NetState->Wave, Cue.Sequence, static_cast<int32>(Cue.Kind), Paths[0].Tint.A, *DamageScreenshotName));
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(DamageScreenshotName), true);
	FScreenshotRequest::RequestScreenshot(DamageScreenshotName, true, false);
	DamageScreenshotName.Reset();
}

void AWS2PlayerController::CaptureLocalAbilityCue(const AWS2GameState* NetState)
{
	const AWS2PlayerPawn* LocalPawn = GetPawn<AWS2PlayerPawn>();
	const AWS2PlayerState* PS = GetPlayerState<AWS2PlayerState>();
	if (!IsLocalController() || !IsValid(LocalPawn) || !PS || !HudState.IsValid() || !HudWidget.IsValid() ||
		!NetState || FScreenshotRequest::IsScreenshotRequested() ||
		!IsAbilityCueActive(LocalPawn->GetHeroAbilityCue(), NetState->GetServerWorldTimeSeconds()))
	{
		return;
	}

	TArray<FWS2AbilityScreenPath> Paths;
	GatherAbilityCuePaths(Paths, EWS2AbilityPathLayer::World);
	int32 LocalPaths = 0;
	for (const FWS2AbilityScreenPath& Path : Paths)
	{
		if (Path.bLocal && HasOnScreenPoint(Path))
		{
			++LocalPaths;
		}
	}
	if (LocalPaths == 0 || !RefreshHiddenCaptureHud())
	{
		return;
	}

	const TCHAR* RoleName = GetNetMode() == NM_Client ? TEXT("CLIENT")
		: GetNetMode() == NM_ListenServer ? TEXT("HOST") : TEXT("SOLO");
	const FString Marker = FString::Printf(
		TEXT("ABILITY SHOT REQUEST role=%s playerId=%d name=%s shape=%d paths=%d cooldown=%.3f screenshot=%s"),
		RoleName, PS->GetPlayerId(), *HudState->Ability.Name, static_cast<int32>(LocalPawn->GetHeroAbilityCue().Shape),
		LocalPaths, HudState->Ability.CooldownLeft, *AbilityScreenshotName);
	UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
	TraceNet(Marker);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(AbilityScreenshotName), true);
	FScreenshotRequest::RequestScreenshot(AbilityScreenshotName, true, false);
	AbilityScreenshotName.Reset();
}

void AWS2PlayerController::UpdateBossWarningProof(const AWS2GameState* NetState)
{
	if (!IsLocalController() || !NetState || NetState->BossWarnings.IsEmpty() || !HudWidget.IsValid())
	{
		VisibleBossWarningSerial = 0;
		return;
	}

	TArray<FWS2AbilityScreenPath> Paths;
	GatherAbilityCuePaths(Paths, EWS2AbilityPathLayer::All);
	const FWS2BossWarning* ShotWarning = nullptr;
	int32 ShotPaths = 0;
	int32 ShotIngress = 0;
	static const bool bIngressOnly = FParse::Param(FCommandLine::Get(), TEXT("ws2bosswarningingressonly"));
	const double ServerTime = NetState->GetServerWorldTimeSeconds();
	const TCHAR* RoleName = GetNetMode() == NM_Client ? TEXT("CLIENT")
		: GetNetMode() == NM_ListenServer ? TEXT("HOST") : TEXT("SOLO");
	const auto TraceIngress = [&](const FWS2BossWarning& Warning, int32 Count, const TCHAR* Source)
	{
		const FString Marker = FString::Printf(
			TEXT("BOSS WARNING INGRESS role=%s serial=%d pattern=%s chevrons=%d source=%s"),
			RoleName, Warning.Serial, *Warning.Pattern.ToString(), Count, Source);
		UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
		TraceNet(Marker);
	};
	for (const FWS2BossWarning& Warning : NetState->BossWarnings)
	{
		int32 VisiblePaths = 0;
		int32 IngressPaths = 0;
		for (const FWS2AbilityScreenPath& Path : Paths)
		{
			if (Path.BossSerial == Warning.Serial)
			{
				++VisiblePaths;
				// Ring and scatter trajectories store two-point marks. Only their ingress paths are chevrons.
				if (BossWarningScreen::SupportsIngress(Warning.Style) && Path.bAccent &&
					Path.Points.Num() == BossWarningScreen::ChevronPointCount)
				{
					++IngressPaths;
				}
			}
		}
		if (!IsBossWarningActive(Warning, ServerTime) || VisiblePaths == 0)
		{
			continue;
		}
		if (bBossWarningTrace && !SeenBossWarningSerials.Contains(Warning.Serial))
		{
			SeenBossWarningSerials.Add(Warning.Serial);
			const FString Marker = FString::Printf(
				TEXT("BOSS WARNING VIEW role=%s serial=%d pattern=%s paths=%d remaining=%.3f"),
				RoleName, Warning.Serial, *Warning.Pattern.ToString(), VisiblePaths, Warning.ImpactTime - ServerTime);
			UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
			TraceNet(Marker);
			if (IngressPaths > 0)
			{
				TraceIngress(Warning, IngressPaths, TEXT("view"));
			}
		}
		if (!ShotWarning && !BossWarningScreenshotName.IsEmpty() && (!bIngressOnly || IngressPaths > 0) &&
			(BossWarningShotPattern.IsNone() || Warning.Pattern == BossWarningShotPattern))
		{
			ShotWarning = &Warning;
			ShotPaths = VisiblePaths;
			ShotIngress = IngressPaths;
		}
	}

	if (!ShotWarning)
	{
		VisibleBossWarningSerial = 0;
		return;
	}
	if (ShotWarning->Serial != VisibleBossWarningSerial)
	{
		VisibleBossWarningSerial = ShotWarning->Serial;
		BossWarningVisibleSince = ServerTime;
		return;
	}
	const double Remaining = ShotWarning->ImpactTime - ServerTime;
	if (ServerTime - BossWarningVisibleSince < 0.15 || Remaining < 0.075 ||
		FScreenshotRequest::IsScreenshotRequested() || !RefreshHiddenCaptureHud())
	{
		return;
	}
	const FString Marker = FString::Printf(
		TEXT("BOSS WARNING SHOT role=%s serial=%d pattern=%s paths=%d remaining=%.3f screenshot=%s"),
		RoleName, ShotWarning->Serial, *ShotWarning->Pattern.ToString(), ShotPaths, Remaining, *BossWarningScreenshotName);
	UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
	TraceNet(Marker);
	if (ShotIngress > 0 && (bBossWarningTrace || bIngressOnly))
	{
		TraceIngress(*ShotWarning, ShotIngress, TEXT("shot"));
	}
	static const bool bTraceBossVisual = FParse::Param(FCommandLine::Get(), TEXT("ws2bossvisualtrace"));
	if (bTraceBossVisual)
	{
		for (TActorIterator<AWS2Crowd> It(GetWorld()); It; ++It)
		{
			It->TraceBossVisualForWarning(*this, *ShotWarning);
		}
	}
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(BossWarningScreenshotName), true);
	FScreenshotRequest::RequestScreenshot(BossWarningScreenshotName, true, false);
	BossWarningScreenshotName.Reset();
}

#if !UE_BUILD_SHIPPING
void AWS2PlayerController::UpdateDangerMarkerProof()
{
	if (!FParse::Param(FCommandLine::Get(), TEXT("ws2dangermarkerproof")))
	{
		return;
	}
	struct FDangerMarkerProof
	{
		int32 Stage = 0;
		double StartedAt = 0.0;
		double MarkerSince = 0.0;
		double At = 0.0;
		int32 NonBoss = 0;
		int32 Total = 0;
		int32 Wave = 0;
		FString Kinds;
		FString ShotPath;
	};
	static FDangerMarkerProof Proof;
	const double Now = FPlatformTime::Seconds();
	const auto QuitAfter = [this, Now](FDangerMarkerProof& P, double Delay)
	{
		P.Stage = 90;
		P.At = Now + Delay;
	};
	if (Proof.Stage >= 90)
	{
		if (Proof.Stage == 90 && Now >= Proof.At && !FScreenshotRequest::IsScreenshotRequested())
		{
			Proof.Stage = 91;
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
		return;
	}
	if (Proof.Stage == 0)
	{
		FString Dir;
		FParse::Value(FCommandLine::Get(), TEXT("ws2proofdir="), Dir);
		if (Dir.IsEmpty())
		{
			UE_LOG(LogWS2Net, Display, TEXT("WS2 DANGER MARKER PROOF FAIL reason=proofdir_missing"));
			QuitAfter(Proof, 0.2);
			return;
		}
		Proof.ShotPath = FPaths::Combine(Dir, TEXT("danger_markers.png"));
		Proof.StartedAt = Now;
		Proof.Stage = 1;
		return;
	}
	if (Proof.Stage == 1)
	{
		UWorld* World = GetWorld();
		const AWS2GameState* NetState = World ? World->GetGameState<AWS2GameState>() : nullptr;
		const bool bReady = World && NetState && NetState->bRunStarted && NetState->bWaveActive
			&& !NetState->bShopOpen && !bMenuVisible && !PauseWidget.IsValid() && HudWidget.IsValid()
			&& NetState->Outcome == EWS2RunOutcome::InProgress;
		if (!bReady)
		{
			Proof.MarkerSince = 0.0;
			if (Now - Proof.StartedAt > 100.0)
			{
				UE_LOG(LogWS2Net, Display, TEXT("WS2 DANGER MARKER PROOF FAIL reason=run_not_ready elapsed=%.1f"), Now - Proof.StartedAt);
				QuitAfter(Proof, 0.3);
			}
			return;
		}
		if (!WS2InterfaceStyle::EnemyDangerMarkersEnabled())
		{
			UE_LOG(LogWS2Net, Display, TEXT("WS2 DANGER MARKER PROOF FAIL reason=option_disabled"));
			QuitAfter(Proof, 0.3);
			return;
		}
		AWS2Crowd* Crowd = nullptr;
		for (TActorIterator<AWS2Crowd> It(World); It; ++It) { Crowd = *It; break; }
		if (!Crowd)
		{
			if (Now - Proof.StartedAt > 20.0)
			{
				UE_LOG(LogWS2Net, Display, TEXT("WS2 DANGER MARKER PROOF FAIL reason=crowd_missing"));
				QuitAfter(Proof, 0.3);
			}
			return;
		}
		TArray<FWS2DangerMarker> Markers;
		Crowd->GetDangerMarkers(Markers);
		int32 NonBossCount = 0;
		TArray<FString> KindNames;
		for (const FWS2DangerMarker& Marker : Markers)
		{
			WS2Danger::EKind Kind = WS2Danger::EKind::Count;
			if (!WS2Danger::Decode(Marker.Kind, Kind) || !WS2Danger::IsValidKind(Kind) || WS2Danger::Style(Kind).bBoss)
			{
				continue;
			}
			++NonBossCount;
			const FString KindName(WS2Danger::CueName(Kind));
			if (!KindNames.Contains(KindName)) KindNames.Add(KindName);
		}
		if (NonBossCount > 0)
		{
			if (Proof.MarkerSince <= 0.0) Proof.MarkerSince = Now;
		}
		else
		{
			Proof.MarkerSince = 0.0;
		}
		if (NonBossCount > 0 && Now - Proof.MarkerSince >= 0.10 && !FScreenshotRequest::IsScreenshotRequested())
		{
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(Proof.ShotPath), true);
			Proof.NonBoss = NonBossCount;
			Proof.Total = Markers.Num();
			Proof.Wave = NetState->Wave;
			Proof.Kinds = FString::Join(KindNames, TEXT(","));
			UE_LOG(LogWS2Net, Display, TEXT("WS2 DANGER MARKER PROOF state=markers result=PASS enabled=%d option=AN wave=%d nonboss=%d total=%d kinds=\"%s\" shot=%s"),
				WS2InterfaceStyle::EnemyDangerMarkersEnabled() ? 1 : 0, Proof.Wave, Proof.NonBoss, Proof.Total, *Proof.Kinds, *Proof.ShotPath);
			FScreenshotRequest::RequestScreenshot(Proof.ShotPath, true, false);
			Proof.Stage = 2;
			Proof.At = Now + 0.8;
			return;
		}
		if (Now - Proof.StartedAt > 100.0)
		{
			UE_LOG(LogWS2Net, Display, TEXT("WS2 DANGER MARKER PROOF FAIL reason=no_nonboss_marker elapsed=%.1f wave=%d"), Now - Proof.StartedAt, NetState->Wave);
			QuitAfter(Proof, 0.3);
		}
		return;
	}
	if (Proof.Stage == 2)
	{
		if (Now < Proof.At || FScreenshotRequest::IsScreenshotRequested() || !IFileManager::Get().FileExists(*Proof.ShotPath))
		{
			if (Now - Proof.At > 12.0)
			{
				UE_LOG(LogWS2Net, Display, TEXT("WS2 DANGER MARKER PROOF FAIL reason=shot_timeout path=%s"), *Proof.ShotPath);
				QuitAfter(Proof, 0.3);
			}
			return;
		}
		UE_LOG(LogWS2Net, Display, TEXT("WS2 DANGER MARKER PROOF DONE result=PASS wave=%d nonboss=%d total=%d kinds=\"%s\" shot=%s"),
			Proof.Wave, Proof.NonBoss, Proof.Total, *Proof.Kinds, *Proof.ShotPath);
		QuitAfter(Proof, 0.3);
	}
}
#endif

void AWS2PlayerController::CaptureLocalPlayerMarker(const AWS2GameState* NetState)
{
	// Offscreen Slate can paint the HUD only when a screenshot is already pending.
	if (!IsLocalController() || !HudWidget.IsValid() || !HudState.IsValid() || !Cast<AWS2ArenaCamera>(GetViewTarget()) ||
		!NetState || NetState->AliveEnemies < LocatorMinEnemies ||
		((bNetVerify || (LocatorMinEnemies > 0 && GetNetMode() != NM_Standalone)) && NetState->NumPlayers() < 2) || FScreenshotRequest::IsScreenshotRequested())
	{
		LocatorReadySince = 0.0;
		return;
	}

	const AWS2PlayerState* LocalPlayerState = GetPlayerState<AWS2PlayerState>();
	const APawn* LocalPawn = GetPawn();
	const TOptional<FVector2D> Position = GetLocalPlayerMarkerPosition();
	if (!LocalPlayerState || !LocalPawn || !Position.IsSet())
	{
		LocatorReadySince = 0.0;
		return;
	}

	// Let the first replicated arena state reach the HUD and scene before recording it.
	const double Now = FPlatformTime::Seconds();
	if (LocatorReadySince == 0.0)
	{
		LocatorReadySince = Now;
	}
	if (Now - LocatorReadySince < 0.5)
	{
		return;
	}

	if (!RefreshHiddenCaptureHud())
	{
		return;
	}

	const FString ShotName = MoveTemp(LocatorScreenshotName);
	LocatorScreenshotName.Reset();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(ShotName), true);
	const TCHAR* TraceRole = GetNetMode() == NM_Standalone ? TEXT("SOLO") : (HasAuthority() ? TEXT("HOST") : TEXT("CLIENT"));
	const FString Marker = FString::Printf(TEXT("LOCATOR SHOT REQUEST role=%s players=%d playerId=%d slot=%d pawn=%s world=%s viewport=%.4f,%.4f arena=%s enemies=%d screenshot=%s hudArena=%s hudEnemies=%d hudHero=%s"),
		TraceRole, NetState->NumPlayers(), LocalPlayerState->GetPlayerId(), LocalPlayerState->Slot, *LocalPawn->GetName(),
		*LocalPawn->GetActorLocation().ToCompactString(), Position->X, Position->Y, *NetState->ArenaId, NetState->AliveEnemies, *ShotName,
		*HudState->ArenaName, HudState->AliveEnemies, *HudState->HeroName);
	UE_LOG(LogWS2Net, Display, TEXT("%s"), *Marker);
	TraceNet(Marker);
	FScreenshotRequest::RequestScreenshot(ShotName, true, false);
}

void AWS2PlayerController::ShowMenu()
{
	ShowPartyMenu(WS2PlayMode::EMode::Solo);
}

void AWS2PlayerController::ShowSoloMenu()
{
	TraceNet(TEXT("STARTUP solo"));
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DEST solo"));
	ShowPartyMenu(WS2PlayMode::EMode::Solo);
}

void AWS2PlayerController::StartEndless()
{
	if (!IsLocalController())
	{
		return;
	}
	TraceNet(TEXT("STARTUP endless"));
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DEST endless"));
	WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Confirm);
	const WS2::FHeroDef* Preview = FindStandalonePreviewHero(GetNetMode());
	const FString Hero = Preview ? Preview->Id : FString(TEXT("leonidas"));
	StartSolo(Hero, TEXT("kurpark"), false, EWS2RunMode::Endless, 0);
}

void AWS2PlayerController::StartDaily()
{
	if (!IsLocalController())
	{
		return;
	}
	TraceNet(TEXT("STARTUP daily"));
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DEST daily"));
	WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Confirm);
	const int32 Seed = WS2RunModes::DailySeedForUtcNow();
	StartSolo(WS2RunModes::DailyHeroId(), WS2RunModes::DailyArenaId(), false, EWS2RunMode::Daily, Seed);
}

void AWS2PlayerController::ShowMultiplayerMenu()
{
	TraceNet(TEXT("STARTUP multiplayer"));
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DEST multiplayer"));
	ShowPartyMenu(WS2PlayMode::EMode::Multiplayer);
}

void AWS2PlayerController::ShowPartyMenu(WS2PlayMode::EMode Mode)
{
	if (!IsLocalController() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	TSharedPtr<FWS2LobbyModel> Lobby = MakeShared<FWS2LobbyModel>();
	Lobby->Mode = Mode == WS2PlayMode::EMode::Multiplayer ? 1 : 0;
#if !UE_BUILD_SHIPPING
	// Reproducible clean-profile check of the multiplayer relay block.
	if (WS2_PROOF_FLAG("ws2relaylobbyproof"))
	{
		Lobby->bHeroConfirmed = true;
	}
#endif
	GCurrentLobby = Lobby;
	const FString& DirectJoin = DirectLanJoinAddress();
	const FString FailedJoin = MoveTemp(GPendingManualLanTarget);
	GPendingManualLanTarget.Reset();
	const UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient();
	const FString ResumeAddress = Reconnect ? Reconnect->GetAddress() : FString();
	if (!FailedJoin.IsEmpty())
	{
		Lobby->Address = FailedJoin;
	}
	else if (!DirectJoin.IsEmpty())
	{
		Lobby->Address = DirectJoin;
	}
	else if (!ResumeAddress.IsEmpty())
	{
		Lobby->Address = ResumeAddress;
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	const WS2::FHeroDef* Akanusak = IsBeta2ProfileUnlocked() ? Db.FindHero(TEXT("akanusak")) : nullptr;
	// Mod-exclusive roster: the branded run never shows a shipping hero and the
	// normal run never shows a mod hero. Stable ids, no data duplication.
	const bool bModRoster = bSelectedBrandmauer;
	for (const WS2::FHeroDef& Hero : Db.Heroes)
	{
		const bool bHeroIsMod = !Hero.Mod.IsEmpty();
		if (bHeroIsMod != bModRoster)
		{
			continue;
		}
		if (!bModRoster && Hero.Id == TEXT("akanusak"))
		{
			continue;
		}
		const WS2::FHeroDef& Choice = !bModRoster && Akanusak && Hero.Id == TEXT("leonidas") ? *Akanusak : Hero;
		Lobby->HeroIds.Add(Choice.Id);
		Lobby->HeroNames.Add(FString::Printf(TEXT("%s  -  %s"), *Choice.Name, *Choice.Role));
	}
	// Keep stable hero IDs and all other characters; only the menu order changes.
	const FString PreferredHeroes[] = { bModRoster ? WS2Brandmauer::ModHeroId()
			: (Akanusak ? TEXT("akanusak") : TEXT("leonidas")),
		TEXT("sylvia"), TEXT("ulrike"), TEXT("jasmin"), TEXT("sebbo") };
	int32 TargetIndex = 0;
	for (const FString& Id : PreferredHeroes)
	{
		const int32 Found = Lobby->HeroIds.Find(Id);
		if (Found != INDEX_NONE)
		{
			const FString ChosenId = Lobby->HeroIds[Found];
			const FString ChosenName = Lobby->HeroNames[Found];
			Lobby->HeroIds.RemoveAt(Found);
			Lobby->HeroNames.RemoveAt(Found);
			Lobby->HeroIds.Insert(ChosenId, TargetIndex);
			Lobby->HeroNames.Insert(ChosenName, TargetIndex++);
		}
	}
			UWS2SaveGame* Profile = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("WS2Profile"), 0));
		const int32 BestWave = Profile ? FMath::Max(0, Profile->BestWave) : 0;
		const int32 ProfileLevel = WS2ArenaProgression::ProfileLevel(BestWave);
		const WS2::FArenaDef* SelectedArena = bSelectedBrandmauer
			? Db.FindArena(WS2Brandmauer::ModArenaId())
			: WS2ArenaProgression::SelectArena(Db, BestWave);
		if (!SelectedArena && bSelectedBrandmauer)
		{
			SelectedArena = WS2ArenaProgression::SelectArena(Db, BestWave);
		}
		if (bSelectedBrandmauer)
		{
			if (SelectedArena)
			{
				Lobby->ArenaIds.Add(SelectedArena->Id);
				Lobby->ArenaNames.Add(SelectedArena->Name);
			}
		}
		else
		{
			TArray<const WS2::FArenaDef*> UnlockedArenas;
			WS2ArenaProgression::CollectUnlockedArenas(Db, BestWave, UnlockedArenas);
			for (const WS2::FArenaDef* Arena : UnlockedArenas)
			{
				if (!Arena)
				{
					continue;
				}
				if (SelectedArena && Arena->Id == SelectedArena->Id)
				{
					Lobby->ArenaIndex = Lobby->ArenaIds.Num();
				}
				Lobby->ArenaIds.Add(Arena->Id);
				Lobby->ArenaNames.Add(Arena->Name);
			}
			if (Lobby->ArenaIds.Num() == 0 && SelectedArena)
			{
				Lobby->ArenaIds.Add(SelectedArena->Id);
				Lobby->ArenaNames.Add(SelectedArena->Name);
				Lobby->ArenaIndex = 0;
			}
		}
		if (bSelectedBrandmauer)
		{
			Lobby->ArenaProgress = TEXT("Brandmauer-Arena · fest mit dem Einsatz verbunden");
		}
		else if (const WS2::FArenaDef* NextArena = WS2ArenaProgression::NextArena(Db, BestWave))
		{
			Lobby->ArenaProgress = FString::Printf(
				TEXT("Profil-Level %d · Bestwelle %d · Nächste Arena: %s ab Level %d"),
				ProfileLevel, BestWave, *NextArena->Name, WS2ArenaProgression::RequiredLevel(*NextArena));
		}
		else
		{
			Lobby->ArenaProgress = FString::Printf(
				TEXT("Profil-Level %d · Bestwelle %d · Alle Arenen freigeschaltet"), ProfileLevel, BestWave);
		}
		if (Lobby->ArenaNames.Num() > 1)
		{
			Lobby->ArenaProgress += TEXT(" · Arena wechseln");
		}
	const WS2::FHeroDef* PreviewHero = FindStandalonePreviewHero(GetNetMode());
	FString InitialHeroId = PreviewHero ? PreviewHero->Id : FString(TEXT("leonidas"));
	if (bSelectedBrandmauer)
	{
		InitialHeroId = WS2Brandmauer::ModHeroId();
	}
	else if (Akanusak && InitialHeroId == TEXT("leonidas"))
	{
		InitialHeroId = Akanusak->Id;
	}
	for (int32 Index = 0; Index < Lobby->HeroIds.Num(); ++Index)
	{
		if (Lobby->HeroIds[Index] == InitialHeroId)
		{
			Lobby->HeroIndex = Index;
			break;
		}
	}
			FString Record = TEXT("Noch kein Rekord");
		if (Profile)
		{
			int32 StoredMedals = 0;
			int32 StoredUnlocked = 0;
			const FString MasteryLine = StoredMasterySummary(StoredMedals, StoredUnlocked);
			Record = FString::Printf(TEXT("Rekord: Level %d / Welle %d / %d besiegt / %d Runden / %d Medaillen (%s freigeschaltet)\n%s"),
				ProfileLevel, BestWave, Profile->BestKills, Profile->Runs, StoredMedals,
				WS2Mastery::ThreatName(StoredUnlocked), *MasteryLine);
		}
	Lobby->RelayServer = ConfiguredRelayServer();
	Lobby->RelayPublicServer = ConfiguredRelayPublicServer();
	RefreshLobbyRelayStatus(GetWorld(), Lobby);
	const FString LocalInviteCode = WS2LanInviteCode::Encode(LocalLanAddress(), LanGamePort);
	Lobby->LocalInviteCode = LocalInviteCode;
	Lobby->LocalAddress = FString::Printf(TEXT("%s:%d"), *LocalLanAddress(), LanGamePort);
	if (Mode == WS2PlayMode::EMode::Solo)
	{
		Lobby->Message = FString::Printf(TEXT("%s\nArena antippen, um zwischen freigeschalteten Arenen zu wechseln."), *Record);
	}
	else
	{
		Lobby->Message = FString::Printf(
			TEXT("Gastgeber: INTERNET-PARTIE ÜBER RELAY startet mit dem voreingestellten Standard-Relay – Host und Gast tauschen nur den 6-stelligen Code (oder Link) aus. Eigener Relay: RELAY-SERVER und ggf. RELAY ÖFFENTLICH eintragen oder STANDARD-RELAY VERWENDEN zum Zurücksetzen. LAN/Online direkt mit ONLINE-PARTIE ERÖFFNEN (Router UDP 7777 weiterleiten). Im LAN: Einladungscode %s, Adresse %s:7777 oder LAN SUCHEN. Gäste geben Relay-Code/-Link, Einladungscode oder IP bei VERBINDEN ein. LAN und eigener Relay bleiben als Rückfall verfügbar.\n%s\nAllein startet ohne Netzwerk; Mitspieler erhalten automatisch einen freien Heldenplatz."),
			*LocalInviteCode, *LocalLanAddress(), *Record);
	}
	if (bSelectedBrandmauer)
	{
		Lobby->Message = TEXT("BRANDMAUER · Einsatz in der Innenstadt\n\n") + Lobby->Message;
	}
	if (GetNetMode() == NM_Standalone && AWS2GameMode::LoadValidSoloCheckpoint(bSelectedBrandmauer))
	{
		Lobby->Message += TEXT("\nDer erste gespeicherte Wellenwechsel einer neuen Einzelrunde ersetzt den bisherigen Einzelspielstand.");
	}
	if (!FailedJoin.IsEmpty())
	{
		Lobby->Message = TEXT("ONLINE-/LAN-Verbindung fehlgeschlagen. Prüfe Einladungscode bzw. IP und die Portfreigabe UDP 7777 oder starte LAN SUCHEN.\n\n") + Lobby->Message;
	}
	else if (!ResumeAddress.IsEmpty())
	{
		Lobby->Message = TEXT("Verbindung verloren. Wähle VERBINDEN oder gib den Einladungscode erneut ein, um zur laufenden Partie zurückzukehren, solange dein Platz reserviert ist.\n\n") + Lobby->Message;
	}
	UE_LOG(LogWS2Net, Display, TEXT("LAN lobby address: %s:7777"), *LocalLanAddress());
	TraceNet(FString::Printf(TEXT("LAN INVITE offer code=%s address=%s:%d"), *LocalInviteCode, *LocalLanAddress(), LanGamePort));

	TSharedPtr<SButton> InitialFocus;
	const TSharedRef<SWidget> LobbyWidget = MakeLobbyMenu(
		GetWorld(), Lobby, Mode,
		[this, Lobby]()
		{
			const FString Hero = Lobby->HeroIds.IsValidIndex(Lobby->HeroIndex) ? Lobby->HeroIds[Lobby->HeroIndex] : TEXT("leonidas");
			const FString Arena = Lobby->ArenaIds.IsValidIndex(Lobby->ArenaIndex) ? Lobby->ArenaIds[Lobby->ArenaIndex] : TEXT("kurpark");
			WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Confirm);
			StartSolo(Hero, Arena);
		},
		[this, Lobby]()
		{
			const FString Hero = Lobby->HeroIds.IsValidIndex(Lobby->HeroIndex) ? Lobby->HeroIds[Lobby->HeroIndex] : TEXT("leonidas");
			const FString Arena = Lobby->ArenaIds.IsValidIndex(Lobby->ArenaIndex) ? Lobby->ArenaIds[Lobby->ArenaIndex] : TEXT("kurpark");
			WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Confirm);
			HostLan(Hero, Arena);
		},
		[this, Lobby]()
		{
			const FString Hero = Lobby->HeroIds.IsValidIndex(Lobby->HeroIndex) ? Lobby->HeroIds[Lobby->HeroIndex] : TEXT("leonidas");
			const FString Arena = Lobby->ArenaIds.IsValidIndex(Lobby->ArenaIndex) ? Lobby->ArenaIds[Lobby->ArenaIndex] : TEXT("kurpark");
			WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Confirm);
			HostRelay(Hero, Arena);
		},
		[this, Lobby](const FString& Address)
		{
			const FString Target = WS2LanLobbyRules::TrimJoinInput(Address);
			if (Target.IsEmpty())
			{
				Lobby->Message = TEXT("Bitte Einladungscode, IP:Port oder LAN-Eintrag eingeben.");
				WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Unavailable);
				return;
			}
			Lobby->Address = Target;
			const FString Hero = Lobby->HeroIds.IsValidIndex(Lobby->HeroIndex) ? Lobby->HeroIds[Lobby->HeroIndex] : TEXT("leonidas");
			WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Confirm);
			StopLanDiscovery();
			JoinLan(Target, Hero);
		},
		[this]()
		{
			WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Select);
			StartLanDiscovery(false);
		},
		FSimpleDelegate::CreateWeakLambda(this, [this]
		{
			WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Back);
			if (bSelectedBrandmauer) { ShowBrandmauer(); }
			else { ShowTitleMenu(); }
		}), InitialFocus);

	PresentMenu(LobbyWidget, InitialFocus.ToSharedRef());
	UE_LOG(LogWS2Net, Display, TEXT("LOBBY MENU shown mode=%s buttons=SOLO,LAN_HOST,IP_JOIN heroes=%d arenas=%d address=%s"),
		Mode == WS2PlayMode::EMode::Solo ? TEXT("solo") : TEXT("multiplayer"),
		Lobby->HeroIds.Num(), Lobby->ArenaIds.Num(), *Lobby->Address);
	FString ProjectVersion;
	GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), ProjectVersion, GGameIni);
	TraceNet(FString::Printf(TEXT("LOBBY MENU shown mode=%s buttons=SOLO,LAN_HOST,LAN_DISCOVER,IP_JOIN version=%s heroes=%d arenas=%d address=%s"),
		Mode == WS2PlayMode::EMode::Solo ? TEXT("solo") : TEXT("multiplayer"),
		*ProjectVersion, Lobby->HeroIds.Num(), Lobby->ArenaIds.Num(), *Lobby->Address));

	int32 AutoDiscover = 0;
	const bool bAutoJoin = FParse::Value(FCommandLine::Get(), TEXT("ws2discover="), AutoDiscover) && AutoDiscover > 0;
	FString ExplicitJoin;
	const bool bExplicitJoin =
		FParse::Value(FCommandLine::Get(), TEXT("ws2testjoin="), ExplicitJoin) && !ExplicitJoin.IsEmpty();
	int32 TestHost = 0;
	const bool bTestHost =
		FParse::Value(FCommandLine::Get(), TEXT("ws2testhost="), TestHost) && TestHost > 0;
	// Opening the lobby or playing solo leaves LAN sockets closed. The LAN
	// search button and the explicit discovery switch opt into the beacon.
	if (!PreviewHero && DirectJoin.IsEmpty() && !bExplicitJoin && !bTestHost && bAutoJoin)
	{
		GTestLinkStarted = true;
		StartLanDiscovery(true);
	}
}

void AWS2PlayerController::PresentMenu(const TSharedRef<SWidget>& Screen, const TSharedRef<SWidget>& Focus)
{
	if (!IsLocalController() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	UGameViewportClient* Viewport = GEngine->GameViewport;
	if (MenuWidget.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
	}
	if (BrandmauerBadge.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(BrandmauerBadge.ToSharedRef());
		BrandmauerBadge.Reset();
	}
	MenuWidget = Screen;
	Viewport->AddViewportWidgetContent(Screen, 20);
	bMenuVisible = true;
	bShowMouseCursor = true;
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Focus);
	SetInputMode(Mode);
	if (HudWidget.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
		HudWidget.Reset();
		bHudCreated = false;
	}
}

void AWS2PlayerController::ShowStudioIntro()
{
	GStudioIntroShown = true;
	if (UWS2MusicSubsystem* Music = GetWorld()->GetSubsystem<UWS2MusicSubsystem>())
	{
		Music->SetStudioIntroActive(true);
	}
	const TSharedRef<SWidget> Intro = WS2TitleMenu::MakeStudioIntro(
		FSimpleDelegate::CreateUObject(this, &AWS2PlayerController::ShowTitleMenu));
	PresentMenu(Intro, Intro);
	GetWorldTimerManager().SetTimer(StudioIntroTimer, this, &AWS2PlayerController::ShowTitleMenu, StudioIntroSeconds, false);
	TraceNet(TEXT("STARTUP studio"));
}

void AWS2PlayerController::ShowBrandmauer()
{
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DEST brandmauer"));
	bSelectedBrandmauer = true;
	StopLanDiscovery();
	WS2Brandmauer::FUpdateActions UpdateActions;
	if (UWS2UpdateService* UpdateService = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWS2UpdateService>() : nullptr)
	{
		// Both titles use the same release and download state.
		if (GConfig)
		{
			GConfig->GetString(TEXT("WS2.Update"), TEXT("DismissedTag"), DismissedUpdateTag, GGameUserSettingsIni);
		}
		UpdateService->EnsureStarted(RunningVersion());
		UpdateActions.Visibility = TAttribute<EVisibility>::CreateLambda([this] { return UpdateBannerVisibility(); });
		UpdateActions.Label = TAttribute<FText>::CreateLambda([this] { return UpdateBannerLabel(); });
		UpdateActions.ActionLabel = TAttribute<FText>::CreateLambda([Service = TWeakObjectPtr<UWS2UpdateService>(UpdateService)]
		{
			return Service.IsValid() ? Service->GetActionLabel() : FText::GetEmpty();
		});
		UpdateActions.ProgressVisibility = TAttribute<EVisibility>::CreateLambda([Service = TWeakObjectPtr<UWS2UpdateService>(UpdateService)]
		{ return Service.IsValid() && Service->IsDownloadActive() ? EVisibility::Visible : EVisibility::Collapsed; });
		UpdateActions.Progress = TAttribute<TOptional<float>>::CreateLambda([Service = TWeakObjectPtr<UWS2UpdateService>(UpdateService)]
		{ return Service.IsValid() ? Service->GetDownloadFraction() : TOptional<float>(); });
		UpdateActions.OnOpen = FSimpleDelegate::CreateUObject(this, &AWS2PlayerController::OpenUpdateRelease);
		UpdateActions.OnDismiss = FSimpleDelegate::CreateUObject(this, &AWS2PlayerController::DismissUpdate);
	}
	const TSharedRef<SWidget> Screen = WS2Brandmauer::MakeScreen(
		FSimpleDelegate::CreateWeakLambda(this, [this]
		{
			WS2Brandmauer::MarkRunStarted();
			ShowMenu();
		}),
		FSimpleDelegate::CreateWeakLambda(this, [this]
		{
			WS2Brandmauer::MarkRunStarted();
			ShowTitleMenu();
		}),
		UpdateActions,
		AWS2GameMode::LoadValidSoloCheckpoint(true)
			? FSimpleDelegate::CreateUObject(this, &AWS2PlayerController::LoadSoloCheckpoint) : FSimpleDelegate(),
		WS2Brandmauer::FDeploy::CreateWeakLambda(this, [this](const FString& HeroId)
		{
			// The figure choice opens the normal lobby with the mod-only roster.
			// Solo, LAN hosting and checkpoint loading keep their usual path.
			WS2Brandmauer::MarkRunStarted();
			WS2Brandmauer::SelectModHero(HeroId);
			bSelectedBrandmauer = true;
			ShowMenu();
		}));
	PresentMenu(Screen, Screen);
	TraceNet(FString::Printf(TEXT("STARTUP brandmauer visualmod=1 updateBanner=%d"),
		UpdateActions.Visibility.IsBound() ? 1 : 0));
	UE_LOG(LogWS2Net, Display, TEXT("BRANDMAUER title screen shown; update banner=%d"),
		UpdateActions.Visibility.IsBound() ? 1 : 0);
}

void AWS2PlayerController::ShowBrandmauerObs(const FString& Kind)
{
	const TSharedRef<SWidget> Screen = WS2Brandmauer::MakeObsBackdrop(Kind);
	PresentMenu(Screen, Screen);
	TraceNet(FString::Printf(TEXT("STARTUP brandmauer obs=%s"), *Kind));
	UE_LOG(LogWS2Net, Display, TEXT("BRANDMAUER OBS backdrop shown kind=%s"), *Kind);
}

namespace
{
	const AWS2PlayerState* LobbyPlayerForSlot(const AWS2GameState* State, int32 Slot)
	{
		if (!State) { return nullptr; }
		for (const APlayerState* Entry : State->PlayerArray)
		{
			const AWS2PlayerState* Player = Cast<AWS2PlayerState>(Entry);
			if (IsValid(Player) && Player->Slot == Slot) { return Player; }
		}
		return nullptr;
	}

	bool LobbyAllPlayersReady(const AWS2GameState* State)
	{
		if (!State || State->Players.Num() < 2) { return false; }
		TArray<bool> ReadyStates;
		for (const FWS2CoopPlayer& Row : State->Players)
		{
			const AWS2PlayerState* Player = LobbyPlayerForSlot(State, Row.Slot);
			ReadyStates.Add(Player && Player->bLobbyReady);
		}
		return WS2LanLobbyRules::AllPlayersReady(ReadyStates);
	}
}

namespace
{
	class SWS2LanInviteQr final : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SWS2LanInviteQr) : _ModuleSize(4.f) {}
			SLATE_ARGUMENT(FString, Text)
			SLATE_ARGUMENT(float, ModuleSize)
		SLATE_END_ARGS()
		void Construct(const FArguments& InArgs)
		{
			Text = InArgs._Text;
			ModuleSize = FMath::Max(2.f, InArgs._ModuleSize);
			bValid = WS2LanQr::Build(Text, Modules);
			SetVisibility(EVisibility::HitTestInvisible);
		}
		virtual FVector2D ComputeDesiredSize(float) const override
		{
			const float Pixels = (WS2LanQr::Size + 8) * ModuleSize;
			return FVector2D(Pixels, Pixels);
		}
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
		{
			if (!bValid)
			{
				return Layer;
			}
			const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
			const float TotalModules = WS2LanQr::Size + 8.f;
			const float Module = FMath::Max(1.f, FMath::Min(Geometry.GetLocalSize().X, Geometry.GetLocalSize().Y) / TotalModules);
			const float QrSize = Module * TotalModules;
			const FVector2D Origin((Geometry.GetLocalSize().X - QrSize) * 0.5f, (Geometry.GetLocalSize().Y - QrSize) * 0.5f);
			FSlateDrawElement::MakeBox(Elements, Layer,
				Geometry.ToPaintGeometry(FVector2D(QrSize, QrSize), FSlateLayoutTransform(Origin)), White,
				ESlateDrawEffect::None, FLinearColor::White);
			for (int32 Row = 0; Row < WS2LanQr::Size; ++Row)
			{
				for (int32 Column = 0; Column < WS2LanQr::Size; )
				{
					if (Modules[Row][Column] == 0) { ++Column; continue; }
					const int32 First = Column++;
					while (Column < WS2LanQr::Size && Modules[Row][Column] != 0) { ++Column; }
					const FVector2D At = Origin + FVector2D((4 + First) * Module, (4 + Row) * Module);
					FSlateDrawElement::MakeBox(Elements, Layer + 1,
						Geometry.ToPaintGeometry(FVector2D((Column - First) * Module, Module), FSlateLayoutTransform(At)), White,
						ESlateDrawEffect::None, FLinearColor::Black);
				}
			}
			return Layer + 1;
		}
	private:
		FString Text;
		uint8 Modules[WS2LanQr::Size][WS2LanQr::Size] = {};
		float ModuleSize = 4.f;
		bool bValid = false;
	};
}

void AWS2PlayerController::ShowLanWaitingLobby()
{
	const bool bHost = HasAuthority() && GetNetMode() == NM_ListenServer;
	bLanSettingsConfirmed = false;
	FString HostInviteCode;
	FString HostInviteAddress;
	if (bHost)
	{
		int32 HostInvitePort = 0;
		FString InviteHost;
		LocalLanInviteEndpoint(InviteHost, HostInvitePort);
		HostInviteCode = WS2LanInviteCode::Encode(InviteHost, HostInvitePort);
		HostInviteAddress = FString::Printf(TEXT("%s:%d"), *InviteHost, HostInvitePort);
	}
	LobbyChatInput.Reset();
	LobbyChatScroll.Reset();
	const bool bTouch = UseMobileTouchLayout();
	const TWeakObjectPtr<AWS2PlayerController> WeakThis(this);
	const auto GetState = [WeakThis]() -> const AWS2GameState*
	{
		const AWS2PlayerController* PC = WeakThis.Get();
		return PC && PC->GetWorld() ? PC->GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	};
	const auto CanStart = [WeakThis, GetState]()
	{
		const AWS2PlayerController* PC = WeakThis.Get();
		const AWS2GameState* State = GetState();
		return PC && State && WS2LanLobbyRules::CanStart(PC->IsLocalController(), PC->GetNetMode(),
			State->bRunStarted, State->NumPlayers(), LobbyAllPlayersReady(State));
	};
	TSharedPtr<SButton> StartButton;
	TSharedPtr<SButton> ReadyButton;
	const auto KickButton = [GetState, WeakThis, bHost, bTouch](int32 Index) -> TSharedRef<SWidget>
	{
		return SNew(SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.Visibility_Lambda([GetState, WeakThis, bHost, Index]()
			{
				const AWS2PlayerController* PC = WeakThis.Get();
				const AWS2GameState* State = GetState();
				if (!bHost || !PC || !State || State->bRunStarted || !State->Players.IsValidIndex(Index)) return EVisibility::Collapsed;
				const AWS2PlayerState* Self = PC->GetPlayerState<AWS2PlayerState>();
				return (!Self || Self->Slot != State->Players[Index].Slot) ? EVisibility::Visible : EVisibility::Collapsed;
			})
			.ContentPadding(bTouch ? FMargin(12.f, 10.f) : FMargin(8.f, 5.f))
			.OnClicked_Lambda([GetState, WeakThis, Index]()
			{
				if (AWS2PlayerController* PC = WeakThis.Get())
				{
					if (const AWS2GameState* State = GetState())
					{
						if (State->Players.IsValidIndex(Index)) PC->ServerKickLobbyPlayer(State->Players[Index].Slot);
					}
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text_Lambda([GetState, Index]()
				{
					const AWS2GameState* State = GetState();
					return FText::FromString(State && State->Players.IsValidIndex(Index)
						? FString::Printf(TEXT("ENTFERNEN · %s"), *State->Players[Index].PlayerName) : FString(TEXT("ENTFERNEN")));
				})
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 15.f, false); })
				.ColorAndOpacity(WS2InterfaceStyle::Muted)
			]
			.AccessibleText(FText::FromString(TEXT("Mitspieler entfernen")));
	};
	const float FontSize = bTouch ? 32.f : 19.f;
	const TSharedRef<SWidget> Form = SNew(SBox)
	.WidthOverride_Lambda([bTouch]() -> FOptionalSize
	{
		float Width = bTouch ? 1050.f : 650.f;
		if (GEngine && GEngine->GameViewport)
		{
			FVector2D Size(0.f, 0.f);
			GEngine->GameViewport->GetViewportSize(Size);
			if (Size.X > 0.f) { Width = FMath::Min(Width, Size.X * 0.88f); }
		}
		return FOptionalSize(Width);
	})
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 24.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("LAN-WARTELOBBY")))
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 48.f : 32.f); })
			.ColorAndOpacity(WS2InterfaceStyle::Accent)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 24.f)
		[
			SNew(STextBlock)
			.Text_Lambda([GetState, WeakThis, bHost]()
			{
				const AWS2GameState* State = GetState();
				const int32 Count = State ? State->NumPlayers() : 0;
				FString Arena = State && !State->ArenaName.IsEmpty() ? State->ArenaName : TEXT("Wiesbaden");
				if (State && State->bBrandmauer)
				{
					Arena = TEXT("Brandmauer · ") + Arena;
				}
				int32 ReadyCount = 0;
				if (State)
				{
					TArray<bool> ReadyStates;
					for (const FWS2CoopPlayer& Row : State->Players)
					{
						const AWS2PlayerState* Player = LobbyPlayerForSlot(State, Row.Slot);
						ReadyStates.Add(Player && Player->bLobbyReady);
					}
					ReadyCount = WS2LanLobbyRules::CountReady(ReadyStates);
				}
				const FString Status = Count < 2 ? TEXT("Warte auf mindestens einen Mitspieler …") :
					(!LobbyAllPlayersReady(State) ? TEXT("Warte, bis alle bereit sind …") :
					(bHost ? TEXT("Alle bereit. Du kannst starten.") : TEXT("Alle bereit. Warte auf den Gastgeber …")));
				const FString Role = bHost ? TEXT("Du: GASTGEBER") : TEXT("Du: MITSPIELER");
				const AWS2PlayerController* PC = WeakThis.Get();
				const AWS2PlayerState* LocalPS = PC ? PC->GetPlayerState<AWS2PlayerState>() : nullptr;
				const int32 PingMs = LocalPS ? FMath::RoundToInt(LocalPS->GetPingInMilliseconds()) : 0;
				const FString Connection = bHost ? FString(TEXT("Host"))
					: FString::Printf(TEXT("%s (%d ms)"), WS2LanLobbyRules::ConnectionQualityLabel(PingMs), PingMs);
				return FText::FromString(FString::Printf(TEXT("Arena: %s\nWaffenfusion: %s (Gastgeber)\nSpieler: %d / 4 · %s\nVerbindung: %s\n%s\n%s"),
					*Arena, State && State->bWeaponFusionEnabled ? TEXT("AN") : TEXT("AUS"), Count,
					*WS2LanLobbyRules::FormatReadySummary(ReadyCount, Count), *Connection, *Role, *Status));
			})
			.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Muted)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 20.f)
		[
			SNew(SBorder)
			.Visibility(bHost ? EVisibility::Visible : EVisibility::Collapsed)
			.BorderImage(WS2InterfaceStyle::Panel())
			.Padding(FMargin(16.f, 12.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0.f, 0.f, 16.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("EINLADUNGSCODE")))
						.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize * 0.75f, false); })
						.ColorAndOpacity(WS2InterfaceStyle::Muted)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(HostInviteCode))
						.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize * 1.5f); })
						.ColorAndOpacity(WS2InterfaceStyle::Accent)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("ADRESSE  %s\nFreunde geben Code oder Adresse bei VERBINDEN ein."), *HostInviteAddress)))
						.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize * 0.75f, false); })
						.ColorAndOpacity(WS2InterfaceStyle::Muted)
						.AutoWrapText(true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
					[
						SNew(STextBlock)
						.Text_Lambda([WeakThis]()
						{
							const AWS2PlayerController* PC = WeakThis.Get();
							const UWS2RelaySubsystem* Relay = PC ? PC->GetRelaySubsystem() : nullptr;
							if (!Relay || !Relay->IsHostActive())
							{
								return FText::FromString(TEXT("RELAY  nicht aktiv · LAN/Offline"));
							}
							return FText::FromString(FString::Printf(TEXT("RELAY-CODE  %s\n%s\n%s"), *Relay->GetHostCode(),
								*Relay->GetHostLink(), *Relay->GetStatusText(true, Relay->GetLastRelayServer(), Relay->GetLastPublicRelayServer(), Relay->IsHostStandard())));
						})
						.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize * 0.75f, false); })
						.ColorAndOpacity(WS2InterfaceStyle::Accent)
						.AutoWrapText(true)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(bTouch ? 128.f : 104.f).HeightOverride(bTouch ? 128.f : 104.f)
					[
						SNew(SWS2LanInviteQr).Text(HostInviteCode).ModuleSize(4.f)
					]
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text_Lambda([GetState, WeakThis, bHost]()
				{
					const AWS2GameState* State = GetState();
					const AWS2PlayerController* PC = WeakThis.Get();
					const AWS2PlayerState* Self = PC ? PC->GetPlayerState<AWS2PlayerState>() : nullptr;
					FString Roster;
					if (State)
					{
						for (const FWS2CoopPlayer& Player : State->Players)
						{
							const AWS2PlayerState* PS = LobbyPlayerForSlot(State, Player.Slot);
							const bool bRowHost = bHost && Self && Self->Slot == Player.Slot;
							const int32 PingMs = PS ? FMath::RoundToInt(PS->GetPingInMilliseconds()) : 0;
							Roster += WS2LanLobbyRules::FormatRosterLine(Player.PlayerName, Player.HeroName,
								PS && PS->bLobbyReady, bRowHost, PingMs) + TEXT("\n");
						}
					}
					return FText::FromString(Roster.IsEmpty() ? TEXT("Spielerliste wird geladen …") : Roster);
				})
				.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize); })
				.ColorAndOpacity(FLinearColor::White)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				.Visibility(bHost ? EVisibility::Visible : EVisibility::Collapsed)
				+ SHorizontalBox::Slot().AutoWidth()[ KickButton(0) ]
				+ SHorizontalBox::Slot().AutoWidth()[ KickButton(1) ]
				+ SHorizontalBox::Slot().AutoWidth()[ KickButton(2) ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
		[
			SNew(SBorder)
			.BorderImage(WS2InterfaceStyle::Panel())
			.Padding(FMargin(14.f, 10.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("SPIEL-EINSTELLUNGEN")))
					.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize * 0.75f, false); })
					.ColorAndOpacity(WS2InterfaceStyle::Muted)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 6.f)
				[
					SNew(STextBlock)
					.Text_Lambda([GetState, WeakThis]()
					{
						const AWS2GameState* State = GetState();
						const AWS2PlayerController* PC = WeakThis.Get();
						const FString Arena = State && !State->ArenaName.IsEmpty() ? State->ArenaName : FString(TEXT("-"));
						return FText::FromString(WS2LanLobbyRules::FormatLobbySettings(Arena,
							State && State->bWeaponFusionEnabled, State ? State->NumPlayers() : 0, 4,
							PC && PC->bLanSettingsConfirmed));
					})
					.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize * 0.8f, false); })
					.ColorAndOpacity(WS2InterfaceStyle::Text)
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SWS2FocusButton)
					.ButtonStyle(&WS2InterfaceStyle::Button())
					.Visibility(bHost ? EVisibility::Visible : EVisibility::Collapsed)
					.IsEnabled_Lambda([GetState] { const AWS2GameState* State = GetState(); return !State || !State->bRunStarted; })
					.ContentPadding(bTouch ? FMargin(12.f, 10.f) : FMargin(8.f, 5.f))
					.OnClicked_Lambda([WeakThis]()
					{
						if (AWS2PlayerController* PC = WeakThis.Get())
						{
							PC->bLanSettingsConfirmed = true;
							PC->ForceNetUpdate();
						}
						return FReply::Handled();
					})
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("EINSTELLUNGEN BESTÄTIGEN")))
						.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize * 0.8f); })
						.ColorAndOpacity(WS2InterfaceStyle::Accent)
					]
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([GetState] { const AWS2GameState* State = GetState();
				return State && State->bBrandmauer && !State->bRunStarted ? EVisibility::Visible : EVisibility::Collapsed; })
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("DEINE BRANDMAUER-FIGUR")))
				.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize); }) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[ SNew(SButton).ButtonStyle(&WS2InterfaceStyle::Button()).HAlign(HAlign_Center)
				.ContentPadding(bTouch ? FMargin(22.f, 24.f) : FMargin(14.f, 10.f))
				.OnClicked_Lambda([WeakThis]() { if (AWS2PlayerController* PC = WeakThis.Get()) PC->ServerChooseLobbyHero(TEXT("brandmauer_afd")); return FReply::Handled(); })
				[ SNew(STextBlock).Text(FText::FromString(TEXT("AfD-Defender"))).Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize); }) ] ]
			+ SVerticalBox::Slot().AutoHeight()
			[ SNew(SButton).ButtonStyle(&WS2InterfaceStyle::Button()).HAlign(HAlign_Center)
				.ContentPadding(bTouch ? FMargin(22.f, 24.f) : FMargin(14.f, 10.f))
				.OnClicked_Lambda([WeakThis]() { if (AWS2PlayerController* PC = WeakThis.Get()) PC->ServerChooseLobbyHero(TEXT("brandmauer_cdu")); return FReply::Handled(); })
				[ SNew(STextBlock).Text(FText::FromString(TEXT("CDU-Überläufer"))).Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize); }) ] ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
		[
			MakeLobbyChatPanel(bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.010f, 0.048f, 0.070f, 0.90f))
			.Padding(bTouch ? FMargin(16.f, 12.f) : FMargin(12.f, 9.f))
			[
				SNew(SWS2LobbyMiniGame).TouchLayout(bTouch)
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
		[
			SAssignNew(ReadyButton, SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.HAlign(HAlign_Center)
			.ContentPadding(bTouch ? FMargin(22.f, 26.f) : FMargin(14.f, 10.f))
			.OnClicked_Lambda([WeakThis]()
			{
				if (AWS2PlayerController* PC = WeakThis.Get())
				{
					if (const AWS2PlayerState* PS = PC->GetPlayerState<AWS2PlayerState>())
					{
						PC->ServerSetLobbyReady(!PS->bLobbyReady);
					}
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text_Lambda([WeakThis]()
				{
					const AWS2PlayerController* PC = WeakThis.Get();
					const AWS2PlayerState* PS = PC ? PC->GetPlayerState<AWS2PlayerState>() : nullptr;
					return FText::FromString(PS && PS->bLobbyReady ? TEXT("BEREITSCHAFT AUFHEBEN") : TEXT("BEREIT"));
				})
				.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
		[
			SAssignNew(StartButton, SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.HAlign(HAlign_Center)
			.ContentPadding(bTouch ? FMargin(22.f, 26.f) : FMargin(14.f, 10.f))
			.Visibility(bHost ? EVisibility::Visible : EVisibility::Collapsed)
			.IsEnabled_Lambda(CanStart)
			.OnClicked_Lambda([WeakThis]()
			{
				if (AWS2PlayerController* PC = WeakThis.Get()) { PC->ServerStartRun(); }
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("PARTIE STARTEN")))
				.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.HAlign(HAlign_Center)
			.ContentPadding(bTouch ? FMargin(22.f, 26.f) : FMargin(14.f, 10.f))
			.OnClicked_Lambda([WeakThis]()
			{
				if (AWS2PlayerController* PC = WeakThis.Get()) { PC->ReturnToTitle(); }
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("LOBBY VERLASSEN")))
				.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize); })
			]
		]
	];
	const TSharedRef<SWidget> Screen = SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.008f, 0.030f, 0.056f, 0.97f))
		.Padding(bTouch ? FMargin(18.f, 12.f) : FMargin(72.f, 48.f))
		[
			SNew(SSafeZone)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot().HAlign(HAlign_Center)
				[ Form ]
			]
		];
	PresentMenu(Screen, StaticCastSharedRef<SWidget>(ReadyButton.ToSharedRef()));
	TraceNet(FString::Printf(TEXT("LAN WAITING LOBBY role=%s"), bHost ? TEXT("host") : TEXT("client")));
}

void AWS2PlayerController::ShowTitleMenu()
{
#if !UE_BUILD_SHIPPING
	if (GWS2UiTestLoadPending && GWS2UiTestWaitingForRun && FParse::Param(FCommandLine::Get(), TEXT("ws2uitest")))
	{
		// The resume travel creates a controller before StartRun restores the
		// checkpoint. Do not present a title that the running game hides again.
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST LOAD title suppressed during resume"));
		return;
	}
#endif
	GetWorldTimerManager().ClearTimer(StudioIntroTimer);
	if (UWS2MusicSubsystem* Music = GetWorld()->GetSubsystem<UWS2MusicSubsystem>())
	{
		Music->SetStudioIntroActive(false);
		Music->SetLocalRunMenuOpen(false);
	}
	bSelectedBrandmauer = false;
	WS2Settings::Save();
	StopLanDiscovery();
	if (UWS2RelaySubsystem* Relay = GetRelaySubsystem())
	{
		Relay->StopHost();
		Relay->StopJoin();
	}
	PendingRelayHostHero.Reset();
	PendingRelayHostArena.Reset();
	PendingRelayJoinHero.Reset();
	if (UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient())
	{
		Reconnect->Clear();
	}
	GCurrentLobby.Reset();
	UWS2UpdateService* UpdateService = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWS2UpdateService>() : nullptr;
	if (UpdateService)
	{
		GConfig->GetString(TEXT("WS2.Update"), TEXT("DismissedTag"), DismissedUpdateTag, GGameUserSettingsIni);
		UpdateService->EnsureStarted(RunningVersion());
	}
	const bool bBeta2Unlocked = IsBeta2ProfileUnlocked();
#if !UE_BUILD_SHIPPING
	static bool bUiTestSeedAttempted = false;
	if (!bUiTestSeedAttempted && FParse::Param(FCommandLine::Get(), TEXT("ws2uitest"))
		&& FParse::Param(FCommandLine::Get(), TEXT("ws2uitestseedload")))
	{
		bUiTestSeedAttempted = true;
		SeedUiTestCheckpoint();
	}
#endif
	const UWS2SoloCheckpoint* Save = GetNetMode() == NM_Standalone ? AWS2GameMode::LoadValidSoloCheckpoint() : nullptr;
	if (Save && Save->HeroId == TEXT("akanusak") && !bBeta2Unlocked)
	{
		Save = nullptr;
	}
	WS2TitleMenu::FTitleActions Actions;
	Actions.World = GetWorld();
	Actions.OnToggleWeaponFusion = FSimpleDelegate::CreateWeakLambda(this, [this]
	{
		ToggleWeaponFusionPreference();
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST FUSION toggled"));
		WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Select);
	});
	Actions.WeaponFusionLabel = TAttribute<FText>::CreateLambda([]
	{
		return FText::FromString(WeaponFusionPreference() ? TEXT("Waffenfusion · AN") : TEXT("Waffenfusion · AUS"));
	});
	Actions.OnSolo = MenuAction(this, &AWS2PlayerController::ShowSoloMenu);
	Actions.OnEndless = MenuAction(this, &AWS2PlayerController::StartEndless);
	Actions.OnDaily = MenuAction(this, &AWS2PlayerController::StartDaily);
	Actions.OnMultiplayer = MenuAction(this, &AWS2PlayerController::ShowMultiplayerMenu);
	Actions.OnBrandmauer = MenuAction(this, &AWS2PlayerController::ShowBrandmauer);
	Actions.OnLoad = MenuAction(this, &AWS2PlayerController::LoadSoloCheckpoint);
	Actions.OnOptions = MenuAction(this, &AWS2PlayerController::ShowOptionsMenu, WS2MenuAudio::ECue::Select);
	Actions.OnControls = MenuAction(this, &AWS2PlayerController::ShowControlsMenu, WS2MenuAudio::ECue::Select);
	Actions.OnCredits = MenuAction(this, &AWS2PlayerController::ShowCreditsMenu, WS2MenuAudio::ECue::Select);
	Actions.bBeta2Unlocked = bBeta2Unlocked;
	if (WS2::IsBeta2Build() && GConfig)
	{
		Actions.OnVersionShortcut = FSimpleDelegate::CreateWeakLambda(this, [this]()
		{
			const bool bEnabled = !IsBeta2ProfileUnlocked();
			GConfig->SetBool(TEXT("WS2.Beta2"), TEXT("Unlocked"), bEnabled, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
			TraceNet(FString::Printf(TEXT("STARTUP beta2 enabled=%d"), bEnabled));
			ShowTitleMenu();
		});
	}
	Actions.OnExit = FSimpleDelegate::CreateWeakLambda(this, [this]()
	{
		WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Back);
		TraceNet(TEXT("STARTUP quit"));
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DEST quit"));
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	});
	Actions.CanLoad = Save != nullptr;
	if (Save)
	{
		const WS2::FDatabase& Db = WS2::FDatabase::Get();
		const WS2::FHeroDef* Hero = Db.FindHero(Save->HeroId);
		const WS2::FArenaDef* Arena = Db.FindArena(Save->ArenaId);
		Actions.LoadStatus = FText::FromString(FString::Printf(TEXT("Welle %d  ·  %s  ·  %s"),
			Save->NextWave, Hero ? *Hero->Name : *Save->HeroId, Arena ? *Arena->Name : *Save->ArenaId));
	}
	else
	{
		Actions.LoadStatus = FText::FromString(TEXT("Noch kein Einzelspielstand"));
	}
	if (UpdateService)
	{
		Actions.UpdateVisibility = TAttribute<EVisibility>::CreateLambda([this] { return UpdateBannerVisibility(); });
		Actions.UpdateLabel = TAttribute<FText>::CreateLambda([this] { return UpdateBannerLabel(); });
		Actions.UpdateProgressVisibility = TAttribute<EVisibility>::CreateLambda([Service = TWeakObjectPtr<UWS2UpdateService>(UpdateService)]
		{ return Service.IsValid() && Service->IsDownloadActive() ? EVisibility::Visible : EVisibility::Collapsed; });
		Actions.UpdateProgress = TAttribute<TOptional<float>>::CreateLambda([Service = TWeakObjectPtr<UWS2UpdateService>(UpdateService)]
		{ return Service.IsValid() ? Service->GetDownloadFraction() : TOptional<float>(); });
		Actions.UpdateCheckStatus = TAttribute<FText>::CreateLambda([Service = TWeakObjectPtr<UWS2UpdateService>(UpdateService)]
		{
			return Service.IsValid() ? Service->GetCheckStatusText() : FText::GetEmpty();
		});
		Actions.ReleaseNotes = TAttribute<FText>::CreateLambda([Service = TWeakObjectPtr<UWS2UpdateService>(UpdateService)]
		{
			return Service.IsValid() ? Service->GetReleaseNotesText() : FText::FromString(TEXT("Versionshinweise sind derzeit nicht verfügbar."));
		});
		Actions.ReleaseTicker = TAttribute<FText>::CreateLambda([Service = TWeakObjectPtr<UWS2UpdateService>(UpdateService)]
		{
			return Service.IsValid() ? Service->GetReleaseTickerText() : FText::GetEmpty();
		});
		Actions.UpdateActionLabel = TAttribute<FText>::CreateLambda([Service = TWeakObjectPtr<UWS2UpdateService>(UpdateService)]
		{
			return Service.IsValid() ? Service->GetActionLabel() : FText::GetEmpty();
		});
		Actions.OnOpenUpdate = MenuAction(this, &AWS2PlayerController::OpenUpdateRelease);
		Actions.OnDismissUpdate = MenuAction(this, &AWS2PlayerController::DismissUpdate, WS2MenuAudio::ECue::Back);
		Actions.OnCheckUpdates = MenuAction(this, &AWS2PlayerController::WS2CheckForUpdates, WS2MenuAudio::ECue::Select);
	}
	Actions.bShowWhatsNew = WS2WhatsNew::ShouldShow(RunningVersion(), WS2WhatsNew::SeenVersion());
	Actions.WhatsNewVersion = RunningVersion();
	Actions.WhatsNewLines = WS2WhatsNew::LinesFor(RunningVersion());
	Actions.OnDismissWhatsNew = FSimpleDelegate::CreateWeakLambda(this, [this]()
	{
		WS2WhatsNew::MarkSeen(RunningVersion());
		TraceNet(TEXT("STARTUP whatsnew dismissed"));
	});
	const WS2TitleMenu::FScreen Title = WS2TitleMenu::MakeTitle(Actions);
	PresentMenu(Title.Widget, Title.InitialFocus);
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("ws2uitest")))
	{
		if (!bUiTestStarted)
		{
			bUiTestStarted = true;
			StartTitleMenuUiTest(Title.Buttons);
		}
		else if (bUiTestRunning)
		{
			UiTestButtons = Title.Buttons;
		}
	}
#endif
	TraceNet(FString::Printf(TEXT("STARTUP title canLoad=%d"), Save ? 1 : 0));
}

#if !UE_BUILD_SHIPPING
namespace
{
	TSharedPtr<STextBlock> FindTitleButtonText(const TSharedRef<SWidget>& Widget)
	{
		if (Widget->GetType() == FName(TEXT("STextBlock")))
		{
			return StaticCastSharedRef<STextBlock>(Widget);
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				if (TSharedPtr<STextBlock> Found = FindTitleButtonText(Children->GetChildAt(Index)))
				{
					return Found;
				}
			}
		}
		return nullptr;
	}

	struct FWS2TestClick
	{
		bool bDown = false;
		bool bUp = false;
		bool bHoverAfterDown = false;
	};

	void HoverTestButton(const TSharedPtr<SButton>& Button, const FVector2D& Center)
	{
		FPointerEvent MoveEvent(0, Center, Center, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		FSlateApplication::Get().ProcessMouseMoveEvent(MoveEvent, true);
		Button->OnMouseEnter(Button->GetTickSpaceGeometry(), MoveEvent);
	}

	FWS2TestClick ClickTestButtonAt(const TSharedPtr<SButton>& Button, const FVector2D& Center)
	{
		FWS2TestClick Result;
		TSharedPtr<SWindow> Window = FSlateApplication::Get().FindWidgetWindow(Button.ToSharedRef());
		TSharedPtr<FGenericWindow> PlatformWindow = Window.IsValid() ? Window->GetNativeWindow() : nullptr;
		TSet<FKey> Pressed;
		Pressed.Add(EKeys::LeftMouseButton);
		FPointerEvent DownEvent(0, Center, Center, Pressed, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		Result.bDown = FSlateApplication::Get().ProcessMouseButtonDownEvent(PlatformWindow, DownEvent);
		Result.bHoverAfterDown = Button->IsHovered();
		FPointerEvent UpEvent(0, Center, Center, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		Result.bUp = FSlateApplication::Get().ProcessMouseButtonUpEvent(UpEvent);
		return Result;
	}
}

void AWS2PlayerController::StartTitleMenuUiTest(const TMap<FName, TSharedPtr<SButton>>& InButtons)
{
	UiTestButtons = InButtons;
	UiTestOrder = {
		FName(TEXT("Solo")), FName(TEXT("Multiplayer")), FName(TEXT("Brandmauer")), FName(TEXT("Fusion")),
		FName(TEXT("Load")), FName(TEXT("Options")), FName(TEXT("HowToPlay")), FName(TEXT("Share")),
		FName(TEXT("Controls")), FName(TEXT("WhatsNew")), FName(TEXT("Credits")), FName(TEXT("Exit"))
	};
	UiTestIndex = 0;
	UiFocusStep = 0;
	if (GWS2UiTestLoadPending)
	{
		GWS2UiTestLoadPending = false;
		UiTestIndex = GWS2UiTestResumeIndex != INDEX_NONE ? GWS2UiTestResumeIndex : 0;
		GWS2UiTestResumeIndex = INDEX_NONE;
		UiFocusStep = -1;
		const FName ResumeName = UiTestOrder.IsValidIndex(UiTestIndex) ? UiTestOrder[UiTestIndex] : FName(TEXT("None"));
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST RESUME index=%d next=%s"), UiTestIndex, *ResumeName.ToString());
	}
	bUiTestRunning = true;
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST START buttons=%d order=%d"), UiTestButtons.Num(), UiTestOrder.Num());
	GetWorldTimerManager().SetTimer(UiTestTimer, this, &AWS2PlayerController::StepTitleMenuUiTest, 1.0f, false);
}

void AWS2PlayerController::StepTitleMenuUiTest()
{
	if (!bUiTestRunning) { return; }
	if (UiFocusStep >= 0)
	{
		StepTitleFocusUiTest();
		return;
	}
	if (UiTestIndex >= UiTestOrder.Num())
	{
		FinishTitleMenuUiTest();
		return;
	}
	const FName Name = UiTestOrder[UiTestIndex];
	TSharedPtr<SButton> Button = UiTestButtons.FindRef(Name);
	if (!Button.IsValid())
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST FAIL name=%s missing"), *Name.ToString());
		++UiTestIndex;
		GetWorldTimerManager().SetTimer(UiTestTimer, this, &AWS2PlayerController::StepTitleMenuUiTest, 0.2f, false);
		return;
	}
	const FGeometry Geometry = Button->GetTickSpaceGeometry();
	const FVector2D Position = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
	const FVector2D Size = Geometry.GetAbsoluteSize();
	const FVector2D Center = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.5, 0.5));
	FVector2D ViewSize(0.0, 0.0);
	if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->GetViewportSize(ViewSize); }
	const bool bInside = Position.X >= -1.0 && Position.Y >= -1.0
		&& Position.X + Size.X <= ViewSize.X + 1.0 && Position.Y + Size.Y <= ViewSize.Y + 1.0;
	bool bTextInside = false;
	if (TSharedPtr<STextBlock> Text = FindTitleButtonText(Button.ToSharedRef()))
	{
		const FGeometry TextGeometry = Text->GetTickSpaceGeometry();
		const FVector2D TextPosition = TextGeometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
		const FVector2D TextSize = TextGeometry.GetAbsoluteSize();
		bTextInside = TextPosition.X >= Position.X - 1.0 && TextPosition.Y >= Position.Y - 1.0
			&& TextPosition.X + TextSize.X <= Position.X + Size.X + 1.0
			&& TextPosition.Y + TextSize.Y <= Position.Y + Size.Y + 1.0;
	}
	const bool bEnabled = Button->IsEnabled();
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST BUTTON name=%s pos=%.1f,%.1f size=%.1f,%.1f inside=%d textInside=%d enabled=%d"),
		*Name.ToString(), Position.X, Position.Y, Size.X, Size.Y, bInside ? 1 : 0, bTextInside ? 1 : 0, bEnabled ? 1 : 0);
	if (!bEnabled)
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST SKIP name=%s disabled"), *Name.ToString());
		++UiTestIndex;
		GetWorldTimerManager().SetTimer(UiTestTimer, this, &AWS2PlayerController::StepTitleMenuUiTest, 0.2f, false);
		return;
	}
	HoverTestButton(Button, Center);
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST HOVER name=%s hovered=%d"), *Name.ToString(), Button->IsHovered() ? 1 : 0);
	FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("UiHover_%s"), *Name.ToString()), true, false);
	GetWorldTimerManager().SetTimer(UiTestTimer, FTimerDelegate::CreateWeakLambda(this, [this, Name, Button, Center]()
	{
		const FWS2TestClick Click = ClickTestButtonAt(Button, Center);
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST CLICK name=%s down=%d up=%d"), *Name.ToString(), Click.bDown ? 1 : 0, Click.bUp ? 1 : 0);
		++UiTestIndex;
		if (Name == FName(TEXT("Exit")))
		{
			bUiTestRunning = false;
			return;
		}
		if (Name == FName(TEXT("Load")) && GWS2UiTestLoadPending)
		{
			// The load starts a real level travel. The new controller resumes
			// this test after the restored run has started.
			bUiTestRunning = false;
			return;
		}
		GetWorldTimerManager().SetTimer(UiTestTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ShowTitleMenu();
			GetWorldTimerManager().SetTimer(UiTestTimer, this, &AWS2PlayerController::StepTitleMenuUiTest, 0.6f, false);
		}), 0.6f, false);
	}), 0.4f, false);
}

void AWS2PlayerController::StepTitleFocusUiTest()
{
	if (!bUiTestRunning || UiFocusStep < 0) { return; }
	static const FKey FocusKeys[] = { EKeys::Invalid, EKeys::Tab, EKeys::Tab, EKeys::Tab, EKeys::Down };
	if (UiFocusStep >= static_cast<int32>(UE_ARRAY_COUNT(FocusKeys)))
	{
		UiFocusStep = -1;
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST FOCUS DONE"));
		GetWorldTimerManager().SetTimer(UiTestTimer, this, &AWS2PlayerController::StepTitleMenuUiTest, 0.45f, false);
		return;
	}
	const int32 Step = UiFocusStep;
	if (Step == 0)
	{
		FVector2D ViewSize(0.0, 0.0);
		if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->GetViewportSize(ViewSize); }
		const FVector2D Away(ViewSize.X * 0.82, ViewSize.Y * 0.78);
		FPointerEvent AwayEvent(0, Away, Away, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		FSlateApplication::Get().ProcessMouseMoveEvent(AwayEvent, true);
		for (const TPair<FName, TSharedPtr<SButton>>& Pair : UiTestButtons)
		{
			if (Pair.Value.IsValid() && Pair.Value->IsHovered()) { Pair.Value->OnMouseLeave(AwayEvent); }
		}
	}
	else
	{
		const FKey Key = FocusKeys[Step];
		FKeyEvent DownEvent(Key, FModifierKeysState(), 0, false, 0, 0);
		FSlateApplication::Get().ProcessKeyDownEvent(DownEvent);
		FSlateApplication::Get().ProcessKeyUpEvent(DownEvent);
	}
	GetWorldTimerManager().SetTimer(UiTestTimer, FTimerDelegate::CreateWeakLambda(this, [this, Step]()
	{
		if (!bUiTestRunning) { return; }
		const TSharedPtr<SWidget> Focused = FSlateApplication::Get().GetKeyboardFocusedWidget();
		FString FocusName = TEXT("none");
		bool bOnTitleButton = false;
		for (const TPair<FName, TSharedPtr<SButton>>& Pair : UiTestButtons)
		{
			if (Pair.Value.IsValid() && Focused.Get() == Pair.Value.Get())
			{
				FocusName = Pair.Key.ToString();
				bOnTitleButton = true;
				break;
			}
		}
		const TCHAR* KeyName = Step == 0 ? TEXT("initial") : (FocusKeys[Step] == EKeys::Tab ? TEXT("Tab") : TEXT("Down"));
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST FOCUS step=%d key=%s name=%s button=%d focused=%d"),
			Step, KeyName, *FocusName, bOnTitleButton ? 1 : 0, Focused.IsValid() ? 1 : 0);
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("UiFocus_%d_%s"), Step, KeyName), true, false);
		UiFocusStep = Step + 1;
		GetWorldTimerManager().SetTimer(UiTestTimer, this, &AWS2PlayerController::StepTitleFocusUiTest, 0.45f, false);
	}), 0.25f, false);
}

void AWS2PlayerController::FinishTitleMenuUiTest()
{
	bUiTestRunning = false;
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DONE"));
}

namespace
{
	struct FWS2TestButton
	{
		TSharedPtr<SButton> Button;
		TArray<FString> Texts;
	};

	void CollectTestTexts(const TSharedRef<SWidget>& Widget, TArray<FString>& Out)
	{
		if (Widget->GetType() == FName(TEXT("STextBlock")))
		{
			const FString Text = StaticCastSharedRef<STextBlock>(Widget)->GetText().ToString().TrimStartAndEnd();
			if (!Text.IsEmpty())
			{
				Out.Add(Text);
			}
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				CollectTestTexts(Children->GetChildAt(Index), Out);
			}
		}
	}

	void CollectMenuButtons(const TSharedRef<SWidget>& Widget, TArray<FWS2TestButton>& Out)
	{
		if (!Widget->GetVisibility().IsVisible())
		{
			return;
		}
		const FName WidgetType = Widget->GetType();
		if (WidgetType == FName(TEXT("SButton")) || WidgetType == FName(TEXT("SWS2FocusButton")))
		{
			TSharedRef<SButton> Button = StaticCastSharedRef<SButton>(Widget);
			const FVector2D Size = Button->GetTickSpaceGeometry().GetAbsoluteSize();
			if (Size.X > 1.0 && Size.Y > 1.0)
			{
				FWS2TestButton Entry;
				Entry.Button = Button;
				CollectTestTexts(Widget, Entry.Texts);
				Out.Add(MoveTemp(Entry));
			}
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				CollectMenuButtons(Children->GetChildAt(Index), Out);
			}
		}
	}

	TSharedPtr<SButton> FindTestButton(const TSharedRef<SWidget>& Root, const FString& Label, bool bContains = false)
	{
		TArray<FWS2TestButton> Buttons;
		CollectMenuButtons(Root, Buttons);
		for (const FWS2TestButton& Entry : Buttons)
		{
			for (const FString& Text : Entry.Texts)
			{
				if (bContains ? Text.Contains(Label, ESearchCase::IgnoreCase) : Text.Equals(Label, ESearchCase::IgnoreCase))
				{
					return Entry.Button;
				}
			}
		}
		return nullptr;
	}

	FString TestButtonText(const TSharedPtr<SButton>& Button)
	{
		if (!Button.IsValid())
		{
			return FString();
		}
		TArray<FString> Texts;
		CollectTestTexts(Button.ToSharedRef(), Texts);
		return FString::Join(Texts, TEXT(" | "));
	}

	FString DescribeMenuButtons(const TSharedRef<SWidget>& Root)
	{
		TArray<FWS2TestButton> Buttons;
		CollectMenuButtons(Root, Buttons);
		TArray<FString> Labels;
		for (const FWS2TestButton& Entry : Buttons)
		{
			Labels.Add(FString::Printf(TEXT("%s[%s]"), *FString::Join(Entry.Texts, TEXT("/")),
				Entry.Button->IsEnabled() ? TEXT("on") : TEXT("off")));
		}
		return FString::Join(Labels, TEXT("; "));
	}

	TSharedPtr<SScrollBox> FindTestScrollBox(const TSharedRef<SWidget>& Widget)
	{
		if (Widget->GetType() == FName(TEXT("SScrollBox")))
		{
			return StaticCastSharedRef<SScrollBox>(Widget);
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				if (TSharedPtr<SScrollBox> Found = FindTestScrollBox(Children->GetChildAt(Index)))
				{
					return Found;
				}
			}
		}
		return nullptr;
	}

	bool CheckTestButton(const TSharedPtr<SButton>& Button, const TCHAR* Tag, const FString& Label)
	{
		if (!Button.IsValid())
		{
			UE_LOG(LogTemp, Display, TEXT("WS2 TEST BUTTON tag=%s label=%s missing=1"), Tag, *Label);
			return false;
		}
		const FGeometry Geometry = Button->GetTickSpaceGeometry();
		const FVector2D Size = Geometry.GetAbsoluteSize();
		const FVector2D Center = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.5, 0.5));
		FVector2D ViewSize(0.0, 0.0);
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->GetViewportSize(ViewSize);
		}
		const bool bInside = Center.X >= 0.0 && Center.Y >= 0.0 && Center.X <= ViewSize.X && Center.Y <= ViewSize.Y;
		const bool bEnabled = Button->IsEnabled();
		UE_LOG(LogTemp, Display, TEXT("WS2 TEST BUTTON tag=%s label=%s text=\"%s\" center=%.1f,%.1f size=%.1f,%.1f view=%.0f,%.0f inside=%d enabled=%d"),
			Tag, *Label, *TestButtonText(Button), Center.X, Center.Y, Size.X, Size.Y, ViewSize.X, ViewSize.Y,
			bInside ? 1 : 0, bEnabled ? 1 : 0);
		return bInside && bEnabled && Size.X >= 2.0 && Size.Y >= 2.0;
	}

	bool ClickTestButton(const TSharedPtr<SButton>& Button, const TCHAR* Tag, const FString& Label)
	{
		if (!CheckTestButton(Button, Tag, Label))
		{
			UE_LOG(LogTemp, Display, TEXT("WS2 TEST FAIL tag=%s label=%s reason=not_clickable"), Tag, *Label);
			return false;
		}
		const FVector2D Center = Button->GetTickSpaceGeometry().GetAbsolutePositionAtCoordinates(FVector2D(0.5, 0.5));
		HoverTestButton(Button, Center);
		const bool bHover = Button->IsHovered();
		const FWidgetPath HitPath = FSlateApplication::Get().LocateWindowUnderMouse(Center,
			FSlateApplication::Get().GetInteractiveTopLevelWindows(), false, 0);
		const bool bHitButton = HitPath.ContainsWidget(Button.Get());
		UE_LOG(LogTemp, Display, TEXT("WS2 TEST HIT tag=%s label=%s hitButton=%d pathValid=%d path=%s"),
			Tag, *Label, bHitButton ? 1 : 0, HitPath.IsValid() ? 1 : 0, *HitPath.ToString().Left(220));
		const FWS2TestClick Click = ClickTestButtonAt(Button, Center);
		UE_LOG(LogTemp, Display, TEXT("WS2 TEST CLICK tag=%s label=%s hover=%d hoverAfterDown=%d down=%d up=%d"),
			Tag, *Label, bHover ? 1 : 0, Click.bHoverAfterDown ? 1 : 0, Click.bDown ? 1 : 0, Click.bUp ? 1 : 0);
		return Click.bDown && Click.bUp;
	}
}

void AWS2PlayerController::TickMenuUiTest()
{
	static int32 Stage = 0;
	static double NextAt = 0.0;
	static double FirstSeenAt = 0.0;
	static int32 Fails = 0;
	static bool bSoloScrolled = false;
	static bool bMultiScrolled = false;
	static bool bBrandmauerLobbyScrolled = false;
	static TSharedPtr<SButton> ArenaButton;
	static FString ArenaBefore;
	const double Now = FPlatformTime::Seconds();
	if (Now < NextAt || Stage >= 100)
	{
		return;
	}
	if (FirstSeenAt == 0.0)
	{
		FirstSeenAt = Now;
	}
	auto Finish = [this](bool bPass)
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST RESULT pass=%d fails=%d"), bPass ? 1 : 0, Fails);
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST DONE"));
		Stage = 100;
		NextAt = 1e18;
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	};
	auto Fail = [this, &Finish](const TCHAR* Reason)
	{
		++Fails;
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST FAIL stage=%d reason=%s"), Stage, Reason);
		Finish(false);
	};
	if (Now - FirstSeenAt > (Stage == 0 ? 45.0 : 150.0))
	{
		Fail(TEXT("timeout"));
		return;
	}
	if (!MenuWidget.IsValid() || !bMenuVisible)
	{
		return;
	}
	const TSharedRef<SWidget> Root = MenuWidget.ToSharedRef();
	auto Check = [this, &Root](const TCHAR* Label) -> bool
	{
		return CheckTestButton(FindTestButton(Root, Label), TEXT("menu"), Label);
	};
	auto Click = [this, &Root](const TCHAR* Label) -> bool
	{
		return ClickTestButton(FindTestButton(Root, Label), TEXT("menu"), Label);
	};
	auto LogMenu = [this, &Root](const TCHAR* Phase)
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST PHASE %s buttons=%s"), Phase, *DescribeMenuButtons(Root));
	};
	const auto Require = [&Fail](std::initializer_list<bool> Results, const TCHAR* Reason) -> bool
	{
		for (const bool bResult : Results)
		{
			if (!bResult)
			{
				Fail(Reason);
				return false;
			}
		}
		return true;
	};
	const auto CheckOrFail = [&Check, &Fail](const TCHAR* Label, const TCHAR* Reason) -> bool
	{
		if (Check(Label))
		{
			return true;
		}
		Fail(Reason);
		return false;
	};
	const auto ClickOrFail = [&Click, &Fail](const TCHAR* Label, const TCHAR* Reason) -> bool
	{
		if (Click(Label))
		{
			return true;
		}
		Fail(Reason);
		return false;
	};
	const auto RequireClick = [&Require, &ClickOrFail](std::initializer_list<bool> Results, const TCHAR* CheckReason,
		const TCHAR* Label, const TCHAR* ClickReason) -> bool
	{
		return Require(Results, CheckReason) && ClickOrFail(Label, ClickReason);
	};
	const auto ScrollToEnd = [&Root, &LogMenu, &Check, &Require, &Fail, Now](bool& bScrolled, const TCHAR* Phase,
		const TCHAR* MissingReason, const TCHAR* ScrollReason)
	{
		LogMenu(Phase);
		if (!Require({Check(TEXT("Leonidas"))}, MissingReason))
		{
			return;
		}
		TSharedPtr<SScrollBox> Scroll = FindTestScrollBox(Root);
		if (!Scroll.IsValid())
		{
			Fail(ScrollReason);
			return;
		}
		Scroll->ScrollToEnd();
		bScrolled = true;
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST SCROLL menu=%s"), Phase);
		NextAt = Now + 0.8;
	};

	switch (Stage)
	{
	case 0:
	{
		TSharedPtr<SButton> Solo = FindTestButton(Root, TEXT("EINZELSPIELER"));
		if (!Solo.IsValid())
		{
			return;
		}
		LogMenu(TEXT("title"));
		if (!ClickTestButton(Solo, TEXT("menu"), TEXT("EINZELSPIELER")))
		{
			Fail(TEXT("click_solo"));
			return;
		}
		Stage = 1;
		NextAt = Now + 0.9;
		return;
	}
	case 1:
	{
		if (!bSoloScrolled)
		{
			ScrollToEnd(bSoloScrolled, TEXT("solo"), TEXT("solo_controls_missing"), TEXT("solo_scroll_missing"));
			return;
		}
		if (!Require({Check(TEXT("FIGUR BESTÄTIGEN")), Check(TEXT("ZUM TITELMENÜ"))}, TEXT("solo_controls_missing")))
		{
			return;
		}
		if (!ClickOrFail(TEXT("FIGUR BESTÄTIGEN"), TEXT("click_solo_confirm")))
		{
			return;
		}
		Stage = 2;
		NextAt = Now + 0.6;
		return;
	}
	case 2:
	{
		LogMenu(TEXT("solo_confirmed"));
		if (!RequireClick({Check(TEXT("FIGUR ÄNDERN")), Check(TEXT("EINZELSPIELER STARTEN")),
			Check(TEXT("EINZELSPIELER")), Check(TEXT("MEHRSPIELER · ONLINE / LAN"))},
			TEXT("solo_confirmed_controls_missing"), TEXT("MEHRSPIELER · ONLINE / LAN"), TEXT("click_solo_to_multi_mode")))
		{
			return;
		}
		Stage = 3;
		NextAt = Now + 0.5;
		return;
	}
	case 3:
	{
		LogMenu(TEXT("solo_mode_switch"));
		if (!RequireClick({Check(TEXT("ONLINE-PARTIE ERÖFFNEN")), Check(TEXT("VERBINDEN")), Check(TEXT("LAN SUCHEN"))},
			TEXT("solo_mode_switch_missing"), TEXT("EINZELSPIELER"), TEXT("click_back_to_solo_mode")))
		{
			return;
		}
		Stage = 4;
		NextAt = Now + 0.5;
		return;
	}
	case 4:
	{
		if (!Require({Check(TEXT("EINZELSPIELER STARTEN")), Check(TEXT("FIGUR ÄNDERN"))},
			TEXT("solo_start_missing_after_mode_switch")))
		{
			return;
		}
		TSharedPtr<SButton> Arena = FindTestButton(Root, TEXT("KURPARK"));
		if (!Arena.IsValid())
		{
			Fail(TEXT("arena_button_missing"));
			return;
		}
		ArenaButton = Arena;
		ArenaBefore = TestButtonText(Arena);
		if (!ClickTestButton(Arena, TEXT("menu"), TEXT("ARENA")))
		{
			Fail(TEXT("click_arena"));
			return;
		}
		Stage = 5;
		NextAt = Now + 0.6;
		return;
	}
	case 5:
	{
		TSharedPtr<SButton> Arena = ArenaButton;
		const FString ArenaAfter = TestButtonText(Arena);
		const bool bChanged = Arena.IsValid() && ArenaAfter != ArenaBefore;
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST ARENA before=\"%s\" after=\"%s\" changed=%d"),
			*ArenaBefore, *ArenaAfter, bChanged ? 1 : 0);
		if (!bChanged)
		{
			Fail(TEXT("arena_not_cycled"));
			return;
		}
		if (!ClickOrFail(TEXT("FIGUR ÄNDERN"), TEXT("click_solo_change_hero")))
		{
			return;
		}
		Stage = 6;
		NextAt = Now + 0.6;
		return;
	}
	case 6:
	{
		if (!CheckOrFail(TEXT("FIGUR BESTÄTIGEN"), TEXT("solo_confirm_missing_after_change"))
			|| !ClickOrFail(TEXT("ZUM TITELMENÜ"), TEXT("click_solo_back")))
		{
			return;
		}
		Stage = 7;
		NextAt = Now + 0.9;
		return;
	}
	case 7:
	{
		if (!Require({Check(TEXT("EINZELSPIELER")), Check(TEXT("MEHRSPIELER · ONLINE / LAN"))}, TEXT("title_missing_after_solo")))
		{
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST BACK solo title=1"));
		if (!ClickOrFail(TEXT("MEHRSPIELER · ONLINE / LAN"), TEXT("click_multiplayer")))
		{
			return;
		}
		Stage = 8;
		NextAt = Now + 0.9;
		return;
	}
	case 8:
	{
		if (!bMultiScrolled)
		{
			ScrollToEnd(bMultiScrolled, TEXT("multiplayer"), TEXT("multiplayer_controls_missing"), TEXT("multiplayer_scroll_missing"));
			return;
		}
		if (!Require({Check(TEXT("FIGUR BESTÄTIGEN")), Check(TEXT("ZUM TITELMENÜ"))}, TEXT("multiplayer_controls_missing")))
		{
			return;
		}
		if (!ClickOrFail(TEXT("FIGUR BESTÄTIGEN"), TEXT("click_multiplayer_confirm")))
		{
			return;
		}
		Stage = 9;
		NextAt = Now + 0.6;
		return;
	}
	case 9:
	{
		LogMenu(TEXT("multiplayer_confirmed"));
		if (!RequireClick({Check(TEXT("FIGUR ÄNDERN")), Check(TEXT("ONLINE-PARTIE ERÖFFNEN")),
			Check(TEXT("VERBINDEN")), Check(TEXT("LAN SUCHEN"))},
			TEXT("multiplayer_confirmed_controls_missing"), TEXT("LAN SUCHEN"), TEXT("click_lan_search")))
		{
			return;
		}
		Stage = 10;
		NextAt = Now + 0.6;
		return;
	}
	case 10:
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST DISCOVER clicked=1"));
		if (!ClickOrFail(TEXT("FIGUR ÄNDERN"), TEXT("click_multiplayer_change_hero")))
		{
			return;
		}
		Stage = 11;
		NextAt = Now + 0.6;
		return;
	}
	case 11:
	{
		if (!CheckOrFail(TEXT("FIGUR BESTÄTIGEN"), TEXT("multiplayer_confirm_missing_after_change"))
			|| !ClickOrFail(TEXT("ZUM TITELMENÜ"), TEXT("click_multiplayer_back")))
		{
			return;
		}
		Stage = 12;
		NextAt = Now + 0.9;
		return;
	}
	case 12:
	{
		if (!Require({Check(TEXT("EINZELSPIELER")), Check(TEXT("Brandmauer"))}, TEXT("title_missing_after_multiplayer")))
		{
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST BACK multiplayer title=1"));
		if (!ClickOrFail(TEXT("Brandmauer"), TEXT("click_brandmauer")))
		{
			return;
		}
		Stage = 13;
		NextAt = Now + 1.0;
		return;
	}
	case 13:
	{
		LogMenu(TEXT("brandmauer"));
		if (!RequireClick({Check(TEXT("FIGUR WÄHLEN")), Check(TEXT("WAHLCHRONIK UND EINSATZ")),
			Check(TEXT("HAUPTMENÜ"))}, TEXT("brandmauer_controls_missing"), TEXT("WAHLCHRONIK UND EINSATZ"), TEXT("click_brandmauer_about")))
		{
			return;
		}
		Stage = 14;
		NextAt = Now + 0.6;
		return;
	}
	case 14:
	{
		LogMenu(TEXT("brandmauer_about"));
		if (!CheckOrFail(TEXT("ZURÜCK ZUM TITEL"), TEXT("brandmauer_about_missing")))
		{
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST BRANDMAUER about=1"));
		if (!ClickOrFail(TEXT("ZURÜCK ZUM TITEL"), TEXT("click_brandmauer_about_back")))
		{
			return;
		}
		Stage = 15;
		NextAt = Now + 0.6;
		return;
	}
	case 15:
	{
		if (!CheckOrFail(TEXT("FIGUR WÄHLEN"), TEXT("brandmauer_title_missing_after_about"))
			|| !ClickOrFail(TEXT("FIGUR WÄHLEN"), TEXT("click_brandmauer_choose")))
		{
			return;
		}
		Stage = 16;
		NextAt = Now + 0.6;
		return;
	}
	case 16:
	{
		LogMenu(TEXT("brandmauer_roster"));
		if (!RequireClick({Check(TEXT("MIT DIESER FIGUR WEITER")), Check(TEXT("ZURÜCK ZUM TITEL"))},
			TEXT("brandmauer_roster_missing"), TEXT("ZURÜCK ZUM TITEL"), TEXT("click_brandmauer_roster_back")))
		{
			return;
		}
		Stage = 17;
		NextAt = Now + 0.6;
		return;
	}
	case 17:
	{
		if (!CheckOrFail(TEXT("FIGUR WÄHLEN"), TEXT("brandmauer_title_missing_after_roster"))
			|| !ClickOrFail(TEXT("FIGUR WÄHLEN"), TEXT("click_brandmauer_choose_again")))
		{
			return;
		}
		Stage = 18;
		NextAt = Now + 0.6;
		return;
	}
	case 18:
	{
		if (!CheckOrFail(TEXT("MIT DIESER FIGUR WEITER"), TEXT("brandmauer_roster_confirm_missing"))
			|| !ClickOrFail(TEXT("MIT DIESER FIGUR WEITER"), TEXT("click_brandmauer_deploy")))
		{
			return;
		}
		Stage = 19;
		NextAt = Now + 1.0;
		return;
	}
	case 19:
	{
		if (!bBrandmauerLobbyScrolled)
		{
			LogMenu(TEXT("brandmauer_lobby"));
			TSharedPtr<SScrollBox> Scroll = FindTestScrollBox(Root);
			if (!Scroll.IsValid())
			{
				Fail(TEXT("brandmauer_lobby_scroll_missing"));
				return;
			}
			Scroll->ScrollToEnd();
			bBrandmauerLobbyScrolled = true;
			UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST SCROLL menu=brandmauer_lobby"));
			NextAt = Now + 0.8;
			return;
		}
		if (!RequireClick({Check(TEXT("FIGUR BESTÄTIGEN")), Check(TEXT("ZUM TITELMENÜ"))},
			TEXT("brandmauer_lobby_missing"), TEXT("ZUM TITELMENÜ"), TEXT("click_brandmauer_lobby_back")))
		{
			return;
		}
		Stage = 20;
		NextAt = Now + 1.0;
		return;
	}
	case 20:
	{
		if (!Require({Check(TEXT("HAUPTMENÜ")), Check(TEXT("FIGUR WÄHLEN"))},
			TEXT("brandmauer_screen_missing_after_lobby")))
		{
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST BRANDMAUER back=1"));
		if (!ClickOrFail(TEXT("HAUPTMENÜ"), TEXT("click_brandmauer_main_menu")))
		{
			return;
		}
		Stage = 21;
		NextAt = Now + 1.0;
		return;
	}
	case 21:
	{
		if (!Require({Check(TEXT("EINZELSPIELER")), Check(TEXT("MEHRSPIELER · ONLINE / LAN")), Check(TEXT("Brandmauer"))},
			TEXT("title_missing_after_brandmauer")))
		{
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("WS2 MENUTEST BACK brandmauer title=1"));
		Finish(true);
		return;
	}
	default:
		Fail(TEXT("bad_stage"));
		return;
	}
}

void AWS2PlayerController::TickShopUiTest(const AWS2GameState* NetState)
{
	static int32 Stage = 0;
	static double NextAt = 0.0;
	static double FirstTickAt = 0.0;
	static int32 Choice = INDEX_NONE;
	static int32 Cost = 0;
	static int32 BeforeMaterials = 0;
	static int32 BeforeRevision = 0;
	static int32 RerollCost = 0;
	static int32 RerollBeforeMaterials = 0;
	static int32 RerollBeforeRevision = 0;
	static int32 ReserveIndex = INDEX_NONE;
	static bool bReserveAttempted = false;
	static bool bBuyOk = false;
	static bool bRerollOk = false;
	static bool bReserveOk = false;
	static bool bReadyOk = false;
	const double Now = FPlatformTime::Seconds();
	if (Now < NextAt || Stage >= 100)
	{
		return;
	}
	if (FirstTickAt == 0.0)
	{
		FirstTickAt = Now;
	}
	auto Finish = [this]()
	{
		const bool bPass = bBuyOk && bRerollOk && (!bReserveAttempted || bReserveOk) && bReadyOk;
		UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST RESULT pass=%d buy=%d reroll=%d reserve=%d reserveTested=%d ready=%d"),
			bPass ? 1 : 0, bBuyOk ? 1 : 0, bRerollOk ? 1 : 0, bReserveOk ? 1 : 0, bReserveAttempted ? 1 : 0, bReadyOk ? 1 : 0);
		UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST DONE"));
		Stage = 100;
		NextAt = 1e18;
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	};
	auto Fail = [this, &Finish](const TCHAR* Reason)
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST FAIL stage=%d reason=%s"), Stage, Reason);
		Finish();
	};
	if (Now - FirstTickAt > (Stage == 0 ? 45.0 : 60.0))
	{
		Fail(TEXT("timeout"));
		return;
	}

	switch (Stage)
	{
	case 0:
	{
		if (!NetState || !NetState->bRunStarted || bMenuVisible || !HudWidget.IsValid() || !HudState.IsValid())
		{
			return;
		}
		Stage = 1;
		NextAt = Now + 1.2;
		UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST WAIT run started wave=%d"), NetState->Wave);
		return;
	}
	case 1:
	{
		AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
		if (!GameMode || !IsValid(GetPawn()))
		{
			Fail(TEXT("no_game_mode"));
			return;
		}
		GameMode->AddMaterials(200);
		GameMode->OpenShop(false);
		UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST OPEN added=200 materials=%d wave=%d"),
			GameMode->GetState().Materials, GameMode->GetState().Wave);
		Stage = 2;
		NextAt = Now + 0.9;
		return;
	}
	case 2:
	{
		if (!HudState.IsValid() || !HudState->bShopOpen || !HudWidget.IsValid())
		{
			Fail(TEXT("shop_not_open"));
			return;
		}
		AWS2PlayerPawn* LocalPawn = Cast<AWS2PlayerPawn>(GetPawn());
		Choice = INDEX_NONE;
		for (int32 Index = 0; Index < HudState->ShopOffers.Num(); ++Index)
		{
			const FWS2ShopOffer& Offer = HudState->ShopOffers[Index];
			if (!Offer.bAvailable || Offer.Cost < 0 || Offer.Cost > HudState->Materials)
			{
				continue;
			}
			if (Offer.Kind == TEXT("weapon") && (!LocalPawn || !LocalPawn->CanBuyWeapon(Offer.Id, Offer.Tier)))
			{
				continue;
			}
			if (Offer.Kind != TEXT("weapon") && Offer.Kind != TEXT("item"))
			{
				continue;
			}
			TSharedPtr<SButton> Button = HudWidget->GetShopPurchaseButton(Index);
			if (!Button.IsValid() || !Button->IsEnabled())
			{
				continue;
			}
			Choice = Index;
			break;
		}
		if (Choice == INDEX_NONE)
		{
			Fail(TEXT("no_affordable_offer"));
			return;
		}
		const FWS2ShopOffer& Offer = HudState->ShopOffers[Choice];
		Cost = Offer.Cost;
		BeforeMaterials = HudState->Materials;
		BeforeRevision = HudState->ShopRevision;
		UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST CARD index=%d kind=%s id=%s label=%s cost=%d materials=%d revision=%d"),
			Choice, *Offer.Kind, *Offer.Id, *Offer.Label, Cost, BeforeMaterials, BeforeRevision);
		ClickTestButton(HudWidget->GetShopPurchaseButton(Choice), TEXT("shop-buy"), Offer.Label);
		Stage = 3;
		NextAt = Now + 0.7;
		return;
	}
	case 3:
	{
		if (!HudState.IsValid() || !HudWidget.IsValid())
		{
			Fail(TEXT("hud_missing_after_buy"));
			return;
		}
		const bool bOpen = HudState->bShopOpen;
		const bool bGone = HudState->ShopOffers.IsValidIndex(Choice) && !HudState->ShopOffers[Choice].bAvailable;
		const bool bPaid = HudState->Materials == BeforeMaterials - Cost;
		const bool bAdvanced = HudState->ShopRevision > BeforeRevision;
		bBuyOk = bOpen && bGone && bPaid && bAdvanced;
		UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST BUY pass=%d open=%d available=%d materials=%d/%d cost=%d revision=%d/%d"),
			bBuyOk ? 1 : 0, bOpen ? 1 : 0,
			HudState->ShopOffers.IsValidIndex(Choice) && HudState->ShopOffers[Choice].bAvailable ? 1 : 0,
			HudState->Materials, BeforeMaterials, Cost, HudState->ShopRevision, BeforeRevision);
		RerollCost = HudState->GetShopRerollCost();
		RerollBeforeMaterials = HudState->Materials;
		RerollBeforeRevision = HudState->ShopRevision;
		ClickTestButton(HudWidget->GetShopRerollButton(), TEXT("shop-reroll"), TEXT("Reroll"));
		Stage = 4;
		NextAt = Now + 0.7;
		return;
	}
	case 4:
	{
		if (!HudState.IsValid() || !HudWidget.IsValid())
		{
			Fail(TEXT("hud_missing_after_reroll"));
			return;
		}
		const bool bOpen = HudState->bShopOpen;
		const bool bPaid = HudState->Materials == RerollBeforeMaterials - RerollCost;
		const bool bNewRevision = HudState->ShopRevision != RerollBeforeRevision;
		bRerollOk = bOpen && bPaid && bNewRevision;
		UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST REROLL pass=%d open=%d materials=%d/%d cost=%d revision=%d/%d"),
			bRerollOk ? 1 : 0, bOpen ? 1 : 0, HudState->Materials, RerollBeforeMaterials, RerollCost,
			HudState->ShopRevision, RerollBeforeRevision);
		ReserveIndex = INDEX_NONE;
		for (int32 Index = 0; Index < HudState->ShopOffers.Num(); ++Index)
		{
			const FWS2ShopOffer& Offer = HudState->ShopOffers[Index];
			if (!Offer.bAvailable || (Offer.Kind != TEXT("item") && Offer.Kind != TEXT("weapon")))
			{
				continue;
			}
			TSharedPtr<SButton> Button = HudWidget->GetShopReservationButton(Index);
			if (Button.IsValid() && Button->IsEnabled() && Button->GetVisibility().IsVisible())
			{
				ReserveIndex = Index;
				break;
			}
		}
		if (ReserveIndex != INDEX_NONE)
		{
			const FWS2ShopOffer& Offer = HudState->ShopOffers[ReserveIndex];
			bReserveAttempted = true;
			UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST RESERVE CARD index=%d kind=%s id=%s reservedBefore=%d"),
				ReserveIndex, *Offer.Kind, *Offer.Id, Offer.bReserved ? 1 : 0);
			ClickTestButton(HudWidget->GetShopReservationButton(ReserveIndex), TEXT("shop-reserve"), Offer.Label);
		}
		else
		{
			UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST RESERVE skipped=1 reason=no_reservable_offer"));
		}
		Stage = 5;
		NextAt = Now + 0.6;
		return;
	}
	case 5:
	{
		if (!HudState.IsValid())
		{
			Fail(TEXT("hud_missing_after_reserve"));
			return;
		}
		if (bReserveAttempted)
		{
			const bool bReserved = HudState->ShopOffers.IsValidIndex(ReserveIndex) && HudState->ShopOffers[ReserveIndex].bReserved;
			bReserveOk = bReserved;
			UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST RESERVE pass=%d index=%d reserved=%d"),
				bReserveOk ? 1 : 0, ReserveIndex, bReserved ? 1 : 0);
		}
		ClickTestButton(HudWidget->GetShopReadyButton(), TEXT("shop-ready"), TEXT("Fertig"));
		Stage = 6;
		NextAt = Now + 0.8;
		return;
	}
	case 6:
	{
		const bool bNetOpen = NetState && NetState->bShopOpen;
		const bool bHudOpen = HudState.IsValid() && HudState->bShopOpen;
		bReadyOk = !bNetOpen && !bHudOpen;
		UE_LOG(LogTemp, Display, TEXT("WS2 SHOPTEST READY pass=%d netOpen=%d hudOpen=%d"),
			bReadyOk ? 1 : 0, bNetOpen ? 1 : 0, bHudOpen ? 1 : 0);
		Finish();
		return;
	}
	default:
		Fail(TEXT("bad_stage"));
		return;
	}
}
#endif

FString AWS2PlayerController::RunningVersion() const
{
	if (!CachedRunningVersion.IsEmpty())
	{
		return CachedRunningVersion;
	}
	FString Version;
	if (GConfig)
	{
		GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GGameIni);
	}
	CachedRunningVersion = Version;
	return CachedRunningVersion;
}

const WS2Update::FRelease* AWS2PlayerController::FindAvailableUpdate() const
{
	const UWS2UpdateService* Updates = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWS2UpdateService>() : nullptr;
	return Updates && Updates->IsUpdateAvailable() ? &Updates->GetAvailableRelease() : nullptr;
}

EVisibility AWS2PlayerController::UpdateBannerVisibility() const
{
	const WS2Update::FRelease* Release = FindAvailableUpdate();
	if (!Release)
	{
		return EVisibility::Collapsed;
	}
	if (!CachedVisibilityTag.Equals(Release->Tag) || !CachedVisibilityDismissed.Equals(DismissedUpdateTag))
	{
		CachedVisibilityTag = Release->Tag;
		CachedVisibilityDismissed = DismissedUpdateTag;
		bCachedNoticeDue = WS2Update::ShouldShowNotice(RunningVersion(), Release->Tag, DismissedUpdateTag);
	}
	return bCachedNoticeDue ? EVisibility::Visible : EVisibility::Collapsed;
}

FText AWS2PlayerController::UpdateBannerLabel() const
{
	const WS2Update::FRelease* Release = FindAvailableUpdate();
	if (!Release)
	{
		return FText::GetEmpty();
	}
	if (const UWS2UpdateService* Update = GetGameInstance()->GetSubsystem<UWS2UpdateService>())
	{
		const FText DownloadLabel = Update->GetDownloadLabel();
		if (!DownloadLabel.IsEmpty())
		{
			return DownloadLabel;
		}
	}
	const FString Tag = WS2Update::DisplayVersion(Release->Tag);
	if (!CachedUpdateLabelTag.Equals(Tag))
	{
		CachedUpdateLabelTag = Tag;
		CachedUpdateLabel = FText::FromString(FString::Printf(TEXT("Version %s ist verfügbar"), *Tag));
	}
	return CachedUpdateLabel;
}

#if !UE_BUILD_SHIPPING
void AWS2PlayerController::ScheduleUpdateSeams()
{
	float DismissAt = 0.f;
	float OpenAt = 0.f;
	float RecheckAt = 0.f;
	FParse::Value(FCommandLine::Get(), TEXT("ws2dismissat="), DismissAt);
	FParse::Value(FCommandLine::Get(), TEXT("ws2openat="), OpenAt);
	FParse::Value(FCommandLine::Get(), TEXT("ws2recheckat="), RecheckAt);
	if (DismissAt <= 0.f && OpenAt <= 0.f && RecheckAt <= 0.f)
	{
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE seams dismissAt=%.1f openAt=%.1f recheckAt=%.1f"), DismissAt, OpenAt, RecheckAt);
	auto Schedule = [this](float At, FTimerDelegate Delegate)
	{
		if (At > 0.f)
		{
			FTimerHandle Handle;
			GetWorldTimerManager().SetTimer(Handle, Delegate, At, false);
		}
	};
	Schedule(DismissAt, FTimerDelegate::CreateUObject(this, &AWS2PlayerController::DismissUpdate));
	Schedule(OpenAt, FTimerDelegate::CreateUObject(this, &AWS2PlayerController::OpenUpdateRelease));
	Schedule(RecheckAt, FTimerDelegate::CreateWeakLambda(this, [this]() { WS2CheckForUpdates(); }));
}
#endif

void AWS2PlayerController::OpenUpdateRelease()
{
	const WS2Update::FRelease* Release = FindAvailableUpdate();
	if (!Release)
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE open ignored reason=no-release"));
		return;
	}
	if (UWS2UpdateService* Update = GetGameInstance()->GetSubsystem<UWS2UpdateService>())
	{
		if (Update->HandleDownloadAction())
		{
			return;
		}
	}
	if (Release->Url.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE open ignored reason=no-url tag=%s"), *Release->Tag);
		return;
	}
	TraceNet(FString::Printf(TEXT("UPDATE open tag=%s"), *Release->Tag));
	UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE open tag=%s url=%s"), *Release->Tag, *Release->Url);
	FString LaunchError;
	FPlatformProcess::LaunchURL(*Release->Url, nullptr, &LaunchError);
	if (!LaunchError.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("WS2 UPDATE open failed url=%s error=%s"), *Release->Url, *LaunchError);
		TraceNet(FString::Printf(TEXT("UPDATE open failed error=%s"), *LaunchError));
	}
	else
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE open handed off url=%s"), *Release->Url);
	}
}

void AWS2PlayerController::DismissUpdate()
{
	const WS2Update::FRelease* Release = FindAvailableUpdate();
	if (!Release)
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE dismiss ignored reason=no-release"));
		return;
	}
	DismissedUpdateTag = WS2Update::DisplayVersion(Release->Tag);
	UE_LOG(LogTemp, Display, TEXT("WS2 UPDATE dismiss tag=%s"), *DismissedUpdateTag);
	if (GConfig)
	{
		GConfig->SetString(TEXT("WS2.Update"), TEXT("DismissedTag"), *DismissedUpdateTag, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	TraceNet(FString::Printf(TEXT("UPDATE dismiss tag=%s"), *DismissedUpdateTag));
}

void AWS2PlayerController::WS2CheckForUpdates()
{
	if (UWS2UpdateService* Updates = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWS2UpdateService>() : nullptr)
	{
		TraceNet(TEXT("UPDATE manual check"));
		Updates->EnsureStarted(RunningVersion());
		Updates->CheckNow(true);
	}
}

void AWS2PlayerController::WS2OpenUpdatePage()
{
	OpenUpdateRelease();
}

void AWS2PlayerController::ShowControlsMenu()
{
	const WS2TitleMenu::FScreen Controls = WS2TitleMenu::MakeControls(
		MenuAction(this, &AWS2PlayerController::ShowTitleMenu, WS2MenuAudio::ECue::Back));
	PresentMenu(Controls.Widget, Controls.InitialFocus);
	TraceNet(TEXT("STARTUP controls"));
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DEST controls"));
}

void AWS2PlayerController::ShowCreditsMenu()
{
	const WS2TitleMenu::FScreen Credits = WS2TitleMenu::MakeCredits(
		MenuAction(this, &AWS2PlayerController::ShowTitleMenu, WS2MenuAudio::ECue::Back));
	PresentMenu(Credits.Widget, Credits.InitialFocus);
	TraceNet(TEXT("STARTUP credits"));
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DEST credits"));
}

TSharedRef<SWidget> AWS2PlayerController::BuildReadabilityOptionsBody(bool bTouch)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[
			MakeSettingControl(GetWorld(), TAttribute<FText>::CreateLambda([]
			{
				if (WS2InterfaceStyle::LowVisionEnabled())
				{
					return FText::FromString(FString::Printf(TEXT("Schriftgröße  ·  %d %% (ohne Sehhilfe: %d %%)"),
						WS2InterfaceStyle::TextPercent(), WS2InterfaceStyle::PreferredTextPercent()));
				}
				return FText::FromString(FString::Printf(TEXT("Schriftgröße  ·  %d %%"), WS2InterfaceStyle::TextPercent()));
			}), FSimpleDelegate::CreateLambda([]
			{
				const int32 Current = WS2InterfaceStyle::PreferredTextPercent();
				WS2InterfaceStyle::SetTextPercent(Current < 100 ? 100 : Current < 115 ? 115 : Current < 135 ? 135 : 90);
			}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeSettingControl(GetWorld(), TAttribute<FText>::CreateLambda([]
			{
				return FText::FromString(FString::Printf(TEXT("HUD-Größe  ·  %d %%"), WS2InterfaceStyle::InterfaceScalePercent()));
			}), FSimpleDelegate::CreateWeakLambda(this, [this]
			{
				const int32 Current = WS2InterfaceStyle::InterfaceScalePercent();
				const int32 Next = Current < 85 ? 90 : Current < 95 ? 100 : Current < 105 ? 110
					: Current < 118 ? 125 : Current < 135 ? 140 : 80;
				WS2InterfaceStyle::SetInterfaceScalePercent(Next);
				if (HudWidget.IsValid() && GEngine && GEngine->GameViewport)
				{
					GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
					HudWidget.Reset();
					bHudCreated = false;
				}
				ShowOptionsMenu();
			}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeSettingControl(GetWorld(), TAttribute<FText>::CreateLambda([]
			{
				return FText::FromString(FString::Printf(TEXT("HUD-Profil  ·  %s"), WS2InterfaceStyle::HudProfileLabel()));
			}), FSimpleDelegate::CreateWeakLambda(this, [this]
			{
				WS2InterfaceStyle::CycleHudProfile();
				if (HudWidget.IsValid() && GEngine && GEngine->GameViewport)
				{
					GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
					HudWidget.Reset();
					bHudCreated = false;
				}
				ShowOptionsMenu();
			}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeSettingControl(GetWorld(), TAttribute<FText>::CreateLambda([]
			{
				return FText::FromString(WS2InterfaceStyle::OnboardingHidden()
					? TEXT("EINSTEIGER-TIPPS  ·  AUS") : TEXT("EINSTEIGER-TIPPS  ·  AN"));
			}), FSimpleDelegate::CreateWeakLambda(this, [this]
			{
				WS2InterfaceStyle::SetOnboardingHidden(!WS2InterfaceStyle::OnboardingHidden());
				if (HudWidget.IsValid() && GEngine && GEngine->GameViewport)
				{
					GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
					HudWidget.Reset();
					bHudCreated = false;
				}
				ShowOptionsMenu();
			}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeSettingControl(GetWorld(), TAttribute<FText>::CreateLambda([]
			{
				return FText::FromString(FString::Printf(TEXT("Farbkorrektur  ·  %s"), ColorVisionLabel(WS2Settings::ColorVision())));
			}), FSimpleDelegate::CreateLambda([]
			{
				constexpr int32 ColorVisionModeCount = static_cast<int32>(EColorVisionDeficiency::Tritanope) + 1;
				WS2Settings::SetColorVision(static_cast<EColorVisionDeficiency>(
					(static_cast<int32>(WS2Settings::ColorVision()) + 1) % ColorVisionModeCount));
			}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeSettingControl(GetWorld(), TAttribute<FText>::CreateLambda([]
			{
				return FText::FromString(WS2InterfaceStyle::ReduceFlashEnabled()
					? TEXT("Weniger Blitzen  ·  AN") : TEXT("Weniger Blitzen  ·  AUS"));
			}), FSimpleDelegate::CreateLambda([]
			{
				WS2InterfaceStyle::SetReduceFlashEnabled(!WS2InterfaceStyle::ReduceFlashEnabled());
			}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeSettingControl(GetWorld(), TAttribute<FText>::CreateLambda([]
			{
				return FText::FromString(WS2InterfaceStyle::EnemyDangerMarkersEnabled()
					? TEXT("Angriffswarnung für normale Gegner  ·  AN")
					: TEXT("Angriffswarnung für normale Gegner  ·  AUS"));
			}), FSimpleDelegate::CreateLambda([]
			{
				WS2InterfaceStyle::SetEnemyDangerMarkersEnabled(!WS2InterfaceStyle::EnemyDangerMarkersEnabled());
			}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeSettingControl(GetWorld(), TAttribute<FText>::CreateLambda([]
			{
				return FText::FromString(WS2InterfaceStyle::ScreenShakeOffEnabled()
					? TEXT("Bildschirm-Erschütterung aus  ·  AN")
					: TEXT("Bildschirm-Erschütterung aus  ·  AUS"));
			}), FSimpleDelegate::CreateLambda([]
			{
				WS2InterfaceStyle::SetScreenShakeOffEnabled(!WS2InterfaceStyle::ScreenShakeOffEnabled());
			}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Weniger Blitzen dämpft Vollbild-Blitze bei Treffern und der Laden-Schelle. BILDSCHIRM-ERSCHÜTTERUNG AUS unterdrückt Kamera-Impulse (Wackeln und Schub durch Waffen, Treffer, Explosionen und Boss-Aktionen) vollständig und unabhängig von KAMERAEFFEKTE; Blitze, Klänge, Schaden und Warnungen bleiben unverändert. KAMERAEFFEKTE REDUZIERT oder AUS unter BILD UND BEWEGUNG dämpft oder entfernt zusätzlich die Bewegung von Todeseffekten und Titelanimation. Statusanzeigen am Bodenring haben feste Formen: Gift drei Punkte, Brand Dreieck, Verlangsamung Quadrat, Markierung Kreuz, Betäubung zwei Balken. Das HUD-Profil VOLL zeigt alle Hinweise, KOMPAKT blendet Tipps, FPS-Zeile und die Wellenvorschau während der Welle aus, MINIMAL zusätzlich die Build-Leiste. Spezialgegner tragen ein eigenes Bodensymbol: Schütze vier Striche, Spucker drei Balken, Mörser vier Ecken, Heiler vier Rauten, Beschwörer sechs Punkte. ANGRIFFSWARNUNG FÜR NORMALE GEGNER zeigt bei Aktivierung zusätzlich Bodenmarkierungen für Angriffe normaler Gegner und spielt deren Warntöne lauter ab; aus bleibt die aufgeräumte Standardansicht.")))
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 16.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Text)
			.AutoWrapText(true)
		];
}

void AWS2PlayerController::ShowOptionsMenu()
{
	const bool bTouch = UseMobileTouchLayout();
	const bool bFromRun = PauseWidget.IsValid();
	const TSharedRef<SWidget> LowVisionBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSettingControl(GetWorld(), TAttribute<FText>::CreateLambda([]
			{
				return FText::FromString(WS2InterfaceStyle::LowVisionEnabled()
					? TEXT("SEHHILFE-MODUS  ·  AN") : TEXT("SEHHILFE-MODUS  ·  AUS"));
			}), FSimpleDelegate::CreateWeakLambda(this, [this]
			{
				WS2InterfaceStyle::SetLowVisionEnabled(!WS2InterfaceStyle::LowVisionEnabled());
				RebuildMobileTouchControls();
				if (HudWidget.IsValid() && GEngine && GEngine->GameViewport)
				{
					GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
					HudWidget.Reset();
					bHudCreated = false;
				}
				ShowOptionsMenu();
			}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeSettingControl(GetWorld(), TAttribute<FText>::CreateLambda([]()
			{
				if (WS2InterfaceStyle::LowVisionEnabled())
				{
					return FText::FromString(TEXT("KONTRAST  ·  HOCH (SEHHILFE-MODUS)"));
				}
				return FText::FromString(WS2InterfaceStyle::HighContrastEnabled()
					? TEXT("KONTRAST  ·  HOCH") : TEXT("KONTRAST  ·  STANDARD"));
			}), FSimpleDelegate::CreateWeakLambda(this, [this]()
			{
				WS2InterfaceStyle::SetHighContrastEnabled(!WS2InterfaceStyle::HighContrastEnabled());
				if (HudWidget.IsValid() && GEngine && GEngine->GameViewport)
				{
					GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
					HudWidget.Reset();
					bHudCreated = false;
				}
				ShowOptionsMenu();
			}), bTouch, TAttribute<bool>::CreateLambda([]() { return !WS2InterfaceStyle::LowVisionEnabled(); }))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Für stark eingeschränktes Sehen: größere Schrift mit Konturen, kontrastreiche Schaltflächen und größere Touch-Tasten. Ausschalten stellt deine persönlichen Größen wieder her. Hoher Kontrast verstärkt zusätzlich Rahmen, Karten und Textkonturen; der Sehhilfe-Modus aktiviert ihn automatisch.")))
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 16.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Text)
			.AutoWrapText(true)
		];
	const TSharedRef<SWidget> AudioBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ MakeVolumeRow(GetWorld(), TEXT("Gesamt"), WS2Settings::EVolume::Master, bTouch) ]
		+ SVerticalBox::Slot().AutoHeight()[ MakeVolumeRow(GetWorld(), TEXT("Musik"), WS2Settings::EVolume::Music, bTouch) ]
		+ SVerticalBox::Slot().AutoHeight()[ MakeVolumeRow(GetWorld(), TEXT("Effekte"), WS2Settings::EVolume::Effects, bTouch) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[ MakeMusicToggle(GetWorld(), bTouch) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Die drei Regler stellen Gesamt-, Musik- und Effektlautstärke in 5-%-Schritten ein und speichern sofort. Der Musik-Regler spielt zur Kontrolle einen kurzen Ton mit Musiklautstärke; Effekte und Gesamt nutzen den Auswahlton. MUSIK AN/AUS schaltet nur die Musik, nicht die Effekte.")))
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 16.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Muted)
			.AutoWrapText(true)
		];
	const TSharedRef<SWidget> ReadBody = BuildReadabilityOptionsBody(bTouch);

	const TSharedRef<SVerticalBox> MotionBody = SNew(SVerticalBox);
	MotionBody->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		SNew(SBox)
		.Padding(bTouch ? FMargin(22.f, 12.f) : FMargin(12.f, 6.f))
		[
			SNew(SWS2LiveReadout).FontSize(bTouch ? 24.f : 16.f)
		]
	];
	MotionBody->AddSlot().AutoHeight()[ MakeImpactMotionControl(GetWorld(), bTouch) ];
#if PLATFORM_WINDOWS
	MotionBody->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ MakeDisplayModeControl(GetWorld(), bTouch) ];
	MotionBody->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ MakeVSyncControl(GetWorld(), bTouch) ];
	MotionBody->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ MakeFrameLimitControl(GetWorld(), bTouch) ];
#endif
	// Quality, render scale and the optional pixel filter are available on
	// every platform; the engine clamps levels the device cannot hold.
	MotionBody->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ MakeQualityControl(GetWorld(), bTouch) ];
	MotionBody->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ MakeResolutionScaleControl(GetWorld(), bTouch) ];
	MotionBody->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ MakePixelFilterControl(GetWorld(), bTouch) ];
	MotionBody->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ MakeEffectDensityControl(GetWorld(), bTouch) ];
	MotionBody->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ MakeAutoQualityControl(GetWorld(), bTouch) ];
	MotionBody->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("Auto-Qualität hält ein Ziel von 60 FPS: Bei dauerhaft langsameren Bildern senkt sie Qualität und Effektdichte stufenweise (bis NIEDRIG/MINIMAL), bei viel Reserve hebt sie wieder an. Aus schaltet die Automatik; Qualität und Effektdichte bleiben dann fest.")))
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 16.f, false); })
		.ColorAndOpacity(WS2InterfaceStyle::Text)
		.AutoWrapText(true)
	];
	const auto BuildDiagnosticsSnapshot = [this]()
	{
		FWS2DiagnosticsSnapshot Snapshot;
		const float Delta = FMath::Max(0.0005f, static_cast<float>(FApp::GetDeltaTime()));
		Snapshot.Fps = FMath::Clamp(1.f / Delta, 0.f, 999.f);
		Snapshot.FrameMs = Delta * 1000.f;
		Snapshot.QualityLabel = WS2VideoOptions::QualityLabel(AutoQualityController.Tier());
		Snapshot.bAutoQuality = WS2AutoQuality::Enabled();
		Snapshot.Device = WS2Diagnostics::DeviceSummary();
		Snapshot.SessionStartUtc = WS2Diagnostics::SessionStartText();
		Snapshot.LastCrashUtc = WS2Diagnostics::LastCrashText();
		return Snapshot;
	};
	const TSharedRef<FText> DiagnosticsFeedback = MakeShared<FText>();
	const TSharedRef<SWidget> DiagnosticsBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Text_Lambda([BuildDiagnosticsSnapshot]
			{
				return FText::FromString(WS2Diagnostics::Format(BuildDiagnosticsSnapshot()));
			})
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 15.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Text)
			.AutoWrapText(true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeSettingControl(GetWorld(), FText::FromString(TEXT("Diagnose exportieren")),
				FSimpleDelegate::CreateWeakLambda(this, [this, BuildDiagnosticsSnapshot, DiagnosticsFeedback]
				{
					FWS2DiagnosticsExportRequest Request;
					Request.Snapshot = BuildDiagnosticsSnapshot();
					if (const AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
					{
						Request.CurrentRun = FString::Printf(TEXT("Modus=%s · Seed=%d · Welle=%d"),
							*WS2RunModes::ModeLabel(GameMode->GetRunMode()), GameMode->GetRunSeed(), GameMode->GetState().Wave);
						if (const UWS2SaveGame* LoadedProfile = GameMode->GetProfile())
						{
							Request.Profile = FWS2ProfileSnapshot::FromSaveGame(*LoadedProfile);
							Request.bHasProfile = true;
						}
					}
					if (!Request.bHasProfile && UGameplayStatics::DoesSaveGameExist(TEXT("WS2Profile"), 0))
					{
						if (const UWS2SaveGame* StoredProfile = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("WS2Profile"), 0)))
						{
							Request.Profile = FWS2ProfileSnapshot::FromSaveGame(*StoredProfile);
							Request.bHasProfile = true;
						}
					}
					Request.UtcNow = FDateTime::UtcNow();
					FString Path;
					FString Message;
					WS2Diagnostics::ExportPackageFile(Request, FString(), Path, Message);
					*DiagnosticsFeedback = FText::FromString(Message);
				}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
		[
			SNew(STextBlock).Text_Lambda([DiagnosticsFeedback] { return *DiagnosticsFeedback; })
			.Visibility_Lambda([DiagnosticsFeedback] { return DiagnosticsFeedback->IsEmpty()
				? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 15.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Accent)
			.AutoWrapText(true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Erstellt eine Textdatei mit System- und Sitzungsdaten (Version, Plattform, Sitzungsmarker, letzter Absturz), Profil/Fortschritt und den letzten Logzeilen unter Gespeichert/WS2/Diagnosebericht_JJJJMMTT-HHMMSS.txt. Der vollständige Pfad erscheint nach dem Export oben.")))
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 21.f : 14.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Muted)
			.AutoWrapText(true)
		];
	const TSharedRef<FText> ProfileFeedback = MakeShared<FText>();
	const TSharedRef<SWidget> ProfileBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSettingControl(GetWorld(), FText::FromString(TEXT("Sicherung jetzt erstellen")),
				FSimpleDelegate::CreateWeakLambda(this, [this, ProfileFeedback]
				{
					AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
					FString Message;
					if (GameMode) GameMode->CreateProfileBackupNow(Message);
					else Message = TEXT("Sicherung nur auf dem Gastgeber verfügbar.");
					*ProfileFeedback = FText::FromString(Message);
				}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeSettingControl(GetWorld(), FText::FromString(TEXT("Spielstand exportieren")),
				FSimpleDelegate::CreateWeakLambda(this, [this, ProfileFeedback]
				{
					FString Message;
					if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
					{
						GameMode->ExportProfileBackup(Message);
					}
					else
					{
						WS2ProfileBackup::ExportStoredProfile(Message);
					}
					*ProfileFeedback = FText::FromString(Message);
				}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeSettingControl(GetWorld(), FText::FromString(TEXT("Spielstand importieren")),
				FSimpleDelegate::CreateWeakLambda(this, [this, ProfileFeedback]
				{
					FString Message;
					if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
					{
						GameMode->ImportProfileBackup(Message);
					}
					else
					{
						WS2ProfileBackup::ImportStoredProfile(Message);
					}
					*ProfileFeedback = FText::FromString(Message);
				}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			SNew(STextBlock).Text_Lambda([ProfileFeedback] { return *ProfileFeedback; })
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 15.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Muted)
			.AutoWrapText(true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Automatische Sicherungen entstehen nach jeder Runde (die letzten fünf bleiben erhalten). Der Export legt eine Datei unter Gespeichert/WS2/ProfileExport.ws2save an; Import liest genau diese Datei und legt vorher eine Sicherung an.")))
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 14.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Muted)
			.AutoWrapText(true)
		];
	const TSharedRef<FText> ThreatStatus = MakeShared<FText>();
	{
		int32 InitialMedals = 0;
		int32 InitialUnlocked = 0;
		const FString MasteryLine = StoredMasterySummary(InitialMedals, InitialUnlocked);
		*ThreatStatus = FText::FromString(DescribeThreatProgress(
			FMath::Min(SelectedThreatTier(), InitialUnlocked), InitialUnlocked, MasteryLine, InitialMedals));
	}
	const TSharedRef<SWidget> ThreatBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSettingControl(GetWorld(), FText::FromString(TEXT("Bedrohungsstufe wechseln")),
				FSimpleDelegate::CreateWeakLambda(this, [ThreatStatus]
				{
					int32 Medals = 0;
					int32 Unlocked = 0;
					const FString MasteryLine = StoredMasterySummary(Medals, Unlocked);
					int32 Next = FMath::Min(SelectedThreatTier(), Unlocked) + 1;
					if (Next > Unlocked) Next = 0;
					SetSelectedThreatTier(Next);
					*ThreatStatus = FText::FromString(DescribeThreatProgress(Next, Unlocked, MasteryLine, Medals));
				}), bTouch)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			SNew(STextBlock).Text_Lambda([ThreatStatus] { return *ThreatStatus; })
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 14.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Muted)
			.AutoWrapText(true)
		];
	const TSharedRef<SWidget> RelayBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Text_Lambda([WeakPC = TWeakObjectPtr<AWS2PlayerController>(this)]()
			{
				const AWS2PlayerController* PC = WeakPC.Get();
				const WS2NetRelay::FRelaySettings Settings = ResolveConfiguredRelay();
				const UWS2RelaySubsystem* Relay = PC ? PC->GetRelaySubsystem() : nullptr;
				return FText::FromString(Relay
					? Relay->GetStatusText(Settings.bValid, Settings.ConnectionServer, Settings.PublicServer, Settings.bStandard)
					: (Settings.bStandard
						? WS2NetRelay::FormatStandardStatusLine(Settings.PublicServer, TEXT("Standard-Relay voreingestellt · LAN/eigener Relay als Rückfall"))
						: WS2NetRelay::FormatStatusLine(Settings.bValid ? Settings.PublicServer : FString(), FString())));
			})
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 15.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Text)
			.AutoWrapText(true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Internet-Partien laufen ohne Einrichtung über den voreingestellten Standard-Relay (UDP-Relay Tools/ws2_relay_server.py, Protokoll WS2REG/WS2JOIN): Host startet INTERNET-PARTIE ÜBER RELAY, Gast tritt mit dem 6-stelligen Code oder Link bei VERBINDEN bei. Eigener Relay als Rückfall: RELAY-SERVER (Verbindung des Hosts, z.B. 127.0.0.1:7780 oder relay.example.org:7780) und RELAY ÖFFENTLICH (Adresse für den Link, z.B. 203.0.113.5:26950; leer = RELAY-SERVER) eintragen; STANDARD-RELAY VERWENDEN leert beide Felder. Startparameter: -ws2relay=host:port, -ws2relaypublic=host:port; Betreiber können den Standard-Endpunkt mit -ws2standardrelay=host:port überschreiben. LAN, direkte IP und Offline bleiben unverändert nutzbar.")))
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 20.f : 13.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Muted)
			.AutoWrapText(true)
		];
	const TSharedRef<SWidget> CollectionBody = [bTouch]()
	{
		TArray<FString> DiscoveredFusions;
		if (const UWS2SaveGame* StoredProfile = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("WS2Profile"), 0)))
		{
			DiscoveredFusions = StoredProfile->DiscoveredFusions;
		}
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		Db.EnsureLoaded();
		const TArray<WS2WeaponFusion::FRecipe>& Recipes = WS2WeaponFusion::Recipes();
		const int32 DiscoveredCount = WS2WeaponFusion::CountDiscoveredRecipes(DiscoveredFusions);
		TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);
		Body->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("SAMMLUNG · %d von %d entdeckt"), DiscoveredCount, Recipes.Num())))
			.Justification(ETextJustify::Center)
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 28.f : 18.f); })
			.ColorAndOpacity(WS2InterfaceStyle::Accent)
			.AutoWrapText(true)
		];
		const auto WeaponName = [&Db](const FString& Id)
		{
			const WS2::FWeaponDef* Def = Db.FindWeapon(Id);
			return Def ? Def->Name : Id;
		};
		const TArray<WS2WeaponFusion::FSlot> NoSlots;
		for (const WS2WeaponFusion::FRecipe& Recipe : Recipes)
		{
			const bool bDiscovered = WS2WeaponFusion::IsRecipeDiscovered(Recipe.Id, DiscoveredFusions);
			FString Formula = WeaponName(Recipe.Base);
			for (const FString& Required : Recipe.Requires)
			{
				Formula += TEXT(" + ") + WeaponName(Required);
			}
			const FString Gains = WS2WeaponFusion::PreviewRecipeGains(Recipe, NoSlots);
			FString Headline = FString::Printf(TEXT("%s  ·  %s"), *Recipe.Name, bDiscovered ? TEXT("ENTDECKT") : TEXT("NOCH OFFEN"));
			if (!Gains.IsEmpty())
			{
				Headline += FString::Printf(TEXT("  ·  Danach: %s"), *Gains);
			}
			Body->AddSlot().AutoHeight().Padding(0.f, 5.f, 0.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(FText::FromString(Headline)).AutoWrapText(true)
					.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 15.f, false); })
					.ColorAndOpacity(bDiscovered ? WS2InterfaceStyle::Accent : WS2InterfaceStyle::Text)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(FText::FromString(Formula + TEXT(" — ") + Recipe.Description)).AutoWrapText(true)
					.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 20.f : 13.f, false); })
					.ColorAndOpacity(WS2InterfaceStyle::Muted)
				]
			];
		}
		Body->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Fusionen entstehen im Laden, wenn die Waffenfusion aktiv ist: Basis wählen, dann Zutat verschmelzen. Entdeckte Fusionen bleiben dauerhaft in deinem Spielstand gespeichert.")))
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 21.f : 14.f, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Muted)
			.AutoWrapText(true)
		];
		return Body;
	}();
	const TSharedRef<SVerticalBox> Settings = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
		[ SettingsCard(TEXT("SEHHILFE"), LowVisionBody, bTouch) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
		[ SettingsCard(TEXT("INTERNET-COOP"), RelayBody, bTouch) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
		[ SettingsCard(TEXT("BEDROHUNGSSTUFE"), ThreatBody, bTouch) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
		[ SettingsCard(TEXT("SPIELSTAND"), ProfileBody, bTouch) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
		[ SettingsCard(TEXT("FUSIONSSAMMLUNG"), CollectionBody, bTouch) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
		[ SettingsCard(TEXT("AUDIO"), AudioBody, bTouch) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
		[ SettingsCard(TEXT("LESBARKEIT UND FARBEN"), ReadBody, bTouch) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
		[ SettingsCard(TEXT("DIAGNOSE"), DiagnosticsBody, bTouch) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
		[ SettingsCard(TEXT("BILD UND BEWEGUNG"), MotionBody, bTouch) ];
	const TSharedRef<FText> BindingFeedback = MakeShared<FText>();
	const TSharedRef<FText> ResetFeedback = MakeShared<FText>();
	const bool bTouchLayout = UseMobileTouchLayout();
	int32 DefaultMappingTab = bTouchLayout ? 2 : 0;
#if !UE_BUILD_SHIPPING
	int32 RequestedMappingTab = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2mappingtab="), RequestedMappingTab)
		&& RequestedMappingTab >= 0 && RequestedMappingTab <= 2
		&& (bTouchLayout || RequestedMappingTab != 2))
	{
		DefaultMappingTab = RequestedMappingTab;
	}
#endif
	const TSharedRef<int32> MappingDevice = MakeShared<int32>(DefaultMappingTab);
	using EBinding = WS2Settings::EBinding;
	const TSharedRef<int32> PendingBinding = MakeShared<int32>(INDEX_NONE);
#if !UE_BUILD_SHIPPING
	int32 ProofPick = INDEX_NONE;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2mappingpick="), ProofPick)
		&& ProofPick >= 0 && ProofPick < static_cast<int32>(EBinding::Count))
	{
		*PendingBinding = ProofPick;
	}
#endif
	const auto ApplyBinding = [this, BindingFeedback, PendingBinding](EBinding Binding, const FKey& Candidate)
	{
		if (WS2Settings::SetKey(Binding, Candidate))
		{
			WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Confirm);
			RefreshConfiguredKeys();
			*BindingFeedback = FText::FromString(TEXT("Tastenbelegung gespeichert."));
		}
		else
		{
			WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Unavailable);
			*BindingFeedback = FText::FromString(TEXT("Diese Taste ist reserviert, nicht verfügbar oder kann mit der bisherigen Belegung nicht getauscht werden."));
		}
		*PendingBinding = INDEX_NONE;
	};
	const auto BindingButton = [bTouch, PendingBinding](EBinding Binding, const FText& Caption, bool bCompact) -> TSharedRef<SWidget>
	{
		return SNew(SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.AccessibleText(Caption)
			.ContentPadding(bCompact ? (bTouch ? FMargin(8.f, 10.f) : FMargin(6.f, 5.f)) : (bTouch ? FMargin(16.f, 21.f) : FMargin(10.f, 8.f)))
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			.OnClicked_Lambda([PendingBinding, Binding]
			{
				*PendingBinding = static_cast<int32>(Binding);
				return FReply::Handled();
			})
			[
				SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text_Lambda([Binding] { return WS2Settings::KeyDisplay(Binding); })
					.Font_Lambda([bTouch, bCompact] { return WS2InterfaceStyle::Font(bCompact ? (bTouch ? 22.f : 15.f) : (bTouch ? 25.f : 16.f)); })
					.ColorAndOpacity(WS2InterfaceStyle::Text)
					.Justification(ETextJustify::Center)
				]
			];
	};
	const auto MakeKeyRow = [bTouch, BindingButton](EBinding Binding) -> TSharedRef<SWidget>
	{
		const FText Caption = FText::FromString(WS2Settings::BindingLabel(Binding));
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.5f).HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0.f, 0.f, bTouch ? 14.f : 10.f, 0.f)
			[
				SNew(STextBlock).Text(Caption).Justification(ETextJustify::Right)
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 26.f : 17.f); })
				.AutoWrapText(true)
			]
			+ SHorizontalBox::Slot().FillWidth(0.5f).HAlign(HAlign_Fill)
			[
				BindingButton(Binding, Caption, false)
			];
	};
	const TSharedRef<SVerticalBox> KeyboardBody = SNew(SVerticalBox);
	KeyboardBody->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("Tippe auf eine Belegung und wähle die neue Taste aus der Liste. Bereits vergebene Tasten werden getauscht. ESC öffnet weiterhin das Menü; die mittlere Maustaste bleibt für die Schelle verfügbar.")))
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 15.f, false); })
		.Justification(ETextJustify::Center)
		.AutoWrapText(true)
	];
	for (int32 Index = 0; Index <= static_cast<int32>(EBinding::CameraToggle); ++Index)
	{
		KeyboardBody->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[
			MakeKeyRow(static_cast<EBinding>(Index))
		];
	}
	const auto GamepadBindingWidget = [bTouch, BindingButton](int32 BindingIndex) -> TSharedRef<SWidget>
	{
		const EBinding Binding = static_cast<EBinding>(BindingIndex);
		const FText Caption = FText::FromString(WS2Settings::BindingLabel(Binding));
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 3.f)
			[
				SNew(STextBlock).Text(Caption)
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 19.f : 12.f, false); })
				.ColorAndOpacity(WS2InterfaceStyle::Muted)
				.Justification(ETextJustify::Center)
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot().AutoHeight().VAlign(VAlign_Fill)
			[
				BindingButton(Binding, Caption, true)
			];
	};
	const TSharedRef<SVerticalBox> GamepadBody = SNew(SVerticalBox);
	GamepadBody->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("Tippe auf eine leuchtende Taste im Layout und wähle die neue Gamepad-Taste aus der Liste. Bereits vergebene Tasten werden getauscht. Graue Tasten sind fest.")))
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 15.f, false); })
		.Justification(ETextJustify::Center)
		.AutoWrapText(true)
	];
	GamepadBody->AddSlot().AutoHeight()
	[
		WS2TitleMenu::MakeGamepadLayout(bTouch, GamepadBindingWidget)
	];
	const TSharedRef<SWidget> TouchBody = bTouchLayout
		? WS2Touch::MakeSettingsSection(bTouch, [this] { RebuildMobileTouchControls(); })
		: StaticCastSharedRef<SWidget>(SNullWidget::NullWidget);
	TSharedPtr<SButton> MappingFocus;
	const auto TabButton = [MappingDevice, bTouch, &MappingFocus, DefaultMappingTab](const TCHAR* Label, int32 Tab) -> TSharedRef<SWidget>
	{
		TSharedPtr<SButton> TabControl;
		TSharedRef<SWS2FocusButton> Button = SAssignNew(TabControl, SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.ContentPadding(bTouch ? FMargin(16.f, 14.f) : FMargin(10.f, 8.f))
			.HAlign(HAlign_Center)
			.OnClicked_Lambda([MappingDevice, Tab]
			{
				*MappingDevice = Tab;
				return FReply::Handled();
			})
			[
				SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(Label)).Justification(ETextJustify::Center)
					.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 25.f : 16.f); })
					.ColorAndOpacity_Lambda([MappingDevice, Tab]
					{
						return *MappingDevice == Tab ? WS2InterfaceStyle::Accent : WS2InterfaceStyle::Muted;
					})
				]
			];
		if (Tab == DefaultMappingTab)
		{
			MappingFocus = TabControl;
		}
		return Button;
	};
	const TSharedRef<SWidget> MappingBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("EINGABEGERÄT"))).Justification(ETextJustify::Center)
			.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 24.f : 15.f); })
			.ColorAndOpacity(WS2InterfaceStyle::Accent)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)[ TabButton(TEXT("Tastatur & Maus"), 0) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6.f, 0.f, 6.f, 0.f)[ TabButton(TEXT("Gamepad"), 1) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).Visibility_Lambda([bTouchLayout] { return bTouchLayout ? EVisibility::Visible : EVisibility::Collapsed; })
				[ TabButton(TEXT("Touch"), 2) ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).Visibility_Lambda([MappingDevice] { return *MappingDevice == 0 ? EVisibility::Visible : EVisibility::Collapsed; })
			[ KeyboardBody ]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).Visibility_Lambda([MappingDevice] { return *MappingDevice == 1 ? EVisibility::Visible : EVisibility::Collapsed; })
			[ GamepadBody ]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).Visibility_Lambda([MappingDevice, bTouchLayout] { return bTouchLayout && *MappingDevice == 2 ? EVisibility::Visible : EVisibility::Collapsed; })
			[ TouchBody ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 8.f)
		[
			SNew(SBox).Visibility_Lambda([MappingDevice] { return *MappingDevice != 2 ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(STextBlock).Text_Lambda([BindingFeedback] { return *BindingFeedback; }).Justification(ETextJustify::Center)
				.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 15.f, false); })
				.AutoWrapText(true)
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).Visibility_Lambda([MappingDevice] { return *MappingDevice != 2 ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				MakeSettingControl(GetWorld(), FText::FromString(TEXT("Standardtasten wiederherstellen")),
					FSimpleDelegate::CreateWeakLambda(this, [this, BindingFeedback]
					{
						WS2Settings::ResetKeys();
						RefreshConfiguredKeys();
						*BindingFeedback = FText::FromString(TEXT("Standardtasten wiederhergestellt."));
					}), bTouch)
			]
		];
	Settings->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
	[
		SettingsCard(TEXT("BUTTONMAPPING"), MappingBody, bTouch)
	];
	Settings->AddSlot().AutoHeight()
	[
		MakeSettingControl(GetWorld(), FText::FromString(TEXT("Alle Einstellungen zurücksetzen")),
			FSimpleDelegate::CreateWeakLambda(this, [this, BindingFeedback, ResetFeedback]
			{
				const bool bWasLowVision = WS2InterfaceStyle::LowVisionEnabled();
				const bool bWasHighContrast = WS2InterfaceStyle::HighContrastEnabled();
				const bool bWasHudScaled = WS2InterfaceStyle::InterfaceScalePercent() != 100;
				const bool bWasOnboardingHidden = WS2InterfaceStyle::OnboardingHidden();
				WS2VideoOptions::ResetAll();
				bAutoQualityInitialized = false;
				RefreshConfiguredKeys();
				*BindingFeedback = FText::FromString(TEXT("Alle Einstellungen stehen wieder auf Standard."));
				*ResetFeedback = FText::FromString(TEXT("Zurückgesetzt: Audio, Lesbarkeit, Bild, Kamera und Tasten."));
				if (bWasLowVision || bWasHighContrast || bWasHudScaled || bWasOnboardingHidden)
				{
					if (bWasLowVision)
					{
						RebuildMobileTouchControls();
					}
					if (HudWidget.IsValid() && GEngine && GEngine->GameViewport)
					{
						GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
						HudWidget.Reset();
						bHudCreated = false;
					}
					ShowOptionsMenu();
				}
			}), bTouch)
	];
	Settings->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
	[
		SNew(STextBlock).Text_Lambda([ResetFeedback] { return *ResetFeedback; })
		.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 15.f, false); })
		.ColorAndOpacity(WS2InterfaceStyle::Muted)
		.AutoWrapText(true)
	];
	TArray<FKey> KeyboardKeys;
	for (TCHAR Letter = 'A'; Letter <= 'Z'; ++Letter)
	{
		KeyboardKeys.Add(FKey(FName(*FString::Chr(Letter))));
	}
	KeyboardKeys.Append({ EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five,
		EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::SpaceBar, EKeys::LeftShift,
		EKeys::LeftControl, EKeys::LeftMouseButton, EKeys::RightMouseButton });
	const TArray<FKey> GamepadKeys = { EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_FaceButton_Left,
		EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftTrigger,
		EKeys::Gamepad_RightTrigger, EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick };
	const auto CandidateButton = [bTouch, PendingBinding, ApplyBinding](const FKey& Candidate, bool bMouse) -> TSharedRef<SWidget>
	{
		return SNew(SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.ContentPadding(bTouch ? FMargin(10.f, 12.f) : FMargin(6.f, 6.f))
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			.IsEnabled_Lambda([PendingBinding, bMouse]
			{
				if (!bMouse)
				{
					return true;
				}
				const int32 Pending = *PendingBinding;
				if (Pending < 0 || Pending >= static_cast<int32>(EBinding::Count))
				{
					return true;
				}
				const EBinding Binding = static_cast<EBinding>(Pending);
				return !(Binding <= EBinding::MoveRight || Binding == EBinding::Pause);
			})
			.OnClicked_Lambda([PendingBinding, ApplyBinding, Candidate]
			{
				const int32 Pending = *PendingBinding;
				if (Pending >= 0 && Pending < static_cast<int32>(EBinding::Count))
				{
					ApplyBinding(static_cast<EBinding>(Pending), Candidate);
				}
				return FReply::Handled();
			})
			[
				SNew(SScaleBox)
				.Stretch(EStretch::ScaleToFitX)
				.StretchDirection(EStretchDirection::DownOnly)
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(WS2Settings::KeyName(Candidate))
					.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 22.f : 15.f); })
					.ColorAndOpacity_Lambda([PendingBinding, Candidate]
					{
						const int32 Pending = *PendingBinding;
						if (Pending >= 0 && Pending < static_cast<int32>(EBinding::Count)
							&& WS2Settings::Key(static_cast<EBinding>(Pending)) == Candidate)
						{
							return WS2InterfaceStyle::Accent;
						}
						return WS2InterfaceStyle::Text;
					})
					.Justification(ETextJustify::Center)
				]
			];
	};
	const auto MakeCandidateGrid = [](const TArray<FKey>& Keys, int32 Columns, TFunction<TSharedRef<SWidget>(const FKey&)> MakeButton) -> TSharedRef<SUniformGridPanel>
	{
		TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(4.f));
		for (int32 Index = 0; Index < Keys.Num(); ++Index)
		{
			Grid->AddSlot(Index % Columns, Index / Columns)[ MakeButton(Keys[Index]) ];
		}
		return Grid;
	};
	const TSharedRef<SWidget> KeyboardGrid = MakeCandidateGrid(KeyboardKeys, 6, [CandidateButton](const FKey& Key)
	{
		return CandidateButton(Key, Key == EKeys::LeftMouseButton || Key == EKeys::RightMouseButton);
	});
	const TSharedRef<SWidget> GamepadGrid = MakeCandidateGrid(GamepadKeys, 4, [CandidateButton](const FKey& Key)
	{
		return CandidateButton(Key, false);
	});
	const TSharedRef<SWidget> PickerOverlay = SNew(SOverlay)
		.Visibility_Lambda([PendingBinding] { return *PendingBinding != INDEX_NONE ? EVisibility::Visible : EVisibility::Collapsed; })
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.62f))
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(WS2InterfaceStyle::Panel())
			.Padding(bTouch ? FMargin(30.f, 26.f) : FMargin(22.f, 18.f))
			[
				SNew(SBox).WidthOverride(bTouch ? 980.f : 620.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
					[
						SNew(STextBlock)
						.Text_Lambda([PendingBinding]
						{
							const int32 Pending = *PendingBinding;
							if (Pending >= 0 && Pending < static_cast<int32>(EBinding::Count))
							{
								return FText::FromString(FString::Printf(TEXT("Taste wählen: %s"), WS2Settings::BindingLabel(static_cast<EBinding>(Pending))));
							}
							return FText::FromString(TEXT("Taste wählen"));
						})
						.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 34.f : 24.f); })
						.ColorAndOpacity(WS2InterfaceStyle::Accent)
						.AutoWrapText(true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("Wähle eine Taste aus der Liste. Bereits vergebene Tasten werden getauscht.")))
						.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 15.f, false); })
						.ColorAndOpacity(WS2InterfaceStyle::Muted)
						.AutoWrapText(true)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).Visibility_Lambda([PendingBinding]
						{
							return *PendingBinding >= 0 && *PendingBinding <= static_cast<int32>(EBinding::CameraToggle)
								? EVisibility::Visible : EVisibility::Collapsed;
						})
						[ KeyboardGrid ]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).Visibility_Lambda([PendingBinding]
						{
							return *PendingBinding >= static_cast<int32>(EBinding::PadEvade) && *PendingBinding < static_cast<int32>(EBinding::Count)
								? EVisibility::Visible : EVisibility::Collapsed;
						})
						[ GamepadGrid ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f)
					[
						SNew(STextBlock).Text_Lambda([BindingFeedback] { return *BindingFeedback; })
						.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 23.f : 15.f, false); })
						.AutoWrapText(true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f)[ SNullWidget::NullWidget ]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							SNew(SBox).MinDesiredWidth(bTouch ? 260.f : 160.f)
							[
								SNew(SWS2FocusButton)
								.ButtonStyle(&WS2InterfaceStyle::Button())
								.ContentPadding(bTouch ? FMargin(18.f, 14.f) : FMargin(12.f, 8.f))
								.HAlign(HAlign_Center)
								.OnClicked_Lambda([PendingBinding]
								{
									*PendingBinding = INDEX_NONE;
									return FReply::Handled();
								})
								[
									SNew(STextBlock).Text(FText::FromString(TEXT("Abbrechen")))
									.Font_Lambda([bTouch] { return WS2InterfaceStyle::Font(bTouch ? 28.f : 17.f); })
								]
							]
						]
					]
				]
			]
		];
	TFunction<bool()> BackIntercept = [PendingBinding]()
	{
		if (*PendingBinding != INDEX_NONE)
		{
			*PendingBinding = INDEX_NONE;
			return true;
		}
		return false;
	};
	WS2TitleMenu::FScreen Options = WS2TitleMenu::MakeOptions(
		Settings, bFromRun
			? MenuAction(this, &AWS2PlayerController::CloseRunOptions, WS2MenuAudio::ECue::Back)
			: MenuAction(this, &AWS2PlayerController::ShowTitleMenu, WS2MenuAudio::ECue::Back), PickerOverlay, BackIntercept);
#if !UE_BUILD_SHIPPING
	if (MappingFocus.IsValid() && WS2_PROOF_FLAG("ws2optionsproof"))
	{
		Options.InitialFocus = MappingFocus.ToSharedRef();
	}
	FString ProofBack;
	if (FParse::Value(FCommandLine::Get(), TEXT("ws2mappingback="), ProofBack))
	{
		const FKey BackKey = ProofBack.Equals(TEXT("android"), ESearchCase::IgnoreCase) ? EKeys::Android_Back : EKeys::Escape;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([BackKey](float)
		{
			if (FSlateApplication::IsInitialized())
			{
				FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(BackKey, FModifierKeysState(), 0, false, 0, 0));
			}
			return false;
		}), 1.5f);
	}
#endif
	if (bFromRun && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(PauseWidget.ToSharedRef());
		PauseWidget = Options.Widget;
		bRunOptionsOpen = true;
		GEngine->GameViewport->AddViewportWidgetContent(Options.Widget, 40);
		FInputModeGameAndUI Mode;
		Mode.SetWidgetToFocus(Options.InitialFocus).SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
	else if (!bFromRun)
	{
		PresentMenu(Options.Widget, Options.InitialFocus);
	}
	TraceNet(TEXT("STARTUP options"));
	UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DEST options"));
}

void AWS2PlayerController::CloseRunOptions()
{
	WS2Settings::Save();
	if (bRunOptionsOpen && PauseWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(PauseWidget.ToSharedRef());
		PauseWidget.Reset();
		bRunOptionsOpen = false;
		ShowPause();
	}
}

void AWS2PlayerController::LoadSoloCheckpoint()
{
	if (!IsLocalController() || GetNetMode() != NM_Standalone)
	{
		return;
	}
	if (const UWS2SoloCheckpoint* Save = AWS2GameMode::LoadValidSoloCheckpoint(bSelectedBrandmauer))
	{
#if !UE_BUILD_SHIPPING
		if (bUiTestRunning && FParse::Param(FCommandLine::Get(), TEXT("ws2uitest")))
		{
			GWS2UiTestLoadPending = true;
			GWS2UiTestWaitingForRun = true;
			GWS2UiTestResumeIndex = UiTestIndex + 1;
			GWS2UiTestReturnScheduled = false;
		}
#endif
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DEST load wave=%d hero=%s arena=%s title=%d"),
			Save->NextWave, *Save->HeroId, *Save->ArenaId, Save->IsValidForCurrentData() ? 1 : 0);
		TraceNet(FString::Printf(TEXT("STARTUP load wave=%d"), Save->NextWave));
		StartSolo(Save->HeroId, Save->ArenaId, true);
	}
	else
	{
		UE_LOG(LogTemp, Display, TEXT("WS2 UITEST DEST load failed"));
		ShowTitleMenu();
	}
}

void AWS2PlayerController::HideMenu()
{
	// A hidden studio intro must not fire its pending title timer later,
	// for example when the run starts while the intro is still up.
	GetWorldTimerManager().ClearTimer(StudioIntroTimer);
	if (UWS2MusicSubsystem* Music = GetWorld() ? GetWorld()->GetSubsystem<UWS2MusicSubsystem>() : nullptr)
	{
		Music->SetStudioIntroActive(false);
	}
	if (!bMenuVisible)
	{
		return;
	}
	if (MenuWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
	}
	MenuWidget.Reset();
	bMenuVisible = false;
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
	ShowHud(HudState);
}

void AWS2PlayerController::TogglePause()
{
	if (bMenuVisible || HasRunOutcome() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	if (PauseWidget.IsValid())
	{
		WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Back);
		if (bRunOptionsOpen)
		{
			CloseRunOptions();
		}
		else
		{
			HidePause();
		}
		return;
	}

	WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Select);

	// Only the local solo run can be paused. LAN clients and hosts share the
	// same menu while the authoritative world continues playing.
	if (AWS2PlayerPawn* LocalPawn = GetPawn<AWS2PlayerPawn>())
	{
		LocalPawn->CancelEvadeInput();
	}
	if (GetNetMode() == NM_Standalone && !UGameplayStatics::IsGamePaused(this))
	{
		bPausedByMe = SetPause(true);
	}
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);
	ShowPause();
}

bool AWS2PlayerController::IsFocusPauseDisabled() const
{
	if (!IsLocalController() || bNetVerify)
	{
		return true;
	}
	// Proof runs are often driven from a terminal or a background process; a
	// focus loss must not freeze the wave they are measuring.
	static const bool bNoFocusPause = FParse::Param(FCommandLine::Get(), TEXT("ws2nofocuspause"))
		|| WS2_PROOF_FLAG("ws2campaignproof")
		|| FParse::Param(FCommandLine::Get(), TEXT("ws2benchmark"));
	return bNoFocusPause;
}

void AWS2PlayerController::TryFocusPause(bool bForceBackground)
{
	if (IsFocusPauseDisabled() || bPausedForFocusLoss)
	{
		return;
	}
	const AWS2GameState* State = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	const bool bRunActive = State && State->bRunStarted && State->Outcome == EWS2RunOutcome::InProgress;
	const bool bForeground = bForceBackground ? false : WS2FocusPause::IsApplicationForeground();
	if (WS2FocusPause::ShouldPause(bForeground, GetNetMode() == NM_Standalone,
		bRunActive, PauseWidget.IsValid(), bMenuVisible))
	{
		TogglePause();
		// Only a menu that actually opened belongs to the focus loss.
		bPausedForFocusLoss = PauseWidget.IsValid();
		bPausedByAppBackground = bForceBackground && bPausedForFocusLoss;
	}
}

void AWS2PlayerController::HandleAppBackgrounded()
{
	// The app enters the background before the engine suspends it. Pause now:
	// no game-thread tick runs while the app is suspended.
	TryFocusPause(true);
}

void AWS2PlayerController::HandleAppForegrounded()
{
	if (!bPausedForFocusLoss)
	{
		return;
	}
	bPausedForFocusLoss = false;
	bPausedByAppBackground = false;
	if (PauseWidget.IsValid())
	{
		HidePause();
	}
}

void AWS2PlayerController::TickFocusPause()
{
	if (IsFocusPauseDisabled())
	{
		return;
	}
	if (bPausedForFocusLoss)
	{
		if (!PauseWidget.IsValid())
		{
			// The player closed the menu himself; nothing left to resume.
			bPausedForFocusLoss = false;
			bPausedByAppBackground = false;
			return;
		}
		// The app background callback pauses before the app is suspended. Only
		// the matching foreground callback lifts that pause; polling here could
		// still see the old foreground state before the suspension arrives.
		if (bPausedByAppBackground)
		{
			return;
		}
		if (WS2FocusPause::ShouldResume(WS2FocusPause::IsApplicationForeground(), true))
		{
			bPausedForFocusLoss = false;
			HidePause();
		}
		return;
	}
	TryFocusPause(false);
}

void AWS2PlayerController::ShowPause()
{
	if (PauseWidget.IsValid() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	WS2TitleMenu::FRunActions Actions;
	Actions.bNetworkGame = GetNetMode() != NM_Standalone;
	const AWS2GameState* State = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	const int32 Players = State ? FMath::Max(1, State->NumPlayers()) : 1;
	Actions.RunMode = FText::FromString(Actions.bNetworkGame
		? FString::Printf(TEXT("LAN-KOOP  ·  %d SPIELER"), Players) : TEXT("SOLO"));
	if (HudState.IsValid())
	{
		// Non-breaking spaces keep each label next to its value when the line
		// wraps on a narrow screen.
		Actions.RunStatus = FText::FromString(FString::Printf(
			TEXT("Welle\u00A0%d  ·  %s  ·  Level\u00A0%d  ·  %d\u00A0Kills  ·  %d\u00A0Material"),
			HudState->Wave, *HudState->ArenaName, HudState->Level, HudState->Kills, HudState->Materials));
	}
#if PLATFORM_ANDROID
	Actions.ControlHint = FText::FromString(TEXT("Stick links bewegen  ·  Feuer automatisch  ·  Ausweichen und Fähigkeit rechts  ·  Menü oben rechts"));
#else
	Actions.ControlHint = FText::FromString(FString::Printf(TEXT("%s feuern  ·  %s ausweichen  ·  %s Fähigkeit  ·  ESC Menü"),
		*WS2Settings::KeyDisplay(WS2Settings::EBinding::Fire).ToString(),
		*WS2Settings::KeyDisplay(WS2Settings::EBinding::Evade).ToString(),
		*WS2Settings::KeyDisplay(WS2Settings::EBinding::Ability).ToString()));
#endif
	Actions.OnResume = MenuAction(this, &AWS2PlayerController::HidePause, WS2MenuAudio::ECue::Back);
	Actions.OnOptions = MenuAction(this, &AWS2PlayerController::ShowOptionsMenu, WS2MenuAudio::ECue::Select);
	Actions.OnTitle = FSimpleDelegate::CreateWeakLambda(this, [this]
	{
		if (bConfirmReturnToTitle)
		{
			ReturnToTitle();
		}
		else
		{
			bConfirmReturnToTitle = true;
		}
	});
	Actions.TitleLabel = TAttribute<FText>::CreateLambda([this]
	{
		return FText::FromString(bConfirmReturnToTitle ? TEXT("Runde verlassen bestätigen") : TEXT("Zum Titelmenü"));
	});
	Actions.OnExit = FSimpleDelegate::CreateWeakLambda(this, [this]
	{
		TraceNet(TEXT("RUN MENU quit"));
		BeginLocalDeparture(true);
	});

	const WS2TitleMenu::FScreen Menu = WS2TitleMenu::MakeRunMenu(Actions);
	PauseWidget = Menu.Widget;
	if (UWS2MusicSubsystem* Music = GetWorld()->GetSubsystem<UWS2MusicSubsystem>())
	{
		Music->SetLocalRunMenuOpen(true);
	}
	GEngine->GameViewport->AddViewportWidgetContent(Menu.Widget, 40);
	bShowMouseCursor = true;
	FInputModeGameAndUI Mode;
	Mode.SetWidgetToFocus(Menu.InitialFocus).SetHideCursorDuringCapture(false);
	SetInputMode(Mode);
	TraceNet(FString::Printf(TEXT("RUN MENU open soloPaused=%d"), bPausedByMe));
}

void AWS2PlayerController::HidePause()
{
	if (UWS2MusicSubsystem* Music = GetWorld()->GetSubsystem<UWS2MusicSubsystem>())
	{
		Music->SetLocalRunMenuOpen(false);
	}
	bConfirmReturnToTitle = false;
	bRunOptionsOpen = false;
	if (PauseWidget.IsValid())
	{
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(PauseWidget.ToSharedRef());
		}
		PauseWidget.Reset();
		SetIgnoreMoveInput(false);
		SetIgnoreLookInput(false);
	}
	if (bPausedByMe)
	{
		bPausedByMe = false;
		SetPause(false);
	}
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
	bHudOverlayHasInput = false;
	UpdateHudOverlayInput();
}

void AWS2PlayerController::RequestFire()
{
	if (HasRunOutcome())
	{
		return;
	}
	if (AWS2PlayerPawn* LocalPawn = Cast<AWS2PlayerPawn>(GetPawn()))
	{
		LocalPawn->FireInput();
	}
}

bool AWS2PlayerController::CanRequestEvade() const
{
	return IsLocalController() && !bMenuVisible && !PauseWidget.IsValid() && !bLanChatOpen
		&& !HasRunOutcome() && (!HudState.IsValid() || !HudState->bShopOpen);
}

void AWS2PlayerController::RequestEvade()
{
	if (!CanRequestEvade())
	{
		return;
	}
	if (AWS2PlayerPawn* LocalPawn = GetPawn<AWS2PlayerPawn>())
	{
		LocalPawn->RequestEvade();
	}
}

void AWS2PlayerController::RequestAbility()
{
	if (!IsLocalController() || bMenuVisible || PauseWidget.IsValid() || HasRunOutcome() || (HudState.IsValid() && HudState->bShopOpen))
	{
		return;
	}
	if (HudState.IsValid() && GetWorld())
	{
		if (!HudState->bWaveActive || HudState->bPlayerDown || !HudState->Ability.bAvailable || HudState->Ability.bPassive)
		{
			AbilityInput.Reset();
			return;
		}
		if (HudState->Ability.CooldownLeft > FWS2AbilityInput::BufferSeconds + KINDA_SMALL_NUMBER)
		{
			return;
		}
		if (HudState->Ability.CooldownLeft > KINDA_SMALL_NUMBER)
		{
			AbilityInput.Press(HudState->Ability.CooldownLeft, GetWorld()->GetTimeSeconds());
			return;
		}
	}
	AbilityInput.Reset();
	if (AWS2PlayerPawn* LocalPawn = GetPawn<AWS2PlayerPawn>())
	{
		LocalPawn->RequestHeroAbility();
	}
}

void AWS2PlayerController::SendVerifyKey(const FKey& Key, bool bPressed)
{
	UGameViewportClient* ViewportClient = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	FViewport* Viewport = ViewportClient ? ViewportClient->GetGameViewport() : nullptr;
	if (!Viewport)
	{
		UE_LOG(LogWS2Net, Warning, TEXT("NETVERIFY input failed: no viewport for key=%s"), *Key.ToString());
		return;
	}
	const FInputKeyEventArgs Args(Viewport, INPUTDEVICEID_NONE, Key,
		bPressed ? IE_Pressed : IE_Released, 1.f, false, FPlatformTime::Cycles64());
	InputKey(Args);
}

bool AWS2PlayerController::HasLiveServerLink() const
{
	UNetConnection* Link = GetNetConnection();
	if (!Link || Link->GetConnectionState() == USOCK_Closed)
	{
		return false;
	}
	// A force-killed host can leave a connection object alive until timeout.
	// LastReceiveTime is recorded against the net driver's elapsed clock; world
	// time has a different origin after travel and causes false disconnects.
	const UNetDriver* Driver = Link->GetDriver();
	return Driver && !WS2LanLinkHealth::IsReceiveStale(Driver->GetElapsedTime(), Link->LastReceiveTime);
}

void AWS2PlayerController::BeginLanReconnect(int32 Wave, int32 Players)
{
	if (GReconnectDeadline > 0.0)
	{
		return;
	}
	GLastNetClientAt = 0.0;
	const double Now = FPlatformTime::Seconds();
	UE_LOG(LogWS2Net, Warning, TEXT("LAN HOST LOST wave=%d players=%d netverify=%d"),
		Wave, Players, bNetVerify ? 1 : 0);
	WS2PackageTrace::Write(FString::Printf(TEXT("LAN HOST LOST reason=host_left wave=%d players=%d"),
		Wave, Players));
	if (!bNetVerify)
	{
		// A normal player keeps the lobby and can search/join again instead of
		// silently continuing in a solo world the vanished host left behind.
		if (const TSharedPtr<FWS2LobbyModel> Lobby = GCurrentLobby.Pin())
		{
			const UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient();
			const FString ResumeAddress = Reconnect ? Reconnect->GetAddress() : FString();
			if (!ResumeAddress.IsEmpty())
			{
				Lobby->Address = ResumeAddress;
				Lobby->Message = TEXT("Verbindung verloren. Über VERBINDEN oder den Einladungscode kannst du deinen Platz in der laufenden Partie zurückholen.");
			}
			else
			{
				Lobby->Message = TEXT("Verbindung zum Gastgeber verloren. LAN SUCHEN, Einladungscode oder IP erneut VERBINDEN.");
			}
		}
		return;
	}
	UE_LOG(LogWS2Net, Warning, TEXT("NETVERIFY CLIENT DISCONNECTED reason=host_left wave=%d players=%d"),
		Wave, Players);
	TraceNet(FString::Printf(TEXT("NETVERIFY CLIENT DISCONNECTED reason=host_left wave=%d players=%d"),
		Wave, Players));
	float ReconnectWindow = 90.f;
	FParse::Value(FCommandLine::Get(), TEXT("ws2reconnectwindow="), ReconnectWindow);
	ReconnectWindow = FMath::Clamp(ReconnectWindow, 0.f, 300.f);
	if (ReconnectWindow <= 0.f)
	{
		// Reconnect disabled: fail fast and exit instead of idling in a dead session.
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY CLIENT RESULT FAIL reason=host_left players=%d wave=%d maxLevel=1"),
			Players, Wave);
		TraceNet(FString::Printf(TEXT("NETVERIFY CLIENT RESULT FAIL reason=host_left players=%d wave=%d maxLevel=1"),
			Players, Wave));
		StopLanDiscovery();
		StopLanBeacon();
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		return;
	}
	// Stay alive and search the LAN for a restarted host instead of falling
	// back to a solo run or quitting. A fresh controller after the rejoin logs
	// RECONNECTED and clears the deadline.
	GReconnectDeadline = Now + ReconnectWindow;
	GReconnectStartedAt = Now;
	GReconnectScans = 1;
	if (const TSharedPtr<FWS2LobbyModel> Lobby = GCurrentLobby.Pin())
	{
		Lobby->Message = TEXT("Verbindung zum Gastgeber verloren – suche die Runde im LAN …");
	}
	StartLanDiscovery(true);
}

void AWS2PlayerController::UpdateHostLoss()
{
	if (bLeavingFinishedRun)
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	if (GetNetMode() == NM_Client)
	{
		const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
		if (!NetState || !NetState->bRunStarted)
		{
			return;
		}
		if (!HasLiveServerLink())
		{
			// Only a session that had a live link can be "lost". A failed first
			// join never sets the timestamp and stays a normal join timeout.
			if (bNetVerify && GLastNetClientAt > 0.0)
			{
				BeginLanReconnect(NetState->Wave, NetState->NumPlayers());
			}
			return;
		}
		GLastNetClientAt = Now;
		if (GReconnectDeadline > 0.0)
		{
			const double Waited = Now - GReconnectStartedAt;
			GReconnectDeadline = 0.0;
			StopLanDiscovery();
			UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY CLIENT RECONNECTED waited=%.1f wave=%d"),
				Waited, NetState->Wave);
			TraceNet(FString::Printf(TEXT("NETVERIFY CLIENT RECONNECTED waited=%.1f wave=%d players=%d scans=%d"),
				Waited, NetState->Wave, NetState->NumPlayers(), GReconnectScans));
		}
		return;
	}
	if (GetNetMode() != NM_Standalone)
	{
		return;
	}
	if (GReconnectDeadline > 0.0)
	{
		if (Now > GReconnectDeadline)
		{
			GReconnectDeadline = 0.0;
			StopLanDiscovery();
			const double Waited = Now - GReconnectStartedAt;
			UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY CLIENT RECONNECT FAILED reason=host_not_found waited=%.1f scans=%d"),
				Waited, GReconnectScans);
			TraceNet(FString::Printf(TEXT("NETVERIFY CLIENT RECONNECT FAILED reason=host_not_found waited=%.1f scans=%d"),
				Waited, GReconnectScans));
			UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY CLIENT RESULT FAIL reason=host_left players=0 wave=0 maxLevel=1"));
			TraceNet(TEXT("NETVERIFY CLIENT RESULT FAIL reason=host_left players=0 wave=0 maxLevel=1"));
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			return;
		}
		// The fallback world's own lobby scan may already be finished; keep a new
		// UDP 7779 scan running until the window closes.
		if (!GLanDiscovery.IsValid())
		{
			++GReconnectScans;
			StartLanDiscovery(true);
		}
		return;
	}
	if (GLastNetClientAt <= 0.0)
	{
#if !UE_BUILD_SHIPPING
		// The loopback runner drops only the guest relay until this same client returns to its lobby.
		static bool bReconnectProofTriggered = false;
		if (!bReconnectProofTriggered && IsLocalController() && bMenuVisible && !bNetVerify
			&& WS2LanLobbyNetProof::IsRequested() && WS2_PROOF_FLAG("ws2reconnectproof"))
		{
			int32 Port = 0;
			FString UserDir;
			const UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient();
			const FString SavedDir = FPaths::ProjectSavedDir();
			if (Reconnect && FParse::Value(FCommandLine::Get(), TEXT("Port="), Port)
				&& Port >= 1024 && Port <= 65535 && Port != 7777 && Port != 7779
				&& FParse::Value(FCommandLine::Get(), TEXT("UserDir="), UserDir) && !UserDir.IsEmpty()
				&& FPaths::IsSamePath(UserDir, FPaths::ProjectUserDir()) && FPaths::IsUnderDirectory(SavedDir, UserDir)
				&& IFileManager::Get().FileExists(*FPaths::Combine(SavedDir, WS2_PROOF_TEXT(TEXT("WS2ReconnectProof.rejoin"), TEXT("")))))
			{
				const FString Address = FString::Printf(TEXT("127.0.0.1:%d"), Port);
				if (Reconnect->GetAddress() == Address)
				{
					bReconnectProofTriggered = true;
					TraceNet(FString::Printf(WS2_PROOF_TEXT(TEXT("RECONNECTPROOF CLIENT_TRIGGER endpoint=%s"), TEXT("%s")), *Address));
					JoinLan(Address, FString());
				}
			}
		}
#endif
		return;
	}
	// Let the engine finish travelling back to the default map first. A failed
	// join attempt never sets the timestamp, so this cannot fire on startup.
	if (Now - GLastNetClientAt < 1.0)
	{
		return;
	}
	GLastNetClientAt = 0.0;
	const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	BeginLanReconnect(NetState ? NetState->Wave : 0, NetState ? NetState->NumPlayers() : 0);
}

void AWS2PlayerController::UpdateNetVerify(float DeltaSeconds)
{
	if (!bNetVerify)
	{
		return;
	}
	if (!IsLocalController())
	{
		return;
	}
	// A proof role that never gets a peer must fail and exit instead of waiting
	// forever: the arena auto-quit is disabled while a netverify run is active,
	// so without this join deadline a lone host or client would hang until it is
	// killed. The deadline starts on the first tick and only applies when the
	// runner asked for a peer (-ws2requirepeer=1).
	if (bNetVerifyRequirePeer && !bNetVerifyStarted && !bNetVerifyJoinTimedOut
		&& GReconnectDeadline <= 0.0)
	{
		const double Now = FPlatformTime::Seconds();
		if (NetVerifyWallStart <= 0.0)
		{
			NetVerifyWallStart = Now;
		}
		else
		{
			const float JoinTimeout = NetVerifyJoinTimeout > 0.f ? NetVerifyJoinTimeout : NetVerifyWindow + 30.f;
			const double Waited = Now - NetVerifyWallStart;
			if (Waited >= JoinTimeout)
			{
				const AWS2GameState* JoinState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
				const TCHAR* TimeoutRole = HasAuthority() ? TEXT("HOST") : TEXT("CLIENT");
				const int32 Players = JoinState ? JoinState->NumPlayers() : 0;
				const int32 Wave = JoinState ? JoinState->Wave : 0;
				bNetVerifyJoinTimedOut = true;
				bNetVerifyQuit = true;
				UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s TIMEOUT reason=no_peer waited=%.1f timeout=%.1f players=%d"),
					TimeoutRole, Waited, JoinTimeout, Players);
				TraceNet(FString::Printf(TEXT("NETVERIFY %s TIMEOUT reason=no_peer waited=%.1f timeout=%.1f players=%d"),
					TimeoutRole, Waited, JoinTimeout, Players));
				UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s RESULT FAIL reason=no_peer players=%d wave=%d maxLevel=1"),
					TimeoutRole, Players, Wave);
				TraceNet(FString::Printf(TEXT("NETVERIFY %s RESULT FAIL reason=no_peer players=%d wave=%d maxLevel=1"),
					TimeoutRole, Players, Wave));
				StopLanDiscovery();
				StopLanBeacon();
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
				return;
			}
		}
	}
	const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	if (!NetState || !NetState->bRunStarted || bMenuVisible)
	{
		return;
	}
	// While the client searches for a restarted host, stale replicated state
	// must not produce a COMPLETE/PASS verdict.
	if (!HasAuthority() && GReconnectDeadline > 0.0)
	{
		return;
	}
	if (!bNetVerifyStarted && NetState->NumPlayers() < 2)
	{
		// Wait for the joiner, but once the shared run is being verified keep
		// ticking after a client leaves so the host still reports its window.
		return;
	}
	NetVerifyPeakPlayers = FMath::Max(NetVerifyPeakPlayers, NetState->NumPlayers());
	if (!bNetVerifyStarted)
	{
		bNetVerifyStarted = true;
		NetVerifyElapsed = 0.f;
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s BEGIN players=%d wave=%d"),
			HasAuthority() ? TEXT("HOST") : TEXT("CLIENT"), NetState->NumPlayers(), NetState->Wave);
		TraceNet(FString::Printf(TEXT("NETVERIFY %s BEGIN players=%d wave=%d"),
			HasAuthority() ? TEXT("HOST") : TEXT("CLIENT"), NetState->NumPlayers(), NetState->Wave));
		if (UNetConnection* Link = GetNetConnection())
		{
			TraceNet(FString::Printf(TEXT("NETVERIFY %s LINK remote=%s"),
				HasAuthority() ? TEXT("HOST") : TEXT("CLIENT"), *Link->LowLevelGetRemoteAddress(true)));
		}
		if (const APawn* LocalPawn = GetPawn())
		{
			UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s LOCAL pawn=%s pos=%s"),
				HasAuthority() ? TEXT("HOST") : TEXT("CLIENT"), *LocalPawn->GetName(), *LocalPawn->GetActorLocation().ToCompactString());
		}
	}

	NetVerifyElapsed += DeltaSeconds;
	const TCHAR* VerifyRole = HasAuthority() ? TEXT("HOST") : TEXT("CLIENT");
	if (!bNetVerifyKeyDown && NetVerifyElapsed >= 2.f)
	{
		bNetVerifyKeyDown = true;
		const FKey MoveKey = HasAuthority() ? EKeys::A : EKeys::D;
		SendVerifyKey(MoveKey, true);
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s KEY %s pressed move=1"), VerifyRole, *MoveKey.ToString());
		TraceNet(FString::Printf(TEXT("NETVERIFY %s KEY %s pressed move=1"), VerifyRole, *MoveKey.ToString()));
	}
	if (!HasAuthority() && !bNetVerifyEvade && NetVerifyElapsed >= 2.1f)
	{
		bNetVerifyEvade = true;
		int32 EvadeProof = 0;
		if (WS2_PROOF_VALUE("ws2evadenetproof=", EvadeProof) && EvadeProof > 0)
		{
			TraceNet(TEXT("EVADE INPUT role=CLIENT key=LeftShift"));
			SendVerifyKey(EKeys::LeftShift, true);
			SendVerifyKey(EKeys::LeftShift, false);
		}
	}
	if (bNetVerifyKeyDown && !bNetVerifyKeyUp && NetVerifyElapsed >= 4.f)
	{
		bNetVerifyKeyUp = true;
		const FKey MoveKey = HasAuthority() ? EKeys::A : EKeys::D;
		SendVerifyKey(MoveKey, false);
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s KEY %s released"), VerifyRole, *MoveKey.ToString());
		TraceNet(FString::Printf(TEXT("NETVERIFY %s KEY %s released"), VerifyRole, *MoveKey.ToString()));
	}
	if (!bNetVerifyFired && NetVerifyElapsed >= 5.f)
	{
		bNetVerifyFired = true;
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s FIRE KEY pressed"), VerifyRole);
		TraceNet(FString::Printf(TEXT("NETVERIFY %s FIRE KEY pressed"), VerifyRole));
		SendVerifyKey(EKeys::SpaceBar, true);
		SendVerifyKey(EKeys::SpaceBar, false);
	}

	if (NetVerifyLastWave != NetState->Wave)
	{
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s WAVE %d -> %d"), VerifyRole, NetVerifyLastWave, NetState->Wave);
		TraceNet(FString::Printf(TEXT("NETVERIFY %s WAVE %d -> %d"), VerifyRole, NetVerifyLastWave, NetState->Wave));
		NetVerifyLastWave = NetState->Wave;
	}
	if (NetVerifyLastPlayers != NetState->NumPlayers())
	{
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s PLAYERS %d -> %d"),
			VerifyRole, NetVerifyLastPlayers, NetState->NumPlayers());
		TraceNet(FString::Printf(TEXT("NETVERIFY %s PLAYERS %d -> %d"),
			VerifyRole, NetVerifyLastPlayers, NetState->NumPlayers()));
		NetVerifyLastPlayers = NetState->NumPlayers();
	}
	const int32 LevelRows = NetState->Players.Num();
	if (NetVerifyLastLevels.Num() != LevelRows)
	{
		// First snapshot only: a fresh row already has its starting level, so
		// only later rises are reported as replicated level-ups.
		NetVerifyLastLevels.SetNum(LevelRows);
		for (int32 Index = 0; Index < LevelRows; ++Index)
		{
			NetVerifyLastLevels[Index] = NetState->Players[Index].Level;
		}
	}
	for (int32 Index = 0; Index < LevelRows; ++Index)
	{
		const FWS2CoopPlayer& Row = NetState->Players[Index];
		if (Row.Level != NetVerifyLastLevels[Index])
		{
			UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s LEVEL slot=%d %d -> %d xp=%d/%d"),
				VerifyRole, Row.Slot, NetVerifyLastLevels[Index], Row.Level, Row.Xp, Row.XpNext);
			TraceNet(FString::Printf(TEXT("NETVERIFY %s LEVEL slot=%d %d -> %d xp=%d/%d"),
				VerifyRole, Row.Slot, NetVerifyLastLevels[Index], Row.Level, Row.Xp, Row.XpNext));
			NetVerifyLastLevels[Index] = Row.Level;
		}
	}
	NetVerifyStateTimer += DeltaSeconds;
	if (NetVerifyStateTimer >= 2.f)
	{
		NetVerifyStateTimer = 0.f;
		FString Levels;
		for (const FWS2CoopPlayer& Row : NetState->Players)
		{
			Levels += FString::Printf(TEXT("%s%d"), Levels.IsEmpty() ? TEXT("") : TEXT(","), Row.Level);
		}
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s STATE players=%d wave=%d levels=%s kills=%d materials=%d enemies=%d"),
			VerifyRole, NetState->NumPlayers(), NetState->Wave, *Levels, NetState->Kills, NetState->Materials, NetState->AliveEnemies);
		TraceNet(FString::Printf(TEXT("NETVERIFY %s STATE players=%d wave=%d levels=%s kills=%d materials=%d enemies=%d"),
			VerifyRole, NetState->NumPlayers(), NetState->Wave, *Levels, NetState->Kills, NetState->Materials, NetState->AliveEnemies));
	}
	if (NetVerifyLastMaterials != NetState->Materials)
	{
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s MATERIALS %d -> %d"), VerifyRole, NetVerifyLastMaterials, NetState->Materials);
		TraceNet(FString::Printf(TEXT("NETVERIFY %s MATERIALS %d -> %d"), VerifyRole, NetVerifyLastMaterials, NetState->Materials));
		NetVerifyLastMaterials = NetState->Materials;
	}
	if (NetVerifyLastPickups != NetState->PickupsOnFloor)
	{
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s PICKUPS FLOOR %d -> %d"), VerifyRole, NetVerifyLastPickups, NetState->PickupsOnFloor);
		TraceNet(FString::Printf(TEXT("NETVERIFY %s PICKUPS FLOOR %d -> %d"), VerifyRole, NetVerifyLastPickups, NetState->PickupsOnFloor));
		NetVerifyLastPickups = NetState->PickupsOnFloor;
	}
	if (NetVerifyLastAlive != NetState->AliveEnemies)
	{
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s ENEMIES %d -> %d"), VerifyRole, NetVerifyLastAlive, NetState->AliveEnemies);
		TraceNet(FString::Printf(TEXT("NETVERIFY %s ENEMIES %d -> %d"), VerifyRole, NetVerifyLastAlive, NetState->AliveEnemies));
		NetVerifyLastAlive = NetState->AliveEnemies;
	}
	if (NetVerifyLastProjectiles != NetState->Projectiles)
	{
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s PROJECTILES %d -> %d"), VerifyRole, NetVerifyLastProjectiles, NetState->Projectiles);
		TraceNet(FString::Printf(TEXT("NETVERIFY %s PROJECTILES %d -> %d"), VerifyRole, NetVerifyLastProjectiles, NetState->Projectiles));
		NetVerifyLastProjectiles = NetState->Projectiles;
	}
	if (!HasAuthority() && !bNetVerifyOtherMoved && GetWorld())
	{
		AWS2PlayerPawn* LocalPawn = Cast<AWS2PlayerPawn>(GetPawn());
		if (!LocalPawn)
		{
			return;
		}
		for (TActorIterator<AWS2PlayerPawn> It(GetWorld()); It; ++It)
		{
			AWS2PlayerPawn* Other = *It;
			if (!Other || Other == LocalPawn || Other->IsLocallyControlled())
			{
				continue;
			}
			if (!NetVerifyOtherPawn.IsValid())
			{
				NetVerifyOtherPawn = Other;
				NetVerifyOtherStart = Other->GetActorLocation();
				if (!bNetVerifyHostSeen)
				{
					bNetVerifyHostSeen = true;
					UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY CLIENT HOST VISIBLE pawn=%s pos=%s"),
						*Other->GetName(), *Other->GetActorLocation().ToCompactString());
					TraceNet(FString::Printf(TEXT("NETVERIFY CLIENT HOST VISIBLE pawn=%s pos=%s"),
						*Other->GetName(), *Other->GetActorLocation().ToCompactString()));
				}
				continue;
			}
			if (Other == NetVerifyOtherPawn.Get() &&
				FVector::Dist2D(Other->GetActorLocation(), NetVerifyOtherStart) > 80.f)
			{
				bNetVerifyOtherMoved = true;
				UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY CLIENT HOST MOVED pawn=%s distance=%.0f pos=%s"),
					*Other->GetName(), FVector::Dist2D(Other->GetActorLocation(), NetVerifyOtherStart),
					*Other->GetActorLocation().ToCompactString());
				TraceNet(FString::Printf(TEXT("NETVERIFY CLIENT HOST MOVED pawn=%s distance=%.0f pos=%s"),
					*Other->GetName(), FVector::Dist2D(Other->GetActorLocation(), NetVerifyOtherStart),
					*Other->GetActorLocation().ToCompactString()));
			}
		}
	}
	if (!HasAuthority() && !bNetVerifyLocalProbe && NetVerifyElapsed >= 6.f)
	{
		bNetVerifyLocalProbe = true;
		if (const AWS2PlayerPawn* Local = Cast<AWS2PlayerPawn>(GetPawn()))
		{
			UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY CLIENT LOCAL PROBE pawn=%s local=%d pos=%s start=%s"),
				*Local->GetName(), Local->IsLocallyControlled() ? 1 : 0,
				*Local->GetActorLocation().ToCompactString(), *Local->NetVerifyStartLocation.ToCompactString());
			TraceNet(FString::Printf(TEXT("NETVERIFY CLIENT LOCAL PROBE pawn=%s local=%d pos=%s start=%s"),
				*Local->GetName(), Local->IsLocallyControlled() ? 1 : 0,
				*Local->GetActorLocation().ToCompactString(), *Local->NetVerifyStartLocation.ToCompactString()));
		}
	}

	if (!bNetVerifyQuit && NetVerifyElapsed >= NetVerifyWindow)
	{
		bNetVerifyQuit = true;
		int32 MaxLevel = 1;
		for (const FWS2CoopPlayer& Row : NetState->Players)
		{
			MaxLevel = FMath::Max(MaxLevel, Row.Level);
		}
		const int32 PeakPlayers = FMath::Max(NetVerifyPeakPlayers, NetState->NumPlayers());
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s COMPLETE players=%d playersNow=%d wave=%d maxLevel=%d materials=%d pickups=%d enemies=%d"),
			VerifyRole, PeakPlayers, NetState->NumPlayers(), NetState->Wave, MaxLevel, NetState->Materials, NetState->PickupsOnFloor, NetState->AliveEnemies);
		TraceNet(FString::Printf(TEXT("NETVERIFY %s COMPLETE players=%d playersNow=%d wave=%d maxLevel=%d materials=%d pickups=%d enemies=%d"),
			VerifyRole, PeakPlayers, NetState->NumPlayers(), NetState->Wave, MaxLevel, NetState->Materials, NetState->PickupsOnFloor, NetState->AliveEnemies));
		// Self-verdict for a cooperative proof role: a peer had to join this
		// session and the shared run had to advance past wave 1. The runner
		// requires exactly this marker on both sides, so a role that merely
		// started alone cannot be mistaken for a passing co-op session.
		if (bNetVerifyRequirePeer)
		{
			const bool bCoopPass = PeakPlayers >= 2 && NetState->Wave >= 2;
			UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY %s RESULT %s reason=%s players=%d wave=%d maxLevel=%d"),
				VerifyRole, bCoopPass ? TEXT("PASS") : TEXT("FAIL"),
				bCoopPass ? TEXT("peer_joined") : TEXT("incomplete"),
				PeakPlayers, NetState->Wave, MaxLevel);
			TraceNet(FString::Printf(TEXT("NETVERIFY %s RESULT %s reason=%s players=%d wave=%d maxLevel=%d"),
				VerifyRole, bCoopPass ? TEXT("PASS") : TEXT("FAIL"),
				bCoopPass ? TEXT("peer_joined") : TEXT("incomplete"),
				PeakPlayers, NetState->Wave, MaxLevel));
		}
		StopLanDiscovery();
		StopLanBeacon();
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	}
}

void AWS2PlayerController::UpdatePauseVerify()
{
	if (!bPauseVerify)
	{
		return;
	}
	const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	const double Now = FPlatformTime::Seconds();
	if (PauseVerifyStage == 0)
	{
		if (!NetState || !NetState->bRunStarted || bMenuVisible || !GetPawn())
		{
			return;
		}
		if (PauseVerifyWall <= 0.0)
		{
			PauseVerifyWall = Now;
			return;
		}
		if (Now - PauseVerifyWall < 2.0)
		{
			return;
		}
		PauseVerifyLocation = GetPawn()->GetActorLocation();
		PauseVerifyWorldTime = GetWorld()->GetTimeSeconds();
		PauseVerifyWaveTime = NetState->WaveTimeLeft;
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY PAUSE before world=%.3f waveTime=%.3f loc=%s"),
			PauseVerifyWorldTime, PauseVerifyWaveTime, *PauseVerifyLocation.ToCompactString());
		TraceNet(FString::Printf(TEXT("NETVERIFY PAUSE before world=%.3f waveTime=%.3f loc=%s"),
			PauseVerifyWorldTime, PauseVerifyWaveTime, *PauseVerifyLocation.ToCompactString()));
		TogglePause();
		PauseVerifyStage = 1;
		PauseVerifyWall = Now;
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY PAUSE set paused=%d"), UGameplayStatics::IsGamePaused(this) ? 1 : 0);
		TraceNet(FString::Printf(TEXT("NETVERIFY PAUSE set paused=%d"), UGameplayStatics::IsGamePaused(this) ? 1 : 0));
		return;
	}

	if (PauseVerifyStage == 1 && Now - PauseVerifyWall >= 1.5)
	{
		const FVector CurrentLocation = GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector;
		const float CurrentWorld = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
		const float LocationDelta = FVector::Dist(CurrentLocation, PauseVerifyLocation);
		const float WorldDelta = CurrentWorld - PauseVerifyWorldTime;
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY PAUSE HOLD paused=%d locDelta=%.3f worldDelta=%.3f"),
			UGameplayStatics::IsGamePaused(this) ? 1 : 0, LocationDelta, WorldDelta);
		TraceNet(FString::Printf(TEXT("NETVERIFY PAUSE HOLD paused=%d locDelta=%.3f worldDelta=%.3f"),
			UGameplayStatics::IsGamePaused(this) ? 1 : 0, LocationDelta, WorldDelta));
		const bool bHeld = UGameplayStatics::IsGamePaused(this) && LocationDelta < 0.01f && WorldDelta < 0.01f;
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY PAUSE RESULT hold=%s"), bHeld ? TEXT("PASS") : TEXT("FAIL"));
		TraceNet(FString::Printf(TEXT("NETVERIFY PAUSE RESULT hold=%s"), bHeld ? TEXT("PASS") : TEXT("FAIL")));
		HidePause();
		PauseVerifyStage = 2;
		PauseVerifyWall = Now;
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY PAUSE resume paused=%d"), UGameplayStatics::IsGamePaused(this) ? 1 : 0);
		TraceNet(FString::Printf(TEXT("NETVERIFY PAUSE resume paused=%d"), UGameplayStatics::IsGamePaused(this) ? 1 : 0));
		return;
	}

	if (PauseVerifyStage == 2 && Now - PauseVerifyWall >= 0.75)
	{
		const float CurrentWorld = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
		const float WorldDelta = CurrentWorld - PauseVerifyWorldTime;
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY PAUSE AFTER RESUME worldDelta=%.3f paused=%d"),
			WorldDelta, UGameplayStatics::IsGamePaused(this) ? 1 : 0);
		TraceNet(FString::Printf(TEXT("NETVERIFY PAUSE AFTER RESUME worldDelta=%.3f paused=%d"),
			WorldDelta, UGameplayStatics::IsGamePaused(this) ? 1 : 0));
		UE_LOG(LogWS2Net, Display, TEXT("NETVERIFY PAUSE RESULT resume=%s"), WorldDelta > 0.1f ? TEXT("PASS") : TEXT("FAIL"));
		TraceNet(FString::Printf(TEXT("NETVERIFY PAUSE RESULT resume=%s"), WorldDelta > 0.1f ? TEXT("PASS") : TEXT("FAIL")));
		PauseVerifyStage = 3;
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	}
}

void AWS2PlayerController::UpdateFocusPauseProof()
{
	if (!bFocusPauseProof)
	{
		return;
	}
	AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
	AWS2PlayerPawn* ProofPawn = GetPawn<AWS2PlayerPawn>();
	const double Now = FPlatformTime::Seconds();
	const auto LogProof = [this](const FString& Line)
	{
		UE_LOG(LogWS2Net, Display, TEXT("%s"), *Line);
		TraceNet(Line);
	};
	const auto FindCrowd = [this]() -> const AWS2Crowd*
	{
		const TActorIterator<AWS2Crowd> It(GetWorld());
		if (It)
		{
			return *It;
		}
		return nullptr;
	};
	const auto FindEnemy = [](const AWS2Crowd* Crowd, uint64 Life) -> const AWS2Crowd::FEnemy*
	{
		if (!Crowd)
		{
			return nullptr;
		}
		for (const AWS2Crowd::FEnemy& Enemy : Crowd->GetEnemies())
		{
			if (Enemy.bAlive && Enemy.Life == Life)
			{
				return &Enemy;
			}
		}
		return nullptr;
	};

	if (FocusPauseProofStage == 0)
	{
		if (!NetState || !NetState->bRunStarted || NetState->Outcome != EWS2RunOutcome::InProgress
			|| bMenuVisible || PauseWidget.IsValid() || !ProofPawn || ProofPawn->Hp <= 0.f)
		{
			return;
		}
		if (NetState->AliveEnemies < 3 || NetState->WaveTimeLeft <= 12.f)
		{
			FocusPauseProofWall = 0.0;
			return;
		}
		if (FocusPauseProofWall <= 0.0)
		{
			FocusPauseProofWall = Now;
			return;
		}
		if (Now - FocusPauseProofWall < 2.0)
		{
			return;
		}
		const AWS2Crowd* Crowd = FindCrowd();
		const AWS2Crowd::FEnemy* Anchor = nullptr;
		const AWS2Crowd::FEnemy* Fallback = nullptr;
		if (Crowd)
		{
			for (const AWS2Crowd::FEnemy& Enemy : Crowd->GetEnemies())
			{
				if (!Enemy.bAlive)
				{
					continue;
				}
				if (!Fallback)
				{
					Fallback = &Enemy;
				}
				if (!Enemy.bBoss && Enemy.Speed > 0.f)
				{
					Anchor = &Enemy;
					break;
				}
			}
		}
		if (!Anchor)
		{
			Anchor = Fallback;
		}
		if (!Anchor)
		{
			FocusPauseProofWall = 0.0;
			return;
		}
		FocusPauseProofWorld = GetWorld()->GetTimeSeconds();
		FocusPauseProofWaveTime = NetState->WaveTimeLeft;
		FocusPauseProofWave = NetState->Wave;
		FocusPauseProofPawn = ProofPawn->GetActorLocation();
		FocusPauseProofHp = ProofPawn->Hp;
		FocusPauseProofAlive = NetState->AliveEnemies;
		FocusPauseProofKills = NetState->Kills;
		FocusPauseProofEnemyLife = Anchor->Life;
		FocusPauseProofEnemyPos = Anchor->Pos;
		FocusPauseProofEnemyHp = Anchor->Hp;
		LogProof(FString::Printf(
			TEXT("FOCUSPAUSE BASELINE world=%.3f wave=%d waveTime=%.3f hp=%.2f alive=%d kills=%d pawn=%s enemy=(%.1f,%.1f) enemyHp=%.2f"),
			FocusPauseProofWorld, FocusPauseProofWave, FocusPauseProofWaveTime, FocusPauseProofHp,
			FocusPauseProofAlive, FocusPauseProofKills, *FocusPauseProofPawn.ToCompactString(),
			FocusPauseProofEnemyPos.X, FocusPauseProofEnemyPos.Y, FocusPauseProofEnemyHp));
		// Simulate the Android background callback: the app enters the background
		// before the engine suspends the game thread.
		WS2FocusPause::SetForegroundOverrideForProof(0);
		HandleAppBackgrounded();
		LogProof(FString::Printf(TEXT("FOCUSPAUSE BACKGROUND paused=%d widget=%d focusLoss=%d appCallback=%d"),
			UGameplayStatics::IsGamePaused(this) ? 1 : 0, PauseWidget.IsValid() ? 1 : 0,
			bPausedForFocusLoss ? 1 : 0, bPausedByAppBackground ? 1 : 0));
		FocusPauseProofBackgroundWall = Now;
		FocusPauseProofStage = 1;
		return;
	}

	if (FocusPauseProofStage == 1)
	{
		if (Now - FocusPauseProofBackgroundWall < 0.25)
		{
			return;
		}
		const AWS2Crowd::FEnemy* Anchor = FindEnemy(FindCrowd(), FocusPauseProofEnemyLife);
		FocusPauseProofHoldWall = Now;
		FocusPauseProofHoldWorld = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
		FocusPauseProofHoldWaveTime = NetState ? NetState->WaveTimeLeft : 0.f;
		FocusPauseProofHoldPawn = ProofPawn ? ProofPawn->GetActorLocation() : FVector::ZeroVector;
		FocusPauseProofHoldHp = ProofPawn ? ProofPawn->Hp : 0.f;
		FocusPauseProofHoldAlive = NetState ? NetState->AliveEnemies : -1;
		FocusPauseProofHoldKills = NetState ? NetState->Kills : -1;
		FocusPauseProofHoldEnemyPos = Anchor ? Anchor->Pos : FVector2D::ZeroVector;
		FocusPauseProofHoldEnemyHp = Anchor ? Anchor->Hp : 0.f;
		FocusPauseProofHoldEnemySeen = Anchor != nullptr;
		LogProof(FString::Printf(
			TEXT("FOCUSPAUSE SETTLED paused=%d widget=%d focusLoss=%d appCallback=%d world=%.3f waveTime=%.3f hp=%.2f alive=%d kills=%d enemy=(%.1f,%.1f) enemySeen=%d"),
			UGameplayStatics::IsGamePaused(this) ? 1 : 0, PauseWidget.IsValid() ? 1 : 0, bPausedForFocusLoss ? 1 : 0,
			bPausedByAppBackground ? 1 : 0, FocusPauseProofHoldWorld, FocusPauseProofHoldWaveTime, FocusPauseProofHoldHp,
			FocusPauseProofHoldAlive, FocusPauseProofHoldKills, FocusPauseProofHoldEnemyPos.X, FocusPauseProofHoldEnemyPos.Y,
			Anchor ? 1 : 0));
		FocusPauseProofStage = 2;
		return;
	}

	if (FocusPauseProofStage == 2)
	{
		if (Now - FocusPauseProofHoldWall < 4.0)
		{
			return;
		}
		const float WorldDelta = GetWorld() ? GetWorld()->GetTimeSeconds() - FocusPauseProofHoldWorld : 99.f;
		const float WaveDelta = NetState ? FMath::Abs(NetState->WaveTimeLeft - FocusPauseProofHoldWaveTime) : 99.f;
		const float PawnDelta = ProofPawn ? static_cast<float>(FVector::Dist(ProofPawn->GetActorLocation(), FocusPauseProofHoldPawn)) : 99.f;
		const float HpDelta = ProofPawn ? FMath::Abs(ProofPawn->Hp - FocusPauseProofHoldHp) : 99.f;
		const AWS2Crowd::FEnemy* Anchor = FindEnemy(FindCrowd(), FocusPauseProofEnemyLife);
		const float EnemyDelta = Anchor ? static_cast<float>(FVector2D::Distance(Anchor->Pos, FocusPauseProofHoldEnemyPos)) : -1.f;
		const float EnemyHpDelta = Anchor ? FMath::Abs(Anchor->Hp - FocusPauseProofHoldEnemyHp) : 99.f;
		const bool bPausedNow = UGameplayStatics::IsGamePaused(this);
		const bool bHoldPaused = bPausedNow && PauseWidget.IsValid() && bPausedForFocusLoss && bPausedByAppBackground
			&& ProofPawn && ProofPawn->Hp > 0.f;
		// The pause applies from the next frame on; one transition frame can
		// still tick. The settled snapshot is taken after that frame.
		const bool bHoldStartFrozen = FMath::Abs(FocusPauseProofHoldWorld - FocusPauseProofWorld) < 0.01f
			&& FMath::Abs(FocusPauseProofHoldWaveTime - FocusPauseProofWaveTime) < 0.01f
			&& FVector::Dist(FocusPauseProofHoldPawn, FocusPauseProofPawn) < 0.01f
			&& FMath::Abs(FocusPauseProofHoldHp - FocusPauseProofHp) < 0.01f;
		const bool bHoldFrozen = WorldDelta < 0.01f && WaveDelta < 0.01f && PawnDelta < 0.01f
			&& HpDelta < 0.01f && FocusPauseProofHoldEnemySeen && EnemyDelta >= 0.f && EnemyDelta < 0.01f
			&& EnemyHpDelta < 0.01f && NetState && NetState->AliveEnemies == FocusPauseProofHoldAlive
			&& NetState->Kills == FocusPauseProofHoldKills;
		FocusPauseProofHoldOk = bHoldPaused && bHoldStartFrozen && bHoldFrozen;
		LogProof(FString::Printf(
			TEXT("FOCUSPAUSE HOLD paused=%d widget=%d focusLoss=%d appCallback=%d worldDelta=%.3f waveDelta=%.3f pawnDelta=%.3f enemyDelta=%.3f hpDelta=%.3f enemyHpDelta=%.3f alive=%d kills=%d enemySeen=%d startFrozen=%d"),
			bPausedNow ? 1 : 0, PauseWidget.IsValid() ? 1 : 0, bPausedForFocusLoss ? 1 : 0,
			bPausedByAppBackground ? 1 : 0, WorldDelta, WaveDelta, PawnDelta, EnemyDelta, HpDelta, EnemyHpDelta,
			NetState ? NetState->AliveEnemies : -1, NetState ? NetState->Kills : -1, Anchor ? 1 : 0, bHoldStartFrozen ? 1 : 0));
		LogProof(FString::Printf(TEXT("FOCUSPAUSE HOLD RESULT hold=%s"), FocusPauseProofHoldOk ? TEXT("PASS") : TEXT("FAIL")));
		// App returns to the foreground: the engine fires the foreground callback.
		WS2FocusPause::SetForegroundOverrideForProof(1);
		HandleAppForegrounded();
		FocusPauseProofResumeWall = Now;
		LogProof(FString::Printf(TEXT("FOCUSPAUSE FOREGROUND paused=%d widget=%d focusLoss=%d"),
			UGameplayStatics::IsGamePaused(this) ? 1 : 0, PauseWidget.IsValid() ? 1 : 0, bPausedForFocusLoss ? 1 : 0));
		FocusPauseProofStage = 3;
		return;
	}

	if (FocusPauseProofStage == 3)
	{
		if (Now - FocusPauseProofResumeWall < 1.4)
		{
			return;
		}
		const double PostResumeElapsed = Now - FocusPauseProofResumeWall;
		const float CurrentWorld = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
		const float WorldDelta = CurrentWorld - FocusPauseProofWorld;
		const float WaveDecrease = NetState ? FocusPauseProofWaveTime - NetState->WaveTimeLeft : 0.f;
		const bool bResumed = !UGameplayStatics::IsGamePaused(this) && !PauseWidget.IsValid() && !bPausedForFocusLoss
			&& !bPausedByAppBackground;
		const bool bAlive = ProofPawn && ProofPawn->Hp > 0.f && NetState && NetState->Outcome == EWS2RunOutcome::InProgress;
		const AWS2Crowd::FEnemy* Anchor = FindEnemy(FindCrowd(), FocusPauseProofEnemyLife);
		const float EnemyDelta = Anchor ? static_cast<float>(FVector2D::Distance(Anchor->Pos, FocusPauseProofHoldEnemyPos)) : -1.f;
		const bool bEnemiesActive = EnemyDelta > 0.05f
			|| (NetState && (NetState->Kills != FocusPauseProofHoldKills || NetState->AliveEnemies != FocusPauseProofHoldAlive));
		const bool bWorldAdvanced = WorldDelta > 0.4f && WorldDelta <= PostResumeElapsed + 0.75f;
		const bool bWaveAdvanced = NetState && NetState->Wave == FocusPauseProofWave
			&& WaveDecrease > 0.2f && WaveDecrease <= PostResumeElapsed + 0.75f;
		FocusPauseProofResumeOk = bResumed && bAlive && bEnemiesActive && bWorldAdvanced && bWaveAdvanced;
		LogProof(FString::Printf(
			TEXT("FOCUSPAUSE RESUME paused=%d widget=%d focusLoss=%d worldDelta=%.3f postResume=%.3f waveDecrease=%.3f enemyDelta=%.3f enemySeen=%d hp=%.2f alive=%d kills=%d"),
			UGameplayStatics::IsGamePaused(this) ? 1 : 0, PauseWidget.IsValid() ? 1 : 0, bPausedForFocusLoss ? 1 : 0,
			WorldDelta, PostResumeElapsed, WaveDecrease, EnemyDelta, Anchor ? 1 : 0,
			ProofPawn ? ProofPawn->Hp : 0.f, NetState ? NetState->AliveEnemies : -1, NetState ? NetState->Kills : -1));
		LogProof(FString::Printf(TEXT("FOCUSPAUSE RESUME RESULT resume=%s"), FocusPauseProofResumeOk ? TEXT("PASS") : TEXT("FAIL")));
		// Desktop path: a lost window focus is found by polling in TickFocusPause.
		FocusPauseProofPollWorld = CurrentWorld;
		WS2FocusPause::SetForegroundOverrideForProof(0);
		FocusPauseProofPollLossWall = Now;
		LogProof(TEXT("FOCUSPAUSE POLL LOSS override=background"));
		FocusPauseProofStage = 4;
		return;
	}

	if (FocusPauseProofStage == 4)
	{
		if (Now - FocusPauseProofPollLossWall < 1.0)
		{
			return;
		}
		const float PollWorldDelta = (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f) - FocusPauseProofPollWorld;
		const bool bPollPaused = UGameplayStatics::IsGamePaused(this) && PauseWidget.IsValid()
			&& bPausedForFocusLoss && !bPausedByAppBackground;
		const bool bPollFrozen = PollWorldDelta < 0.5f;
		FocusPauseProofPollOk = bPollPaused && bPollFrozen;
		LogProof(FString::Printf(
			TEXT("FOCUSPAUSE POLL HOLD paused=%d widget=%d focusLoss=%d appCallback=%d worldDelta=%.3f result=%s"),
			UGameplayStatics::IsGamePaused(this) ? 1 : 0, PauseWidget.IsValid() ? 1 : 0,
			bPausedForFocusLoss ? 1 : 0, bPausedByAppBackground ? 1 : 0, PollWorldDelta,
			FocusPauseProofPollOk ? TEXT("PASS") : TEXT("FAIL")));
		WS2FocusPause::SetForegroundOverrideForProof(1);
		FocusPauseProofPollResumeWall = Now;
		FocusPauseProofPollResumeWorld = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
		FocusPauseProofStage = 5;
		return;
	}

	if (FocusPauseProofStage == 5)
	{
		if (Now - FocusPauseProofPollResumeWall < 1.0)
		{
			return;
		}
		const double PostPollElapsed = Now - FocusPauseProofPollResumeWall;
		const float PollResumeDelta = (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f) - FocusPauseProofPollResumeWorld;
		const bool bPollResumed = !UGameplayStatics::IsGamePaused(this) && !PauseWidget.IsValid() && !bPausedForFocusLoss;
		const bool bPollAdvanced = PollResumeDelta > 0.3f && PollResumeDelta <= PostPollElapsed + 0.75f;
		FocusPauseProofPollOk = FocusPauseProofPollOk && bPollResumed && bPollAdvanced;
		const bool bPass = FocusPauseProofHoldOk && FocusPauseProofResumeOk && FocusPauseProofPollOk;
		LogProof(FString::Printf(TEXT("FOCUSPAUSE POLL RESUME paused=%d widget=%d worldDelta=%.3f result=%s"),
			UGameplayStatics::IsGamePaused(this) ? 1 : 0, PauseWidget.IsValid() ? 1 : 0, PollResumeDelta,
			FocusPauseProofPollOk ? TEXT("PASS") : TEXT("FAIL")));
		LogProof(FString::Printf(TEXT("FOCUSPAUSE RESULT %s hold=%s resume=%s poll=%s"),
			bPass ? TEXT("PASS") : TEXT("FAIL"), FocusPauseProofHoldOk ? TEXT("PASS") : TEXT("FAIL"),
			FocusPauseProofResumeOk ? TEXT("PASS") : TEXT("FAIL"), FocusPauseProofPollOk ? TEXT("PASS") : TEXT("FAIL")));
		WS2FocusPause::SetForegroundOverrideForProof(-1);
		FocusPauseProofStage = 6;
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	}
}

void AWS2PlayerController::StartSolo(const FString& HeroId, const FString& ArenaId, bool bResume,
	EWS2RunMode Mode, int32 Seed)
{
	StopLanDiscovery();
	if (UWS2RelaySubsystem* Relay = GetRelaySubsystem())
	{
		Relay->StopHost();
		Relay->StopJoin();
	}
	PendingRelayHostHero.Reset();
	PendingRelayHostArena.Reset();
	PendingRelayJoinHero.Reset();
	HideMenu();
	if (!HasAuthority())
	{
		ServerStartRun();
		return;
	}

	if (UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient())
	{
		Reconnect->Clear();
	}
	FString ModeOptions;
	if (Mode != EWS2RunMode::Standard)
	{
		ModeOptions = FString::Printf(TEXT("?ws2mode=%s"), WS2RunModes::ModeOption(Mode));
		if (Seed != 0 || Mode == EWS2RunMode::Daily)
		{
			ModeOptions += FString::Printf(TEXT("?ws2seed=%d"), Seed != 0 ? Seed : WS2RunModes::DailySeedForUtcNow());
		}
		TraceNet(FString::Printf(TEXT("STARTUP runmode=%s seed=%d hero=%s arena=%s"),
			WS2RunModes::ModeOption(Mode), Seed, *HeroId, *ArenaId));
	}
	// Reload the arena with the lobby's choice. This also keeps solo and LAN
	// hosting on the same initialization path, so hero and arena cannot diverge.
	const int32 ThreatTier = SelectedThreatTier();
	const FString ThreatOptions = ThreatTier > 0
		? FString::Printf(TEXT("?ws2threat=%s"), WS2Mastery::ThreatOption(ThreatTier)) : FString();
	const FString Options = FString::Printf(TEXT("autostart=1?arena=%s?hero=%s%s%s%s%s%s"),
		*ArenaId, *HeroId, bResume ? TEXT("?ws2resume=1") : TEXT(""),
		bSelectedBrandmauer ? TEXT("?ws2theme=brandmauer") : TEXT(""),
		WeaponFusionPreference() ? TEXT("?ws2fusion=1") : TEXT(""), *ModeOptions, *ThreatOptions);
	UGameplayStatics::OpenLevel(this, FName(TEXT("L_Arena")), true, Options);
}

void AWS2PlayerController::WS2Start()
{
	if (HasAuthority() && GetNetMode() == NM_Standalone)
	{
		StartSolo(TEXT("leonidas"), TEXT("kurpark"));
	}
	else
	{
		ServerStartRun();
	}
}

void AWS2PlayerController::ShowRelayFallbackMessage(const FString& Reason)
{
	const FString Clean = Reason.IsEmpty() ? FString(TEXT("Relay nicht verfügbar.")) : Reason;
	TraceNet(FString::Printf(TEXT("RELAY FALLBACK %s"), *Clean));
	UE_LOG(LogWS2Net, Display, TEXT("RELAY fallback: %s"), *Clean);
	if (const TSharedPtr<FWS2LobbyModel> Lobby = GCurrentLobby.Pin())
	{
		Lobby->Message = FString::Printf(
			TEXT("Internet-Koop über Relay nicht verfügbar: %s\nFallback: LAN-Partie eröffnen, im LAN suchen oder offline spielen."), *Clean);
		RefreshLobbyRelayStatus(GetWorld(), Lobby);
	}
}

void AWS2PlayerController::HostRelay(const FString& HeroId, const FString& ArenaId)
{
	if (!HasAuthority())
	{
		return;
	}
	const WS2NetRelay::FRelaySettings Settings = ResolveConfiguredRelay();
	FString RelayHost;
	int32 RelayPort = 0;
	if (!Settings.bValid || !WS2NetRelay::ParseRelayEndpoint(Settings.ConnectionServer, RelayHost, RelayPort))
	{
		ShowRelayFallbackMessage(TEXT("Relay-Server ist ungültig. Eigene Relay-Felder leeren (Standard-Relay verwenden) oder gültiges host:port eintragen."));
		return;
	}
	UWS2RelaySubsystem* Relay = GetRelaySubsystem();
	if (!Relay)
	{
		ShowRelayFallbackMessage(TEXT("Relay-Dienst im Spiel nicht verfügbar."));
		return;
	}
	const uint32 Seed = static_cast<uint32>(FPlatformTime::Cycles64() ^ static_cast<uint64>(FDateTime::UtcNow().GetTicks()));
	const FString Code = WS2NetRelay::GenerateCode(Seed);
	FString Error;
	if (!Relay->StartHost(Settings.ConnectionServer, Settings.PublicServer, Code, RelayHostProxyPort(), LanGamePort, Error, Settings.bStandard))
	{
		ShowRelayFallbackMessage(Error);
		return;
	}
	PendingRelayHostHero = HeroId;
	PendingRelayHostArena = ArenaId;
	PendingRelayJoinHero.Reset();
	PendingRelayDeadline = FPlatformTime::Seconds() + 6.0;
	LastRelayNotice.Reset();
	TraceNet(FString::Printf(TEXT("RELAY HOST start code=%s relay=%s public=%s proxyPort=%d standard=%d"), *Code, *Relay->GetLastRelayServer(), *Relay->GetLastPublicRelayServer(), Relay->GetHostProxyPort(), Settings.bStandard ? 1 : 0));
	if (const TSharedPtr<FWS2LobbyModel> Lobby = GCurrentLobby.Pin())
	{
		Lobby->Message = Settings.bStandard
			? FString::Printf(TEXT("Standard-Relay-Registrierung läuft (Code %s, Relay %s). LAN und eigener Relay bleiben verfügbar."), *Code, *Relay->GetLastPublicRelayServer())
			: FString::Printf(TEXT("Relay-Registrierung läuft (Code %s, eigener Relay %s). LAN/Offline bleibt verfügbar."), *Code, *Relay->GetLastPublicRelayServer());
		RefreshLobbyRelayStatus(GetWorld(), Lobby);
	}
}

bool AWS2PlayerController::BeginRelayJoin(const FString& RelayHost, int32 RelayPort, const FString& Code, const FString& HeroId, bool bStandard)
{
	const FString Server = FString::Printf(TEXT("%s:%d"), *RelayHost, RelayPort);
	UWS2RelaySubsystem* Relay = GetRelaySubsystem();
	if (!Relay)
	{
		ShowRelayFallbackMessage(TEXT("Relay-Dienst im Spiel nicht verfügbar."));
		return false;
	}
	FString Error;
	if (!Relay->StartJoin(Server, Code, RelayFirstLocalPort, Error, bStandard))
	{
		ShowRelayFallbackMessage(Error);
		return false;
	}
	PendingRelayJoinHero = HeroId;
	PendingRelayHostHero.Reset();
	PendingRelayHostArena.Reset();
	PendingRelayDeadline = FPlatformTime::Seconds() + 6.5;
	LastRelayNotice.Reset();
	TraceNet(FString::Printf(TEXT("RELAY JOIN start code=%s relay=%s localPort=%d standard=%d"), *Code, *Server, Relay->GetJoinLocalPort(), bStandard ? 1 : 0));
	if (const TSharedPtr<FWS2LobbyModel> Lobby = GCurrentLobby.Pin())
	{
		Lobby->Message = bStandard
			? FString::Printf(TEXT("Verbinde über Standard-Relay %s mit Code %s … (LAN und eigener Relay bleiben verfügbar)"), *Server, *Code)
			: FString::Printf(TEXT("Verbinde über Relay %s mit Code %s … (LAN/Offline bleibt verfügbar)"), *Server, *Code);
		RefreshLobbyRelayStatus(GetWorld(), Lobby);
	}
	return true;
}

void AWS2PlayerController::TickRelaySession(float)
{
	UWS2RelaySubsystem* Relay = GetRelaySubsystem();
	if (!Relay)
	{
		return;
	}
	if (const TSharedPtr<FWS2LobbyModel> Lobby = GCurrentLobby.Pin())
	{
		if (bMenuVisible)
		{
			RefreshLobbyRelayStatus(GetWorld(), Lobby);
		}
	}
	const double Now = FPlatformTime::Seconds();
	if (!PendingRelayHostHero.IsEmpty())
	{
		if (Relay->IsHostRegistered())
		{
			const FString Hero = PendingRelayHostHero;
			const FString Arena = PendingRelayHostArena;
			PendingRelayHostHero.Reset();
			PendingRelayHostArena.Reset();
			TraceNet(FString::Printf(TEXT("RELAY HOST registered code=%s link=%s standard=%d"), *Relay->GetHostCode(), *Relay->GetHostLink(), Relay->IsHostStandard() ? 1 : 0));
			bKeepRelayHostOnHostLan = true;
			HostLan(Hero, Arena.IsEmpty() ? FString(TEXT("kurpark")) : Arena);
		}
		else if (Relay->HasHostFailed() || Now > PendingRelayDeadline)
		{
			const FString Error = (Relay->HasHostFailed() && !Relay->GetHostError().IsEmpty())
				? Relay->GetHostError() : FString(TEXT("Relay hat nicht rechtzeitig geantwortet."));
			Relay->StopHost();
			PendingRelayHostHero.Reset();
			PendingRelayHostArena.Reset();
			ShowRelayFallbackMessage(Error);
		}
	}
	if (!PendingRelayJoinHero.IsEmpty())
	{
		if (Relay->IsJoinConnected())
		{
			const FString Hero = PendingRelayJoinHero;
			PendingRelayJoinHero.Reset();
			const FString Target = FString::Printf(TEXT("127.0.0.1:%d"), Relay->GetJoinLocalPort());
			TraceNet(FString::Printf(TEXT("RELAY JOIN connected code=%s target=%s standard=%d"), *Relay->GetJoinCode(), *Target, Relay->IsJoinStandard() ? 1 : 0));
			JoinLan(Target, Hero);
		}
		else if (Relay->HasJoinFailed() || Now > PendingRelayDeadline)
		{
			const FString Error = (Relay->HasJoinFailed() && !Relay->GetJoinError().IsEmpty())
				? Relay->GetJoinError() : FString(TEXT("Relay hat nicht rechtzeitig geantwortet."));
			Relay->StopJoin();
			PendingRelayJoinHero.Reset();
			ShowRelayFallbackMessage(Error);
		}
	}
	const FString Notice = Relay->GetNotice();
	if (!Notice.IsEmpty())
	{
		if (Notice != LastRelayNotice)
		{
			LastRelayNotice = Notice;
			TraceNet(FString::Printf(TEXT("RELAY NOTICE %s"), *Notice));
			UE_LOG(LogWS2Net, Display, TEXT("RELAY notice: %s"), *Notice);
			if (const TSharedPtr<FWS2LobbyModel> Lobby = GCurrentLobby.Pin())
			{
				Lobby->Message = FString::Printf(TEXT("%s\nLAN/Offline und eigener Relay bleiben verfügbar."), *Notice);
				RefreshLobbyRelayStatus(GetWorld(), Lobby);
			}
		}
	}
	else
	{
		LastRelayNotice.Reset();
	}
}

void AWS2PlayerController::HostLan(const FString& HeroId, const FString& ArenaId)
{
	if (!HasAuthority())
	{
		return;
	}
	if (UWS2RelaySubsystem* Relay = GetRelaySubsystem())
	{
		if (!bKeepRelayHostOnHostLan)
		{
			Relay->StopHost();
		}
		Relay->StopJoin();
	}
	bKeepRelayHostOnHostLan = false;
	PendingRelayHostHero.Reset();
	PendingRelayHostArena.Reset();
	PendingRelayJoinHero.Reset();
	if (UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient())
	{
		Reconnect->Clear();
	}
	if (MenuWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
	}
	MenuWidget.Reset();
	bMenuVisible = false;

	FString BindAddress;
	if (!FParse::Value(FCommandLine::Get(), TEXT("multihome="), BindAddress) || BindAddress.IsEmpty())
	{
		BindAddress = TEXT("0.0.0.0");
	}
	bool bLanLobbyProofRequested = false;
#if !UE_BUILD_SHIPPING
	bLanLobbyProofRequested = WS2LanLobbyNetProof::IsRequested();
#endif
	const bool bLanShotProof = WS2_PROOF_FLAG("ws2lanshotproof");
	if (bLanLobbyProofRequested || bLanShotProof)
	{
		int32 ProofPort = 0;
		if (BindAddress != TEXT("127.0.0.1") || !FParse::Value(FCommandLine::Get(), TEXT("Port="), ProofPort) ||
			ProofPort < 1024 || ProofPort > 65535 || ProofPort == 7777 || ProofPort == 7779)
		{
			WS2PackageTrace::Write(WS2_PROOF_TEXT(TEXT("LOBBYPROOF FAIL unsafe_host_configuration"), TEXT("")));
			return;
		}
		WS2PackageTrace::Write(FString::Printf(WS2_PROOF_TEXT(TEXT("LOBBYPROOF HOST_CONFIG bind=127.0.0.1 port=%d beacon=off"), TEXT("%d")), ProofPort));
	}
	else
	{
		UE_LOG(LogWS2Net, Display, TEXT("LAN host bind=%s:7777 local=%s:7777"), *BindAddress, *LocalLanAddress());
		WS2PackageTrace::Write(FString::Printf(TEXT("LAN HOST bind=%s:7777 local=%s:7777 arena=%s"),
			*BindAddress, *LocalLanAddress(), *ArenaId));
		StartLanBeacon(ArenaId);
	}

	FString InviteAddress;
	int32 InvitePort = 0;
	LocalLanInviteEndpoint(InviteAddress, InvitePort);
	const FString InviteCode = WS2LanInviteCode::Encode(InviteAddress, InvitePort);
	WS2PackageTrace::Write(FString::Printf(TEXT("LAN INVITE code=%s address=%s:%d"), *InviteCode, *InviteAddress, InvitePort));

	// Existing automated multi-process proofs explicitly opt into the legacy
	// autostart path; ordinary hosted games always wait in the lobby.
	int32 AutomatedHost = 0;
	const bool bRelayHostProof = !bLanLobbyProofRequested && !bLanShotProof && WS2_PROOF_FLAG("ws2relayhostproof");
	const bool bAutomatedHost = bRelayHostProof || (!bLanLobbyProofRequested && !bLanShotProof &&
		FParse::Value(FCommandLine::Get(), TEXT("ws2testhost="), AutomatedHost) && AutomatedHost > 0);
	const FString Options = FString::Printf(TEXT("listen?autostart=%d?arena=%s?hero=%s%s%s"),
		bAutomatedHost ? 1 : 0, *ArenaId, *HeroId,
		bSelectedBrandmauer ? TEXT("?ws2theme=brandmauer") : TEXT(""),
		WeaponFusionPreference() ? TEXT("?ws2fusion=1") : TEXT(""));
	UGameplayStatics::OpenLevel(this, FName(TEXT("L_Arena")), true, Options);
}

void AWS2PlayerController::JoinLan(const FString& Address, const FString& HeroId)
{
	FString Target = Address.TrimStartAndEnd();
	if (Target.IsEmpty())
	{
		return;
	}
	{
		FString LinkHost;
		FString LinkCode;
		int32 LinkPort = 0;
		if (WS2NetRelay::ParseInviteLink(Target, LinkHost, LinkPort, LinkCode))
		{
			const bool bLinkStandard = WS2NetRelay::IsSameRelayEndpoint(
				FString::Printf(TEXT("%s:%d"), *LinkHost, LinkPort), ConfiguredStandardRelayServer());
			TraceNet(FString::Printf(TEXT("RELAY JOIN detected link code=%s relay=%s:%d standard=%d"), *LinkCode, *LinkHost, LinkPort, bLinkStandard ? 1 : 0));
			BeginRelayJoin(LinkHost, LinkPort, LinkCode, HeroId, bLinkStandard);
			return;
		}
		const FString Normalized = WS2NetRelay::NormalizeCode(Target);
		if (Target.Len() == WS2NetRelay::CodeLength && WS2NetRelay::IsValidCode(Normalized))
		{
			const WS2NetRelay::FRelaySettings Settings = ResolveConfiguredRelay();
			FString RelayHost;
			int32 RelayPort = 0;
			if (!Settings.bValid || !WS2NetRelay::ParseRelayEndpoint(Settings.ConnectionServer, RelayHost, RelayPort))
			{
				ShowRelayFallbackMessage(TEXT("Relay-Code erkannt, aber Relay-Server ist ungültig. Eigene Relay-Felder leeren (Standard-Relay verwenden) oder gültiges host:port eintragen."));
				return;
			}
			TraceNet(FString::Printf(TEXT("RELAY JOIN detected code=%s relay=%s:%d standard=%d"), *Normalized, *RelayHost, RelayPort, Settings.bStandard ? 1 : 0));
			BeginRelayJoin(RelayHost, RelayPort, Normalized, HeroId, Settings.bStandard);
			return;
		}
		if (UWS2RelaySubsystem* Relay = GetRelaySubsystem())
		{
			// A manual LAN/IP join cancels a pending relay join; the already
			// connected guest proxy stays alive for local reconnect attempts.
			if (Relay->IsJoinActive() && !PendingRelayJoinHero.IsEmpty())
			{
				Relay->StopJoin();
				PendingRelayJoinHero.Reset();
			}
		}
	}
	FString InviteHost;
	int32 InvitePort = 0;
	if (WS2LanInviteCode::Decode(Target, InviteHost, InvitePort))
	{
		const FString RawCode = Target;
		Target = FString::Printf(TEXT("%s:%d"), *InviteHost, InvitePort);
		WS2PackageTrace::Write(FString::Printf(TEXT("LAN INVITE decoded code=%s target=%s"), *RawCode, *Target));
	}
	else if (WS2LanInviteCode::LooksLikeCode(Target))
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("LAN INVITE invalid code=%s"), *Target));
		if (const TSharedPtr<FWS2LobbyModel> Lobby = GCurrentLobby.Pin())
		{
			Lobby->Message = TEXT("Einladungscode ungültig. Code vom Gastgeber prüfen oder LAN SUCHEN.");
		}
		return;
	}
#if !UE_BUILD_SHIPPING
	if (WS2LanLobbyNetProof::IsRequested())
	{
		int32 ProofPort = 0;
		if (!FParse::Value(FCommandLine::Get(), TEXT("Port="), ProofPort) || ProofPort < 1024 || ProofPort > 65535 ||
			ProofPort == 7777 || ProofPort == 7779 || Target != FString::Printf(TEXT("127.0.0.1:%d"), ProofPort))
		{
			WS2PackageTrace::Write(WS2_PROOF_TEXT(TEXT("LOBBYPROOF FAIL unsafe_join_target"), TEXT("")));
			return;
		}
	}
#endif
	if (!Target.Contains(TEXT(":")))
	{
		Target += TEXT(":7777");
	}
	if (IsLocalController() && GetNetMode() == NM_Standalone && bMenuVisible && !bNetVerify
		&& DirectLanJoinAddress().IsEmpty())
	{
		GPendingManualLanTarget = Target;
	}
	UE_LOG(LogWS2Net, Display, TEXT("LAN join target=%s hero=%s"), *Target, *HeroId);
	WS2PackageTrace::Write(FString::Printf(TEXT("LAN JOIN target=%s hero=%s"), *Target, *HeroId));
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	FString CommandLineHero;
	FParse::Value(FCommandLine::Get(), TEXT("ws2hero="), CommandLineHero);
	const WS2::FHeroDef* Hero = Db.FindHero(CommandLineHero);
	if (!Hero)
	{
		Hero = Db.FindHero(HeroId);
	}
	UWS2LanReconnectClientSubsystem* Reconnect = GetLanReconnectClient();
	if (!bNetVerify && IsLocalController() && GetNetMode() == NM_Standalone && Reconnect && Reconnect->BeginAttempt(Target))
	{
		Target += TEXT("?ws2reconnect=1");
	}
	if (Hero)
	{
		Target += FString::Printf(TEXT("?hero=%s"), *Hero->Id);
	}
	HideMenu();
	ClientTravel(Target, TRAVEL_Absolute);
}

void AWS2PlayerController::StartLanDiscovery(bool bAutoJoin)
{
#if !UE_BUILD_SHIPPING
	if (WS2LanLobbyNetProof::IsRequested())
	{
		WS2PackageTrace::Write(WS2_PROOF_TEXT(TEXT("LOBBYPROOF FAIL discovery_requested"), TEXT("")));
		return;
	}
#endif
	StopLanDiscovery();

	FString LocalIp;
	FParse::Value(FCommandLine::Get(), TEXT("ws2lanip="), LocalIp);
	LocalIp = NormalizeIp(LocalIp);

	// A single 4 s broadcast window lost the host on Wi-Fi whenever one packet
	// was dropped or the host started a second later. Auto-join scans up to 20 s;
	// the server list collects replies for 5 s so every LAN host can be chosen.
	float DiscoveryWindow = 20.f;
	if (bAutoJoin)
	{
		FParse::Value(FCommandLine::Get(), TEXT("ws2discoverwindow="), DiscoveryWindow);
		DiscoveryWindow = FMath::Clamp(DiscoveryWindow, 3.f, 120.f);
	}
	else
	{
		DiscoveryWindow = 5.f;
		FParse::Value(FCommandLine::Get(), TEXT("ws2listwindow="), DiscoveryWindow);
		DiscoveryWindow = FMath::Clamp(DiscoveryWindow, 1.f, 30.f);
	}

	const TWeakObjectPtr<AWS2PlayerController> WeakThis(this);
	const TWeakPtr<FWS2LobbyModel> WeakLobby = GCurrentLobby;
	if (!bAutoJoin)
	{
		if (const TSharedPtr<FWS2LobbyModel> Lobby = WeakLobby.Pin())
		{
			Lobby->LanHosts.Reset();
			Lobby->bLanDiscovering = true;
			Lobby->Message = TEXT("LAN-Suche läuft …");
		}
	}
	GLanDiscovery = MakeShared<FWS2LanDiscovery>(LocalIp, DiscoveryWindow, bAutoJoin,
		[WeakThis, WeakLobby, bAutoJoin](const FString& HostIp, int32 Port, const FString& Arena)
		{
			const FString Target = FString::Printf(TEXT("%s:%d"), *HostIp, Port);
			if (bAutoJoin)
			{
				WS2PackageTrace::Write(FString::Printf(TEXT("LAN DISCOVER selected=%s arena=%s"), *Target, *Arena));
				if (const TSharedPtr<FWS2LobbyModel> Lobby = WeakLobby.Pin())
				{
					Lobby->Address = Target;
					Lobby->Message = FString::Printf(TEXT("LAN-Runde gefunden: %s (%s). VERBINDEN drücken."), *Target, *Arena);
				}
				if (AWS2PlayerController* Controller = WeakThis.Get())
				{
					Controller->JoinLan(Target, TEXT("david"));
				}
				return;
			}
			bool bAdded = false;
			int32 Count = 0;
			if (const TSharedPtr<FWS2LobbyModel> Lobby = WeakLobby.Pin())
			{
				bAdded = WS2LanLobbyRules::AddDiscoveredHost(Lobby->LanHosts, HostIp, Port, Arena);
				Count = Lobby->LanHosts.Num();
				if (bAdded)
				{
					Lobby->Message = FString::Printf(TEXT("LAN-Runden gefunden: %d. Eintrag wählen, Einladungscode eingeben oder VERBINDEN."), Count);
				}
			}
			if (bAdded)
			{
				WS2PackageTrace::Write(FString::Printf(TEXT("LAN DISCOVER host=%s arena=%s count=%d"), *Target, *Arena, Count));
			}
		},
		[WeakLobby, DiscoveryWindow, bAutoJoin]()
		{
			if (bAutoJoin)
			{
				WS2PackageTrace::Write(FString::Printf(TEXT("LAN DISCOVER timeout waited=%.1f"), DiscoveryWindow));
				if (const TSharedPtr<FWS2LobbyModel> Lobby = WeakLobby.Pin())
				{
					Lobby->bLanDiscovering = false;
					Lobby->Message = TEXT("Keine LAN-Runde gefunden. Beim Gastgeber ONLINE-PARTIE ERÖFFNEN wählen, Firewall UDP 7777/7779 prüfen, Einladungscode oder IP eintragen.");
				}
				return;
			}
			int32 Count = 0;
			if (const TSharedPtr<FWS2LobbyModel> Lobby = WeakLobby.Pin())
			{
				Count = Lobby->LanHosts.Num();
				Lobby->bLanDiscovering = false;
				Lobby->Message = Count > 0
					? FString::Printf(TEXT("Suche beendet: %d LAN-Runde(n) gefunden. Eintrag wählen oder Einladungscode eingeben."), Count)
					: FString(TEXT("Keine LAN-Runde gefunden. Beim Gastgeber ONLINE-PARTIE ERÖFFNEN wählen, Firewall UDP 7777/7779 prüfen, Einladungscode oder IP eintragen."));
			}
			WS2PackageTrace::Write(FString::Printf(TEXT("LAN DISCOVER timeout waited=%.1f hosts=%d"), DiscoveryWindow, Count));
		});

	if (!GLanDiscovery->Start())
	{
		if (const TSharedPtr<FWS2LobbyModel> Lobby = WeakLobby.Pin())
		{
			Lobby->bLanDiscovering = false;
			Lobby->Message = TEXT("LAN-Suche konnte keinen UDP-Socket öffnen. Firewall/Port 7779 prüfen.");
		}
		GLanDiscovery.Reset();
		return;
	}
	if (!bAutoJoin)
	{
		if (const TSharedPtr<FWS2LobbyModel> Lobby = WeakLobby.Pin())
		{
			Lobby->bLanDiscovering = true;
			Lobby->Message = FString::Printf(TEXT("LAN-Suche läuft … (bis zu %.0f s). Gefundene Runden erscheinen unten und lassen sich direkt antippen."), DiscoveryWindow);
		}
	}
	WS2PackageTrace::Write(FString::Printf(TEXT("LAN DISCOVER start local=%s broadcast=255.255.255.255:%d window=%.1f list=%d"),
		LocalIp.IsEmpty() ? TEXT("auto") : *LocalIp, LanDiscoveryPort, DiscoveryWindow, bAutoJoin ? 0 : 1));
}

void AWS2PlayerController::ServerKickLobbyPlayer_Implementation(int32 Slot)
{
	UWorld* World = GetWorld();
	AWS2GameState* State = World ? World->GetGameState<AWS2GameState>() : nullptr;
	const AWS2PlayerState* Self = GetPlayerState<AWS2PlayerState>();
	const bool bHost = HasAuthority() && GetNetMode() == NM_ListenServer;
	if (!bHost || !State || State->bRunStarted || (Self && Self->Slot == Slot))
	{
		UE_LOG(LogTemp, Display, TEXT("LAN LOBBY kick slot=%d ok=0 reason=not_allowed"), Slot);
		return;
	}
	APlayerController* Target = nullptr;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Candidate = It->Get();
		const AWS2PlayerState* PS = IsValid(Candidate) ? Candidate->GetPlayerState<AWS2PlayerState>() : nullptr;
		if (PS && PS->Slot == Slot) { Target = Candidate; break; }
	}
	if (!Target || Target == this)
	{
		UE_LOG(LogTemp, Display, TEXT("LAN LOBBY kick slot=%d ok=0 reason=not_found"), Slot);
		return;
	}
	if (AWS2PlayerState* TargetPS = Target->GetPlayerState<AWS2PlayerState>())
	{
		TargetPS->bLobbyReady = false;
		TargetPS->ForceNetUpdate();
	}
	const FText Reason = FText::FromString(TEXT("Vom Gastgeber aus der Lobby entfernt."));
	Target->ClientWasKicked(Reason);
	Target->ClientReturnToMainMenuWithTextReason(Reason);
	UE_LOG(LogTemp, Display, TEXT("LAN LOBBY kick slot=%d ok=1"), Slot);
}

void AWS2PlayerController::ServerSubmitCoopProofVerdict_Implementation(int32 InRunSerial, bool bInPass, int32 InWave,
	int32 InCleared, int32 InTarget, int32 InBestBefore, int32 InBest, int32 InLevelBefore, int32 InLevel,
	int32 InXpGain, bool bInNewBest, bool bInApplied, int32 InMedal, float InFraction, const FString& InTrack,
	const FString& InResultTrack, const FString& InSummary, const FString& InProgressDisplay,
	const FString& InSummaryDisplay)
{
	const AWS2PlayerState* SenderState = GetPlayerState<AWS2PlayerState>();
	if (!SenderState || SenderState->Slot != 1)
	{
		return;
	}
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
#if !UE_BUILD_SHIPPING
		GameMode->ReceiveCoopProofClientVerdict(InRunSerial, bInPass, InWave, InCleared, InTarget, InBestBefore, InBest,
			InLevelBefore, InLevel, InXpGain, bInNewBest, bInApplied, InMedal, InFraction, InTrack, InResultTrack,
			InSummary, InProgressDisplay, InSummaryDisplay);
#endif
	}
}

void AWS2PlayerController::ServerSetLobbyReady_Implementation(bool bReady)
{
	UWorld* World = GetWorld();
	const AWS2GameState* State = World ? World->GetGameState<AWS2GameState>() : nullptr;
	AWS2PlayerState* PS = GetPlayerState<AWS2PlayerState>();
	if (GetNetMode() != NM_Standalone && State && !State->bRunStarted && IsValid(PS) && IsValid(GetPawn()))
	{
		PS->bLobbyReady = bReady;
		PS->ForceNetUpdate();
	}
}

void AWS2PlayerController::ServerChooseLobbyHero_Implementation(const FString& RequestedHeroId)
{
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		GameMode->ChooseBrandmauerLobbyHero(this, RequestedHeroId);
	}
}

void AWS2PlayerController::ServerStartRun_Implementation()
{
	UWorld* World = GetWorld();
	AWS2GameMode* GameMode = World ? World->GetAuthGameMode<AWS2GameMode>() : nullptr;
	const AWS2GameState* NetState = World ? World->GetGameState<AWS2GameState>() : nullptr;
	int32 ConnectedPlayers = 0;
	TArray<bool> ReadyStates;
	if (World)
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* PC = It->Get();
			if (IsValid(PC))
			{
				++ConnectedPlayers;
				const AWS2PlayerState* PS = PC->GetPlayerState<AWS2PlayerState>();
				ReadyStates.Add(IsValid(PC->GetPawn()) && IsValid(PS) && PS->bLobbyReady);
			}
		}
	}
	const bool bAllowed = GameMode && NetState && WS2LanLobbyRules::CanStart(IsLocalController(), GetNetMode(),
		NetState->bRunStarted, ConnectedPlayers, WS2LanLobbyRules::AllPlayersReady(ReadyStates));
#if !UE_BUILD_SHIPPING
	WS2LanLobbyNetProof::RecordStartAttempt(IsLocalController(), bAllowed);
#endif
	if (bAllowed)
	{
		GameMode->StartRun();
	}
}

void AWS2PlayerController::PickShop(int32 Index)
{
	if (!HudState.IsValid() || !HudState->bShopOpen || HasRunOutcome() || !HudState->ShopOffers.IsValidIndex(Index))
	{
		return;
	}
	const FWS2ShopOffer& Offer = HudState->ShopOffers[Index];
	if (Offer.bAlreadyEquipped)
	{
		WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Unavailable);
		return;
	}
	const int32 ExpectedRevision = Offer.Revision;
	if (HasAuthority())
	{
		ServerPickShop_Implementation(Index, ExpectedRevision);
		return;
	}
	ServerPickShop(Index, ExpectedRevision);
}

void AWS2PlayerController::ServerPickShop_Implementation(int32 Index, int32 ExpectedRevision)
{
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		const AWS2GameState* State = GetWorld()->GetGameState<AWS2GameState>();
		const bool bLevelUp = State && State->bLevelUp;
		const bool bApplied = GameMode->PickShop(Index, Cast<AWS2PlayerPawn>(GetPawn()), ExpectedRevision);
		ClientPlayShopChoice(bApplied, bLevelUp);
	}
}

void AWS2PlayerController::ClientPlayShopChoice_Implementation(bool bApplied, bool bLevelUp)
{
	if (IsLocalController())
	{
		WS2MenuAudio::Play(GetWorld(), bApplied ? (bLevelUp ? WS2MenuAudio::ECue::Reward
			: WS2MenuAudio::ECue::Purchase) : WS2MenuAudio::ECue::Unavailable);
	}
}

void AWS2PlayerController::ClientHaptic_Implementation(uint8 Event)
{
	if (IsLocalController() && Event < static_cast<uint8>(WS2Haptics::EEvent::Count))
	{
		WS2Haptics::Trigger(static_cast<WS2Haptics::EEvent>(Event));
	}
}

void AWS2PlayerController::ClientRecordFusionDiscovery_Implementation(const FString& RecipeId)
{
	// Remote guest: the fusion collection lives in this machine's own profile, so
	// the host sends the recipe id once the real fusion succeeded on the server.
	UWS2SaveGame* LocalProfile = Cast<UWS2SaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("WS2Profile"), 0));
	if (!LocalProfile)
	{
		LocalProfile = NewObject<UWS2SaveGame>(this);
	}
	if (!WS2WeaponFusion::RecordDiscoveredRecipe(LocalProfile->DiscoveredFusions, RecipeId))
	{
		return;
	}
	UGameplayStatics::SaveGameToSlot(LocalProfile, TEXT("WS2Profile"), 0);
	CollectionCacheIds = LocalProfile->DiscoveredFusions;
	if (HudState.IsValid())
	{
		CollectionCacheRun = HudState->RunSerial;
		CollectionCacheRevision = HudState->ShopRevision;
		HudState->DiscoveredFusions = CollectionCacheIds;
	}
	const FString CollectionMarker = FString::Printf(TEXT("FUSION COLLECTION id=%s discovered=%d/%d guest=1"),
		*RecipeId, WS2WeaponFusion::CountDiscoveredRecipes(LocalProfile->DiscoveredFusions),
		WS2WeaponFusion::Recipes().Num());
	UE_LOG(LogWS2Net, Display, TEXT("%s"), *CollectionMarker);
	WS2PackageTrace::Write(CollectionMarker);
}

void AWS2PlayerController::RerollShop()
{
	if (!HudState.IsValid() || !HudState->bShopOpen || HasRunOutcome())
	{
		return;
	}
	WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Select);
	if (HasAuthority())
	{
		ServerRerollShop_Implementation(HudState->ShopRevision);
		return;
	}
	ServerRerollShop(HudState->ShopRevision);
}

void AWS2PlayerController::ChooseWaveContract(int32 Contract)
{
	if (!IsLocalController() || !HudState.IsValid() || HasRunOutcome() || !HudState->bWavePreviewValid)
	{
		return;
	}
	if (!WS2StageOne::IsValidContractChoice(static_cast<uint8>(Contract)))
	{
		return;
	}
	const int32 PreviewWave = HudState->PreviewWave;
	WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Select);
	if (HasAuthority())
	{
		ServerChooseWaveContract_Implementation(static_cast<uint8>(Contract), PreviewWave);
		return;
	}
	ServerChooseWaveContract(static_cast<uint8>(Contract), PreviewWave);
}

void AWS2PlayerController::ServerChooseWaveContract_Implementation(uint8 Contract, int32 ExpectedPreviewWave)
{
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		GameMode->SelectWaveContract(Cast<AWS2PlayerPawn>(GetPawn()), Contract, ExpectedPreviewWave);
	}
}

void AWS2PlayerController::ToggleShopReservation(int32 Index)
{
	if (!IsLocalController() || PauseWidget.IsValid() || HasRunOutcome() || !HudState.IsValid()
		|| !HudState->bShopOpen || HudState->bLevelUp || !HudState->bCanSkipShop
		|| !HudState->ShopOffers.IsValidIndex(Index)) return;
	const int32 Revision = HudState->ShopOffers[Index].Revision;
	WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Select);
	if (HasAuthority()) ServerToggleShopReservation_Implementation(Index, Revision);
	else ServerToggleShopReservation(Index, Revision);
}

void AWS2PlayerController::ServerToggleShopReservation_Implementation(int32 Index, int32 ExpectedRevision)
{
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		GameMode->ToggleShopReservation(Index, Cast<AWS2PlayerPawn>(GetPawn()), ExpectedRevision);
	}
}

void AWS2PlayerController::RecycleShopWeapon(int32 Slot)
{
	if (!IsLocalController() || PauseWidget.IsValid() || HasRunOutcome() || !HudState.IsValid()
		|| !HudState->bShopOpen || !HudState->bCanSkipShop || !HudState->ShopWeaponSlots.IsValidIndex(Slot)
		|| HudState->ShopWeaponSlots[Slot].Refund <= 0) return;
	WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Select);
	if (HasAuthority()) ServerRecycleShopWeapon_Implementation(Slot, HudState->ShopRevision);
	else ServerRecycleShopWeapon(Slot, HudState->ShopRevision);
}

void AWS2PlayerController::ServerRecycleShopWeapon_Implementation(int32 Slot, int32 ExpectedRevision)
{
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		GameMode->RecycleShopWeapon(Slot, Cast<AWS2PlayerPawn>(GetPawn()), ExpectedRevision);
	}
}

void AWS2PlayerController::FuseShopWeapons(int32 Target, int32 Source)
{
	if (!HudState.IsValid() || !HudState->bWeaponFusionEnabled) return;
	if (HasAuthority()) ServerFuseShopWeapons_Implementation(Target, Source, HudState->ShopRevision);
	else ServerFuseShopWeapons(Target, Source, HudState->ShopRevision);
}

void AWS2PlayerController::ServerFuseShopWeapons_Implementation(int32 Target, int32 Source, int32 ExpectedRevision)
{
	if (AWS2GameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		Mode->FuseShopWeapons(Target, Source, Cast<AWS2PlayerPawn>(GetPawn()), ExpectedRevision);
	}
}

void AWS2PlayerController::ServerRerollShop_Implementation(int32 ExpectedRevision)
{
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		if (IsValid(Cast<AWS2PlayerPawn>(GetPawn())))
		{
			GameMode->RerollShop(ExpectedRevision, Cast<AWS2PlayerPawn>(GetPawn()));
		}
	}
}

void AWS2PlayerController::SkipFirstSteps()
{
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		GameMode->SkipGuidedFirstSteps();
		RefreshHudState();
	}
}

void AWS2PlayerController::SkipShop()
{
	if (!IsLocalController() || PauseWidget.IsValid() || HasRunOutcome() || !HudState.IsValid()
		|| !HudState->bShopOpen || !HudState->bCanSkipShop) return;
	WS2MenuAudio::Play(GetWorld(), WS2MenuAudio::ECue::Confirm);
	if (HasAuthority()) ServerReadyShop_Implementation(HudState->ShopRevision);
	else ServerReadyShop(HudState->ShopRevision);
}

void AWS2PlayerController::ServerReadyShop_Implementation(int32 ExpectedRevision)
{
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		if (AWS2PlayerPawn* Buyer = Cast<AWS2PlayerPawn>(GetPawn()))
		{
			GameMode->SkipShop(ExpectedRevision, Buyer);
		}
	}
}

void AWS2PlayerController::EnsureLocalView()
{
	if (!IsLocalController())
	{
		return;
	}

	if (HasAuthority())
	{
		if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
		{
			if (AWS2ArenaCamera* Camera = GameMode->GetArenaCamera())
			{
				Camera->SetWideZoom(WS2Settings::WideCameraZoom());
				Camera->SetArena(GameMode->GetArena());
				AWS2PlayerPawn* ControlledPawn = GetPawn<AWS2PlayerPawn>();
				Camera->SetTargetPlayer(ControlledPawn ? ControlledPawn : GameMode->GetPlayerPawn());
				if (ControlledPawn && GetViewTarget() != Camera)
				{
					SetViewTarget(Camera);
				}
			}
		}
		return;
	}

	if (!LocalCamera.IsValid())
	{
		if (AWS2ArenaCamera* Spawned = GetWorld()->SpawnActor<AWS2ArenaCamera>(AWS2ArenaCamera::StaticClass(),
			FVector(0.f, 0.f, 3200.f), FRotator(-89.5f, 0.f, 0.f)))
		{
			LocalCamera = Spawned;
		}
	}
	if (AWS2ArenaCamera* Camera = LocalCamera.Get())
	{
		Camera->SetTargetPlayer(Cast<AWS2PlayerPawn>(GetPawn()));
		Camera->SetWideZoom(WS2Settings::WideCameraZoom());
					if (!Camera->GetArena())
			{
				TActorIterator<AWS2Arena> It(GetWorld());
				if (It)
				{
					Camera->SetArena(*It);
				}
			}
		const AWS2GameState* NetState = GetWorld()->GetGameState<AWS2GameState>();
		if (NetState && NetState->ArenaExtent != LastArenaExtent)
		{
			LastArenaExtent = NetState->ArenaExtent;
			Camera->SetArenaExtent(LastArenaExtent);
		}
		if (AActor* PreviousView = GetViewTarget(); PreviousView != Camera)
		{
			// ClientRestart may select the newly possessed pawn after this camera was created.
			SetViewTarget(Camera);
			if (!LocatorScreenshotName.IsEmpty())
			{
				UE_LOG(LogWS2Net, Display, TEXT("LOCATOR CAMERA role=CLIENT previous=%s active=%s pawn=%s"),
					*GetNameSafe(PreviousView), *GetNameSafe(GetViewTarget()), *GetNameSafe(GetPawn()));
			}
		}
	}
	ShowClientLighting();
}

void AWS2PlayerController::ShowClientLighting()
{
	if (bClientLightsSpawned || HasAuthority())
	{
		return;
	}
	bClientLightsSpawned = true;

	if (ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(),
		FVector(0.f, 0.f, 3000.f), FRotator(-52.f, 38.f, 0.f)))
	{
		Sun->SetMobility(EComponentMobility::Movable);
		if (UDirectionalLightComponent* LightComponent = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
		{
			LightComponent->SetIntensity(8.f);
			LightComponent->SetLightColor(FLinearColor(1.f, 0.94f, 0.86f));
		}
	}
	if (ASkyLight* Sky = GetWorld()->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator))
	{
		if (USkyLightComponent* SkyComponent = Sky->GetLightComponent())
		{
			SkyComponent->SetIntensity(2.f);
			SkyComponent->SetLightColor(FLinearColor(0.35f, 0.45f, 0.62f));
			SkyComponent->bLowerHemisphereIsBlack = false;
			SkyComponent->RecaptureSky();
		}
	}
}

void AWS2PlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AppBackgroundDelegateHandle.IsValid())
	{
		FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Remove(AppBackgroundDelegateHandle);
		AppBackgroundDelegateHandle.Reset();
	}
	if (AppForegroundDelegateHandle.IsValid())
	{
		FCoreDelegates::ApplicationHasEnteredForegroundDelegate.Remove(AppForegroundDelegateHandle);
		AppForegroundDelegateHandle.Reset();
	}
	RemoveLanChat();
	if (IsLocalController())
	{
		WS2Settings::Save();
	}
	if (IsLocalController())
	{
		ReleaseMobileTouchControls();
	}
	if (GEngine && GEngine->GameViewport)
	{
		if (MobileMenuWidget.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(MobileMenuWidget.ToSharedRef());
			MobileMenuWidget.Reset();
		}
		if (HudWidget.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
		}
		if (MenuWidget.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
		}
		if (PauseWidget.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(PauseWidget.ToSharedRef());
		}
		if (BrandmauerBadge.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(BrandmauerBadge.ToSharedRef());
		}
	}
	HudWidget.Reset();
	MenuWidget.Reset();
	PauseWidget.Reset();
	BrandmauerBadge.Reset();
	StopLanDiscovery();
	if (LocalCamera.IsValid())
	{
		LocalCamera->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}

void AWS2PlayerController::WS2Perf(int32 Value)
{
	if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("ws2.PerfMode")))
	{
		Variable->Set(Value, ECVF_SetByConsole);
	}
}

void AWS2PlayerController::WS2Spawn(int32 Count)
{
	if (AWS2GameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		if (UWS2WaveDirector* Director = GameMode->GetDirector())
		{
			Director->SpawnPerfHorde(FMath::Clamp(Count, 1, 1200));
		}
	}
}

void AWS2PlayerController::WS2Host(const FString& ArenaId)
{
	HostLan(TEXT("leonidas"), ArenaId.IsEmpty() ? TEXT("kurpark") : ArenaId);
}

void AWS2PlayerController::WS2Join(const FString& Address)
{
	JoinLan(Address, TEXT("leonidas"));
}
