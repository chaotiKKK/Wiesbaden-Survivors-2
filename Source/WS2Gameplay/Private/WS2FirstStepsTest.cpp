#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2Data.h"
#include "WS2FirstSteps.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2Hud.h"
#include "WS2InterfaceStyle.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2PlayerState.h"
#include "WS2ProfileBackup.h"
#include "WS2RunState.h"
#include "WS2SaveGame.h"
#include "WS2WaveDirector.h"
#include "WS2WeaponComponent.h"

struct FWS2FirstStepsTestAccess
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
		Mode.bWeaponFusionEnabled = true;
		Mode.Director = NewObject<UWS2WaveDirector>(&Mode);
		Mode.AddInstanceComponent(Mode.Director);
		Mode.State.Materials = Mode.StartingMaterials;
	}
	static void SetArenaId(AWS2GameMode& Mode, const FString& Id, const FString& Name)
	{
		Mode.ArenaId = Id;
		Mode.State.ArenaName = Name;
	}
	static void SetProfile(AWS2GameMode& Mode, UWS2SaveGame* InProfile)
	{
		Mode.Profile = InProfile;
		Mode.bProfileCommitted = false;
		Mode.RefreshFirstStepsState();
	}
	static void SetSkipProfileStorage(AWS2GameMode& Mode, bool bSkip)
	{
		Mode.bSkipProfileStorage = bSkip;
	}
	static void UpdateGuided(AWS2GameMode& Mode) { Mode.UpdateGuidedFirstSteps(); }
	static int32 GetShopRevision(AWS2GameMode& Mode, AWS2PlayerPawn* Pawn)
	{
		const auto* Personal = Mode.PersonalShops.Find(Pawn);
		return Personal ? Personal->Revision : INDEX_NONE;
	}
	static void PrepareSecondRun(AWS2GameMode& Mode)
	{
		Mode.bRunStarted = false;
		Mode.bProfileCommitted = false;
		Mode.bShopOpen = false;
		Mode.bLevelUpShop = false;
		Mode.State.Outcome = EWS2RunOutcome::InProgress;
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
};

namespace
{
	struct FFirstStepsWorld
	{
		UWorld* World = nullptr;
		AWS2GameMode* Mode = nullptr;
		AWS2GameState* Net = nullptr;
		AWS2PlayerController* PC = nullptr;
		AWS2PlayerPawn* Pawn = nullptr;
		AWS2Arena* Arena = nullptr;
		AWS2Crowd* Crowd = nullptr;

		~FFirstStepsWorld()
		{
			if (World)
			{
				World->DestroyWorld(false);
			}
		}
	};

	bool SetupFirstStepsWorld(FFirstStepsWorld& Out, const FString& ArenaId)
	{
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		if (!Db.EnsureLoaded())
		{
			return false;
		}
		Out.World = UWorld::CreateWorld(EWorldType::Game, false);
		if (!Out.World)
		{
			return false;
		}
		UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
		Out.World->SetGameInstance(GameInstance);
		Out.World->GetWorldSettings()->DefaultGameMode = AWS2GameMode::StaticClass();
		Out.World->SetGameMode(FURL());
		Out.Mode = Out.World->GetAuthGameMode<AWS2GameMode>();
		Out.Net = Out.World->SpawnActor<AWS2GameState>();
		Out.PC = Out.World->SpawnActor<AWS2PlayerController>();
		AWS2PlayerState* PlayerState = Out.World->SpawnActor<AWS2PlayerState>();
		Out.Pawn = Out.World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator);
		Out.Arena = Out.World->SpawnActor<AWS2Arena>();
		Out.Crowd = Out.World->SpawnActor<AWS2Crowd>();
		const WS2::FArenaDef* Def = Db.FindArena(ArenaId);
		if (!Out.Mode || !Out.Net || !Out.PC || !PlayerState || !Out.Pawn || !Out.Arena || !Out.Crowd || !Def)
		{
			return false;
		}
		PlayerState->Slot = 0;
		Out.PC->SetPlayerState(PlayerState);
		Out.World->SetGameState(Out.Net);
		Out.Arena->Configure(*Def);
		Out.Arena->Blocks.Reset();
		Out.Crowd->Init(Out.Arena, Out.Pawn, Out.Mode);
		FWS2FirstStepsTestAccess::DisableAutoFire(*Out.Pawn);
		Out.PC->Possess(Out.Pawn);
		Out.Pawn->HeroId = TEXT("leonidas");
		Out.Pawn->SelectedHeroId = TEXT("leonidas");
		Out.Pawn->ApplyHeroStats(TEXT("leonidas"));
		FWS2FirstStepsTestAccess::BuildVisual(*Out.Pawn);
		FWS2FirstStepsTestAccess::PrepareMode(*Out.Mode, Out.Net, Out.Crowd, Out.Arena, Out.Pawn, Out.PC);
		FWS2FirstStepsTestAccess::SetArenaId(*Out.Mode, Def->Id, Def->Name);
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FW2FirstStepsModelTest, "WS2.UI.FirstSteps.Model",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FW2FirstStepsModelTest::RunTest(const FString&)
{
	using namespace WS2FirstSteps;
	TestEqual(TEXT("four guided steps exist"), StepCount, 4);
	TestTrue(TEXT("empty mask starts at movement"), CurrentStep(0) == EStep::Move);
	TestEqual(TEXT("no step is completed at the start"), CompletedCount(0), 0);
	TestFalse(TEXT("empty mask is not complete"), IsAllCompleted(0));
	TestTrue(TEXT("progress starts empty"), FMath::IsNearlyEqual(Progress(0), 0.f));

	// Fixed order: later actions do not count before the earlier step is done.
	TestEqual(TEXT("collect does not skip movement"), Advance(0, EStep::Collect), 0);
	TestEqual(TEXT("shop does not skip movement"), Advance(0, EStep::Shop), 0);
	TestEqual(TEXT("fusion does not skip movement"), Advance(0, EStep::Fuse), 0);
	int32 Mask = 0;
	Mask = Advance(Mask, EStep::Move);
	TestEqual(TEXT("move completes first"), Mask, 1);
	TestTrue(TEXT("next step is collect"), CurrentStep(Mask) == EStep::Collect);
	TestEqual(TEXT("shop still waits for collect"), Advance(Mask, EStep::Shop), Mask);
	Mask = Advance(Mask, EStep::Collect);
	TestEqual(TEXT("collect completes second"), Mask, 1 | 2);
	TestTrue(TEXT("next step is shop"), CurrentStep(Mask) == EStep::Shop);
	TestEqual(TEXT("fuse still waits for shop"), Advance(Mask, EStep::Fuse), Mask);
	TestEqual(TEXT("progress after two steps is half"), Progress(Mask), 0.5f);
	Mask = Advance(Mask, EStep::Shop);
	TestEqual(TEXT("shop completes third"), Mask, 1 | 2 | 4);
	TestTrue(TEXT("next step is fuse"), CurrentStep(Mask) == EStep::Fuse);
	TestFalse(TEXT("three steps are not complete"), IsAllCompleted(Mask));
	Mask = Advance(Mask, EStep::Fuse);
	TestEqual(TEXT("fuse completes the flow"), Mask, 15);
	TestTrue(TEXT("all steps complete"), IsAllCompleted(Mask));
	TestTrue(TEXT("completed mask ends the current step"), CurrentStep(Mask) == EStep::Count);
	TestEqual(TEXT("repeated step does not change the mask"), Advance(Mask, EStep::Fuse), Mask);
	TestTrue(TEXT("progress ends full"), FMath::IsNearlyEqual(Progress(Mask), 1.f));

	// Headers and one-sentence instructions.
	TestEqual(TEXT("header starts at step 1 of 4"), BuildHeader(0), FString(TEXT("ERSTE SCHRITTE · 1/4")));
	TestEqual(TEXT("header after movement is step 2 of 4"), BuildHeader(1), FString(TEXT("ERSTE SCHRITTE · 2/4")));
	TestEqual(TEXT("header after collect is step 3 of 4"), BuildHeader(3), FString(TEXT("ERSTE SCHRITTE · 3/4")));
	TestEqual(TEXT("header after shop is step 4 of 4"), BuildHeader(7), FString(TEXT("ERSTE SCHRITTE · 4/4")));
	const FString MoveDesktop = BuildStepText(EStep::Move, false, TEXT("WASD / Pfeiltasten"));
	TestTrue(TEXT("desktop move names the real keys"), MoveDesktop.Contains(TEXT("BEWEGUNG ·")) && MoveDesktop.Contains(TEXT("WASD / Pfeiltasten")));
	TestFalse(TEXT("desktop move is one sentence"), MoveDesktop.Contains(TEXT(". ")));
	const FString MoveMobile = BuildStepText(EStep::Move, true, TEXT("WASD / Pfeiltasten"));
	TestTrue(TEXT("mobile move uses touch words"), MoveMobile.Contains(TEXT("Stick")) && !MoveMobile.Contains(TEXT("WASD")));
	const FString CollectText = BuildStepText(EStep::Collect, false, TEXT("WASD"));
	TestTrue(TEXT("collect sentence names material"), CollectText.Contains(TEXT("MATERIAL ·")) && CollectText.Contains(TEXT("Material")));
	const FString ShopText = BuildStepText(EStep::Shop, false, TEXT("WASD"));
	TestTrue(TEXT("shop sentence names the merchant"), ShopText.Contains(TEXT("LADEN ·")) && ShopText.Contains(TEXT("Händler")));
	const FString FuseText = BuildStepText(EStep::Fuse, false, TEXT("WASD"));
	TestTrue(TEXT("fusion sentence names two weapons"), FuseText.Contains(TEXT("FUSION ·")) && FuseText.Contains(TEXT("zwei Waffen")));
	const FString ShopStrip = BuildShopStepText(7, false, TEXT("WASD"));
	TestTrue(TEXT("shop strip carries progress and the fusion sentence"),
		ShopStrip.Contains(TEXT("ERSTE SCHRITTE · 4/4")) && ShopStrip.Contains(TEXT("FUSION ·")));
	TestTrue(TEXT("skip label is German"), FString(SkipLabel()) == FString(TEXT("Überspringen")));

	// Eligibility and legacy migration.
	TestTrue(TEXT("fresh profile is eligible"), IsEligible(0, false, 0, 0, 0));
	TestFalse(TEXT("finished flow is not eligible"), IsEligible(0, true, 0, 0, 1));
	TestFalse(TEXT("skipped flow is not eligible"), IsEligible(1, true, 0, 0, 1));
	TestFalse(TEXT("all steps completed is not eligible"), IsEligible(15, false, 0, 0, 1));
	TestFalse(TEXT("legacy profile with runs is not eligible"), IsEligible(0, false, 3, 0, 0));
	TestFalse(TEXT("legacy profile with best wave is not eligible"), IsEligible(0, false, 0, 9, 0));
	TestTrue(TEXT("in-progress profile continues after a restart"), IsEligible(3, false, 1, 1, 1));
	int32 Version = 0;
	bool bDone = false;
	NormalizeLegacy(Version, 4, 12, bDone);
	TestEqual(TEXT("legacy profile version becomes current"), Version, 1);
	TestTrue(TEXT("legacy profile counts as experienced"), bDone);
	int32 FreshVersion = 0;
	bool bFreshDone = false;
	NormalizeLegacy(FreshVersion, 0, 0, bFreshDone);
	TestEqual(TEXT("fresh profile version becomes current"), FreshVersion, 1);
	TestFalse(TEXT("fresh profile still runs the guided flow"), bFreshDone);
	int32 AlreadyDoneVersion = 2;
	bool bAlreadyDone = false;
	NormalizeLegacy(AlreadyDoneVersion, 0, 0, bAlreadyDone);
	TestEqual(TEXT("existing version stays untouched"), AlreadyDoneVersion, 2);
	TestFalse(TEXT("existing fresh version stays unfinished"), bAlreadyDone);

	// Profile transfer keeps the guided progress; old exports default to fresh.
	UWS2SaveGame* Save = NewObject<UWS2SaveGame>(GetTransientPackage());
	Save->Runs = 2;
	Save->BestWave = 6;
	Save->FirstStepsMask = 1 | 2;
	Save->bFirstStepsDone = false;
	Save->FirstStepsVersion = 1;
	FWS2ProfileSnapshot Snapshot = FWS2ProfileSnapshot::FromSaveGame(*Save);
	const FString Export = WS2ProfileBackup::Serialize(Snapshot);
	TestTrue(TEXT("export writes the guided step progress"), Export.Contains(TEXT("firstStepsMask=3")));
	TestTrue(TEXT("export writes the guided done flag"), Export.Contains(TEXT("firstStepsDone=0")));
	TestTrue(TEXT("export writes the guided version"), Export.Contains(TEXT("firstStepsVersion=1")));
	FWS2ProfileSnapshot Parsed;
	TestTrue(TEXT("guided export parses"), WS2ProfileBackup::Parse(Export, Parsed));
	TestEqual(TEXT("guided mask survives transfer"), Parsed.FirstStepsMask, 3);
	TestFalse(TEXT("guided done flag survives transfer"), Parsed.bFirstStepsDone);
	TestEqual(TEXT("guided version survives transfer"), Parsed.FirstStepsVersion, 1);
	UWS2SaveGame* Loaded = NewObject<UWS2SaveGame>(GetTransientPackage());
	Parsed.ApplyTo(*Loaded);
	TestEqual(TEXT("guided mask applies to the new profile"), Loaded->FirstStepsMask, 3);
	TestEqual(TEXT("guided version applies to the new profile"), Loaded->FirstStepsVersion, 1);
	FWS2ProfileSnapshot LegacyExport;
	TestTrue(TEXT("old export without guided keys parses"), WS2ProfileBackup::Parse(
		TEXT("ws2-profile-1\nruns=5\nbestWave=12"), LegacyExport));
	TestEqual(TEXT("old export starts without guided progress"), LegacyExport.FirstStepsMask, 0);
	TestFalse(TEXT("old export is not marked guided done"), LegacyExport.bFirstStepsDone);
	TestEqual(TEXT("old export starts at the legacy version"), LegacyExport.FirstStepsVersion, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FW2FirstStepsHudTest, "WS2.UI.FirstSteps.Hud",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FW2FirstStepsHudTest::RunTest(const FString&)
{
	using E = WS2InterfaceStyle::EWS2HudProfile;
	const E OriginalProfile = WS2InterfaceStyle::HudProfile();
	const bool bOriginalHidden = WS2InterfaceStyle::OnboardingHidden();
	struct FGuard
	{
		E Profile;
		bool bHidden;
		~FGuard()
		{
			WS2InterfaceStyle::SetHudProfile(Profile);
			WS2InterfaceStyle::SetOnboardingHidden(bHidden);
		}
	} Guard{ OriginalProfile, bOriginalHidden };
	WS2InterfaceStyle::SetHudProfile(E::Full);
	WS2InterfaceStyle::SetOnboardingHidden(false);

	TSharedPtr<FWS2RunState> Model = MakeShared<FWS2RunState>();
	Model->Wave = 1;
	Model->bWaveActive = true;
	Model->bWavePreviewValid = false;
	Model->Outcome = EWS2RunOutcome::InProgress;
	Model->bGuidedFirstStepsActive = true;
	Model->FirstStepsMask = 0;
	int32 SkipCalls = 0;
	TSharedRef<SWS2Hud> Hud = SNew(SWS2Hud).State(Model).MobileLayout(false)
		.OnSkipFirstSteps(FSimpleDelegate::CreateLambda([&SkipCalls]() { ++SkipCalls; }));

	TestTrue(TEXT("guided card is visible during the first wave"), Hud->IsGuidedFirstStepsCardVisibleForTest());
	TestFalse(TEXT("guided shop strip is hidden while no shop is open"), Hud->IsGuidedFirstStepsShopVisibleForTest());
	TestFalse(TEXT("existing onboarding card is not doubled while guided flow runs"), Hud->IsOnboardingCardVisibleForTest());
	TestTrue(TEXT("existing onboarding recall is not doubled while guided flow runs"), !Hud->IsOnboardingRecallVisibleForTest());
	TestTrue(TEXT("guided skip is bound"), Hud->IsGuidedFirstStepsSkipBoundForTest());
	TestEqual(TEXT("guided card header starts at 1/4"), Hud->GetGuidedFirstStepsHeaderForTest(), FString(TEXT("ERSTE SCHRITTE · 1/4")));
	TestTrue(TEXT("guided card starts with the movement sentence"),
		Hud->GetGuidedFirstStepsTextForTest().Contains(TEXT("BEWEGUNG ·")) && Hud->GetGuidedFirstStepsTextForTest().Contains(TEXT("WASD")));
	TestTrue(TEXT("guided progress starts empty"), FMath::IsNearlyEqual(Hud->GetGuidedFirstStepsProgressForTest(), 0.f));

	Model->FirstStepsMask = 1;
	TestEqual(TEXT("guided card advances to 2/4"), Hud->GetGuidedFirstStepsHeaderForTest(), FString(TEXT("ERSTE SCHRITTE · 2/4")));
	TestTrue(TEXT("guided card now asks for material"), Hud->GetGuidedFirstStepsTextForTest().Contains(TEXT("MATERIAL ·")));
	TestTrue(TEXT("guided progress advances to a quarter"), FMath::IsNearlyEqual(Hud->GetGuidedFirstStepsProgressForTest(), 0.25f));

	Model->bShopOpen = true;
	Model->FirstStepsMask = 1 | 2;
	TestFalse(TEXT("guided card hides in the shop"), Hud->IsGuidedFirstStepsCardVisibleForTest());
	TestTrue(TEXT("guided shop strip shows in the shop"), Hud->IsGuidedFirstStepsShopVisibleForTest());
	TestTrue(TEXT("shop strip shows 3/4 and the shop sentence"),
		Hud->GetGuidedFirstStepsShopTextForTest().Contains(TEXT("ERSTE SCHRITTE · 3/4"))
		&& Hud->GetGuidedFirstStepsShopTextForTest().Contains(TEXT("LADEN ·")));
	Model->FirstStepsMask = 1 | 2 | 4;
	TestTrue(TEXT("shop strip advances to the fusion sentence"),
		Hud->GetGuidedFirstStepsShopTextForTest().Contains(TEXT("ERSTE SCHRITTE · 4/4"))
		&& Hud->GetGuidedFirstStepsShopTextForTest().Contains(TEXT("FUSION ·")));
	Model->bShopOpen = false;
	Model->FirstStepsMask = 15;
	TestFalse(TEXT("guided card disappears after the last step"), Hud->IsGuidedFirstStepsCardVisibleForTest());
	TestFalse(TEXT("guided shop strip disappears after the last step"), Hud->IsGuidedFirstStepsShopVisibleForTest());

	// After the guided flow ends, the existing onboarding card works as before.
	Model->bGuidedFirstStepsActive = false;
	Model->FirstStepsMask = 0;
	TestTrue(TEXT("existing onboarding card returns after the guided flow"), Hud->IsOnboardingCardVisibleForTest());

	// Options and HUD profiles still switch the guidance off without changing state.
	Model->bGuidedFirstStepsActive = true;
	TestTrue(TEXT("guided flow restarts visibly for the option check"), Hud->IsGuidedFirstStepsCardVisibleForTest());
	WS2InterfaceStyle::SetOnboardingHidden(true);
	TestFalse(TEXT("saved onboarding-off option hides the guided card"), Hud->IsGuidedFirstStepsCardVisibleForTest());
	WS2InterfaceStyle::SetOnboardingHidden(false);
	WS2InterfaceStyle::SetHudProfile(E::Compact);
	TestFalse(TEXT("compact HUD profile hides the guided card"), Hud->IsGuidedFirstStepsCardVisibleForTest());
	WS2InterfaceStyle::SetHudProfile(E::Minimal);
	TestFalse(TEXT("minimal HUD profile hides the guided card"), Hud->IsGuidedFirstStepsCardVisibleForTest());
	WS2InterfaceStyle::SetHudProfile(E::Full);
	TestTrue(TEXT("full profile shows the guided card again"), Hud->IsGuidedFirstStepsCardVisibleForTest());

	TSharedPtr<FWS2RunState> Mobile = MakeShared<FWS2RunState>();
	Mobile->Wave = 1;
	Mobile->bWaveActive = true;
	Mobile->Outcome = EWS2RunOutcome::InProgress;
	Mobile->bGuidedFirstStepsActive = true;
	TSharedRef<SWS2Hud> MobileHud = SNew(SWS2Hud).State(Mobile).MobileLayout(true);
	TestTrue(TEXT("guided card also shows on touch layout"), MobileHud->IsGuidedFirstStepsCardVisibleForTest());
	TestTrue(TEXT("touch sentence uses touch words and no WASD"),
		MobileHud->GetGuidedFirstStepsTextForTest().Contains(TEXT("Stick"))
		&& !MobileHud->GetGuidedFirstStepsTextForTest().Contains(TEXT("WASD")));
	Mobile->bShopOpen = true;
	TestTrue(TEXT("touch shop strip shows in the shop"), MobileHud->IsGuidedFirstStepsShopVisibleForTest());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FW2FirstStepsRuntimeTest, "WS2.UI.FirstSteps.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FW2FirstStepsRuntimeTest::RunTest(const FString&)
{
	using namespace WS2FirstSteps;
	FFirstStepsWorld Fixture;
	if (!TestTrue(TEXT("guided world starts"), SetupFirstStepsWorld(Fixture, TEXT("kurpark"))))
	{
		return false;
	}
	UWS2SaveGame* Profile = NewObject<UWS2SaveGame>(Fixture.Mode);
	FWS2FirstStepsTestAccess::SetProfile(*Fixture.Mode, Profile);
	FWS2FirstStepsTestAccess::SetSkipProfileStorage(*Fixture.Mode, true);
	Fixture.Mode->StartRun();
	if (!TestTrue(TEXT("fresh profile starts a run"), Fixture.Mode->IsRunStarted()))
	{
		return false;
	}
	const FWS2RunState& State = Fixture.Mode->GetState();
	TestTrue(TEXT("fresh profile activates the guided flow"), Fixture.Mode->IsGuidedFirstStepsActive());
	TestTrue(TEXT("HUD state carries the active guided flow"), State.bGuidedFirstStepsActive);
	TestEqual(TEXT("guided flow starts without completed steps"), State.FirstStepsMask, 0);

	// Wrong-order actions do not complete later steps.
	TestTrue(TEXT("movement baseline records the pawn"), (FWS2FirstStepsTestAccess::UpdateGuided(*Fixture.Mode), true));
	Fixture.Mode->CollectMaterials(Fixture.Pawn, 4);
	TestEqual(TEXT("collect before moving does not complete a later step"), Profile->FirstStepsMask, 0);
	// Use a clean run for the ordered confirmation.
	FWS2FirstStepsTestAccess::PrepareSecondRun(*Fixture.Mode);
	Fixture.Mode->StartRun();
	if (!TestTrue(TEXT("clean ordered run starts"), Fixture.Mode->IsRunStarted()))
	{
		return false;
	}
	TestEqual(TEXT("ordered run starts at zero"), Profile->FirstStepsMask, 0);
	FWS2FirstStepsTestAccess::UpdateGuided(*Fixture.Mode);
	// Real pawn travel confirms movement; a small step below the threshold does not.
	Fixture.Pawn->SetActorLocation(Fixture.Pawn->GetActorLocation() + FVector(40.f, 0.f, 0.f));
	FWS2FirstStepsTestAccess::UpdateGuided(*Fixture.Mode);
	TestEqual(TEXT("a tiny move does not confirm movement yet"), Profile->FirstStepsMask, 0);
	Fixture.Pawn->SetActorLocation(Fixture.Pawn->GetActorLocation() + FVector(MoveDistanceThreshold, 0.f, 0.f));
	FWS2FirstStepsTestAccess::UpdateGuided(*Fixture.Mode);
	TestEqual(TEXT("real travel confirms the movement step"), Profile->FirstStepsMask, 1);
	TestTrue(TEXT("state shows the movement step done"), Fixture.Mode->GetState().FirstStepsMask == 1);
	TestTrue(TEXT("guided flow stays active after movement"), Fixture.Mode->IsGuidedFirstStepsActive());

	// Collecting material through the real mode path confirms step two.
	Fixture.Mode->CollectMaterials(Fixture.Pawn, 5);
	TestEqual(TEXT("real material pickup confirms the collect step"), Profile->FirstStepsMask, 1 | 2);
	TestEqual(TEXT("guided version is stored on the profile"), Profile->FirstStepsVersion, 1);

	// Restart/transfer: an exported and re-imported profile continues with the
	// open step and never shows the completed steps again.
	FWS2ProfileSnapshot Snapshot = FWS2ProfileSnapshot::FromSaveGame(*Profile);
	FString ExportText;
	{
		ExportText = WS2ProfileBackup::Serialize(Snapshot);
	}
	FWS2ProfileSnapshot Parsed;
	TestTrue(TEXT("guided profile export parses"), WS2ProfileBackup::Parse(ExportText, Parsed));
	UWS2SaveGame* ResumedProfile = NewObject<UWS2SaveGame>(Fixture.Mode);
	Parsed.ApplyTo(*ResumedProfile);
	ResumedProfile->Runs = 1;
	ResumedProfile->BestWave = 1;
	FWS2FirstStepsTestAccess::SetProfile(*Fixture.Mode, ResumedProfile);
	FWS2FirstStepsTestAccess::PrepareSecondRun(*Fixture.Mode);
	Fixture.Mode->StartRun();
	TestTrue(TEXT("restarted profile resumes the guided flow"), Fixture.Mode->IsGuidedFirstStepsActive());
	TestEqual(TEXT("restart keeps completed steps"), ResumedProfile->FirstStepsMask, 1 | 2);
	TestTrue(TEXT("resumed flow points at the shop step"), CurrentStep(ResumedProfile->FirstStepsMask) == EStep::Shop);
	TestEqual(TEXT("resumed header is step 3 of 4"),
		BuildHeader(Fixture.Mode->GetState().FirstStepsMask), FString(TEXT("ERSTE SCHRITTE · 3/4")));

	// Real shop opening confirms step three.
	Fixture.Mode->OpenShop(false);
	TestTrue(TEXT("shop opens"), Fixture.Mode->IsShopOpen());
	TestEqual(TEXT("real shop opening confirms the shop step"), ResumedProfile->FirstStepsMask, 1 | 2 | 4);
	TestTrue(TEXT("guided flow points at fusion"), CurrentStep(ResumedProfile->FirstStepsMask) == EStep::Fuse);

	// Real weapon fusion confirms step four and ends the flow.
	UWS2WeaponComponent* Second = Fixture.Pawn->AddOrUpgradeWeapon(TEXT("smg"), 0);
	if (!TestNotNull(TEXT("second weapon is available for the fusion"), Second))
	{
		return false;
	}
	const int32 Revision = FWS2FirstStepsTestAccess::GetShopRevision(*Fixture.Mode, Fixture.Pawn);
	TestTrue(TEXT("real fusion succeeds"), Revision != INDEX_NONE
		&& Fixture.Mode->FuseShopWeapons(0, 1, Fixture.Pawn, Revision));
	TestEqual(TEXT("fusion completes the guided flow"), ResumedProfile->FirstStepsMask, 15);
	TestTrue(TEXT("completed flow is marked done"), ResumedProfile->bFirstStepsDone);
	TestFalse(TEXT("completed flow is no longer active"), Fixture.Mode->IsGuidedFirstStepsActive());
	TestFalse(TEXT("state deactivates the guided flow"), Fixture.Mode->GetState().bGuidedFirstStepsActive);

	// Finished profiles never see the flow again.
	FWS2FirstStepsTestAccess::PrepareSecondRun(*Fixture.Mode);
	Fixture.Mode->StartRun();
	TestFalse(TEXT("a new run after completion never shows the flow"), Fixture.Mode->IsGuidedFirstStepsActive());
	TestFalse(TEXT("the state stays inactive after completion"), Fixture.Mode->GetState().bGuidedFirstStepsActive);

	// Skip works on a fresh profile and stays permanent across a new run.
	UWS2SaveGame* SkipProfile = NewObject<UWS2SaveGame>(Fixture.Mode);
	FWS2FirstStepsTestAccess::SetProfile(*Fixture.Mode, SkipProfile);
	FWS2FirstStepsTestAccess::PrepareSecondRun(*Fixture.Mode);
	Fixture.Mode->StartRun();
	TestTrue(TEXT("fresh profile for skip is active"), Fixture.Mode->IsGuidedFirstStepsActive());
	Fixture.Mode->SkipGuidedFirstSteps();
	TestTrue(TEXT("skip marks the flow done"), SkipProfile->bFirstStepsDone);
	TestFalse(TEXT("skip deactivates the flow immediately"), Fixture.Mode->IsGuidedFirstStepsActive());
	TestFalse(TEXT("skip clears the HUD state"), Fixture.Mode->GetState().bGuidedFirstStepsActive);
	TestEqual(TEXT("skip does not fake completed steps"), SkipProfile->FirstStepsMask, 0);
	FWS2FirstStepsTestAccess::PrepareSecondRun(*Fixture.Mode);
	Fixture.Mode->StartRun();
	TestFalse(TEXT("a skipped profile never sees the flow again"), Fixture.Mode->IsGuidedFirstStepsActive());
	Fixture.Mode->SkipGuidedFirstSteps();
	TestFalse(TEXT("skipping again is harmless"), Fixture.Mode->IsGuidedFirstStepsActive());
	return true;
}
#endif
