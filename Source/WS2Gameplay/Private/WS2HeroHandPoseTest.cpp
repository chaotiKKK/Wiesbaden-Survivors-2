#include "WS2HeroHandPose.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2HeroHandPoseTest, "WS2.Combat.HeroHandPose.ImportedAtlas",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2HeroHandPoseTest::RunTest(const FString& Parameters)
{
	using namespace WS2HeroHandPose;
	const FVector Extent(31.42753839492798, 60.99759340286255, 69.19279098510742);
	TestEqual(TEXT("Authored rest samples the import's bottom scanline"), TextureRow(0), 43);
	TestEqual(TEXT("Authored contact row samples its imported texels"), TextureRow(38), 5);
	TestEqual(TEXT("The last authored row samples the import's top scanline"), TextureRow(43), 0);

	const FVector AtContact = LocalHand(38, Extent);
	TestTrue(TEXT("Contact matches the two imported hand vertices with mirrored FBX Y"),
		AtContact.Equals(FVector(-40.20, -9.08, 71.04), 0.02));
	TestTrue(TEXT("VAT strike and recovery use different hand positions"),
		FVector::Dist(AtContact, LocalHand(41, Extent)) > 2.0);

	const FTransform FirstBody(FRotator(0.0, -90.0, 0.0), FVector(18.0, 3.0, 2.0), FVector(0.75));
	const FTransform SecondBody(FRotator(0.0, 0.0, 0.0), FVector(18.0, 3.0, 2.0), FVector(0.75));
	const FVector FirstOffset = FirstBody.TransformVector(AtContact);
	const FVector SecondOffset = SecondBody.TransformVector(AtContact);
	TestTrue(TEXT("The hand follows body rotation and scale when the player aims ninety degrees away"),
		FirstOffset.Equals(FVector(SecondOffset.Y, -SecondOffset.X, SecondOffset.Z), 0.001));
	return true;
}

#endif
