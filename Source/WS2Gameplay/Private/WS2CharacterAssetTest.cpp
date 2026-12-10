#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Misc/AutomationTest.h"

namespace
{
	struct FWS2CandidateCharacter
	{
		const TCHAR* Name;
		const TCHAR* Mesh;
		int32 MinBones;
		const TCHAR* Bone;
		const TCHAR* Clips[5];
		int32 ClipCount;
		float MinHeight;
		float MaxHeight;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CharacterAssetTest, "WS2.Characters.CandidateAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CharacterAssetTest::RunTest(const FString& Parameters)
{
	const FWS2CandidateCharacter Characters[] =
	{
		{ TEXT("Jasmin"), TEXT("/Game/Art/Invasion/Meshy/Jasmin/SK_Jasmin.SK_Jasmin"), 28, TEXT("hand_r"),
			{ TEXT("SK_Jasmin_Idle"), TEXT("SK_Jasmin_Walk"), TEXT("SK_Jasmin_Run") }, 3, 80.f, 260.f },
		{ TEXT("Ulrike"), TEXT("/Game/Art/Invasion/Meshy/Ulrike/SK_Ulrike.SK_Ulrike"), 28, TEXT("hand_r"),
			{ TEXT("SK_Ulrike_Idle"), TEXT("SK_Ulrike_Walk"), TEXT("SK_Ulrike_Run") }, 3, 80.f, 260.f },
		{ TEXT("Henry"), TEXT("/Game/Art/Invasion/Meshy/Henry/SK_Henry.SK_Henry"), 65, TEXT("head"),
			{ TEXT("SK_Henry_Idle"), TEXT("SK_Henry_Walk"), TEXT("SK_Henry_Run"), TEXT("SK_Henry_Growl"),
				TEXT("SK_Henry_Lunge") }, 5, 20.f, 160.f },
	};

	for (const FWS2CandidateCharacter& Character : Characters)
	{
		USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, Character.Mesh);
		if (!TestNotNull(FString::Printf(TEXT("%s skeletal mesh is imported"), Character.Name), Mesh))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("%s has at least %d bones"), Character.Name, Character.MinBones),
			Mesh->GetRefSkeleton().GetNum() >= Character.MinBones);
		TestTrue(FString::Printf(TEXT("%s exposes the %s bone/socket"), Character.Name, Character.Bone),
			Mesh->GetRefSkeleton().FindBoneIndex(FName(Character.Bone)) != INDEX_NONE);
		const double Height = Mesh->GetImportedBounds().BoxExtent.Z * 2.0;
		TestTrue(FString::Printf(TEXT("%s arrived at a world-plausible height (%.1f cm)"), Character.Name, Height),
			Height >= Character.MinHeight && Height <= Character.MaxHeight);
		TestTrue(FString::Printf(TEXT("%s has the three generated LODs"), Character.Name), Mesh->GetLODNum() >= 3);

		for (int32 Index = 0; Index < Character.ClipCount; ++Index)
		{
			const FString Path = FString::Printf(TEXT("/Game/Art/Invasion/Meshy/%s/%s.%s"),
				Character.Name, Character.Clips[Index], Character.Clips[Index]);
			UAnimSequence* Clip = LoadObject<UAnimSequence>(nullptr, *Path);
			if (TestNotNull(FString::Printf(TEXT("%s clip %s is imported"), Character.Name, Character.Clips[Index]), Clip))
			{
				TestTrue(FString::Printf(TEXT("%s clip %s has a playable length"), Character.Name, Character.Clips[Index]),
					Clip->GetPlayLength() > 0.01f);
			}
		}
	}
	return true;
}

#endif
