#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2TouchControls.h"

namespace
{
	const EAutomationTestFlags TouchTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	bool LayoutHasUniqueActions(const WS2Touch::FLayout& Layout)
	{
		bool Seen[WS2Touch::ActionCount] = {};
		for (int32 Index = 0; Index < WS2Touch::ControlCount; ++Index)
		{
			const int32 Action = static_cast<int32>(Layout.Controls[Index]);
			if (Action < 0 || Action >= WS2Touch::ActionCount || Seen[Action])
			{
				return false;
			}
			Seen[Action] = true;
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2TouchDefaultsTest, "WS2.Input.Touch.LayoutDefaults", TouchTestFlags)

bool FWS2TouchDefaultsTest::RunTest(const FString& Parameters)
{
	using namespace WS2Touch;
	const FLayout Layout = Defaults();
	TestTrue(TEXT("Every control has a compatible, unique action"), LayoutHasUniqueActions(Layout));
	TestEqual(TEXT("Y is the shop slap"), static_cast<int32>(Layout.Controls[static_cast<int32>(EControl::FaceY)]), static_cast<int32>(EAction::Slap));
	TestEqual(TEXT("D-pad up moves forward"), static_cast<int32>(Layout.Controls[static_cast<int32>(EControl::DPadUp)]), static_cast<int32>(EAction::MoveUp));
	TestEqual(TEXT("Left shoulder evades"), static_cast<int32>(Layout.Controls[static_cast<int32>(EControl::ShoulderL)]), static_cast<int32>(EAction::Evade));
	TestTrue(TEXT("Controller starts enabled"), Layout.bEnabled);
	TestEqual(TEXT("Default touch size is 100 percent"), Layout.SizePercent, 100);
	for (int32 Index = 0; Index < ControlCount; ++Index)
	{
		TestTrue(TEXT("Every default action is compatible with its control"),
			IsCompatible(static_cast<EControl>(Index), Layout.Controls[Index]));
	}
	TestFalse(TEXT("The D-pad cannot fire"), IsCompatible(EControl::DPadUp, EAction::Fire));
	TestFalse(TEXT("Face buttons cannot move"), IsCompatible(EControl::FaceA, EAction::MoveUp));
	TestTrue(TEXT("Shoulders accept a shop action"), IsCompatible(EControl::ShoulderR, EAction::ShopReroll));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2TouchSanitizeTest, "WS2.Input.Touch.Sanitize", TouchTestFlags)

bool FWS2TouchSanitizeTest::RunTest(const FString& Parameters)
{
	using namespace WS2Touch;
	FLayout Broken = Defaults();
	Broken.SizePercent = 999;
	Broken.MarginPercent = -4;
	Broken.DPadOffsetX = 140;
	Broken.FaceOffsetY = -140;
	Broken.Controls[static_cast<int32>(EControl::DPadUp)] = EAction::Pause;
	Broken.Controls[static_cast<int32>(EControl::FaceB)] = EAction::Fire;
	const FLayout Fixed = Sanitize(Broken);
	TestEqual(TEXT("Oversized scale snaps to the largest step"), Fixed.SizePercent, 130);
	TestEqual(TEXT("Negative margin snaps to zero"), Fixed.MarginPercent, 0);
	TestEqual(TEXT("Oversized D-pad offset clamps to 100"), Fixed.DPadOffsetX, 100);
	TestEqual(TEXT("Oversized face offset clamps to -100"), Fixed.FaceOffsetY, -100);
	TestEqual(TEXT("Incompatible D-pad action falls back to forward"),
		static_cast<int32>(Fixed.Controls[static_cast<int32>(EControl::DPadUp)]), static_cast<int32>(EAction::MoveUp));
	TestEqual(TEXT("Duplicate face action falls back to close"),
		static_cast<int32>(Fixed.Controls[static_cast<int32>(EControl::FaceB)]), static_cast<int32>(EAction::ShopClose));
	TestTrue(TEXT("Sanitize leaves no duplicates"), LayoutHasUniqueActions(Fixed));

	FLayout Sizes = Defaults();
	Sizes.SizePercent = 118;
	TestEqual(TEXT("118 snaps to 115"), Sanitize(Sizes).SizePercent, 115);
	Sizes.MarginPercent = 5;
	TestEqual(TEXT("Margin 5 snaps to 4"), Sanitize(Sizes).MarginPercent, 4);

	FLayout AllDuplicates = Defaults();
	for (int32 Index = 0; Index < ControlCount; ++Index)
	{
		AllDuplicates.Controls[Index] = EAction::MoveUp;
	}
	const FLayout Recovered = Sanitize(AllDuplicates);
	TestTrue(TEXT("A layout with every duplicate recovers to unique actions"),
		LayoutHasUniqueActions(Recovered));
	for (int32 Index = 0; Index < ControlCount; ++Index)
	{
		TestTrue(TEXT("Recovered action is compatible"),
			IsCompatible(static_cast<EControl>(Index), Recovered.Controls[Index]));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2TouchConfigTest, "WS2.Input.Touch.Config", TouchTestFlags)

bool FWS2TouchConfigTest::RunTest(const FString& Parameters)
{
	using namespace WS2Touch;
	FLayout Layout = Defaults();
	Layout.bEnabled = false;
	Layout.SizePercent = 130;
	Layout.MarginPercent = 6;
	Layout.bLeftHanded = true;
	Layout.bOneHand = true;
	Layout.bVibration = false;
	Layout.DPadOffsetX = 50;
	Layout.DPadOffsetY = -25;
	Layout.FaceOffsetX = 75;
	Layout.FaceOffsetY = -50;
	Layout.Controls[static_cast<int32>(EControl::FaceY)] = EAction::Slap;
	Layout.Controls[static_cast<int32>(EControl::FaceA)] = EAction::Pause;
	const TMap<FString, FString> Values = ToConfig(Layout);
	const FLayout Restored = FromConfig(Values);
	TestFalse(TEXT("Enabled state survives the round trip"), Restored.bEnabled);
	TestEqual(TEXT("Size survives the round trip"), Restored.SizePercent, 130);
	TestEqual(TEXT("Margin survives the round trip"), Restored.MarginPercent, 6);
	TestTrue(TEXT("Handedness survives the round trip"), Restored.bLeftHanded);
	TestTrue(TEXT("One-hand profile survives the round trip"), Restored.bOneHand);
	TestFalse(TEXT("Vibration off survives the round trip"), Restored.bVibration);
	TestEqual(TEXT("D-pad X offset survives the round trip"), Restored.DPadOffsetX, 50);
	TestEqual(TEXT("D-pad Y offset survives the round trip"), Restored.DPadOffsetY, -25);
	TestEqual(TEXT("Face X offset survives the round trip"), Restored.FaceOffsetX, 75);
	TestEqual(TEXT("Face Y offset survives the round trip"), Restored.FaceOffsetY, -50);
	TestEqual(TEXT("Rebound A survives the round trip"),
		static_cast<int32>(Restored.Controls[static_cast<int32>(EControl::FaceA)]), static_cast<int32>(EAction::Pause));
	TestEqual(TEXT("Y still slaps after the round trip"),
		static_cast<int32>(Restored.Controls[static_cast<int32>(EControl::FaceY)]), static_cast<int32>(EAction::Slap));

	TMap<FString, FString> Garbage;
	Garbage.Add(TEXT("SizePercent"), TEXT("banana"));
	Garbage.Add(TEXT("MarginPercent"), TEXT("-99"));
	Garbage.Add(TEXT("Control_FaceY"), TEXT("Teleport"));
	Garbage.Add(TEXT("DPadOffsetX"), TEXT("banana"));
	const FLayout Fallback = FromConfig(Garbage);
	TestEqual(TEXT("Unknown text falls back to the default size"), Fallback.SizePercent, 100);
	TestEqual(TEXT("Unknown margin falls back to zero"), Fallback.MarginPercent, 0);
	TestEqual(TEXT("Unknown action falls back to the default Y action"),
		static_cast<int32>(Fallback.Controls[static_cast<int32>(EControl::FaceY)]), static_cast<int32>(EAction::Slap));
	TestTrue(TEXT("Garbage config still produces unique actions"), LayoutHasUniqueActions(Fallback));
	TestEqual(TEXT("Garbage offset falls back to zero"), Fallback.DPadOffsetX, 0);

	FLayout Preset = Defaults();
	TestTrue(TEXT("Default layout is the both-hands preset"), PresetFor(Preset) == EPreset::BothHands);
	Preset = ApplyPreset(Preset, EPreset::OneHandRight);
	TestTrue(TEXT("One-hand right enables one-hand and right side"), Preset.bOneHand && !Preset.bLeftHanded);
	TestTrue(TEXT("One-hand right is reported as its preset"), PresetFor(Preset) == EPreset::OneHandRight);
	Preset = ApplyPreset(Preset, EPreset::OneHandLeft);
	TestTrue(TEXT("One-hand left enables one-hand and left side"), Preset.bOneHand && Preset.bLeftHanded);
	TestTrue(TEXT("One-hand left is reported as its preset"), PresetFor(Preset) == EPreset::OneHandLeft);
	TestTrue(TEXT("Preset labels are readable"), FString(PresetLabel(EPreset::OneHandLeft)).Contains(TEXT("links")));
	Preset = ApplyPreset(Preset, EPreset::BothHands);
	TestFalse(TEXT("Both-hands preset clears one-hand"), Preset.bOneHand);
	const FLayout Nudged = NudgeCluster(Defaults(), true, 25, 0);
	TestEqual(TEXT("Nudge moves the face cluster right"), Nudged.FaceOffsetX, 25);
	TestEqual(TEXT("Nudge leaves the D-pad alone"), Nudged.DPadOffsetX, 0);
	FLayout Bounded = Defaults();
	Bounded.FaceOffsetX = 100;
	TestEqual(TEXT("Nudge stops at the saved offset limit"), NudgeCluster(Bounded, true, 25, 0).FaceOffsetX, 100);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2TouchNextActionTest, "WS2.Input.Touch.NextAction", TouchTestFlags)

bool FWS2TouchNextActionTest::RunTest(const FString& Parameters)
{
	using namespace WS2Touch;
	const FLayout Before = Defaults();
	const FLayout After = NextAction(Before, EControl::FaceA);
	TestTrue(TEXT("Cycling a face button changes the action"),
		After.Controls[static_cast<int32>(EControl::FaceA)]
			!= Before.Controls[static_cast<int32>(EControl::FaceA)]);
	TestTrue(TEXT("Cycling never duplicates another control"), LayoutHasUniqueActions(After));
	TestTrue(TEXT("Cycling keeps the action compatible"),
		IsCompatible(EControl::FaceA, After.Controls[static_cast<int32>(EControl::FaceA)]));

	FLayout Tried = Before;
	for (int32 Step = 0; Step < 24; ++Step)
	{
		Tried = NextAction(Tried, EControl::FaceA);
		if (Tried.Controls[static_cast<int32>(EControl::FaceA)] == Before.Controls[static_cast<int32>(EControl::FaceA)])
		{
			break;
		}
		TestTrue(TEXT("Every cycle step stays compatible and unique"),
			IsCompatible(EControl::FaceA, Tried.Controls[static_cast<int32>(EControl::FaceA)])
			&& LayoutHasUniqueActions(Tried));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2TouchSlapGateTest, "WS2.Input.Touch.SlapGate", TouchTestFlags)

bool FWS2TouchSlapGateTest::RunTest(const FString& Parameters)
{
	using namespace WS2Touch;
	TestTrue(TEXT("Finished player may slap a waiting team-mate"), SlapGate(true, true, false, false, false));
	TestFalse(TEXT("No slap while the shop is closed"), SlapGate(false, true, false, false, false));
	TestFalse(TEXT("No slap before the own shopping is done"), SlapGate(true, false, false, false, false));
	TestFalse(TEXT("No slap during a level-up choice"), SlapGate(true, true, true, false, false));
	TestFalse(TEXT("No slap while the menu is open"), SlapGate(true, true, false, true, false));
	TestFalse(TEXT("No slap while paused"), SlapGate(true, true, false, false, true));
	TestTrue(TEXT("Windows uses the middle mouse button for the same action"),
		SlapMouseKey() == EKeys::MiddleMouseButton);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2TouchMultiTouchTest, "WS2.Input.Touch.MultiTouch", TouchTestFlags)

bool FWS2TouchMultiTouchTest::RunTest(const FString& Parameters)
{
	using namespace WS2Touch;
	FHoldState Hold;
	TestEqual(TEXT("No finger is held at the start"), Hold.HeldCount(), 0);
	TestTrue(TEXT("No finger is held at the start"), Hold.MoveAxis().IsNearlyZero());

	Hold.Press(EAction::MoveUp);
	Hold.Press(EAction::MoveRight);
	TestEqual(TEXT("Two fingers hold two actions"), Hold.HeldCount(), 2);
	const FVector2D Diagonal = Hold.MoveAxis();
	TestTrue(TEXT("Up plus right moves diagonally"), FMath::IsNearlyEqual(Diagonal.X, 0.70710678f, 0.001f)
		&& FMath::IsNearlyEqual(Diagonal.Y, 0.70710678f, 0.001f));

	Hold.Release(EAction::MoveRight);
	TestTrue(TEXT("Releasing one finger keeps the other direction"), Hold.IsHeld(EAction::MoveUp));
	TestFalse(TEXT("The released direction is no longer held"), Hold.IsHeld(EAction::MoveRight));
	const FVector2D ForwardOnly = Hold.MoveAxis();
	TestTrue(TEXT("Only forward remains"), FMath::IsNearlyEqual(ForwardOnly.X, 0.0f, 0.001f)
		&& FMath::IsNearlyEqual(ForwardOnly.Y, 1.0f, 0.001f));

	Hold.Press(EAction::MoveUp);
	Hold.Release(EAction::MoveUp);
	TestTrue(TEXT("A second finger on the same button survives one release"),
		Hold.IsHeld(EAction::MoveUp));

	Hold.Clear();
	TestEqual(TEXT("Clear releases every finger"), Hold.HeldCount(), 0);

	Hold.Release(EAction::MoveUp);
	TestFalse(TEXT("Releasing without a press does not underflow"), Hold.IsHeld(EAction::MoveUp));
	FHoldState Many;
	for (int32 Index = 0; Index < 300; ++Index)
	{
		Many.Press(EAction::MoveLeft);
	}
	for (int32 Index = 0; Index < 255; ++Index)
	{
		Many.Release(EAction::MoveLeft);
	}
	TestFalse(TEXT("A saturated counter does not underflow when released"), Many.IsHeld(EAction::MoveLeft));
	return true;
}
#endif
