#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "WS2ArenaCamera.h"
#include "WS2CameraImpactTypes.h"
#include "WS2ImpactMotionSettings.h"
#include "WS2InterfaceStyle.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	void CollectTextBlocks(const TSharedRef<SWidget>& Widget, TArray<TSharedPtr<STextBlock>>& Out)
	{
		if (!Widget->GetVisibility().IsVisible())
		{
			return;
		}
		if (Widget->GetType() == FName(TEXT("STextBlock")))
		{
			TSharedPtr<STextBlock> Block = StaticCastSharedRef<STextBlock>(Widget);
			if (!Block->GetText().ToString().TrimStartAndEnd().IsEmpty())
			{
				Out.Add(Block);
			}
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				CollectTextBlocks(Children->GetChildAt(Index), Out);
			}
		}
	}

	TSharedPtr<STextBlock> FindTextBlock(const TSharedRef<SWidget>& Root, const FString& Needle)
	{
		TArray<TSharedPtr<STextBlock>> Blocks;
		CollectTextBlocks(Root, Blocks);
		for (const TSharedPtr<STextBlock>& Block : Blocks)
		{
			if (Block->GetText().ToString().Contains(Needle))
			{
				return Block;
			}
		}
		return nullptr;
	}

	/** Real click on the setting row: SButton executes its click handler on mouse-down. */
	void ClickSettingButton(const TSharedPtr<SButton>& Button)
	{
		if (!Button.IsValid())
		{
			return;
		}
		Button->SetClickMethod(EButtonClickMethod::MouseDown);
		TSet<FKey> Pressed;
		Pressed.Add(EKeys::LeftMouseButton);
		const FPointerEvent MouseDown(0, FVector2D::ZeroVector, FVector2D::ZeroVector, Pressed,
			EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		Button->OnMouseButtonDown(FGeometry(), MouseDown);
	}

	TSharedPtr<SButton> FindButtonForTextBlock(const TSharedPtr<STextBlock>& Block)
	{
		TSharedPtr<SWidget> Widget = Block.IsValid() ? Block->GetParentWidget() : nullptr;
		while (Widget.IsValid())
		{
			const FName Type = Widget->GetType();
			if (Type == FName(TEXT("SButton")) || Type == FName(TEXT("SWS2FocusButton")))
			{
				return StaticCastSharedRef<SButton>(Widget.ToSharedRef());
			}
			Widget = Widget->GetParentWidget();
		}
		return nullptr;
	}

	/** Isolates disk writes AND restores the cached live choice, including on failure. */
	struct FScopedScreenShakeFixture
	{
		FString OriginalIni = GGameUserSettingsIni;
		bool bOriginalShakeOff = WS2InterfaceStyle::ScreenShakeOffEnabled();
		FString TestIni;
		FScopedScreenShakeFixture()
		{
			TestIni = FConfigCacheIni::NormalizeConfigIniPath(FPaths::CreateTempFilename(
				*FPaths::ProjectSavedDir(), TEXT("WS2ScreenShakeOff-"), TEXT(".ini")));
			GConfig->Add(TestIni, FConfigFile());
			GGameUserSettingsIni = TestIni;
		}
		~FScopedScreenShakeFixture()
		{
			WS2InterfaceStyle::SetScreenShakeOffEnabled(bOriginalShakeOff);
			GGameUserSettingsIni = OriginalIni;
			GConfig->UnloadFile(TestIni);
			IFileManager::Get().Delete(*TestIni, false, true);
		}
	};
}

struct FWS2ScreenShakeOffTestAccess
{
	static TSharedRef<SWidget> BuildReadabilityBody(AWS2PlayerController& Controller, bool bTouch)
	{
		return Controller.BuildReadabilityOptionsBody(bTouch);
	}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ScreenShakeOffPersistenceTest, "WS2.Options.ScreenShakeOff.Persistence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ScreenShakeOffPersistenceTest::RunTest(const FString& Parameters)
{
	if (!TestNotNull(TEXT("config cache"), GConfig))
	{
		return false;
	}
	FScopedScreenShakeFixture Fixture;
	// Static preference cache: force the default before checking it.
	WS2InterfaceStyle::SetScreenShakeOffEnabled(false);
	TestFalse(TEXT("screen shake off starts off"), WS2InterfaceStyle::ScreenShakeOffEnabled());

	WS2InterfaceStyle::SetScreenShakeOffEnabled(true);
	TestTrue(TEXT("screen shake off can be enabled"), WS2InterfaceStyle::ScreenShakeOffEnabled());
	GConfig->Flush(false, Fixture.TestIni);
	bool bStored = false;
	TestTrue(TEXT("screen shake off persists in WS2.Interface"),
		GConfig->GetBool(TEXT("WS2.Interface"), TEXT("ScreenShakeOff"), bStored, Fixture.TestIni) && bStored);

	WS2InterfaceStyle::SetScreenShakeOffEnabled(false);
	TestFalse(TEXT("screen shake off can be disabled again"), WS2InterfaceStyle::ScreenShakeOffEnabled());
	GConfig->Flush(false, Fixture.TestIni);
	bStored = true;
	TestTrue(TEXT("disabled screen shake off is written to the settings file"),
		GConfig->GetBool(TEXT("WS2.Interface"), TEXT("ScreenShakeOff"), bStored, Fixture.TestIni) && !bStored);

	// Full preference reset restores the default (off) in memory and on disk.
	WS2InterfaceStyle::SetScreenShakeOffEnabled(true);
	WS2InterfaceStyle::ResetPreferences();
	TestFalse(TEXT("reset restores screen shake off to off"), WS2InterfaceStyle::ScreenShakeOffEnabled());
	GConfig->Flush(false, Fixture.TestIni);
	bStored = true;
	TestTrue(TEXT("reset writes screen shake off as off"),
		GConfig->GetBool(TEXT("WS2.Interface"), TEXT("ScreenShakeOff"), bStored, Fixture.TestIni) && !bStored);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ScreenShakeOffCameraTest, "WS2.Options.ScreenShakeOff.CameraImpact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ScreenShakeOffCameraTest::RunTest(const FString& Parameters)
{
	if (!TestNotNull(TEXT("config cache"), GConfig))
	{
		return false;
	}
	FScopedScreenShakeFixture Fixture;
	WS2InterfaceStyle::SetScreenShakeOffEnabled(false);

	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2PlayerPawn* Pawn = World->SpawnActor<AWS2PlayerPawn>(FVector::ZeroVector, FRotator::ZeroRotator);
	AWS2ArenaCamera* Camera = World->SpawnActor<AWS2ArenaCamera>();
	if (!Pawn || !Camera)
	{
		AddError(TEXT("Could not set up screen-shake test actors"));
		World->DestroyWorld(false);
		return false;
	}
	Camera->SetTargetPlayer(Pawn);

	const auto MakeImpact = [](int32 Sequence, EWS2CameraImpactKind Kind)
	{
		FWS2CameraImpact Impact;
		Impact.Sequence = Sequence;
		Impact.RunSerial = 1;
		Impact.Kind = Kind;
		// Right next to the pawn (origin), inside every impact range.
		Impact.WorldOrigin = FVector(10.0, 10.0, 0.0);
		return Impact;
	};

	// Baseline: with the option off the camera accepts a kill impact (shake).
	Camera->ApplyCombatImpact(MakeImpact(1, EWS2CameraImpactKind::Kill), Pawn);
	TestEqual(TEXT("option off: kill impact produces one shake"), Camera->GetShakeCount(), 1);
	TestEqual(TEXT("option off: kill impact produces no punch"), Camera->GetPunchCount(), 0);

	// Turn the option on: every impact kind from weapons, hits, explosions and
	// boss actions (kill, elite hit, critical, ability, elite down, boss down)
	// is suppressed, and other feedback controls stay untouched.
	const float MotionScaleBefore = WS2ImpactMotion::Scale();
	const float FlashScaleBefore = WS2InterfaceStyle::FlashScale();
	WS2InterfaceStyle::SetScreenShakeOffEnabled(true);
	TestTrue(TEXT("option on leaves impact motion scale untouched"), FMath::IsNearlyEqual(WS2ImpactMotion::Scale(), MotionScaleBefore));
	TestTrue(TEXT("option on leaves flash scale untouched"), FMath::IsNearlyEqual(WS2InterfaceStyle::FlashScale(), FlashScaleBefore));
	int32 Sequence = 2;
	for (const EWS2CameraImpactKind Kind : { EWS2CameraImpactKind::Kill, EWS2CameraImpactKind::EliteHit,
		EWS2CameraImpactKind::Critical, EWS2CameraImpactKind::Ability, EWS2CameraImpactKind::EliteDown,
		EWS2CameraImpactKind::BossDown })
	{
		Camera->ApplyCombatImpact(MakeImpact(Sequence++, Kind), Pawn);
	}
	TestEqual(TEXT("option on: no camera shake from any impact kind"), Camera->GetShakeCount(), 1);
	TestEqual(TEXT("option on: no camera punch from any impact kind"), Camera->GetPunchCount(), 0);

	// Option off again: the very same sequence numbers are accepted now. This
	// fails if the option is removed or decoupled from the camera impact path.
	WS2InterfaceStyle::SetScreenShakeOffEnabled(false);
	Camera->ApplyCombatImpact(MakeImpact(2, EWS2CameraImpactKind::Kill), Pawn);
	TestEqual(TEXT("option off again: skipped kill impact shakes"), Camera->GetShakeCount(), 2);
	Camera->ApplyCombatImpact(MakeImpact(3, EWS2CameraImpactKind::BossDown), Pawn);
	TestEqual(TEXT("option off again: boss-down impact shakes"), Camera->GetShakeCount(), 3);
	TestEqual(TEXT("option off again: boss-down impact punches"), Camera->GetPunchCount(), 1);

	// And on once more: even the strongest boss action stays suppressed.
	WS2InterfaceStyle::SetScreenShakeOffEnabled(true);
	Camera->ApplyCombatImpact(MakeImpact(4, EWS2CameraImpactKind::Critical), Pawn);
	TestEqual(TEXT("option on again: critical impact adds no shake"), Camera->GetShakeCount(), 3);
	TestEqual(TEXT("option on again: critical impact adds no punch"), Camera->GetPunchCount(), 1);

	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ScreenShakeOffUiTest, "WS2.Options.ScreenShakeOff.UiRow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ScreenShakeOffUiTest::RunTest(const FString& Parameters)
{
	if (!TestNotNull(TEXT("config cache"), GConfig))
	{
		return false;
	}
	FScopedScreenShakeFixture Fixture;
	WS2InterfaceStyle::SetScreenShakeOffEnabled(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	AWS2PlayerController* Controller = World->SpawnActor<AWS2PlayerController>();
	if (!TestNotNull(TEXT("test controller"), Controller))
	{
		World->DestroyWorld(false);
		return false;
	}

	// The real options body (desktop and touch) must contain the row and its help
	// text; clicking the row toggles the setting and persists it like the other
	// options. Removing the row from the options UI fails this test.
	for (const bool bTouch : { false, true })
	{
		const FString Mode = bTouch ? TEXT("touch") : TEXT("desktop");
		const TSharedRef<SWidget> Body = FWS2ScreenShakeOffTestAccess::BuildReadabilityBody(*Controller, bTouch);
		const TSharedPtr<STextBlock> Label = FindTextBlock(Body, TEXT("Bildschirm-Erschütterung aus"));
		if (!TestTrue(*FString::Printf(TEXT("%s: options body has the screen-shake-off row"), *Mode), Label.IsValid()))
		{
			continue;
		}
		TestEqual(*FString::Printf(TEXT("%s: row shows the option and its default state"), *Mode),
			Label->GetText().ToString(), FString(TEXT("Bildschirm-Erschütterung aus  ·  AUS")));
		TestTrue(*FString::Printf(TEXT("%s: options body explains screen shake off"), *Mode),
			FindTextBlock(Body, TEXT("BILDSCHIRM-ERSCHÜTTERUNG AUS unterdrückt")).IsValid());
		const TSharedPtr<SButton> RowButton = FindButtonForTextBlock(Label);
		if (!TestTrue(*FString::Printf(TEXT("%s: row is a clickable setting button"), *Mode), RowButton.IsValid()))
		{
			continue;
		}
		ClickSettingButton(RowButton);
		TestTrue(*FString::Printf(TEXT("%s: clicking the row enables screen shake off"), *Mode),
			WS2InterfaceStyle::ScreenShakeOffEnabled());
		GConfig->Flush(false, Fixture.TestIni);
		bool bStored = false;
		TestTrue(*FString::Printf(TEXT("%s: enabled screen shake off is persisted"), *Mode),
			GConfig->GetBool(TEXT("WS2.Interface"), TEXT("ScreenShakeOff"), bStored, Fixture.TestIni) && bStored);
		TestEqual(*FString::Printf(TEXT("%s: row shows the enabled state"), *Mode),
			Label->GetText().ToString(), FString(TEXT("Bildschirm-Erschütterung aus  ·  AN")));
		ClickSettingButton(RowButton);
		TestFalse(*FString::Printf(TEXT("%s: clicking again disables screen shake off"), *Mode),
			WS2InterfaceStyle::ScreenShakeOffEnabled());
		GConfig->Flush(false, Fixture.TestIni);
		bStored = true;
		TestTrue(*FString::Printf(TEXT("%s: disabled screen shake off is persisted"), *Mode),
			GConfig->GetBool(TEXT("WS2.Interface"), TEXT("ScreenShakeOff"), bStored, Fixture.TestIni) && !bStored);
		TestEqual(*FString::Printf(TEXT("%s: row shows the disabled state"), *Mode),
			Label->GetText().ToString(), FString(TEXT("Bildschirm-Erschütterung aus  ·  AUS")));
	}
	World->DestroyWorld(false);
	return true;
}

#endif
