#include "WS2WeaponVisualProfile.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WS2Dart.h"
#include "WS2WeaponComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WeaponMotionTest, "WS2.Combat.WeaponMotion.StarterSignatures",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WeaponMotionTest::RunTest(const FString& Parameters)
{
	using namespace WS2WeaponVisual;
	using EStyle = EWS2WeaponStyle;
	struct FCase
	{
		const TCHAR* Id;
		EStyle Style;
		bool bSwing;
		bool bHeavyContact;
	};
	const FCase Starters[] = {
		{TEXT("pistol"), EStyle::Brass, false, false}, {TEXT("smg"), EStyle::Brass, false, false},
		{TEXT("chaingun"), EStyle::Brass, false, false}, {TEXT("shotgun"), EStyle::Scatter, false, true},
		{TEXT("sniper"), EStyle::Slug, false, true}, {TEXT("railgun"), EStyle::Rail, false, true},
		{TEXT("loeschwasser"), EStyle::Water, false, false}, {TEXT("tesla"), EStyle::Storm, false, false},
		{TEXT("sonic"), EStyle::Sonic, false, false}, {TEXT("musiknoten"), EStyle::Notes, false, false},
		{TEXT("ratschlaege"), EStyle::Directive, false, false}, {TEXT("hammer"), EStyle::Steel, true, false},
		{TEXT("wrench"), EStyle::Steel, true, false}, {TEXT("nunchaku"), EStyle::Steel, true, false},
		{TEXT("knife"), EStyle::Steel, true, false}, {TEXT("kettensaege"), EStyle::Steel, true, false},
	};
	for (const FCase& Starter : Starters)
	{
		const float Duration = AttackDuration(Starter.Id, Starter.Style, Starter.bSwing);
		const FAttackPose Contact = AttackPose(Starter.Id, Starter.Style, Starter.bSwing, 0.f);
		const FAttackPose Rest = AttackPose(Starter.Id, Starter.Style, Starter.bSwing, Duration);
		const bool bHose = Starter.Style == EStyle::Water;
		const float ExpectedBack = bHose ? 3.1f : Starter.bSwing ? 0.f : Starter.bHeavyContact ? 14.f : 6.f;
		const float ExpectedPitch = bHose ? -1.3f : Starter.bSwing ? 0.f : Starter.bHeavyContact ? 12.f : 5.f;
		TestTrue(FString::Printf(TEXT("%s keeps its contact transform and emitter"), Starter.Id),
			FMath::IsNearlyEqual(Contact.Back, ExpectedBack) && FMath::IsNearlyEqual(Contact.Pitch, ExpectedPitch)
			&& Contact.Side == 0.f && FMath::IsNearlyEqual(Contact.Lift, bHose ? 1.1f : 0.f)
			&& Contact.Yaw == 0.f && Contact.Roll == 0.f);
		TestTrue(FString::Printf(TEXT("%s returns both meshes to neutral"), Starter.Id),
			Rest.Back == 0.f && Rest.Side == 0.f && Rest.Lift == 0.f && Rest.Pitch == 0.f && Rest.Yaw == 0.f
			&& Rest.Roll == 0.f && Rest.BodyPitch == 0.f && Rest.BodyRoll == 0.f);
	}

	const FAttackPose Pistol = AttackPose(TEXT("pistol"), EStyle::Brass, false, 0.070f);
	const FAttackPose Hose = AttackPose(TEXT("loeschwasser"), EStyle::Water, false, 0.21f);
	TestTrue(TEXT("The hose holds a braced pressure pose through the sweep"),
		Hose.Back > 2.5f && Hose.Back < 4.5f && FMath::Abs(Hose.Pitch) < 3.f && Hose.BodyPitch > 3.f);
	const FString DartId(TEXT("dart"));
	const FAttackPose DartDraw = AttackPose(DartId, EStyle::Brass, false, -0.035f);
	const FAttackPose DartRelease = AttackPose(DartId, EStyle::Brass, false, 0.f);
	const FAttackPose DartRest = AttackPose(DartId, EStyle::Brass, false, AttackDuration(DartId, EStyle::Brass, false));
	TestTrue(TEXT("Dart is pinched at its own mesh origin and swings forward into release"),
		ModelId(DartId, EStyle::Brass) == DartId && EmitterLocal(DartId, EStyle::Brass).IsNearlyZero()
		&& DartDraw.Back > 5.f && DartRelease.Back < -3.f && DartDraw.Yaw < DartRelease.Yaw
		&& DartRest.Back == 0.f && DartRest.Lift == 0.f && DartRest.BodyRoll == 0.f);

	const FAttackPose Chaingun = AttackPose(TEXT("chaingun"), EStyle::Brass, false, 0.070f);
	TestTrue(TEXT("Kettenkanone settles within the starter cadence while the pistol slows to a stop"),
		AttackDuration(TEXT("chaingun"), EStyle::Brass, false) < 0.110f
		&& Chaingun.Yaw < -4.f && FMath::Abs(Pistol.Yaw) < 2.f);
	const FAttackPose Shotgun = AttackPose(TEXT("shotgun"), EStyle::Scatter, false, 0.055f);
	const FAttackPose Railgun = AttackPose(TEXT("railgun"), EStyle::Rail, false, 0.055f);
	const FAttackPose RailTail = AttackPose(TEXT("railgun"), EStyle::Rail, false, 0.150f);
	TestTrue(TEXT("Shotgun kicks sideways and railgun keeps a long axial shove"),
		Shotgun.Side > 3.f && Shotgun.Yaw > 4.f && FMath::Abs(Railgun.Side) < 1.f
		&& FMath::Abs(Railgun.Yaw) < 1.f && RailTail.Back > 7.f);
	const FAttackPose Hammer = AttackPose(TEXT("hammer"), EStyle::Steel, true, 0.105f);
	const FAttackPose Wrench = AttackPose(TEXT("wrench"), EStyle::Steel, true, 0.065f);
	const FAttackPose NunchakuFirstFrame = AttackPose(TEXT("nunchaku"), EStyle::Steel, true, 1.f / 60.f);
	const FAttackPose NunchakuRebound = AttackPose(TEXT("nunchaku"), EStyle::Steel, true, 0.120f);
	TestTrue(TEXT("Three melee silhouettes have distinct controlled follow-throughs"),
		Hammer.Lift > 14.f && Wrench.Lift < 6.f && Wrench.Yaw > 35.f
		&& NunchakuFirstFrame.Yaw > 0.f && NunchakuFirstFrame.Yaw < 27.f && NunchakuRebound.Yaw < -20.f);

	const FString KnifeId(TEXT("knife"));
	const FString SawId(TEXT("kettensaege"));
	const FAttackPose Knife = AttackPose(KnifeId, EStyle::Steel, true, 0.038f);
	const FAttackPose Saw = AttackPose(SawId, EStyle::Steel, true, 0.037f);
	TestTrue(TEXT("Knife and chainsaw keep their own mounted silhouette and contrasting strikes"),
		ModelId(KnifeId, EStyle::Steel) == KnifeId && ModelId(SawId, EStyle::Steel) == SawId
		&& Knife.Back < -8.f && Knife.Yaw > 16.f && Saw.Back < -4.f && FMath::Abs(Saw.Yaw) < 9.f
		&& FMath::Abs(Saw.BodyPitch) > FMath::Abs(Knife.BodyPitch)
		&& SoundFor(KnifeId, EStyle::Steel) != SoundFor(SawId, EStyle::Steel)
		&& SoundFor(KnifeId, EStyle::Steel) != SoundFor(TEXT("wrench"), EStyle::Steel));

	const FVector2D Fire = FVector2D(1.0, 0.0).GetRotated(170.0);
	const FVector2D Aim = FVector2D(1.0, 0.0).GetRotated(-170.0);
	const FString PistolId(TEXT("pistol"));
	TOptional<double> Turn;
	TestTrue(TEXT("The strike keeps its attack direction"),
		RecoveryFacing(PistolId, Fire, Aim, 0.6f, Turn).Equals(Fire, 1e-6));
	TestTrue(TEXT("Recovery interpolates across the shortest angle even at wraparound"),
		RecoveryFacing(PistolId, Fire, Aim, 0.825f, Turn).Equals(FVector2D(-1.0, 0.0), 1e-5));
	const FVector2D NearAim = RecoveryFacing(PistolId, Fire, Aim, 0.999f, Turn);
	TestTrue(TEXT("End of recovery joins aim without a final snap"),
		NearAim.Equals(Aim, 1e-4) && RecoveryFacing(PistolId, Fire, Aim, 1.f, Turn).Equals(Aim, 1e-6));

	const FVector2D East(1.0, 0.0);
	const FVector2D LeftTarget = East.GetRotated(179.0);
	const FVector2D RightTarget = East.GetRotated(-179.0);
	const FVector2D BeforeCrossing = RecoveryFacing(PistolId, East, LeftTarget, 0.825f, Turn);
	const FVector2D AfterCrossing = RecoveryFacing(PistolId, East, RightTarget, 0.835f, Turn);
	TestTrue(TEXT("A target moving across the back direction cannot reverse the return turn"),
		FVector2D::DotProduct(BeforeCrossing, AfterCrossing) > FMath::Cos(FMath::DegreesToRadians(12.0)));
	TestTrue(TEXT("The turn reaches the live target and clears between attacks"),
		RecoveryFacing(PistolId, East, RightTarget, 1.f, Turn).Equals(RightTarget, 1e-6) && !Turn.IsSet());
	TestTrue(TEXT("Catalogue weapons outside the starter set keep their existing facing"),
		RecoveryFacing(TEXT("other"), East, RightTarget, 0.9f, Turn).Equals(East, 1e-6)
		&& RecoveryFacing(TEXT("other"), East, RightTarget, 1.f, Turn).Equals(RightTarget, 1e-6));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2DartMagazineCheckpoint, "WS2.Combat.Dart.MagazineCheckpoint",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2DartMagazineCheckpoint::RunTest(const FString& Parameters)
{
	UWS2WeaponComponent* Slot = NewObject<UWS2WeaponComponent>();
	Slot->SetWeapon(TEXT("dart"));
	TestEqual(TEXT("An equipped dart weapon begins with twelve throws"), Slot->GetDartRoundsRemaining(), WS2Dart::MagazineSize);
	Slot->RestoreCheckpointTiming(1.25f, 723, 0);
	Slot->SetWeapon(TEXT("dart"), 1);
	TestTrue(TEXT("A tier upgrade preserves an interrupted reload and its random state"),
		Slot->GetDartRoundsRemaining() == 0 && Slot->GetCheckpointCooldown() == 1.25f
		&& Slot->GetCheckpointRandomState() == 723 && Slot->GetTier() == 1);
	Slot->ClearWeapon();
	TestEqual(TEXT("An empty slot exposes no dart magazine"), Slot->GetDartRoundsRemaining(), INDEX_NONE);
	Slot->SetWeapon(TEXT("dart"));
	Slot->RestoreCheckpointTiming(0.20f, 900);
	TestTrue(TEXT("Legacy data restores a full dart magazine with the saved attack cooldown"),
		Slot->GetDartRoundsRemaining() == WS2Dart::MagazineSize && Slot->GetCheckpointCooldown() == 0.20f);
	return true;
}

#endif
