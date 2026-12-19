#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WS2StageThreeMotion.h"
#include "WS2StageThreeProofView.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2StageThreeMotionTest, "WS2.Combat.CharacterMotion.StageThreeTransitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2StageThreeMotionTest::RunTest(const FString& Parameters)
{
	using namespace WS2StageThree;

	// Hit flinch: zero at rest, fast rise, bounded peak, smooth return.
	TestTrue(TEXT("hit flinch is zero before it starts"), FMath::IsNearlyZero(HitReactPulse(-0.01f)));
	TestTrue(TEXT("hit flinch is zero at the end"), FMath::IsNearlyZero(HitReactPulse(HitReactDuration)));
	TestTrue(TEXT("hit flinch is zero after the window"), FMath::IsNearlyZero(HitReactPulse(HitReactDuration + 0.2f)));
	float PreviousPulse = 0.f;
	float PeakPulse = 0.f;
	float PeakAge = 0.f;
	for (int32 Step = 1; Step <= 6; ++Step)
	{
		const float Age = Step * 0.01f;
		const float Pulse = HitReactPulse(Age);
		TestTrue(TEXT("hit flinch rises monotonically at the start"), Pulse > PreviousPulse);
		if (Pulse > PeakPulse)
		{
			PeakPulse = Pulse;
			PeakAge = Age;
		}
		PreviousPulse = Pulse;
	}
	TestTrue(TEXT("hit flinch reaches a strong readable peak"), PeakPulse > 0.75f);
	TestTrue(TEXT("hit flinch peaks inside the first third of its window"), PeakAge >= 0.03f && PeakAge <= 0.10f);
	TestTrue(TEXT("hit flinch never overshoots"), HitReactPulse(0.08f) <= 1.f + KINDA_SMALL_NUMBER);
	TestTrue(TEXT("hit flinch has decayed by three quarters"), HitReactPulse(HitReactDuration * 0.75f) < PeakPulse * 0.8f);

	// Exponential blend weight: bounded, smooth, no overshoot and settles.
	const float StepOne = BlendWeight(0.f, 1.f, 10.f, 0.016f);
	const float StepTwo = BlendWeight(StepOne, 1.f, 10.f, 0.016f);
	TestTrue(TEXT("blend weight moves toward its target"), StepOne > 0.f && StepOne < 1.f);
	TestTrue(TEXT("blend weight keeps moving without a jump"), StepTwo > StepOne && StepTwo < 1.f);
	TestTrue(TEXT("blend weight never overshoots"), BlendWeight(0.99f, 1.f, 50.f, 0.1f) <= 1.f);
	TestTrue(TEXT("zero delta keeps the weight"), FMath::IsNearlyEqual(BlendWeight(0.3f, 1.f, 10.f, 0.f), 0.3f, 0.001f));
	TestTrue(TEXT("blend weight converges"), BlendWeight(0.f, 1.f, 10.f, 1.0f) > 0.99f);

	// Separate take crossfade: partition of unity across idle, walk and run.
	const FLocomotionBlend Idle = LocomotionBlend(false, false, 0.f);
	TestTrue(TEXT("standing is full idle"), FMath::IsNearlyEqual(Idle.Idle, 1.f) && Idle.Walk == 0.f && Idle.Run == 0.f);
	const FLocomotionBlend Evade = LocomotionBlend(false, true, 0.f);
	TestTrue(TEXT("evade uses the run take"), Evade.Run == 1.f && Evade.Idle == 0.f && Evade.Walk == 0.f);
	const FLocomotionBlend Start = LocomotionBlend(true, false, 0.f);
	TestTrue(TEXT("a moving start blends from idle"), Start.Idle > 0.99f && Start.Sum() > 0.99f);
	const FLocomotionBlend HalfWalk = LocomotionBlend(true, false, 75.f);
	TestTrue(TEXT("low speed blends idle into walk"), HalfWalk.Idle > 0.2f && HalfWalk.Walk > 0.2f && HalfWalk.Run == 0.f);
	TestTrue(TEXT("low speed keeps the weight sum at one"), FMath::IsNearlyEqual(HalfWalk.Sum(), 1.f, 0.001f));
	const FLocomotionBlend Walk = LocomotionBlend(true, false, 150.f);
	TestTrue(TEXT("walking speed is full walk"), FMath::IsNearlyEqual(Walk.Walk, 1.f) && Walk.Run == 0.f);
	const FLocomotionBlend HalfRun = LocomotionBlend(true, false, 215.f);
	TestTrue(TEXT("mid speed crossfades walk into run"), HalfRun.Walk > 0.2f && HalfRun.Run > 0.2f && HalfRun.Idle == 0.f);
	TestTrue(TEXT("mid speed keeps the weight sum at one"), FMath::IsNearlyEqual(HalfRun.Sum(), 1.f, 0.001f));
	const FLocomotionBlend Sprint = LocomotionBlend(true, false, 430.f);
	TestTrue(TEXT("sprint is full run"), FMath::IsNearlyEqual(Sprint.Run, 1.f) && Sprint.Idle == 0.f);
	const FLocomotionBlend Extreme = LocomotionBlend(true, false, 100000.f);
	TestTrue(TEXT("extreme speed stays bounded"), FMath::IsNearlyEqual(Extreme.Run, 1.f) && Extreme.Sum() <= 1.f + KINDA_SMALL_NUMBER);

	// Cycle crossings: exactly two footfalls and two passing poses per loop.
	TestFalse(TEXT("mid stride is not a contact"), FootfallContactCrossed(0.70f, 0.80f));
	TestTrue(TEXT("crossing half a cycle is a contact"), FootfallContactCrossed(0.40f, 0.60f));
	TestTrue(TEXT("wrapping the cycle is a contact"), FootfallContactCrossed(0.95f, 0.05f));
	TestFalse(TEXT("a contact is not reported twice"), FootfallContactCrossed(0.01f, 0.06f));
	TestTrue(TEXT("passing pose between contacts"), StridePassingCrossed(0.20f, 0.30f));
	TestTrue(TEXT("second passing pose"), StridePassingCrossed(0.70f, 0.80f));
	TestFalse(TEXT("contact is not a passing pose"), StridePassingCrossed(0.45f, 0.55f));
	TestFalse(TEXT("invalid phase never reports a cross"), FootfallContactCrossed(NAN, 0.5f));

	// Weapon swap raise: zero at the ends, peaks early, symmetric envelope.
	TestTrue(TEXT("weapon raise starts at rest"), FMath::IsNearlyZero(WeaponSwapLift(0.f)));
	TestTrue(TEXT("weapon raise ends at rest"), FMath::IsNearlyZero(WeaponSwapLift(WeaponSwapDuration)));
	TestTrue(TEXT("weapon raise is zero after the window"), FMath::IsNearlyZero(WeaponSwapLift(WeaponSwapDuration + 0.1f)));
	const float Early = WeaponSwapLift(WeaponSwapDuration * 0.1f);
	const float Quarter = WeaponSwapLift(WeaponSwapDuration * 0.25f);
	const float Half = WeaponSwapLift(WeaponSwapDuration * 0.5f);
	TestTrue(TEXT("weapon raise rises early"), Early > 1.f && Quarter > Early);
	TestTrue(TEXT("weapon raise peaks at a quarter of the window"), Quarter > Half && Quarter > WeaponSwapLiftCm * 0.95f);
	TestTrue(TEXT("weapon raise never exceeds its lift"), FMath::IsNearlyEqual(Quarter, WeaponSwapLiftCm, 0.01f));

	// Stage-three proof lens: quarter-front close-up framed outside the HUD.
	using namespace WS2StageThreeProof;
	const FVector Base(100.0, -40.0, 0.0);
	const FVector2D Front(1.0, 0.0);
	const FCloseUpView View = FrontalCloseUp(Base, Front);
	TestTrue(TEXT("the proof lens keeps a normal close-up field of view"),
		FMath::IsNearlyEqual(View.FOV, CloseUpFOV, 0.01f) && View.FOV > 35.f && View.FOV < 70.f);
	const FVector ToCamera = (View.Location - Base).GetSafeNormal2D();
	const FVector2D ToCamera2D(ToCamera.X, ToCamera.Y);
	TestTrue(TEXT("the proof camera sits in front of the body"),
		FVector2D::DotProduct(ToCamera2D, Front) > 0.80f);
	TestTrue(TEXT("the proof camera keeps a readable quarter angle"),
		FMath::Abs(FVector2D::DotProduct(ToCamera2D, FVector2D(0.0, 1.0))) > 0.25f);
	TestTrue(TEXT("a squared-up body facing the live aim is ready to fire the proof shot"),
		IsAimAlignedWithFacing(FVector2D(1.0, 0.0), FVector2D(0.995, 0.10)));
	TestFalse(TEXT("an attack proof waits while the body is still turned away from the aim"),
		IsAimAlignedWithFacing(FVector2D(-0.77, -0.63), FVector2D(1.0, 0.0)));
	TestFalse(TEXT("a zero aim never counts as aligned"),
		IsAimAlignedWithFacing(FVector2D(1.0, 0.0), FVector2D::ZeroVector));
	TestTrue(TEXT("the proof target aims above the chest for a balanced full-body frame"),
		View.Target.Z - Base.Z >= 55.f && View.Location.Z > View.Target.Z);
	const FCloseUpView ZeroFacing = FrontalCloseUp(Base, FVector2D::ZeroVector);
	TestTrue(TEXT("a zero facing falls back to +X without NaN"), !ZeroFacing.Location.ContainsNaN()
		&& FVector2D::DotProduct(FVector2D((ZeroFacing.Location - Base).X, (ZeroFacing.Location - Base).Y).GetSafeNormal(), Front) > 0.80f);
	TestTrue(TEXT("Ulrike fits into the proof frame with air around head and boots"),
		IsCharacterInProofFrame(View, Base, VisibleHeroTopCm, 72.f));
	TestTrue(TEXT("Jasmin fits into the proof frame with air around head and boots"),
		IsCharacterInProofFrame(View, Base, VisibleHeroTopCm * 1.06f, 72.f));
	FCloseUpView TooClose = View;
	TooClose.Location = Base + (View.Location - Base).GetSafeNormal() * 150.0 + FVector(0.0, 0.0, View.Location.Z);
	TestFalse(TEXT("a close-up that clips the figure is rejected by the frame check"),
		IsCharacterInProofFrame(TooClose, Base, VisibleHeroTopCm, 72.f));
	TestFalse(TEXT("a frame with a ring weapon outside the safe width is rejected"),
		IsCharacterInProofFrame(View, Base, VisibleHeroTopCm, 220.f));
	FCloseUpView OffCentre = View;
	OffCentre.Target += FVector(0.0, 120.0, 0.0);
	OffCentre.Location += FVector(0.0, 120.0, 0.0);
	TestFalse(TEXT("an off-centre figure is rejected by the frame check"),
		IsCharacterInProofFrame(OffCentre, Base, VisibleHeroTopCm, 72.f));
	FVector2D Center;
	TestTrue(TEXT("the figure centre projects"), ProjectToFractions(View, Base, Base + FVector(0.0, 0.0, 60.0), Center));
	TestTrue(TEXT("the figure centre stays near the horizontal middle and balanced vertically"),
		FMath::Abs(Center.X - 0.5f) < 0.06f && Center.Y > 0.48f && Center.Y < 0.68f);
	TestFalse(TEXT("a point at the camera cannot project"), ProjectToFractions(View, Base, View.Location, Center));
	TestTrue(TEXT("the proof slow motion keeps short poses on screen for a capture"),
		PoseProofTimeDilation > 0.02f && PoseProofTimeDilation < 0.2f);
	TestTrue(TEXT("the four pose pictures have distinct names"),
		PoseShotPath(TEXT("C:/tmp/pose"), EPoseShot::Standing).EndsWith(TEXT("pose_standing.png"))
		&& PoseShotPath(TEXT("C:/tmp/pose"), EPoseShot::Running).EndsWith(TEXT("pose_running.png"))
		&& PoseShotPath(TEXT("C:/tmp/pose"), EPoseShot::Attack).EndsWith(TEXT("pose_attack.png"))
		&& PoseShotPath(TEXT("C:/tmp/pose"), EPoseShot::Hit).EndsWith(TEXT("pose_hit.png")));

	// Pose proof gates: every picture waits until the requested pose is present.
	FPoseObservation StandingObs;
	StandingObs.bActiveGameplay = true;
	TestTrue(TEXT("standing proof waits for settled idle"), IsPoseShotReady(EPoseShot::Standing, StandingObs));
	StandingObs.VisualSpeed = 80.f;
	TestFalse(TEXT("standing proof rejects sliding movement"), IsPoseShotReady(EPoseShot::Standing, StandingObs));
	StandingObs = FPoseObservation{};
	StandingObs.bActiveGameplay = true;
	StandingObs.HitAge = 0.05f;
	TestFalse(TEXT("standing proof waits until a flinch has ended"), IsPoseShotReady(EPoseShot::Standing, StandingObs));
	StandingObs.HitAge = -1.f;
	StandingObs.FacingAimDot = 0.4f;
	TestFalse(TEXT("standing proof waits for the body to square up to the aim"), IsPoseShotReady(EPoseShot::Standing, StandingObs));
	StandingObs.FacingAimDot = 1.f;

	FPoseObservation RunningObs;
	RunningObs.bActiveGameplay = true;
	RunningObs.bMoving = true;
	RunningObs.VisualSpeed = 400.f;
	RunningObs.RunWeight = 0.9f;
	RunningObs.IdleWeight = 0.05f;
	TestTrue(TEXT("running proof waits for speed and run weight"), IsPoseShotReady(EPoseShot::Running, RunningObs));
	RunningObs.RunWeight = 0.1f;
	TestFalse(TEXT("running proof rejects an idle-weighted pose"), IsPoseShotReady(EPoseShot::Running, RunningObs));
	RunningObs.RunWeight = 0.9f;
	RunningObs.HitAge = 0.05f;
	TestFalse(TEXT("running proof waits until a flinch has ended"), IsPoseShotReady(EPoseShot::Running, RunningObs));

	FPoseObservation AttackObs;
	AttackObs.bActiveGameplay = true;
	AttackObs.bAttackActive = true;
	AttackObs.AttackAge = 0.04f;
	AttackObs.AttackDuration = 0.18f;
	TestTrue(TEXT("attack proof waits for the active recoil"), IsPoseShotReady(EPoseShot::Attack, AttackObs));
	AttackObs.AttackAge = 0.005f;
	TestFalse(TEXT("attack proof skips the pre-motion frame"), IsPoseShotReady(EPoseShot::Attack, AttackObs));
	AttackObs.AttackAge = 0.015f;
	TestFalse(TEXT("attack proof waits for the compression accent"), IsPoseShotReady(EPoseShot::Attack, AttackObs));
	AttackObs.AttackAge = 0.17f;
	TestFalse(TEXT("attack proof skips the faded return"), IsPoseShotReady(EPoseShot::Attack, AttackObs));
	AttackObs.AttackAge = 0.04f;
	AttackObs.bAttackActive = false;
	TestFalse(TEXT("attack proof does not accept a rest pose"), IsPoseShotReady(EPoseShot::Attack, AttackObs));

	FPoseObservation HitObs;
	HitObs.bActiveGameplay = true;
	HitObs.HitAge = 0.06f;
	HitObs.HitStrength = 1.f;
	TestTrue(TEXT("hit proof accepts the readable flinch peak"), IsPoseShotReady(EPoseShot::Hit, HitObs));
	HitObs.HitAge = 0.01f;
	TestFalse(TEXT("hit proof waits until the flinch is visibly in the body"), IsPoseShotReady(EPoseShot::Hit, HitObs));
	HitObs.HitAge = 0.06f;
	HitObs.bDown = true;
	TestFalse(TEXT("hit proof rejects a downed hero"), IsPoseShotReady(EPoseShot::Hit, HitObs));
	HitObs.bDown = false;
	HitObs.HitStrength = 0.2f;
	TestFalse(TEXT("hit proof rejects a weak flinch"), IsPoseShotReady(EPoseShot::Hit, HitObs));
	HitObs.HitStrength = 1.f;
	HitObs.HitAge = 0.23f;
	TestFalse(TEXT("hit proof rejects an almost decayed flinch"), IsPoseShotReady(EPoseShot::Hit, HitObs));
	HitObs.bActiveGameplay = false;
	HitObs.HitAge = 0.06f;
	TestFalse(TEXT("hit proof waits for active gameplay"), IsPoseShotReady(EPoseShot::Hit, HitObs));
	return true;
}

#endif
